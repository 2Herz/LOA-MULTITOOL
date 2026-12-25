export module LostArkMultiTool.Core.NumberFormat;

import std;

// 화면에 보여 줄 숫자 형식 (원본 C# "N0" · "N2" 형식과 같은 모양)
export namespace LostArkMultiTool::Core::NumberFormat
{
    // 천 단위 콤마 + 소수 자릿수 고정 (예: 1234567.891 → decimals 0: "1,234,568", decimals 2: "1,234,567.89")
    [[nodiscard]] std::wstring FormatNumber(double value, int decimals);

    // 큰 수를 짧게 쓸 때의 단위 하나 (예: 10,000 → "만")
    struct CompactUnit
    {
        double m_value{};             // 단위 크기
        std::wstring_view m_suffix;   // 단위 글자
        int m_decimals{};             // 이 단위로 쓸 때 소수 자릿수
    };

    // 큰 수를 짧게 쓰는 규칙 (화면마다 자릿수 · 경계가 달라 규칙만 인자로 넘기고 계산은 FormatCompact 하나로 모음)
    struct CompactRule
    {
        std::span<const CompactUnit> m_units;   // 쓸 단위 (큰 단위부터, 부르는 동안만 참조)
        double m_unitThreshold{ 1.0 };          // 단위로 나눈 값이 이 이상이면 그 단위를 씀 (0.99995 = 반올림하면 윗단위가 되는 값도 윗단위로)
        double m_wholeLimit{ std::numeric_limits<double>::infinity() };   // 단위로 나눈 값이 이 이상이면 소수 없이 (기본 = 늘 단위의 소수 자릿수)
        bool m_isSignSeparate{};                // true = 음수도 크기로 단위를 고르고 앞에 "-"를 붙임, false = 음수는 줄이지 않음
    };

    // 큰 수를 단위로 줄여 씀 (예: 895'378 → "89.5만"), 가장 작은 단위에도 못 미치면 baseDecimals 자리 콤마 숫자
    [[nodiscard]] std::wstring FormatCompact(double value, const CompactRule& rule, int baseDecimals);

    // 콤마 · 공백을 빼고 숫자로 바꿈 (읽을 수 없으면 0, 원본 GetSafeDouble과 같음)
    [[nodiscard]] double ParseNumber(std::wstring_view text) noexcept;
}