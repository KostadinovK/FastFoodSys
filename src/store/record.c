#include "store/record.h"

#include "util/codec.h"

void menu_encode(const MenuItem *item, uint8_t *buf) {
    size_t pos = 0;

    codec_put_u16(buf, &pos, item->id);
    codec_put_u8(buf, &pos, item->category);
    codec_put_u8(buf, &pos, item->active);
    codec_put_i32(buf, &pos, item->price);
    codec_put_str(buf, &pos, item->name, FFS_NAME_LEN);
}

FfsResult menu_decode(const uint8_t *buf, MenuItem *item) {
    MenuItem m;
    size_t pos = 0;

    m.id = codec_get_u16(buf, &pos);
    m.category = codec_get_u8(buf, &pos);
    m.active = codec_get_u8(buf, &pos);
    m.price = codec_get_i32(buf, &pos);
    codec_get_str(buf, &pos, m.name, FFS_NAME_LEN);

    if (m.category < CAT_BURGER || m.category > CAT_DESSERT || m.active > 1 ||
        m.price < 1 || m.price > FFS_MAX_PRICE || m.name[0] == '\0') {
        return FFS_ERR_CORRUPT;
    }
    *item = m;
    return FFS_OK;
}
