module LostArkMultiTool.Core.APPExceptions;

import std;

namespace LostArkMultiTool::Core
{
	namespace
	{
		constexpr std::string_view API_KEY_INVALID_MESSAGE{ "API 키가 유효하지 않아요!, 키를 확인해 주세요!" };
		constexpr std::string_view API_KEY_DETAIL_PREFIX{ "서버 설명: " };	//	401 응답에 담긴 거절 이유 앞 글자
		constexpr std::string_view API_KEY_NO_DETAIL_TEXT{ "없음 (HTTP 401)" };	//	서버가 이유를 보내지 않았을 때
		constexpr std::string_view API_RATE_LIMIT_MESSAGE{ "API 호출 한도를 초과했어요!, 잠시 후 다시 시도해 주세요!" };
		constexpr std::string_view API_MAINTENANCE_MESSAGE{ "로스트아크 API 서버 점검 중이에요!, 점검이 끝난 뒤 다시 시도해 주세요!" };
		constexpr std::string_view REQUEST_CANCELED_MESSAGE{ "요청이 중단됐어요!" };
		constexpr int SERVER_ERROR_MIN{ 500 };	//	5xx 시작
	}

	APIKeyInvalidException::APIKeyInvalidException()
		: std::runtime_error{ std::string{ API_KEY_INVALID_MESSAGE } }
	{
	}

	APIKeyInvalidException::APIKeyInvalidException(const std::string& serverDetail)
		: std::runtime_error{ std::format("{}\n{}{}", API_KEY_INVALID_MESSAGE, API_KEY_DETAIL_PREFIX,
			serverDetail.empty() ? std::string{ API_KEY_NO_DETAIL_TEXT } : serverDetail) }	//	"API 키가 유효하지 않아요!…\n서버 설명: …"
	{
	}

	APIRateLimitException::APIRateLimitException()
		: std::runtime_error{ std::string{ API_RATE_LIMIT_MESSAGE } }
	{
	}

	APIMaintenanceException::APIMaintenanceException()
		: std::runtime_error{ std::string{ API_MAINTENANCE_MESSAGE } }
	{
	}

	APIRequestException::APIRequestException(int statusCode, const std::string& message)
		: std::runtime_error{ message }
		, m_statusCode{ statusCode }
	{
	}

	int APIRequestException::GetStatusCode() const noexcept
	{
		return m_statusCode;
	}

	bool APIRequestException::IsServerError() const noexcept
	{
		return m_statusCode >= SERVER_ERROR_MIN;
	}

	RequestCanceledException::RequestCanceledException()
		: std::runtime_error{ std::string{ REQUEST_CANCELED_MESSAGE } }
	{
	}
}