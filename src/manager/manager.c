#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "config.h"
#include "error.h"
#include "fleet.h"
#include "flight.h"
#include "ipc.h"
#include "logger.h"
#include "sim_clock.h"
#include "system_utils.h"

struct airport {
    int queue_id;
    int semaphore_id;
    pid_t controller_pid;
    struct fleet fleet;
};

static struct airport airport = {
    .queue_id = -1,
    .semaphore_id = -1,
    .controller_pid = 0,
};

static pid_t manager_pid;
static volatile sig_atomic_t interrupted = 0;

static void handle_interrupt(int signal_number)
{
    (void)signal_number;
    interrupted = 1;
}

static void install_signal_handlers(void)
{
    struct sigaction action;

    memset(&action, 0, sizeof action);
    action.sa_handler = handle_interrupt;
    sigemptyset(&action.sa_mask);
    if (sigaction(SIGINT, &action, NULL) == -1) {
        fatal_error("sigaction SIGINT");
    }
    if (sigaction(SIGTERM, &action, NULL) == -1) {
        fatal_error("sigaction SIGTERM");
    }
}

static void reap_all_children(void)
{
    for (;;) {
        if (wait(NULL) == -1) {
            if (errno == EINTR) {
                continue;
            }
            return;
        }
    }
}

static void cleanup(void)
{
    if (getpid() != manager_pid) {
        return;
    }
    fleet_signal_all(&airport.fleet, SIGTERM);
    if (airport.controller_pid > 0 && kill(airport.controller_pid, SIGTERM) == -1) {
        perror("kill controller");
    }
    reap_all_children();
    fleet_destroy(&airport.fleet);
    if (airport.queue_id != -1) {
        message_queue_remove(airport.queue_id);
    }
    if (airport.semaphore_id != -1) {
        semaphore_set_remove(airport.semaphore_id);
    }
    log_event(ROLE_MANAGER, NULL, "Usunięto struktury IPC");
}

static void create_ipc(void)
{
    airport.queue_id = message_queue_create();
    airport.semaphore_id = semaphore_set_create();
    semaphore_set_value(airport.semaphore_id, SEM_RUNWAY, 1);
}

static void launch_controller(void)
{
    char path[] = CONTROLLER_PATH;
    char *argv[] = { path, NULL };
    pid_t pid = spawn_program(argv);

    if (pid == -1) {
        fatal_error("fork controller");
    }
    airport.controller_pid = pid;
}

static pid_t launch_plane(const struct flight *flight)
{
    char path[] = PLANE_PATH;
    char id[FLIGHT_ID_LEN];
    char passengers[16];
    char ground_minutes[16];
    char *argv[] = { path, id, passengers, ground_minutes, NULL };

    snprintf(id, sizeof id, "%s", flight->id);
    snprintf(passengers, sizeof passengers, "%ld", flight->passengers);
    snprintf(ground_minutes, sizeof ground_minutes, "%ld", flight->ground_minutes);
    return spawn_program(argv);
}

static void launch_planes(long count)
{
    for (long i = 0; i < count && !interrupted; i++) {
        struct flight flight;
        pid_t pid;

        if (sim_sleep(rng_between(MIN_ARRIVAL_GAP_MIN, MAX_ARRIVAL_GAP_MIN)) == -1) {
            break;
        }
        flight_generate(&flight, i);
        if (fleet_reserve(&airport.fleet) == -1) {
            log_event(ROLE_ERROR, NULL, "Brak pamięci na lot %s, wstrzymuję przyloty", flight.id);
            break;
        }
        pid = launch_plane(&flight);
        if (pid == -1) {
            log_event(ROLE_ERROR, NULL, "Nie można utworzyć procesu %s, wstrzymuję przyloty", flight.id);
            break;
        }
        fleet_add(&airport.fleet, pid);
        log_event(ROLE_MANAGER, NULL, "Nowy przylot %s (pid %d)", flight.id, (int)pid);
    }
}

static void report_plane_exit(pid_t pid, int status)
{
    if (WIFSIGNALED(status)) {
        log_event(ROLE_ERROR, NULL, "Samolot pid %d zakończony sygnałem %d", (int)pid, WTERMSIG(status));
    } else if (WIFEXITED(status) && WEXITSTATUS(status) != EXIT_SUCCESS) {
        log_event(ROLE_ERROR, NULL, "Samolot pid %d zakończony kodem %d", (int)pid, WEXITSTATUS(status));
    }
}

static int wait_for_planes(void)
{
    while (airport.fleet.active > 0 && !interrupted) {
        int status;
        pid_t pid = wait(&status);

        if (pid == -1) {
            if (errno == EINTR) {
                continue;
            }
            fatal_error("wait");
        }
        if (pid == airport.controller_pid) {
            airport.controller_pid = 0;
            log_event(ROLE_ERROR, NULL, "Kontroler zakończył pracę przedwcześnie");
            return -1;
        }
        if (fleet_remove(&airport.fleet, pid)) {
            report_plane_exit(pid, status);
        }
    }
    return interrupted ? -1 : 0;
}

static void shutdown_controller(void)
{
    struct message msg = {
        .mtype = TOWER_MTYPE,
        .sender = getpid(),
        .type = MSG_SHUTDOWN,
    };

    message_send(airport.queue_id, &msg);
    while (waitpid(airport.controller_pid, NULL, 0) == -1) {
        if (errno != EINTR) {
            fatal_error("waitpid controller");
        }
    }
    airport.controller_pid = 0;
}

int main(int argc, char *argv[])
{
    long plane_count;

    if (argc != 2) {
        fprintf(stderr, "Użycie: %s <liczba_samolotów>\n", argv[0]);
        return EXIT_FAILURE;
    }
    if (parse_long(argv[1], 1, LONG_MAX, "liczba samolotów", &plane_count) == -1) {
        return EXIT_FAILURE;
    }

    manager_pid = getpid();
    rng_seed();
    fleet_init(&airport.fleet);
    install_signal_handlers();
    sim_clock_start();
    logger_init();
    if (atexit(cleanup) != 0) {
        fprintf(stderr, "atexit: nie można zarejestrować sprzątania\n");
        return EXIT_FAILURE;
    }

    log_event(ROLE_MANAGER, NULL, "Start symulacji, liczba samolotów: %ld", plane_count);
    create_ipc();
    launch_controller();
    launch_planes(plane_count);

    if (wait_for_planes() == -1) {
        log_event(ROLE_MANAGER, NULL, "Symulacja przerwana, zatrzymuję procesy");
        return EXIT_FAILURE;
    }
    shutdown_controller();
    log_event(ROLE_MANAGER, NULL, "Wszystkie samoloty obsłużone, koniec symulacji");
    return EXIT_SUCCESS;
}
