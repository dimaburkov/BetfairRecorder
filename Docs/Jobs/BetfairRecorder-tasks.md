# BetfairRecorder — Tasks

Project: record Betfair Exchange football market prices (best BACK/LAY, pre-match and in-play) via the Betfair API into a local SQLite database, for later analysis and strategy testing.
Development environment: RAD Studio 13 (BDS 37.0), C++Builder / VCL, Clang compiler, FireDAC + bundled SQLite driver. Stock RAD Studio components only (no PawnShop libraries).

Language: everything in English — UI, messages, code comments, documents, commit messages. No localization / translations (a possible commercial product).

Work order (draft, refined as we go):

1. Repository, folders and empty project
2. Module skeleton and SQLite database: schema v1 (events, markets, runners, price snapshots)
3. Settings (ini) and Betfair API login: App Key, login, session, keep-alive
4. Catalogue: football events and markets (listEvents / listMarketCatalogue), stored in the DB
5. Timed price recording (listMarketBook, best BACK/LAY) — pre-match and in-play
6. Viewing recorded data and CSV export

Each task is sized at 1–2 hours. Each task gets its own branch off master and is merged into master when done. Commits and merges are made by the project owner.
Each task adds a line to `whatsNew.txt` (section "Next version (in development)").

---

## Task 1. Repository, folders and empty project

Status: done, awaiting commit (branch 1-folders).

### Goal

Set up the repository and an empty C++Builder VCL project for RAD Studio 13 that builds, runs and does not depend on PawnShop libraries.

### Branch

1-folders off master (master holds commit "0 - Init" with `.gitignore`). Merge into master when done. Commit: "1 - Empty project and folders".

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
