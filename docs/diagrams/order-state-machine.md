# Order lifecycle state machine

The cart exists only in memory. An order is written to disk only when payment succeeds, entering `PAID`.

```mermaid
stateDiagram-v2
    direction LR

    state "CART (memory only)" as CART
    state "PAYMENT (memory only)" as PAYMENT

    [*] --> CART : New Order
    CART --> CART : add / qty +- / remove
    CART --> [*] : Esc + confirm (discarded, not stored)
    CART --> PAYMENT : F9 (cart not empty)
    PAYMENT --> CART : Esc / card declined -> back
    PAYMENT --> PAID : cash tendered >= total<br/>or card approved<br/>[order_id, ticket assigned, record appended]

    PAID --> PREPARING : P
    PAID --> READY : R (e.g. drinks only)
    PREPARING --> READY : R [ready_time set]
    READY --> COLLECTED : C [closed_time set]

    PAID --> CANCELLED : X + reason
    PREPARING --> CANCELLED : X + reason
    READY --> CANCELLED : X + reason

    COLLECTED --> [*]
    CANCELLED --> [*]

    note right of PAID
        Counted in sales:
        PAID, PREPARING, READY, COLLECTED
        Not counted: CANCELLED
        (reported as refunds)
    end note
```

| From \ To | PREPARING | READY | COLLECTED | CANCELLED |
|---|:-:|:-:|:-:|:-:|
| PAID | yes | yes | - | yes |
| PREPARING | - | yes | - | yes |
| READY | - | - | yes | yes |
| COLLECTED | - | - | - | - |
| CANCELLED | - | - | - | - |
