# BetfairRecorder — Tasks

Project: record Betfair Exchange football market prices (best BACK/LAY, pre-match and in-play) via the Betfair API into a local SQLite database, for analysis and strategy testing.
Environment: RAD Studio 13 (BDS 37.0), C++Builder / VCL, Clang, FireDAC + SQLite. Stock RAD Studio components only (no PawnShop libraries).
Everything in the repository is in English (UI, messages, code comments, documents, commit messages); no localization.

Work order (draft):

1. Repository, folders and empty project — done
2. SQLite database: infrastructure and schema v1 — done
3. Settings (ini) and Betfair API login: App Key, login, session, keep-alive — done
4. Catalogue: football events and markets (listEvents / listMarketCatalogue), stored in the DB
5. Timed price recording (listMarketBook, best BACK/LAY) — pre-match and in-play
6. Viewing recorded data and CSV export

Each task is 1–2 hours and has its own branch created from the previous task's branch (e.g. 4-catalogue from 3-login); master is not used. Commits are made by the owner.
Each task adds a line to `whatsNew.txt` (section "Next version (in development)").

---

## Task 1. Repository, folders and empty project

Status: done (branch 1-folders, commit "1 - Repository, folders and empty project").

### Goal

Set up the repository and an empty C++Builder VCL project for RAD Studio 13 that builds, runs and does not depend on PawnShop libraries.

### Branch

1-folders off master (master holds commit "0 - Init" with `.gitignore`); merged into master when done.

### Scope

- Git repository, remote `github-personal:dimaburkov/BetfairRecorder` (private).
- `.gitignore` modelled on CoinsCollection, plus exclusion of Betfair key and certificate files (`*.key`, `*.crt`, `*.pem`, `*.pfx`).
- Folders: `Docs/Jobs`, `Docs/Tech`, `Exe`, `Source`.
- Empty VCL project in `Source/`:

| Files | Contents |
|---|---|
| _BetfairRecorder.cbproj / .cpp | Project; creates the main form fmMain |
| _BetfairRecorderPCH1.h | Precompiled header (vcl.h, tchar.h) |
| f_Main.h / .cpp / .dfm | Main form TfmMain / fmMain, empty, caption "Betfair Recorder" |

