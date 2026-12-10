#ifndef SYSTEM_UTILS_H
#define SYSTEM_UTILS_H

#include <sys/types.h>

pid_t spawn_program(char *const argv[]);
void rng_seed(void);
long rng_between(long min, long max);

#endif
