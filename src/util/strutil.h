#ifndef FFS_STRUTIL_H
#define FFS_STRUTIL_H

#include <stddef.h>

/*
 * Safe string helpers for single-byte text (one char = one screen column).
 *
 * dst is a buffer of n bytes. It is always NUL-terminated and never overrun; if n is 0
 * nothing is written. dst and src must not overlap. A width that does not fit in dst is
 * reduced to n - 1.
 */

/* Copies src. Returns 1 if it had to be cut to fit, 0 if it was copied whole. */
int str_copy(char *dst, size_t n, const char *src);

/* Make the text exactly width columns: spaces are added, or the end is cut off.
 * str_pad_right adds them after the text, str_pad_left before it (right-aligned), and
 * str_center on both sides, with an odd one out on the right. */
void str_pad_right(char *dst, size_t n, const char *src, size_t width);
void str_pad_left(char *dst, size_t n, const char *src, size_t width);
void str_center(char *dst, size_t n, const char *src, size_t width);

/* Copies src unchanged if it fits in width columns. Otherwise cuts it to width columns
 * ending in "..." (or just cuts it if width is 3 or less). Never pads. */
void str_truncate_ellipsis(char *dst, size_t n, const char *src, size_t width);

#endif
