#include "test.h"
#include "core/menu_seed.h"
#include "store/record.h"

#include <string.h>

TEST(menu_item_102_has_the_documented_bytes) {
    static const uint8_t expected[MENU_REC_SIZE] = {
        0x66, 0x00, 0x01, 0x01, 0xF4, 0x01, 0x00, 0x00,
        'C', 'h', 'e', 'e', 's', 'e', 'b', 'u', 'r', 'g', 'e', 'r'
    };
    uint8_t buf[MENU_REC_SIZE + 1];
    const MenuItem *seed;
    int count;

    seed = menu_seed_items(&count);
    memset(buf, '#', sizeof(buf));
    menu_encode(&seed[1], buf);
    ASSERT_EQ_MEM(expected, buf, MENU_REC_SIZE);
    ASSERT_EQ_INT('#', buf[MENU_REC_SIZE]);
}

TEST(menu_item_round_trips) {
    const MenuItem item = {304, CAT_DESSERT, 0, FFS_MAX_PRICE, "12345678901234567890123"};
    MenuItem back;
    uint8_t buf[MENU_REC_SIZE];

    menu_encode(&item, buf);
    ASSERT_EQ_INT(FFS_OK, menu_decode(buf, &back));
    ASSERT_EQ_INT(304, back.id);
    ASSERT_EQ_INT(CAT_DESSERT, back.category);
    ASSERT_EQ_INT(0, back.active);
    ASSERT_EQ_INT(FFS_MAX_PRICE, back.price);
    ASSERT_EQ_STR("12345678901234567890123", back.name);
}

TEST(damaged_menu_records_are_refused) {
    static const MenuItem bad[] = {
        {101, 0, 1, 450, "Burger"},
        {101, 4, 1, 450, "Burger"},
        {101, CAT_BURGER, 2, 450, "Burger"},
        {101, CAT_BURGER, 1, 0, "Burger"},
        {101, CAT_BURGER, 1, -450, "Burger"},
        {101, CAT_BURGER, 1, FFS_MAX_PRICE + 1, "Burger"},
        {101, CAT_BURGER, 1, 450, ""}
    };
    uint8_t buf[MENU_REC_SIZE];
    MenuItem item;
    size_t i;

    item.id = 7;
    for (i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) {
        menu_encode(&bad[i], buf);
        ASSERT_EQ_INT(FFS_ERR_CORRUPT, menu_decode(buf, &item));
        ASSERT_EQ_INT(7, item.id);
    }
}

void suite_record(void) {
    RUN_TEST(menu_item_102_has_the_documented_bytes);
    RUN_TEST(menu_item_round_trips);
    RUN_TEST(damaged_menu_records_are_refused);
}
