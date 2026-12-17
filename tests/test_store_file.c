#include "test.h"
#include "core/menu_seed.h"
#include "store/recfile.h"
#include "store/record.h"
#include "store/store.h"

#include <string.h>

#define DIR_NAME "store"
#define MENU_PATH "tests/tmp/store/MENU.DAT"

static char dir[TEST_PATH_MAX];
static Store store;
static MenuItem menu[FFS_MAX_MENU_ITEMS];

static FfsResult reopen(void) {
    store.close(&store);
    return store.open(&store, dir);
}

static int open_fresh(void) {
    return test_tmpdir(DIR_NAME, dir) && store_file_create(&store) == FFS_OK &&
           store.open(&store, dir) == FFS_OK;
}

static int write_text(const char *path, const char *text) {
    FILE *f = fopen(path, "wb");
    int ok;

    if (f == NULL) {
        return 0;
    }
    ok = fputs(text, f) >= 0;
    return fclose(f) == 0 && ok;
}

static int same_item(const MenuItem *a, const MenuItem *b) {
    return a->id == b->id && a->category == b->category && a->active == b->active &&
           a->price == b->price && strcmp(a->name, b->name) == 0;
}

/* The table of FUNCTIONAL_SPEC section 2, typed in again to catch a slip in the seed. */
TEST(first_run_creates_the_menu_of_the_spec) {
    static const MenuItem spec[14] = {
        {101, 1, 1, 450, "Classic Burger"},      {102, 1, 1, 500, "Cheeseburger"},
        {103, 1, 1, 690, "Double Bacon Burger"}, {104, 1, 1, 520, "Crispy Chicken Burger"},
        {105, 1, 1, 480, "Veggie Burger"},       {201, 2, 1, 180, "Cola"},
        {202, 2, 1, 180, "Orange Soda"},         {203, 2, 1, 200, "Lemonade"},
        {204, 2, 1, 320, "Vanilla Milkshake"},   {205, 2, 1, 150, "Coffee"},
        {301, 3, 1, 220, "Apple Pie"},           {302, 3, 1, 280, "Ice Cream Sundae"},
        {303, 3, 1, 250, "Chocolate Brownie"},   {304, 3, 1, 160, "Glazed Donut"}
    };
    int count = 0;
    int i;

    ASSERT_TRUE(open_fresh());
    ASSERT_EQ_INT(FFS_OK, reopen());
    ASSERT_EQ_INT(FFS_OK, store.menu_load(&store, menu, FFS_MAX_MENU_ITEMS, &count));
    ASSERT_EQ_INT(14, count);
    for (i = 0; i < count; i++) {
        ASSERT_EQ_STR(spec[i].name, menu[i].name);
        ASSERT_TRUE(same_item(&spec[i], &menu[i]));
    }
    store.close(&store);
    ASSERT_TRUE(test_rmdir(dir));
}

TEST(existing_menu_is_never_reseeded) {
    static const MenuItem own[2] = {
        {101, CAT_BURGER, 1, 999, "House Burger"}, {205, CAT_DRINK, 0, 150, "Coffee"}
    };
    int count = 0;

    ASSERT_TRUE(open_fresh());
    ASSERT_EQ_INT(FFS_OK, store.menu_save_all(&store, own, 2));
    ASSERT_EQ_INT(FFS_OK, reopen());
    ASSERT_EQ_INT(FFS_OK, store.menu_load(&store, menu, FFS_MAX_MENU_ITEMS, &count));
    ASSERT_EQ_INT(2, count);
    ASSERT_TRUE(same_item(&own[0], &menu[0]));
    ASSERT_TRUE(same_item(&own[1], &menu[1])); /* inactive items are loaded too */
    store.close(&store);
    ASSERT_TRUE(test_rmdir(dir));
}

TEST(menu_holds_at_most_64_items) {
    MenuItem many[FFS_MAX_MENU_ITEMS + 1];
    uint8_t record[MENU_REC_SIZE];
    const MenuItem *seed;
    RecFile rf;
    int count = 0;
    int i;

    ASSERT_TRUE(open_fresh());
    seed = menu_seed_items(&count);
    for (i = 0; i <= FFS_MAX_MENU_ITEMS; i++) {
        many[i] = seed[0];
        many[i].id = (uint16_t)(100 + i);
    }
    ASSERT_EQ_INT(FFS_ERR_FULL, store.menu_save_all(&store, many, 65));
    ASSERT_EQ_INT(FFS_OK, store.menu_save_all(&store, many, 64));
    ASSERT_EQ_INT(FFS_OK, store.menu_load(&store, menu, FFS_MAX_MENU_ITEMS, &count));
    ASSERT_EQ_INT(64, count);
    ASSERT_EQ_INT(163, menu[63].id);
    ASSERT_EQ_INT(FFS_ERR_FULL, store.menu_load(&store, menu, 63, &count));

    ASSERT_EQ_INT(FFS_OK, recfile_open(MENU_PATH, "FFSM", MENU_REC_SIZE, 0, &rf));
    menu_encode(&many[64], record);
    ASSERT_EQ_INT(FFS_OK, recfile_append(&rf, record));
    recfile_close(&rf);
    ASSERT_EQ_INT(FFS_ERR_FULL, store.menu_load(&store, menu, FFS_MAX_MENU_ITEMS, &count));
    store.close(&store);
    ASSERT_TRUE(test_rmdir(dir));
}

TEST(bad_menu_is_not_saved) {
    static const MenuItem bad[2] = {
        {101, CAT_BURGER, 1, 450, "Classic Burger"}, {102, CAT_BURGER, 1, -5, "Cheeseburger"}
    };
    int count = 0;

    ASSERT_TRUE(open_fresh());
    ASSERT_EQ_INT(FFS_ERR_INVALID, store.menu_save_all(&store, bad, 2));
    ASSERT_EQ_INT(FFS_ERR_INVALID, store.menu_save_all(&store, bad, 0));
    ASSERT_EQ_INT(FFS_OK, store.menu_load(&store, menu, FFS_MAX_MENU_ITEMS, &count));
    ASSERT_EQ_INT(14, count);
    store.close(&store);
    ASSERT_TRUE(test_rmdir(dir));
}

TEST(open_reports_a_damaged_menu_or_missing_folder) {
    uint8_t record[MENU_REC_SIZE] = {0};
    int count = 0;

    ASSERT_TRUE(test_tmpdir(DIR_NAME, dir));
    ASSERT_EQ_INT(FFS_OK, store_file_create(&store));
    ASSERT_EQ_INT(FFS_ERR_IO, store.open(&store, "tests/tmp/store/NONE"));

    ASSERT_TRUE(write_text(MENU_PATH, "not a menu file, but long enough"));
    ASSERT_EQ_INT(FFS_ERR_CORRUPT, store.open(&store, dir));

    ASSERT_EQ_INT(FFS_OK, recfile_replace(MENU_PATH, "FFSM", MENU_REC_SIZE, record, 1));
    ASSERT_EQ_INT(FFS_OK, store.open(&store, dir));
    ASSERT_EQ_INT(FFS_ERR_CORRUPT, store.menu_load(&store, menu, FFS_MAX_MENU_ITEMS, &count));
    store.close(&store);
    ASSERT_TRUE(test_rmdir(dir));
}

void suite_store_file(void) {
    RUN_TEST(first_run_creates_the_menu_of_the_spec);
    RUN_TEST(existing_menu_is_never_reseeded);
    RUN_TEST(menu_holds_at_most_64_items);
    RUN_TEST(bad_menu_is_not_saved);
    RUN_TEST(open_reports_a_damaged_menu_or_missing_folder);
}
