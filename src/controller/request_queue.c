#include "request_queue.h"

#include <stdio.h>
#include <stdlib.h>

void request_queue_init(struct request_queue *queue)
{
    queue->head = NULL;
    queue->tail = NULL;
    queue->count = 0;
}

int request_queue_empty(const struct request_queue *queue)
{
    return queue->count == 0;
}

int request_queue_push(struct request_queue *queue, const struct runway_request *request)
{
    struct request_node *node = malloc(sizeof *node);

    if (node == NULL) {
        perror("malloc");
        return -1;
    }
    node->request = *request;
    node->next = NULL;
    if (queue->tail == NULL) {
        queue->head = node;
    } else {
        queue->tail->next = node;
    }
    queue->tail = node;
    queue->count++;
    return 0;
}

int request_queue_pop(struct request_queue *queue, struct runway_request *request)
{
    struct request_node *node = queue->head;

    if (node == NULL) {
        return -1;
    }
    *request = node->request;
    queue->head = node->next;
    if (queue->head == NULL) {
        queue->tail = NULL;
    }
    free(node);
    queue->count--;
    return 0;
}
