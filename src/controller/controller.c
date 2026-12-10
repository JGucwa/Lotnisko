#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "config.h"
#include "ipc.h"
#include "logger.h"
#include "message.h"
#include "request_queue.h"
#include "sim_clock.h"

struct tower {
    int queue_id;
    struct request_queue landings;
    struct request_queue takeoffs;
    int runway_free;
    long last_release;
    int shutdown_requested;
};

static void tower_init(struct tower *tower)
{
    tower->queue_id = message_queue_attach();
    request_queue_init(&tower->landings);
    request_queue_init(&tower->takeoffs);
    tower->runway_free = 1;
    tower->last_release = 0;
    tower->shutdown_requested = 0;
}

static int has_pending_requests(const struct tower *tower)
{
    return !request_queue_empty(&tower->landings) || !request_queue_empty(&tower->takeoffs);
}

static int is_finished(const struct tower *tower)
{
    return tower->shutdown_requested && tower->runway_free && !has_pending_requests(tower);
}

static void enqueue_request(struct request_queue *queue, const struct message *msg, const char *kind)
{
    struct runway_request request = { .plane = msg->sender };

    snprintf(request.flight, sizeof request.flight, "%s", msg->flight);
    if (request_queue_push(queue, &request) == -1) {
        log_event(ROLE_ERROR, NULL, "Brak pamięci na zgłoszenie, odrzucono %s", msg->flight);
        return;
    }
    log_event(ROLE_CONTROLLER, NULL, "%s: przyjęto zgłoszenie %s (oczekujących: %ld)",
              msg->flight, kind, queue->count);
}

static void handle_message(struct tower *tower, const struct message *msg)
{
    switch (msg->type) {
    case MSG_LANDING_REQUEST:
        enqueue_request(&tower->landings, msg, "lądowania");
        break;
    case MSG_TAKEOFF_REQUEST:
        enqueue_request(&tower->takeoffs, msg, "startu");
        break;
    case MSG_RUNWAY_RELEASED:
        tower->runway_free = 1;
        tower->last_release = sim_clock_now();
        log_event(ROLE_CONTROLLER, NULL, "%s zwolnił pas", msg->flight);
        break;
    case MSG_SHUTDOWN:
        tower->shutdown_requested = 1;
        log_event(ROLE_CONTROLLER, NULL, "Zarządca zakończył przyloty");
        break;
    default:
        log_event(ROLE_ERROR, NULL, "Nieznany komunikat typu %d od pid %d", msg->type, (int)msg->sender);
        break;
    }
}

static void grant_clearance(struct tower *tower)
{
    int landing = !request_queue_empty(&tower->landings);
    long earliest = tower->last_release + RUNWAY_SEPARATION_MIN;
    struct runway_request request;
    struct message reply;

    if (sim_clock_now() < earliest) {
        sim_sleep_until(earliest);
    }
    request_queue_pop(landing ? &tower->landings : &tower->takeoffs, &request);

    reply.mtype = request.plane;
    reply.sender = getpid();
    reply.type = landing ? MSG_LANDING_CLEARANCE : MSG_TAKEOFF_CLEARANCE;
    snprintf(reply.flight, sizeof reply.flight, "%s", request.flight);

    tower->runway_free = 0;
    log_event(ROLE_CONTROLLER, NULL, "%s: zgoda na %s", request.flight, landing ? "lądowanie" : "start");
    message_send(tower->queue_id, &reply);
}

int main(void)
{
    struct tower tower;
    struct message msg;

    tower_init(&tower);
    log_event(ROLE_CONTROLLER, NULL, "Wieża gotowa do pracy");

    while (!is_finished(&tower)) {
        if (tower.runway_free && has_pending_requests(&tower)) {
            grant_clearance(&tower);
            continue;
        }
        message_receive(tower.queue_id, &msg, TOWER_MTYPE);
        handle_message(&tower, &msg);
    }

    log_event(ROLE_CONTROLLER, NULL, "Wieża kończy pracę");
    return EXIT_SUCCESS;
}
