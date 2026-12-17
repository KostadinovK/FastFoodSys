#include "util/log.h"

#include "util/clock.h"
#include "util/strutil.h"

#include <stdarg.h>
#include <stdio.h>

static char log_path[260];

void log_set_path(const char *path) {
    if (str_copy(log_path, sizeof(log_path), path)) {
        log_path[0] = '\0';
    }
}

void log_error(const char *fmt, ...) {
    uint32_t date;
    uint32_t time_of_day;
    va_list args;
    FILE *f;

    if (log_path[0] == '\0') {
        return;
    }
    f = fopen(log_path, "ab");
    if (f == NULL) {
        return;
    }
    clock_now(&date, &time_of_day);
    fprintf(f, "%04u-%02u-%02u %02u:%02u:%02u ",
            (unsigned)(date / 10000), (unsigned)(date / 100 % 100), (unsigned)(date % 100),
            (unsigned)(time_of_day / 10000), (unsigned)(time_of_day / 100 % 100),
            (unsigned)(time_of_day % 100));
    va_start(args, fmt);
    vfprintf(f, fmt, args);
    va_end(args);
    fputc('\n', f);
    fclose(f);
}
