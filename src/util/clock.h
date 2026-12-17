#ifndef FFS_CLOCK_H
#define FFS_CLOCK_H

#include <stdint.h>

/* Current local date (yyyymmdd) and time (hhmmss). The only place that reads the system
 * clock. Both are 0 if the system cannot tell the time. */
void clock_now(uint32_t *date, uint32_t *time_of_day);

/* For tests: clock_now returns exactly this moment until clock_clear_fixed is called. */
void clock_set_fixed(uint32_t date, uint32_t time_of_day);
void clock_clear_fixed(void);

#endif