- `.cbproj` settings:
  - Win32 platform only (Win64 / Win64x off), Clang compiler;
  - `UsePackages = true`, `DynamicRTL = true` (Debug uses runtime packages, as in CoinsCollection);
  - PawnShop libraries removed from `PackageImports`: ARLibControls131, EhLib210, acntCX10Sydney, acntCX10Sydney_R, alphaDBCX10Sydney, IcsCommonCBNewRun, IcsVclCBNewRun;
  - IDE caches `AllPackageLibs = rtl.lib;vcl.lib` and `LinkPackageImports` removed (they caused the `FIREDAC.STAN.DEF.OBJ` link error in CoinsCollection); the linked package set is given by an `<ItemGroup>` of `<PackageImport>` items (rtl.bpi, vcl.bpi for now; FireDAC is added in task 2 together with its units);
  - IncludePath / ILINK_LibraryPath point to the project's own `Source` only;
  - the exe is built into `Exe\` (`FinalOutputDir = ..\Exe\`);
  - the generated Deployment section removed.
- `README.md`, `whatsNew.txt`, this document.

### Out of scope

Modules, database, Betfair API, settings, static Release build (done when preparing a release).

### Acceptance criteria

- The project builds in the IDE and with msbuild (Win32 / Debug); `Exe\_BetfairRecorder.exe` starts and shows an empty window.
- The exe imports only rtl370.bpl, vcl370.bpl and system DLLs (check: `tdump.exe`, "Imports from" lines).
- No references to PawnShop, `$(CMPN_*)`, `D:\Components` in the `.cbproj`.
- `git status` shows only the intended files, no build output.

---

## Task 2. SQLite database: infrastructure and schema v1

Status: done (branch 2-database, commit "2 - SQLite database: infrastructure and schema v1").

### Goal

On startup the application opens (or creates) its SQLite database and brings it to schema v1 — the tables for the Betfair football catalogue and recorded prices. No Betfair API calls yet.

### Branch

2-database off master; merge into master when done. Commit: "2 - SQLite database and schema v1".

### Scope

**Modules (Source/)**

| Files | Contents |
|---|---|
| versionConfig.h | APP_NAME, APP_VERSION ("0.1.0"), DB_SCHEMA_VERSION (1) |
| dm_Data.h/.cpp/.dfm | TdmData: TFDConnection (SQLite driver), TFDPhysSQLiteDriverLink, TFDGUIxWaitCursor; created before the main form |
| u_Database.h/.cpp | TDatabase: Open(path) / Close() / SchemaVersion() / EnsureSchema() / helper Execute(sql) |
| f_Main.* | Status bar: DB file path and schema version; if the DB cannot be opened — error message and exit |

**Database**

- File: `Exe\Db\betfair.db` (folder created if missing; path = exe folder + `Db\`).
- On open: `PRAGMA foreign_keys = ON`, `journal_mode = WAL` (recording writes often while the UI reads).
- Schema version is kept in `PRAGMA user_version`. EnsureSchema runs migrations 0 -> 1 in one transaction; if the DB is newer than the program — error, the file is not changed.
- All times are UTC text `YYYY-MM-DDTHH:MM:SS.sssZ` (as Betfair returns them).

**Schema v1** — 6 tables: competitions, events, markets, runners, market_snapshots, runner_prices. All fields are described in the section "DB schema v1 — details" at the end of this file.

**Project**

- Add FireDAC to the .cbproj: `<PackageImport>` dbrtl, FireDACCommon, FireDACCommonDriver, FireDAC, FireDACSqliteDriver, vclFireDAC (.bpi); add the new units. Check that AllPackageLibs / LinkPackageImports did not come back.

**Documents**

- `Docs/Tech/BetfairRecorder-tech.md` (new): build, folders, DB file, schema v1 with column meanings, how to add a migration.
- `whatsNew.txt`: "[+] (#2) Local SQLite database (Exe\Db\betfair.db) is created on first start."
- Task text — in this document (English) and in the owner's Russian copy outside the repository.

### Out of scope

Repository classes (loading and saving the catalogue and prices), settings / ini, Betfair API, any UI besides the status bar, backup, static Release build.

### Acceptance criteria

- First start: `Exe\Db\betfair.db` is created, user_version = 1, all 6 tables and indexes exist (checked with sqlite3 or DB Browser); the status bar shows the path and "Schema v1".
- Second start: no changes, no errors.
- DB with user_version = 99: the program shows an error and exits; the file is not modified.
- Builds in the IDE and with msbuild (Win32 / Debug); the exe imports only stock *370.bpl and system DLLs.

### Questions to the owner

1. Price snapshot contents: 3 BACK/LAY levels with sizes, LTP, matched per runner — enough? (The Delayed key does not return traded volume — total_matched will be empty until a Live key.)
2. What to record: markets marked manually (is_recorded), or everything matching a filter (e.g. all MATCH_ODDS of selected leagues)? Can be decided by task 4 — the column fits both options.

---

## DB schema v1 — details

### How the data is organized

Betfair describes football as: **competition** (e.g. "English Premier League") → **event** (match "Arsenal v Chelsea") → the event's **markets** ("Match Odds", "Over/Under 2.5 Goals", "Correct Score"...) → the market's **runners** (outcomes: "Arsenal", "Chelsea", "The Draw").

The reference part (competitions, events, markets, runners) hardly changes and is saved once (task 4, calls listCompetitions / listEvents / listMarketCatalogue).
The recorded part is **snapshots**: every N seconds/minutes the program calls listMarketBook for the selected markets and writes one row per market (market_snapshots) and one row per runner (runner_prices).

```
competitions 1 ──< events 1 ──< markets 1 ──< runners
                                   1
                                   └──< market_snapshots 1 ──< runner_prices
