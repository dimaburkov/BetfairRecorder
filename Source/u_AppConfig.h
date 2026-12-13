//---------------------------------------------------------------------------
// Program settings: <exe folder>\BetfairRecorder.ini.
//---------------------------------------------------------------------------
#ifndef u_AppConfigH
#define u_AppConfigH
//---------------------------------------------------------------------------
#include <System.hpp>
//---------------------------------------------------------------------------
class TAppConfig
{
public:
	static const int MinKeepAliveMinutes = 5;
	static const int MaxKeepAliveMinutes = 600;

	TAppConfig();

	// Loads / saves the ini file. A missing file gives the defaults.
	void Load();
	void Save();

	static String FileName();

	// Username for display: in full with ShowCredentials, otherwise masked as
	// "abc***yz" (first 3 + last 2 characters; "a***" for names shorter than 6).
	String DisplayUsername(const String &AUsername) const;

	// [Betfair]
	String AppKey;            // stored encrypted (u_Secret)
	String Username;
	bool   RememberPassword;
	String Password;          // plain text in memory for this run; stored (encrypted, u_Secret) only when RememberPassword
	int    KeepAliveMinutes;
	bool   ShowCredentials;   // show App Key and username in Settings and the status bar
};
//---------------------------------------------------------------------------
// The single settings object of the program.
TAppConfig &AppConfig();
//---------------------------------------------------------------------------
#endif
