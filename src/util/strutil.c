#include "util/strutil.h"

#include <string.h>

#define ELLIPSIS "..."
#define ELLIPSIS_LEN 3

static size_t min_size(size_t a, size_t b) {
    return a < b ? a : b;
}

int str_copy(char *dst, size_t n, const char *src) {
    size_t len = strlen(src);
    size_t copied;

    if (n == 0) {
        return 1;
    }
    copied = min_size(len, n - 1);
    memcpy(dst, src, copied);
    dst[copied] = '\0';
    return copied < len;
}

/* Writes left spaces, the text, then spaces up to width. The caller has already made sure
 * that width < n and left + len <= width. */
static void put_padded(char *dst, const char *src, size_t len, size_t left, size_t width) {
    memset(dst, ' ', width);
    memcpy(dst + left, src, len);
    dst[width] = '\0';
}

void str_pad_right(char *dst, size_t n, const char *src, size_t width) {
    if (n == 0) {
        return;
    }
    width = min_size(width, n - 1);
    put_padded(dst, src, min_size(strlen(src), width), 0, width);
}

void str_pad_left(char *dst, size_t n, const char *src, size_t width) {
    size_t len;

    if (n == 0) {
        return;
    }
    width = min_size(width, n - 1);
    len = min_size(strlen(src), width);
    put_padded(dst, src, len, width - len, width);
}

void str_center(char *dst, size_t n, const char *src, size_t width) {
    size_t len;

    if (n == 0) {
        return;
    }
    width = min_size(width, n - 1);
    len = min_size(strlen(src), width);
    put_padded(dst, src, len, (width - len) / 2, width);
}

void str_truncate_ellipsis(char *dst, size_t n, const char *src, size_t width) {
    if (n == 0) {
        return;
    }
    width = min_size(width, n - 1);
    if (str_copy(dst, width + 1, src) && width > ELLIPSIS_LEN) {
        memcpy(dst + width - ELLIPSIS_LEN, ELLIPSIS, ELLIPSIS_LEN);
    }
}
