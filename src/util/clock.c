#include "util/clock.h"

#include <stddef.h>
#include <time.h>

void clock_now(uint32_t *date, uint32_t *time_of_day) {
    time_t now = time(NULL);
    const struct tm *t = localtime(&now);

    if (t == NULL) {
        *date = 0;
        *time_of_day = 0;
        return;
    }
    *date = (uint32_t)((t->tm_year + 1900) * 10000 + (t->tm_mon + 1) * 100 + t->tm_mday);
    *time_of_day = (uint32_t)(t->tm_hour * 10000 + t->tm_min * 100 + t->tm_sec);
}
