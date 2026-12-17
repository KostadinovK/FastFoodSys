#include "test.h"
#include "store/recfile.h"

#include <string.h>

#define DIR_NAME "recfile"
#define PATH "tests/tmp/recfile/TEST.DAT"
#define TEMP_PATH "tests/tmp/recfile/TEST.DA$"
#define BACKUP_PATH "tests/tmp/recfile/TEST.DA~"
#define REC 4

static char dir[TEST_PATH_MAX];

static const uint8_t *bytes(const char *text) {
    return (const uint8_t *)text;
}

static int write_raw(const void *data, size_t size) {
    FILE *f = fopen(PATH, "wb");
    size_t written;

    if (f == NULL) {
        return 0;
    }
    written = fwrite(data, 1, size, f);
    return fclose(f) == 0 && written == size;
}

/* Returns the file size, or -1 if it cannot be read. */
static long read_raw(const char *path, uint8_t *buf, size_t n) {
    FILE *f = fopen(path, "rb");
    size_t size;

    if (f == NULL) {
        return -1;
    }
    size = fread(buf, 1, n, f);
    fclose(f);
    return (long)size;
}

static FfsResult open_test(RecFile *rf) {
    return recfile_open(PATH, "FFST", REC, 0, rf);
}

/* Makes a file holding AAAA, BBBB and CCCC, and leaves it open. */
static int make_three(RecFile *rf) {
    return test_tmpdir(DIR_NAME, dir) &&
           recfile_open(PATH, "FFST", REC, 1, rf) == FFS_OK &&
           recfile_append(rf, bytes("AAAA")) == FFS_OK &&
           recfile_append(rf, bytes("BBBB")) == FFS_OK &&
           recfile_append(rf, bytes("CCCC")) == FFS_OK;
}

TEST(missing_file_is_created_only_when_allowed) {
    static const uint8_t expected[16] = {'F', 'F', 'S', 'T', 1, 0, REC, 0};
    uint8_t raw[32];
    RecFile rf;

    ASSERT_TRUE(test_tmpdir(DIR_NAME, dir));
    ASSERT_EQ_INT(FFS_ERR_NOT_FOUND, open_test(&rf));
    ASSERT_EQ_INT(-1, read_raw(PATH, raw, sizeof(raw)));

    ASSERT_EQ_INT(FFS_OK, recfile_open(PATH, "FFST", REC, 1, &rf));
    ASSERT_EQ_INT(0, recfile_count(&rf));
    recfile_close(&rf);
    recfile_close(&rf);
    ASSERT_EQ_INT(16, read_raw(PATH, raw, sizeof(raw)));
    ASSERT_EQ_MEM(expected, raw, sizeof(expected));
    ASSERT_EQ_INT(-1, read_raw(TEMP_PATH, raw, sizeof(raw)));
    ASSERT_TRUE(test_rmdir(dir));
}

TEST(create_in_a_missing_folder_fails) {
    RecFile rf;

    ASSERT_TRUE(test_tmpdir(DIR_NAME, dir));
    ASSERT_EQ_INT(FFS_ERR_IO, recfile_open("tests/tmp/recfile/NONE/TEST.DAT", "FFST", REC, 1,
                                           &rf));
    ASSERT_EQ_INT(FFS_ERR_IO, recfile_open(dir, "FFST", REC, 1, &rf)); /* a folder */
    ASSERT_TRUE(test_rmdir(dir));
}

