# FastFoodSys

A simple fast-food point-of-sale (POS) system written in **pure C**, built the way a
counter terminal from the late 80s / early 90s would be: a full-screen, keyboard-driven
**80x25 text-mode console application** with blue screens, box frames and
function-key shortcuts, storing its data in **flat binary record files** on disk.

There is one role, the **Cashier**. The cashier can:

1. **Take an order**: pick burgers, drinks and desserts from the menu, set quantities and review the total.
2. **Take payment**: cash (with change calculation) or card (simulated terminal), then print a receipt.
3. **Track orders**: move each paid order through `PAID -> PREPARING -> READY -> COLLECTED`, or cancel/refund it.
4. **Run reports**: daily (Z-report) and monthly statistics. These cover order count, revenue, average ticket, payment split, refunds, and the **most and least ordered** burger, drink and dessert with how many times each was ordered.

```
+==============================================================================+
| BURGER BYTE  POS v1.0                                 17.12.2026     14:41   |
+==============================================================================+
|                                                                              |
|                    +----------------------------------+                      |
|                    |          MAIN  MENU              |                      |
|                    |                                  |                      |
|                    |   [1]  New Order                 |                      |
|                    |   [2]  Order Tracking   (3 open) |                      |
|                    |   [3]  Find / Reprint Order      |                      |
|                    |   [4]  Daily Report  (Z)         |                      |
|                    |   [5]  Monthly Report            |                      |
|                    |                                  |                      |
|                    |   [0]  Exit                      |                      |
|                    +----------------------------------+                      |
|                                                                              |
+------------------------------------------------------------------------------+
| F1 Help   1-5 Select   0/ESC Exit                          Cashier: STATION1 |
+------------------------------------------------------------------------------+
```

---

## Key decisions (summary)

| Topic | Decision | Why |
|---|---|---|
| Language | ISO **C99**, no third-party libraries | "Pure C", builds with MSVC or MinGW/GCC |
| UI | Full-screen text UI, 80x25, keyboard only | Authentic 80s/90s POS feel |
| Platform layer | Win32 Console API (primary), ANSI/POSIX fallback | Runs natively on Windows; tests and dev also work on Linux |
| Storage | **Fixed-length binary record files** (`MENU.DAT`, `ORDyyyymm.DAT`, `SEQ.DAT`) | This is how 80s/90s POS and dBase-era apps stored data. Zero dependencies, nothing to install |
| MSSQL | Optional **later phase** via ODBC behind the same storage interface | Kept possible, but not required to run the system |
| Money | Integer **cents** (`int32_t`), never floating point | No rounding bugs |
| Memory | Fixed-size arrays, almost no `malloc` | Period-correct and simple to reason about |

Full reasoning: [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).

---

## Documentation map

Read the docs in this order:

| # | Document | Contents |
|---|---|---|
| 1 | [CLAUDE.md](CLAUDE.md) | Working rules for Claude Code (build, test, conventions, workflow) |
| 2 | [docs/FUNCTIONAL_SPEC.md](docs/FUNCTIONAL_SPEC.md) | What the system does: menu, orders, payment, tracking, statistics rules |
| 3 | [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | Layers, modules, folder layout, interfaces, key decisions |
| 4 | [docs/DATA_STORAGE.md](docs/DATA_STORAGE.md) | Exact binary file formats, record layouts, crash safety, optional MSSQL schema |
| 5 | [docs/UI_SCREENS.md](docs/UI_SCREENS.md) | Every screen as an 80x25 mock-up, with key bindings and colours |
| 6 | [docs/IMPLEMENTATION_PLAN.md](docs/IMPLEMENTATION_PLAN.md) | Phased build plan with tasks and acceptance criteria |
| 7 | [docs/CODING_STANDARDS.md](docs/CODING_STANDARDS.md) | C style, error handling, naming, testing rules |
| 8 | [docs/backlog/README.md](docs/backlog/README.md) | **Product backlog**: 44 user stories in 9 epics, status board, Definition of Done |

### Diagrams (`docs/diagrams/`, Mermaid)

| Diagram | File |
|---|---|
| Layered architecture & module dependencies | [architecture.md](docs/diagrams/architecture.md) |
| Data model (records & relations) | [data-model.md](docs/diagrams/data-model.md) |
| Order lifecycle state machine | [order-state-machine.md](docs/diagrams/order-state-machine.md) |
| Create & pay order sequence | [order-payment-sequence.md](docs/diagrams/order-payment-sequence.md) |
| Statistics / report generation sequence | [report-sequence.md](docs/diagrams/report-sequence.md) |
| Screen navigation flow | [screen-flow.md](docs/diagrams/screen-flow.md) |

Mermaid renders natively on GitHub and in VS Code (with the *Markdown Preview Mermaid Support* extension).

---

## Prerequisites

You need a **C compiler**. Nothing else is required (no database, no libraries).
If you don't have one, follow **Phase P** in [docs/IMPLEMENTATION_PLAN.md](docs/IMPLEMENTATION_PLAN.md#phase-p-prerequisites-toolchain-setup-do-this-before-writing-any-code).
In short:

```bat
winget search winlibs
winget install --id <WinLibs MinGW-w64 UCRT x86_64 package id> -e
REM open a NEW terminal, then:
gcc --version
mingw32-make --version
```

## Quick start (once implemented)

```bat
REM Windows, Visual Studio "Developer Command Prompt" (MSVC)
build.bat            & REM builds bin\FFS.EXE
build.bat test       & REM builds and runs unit tests
bin\FFS.EXE

REM Windows, MinGW / GCC
mingw32-make
mingw32-make test
```

```sh
# Linux / WSL (ANSI terminal backend, for development and tests)
make && make test && ./bin/ffs
```

On first run the program creates `DATA\` with a seeded menu. Receipts go to
`RECEIPTS\` and reports to `REPORTS\` as plain text files.

---

## Out of scope (v1)

Multiple roles/logins, menu editing UI, item sizes/modifiers ("no onions"), combos/discounts,
networked multi-terminal operation, real card terminal or printer integration, kitchen display.
These are listed as possible extensions in [docs/IMPLEMENTATION_PLAN.md](docs/IMPLEMENTATION_PLAN.md#future-extensions).
