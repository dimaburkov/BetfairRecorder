//---------------------------------------------------------------------------
// SQLite database file: open / close and schema migrations.
//---------------------------------------------------------------------------
#ifndef u_DatabaseH
#define u_DatabaseH
//---------------------------------------------------------------------------
#include <System.hpp>
#include <FireDAC.Comp.Client.hpp>
//---------------------------------------------------------------------------
class TDatabase
{
public:
	explicit TDatabase(TFDConnection *AConnection);	// does not own the connection

	// Opens the database file AFileName; the file and its folder are created
	// if missing.
	void Open(const String &AFileName);
	void Close();
	bool IsOpen() const;
	String FileName() const;

	// Schema version stored in the open database (PRAGMA user_version).
	int SchemaVersion() const;

	// Brings the schema to DB_SCHEMA_VERSION in one transaction.
	// A database newer than this program raises an exception and is not changed.
	void EnsureSchema();

	// Executes a statement that returns no rows.
	void Execute(const String &ASql);

	TFDConnection *Connection() const { return FConnection; }

private:
	TFDConnection *FConnection;

	void MigrateTo1();

	TDatabase(const TDatabase &);
	TDatabase &operator=(const TDatabase &);
};
//---------------------------------------------------------------------------
#endif
