#ifndef FFS_DATETIME_H
#define FFS_DATETIME_H

#include "util/result.h"

#include <stddef.h>
#include <stdint.h>

/*
 * Dates are packed as yyyymmdd (20261217), times as hhmmss (144105) and months as yyyymm
 * (202612). Packed dates sort correctly as plain numbers. 0 means "not set".
 *
 * Unless stated otherwise, dates passed in must be valid (see dt_is_valid_date).
 */

/* Buffer size for dt_format_date, with room for any uint32_t. */
#define DT_DATE_BUF_SIZE 16

uint32_t dt_pack_date(int year, int month, int day);
void dt_unpack_date(uint32_t date, int *year, int *month, int *day);
uint32_t dt_pack_time(int hour, int minute, int second);
void dt_unpack_time(uint32_t time_of_day, int *hour, int *minute, int *second);

/* Returns 1 for a real calendar date with a year from 1000 to 9999, otherwise 0. */
int dt_is_valid_date(uint32_t date);

/* Number of days in a month (1-12), or 0 for any other month. Knows leap years. */
int dt_days_in_month(int year, int month);

/* The date n days later, or earlier if n is negative. */
uint32_t dt_add_days(uint32_t date, int n);

/* Whole minutes from the first moment to the second, across midnight, month and year ends.
 * Seconds that do not fill a minute are dropped. Negative if the second is earlier. */
int32_t dt_minutes_between(uint32_t date1, uint32_t time1, uint32_t date2, uint32_t time2);

/* Writes "DD.MM.YYYY". */
void dt_format_date(uint32_t date, char *buf, size_t n);

/* Read exactly "DD.MM.YYYY" and "MM.YYYY". Anything else, or a date that does not exist,
 * gives FFS_ERR_INVALID and leaves the output unchanged. */
FfsResult dt_parse_date(const char *text, uint32_t *date);
FfsResult dt_parse_month(const char *text, uint32_t *month);

#endif
