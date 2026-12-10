#include "sim_clock.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "config.h"
#include "error.h"

static long long start_ms = -1;

static long long monotonic_ms(void)
{
    struct timespec now;

    if (clock_gettime(CLOCK_MONOTONIC, &now) == -1) {
        fatal_error("clock_gettime");
    }
    return (long long)now.tv_sec * 1000LL + now.tv_nsec / 1000000LL;
}

static long long start_time(void)
{
    if (start_ms < 0) {
        const char *value = getenv(START_TIME_ENV);

        if (value == NULL) {
            fprintf(stderr, "Brak zmiennej %s: uruchom symulację przez ./manager\n", START_TIME_ENV);
            exit(EXIT_FAILURE);
        }
        start_ms = strtoll(value, NULL, 10);
    }
    return start_ms;
}

static int sleep_ms(long long milliseconds)
{
    struct timespec duration = {
        .tv_sec = milliseconds / 1000,
        .tv_nsec = (milliseconds % 1000) * 1000000L,
    };

    if (nanosleep(&duration, NULL) == -1) {
        if (errno == EINTR) {
            return -1;
        }
        fatal_error("nanosleep");
    }
    return 0;
}

void sim_clock_start(void)
{
    char buffer[32];

    start_ms = monotonic_ms();
    snprintf(buffer, sizeof buffer, "%lld", start_ms);
    if (setenv(START_TIME_ENV, buffer, 1) == -1) {
        fatal_error("setenv");
    }
}

long sim_clock_now(void)
{
    return DAY_START_MINUTE + (long)((monotonic_ms() - start_time()) / MS_PER_SIM_MINUTE);
}

int sim_sleep(long minutes)
{
    if (minutes <= 0) {
        return 0;
    }
    return sleep_ms((long long)minutes * MS_PER_SIM_MINUTE);
}

void sim_sleep_until(long minute)
{
    long long target = start_time() + (long long)(minute - DAY_START_MINUTE) * MS_PER_SIM_MINUTE;
    long long remaining;

    while ((remaining = target - monotonic_ms()) > 0) {
        sleep_ms(remaining);
    }
}
