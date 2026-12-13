//---------------------------------------------------------------------------
#include <vcl.h>
#pragma hdrstop

#include <windows.h>
#include <wincrypt.h>
#include <System.NetEncoding.hpp>
#include "u_Secret.h"
//---------------------------------------------------------------------------
#pragma package(smart_init)
#pragma comment(lib, "crypt32.lib")
//---------------------------------------------------------------------------
namespace
{
	const wchar_t *cDescription = L"BetfairRecorder";

	// Copies a DPAPI output blob into TBytes and frees it.
	TBytes TakeBlob(DATA_BLOB &ABlob)
	{
		TBytes result;
		result.Length = ABlob.cbData;
		if (ABlob.cbData > 0)
			memcpy(&result[0], ABlob.pbData, ABlob.cbData);
		SecureZeroMemory(ABlob.pbData, ABlob.cbData);
		LocalFree(ABlob.pbData);
		return result;
	}
}
//---------------------------------------------------------------------------
String ProtectString(const String &APlain)
{
	if (APlain.IsEmpty())
		return String();

	TBytes plain = TEncoding::UTF8->GetBytes(APlain);
	DATA_BLOB in;
	in.cbData = plain.Length;
	in.pbData = &plain[0];
	DATA_BLOB out = {0, nullptr};

	const BOOL ok = CryptProtectData(&in, cDescription, nullptr, nullptr, nullptr,
		CRYPTPROTECT_UI_FORBIDDEN, &out);
	SecureZeroMemory(&plain[0], plain.Length);
	if (!ok)
		RaiseLastOSError();

	const TBytes encrypted = TakeBlob(out);
	return TNetEncoding::Base64String->EncodeBytesToString(&encrypted[0], encrypted.Length);
}
//---------------------------------------------------------------------------
String UnprotectString(const String &AProtected)
{
	if (AProtected.IsEmpty())
		return String();

	TBytes encrypted;
	try
	{
		encrypted = TNetEncoding::Base64String->DecodeStringToBytes(AProtected);
	}
	catch (...)
	{
		return String();
	}
	if (encrypted.Length == 0)
		return String();

	DATA_BLOB in;
	in.cbData = encrypted.Length;
	in.pbData = &encrypted[0];
	DATA_BLOB out = {0, nullptr};
	if (!CryptUnprotectData(&in, nullptr, nullptr, nullptr, nullptr,
		CRYPTPROTECT_UI_FORBIDDEN, &out))
		return String();

	TBytes plain = TakeBlob(out);
	const String result = TEncoding::UTF8->GetString(plain);
	if (plain.Length > 0)
		SecureZeroMemory(&plain[0], plain.Length);
	return result;
}
//---------------------------------------------------------------------------
