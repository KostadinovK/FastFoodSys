# Epic E5: Cashier screens

Goal: Maria can run the counter. Each story ends with a short manual test the user can follow; add it to `docs/MANUAL_TEST.md`.
Screens only call core functions. They contain no business rules.

---

## US-026 Start-up and main menu
**Type** Feature · **Size** S · **Depends on** US-025, US-009 · **Refs** ARCHITECTURE §5, UI_SCREENS §2, diagrams/screen-flow.md

**Story**
As Maria the cashier, I want the till to start straight into a simple numbered main menu,
so that I can get to work with one key press.

**Acceptance criteria**
- [ ] AC1: `app.c` has `AppContext` and a router loop: `ScreenId scr_xxx(AppContext*)` until `SCR_EXIT`.
- [ ] AC2: `main.c` start-up: defaults config (FFS.INI comes in US-035), creates `DATA/ RECEIPTS/ REPORTS/` if missing, opens the store, loads the menu and starts the terminal. Shutdown happens in reverse order.
- [ ] AC3: The main menu matches the README mock-up, with keys 1-5 and 0/Esc. It shows the open-order count from `tracking_open_orders`.
- [ ] AC4: **Given** open orders exist, **when** I press 0, **then** "3 orders still open. Exit anyway? (Y/N)".
- [ ] AC5: The clock in the title bar updates every 30 s without key presses.
- [ ] AC6: `--reseed` flag: rewrites MENU.DAT from the seed after a Y/N confirm on the console.
- [ ] AC7: Unbuilt menu entries show "Not available yet" until their story is done.

---

## US-027 New Order screen
**Type** Feature · **Size** L · **Depends on** US-026, US-016 · **Refs** UI_SCREENS §3, FUNCTIONAL_SPEC §3

**Story**
As Maria the cashier, I want to build an order with number keys and see the cart and total on the same screen,
so that I can take an order as fast as the customer talks.

**Acceptance criteria**
- [ ] AC1: Layout as in UI_SCREENS §3: category tabs, item list left, cart right, items and TOTAL bottom-right.
- [ ] AC2: F2/F3/F4 switch category. Tab toggles focus between item list and cart.
- [ ] AC3: Number keys 1-9 add the n-th item of the current category (qty 1). Arrows + Enter do the same.
- [ ] AC4: In the cart: `+`/`-` change qty, `-` at qty 1 asks "Remove line? Y/N", and `Del` removes.
- [ ] AC5: Limits show as a yellow message: "Max 20 per item", "Max 16 lines per order".
- [ ] AC6: F9 with an empty cart shows "Order is empty". Otherwise it goes to Payment (US-028; until then "Not available yet").
- [ ] AC7: Esc with a non-empty cart asks "Discard order? (Y/N)". Y returns to the main menu with the cart cleared.
- [ ] AC8: Manual test: build the order 2 Cheeseburger, 1 Cola, 1 Apple Pie, then the total shows 14.00.

---

## US-028 Payment screens: cash, card, confirmation
**Type** Feature · **Size** L · **Depends on** US-027, US-018, US-019 · **Refs** UI_SCREENS §4, FUNCTIONAL_SPEC §4, diagrams/order-payment-sequence.md

**Story**
As Maria the cashier, I want to take cash or card, see the change in big digits, and give the customer their number,
so that payment is quick and mistakes are impossible.

**Acceptance criteria**
- [ ] AC1: The method selection screen shows AMOUNT DUE large, the item count and VAT. Keys 1 Cash, 2 Card, Esc back to the cart (cart kept).
- [ ] AC2: Cash: tendered input plus quick keys (E,1,5,0,2,F). Insufficient shows "INSUFFICIENT AMOUNT". Enter on a valid amount finalises.
- [ ] AC3: Card: "INSERT / SWIPE CARD ... PROCESSING" with dots animating every 400 ms. `A` approves and finalises. `D` shows a red "CARD DECLINED" box and returns to method selection.
- [ ] AC4: After a successful finalise: cash shows CHANGE in `w_bigtext`. Then the confirmation screen shows the ticket number in big digits, the receipt on the right and the "Saved: RECEIPTS\R...TXT" line.
- [ ] AC5: Enter starts a new order. M goes to the main menu. F8 reprints (copy).
- [ ] AC6: **Given** saving fails, **then** "DISK ERROR - ORDER NOT SAVED. RETRY? (Y/N)". Y retries, N returns to payment with the cart intact. The error is written to FFS.LOG.
- [ ] AC7: Manual test: three orders (cash exact, cash with change, card declined then approved). Tickets #001-#003 and three receipt files exist.

**Milestone M2, First sale, reached after this story.**

---

## US-029 Order Tracking screen
**Type** Feature · **Size** M · **Depends on** US-026, US-021 · **Refs** UI_SCREENS §5, FUNCTIONAL_SPEC §5

**Story**
As Maria the cashier, I want one board with all open orders and single keys to move them on,
so that I can call out ready numbers and nobody waits too long.

**Acceptance criteria**
- [ ] AC1: Layout as in UI_SCREENS §5: the header counts per status and columns Ticket, Paid, Wait, Items, Total, Status. Orders are oldest first.
- [ ] AC2: Orders waiting longer than `LATE_MINUTES` (default 10) are drawn white on red.
- [ ] AC3: P / R / C on the selected row call `tracking_set_status`. Success gives e.g. "#041 -> READY. Call number 41!". An invalid transition gives a yellow message naming both states.
- [ ] AC4: X opens the cancel box with amount, method and reason keys 1-4. Esc aborts.
- [ ] AC5: Collected and cancelled orders disappear from the list. The selection moves to the next row.
- [ ] AC6: Enter shows a detail popup (all lines and timestamps). F5 refreshes. Wait times refresh with the clock tick.
- [ ] AC7: Manual test: move one order PAID -> READY -> COLLECTED and cancel one with reason 2.

---

## US-030 Find and reprint an order
**Type** Feature · **Size** S · **Depends on** US-026, US-019, US-013 · **Refs** UI_SCREENS §6, FUNCTIONAL_SPEC §5.3

**Story**
As Maria the cashier, I want to look up any order by ticket number or order ID and reprint its receipt,
so that I can settle a customer's question or lost receipt on the spot.

**Acceptance criteria**
- [ ] AC1: 1 = by ticket number (today's orders), 2 = by order ID (any month).
- [ ] AC2: The detail box shows everything in UI_SCREENS §6, including all timestamps and the cancel reason if any.
- [ ] AC3: Not found shows "No order #57 today" / "Order ID 1234 not found".
- [ ] AC4: F8 reprints a copy: the receipt file is rewritten with `*** COPY ***` and shown on screen.
- [ ] AC5: Manual test: after a restart of the program, find yesterday's order by ID and reprint it.

**Milestone M3, Counter ready, reached after this story.**
