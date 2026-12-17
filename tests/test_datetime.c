#include "test.h"
#include "util/datetime.h"

TEST(pack_and_unpack) {
    int a;
    int b;
    int c;

    ASSERT_EQ_INT(20261217, dt_pack_date(2026, 12, 17));
    dt_unpack_date(20261217, &a, &b, &c);
    ASSERT_EQ_INT(2026, a);
    ASSERT_EQ_INT(12, b);
    ASSERT_EQ_INT(17, c);

    ASSERT_EQ_INT(144105, dt_pack_time(14, 41, 5));
    ASSERT_EQ_INT(5, dt_pack_time(0, 0, 5));
    dt_unpack_time(144105, &a, &b, &c);
    ASSERT_EQ_INT(14, a);
    ASSERT_EQ_INT(41, b);
    ASSERT_EQ_INT(5, c);
}

TEST(valid_dates) {
    ASSERT_TRUE(dt_is_valid_date(20261217));
    ASSERT_TRUE(dt_is_valid_date(20261231));
    ASSERT_TRUE(dt_is_valid_date(20280229));
    ASSERT_TRUE(dt_is_valid_date(20000229));
    ASSERT_TRUE(!dt_is_valid_date(20260230));
    ASSERT_TRUE(!dt_is_valid_date(20250229));
    ASSERT_TRUE(!dt_is_valid_date(21000229));
    ASSERT_TRUE(!dt_is_valid_date(20260431));
    ASSERT_TRUE(!dt_is_valid_date(20261301));
    ASSERT_TRUE(!dt_is_valid_date(20260001));
    ASSERT_TRUE(!dt_is_valid_date(20261200));
    ASSERT_TRUE(!dt_is_valid_date(0));
    ASSERT_TRUE(!dt_is_valid_date(9990101));
    ASSERT_TRUE(!dt_is_valid_date(UINT32_MAX));
}

TEST(days_in_month) {
    ASSERT_EQ_INT(31, dt_days_in_month(2026, 1));
    ASSERT_EQ_INT(30, dt_days_in_month(2026, 4));
    ASSERT_EQ_INT(28, dt_days_in_month(2026, 2));
    ASSERT_EQ_INT(29, dt_days_in_month(2028, 2));
    ASSERT_EQ_INT(28, dt_days_in_month(2100, 2));
    ASSERT_EQ_INT(0, dt_days_in_month(2026, 0));
    ASSERT_EQ_INT(0, dt_days_in_month(2026, 13));
}

TEST(add_days_crosses_month_and_year_ends) {
    ASSERT_EQ_INT(20261217, dt_add_days(20261217, 0));
    ASSERT_EQ_INT(20270101, dt_add_days(20261231, 1));
    ASSERT_EQ_INT(20261231, dt_add_days(20270101, -1));
    ASSERT_EQ_INT(20270228, dt_add_days(20270301, -1));
    ASSERT_EQ_INT(20280229, dt_add_days(20280228, 1));
    ASSERT_EQ_INT(20280301, dt_add_days(20280229, 1));
    ASSERT_EQ_INT(20271217, dt_add_days(20261217, 365));
    ASSERT_EQ_INT(20261217, dt_add_days(20271217, -365));
}

/* Adding days and counting minutes use different arithmetic, so each checks the other.
 * 1461 days is a full leap-year cycle. */
TEST(add_days_agrees_with_minutes_between) {
    int n;

    for (n = -1461; n <= 1461; n++) {
        uint32_t date = dt_add_days(20261217, n);
        ASSERT_TRUE(dt_is_valid_date(date));
        ASSERT_EQ_INT(n * 1440, dt_minutes_between(20261217, 120000, date, 120000));
    }
}

TEST(minutes_between) {
    ASSERT_EQ_INT(10, dt_minutes_between(20261217, 235500, 20261218, 500));
    ASSERT_EQ_INT(10, dt_minutes_between(20261231, 235500, 20270101, 500));
    ASSERT_EQ_INT(0, dt_minutes_between(20261217, 144100, 20261217, 144159));
    ASSERT_EQ_INT(1, dt_minutes_between(20261217, 144159, 20261217, 144259));
    ASSERT_EQ_INT(61, dt_minutes_between(20261217, 135900, 20261217, 150000));
    ASSERT_EQ_INT(-10, dt_minutes_between(20261218, 500, 20261217, 235500));
}

TEST(format_date) {
    char buf[DT_DATE_BUF_SIZE];

    dt_format_date(20261217, buf, sizeof(buf));
    ASSERT_EQ_STR("17.12.2026", buf);
    dt_format_date(20260105, buf, sizeof(buf));
    ASSERT_EQ_STR("05.01.2026", buf);
}

TEST(parse_date) {
    static const char *const bad[] = {
        "", "32.12.2026", "29.02.2025", "00.12.2026", "17.13.2026", "17.12.26", "7.12.2026",
        "17-12-2026", "17.12.2026 ", " 17.12.2026", "17.12.20266", "1a.12.2026", "17.12.0000",
        "20261217"
    };
    uint32_t date = 0;
    size_t i;

    ASSERT_EQ_INT(FFS_OK, dt_parse_date("17.12.2026", &date));
    ASSERT_EQ_INT(20261217, date);
    ASSERT_EQ_INT(FFS_OK, dt_parse_date("29.02.2028", &date));
    ASSERT_EQ_INT(20280229, date);
    for (i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) {
        ASSERT_EQ_INT(FFS_ERR_INVALID, dt_parse_date(bad[i], &date));
        ASSERT_EQ_INT(20280229, date);
    }
}

TEST(parse_month) {
    static const char *const bad[] = {"", "13.2026", "00.2026", "1.2026", "12.26", "12/2026",
                                      "17.12.2026", "12.0000"};
    uint32_t month = 0;
    size_t i;

    ASSERT_EQ_INT(FFS_OK, dt_parse_month("12.2026", &month));
    ASSERT_EQ_INT(202612, month);
    for (i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) {
        ASSERT_EQ_INT(FFS_ERR_INVALID, dt_parse_month(bad[i], &month));
        ASSERT_EQ_INT(202612, month);
    }
}

void suite_datetime(void) {
    RUN_TEST(pack_and_unpack);
    RUN_TEST(valid_dates);
    RUN_TEST(days_in_month);
    RUN_TEST(add_days_crosses_month_and_year_ends);
    RUN_TEST(add_days_agrees_with_minutes_between);
    RUN_TEST(minutes_between);
    RUN_TEST(format_date);
    RUN_TEST(parse_date);
    RUN_TEST(parse_month);
}
