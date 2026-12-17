# UI Screens

## 1. General layout (every screen)

- Fixed **80 x 25** character grid. Row 0 is the title bar, rows 1-22 are the work area, row 23 is the
  message line and row 24 is the key bar.
- **Title bar** (row 0): shop name + `POS v1.0` left, screen name centred, date `DD.MM.YYYY` and clock `HH:MM` right.
  The clock updates every 30 s using `term_getkey_timeout`.
- **Message line** (row 23): last info (cyan), warning (yellow) or error (white on red).
- **Key bar** (row 24): `F1 Help` plus the screen's keys, in Turbo-Vision style: the key in red/yellow, the label in black on light gray.
- Box drawing: ASCII `+ - | =` by default. With `BOX_STYLE=CP437`, use single/double line characters.

### Colour scheme (classic DOS)
| Element | FG / BG |
|---|---|
| Desktop / work area | WHITE / BLUE |
| Title bar | BLACK / CYAN |
| Key bar | BLACK / LGRAY, keys YELLOW / LGRAY |
| Selected list row | BLACK / CYAN |
| Totals, big numbers | YELLOW / BLUE |
| Late order | WHITE / RED |
| Message box | BLACK / LGRAY, error box WHITE / RED |
| Monochrome mode (`COLOR=0`) | LGREEN on BLACK, selection inverted |

### Common keys
`F1` help · `Esc` back/cancel · `Up/Down` move · `Enter` select/confirm · `PgUp/PgDn` scroll.
Number keys select menu entries directly, without needing Enter.

### Widgets (`ui/widgets.c`)
`w_frame(x,y,w,h,title)`, `w_titlebar(screen_name)`, `w_keybar(const char *keys)` (format `"F1 Help|F9 Pay|Esc Back"`),
`w_message(kind, text)`, `w_list(...)` (scrollable list with selection),
`w_input_money(x,y,&cents)`, `w_input_date(...)`, `w_input_int(...)`,
`w_msgbox(title, text, buttons)` that returns the chosen key, `w_bigtext(x,y,"042")` (5-row block digits for ticket numbers and change).

---

## 2. Main menu (`scr_main.c`)

See the mock-up in the [README](../README.md). Keys `1`-`5`, `0`/`Esc` exit. Exit asks
"Exit FastFoodSys? (Y/N)". If there are open orders, it warns "3 orders still open".

## 3. New order (`scr_order.c`)

```
+==============================================================================+
| BURGER BYTE  POS v1.0          NEW ORDER                 17.12.2026  14:41   |
+==============================================================================+
| [F2] BURGERS  [F3] DRINKS  [F4] DESSERTS     | CURRENT ORDER                 |
+----------------------------------------------+-------------------------------+
|  BURGERS                                     | Qty Item               Amount |
|                                              |                               |
|  1  Classic Burger              4.50         |  2  Cheeseburger        10.00 |
|  2  Cheeseburger                5.00         |> 1  Cola                 1.80 |
|  3  Double Bacon Burger         6.90         |  1  Apple Pie            2.20 |
|  4  Crispy Chicken Burger       5.20         |                               |
|  5  Veggie Burger               4.80         |                               |
|                                              |                               |
|                                              |                               |
|                                              |                               |
|                                              |                               |
|                                              |                               |
|                                              |                               |
|                                              +-------------------------------+
|                                              | Items: 4                      |
|                                              | TOTAL:            $   14.00   |
+----------------------------------------------+-------------------------------+
| Cola added.                                                                  |
| F1 Help  1-9 Add  +/- Qty  Del Remove  Tab Switch  F9 PAY  Esc Cancel        |
+------------------------------------------------------------------------------+
```
- The left pane lists the active category's items (number keys `1`-`9`, or arrows + Enter).
- The right pane shows the cart. `Tab` moves focus between panes, and `>` marks the selected cart line.
- `+`/`-` change the selected line's qty (1..20). `-` at qty 1 asks to remove the line. `Del` removes it.
- Limits are shown as warnings: "Max 20 per item", "Max 16 lines per order".

