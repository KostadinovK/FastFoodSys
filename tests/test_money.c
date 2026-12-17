#include "test.h"
#include "util/money.h"

#include <string.h>

static const char *format(int32_t cents) {
    static char buf[MONEY_BUF_SIZE];
    money_format(cents, buf, sizeof(buf));
    return buf;
}

/* Returns the parsed amount, or -1 if the text is rejected with *cents left unchanged. */
static int32_t parse(const char *text) {
    int32_t cents = -77;
    FfsResult r = money_parse(text, &cents);

    if (r == FFS_OK) {
        return cents;
    }
    return r == FFS_ERR_INVALID && cents == -77 ? -1 : -2;
}

TEST(format_groups_thousands) {
    ASSERT_EQ_STR("0.00", format(0));
    ASSERT_EQ_STR("0.05", format(5));
    ASSERT_EQ_STR("14.00", format(1400));
    ASSERT_EQ_STR("999.99", format(99999));
    ASSERT_EQ_STR("1 000.00", format(100000));
    ASSERT_EQ_STR("1 284.60", format(128460));
    ASSERT_EQ_STR("999 999.99", format(99999999));
    ASSERT_EQ_STR("1 000 000.00", format(100000000));
}

TEST(format_handles_negative_and_extreme_values) {
    ASSERT_EQ_STR("-0.05", format(-5));
    ASSERT_EQ_STR("-1.50", format(-150));
    ASSERT_EQ_STR("-1 284.60", format(-128460));
    ASSERT_EQ_STR("21 474 836.47", format(INT32_MAX));
    ASSERT_EQ_STR("-21 474 836.48", format(INT32_MIN));
}

TEST(format_never_shows_a_cut_off_amount) {
    char buf[8];

    memset(buf, '#', sizeof(buf));
    money_format(128460, buf, 5);
    ASSERT_EQ_STR("", buf);
    ASSERT_EQ_INT('#', buf[5]);
    money_format(1400, buf, 6);
    ASSERT_EQ_STR("14.00", buf);
    buf[0] = '#';
    money_format(1400, buf, 0);
    ASSERT_EQ_INT('#', buf[0]);
}

TEST(parse_accepts_valid_amounts) {
    ASSERT_EQ_INT(2000, parse("20"));
    ASSERT_EQ_INT(2050, parse("20.5"));
    ASSERT_EQ_INT(2050, parse("20.50"));
    ASSERT_EQ_INT(2050, parse(" 20.50 "));
    ASSERT_EQ_INT(2005, parse("20.05"));
    ASSERT_EQ_INT(0, parse("0"));
    ASSERT_EQ_INT(5, parse("0.05"));
    ASSERT_EQ_INT(700, parse("007"));
    ASSERT_EQ_INT(9999999, parse("99999.99"));
}

TEST(parse_rejects_everything_else) {
    static const char *const bad[] = {
        "", " ", "abc", "-1", "+1", "20.555", "1,5", "20.", ".5", ".", "1.2.3",
        "20 50", "20x", "20.5x", "1e3", "0x10", "100000", "100000.00", "4294967297",
        "99999999999999999999"
    };
    size_t i;

    for (i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) {
        ASSERT_EQ_INT(-1, parse(bad[i]));
    }
}

TEST(vat_is_rounded_half_up) {
    ASSERT_EQ_INT(233, money_vat_included(1400, 2000));
    ASSERT_EQ_INT(21410, money_vat_included(128460, 2000));
    ASSERT_EQ_INT(1, money_vat_included(6, 2000));
    ASSERT_EQ_INT(0, money_vat_included(2, 2000)); /* 0.33 */
    ASSERT_EQ_INT(1, money_vat_included(3, 2000)); /* 0.5 */
    ASSERT_EQ_INT(1, money_vat_included(8, 2000)); /* 1.33 */
    ASSERT_EQ_INT(2, money_vat_included(9, 2000)); /* 1.5 */
    ASSERT_EQ_INT(0, money_vat_included(0, 2000));
    ASSERT_EQ_INT(0, money_vat_included(1400, 0));
    ASSERT_EQ_INT(357913941, money_vat_included(INT32_MAX, 2000));
}

TEST(average_is_rounded_half_up) {
    ASSERT_EQ_INT(905, money_avg(128460, 142)); /* 904.65 */
    ASSERT_EQ_INT(3, money_avg(10, 4));         /* 2.5 */
    ASSERT_EQ_INT(3, money_avg(10, 3));         /* 3.33 */
    ASSERT_EQ_INT(0, money_avg(0, 5));
    ASSERT_EQ_INT(0, money_avg(1000, 0));
    ASSERT_EQ_INT(INT32_MAX, money_avg(INT32_MAX, 1));
}

TEST(next_multiple_rounds_up_to_the_note) {
    ASSERT_EQ_INT(1500, money_next_multiple(1401, 100));
    ASSERT_EQ_INT(1500, money_next_multiple(1401, 500));
    ASSERT_EQ_INT(2000, money_next_multiple(1401, 1000));
    ASSERT_EQ_INT(1500, money_next_multiple(1500, 500));
    ASSERT_EQ_INT(500, money_next_multiple(1, 500));
    ASSERT_EQ_INT(0, money_next_multiple(0, 500));
}

void suite_money(void) {
    RUN_TEST(format_groups_thousands);
    RUN_TEST(format_handles_negative_and_extreme_values);
    RUN_TEST(format_never_shows_a_cut_off_amount);
    RUN_TEST(parse_accepts_valid_amounts);
    RUN_TEST(parse_rejects_everything_else);
    RUN_TEST(vat_is_rounded_half_up);
    RUN_TEST(average_is_rounded_half_up);
    RUN_TEST(next_multiple_rounds_up_to_the_note);
}
