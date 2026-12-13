//---------------------------------------------------------------------------
// Data module: the single FireDAC connection to the SQLite database.
// The database file is set in code (TdmData::OpenDatabase), not in the .dfm.
//---------------------------------------------------------------------------
#ifndef dm_DataH
#define dm_DataH
//---------------------------------------------------------------------------
#include <System.Classes.hpp>
#include <Data.DB.hpp>
#include <FireDAC.Stan.Intf.hpp>
#include <FireDAC.Stan.Option.hpp>
#include <FireDAC.Stan.Error.hpp>
#include <FireDAC.UI.Intf.hpp>
#include <FireDAC.Phys.Intf.hpp>
#include <FireDAC.Stan.Def.hpp>
#include <FireDAC.Stan.Pool.hpp>
#include <FireDAC.Stan.Async.hpp>
#include <FireDAC.Phys.hpp>
#include <FireDAC.Stan.Param.hpp>
#include <FireDAC.DatS.hpp>
#include <FireDAC.DApt.Intf.hpp>
#include <FireDAC.DApt.hpp>
#include <FireDAC.Comp.DataSet.hpp>
#include <FireDAC.Comp.Client.hpp>
#include <FireDAC.Stan.ExprFuncs.hpp>
#include <FireDAC.Phys.SQLiteDef.hpp>
#include <FireDAC.Phys.SQLite.hpp>
#include <FireDAC.Phys.SQLiteWrapper.Stat.hpp>	// SQLite is linked into the driver, no sqlite3.dll needed
#include <FireDAC.Comp.UI.hpp>
#include <FireDAC.VCLUI.Wait.hpp>
//---------------------------------------------------------------------------
class TDatabase;
//---------------------------------------------------------------------------
class TdmData : public TDataModule
{
__published:	// IDE-managed Components
	TFDConnection *FDConnection;
	TFDPhysSQLiteDriverLink *FDPhysSQLiteDriverLink;
	TFDGUIxWaitCursor *FDGUIxWaitCursor;
private:	// User declarations
	TDatabase *FDatabase;
public:		// User declarations
	__fastcall TdmData(TComponent* Owner);
	__fastcall ~TdmData();

	// Default database file: <exe folder>\Db\betfair.db.
	static String DefaultDatabaseFile();

	// Opens (creates if missing) the database file and brings it to the current
	// schema. Throws an exception on failure.
	void OpenDatabase(const String &AFileName);

	TDatabase *Database() const { return FDatabase; }
};
//---------------------------------------------------------------------------
extern PACKAGE TdmData *dmData;
//---------------------------------------------------------------------------
#endif
