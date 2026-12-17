# Architecture

## 1. Style

A classic **layered monolith**: one executable, one process, one thread, synchronous I/O. That is
exactly how a 1990 DOS/Win16 POS would be built, and it is the right fit here: one user, one terminal,
tiny data volume.

```
 +---------------------------------------------------------------+
 |  UI layer       screens, widgets, terminal abstraction         |  src/ui/
 +---------------------------------------------------------------+
 |  App layer      screen router, app state, config               |  src/app/
 +---------------------------------------------------------------+
 |  Core (domain)  menu, cart/order, payment, tracking, stats,    |  src/core/
 |                 receipt & report text builders                 |
 +---------------------------------------------------------------+
 |  Store          storage interface + file backend (+ ODBC opt.) |  src/store/
 +---------------------------------------------------------------+
 |  Util           money, date/time, clock, codec, strings, log   |  src/util/
 +---------------------------------------------------------------+
```

Dependencies point **downwards only**. See [diagrams/architecture.md](diagrams/architecture.md).

- **Core** is pure logic. It has no I/O except through the `Store` interface and returns text buffers
  (receipts, reports) instead of printing. This makes core 100% unit-testable.
- **Store** knows bytes and files, not screens.
- **UI** is the only layer that touches the console. It calls core functions and renders results.

## 2. Folder layout

```
FastFoodSys/
|-- CLAUDE.md
|-- README.md
|-- Makefile                 GCC/MinGW build
|-- build.bat                MSVC build (falls back to gcc if cl not found)
|-- FFS.INI.sample           sample config (copied to FFS.INI on first run if missing)
|-- docs/                    this documentation + diagrams/
|-- src/
|   |-- main.c               arg parsing, init, main loop, shutdown
|   |-- util/
|   |   |-- result.c/.h      FfsResult codes and their screen texts
|   |   |-- money.c/.h       cents formatting/parsing, VAT, average, rounding up
|   |   |-- datetime.c/.h    yyyymmdd/hhmmss packing, diff in minutes, validation
|   |   |-- clock.c/.h       clock_now(); clock_set_fixed() for tests
|   |   |-- codec.c/.h       little-endian put/get u8/u16/u32/i32, fixed strings
|   |   |-- strutil.c/.h     safe copy, pad, centre, ellipsis
|   |   `-- log.c/.h         append to DATA/FFS.LOG (errors only)
|   |-- store/
|   |   |-- store.h          the storage INTERFACE (struct of function pointers)
|   |   |-- store_file.c     flat-file backend (default)
|   |   |-- recfile.c/.h     generic fixed-record file: open/validate/append/read/update
|   |   |-- record.c/.h      menu/sequence/order structs <-> record bytes
|   |   `-- store_odbc.c     OPTIONAL MSSQL backend (Phase 8, compiled only with FFS_ODBC=1)
|   |-- core/
|   |   |-- types.h          MenuItem, OrderLine, Order, enums, limits
|   |   |-- menu.c/.h        load menu, lookup by id/category
|   |   |-- menu_seed.c/.h   default menu table
|   |   |-- cart.c/.h        in-memory order building
|   |   |-- payment.c/.h     cash/card validation, finalise order
|   |   |-- tracking.c/.h    state machine, open-order queries
|   |   |-- stats.c/.h       aggregation for day/month
|   |   |-- receipt.c/.h     build receipt text
|   |   `-- report.c/.h      build Z / monthly report text from stats
|   |-- app/
|   |   |-- app.c/.h         AppContext, screen router
|   |   `-- config.c/.h      read FFS.INI
|   `-- ui/
|       |-- term.h           terminal INTERFACE (clear, goto, colour, putc/puts, read key)
|       |-- term_win32.c     Win32 Console API implementation
|       |-- term_ansi.c      OPTIONAL Linux implementation (US-024, not planned)
|       |-- widgets.c/.h     frame, title bar, status bar, list box, input field, message box
|       |-- scr_main.c       main menu
|       |-- scr_order.c      new order / cart
|       |-- scr_payment.c    payment + receipt view
|       |-- scr_tracking.c   open orders board
|       |-- scr_find.c       find / reprint
|       |-- scr_report.c     daily + monthly report viewer
|       `-- scr_help.c       F1 help
`-- tests/
    |-- test.h, test.c       tiny assert framework (macros, counters)
    |-- test_tmpdir.c        fresh temporary directories for tests (platform-specific)
    |-- test_harness.c       tests of the framework itself
    |-- test_main.c          runs all suites
    |-- test_result.c  test_strutil.c  test_log.c  test_clock.c
    |-- test_money.c  test_datetime.c  test_codec.c
    |-- test_recfile.c  test_record.c  test_store_file.c
    |-- test_cart.c  test_payment.c  test_tracking.c
    `-- test_stats.c  test_report.c
```

