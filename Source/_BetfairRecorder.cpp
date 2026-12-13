//---------------------------------------------------------------------------

#include <vcl.h>
#pragma hdrstop
#include <tchar.h>
//---------------------------------------------------------------------------
USEFORM("f_Main.cpp", fmMain);
USEFORM("dm_Data.cpp", dmData); /* TDataModule: File Type */
#include "dm_Data.h"
#include "u_AppConfig.h"
#include "versionConfig.h"
//---------------------------------------------------------------------------
int WINAPI _tWinMain(HINSTANCE, HINSTANCE, LPTSTR, int)
{
	try
	{
		Application->Initialize();
		Application->MainFormOnTaskBar = true;
		Application->Title = APP_NAME;

		AppConfig().Load();

		// The database is opened before the main form: the form shows its state.
		Application->CreateForm(__classid(TdmData), &dmData);
		const String dbFile = TdmData::DefaultDatabaseFile();
		try
		{
			dmData->OpenDatabase(dbFile);
		}
		catch (Exception &e)
		{
			const String msg = L"Cannot open the database:\n" + dbFile + L"\n\n" + e.Message;
			Application->MessageBox(msg.c_str(), APP_NAME, MB_OK | MB_ICONERROR);
			return 1;
		}

		Application->CreateForm(__classid(TfmMain), &fmMain);
		Application->Run();
	}
	catch (Exception &exception)
	{
		Application->ShowException(&exception);
	}
	catch (...)
	{
		try
		{
			throw Exception("");
		}
		catch (Exception &exception)
		{
			Application->ShowException(&exception);
		}
	}
	return 0;
}
//---------------------------------------------------------------------------
