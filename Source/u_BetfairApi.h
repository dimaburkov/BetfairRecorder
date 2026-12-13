//---------------------------------------------------------------------------
// Betfair Betting API (REST + JSON) for the international exchange.
// Docs: "Betting API" in https://betfair-developer-docs.atlassian.net/ .
//---------------------------------------------------------------------------
#ifndef u_BetfairApiH
#define u_BetfairApiH
//---------------------------------------------------------------------------
#include <System.hpp>
//---------------------------------------------------------------------------
class TBetfairSession;
//---------------------------------------------------------------------------
class TBetfairApi
{
public:
	static const int SoccerEventTypeId = 1;

	explicit TBetfairApi(TBetfairSession &ASession);	// does not own the session

	// Calls a Betting API operation (e.g. "listEventTypes") with JSON parameters
	// and returns the JSON answer text. Throws EBetfairError with the Betfair
	// error code (INVALID_APP_KEY, INVALID_SESSION_INFORMATION, ...).
	String Call(const String &AOperation, const String &AParamsJson);

	// listEventTypes for Soccer: number of open football markets.
	int SoccerMarketCount();

private:
	TBetfairSession &FSession;
};
//---------------------------------------------------------------------------
#endif
