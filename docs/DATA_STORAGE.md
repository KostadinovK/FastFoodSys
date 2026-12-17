# Data Storage

## 1. Approach

The default backend stores everything in **fixed-length binary record files**, the way POS
terminals, dBase/Clipper and Btrieve applications did in the 80s and 90s. Each file is a 16-byte
header followed by N records of identical size, so record *i* lives at offset `16 + i * record_size`.
That gives O(1) random access with `fseek` and a sequential scan with `fread`.

MSSQL Server is supported as an **optional** backend (Phase 8, §8). The system does not need it to run.

## 2. Files

| File | Content | Records |
|---|---|---|
| `DATA/MENU.DAT` | menu items | <= 64 |
| `DATA/SEQ.DAT` | ID counters | exactly 1 |
| `DATA/ORDyyyymm.DAT` | orders **paid** in that month, e.g. `ORD202612.DAT` | append-only, sorted by `order_id` |
| `DATA/FFS.LCK` | single-instance lock (text: PID and start time) | - |
| `DATA/FFS.LOG` | error log (text, append) | - |
| `RECEIPTS/R0001234.TXT` | receipt text per order | - |
| `REPORTS/Z20261217.TXT`, `REPORTS/M202612.TXT` | report text | - |

All names are 8.3 compatible.

## 3. Encoding rules (mandatory)

- **Little-endian**, no padding, written **field by field** with `util/codec`:
  `codec_put_u8/u16/u32/i32(uint8_t *buf, size_t *pos, value)` and the matching `codec_get_*`.
- Fixed strings: exactly N bytes, NUL-terminated, the rest zero-filled. On read, force `buf[N-1] = 0`.
- Never `fwrite(&struct, sizeof struct, ...)`. Struct padding and endianness are compiler-dependent.
- Dates are `uint32` `yyyymmdd` (e.g. `20261217`). Times are `uint32` `hhmmss` (e.g. `144105`). 0 means "not set".
- Money is `int32` cents.
- Reserved bytes are written as 0 and ignored on read.

## 4. Layouts

### 4.1 File header (16 bytes, every `.DAT` file)

| Off | Size | Type | Field | Value |
|---:|---:|---|---|---|
| 0 | 4 | char[4] | magic | `FFSM` menu, `FFSQ` sequence, `FFSO` orders |
| 4 | 2 | u16 | version | `1` |
| 6 | 2 | u16 | record_size | 32 / 12 / 568 |
| 8 | 4 | u32 | record_count | number of committed records |
| 12 | 4 | u32 | reserved | 0 |

### 4.2 Menu record: 32 bytes

| Off | Size | Type | Field |
|---:|---:|---|---|
| 0 | 2 | u16 | id |
| 2 | 1 | u8 | category (1 burger, 2 drink, 3 dessert) |
| 3 | 1 | u8 | active (0/1) |
| 4 | 4 | i32 | price (cents) |
| 8 | 24 | char[24] | name |

On read, an unknown category, an active flag above 1, a price outside 1..99999 or an empty name is
`FFS_ERR_CORRUPT`.

### 4.3 Sequence record: 12 bytes

| Off | Size | Type | Field |
|---:|---:|---|---|
| 0 | 4 | u32 | last_order_id (starts at 0, first order gets 1) |
| 4 | 4 | u32 | ticket_date (yyyymmdd of last issued ticket) |
| 8 | 2 | u16 | last_ticket_no |
| 10 | 2 | u16 | reserved |

`next_ids(today)`: `order_id = last_order_id + 1`. If `ticket_date != today`, then `ticket = 1`.
Otherwise `ticket = last_ticket_no % 999 + 1`. Write the record back and flush before returning.

### 4.4 Order record: 568 bytes (56-byte head + 16 x 32-byte lines)

