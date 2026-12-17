# Epic E2: Storage

Goal: data survives restarts and power cuts. Implements the file backend behind the `Store` interface.
**DATA_STORAGE.md is the contract. Byte layouts must match it exactly.**

---

## US-008 Generic fixed-record file (recfile)
**Type** Enabler · **Size** M · **Depends on** US-006, US-007 · **Refs** DATA_STORAGE §1, §4.1, §5

**Story**
As the developer, I want one module that handles "16-byte header plus N fixed-size records" files,
so that menu, sequence and order files all share the same safe file code.

**Acceptance criteria**
- [x] AC1: `recfile_open(path, magic, rec_size, create_if_missing, &rf)`. A missing file is created with a valid header (version 1, count 0) when allowed. Otherwise it returns `FFS_ERR_NOT_FOUND`.
- [x] AC2: `recfile_count`, `recfile_read(rf, i, buf)`, `recfile_write(rf, i, buf)` (in place), `recfile_append(rf, buf)` and `recfile_close`. Files are opened in binary mode (`"r+b"`/`"w+b"`).
- [x] AC3: Append follows DATA_STORAGE §5: write the record, `fflush`, update the header count, `fflush`.
- [x] AC4: Reading index >= count gives `FFS_ERR_NOT_FOUND`. A failed `fread`/`fwrite`/`fseek` gives `FFS_ERR_IO`.
- [x] AC5: **Given** a file with wrong magic, version or record size, **then** open returns `FFS_ERR_CORRUPT`.
- [x] AC6: Tests in `test_recfile.c` using `tests/tmp/`.

---

## US-009 Menu file with first-run seed
**Type** Feature · **Size** S · **Depends on** US-008 · **Refs** FUNCTIONAL_SPEC §2, DATA_STORAGE §4.2, ARCHITECTURE §4.2

**Story**
As Maria the cashier, I want the menu to be there the first time the till is switched on,
so that I can start selling without any setup.

**Acceptance criteria**
- [x] AC1: `core/types.h` defines `MenuItem`, `Category` and the limits from ARCHITECTURE §3. `store/store.h` declares the full `Store` vtable exactly as in ARCHITECTURE §4.2, and `store_file_create()` fills it. This story implements `open`, `close`, `menu_load` and `menu_save_all`. Every other function returns `FFS_ERR_INVALID` until its own story.
- [x] AC2: `menu_encode/menu_decode` produce exactly 32 bytes per DATA_STORAGE §4.2.
- [x] AC3: `core/menu_seed.c` contains the 14 items of FUNCTIONAL_SPEC §2 with exact names, ids and prices.
- [x] AC4: **Given** `DATA/MENU.DAT` does not exist, **when** the store opens, **then** it is created with the 14 seed items. **Given** it exists, **then** it is loaded unchanged and never re-seeded.
- [x] AC5: `store->menu_load` returns all items, including inactive ones. Over 64 items gives `FFS_ERR_FULL`.
- [x] AC6: The `--reseed` CLI flag is noted for US-026 and not built here.
- [x] AC7: Tests: seed on empty dir; load after restart equals seed; encode of item 102 matches a hard-coded 32-byte array.

---

## US-010 Order and ticket numbering (SEQ.DAT)
**Type** Feature · **Size** S · **Depends on** US-008 · **Refs** FUNCTIONAL_SPEC §4 "Finalising", DATA_STORAGE §4.3, §5

**Story**
As Maria the cashier, I want each day's tickets to start again at #001, while every order keeps a unique ID forever,
so that customers hear short numbers and the books never mix two orders up.

