#ifndef FFS_TEST_H
#define FFS_TEST_H

#include <stddef.h>

/*
 * Tiny unit-test framework.
 *
 *   TEST(adds_numbers) { ASSERT_EQ_INT(4, 2 + 2); }
 *   void suite_math(void) { RUN_TEST(adds_numbers); }
 *
 * and in test_main.c: RUN_SUITE(suite_math);
 *
 * A failed assertion prints file:line with expected vs actual and ends that test.
 * The expected value always comes first. Use assertions only inside a TEST body.
 */

typedef void (*TestFn)(void);

#define TEST(name) static void name(void)
#define RUN_TEST(name) test_run(#name, name)
#define RUN_SUITE(fn) test_run_suite(#fn, fn)

#define TEST_CHECK(call) do { if (!(call)) { return; } } while (0)

#define ASSERT_TRUE(cond) \
    TEST_CHECK(test_check_true((cond) ? 1 : 0, #cond, __FILE__, __LINE__))
#define ASSERT_EQ_INT(expected, actual) \
    TEST_CHECK(test_check_int((expected), (actual), __FILE__, __LINE__))
#define ASSERT_EQ_STR(expected, actual) \
    TEST_CHECK(test_check_str((expected), (actual), __FILE__, __LINE__))
#define ASSERT_EQ_MEM(expected, actual, size) \
    TEST_CHECK(test_check_mem((expected), (actual), (size), __FILE__, __LINE__))

/* Used by the macros above. The checks return 1 if they pass, 0 after printing a failure. */
void test_run(const char *name, TestFn fn);
void test_run_suite(const char *name, TestFn fn);
int test_check_true(int ok, const char *text, const char *file, int line);
int test_check_int(long long expected, long long actual, const char *file, int line);
int test_check_str(const char *expected, const char *actual, const char *file, int line);
int test_check_mem(const void *expected, const void *actual, size_t size,
                   const char *file, int line);

/* Prints the "TESTS: n passed, m failed" line. Returns the number of failed tests. */
int test_summary(void);

/* Buffer size for every path handled by the helpers below. */
#define TEST_PATH_MAX 260

/* Creates an empty tests/tmp/<name>/ (wiping an old one) and puts its path, without a
 * trailing slash, in buf[TEST_PATH_MAX]. The name may hold only letters, digits, '_' and '-'.
 * Run from the project root. Returns 1 on success, 0 on failure. */
int test_tmpdir(const char *name, char *buf);

/* Removes a directory made by test_tmpdir and everything in it. Refuses any other path.
 * Returns 1 on success, 0 on failure. */
int test_rmdir(const char *path);

#endif
