//---------------------------------------------------------------------------
#include <vcl.h>
#pragma hdrstop

#include "f_Main.h"
#include "dm_Data.h"
#include "u_Database.h"
#include "versionConfig.h"
//---------------------------------------------------------------------------
#pragma package(smart_init)
#pragma resource "*.dfm"
TfmMain *fmMain;

// Status bar panels.
static const int SB_SCHEMA   = 0;
static const int SB_DATABASE = 1;
//---------------------------------------------------------------------------
__fastcall TfmMain::TfmMain(TComponent* Owner)
	: TForm(Owner)
{
	Caption = APP_NAME;
	ShowDatabaseInfo();
}
//---------------------------------------------------------------------------
void TfmMain::ShowDatabaseInfo()
{
	TDatabase *db = dmData->Database();
	sbMain->Panels->Items[SB_SCHEMA]->Text = L"Schema v" + IntToStr(db->SchemaVersion());
	sbMain->Panels->Items[SB_DATABASE]->Text = db->FileName();
}
//---------------------------------------------------------------------------
