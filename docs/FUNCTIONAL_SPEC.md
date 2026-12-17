# Functional Specification

## 1. Context

A single counter terminal in a small fast-food restaurant. One **Cashier** operates it. There is no
login, no manager role and no network. The program is started in the morning and left running. All
data is stored locally on the terminal.

Shop name, currency symbol and VAT rate come from `FFS.INI` (see [DATA_STORAGE.md §7](DATA_STORAGE.md#7-configuration-file-ffsini)).

## 2. Menu

The menu has three categories. It is seeded on first run into `DATA/MENU.DAT`. v1 has no menu-editing
UI: to change the menu, edit the seed table in `src/core/menu_seed.c` and delete `MENU.DAT`, or use the
optional `--reseed` command-line flag. Removed items are marked `active = 0`, never deleted, so
history still resolves.

| ID | Category | Name | Price |
|----|----------|------|------:|
| 101 | Burger | Classic Burger | 4.50 |
| 102 | Burger | Cheeseburger | 5.00 |
| 103 | Burger | Double Bacon Burger | 6.90 |
| 104 | Burger | Crispy Chicken Burger | 5.20 |
| 105 | Burger | Veggie Burger | 4.80 |
| 201 | Drink | Cola | 1.80 |
| 202 | Drink | Orange Soda | 1.80 |
| 203 | Drink | Lemonade | 2.00 |
| 204 | Drink | Vanilla Milkshake | 3.20 |
| 205 | Drink | Coffee | 1.50 |
| 301 | Dessert | Apple Pie | 2.20 |
| 302 | Dessert | Ice Cream Sundae | 2.80 |
| 303 | Dessert | Chocolate Brownie | 2.50 |
| 304 | Dessert | Glazed Donut | 1.60 |

Rules:
- Item ID ranges encode the category: 1xx burger, 2xx drink, 3xx dessert. Category is still stored explicitly.
- Name: max 23 characters (ASCII). Price: positive integer cents, max 99999 (999.99).
- Maximum 64 menu items in total.

## 3. Creating an order

The order is built in memory first (the **cart**). Nothing is written to disk until payment succeeds.

| Rule | Value |
|---|---|
| Max distinct lines per order | 16 |
| Max quantity per line | 20 |
| Min order | at least 1 line with qty >= 1 |
| Adding an item already in the cart | increases that line's qty (no duplicate lines) |
| Price used | price at the time the item is added, copied into the line (*snapshot*) |

Cashier actions on the New Order screen:
- Switch category (Burgers / Drinks / Desserts) with `F2/F3/F4` or `Tab`.
- Select an item by its number key or arrow keys + `Enter` to add qty 1. `+`/`-` change the selected cart line's qty. `Del` removes the line.
- `F9` goes to Payment (only if the cart is not empty).
- `Esc` cancels the cart. It asks "Discard order? (Y/N)" if the cart is not empty. A discarded cart is not stored.

Totals:
- `total = sum(line.qty * line.unit_price)`. Prices **include VAT**.
- `vat = total * VAT_BPS / (10000 + VAT_BPS)`, using integer maths and rounding half up. Shown on the receipt for information only.

## 4. Payment

Payment methods:

**CASH**
1. Screen shows the total. The cashier types the amount tendered (e.g. `20` or `20.00`), or uses quick keys:
   `E` = exact amount, `1` = next whole 1, `5` = next multiple of 5, `0` = next multiple of 10, `2` = 20, `F` = 50.
2. If tendered < total, show "INSUFFICIENT AMOUNT" and stay.
3. Otherwise `change = tendered - total` is displayed large and the order is finalised.

**CARD** (simulated terminal, 90s style)
1. Screen shows "INSERT / SWIPE CARD ... PROCESSING".
2. The cashier simulates the terminal answer: `A` = Approved, `D` = Declined.
3. Declined returns to method selection with the cart intact. Approved finalises the order. `tendered = total`, `change = 0`.

**Finalising** (atomic from the user's point of view):
1. Assign `order_id` (global, ever-increasing) and `ticket_no` (resets to 1 each calendar day, wraps after 999).
2. Set `status = PAID` and record `created` (cart start) and `paid` date/time.
3. Append the order record to `DATA/ORDyyyymm.DAT` (month of the paid date) and update `SEQ.DAT`.
4. Write the receipt to `RECEIPTS/R{order_id:07}.TXT` and show it on screen.
5. Show the big ticket number: "ORDER #042".

If the write fails, show an error box. The cart stays in memory so the cashier can retry. No partial order may be counted.

`Esc` on the payment screen goes back to the cart.

## 5. Order tracking

### 5.1 States

| Status | Meaning | Who sets it |
|---|---|---|
| `PAID` | Paid, waiting for the kitchen | finalise payment |
| `PREPARING` | Kitchen is making it | cashier, `P` |
| `READY` | Ready at the counter, call the number | cashier, `R` |
| `COLLECTED` | Customer took it. Terminal state | cashier, `C` |
| `CANCELLED` | Cancelled and refunded. Terminal state | cashier, `X` + confirm |

Allowed transitions (anything else is rejected with a message):

```
PAID      -> PREPARING | READY | CANCELLED
PREPARING -> READY | CANCELLED
READY     -> COLLECTED | CANCELLED
COLLECTED -> (none)
CANCELLED -> (none)
```

`PAID -> READY` is allowed, for example for a drink-only order. See [order-state-machine.md](diagrams/order-state-machine.md).

Each transition stores a timestamp: `ready_time` when entering READY, and `closed_time` when entering COLLECTED or CANCELLED.
Cancelling asks for a reason: `1` Customer request, `2` Wrong order, `3` Kitchen issue, `4` Other.
The refund method is the same as the payment method. The refund itself is out of scope and only recorded.

### 5.2 Tracking screen
- Lists all **open** orders (`PAID`, `PREPARING`, `READY`) of **today** and **yesterday** (for orders that run past midnight), oldest first.
- Columns: Ticket, Time paid, Waiting (minutes), Items (short summary), Total, Status.
- Waiting time > 10 minutes is shown highlighted (red). The threshold comes from config `LATE_MINUTES`.
- `Up/Down` select, `Enter` shows details, `P/R/C/X` change status, `F5` refreshes. The screen also refreshes after every action.
- The Main Menu shows the open-order count.

### 5.3 Find / reprint
- Search by ticket number (today) or by order ID (any month).
- Shows full order detail with history timestamps. `F8` reprints the receipt (re-written to file and screen, marked `*** COPY ***`).

## 6. Statistics & reports

### 6.1 Which orders count
| Status | Counted in sales/revenue/popularity? | Counted where |
|---|---|---|
| PAID, PREPARING, READY, COLLECTED | **Yes** | "Sales" |
| CANCELLED | **No** | "Cancellations/Refunds" block (count + amount) |

An order belongs to the **date it was paid** (`paid_date`).

### 6.2 Daily report (Z-report)
Input: a date (default today, the cashier may type another `DD.MM.YYYY`).

| Metric | Definition |
|---|---|
| Orders | number of counted orders |
| Revenue | sum of `total` of counted orders |
| VAT included | sum of `vat` of counted orders |
| Average order | Revenue / Orders (0 if none), integer cents, round half up |
| Items sold | sum of `qty` over all lines of counted orders |
| Cash / Card | count and amount per payment method |
| Cancellations | count and amount of CANCELLED orders paid that date |
| Open orders | count of counted orders not yet COLLECTED (warning on a Z-report) |
| Avg. prep time | average `ready_time - paid_time` in minutes for orders that reached READY. Optional, Phase 7 |
| Busiest hour | hour with the most counted orders, plus an ASCII bar chart per hour. Optional, Phase 7 |
| **Per category: Most ordered** | item(s) with the highest total qty, with the qty |
| **Per category: Least ordered** | item(s) with the lowest total qty, with the qty |

### 6.3 Monthly report
Input: a month `MM.YYYY` (default current). Same metrics as daily, aggregated over all days of the month, plus:
- Revenue per day table (day, orders, revenue) with an ASCII bar for revenue.
- Best day (highest revenue) and worst day (lowest revenue among days with at least one order).

### 6.4 Most / least ordered: exact rules
- "Ordered" means **quantity** (units), not number of orders containing the item. 3 cheeseburgers in one order count as 3. The report also shows the order count in brackets as secondary info: `Cheeseburger  37 pcs (21 orders)`.
- Candidate set per category = all **active** menu items of that category, **plus** any inactive item that was sold in the period.
  So an active item that sold 0 appears as least ordered with `0 pcs`. This is intended: it tells the owner what doesn't sell.
- **Ties:** list all tied items, alphabetically, comma-separated. If more than 3 are tied, show the first 3 and `+N more`.
- If a category has no candidates, show `-`.
- If there are no counted orders in the period, show "No sales in this period" and skip the popularity block.

### 6.5 Output
- Reports are shown on screen (scrollable with `PgUp/PgDn`) and saved as plain text:
  `REPORTS/Zyyyymmdd.TXT` (daily) and `REPORTS/Myyyymm.TXT` (monthly). An existing file is overwritten.
- Text files are max 80 columns wide and use ASCII only, so they print on any printer.
- Report generation is read-only and never changes data.

## 7. Receipt format (80-col file, 40-col content, centred)

```
        BURGER BYTE
   12 Main Street, Sofia
----------------------------------------
Order #042            17.12.2026 14:41
Order ID 0001234
----------------------------------------
2 x Cheeseburger             10.00
1 x Cola                      1.80
1 x Apple Pie                 2.20
----------------------------------------
TOTAL                    $   14.00
  incl. VAT 20%          $    2.33
CASH                     $   20.00
CHANGE                   $    6.00
----------------------------------------
      THANK YOU - COME AGAIN!
```

## 8. Non-functional requirements
| Area | Requirement |
|---|---|
| Startup | < 1 s with 12 months of data |
| Report | Monthly report over 20 000 orders in < 2 s (sequential scan) |
| Robustness | A power cut during a write must never corrupt earlier records (see DATA_STORAGE §5) |
| Single instance | A second instance refuses to start (lock file `DATA/FFS.LCK`) |
| Display | Works in a standard Windows console 80x25 or larger; the layout is fixed at 80x25 |
| Encoding | ASCII only in data and files. Box drawing uses ASCII `+-|=` by default, optional CP437 lines via config |
