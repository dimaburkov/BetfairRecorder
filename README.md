# BetfairRecorder

Windows application that records Betfair Exchange football prices (best BACK/LAY, pre-match and in-play) via the Betfair API into a local SQLite database for later analysis.

## Build

- RAD Studio 13 (C++Builder, Clang), Win32.
- Open `Source/_BetfairRecorder.cbproj`, build Debug; the exe goes to `Exe/`.
- Command line: run `rsvars.bat` from `Studio\37.0\bin`, then
  `msbuild Source\_BetfairRecorder.cbproj /p:Config=Debug /p:Platform=Win32`.
- Debug build uses runtime packages (`rtl370.bpl`, `vcl370.bpl` from RAD Studio must be on PATH).

## Layout

- `Source/` — project and sources
- `Exe/` — build output and runtime data (database, settings — not in git)
- `Docs/Jobs/` — task list, `Docs/Tech/` — technical notes

Betfair API keys and certificates are never stored in the repository.
