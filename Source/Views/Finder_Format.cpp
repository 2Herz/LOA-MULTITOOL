module LostArkMultiTool.Views.FinderFormat;

import std;                                    // std::format · std::wstring
import LostArkMultiTool.Core.NumberFormat;     // 천 단위 콤마 숫자
import LostArkMultiTool.Core.Renderer;         // Core::Color
import LostArkMultiTool.Core.TextEncoding;     // UTF-8 → UTF-16
import LostArkMultiTool.Views.Theme;           // 등락 색

namespace LostArkMultiTool::Views::FinderFormat
{
    namespace
    {
        constexpr int AMOUNT_DECIMALS{ 0 };                                // 골드는 정수로
        constexpr int RATE_DECIMALS{ 1 };                                  // 변동률은 소수 첫째 자리까지
        constexpr std::wstring_view EMPTY_TEXT{ L"-" };                    // 값 없음
        constexpr std::wstring_view UP_MARK{ L"▲" };                       // 오름 표시
        constexpr std::wstring_view DOWN_MARK{ L"▼" };                     // 내림 표시
        constexpr std::wstring_view PLUS_SIGN{ L"+" };                     // 양수 변동률 앞 기호
        constexpr std::wstring_view PERCENT_SUFFIX{ L"%" };                // 변동률 뒤 기호
        constexpr std::wstring_view UNKNOWN_ERROR_TEXT{ L"(알 수 없는 오류)" };   // 메시지를 바꿀 수 없을 때
    }

    // 예외 메시지(UTF-8) → 화면 문구 (변환할 수 없으면 기본 문구)
    std::wstring ToWideMessage(const char* message)
    {
        try
        {
            return Core::TextEncoding::UTF8ToWide(message);   // 정상 변환
        }
        catch (const std::exception&)
        {
            return std::wstring{ UNKNOWN_ERROR_TEXT };         // 깨진 글자 등 → 기본 문구
        }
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
}
