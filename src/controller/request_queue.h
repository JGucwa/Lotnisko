#ifndef REQUEST_QUEUE_H
#define REQUEST_QUEUE_H

#include <sys/types.h>

#include "message.h"

struct runway_request {
    pid_t plane;
    char flight[FLIGHT_ID_LEN];
};

struct request_node {
    struct runway_request request;
    struct request_node *next;
};

struct request_queue {
    struct request_node *head;
    struct request_node *tail;
    long count;
};

void request_queue_init(struct request_queue *queue);
int request_queue_empty(const struct request_queue *queue);
int request_queue_push(struct request_queue *queue, const struct runway_request *request);
int request_queue_pop(struct request_queue *queue, struct runway_request *request);

#endif
