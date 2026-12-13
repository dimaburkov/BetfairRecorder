//---------------------------------------------------------------------------
#include <vcl.h>
#pragma hdrstop

#include "u_Database.h"
#include "versionConfig.h"
//---------------------------------------------------------------------------
#pragma package(smart_init)
//---------------------------------------------------------------------------
TDatabase::TDatabase(TFDConnection *AConnection)
	: FConnection(AConnection)
{
}
//---------------------------------------------------------------------------
void TDatabase::Open(const String &AFileName)
{
	const String dir = ExtractFileDir(AFileName);
	if (!dir.IsEmpty() && !ForceDirectories(dir))
		throw Exception(L"Cannot create the database folder: " + dir);

	// Connection parameters (foreign keys, WAL journal, normal locking) are set
	// in dm_Data.dfm. OpenMode defaults to CreateUTF8: a missing file is created.
	FConnection->Connected = false;
	FConnection->Params->Values[L"Database"] = AFileName;
	FConnection->Connected = true;
}
//---------------------------------------------------------------------------
void TDatabase::Close()
{
	FConnection->Connected = false;
}
//---------------------------------------------------------------------------
bool TDatabase::IsOpen() const
{
	return FConnection->Connected;
}
//---------------------------------------------------------------------------
String TDatabase::FileName() const
{
	return FConnection->Params->Values[L"Database"];
}
//---------------------------------------------------------------------------
int TDatabase::SchemaVersion() const
{
	return FConnection->ExecSQLScalar(L"PRAGMA user_version");
}
//---------------------------------------------------------------------------
void TDatabase::Execute(const String &ASql)
{
	FConnection->ExecSQL(ASql);
}
//---------------------------------------------------------------------------
void TDatabase::EnsureSchema()
{
	int version = SchemaVersion();
	if (version == DB_SCHEMA_VERSION)
		return;
	if (version > DB_SCHEMA_VERSION)
		throw Exception(L"The database schema version (%d) is newer than this "
			L"program supports (%d). Please use a newer version of the program.",
			ARRAYOFCONST((version, DB_SCHEMA_VERSION)));

	FConnection->StartTransaction();
	try
	{
		// Migration ladder: each step raises the schema by one version.
		if (version < 1) { MigrateTo1(); version = 1; }
		// if (version < 2) { MigrateTo2(); version = 2; }

		// PRAGMA takes no parameters; version is an integer from code.
		Execute(L"PRAGMA user_version = " + IntToStr(version));
		FConnection->Commit();
	}
	catch (...)
	{
		FConnection->Rollback();
		throw;
	}
}
//---------------------------------------------------------------------------
// v1: Betfair football catalogue (competitions, events, markets, runners) and
// recorded prices (market_snapshots, runner_prices).
// Column meanings: Docs/Tech/BetfairRecorder-tech.md, "Schema v1".
void TDatabase::MigrateTo1()
{
	Execute(
		L"CREATE TABLE competitions ("
		L"  competition_id INTEGER PRIMARY KEY,"
		L"  name           TEXT NOT NULL,"
		L"  region         TEXT"
		L")");

	Execute(
		L"CREATE TABLE events ("
		L"  event_id       INTEGER PRIMARY KEY,"
		L"  competition_id INTEGER REFERENCES competitions(competition_id),"
		L"  name           TEXT NOT NULL,"
		L"  country_code   TEXT,"
		L"  timezone       TEXT,"
		L"  open_date      TEXT"
		L")");

	Execute(
		L"CREATE TABLE markets ("
		L"  market_id         TEXT PRIMARY KEY,"
		L"  event_id          INTEGER NOT NULL REFERENCES events(event_id),"
		L"  market_name       TEXT NOT NULL,"
		L"  market_type       TEXT NOT NULL,"
		L"  betting_type      TEXT,"
		L"  market_start_time TEXT,"
		L"  turn_in_play      INTEGER,"
		L"  market_base_rate  REAL,"
		L"  is_recorded       INTEGER NOT NULL DEFAULT 0,"
		L"  final_status      TEXT,"
		L"  settled_at        TEXT,"
		L"  created_at        TEXT NOT NULL DEFAULT (strftime('%Y-%m-%dT%H:%M:%fZ', 'now'))"
		L")");
	Execute(L"CREATE INDEX ix_markets_event ON markets(event_id)");

	Execute(
		L"CREATE TABLE runners ("
		L"  market_id     TEXT NOT NULL REFERENCES markets(market_id),"
		L"  selection_id  INTEGER NOT NULL,"
		L"  handicap      REAL NOT NULL DEFAULT 0,"
		L"  runner_name   TEXT NOT NULL,"
		L"  sort_priority INTEGER,"
		L"  result        TEXT,"
		L"  PRIMARY KEY (market_id, selection_id, handicap)"
		L")");

	Execute(
		L"CREATE TABLE market_snapshots ("
		L"  snapshot_id     INTEGER PRIMARY KEY AUTOINCREMENT,"
		L"  market_id       TEXT NOT NULL REFERENCES markets(market_id),"
		L"  taken_at        TEXT NOT NULL,"
		L"  status          TEXT NOT NULL,"
		L"  in_play         INTEGER,"
		L"  bet_delay       INTEGER,"
		L"  is_delayed      INTEGER,"
		L"  total_matched   REAL,"
		L"  total_available REAL,"
		L"  active_runners  INTEGER,"
		L"  last_match_time TEXT,"
		L"  version         INTEGER"
		L")");
	Execute(L"CREATE INDEX ix_market_snapshots_market_time ON market_snapshots(market_id, taken_at)");

	// Prices are deleted together with their snapshot (ON DELETE CASCADE).
	Execute(
		L"CREATE TABLE runner_prices ("
		L"  snapshot_id       INTEGER NOT NULL REFERENCES market_snapshots(snapshot_id) ON DELETE CASCADE,"
		L"  selection_id      INTEGER NOT NULL,"
		L"  handicap          REAL NOT NULL DEFAULT 0,"
		L"  status            TEXT,"
		L"  last_price_traded REAL,"
		L"  total_matched     REAL,"
		L"  adjustment_factor REAL,"
		L"  back_price_1 REAL, back_size_1 REAL,"
		L"  back_price_2 REAL, back_size_2 REAL,"
		L"  back_price_3 REAL, back_size_3 REAL,"
		L"  lay_price_1  REAL, lay_size_1  REAL,"
		L"  lay_price_2  REAL, lay_size_2  REAL,"
		L"  lay_price_3  REAL, lay_size_3  REAL,"
		L"  PRIMARY KEY (snapshot_id, selection_id, handicap)"
		L") WITHOUT ROWID");
}
//---------------------------------------------------------------------------
