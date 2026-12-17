# Layered architecture & module dependencies

Arrows mean "depends on / calls". Dependencies point downwards only.

```mermaid
flowchart TB
    subgraph UI["UI layer  (src/ui)"]
        direction LR
        scr_main[scr_main] --- scr_order[scr_order] --- scr_payment[scr_payment]
        scr_tracking[scr_tracking] --- scr_find[scr_find] --- scr_report[scr_report] --- scr_help[scr_help]
        widgets[widgets]
        term["term.h<br/>(back buffer)"]
        term_win32["term_win32.c<br/>Win32 Console API"]
        term_ansi["term_ansi.c<br/>optional, Linux"]
    end

    subgraph APP["App layer  (src/app)"]
        app["app.c<br/>router + AppContext"]
        config["config.c<br/>FFS.INI"]
    end

    subgraph CORE["Core / domain  (src/core)"]
        menu[menu] 
        cart[cart]
        payment[payment]
        tracking[tracking]
        stats[stats]
        receipt[receipt]
        report[report]
    end

    subgraph STORE["Storage  (src/store)"]
        store_if["store.h<br/>Store interface (vtable)"]
        store_file["store_file.c<br/>flat .DAT files (default)"]
        store_odbc["store_odbc.c<br/>MSSQL via ODBC (optional)"]
        recfile["recfile.c<br/>fixed-record file I/O"]
        record["record.c<br/>struct to record bytes"]
    end

    subgraph UTIL["Util  (src/util)"]
        money[money] --- datetime[datetime] --- clock[clock] --- codec[codec] --- strutil[strutil] --- log[log]
    end

    main["main.c"] --> app
    main --> config
    app --> UI
    scr_order --> widgets --> term
    term -.implemented by.-> term_win32
    term -.implemented by.-> term_ansi
    UI --> CORE
    app --> CORE
    payment --> cart
    payment --> store_if
    tracking --> store_if
    stats --> store_if
    report --> stats
    menu --> store_if
    store_if -.implemented by.-> store_file
    store_if -.implemented by.-> store_odbc
    store_file --> recfile --> codec
    store_file --> record --> codec
    CORE --> UTIL
    STORE --> UTIL

    disk[("DATA/<br/>MENU.DAT<br/>SEQ.DAT<br/>ORDyyyymm.DAT")]
    mssql[("MSSQL Server<br/>FastFood DB")]
    files[("RECEIPTS/*.TXT<br/>REPORTS/*.TXT")]
    recfile --> disk
    store_odbc --> mssql
    receipt --> files
    report --> files
```

**Rules enforced by review:** `core/` and `store/` never include anything from `ui/` or `app/`.
`store/` may include only the pure-data headers `core/types.h` and `core/menu_seed.h` from `core/`.
Only `term_win32.c` includes `<windows.h>`. Only `store_odbc.c` includes `<sql.h>`.
