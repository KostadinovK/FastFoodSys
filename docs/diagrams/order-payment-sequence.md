# Create & pay order: sequence

```mermaid
sequenceDiagram
    autonumber
    actor C as Cashier
    participant SO as scr_order
    participant CT as cart (core)
    participant SP as scr_payment
    participant PY as payment (core)
    participant ST as Store (store_file)
    participant RC as receipt (core)
    participant FS as Disk

    C->>SO: [1] New Order
    SO->>CT: cart_init()
    loop until F9
        C->>SO: item key / +/- / Del
        SO->>CT: cart_add / cart_set_qty / cart_remove
        CT-->>SO: FFS_OK or FFS_ERR_FULL
        SO-->>C: redraw cart + total
    end
    C->>SO: F9 Pay
    SO->>SP: show total

    alt CASH
        C->>SP: tendered amount / quick key
        SP->>PY: payment_cash(cart, tendered)
        PY-->>SP: change or FFS_ERR_INSUFFICIENT
    else CARD
        SP-->>C: "INSERT / SWIPE CARD ... PROCESSING"
        C->>SP: A (approved) / D (declined)
        opt declined
            SP-->>C: red box, back to method selection
        end
    end

    SP->>PY: payment_finalise(cart, method, tendered)
    PY->>ST: next_ids(today)
    ST->>FS: read+write SEQ.DAT, fflush
    ST-->>PY: order_id, ticket_no
    PY->>PY: build Order (status PAID, timestamps, snapshot lines, VAT)
    PY->>ST: order_append(order)
    ST->>FS: write record @ end of ORDyyyymm.DAT, fflush
    ST->>FS: update header count, fflush
    ST-->>PY: FFS_OK
    alt write failed
        PY-->>SP: FFS_ERR_IO
        SP-->>C: "DISK ERROR - RETRY? Y/N" (cart kept)
    else ok
        PY-->>SP: Order
        SP->>RC: receipt_build(order)
        RC-->>SP: TextBuf
        SP->>FS: RECEIPTS/R0001234.TXT
        SP-->>C: big ticket number + change + receipt
    end
```

## Tracking: status change

```mermaid
sequenceDiagram
    actor C as Cashier
    participant SC as scr_tracking
    participant TR as tracking (core)
    participant ST as Store

    SC->>TR: tracking_open_orders(today)
    TR->>ST: order_scan(yesterday..today) (backwards from end)
    ST-->>TR: visitor callbacks
    TR-->>SC: open orders sorted by paid time
    C->>SC: select #041, press R
    SC->>TR: tracking_set_status(41, READY)
    TR->>TR: tracking_can_transition(PREPARING, READY)?
    TR->>ST: order_get -> modify -> order_update (in place, binary search)
    ST-->>TR: FFS_OK
    TR-->>SC: FFS_OK
    SC-->>C: "#041 -> READY. Call number 41!"
```
