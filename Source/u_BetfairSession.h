//---------------------------------------------------------------------------
// Betfair session: interactive API login, keep-alive, logout (betfair.com).
// Docs: "Login & Session Management", "Interactive Login - API Endpoint"
// (https://betfair-developer-docs.atlassian.net/wiki/x/HAMp).
//---------------------------------------------------------------------------
#ifndef u_BetfairSessionH
#define u_BetfairSessionH
//---------------------------------------------------------------------------
#include <System.hpp>
#include <System.SysUtils.hpp>
//---------------------------------------------------------------------------
// Error reported by Betfair (login status / error code, API error code) or by
// the network. Code is the Betfair code ("INVALID_USERNAME_OR_PASSWORD",
// "INVALID_APP_KEY", ...) or "NETWORK" / "BAD_RESPONSE".
class EBetfairError : public Exception
{
public:
	String Code;
	__fastcall EBetfairError(const String &ACode, const String &AMessage)
		: Exception(AMessage), Code(ACode) {}
};
//---------------------------------------------------------------------------
// Readable English text for a Betfair error code, ending with the code itself.
String BetfairErrorText(const String &ACode);

// True if the code means the session token is no longer valid.
bool IsSessionExpiredCode(const String &ACode);
//---------------------------------------------------------------------------
class TBetfairSession
{
public:
	TBetfairSession();
	~TBetfairSession();

	// Logs in; on success IsLoggedIn() is true. Throws EBetfairError.
	void Login(const String &AAppKey, const String &AUsername, const String &APassword);
	// Extends the session. Throws EBetfairError (Code NO_SESSION if expired).
	void KeepAlive();
	// Ends the session; never throws. The session is cleared in any case.
	void Logout(int ATimeoutMs = 5000);

	bool      IsLoggedIn() const    { return !FToken.IsEmpty(); }
	String    AppKey() const        { return FAppKey; }
	String    Username() const      { return FUsername; }
	String    Token() const         { return FToken; }
	TDateTime LastKeepAlive() const { return FLastKeepAlive; }	// 0 - none yet

private:
	String    FAppKey;
	String    FUsername;
	String    FToken;
	TDateTime FLastKeepAlive;

	void Clear();

	TBetfairSession(const TBetfairSession &);
	TBetfairSession &operator=(const TBetfairSession &);
};
//---------------------------------------------------------------------------
#endif
