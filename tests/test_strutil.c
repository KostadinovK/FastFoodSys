#include "test.h"
#include "util/strutil.h"

#include <string.h>

TEST(copy_reports_truncation) {
    char buf[5];

    ASSERT_EQ_INT(0, str_copy(buf, sizeof(buf), ""));
    ASSERT_EQ_STR("", buf);
    ASSERT_EQ_INT(0, str_copy(buf, sizeof(buf), "Cola"));
    ASSERT_EQ_STR("Cola", buf);
    ASSERT_EQ_INT(1, str_copy(buf, sizeof(buf), "Colas"));
    ASSERT_EQ_STR("Cola", buf);
    ASSERT_EQ_INT(1, str_copy(buf, 1, "Cola"));
    ASSERT_EQ_STR("", buf);
}

TEST(pad_right_fills_or_cuts_to_width) {
    char buf[16];

    str_pad_right(buf, sizeof(buf), "", 4);
    ASSERT_EQ_STR("    ", buf);
    str_pad_right(buf, sizeof(buf), "Cola", 6);
    ASSERT_EQ_STR("Cola  ", buf);
    str_pad_right(buf, sizeof(buf), "Cola", 4);
    ASSERT_EQ_STR("Cola", buf);
    str_pad_right(buf, sizeof(buf), "Cola", 3);
    ASSERT_EQ_STR("Col", buf);
    str_pad_right(buf, sizeof(buf), "Cola", 0);
    ASSERT_EQ_STR("", buf);
}

TEST(pad_left_fills_or_cuts_to_width) {
    char buf[16];

    str_pad_left(buf, sizeof(buf), "", 4);
    ASSERT_EQ_STR("    ", buf);
    str_pad_left(buf, sizeof(buf), "2.50", 6);
    ASSERT_EQ_STR("  2.50", buf);
    str_pad_left(buf, sizeof(buf), "2.50", 4);
    ASSERT_EQ_STR("2.50", buf);
    str_pad_left(buf, sizeof(buf), "2.50", 3);
    ASSERT_EQ_STR("2.5", buf);
}

TEST(center_puts_the_odd_space_on_the_right) {
    char buf[16];

    str_center(buf, sizeof(buf), "", 3);
    ASSERT_EQ_STR("   ", buf);
    str_center(buf, sizeof(buf), "MENU", 8);
    ASSERT_EQ_STR("  MENU  ", buf);
    str_center(buf, sizeof(buf), "MENU", 7);
    ASSERT_EQ_STR(" MENU  ", buf);
    str_center(buf, sizeof(buf), "MENU", 4);
    ASSERT_EQ_STR("MENU", buf);
    str_center(buf, sizeof(buf), "MENU", 2);
    ASSERT_EQ_STR("ME", buf);
}

TEST(ellipsis_only_when_too_long) {
    char buf[32];

    str_truncate_ellipsis(buf, sizeof(buf), "", 10);
    ASSERT_EQ_STR("", buf);
    str_truncate_ellipsis(buf, sizeof(buf), "Cola", 10);
    ASSERT_EQ_STR("Cola", buf);
    str_truncate_ellipsis(buf, sizeof(buf), "Cola", 4);
    ASSERT_EQ_STR("Cola", buf);
    str_truncate_ellipsis(buf, sizeof(buf), "Cheeseburger, Cola, Apple Pie", 25);
    ASSERT_EQ_STR("Cheeseburger, Cola, Ap...", buf);
    str_truncate_ellipsis(buf, sizeof(buf), "Cheeseburger", 4);
    ASSERT_EQ_STR("C...", buf);
    str_truncate_ellipsis(buf, sizeof(buf), "Cheeseburger", 3);
    ASSERT_EQ_STR("Che", buf);
    str_truncate_ellipsis(buf, sizeof(buf), "Cheeseburger", 0);
    ASSERT_EQ_STR("", buf);
}

/* The guard bytes after the 6-byte buffer must survive every call. */
TEST(small_buffer_is_never_overrun) {
    char buf[8];

    memset(buf, '#', sizeof(buf));
    str_copy(buf, 6, "Cheeseburger");
    ASSERT_EQ_MEM("Chees\0##", buf, sizeof(buf));
    str_pad_right(buf, 6, "Cola", 20);
    ASSERT_EQ_MEM("Cola \0##", buf, sizeof(buf));
    str_pad_left(buf, 6, "Cola", 20);
    ASSERT_EQ_MEM(" Cola\0##", buf, sizeof(buf));
    str_center(buf, 6, "ABC", 20);
    ASSERT_EQ_MEM(" ABC \0##", buf, sizeof(buf));
    str_truncate_ellipsis(buf, 6, "Cheeseburger", 20);
    ASSERT_EQ_MEM("Ch...\0##", buf, sizeof(buf));
}

TEST(zero_size_buffer_is_untouched) {
    char buf[1] = {'#'};

    ASSERT_EQ_INT(1, str_copy(buf, 0, "Cola"));
    str_pad_right(buf, 0, "Cola", 4);
    str_pad_left(buf, 0, "Cola", 4);
    str_center(buf, 0, "Cola", 4);
    str_truncate_ellipsis(buf, 0, "Cola", 4);
    ASSERT_EQ_INT('#', buf[0]);
}

void suite_strutil(void) {
    RUN_TEST(copy_reports_truncation);
    RUN_TEST(pad_right_fills_or_cuts_to_width);
    RUN_TEST(pad_left_fills_or_cuts_to_width);
    RUN_TEST(center_puts_the_odd_space_on_the_right);
    RUN_TEST(ellipsis_only_when_too_long);
    RUN_TEST(small_buffer_is_never_overrun);
    RUN_TEST(zero_size_buffer_is_untouched);
}
