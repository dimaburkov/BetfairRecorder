//---------------------------------------------------------------------------
// Program settings: <exe folder>\BetfairRecorder.ini.
//---------------------------------------------------------------------------
#ifndef u_AppConfigH
#define u_AppConfigH
//---------------------------------------------------------------------------
#include <System.hpp>
#include "u_BetfairTypes.h"
//---------------------------------------------------------------------------
class TAppConfig
{
public:
	static const int MinKeepAliveMinutes = 5;
	static const int MaxKeepAliveMinutes = 600;
	static const int MinHoursAhead = 1;
	static const int MaxHoursAhead = 168;
	static const int MinHoursBack  = 0;
	static const int MaxHoursBack  = 6;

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

	// [Catalogue]
	String MarketTypes;       // comma-separated market type codes, upper case
	int    HoursAhead;
	int    HoursBack;

	// Catalogue request settings as one structure.
	TCatalogFilter CatalogFilter() const;

	// Market type list normalized: upper case, no spaces, no empty items.
	static String NormalizeMarketTypes(const String &AText);
};
//---------------------------------------------------------------------------
// The single settings object of the program.
TAppConfig &AppConfig();
//---------------------------------------------------------------------------
#endif
