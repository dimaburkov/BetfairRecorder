//---------------------------------------------------------------------------
#include <vcl.h>
#pragma hdrstop

#include <memory>
#include "u_CatalogRepository.h"
//---------------------------------------------------------------------------
#pragma package(smart_init)
//---------------------------------------------------------------------------
namespace
{
	// Text parameter; empty text is stored as NULL.
	void SetText(TFDParam *AParam, const String &AValue)
	{
		AParam->DataType = ftWideString;
		if (AValue.IsEmpty())
			AParam->Clear();
		else
			AParam->AsWideString = AValue;
	}

	// Integer ID parameter; 0 is stored as NULL.
	void SetId(TFDParam *AParam, __int64 AValue)
	{
		AParam->DataType = ftLargeint;
		if (AValue == 0)
			AParam->Clear();
		else
			AParam->AsLargeInt = AValue;
	}

	std::unique_ptr<TFDQuery> NewQuery(TFDConnection *AConnection, const String &ASql)
	{
		std::unique_ptr<TFDQuery> query(new TFDQuery(nullptr));
		query->Connection = AConnection;
		query->SQL->Text = ASql;
		return query;
	}

	const wchar_t *cUpsertCompetition =
		L"INSERT INTO competitions (competition_id, name, region) "
		L"VALUES (:id, :name, :region) "
		L"ON CONFLICT (competition_id) DO UPDATE SET "
		L"  name = excluded.name, "
		L"  region = COALESCE(excluded.region, competitions.region)";

	const wchar_t *cUpsertEvent =
		L"INSERT INTO events (event_id, competition_id, name, country_code, timezone, open_date) "
		L"VALUES (:id, :competition_id, :name, :country_code, :timezone, :open_date) "
		L"ON CONFLICT (event_id) DO UPDATE SET "
		L"  competition_id = COALESCE(excluded.competition_id, events.competition_id), "
		L"  name = excluded.name, "
		L"  country_code = excluded.country_code, "
		L"  timezone = excluded.timezone, "
		L"  open_date = excluded.open_date";

	const wchar_t *cUpsertMarket =
		L"INSERT INTO markets (market_id, event_id, market_name, market_type, betting_type, "
		L"  market_start_time, turn_in_play, market_base_rate) "
		L"VALUES (:id, :event_id, :name, :type, :betting_type, :start_time, :turn_in_play, :base_rate) "
		L"ON CONFLICT (market_id) DO UPDATE SET "
		L"  event_id = excluded.event_id, "
		L"  market_name = excluded.market_name, "
		L"  market_type = excluded.market_type, "
		L"  betting_type = excluded.betting_type, "
		L"  market_start_time = excluded.market_start_time, "
		L"  turn_in_play = excluded.turn_in_play, "
		L"  market_base_rate = excluded.market_base_rate";

