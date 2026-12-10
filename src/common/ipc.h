#ifndef IPC_H
#define IPC_H

#include "message.h"

#define SEM_RUNWAY 0
#define SEMAPHORE_COUNT 1

int message_queue_create(void);
int message_queue_attach(void);
void message_queue_remove(int queue_id);
void message_send(int queue_id, const struct message *msg);
void message_receive(int queue_id, struct message *msg, long mtype);

int semaphore_set_create(void);
int semaphore_set_attach(void);
void semaphore_set_remove(int semaphore_id);
void semaphore_set_value(int semaphore_id, int number, int value);
void semaphore_lower(int semaphore_id, int number);
void semaphore_raise(int semaphore_id, int number);

#endif
