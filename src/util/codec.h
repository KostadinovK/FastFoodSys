#ifndef FFS_CODEC_H
#define FFS_CODEC_H

#include <stddef.h>
#include <stdint.h>

/*
 * Writes and reads record fields byte by byte: little-endian, no padding, the same on every
 * compiler (DATA_STORAGE section 3). Each call works at buf[*pos] and moves *pos past the
 * field. There are no bounds checks: records have a fixed size, and the caller provides a
 * buffer of that size.
 */

void codec_put_u8(uint8_t *buf, size_t *pos, uint8_t value);
void codec_put_u16(uint8_t *buf, size_t *pos, uint16_t value);
void codec_put_u32(uint8_t *buf, size_t *pos, uint32_t value);
void codec_put_i32(uint8_t *buf, size_t *pos, int32_t value);

uint8_t codec_get_u8(const uint8_t *buf, size_t *pos);
uint16_t codec_get_u16(const uint8_t *buf, size_t *pos);
uint32_t codec_get_u32(const uint8_t *buf, size_t *pos);
int32_t codec_get_i32(const uint8_t *buf, size_t *pos);

/* Fixed string field of exactly size bytes (at least 1), including the NUL.
 * put cuts text that is too long and fills the rest with zeros.
 * get copies the field to dst, which must hold size bytes, and always NUL-terminates it. */
void codec_put_str(uint8_t *buf, size_t *pos, const char *text, size_t size);
void codec_get_str(const uint8_t *buf, size_t *pos, char *dst, size_t size);

#endif