## 4. Payment: method selection (`scr_payment.c`)

```
+==============================================================================+
| BURGER BYTE  POS v1.0            PAYMENT                 17.12.2026  14:42   |
+==============================================================================+
|                                                                              |
|        +-------------------------------------------------------------+       |
|        |                   AMOUNT DUE                                |       |
|        |                                                             |       |
|        |               $      14.00                                  |       |
|        |                                                             |       |
|        |   4 items  (incl. VAT 20%   $ 2.33)                         |       |
|        +-------------------------------------------------------------+       |
|                                                                              |
|                    [1]  CASH                                                 |
|                    [2]  CARD                                                 |
|                                                                              |
|                                                                              |
| F1 Help  1 Cash  2 Card  Esc Back to order                                   |
+------------------------------------------------------------------------------+
```

### 4.1 Cash
```
|        +-------------------------------------------------------------+       |
|        |  AMOUNT DUE                                $      14.00     |       |
|        |  TENDERED          [     20.00 ]                            |       |
|        |                                                             |       |
|        |  Quick:  E Exact  1 Next 1  5 Next 5  0 Next 10  2 20  F 50 |       |
|        +-------------------------------------------------------------+       |
| Enter Confirm  Bksp Delete  Esc Back                                         |
```
After confirming, a big **CHANGE** box appears with `w_bigtext`. Any key continues to §4.3.

### 4.2 Card
```
|        +-------------------------------------------------------------+       |
|        |             INSERT / SWIPE CARD                             |       |
|        |                                                             |       |
|        |             AMOUNT  $ 14.00                                 |       |
|        |             PROCESSING . . .                                |       |
|        |                                                             |       |
|        |   Terminal response:   [A] Approved    [D] Declined         |       |
|        +-------------------------------------------------------------+       |
```
The dots animate (one per 400 ms) until a key is pressed. Declined shows a red box and returns to method selection.

### 4.3 Order confirmed / receipt
```
|   ORDER NUMBER                         |  RECEIPT                            |
|                                        |        BURGER BYTE                  |
|    ###   #   #  ####                   |   12 Main Street, Sofia             |
|   #   #  #   #      #                  |  ---------------------------------- |
|   #   #  #####   ###                   |  Order #042      17.12.2026 14:42   |
|   #   #      #  #                      |  2 x Cheeseburger           10.00   |
|    ###       #  #####                  |  1 x Cola                    1.80   |
|                                        |  ...                                |
|   Saved: RECEIPTS\R0001234.TXT         |                                     |
| Enter New order   M Main menu   F8 Reprint                                   |
```

## 5. Order tracking (`scr_tracking.c`)

```
+==============================================================================+
| BURGER BYTE  POS v1.0         ORDER TRACKING             17.12.2026  14:55   |
+==============================================================================+
| Open orders: 5          PAID 2   PREPARING 2   READY 1                       |
+------------------------------------------------------------------------------+
| Ticket  Paid   Wait  Items                              Total   Status       |
|------------------------------------------------------------------------------|
|  #038   14:31   24m  1 Double Bacon, 1 Cola              8.70   PREPARING    |  <- red (late)
|  #040   14:38   17m  3 Cheeseburger, 3 Lemonade ...     21.00   PREPARING    |  <- red (late)
|> #041   14:40   15m  1 Coffee, 1 Glazed Donut            3.10   READY        |
|  #042   14:42   13m  2 Cheeseburger, 1 Cola, 1 Ap...    14.00   PAID         |
|  #043   14:52    3m  1 Veggie Burger                     4.80   PAID         |
|                                                                              |
|                                                                              |
|                                                                              |
|                                                                              |
|                                                                              |
+------------------------------------------------------------------------------+
| #041 -> READY. Call number 41!                                               |
| F1 Help  P Preparing  R Ready  C Collected  X Cancel  Enter Detail  F5 Refr  |
+------------------------------------------------------------------------------+
```
- An invalid transition shows a yellow message, e.g. "Order #041 is READY - cannot go to PREPARING".
- `X` opens a confirm box: "Cancel & refund order #042 ($ 14.00 CASH)? Reason: 1 Customer 2 Wrong 3 Kitchen 4 Other / Esc".
- A collected/cancelled order disappears from the list.

