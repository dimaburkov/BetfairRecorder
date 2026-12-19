//---------------------------------------------------------------------------
#include <vcl.h>
#pragma hdrstop

#include <memory>
#include "f_Settings.h"
#include "u_AppConfig.h"
//---------------------------------------------------------------------------
#pragma package(smart_init)
#pragma resource "*.dfm"
//---------------------------------------------------------------------------
__fastcall TfmSettings::TfmSettings(TComponent* Owner)
	: TForm(Owner)
{
}
//---------------------------------------------------------------------------
bool TfmSettings::Execute(TAppConfig &AConfig)
{
	std::unique_ptr<TfmSettings> form(new TfmSettings(Application));
	form->LoadFrom(AConfig);
	if (form->ShowModal() != mrOk)
		return false;
	form->SaveTo(AConfig);
	AConfig.Save();
	return true;
}
//---------------------------------------------------------------------------
void TfmSettings::LoadFrom(const TAppConfig &AConfig)
{
	edAppKey->Text = AConfig.AppKey;
	edUsername->Text = AConfig.Username;
	cbRememberPassword->Checked = AConfig.RememberPassword;
	edPassword->Text = AConfig.Password;	// saved, or entered earlier in this run
	edKeepAlive->Text = IntToStr(AConfig.KeepAliveMinutes);
	edMarketTypes->Text = AConfig.MarketTypes;
	edHoursAhead->Text = IntToStr(AConfig.HoursAhead);
	edHoursBack->Text = IntToStr(AConfig.HoursBack);
	cbShowCredentials->Checked = AConfig.ShowCredentials;
	cbShowCredentialsClick(nullptr);
}
//---------------------------------------------------------------------------
void TfmSettings::SaveTo(TAppConfig &AConfig) const
{
	AConfig.AppKey = edAppKey->Text.Trim();
	AConfig.Username = edUsername->Text.Trim();
	AConfig.RememberPassword = cbRememberPassword->Checked;
	// Without "Remember password" the password is kept in memory only (until the
	// program is closed); TAppConfig::Save writes it only when it is remembered.
	AConfig.Password = edPassword->Text;
	AConfig.KeepAliveMinutes = StrToInt(edKeepAlive->Text.Trim());
	AConfig.ShowCredentials = cbShowCredentials->Checked;
	AConfig.MarketTypes = TAppConfig::NormalizeMarketTypes(edMarketTypes->Text);
	AConfig.HoursAhead = StrToInt(edHoursAhead->Text.Trim());
	AConfig.HoursBack = StrToInt(edHoursBack->Text.Trim());
}
//---------------------------------------------------------------------------
// App Key and username are masked unless "Show" is checked (e.g. while recording a video).
void __fastcall TfmSettings::cbShowCredentialsClick(TObject *Sender)
{
	const wchar_t mask = cbShowCredentials->Checked ? L'\0' : L'*';
	edAppKey->PasswordChar = mask;
	edUsername->PasswordChar = mask;
}
//---------------------------------------------------------------------------
// Shows a warning and focuses AEdit if its number is outside AMin..AMax.
bool TfmSettings::CheckRange(TEdit *AEdit, const String &AName, int AMin, int AMax)
{
	const int value = StrToIntDef(AEdit->Text.Trim(), -1);
	if (value >= AMin && value <= AMax)
		return true;
	MessageDlg(Format(L"%s must be from %d to %d.", ARRAYOFCONST((AName, AMin, AMax))),
		mtWarning, TMsgDlgButtons() << mbOK, 0);
	AEdit->SetFocus();
	return false;
}
//---------------------------------------------------------------------------
void __fastcall TfmSettings::FormCloseQuery(TObject *Sender, bool &CanClose)
{
	if (ModalResult != mrOk)
		return;

	const int minutes = StrToIntDef(edKeepAlive->Text.Trim(), -1);
	if (minutes < TAppConfig::MinKeepAliveMinutes || minutes > TAppConfig::MaxKeepAliveMinutes)
	{
		MessageDlg(Format(L"Keep-alive interval must be from %d to %d minutes.",
			ARRAYOFCONST((TAppConfig::MinKeepAliveMinutes, TAppConfig::MaxKeepAliveMinutes))),
			mtWarning, TMsgDlgButtons() << mbOK, 0);
		edKeepAlive->SetFocus();
		CanClose = false;
		return;
	}
	if (cbRememberPassword->Checked && edPassword->Text.IsEmpty())
	{
		MessageDlg(L"Enter the password or clear \"Remember password\".",
			mtWarning, TMsgDlgButtons() << mbOK, 0);
		edPassword->SetFocus();
		CanClose = false;
		return;
	}

	// Catalogue
	const String types = TAppConfig::NormalizeMarketTypes(edMarketTypes->Text);
	bool typesValid = !types.IsEmpty();
	for (int i = 1; typesValid && i <= types.Length(); ++i)
	{
		const wchar_t ch = types[i];
		typesValid = (ch >= L'A' && ch <= L'Z') || (ch >= L'0' && ch <= L'9') || ch == L'_' || ch == L',';
	}
	if (!typesValid)
	{
		MessageDlg(L"Enter Betfair market type codes separated by commas, e.g. MATCH_ODDS,OVER_UNDER_25.",
			mtWarning, TMsgDlgButtons() << mbOK, 0);
		edMarketTypes->SetFocus();
		CanClose = false;
		return;
	}
	if (!CheckRange(edHoursAhead, L"Hours ahead", TAppConfig::MinHoursAhead, TAppConfig::MaxHoursAhead)
		|| !CheckRange(edHoursBack, L"Hours back", TAppConfig::MinHoursBack, TAppConfig::MaxHoursBack))
		CanClose = false;
}
//---------------------------------------------------------------------------
