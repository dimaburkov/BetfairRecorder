//---------------------------------------------------------------------------
// Catalogue tables (competitions, events, markets, runners): save from Betfair
// data and load for the market list.
//---------------------------------------------------------------------------
#ifndef u_CatalogRepositoryH
#define u_CatalogRepositoryH
//---------------------------------------------------------------------------
#include <System.hpp>
#include <FireDAC.Comp.Client.hpp>
#include <vector>
#include "u_BetfairTypes.h"
//---------------------------------------------------------------------------
// One row of the market list.
struct TCatalogRow
{
	String  MarketId;
	String  StartTime;		// UTC ISO text
	String  Competition;	// empty if none
	__int64 EventId;
	String  EventName;
	String  MarketName;
	int     RunnerCount;
	bool    IsRecorded;
};
//---------------------------------------------------------------------------
class TCatalogRepository
{
public:
	explicit TCatalogRepository(TFDConnection *AConnection);	// does not own the connection

	// Upserts competitions (name, region; a missing region keeps the stored one).
	void SaveCompetitions(const std::vector<TBfCompetition> &ACompetitions);

	// Upserts markets with their events, competitions and runners in one
	// transaction. Our own fields (is_recorded, final_status, settled_at,
	// created_at, runners.result) are kept.
	void SaveMarkets(const std::vector<TBfMarket> &AMarkets);

	// Markets of the given types (comma-separated) starting between AFromUtc
	// and AToUtc (ISO text), ordered by start time and match.
	std::vector<TCatalogRow> LoadMarkets(const String &AMarketTypes,
		const String &AFromUtc, const String &AToUtc);

private:
	TFDConnection *FConnection;
};
//---------------------------------------------------------------------------
#endif
