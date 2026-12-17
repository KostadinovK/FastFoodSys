# Statistics / report generation

Reports are read-only. Orders are streamed through a visitor callback, so memory use is constant
regardless of how many orders a month has.

```mermaid
sequenceDiagram
    actor C as Cashier
    participant SR as scr_report
    participant SS as stats (core)
    participant ST as Store
    participant RP as report (core)
    participant FS as Disk

    C->>SR: [4] Daily report, date 17.12.2026
    SR->>SS: stats_compute(menu, 20261217, 20261217)
    SS->>ST: order_scan(from, to, visitor)
    ST->>FS: open ORD202612.DAT, sequential fread
    loop every record with from <= paid_date <= to
        ST->>SS: visitor(order)
        alt status == CANCELLED
            SS->>SS: cancel_n++, cancel_amt += total
        else counted
            SS->>SS: orders++, revenue, vat, pay split, per_hour, day[], prep time
            SS->>SS: per line: items_by_id[item].qty += qty, .orders++, .revenue
        end
    end
    ST-->>SS: FFS_OK
    SS-->>SR: Stats
    SR->>SS: stats_most / stats_least for BURGER, DRINK, DESSERT
    Note over SS: candidates = active items of category<br/>+ inactive items sold in period<br/>ties -> alphabetical, max 3 + "+N more"
    SR->>RP: report_build_day(stats, menu)
    RP-->>SR: TextBuf (80-col lines)
    SR->>FS: REPORTS/Z20261217.TXT
    SR-->>C: paged report on screen
```

## Most / least ordered algorithm

```mermaid
flowchart TD
    A[Stats.items_by_id filled from scan] --> B{for category c}
    B --> C["candidates = menu items with category c<br/>where active == 1 OR qty > 0"]
    C --> D{candidates empty?}
    D -- yes --> E["show '-'"]
    D -- no --> F["max_q = max qty, min_q = min qty"]
    F --> G["most = all with qty == max_q<br/>least = all with qty == min_q"]
    G --> H["sort names A-Z<br/>print first 3, then '+N more'"]
    H --> I["print 'name  qty (orders)'"]
```
