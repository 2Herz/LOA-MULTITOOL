export module LostArkMultiTool.Models.RefinePlan;

import std;
import LostArkMultiTool.Models.RefineData;

// 재련 시뮬레이터의 계산 입력 · 결과 형식 (2부 슬롯 재련: 8슬롯 · 0 → 25단계 · 선택 재료 · 장인의 기운)
// 타입 정의만 있어서 .cpp가 필요 없음
export namespace LostArkMultiTool::Models
{
    // 재련 슬롯 (표 순서 = 무기 슬롯(무기 · 완갑) → 방어구 슬롯(투구 · 견갑 · 상의 · 장갑 · 하의 · 허리띠))
    enum class RefineSlot : std::size_t
    {
        SLOT_WEAPON,      // 무기
        SLOT_VAMBRACE,    // 완갑
        SLOT_HELMET,      // 투구
        SLOT_SHOULDER,    // 견갑
        SLOT_CHEST,       // 상의
        SLOT_GLOVES,      // 장갑
        SLOT_PANTS,       // 하의
        SLOT_BELT,        // 허리띠
        SLOT_COUNT        // 슬롯 수 (배열 크기용 끝 표식)
    };

    inline constexpr std::size_t REFINE_SLOT_COUNT{ static_cast<std::size_t>(RefineSlot::SLOT_COUNT) };   // 슬롯 수 (8)

    // 슬롯 → 종류 (무기 · 완갑 = 무기 슬롯, 나머지 = 방어구 슬롯)
    [[nodiscard]] constexpr RefineData::EquipmentKind GetSlotKind(RefineSlot slot) noexcept
    {
        const bool isWeapon{ slot == RefineSlot::SLOT_WEAPON || slot == RefineSlot::SLOT_VAMBRACE };   // 무기 슬롯 여부
        return isWeapon ? RefineData::EquipmentKind::KIND_WEAPON : RefineData::EquipmentKind::KIND_ARMOR;   // 종류
    }

    using MaterialAmounts = std::array<double, RefineData::MATERIAL_COUNT>;   // 재료별 수량 (RefineMaterial 순서)

    // 재료 가격 · 귀속 설정 (귀속 재료는 비용 0으로 계산)
    struct RefinePrices
    {
        MaterialAmounts m_prices{};                                 // 1개당 골드
        std::array<bool, RefineData::MATERIAL_COUNT> m_isBound{};   // 귀속 (거래하지 않음)
    };

    // 슬롯 하나의 계산 입력
    struct RefineSlotSetting
    {
        bool m_isSelected{ true };   // 계산에 넣을지 (기본 = 넣음)
        int m_start{};               // 현재 단계 (0 ~ 25)
        int m_target{};              // 목표 단계 (0 ~ 25)
        bool m_useSupport{};         // 선택 재료(불씨 25 · 바늘 20) 사용 → 확률 2배

        [[nodiscard]] bool operator==(const RefineSlotSetting& other) const noexcept = default;   // 값 비교
    };

    using RefineSlotSettings = std::array<RefineSlotSetting, REFINE_SLOT_COUNT>;   // 슬롯별 입력

    // 계산 요청
    struct RefineRequest
    {
        RefineSlotSettings m_slots{};   // 슬롯별 현재 · 목표 · 선택 재료

        [[nodiscard]] bool operator==(const RefineRequest& other) const noexcept = default;   // 값 비교 (결과가 지금 입력과 맞는지)
    };

    // 1회 시도 비용 항목 (입력 표 열 순서)
    enum class RefineCostField : std::size_t
    {
        FIELD_STONE,    // 생명의 파괴석(무기) · 생명의 수호석(방어구) 수량
        FIELD_FUSION,   // 루멘테르 융화 재료 수량
        FIELD_GOLD,     // 골드
        FIELD_COUNT     // 항목 수 (배열 크기용 끝 표식)
    };

    inline constexpr std::size_t REFINE_COST_FIELD_COUNT{ static_cast<std::size_t>(RefineCostField::FIELD_COUNT) };   // 항목 수 (3)

    // 구간 하나의 1회 시도 비용 (공식 미공개 → 사용자 입력, 모두 0이면 "비용 미입력")
    struct RefineAttemptCost
    {
        std::array<double, REFINE_COST_FIELD_COUNT> m_amounts{};   // 항목별 수량 (RefineCostField 순서)

        [[nodiscard]] bool operator==(const RefineAttemptCost& other) const noexcept = default;   // 값 비교
    };