TEST(records_survive_reopening) {
    static const uint8_t expected[28] = {
        'F', 'F', 'S', 'T', 1, 0, REC, 0, 3, 0, 0, 0, 0, 0, 0, 0,
        'A', 'A', 'A', 'A', 'x', 0, 0x1A, '\n', 'C', 'C', 'C', 'C'
    };
    static const uint8_t changed[REC] = {'x', 0, 0x1A, '\n'}; /* must not be treated as text */
    uint8_t raw[64];
    uint8_t buf[REC];
    RecFile rf;

    ASSERT_TRUE(make_three(&rf));
    ASSERT_EQ_INT(FFS_OK, recfile_write(&rf, 1, changed));
    ASSERT_EQ_INT(3, recfile_count(&rf));
    recfile_close(&rf);
    ASSERT_EQ_INT(28, read_raw(PATH, raw, sizeof(raw)));
    ASSERT_EQ_MEM(expected, raw, sizeof(expected));

    ASSERT_EQ_INT(FFS_OK, recfile_open(PATH, "FFST", REC, 1, &rf));
    ASSERT_EQ_INT(3, recfile_count(&rf));
    ASSERT_EQ_INT(FFS_OK, recfile_read(&rf, 2, buf));
    ASSERT_EQ_MEM("CCCC", buf, REC);
    ASSERT_EQ_INT(FFS_OK, recfile_read(&rf, 0, buf));
    ASSERT_EQ_MEM("AAAA", buf, REC);
    ASSERT_EQ_INT(FFS_OK, recfile_read(&rf, 1, buf));
    ASSERT_EQ_MEM(changed, buf, REC);
    ASSERT_EQ_INT(FFS_OK, recfile_append(&rf, bytes("DDDD")));
    ASSERT_EQ_INT(FFS_OK, recfile_read(&rf, 3, buf));
    ASSERT_EQ_MEM("DDDD", buf, REC);
    recfile_close(&rf);
    ASSERT_TRUE(test_rmdir(dir));
}

TEST(index_past_the_end_is_not_found) {
    uint8_t buf[REC];
    RecFile rf;

    ASSERT_TRUE(make_three(&rf));
    ASSERT_EQ_INT(FFS_ERR_NOT_FOUND, recfile_read(&rf, 3, buf));
    ASSERT_EQ_INT(FFS_ERR_NOT_FOUND, recfile_read(&rf, UINT32_MAX, buf));
    ASSERT_EQ_INT(FFS_ERR_NOT_FOUND, recfile_write(&rf, 3, bytes("XXXX")));
    recfile_close(&rf);
    ASSERT_TRUE(test_rmdir(dir));
}

TEST(damaged_files_are_refused_and_left_alone) {
    static const struct {
        size_t size;
        uint8_t data[20];
    } bad[] = {
        {0, {0}},
        {15, {'F', 'F', 'S', 'T', 1, 0, REC, 0}},
        {20, {'F', 'F', 'S', 'X', 1, 0, REC, 0, 1}},             /* magic */
        {20, {'F', 'F', 'S', 'T', 2, 0, REC, 0, 1}},             /* version */
        {20, {'F', 'F', 'S', 'T', 1, 0, REC + 1, 0, 0}},         /* record size */
        {19, {'F', 'F', 'S', 'T', 1, 0, REC, 0, 1}},             /* one byte short */
        {20, {'F', 'F', 'S', 'T', 1, 0, REC, 0, 1, 0, 0, 0x40}}  /* count * size wraps 32 bits */
    };
    uint8_t raw[32];
    RecFile rf;
    size_t i;

    ASSERT_TRUE(test_tmpdir(DIR_NAME, dir));
    for (i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) {
        ASSERT_TRUE(write_raw(bad[i].data, bad[i].size));
        ASSERT_EQ_INT(FFS_ERR_CORRUPT, recfile_open(PATH, "FFST", REC, 1, &rf));
        ASSERT_EQ_INT(bad[i].size, read_raw(PATH, raw, sizeof(raw)));
        ASSERT_EQ_MEM(bad[i].data, raw, bad[i].size);
    }
    ASSERT_TRUE(test_rmdir(dir));
}

