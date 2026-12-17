/* Runs every test suite. Add a new suite in two places: its prototype and its RUN_SUITE. */
#include "test.h"

void suite_harness(void);
void suite_result(void);
void suite_strutil(void);
void suite_log(void);

int main(void) {
    RUN_SUITE(suite_harness);
    RUN_SUITE(suite_result);
    RUN_SUITE(suite_strutil);
    RUN_SUITE(suite_log);
    return test_summary() == 0 ? 0 : 1;
}
