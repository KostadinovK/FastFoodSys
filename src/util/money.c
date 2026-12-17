#include "util/money.h"

#include "util/strutil.h"

#include <stdio.h>

/* Intermediate values use int64_t, so no product of two int32_t values can overflow. */

static int64_t divide_half_up(int64_t value, int64_t divisor) {
    return (2 * value + divisor) / (2 * divisor);
}

static int is_digit(char c) {
    return c >= '0' && c <= '9';
}

void money_format(int32_t cents, char *buf, size_t n) {
    const char *sign = cents < 0 ? "-" : "";
    int64_t amount = cents < 0 ? -(int64_t)cents : cents;
    int millions = (int)(amount / 100000000);
    int thousands = (int)(amount / 100000 % 1000);
    int units = (int)(amount / 100 % 1000);
    int fraction = (int)(amount % 100);
    char text[48];

    if (millions > 0) {
        snprintf(text, sizeof(text), "%s%d %03d %03d.%02d",
                 sign, millions, thousands, units, fraction);
    } else if (thousands > 0) {
        snprintf(text, sizeof(text), "%s%d %03d.%02d", sign, thousands, units, fraction);
    } else {
        snprintf(text, sizeof(text), "%s%d.%02d", sign, units, fraction);
    }
    if (str_copy(buf, n, text) && n > 0) {
        buf[0] = '\0';
    }
}

FfsResult money_parse(const char *text, int32_t *cents) {
    const char *p = text;
    int32_t value = 0;
    int decimals = 0;

    while (*p == ' ') {
        p++;
    }
    if (!is_digit(*p)) {
        return FFS_ERR_INVALID;
    }
    for (; is_digit(*p); p++) {
        value = value * 10 + (*p - '0');
        if (value > MONEY_INPUT_MAX / 100) {
            return FFS_ERR_INVALID;
        }
    }
    if (*p == '.') {
        for (p++; is_digit(*p) && decimals < 2; p++) {
            value = value * 10 + (*p - '0');
            decimals++;
        }
        if (decimals == 0) {
            return FFS_ERR_INVALID;
        }
    }
    for (; decimals < 2; decimals++) {
        value *= 10;
    }
    while (*p == ' ') {
        p++;
    }
    if (*p != '\0') {
        return FFS_ERR_INVALID;
    }
    *cents = value;
    return FFS_OK;
}

int32_t money_vat_included(int32_t total, int32_t vat_bps) {
    return (int32_t)divide_half_up((int64_t)total * vat_bps, (int64_t)10000 + vat_bps);
}

int32_t money_avg(int32_t total, int32_t count) {
    if (count == 0) {
        return 0;
    }
    return (int32_t)divide_half_up(total, count);
}

int32_t money_next_multiple(int32_t cents, int32_t step) {
    int32_t remainder = cents % step;
    return remainder == 0 ? cents : cents - remainder + step;
}
