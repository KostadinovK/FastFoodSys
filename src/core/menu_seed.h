#ifndef FFS_MENU_SEED_H
#define FFS_MENU_SEED_H

#include "core/types.h"

/* The menu of a brand-new till (FUNCTIONAL_SPEC section 2). Plain data, so store/ may
 * include it. Returns the table and sets *count. */
const MenuItem *menu_seed_items(int *count);

#endif