Runtime folders, created next to the executable or under `DATA_DIR` from config:
`DATA/`, `RECEIPTS/`, `REPORTS/`.

## 3. Key types (`core/types.h`)

```c
#define FFS_MAX_MENU_ITEMS   64
#define FFS_MAX_LINES        16
#define FFS_MAX_QTY          20
#define FFS_NAME_LEN         24   /* incl. NUL -> 23 visible chars */
#define FFS_MAX_PRICE        99999 /* 999.99 */

typedef enum { CAT_BURGER = 1, CAT_DRINK = 2, CAT_DESSERT = 3 } Category;
typedef enum { ST_PAID = 1, ST_PREPARING = 2, ST_READY = 3,
               ST_COLLECTED = 4, ST_CANCELLED = 5 } OrderStatus;
typedef enum { PAY_CASH = 1, PAY_CARD = 2 } PayMethod;
typedef enum { CR_NONE = 0, CR_CUSTOMER = 1, CR_WRONG = 2,
               CR_KITCHEN = 3, CR_OTHER = 4 } CancelReason;

typedef struct { uint16_t id; uint8_t category; uint8_t active;
                 int32_t price; char name[FFS_NAME_LEN]; } MenuItem;

typedef struct { uint16_t item_id; uint8_t qty; uint8_t category;
                 int32_t unit_price; char name[FFS_NAME_LEN]; } OrderLine;

typedef struct {
    uint32_t order_id;   uint16_t ticket_no;
    uint8_t  status;     uint8_t  pay_method;
    uint32_t created_date, created_time;   /* yyyymmdd, hhmmss */
    uint32_t paid_date,    paid_time;
    uint32_t ready_time;                   /* hhmmss, 0 = not yet */
    uint32_t closed_date,  closed_time;    /* collected or cancelled */
    int32_t  total, vat, tendered, change;
    uint8_t  line_count; uint8_t cancel_reason;
    OrderLine lines[FFS_MAX_LINES];
} Order;
```

These in-memory structs are **not** the on-disk format. `store/` converts them field by field with
`util/codec`. See [DATA_STORAGE.md](DATA_STORAGE.md).

## 4. Interfaces

### 4.1 Result codes (`util/result.h`)
```c
typedef enum {
    FFS_OK = 0, FFS_ERR_IO, FFS_ERR_CORRUPT, FFS_ERR_NOT_FOUND, FFS_ERR_FULL,
    FFS_ERR_INVALID, FFS_ERR_STATE, FFS_ERR_INSUFFICIENT, FFS_ERR_LOCKED
} FfsResult;
const char *ffs_result_str(FfsResult r);
```
Every fallible function returns `FfsResult`. Outputs go through pointer parameters.

### 4.2 Storage interface (`store/store.h`)
A vtable lets the file backend and the optional ODBC backend be swapped without touching core.
```c
typedef struct Store Store;
typedef int (*OrderVisitor)(const Order *o, void *user);  /* return 0 to continue, 1 to stop */

struct Store {
    void      *impl;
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
FfsResult store_file_create(Store *s);      /* default */
FfsResult store_odbc_create(Store *s);      /* optional, FFS_ODBC */
```
`order_scan` is the single primitive behind tracking, find and statistics. It keeps memory use
flat: orders are streamed through a callback and never all loaded at once.

### 4.3 Terminal interface (`ui/term.h`)
```c
enum { KEY_UP = 0x100, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_PGUP, KEY_PGDN,
       KEY_HOME, KEY_END, KEY_DEL, KEY_ENTER, KEY_ESC, KEY_TAB, KEY_BKSP,
       KEY_F1, KEY_F2, /* ... */ KEY_F12 };
typedef enum { C_BLACK, C_BLUE, C_GREEN, C_CYAN, C_RED, C_MAGENTA, C_BROWN, C_LGRAY,
               C_DGRAY, C_LBLUE, C_LGREEN, C_LCYAN, C_LRED, C_LMAGENTA, C_YELLOW, C_WHITE } Color;

int  term_init(void);                 /* hide cursor, set 80x25 if possible */
void term_shutdown(void);
void term_clear(Color bg);
void term_goto(int x, int y);         /* 0-based, 80x25 */
void term_color(Color fg, Color bg);
void term_puts(const char *s);
void term_putc(int ch);
void term_flush(void);
int  term_getkey(void);               /* blocking; returns ASCII or KEY_* */
int  term_getkey_timeout(int ms);     /* -1 on timeout: used for the clock tick */
```
The UI draws into an **80x25 back buffer** (`char + attribute` per cell) and `term_flush()` pushes
only changed cells. This prevents flicker and mirrors how DOS programs wrote into `B800:0000`.

