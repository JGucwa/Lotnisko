#ifndef FLEET_H
#define FLEET_H

#include <stddef.h>
#include <sys/types.h>

struct fleet {
    pid_t *pids;
    size_t capacity;
    size_t launched;
    size_t active;
};

void fleet_init(struct fleet *fleet);
int fleet_reserve(struct fleet *fleet);
void fleet_add(struct fleet *fleet, pid_t pid);
int fleet_remove(struct fleet *fleet, pid_t pid);
void fleet_signal_all(const struct fleet *fleet, int signal_number);
void fleet_destroy(struct fleet *fleet);

#endif
