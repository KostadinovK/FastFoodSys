# CLAUDE.md: instructions for Claude Code

You are implementing **FastFoodSys**, a retro (80s/90s style) text-mode fast-food POS in **pure C99**.
The design is complete and lives in `docs/`. Your job is to implement it phase by phase.

## Read first (in this order)
1. `docs/FUNCTIONAL_SPEC.md`: behaviour and business rules (source of truth for *what*)
2. `docs/ARCHITECTURE.md`: modules, layering, interfaces (source of truth for *how*)
3. `docs/DATA_STORAGE.md`: exact on-disk byte layouts (must be followed exactly)
4. `docs/UI_SCREENS.md`: screen mock-ups and key bindings
5. `docs/IMPLEMENTATION_PLAN.md`: the phase you are working on
6. `docs/CODING_STANDARDS.md`: style and rules

## Toolchain: installed (US-001 done)
GCC and `mingw32-make` are installed and on the user PATH (see "Build & test"). If `gcc` is not found, fully quit and
reopen the terminal or Claude app so it picks up the PATH. Ask the user before installing any other software.

## Workflow
- **The unit of work is a user story.** The backlog is `docs/backlog/README.md` (status board + process)
  with one file per epic (`docs/backlog/E0-*.md` ... `E8-*.md`).
- Take the **first `TODO` story on the board whose dependencies are `DONE`**, set it `IN PROGRESS`, implement
  it, check every AC and the Definition of Done, tick its ACs, set it `DONE` with the date, then report and stop
  (or continue to the next story if the user asked for several). Never work two stories at once.
- Do not implement anything outside the current story's ACs (no gold-plating). If a story is blocked or
  ambiguous, mark it `BLOCKED (reason)` and ask.
- `docs/IMPLEMENTATION_PLAN.md` phases group the stories (Phase P = US-001, Phase 0 = US-002/003, ...).
  Tick a phase's checkboxes when all its stories are done.
- E8 (MSSQL, US-042 to US-044) and US-024 (Linux terminal) are optional: skip them unless the user explicitly asks.
- At the end of each phase: build with zero warnings, run all tests, tick the phase's checkboxes in
  `docs/IMPLEMENTATION_PLAN.md`, and summarise what was done.
- If a spec is ambiguous, choose the simplest behaviour that satisfies it, implement it, and record the
  decision under "Decisions log" at the bottom of `docs/IMPLEMENTATION_PLAN.md`.
- If you change a file format, a record layout, or a public header, **update the matching doc in the
  same change**. Docs and code must never disagree.

## Build & test
Toolchain: **GCC 16.2.0** (WinLibs MinGW-w64 14.0.0, x86_64, UCRT, POSIX threads) with **GNU Make 4.4.1**, installed via
winget package `BrechtSanders.WinLibs.POSIX.UCRT`. Use the `Windows/MinGW` commands below.
```
Windows/MSVC : build.bat            build.bat test        build.bat clean
Windows/MinGW: mingw32-make         mingw32-make test     mingw32-make clean
Static check : mingw32-make analyze (GCC static analyser, MinGW only)
```
- Compile flags: GCC/Clang `-std=c99 -Wall -Wextra -Wpedantic -Werror`; MSVC `/W4 /WX /std:c11`.
  (MSVC has no `/std:c99`; write C99 code that also compiles as C11. Do not use C11-only features.)
- Output binary: `bin/FFS.EXE`. Tests: `bin/ffs_tests.exe`.
- **The project is Windows-only.** Linux code paths in the build files are unsupported and need no testing.

## Hard rules
- **Pure C, standard library only**, plus `<windows.h>` **only** inside `src/ui/term_win32.c`
  (and `<sql.h>/<sqlext.h>` only inside the optional `src/store/store_odbc.c`).
- Layering: `ui -> app -> core -> store -> util`. Lower layers never include higher layers.
  Exception: `store/` may include the pure-data headers `core/types.h` and `core/menu_seed.h`.
  `core/` and `store/` must never print to the screen or read the keyboard.
- **Money is `int32_t` cents.** No `float`/`double` anywhere in money paths.
- **Never `fwrite`/`fread` a whole struct.** Use the codec helpers (`codec_put_u16` etc.) so the byte
  layout matches `docs/DATA_STORAGE.md` exactly (little-endian, no padding).
- No global mutable state except inside clearly-named module-private `static` variables.
- Time is read only through `util/clock.h` (`clock_now()`), so tests can inject a fixed clock.
- Every new core/store function gets a unit test in `tests/`.
- Keep `data/`, `receipts/`, `reports/`, `bin/`, `obj/` out of git (add to `.gitignore` in Phase 0).

## Definition of done (every phase)
- Builds clean on Windows with zero warnings.
- `make test` / `build.bat test` passes.
- No memory errors found by the static analyser: `mingw32-make analyze` is clean.
- The phase's acceptance criteria in `docs/IMPLEMENTATION_PLAN.md` are met and ticked.
