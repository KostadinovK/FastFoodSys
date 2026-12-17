# Epic E8 (optional): MSSQL Server backend

Goal: the same system storing its data in the local MSSQL Server through ODBC, with **no change** to
core or UI. Start only after v1.0 is released (US-041) **and** the user confirms they want it.

---

## US-042 MSSQL database schema
**Type** Enabler · **Size** XS · **Depends on** US-041 · **Refs** DATA_STORAGE §8

**Story**
As Georgi the owner, I want a ready-made database script,
so that my existing SQL Server can hold the till's data.

**Acceptance criteria**
- [ ] AC1: `sql/schema.sql` contains the DDL from DATA_STORAGE §8 and is re-runnable (`IF NOT EXISTS` / `IF OBJECT_ID(...) IS NULL`).
- [ ] AC2: `sql/seed_menu.sql` inserts the 14 seed items and the Sequence row (Id 1, 0, 0, 0).
- [ ] AC3: The user runs it via `sqlcmd -S localhost -E -i sql\schema.sql` (documented in README). Ask the user before running anything against their server.
- [ ] AC4: The ODBC driver name present on the machine is checked (`Get-OdbcDriver` in PowerShell) and noted in `FFS.INI.sample`.

---

## US-043 MSSQL storage backend via ODBC
**Type** Feature · **Size** L · **Depends on** US-042 · **Refs** DATA_STORAGE §8, ARCHITECTURE §4.2

**Story**
As Georgi the owner, I want to switch the till to SQL Server with one setting,
so that my data sits in a real database I can query and back up with my usual tools.

**Acceptance criteria**
- [ ] AC1: `store/store_odbc.c` implements every `Store` function. It is the only file including `<sql.h>/<sqlext.h>`, compiled only with `FFS_ODBC=1` (`build.bat odbc` / `make ODBC=1`), and links `odbc32`.
- [ ] AC2: `BACKEND=ODBC` + `ODBC_CONN` in FFS.INI selects it. `BACKEND=FILE` stays the default.
- [ ] AC3: Parameterised statements only (`SQLPrepare` + `SQLBindParameter`). No SQL built from values with `sprintf`.
- [ ] AC4: `next_ids` + `order_append` run in one transaction. On any error it rolls back and returns `FFS_ERR_IO`, with the ODBC diagnostic (`SQLGetDiagRec`) in FFS.LOG.
- [ ] AC5: **Given** the server is unreachable at start-up, **then** the fatal screen says "DATABASE NOT AVAILABLE" with the ODBC message.
- [ ] AC6: Integration tests run only when `FFS_TEST_ODBC_CONN` is set. Otherwise they are skipped with a note.

---

## US-044 Backend parity test and data import
**Type** Enabler · **Size** M · **Depends on** US-043 · **Refs** DATA_STORAGE §8 notes

**Story**
As Georgi the owner, I want proof that both storage options give the same reports, and a way to move my old data into SQL,
so that switching costs me nothing.

**Acceptance criteria**
- [ ] AC1: Parity test: the same scripted order set (US-040 generator, fixed seed) runs against FILE and ODBC. All `Stats` fields and the report text are identical.
- [ ] AC2: `tools/export_odbc <data_dir>` imports all `.DAT` files into MSSQL. It is idempotent (skips existing OrderIds) and prints counts.
- [ ] AC3: **Given** an import of a month, **then** the row count equals the record count and the monthly report from SQL equals the one from files.

**Milestone M6, SQL option, reached after this story.**