    // 입력이 있는 구간인지 (하나라도 0보다 크면 입력한 것으로 봄)
    [[nodiscard]] constexpr bool HasAttemptCost(const RefineAttemptCost& cost) noexcept
    {
        return std::ranges::any_of(cost.m_amounts, [](double amount) { return amount > 0.0; });   // 0보다 큰 항목이 있으면 입력
    }

    using RefineCostTable = std::array<std::array<RefineAttemptCost, RefineData::BAND_COUNT>, RefineData::KIND_COUNT>;   // [종류][구간] 1회 시도 비용

    // 단계 하나 (m_fromStage → m_fromStage + 1)의 결과
    struct RefineStageResult
    {
        int m_fromStage{};                         // 시작 단계
        int m_successRate{};                       // 1회 성공 확률 (만분율, 선택 재료 반영)
        double m_expectedTries{};                  // 장인의 기운까지 반영한 기대 시도 수
        int m_maxTries{};                          // 장기백 (장인의 기운 100%로 확정 성공하는 시도 번호)
        std::optional<double> m_attemptCost;       // 1회 시도 골드 환산 (선택 재료 포함, 비용 미입력이면 nullopt)
        std::optional<double> m_expectedCost;      // 기대 골드 (= 1회 × 기대 시도, 비용 미입력이면 nullopt)
    };

    // 몬테카를로 분포 (시도 수 · 골드 환산, 보유 재료 반영 전)
    struct RefineDistribution
    {
        double m_meanTries{};                  // 평균 시도 수
        int m_luckyTries{};                    // 운 좋은 10% (10번째 백분위)
        int m_medianTries{};                   // 중앙값 (50번째 백분위)
        int m_unluckyTries{};                  // 운 나쁜 10% (90번째 백분위)
        std::optional<double> m_meanCost;      // 평균 골드 (비용 미입력이면 nullopt)
        std::optional<double> m_luckyCost;     // 운 좋은 10% 골드
        std::optional<double> m_medianCost;    // 중앙값 골드
        std::optional<double> m_unluckyCost;   // 운 나쁜 10% 골드
    };

    // 슬롯 하나의 결과
    struct RefineSlotResult
    {
        bool m_isActive{};                          // 계산 대상 (선택 · 목표 > 현재)
        std::vector<RefineStageResult> m_stages;    // 단계별 결과 (현재 → 목표)
        double m_expectedTries{};                   // 기대 시도 합계
        int m_maxTries{};                           // 장기백 합계 (모든 단계를 최대로 시도)
        RefineDistribution m_distribution;          // 시뮬레이션 분포
        MaterialAmounts m_materials{};              // 기대 소모 재료 (비용을 입력한 구간 + 선택 재료)
        std::optional<double> m_expectedCost;       // 기대 골드 환산 (한 단계라도 비용 미입력이면 nullopt)
        int m_missingCostStages{};                  // 비용 미입력 단계 수
    };

    // 계산 실패 이유
    enum class RefineFailure
    {
        FAILURE_NONE,         // 성공
        FAILURE_NO_SLOT,      // 계산할 슬롯이 없음 (선택한 슬롯이 없거나 모두 목표 = 현재)
        FAILURE_REGRESSION    // 목표가 현재보다 낮은 슬롯이 있음
    };

    // 계산 결과
    struct RefineResult
    {
        RefineFailure m_failure{ RefineFailure::FAILURE_NONE };   // 실패 이유
        std::array<RefineSlotResult, REFINE_SLOT_COUNT> m_slots{}; // 슬롯별 결과
        double m_expectedTries{};                                 // 선택 슬롯 기대 시도 합계
        int m_maxTries{};                                         // 선택 슬롯 장기백 합계
        RefineDistribution m_distribution;                        // 선택 슬롯 전체 분포
        MaterialAmounts m_materials{};                            // 기대 소모 재료 합계
        MaterialAmounts m_usedHoldings{};                         // 보유분에서 먼저 쓴 수량 (기대 소모를 넘지 않음, 골드 제외)
        std::optional<double> m_totalCost;                        // 기대 골드 환산 (보유 반영 후, 비용 미입력이 있으면 nullopt)
        double m_holdingSavings{};                                // 보유 재료로 줄어든 골드
        int m_missingCostStages{};                                // 비용 미입력 단계 수 합계
        bool m_isPriceMissing{};                                  // 시세가 0인 거래 재료를 썼음 (그 재료는 0골드로 계산)
        int m_trialCount{};                                       // 시뮬레이션 횟수
    };
}
