#include "store/recfile.h"

#include "util/codec.h"
#include "util/strutil.h"

#include <errno.h>
#include <limits.h>
#include <string.h>

#define HEADER_SIZE 16
#define MAGIC_SIZE 4
#define COUNT_OFFSET 8
#define FILE_VERSION 1
#define PATH_SIZE 260

/* Unbuffered: every write goes to the system at once as a single block. With a buffer, a
 * write that failed could still reach the disk later, when the file is closed. */
static FILE *open_unbuffered(const char *path, const char *mode) {
    FILE *fp = fopen(path, mode);

    if (fp != NULL) {
        setvbuf(fp, NULL, _IONBF, 0);
    }
    return fp;
}

static FfsResult write_at(FILE *fp, uint64_t offset, const uint8_t *buf, size_t size) {
    clearerr(fp);
    if (offset > LONG_MAX || fseek(fp, (long)offset, SEEK_SET) != 0) {
        return FFS_ERR_IO;
    }
    if (fwrite(buf, 1, size, fp) != size || fflush(fp) != 0 || ferror(fp)) {
        return FFS_ERR_IO;
    }
    return FFS_OK;
}

static FfsResult read_at(FILE *fp, uint64_t offset, uint8_t *buf, size_t size) {
    clearerr(fp);
    if (offset > LONG_MAX || fseek(fp, (long)offset, SEEK_SET) != 0) {
        return FFS_ERR_IO;
    }
    return fread(buf, 1, size, fp) == size ? FFS_OK : FFS_ERR_IO;
}

static uint64_t record_offset(const RecFile *rf, uint32_t index) {
    return HEADER_SIZE + (uint64_t)index * rf->rec_size;
}

/* Makes the name of a helper file next to path by changing its last letter, so
 * MENU.DAT gives MENU.DA$ or MENU.DA~. */
static FfsResult sibling_path(char *out, const char *path, char last) {
    if (path[0] == '\0' || str_copy(out, PATH_SIZE, path)) {
        return FFS_ERR_IO;
    }
    out[strlen(out) - 1] = last;
    return FFS_OK;
}

/* Writes a complete file with count records to path, overwriting whatever was there. */
static FfsResult write_whole_file(const char *path, const char *magic, uint16_t rec_size,
                                  const uint8_t *records, uint32_t count) {
    uint8_t header[HEADER_SIZE] = {0};
    size_t pos = MAGIC_SIZE;
    FfsResult result;
    FILE *fp;

    memcpy(header, magic, MAGIC_SIZE);
    codec_put_u16(header, &pos, FILE_VERSION);
    codec_put_u16(header, &pos, rec_size);
    codec_put_u32(header, &pos, count);

    fp = open_unbuffered(path, "wb");
    if (fp == NULL) {
        return FFS_ERR_IO;
    }
    result = write_at(fp, 0, header, sizeof(header));
    if (result == FFS_OK && count > 0) {
        result = write_at(fp, HEADER_SIZE, records, (size_t)count * rec_size);
    }
    if (fclose(fp) != 0) {
        return FFS_ERR_IO;
    }
    return result;
}

FfsResult recfile_replace(const char *path, const char *magic, uint16_t rec_size,
                          const uint8_t *records, uint32_t count) {
    char new_path[PATH_SIZE];
    char old_path[PATH_SIZE];
    int had_file;

    if (sibling_path(new_path, path, '$') != FFS_OK ||
        sibling_path(old_path, path, '~') != FFS_OK ||
        write_whole_file(new_path, magic, rec_size, records, count) != FFS_OK) {
        return FFS_ERR_IO;
    }
    /* On Windows, rename never replaces a file, so the old one has to move out of the way. */
    if (rename(new_path, path) == 0) {
        return FFS_OK;
    }
    remove(old_path);
    had_file = rename(path, old_path) == 0;
    if (had_file && rename(new_path, path) == 0) {
        return FFS_OK;
    }
    if (had_file) {
        rename(old_path, path);
    }
    return FFS_ERR_IO;
}

