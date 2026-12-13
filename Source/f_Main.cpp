//---------------------------------------------------------------------------
#include <vcl.h>
#pragma hdrstop

#include "f_Main.h"
#include "f_Settings.h"
#include "dm_Data.h"
#include "u_AppConfig.h"
#include "u_BetfairApi.h"
#include "u_BetfairSession.h"
#include "u_Database.h"
#include "versionConfig.h"
//---------------------------------------------------------------------------
#pragma package(smart_init)
#pragma resource "*.dfm"
TfmMain *fmMain;

// Status bar panels.
static const int SB_SCHEMA     = 0;
static const int SB_CONNECTION = 1;
static const int SB_DATABASE   = 2;
//---------------------------------------------------------------------------
__fastcall TfmMain::TfmMain(TComponent* Owner)
	: TForm(Owner),
	  FSession(new TBetfairSession),
	  FSoccerMarkets(0)
{
	Caption = APP_NAME;
	ShowDatabaseInfo();
	ShowConnectionState(L"Not connected");
}
//---------------------------------------------------------------------------
__fastcall TfmMain::~TfmMain()
{
}
//---------------------------------------------------------------------------
void TfmMain::ShowDatabaseInfo()
{
	TDatabase *db = dmData->Database();
	sbMain->Panels->Items[SB_SCHEMA]->Text = L"Schema v" + IntToStr(db->SchemaVersion());
	sbMain->Panels->Items[SB_DATABASE]->Text = db->FileName();
}
//---------------------------------------------------------------------------
void TfmMain::ShowConnectionState(const String &AText)
{
	sbMain->Panels->Items[SB_CONNECTION]->Text = AText;
}
//---------------------------------------------------------------------------
// "Connected: <user>"; the username is masked unless "Show App Key and username"
// is checked in Settings (e.g. while recording a video).
String TfmMain::ConnectedPrefix() const
{
	return L"Connected: " + AppConfig().DisplayUsername(FSession->Username());
}
//---------------------------------------------------------------------------
void TfmMain::ShowConnected()
{
	String text = ConnectedPrefix() + L", Soccer markets: " + IntToStr(FSoccerMarkets);
	if ((double)FSession->LastKeepAlive() != 0)
		text += L", keep-alive " + FormatDateTime(L"hh:nn", FSession->LastKeepAlive());
	ShowConnectionState(text);
}
//---------------------------------------------------------------------------
bool TfmMain::Connect(bool AInteractive)
{
	TAppConfig &config = AppConfig();

	if (config.AppKey.IsEmpty() || config.Username.IsEmpty())
	{
		if (!AInteractive || !TfmSettings::Execute(config))
			return false;
		if (config.AppKey.IsEmpty() || config.Username.IsEmpty())
		{
			MessageDlg(L"Enter the App Key and the username in File > Settings.",
				mtWarning, TMsgDlgButtons() << mbOK, 0);
			return false;
		}
	}

	// Saved password, or one entered in Settings / the prompt during this run.
	String password = config.Password;
	if (password.IsEmpty())
	{
		if (!AInteractive)
			return false;
		// A prompt starting with a character below #32 makes InputQuery mask the input.
		String prompt = String(L"\x1F") + L"Password for " + config.DisplayUsername(config.Username) + L":";
		if (!InputQuery(L"Connect to Betfair", prompt, password) || password.IsEmpty())
			return false;
	}

	ShowConnectionState(L"Connecting...");
	Application->ProcessMessages();
	const TCursor oldCursor = Screen->Cursor;
	Screen->Cursor = crHourGlass;
	try
	{
		try
		{
			FSession->Login(config.AppKey, config.Username, password);
			TBetfairApi api(*FSession);
			FSoccerMarkets = api.SoccerMarketCount();
		}
		__finally
		{
			Screen->Cursor = oldCursor;
		}
	}
	catch (Exception &e)
	{
		FSession->Logout(3000);
		tmKeepAlive->Enabled = false;
		ShowConnectionState(L"Not connected: " + e.Message);
		if (AInteractive)
			MessageDlg(L"Cannot connect to Betfair.\n\n" + e.Message, mtError, TMsgDlgButtons() << mbOK, 0);
		return false;
	}

	// Keep a password typed in the prompt for this run (re-login after session expiry);
	// it is written to the ini only with "Remember password".
	config.Password = password;

	tmKeepAlive->Interval = config.KeepAliveMinutes * 60 * 1000;
	tmKeepAlive->Enabled = true;
	ShowConnected();
	return true;
}
//---------------------------------------------------------------------------
void TfmMain::Disconnect()
{
	tmKeepAlive->Enabled = false;
	FSession->Logout();
	ShowConnectionState(L"Not connected");
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::tmKeepAliveTimer(TObject *Sender)
{
	try
	{
		FSession->KeepAlive();
		ShowConnected();
	}
	catch (EBetfairError &e)
	{
		if (!IsSessionExpiredCode(e.Code))
		{
			// Network or service problem: stay connected, retry on the next tick.
			ShowConnectionState(ConnectedPrefix() + L", keep-alive failed "
				+ FormatDateTime(L"hh:nn", Now()) + L": " + e.Message);
			return;
		}
		tmKeepAlive->Enabled = false;
		// One automatic re-login when the password is stored; no message boxes.
		if (!Connect(false))
			ShowConnectionState(L"Session expired: " + e.Message);
	}
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::actSettingsExecute(TObject *Sender)
{
	if (TfmSettings::Execute(AppConfig()) && FSession->IsLoggedIn())
	{
		tmKeepAlive->Interval = AppConfig().KeepAliveMinutes * 60 * 1000;
		ShowConnected();	// "Show App Key and username" may have changed
	}
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::actExitExecute(TObject *Sender)
{
	Close();
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::actConnectExecute(TObject *Sender)
{
	Connect(true);
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::actConnectUpdate(TObject *Sender)
{
	actConnect->Enabled = !FSession->IsLoggedIn();
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::actDisconnectExecute(TObject *Sender)
{
	Disconnect();
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::actDisconnectUpdate(TObject *Sender)
{
	actDisconnect->Enabled = FSession->IsLoggedIn();
}
//---------------------------------------------------------------------------
void __fastcall TfmMain::FormClose(TObject *Sender, TCloseAction &Action)
{
	tmKeepAlive->Enabled = false;
	FSession->Logout(3000);
}
//---------------------------------------------------------------------------
