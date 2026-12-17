#include "util/clock.h"

#include "util/datetime.h"

#include <time.h>

static int is_fixed;
static uint32_t fixed_date;
static uint32_t fixed_time;

void clock_now(uint32_t *date, uint32_t *time_of_day) {
    time_t now;
    const struct tm *t;

    if (is_fixed) {
        *date = fixed_date;
        *time_of_day = fixed_time;
        return;
    }
    now = time(NULL);
    t = localtime(&now);
    if (t == NULL) {
        *date = 0;
        *time_of_day = 0;
        return;
    }
    *date = dt_pack_date(t->tm_year + 1900, t->tm_mon + 1, t->tm_mday);
    *time_of_day = dt_pack_time(t->tm_hour, t->tm_min, t->tm_sec);
}

void clock_set_fixed(uint32_t date, uint32_t time_of_day) {
    is_fixed = 1;
    fixed_date = date;
    fixed_time = time_of_day;
}

void clock_clear_fixed(void) {
    is_fixed = 0;
}
