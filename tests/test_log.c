#include "test.h"
#include "util/clock.h"
#include "util/log.h"

#include <stdio.h>
#include <string.h>

static size_t read_file(const char *path, char *buf, size_t n) {
    FILE *f = fopen(path, "rb");
    size_t len;

    if (f == NULL) {
        buf[0] = '\0';
        return 0;
    }
    len = fread(buf, 1, n - 1, f);
    buf[len] = '\0';
    fclose(f);
    return len;
}

TEST(appends_one_stamped_line_per_error) {
    const char *expected = "2026-12-17 14:41:05 cannot open ORD202612.DAT (2)\n"
                           "2027-01-01 00:00:09 second\n";
    char dir[TEST_PATH_MAX];
    char text[256];

    ASSERT_TRUE(test_tmpdir("log", dir));
    log_set_path("tests/tmp/log/FFS.LOG");
    clock_set_fixed(20261217, 144105);
    log_error("cannot open %s (%d)", "ORD202612.DAT", 2);
    clock_set_fixed(20270101, 9);
    log_error("second");
    clock_clear_fixed();
    log_set_path("");

    ASSERT_EQ_INT(strlen(expected), read_file("tests/tmp/log/FFS.LOG", text, sizeof(text)));
    ASSERT_EQ_STR(expected, text);
    ASSERT_TRUE(test_rmdir(dir));
}

TEST(unwritable_log_is_ignored) {
    char dir[TEST_PATH_MAX];

    ASSERT_TRUE(test_tmpdir("log", dir));
    log_set_path("tests/tmp/log/no-such-dir/FFS.LOG");
    log_error("lost %d", 1);
    log_set_path(dir); /* a directory, not a file */
    log_error("lost %d", 2);
    log_set_path("");
    ASSERT_TRUE(test_rmdir(dir));
}

TEST(empty_or_too_long_path_turns_logging_off) {
    char dir[TEST_PATH_MAX];
    char long_path[400];
    char text[16];

    ASSERT_TRUE(test_tmpdir("log", dir));
    log_set_path("tests/tmp/log/FFS.LOG");
    log_set_path("");
    log_error("off");

    memset(long_path, 'x', sizeof(long_path) - 1);
    long_path[sizeof(long_path) - 1] = '\0';
    log_set_path("tests/tmp/log/FFS.LOG");
    log_set_path(long_path);
    log_error("off");

    ASSERT_EQ_INT(0, read_file("tests/tmp/log/FFS.LOG", text, sizeof(text)));
    ASSERT_TRUE(test_rmdir(dir));
}

void suite_log(void) {
    RUN_TEST(appends_one_stamped_line_per_error);
    RUN_TEST(unwritable_log_is_ignored);
    RUN_TEST(empty_or_too_long_path_turns_logging_off);
}
