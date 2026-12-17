# FastFoodSys: Product Backlog

```
=====================================================================
 M E M O R A N D U M                                 PROJECT OFFICE
=====================================================================
 TO      : Development (Claude Code)
 FROM    : Project Manager, FastFoodSys
 DATE    : 17.12.2026
 RE      : Work orders for BURGER BYTE POS v1.0
---------------------------------------------------------------------
 Attached is the complete list of work orders (user stories) for
 POS v1.0. Work them STRICTLY IN THE ORDER LISTED. One story at a
 time. Do not start a story until everything it depends on is DONE.
 When a story is DONE, update the board below and move to the next.
 No gold-plating. If it is not in the acceptance criteria, it is
 not in the story. Questions go in the Decisions log.
=====================================================================
```

## How to work a story (process)

1. Take the **first story on the board with status `TODO`** whose dependencies are all `DONE`.
   Skip stories marked *(Optional)* unless the user asks for them.
2. Set it to `IN PROGRESS` on the board.
3. Read the story file and every document in its **Refs** line.
4. Implement it. Write the tests named in the story **first or together with the code**.
5. Check every **Acceptance Criterion (AC)** and the **Definition of Done** below.
6. Tick the story's ACs in its epic file, set the board status to `DONE`, and fill in the date.
7. Write a short summary (what changed, files touched, test count). If the user asked for commits,
   commit with the message `US-0xx: <title>`.
8. Stop and report if a story is blocked (missing tool, unclear spec). Do not skip ahead silently.

### Definition of Ready (checked by the PM, already true for every story below)
Story has a user value statement, numbered ACs, size, dependencies and doc references.

### Definition of Done (every story)
- [ ] All ACs pass. Unit tests exist for every core/util/store function touched.
- [ ] Builds with **zero warnings** (`-Wall -Wextra -Wpedantic -Werror` / `/W4 /WX`).
- [ ] Full test suite green (`mingw32-make test` or `build.bat test`).
- [ ] Static analyser clean (`mingw32-make analyze`).
- [ ] Follows `docs/CODING_STANDARDS.md` and the layering rules in `CLAUDE.md`.
- [ ] Any change to file formats, headers or behaviour is reflected in `docs/` in the same change.
- [ ] Board updated.

### Sizes
`XS` = under ½ day · `S` = ½-1 day · `M` = 1-2 days · `L` = 3-4 days (one 90s "man-day" = one focused session).

### Story types
**Feature**: visible value for the cashier or owner. **Enabler**: technical groundwork a feature needs.

---

## Status board

