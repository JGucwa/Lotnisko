#include "logger.h"

#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <unistd.h>

#include "config.h"
#include "sim_clock.h"

#define TEXT_MAX_LEN 384
#define LINE_MAX_LEN (TEXT_MAX_LEN + 64)
#define COLORED_MAX_LEN (LINE_MAX_LEN + 32)
#define COLOR_RESET "\033[0m"
#define LOG_PERMISSIONS 0600

static const char *const role_labels[] = {
    [ROLE_MANAGER] = "ZARZADCA",
    [ROLE_CONTROLLER] = "KONTROLER",
    [ROLE_PLANE] = "SAMOLOT",
    [ROLE_ERROR] = "BLAD",
};

static const char *const role_colors[] = {
    [ROLE_MANAGER] = "\033[1;33m",
    [ROLE_CONTROLLER] = "\033[1;36m",
    [ROLE_PLANE] = "\033[0;32m",
    [ROLE_ERROR] = "\033[1;31m",
};

static int log_fd = -1;

static void open_log(int flags)
{
    log_fd = open(LOG_FILE, flags, LOG_PERMISSIONS);
    if (log_fd == -1) {
        perror("open " LOG_FILE);
    }
}

static void write_all(int fd, const char *buffer, size_t length)
{
    while (length > 0) {
        ssize_t written = write(fd, buffer, length);

        if (written == -1) {
            if (errno == EINTR) {
                continue;
            }
            perror("write");
            return;
        }
        buffer += written;
        length -= (size_t)written;
    }
}

static size_t clamp_length(int length, size_t capacity)
{
    if (length < 0) {
        return 0;
    }
    if ((size_t)length >= capacity) {
        return capacity - 1;
    }
    return (size_t)length;
}

static void write_to_terminal(enum log_role role, const char *line, size_t length)
{
    char colored[COLORED_MAX_LEN];
    int colored_length;

    if (!isatty(STDOUT_FILENO)) {
        write_all(STDOUT_FILENO, line, length);
        return;
    }
    colored_length = snprintf(colored, sizeof colored, "%s%.*s%s\n",
                              role_colors[role], (int)length - 1, line, COLOR_RESET);
    write_all(STDOUT_FILENO, colored, clamp_length(colored_length, sizeof colored));
}

void logger_init(void)
{
    open_log(O_WRONLY | O_CREAT | O_TRUNC | O_APPEND);
}

int logger_is_open(void)
{
    return log_fd != -1;
}

void log_event(enum log_role role, const char *actor, const char *format, ...)
{
    char text[TEXT_MAX_LEN];
    char line[LINE_MAX_LEN];
    long now = sim_clock_now();
    size_t length;
    va_list args;

    if (log_fd == -1) {
        open_log(O_WRONLY | O_CREAT | O_APPEND);
    }

    va_start(args, format);
    vsnprintf(text, sizeof text, format, args);
    va_end(args);

    length = clamp_length(snprintf(line, sizeof line, "[%02ld:%02ld] [%-9s] %s\n",
                                   (now / 60) % 24, now % 60,
                                   actor != NULL ? actor : role_labels[role], text),
                          sizeof line);

    if (log_fd != -1) {
        write_all(log_fd, line, length);
    }
    write_to_terminal(role, line, length);
}
