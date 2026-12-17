# Implementation Plan

> **Work is done story by story from [backlog/README.md](backlog/README.md).** This plan groups the
> stories into phases and keeps the technical checklists. Mapping: P = US-001 · 0 = US-002/003 · 1 = US-004-007 ·
> 2 = US-008-014 · 3 = US-015-021 · 4 = US-022-025 · 5 = US-026-030 · 6 = US-031-034 · 7 = US-035-041 · 8 = US-042-044.

Work through the phases **in order**. Each phase ends in a runnable, tested state. Tick the boxes
as you go. Estimated size is a rough guide for one developer, or one Claude Code session per phase.

| Phase | Goal | Size |
|---|---|---|
| P | **Prerequisites: install and verify the C toolchain (no code yet)** | XS |
| 0 | Scaffold, build scripts, test harness | S |
| 1 | Util: money, datetime, clock, codec, strutil, log, result | S |
| 2 | Storage: recfile + file backend + menu seed + sequence | M |
| 3 | Core domain: cart, payment/finalise, tracking state machine, receipt | M |
| 4 | Terminal layer + widgets (Win32) | M |
| 5 | Screens: main, order, payment, tracking, find | L |
| 6 | Statistics + daily/monthly reports | M |
| 7 | Config, lock file, help, polish, demo-data generator, backup | M |
| 8 | *(Optional)* MSSQL backend via ODBC | M |

---

## Phase P: Prerequisites (toolchain setup), do this BEFORE writing any code

The machine starts with **no C compiler installed**. Nothing in Phase 0+ may begin until this phase passes.
Only install software. Do not create source files in this phase.

**Default choice: GCC (MinGW-w64) from WinLibs via `winget`.** It is light (~250 MB), usually needs no
admin rights, includes `mingw32-make`, and uses the same flags as the Linux build.

- [x] Check what already exists: `where gcc`, `where cl`, `where mingw32-make`, `winget --version`.
      If a working GCC (>= 9) or MSVC is already on PATH, skip the install and go to verification.
- [x] Find the package: `winget search winlibs`. Pick the **MinGW-w64 UCRT, x86_64** (POSIX threads) GCC
      package and show the exact package id to the user before installing.
