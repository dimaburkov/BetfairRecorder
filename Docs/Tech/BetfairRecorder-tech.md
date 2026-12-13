# BetfairRecorder — Technical notes

How the project is built and how to do common things. Task texts are in `Docs/Jobs/BetfairRecorder-tasks.md`.
Rule: any task that changes the build, file layout, DB schema or settings updates this document in the same branch.

## Environment

- RAD Studio 13 (BDS 37.0), C++Builder, Clang compiler (`bcc32c`), VCL, Win32 only.
- Stock components only: VCL, FireDAC with the bundled SQLite driver (SQLite linked statically into the driver, no `sqlite3.dll`).
- Everything (UI, messages, comments, documents, commits) is in English; no localization.

## Repository layout

| Path | Contents |
|---|---|
| `Source/` | Project `_BetfairRecorder.cbproj` and all sources (flat, no subfolders) |
| `Exe/` | Build output and runtime data — not in git |
| `Exe/Db/betfair.db` | The database (created on first start) |
| `Docs/Jobs/` | Task list |
| `Docs/Tech/` | This document |
| `whatsNew.txt` | Change list, one line per task |

## Modules

| Files | Purpose |
|---|---|
| `_BetfairRecorder.cpp` | WinMain: creates `dmData`, opens the DB (error → message and exit code 1), then the main form |
| `versionConfig.h` | `APP_NAME`, `APP_VERSION`, `DB_SCHEMA_VERSION` |
| `dm_Data.*` | `TdmData`: `FDConnection`, `FDPhysSQLiteDriverLink` (`EngineLinkage = slStatic`), `FDGUIxWaitCursor`; owns the `TDatabase` object |
| `u_Database.*` | `TDatabase`: Open / Close / SchemaVersion / EnsureSchema / Execute, schema migrations |
| `f_Main.*` | Main window `TfmMain`; status bar: schema version, DB file path |

Naming: `f_*` forms, `dm_*` data modules, `u_*` logic units.

## Build

- IDE: open `Source/_BetfairRecorder.cbproj`, Win32 / Debug, Build. The exe goes to `Exe\`.
- Command line:
  ```
  call "C:\Program Files (x86)\Embarcadero\Studio\37.0\bin\rsvars.bat"
  cd Source
  msbuild _BetfairRecorder.cbproj /t:Build /p:Config=Debug /p:Platform=Win32
  ```
  Add `/p:LinkPackageImports=vcl.bpi` to reproduce how the IDE links (it passes its own value).
- Debug uses runtime packages (`UsePackages = true`, `DynamicRTL = true`); the exe needs the stock `*370.bpl` on PATH (true on the dev machine).
- Check dependencies: `"C:\Program Files (x86)\Embarcadero\Studio\37.0\bin\tdump.exe" Exe\_BetfairRecorder.exe | findstr "Imports from"` — only stock `*370.bpl` and system DLLs are allowed.

### Linked packages

The `.cbproj` has no `AllPackageLibs` / `LinkPackageImports` entries (IDE caches; they pinned the link set to rtl/vcl and caused `Unable to open file 'FIREDAC.STAN.DEF.OBJ'` in CoinsCollection). The link set is given by:

```xml
<ItemGroup Condition="'$(Platform)'=='Win32' And '$(UsePackages)'=='true'">
    <PackageImport Include="rtl.bpi"/> ... vclFireDAC.bpi
</ItemGroup>
```

Current list: rtl, vcl, dbrtl, FireDACCommon, FireDACCommonDriver, FireDAC, FireDACSqliteDriver, vclFireDAC. A task that uses units from another package adds its `.bpi` here. After saving the project in the IDE, check that the cache lines did not come back.

## Database

- File: `<exe folder>\Db\betfair.db`; the folder and file are created if missing.
- Connection parameters (in `dm_Data.dfm`): `DriverID=SQLite`, `ForeignKeys=On`, `JournalMode=WAL`, `LockingMode=Normal`.
  - WAL: recording writes often while the UI reads; next to the DB, `betfair.db-wal` and `betfair.db-shm` may exist while the program runs — they are part of the DB (copy all three, or copy only when the program is closed).
  - `LockingMode=Normal`: FireDAC's default is Exclusive, which would block other readers (DB Browser, scripts).
- Times: UTC text `YYYY-MM-DDTHH:MM:SS.sssZ`. SQLite default for "now": `strftime('%Y-%m-%dT%H:%M:%fZ', 'now')`.
- Checking the DB without the program: DB Browser for SQLite, or Node.js 22+ (`node:sqlite`):
  ```
  node -e "const {DatabaseSync}=require('node:sqlite'); const d=new DatabaseSync('Exe/Db/betfair.db',{readOnly:true}); console.log(d.prepare('PRAGMA user_version').get())"
  ```
  (The installed Python 2.5 has SQLite 3.3 — too old for WAL databases.)

### Schema versions

| Version | Task | Changes |
|---|---|---|
| 1 | 2 | competitions, events, markets, runners, market_snapshots, runner_prices |

The full description of every column (type, Betfair API source field, meaning) is in `Docs/Jobs/BetfairRecorder-tasks.md`, section "DB schema v1 — details".

Implementation details of v1 not visible in that table:
- `markets.created_at` defaults to the current UTC time.
- `runner_prices.snapshot_id` → `market_snapshots` with `ON DELETE CASCADE`: deleting a snapshot deletes its prices.
- `runner_prices` is a `WITHOUT ROWID` table (its primary key is the storage key — smaller file, faster lookups by snapshot).
- Indexes: `ix_markets_event` (markets.event_id), `ix_market_snapshots_market_time` (market_snapshots.market_id, taken_at).

### How to add a migration

1. In `versionConfig.h` raise `DB_SCHEMA_VERSION` to N.
2. In `u_Database.h` declare `void MigrateToN();`, implement it in `u_Database.cpp` (only `ALTER TABLE` / `CREATE ...` / data updates; never edit earlier `MigrateTo*`).
3. In `TDatabase::EnsureSchema` add the line `if (version < N) { MigrateToN(); version = N; }`.
4. All steps run in one transaction; `PRAGMA user_version` is set at the end. On error everything is rolled back.
5. Add a row to "Schema versions" above.

A database newer than the program (user_version > DB_SCHEMA_VERSION) is not changed: the program shows an error and exits with code 1.
