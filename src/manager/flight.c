#include "flight.h"

#include <stdio.h>

#include "config.h"
#include "system_utils.h"

static const char *const airline_codes[] = { "LO", "FR", "W6", "LH", "KL", "U2" };

#define AIRLINE_COUNT ((long)(sizeof airline_codes / sizeof airline_codes[0]))
#define FIRST_FLIGHT_NUMBER 100ul

void flight_generate(struct flight *flight, long sequence)
{
    const char *airline = airline_codes[rng_between(0, AIRLINE_COUNT - 1)];
    unsigned long number = FIRST_FLIGHT_NUMBER + (unsigned long)sequence;

    snprintf(flight->id, sizeof flight->id, "%.2s%03lu", airline, number);
    flight->passengers = rng_between(GENERATED_MIN_PASSENGERS, GENERATED_MAX_PASSENGERS);
    flight->ground_minutes = rng_between(GENERATED_MIN_GROUND_TIME_MIN, GENERATED_MAX_GROUND_TIME_MIN);
}
