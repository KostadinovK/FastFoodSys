# Data model

Logical model. In the file backend, `ORDER_LINE` is **embedded** in the `ORDER` record (max 16 slots)
and orders are partitioned into one file per paid month (`ORDyyyymm.DAT`). In the optional MSSQL
backend, lines are a separate table.

```mermaid
erDiagram
    MENU_ITEM ||--o{ ORDER_LINE : "is snapshotted into"
    ORDER ||--|{ ORDER_LINE : "contains 1..16"
    SEQUENCE ||--o{ ORDER : "issues order_id + ticket_no"

    MENU_ITEM {
        u16 id PK "101..399, 1xx burger 2xx drink 3xx dessert"
        u8 category "1 BURGER, 2 DRINK, 3 DESSERT"
        u8 active "0 or 1, never deleted"
        i32 price "cents, VAT included"
        char24 name "max 23 chars"
    }

    ORDER {
        u32 order_id PK "global, strictly increasing"
        u16 ticket_no "1..999, resets daily"
        u8 status "1 PAID 2 PREPARING 3 READY 4 COLLECTED 5 CANCELLED"
        u8 pay_method "1 CASH, 2 CARD"
        u32 created_date "yyyymmdd"
        u32 created_time "hhmmss"
        u32 paid_date "yyyymmdd - stats key + file partition"
        u32 paid_time "hhmmss"
        u32 ready_time "hhmmss, 0 = not yet"
        u32 closed_date "collected or cancelled"
        u32 closed_time
        i32 total "cents"
        i32 vat "cents, included in total"
        i32 tendered "cents"
        i32 change "cents"
        u8 line_count "1..16"
        u8 cancel_reason "0 none 1 customer 2 wrong 3 kitchen 4 other"
    }

    ORDER_LINE {
        u16 item_id FK
        u8 qty "1..20"
        u8 category "snapshot"
        i32 unit_price "snapshot, cents"
        char24 name "snapshot"
    }

    SEQUENCE {
        u32 last_order_id
        u32 ticket_date "yyyymmdd"
        u16 last_ticket_no
    }
```

## Physical files

```mermaid
flowchart LR
    subgraph DATA["DATA/"]
        M["MENU.DAT<br/>hdr 16B + 32B x n"]
        Q["SEQ.DAT<br/>hdr 16B + 12B x 1"]
        O1["ORD202611.DAT<br/>hdr 16B + 568B x n"]
        O2["ORD202612.DAT<br/>hdr 16B + 568B x n"]
        L["FFS.LCK / FFS.LOG"]
    end
    R["RECEIPTS/R0001234.TXT"]
    P["REPORTS/Z20261217.TXT<br/>REPORTS/M202612.TXT"]
```
