# Epic E3: Orders core (business logic)

Goal: order, pay and track. All logic sits in `src/core`, with no screen and no keyboard, and is fully unit-tested.
Use the fixed clock in every test.

---

## US-015 Browse the menu by category
**Type** Feature · **Size** XS · **Depends on** US-009 · **Refs** FUNCTIONAL_SPEC §2

**Story**
As Maria the cashier, I want to see only burgers, only drinks or only desserts at a time,
so that I find the item in one glance during the rush.

**Acceptance criteria**
- [ ] AC1: `menu_list_category(menu, n, CAT_DRINK, out, &count)` returns only **active** drinks, sorted by id.
- [ ] AC2: `menu_by_id(menu, n, 203)` returns Lemonade. An unknown id returns NULL.
- [ ] AC3: **Given** item 205 is set inactive, **then** it is absent from the list but still found by `menu_by_id`, for history.
- [ ] AC4: Tests in `test_menu.c`.

---

## US-016 Build an order (cart)
**Type** Feature · **Size** M · **Depends on** US-015, US-005 · **Refs** FUNCTIONAL_SPEC §3

**Story**
As Maria the cashier, I want to add items, change quantities and remove lines while I see the running total,
so that I can build the customer's order exactly as they say it.

**Acceptance criteria**
- [ ] AC1: `cart_init`, `cart_add(item)`, `cart_set_qty(line, qty)`, `cart_remove(line)`, `cart_total`, `cart_item_count`, `cart_line_count`, `cart_is_empty`.
- [ ] AC2: **Given** an empty cart, **when** I add Cheeseburger twice and Cola once, **then** there are 2 lines (Cheeseburger x2, Cola x1), the total is 11.80 and the item count is 3.
- [ ] AC3: The line stores a **snapshot** of name, category and price at add time.
- [ ] AC4: **Given** a line with qty 20, **when** I add the same item, **then** `FFS_ERR_FULL` and qty stays 20.
- [ ] AC5: **Given** 16 lines, **when** I add a new item, **then** `FFS_ERR_FULL`. Adding to an existing line still works.
- [ ] AC6: `cart_set_qty(line, 0)` removes the line. Qty > 20 gives `FFS_ERR_INVALID`.
- [ ] AC7: The cart records `created_date/time` from `clock_now()` at `cart_init`.
- [ ] AC8: `cart_vat` equals `money_vat_included(total, vat_bps)`.

---

## US-017 Take a cash payment
**Type** Feature · **Size** S · **Depends on** US-016 · **Refs** FUNCTIONAL_SPEC §4 "CASH"

**Story**
As Maria the cashier, I want the till to tell me the change, and offer quick amounts for common notes,
so that I never miscount change at the counter.

**Acceptance criteria**
- [ ] AC1: `payment_cash_check(total, tendered, &change)`. **Given** total 14.00, tendered 20.00, **then** change 6.00. **Given** tendered 13.99, **then** `FFS_ERR_INSUFFICIENT`.
- [ ] AC2: `payment_quick_amount(total, key, &amount)` for keys E (exact), 1 (next whole 1), 5 (next 5), 0 (next 10), 2 (20.00), F (50.00). **Given** total 14.00, **then** E=14.00, 1=14.00, 5=15.00, 0=20.00.
- [ ] AC3: A quick amount below the total (e.g. key `2` for a 23.00 order) is returned as-is. The check in AC1 rejects it.
- [ ] AC4: Card payments need no core logic beyond `tendered = total, change = 0`. That is set in US-018.

---

## US-018 Finalise a paid order
**Type** Feature · **Size** M · **Depends on** US-017, US-010, US-012 · **Refs** FUNCTIONAL_SPEC §4 "Finalising", diagrams/order-payment-sequence.md

**Story**
As Maria the cashier, I want a paid order to get its ticket number and be saved the moment payment succeeds,
so that the kitchen can start and the sale is in the books, even if the power goes off a second later.

