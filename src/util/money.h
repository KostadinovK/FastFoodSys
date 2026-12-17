#ifndef FFS_MONEY_H
#define FFS_MONEY_H

#include "util/result.h"

#include <stddef.h>
#include <stdint.h>

/* All amounts are whole cents. Rounding is half up. */

/* Largest amount that can be typed in: 99999.99. */
#define MONEY_INPUT_MAX 9999999

/* Buffer size that fits any amount, e.g. "-21 474 836.48". */
#define MONEY_BUF_SIZE 16

/* Writes e.g. "1 284.60", "0.05" or "-1.50". If buf is too small it becomes "", because a
 * cut-off amount would look like a different, valid one. */
void money_format(int32_t cents, char *buf, size_t n);

/* Reads an amount typed as digits, optionally followed by a point and 1 or 2 decimals.
 * Spaces around it are ignored. Anything else, or more than MONEY_INPUT_MAX, gives
 * FFS_ERR_INVALID and leaves *cents unchanged. */
FfsResult money_parse(const char *text, int32_t *cents);

/* The VAT contained in a total that already includes it. The rate is in basis points
 * (2000 = 20%). total must not be negative. */
int32_t money_vat_included(int32_t total, int32_t vat_bps);

/* Average amount per item, or 0 if count is 0. total must not be negative. */
int32_t money_avg(int32_t total, int32_t count);

/* The smallest multiple of step that is at least cents: (1401, 500) gives 1500.
 * cents must not be negative and step must be positive. */
int32_t money_next_multiple(int32_t cents, int32_t step);

#endif
