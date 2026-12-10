#ifndef ERROR_H
#define ERROR_H

void fatal_error(const char *context);
int parse_long(const char *text, long min, long max, const char *name, long *result);

#endif
