#include "test.h"
#include "util/codec.h"

#include <string.h>

TEST(integers_are_little_endian_without_padding) {
    static const uint8_t expected[11] = {
        0xAB, 0x34, 0x12, 0x78, 0x56, 0x34, 0x12, 0xFF, 0xFF, 0xFF, 0xFF
    };
    uint8_t buf[11];
    size_t pos = 0;

    codec_put_u8(buf, &pos, 0xAB);
    ASSERT_EQ_INT(1, pos);
    codec_put_u16(buf, &pos, 0x1234);
    ASSERT_EQ_INT(3, pos);
    codec_put_u32(buf, &pos, 0x12345678);
    ASSERT_EQ_INT(7, pos);
    codec_put_i32(buf, &pos, -1);
    ASSERT_EQ_INT(11, pos);
    ASSERT_EQ_MEM(expected, buf, sizeof(expected));

    pos = 0;
    ASSERT_EQ_INT(0xAB, codec_get_u8(buf, &pos));
    ASSERT_EQ_INT(0x1234, codec_get_u16(buf, &pos));
    ASSERT_EQ_INT(0x12345678, codec_get_u32(buf, &pos));
    ASSERT_EQ_INT(-1, codec_get_i32(buf, &pos));
    ASSERT_EQ_INT(11, pos);
}

TEST(extreme_integers_round_trip) {
    static const int32_t values[] = {INT32_MIN, INT32_MIN + 1, -1400, -1, 0, 1, INT32_MAX};
    uint8_t buf[8];
    size_t pos;
    size_t i;

    for (i = 0; i < sizeof(values) / sizeof(values[0]); i++) {
        pos = 0;
        codec_put_i32(buf, &pos, values[i]);
        pos = 0;
        ASSERT_EQ_INT(values[i], codec_get_i32(buf, &pos));
    }
    pos = 0;
    codec_put_u32(buf, &pos, UINT32_MAX);
    codec_put_u16(buf, &pos, UINT16_MAX);
    codec_put_u8(buf, &pos, UINT8_MAX);
    pos = 0;
    ASSERT_EQ_INT(UINT32_MAX, codec_get_u32(buf, &pos));
    ASSERT_EQ_INT(UINT16_MAX, codec_get_u16(buf, &pos));
    ASSERT_EQ_INT(UINT8_MAX, codec_get_u8(buf, &pos));
}

TEST(string_field_is_zero_filled) {
    static const uint8_t expected[26] = {'#', 'C', 'o', 'l', 'a', [25] = '#'};
    uint8_t buf[26];
    char text[24];
    size_t pos = 1;

    memset(buf, '#', sizeof(buf));
    codec_put_str(buf, &pos, "Cola", 24);
    ASSERT_EQ_INT(25, pos);
    ASSERT_EQ_MEM(expected, buf, sizeof(expected));

    pos = 1;
    memset(text, '#', sizeof(text));
    codec_get_str(buf, &pos, text, 24);
    ASSERT_EQ_INT(25, pos);
    ASSERT_EQ_STR("Cola", text);
}

TEST(long_string_is_cut_and_stays_terminated) {
    uint8_t buf[6];
    size_t pos = 0;

    memset(buf, '#', sizeof(buf));
    codec_put_str(buf, &pos, "Cheeseburger", 5);
    ASSERT_EQ_INT(5, pos);
    ASSERT_EQ_MEM("Chee\0#", buf, sizeof(buf));
    pos = 0;
    codec_put_str(buf, &pos, "Cola", 5);
    ASSERT_EQ_MEM("Cola\0#", buf, sizeof(buf));
}

TEST(damaged_string_without_nul_is_terminated) {
    static const uint8_t buf[4] = {'C', 'o', 'l', 'a'};
    char text[5] = "####";
    size_t pos = 0;

    codec_get_str(buf, &pos, text, 4);
    ASSERT_EQ_INT(4, pos);
    ASSERT_EQ_STR("Col", text);
}

void suite_codec(void) {
    RUN_TEST(integers_are_little_endian_without_padding);
    RUN_TEST(extreme_integers_round_trip);
    RUN_TEST(string_field_is_zero_filled);
    RUN_TEST(long_string_is_cut_and_stays_terminated);
    RUN_TEST(damaged_string_without_nul_is_terminated);
}
