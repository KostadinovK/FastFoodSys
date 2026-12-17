#include "test.h"
#include "util/clock.h"
#include "util/datetime.h"

TEST(fixed_clock_stands_still) {
    uint32_t date = 0;
    uint32_t time_of_day = 0;
    int i;

    clock_set_fixed(20261217, 144100);
    for (i = 0; i < 3; i++) {
        clock_now(&date, &time_of_day);
        ASSERT_EQ_INT(20261217, date);
        ASSERT_EQ_INT(144100, time_of_day);
    }
    clock_set_fixed(20261218, 0);
    clock_now(&date, &time_of_day);
    ASSERT_EQ_INT(20261218, date);
    ASSERT_EQ_INT(0, time_of_day);
    clock_clear_fixed();
}

TEST(real_clock_returns_after_clear) {
    uint32_t date = 0;
    uint32_t time_of_day = 999999;

    clock_set_fixed(19900101, 0);
    clock_clear_fixed();
    clock_now(&date, &time_of_day);
    ASSERT_TRUE(dt_is_valid_date(date));
    ASSERT_TRUE(date > 20260101);
    ASSERT_TRUE(time_of_day <= 235960); /* 60: a leap second */
}

void suite_clock(void) {
    RUN_TEST(fixed_clock_stands_still);
    RUN_TEST(real_clock_returns_after_clear);
}
