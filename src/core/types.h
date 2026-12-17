#ifndef FFS_TYPES_H
#define FFS_TYPES_H

#include <stdint.h>

/* The shared vocabulary of the program: plain data, no functions. store/ may include it.
 * These structs are not the on-disk format: store/record.h converts them field by field. */

#define FFS_MAX_MENU_ITEMS   64
#define FFS_MAX_LINES        16
#define FFS_MAX_QTY          20
#define FFS_NAME_LEN         24    /* incl. NUL -> 23 visible chars */
#define FFS_MAX_PRICE        99999 /* 999.99 */

typedef enum { CAT_BURGER = 1, CAT_DRINK = 2, CAT_DESSERT = 3 } Category;
typedef enum { ST_PAID = 1, ST_PREPARING = 2, ST_READY = 3,
               ST_COLLECTED = 4, ST_CANCELLED = 5 } OrderStatus;
typedef enum { PAY_CASH = 1, PAY_CARD = 2 } PayMethod;
typedef enum { CR_NONE = 0, CR_CUSTOMER = 1, CR_WRONG = 2,
               CR_KITCHEN = 3, CR_OTHER = 4 } CancelReason;

typedef struct {
    uint16_t id;
    uint8_t  category;                     /* Category */
    uint8_t  active;                       /* 0 = no longer sold, kept for history */
    int32_t  price;                        /* cents */
    char     name[FFS_NAME_LEN];
} MenuItem;

typedef struct {
    uint16_t item_id;
    uint8_t  qty;
    uint8_t  category;
    int32_t  unit_price;                   /* price and name as they were when sold */
    char     name[FFS_NAME_LEN];
} OrderLine;

typedef struct {
    uint32_t order_id;
    uint16_t ticket_no;
    uint8_t  status;                       /* OrderStatus */
    uint8_t  pay_method;                   /* PayMethod */
    uint32_t created_date, created_time;   /* yyyymmdd, hhmmss */
    uint32_t paid_date,    paid_time;
    uint32_t ready_time;                   /* hhmmss, 0 = not yet */
    uint32_t closed_date,  closed_time;    /* collected or cancelled */
    int32_t  total, vat, tendered, change; /* cents */
    uint8_t  line_count;
    uint8_t  cancel_reason;                /* CancelReason */
    OrderLine lines[FFS_MAX_LINES];
} Order;

#endif
