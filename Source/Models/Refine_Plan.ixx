export module LostArkMultiTool.Models.RefinePlan;

import std;
import LostArkMultiTool.Models.RefineData;

// 재련 시뮬레이터의 계산 입력 · 결과 형식 (2부 슬롯 재련: 8슬롯 · 0 → 25단계 · 선택 재료 · 장인의 기운)
// 타입 정의만 있어서 .cpp가 필요 없음
export namespace LostArkMultiTool::Models
{
    // 재련 슬롯 (표 순서 = 무기 → 완갑 → 방어구 슬롯(투구 · 견갑 · 상의 · 장갑 · 하의 · 허리띠))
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

    // 슬롯 → 종류 (무기 · 완갑은 확률 · 비용 표가 따로, 나머지 6슬롯 = 방어구)
    [[nodiscard]] constexpr RefineData::EquipmentKind GetSlotKind(RefineSlot slot) noexcept
    {
        if (slot == RefineSlot::SLOT_WEAPON) return RefineData::EquipmentKind::KIND_WEAPON;       // 무기
        if (slot == RefineSlot::SLOT_VAMBRACE) return RefineData::EquipmentKind::KIND_VAMBRACE;   // 완갑
        return RefineData::EquipmentKind::KIND_ARMOR;                                             // 방어구
    }

    using MaterialAmounts = std::array<double, RefineData::MATERIAL_COUNT>;   // 재료별 수량 (RefineMaterial 순서)

    // 재료 가격 · 귀속 설정 (귀속 = 보유를 먼저 쓰고 부족분만 비용, 거래 = 보유와 상관없이 필요한 만큼 전부 비용)
    struct RefinePrices
    {
        MaterialAmounts m_prices{};                                 // 1개당 골드 (골드 칸은 계산에서 항상 1로 봄)
        std::array<bool, RefineData::MATERIAL_COUNT> m_isBound{};   // 귀속 (보유량을 먼저 씀)
    };

    // 슬롯 하나의 계산 입력
    struct RefineSlotSetting
    {
        bool m_isSelected{ true };   // 계산에 넣을지 (기본 = 넣음)
        int m_start{};               // 현재 단계 (0 ~ 25)
        int m_target{};              // 목표 단계 (0 ~ 25)
        bool m_useSupport{};         // 선택 재료(불씨 · 바늘 전량) 사용 → 확률 2배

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
        FIELD_STONE,    // 생명의 파괴석(무기 · 완갑) · 생명의 수호석(방어구) 수량
        FIELD_FUSION,   // 루멘테르 융화 재료 수량
        FIELD_GOLD,     // 골드
        FIELD_COUNT     // 항목 수 (배열 크기용 끝 표식)
    };

    inline constexpr std::size_t REFINE_COST_FIELD_COUNT{ static_cast<std::size_t>(RefineCostField::FIELD_COUNT) };   // 항목 수 (3)

    // 단계 하나의 1회 시도 비용 (선택 재료 제외)
    struct RefineAttemptCost
    {
        std::array<double, REFINE_COST_FIELD_COUNT> m_amounts{};   // 항목별 수량 (RefineCostField 순서)

        [[nodiscard]] bool operator==(const RefineAttemptCost& other) const noexcept = default;   // 값 비교
    };

    // 사용자가 고친 1회 시도 비용 (항목마다 값이 있으면 그 값, 없으면 표의 기본값)
    struct RefineCostOverride   // 빈 칸 = 기본값
    {
        std::array<std::optional<double>, REFINE_COST_FIELD_COUNT> m_amounts{};   // 항목별 고친 수량 (RefineCostField 순서)

        [[nodiscard]] bool operator==(const RefineCostOverride& other) const noexcept = default;   // 값 비교
    };

    using RefineCostTable = std::array<std::array<RefineCostOverride, RefineData::STAGE_COUNT>, RefineData::KIND_COUNT>;   // [종류][시작 단계] 고친 값 (비어 있으면 전부 기본값)

