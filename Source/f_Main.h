//---------------------------------------------------------------------------
// Main window.
//---------------------------------------------------------------------------
#ifndef f_MainH
#define f_MainH
//---------------------------------------------------------------------------
#include <System.Classes.hpp>
#include <Vcl.Controls.hpp>
#include <Vcl.StdCtrls.hpp>
#include <Vcl.Forms.hpp>
#include <Vcl.ComCtrls.hpp>
#include <Vcl.Menus.hpp>
#include <Vcl.ExtCtrls.hpp>
#include <System.Actions.hpp>
#include <Vcl.ActnList.hpp>
#include <memory>
//---------------------------------------------------------------------------
class TBetfairSession;
//---------------------------------------------------------------------------
class TfmMain : public TForm
{
__published:	// IDE-managed Components
	TStatusBar *sbMain;
	TMainMenu *mmMain;
	TMenuItem *miFile;
	TMenuItem *miSettings;
	TMenuItem *miFileSep1;
	TMenuItem *miExit;
	TMenuItem *miBetfair;
	TMenuItem *miConnect;
	TMenuItem *miDisconnect;
	TMenuItem *miBetfairSep1;
	TMenuItem *miUpdateCatalogue;
	TActionList *alMain;
	TAction *actSettings;
	TAction *actExit;
	TAction *actConnect;
	TAction *actDisconnect;
	TAction *actUpdateCatalogue;
	TTimer *tmKeepAlive;
	TListView *lvMarkets;
	void __fastcall actSettingsExecute(TObject *Sender);
	void __fastcall actExitExecute(TObject *Sender);
	void __fastcall actConnectExecute(TObject *Sender);
	void __fastcall actConnectUpdate(TObject *Sender);
	void __fastcall actDisconnectExecute(TObject *Sender);
	void __fastcall actDisconnectUpdate(TObject *Sender);
	void __fastcall actUpdateCatalogueExecute(TObject *Sender);
	void __fastcall actUpdateCatalogueUpdate(TObject *Sender);
	void __fastcall tmKeepAliveTimer(TObject *Sender);
	void __fastcall FormClose(TObject *Sender, TCloseAction &Action);
private:	// User declarations
	std::unique_ptr<TBetfairSession> FSession;
	int FSoccerMarkets;

	void ShowDatabaseInfo();
	void ShowConnectionState(const String &AText);
	String ConnectedPrefix() const;
	void ShowConnected();
	// Logs in and checks the API. AInteractive: may ask for settings / password
	// and shows errors in a message box. Returns true when connected.
	bool Connect(bool AInteractive);
	void Disconnect();
	// Loads the catalogue from Betfair into the database and refreshes the list.
	void UpdateCatalogue();
	// Fills the market list from the database (current settings and time window).
	void ShowCatalogue(const String &AUpdatedText);
public:		// User declarations
	__fastcall TfmMain(TComponent* Owner);
	__fastcall ~TfmMain();
};
//---------------------------------------------------------------------------
extern PACKAGE TfmMain *fmMain;
//---------------------------------------------------------------------------
#endif
