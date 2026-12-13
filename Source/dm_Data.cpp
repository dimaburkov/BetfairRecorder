//---------------------------------------------------------------------------
#include <vcl.h>
#pragma hdrstop

#include "dm_Data.h"
#include "u_Database.h"
//---------------------------------------------------------------------------
#pragma package(smart_init)
#pragma resource "*.dfm"
TdmData *dmData;
//---------------------------------------------------------------------------
__fastcall TdmData::TdmData(TComponent* Owner)
	: TDataModule(Owner),
	  FDatabase(NULL)
{
	// Components from the .dfm are already loaded here.
	FDatabase = new TDatabase(FDConnection);
}
//---------------------------------------------------------------------------
__fastcall TdmData::~TdmData()
{
	delete FDatabase;
}
//---------------------------------------------------------------------------
String TdmData::DefaultDatabaseFile()
{
	return ExtractFilePath(Application->ExeName) + L"Db\\betfair.db";
}
//---------------------------------------------------------------------------
void TdmData::OpenDatabase(const String &AFileName)
{
	FDatabase->Open(AFileName);
	FDatabase->EnsureSchema();
}
//---------------------------------------------------------------------------
