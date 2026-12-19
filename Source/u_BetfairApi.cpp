//---------------------------------------------------------------------------
#include <vcl.h>
#pragma hdrstop

#include <memory>
#include <System.Net.HttpClient.hpp>
#include <System.Net.URLClient.hpp>
#include <System.JSON.hpp>
#include "u_BetfairApi.h"
#include "u_BetfairSession.h"
#include <set>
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

	__int64 JsonInt64(TJSONValue *AJson, const String &APath)
	{
		return StrToInt64Def(JsonString(AJson, APath), 0);
	}

	double JsonFloat(TJSONValue *AJson, const String &APath, double ADefault = 0)
	{
		return StrToFloatDef(JsonString(AJson, APath), ADefault, TFormatSettings::Invariant());
	}

	// MarketFilter JSON: Soccer, market types from the settings, start time window,
	// optional competition IDs.
	TJSONObject *NewMarketFilter(const TCatalogFilter &AFilter, const String &AFromUtc,
		const String &AToUtc, const std::vector<__int64> &ACompetitionIds)
	{
		TJSONObject *filter = new TJSONObject;

		TJSONArray *eventTypes = new TJSONArray;
		eventTypes->Add(IntToStr(TBetfairApi::SoccerEventTypeId));
		filter->AddPair(L"eventTypeIds", eventTypes);

		TJSONArray *types = new TJSONArray;
		std::unique_ptr<TStringList> codes(new TStringList);
		codes->CommaText = AFilter.MarketTypes;
		for (int i = 0; i < codes->Count; ++i)
			if (!codes->Strings[i].Trim().IsEmpty())
				types->Add(codes->Strings[i].Trim());
		filter->AddPair(L"marketTypeCodes", types);

		TJSONObject *range = new TJSONObject;
		range->AddPair(L"from", AFromUtc);
		range->AddPair(L"to", AToUtc);
		filter->AddPair(L"marketStartTime", range);

		if (!ACompetitionIds.empty())
		{
			TJSONArray *ids = new TJSONArray;
			for (__int64 id : ACompetitionIds)
				ids->Add(IntToStr(id));
			filter->AddPair(L"competitionIds", ids);
		}
		return filter;
	}

	// One MarketCatalogue JSON object -> TBfMarket.
	TBfMarket ParseMarket(TJSONObject *AItem)
	{
		TBfMarket m;
		m.MarketId    = JsonString(AItem, L"marketId");
		m.MarketName  = JsonString(AItem, L"marketName");
		m.StartTime   = JsonString(AItem, L"marketStartTime");
		m.MarketType  = JsonString(AItem, L"description.marketType");
		m.BettingType = JsonString(AItem, L"description.bettingType");
		m.TurnInPlay  = SameText(JsonString(AItem, L"description.turnInPlayEnabled"), L"true");
		const String rate = JsonString(AItem, L"description.marketBaseRate");
		m.HasBaseRate = !rate.IsEmpty();
		m.BaseRate    = JsonFloat(AItem, L"description.marketBaseRate");

		m.EventId     = JsonInt64(AItem, L"event.id");
		m.EventName   = JsonString(AItem, L"event.name");
		m.CountryCode = JsonString(AItem, L"event.countryCode");
		m.Timezone    = JsonString(AItem, L"event.timezone");
		m.OpenDate    = JsonString(AItem, L"event.openDate");

		m.CompetitionId   = JsonInt64(AItem, L"competition.id");
		m.CompetitionName = JsonString(AItem, L"competition.name");

		TJSONArray *runners = dynamic_cast<TJSONArray*>(AItem->FindValue(L"runners"));
		for (int i = 0; runners && i < runners->Count; ++i)
		{
			TJSONValue *r = runners->Items[i];
			TBfRunner runner;
			runner.SelectionId  = JsonInt64(r, L"selectionId");
			runner.Handicap     = JsonFloat(r, L"handicap");
			runner.Name         = JsonString(r, L"runnerName");
			runner.SortPriority = StrToIntDef(JsonString(r, L"sortPriority"), 0);
			m.Runners.push_back(runner);
		}
		return m;
	}

	const wchar_t *cBettingUrl = L"https://api.betfair.com/exchange/betting/rest/v1.0/";

	const int cConnectTimeoutMs  = 15000;
	const int cResponseTimeoutMs = 30000;

	// Error code from a Betting API error answer:
	// {"faultcode":..., "faultstring":..., "detail":{"APINGException":{"errorCode":...}}}
	String ApiErrorCode(const String &ABody)
	{
		std::unique_ptr<TJSONValue> json(TJSONObject::ParseJSONValue(ABody));
		TJSONObject *obj = dynamic_cast<TJSONObject*>(json.get());
		if (!obj)
			return String();
		String code = JsonString(obj, L"detail.APINGException.errorCode");
		if (code.IsEmpty())
			code = JsonString(obj, L"faultstring");
		return code;
	}
}
//---------------------------------------------------------------------------
TBetfairApi::TBetfairApi(TBetfairSession &ASession)
	: FSession(ASession)
{
}
//---------------------------------------------------------------------------
String TBetfairApi::Call(const String &AOperation, const String &AParamsJson)
{
	if (!FSession.IsLoggedIn())
		throw EBetfairError(L"NO_SESSION", BetfairErrorText(L"NO_SESSION"));

	TNetHeaders headers;
	headers.Length = 2;
	headers[0] = TNameValuePair(L"X-Application", FSession.AppKey());
	headers[1] = TNameValuePair(L"X-Authentication", FSession.Token());

	std::unique_ptr<THTTPClient> http(THTTPClient::Create());
	http->ConnectionTimeout = cConnectTimeoutMs;
	http->ResponseTimeout   = cResponseTimeoutMs;
	http->Accept            = L"application/json";
	http->ContentType       = L"application/json";

	_di_IHTTPResponse response;
	try
	{
		std::unique_ptr<TStringStream> body(new TStringStream(AParamsJson, TEncoding::UTF8, false));
		response = http->Post(String(cBettingUrl) + AOperation + L"/", body.get(), nullptr, headers);
	}
	catch (Exception &e)
	{
		throw EBetfairError(L"NETWORK", L"Cannot reach Betfair: " + e.Message);
	}

	const int status = response->StatusCode;
	const String answer = response->ContentAsString(TEncoding::UTF8);
	if (status >= 200 && status < 300)
		return answer;

	const String code = ApiErrorCode(answer);
	if (!code.IsEmpty())
		throw EBetfairError(code, BetfairErrorText(code));
	throw EBetfairError(L"HTTP_" + IntToStr(status), Format(L"Betfair %s failed: HTTP %d %s.",
		ARRAYOFCONST((AOperation, status, response->StatusText))));
}
//---------------------------------------------------------------------------
int TBetfairApi::SoccerMarketCount()
{
	const String answer = Call(L"listEventTypes",
		L"{\"filter\":{\"eventTypeIds\":[\"" + IntToStr(SoccerEventTypeId) + L"\"]}}");

	// [{"eventType":{"id":"1","name":"Soccer"},"marketCount":1234}]
	std::unique_ptr<TJSONValue> json(TJSONObject::ParseJSONValue(answer));
	TJSONArray *items = dynamic_cast<TJSONArray*>(json.get());
	if (!items)
		throw EBetfairError(L"BAD_RESPONSE", L"Unexpected listEventTypes answer from Betfair.");

	for (int i = 0; i < items->Count; ++i)
	{
		TJSONObject *item = dynamic_cast<TJSONObject*>(items->Items[i]);
		if (item && JsonString(item, L"eventType.id") == IntToStr(SoccerEventTypeId))
			return StrToIntDef(JsonString(item, L"marketCount"), 0);
	}
	return 0;	// no open football markets
}
//---------------------------------------------------------------------------
std::vector<TBfCompetition> TBetfairApi::ListCompetitions(const TCatalogFilter &AFilter)
{
	return ListCompetitionsBetween(AFilter, UtcIsoNow(-AFilter.HoursBack), UtcIsoNow(AFilter.HoursAhead));
}
//---------------------------------------------------------------------------
std::vector<TBfCompetition> TBetfairApi::ListCompetitionsBetween(const TCatalogFilter &AFilter,
	const String &AFromUtc, const String &AToUtc)
{
	std::unique_ptr<TJSONObject> params(new TJSONObject);
	params->AddPair(L"filter", NewMarketFilter(AFilter, AFromUtc, AToUtc, std::vector<__int64>()));
	const String answer = Call(L"listCompetitions", params->ToJSON());

	// [{"competition":{"id":"10932509","name":"English Premier League"},"marketCount":10,"competitionRegion":"GBR"}]
	std::unique_ptr<TJSONValue> json(TJSONObject::ParseJSONValue(answer));
	TJSONArray *items = dynamic_cast<TJSONArray*>(json.get());
	if (!items)
		throw EBetfairError(L"BAD_RESPONSE", L"Unexpected listCompetitions answer from Betfair.");

	std::vector<TBfCompetition> result;
	for (int i = 0; i < items->Count; ++i)
	{
		TJSONValue *item = items->Items[i];
		TBfCompetition c;
		c.Id          = JsonInt64(item, L"competition.id");
		c.Name        = JsonString(item, L"competition.name");
		c.Region      = JsonString(item, L"competitionRegion");
		c.MarketCount = StrToIntDef(JsonString(item, L"marketCount"), 0);
		if (c.Id != 0)
			result.push_back(c);
	}
	return result;
}
//---------------------------------------------------------------------------
std::vector<TBfMarket> TBetfairApi::CataloguePage(const TCatalogFilter &AFilter,
	const String &AFromUtc, const String &AToUtc, const std::vector<__int64> &ACompetitionIds)
{
	std::unique_ptr<TJSONObject> params(new TJSONObject);
	params->AddPair(L"filter", NewMarketFilter(AFilter, AFromUtc, AToUtc, ACompetitionIds));
	// String(...): a bare L"..." literal would pick TJSONArray::Add(bool) and send "true".
	TJSONArray *projection = new TJSONArray;
	projection->Add(String(L"COMPETITION"));
	projection->Add(String(L"EVENT"));
	projection->Add(String(L"MARKET_DESCRIPTION"));
	projection->Add(String(L"MARKET_START_TIME"));
	projection->Add(String(L"RUNNER_DESCRIPTION"));
	params->AddPair(L"marketProjection", projection);
	params->AddPair(L"sort", L"FIRST_TO_START");
	params->AddPair(L"maxResults", new TJSONNumber(CataloguePageSize));

	const String answer = Call(L"listMarketCatalogue", params->ToJSON());
	std::unique_ptr<TJSONValue> json(TJSONObject::ParseJSONValue(answer));
	TJSONArray *items = dynamic_cast<TJSONArray*>(json.get());
	if (!items)
		throw EBetfairError(L"BAD_RESPONSE", L"Unexpected listMarketCatalogue answer from Betfair.");

	std::vector<TBfMarket> page;
	for (int i = 0; i < items->Count; ++i)
		if (TJSONObject *item = dynamic_cast<TJSONObject*>(items->Items[i]))
			page.push_back(ParseMarket(item));
	return page;
}
//---------------------------------------------------------------------------
// Paging: requests are sorted FIRST_TO_START, so the next page starts from the
// start time of the last market received (markets already received are skipped).
// If a whole page has one start time (e.g. more than 200 matches kick off at
// 15:00), that start time is loaded in batches of competitions whose market
// counts fit into one page, and paging continues one second later.
std::vector<TBfMarket> TBetfairApi::ListMarketCatalogue(const TCatalogFilter &AFilter)
{
	const int cMaxRequests = 100;	// safety stop
	const String to = UtcIsoNow(AFilter.HoursAhead);
	String from = UtcIsoNow(-AFilter.HoursBack);

	std::vector<TBfMarket> result;
	std::set<String> seen;
	auto addNew = [&](const std::vector<TBfMarket> &APage)
	{
		for (const TBfMarket &m : APage)
			if (seen.insert(m.MarketId).second)
				result.push_back(m);
	};

	for (int request = 0; request < cMaxRequests; ++request)
	{
		const std::vector<TBfMarket> page = CataloguePage(AFilter, from, to, std::vector<__int64>());
		addNew(page);
		if ((int)page.size() < CataloguePageSize)
			break;

		const String last = page.back().StartTime;
		if (last != page.front().StartTime)
		{
			from = last;
			continue;
		}

		// The whole page has one start time: load it by competition batches.
		std::vector<TBfCompetition> competitions = ListCompetitionsBetween(AFilter, last, last);
		std::vector<__int64> batch;
		int batchMarkets = 0;
		for (size_t i = 0; i <= competitions.size(); ++i)
		{
			const bool flush = i == competitions.size()
				|| (batchMarkets + competitions[i].MarketCount > CataloguePageSize && !batch.empty());
			if (flush && !batch.empty())
			{
				addNew(CataloguePage(AFilter, last, last, batch));
				batch.clear();
				batchMarkets = 0;
			}
			if (i < competitions.size())
			{
				batch.push_back(competitions[i].Id);
				batchMarkets += competitions[i].MarketCount;
			}
		}
		from = IsoAddSeconds(last, 1);
	}
	return result;
}
//---------------------------------------------------------------------------
