#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "config.h"
#include "error.h"
#include "ipc.h"
#include "logger.h"
#include "message.h"
#include "sim_clock.h"
#include "system_utils.h"

struct plane {
    char flight[FLIGHT_ID_LEN];
    long passengers;
    long ground_minutes;
    int queue_id;
    int semaphore_id;
};

static int parse_arguments(int argc, char *argv[], struct plane *plane)
{
    size_t id_length;

    if (argc != 4) {
        fprintf(stderr, "Użycie: %s <numer_lotu> <pasażerowie> <czas_postoju_min>\n", argv[0]);
        return -1;
    }
    id_length = strlen(argv[1]);
    if (id_length == 0 || id_length >= FLIGHT_ID_LEN) {
        fprintf(stderr, "Niepoprawny numer lotu '%s' (1-%d znaków)\n", argv[1], FLIGHT_ID_LEN - 1);
        return -1;
    }
    snprintf(plane->flight, sizeof plane->flight, "%s", argv[1]);
    if (parse_long(argv[2], MIN_PASSENGERS, LONG_MAX, "liczba pasażerów", &plane->passengers) == -1) {
        return -1;
    }
    if (parse_long(argv[3], MIN_GROUND_TIME_MIN, MAX_GROUND_TIME_MIN, "czas postoju", &plane->ground_minutes) == -1) {
        return -1;
    }
    return 0;
}

static struct message make_message(const struct plane *plane, int type)
{
    struct message msg = {
        .mtype = TOWER_MTYPE,
        .sender = getpid(),
        .type = type,
    };

    snprintf(msg.flight, sizeof msg.flight, "%s", plane->flight);
    return msg;
}

static void request_clearance(const struct plane *plane, int request_type, int expected_reply)
{
    struct message msg = make_message(plane, request_type);

    message_send(plane->queue_id, &msg);
    message_receive(plane->queue_id, &msg, getpid());
    if (msg.type != expected_reply) {
        log_event(ROLE_ERROR, plane->flight, "Nieoczekiwana odpowiedź wieży: %d", msg.type);
    }
}

static void use_runway(const struct plane *plane, long duration_minutes, const char *action)
{
    struct message release = make_message(plane, MSG_RUNWAY_RELEASED);

    semaphore_lower(plane->semaphore_id, SEM_RUNWAY);
    log_event(ROLE_PLANE, plane->flight, "%s", action);
    sim_sleep(duration_minutes);
    semaphore_raise(plane->semaphore_id, SEM_RUNWAY);
    log_event(ROLE_PLANE, plane->flight, "Zwalniam pas");
    message_send(plane->queue_id, &release);
}

int main(int argc, char *argv[])
{
    struct plane plane;
    long boarded;

    if (parse_arguments(argc, argv, &plane) == -1) {
        return EXIT_FAILURE;
    }
    rng_seed();
    plane.queue_id = message_queue_attach();
    plane.semaphore_id = semaphore_set_attach();

    log_event(ROLE_PLANE, plane.flight, "Podejście do Balic, %ld pasażerów, proszę o zgodę na lądowanie",
              plane.passengers);
    request_clearance(&plane, MSG_LANDING_REQUEST, MSG_LANDING_CLEARANCE);
    use_runway(&plane, LANDING_DURATION_MIN, "Ląduję");
    log_event(ROLE_PLANE, plane.flight, "Kołuję na stanowisko, postój %ld min", plane.ground_minutes);

    sim_sleep(plane.ground_minutes);
    boarded = rng_between(GENERATED_MIN_PASSENGERS, GENERATED_MAX_PASSENGERS);
    log_event(ROLE_PLANE, plane.flight, "Obsługa zakończona, na pokładzie %ld pasażerów, proszę o zgodę na start",
              boarded);
    request_clearance(&plane, MSG_TAKEOFF_REQUEST, MSG_TAKEOFF_CLEARANCE);
    use_runway(&plane, TAKEOFF_DURATION_MIN, "Startuję");
    log_event(ROLE_PLANE, plane.flight, "Odleciałem");
    return EXIT_SUCCESS;
}