```

General rules:
- Betfair identifiers are stored as is; no surrogate keys of our own (except snapshot_id).
- Time — UTC, ISO 8601 text: `2026-12-13T19:45:00.000Z`. Betfair returns it this way; such text sorts and compares correctly.
- Prices (odds) — REAL, decimal: 2.02, 3.45, 1000. Sizes — REAL, in the account currency (GBP if the account is in pounds).
- Flags — INTEGER 0/1.
- Missing value (Betfair did not send the field) — NULL, not 0.

The "Source" column gives the Betfair API response field (Betting API, JSON-RPC).

### 1. competitions — competitions

| Field | Type | Source | Meaning |
|---|---|---|---|
| competition_id | INTEGER PK | listCompetitions: competition.id | Betfair competition ID (e.g. 10932509 — English Premier League) |
| name | TEXT NOT NULL | competition.name | Competition name |
| region | TEXT | competitionRegion | Competition region/country: ISO code (GBR, ESP, ...) or "International" |

### 2. events — events (matches)

| Field | Type | Source | Meaning |
|---|---|---|---|
| event_id | INTEGER PK | listEvents / listMarketCatalogue: event.id | Betfair match ID |
| competition_id | INTEGER NULL, FK → competitions | competition.id | Competition; NULL if Betfair gives none (happens with friendlies) |
| name | TEXT NOT NULL | event.name | "Arsenal v Chelsea" — Betfair always uses "home v away" |
| country_code | TEXT | event.countryCode | ISO 3166 country code (GB, ES, ...) |
| timezone | TEXT | event.timezone | Venue time zone (Europe/London) |
| open_date | TEXT | event.openDate | Scheduled kick-off, UTC |

### 3. markets — markets

| Field | Type | Source | Meaning |
|---|---|---|---|
| market_id | TEXT PK | listMarketCatalogue: marketId | Market ID, e.g. "1.234567890". Text, not a number: Betfair gives a string with a dot |
| event_id | INTEGER NOT NULL, FK → events | event.id | The match the market belongs to |
| market_name | TEXT NOT NULL | marketName | "Match Odds", "Over/Under 2.5 Goals" |
| market_type | TEXT NOT NULL | description.marketType | Type code: MATCH_ODDS, OVER_UNDER_25, CORRECT_SCORE, BOTH_TEAMS_TO_SCORE... Handy for selecting the same market across matches |
| betting_type | TEXT | description.bettingType | ODDS (regular market) or ASIAN_HANDICAP_DOUBLE_LINE / LINE etc. |
| market_start_time | TEXT | marketStartTime | Scheduled market start (for football = kick-off), UTC |
| turn_in_play | INTEGER 0/1 | description.turnInPlayEnabled | Whether the market turns in-play after kick-off |
| market_base_rate | REAL | description.marketBaseRate | Market base commission, % (usually 5) — needed to compute strategy profit |
| is_recorded | INTEGER 0/1, DEFAULT 0 | — (our field) | 1 — the market is selected for price recording |
| final_status | TEXT NULL | listMarketBook: status of the last snapshot | CLOSED after settlement; NULL while the market is not closed |
| settled_at | TEXT NULL | — (our field) | When the program saw the market closed, UTC |
| created_at | TEXT NOT NULL | — (our field) | When the market was added to the DB, UTC |

### 4. runners — runners (market outcomes)

| Field | Type | Source | Meaning |
|---|---|---|---|
| market_id | TEXT, FK → markets | marketId | Market |
| selection_id | INTEGER | runners[].selectionId | Outcome ID. A team has the same ID in all markets ("Arsenal" is one ID everywhere); "The Draw" = 58805 |
| handicap | REAL DEFAULT 0 | runners[].handicap | Handicap. 0 for regular markets; in Asian handicap markets one selection_id appears with different handicaps — hence the handicap is part of the key |
| runner_name | TEXT NOT NULL | runners[].runnerName | "Arsenal", "The Draw", "Over 2.5 Goals" |
| sort_priority | INTEGER | runners[].sortPriority | Outcome order on the site: 1 — home, 2 — away, 3 — draw (for MATCH_ODDS) |
| result | TEXT NULL | listMarketBook: runners[].status after closing | Result: WINNER, LOSER, REMOVED; NULL until the market is settled. Needed for strategy testing: what won |

Primary key: (market_id, selection_id, handicap).

### 5. market_snapshots — market snapshots (one row per market per poll)

| Field | Type | Source | Meaning |
|---|---|---|---|
| snapshot_id | INTEGER PK AUTOINCREMENT | — | Snapshot number |
| market_id | TEXT NOT NULL, FK → markets | marketId | Market |
| taken_at | TEXT NOT NULL | — (our field) | Time the response was received, by the computer clock, UTC |
| status | TEXT NOT NULL | listMarketBook: status | OPEN — trading; SUSPENDED — suspended (goal, red card, break before in-play); CLOSED — closed; INACTIVE — not open yet |
| in_play | INTEGER 0/1 | inplay | 1 — the match is in play |
| bet_delay | INTEGER | betDelay | In-play bet delay, seconds (usually 5–8); 0 before the match |
| is_delayed | INTEGER 0/1 | isMarketDataDelayed | 1 — the data is delayed (Delayed App Key). Important for analysis: prices may lag up to 180 s |
| total_matched | REAL NULL | totalMatched | Total matched on the market. The Delayed key probably does not return it — then NULL |
| total_available | REAL NULL | totalAvailable | Sum of all unmatched offers in the order book |
| active_runners | INTEGER | numberOfActiveRunners | Number of active outcomes (fewer if one was removed) |
| last_match_time | TEXT NULL | lastMatchTime | Time of the last trade on the market, UTC |
| version | INTEGER | version | Betfair market version: grows when the market state changes (suspension, runner removal). Lets us notice events between snapshots |

Index: (market_id, taken_at) — for selecting one market's history by time.

### 6. runner_prices — outcome prices in a snapshot (one row per outcome per poll)

| Field | Type | Source | Meaning |
|---|---|---|---|
| snapshot_id | INTEGER, FK → market_snapshots | — | Snapshot |
| selection_id | INTEGER | runners[].selectionId | Outcome |
| handicap | REAL DEFAULT 0 | runners[].handicap | Handicap (as in runners) |
| status | TEXT | runners[].status | ACTIVE; after the market closes — WINNER / LOSER; REMOVED — outcome removed |
| last_price_traded | REAL NULL | runners[].lastPriceTraded | LTP — last traded price of the outcome |
| total_matched | REAL NULL | runners[].totalMatched | Matched on the outcome (probably NULL with the Delayed key) |
| adjustment_factor | REAL NULL | runners[].adjustmentFactor | Adjustment factor (matters in horse racing on removals; almost always empty in football) |
| back_price_1 | REAL NULL | ex.availableToBack[0].price | Best BACK price (the highest one you can back at) |
| back_size_1 | REAL NULL | ex.availableToBack[0].size | Money available at that price |
| back_price_2, back_size_2 | REAL NULL | availableToBack[1] | Second BACK level |
| back_price_3, back_size_3 | REAL NULL | availableToBack[2] | Third BACK level |
| lay_price_1 | REAL NULL | ex.availableToLay[0].price | Best LAY price (the lowest one you can lay at) |
| lay_size_1 | REAL NULL | ex.availableToLay[0].size | Size at that price |
| lay_price_2, lay_size_2 | REAL NULL | availableToLay[1] | Second LAY level |
| lay_price_3, lay_size_3 | REAL NULL | availableToLay[2] | Third LAY level |

Primary key: (snapshot_id, selection_id, handicap). The table is WITHOUT ROWID (the primary key is the storage key — smaller file). Deleting a snapshot deletes its prices (ON DELETE CASCADE).
If the order book has fewer than three levels (empty book), the missing prices and sizes are NULL.

Why three levels as columns and not a row per level: the Delayed App Key returns exactly 3 levels; one row per outcome is about 6 times more compact, and the query "best BACK/LAY over time" needs no row joining. If the full order book is needed later (Live key), a separate table is added by a migration.

### Data volume (estimate)

A runner_prices row ≈ 120–150 bytes. A Match Odds market (3 outcomes), polled once a minute: a day before the match + 2 hours in-play ≈ 1,600 snapshots ≈ 5,000 rows ≈ 0.7 MB per market.
100 matches a week ≈ 70 MB a week; every 5 seconds — 12 times more. SQLite handles this; the polling rate is chosen in task 5.

### Not in schema v1 (on purpose)

- Traded volume per price (tradedVolume) — the Delayed key does not return it.
- Match score and minute — the Betfair Betting API does not provide them (a separate source is needed; can be added later).
- Own bets and orders — the program only reads prices.
- Sports other than football — eventTypeId = 1 is assumed everywhere.

---

## Task 3. Settings and Betfair login

Status: done (branch 3-login, commit "3 - Settings and Betfair login").

### Goal

The user enters the App Key and the Betfair username / password in a settings dialog, connects to Betfair from the main window and sees that the API answers (number of football markets). The session is kept alive while the program runs. No catalogue or price recording yet.

### Branch

3-login off master; merge into master when done. Commit: "3 - Settings and Betfair login".

### Betfair API documentation

- Login & Session Management: https://betfair-developer-docs.atlassian.net/wiki/spaces/1smk3cen4v3lu3yomq5qye0ni/pages/2687869/Login+Session+Management
- Interactive Login - API Endpoint: https://betfair-developer-docs.atlassian.net/wiki/x/HAMp
- Best Practice: https://betfair-developer-docs.atlassian.net/wiki/spaces/1smk3cen4v3lu3yomq5qye0ni/pages/2687730/Best+Practice
- Betting API, operation listEventTypes (same documentation space, section "Betting API").

Calls used (international exchange, betfair.com):

| Call | Request | Answer used |
|---|---|---|
| Login | POST https://identitysso.betfair.com/api/login, headers `X-Application: <App Key>`, `Accept: application/json`, form `username`, `password` | `status` (SUCCESS / LIMITED_ACCESS / LOGIN_RESTRICTED / FAIL), `token`, `error` |
| Keep alive | POST https://identitysso.betfair.com/api/keepAlive, headers `X-Application`, `X-Authentication: <token>`, `Accept: application/json` | `status`, `error` |
| Logout | POST https://identitysso.betfair.com/api/logout, same headers | `status` |
| listEventTypes | POST https://api.betfair.com/exchange/betting/rest/v1.0/listEventTypes/, headers `X-Application`, `X-Authentication`, `Content-Type: application/json`, body `{"filter":{"eventTypeIds":["1"]}}` | `marketCount` of event type 1 (Soccer); on error — `APINGException.errorCode` (INVALID_APP_KEY, INVALID_SESSION_INFORMATION, ...) |

Session rules (from the docs): on betfair.com a session lasts 12 hours (24 hours for UK & Ireland customers); only Keep Alive extends it — ordinary API calls do not. INVALID_SESSION_INFORMATION means a new login is needed.

Login method: interactive API login (username + password). Betfair recommends the non-interactive (certificate) login for unattended bots — it can be added later as a separate task if needed.

### Scope

**Modules (Source/)**

| Files | Contents |
|---|---|
| u_AppConfig.h/.cpp | TAppConfig: Load() / Save() of `Exe\BetfairRecorder.ini`; global access AppConfig() |
| u_Secret.h/.cpp | Protect(String) / Unprotect(String): Windows DPAPI (CryptProtectData, current user) + Base64 — for the stored password |
| u_BetfairSession.h/.cpp | TBetfairSession: Login(user, password) / KeepAlive() / Logout() / IsLoggedIn() / Token(); THTTPClient (System.Net.HttpClient) + System.JSON; Betfair error codes turned into readable English messages |
| u_BetfairApi.h/.cpp | TBetfairApi: generic Call(operation, JSON params) to the Betting API (REST, JSON) + ListEventTypes → market count of Soccer. Task 4 adds the catalogue calls here |
| f_Settings.h/.cpp/.dfm | Settings dialog: App Key, Username, Password (masked), "Remember password", Keep alive interval (minutes); OK / Cancel |
| f_Main.* | Main menu: File > Settings..., Exit; Betfair > Connect, Disconnect. Status bar: new panel with the connection state ("Not connected" / "Connected: <user>, Soccer markets: N" / last error). Keep-alive TTimer |

**Settings (ini, section [Betfair])**

| Key | Default | Meaning |
|---|---|---|
| AppKey | empty | Betfair App Key (Delayed or Live), encrypted with DPAPI like the password; a plain value from an older ini is read and encrypted on the next save |
| Username | empty | Betfair login |
| RememberPassword | 0 | 1 — the password is stored |
| Password | empty | Only if RememberPassword=1: password encrypted with DPAPI (readable only by the same Windows user on the same computer), Base64 |
| KeepAliveMinutes | 60 | Keep-alive interval, 5–600 |
| ShowCredentials | 0 | 1 — App Key and username are shown (Settings, status bar, password prompt); 0 — masked |

**Behaviour**

- Connect: if App Key or username is empty — opens Settings. If the password is unknown (not saved and not entered in Settings or the prompt during this run) — asks for it (masked input). Then Login → listEventTypes → status bar shows the user and the Soccer market count.
- Login errors (wrong password, account locked, App Key invalid, no network...) — message box with the Betfair error code and an English explanation; state "Not connected".
- Keep alive: every KeepAliveMinutes. If it fails with an invalid session — one automatic re-login when the password is known (saved, or entered during this run); otherwise state "Session expired" and no message box (the user may be away).
- Disconnect and program exit: Logout (exit does not wait for errors).
- The password and the session token are never written to any file or message.

**Hiding credentials (added at the owner's request after approval — e.g. for demo videos)**

- Settings: the App Key and Username fields are masked (`*`) like the password; the check box "Show App Key and username" next to them shows them. Its state is saved (ShowCredentials) — without videos it can simply stay on.
- Status bar: "Connected: <user>, Soccer markets: N, ..." — the username is shown in full only with ShowCredentials=1; otherwise masked (changed at the owner's request): first 3 and last 2 characters with "***" between ("abc***yz"; names shorter than 6 — first character + "***"). The same for the password prompt ("Password for <user>:").
- ini: the App Key is stored encrypted (DPAPI), like the password.
- The password field is always masked and always active (changed at the owner's request): with "Remember password" the password is saved in the ini, without it — kept in memory until the program is closed (Connect does not ask again, automatic re-login works). Unchecking and checking the box again while the dialog is open keeps the typed password; it is removed from the ini only on OK without the check box.

**Documents**

- `Docs/Tech/BetfairRecorder-tech.md`: ini keys, password storage, Betfair calls and endpoints, network units used.
- `whatsNew.txt`: "[+] (#3) Settings (App Key, Betfair login) and connection to Betfair with keep-alive."

### Out of scope

Certificate (non-interactive) login, other jurisdictions (.it, .es...), catalogue and prices, logging to a file, settings in %APPDATA% (stays next to the exe for now), proxy settings.

### Acceptance criteria

- Settings are saved to and loaded from `Exe\BetfairRecorder.ini`; with RememberPassword=1 the ini contains no readable password; with 0 there is no Password key.
- Connect with correct data: state "Connected: <user>, Soccer markets: N" with N > 0 (with ShowCredentials=0 the username is masked: "Connected: abc***yz, Soccer markets: N").
- ShowCredentials=0: App Key and Username are masked in Settings, the username is shown only masked ("abc***yz"); the check box shows them and its state is kept after restart; the ini has no readable App Key.
- Wrong password: message with the Betfair error, state "Not connected".
- Wrong App Key: message with the error (code from Betfair), state "Not connected".
- Disconnect: state "Not connected"; Connect again works.
- With KeepAliveMinutes=5 the session stays connected for at least 15 minutes (keep-alive succeeds; checked by the state text and a debug counter / time of the last keep-alive in the status bar).
- Builds in the IDE and with msbuild (Win32 / Debug); the exe imports only stock *370.bpl and system DLLs.

### Questions to the owner

1. Do you already have an App Key? — Answered: the account has two keys: "1.0-DELAY" (Active) — used by this project; "1.0" Live (Not active — activation is paid, not needed now).
2. Is two-step authentication (2FA) enabled on the account? — Answered: no, 2FA is off; the interactive login fits. The account's auto-logout setting is "log out after 12 h" (matches the 12-hour session; keep-alive extends it).
3. Storing the password with "Remember password" (DPAPI, ini next to the exe) — acceptable? — Answered: yes.

---

## Task 4. Football catalogue: events and markets

Status: done, checked by the owner on the real account; awaiting commit (branch 4-catalogue).

### Goal

From the main window the user loads the football catalogue from Betfair — competitions, matches, markets of the selected types and their runners — for the next hours (and matches already in play), saves it to the database and sees the list of markets. Price recording is task 5.

### Branch

4-catalogue from 3-login. Commit: "4 - Football catalogue".

### Betfair API documentation

- Betting API — listCompetitions, listMarketCatalogue: https://betfair-developer-docs.atlassian.net/wiki/spaces/1smk3cen4v3lu3yomq5qye0ni/pages/2687517 (section "Betting API", operations; types MarketFilter, MarketCatalogue, RunnerCatalog, MarketDescription).
- Market Data Request Limits: https://betfair-developer-docs.atlassian.net/wiki/spaces/1smk3cen4v3lu3yomq5qye0ni/pages/2687478/Market+Data+Request+Limits

Calls used (POST https://api.betfair.com/exchange/betting/rest/v1.0/<operation>/, headers as in task 3):

| Operation | Parameters | Used from the answer |
|---|---|---|
| listCompetitions | `filter` (below) | competition.id, competition.name, competitionRegion → competitions |
| listMarketCatalogue | `filter`, `marketProjection`: COMPETITION, EVENT, MARKET_DESCRIPTION, MARKET_START_TIME, RUNNER_DESCRIPTION; `sort`: FIRST_TO_START; `maxResults`: 200 | marketId, marketName, marketStartTime, description (marketType, bettingType, turnInPlayEnabled, marketBaseRate), competition, event (id, name, countryCode, timezone, openDate), runners (selectionId, handicap, runnerName, sortPriority) |

Filter (MarketFilter): `eventTypeIds: ["1"]` (Soccer), `marketTypeCodes`: from the settings, `marketStartTime: {from: now − HoursBack, to: now + HoursAhead}` (UTC, ISO 8601).

Limits: a listMarketCatalogue request may return at most 1000 markets and must not exceed 200 weight points (MARKET_DESCRIPTION costs 1 point per market; the other projections used cost 0), otherwise Betfair answers TOO_MUCH_DATA. Therefore `maxResults = 200` and paging by time: the next request starts from the start time of the last market received; markets already received are skipped by marketId; stop when a page has fewer than 200 markets.

### Scope

**Modules (Source/)**

| Files | Contents |
|---|---|
| u_BetfairTypes.h | Plain structures: TBfCompetition, TBfRunner, TBfMarket (market + its event, competition and runners) |
| u_BetfairApi.* | + ListCompetitions(filter) and ListMarketCatalogue(filter) with paging; MarketFilter JSON built from the settings |
| u_CatalogRepository.h/.cpp | TCatalogRepository: SaveCompetitions(), SaveMarkets() — upsert (INSERT ... ON CONFLICT DO UPDATE) of competitions, events, markets, runners in one transaction; LoadMarkets(from, to) for the list |
| u_AppConfig.* | + section [Catalogue] (below) |
| f_Settings.* | + group "Catalogue": market types, hours ahead, hours back |
| f_Main.* | Menu Betfair > Update catalogue (enabled only when connected). Market list (TListView, report view) filling the window: Start (local time), Competition, Match, Market, Runners. Status bar: "Catalogue: N markets, M matches, updated hh:nn" |

**Settings (ini, section [Catalogue])**

| Key | Default | Meaning |
|---|---|---|
| MarketTypes | MATCH_ODDS | Market type codes, comma-separated (e.g. MATCH_ODDS,OVER_UNDER_25,CORRECT_SCORE) |
| HoursAhead | 24 | Markets starting within the next N hours, 1–168 |
| HoursBack | 3 | Also markets that started up to N hours ago (matches in play), 0–6 |

**Saving rules**

- Upsert keeps our own fields: markets.is_recorded, markets.final_status, markets.settled_at, markets.created_at, runners.result are not overwritten by a catalogue update.
- An event or competition is updated with the latest data (name, start time can change).
- Markets that are no longer returned by Betfair are not deleted (history stays).
- Competitions without a region (not returned by listCompetitions) keep region NULL.

**Documents**

- `Docs/Tech/BetfairRecorder-tech.md`: [Catalogue] keys, calls, paging, upsert rules.
- `whatsNew.txt`: "[+] (#4) Football catalogue: competitions, matches and markets of the chosen types are loaded from Betfair and shown in the main window."

### Out of scope

Choosing markets for recording (is_recorded) and price recording — task 5; automatic catalogue refresh by timer; filters by competition / country; deleting old markets; background (non-blocking) loading.

### Acceptance criteria

- Connected, Betfair > Update catalogue with default settings: the list shows Match Odds markets for the next 24 hours and the last 3 hours, N > 0; the same number of rows is in the markets table; runners are saved (3 per Match Odds market); competitions have region where Betfair gives it.
- A second update does not create duplicates (same counts if Betfair returns the same markets).
- A market with is_recorded = 1 (set manually in the DB for the test) keeps is_recorded = 1 after an update.
- MarketTypes = MATCH_ODDS,OVER_UNDER_25: markets of both types are loaded.
- More than 200 markets (e.g. HoursAhead = 72 or several market types): all are loaded (paging), no TOO_MUCH_DATA error.
- Not connected: Update catalogue is disabled; network / Betfair errors are shown as in task 3.
- Start times are shown in local time.
- Builds in the IDE and with msbuild (Win32 / Debug); the exe imports only stock *370.bpl and system DLLs.

### Questions to the owner

1. What to record in task 5: (a) markets the user marks in the list (check boxes) — precise, but needs manual work every day; (b) everything the catalogue loads (all markets of the chosen types in the time window) — no manual work, more data; (c) both: "record all" switch plus manual marks. — Answered: (c), both.
2. Default market types: only MATCH_ODDS, or also OVER_UNDER_25 / CORRECT_SCORE / BOTH_TEAMS_TO_SCORE? — Answered: only MATCH_ODDS.
3. Time window: 24 hours ahead and 3 hours back — suitable? — Answered: yes.