## 6. Find / reprint (`scr_find.c`)

```
|  Search by:  [1] Ticket number (today)   [2] Order ID                        |
|  Ticket #: [ 42 ]                                                            |
|  +------------------------------------------------------------------------+  |
|  | Order ID 0001234   Ticket #042   Status COLLECTED   Paid CASH          |  |
|  | Created 14:41:05  Paid 14:42:10  Ready 14:51:40  Closed 14:53:02       |  |
|  |  2 x Cheeseburger         10.00                                        |  |
|  |  1 x Cola                  1.80                                        |  |
|  |  1 x Apple Pie             2.20                                        |  |
|  |  TOTAL  $ 14.00   Tendered $ 20.00   Change $ 6.00                     |  |
|  +------------------------------------------------------------------------+  |
| F1 Help  F8 Reprint receipt  Enter New search  Esc Back                      |
```

## 7. Daily report: Z-report (`scr_report.c`)

```
+==============================================================================+
| BURGER BYTE  POS v1.0      DAILY REPORT (Z)              17.12.2026  22:05   |
+==============================================================================+
|  Date: [17.12.2026]                                       Page 1/2           |
|  ===========================================================================  |
|  Orders ............      142        Items sold ........      389           |
|  Revenue ........... $  1 284.60     Average order .... $    9.05           |
|  VAT included ...... $    214.10     Open orders ......        0           |
|  Cash ......  97 ... $    841.20     Card ......  45 .. $  443.40           |
|  Cancelled ..  3 ... $     27.50                                             |
|  ---------------------------------------------------------------------------  |
|                    MOST ORDERED              LEAST ORDERED                   |
|  BURGERS   Cheeseburger      61 (44)     Veggie Burger      9 (8)            |
|  DRINKS    Cola              88 (70)     Coffee             4 (4)            |
|  DESSERTS  Apple Pie         35 (31)     Glazed Donut,                       |
|                                          Chocolate Brownie  6 (6)            |
|  ---------------------------------------------------------------------------  |
|  Busiest hour: 12:00-13:00 (31 orders)       Avg. prep time: 6.4 min        |
|  (qty = pieces, (n) = number of orders containing the item)                  |
| Saved: REPORTS\Z20261217.TXT                                                 |
| F1 Help  Enter Change date  PgDn Next page  F7 Backup  F8 Re-save  Esc Back  |
+------------------------------------------------------------------------------+
```
Page 2: the per-item table for all items (qty, orders, revenue per item) and the hourly ASCII bar chart:
```
  10:00 ####                 8
  11:00 ############        24
  12:00 ################    31
```

## 8. Monthly report (`scr_report.c`)

Same header block and popularity block as the daily report, for `MM.YYYY`, plus pages with:
```
  Day  Orders   Revenue
  01      128   1 105.30  ##############
  02      141   1 270.90  ################
  ...
  Best day : 13.12.2026  $ 1 702.40      Worst day: 01.12.2026  $ 1 105.30
```

## 9. Help (`scr_help.c`)
A context-sensitive text box listing the keys of the screen it was called from. `Esc` closes it.

## 10. Fatal / error screens
```
+------------------------- ERROR ---------------------------+
|  DATA FILE DAMAGED: DATA\ORD202612.DAT                    |
|  (bad header - record size 512, expected 568)             |
|                                                           |
|  The program will exit. Restore from BACKUP or call       |
|  service.                          Press any key...       |
+-----------------------------------------------------------+
```
