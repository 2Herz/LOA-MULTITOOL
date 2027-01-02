export module LostArkMultiTool.Views.RefineSimulatorCommon;

import std;
import LostArkMultiTool.Models.RefineData;
import LostArkMultiTool.Models.RefinePlan;
import LostArkMultiTool.Views.ViewCommon;   // 알림 제목 (탭 공용)

// 재련 시뮬레이터 매니저의 구현 파일들(Refine_Simulator_Manager*.cpp)이 함께 쓰는 상수 · 문구 · 글자 변환
// 재련 시뮬레이터 매니저 구현 파일만 import함 → 다른 모듈은 쓰지 않음
export namespace LostArkMultiTool::Views::RefineSimulatorCommon
{
    // ===== 슬롯 이름 =====
    inline constexpr std::array<std::wstring_view, Models::REFINE_SLOT_COUNT> SLOT_NAMES{ L"무기", L"완갑", L"투구", L"견갑", L"상의", L"장갑", L"하의", L"허리띠" };   // 슬롯 이름 (RefineSlot 순서)

    // ===== 1회 시도 비용 표 =====
    inline constexpr std::array<Models::RefineData::EquipmentKind, Models::RefineData::KIND_COUNT> COST_KIND_ORDER{
        Models::RefineData::EquipmentKind::KIND_WEAPON, Models::RefineData::EquipmentKind::KIND_VAMBRACE, Models::RefineData::EquipmentKind::KIND_ARMOR };   // 묶음 목록 순서 (행 = 시작 단계)
    inline constexpr std::array<std::wstring_view, Models::RefineData::KIND_COUNT> COST_KIND_NAMES{ L"무기", L"완갑", L"방어구" };   // 묶음 이름 (COST_KIND_ORDER 순서)

    // ===== 숫자 표시 =====
    inline constexpr int GOLD_DECIMALS{ 0 };   // 골드 · 수량 소수 자리

    // ===== 알림 제목 =====
    inline constexpr std::wstring_view NOTICE_TITLE{ ViewCommon::NOTICE_TITLE };   // 일반 안내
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

    // 아이템 레벨 글자 (소수 둘째 자리, 무기고 조회 안내에 사용)
    [[nodiscard]] std::wstring FormatLevel(double level);

    // 슬롯 → 이름 (범위 밖이면 std::out_of_range)
    [[nodiscard]] std::wstring_view GetSlotName(Models::RefineSlot slot);
}
