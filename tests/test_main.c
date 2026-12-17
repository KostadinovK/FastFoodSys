/* Runs every test suite. Add a new suite in two places: its prototype and its RUN_SUITE. */
#include "test.h"

void suite_harness(void);

int main(void) {
    RUN_SUITE(suite_harness);
    return test_summary() == 0 ? 0 : 1;
}
