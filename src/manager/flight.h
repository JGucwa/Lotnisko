#ifndef FLIGHT_H
#define FLIGHT_H

#include "message.h"

struct flight {
    char id[FLIGHT_ID_LEN];
    long passengers;
    long ground_minutes;
};

void flight_generate(struct flight *flight, long sequence);

#endif