TEST(replace_swaps_the_whole_file_and_keeps_a_backup) {
    uint8_t buf[REC];
    uint8_t raw[64];
    RecFile rf;

    ASSERT_TRUE(test_tmpdir(DIR_NAME, dir));
    ASSERT_EQ_INT(FFS_OK, recfile_replace(PATH, "FFST", REC, bytes("AAAABBBB"), 2));
    ASSERT_EQ_INT(-1, read_raw(BACKUP_PATH, raw, sizeof(raw)));
    ASSERT_EQ_INT(FFS_OK, recfile_replace(PATH, "FFST", REC, bytes("CCCC"), 1));
    ASSERT_EQ_INT(24, read_raw(BACKUP_PATH, raw, sizeof(raw)));
    ASSERT_EQ_INT(FFS_OK, recfile_replace(PATH, "FFST", REC, bytes("DDDDEEEEFFFF"), 3));
    ASSERT_EQ_INT(20, read_raw(BACKUP_PATH, raw, sizeof(raw)));
    ASSERT_EQ_INT(-1, read_raw(TEMP_PATH, raw, sizeof(raw)));

    ASSERT_EQ_INT(FFS_OK, open_test(&rf));
    ASSERT_EQ_INT(3, recfile_count(&rf));
    ASSERT_EQ_INT(FFS_OK, recfile_read(&rf, 2, buf));
    ASSERT_EQ_MEM("FFFF", buf, REC);
    recfile_close(&rf);
    ASSERT_TRUE(test_rmdir(dir));
}

/* An open file cannot be renamed on Windows, so the replace fails half-way. */
TEST(failed_replace_keeps_the_old_file) {
    uint8_t buf[REC];
    RecFile rf;

    ASSERT_TRUE(make_three(&rf));
    ASSERT_EQ_INT(FFS_ERR_IO, recfile_replace(PATH, "FFST", REC, bytes("DDDD"), 1));
    recfile_close(&rf);
    ASSERT_EQ_INT(FFS_OK, open_test(&rf));
    ASSERT_EQ_INT(3, recfile_count(&rf));
    ASSERT_EQ_INT(FFS_OK, recfile_read(&rf, 0, buf));
    ASSERT_EQ_MEM("AAAA", buf, REC);
    recfile_close(&rf);
    ASSERT_TRUE(test_rmdir(dir));
}

/* Swapping in a read-only or write-only stream makes the disk operations fail. */
TEST(failed_disk_operations_are_reported) {
    uint8_t buf[REC];
    RecFile rf;

    ASSERT_TRUE(make_three(&rf));
    fclose(rf.fp);
    rf.fp = fopen(PATH, "rb");
    ASSERT_TRUE(rf.fp != NULL);
    ASSERT_EQ_INT(FFS_ERR_IO, recfile_append(&rf, bytes("DDDD")));
    ASSERT_EQ_INT(FFS_ERR_IO, recfile_write(&rf, 0, bytes("XXXX")));
    ASSERT_EQ_INT(3, recfile_count(&rf));
    ASSERT_EQ_INT(FFS_OK, recfile_read(&rf, 0, buf)); /* still usable afterwards */
    ASSERT_EQ_MEM("AAAA", buf, REC);
    fclose(rf.fp);
    rf.fp = fopen(PATH, "ab");
    ASSERT_TRUE(rf.fp != NULL);
    ASSERT_EQ_INT(FFS_ERR_IO, recfile_read(&rf, 0, buf));
    recfile_close(&rf);

    ASSERT_EQ_INT(FFS_OK, open_test(&rf));
    ASSERT_EQ_INT(3, recfile_count(&rf));
    recfile_close(&rf);
    ASSERT_TRUE(test_rmdir(dir));
}

void suite_recfile(void) {
    RUN_TEST(missing_file_is_created_only_when_allowed);
    RUN_TEST(create_in_a_missing_folder_fails);
    RUN_TEST(records_survive_reopening);
    RUN_TEST(index_past_the_end_is_not_found);
    RUN_TEST(damaged_files_are_refused_and_left_alone);
    RUN_TEST(replace_swaps_the_whole_file_and_keeps_a_backup);
    RUN_TEST(failed_replace_keeps_the_old_file);
    RUN_TEST(failed_disk_operations_are_reported);
}