| # | ID | Title | Epic | Type | Size | Depends on | Status | Done |
|---|----|-------|------|------|------|------------|--------|------|
| 1 | US-001 | Install and verify the C toolchain | E0 | Enabler | XS | - | DONE | 2026-12-17 |
| 2 | US-002 | Project skeleton and build scripts | E0 | Enabler | S | 001 | DONE | 2026-12-17 |
| 3 | US-003 | Unit-test harness | E0 | Enabler | XS | 002 | DONE | 2026-12-17 |
| 4 | US-004 | Result codes, string helpers, error log | E1 | Enabler | S | 003 | DONE | 2026-12-17 |
| 5 | US-005 | Money: format, parse, VAT | E1 | Enabler | S | 004 | DONE | 2026-12-17 |
| 6 | US-006 | Dates, times and an injectable clock | E1 | Enabler | S | 004 | DONE | 2026-12-17 |
| 7 | US-007 | Binary codec (little-endian) | E1 | Enabler | XS | 004 | DONE | 2026-12-17 |
| 8 | US-008 | Generic fixed-record file (recfile) | E2 | Enabler | M | 006, 007 | DONE | 2026-12-17 |
| 9 | US-009 | Menu file with first-run seed | E2 | Feature | S | 008 | DONE | 2026-12-17 |
| 10 | US-010 | Order and ticket numbering (SEQ.DAT) | E2 | Feature | S | 008 | TODO | |
| 11 | US-011 | Order record encode/decode (568 bytes) | E2 | Enabler | S | 007 | TODO | |
| 12 | US-012 | Monthly order files: append and scan | E2 | Enabler | M | 008, 011 | TODO | |
| 13 | US-013 | Find and update an order by ID | E2 | Enabler | S | 012 | TODO | |
| 14 | US-014 | Crash safety and damaged-file detection | E2 | Feature | S | 012 | TODO | |
| 15 | US-015 | Browse the menu by category | E3 | Feature | XS | 009 | TODO | |
| 16 | US-016 | Build an order (cart) | E3 | Feature | M | 015, 005 | TODO | |
| 17 | US-017 | Take a cash payment | E3 | Feature | S | 016 | TODO | |
| 18 | US-018 | Finalise a paid order | E3 | Feature | M | 017, 010, 012 | TODO | |
| 19 | US-019 | Print a receipt | E3 | Feature | S | 018 | TODO | |
| 20 | US-020 | Change an order's status | E3 | Feature | M | 013, 018 | TODO | |
| 21 | US-021 | List open orders | E3 | Feature | S | 020 | TODO | |
| 22 | US-022 | Screen buffer and terminal interface | E4 | Enabler | M | 003 | TODO | |
| 23 | US-023 | Windows console backend | E4 | Enabler | M | 022 | TODO | |
| 24 | US-024 | *(Optional)* ANSI terminal backend (Linux/WSL) | E4 | Enabler | S | 022 | TODO | |
| 25 | US-025 | Retro widgets and widget gallery | E4 | Enabler | M | 023 | TODO | |
| 26 | US-026 | Start-up and main menu | E5 | Feature | S | 025, 009 | TODO | |
| 27 | US-027 | New Order screen | E5 | Feature | L | 026, 016 | TODO | |
| 28 | US-028 | Payment screens: cash, card, confirmation | E5 | Feature | L | 027, 018, 019 | TODO | |
| 29 | US-029 | Order Tracking screen | E5 | Feature | M | 026, 021 | TODO | |
| 30 | US-030 | Find and reprint an order | E5 | Feature | S | 026, 019, 013 | TODO | |
| 31 | US-031 | Statistics engine | E6 | Enabler | M | 012, 009 | TODO | |
| 32 | US-032 | Most and least ordered per category | E6 | Feature | S | 031 | TODO | |
| 33 | US-033 | Daily Z-report | E6 | Feature | M | 032, 025 | TODO | |
| 34 | US-034 | Monthly report | E6 | Feature | M | 033 | TODO | |
| 35 | US-035 | Shop settings file (FFS.INI) | E7 | Feature | S | 026 | TODO | |
| 36 | US-036 | One terminal, one program (lock) and fatal error screen | E7 | Feature | S | 026, 014 | TODO | |
| 37 | US-037 | Help screens, monochrome and line-drawing modes | E7 | Feature | S | 035 | TODO | |
| 38 | US-038 | Busiest hour and kitchen prep time | E7 | Feature | S | 033 | TODO | |
| 39 | US-039 | End-of-day backup | E7 | Feature | XS | 033 | TODO | |
| 40 | US-040 | Demo data generator and performance check | E7 | Enabler | S | 034 | TODO | |
| 41 | US-041 | Full business-day acceptance test (release v1.0) | E7 | Feature | S | 001-040 except 024 | TODO | |
| 42 | US-042 | *(Optional)* MSSQL database schema | E8 | Enabler | XS | 041 | TODO | |
| 43 | US-043 | *(Optional)* MSSQL storage backend via ODBC | E8 | Feature | L | 042 | TODO | |
| 44 | US-044 | *(Optional)* Backend parity test and data import | E8 | Enabler | M | 043 | TODO | |

Status values: `TODO` · `IN PROGRESS` · `DONE` · `BLOCKED (reason)`.

## Epics

| Epic | File | Goal | Plan phase |
|---|---|---|---|
| E0 | [E0-setup.md](E0-setup.md) | Machine can build and test C code | P, 0 |
| E1 | [E1-foundations.md](E1-foundations.md) | Money, time, bytes, strings that never lie | 1 |
| E2 | [E2-storage.md](E2-storage.md) | Data survives restarts and power cuts | 2 |
| E3 | [E3-orders-core.md](E3-orders-core.md) | Order, pay, track: the business logic | 3 |
| E4 | [E4-terminal-ui.md](E4-terminal-ui.md) | The blue-screen look | 4 |
| E5 | [E5-cashier-screens.md](E5-cashier-screens.md) | Cashier can run the counter | 5 |
| E6 | [E6-reports.md](E6-reports.md) | Owner knows the numbers | 6 |
| E7 | [E7-polish-release.md](E7-polish-release.md) | Ready for opening day | 7 |
| E8 | [E8-mssql-optional.md](E8-mssql-optional.md) | Optional: data in MSSQL Server | 8 |

## Milestones

| Milestone | Reached after | What the customer can see |
|---|---|---|
| **M1: Engine room** | US-021 | All business logic works and is tested, no screens yet |
| **M2: First sale** | US-028 | A cashier can take and pay for an order on screen |
| **M3: Counter ready** | US-030 | Full order, pay, track, find cycle |
| **M4: Owner's numbers** | US-034 | Daily and monthly reports |
| **M5: v1.0 Release** | US-041 | Accepted for opening day |
| M6: SQL option | US-044 | Same system on MSSQL Server |

## Personas
- **Maria, the Cashier**: works the counter at lunch rush. Needs speed: number keys, no mouse, big totals, no surprises.
- **Georgi, the Owner**: looks at the Z-report every evening and the monthly report on the 1st. Wants to know what sells and what doesn't.
- **The Developer** (Claude Code): builds it. Enabler stories are written for this persona.
