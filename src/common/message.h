#ifndef MESSAGE_H
#define MESSAGE_H

#include <sys/types.h>

#define TOWER_MTYPE 1L
#define FLIGHT_ID_LEN 24

enum message_type {
    MSG_LANDING_REQUEST = 1,
    MSG_TAKEOFF_REQUEST,
    MSG_LANDING_CLEARANCE,
    MSG_TAKEOFF_CLEARANCE,
    MSG_RUNWAY_RELEASED,
    MSG_SHUTDOWN
};

struct message {
    long mtype;
    pid_t sender;
    int type;
    char flight[FLIGHT_ID_LEN];
};

#define MESSAGE_SIZE (sizeof(struct message) - sizeof(long))

#endif
