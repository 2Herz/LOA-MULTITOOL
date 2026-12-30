module LostArkMultiTool.Views.FinderFormat;

import std;                                    // std::format · std::wstring
import LostArkMultiTool.Core.NumberFormat;     // 천 단위 콤마 숫자
import LostArkMultiTool.Core.Renderer;         // Core::Color
import LostArkMultiTool.Core.TextTools;        // 예외 메시지 → 화면 문구
import LostArkMultiTool.Views.Theme;           // 등락 색

namespace LostArkMultiTool::Views::FinderFormat
{
    namespace
    {
        constexpr int AMOUNT_DECIMALS{ 0 };                                // 골드는 정수로
        constexpr std::size_t TREND_DAY_COUNT{ 14 };                       // 추이 선에 쓰는 최근 기록 일수
        constexpr int RATE_DECIMALS{ 1 };                                  // 변동률은 소수 첫째 자리까지
        constexpr std::wstring_view EMPTY_TEXT{ L"-" };                    // 값 없음
        constexpr std::wstring_view UP_MARK{ L"▲" };                       // 오름 표시
        constexpr std::wstring_view DOWN_MARK{ L"▼" };                     // 내림 표시
        constexpr std::wstring_view PLUS_SIGN{ L"+" };                     // 양수 변동률 앞 기호
        constexpr std::wstring_view PERCENT_SUFFIX{ L"%" };                // 변동률 뒤 기호
    }

    // 예외 메시지(UTF-8) → 화면 문구 (변환할 수 없으면 기본 문구)
    std::wstring ToWideMessage(const char* message)
    {
        return Core::TextTools::ToWideMessage(message);   // 공용 변환
    }

    // 골드 금액 (소수점 없이 천 단위 콤마)
    std::wstring FormatAmount(double value)
    {
        return Core::NumberFormat::FormatNumber(value, AMOUNT_DECIMALS);   // "12,345"
    }

    // 0 이하(거래 · 매물 없음)는 "-"
    std::wstring FormatPrice(double value)
    {
        return value > 0.0 ? FormatAmount(value) : std::wstring{ EMPTY_TEXT };   // 값이 있을 때만 금액
    }

    // 변동률 글자 ("+3.2%" / "-1.5%")
    std::wstring FormatRate(double rate)
    {
        const std::wstring sign{ rate > 0.0 ? PLUS_SIGN : std::wstring_view{} };                        // 양수만 "+" (음수는 숫자에 "-"가 붙음)
        return sign + Core::NumberFormat::FormatNumber(rate, RATE_DECIMALS) + std::wstring{ PERCENT_SUFFIX };   // 부호 + 숫자 + "%"
    }

    // 직전 갱신 대비 등락 (0이면 표시하지 않음)
    std::wstring FormatDiffSuffix(std::int64_t diff)
    {
        if (diff > 0) return std::format(L" ({}{})", UP_MARK, FormatAmount(static_cast<double>(diff)));     // 오름 " (▲123)"
        if (diff < 0) return std::format(L" ({}{})", DOWN_MARK, FormatAmount(static_cast<double>(-diff)));  // 내림 " (▼45)"
        return std::wstring{};                                                                              // 변화 없음
    }

    // 오름 · 내림 글자색 (▲ 빨강 / ▼ 파랑 / 변화 없음 기본색)
    const Core::Color& GetTrendColor(double value) noexcept
    {
        if (value > 0.0) return Theme::UP_TEXT_COLOR;     // 오름
        if (value < 0.0) return Theme::DOWN_TEXT_COLOR;   // 내림
        return Theme::TEXT_COLOR;                         // 변화 없음
    }

    // 통계 카드 작은 글자색 (오르면 청록 · 내리면 분홍 · 그 외 회색, 추이 선과 같은 색)
    const Core::Color& GetStatTrendColor(double value) noexcept
    {
        if (value > 0.0) return Theme::SPARKLINE_UP_COLOR;     // 오름
        if (value < 0.0) return Theme::SPARKLINE_DOWN_COLOR;   // 내림
        return Theme::MUTED_TEXT_COLOR;                        // 변화 없음
    }

    // 일별 최저가 기록 → 추이 선 값 (날짜순 마지막 TREND_DAY_COUNT일)
    std::vector<double> MakeTrend(const std::map<std::string, std::int64_t>& days)
    {
        std::vector<double> trend;                                         // 결과
        const std::size_t skip{ days.size() > TREND_DAY_COUNT ? days.size() - TREND_DAY_COUNT : 0 };   // 오래된 날은 건너뜀
        std::size_t index{};                                               // 지금까지 본 날 수
        for (const auto& [dateKey, price] : days)                          // 날짜순으로
        {
            if (index++ < skip) continue;                                  // 오래된 날
            trend.push_back(static_cast<double>(price));                   // 그날 최저가
        }
        return trend;                                                      // 추이 선 값
    }

    // 변동률이 없는 행은 정렬 방향과 상관없이 맨 아래로
    bool CompareChange(const std::optional<double>& left, const std::optional<double>& right, bool isDescending) noexcept
    {
        if (left.has_value() != right.has_value()) return left.has_value();   // 값이 있는 쪽이 앞
        if (!left.has_value()) return false;                                  // 둘 다 없으면 같은 자리
        return isDescending ? *left > *right : *left < *right;                // 큰 순 · 작은 순
    }
}
