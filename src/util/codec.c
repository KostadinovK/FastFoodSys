#include "util/codec.h"

#include <string.h>

void codec_put_u8(uint8_t *buf, size_t *pos, uint8_t value) {
    buf[(*pos)++] = value;
}

void codec_put_u16(uint8_t *buf, size_t *pos, uint16_t value) {
    codec_put_u8(buf, pos, (uint8_t)(value & 0xFF));
    codec_put_u8(buf, pos, (uint8_t)(value >> 8));
}

void codec_put_u32(uint8_t *buf, size_t *pos, uint32_t value) {
    codec_put_u16(buf, pos, (uint16_t)(value & 0xFFFF));
    codec_put_u16(buf, pos, (uint16_t)(value >> 16));
}

void codec_put_i32(uint8_t *buf, size_t *pos, int32_t value) {
    codec_put_u32(buf, pos, (uint32_t)value);
}

uint8_t codec_get_u8(const uint8_t *buf, size_t *pos) {
    return buf[(*pos)++];
}

uint16_t codec_get_u16(const uint8_t *buf, size_t *pos) {
    uint16_t low = codec_get_u8(buf, pos);
    uint16_t high = codec_get_u8(buf, pos);
    return (uint16_t)(low | high << 8);
}

uint32_t codec_get_u32(const uint8_t *buf, size_t *pos) {
    uint32_t low = codec_get_u16(buf, pos);
    uint32_t high = codec_get_u16(buf, pos);
    return low | high << 16;
}

int32_t codec_get_i32(const uint8_t *buf, size_t *pos) {
    uint32_t value = codec_get_u32(buf, pos);

    /* C99 leaves a plain cast of values above INT32_MAX up to the compiler. */
    if (value <= INT32_MAX) {
        return (int32_t)value;
    }
    return -(int32_t)(UINT32_MAX - value) - 1;
}

void codec_put_str(uint8_t *buf, size_t *pos, const char *text, size_t size) {
    size_t len = strlen(text);

    if (len > size - 1) {
        len = size - 1;
    }
    memset(buf + *pos, 0, size);
    memcpy(buf + *pos, text, len);
    *pos += size;
}

void codec_get_str(const uint8_t *buf, size_t *pos, char *dst, size_t size) {
    memcpy(dst, buf + *pos, size);
    dst[size - 1] = '\0';
    *pos += size;
}
