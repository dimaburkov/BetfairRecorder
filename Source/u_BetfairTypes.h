//---------------------------------------------------------------------------
// Plain data structures for Betfair catalogue data, and time helpers.
// Betfair times are UTC ISO 8601 text: "2026-12-19T15:00:00.000Z".
//---------------------------------------------------------------------------
#ifndef u_BetfairTypesH
#define u_BetfairTypesH
//---------------------------------------------------------------------------
#include <System.hpp>
#include <System.SysUtils.hpp>
#include <System.DateUtils.hpp>
#include <vector>
//---------------------------------------------------------------------------
struct TBfCompetition
{
	__int64 Id;
	String  Name;
	String  Region;	// empty if Betfair gives none
	int     MarketCount;	// markets matching the filter (listCompetitions)
};
//---------------------------------------------------------------------------
struct TBfRunner
{
	__int64 SelectionId;
	double  Handicap;
	String  Name;
	int     SortPriority;
};
//---------------------------------------------------------------------------
// A market from listMarketCatalogue with its event, competition and runners.
struct TBfMarket
{
	String  MarketId;
	String  MarketName;
	String  MarketType;
	String  BettingType;
	String  StartTime;		// UTC ISO text
	bool    TurnInPlay;
	bool    HasBaseRate;
	double  BaseRate;

	__int64 EventId;
	String  EventName;
	String  CountryCode;
	String  Timezone;
	String  OpenDate;		// UTC ISO text

	__int64 CompetitionId;	// 0 - no competition
	String  CompetitionName;

	std::vector<TBfRunner> Runners;

	TBfMarket() : TurnInPlay(false), HasBaseRate(false), BaseRate(0),
		EventId(0), CompetitionId(0) {}
};
//---------------------------------------------------------------------------
// Catalogue request settings (see [Catalogue] in the ini).
struct TCatalogFilter
{
	String MarketTypes;	// comma-separated market type codes
	int    HoursAhead;
	int    HoursBack;
};
//---------------------------------------------------------------------------
// Current UTC time plus AHours, as Betfair-style ISO text.
inline String UtcIsoNow(double AHours = 0)
{
	const TDateTime utc = IncMinute(TTimeZone::Local->ToUniversalTime(Now()),
		(__int64)(AHours * 60));
	return FormatDateTime(L"yyyy-mm-dd'T'hh:nn:ss'.000Z'", utc);
}

// Betfair ISO text plus ASeconds, as Betfair-style ISO text (UTC).
inline String IsoAddSeconds(const String &AIso, int ASeconds)
{
	return FormatDateTime(L"yyyy-mm-dd'T'hh:nn:ss'.000Z'",
		IncSecond(ISO8601ToDate(AIso, true), ASeconds));
}

// Betfair ISO text -> local TDateTime (0 if empty or invalid).
inline TDateTime IsoToLocal(const String &AIso)
{
	if (AIso.IsEmpty())
		return 0;
	try
	{
		return ISO8601ToDate(AIso, false);
	}
	catch (...)
	{
		return 0;
	}
}
//---------------------------------------------------------------------------
#endif
