//---------------------------------------------------------------------------
// Settings dialog: Betfair App Key, login, password, keep-alive interval.
//---------------------------------------------------------------------------
#ifndef f_SettingsH
#define f_SettingsH
//---------------------------------------------------------------------------
#include <System.Classes.hpp>
#include <Vcl.Controls.hpp>
#include <Vcl.StdCtrls.hpp>
#include <Vcl.Forms.hpp>
#include <Vcl.ExtCtrls.hpp>
//---------------------------------------------------------------------------
class TAppConfig;
//---------------------------------------------------------------------------
class TfmSettings : public TForm
{
__published:	// IDE-managed Components
	TGroupBox *gbBetfair;
	TLabel *lbAppKey;
	TEdit *edAppKey;
	TLabel *lbUsername;
	TEdit *edUsername;
	TCheckBox *cbShowCredentials;
	TCheckBox *cbRememberPassword;
	TLabel *lbPassword;
	TEdit *edPassword;
	TLabel *lbKeepAlive;
	TEdit *edKeepAlive;
	TLabel *lbKeepAliveUnit;
	TLabel *lbNote;
	TGroupBox *gbCatalogue;
	TLabel *lbMarketTypes;
	TEdit *edMarketTypes;
	TLabel *lbHoursAhead;
	TEdit *edHoursAhead;
	TLabel *lbHoursAheadUnit;
	TLabel *lbHoursBack;
	TEdit *edHoursBack;
	TLabel *lbHoursBackUnit;
	TButton *btnOK;
	TButton *btnCancel;
	void __fastcall cbShowCredentialsClick(TObject *Sender);
	void __fastcall FormCloseQuery(TObject *Sender, bool &CanClose);
private:	// User declarations
	void LoadFrom(const TAppConfig &AConfig);
	void SaveTo(TAppConfig &AConfig) const;
	bool CheckRange(TEdit *AEdit, const String &AName, int AMin, int AMax);
public:		// User declarations
	__fastcall TfmSettings(TComponent* Owner);

	// Shows the dialog for AConfig; on OK stores the values in AConfig and
	// saves the ini file. Returns true on OK.
	static bool Execute(TAppConfig &AConfig);
};
//---------------------------------------------------------------------------
#endif
