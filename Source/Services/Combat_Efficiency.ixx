export module LostArkMultiTool.Services.CombatEfficiency;  // 골드당 전투력 순위 계산 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.CombatPhaseModel;  // 2부 전투력 상대 모델 가져오기 (전투력 오르는 폭)
import LostArkMultiTool.Models.CombatPhaseData;  // 2부 수치 데이터 가져오기 (묶음 개수)

// 골드당 전투력 순위 (지금 상태에서 하나만 올렸을 때 전투력 1%당 골드가 적은 순)
//   보석 한 단계   = 그 보석 하나만 L + 1 · 골드 = L + 1 최저가 − L 최저가 (귀속 보석은 되팔 수 없어 L + 1 최저가 전부)
//   위상 한 단계   = 그 부위만 위상 + 1 · 골드 = 마력 주입 계산기의 평균 주입 수 비용 (현재 경험치는 API에 없어서 0에서 시작)
//   옵션 다시 뽑기 = 3줄이 서로 독립 · 변성 안 씀 · 안 오르면 이전 줄 유지
//     P = 지금 3줄보다 전투력이 오르는 조합의 확률 합, G = 오르는 폭 × 확률 합
//     평균 골드 = 1회 비용 ÷ P, 평균 전투력 = G ÷ P, 1%당 골드 = 1회 비용 ÷ G(%)
// 전투력은 CalculatePhaseCombat의 배율이라 추정치, 거래소 수수료는 넣지 않음
// 화면 · API를 모르는 순수 계산 (CombatSimulatorManager가 상태 · 시세를 넘김)
export namespace LostArkMultiTool::Services  // 서비스 네임스페이스 내보내기 시작
{
    // 순위 항목 종류
    enum class EfficiencyKind
    {
        EFFICIENCY_GEM,     // 보석 한 단계
        EFFICIENCY_PHASE,   // 마력 주입 위상 한 단계
        EFFICIENCY_REROLL   // 마력 주입 옵션 다시 뽑기 (평균값)
    };

    // 골드 상태 (정렬 묶음 순서와 같음)
    enum class EfficiencyPriceState
    {
        PRICE_PROFIT,   // 골드 차이가 0 이하 → 이득 (맨 위)
        PRICE_KNOWN,    // 1%당 골드를 구함 (적은 순)
        PRICE_UNKNOWN   // 시세 없음 (맨 아래)
    };

    inline constexpr std::size_t CORE_GROUP_COUNT{ static_cast<std::size_t>(Models::CombatPhaseData::EnchantGroup::GROUP_COUNT) };  // 마력핵 종류 수 (보구 · 장신구)

    // 계산에 쓰는 시세
    struct EfficiencyPrices
    {
        std::map<int, std::int64_t> m_gemPrices;                                // 보석 레벨 → 거래소 최저가 (모르는 레벨은 넣지 않음)
        std::array<std::optional<double>, CORE_GROUP_COUNT> m_corePrices{};     // 마력핵 1개 시세 (칸 번호 = EnchantGroup, 모르면 nullopt)
    };

    // 순위 항목 하나
    struct EfficiencyItem
    {
        EfficiencyKind m_kind{ EfficiencyKind::EFFICIENCY_GEM };                     // 항목 종류
        Core::PhaseGemSlot m_gemSlot{ Core::PhaseGemSlot::GEM_DAMAGE };                          // 보석: 피해 / 가속 칸
        bool m_isBound{};                                                            // 보석: 귀속 (되팔 수 없음)
        int m_from{};                                                                // 보석: 지금 레벨, 위상 · 옵션: 지금 위상
        int m_to{};                                                                  // 보석: 다음 레벨, 위상: 다음 위상, 옵션: 지금 위상 그대로
        std::size_t m_count{ 1 };                                                    // 보석: 같은 칸 · 레벨 · 귀속 보석 수 (수치는 1개 기준)
        std::size_t m_slotIndex{};                                                   // 위상 · 옵션: PhaseCombatState::m_slots 번호
        std::string m_slotName;                                                      // 위상 · 옵션: 부위 이름 ("목걸이" · "반지 1", UTF-8)
        double m_successChance{ 1.0 };                                               // 옵션: 1회 주입에 전투력이 오를 확률 P (보석 · 위상은 1)
        double m_gainPercent{};                                                      // 오르는 전투력 % (옵션 = 평균 G ÷ P)
        std::optional<double> m_gold;                                                // 드는 골드 (위상 · 옵션 = 평균, 시세를 모르면 nullopt)
        std::optional<double> m_goldPerPercent;                                      // 전투력 1%당 골드 (이득 · 시세 없음이면 nullopt)
        EfficiencyPriceState m_priceState{ EfficiencyPriceState::PRICE_UNKNOWN };    // 골드 상태
    };

    // 옵션 다시 뽑기 1회의 결과 (비율, 0.01 = 1%)
    struct RerollOutcome
    {
        double m_successChance{};   // P: 지금 3줄보다 전투력이 오를 확률
        double m_expectedGain{};    // G: 오르는 폭 × 확률 합 (안 오르는 조합은 0)
    };

    // 순위에 필요한 보석 레벨 (한 단계 위 레벨 + 되팔 수 있는 보석의 지금 레벨, 중복 없이 낮은 순)
    [[nodiscard]] std::vector<int> GetNeededGemLevels(const Core::PhaseCombatState& current, const std::vector<bool>& gemBounds);

    // 부위 하나의 옵션 다시 뽑기 (종류 7 × 등급 5의 모든 3줄 조합, 부위 번호가 범위 밖 · 위상을 모르면 0)
    [[nodiscard]] RerollOutcome CalculateReroll(const Core::PhaseCombatState& current, std::size_t slotIndex);

    // 지금 상태 + 시세 → 정렬된 순위 (이득 → 1%당 골드 적은 순 → 시세 없음, 전투력이 오르지 않는 항목은 뺌)
    // gemBounds = 보석 귀속 여부 (current.m_gemLevels와 같은 순서, 모자라면 귀속 아님으로)
    [[nodiscard]] std::vector<EfficiencyItem> BuildEfficiencyItems(const Core::PhaseCombatState& current, const std::vector<bool>& gemBounds, const EfficiencyPrices& prices);
}
