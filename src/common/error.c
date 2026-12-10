#include "error.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "logger.h"

void fatal_error(const char *context)
{
    static int handling = 0;
    int saved_errno = errno;

    perror(context);
    if (!handling && logger_is_open()) {
        handling = 1;
        log_event(ROLE_ERROR, NULL, "%s: %s", context, strerror(saved_errno));
    }
    exit(EXIT_FAILURE);
}

int parse_long(const char *text, long min, long max, const char *name, long *result)
{
    char *end = NULL;
    long value;

    errno = 0;
    value = strtol(text, &end, 10);
    if (errno != 0 || end == text || *end != '\0') {
        fprintf(stderr, "Niepoprawna wartość '%s' (%s): oczekiwano liczby całkowitej\n", text, name);
        return -1;
    }
    if (value < min || value > max) {
        fprintf(stderr, "Wartość %ld (%s) poza zakresem [%ld, %ld]\n", value, name, min, max);
        return -1;
    }
    *result = value;
    return 0;
}