**Acceptance criteria**
- [ ] AC1: `payment_finalise(store, cart, method, tendered, vat_bps, &order)`. It is called only with a non-empty cart (otherwise `FFS_ERR_INVALID`) and, for cash, a sufficient tendered amount.
- [ ] AC2: Order of operations: `next_ids` → build Order (status PAID, created_* from the cart, paid_* = now, lines copied, total, vat, tendered, change) → `order_append`.
- [ ] AC3: **Given** fixed clock 17.12.2026 14:42:10 and a cash order 14.00 paid with 20.00, **then** exactly one record exists with `status=PAID`, `pay_method=CASH`, `change=600`, `vat=233` and `ticket_no=1`.
- [ ] AC4: Card: `tendered = total`, `change = 0`.
- [ ] AC5: **Given** `order_append` fails (simulate with a read-only dir or a fake store), **then** `FFS_ERR_IO` is returned, the cart is untouched and no order is reported as saved.
- [ ] AC6: A fake/in-memory `Store` for tests lives in `tests/fake_store.c`. Reuse it in later stories.

---

## US-019 Print a receipt
**Type** Feature · **Size** S · **Depends on** US-018 · **Refs** FUNCTIONAL_SPEC §7, ARCHITECTURE D7

**Story**
As a customer of Burger Byte, I want a clear receipt with my order number and change,
so that I know what I paid and which number to listen for.

**Acceptance criteria**
- [ ] AC1: `util/textbuf.c`: a growable list of lines (the only allowed `malloc`), with `tb_init`, `tb_addf`, `tb_free` and `tb_save(path)`.
- [ ] AC2: `receipt_build(order, cfg, is_copy, &tb)` produces exactly the layout in FUNCTIONAL_SPEC §7: 40-column content, shop name and address centred, ticket, date/time, order id, lines, TOTAL, VAT, payment, CHANGE (cash only) and footer.
- [ ] AC3: `is_copy = 1` adds a centred `*** COPY ***` line under the header.
- [ ] AC4: `receipt_save(order, &tb, receipts_dir)` writes `RECEIPTS/R0001234.TXT` (7-digit, zero-padded id), ASCII only.
- [ ] AC5: Golden test: `tests/golden/receipt_cash.txt` and `receipt_card_copy.txt` match byte for byte.
- [ ] AC6: For now `cfg` is a small struct with shop name, address, currency and VAT. It is read from FFS.INI in US-035.

---

## US-020 Change an order's status
**Type** Feature · **Size** M · **Depends on** US-013, US-018 · **Refs** FUNCTIONAL_SPEC §5.1, diagrams/order-state-machine.md

**Story**
As Maria the cashier, I want to mark orders as preparing, ready, collected or cancelled,
so that everyone at the counter knows where each order is, and refunds are recorded.

**Acceptance criteria**
- [ ] AC1: `tracking_can_transition(from, to)` implements exactly the table in FUNCTIONAL_SPEC §5.1. The test covers **all 25** from/to combinations.
- [ ] AC2: `tracking_set_status(store, order_id, new_status, reason)` loads, validates, sets timestamps and updates.
- [ ] AC3: Entering READY sets `ready_time`. Entering COLLECTED or CANCELLED sets `closed_date/closed_time`.
- [ ] AC4: CANCELLED requires a reason 1-4, otherwise `FFS_ERR_INVALID`. Other statuses ignore the reason.
- [ ] AC5: **Given** an order is READY, **when** I set PREPARING, **then** `FFS_ERR_STATE` and nothing is written.
- [ ] AC6: `tracking_status_name(st)` returns `"PAID"`, `"PREPARING"`, ...

---

## US-021 List open orders
**Type** Feature · **Size** S · **Depends on** US-020 · **Refs** FUNCTIONAL_SPEC §5.2, DATA_STORAGE §6

**Story**
As Maria the cashier, I want to see every order that is not yet collected, oldest first, with how long it has been waiting,
so that no customer is forgotten.

**Acceptance criteria**
- [ ] AC1: `tracking_open_orders(store, today, out[], max, &n)` returns orders with status PAID, PREPARING or READY that were paid **today or yesterday**, sorted by paid date/time ascending.
- [ ] AC2: **Given** orders across 16.12 and 17.12 and one from 15.12 still PAID, **then** only the 16th and 17th are listed.
- [ ] AC3: `tracking_wait_minutes(order, now_date, now_time)` works across midnight.
- [ ] AC4: `tracking_is_late(order, now, late_minutes)` is true when wait > late_minutes.
- [ ] AC5: `tracking_count_by_status` gives counts for the header line ("PAID 2 PREPARING 2 READY 1").
- [ ] AC6: `tracking_items_summary(order, width, buf)` gives `"2 Cheeseburger, 1 Cola, 1 Ap..."`.

**Milestone M1, Engine room, reached after this story.**
