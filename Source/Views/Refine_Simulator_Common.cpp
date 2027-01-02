module LostArkMultiTool.Views.RefineSimulatorCommon;

// 재련 시뮬레이터 매니저 구현 파일들이 함께 쓰는 글자 변환 정의 (Refine_Simulator_Manager.cpp에서 옮김, 동작은 그대로)

import std;
import LostArkMultiTool.Core.NumberFormat;
import LostArkMultiTool.Core.TextTools;   // 공백 정리 · 화면 문구 · 날짜 글자 (탭 공용)
import LostArkMultiTool.Models.RefinePlan;
import LostArkMultiTool.Views.ViewCommon;   // 골드 글자 (탭 공용)

namespace LostArkMultiTool::Views::RefineSimulatorCommon
{
    namespace
    {
        // ===== 숫자 표시 =====
        constexpr int MAN_DECIMALS{ 1 };                 // "59.0만"의 소수 자리
        constexpr std::array<Core::NumberFormat::CompactUnit, 1> GOLD_UNITS{ { { 10'000.0, L"만", MAN_DECIMALS } } };   // 만 단위만 씀 (1억도 "10,000.0만")
        constexpr int LEVEL_DECIMALS{ 2 };

        // ===== 문구 =====
        constexpr std::wstring_view GOLD_FORMAT{ L"{} G" };
        constexpr std::wstring_view TRIM_CHARACTERS{ L" \t\r\n" };   // 이름 양 끝에서 지울 글자
    }

    // 이름 양 끝 공백 제거
    [[nodiscard]] std::wstring_view TrimSpaces(std::wstring_view text) noexcept
    {
        return Core::TextTools::TrimSpaces(text, TRIM_CHARACTERS);   // 공용 함수 (지울 글자만 이 탭 것)
    }

    // 예외 메시지(UTF-8) → 화면 문구 (변환할 수 없으면 기본 문구)
    [[nodiscard]] std::wstring ToWideMessage(const char* message)
    {
        return Core::TextTools::ToWideMessage(message);   // 공용 변환
    }

    [[nodiscard]] std::wstring FormatGold(double value)
    {
        return ViewCommon::FormatGold(value);   // 공용 글자 ("1,234 G")
    }

    // 부위별 비용: 만 골드 이상이면 "59.0만 G"
    [[nodiscard]] std::wstring FormatShortGold(double value)
    {
        return std::format(GOLD_FORMAT, Core::NumberFormat::FormatCompact(value, Core::NumberFormat::CompactRule{ .m_units = GOLD_UNITS }, GOLD_DECIMALS));   // "59.0만 G" · "1,234 G"
    }

    [[nodiscard]] std::wstring FormatLevel(double level)
    {
        return Core::NumberFormat::FormatNumber(level, LEVEL_DECIMALS);
    }

    [[nodiscard]] std::wstring_view GetSlotName(Models::RefineSlot slot)
    {
        return SLOT_NAMES.at(static_cast<std::size_t>(slot));
    }
}
