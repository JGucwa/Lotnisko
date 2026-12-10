#include "ipc.h"

#include <errno.h>
#include <stdio.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/sem.h>

#include "error.h"

#define IPC_KEY_PATH "."
#define IPC_PERMISSIONS 0600
#define QUEUE_KEY_ID 'Q'
#define SEMAPHORE_KEY_ID 'S'

union semun {
    int val;
    struct semid_ds *buf;
    unsigned short *array;
};

static key_t make_key(int project_id)
{
    key_t key = ftok(IPC_KEY_PATH, project_id);

    if (key == -1) {
        fatal_error("ftok");
    }
    return key;
}

int message_queue_create(void)
{
    key_t key = make_key(QUEUE_KEY_ID);
    int queue_id = msgget(key, IPC_CREAT | IPC_EXCL | IPC_PERMISSIONS);

    if (queue_id == -1 && errno == EEXIST) {
        queue_id = msgget(key, 0);
        if (queue_id == -1) {
            fatal_error("msgget");
        }
        message_queue_remove(queue_id);
        queue_id = msgget(key, IPC_CREAT | IPC_EXCL | IPC_PERMISSIONS);
    }
    if (queue_id == -1) {
        fatal_error("msgget");
    }
    return queue_id;
}

int message_queue_attach(void)
{
    int queue_id = msgget(make_key(QUEUE_KEY_ID), 0);

    if (queue_id == -1) {
        fatal_error("msgget");
    }
    return queue_id;
}

void message_queue_remove(int queue_id)
{
    if (msgctl(queue_id, IPC_RMID, NULL) == -1) {
        perror("msgctl IPC_RMID");
    }
}

void message_send(int queue_id, const struct message *msg)
{
    while (msgsnd(queue_id, msg, MESSAGE_SIZE, 0) == -1) {
        if (errno != EINTR) {
            fatal_error("msgsnd");
        }
    }
}

void message_receive(int queue_id, struct message *msg, long mtype)
{
    while (msgrcv(queue_id, msg, MESSAGE_SIZE, mtype, 0) == -1) {
        if (errno != EINTR) {
            fatal_error("msgrcv");
        }
    }
}

static void change_value(int semaphore_id, int number, short delta)
{
    struct sembuf operation = {
        .sem_num = (unsigned short)number,
        .sem_op = delta,
        .sem_flg = SEM_UNDO,
    };

    while (semop(semaphore_id, &operation, 1) == -1) {
        if (errno != EINTR) {
            fatal_error("semop");
        }
    }
}

int semaphore_set_create(void)
{
    key_t key = make_key(SEMAPHORE_KEY_ID);
    int semaphore_id = semget(key, SEMAPHORE_COUNT, IPC_CREAT | IPC_EXCL | IPC_PERMISSIONS);

    if (semaphore_id == -1 && errno == EEXIST) {
        semaphore_id = semget(key, 0, 0);
        if (semaphore_id == -1) {
            fatal_error("semget");
        }
        semaphore_set_remove(semaphore_id);
        semaphore_id = semget(key, SEMAPHORE_COUNT, IPC_CREAT | IPC_EXCL | IPC_PERMISSIONS);
    }
    if (semaphore_id == -1) {
        fatal_error("semget");
    }
    return semaphore_id;
}

int semaphore_set_attach(void)
{
    int semaphore_id = semget(make_key(SEMAPHORE_KEY_ID), 0, 0);

    if (semaphore_id == -1) {
        fatal_error("semget");
    }
    return semaphore_id;
}

void semaphore_set_remove(int semaphore_id)
{
    if (semctl(semaphore_id, 0, IPC_RMID) == -1) {
        perror("semctl IPC_RMID");
    }
}

void semaphore_set_value(int semaphore_id, int number, int value)
{
    union semun argument = { .val = value };

    if (semctl(semaphore_id, number, SETVAL, argument) == -1) {
        fatal_error("semctl SETVAL");
    }
}

void semaphore_lower(int semaphore_id, int number)
{
    change_value(semaphore_id, number, -1);
}

void semaphore_raise(int semaphore_id, int number)
{
    change_value(semaphore_id, number, 1);
}
