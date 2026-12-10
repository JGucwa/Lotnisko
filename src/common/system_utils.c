#include "system_utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

pid_t spawn_program(char *const argv[])
{
    pid_t pid = fork();

    if (pid == -1) {
        perror("fork");
        return -1;
    }
    if (pid == 0) {
        execv(argv[0], argv);
        perror("execv");
        _exit(127);
    }
    return pid;
}

void rng_seed(void)
{
    srand((unsigned)time(NULL) ^ ((unsigned)getpid() << 16));
}

long rng_between(long min, long max)
{
    return min + rand() % (max - min + 1);
}
