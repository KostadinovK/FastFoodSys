# Epic E6: Reports

Goal: Georgi knows the numbers. Statistics are pure core logic over `order_scan` and are tested with hand-calculated fixtures.
**FUNCTIONAL_SPEC §6 is the contract.**

---

## US-031 Statistics engine
**Type** Enabler · **Size** M · **Depends on** US-012, US-009 · **Refs** FUNCTIONAL_SPEC §6.1-6.3, IMPLEMENTATION_PLAN Phase 6 (Stats struct), diagrams/report-sequence.md

**Story**
As Georgi the owner, I want the till to add up orders, money and items for any day or month,
so that I don't have to count paper tickets at night.

**Acceptance criteria**
- [ ] AC1: `stats_compute(store, menu, n, from, to, &stats)` streams orders via `order_scan`. Memory use does not grow with the order count.
- [ ] AC2: Counted = PAID, PREPARING, READY, COLLECTED. CANCELLED only feeds `cancel_n/cancel_amt`.
- [ ] AC3: It fills orders, revenue, vat, avg_order (round half up), items sold, cash/card count and amount, open_n (counted but not COLLECTED), per-hour counts, per-day orders and revenue, and per item qty / orders / revenue.
- [ ] AC4: An order belongs to its **paid_date**.
- [ ] AC5: Fixture day (put it in `tests/fixtures.c`): 6 orders including 1 cancelled, 1 card, 1 still READY and 1 paid the next day. Every field equals the values written out in the test comment.
- [ ] AC6: Best/worst day helpers for the month: the worst day ignores days with 0 orders.

---

## US-032 Most and least ordered per category
**Type** Feature · **Size** S · **Depends on** US-031 · **Refs** FUNCTIONAL_SPEC §6.4, diagrams/report-sequence.md (algorithm)

**Story**
As Georgi the owner, I want to see the best and worst selling burger, drink and dessert, with how many were sold,
so that I know what to promote and what to take off the menu.

**Acceptance criteria**
- [ ] AC1: `stats_most` and `stats_least` per category return the item ids (ties included) and the qty.
- [ ] AC2: Popularity is by **qty** (pieces). The number of orders is available as secondary info.
- [ ] AC3: Candidates = active items of the category **plus** inactive items with qty > 0 in the period.
- [ ] AC4: **Given** Veggie Burger is active and sold 0, **then** it is least ordered with 0.
- [ ] AC5: **Given** two drinks tie on the highest qty, **then** both are returned, sorted A-Z.
- [ ] AC6: Formatting helper: up to 3 names, then `+N more`. An empty category gives `-`.
- [ ] AC7: **Given** no counted orders in the period, **then** the report shows "No sales in this period" (flag on Stats).
- [ ] AC8: Tests for every case above.

---

## US-033 Daily Z-report
**Type** Feature · **Size** M · **Depends on** US-032, US-025 · **Refs** UI_SCREENS §7, FUNCTIONAL_SPEC §6.2, §6.5

**Story**
As Georgi the owner, I want an end-of-day report on screen and as a printable text file,
so that I can close the day and keep a paper record.

**Acceptance criteria**
- [ ] AC1: `report_build_day(stats, menu, cfg, &tb)` creates 80-column ASCII text with the header block, cash/card, cancellations, open-orders warning and the most/least table, as in UI_SCREENS §7 (page 1). Page 2 is the per-item table.
- [ ] AC2: Golden test `tests/golden/z_report_fixture.txt`, built from the US-031 fixture.
- [ ] AC3: Screen: the date defaults to today, and Enter lets me type `DD.MM.YYYY`. Invalid dates are refused with a message. PgUp/PgDn page.
- [ ] AC4: The report is saved automatically to `REPORTS/Zyyyymmdd.TXT` (overwritten) and "Saved: ..." is shown. F8 re-saves.
- [ ] AC5: **Given** open orders exist for that date, **then** a yellow line "WARNING: 2 orders not yet collected".
- [ ] AC6: Generating the report never writes to `DATA/`. A test compares file checksums before and after.

---

## US-034 Monthly report
**Type** Feature · **Size** M · **Depends on** US-033 · **Refs** UI_SCREENS §8, FUNCTIONAL_SPEC §6.3

**Story**
As Georgi the owner, I want the same numbers for a whole month, with a day-by-day revenue chart,
so that I can see trends and my best and worst days.

**Acceptance criteria**
- [ ] AC1: Input `MM.YYYY`, defaulting to the current month.
- [ ] AC2: The same header and most/least block as daily, computed for day 1 to the last day of the month.
- [ ] AC3: A per-day table with orders, revenue and an ASCII `#` bar scaled to the best day (max 30 chars). Days without orders show `0`.
- [ ] AC4: Best day and worst day lines (FUNCTIONAL_SPEC §6.3).
- [ ] AC5: Saved as `REPORTS/Myyyymm.TXT`. Golden test from a generated 30-day fixture.
- [ ] AC6: **Given** a month with no data file, **then** "No sales in this period".

**Milestone M4, Owner's numbers, reached after this story.**
