#include "test.h"

#include <stdio.h>
#include <string.h>

static const char *current_suite = "";
static const char *current_test = "";
static int current_failed;
static int passed_count;
static int failed_count;

static void print_failure_start(const char *file, int line) {
    current_failed = 1;
    printf("%s:%d: FAIL %s/%s: ", file, line, current_suite, current_test);
}

static void print_failure_end(void) {
    printf("\n");
    fflush(stdout);
}

static void print_string(const char *s) {
    if (s == NULL) {
        printf("NULL");
    } else {
        printf("\"%s\"", s);
    }
}

void test_run(const char *name, TestFn fn) {
    current_test = name;
    current_failed = 0;
    fn();
    if (current_failed) {
        failed_count++;
    } else {
        passed_count++;
    }
}

void test_run_suite(const char *name, TestFn fn) {
    current_suite = name;
    fn();
}

int test_check_true(int ok, const char *text, const char *file, int line) {
    if (ok) {
        return 1;
    }
    print_failure_start(file, line);
    printf("expected true, got false: %s", text);
    print_failure_end();
    return 0;
}

int test_check_int(long long expected, long long actual, const char *file, int line) {
    if (expected == actual) {
        return 1;
    }
    print_failure_start(file, line);
    printf("expected %lld, got %lld", expected, actual);
    print_failure_end();
    return 0;
}

int test_check_str(const char *expected, const char *actual, const char *file, int line) {
    if (expected == actual) {
        return 1;
    }
    if (expected != NULL && actual != NULL && strcmp(expected, actual) == 0) {
        return 1;
    }
    print_failure_start(file, line);
    printf("expected ");
    print_string(expected);
    printf(", got ");
    print_string(actual);
    print_failure_end();
    return 0;
}

int test_check_mem(const void *expected, const void *actual, size_t size,
                   const char *file, int line) {
    const unsigned char *e = expected;
    const unsigned char *a = actual;
    size_t i;

    for (i = 0; i < size; i++) {
        if (e[i] != a[i]) {
            print_failure_start(file, line);
            printf("byte %lu of %lu: expected 0x%02X, got 0x%02X",
                   (unsigned long)i, (unsigned long)size, (unsigned)e[i], (unsigned)a[i]);
            print_failure_end();
            return 0;
        }
    }
    return 1;
}

int test_summary(void) {
    printf("TESTS: %d passed, %d failed\n", passed_count, failed_count);
    return failed_count;
}
