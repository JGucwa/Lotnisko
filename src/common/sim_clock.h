#ifndef SIM_CLOCK_H
#define SIM_CLOCK_H

void sim_clock_start(void);
long sim_clock_now(void);
int sim_sleep(long minutes);
void sim_sleep_until(long minute);

#endif
