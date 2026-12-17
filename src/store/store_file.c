#include "store/store.h"

#include "core/menu_seed.h"
#include "store/recfile.h"
#include "store/record.h"

#include <stdio.h>

#define MENU_FILE "MENU.DAT"
#define MENU_MAGIC "FFSM"
#define PATH_SIZE 260

typedef struct {
    char menu_path[PATH_SIZE];
} FileStore;

static FileStore file_store;

static FfsResult make_path(char *out, const char *dir, const char *name) {
    int n = snprintf(out, PATH_SIZE, "%s/%s", dir, name);
    return n > 0 && n < PATH_SIZE ? FFS_OK : FFS_ERR_INVALID;
}

static FfsResult fs_menu_save_all(Store *s, const MenuItem *items, int count) {
    const FileStore *fs = s->impl;
    uint8_t records[FFS_MAX_MENU_ITEMS * MENU_REC_SIZE];
    MenuItem check;
    int i;

    if (count < 1) {
        return FFS_ERR_INVALID;
    }
    if (count > FFS_MAX_MENU_ITEMS) {
        return FFS_ERR_FULL;
    }
    for (i = 0; i < count; i++) {
        uint8_t *record = records + i * MENU_REC_SIZE;
        menu_encode(&items[i], record);
        /* Never save an item that could not be loaded again. */
        if (menu_decode(record, &check) != FFS_OK) {
            return FFS_ERR_INVALID;
        }
    }
    return recfile_replace(fs->menu_path, MENU_MAGIC, MENU_REC_SIZE, records, (uint32_t)count);
}

static FfsResult fs_menu_load(Store *s, MenuItem *out, int max, int *count) {
    const FileStore *fs = s->impl;
    uint8_t record[MENU_REC_SIZE];
    RecFile rf;
    FfsResult result;
    uint32_t n;
    uint32_t i;

    result = recfile_open(fs->menu_path, MENU_MAGIC, MENU_REC_SIZE, 0, &rf);
    if (result != FFS_OK) {
        return result;
    }
    n = recfile_count(&rf);
    if (n > FFS_MAX_MENU_ITEMS || (int)n > max) {
        result = FFS_ERR_FULL;
    }
    for (i = 0; i < n && result == FFS_OK; i++) {
        result = recfile_read(&rf, i, record);
        if (result == FFS_OK) {
            result = menu_decode(record, &out[i]);
        }
    }
    recfile_close(&rf);
    if (result == FFS_OK) {
        *count = (int)n;
    }
    return result;
}

/* Seeds the menu on the first run and checks an existing menu file. */
static FfsResult fs_open(Store *s, const char *data_dir) {
    FileStore *fs = s->impl;
    const MenuItem *seed;
    RecFile rf;
    FfsResult result;
    int count;

    result = make_path(fs->menu_path, data_dir, MENU_FILE);
    if (result != FFS_OK) {
        return result;
    }
    result = recfile_open(fs->menu_path, MENU_MAGIC, MENU_REC_SIZE, 0, &rf);
    if (result == FFS_ERR_NOT_FOUND) {
        seed = menu_seed_items(&count);
        return fs_menu_save_all(s, seed, count);
    }
    if (result == FFS_OK) {
        recfile_close(&rf);
    }
    return result;
}

/* No file stays open between calls yet. */
static void fs_close(Store *s) {
    (void)s;
}

/* The functions below get their real implementation in US-010, US-012 and US-013. */

static FfsResult fs_next_ids(Store *s, uint32_t today, uint32_t *order_id, uint16_t *ticket) {
    (void)s;
    (void)today;
    (void)order_id;
    (void)ticket;
    return FFS_ERR_INVALID;
}

static FfsResult fs_order_append(Store *s, const Order *o) {
    (void)s;
    (void)o;
    return FFS_ERR_INVALID;
}

static FfsResult fs_order_update(Store *s, const Order *o) {
    (void)s;
    (void)o;
    return FFS_ERR_INVALID;
}

static FfsResult fs_order_get(Store *s, uint32_t order_id, Order *out) {
    (void)s;
    (void)order_id;
    (void)out;
    return FFS_ERR_INVALID;
}

static FfsResult fs_order_scan(Store *s, uint32_t from_date, uint32_t to_date,
                               OrderVisitor fn, void *user) {
    (void)s;
    (void)from_date;
    (void)to_date;
    (void)fn;
    (void)user;
    return FFS_ERR_INVALID;
}

FfsResult store_file_create(Store *s) {
    s->impl = &file_store;
    s->open = fs_open;
    s->close = fs_close;
    s->menu_load = fs_menu_load;
    s->menu_save_all = fs_menu_save_all;
    s->next_ids = fs_next_ids;
    s->order_append = fs_order_append;
    s->order_update = fs_order_update;
    s->order_get = fs_order_get;
    s->order_scan = fs_order_scan;
    return FFS_OK;
}
