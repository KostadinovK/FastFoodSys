# Epic E1: Foundations

Goal: money, dates, bytes and strings that never lie. Everything here is pure functions with heavy tests.

---

## US-004 Result codes, string helpers, error log
**Type** Enabler · **Size** S · **Depends on** US-003 · **Refs** ARCHITECTURE §4.1, CODING_STANDARDS

**Story**
As the developer, I want one error-code type, safe string functions and an error log,
so that every module reports problems the same way and no buffer can overflow.

**Acceptance criteria**
- [x] AC1: `util/result.h` defines `FfsResult` exactly as in ARCHITECTURE §4.1. `ffs_result_str()` returns a short upper-case text for each code, e.g. `"DISK ERROR"`.
- [x] AC2: `str_copy(dst, n, src)` always NUL-terminates and returns whether the string was truncated.
- [x] AC3: `str_pad_right`, `str_pad_left`, `str_center(width)` and `str_truncate_ellipsis` ("Cheeseburger, Cola, Ap...") work for empty strings, exact width and over-long input.
- [x] AC4: `log_set_path(path)` and `log_error(fmt, ...)` append `yyyy-mm-dd hh:mm:ss message\n`. **Given** the log file is not writable, **then** `log_error` fails silently and never crashes.
- [x] AC5: Tests in `test_strutil.c` and `test_log.c`.

---

## US-005 Money: format, parse, VAT
**Type** Enabler · **Size** S · **Depends on** US-004 · **Refs** FUNCTIONAL_SPEC §3-4, §6.2, CLAUDE.md (money rule)

**Story**
As Georgi the owner, I want every amount on screen, receipts and reports to be exact to the cent,
so that the till always matches the report.

**Acceptance criteria**
- [x] AC1: Money is `int32_t` cents. There is no `float`/`double` in `money.c`.
- [x] AC2: `money_format(128460, buf, n)` gives `"1 284.60"`, `money_format(5, ...)` gives `"0.05"` and `money_format(0, ...)` gives `"0.00"`. Negative values give `"-1.50"`.
- [x] AC3: `money_parse` accepts `"20"`, `"20.5"`, `"20.50"` and `" 20.50 "` (giving 2000/2050/2050/2050). It rejects `""`, `"abc"`, `"-1"`, `"20.555"`, `"1,5"` and values > 99999.99 with `FFS_ERR_INVALID`.
- [x] AC4: `money_vat_included(1400, 2000)` gives `233`. Rounding is half up, so `money_vat_included(6, 2000)` gives `1`. A rate of 0 gives 0.
- [x] AC5: `money_avg(total, count)` rounds half up and returns 0 for count 0.
- [x] AC6: Quick-cash helpers: `money_next_multiple(1401, 500)` gives 1500, and a value that is already a multiple stays unchanged.
- [x] AC7: All in `test_money.c`.

---

## US-006 Dates, times and an injectable clock
**Type** Enabler · **Size** S · **Depends on** US-004 · **Refs** DATA_STORAGE §3, ARCHITECTURE §8

**Story**
As the developer, I want packed `yyyymmdd`/`hhmmss` dates and a clock I can freeze in tests,
so that ticket resets, month changes and waiting times are tested without waiting for midnight.

**Acceptance criteria**
- [ ] AC1: `dt_pack_date(y,m,d)`, `dt_unpack_date`, and the same for time. `dt_is_valid_date` rejects `20260230` and `20250229`, and accepts `20280229`.
- [ ] AC2: `dt_add_days(20261231, 1)` gives `20270101`, `dt_add_days(20270301, -1)` gives `20270228` and `dt_days_in_month(2028, 2)` gives 29.
- [ ] AC3: `dt_minutes_between(20261217, 235500, 20261218, 000500)` gives 10.
- [ ] AC4: `dt_format_date(20261217)` gives `"17.12.2026"`. `dt_parse_date("17.12.2026")` works and `"32.12.2026"` gives `FFS_ERR_INVALID`. `dt_parse_month("12.2026")` gives `202612`.
- [ ] AC5: `clock_now(&date, &time)` returns local time. **Given** `clock_set_fixed(20261217, 144100)`, **then** `clock_now` returns exactly that until `clock_clear_fixed()`.
- [ ] AC6: `dt_weekday`/`dt_hour` helpers are added only if a later story needs them. No speculative code.
- [ ] AC7: Tests in `test_datetime.c` and `test_clock.c`.

---

## US-007 Binary codec (little-endian)
**Type** Enabler · **Size** XS · **Depends on** US-004 · **Refs** DATA_STORAGE §3

**Story**
As the developer, I want to write and read integers and fixed strings byte by byte,
so that data files have the same layout on every compiler and never depend on struct padding.

**Acceptance criteria**
- [ ] AC1: `codec_put_u8/u16/u32/i32(uint8_t *buf, size_t *pos, value)` and the matching `codec_get_*` advance `*pos`.
- [ ] AC2: `codec_put_u32(buf,&p,0x12345678)` gives bytes `78 56 34 12`. `i32` value `-1` gives `FF FF FF FF` and round-trips.
- [ ] AC3: `codec_put_str(buf,&p,"Cola",24)` writes exactly 24 bytes, zero-filled. `codec_get_str` always NUL-terminates, even if the source bytes have no NUL.
- [ ] AC4: Tests in `test_codec.c`.
