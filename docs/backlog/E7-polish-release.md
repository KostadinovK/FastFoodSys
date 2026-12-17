# Epic E7: Polish and release

Goal: ready for opening day. Settings, safety, help, extra report metrics, backup and the final acceptance test.

---

## US-035 Shop settings file (FFS.INI)
**Type** Feature · **Size** S · **Depends on** US-026 · **Refs** DATA_STORAGE §7

**Story**
As Georgi the owner, I want shop name, address, currency, VAT and the "late order" time in a simple settings file,
so that I can change them with Notepad without a programmer.

**Acceptance criteria**
- [ ] AC1: `config_load(path, &cfg)` parses `KEY=VALUE`, `;` comments, whitespace and blank lines. Keys are case-insensitive.
- [ ] AC2: All keys from DATA_STORAGE §7. Defaults apply when a key is missing. An invalid value (e.g. `VAT_BPS=abc`) logs a warning and uses the default.
- [ ] AC3: **Given** FFS.INI does not exist, **then** it is created from `FFS.INI.sample` (committed to the repo) on first start.
- [ ] AC4: Unknown keys are written to FFS.LOG as a warning.
- [ ] AC5: All screens, receipts and reports use the config (shop name, currency, VAT, LATE_MINUTES, DATA_DIR).
- [ ] AC6: Tests in `test_config.c`.

---

## US-036 One terminal, one program (lock) and fatal error screen
**Type** Feature · **Size** S · **Depends on** US-026, US-014 · **Refs** FUNCTIONAL_SPEC §8, ARCHITECTURE D8, §7, UI_SCREENS §10

**Story**
As Georgi the owner, I want the till to refuse to start twice and to tell me clearly when a data file is damaged,
so that two copies can never write over each other and I never lose data silently.

**Acceptance criteria**
- [ ] AC1: Start-up creates `DATA/FFS.LCK` exclusively (PID and start time inside). It is deleted on normal exit.
- [ ] AC2: **Given** the lock exists, **then** the message "FastFoodSys is already running (started 17.12.2026 08:01). Use --force-unlock if it crashed." and exit code 3.
- [ ] AC3: `--force-unlock` removes a stale lock after a Y/N confirm.
- [ ] AC4: **Given** a corrupt data file, **then** the fatal screen from UI_SCREENS §10 names the file and reason, and the program exits with code 2 after a key press.
- [ ] AC5: The exclusive-create code is isolated in a small platform helper (`platform_win32.c` / `platform_posix.c`).

---

## US-037 Help screens, monochrome and line-drawing modes
**Type** Feature · **Size** S · **Depends on** US-035 · **Refs** UI_SCREENS §1, §9

**Story**
As Maria the cashier, I want F1 to show the keys for the screen I'm on,
so that a new colleague can use the till on their first shift.

**Acceptance criteria**
- [ ] AC1: F1 on every screen opens a help box with that screen's keys. Esc returns to exactly where I was.
- [ ] AC2: `COLOR=0` gives the light-green-on-black "green screen" mode, with the selection shown inverted. Every screen stays readable.
- [ ] AC3: `BOX_STYLE=CP437` uses single/double line-drawing characters (the console code page is set to 437 in the Win32 backend). ASCII stays the default.
- [ ] AC4: Manual test of every screen in both modes.

---

## US-038 Busiest hour and kitchen prep time
**Type** Feature · **Size** S · **Depends on** US-033 · **Refs** FUNCTIONAL_SPEC §6.2 (optional metrics), UI_SCREENS §7

**Story**
As Georgi the owner, I want to see my busiest hour and how long the kitchen takes on average,
so that I can plan staff for the lunch rush.

**Acceptance criteria**
- [ ] AC1: Busiest hour = hour with the most counted orders. Ties go to the earliest hour. It is shown as `12:00-13:00 (31 orders)`.
- [ ] AC2: An ASCII bar chart per hour on page 2 of the daily report (hours with 0 orders inside opening time are shown, and leading/trailing empty hours are hidden).
- [ ] AC3: Avg prep time = average of `ready_time - paid_time` in minutes (1 decimal) for orders that reached READY. `-` if none.
- [ ] AC4: Also in the monthly report.
- [ ] AC5: Fixture tests and updated golden files.

---

## US-039 End-of-day backup
**Type** Feature · **Size** XS · **Depends on** US-033 · **Refs** DATA_STORAGE §5 "Backup"

**Story**
As Georgi the owner, I want one key on the Z-report to copy today's data to a backup folder,
so that a broken disk doesn't cost me my history.

**Acceptance criteria**
- [ ] AC1: F7 on the daily report copies `DATA/*.DAT` to `BACKUP/yyyymmdd/` (created if missing) with binary copies in standard C.
- [ ] AC2: It shows "Backup done: 4 files, 1.2 MB -> BACKUP\20261217". Errors show in red and are logged.
- [ ] AC3: A test verifies that the copied files are byte-identical.

---

## US-040 Demo data generator and performance check
**Type** Enabler · **Size** S · **Depends on** US-034 · **Refs** ARCHITECTURE §8, FUNCTIONAL_SPEC §8

**Story**
As the developer, I want to fill a test folder with a realistic month of orders,
so that reports can be demonstrated and their speed proven before opening day.

**Acceptance criteria**
- [ ] AC1: `tools/gen_demo_data.c` (`make demo`): `gen_demo_data <data_dir> <from dd.mm.yyyy> <days> <orders_per_day> [seed]`.
- [ ] AC2: Lunch (12-14) and dinner (18-20) peaks, 1-5 lines per order, burgers more popular than desserts, ~2% cancelled, ~35% card. It uses the real `Store` API.
- [ ] AC3: The same seed produces the same data.
- [ ] AC4: **Given** 31 days x 650 orders (~20 000), **then** the monthly report renders in < 2 s and the main menu opens in < 1 s. Write the measured times into the Decisions log.
- [ ] AC5: Never writes into the real `DATA/` unless the path is given explicitly.

---

## US-041 Full business-day acceptance test (release v1.0)
**Type** Feature · **Size** S · **Depends on** US-001 to US-040 · **Refs** all docs, `docs/MANUAL_TEST.md`

**Story**
As Georgi the owner, I want to walk through a full day at the counter on a fresh install,
so that I can sign off v1.0 for opening day.

**Acceptance criteria**
- [ ] AC1: `docs/MANUAL_TEST.md` is complete: fresh clone, then build, first start (menu seeded, FFS.INI created), 10 orders mixed cash/card, tracking of all of them (one cancelled, one left open), find and reprint, Z-report, monthly report, backup, exit, restart (numbering continues), second instance refused.
- [ ] AC2: Every expected value in the script is written down beforehand (totals, counts, most/least) and matches.
- [ ] AC3: Zero compiler warnings on the Windows toolchain. All tests green. `make asan` clean on Linux/WSL if available.
- [ ] AC4: README "Quick start" verified word for word. Version string `v1.0` in the title bar and `--version`.
- [ ] AC5: All boards in `docs/backlog/README.md` and checkboxes in `IMPLEMENTATION_PLAN.md` are up to date.
- [ ] AC6: The user runs the manual test and signs off. This is the only story whose final AC needs the user.

**Milestone M5, v1.0 Release, reached after this story.**
