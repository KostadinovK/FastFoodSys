# Screen navigation flow

Each box is one screen function `ScreenId scr_xxx(AppContext *)`. The router in `app.c` loops until `SCR_EXIT`.
`F1` (Help) is available on every screen and returns to the calling screen.

```mermaid
flowchart TD
    START([Start FFS.EXE]) --> INIT["Init: config, lock, store, menu seed"]
    INIT -->|corrupt data / locked| FATAL[Fatal error screen] --> END([Exit])
    INIT --> MAIN

    MAIN["MAIN MENU"]
    MAIN -->|1| ORDER["NEW ORDER<br/>(cart)"]
    MAIN -->|2| TRACK["ORDER TRACKING"]
    MAIN -->|3| FIND["FIND / REPRINT"]
    MAIN -->|4| ZREP["DAILY REPORT (Z)"]
    MAIN -->|5| MREP["MONTHLY REPORT"]
    MAIN -->|0 / Esc + Y| END

    ORDER -->|F9 cart not empty| PAYSEL["PAYMENT<br/>method selection"]
    ORDER -->|Esc + Y discard| MAIN
    PAYSEL -->|1| CASH["CASH<br/>tendered input"]
    PAYSEL -->|2| CARD["CARD<br/>simulated terminal"]
    PAYSEL -->|Esc| ORDER
    CASH -->|Esc| PAYSEL
    CARD -->|D declined| PAYSEL
    CASH -->|tendered >= total| DONE["ORDER CONFIRMED<br/>ticket # + change + receipt"]
    CARD -->|A approved| DONE
    DONE -->|Enter| ORDER
    DONE -->|M| MAIN

    TRACK -->|Enter| DETAIL["Order detail popup"] --> TRACK
    TRACK -->|X| CANCEL["Cancel confirm + reason"] --> TRACK
    TRACK -->|Esc| MAIN

    FIND -->|F8| REPRINT["Reprint receipt (COPY)"] --> FIND
    FIND -->|Esc| MAIN

    ZREP -->|Enter| ZDATE["Enter date"] --> ZREP
    ZREP -->|F7| BACKUP["Backup DATA"] --> ZREP
    ZREP -->|Esc| MAIN
    MREP -->|Enter| MDATE["Enter month"] --> MREP
    MREP -->|Esc| MAIN
```