## 5. Control flow

```
main()
  config_load("FFS.INI")
  lock_acquire(DATA/FFS.LCK)          -> refuse if locked
  store_file_create(&store); store.open()
  menu_load (seed if MENU.DAT missing)
  term_init()
  app_run(&ctx)                       -> loop: screen = screen_fn(&ctx)  until SCR_EXIT
  term_shutdown(); store.close(); lock_release()
```

Each screen is a function `ScreenId scr_xxx(AppContext *ctx)` that runs its own key loop and returns
the next screen. That is a simple state machine router with no callbacks and no event framework.
See [diagrams/screen-flow.md](diagrams/screen-flow.md).

`AppContext` holds config, `Store *`, the loaded menu, the current cart and the "last message" for the status bar.

## 6. Key design decisions (ADR-lite)

**D1: Flat binary record files instead of MSSQL (default).**
POS terminals of the era (and dBase/Clipper/Btrieve apps) stored fixed-length records in local files.
This needs zero installation, works offline, is trivially backed up (copy the `DATA` folder), and
keeps the project "pure C". Data volume is tiny: 568 bytes per order, so 500 orders/day is about
8.8 MB/month. MSSQL access from C would require ODBC (`sql.h`) plus a running server, which
contradicts the retro single-box idea. **It stays possible through the `Store` interface (Phase 8).**

**D2: One order file per month (`ORDyyyymm.DAT`).**
Month reports read exactly one file and day reports read one file. Files stay small, and archiving
means moving old files. This replaces the need for indexes.

**D3: Order lines embedded in the order record (max 16).**
One fixed-length record per order means one write per order, simple crash recovery and no joins.
Name and price are snapshotted into the line, so later menu changes never rewrite history.

**D4: Orders persisted only after payment.**
No half-finished orders on disk. The cart lives in RAM. Stats never have to filter "unpaid".

**D5: Integer cents everywhere.**

**D6: Win32 Console API behind `term.h`.**
Native look and speed on Windows, the only supported platform. The interface keeps `<windows.h>` out
of the screens and lets tests use a fake backend. An ANSI backend for Linux stays possible (US-024, optional).

**D7: Text builders return buffers.**
`receipt_build()` / `report_build_day()` write into a `char buf[]` of lines. UI shows it, `fileio`
saves it, and tests compare it to golden strings.

**D8: Single instance via lock file**, created with exclusive open (`fopen(path, "wx")` in C11, or
`CreateFile(CREATE_NEW)` / `open(O_CREAT|O_EXCL)` in the platform layer). A stale lock older than
the process start can be overridden with `--force-unlock`.

## 7. Error-handling strategy
- Core/store return `FfsResult`. They never `exit()`.
- UI turns errors into a red message box ("DISK ERROR - ORDER NOT SAVED. RETRY? Y/N") and logs
  them to `DATA/FFS.LOG` with a timestamp.
- Startup corruption (bad magic, wrong record size) shows a fatal screen naming the file and exits
  with code 2. The program never silently "repairs" by deleting data. See DATA_STORAGE §5 for the
  safe recovery cases.

## 8. Testing strategy
- `tests/test.h` + `test.c`: a tiny macro framework (`TEST(name)`, `RUN_TEST`, `RUN_SUITE`, `ASSERT_EQ_INT`, `ASSERT_EQ_STR`, a
  summary line, non-zero exit on failure).
- Core and store are tested directly. Store tests use a temp directory (`tests/tmp/`) wiped per test.
- Clock injection (`clock_set_fixed(20261217, 144100)`) makes ticket resets, month rollovers and
  waiting times deterministic.
- Golden-text tests for receipt and report output.
- UI is verified manually against [UI_SCREENS.md](UI_SCREENS.md). Widget layout helpers (centre,
  pad, truncate) are unit-tested.
- `tools/gen_demo_data` (Phase 7) generates a month of random orders for report testing and performance checks.
