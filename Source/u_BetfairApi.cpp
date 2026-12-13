//---------------------------------------------------------------------------
#include <vcl.h>
#pragma hdrstop

#include <memory>
#include <System.Net.HttpClient.hpp>
#include <System.Net.URLClient.hpp>
#include <System.JSON.hpp>
#include "u_BetfairApi.h"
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
