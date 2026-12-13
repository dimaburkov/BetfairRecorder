//---------------------------------------------------------------------------
#include <vcl.h>
#pragma hdrstop

#include <memory>
#include <System.Net.HttpClient.hpp>
#include <System.Net.URLClient.hpp>
#include <System.JSON.hpp>
#include "u_BetfairSession.h"
//---------------------------------------------------------------------------
#pragma package(smart_init)
//---------------------------------------------------------------------------
namespace
{
	// String value at a JSON path ("a.b.c"), or ADefault if missing.
	String JsonString(TJSONValue *AJson, const String &APath, const String &ADefault = String())
	{
		TJSONValue *value = AJson ? AJson->FindValue(APath) : nullptr;
		return value ? value->Value() : ADefault;
	}

	// Identity endpoints of the international exchange (betfair.com).
	const wchar_t *cLoginUrl     = L"https://identitysso.betfair.com/api/login";
	const wchar_t *cKeepAliveUrl = L"https://identitysso.betfair.com/api/keepAlive";
	const wchar_t *cLogoutUrl    = L"https://identitysso.betfair.com/api/logout";

	const int cConnectTimeoutMs  = 15000;
	const int cResponseTimeoutMs = 30000;

	struct TIdentityAnswer
	{
		String Status;	// SUCCESS / FAIL / LIMITED_ACCESS / LOGIN_RESTRICTED
		String Error;	// error code, empty on success
		String Token;
	};

	// Sends an identity request (form fields or no body) and parses the JSON answer.
	TIdentityAnswer IdentityCall(const String &AUrl, const String &AAppKey,
		const String &AToken, TStrings *AForm, int ATimeoutMs)
	{
		TNetHeaders headers;
		headers.Length = AToken.IsEmpty() ? 1 : 2;
		headers[0] = TNameValuePair(L"X-Application", AAppKey);
		if (!AToken.IsEmpty())
			headers[1] = TNameValuePair(L"X-Authentication", AToken);

		std::unique_ptr<THTTPClient> http(THTTPClient::Create());
		http->ConnectionTimeout = ATimeoutMs > 0 ? ATimeoutMs : cConnectTimeoutMs;
		http->ResponseTimeout   = ATimeoutMs > 0 ? ATimeoutMs : cResponseTimeoutMs;
		http->Accept            = L"application/json";

		_di_IHTTPResponse response;
		try
		{
			if (AForm)
				response = http->Post(AUrl, AForm, nullptr, TEncoding::UTF8, headers);
			else
			{
				std::unique_ptr<TStringStream> empty(new TStringStream(String(), TEncoding::UTF8, false));
				response = http->Post(AUrl, empty.get(), nullptr, headers);
			}
		}
		catch (Exception &e)
		{
			throw EBetfairError(L"NETWORK", L"Cannot reach Betfair: " + e.Message);
		}

		const String body = response->ContentAsString(TEncoding::UTF8);
		std::unique_ptr<TJSONValue> json(TJSONObject::ParseJSONValue(body));
		TJSONObject *obj = dynamic_cast<TJSONObject*>(json.get());
		if (!obj)
			throw EBetfairError(L"BAD_RESPONSE", Format(L"Unexpected answer from Betfair "
				L"(HTTP %d %s).", ARRAYOFCONST((response->StatusCode, response->StatusText))));

		TIdentityAnswer answer;
		answer.Status = JsonString(obj, L"status");
		answer.Error  = JsonString(obj, L"error");
		answer.Token  = JsonString(obj, L"token");
		return answer;
	}

