export module LostArkMultiTool.Views.RefineSimulatorCommon;

import std;
import LostArkMultiTool.Core.RefineSimulationService;
import LostArkMultiTool.Models.RefinePlan;

// 재련 시뮬레이터 매니저의 구현 파일들(Refine_Simulator_Manager*.cpp)이 함께 쓰는 상수 · 문구 · 글자 변환
// (Refine_Simulator_Manager.cpp 안 익명 네임스페이스에 있던 것을 옮김, 값 · 동작은 그대로)
// 재련 시뮬레이터 매니저 구현 파일만 import함 → 다른 모듈은 쓰지 않음
export namespace LostArkMultiTool::Views::RefineSimulatorCommon
{
    // ===== 선택지 =====
    inline constexpr std::array<Core::RefineStartPreset, 3> START_PRESETS{ Core::RefineStartPreset::PRESET_1700, Core::RefineStartPreset::PRESET_1730, Core::RefineStartPreset::PRESET_1750 };   // 시작 프리셋 (선택지 순서)
    inline constexpr std::size_t TARGET_MODE_ITEM_LEVEL_INDEX{ 0 };   // 목표 기준 선택지: 아이템 레벨
    inline constexpr std::size_t TARGET_MODE_STAGE_INDEX{ 1 };        // 목표 기준 선택지: 부위별 단계
    inline constexpr std::array<std::wstring_view, Models::REFINE_SLOT_COUNT> SLOT_NAMES{ L"투구", L"어깨", L"상의", L"하의", L"장갑", L"무기" };   // 부위 이름 (RefineSlot 순서)

    // ===== 숫자 표시 =====
    inline constexpr int GOLD_DECIMALS{ 0 };   // 골드 · 수량 소수 자리

    // ===== 알림 제목 =====
    inline constexpr std::wstring_view NOTICE_TITLE{ L"알림" };                 // 일반 안내
    inline constexpr std::wstring_view ERROR_TITLE{ L"오류" };                  // 오류
    inline constexpr std::wstring_view RATE_LIMIT_TITLE{ L"호출 한도" };        // API 호출 한도 초과
    inline constexpr std::wstring_view MAINTENANCE_TITLE{ L"API 서버 점검" };   // API 서버 점검

    // 이름 양 끝 공백 제거
    [[nodiscard]] std::wstring_view TrimSpaces(std::wstring_view text) noexcept;

    // 예외 메시지(UTF-8) → 화면 문구 (변환할 수 없으면 기본 문구)
    [[nodiscard]] std::wstring ToWideMessage(const char* message);

    // 골드 글자 ("1,234 G")
    [[nodiscard]] std::wstring FormatGold(double value);

    // 부위별 비용: 만 골드 이상이면 "59.0만 G"
    [[nodiscard]] std::wstring FormatShortGold(double value);

    // 아이템 레벨 글자 (소수 둘째 자리)
    [[nodiscard]] std::wstring FormatLevel(double level);

    // 부위 → 이름 (범위 밖이면 std::out_of_range)
    [[nodiscard]] std::wstring_view GetSlotName(Models::RefineSlot slot);
}