| Off | Size | Type | Field |
|---:|---:|---|---|
| 0 | 4 | u32 | order_id |
| 4 | 2 | u16 | ticket_no |
| 6 | 1 | u8 | status (1 PAID, 2 PREPARING, 3 READY, 4 COLLECTED, 5 CANCELLED) |
| 7 | 1 | u8 | pay_method (1 CASH, 2 CARD) |
| 8 | 4 | u32 | created_date |
| 12 | 4 | u32 | created_time |
| 16 | 4 | u32 | paid_date |
| 20 | 4 | u32 | paid_time |
| 24 | 4 | u32 | ready_time (0 = not reached) |
| 28 | 4 | u32 | closed_date |
| 32 | 4 | u32 | closed_time |
| 36 | 4 | i32 | total |
| 40 | 4 | i32 | vat |
| 44 | 4 | i32 | tendered |
| 48 | 4 | i32 | change |
| 52 | 1 | u8 | line_count (1..16) |
| 53 | 1 | u8 | cancel_reason |
| 54 | 2 | u16 | reserved |
| 56 | 32 x 16 | OrderLine[16] | lines, unused slots all zero |

OrderLine (32 bytes):

| Off | Size | Type | Field |
|---:|---:|---|---|
| 0 | 2 | u16 | item_id |
| 2 | 1 | u8 | qty |
| 3 | 1 | u8 | category |
| 4 | 4 | i32 | unit_price |
| 8 | 24 | char[24] | name (snapshot) |

Add compile-time checks: `#define ORDER_REC_SIZE 568`, and a unit test that encodes an order and asserts the buffer length is 568.

## 5. Write protocol & crash safety

**Append (new order):**
1. `fseek(16 + count * 568)`, write the 568-byte record, `fflush`.
2. Rewrite header `record_count = count + 1` (only those 4 bytes), `fflush`.
3. A crash between 1 and 2 leaves a complete but uncounted record. It is simply overwritten next time.
   No earlier record is ever touched.

**Update (status change):** locate the record index, overwrite the 568 bytes in place, `fflush`.
A record is written in one `fwrite` call from a prepared buffer, so the window for a torn write is minimal.

**Open/validate** (`recfile_open`):
- Check magic, version and record_size. A mismatch means `FFS_ERR_CORRUPT`, which is fatal and shows the file name.
- `file_size < 16 + count * size` means `FFS_ERR_CORRUPT` (truncated file).
- `file_size > 16 + count * size` is OK: trailing bytes from an interrupted append are ignored.
- A new file is written as `*.DA$` (header only) and then renamed, so a half-made `.DAT` file never exists.
  A leftover `*.DA$` can be deleted safely.
- Saving the menu replaces the whole file the same way and keeps the previous one as `MENU.DA~`.
- Missing `MENU.DAT` means seed it. Missing `SEQ.DAT` means create it, after scanning all `ORD*.DAT`
  for the maximum `order_id` so IDs never repeat. A missing month file is created on the first append.

**SEQ before ORDER:** `next_ids` is committed before the order append. A crash in between loses an
ID number (a gap) but never duplicates one. Gaps are acceptable.

**Backup:** on the Z-report screen, `F7` copies `DATA/*.DAT` to `BACKUP/yyyymmdd/` (optional, Phase 7).

## 6. Lookups

- **Locate by order_id inside a month file:** records are sorted by `order_id` (append-only and
  monotonic), so use **binary search** on the record index.
- **order_get(id)** without a known month: iterate month files newest to oldest. Read the first and
  last record ids to skip files, then binary search inside the matching file.
- **Open orders:** scan the current and previous month files from the **end** backwards and stop
  once `paid_date < today - 1`.
- **Ranges:** `order_scan(from, to)` opens only the month files that intersect the range and streams records in order.

## 7. Configuration file `FFS.INI`

Plain `KEY=VALUE`, `;` comments, read once at startup. Unknown keys produce a warning in the log.

