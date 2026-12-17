/* Runs every test suite. Add a new suite in two places: its prototype and its RUN_SUITE. */
#include "test.h"

void suite_harness(void);
void suite_result(void);
void suite_strutil(void);
void suite_datetime(void);
void suite_clock(void);
void suite_log(void);
void suite_money(void);
void suite_codec(void);
void suite_recfile(void);
void suite_record(void);
void suite_store_file(void);

int main(void) {
    RUN_SUITE(suite_harness);
    RUN_SUITE(suite_result);
    RUN_SUITE(suite_strutil);
    RUN_SUITE(suite_datetime);
    RUN_SUITE(suite_clock);
    RUN_SUITE(suite_log);
    RUN_SUITE(suite_money);
    RUN_SUITE(suite_codec);
    RUN_SUITE(suite_recfile);
    RUN_SUITE(suite_record);
    RUN_SUITE(suite_store_file);
    return test_summary() == 0 ? 0 : 1;
}
