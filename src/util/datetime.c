#include "util/datetime.h"

#include <stdio.h>
#include <string.h>

#define MIN_YEAR 1000
#define MAX_YEAR 9999

static int is_leap_year(int year) {
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

uint32_t dt_pack_date(int year, int month, int day) {
    return (uint32_t)(year * 10000 + month * 100 + day);
}

void dt_unpack_date(uint32_t date, int *year, int *month, int *day) {
    *year = (int)(date / 10000);
    *month = (int)(date / 100 % 100);
    *day = (int)(date % 100);
}

uint32_t dt_pack_time(int hour, int minute, int second) {
    return (uint32_t)(hour * 10000 + minute * 100 + second);
}

void dt_unpack_time(uint32_t time_of_day, int *hour, int *minute, int *second) {
    *hour = (int)(time_of_day / 10000);
    *minute = (int)(time_of_day / 100 % 100);
    *second = (int)(time_of_day % 100);
}

int dt_days_in_month(int year, int month) {
    static const int days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if (month < 1 || month > 12) {
        return 0;
    }
    return month == 2 && is_leap_year(year) ? 29 : days[month - 1];
}

int dt_is_valid_date(uint32_t date) {
    int year;
    int month;
    int day;

    dt_unpack_date(date, &year, &month, &day);
    return year >= MIN_YEAR && year <= MAX_YEAR && day >= 1 &&
           day <= dt_days_in_month(year, month);
}

/* Days from 1 January of year 1 to the given date. */
static int32_t day_number(uint32_t date) {
    int year;
    int month;
    int day;
    int past_years;
    int32_t days;
    int m;

    dt_unpack_date(date, &year, &month, &day);
    past_years = year - 1;
    days = past_years * 365 + past_years / 4 - past_years / 100 + past_years / 400;
    for (m = 1; m < month; m++) {
        days += dt_days_in_month(year, m);
    }
    return days + day - 1;
}

/* Walks month by month. Every caller moves by days or weeks, so this stays short. */
uint32_t dt_add_days(uint32_t date, int n) {
    int year;
    int month;
    int day;

    dt_unpack_date(date, &year, &month, &day);
    day += n;
    while (day < 1) {
        month--;
        if (month < 1) {
            month = 12;
            year--;
        }
        day += dt_days_in_month(year, month);
    }
    while (day > dt_days_in_month(year, month)) {
        day -= dt_days_in_month(year, month);
        month++;
        if (month > 12) {
            month = 1;
            year++;
        }
    }
    return dt_pack_date(year, month, day);
}

static int32_t second_of_day(uint32_t time_of_day) {
    int hour;
    int minute;
    int second;

    dt_unpack_time(time_of_day, &hour, &minute, &second);
    return hour * 3600 + minute * 60 + second;
}

int32_t dt_minutes_between(uint32_t date1, uint32_t time1, uint32_t date2, uint32_t time2) {
    int64_t days = day_number(date2) - day_number(date1);
    int64_t seconds = days * 86400 + second_of_day(time2) - second_of_day(time1);

    return (int32_t)(seconds / 60);
}

void dt_format_date(uint32_t date, char *buf, size_t n) {
    int year;
    int month;
    int day;

    dt_unpack_date(date, &year, &month, &day);
    snprintf(buf, n, "%02d.%02d.%04d", day, month, year);
}

/* Returns 1 if text has the shape of pattern, where 'd' stands for any digit. */
static int matches(const char *text, const char *pattern) {
    size_t i;

    if (strlen(text) != strlen(pattern)) {
        return 0;
    }
    for (i = 0; pattern[i] != '\0'; i++) {
        if (pattern[i] == 'd') {
            if (text[i] < '0' || text[i] > '9') {
                return 0;
            }
        } else if (text[i] != pattern[i]) {
            return 0;
        }
    }
    return 1;
}

static int read_digits(const char *text, int count) {
    int value = 0;
    int i;

    for (i = 0; i < count; i++) {
        value = value * 10 + (text[i] - '0');
    }
    return value;
}

FfsResult dt_parse_date(const char *text, uint32_t *date) {
    uint32_t parsed;

    if (!matches(text, "dd.dd.dddd")) {
        return FFS_ERR_INVALID;
    }
    parsed = dt_pack_date(read_digits(text + 6, 4), read_digits(text + 3, 2),
                          read_digits(text, 2));
    if (!dt_is_valid_date(parsed)) {
        return FFS_ERR_INVALID;
    }
    *date = parsed;
    return FFS_OK;
}

FfsResult dt_parse_month(const char *text, uint32_t *month) {
    int year;
    int month_no;

    if (!matches(text, "dd.dddd")) {
        return FFS_ERR_INVALID;
    }
    month_no = read_digits(text, 2);
    year = read_digits(text + 3, 4);
    if (!dt_is_valid_date(dt_pack_date(year, month_no, 1))) {
        return FFS_ERR_INVALID;
    }
    *month = (uint32_t)(year * 100 + month_no);
    return FFS_OK;
}