	const wchar_t *cUpsertRunner =
		L"INSERT INTO runners (market_id, selection_id, handicap, runner_name, sort_priority) "
		L"VALUES (:market_id, :selection_id, :handicap, :name, :sort_priority) "
		L"ON CONFLICT (market_id, selection_id, handicap) DO UPDATE SET "
		L"  runner_name = excluded.runner_name, "
		L"  sort_priority = excluded.sort_priority";
}
//---------------------------------------------------------------------------
TCatalogRepository::TCatalogRepository(TFDConnection *AConnection)
	: FConnection(AConnection)
{
}
//---------------------------------------------------------------------------
void TCatalogRepository::SaveCompetitions(const std::vector<TBfCompetition> &ACompetitions)
{
	std::unique_ptr<TFDQuery> q = NewQuery(FConnection, cUpsertCompetition);
	FConnection->StartTransaction();
	try
	{
		for (const TBfCompetition &c : ACompetitions)
		{
			SetId(q->ParamByName(L"id"), c.Id);
			SetText(q->ParamByName(L"name"), c.Name);
			SetText(q->ParamByName(L"region"), c.Region);
			q->ExecSQL();
		}
		FConnection->Commit();
	}
	catch (...)
	{
		FConnection->Rollback();
		throw;
	}
}
//---------------------------------------------------------------------------
void TCatalogRepository::SaveMarkets(const std::vector<TBfMarket> &AMarkets)
{
	std::unique_ptr<TFDQuery> qCompetition = NewQuery(FConnection, cUpsertCompetition);
	std::unique_ptr<TFDQuery> qEvent  = NewQuery(FConnection, cUpsertEvent);
	std::unique_ptr<TFDQuery> qMarket = NewQuery(FConnection, cUpsertMarket);
	std::unique_ptr<TFDQuery> qRunner = NewQuery(FConnection, cUpsertRunner);

	FConnection->StartTransaction();
	try
	{

		for (const TBfMarket &m : AMarkets)
		{
			if (m.CompetitionId != 0)
			{
				SetId(qCompetition->ParamByName(L"id"), m.CompetitionId);
				SetText(qCompetition->ParamByName(L"name"), m.CompetitionName);
				SetText(qCompetition->ParamByName(L"region"), String());	// keeps the stored region
				qCompetition->ExecSQL();
			}

			SetId(qEvent->ParamByName(L"id"), m.EventId);
			SetId(qEvent->ParamByName(L"competition_id"), m.CompetitionId);
			SetText(qEvent->ParamByName(L"name"), m.EventName);
			SetText(qEvent->ParamByName(L"country_code"), m.CountryCode);
			SetText(qEvent->ParamByName(L"timezone"), m.Timezone);
			SetText(qEvent->ParamByName(L"open_date"), m.OpenDate);
			qEvent->ExecSQL();

			SetText(qMarket->ParamByName(L"id"), m.MarketId);
			SetId(qMarket->ParamByName(L"event_id"), m.EventId);
			SetText(qMarket->ParamByName(L"name"), m.MarketName);
			SetText(qMarket->ParamByName(L"type"), m.MarketType);
			SetText(qMarket->ParamByName(L"betting_type"), m.BettingType);
			SetText(qMarket->ParamByName(L"start_time"), m.StartTime);
			qMarket->ParamByName(L"turn_in_play")->AsInteger = m.TurnInPlay ? 1 : 0;
			TFDParam *rate = qMarket->ParamByName(L"base_rate");
			rate->DataType = ftFloat;
			if (m.HasBaseRate)
				rate->AsFloat = m.BaseRate;
			else
				rate->Clear();
			qMarket->ExecSQL();

			for (const TBfRunner &r : m.Runners)
			{
				SetText(qRunner->ParamByName(L"market_id"), m.MarketId);
				qRunner->ParamByName(L"selection_id")->AsLargeInt = r.SelectionId;
				qRunner->ParamByName(L"handicap")->AsFloat = r.Handicap;
				SetText(qRunner->ParamByName(L"name"), r.Name);
				qRunner->ParamByName(L"sort_priority")->AsInteger = r.SortPriority;
				qRunner->ExecSQL();
			}
		}
		FConnection->Commit();
	}
	catch (...)
	{
		FConnection->Rollback();
		throw;
	}
}
//---------------------------------------------------------------------------
std::vector<TCatalogRow> TCatalogRepository::LoadMarkets(const String &AMarketTypes,
	const String &AFromUtc, const String &AToUtc)
{
	// ',MATCH_ODDS,OVER_UNDER_25,' LIKE '%,' || market_type || ',%' filters by the type list.
	std::unique_ptr<TFDQuery> q = NewQuery(FConnection,
		L"SELECT m.market_id, m.market_start_time, c.name AS competition, e.event_id, "
		L"  e.name AS event_name, m.market_name, m.is_recorded, "
		L"  (SELECT COUNT(*) FROM runners r WHERE r.market_id = m.market_id) AS runner_count "
		L"FROM markets m "
		L"JOIN events e ON e.event_id = m.event_id "
		L"LEFT JOIN competitions c ON c.competition_id = e.competition_id "
		L"WHERE m.market_start_time >= :from AND m.market_start_time <= :to "
		L"  AND :types LIKE '%,' || m.market_type || ',%' "
		L"ORDER BY m.market_start_time, e.name, m.market_name");
	q->ParamByName(L"from")->AsWideString = AFromUtc;
	q->ParamByName(L"to")->AsWideString = AToUtc;
	q->ParamByName(L"types")->AsWideString = L"," + StringReplace(AMarketTypes, L" ", L"",
		TReplaceFlags() << rfReplaceAll) + L",";
	q->Open();

	std::vector<TCatalogRow> rows;
	for (; !q->Eof; q->Next())
	{
		TCatalogRow row;
		row.MarketId    = q->FieldByName(L"market_id")->AsWideString;
		row.StartTime   = q->FieldByName(L"market_start_time")->AsWideString;
		row.Competition = q->FieldByName(L"competition")->AsWideString;
		row.EventId     = q->FieldByName(L"event_id")->AsLargeInt;
		row.EventName   = q->FieldByName(L"event_name")->AsWideString;
		row.MarketName  = q->FieldByName(L"market_name")->AsWideString;
		row.RunnerCount = q->FieldByName(L"runner_count")->AsInteger;
		row.IsRecorded  = q->FieldByName(L"is_recorded")->AsInteger != 0;
		rows.push_back(row);
	}
	return rows;
}
//---------------------------------------------------------------------------