- [x] Install: `winget install --id <package-id> -e --accept-source-agreements --accept-package-agreements`.
- [x] PATH: winget usually adds GCC to PATH, but the **current terminal will not see it**. Ask the user
      to close the terminal, open a new one and restart Claude Code in `C:\Repos\FastFoodSys`. Then continue.
      If `gcc` is still not found, locate `gcc.exe` (e.g. under `%LOCALAPPDATA%\Microsoft\WinGet\Packages\`)
      and tell the user which `bin` folder to add to their user PATH. Do not edit PATH silently.
- [x] Verify (in the new terminal):
  ```bat
  gcc --version
  mingw32-make --version
  ```
- [x] Smoke test: create `tests/tmp/hello.c` containing a C99 `int main(void)` that prints `OK`, build it with
      `gcc -std=c99 -Wall -Wextra -Wpedantic -Werror -o tests/tmp/hello.exe tests/tmp/hello.c`, run it, then delete
      both files (this is the only code allowed in Phase P).
- [x] Record the result in CLAUDE.md under "Build & test": the toolchain, GCC version and the
      commands to use. Add a row to the "Decisions log" below.

**Alternative: MSVC** (only if the user asks for it, e.g. to use the Visual Studio debugger). Run
`winget search "Visual Studio Build Tools"`, install it with the **"Desktop development with C++"**
workload (`--override "--add Microsoft.VisualStudio.Workload.VCTools --includeRecommended --passive"`).
This needs admin rights (UAC prompt) and 2-6 GB. After installing, builds must run from
"Developer PowerShell / Developer Command Prompt for VS" so `cl` is on PATH. Verify with `cl` (prints the version banner).

**Rules for this phase**
- Ask the user before every install command. Never disable security software or change system settings beyond PATH guidance.

**Accept:** `gcc --version` (or `cl`) works in a fresh terminal. The smoke test prints `OK` with zero warnings.
CLAUDE.md states the chosen toolchain.

## Phase 0: Scaffold
- [x] Create the folder layout from ARCHITECTURE §2 (empty `.c/.h` stubs with header guards are fine).
- [x] `Makefile`: targets `all` (`bin/ffs[.exe]`), `test` (`bin/ffs_tests`, then run it), `asan`, `clean`.
      Autodetect Windows (`OS=Windows_NT`): use `term_win32.c`, otherwise `term_ansi.c`.
- [x] `build.bat`: if `cl` is on PATH, compile with MSVC (`/W4 /WX /std:c11 /nologo /Fe:bin\FFS.EXE`),
      otherwise call `mingw32-make`. Arguments: `test`, `clean`.
- [x] `tests/test.h` mini framework + `tests/test_main.c` that runs all suites and returns non-zero on failure.
- [x] `.gitignore` additions: `bin/ obj/ data/ DATA/ receipts/ RECEIPTS/ reports/ REPORTS/ BACKUP/ FFS.INI tests/tmp/`.
- [x] `main.c` prints "FastFoodSys v0.0" and exits 0.

**Accept:** `make && make test` (and `build.bat`, `build.bat test`) succeed with 0 warnings. One dummy test passes.

## Phase 1: Util
- [x] `result.h/.c`: `FfsResult` + `ffs_result_str`.
- [x] `money`: `money_format(int32_t cents, char *buf, size_t n)` gives `"1 284.60"` (space as thousands separator);
      `money_parse("20", &c)`, `("20.5")`, `("20.50")` all OK; `("abc")`, `("-1")`, `("20.555")` give FFS_ERR_INVALID;
      `money_vat_included(total, bps)` with round half up.
- [x] `datetime`: pack/unpack, `dt_is_valid_date`, `dt_add_days(yyyymmdd, n)` (month/leap-year aware),
      `dt_minutes_between(d1,t1,d2,t2)`, `dt_format_date` (`DD.MM.YYYY`), `dt_parse_date`, `dt_days_in_month`.
- [x] `clock`: `clock_now(&date,&time)` using `time()`/`localtime()`. `clock_set_fixed(d,t)` / `clock_clear_fixed()`.
- [x] `codec`: put/get u8, u16, u32, i32 (LE), `codec_put_str(buf,&pos,s,N)` / `codec_get_str`.
- [x] `strutil`: `str_copy` (always NUL-terminates), `str_pad_right`, `str_center`, `str_truncate_ellipsis`.
- [x] `log`: `log_error(fmt, ...)` appends `yyyy-mm-dd hh:mm:ss message` to `DATA/FFS.LOG`.

**Accept:** tests cover every function including edge cases: 0, negative, max values, 29.02 leap/non-leap,
31.12 -> 01.01, `20261231 + 1`.

## Phase 2: Storage (file backend)
- [x] `recfile`: `recfile_open(path, magic, rec_size, create_if_missing, &rf)`, `recfile_count`,
      `recfile_read(i, buf)`, `recfile_write(i, buf)`, `recfile_append(buf)` (protocol DATA_STORAGE §5), `recfile_close`.
- [ ] Encoders/decoders: `menu_encode/decode` (32 B), `seq_encode/decode` (12 B), `order_encode/decode` (568 B).
- [ ] `store_file.c` implementing every `Store` function. Month-file routing by `paid_date`.
- [ ] `order_update` and `order_get` use binary search by `order_id` (DATA_STORAGE §6).
- [ ] `order_scan(from,to)` streams across month boundaries (e.g. 28.11 - 03.12).
- [x] `menu_seed.c`: the 14 items of FUNCTIONAL_SPEC §2. Seeding happens if `MENU.DAT` is missing.
- [ ] `SEQ.DAT` rebuild from `ORD*.DAT` max id when missing.

**Accept (tests in `tests/tmp/`):**
- [ ] Round-trip encode/decode of a full 16-line order is byte-exact, and the encoded size is 568.
- [ ] A known order encodes to a hard-coded expected byte prefix (guards layout drift).
- [ ] 1 000 appended orders can each be found with `order_get`. Updating #500 changes only #500.
- [ ] Ticket resets on the date change. 999 wraps to 1. order_id is strictly increasing across restarts.
- [ ] Simulated torn append (extra trailing bytes) opens fine, and the count is unchanged.
- [ ] Bad magic / wrong record size / truncated file give `FFS_ERR_CORRUPT`.

## Phase 3: Core domain
- [ ] `menu.c`: `menu_by_id`, `menu_list_category(cat, out[], &n)` (active only, sorted by id).
- [ ] `cart.c`: `cart_init`, `cart_add(item)` (merges into an existing line), `cart_set_qty`, `cart_remove`,
      `cart_total`, `cart_item_count`, `cart_is_empty`. Enforces the 16-line and 20-qty limits (`FFS_ERR_FULL`).
- [ ] `payment.c`: `payment_cash(cart, tendered, &change)` (`FFS_ERR_INSUFFICIENT`), quick-amount helpers
      (`next 1/5/10`), `payment_finalise(ctx, cart, method, tendered, &order_out)`: ids -> build Order -> append.
- [ ] `tracking.c`: `tracking_can_transition(from,to)`, `tracking_set_status(store, order_id, new, reason)`
      (sets ready/closed timestamps, rejects invalid transitions with `FFS_ERR_STATE`), and
      `tracking_open_orders(store, today, out[], max, &n)`.
- [ ] `receipt.c`: `receipt_build(order, cfg, is_copy, TextBuf *out)`, plus a save-to-file helper.

**Accept:**
- [ ] Every allowed/forbidden transition is tested (the table in FUNCTIONAL_SPEC §5.1).
- [ ] Cart merge, limits and totals are tested. VAT for 14.00 @ 20% = 2.33.
- [ ] Finalise writes exactly one record with correct ids/timestamps (fixed clock).
- [ ] Receipt golden-text test matches FUNCTIONAL_SPEC §7.

## Phase 4: Terminal + widgets
- [ ] `term_win32.c`: `GetStdHandle`, `SetConsoleScreenBufferSize`/`SetConsoleWindowInfo` to 80x25 (best effort),
      hidden cursor, `WriteConsoleOutputA` from the back buffer, `ReadConsoleInputA` key mapping (arrows, F1-F12, Del, PgUp/Dn),
      and `WaitForSingleObject` for `term_getkey_timeout`.
- *(Optional, US-024, only if the user asks)* `term_ansi.c`: raw mode via termios, ESC sequences for cursor/colour (16-colour SGR), parsing of
      `ESC [ A`, `ESC O P` etc. into `KEY_*`, and `select()` for the timeout. Restore the terminal on exit and on SIGINT.
- [ ] Back buffer with dirty-cell diffing in `term.c` (shared).
- [ ] Widgets from UI_SCREENS §1, including `w_bigtext` digit font.
- [ ] A `--demo-ui` flag shows a widget gallery screen for manual checks.

**Accept:** the widget gallery renders correctly on the Windows console. No flicker
when the clock ticks. The terminal is restored after exit and after Ctrl+C.

## Phase 5: Screens
- [ ] `app.c` router + `AppContext`. `main.c` wiring (config defaults for now).
- [ ] `scr_main`, `scr_order`, `scr_payment` (cash, card, confirmation), `scr_tracking`, `scr_find`, exactly as in UI_SCREENS.
- [ ] Status-bar messages for every action and error.
- [ ] Disk error during finalise shows the retry box. The cart is kept.

**Accept (manual script, write it into `docs/MANUAL_TEST.md`):**
- [ ] Create 3 orders (cash exact, cash with change, card approved after one decline).
- [ ] Move them through tracking (one PAID->READY direct, one cancelled with a reason).
- [ ] Find by ticket and by id. Reprint shows `*** COPY ***`.
- [ ] Restart the program: the open orders and ticket counter continue correctly.

## Phase 6: Statistics & reports
- [ ] `stats.c`:
  ```c
  typedef struct { uint16_t item_id; int32_t qty; int32_t orders; int32_t revenue; } ItemStat;
  typedef struct {
      uint32_t from, to;
      int32_t orders, items, revenue, vat, avg_order;
      int32_t cash_n, cash_amt, card_n, card_amt, cancel_n, cancel_amt, open_n;
      int32_t per_hour[24];
      int32_t prep_minutes_sum, prep_n;
      ItemStat items_by_id[FFS_MAX_MENU_ITEMS]; int item_n;
      /* monthly */ int32_t day_orders[32], day_revenue[32];
  } Stats;
  FfsResult stats_compute(Store *s, const MenuItem *menu, int menu_n, uint32_t from, uint32_t to, Stats *out);
  int stats_most(const Stats *st, const MenuItem *menu, int n, Category c, uint16_t ids[], int max, int32_t *qty);
  int stats_least(...same...);   /* candidate + tie rules: FUNCTIONAL_SPEC §6.4 */
  ```
- [ ] `report.c`: `report_build_day`, `report_build_month` into a `TextBuf` (80-col lines), plus save to `REPORTS/`.
- [ ] `scr_report.c`: date/month input, paging, auto-save, `F8` re-save.

**Accept (fixed fixtures):**
- [ ] Fixture day: known orders, including a cancelled one and one from the next day. Every metric matches hand-calculated values.
- [ ] Most/least with ties, more than 3 tied (`+N more`), a zero-sale active item, an inactive item that was sold, and an empty category.
- [ ] Month over a month file with 30 days of data. Best/worst day are correct. Days with no orders are excluded from worst.
- [ ] No sales in the period shows the "No sales in this period" text.
- [ ] Golden-text test of a full Z-report.

## Phase 7: Polish
- [ ] `config.c`: parse `FFS.INI` (DATA_STORAGE §7). Create it from `FFS.INI.sample` if missing. Validate values with defaults on error.
- [ ] Lock file + `--force-unlock`. Fatal screens for corrupt data.
- [ ] `scr_help` context help. Monochrome mode. CP437 box mode.
- [ ] Optional metrics: busiest hour bar chart, avg prep time.
- [ ] `F7` backup of `DATA/*.DAT` to `BACKUP/yyyymmdd/`.
- [ ] `tools/gen_demo_data.c` (`make demo`): N days of random but plausible orders (lunch/dinner peaks, 2% cancellations).
- [ ] Performance check: a 20 000-order month report renders in < 2 s.

**Accept:** fresh clone, then build, run, a full business day by the manual script, Z-report, month
report, restart. Everything is consistent. Zero warnings. All tests green. Static analyser clean.

## Phase 8 (optional): MSSQL via ODBC
- [ ] `store_odbc.c` implementing `Store` with prepared statements and transactions (DATA_STORAGE §8).
- [ ] `sql/schema.sql` with the DDL. Seed the menu the same way as the file backend.
- [ ] Build flag `FFS_ODBC=1` (`build.bat odbc`), linking `odbc32.lib`. Runtime `BACKEND=ODBC`.
- [ ] Parity test: run the same scripted order set against both backends. `Stats` results must be identical.
- [ ] `tools/export_odbc`: import existing `.DAT` files into MSSQL.

---

## Future extensions
Menu editor (manager role with PIN) · item sizes/modifiers · combos & discounts · kitchen printer /
kitchen display on a second terminal · ESC/POS receipt printer · end-of-month archive & purge ·
CSV export of reports · multi-terminal over a shared network drive with record locking.

## Decisions log
*(Claude Code: append decisions made during implementation here: date, decision, reason.)*

| Date | Decision | Reason |
|---|---|---|
| 2026-12-17 | Flat binary files default, MSSQL optional Phase 8 | Retro authenticity, zero dependencies |
| 2026-12-17 | Toolchain: GCC (MinGW-w64, WinLibs) via winget by default; MSVC only on request | No compiler on the machine; lightest install, same flags as Linux |
| 2026-12-17 | Installed GCC 16.2.0 + GNU Make 4.4.1 from winget package `BrechtSanders.WinLibs.POSIX.UCRT` (no LLVM variant) | Matches the planned UCRT/x86_64/POSIX build; Clang is not needed |
| 2026-12-17 | Platform source files are selected by suffix (`*_win32.c` vs `*_ansi.c`/`*_posix.c`) in `Makefile` and `build.bat` | New platform files need no build changes |
| 2026-12-17 | `make asan` stops with an error on Windows | MinGW GCC has no AddressSanitizer; it must run on Linux |
| 2026-12-17 | Empty folders are kept in git with `.gitkeep` until their first module arrives | US-002 AC1 wants the folders but no empty stubs |
| 2026-12-17 | Test framework adds `RUN_TEST(name)` and lives in `tests/test.c`; a failed assertion ends only its own test | Suites need a way to list tests; a test that is never listed fails the build (unused function) |
| 2026-12-17 | `test_tmpdir` uses `<direct.h>`/`<io.h>` on Windows, not `<windows.h>` | Keeps the "`<windows.h>` only in `term_win32.c`" rule |
| 2026-12-17 | The project is Windows-only: Linux dropped from the Definition of Done, US-024 optional, `mingw32-make analyze` (GCC `-fanalyzer`) replaces `make asan` as the memory check | Decided by the user: the POS only ever runs on Windows |
| 2026-12-17 | `util/clock` starts in US-004 with only `clock_now()`; the fixed clock and its tests stay in US-006 | `log_error` needs a timestamp, and time may only be read through `util/clock.h` |
| 2026-12-17 | `log_error` writes nothing until `log_set_path` is called | Tests and early start-up must never create a real `DATA/` folder |
| 2026-12-17 | The thousands separator is always a space, not configurable | No story or `FFS.INI` key asks for it |
| 2026-12-17 | `money_parse` rejects `"20."`, `".5"` and spaces inside the number | Simplest strict rule; a mistyped amount must never be guessed |
| 2026-12-17 | `money_format` writes an empty string if the buffer is too small | A cut-off amount would look like a different, valid one |
| 2026-12-17 | `dt_parse_date` / `dt_parse_month` need the exact shape `DD.MM.YYYY` / `MM.YYYY` with leading zeros; years 1000-9999 | Simplest rule; keeps every packed date 8 digits long |
| 2026-12-17 | `dt_minutes_between` uses wall-clock time and ignores daylight-saving changes | Records store local time only; affects one hour on two nights a year |
| 2026-12-17 | `recfile_open` creates a file under a temporary name (`MENU.DA$`) and renames it, and only if the system says the file does not exist | A crash or full disk never leaves a half-made `.DAT` file, and an unreadable file is never overwritten |
| 2026-12-17 | Record files are opened unbuffered | A failed write must not reach the disk later on close; 20 000 order reads still take well under 0.1 s |
| 2026-12-17 | `store/` may include `core/types.h` and `core/menu_seed.h`, but no other core header | The store interface is written in terms of these types, and the store seeds the menu when it opens |
| 2026-12-17 | All types of ARCHITECTURE §3 went into `core/types.h` in US-009, including `Order` | The full `Store` interface needs `Order` to compile |
| 2026-12-17 | The menu is always saved as a whole file (`recfile_replace`), with a `MENU.DA~` backup | A power cut during the first run must not leave half a menu that is never seeded again |
