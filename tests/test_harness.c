/* Tests of the test framework itself. */
#include "test.h"

#include <stdio.h>

static FILE *open_in(const char *dir, const char *name, const char *mode) {
    char path[TEST_PATH_MAX];
    int n = snprintf(path, sizeof(path), "%s/%s", dir, name);

    if (n < 0 || n >= (int)sizeof(path)) {
        return NULL;
    }
    return fopen(path, mode);
}

static int write_file(const char *dir, const char *name) {
    FILE *f = open_in(dir, name, "wb");
    return f != NULL && fclose(f) == 0;
}

static int file_exists(const char *dir, const char *name) {
    FILE *f = open_in(dir, name, "rb");
    return f != NULL && fclose(f) == 0;
}

TEST(assertions_accept_equal_values) {
    const unsigned char a[3] = {1, 2, 3};
    const unsigned char b[3] = {1, 2, 3};
    const char text[] = "BURGER";

    ASSERT_TRUE(1 < 2);
    ASSERT_EQ_INT(-5, 2 - 7);
    ASSERT_EQ_INT(4294967295LL, 4294967295u);
    ASSERT_EQ_STR("BURGER", text);
    ASSERT_EQ_MEM(a, b, sizeof(a));
}

TEST(tmpdir_is_created_and_removed) {
    char dir[TEST_PATH_MAX];

    ASSERT_TRUE(test_tmpdir("harness", dir));
    ASSERT_EQ_STR("tests/tmp/harness", dir);
    ASSERT_TRUE(write_file(dir, "A.DAT"));
    ASSERT_TRUE(file_exists(dir, "A.DAT"));
    ASSERT_TRUE(test_rmdir(dir));
    ASSERT_TRUE(!write_file(dir, "B.DAT"));
    ASSERT_TRUE(!test_rmdir(dir));
}

TEST(tmpdir_starts_empty_every_time) {
    char dir[TEST_PATH_MAX];
    char nested[TEST_PATH_MAX];

    /* "harness-sub" is moved into "harness" to get a nested directory portably. */
    ASSERT_TRUE(test_tmpdir("harness", dir));
    ASSERT_TRUE(test_tmpdir("harness-sub", nested));
    ASSERT_TRUE(write_file(nested, "OLD.DAT"));
    ASSERT_EQ_INT(0, rename(nested, "tests/tmp/harness/DATA"));
    ASSERT_TRUE(file_exists(dir, "DATA/OLD.DAT"));

    ASSERT_TRUE(test_tmpdir("harness", dir));
    ASSERT_TRUE(!file_exists(dir, "DATA/OLD.DAT"));
    ASSERT_TRUE(test_rmdir(dir));
}

TEST(tmpdir_refuses_paths_outside_its_root) {
    char dir[TEST_PATH_MAX];

    ASSERT_TRUE(!test_tmpdir("", dir));
    ASSERT_TRUE(!test_tmpdir("..", dir));
    ASSERT_TRUE(!test_tmpdir("a/b", dir));
    ASSERT_TRUE(!test_rmdir("src"));
    ASSERT_TRUE(!test_rmdir("tests/tmp/"));
    ASSERT_TRUE(!test_rmdir("tests/tmp/.."));
}

void suite_harness(void) {
    RUN_TEST(assertions_accept_equal_values);
    RUN_TEST(tmpdir_is_created_and_removed);
    RUN_TEST(tmpdir_starts_empty_every_time);
    RUN_TEST(tmpdir_refuses_paths_outside_its_root);
}
