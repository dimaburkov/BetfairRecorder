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
	}
}
//---------------------------------------------------------------------------
