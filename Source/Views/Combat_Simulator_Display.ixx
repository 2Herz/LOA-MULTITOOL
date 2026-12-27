export module LostArkMultiTool.Views.CombatSimulatorDisplay;  // 전투력 시뮬레이터 표시 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Services.CombatEfficiency;  // 골드당 전투력 순위 항목
import LostArkMultiTool.Core.CombatPhaseModel;  // 2부 전투력 상태 · 결과
import LostArkMultiTool.Models.CharacterArmory;  // 캐릭터 무기고
import LostArkMultiTool.Views.CombatSimulatorView;  // 화면에 넘길 행 · 글자

// 전투력 시뮬레이터의 화면 글자 만들기 (무기고 · 상태 · 계산 결과 → 상태 줄 · 표 행 · 결과 글자 · 순위 행)
// 상태가 없고 화면 · 저장소 · API를 모름 → 매니저가 값을 넘기고 받은 글자를 화면에 그대로 전달
// armory = 조회한 무기고 (조회 전이면 nullptr)
export namespace LostArkMultiTool::Views  // 화면 네임스페이스 내보내기 시작
{
    inline constexpr std::size_t REFINE_ROW_COUNT{ 8 };   // 슬롯 재련 부위 행 수 (무기 · 투구 · 견갑 · 상의 · 하의 · 장갑 · 완갑 · 허리띠, 그 뒤가 마력 주입 슬롯 행)

    inline constexpr std::size_t GEM_KEEP_INDEX{ 0 };          // 보석 목표 0번 = 현재 유지, 1번부터 = 1레벨 ..., 마지막 = 개별 설정

    // 순위 카드 안내 줄의 재료
    struct CombatEfficiencyNote
    {
        bool m_isSearched{};                          // 캐릭터를 조회했는지
        bool m_isBusy{};                              // 보석 시세를 받는 중인지
        std::optional<std::int64_t> m_oldestPriceAt;  // 순위에 쓰는 보석 시세 중 가장 오래된 시각 (UTC 초, 하나도 없으면 nullopt)
        std::optional<std::wstring> m_priceError;     // 보석 시세 오류
        bool m_isCoreMissing{};                       // 마력핵 시세가 하나라도 없는지
        bool m_isRefineMissing{};                     // 재련 재료 시세가 하나라도 없는지
    };

    // 빈 카드 문구
    struct CombatEmptyText
    {
        std::wstring m_title;  // 제목
        std::wstring m_hint;   // 안내
    };

    // ===== 글자 · 번호 변환 =====
    [[nodiscard]] std::wstring ToCombatText(std::string_view message);  // UTF-8 → 화면 문구 (변환할 수 없으면 기본 문구)
    [[nodiscard]] int ToGemLevel(std::size_t index) noexcept;           // 보석 목표 선택지 번호 → 레벨 (1번 = 1레벨 ... 12번 = 12레벨)
    [[nodiscard]] std::size_t GetGemIndividualIndex() noexcept;         // "개별 설정" 선택지 번호
    [[nodiscard]] std::array<const std::optional<Models::GearItem>*, REFINE_ROW_COUNT> GetRefineItems(const Models::CharacterArmory& armory);  // 장비 표 위 8행의 무기고 장비
    [[nodiscard]] std::optional<std::size_t> FindPolishIndex(const Models::CharacterArmory& armory, const Core::PhaseCombatState& state, std::size_t row);  // 장비 표 행 → 연마 부위 번호 (아래 행은 슬롯 순서로 맞춤, 없으면 nullopt)

    // ===== 화면 글자 · 표 행 =====
    [[nodiscard]] std::vector<std::wstring> MakeGemTargetItems();                  // 보석 목표 선택지
    [[nodiscard]] std::wstring_view GetProwessLabel(bool isSearched) noexcept;     // 기량 칸 이름표
    [[nodiscard]] std::wstring BuildStatusText(const Models::CharacterArmory* armory, const std::optional<std::wstring>& error);  // 상태 줄 (error = 조회 오류)
    [[nodiscard]] std::vector<CombatGearRow> BuildGearRows(const Models::CharacterArmory* armory, const Core::PhaseCombatState& current, const Core::PhaseCombatState& target);  // 장비 표
    [[nodiscard]] std::wstring BuildGemSummary(bool isSearched, const std::vector<int>& gemLevels);  // 보석 요약
    [[nodiscard]] std::vector<CombatGemRow> BuildGemRows(const Core::PhaseCombatState& current, const Core::PhaseCombatState& target);  // 보석 표
    [[nodiscard]] std::size_t GetGemTargetIndex(const Core::PhaseCombatState& current, const Core::PhaseCombatState& target);  // 목표 보석 → 선택지 번호 (현재 유지 · N레벨 · 개별 설정)
    [[nodiscard]] CombatResultText BuildResultText(const Models::CharacterArmory* armory, const Core::PhaseCombatResult& result);  // 히어로 · KPI · 배율 내역 · 추가 안내
    [[nodiscard]] std::vector<CombatEfficiencyRow> BuildEfficiencyRows(std::span<const Services::EfficiencyItem> items);  // 골드당 전투력 순위 행
    [[nodiscard]] std::wstring BuildEfficiencyNote(const CombatEfficiencyNote& note);  // 순위 카드 안내 줄
    [[nodiscard]] CombatEmptyText GetEfficiencyEmptyText(bool isSearched);  // 순위 카드가 비었을 때 문구
}
