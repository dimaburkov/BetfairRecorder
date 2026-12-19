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
| `f_Main.*` | Main window `TfmMain`: menu File (Settings, Exit) and Betfair (Connect, Disconnect, Update catalogue F5) on `TActionList`; keep-alive timer; market list `lvMarkets`; status bar: schema version, connection state, catalogue, DB file path |
| `f_Settings.*` | Settings dialog `TfmSettings::Execute(TAppConfig&)` — created on demand, not auto-created |
| `u_AppConfig.*` | `TAppConfig`, global `AppConfig()`: ini load / save (loaded in WinMain before any form) |
| `u_Secret.*` | `ProtectString` / `UnprotectString`: DPAPI (current user) + Base64 |
| `u_BetfairSession.*` | `TBetfairSession`: Login / KeepAlive / Logout; `EBetfairError` (Code + readable message), `BetfairErrorText`, `IsSessionExpiredCode` |
| `u_BetfairApi.*` | `TBetfairApi`: generic Betting API `Call(operation, json)`, `SoccerMarketCount()`, `ListCompetitions`, `ListMarketCatalogue` (paging) |
| `u_BetfairTypes.h` | Plain structures `TBfCompetition`, `TBfRunner`, `TBfMarket`, `TCatalogFilter`; UTC ISO time helpers |
| `u_CatalogRepository.*` | `TCatalogRepository`: upsert of competitions / events / markets / runners, `LoadMarkets` for the list |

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

## Settings (ini)

File: `<exe folder>\BetfairRecorder.ini` (UTF-8, not in git: `Exe/*.ini` is ignored). Missing file or key gives the default.

| Section | Key | Default | Meaning |
|---|---|---|---|
| Betfair | AppKey | empty | Betfair App Key (the account uses the Delayed key "1.0-DELAY"); DPAPI-encrypted like Password. A value that cannot be decrypted is used as is (plain key from an older ini; re-encrypted on the next Save) |
| Betfair | Username | empty | Betfair login |
| Betfair | RememberPassword | 0 | 1 — the password is stored |
| Betfair | Password | — | Only when RememberPassword=1: DPAPI-encrypted (CryptProtectData, current user, no extra entropy), Base64. Readable only by the same Windows user on the same computer; if it cannot be decrypted it is treated as missing |
| Betfair | KeepAliveMinutes | 60 | Keep-alive interval, clamped to 5–600 |
| Betfair | ShowCredentials | 0 | 1 — App Key and username are shown: unmasked in Settings, username in full in the status bar and the password prompt. 0 — masked in Settings, username shown as "abc***yz" (e.g. for demo videos) |
| Catalogue | MarketTypes | MATCH_ODDS | Market type codes, comma-separated; normalized to upper case without spaces |
| Catalogue | HoursAhead | 24 | Markets starting within the next N hours, clamped to 1–168 |
| Catalogue | HoursBack | 3 | Also markets that started up to N hours ago (in play), clamped to 0–6 |

The password and the session token are never written to logs, messages or other files.

## Betfair connection

International exchange (betfair.com) only. Network: `THTTPClient` (`System.Net.HttpClient`, WinHTTP — no extra DLLs), JSON: `System.JSON` (use `FindValue` + `Value()`; the `GetValue<T>` templates are avoided in C++; `TJSONArray::Add` with a bare `L"..."` literal picks the `Add(bool)` overload and sends `true` — always wrap it: `Add(String(L"..."))`). Timeouts: connect 15 s, response 30 s; logout on exit 3 s.

| Call | Endpoint | Notes |
|---|---|---|
| Login | POST https://identitysso.betfair.com/api/login | Form `username`, `password`; header `X-Application`; answer `{token, product, status, error}` |
| Keep alive | POST https://identitysso.betfair.com/api/keepAlive | Headers `X-Application`, `X-Authentication` |
| Logout | POST https://identitysso.betfair.com/api/logout | Same headers; errors ignored |
| Betting API | POST https://api.betfair.com/exchange/betting/rest/v1.0/<operation>/ | JSON body; error answer `detail.APINGException.errorCode` |

Session: 12 hours on betfair.com (24 h for UK & Ireland); only keep-alive extends it. Main window logic:
- Connect: Login, then `listEventTypes` (Soccer) as an API check; state "Connected: <user>, Soccer markets: N, keep-alive hh:nn". The username goes through `TAppConfig::DisplayUsername`: in full with ShowCredentials=1, otherwise "abc***yz" (first 3 + last 2; shorter than 6 — first character + "***"; the fixed "***" hides the length). Used by the status bar and the password prompt.
- Keep-alive timer every KeepAliveMinutes. Session expired (NO_SESSION / INVALID_SESSION_INFORMATION) — one silent re-login if the password is known (saved, or entered during this run — `TAppConfig::Password` keeps it in memory; Save writes it only with RememberPassword), otherwise "Session expired". Other errors (network) — state shows the error, retry on the next tick.
- Disconnect and closing the window call Logout.

Docs: Login & Session Management — https://betfair-developer-docs.atlassian.net/wiki/spaces/1smk3cen4v3lu3yomq5qye0ni/pages/2687869/Login+Session+Management ; Interactive Login - API Endpoint — https://betfair-developer-docs.atlassian.net/wiki/x/HAMp .

## Catalogue

Betfair > Update catalogue (F5, only when connected) loads the football catalogue and saves it; the market list shows the stored markets of the current MarketTypes / time window (also at start-up, from the DB). Loading blocks the window (hourglass cursor).

| Call | Parameters | Saved to |
|---|---|---|
| listCompetitions | MarketFilter | competitions (id, name, region) |
| listMarketCatalogue | MarketFilter; marketProjection COMPETITION, EVENT, MARKET_DESCRIPTION, MARKET_START_TIME, RUNNER_DESCRIPTION; sort FIRST_TO_START; maxResults 200 | competitions (id, name), events, markets, runners |

MarketFilter: `eventTypeIds ["1"]`, `marketTypeCodes` from MarketTypes, `marketStartTime {from: now - HoursBack, to: now + HoursAhead}` (UTC).

Paging (Market Data Request Limits: at most 200 weight points per request, MARKET_DESCRIPTION = 1 point per market, so 200 markets per page): the next request starts from the start time of the last market received; markets already received are skipped by marketId; stop on a page with fewer than 200 markets. If a whole page has one start time (more than 200 markets kick off together), that start time is loaded by batches of competitions (listCompetitions for that minute gives marketCount per competition, batches sum to at most 200), then paging continues one second later. Safety stop: 100 requests.

Upsert rules (`INSERT ... ON CONFLICT DO UPDATE`, one transaction per save):
- Our fields are never overwritten: markets.is_recorded, final_status, settled_at, created_at; runners.result.
- Events and competitions get the latest Betfair data; a missing region or competition keeps the stored value (`COALESCE`).
- Markets no longer returned by Betfair are not deleted.

Docs: Betting API — https://betfair-developer-docs.atlassian.net/wiki/spaces/1smk3cen4v3lu3yomq5qye0ni/pages/2687517 ; Market Data Request Limits — https://betfair-developer-docs.atlassian.net/wiki/spaces/1smk3cen4v3lu3yomq5qye0ni/pages/2687478/Market+Data+Request+Limits .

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
