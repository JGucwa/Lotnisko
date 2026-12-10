#ifndef LOGGER_H
#define LOGGER_H

enum log_role {
    ROLE_MANAGER,
    ROLE_CONTROLLER,
    ROLE_PLANE,
    ROLE_ERROR
};

void logger_init(void);
int logger_is_open(void);
void log_event(enum log_role role, const char *actor, const char *format, ...)
    __attribute__((format(printf, 3, 4)));

#endif
