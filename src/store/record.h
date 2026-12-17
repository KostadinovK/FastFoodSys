#ifndef FFS_RECORD_H
#define FFS_RECORD_H

#include "core/types.h"
#include "util/result.h"

/* Conversion between structs and their on-disk records (DATA_STORAGE section 4). */

#define MENU_REC_SIZE 32

/* Writes exactly MENU_REC_SIZE bytes. */
void menu_encode(const MenuItem *item, uint8_t *buf);

/* Reads MENU_REC_SIZE bytes. FFS_ERR_CORRUPT, with *item unchanged, if the category, the
 * active flag, the price or the name is not allowed by FUNCTIONAL_SPEC section 2. */
FfsResult menu_decode(const uint8_t *buf, MenuItem *item);

#endif
