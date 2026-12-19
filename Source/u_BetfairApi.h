//---------------------------------------------------------------------------
// Betfair Betting API (REST + JSON) for the international exchange.
// Docs: "Betting API" in https://betfair-developer-docs.atlassian.net/ .
//---------------------------------------------------------------------------
#ifndef u_BetfairApiH
#define u_BetfairApiH
//---------------------------------------------------------------------------
#include <System.hpp>
#include <vector>
#include "u_BetfairTypes.h"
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

	// listCompetitions for Soccer with the catalogue filter (competition regions).
	std::vector<TBfCompetition> ListCompetitions(const TCatalogFilter &AFilter);

	// listMarketCatalogue for Soccer with the catalogue filter; loads all pages
	// (200 markets per request because of the 200-point weight limit).
	std::vector<TBfMarket> ListMarketCatalogue(const TCatalogFilter &AFilter);

	// Markets per listMarketCatalogue request: MARKET_DESCRIPTION costs 1 point
	// per market, the limit is 200 points.
	static const int CataloguePageSize = 200;

private:
	TBetfairSession &FSession;

	std::vector<TBfCompetition> ListCompetitionsBetween(const TCatalogFilter &AFilter,
		const String &AFromUtc, const String &AToUtc);
	// One listMarketCatalogue request (at most CataloguePageSize markets);
	// ACompetitionIds empty - no competition filter.
	std::vector<TBfMarket> CataloguePage(const TCatalogFilter &AFilter, const String &AFromUtc,
		const String &AToUtc, const std::vector<__int64> &ACompetitionIds);
};
//---------------------------------------------------------------------------
#endif
