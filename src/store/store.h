#ifndef FFS_STORE_H
#define FFS_STORE_H

#include "core/types.h"
#include "util/result.h"

/*
 * The storage interface. Core and UI code use only this, so the flat-file backend can be
 * swapped for another one. Call xxx_create first, then open, and close at the end.
 * On an error, the contents of output parameters are undefined.
 */

typedef struct Store Store;
typedef int (*OrderVisitor)(const Order *o, void *user);  /* return 0 to continue, 1 to stop */

struct Store {
    void      *impl;
    /* data_dir is the existing folder that holds the .DAT files. */
    FfsResult (*open)(Store *s, const char *data_dir);
    void      (*close)(Store *s);
    /* menu */
    FfsResult (*menu_load)(Store *s, MenuItem *out, int max, int *count);
    FfsResult (*menu_save_all)(Store *s, const MenuItem *items, int count);
    /* sequence */
    FfsResult (*next_ids)(Store *s, uint32_t today, uint32_t *order_id, uint16_t *ticket);
    /* orders */
    FfsResult (*order_append)(Store *s, const Order *o);
    FfsResult (*order_update)(Store *s, const Order *o);   /* locate by order_id + paid_date */
    FfsResult (*order_get)(Store *s, uint32_t order_id, Order *out);
    FfsResult (*order_scan)(Store *s, uint32_t from_date, uint32_t to_date,
                            OrderVisitor fn, void *user);  /* by paid_date, inclusive */
};

/* The default backend: flat .DAT files. Its state is static, so use one store at a time. */
FfsResult store_file_create(Store *s);

#endif