    // 표의 1회 시도 정보 → 항목 순서의 기본 비용
    [[nodiscard]] constexpr RefineAttemptCost GetDefaultCost(const RefineData::StageInfo& info) noexcept   // 선택 재료는 넣지 않음
    {
        RefineAttemptCost cost;   // 결과
        cost.m_amounts[static_cast<std::size_t>(RefineCostField::FIELD_STONE)] = info.m_stone;     // 강화석
        cost.m_amounts[static_cast<std::size_t>(RefineCostField::FIELD_FUSION)] = info.m_fusion;   // 루멘테르
        cost.m_amounts[static_cast<std::size_t>(RefineCostField::FIELD_GOLD)] = info.m_gold;       // 골드
        return cost;   // 기본 비용 돌려줌
    }

    // 기본 비용 + 고친 값 → 실제로 계산에 쓰는 비용
    [[nodiscard]] constexpr RefineAttemptCost ResolveCost(const RefineData::StageInfo& info, const RefineCostOverride& changed) noexcept   // changed = 사용자가 고친 값
    {
        RefineAttemptCost cost{ GetDefaultCost(info) };   // 기본값에서 시작
        for (std::size_t field{}; field < REFINE_COST_FIELD_COUNT; ++field)   // 항목마다
        {
            cost.m_amounts[field] = changed.m_amounts[field].value_or(cost.m_amounts[field]);   // 고친 값이 있으면 그 값
        }
        return cost;   // 실제로 쓰는 비용 돌려줌
    }

    // 단계 하나 (m_fromStage → m_fromStage + 1)의 결과
    struct RefineStageResult
    {
        int m_fromStage{};                         // 시작 단계
        int m_successRate{};                       // 1회 성공 확률 (만분율, 선택 재료 반영)
        double m_expectedTries{};                  // 장인의 기운까지 반영한 기대 시도 수
        int m_maxTries{};                          // 장기백 (장인의 기운 100%로 확정 성공하는 시도 번호)
        MaterialAmounts m_attemptMaterials{};      // 1회 시도 재료 (선택 재료 · 골드 포함)
        MaterialAmounts m_expectedMaterials{};     // 기대 소모 재료 (= 1회 × 기대 시도)
        double m_attemptCost{};                    // 1회 시도 골드 환산 (선택 재료 포함, 보유 반영 전)
        double m_expectedCost{};                   // 기대 골드 (= 1회 × 기대 시도, 보유 반영 전)
        bool m_isPriceMissing{};                   // 시세가 0인 재료를 썼음 (그 재료는 0골드로 계산)
    };

    // 몬테카를로 분포 (시도 수 · 골드 환산, 슬롯별 = 보유 반영 전 · 전체 = 시행마다 보유 반영 후)
    struct RefineDistribution
    {
        double m_meanTries{};                  // 평균 시도 수
        int m_luckyTries{};                    // 운 좋은 10% (10번째 백분위)
        int m_medianTries{};                   // 중앙값 (50번째 백분위)
        int m_unluckyTries{};                  // 운 나쁜 10% (90번째 백분위)
        double m_meanCost{};                   // 평균 골드
        double m_luckyCost{};                  // 운 좋은 10% 골드
        double m_medianCost{};                 // 중앙값 골드
        double m_unluckyCost{};                // 운 나쁜 10% 골드
    };

    // 슬롯 하나의 결과
    struct RefineSlotResult
    {
        bool m_isActive{};                          // 계산 대상 (선택 · 목표 > 현재)
        std::vector<RefineStageResult> m_stages;    // 단계별 결과 (현재 → 목표)
        double m_expectedTries{};                   // 기대 시도 합계
        int m_maxTries{};                           // 장기백 합계 (모든 단계를 최대로 시도)
        RefineDistribution m_distribution;          // 시뮬레이션 분포
        MaterialAmounts m_materials{};              // 기대 소모 재료 (선택 재료 · 골드 포함)
        double m_expectedCost{};                    // 기대 골드 환산 (보유 반영 전: 보유는 모든 슬롯이 함께 쓰는 재고라 슬롯별로 나누지 않음)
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
        MaterialAmounts m_usedHoldings{};                         // 귀속 재료의 보유분에서 먼저 쓴 수량 (기대 소모를 넘지 않음, 거래 재료는 0)
        double m_totalCost{};                                     // 기대 골드 환산 (보유 반영 후 = 재료별 비용의 합)
        double m_holdingSavings{};                                // 귀속 재료의 보유분으로 줄어든 골드
        bool m_isPriceMissing{};                                  // 비용이 드는 재료 중 시세가 0인 것이 있음 (그 재료는 0골드로 계산)
        int m_trialCount{};                                       // 시뮬레이션 횟수
    };
}
