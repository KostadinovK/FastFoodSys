# Epic E4: Terminal UI foundation

Goal: the blue-screen look. A platform-neutral screen buffer, two console backends and the retro widget set.

---

## US-022 Screen buffer and terminal interface
**Type** Enabler · **Size** M · **Depends on** US-003 · **Refs** ARCHITECTURE §4.3, UI_SCREENS §1

**Story**
As the developer, I want to draw into an 80x25 character buffer and only push the changed cells to the console,
so that screens never flicker, just like writing straight into DOS video memory.

**Acceptance criteria**
- [ ] AC1: `ui/term.h` matches ARCHITECTURE §4.3 (keys, 16 colours, functions).
- [ ] AC2: `ui/screen.c` (shared): a back buffer of 80x25 cells (`char ch; uint8_t attr`), a front buffer, and `scr_put(x,y,ch,attr)`, `scr_puts`, `scr_fill_rect`. Writes outside the grid are clipped, never crash.
- [ ] AC3: `term_flush()` calls a backend function only for cells that differ between front and back. The diff logic is unit-tested with a fake backend that records calls.
- [ ] AC4: Attribute = `fg | bg << 4` (DOS style).

---

## US-023 Windows console backend
**Type** Enabler · **Size** M · **Depends on** US-022 · **Refs** ARCHITECTURE §4.3, D6, IMPLEMENTATION_PLAN Phase 4

**Story**
As Maria the cashier, I want the program to run full-screen in the Windows console with proper keys and colours,
so that it feels like a real till.

**Acceptance criteria**
- [ ] AC1: `term_win32.c` is the only file including `<windows.h>`. It is compiled only on Windows.
- [ ] AC2: `term_init` makes a best effort to set the console to 80x25, hides the cursor and saves/restores the original console mode and colours on `term_shutdown`.
- [ ] AC3: Output via `WriteConsoleOutputA` (or per-run `WriteConsoleOutputCharacterA` + attributes).
- [ ] AC4: `term_getkey` maps arrows, PgUp/PgDn, Home/End, Del, Enter, Esc, Tab, Backspace and F1-F12 to `KEY_*`. Printable chars come through as ASCII.
- [ ] AC5: `term_getkey_timeout(ms)` returns -1 on timeout (for the clock and the card "processing" dots).
- [ ] AC6: Ctrl+C restores the console before exit (`SetConsoleCtrlHandler`).
- [ ] AC7: Manual check by the user in Windows Terminal and the classic `conhost`.

---

## US-024 *(Optional)* ANSI terminal backend (Linux/WSL)
> The project is Windows-only (decision of 2026-12-17). Skip this story unless the user asks for it.

**Type** Enabler · **Size** S · **Depends on** US-022 · **Refs** ARCHITECTURE D6

**Story**
As the developer, I want the same UI to run in a Linux/WSL terminal,
so that I can develop and test without a Windows console.

**Acceptance criteria**
- [ ] AC1: `term_ansi.c` uses termios raw mode, ANSI cursor and SGR 16-colour sequences, and `select()` for the timeout.
- [ ] AC2: Parses `ESC [ A/B/C/D`, `ESC [ 5~/6~`, `ESC [ 3~`, `ESC O P..S`, `ESC [ 15~..24~` into `KEY_*`. A lone ESC (no follow-up within 50 ms) is `KEY_ESC`.
- [ ] AC3: The terminal is restored on normal exit and on SIGINT/SIGTERM.
- [ ] AC4: If the terminal is smaller than 80x25, a message asks to enlarge it.

---

## US-025 Retro widgets and widget gallery
**Type** Enabler · **Size** M · **Depends on** US-023 · **Refs** UI_SCREENS §1 (colours, widgets)

**Story**
As Maria the cashier, I want every screen to look and behave the same (title bar, key bar, boxes, messages),
so that I learn the till once and never get lost.

**Acceptance criteria**
- [ ] AC1: `w_titlebar(screen_name)` shows shop name, centred screen name and the date/clock. `w_keybar("F1 Help|F9 Pay|Esc Back")` draws keys highlighted as in UI_SCREENS §1.
- [ ] AC2: `w_frame` with ASCII box chars (CP437 option later in US-037). `w_message(MSG_INFO|MSG_WARN|MSG_ERROR, text)` goes on row 23.
- [ ] AC3: `w_list` is a scrollable list with a selected row, Up/Down/PgUp/PgDn/Home/End, and returns the selected index.
- [ ] AC4: `w_input_money`, `w_input_int`, `w_input_date` are inline edit fields with Backspace, validation and Enter/Esc.
- [ ] AC5: `w_msgbox(title, text, "YN")` is a modal box that returns the key pressed. An error variant uses white on red.
- [ ] AC6: `w_bigtext(x, y, "042")` draws 5-row block digits 0-9 and `.` (for change amounts).
- [ ] AC7: `FFS --demo-ui` shows a gallery of every widget. **When** the user looks at it on Windows, **then** it matches the UI_SCREENS colours and layout.
- [ ] AC8: Layout helpers (centring, truncation) are unit-tested. Drawing is checked manually.