**Acceptance criteria**
- [ ] AC1: `seq_encode/decode` produce 12 bytes. `SEQ.DAT` is created on first use with `last_order_id = 0`.
- [ ] AC2: **Given** a fresh store and today = 17.12.2026, **when** `next_ids` is called 3 times, **then** I get order ids 1,2,3 with tickets 1,2,3.
- [ ] AC3: **Given** last ticket 57 on 17.12, **when** `next_ids(20261218)` is called, **then** ticket = 1 and order id continues.
- [ ] AC4: **Given** last ticket 999 the same day, **then** the next ticket is 1.
- [ ] AC5: The new values are written and flushed **before** `next_ids` returns. After close and reopen, numbering continues.
- [ ] AC6: **Given** `SEQ.DAT` is missing but `ORD*.DAT` files exist, **then** `last_order_id` is rebuilt as the max order id found (the scan comes with US-012, so add this AC's test there if needed).

---

## US-011 Order record encode/decode (568 bytes)
**Type** Enabler · **Size** S · **Depends on** US-007 · **Refs** ARCHITECTURE §3, DATA_STORAGE §4.4

**Story**
As the developer, I want a byte-exact conversion between `Order` and its 568-byte record,
so that orders written today can still be read by every future version.

**Acceptance criteria**
- [ ] AC1: `Order`, `OrderLine`, `OrderStatus`, `PayMethod` and `CancelReason` are in `core/types.h` exactly as in ARCHITECTURE §3.
- [ ] AC2: `ORDER_REC_SIZE` is 568. `order_encode` writes exactly 568 bytes, with unused line slots all zero.
- [ ] AC3: Round trip: a 16-line order encodes, decodes and compares field by field as equal.
- [ ] AC4: Layout guard: a known 2-line order encodes to a hard-coded expected first 64 bytes.
- [ ] AC5: `order_decode` rejects `line_count` 0 or > 16, or `status`/`pay_method` out of range, with `FFS_ERR_CORRUPT`.

---

## US-012 Monthly order files: append and scan
**Type** Enabler · **Size** M · **Depends on** US-008, US-011 · **Refs** ARCHITECTURE §4.2, DATA_STORAGE §2, §6

**Story**
As Georgi the owner, I want each month's orders kept in their own file,
so that reports are fast and old months can be archived by moving one file.

**Acceptance criteria**
- [ ] AC1: Implements `order_append` and `order_scan` in `store_file.c` (the vtable already exists from US-009).
- [ ] AC2: `order_append` writes to `DATA/ORD<yyyymm of paid_date>.DAT` and creates the file if needed.
- [ ] AC3: **Given** orders paid on 30.11 and 01.12, **then** they land in `ORD202611.DAT` and `ORD202612.DAT`.
- [ ] AC4: `order_scan(from, to, visitor, user)` opens only the month files that touch the range, calls the visitor in order_id order for records with `from <= paid_date <= to`, and stops early if the visitor returns 1.
- [ ] AC5: The scan over 28.11-03.12 across two files returns exactly the matching orders.
- [ ] AC6: Missing month files in a range are skipped silently (no error).
- [ ] AC7: The SEQ rebuild from US-010 AC6 is implemented and tested here.

---

## US-013 Find and update an order by ID
**Type** Enabler · **Size** S · **Depends on** US-012 · **Refs** DATA_STORAGE §6

**Story**
As Maria the cashier, I want to pull up any order by its number instantly,
so that I can change its status or reprint its receipt while the customer waits.

**Acceptance criteria**
- [ ] AC1: `order_get(id, &out)` searches month files newest to oldest. It skips a file by comparing its first and last record ids, then uses **binary search** inside the file.
- [ ] AC2: `order_update(order)` overwrites exactly one record in place, found by `order_id` in the month of `paid_date`.
- [ ] AC3: **Given** 1 000 orders over 2 months, **then** every id is found, and an unknown id gives `FFS_ERR_NOT_FOUND`.
- [ ] AC4: **Given** order #500 is updated, **then** all other 999 records are byte-identical to before.

---

## US-014 Crash safety and damaged-file detection
**Type** Feature · **Size** S · **Depends on** US-012 · **Refs** DATA_STORAGE §5, ARCHITECTURE §7

**Story**
As Georgi the owner, I want a power cut in the middle of a sale to never destroy earlier sales,
and a damaged file to be reported instead of silently "fixed",
so that I can trust my books.

**Acceptance criteria**
- [ ] AC1: **Given** an order file with extra trailing bytes (simulated interrupted append), **when** opened, **then** it opens OK, the count is unchanged and the next append overwrites the garbage.
- [ ] AC2: **Given** a file shorter than `16 + count * size`, **then** `FFS_ERR_CORRUPT`.
- [ ] AC3: **Given** a crash between `next_ids` and `order_append` (simulated in a test), **then** the next order gets the next id, a gap is allowed and a duplicate never is.
- [ ] AC4: Corruption errors carry the file name: `store_last_error_file()` returns the path for the fatal screen in US-036.
- [ ] AC5: Store code never deletes or truncates a data file.
