#ifndef FFS_RECFILE_H
#define FFS_RECFILE_H

#include "util/result.h"

#include <stdint.h>
#include <stdio.h>

/*
 * A file of fixed-size records behind a 16-byte header (DATA_STORAGE sections 4.1 and 5).
 * It knows nothing about what the records contain: callers pass encoded bytes.
 *
 * Every function that fails returns FFS_ERR_IO for a disk error, plus the codes listed.
 */

typedef struct {
    FILE *fp;          /* private to recfile.c */
    uint32_t count;
    uint16_t rec_size;
} RecFile;

/* Opens path and checks its header. magic is the 4-character file type, e.g. "FFSO".
 * A missing file is created empty if create_if_missing is not 0, otherwise the result is
 * FFS_ERR_NOT_FOUND. A wrong magic, version or record size, or a file shorter than its
 * header says, gives FFS_ERR_CORRUPT; the file is left as it is.
 * Only if the result is FFS_OK is *rf set, and must it be closed. */
FfsResult recfile_open(const char *path, const char *magic, uint16_t rec_size,
                       int create_if_missing, RecFile *rf);

uint32_t recfile_count(const RecFile *rf);

/* Read or overwrite the rec_size bytes of record index, counted from 0.
 * FFS_ERR_NOT_FOUND if index >= count. After a failed read, buf is undefined. */
FfsResult recfile_read(RecFile *rf, uint32_t index, uint8_t *buf);
FfsResult recfile_write(RecFile *rf, uint32_t index, const uint8_t *buf);

/* Adds a record at the end. It counts only once the header is updated, so if this fails
 * or the power goes, the records already in the file are untouched. */
FfsResult recfile_append(RecFile *rf, const uint8_t *buf);

/* Creates or replaces a whole file at once, with count records stored one after another in
 * records. The new file appears complete or not at all. A previous file is kept as a backup
 * with '~' as its last letter (MENU.DA~). The file must not be open. */
FfsResult recfile_replace(const char *path, const char *magic, uint16_t rec_size,
                          const uint8_t *records, uint32_t count);

/* Safe to call twice. */
void recfile_close(RecFile *rf);

#endif