```ini
; FastFoodSys configuration
SHOP_NAME=BURGER BYTE
SHOP_ADDRESS=12 Main Street, Sofia
STATION=STATION1
CURRENCY=$          ; printed before amounts, max 3 chars
VAT_BPS=2000        ; 20.00 % (basis points), prices include VAT
LATE_MINUTES=10     ; highlight orders waiting longer than this
DATA_DIR=.          ; base dir for DATA, RECEIPTS, REPORTS
BOX_STYLE=ASCII     ; ASCII or CP437
COLOR=1             ; 0 = monochrome (green screen look), 1 = colour
BACKEND=FILE        ; FILE or ODBC (Phase 8)
ODBC_CONN=Driver={ODBC Driver 18 for SQL Server};Server=localhost;Database=FastFood;Trusted_Connection=yes;TrustServerCertificate=yes;
```

## 8. Optional MSSQL backend (Phase 8)

Implemented in `src/store/store_odbc.c` with the Windows ODBC API (`sql.h`, `sqlext.h`, link `odbc32.lib`).
That is still plain C. It is compiled only with `FFS_ODBC=1` and selected with `BACKEND=ODBC`. It
implements the exact same `Store` interface, so core and UI are unchanged.

```sql
CREATE DATABASE FastFood;
GO
USE FastFood;

CREATE TABLE MenuItem (
    Id        SMALLINT     NOT NULL PRIMARY KEY,
    Category  TINYINT      NOT NULL CHECK (Category BETWEEN 1 AND 3),
    Active    BIT          NOT NULL DEFAULT 1,
    PriceCents INT         NOT NULL CHECK (PriceCents > 0),
    Name      VARCHAR(23)  NOT NULL
);

CREATE TABLE Sequence (
    Id          TINYINT NOT NULL PRIMARY KEY CHECK (Id = 1),
    LastOrderId INT     NOT NULL,
    TicketDate  INT     NOT NULL,
    LastTicket  SMALLINT NOT NULL
);

CREATE TABLE [Order] (
    OrderId     INT      NOT NULL PRIMARY KEY,
    TicketNo    SMALLINT NOT NULL,
    Status      TINYINT  NOT NULL CHECK (Status BETWEEN 1 AND 5),
    PayMethod   TINYINT  NOT NULL CHECK (PayMethod IN (1,2)),
    CreatedDate INT NOT NULL, CreatedTime INT NOT NULL,
    PaidDate    INT NOT NULL, PaidTime    INT NOT NULL,
    ReadyTime   INT NOT NULL DEFAULT 0,
    ClosedDate  INT NOT NULL DEFAULT 0, ClosedTime INT NOT NULL DEFAULT 0,
    TotalCents  INT NOT NULL, VatCents INT NOT NULL,
    TenderedCents INT NOT NULL, ChangeCents INT NOT NULL,
    CancelReason TINYINT NOT NULL DEFAULT 0
);
CREATE INDEX IX_Order_PaidDate ON [Order](PaidDate) INCLUDE (Status);

CREATE TABLE OrderLine (
    OrderId   INT      NOT NULL REFERENCES [Order](OrderId),
    LineNo    TINYINT  NOT NULL,
    ItemId    SMALLINT NOT NULL,
    Qty       TINYINT  NOT NULL CHECK (Qty BETWEEN 1 AND 20),
    Category  TINYINT  NOT NULL,
    UnitPriceCents INT NOT NULL,
    Name      VARCHAR(23) NOT NULL,
    PRIMARY KEY (OrderId, LineNo)
);
```

Notes for the ODBC backend:
- Use parameterised statements (`SQLPrepare` + `SQLBindParameter`). Never build SQL with `sprintf` and values.
- `order_append` = one transaction (`SQL_AUTOCOMMIT_OFF`): insert the `[Order]` row and its lines, then commit.
- `next_ids` = `UPDATE Sequence ... OUTPUT inserted.*` inside the same transaction as the append.
- `order_scan` = `SELECT ... WHERE PaidDate BETWEEN ? AND ? ORDER BY OrderId`. Lines are fetched with a
  second query, or a join that is grouped while fetching.
- Stats still run in C through `order_scan`, so both backends give identical results. Write a parity test.
- Optional: `tools/export_odbc` copies the `.DAT` files into MSSQL, for migrating real data later.
