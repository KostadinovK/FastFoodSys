# Epic E0: Setup

Goal: the machine can build and test C code, and the repository has a skeleton every later story fits into.

---

## US-001 Install and verify the C toolchain
**Type** Enabler · **Size** XS · **Depends on** - · **Refs** IMPLEMENTATION_PLAN "Phase P", CLAUDE.md

**Story**
As the developer, I want a working C compiler and `make` on this Windows machine,
so that I can build and test the system before writing any project code.

**Acceptance criteria**
- [x] AC1: **Given** the machine has no compiler, **when** I run `where gcc`, `where cl`, `where mingw32-make` and `winget --version`, **then** I report what exists before installing anything.
- [x] AC2: **Given** no usable compiler, **when** I find the WinLibs MinGW-w64 UCRT x86_64 package with `winget search winlibs`, **then** I show the user the exact package id and get their OK before installing.
- [x] AC3: **Given** the install finished, **when** the user has opened a new terminal and restarted Claude Code, **then** `gcc --version` and `mingw32-make --version` both print versions.
- [x] AC4: **Given** a throw-away `tests/tmp/hello.c`, **when** I build it with `gcc -std=c99 -Wall -Wextra -Wpedantic -Werror`, **then** it compiles without warnings, prints `OK`, and the files are deleted afterwards.
- [x] AC5: The "Build & test" section of `CLAUDE.md` names the toolchain and version, and a Decisions-log row is added.

**Notes**
- Never edit PATH silently. If `gcc` is still not found, tell the user which `bin` folder to add.
- MSVC is the alternative only if the user asks (see the Plan).
- No project code in this story.

---

## US-002 Project skeleton and build scripts
**Type** Enabler · **Size** S · **Depends on** US-001 · **Refs** ARCHITECTURE §2, CLAUDE.md "Build & test"

**Story**
As the developer, I want the folder layout, a `Makefile` and a `build.bat` in place,
so that every later story only adds code and never fights the build.

**Acceptance criteria**
- [x] AC1: Folders `src/util`, `src/store`, `src/core`, `src/app`, `src/ui`, `tests/`, `tools/` exist as in ARCHITECTURE §2. Modules are added by their own stories, not as empty stubs now.
- [x] AC2: `Makefile` has targets `all`, `test`, `asan`, `clean`. It detects Windows (`OS=Windows_NT`) and compiles `term_win32.c` there and `term_ansi.c` elsewhere, once those files exist. Objects go to `obj/`, binaries to `bin/`.
- [x] AC3: `build.bat` uses `cl` if it is on PATH (`/W4 /WX /std:c11 /nologo`), otherwise calls `mingw32-make`. Arguments: none, `test`, `clean`.
- [x] AC4: `src/main.c` prints `FastFoodSys v0.0` and returns 0. **When** I run `mingw32-make` and then `bin\FFS.EXE` (`bin/ffs` on Linux), **then** that line is printed.
- [x] AC5: `.gitignore` gains `bin/ obj/ DATA/ data/ RECEIPTS/ receipts/ REPORTS/ reports/ BACKUP/ FFS.INI tests/tmp/`.
- [x] AC6: `mingw32-make clean` removes `bin/` and `obj/`.

---

## US-003 Unit-test harness
**Type** Enabler · **Size** XS · **Depends on** US-002 · **Refs** ARCHITECTURE §8, CODING_STANDARDS "Tests"

**Story**
As the developer, I want a tiny home-made test framework,
so that every later story can prove its behaviour with `make test`.

**Acceptance criteria**
- [ ] AC1: `tests/test.h` provides `TEST(name)`, `ASSERT_TRUE`, `ASSERT_EQ_INT`, `ASSERT_EQ_STR`, `ASSERT_EQ_MEM` and `RUN_SUITE(fn)`. A failure prints `file:line`, expected vs actual.
- [ ] AC2: `tests/test_main.c` runs all suites and prints a summary like `TESTS: 12 passed, 0 failed`. It exits 0 if all pass and 1 otherwise.
- [ ] AC3: Helpers `test_tmpdir(name, buf)` create a fresh `tests/tmp/<name>/` and `test_rmdir` removes it (portable, standard C plus a small platform helper).
- [ ] AC4: **Given** one passing and one deliberately failing sample test, **when** I run `make test`, **then** the summary and the exit code are correct. Then I remove the failing sample.
- [ ] AC5: `make test` builds the test binary from `src/` (excluding `main.c`) plus `tests/`.
