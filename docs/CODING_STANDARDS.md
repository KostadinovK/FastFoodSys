# Coding Standards

## Language & compiler
- ISO **C99** subset that also compiles as C11 under MSVC (`/std:c11`). No VLAs, no compiler extensions,
  no `_Generic`, no C11 threads/atomics.
- Allowed headers: the C standard library. `<windows.h>` only in `ui/term_win32.c` (and lock/backup helpers in a
  `platform_win32.c` if needed). No POSIX headers in `src/` (the project is Windows-only). ODBC headers only in `store/store_odbc.c`.
  Tests: directory headers (`<direct.h>`, `<io.h>`, POSIX) only in `tests/test_tmpdir.c`.
- Warnings are errors: `-Wall -Wextra -Wpedantic -Werror` / `/W4 /WX`.
- MSVC: define `_CRT_SECURE_NO_WARNINGS` in the build, but still use bounded functions (`snprintf`, own `str_copy`).

## Naming
| Thing | Style | Example |
|---|---|---|
| Files | `snake_case.c` | `store_file.c` |
| Functions | `module_verb_noun` | `cart_add`, `order_encode`, `w_msgbox` |
| Types | `PascalCase` | `OrderLine`, `AppContext` |
| Enum values / macros | `UPPER_SNAKE` | `ST_READY`, `FFS_MAX_LINES` |
| Module-private | `static`, no prefix needed | `static int find_line(...)` |

## Structure
- One module = one `.h` + one `.c`. The header has an include guard `FFS_<MODULE>_H`, contains only what other modules need, and gets a short comment per function.
- Functions <= ~60 lines. Screens may split into `static` helpers (`draw_*`, `handle_key_*`).
- `const` on every pointer parameter that is not modified.
- Use `<stdint.h>` fixed-width types for anything persisted. Plain `int` for loop counters/indices.

## Errors & memory
- Fallible functions return `FfsResult`. Outputs go through pointers, and outputs are left unchanged on error.
- Check every `fopen/fread/fwrite/fseek/fflush` return value.
- Prefer fixed-size arrays and caller-provided buffers. `malloc` is allowed only in `TextBuf` (growable line buffer). Free it on every path.
- No `exit()` outside `main.c`.
- Strings: always bounded (`snprintf`, `str_copy`). Never `strcpy`, `strcat`, `sprintf` or `gets`.

## Formatting
- 4 spaces, no tabs, K&R braces, max 100 columns, braces always (even single-line `if`).
- Comments: `/* */` for doc comments in headers. `//` is OK inside functions.

## Tests
- Every public core/util/store function has at least one test. Bugs get a regression test first.
- Tests must not depend on the real clock, the real `DATA/` folder or test order. Each store test creates and removes its own `tests/tmp/<name>/`.
- Golden text files live in `tests/golden/`.

## Commits (if Claude Code commits)
Small commits per task, message `phaseN: <what>` (e.g. `phase2: order encode/decode + tests`).
