//---------------------------------------------------------------------------
#include <vcl.h>
#pragma hdrstop

#include <memory>
#include <System.IniFiles.hpp>
#include "u_AppConfig.h"
#include "u_Secret.h"
//---------------------------------------------------------------------------
#pragma package(smart_init)
//---------------------------------------------------------------------------
namespace
{
	const wchar_t *cBetfair = L"Betfair";
}
//---------------------------------------------------------------------------
TAppConfig &AppConfig()
{
	static TAppConfig config;
	return config;
}
//---------------------------------------------------------------------------
TAppConfig::TAppConfig()
	: RememberPassword(false),
	  KeepAliveMinutes(60),
	  ShowCredentials(false)
{
}
//---------------------------------------------------------------------------
String TAppConfig::FileName()
{
	return ExtractFilePath(Application->ExeName) + L"BetfairRecorder.ini";
}
//---------------------------------------------------------------------------
void TAppConfig::Load()
{
	std::unique_ptr<TMemIniFile> ini(new TMemIniFile(FileName(), TEncoding::UTF8));

	// The App Key is stored encrypted; a plain value (older ini) is accepted
	// and encrypted on the next Save.
	const String storedKey = ini->ReadString(cBetfair, L"AppKey", L"").Trim();
	AppKey = UnprotectString(storedKey);
	if (AppKey.IsEmpty())
		AppKey = storedKey;
	Username         = ini->ReadString(cBetfair, L"Username", L"").Trim();
	RememberPassword = ini->ReadBool(cBetfair, L"RememberPassword", false);
	Password         = RememberPassword
		? UnprotectString(ini->ReadString(cBetfair, L"Password", L""))
		: String();
	ShowCredentials  = ini->ReadBool(cBetfair, L"ShowCredentials", false);
	KeepAliveMinutes = ini->ReadInteger(cBetfair, L"KeepAliveMinutes", 60);
	if (KeepAliveMinutes < MinKeepAliveMinutes) KeepAliveMinutes = MinKeepAliveMinutes;
	if (KeepAliveMinutes > MaxKeepAliveMinutes) KeepAliveMinutes = MaxKeepAliveMinutes;
}
//---------------------------------------------------------------------------
void TAppConfig::Save()
{
	std::unique_ptr<TMemIniFile> ini(new TMemIniFile(FileName(), TEncoding::UTF8));

	ini->WriteString(cBetfair, L"AppKey", ProtectString(AppKey));
	ini->WriteString(cBetfair, L"Username", Username);
	ini->WriteBool(cBetfair, L"RememberPassword", RememberPassword);
	if (RememberPassword && !Password.IsEmpty())
		ini->WriteString(cBetfair, L"Password", ProtectString(Password));
	else
		ini->DeleteKey(cBetfair, L"Password");
	ini->WriteInteger(cBetfair, L"KeepAliveMinutes", KeepAliveMinutes);
	ini->WriteBool(cBetfair, L"ShowCredentials", ShowCredentials);

	ini->UpdateFile();
}
//---------------------------------------------------------------------------
String TAppConfig::DisplayUsername(const String &AUsername) const
{
	if (ShowCredentials || AUsername.IsEmpty())
		return AUsername;
	// "***" has a fixed length so the real length of the name is not shown.
	if (AUsername.Length() < 6)
		return AUsername.SubString(1, 1) + L"***";
	return AUsername.SubString(1, 3) + L"***" + AUsername.SubString(AUsername.Length() - 1, 2);
}
//---------------------------------------------------------------------------
