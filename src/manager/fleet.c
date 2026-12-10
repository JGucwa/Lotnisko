#include "fleet.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>

#define INITIAL_CAPACITY 16

void fleet_init(struct fleet *fleet)
{
    fleet->pids = NULL;
    fleet->capacity = 0;
    fleet->launched = 0;
    fleet->active = 0;
}

int fleet_reserve(struct fleet *fleet)
{
    size_t new_capacity;
    pid_t *new_pids;

    if (fleet->launched < fleet->capacity) {
        return 0;
    }
    new_capacity = fleet->capacity == 0 ? INITIAL_CAPACITY : fleet->capacity * 2;
    new_pids = realloc(fleet->pids, new_capacity * sizeof *new_pids);
    if (new_pids == NULL) {
        perror("realloc");
        return -1;
    }
    fleet->pids = new_pids;
    fleet->capacity = new_capacity;
    return 0;
}

void fleet_add(struct fleet *fleet, pid_t pid)
{
    fleet->pids[fleet->launched++] = pid;
    fleet->active++;
}

int fleet_remove(struct fleet *fleet, pid_t pid)
{
    for (size_t i = 0; i < fleet->launched; i++) {
        if (fleet->pids[i] == pid) {
            fleet->pids[i] = 0;
            fleet->active--;
            return 1;
        }
    }
    return 0;
}

void fleet_signal_all(const struct fleet *fleet, int signal_number)
{
    for (size_t i = 0; i < fleet->launched; i++) {
        if (fleet->pids[i] > 0 && kill(fleet->pids[i], signal_number) == -1) {
            perror("kill");
        }
    }
}

void fleet_destroy(struct fleet *fleet)
{
    free(fleet->pids);
    fleet_init(fleet);
}
