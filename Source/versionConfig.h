//---------------------------------------------------------------------------
// Application name, version and the database schema version it works with.
//---------------------------------------------------------------------------
#ifndef versionConfigH
#define versionConfigH
//---------------------------------------------------------------------------
#define APP_NAME          L"Betfair Recorder"
#define APP_VERSION       L"0.1.0"

// Schema version this build creates and expects (PRAGMA user_version).
// Raise it together with a new TDatabase::MigrateToN step.
#define DB_SCHEMA_VERSION 1
//---------------------------------------------------------------------------
#endif