	void ThrowIfFailed(const TIdentityAnswer &AAnswer)
	{
		if (AAnswer.Status == L"SUCCESS")
			return;
		const String code = !AAnswer.Error.IsEmpty() ? AAnswer.Error
			: (!AAnswer.Status.IsEmpty() ? AAnswer.Status : String(L"UNKNOWN"));
		throw EBetfairError(code, BetfairErrorText(code));
	}
}
//---------------------------------------------------------------------------
String BetfairErrorText(const String &ACode)
{
	struct TItem { const wchar_t *Code; const wchar_t *Text; };
	static const TItem items[] = {
		// Login (identity) errors
		{ L"INVALID_USERNAME_OR_PASSWORD", L"Wrong username or password." },
		{ L"ACCOUNT_NOW_LOCKED",           L"The account is now locked after failed logins. Unlock it on betfair.com." },
		{ L"ACCOUNT_ALREADY_LOCKED",       L"The account is locked. Unlock it on betfair.com." },
		{ L"PENDING_AUTH",                 L"The account is pending authentication." },
		{ L"KYC_SUSPEND",                  L"The account is suspended until identity verification (KYC) is complete." },
		{ L"SUSPENDED",                    L"The account is suspended." },
		{ L"CLOSED",                       L"The account is closed." },
		{ L"SELF_EXCLUDED",                L"The account is self-excluded." },
		{ L"SECURITY_RESTRICTED_LOCATION", L"Login is not allowed from this location." },
		{ L"BETTING_RESTRICTED_LOCATION",  L"Betting is not allowed from this location." },
		{ L"CERT_AUTH_REQUIRED",           L"Betfair requires certificate login for this account." },
		{ L"CHANGE_PASSWORD_REQUIRED",     L"Betfair requires a password change. Log in on betfair.com first." },
		{ L"PERSONAL_MESSAGE_REQUIRED",    L"Betfair has a message for you. Log in on betfair.com first." },
		{ L"TEMPORARY_BAN_TOO_MANY_REQUESTS", L"Too many login attempts; Betfair temporarily blocks logins. Try again later." },
		{ L"INPUT_VALIDATION_ERROR",       L"Betfair rejected the request. Check the App Key and the username." },
		{ L"NO_SESSION",                   L"The Betfair session has expired." },
		// Betting API (APINGException) errors
		{ L"INVALID_APP_KEY",              L"The App Key is invalid. Check it in File > Settings." },
		{ L"NO_APP_KEY",                   L"No App Key was sent. Enter it in File > Settings." },
		{ L"INVALID_SESSION_INFORMATION",  L"The Betfair session is invalid or has expired." },
		{ L"ACCESS_DENIED",                L"Access denied: the account or App Key is not allowed to use this operation." },
		{ L"TOO_MANY_REQUESTS",            L"Too many requests to Betfair." },
		{ L"TOO_MUCH_DATA",                L"The request asks for too much data." },
		{ L"INVALID_INPUT_DATA",           L"Betfair rejected the request data." },
		{ L"SERVICE_BUSY",                 L"Betfair is busy. Try again later." },
		{ L"TIMEOUT_ERROR",                L"Betfair did not answer in time. Try again later." },
		{ L"UNEXPECTED_ERROR",             L"Unexpected error on the Betfair side. Try again later." },
	};
	for (const TItem &item : items)
		if (ACode == item.Code)
			return String(item.Text) + L" (" + ACode + L")";
	return L"Betfair error: " + ACode;
}
//---------------------------------------------------------------------------
bool IsSessionExpiredCode(const String &ACode)
{
	return ACode == L"NO_SESSION" || ACode == L"INVALID_SESSION_INFORMATION";
}
//---------------------------------------------------------------------------
TBetfairSession::TBetfairSession()
	: FLastKeepAlive(0)
{
}
//---------------------------------------------------------------------------
TBetfairSession::~TBetfairSession()
{
	Clear();
}
//---------------------------------------------------------------------------
void TBetfairSession::Clear()
{
	FToken = String();
	FLastKeepAlive = 0;
}
//---------------------------------------------------------------------------
void TBetfairSession::Login(const String &AAppKey, const String &AUsername, const String &APassword)
{
	Clear();
	if (AAppKey.IsEmpty())
		throw EBetfairError(L"NO_APP_KEY", BetfairErrorText(L"NO_APP_KEY"));

	std::unique_ptr<TStringList> form(new TStringList);
	form->Add(L"username=" + AUsername);
	form->Add(L"password=" + APassword);
	const TIdentityAnswer answer = IdentityCall(cLoginUrl, AAppKey, L"", form.get(), 0);
	form->Clear();

	ThrowIfFailed(answer);
	if (answer.Token.IsEmpty())
		throw EBetfairError(L"BAD_RESPONSE", L"Betfair accepted the login but sent no session token.");

	FAppKey   = AAppKey;
	FUsername = AUsername;
	FToken    = answer.Token;
}
//---------------------------------------------------------------------------
void TBetfairSession::KeepAlive()
{
	if (!IsLoggedIn())
		throw EBetfairError(L"NO_SESSION", BetfairErrorText(L"NO_SESSION"));

	const TIdentityAnswer answer = IdentityCall(cKeepAliveUrl, FAppKey, FToken, nullptr, 0);
	if (answer.Status != L"SUCCESS" && IsSessionExpiredCode(answer.Error))
		Clear();
	ThrowIfFailed(answer);
	FLastKeepAlive = Now();
}
//---------------------------------------------------------------------------
void TBetfairSession::Logout(int ATimeoutMs)
{
	if (!IsLoggedIn())
		return;
	try
	{
		IdentityCall(cLogoutUrl, FAppKey, FToken, nullptr, ATimeoutMs);
	}
	catch (...)
	{
		// The session is dropped locally anyway; Betfair expires it by itself.
	}
	Clear();
}
//---------------------------------------------------------------------------
