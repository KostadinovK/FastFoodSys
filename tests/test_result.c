#include "test.h"
#include "util/result.h"

#include <string.h>

TEST(every_code_has_its_own_upper_case_text) {
    int i;
    int j;

    for (i = FFS_OK; i <= FFS_ERR_LOCKED; i++) {
        const char *text = ffs_result_str((FfsResult)i);
        ASSERT_TRUE(text[0] != '\0');
        ASSERT_EQ_INT(strlen(text), strspn(text, "ABCDEFGHIJKLMNOPQRSTUVWXYZ "));
        for (j = FFS_OK; j < i; j++) {
            ASSERT_TRUE(strcmp(text, ffs_result_str((FfsResult)j)) != 0);
        }
    }
    ASSERT_EQ_STR("DISK ERROR", ffs_result_str(FFS_ERR_IO));
}

TEST(unknown_code_is_safe) {
    ASSERT_EQ_STR("UNKNOWN ERROR", ffs_result_str((FfsResult)99));
}

void suite_result(void) {
    RUN_TEST(every_code_has_its_own_upper_case_text);
    RUN_TEST(unknown_code_is_safe);
}