/* Goes through a temporary name, so a half-made data file can never exist. */
static FfsResult create_file(const char *path, const char *magic, uint16_t rec_size) {
    char new_path[PATH_SIZE];

    if (sibling_path(new_path, path, '$') != FFS_OK ||
        write_whole_file(new_path, magic, rec_size, NULL, 0) != FFS_OK) {
        return FFS_ERR_IO;
    }
    return rename(new_path, path) == 0 ? FFS_OK : FFS_ERR_IO;
}

static FfsResult check_header(FILE *fp, const char *magic, uint16_t rec_size,
                              uint32_t *count) {
    uint8_t header[HEADER_SIZE];
    size_t pos = MAGIC_SIZE;
    long file_size;
    uint32_t found;

    if (fseek(fp, 0, SEEK_END) != 0 || (file_size = ftell(fp)) < 0) {
        return FFS_ERR_IO;
    }
    if (file_size < HEADER_SIZE) {
        return FFS_ERR_CORRUPT;
    }
    if (read_at(fp, 0, header, sizeof(header)) != FFS_OK) {
        return FFS_ERR_IO;
    }
    if (memcmp(header, magic, MAGIC_SIZE) != 0 ||
        codec_get_u16(header, &pos) != FILE_VERSION ||
        codec_get_u16(header, &pos) != rec_size) {
        return FFS_ERR_CORRUPT;
    }
    found = codec_get_u32(header, &pos);
    if ((uint64_t)file_size < HEADER_SIZE + (uint64_t)found * rec_size) {
        return FFS_ERR_CORRUPT;
    }
    *count = found;
    return FFS_OK;
}

FfsResult recfile_open(const char *path, const char *magic, uint16_t rec_size,
                       int create_if_missing, RecFile *rf) {
    FfsResult result;
    uint32_t count = 0;
    FILE *fp;

    errno = 0;
    fp = open_unbuffered(path, "r+b");
    if (fp == NULL) {
        /* Create only if the file is really missing, never because it cannot be opened. */
        if (errno != ENOENT) {
            return FFS_ERR_IO;
        }
        if (!create_if_missing) {
            return FFS_ERR_NOT_FOUND;
        }
        result = create_file(path, magic, rec_size);
        if (result != FFS_OK) {
            return result;
        }
        fp = open_unbuffered(path, "r+b");
        if (fp == NULL) {
            return FFS_ERR_IO;
        }
    }
    result = check_header(fp, magic, rec_size, &count);
    if (result != FFS_OK) {
        fclose(fp);
        return result;
    }
    rf->fp = fp;
    rf->count = count;
    rf->rec_size = rec_size;
    return FFS_OK;
}

uint32_t recfile_count(const RecFile *rf) {
    return rf->count;
}

FfsResult recfile_read(RecFile *rf, uint32_t index, uint8_t *buf) {
    if (index >= rf->count) {
        return FFS_ERR_NOT_FOUND;
    }
    return read_at(rf->fp, record_offset(rf, index), buf, rf->rec_size);
}

FfsResult recfile_write(RecFile *rf, uint32_t index, const uint8_t *buf) {
    if (index >= rf->count) {
        return FFS_ERR_NOT_FOUND;
    }
    return write_at(rf->fp, record_offset(rf, index), buf, rf->rec_size);
}

FfsResult recfile_append(RecFile *rf, const uint8_t *buf) {
    uint8_t count_field[4];
    size_t pos = 0;
    FfsResult result = write_at(rf->fp, record_offset(rf, rf->count), buf, rf->rec_size);

    if (result != FFS_OK) {
        return result;
    }
    codec_put_u32(count_field, &pos, rf->count + 1);
    result = write_at(rf->fp, COUNT_OFFSET, count_field, sizeof(count_field));
    if (result == FFS_OK) {
        rf->count++;
    }
    return result;
}

void recfile_close(RecFile *rf) {
    if (rf->fp != NULL) {
        fclose(rf->fp);
        rf->fp = NULL;
    }
}
