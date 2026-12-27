export module LostArkMultiTool.Core.FrontierRewardCalculator;  // 가디언 프론티어 보상 계산 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Models.FrontierRewardData;  // 보상표 (품목 · 등급 · 택1 묶음)

// 가디언 프론티어 보상 계산 (화면 · 저장을 모르는 순수 계산)
// 주간 = 캐릭터마다 가장 높은 단계 하나의 보상, 최초 완료 = 캐릭터마다 1 ~ 가장 높은 단계 누적 (가디언 1종 기준)
export namespace LostArkMultiTool::Core::FrontierRewardCalculator  // 프론티어 보상 계산 네임스페이스 내보내기 시작
{
    namespace Data = Models::FrontierRewardData;  // 보상표 (짧게 쓰기)

    // 캐릭터 한 명의 입력
    struct CharacterInput   // 캐릭터 한 명의 입력
    {
        int m_stage{ Data::NO_STAGE };                                            // 가장 높은 단계 (0 = 안 함)
        Data::MaterialKind m_material{ Data::MaterialKind::MATERIAL_EQUIPMENT };  // 택1 재료

        [[nodiscard]] bool operator==(const CharacterInput& other) const noexcept = default;  // 같은 입력인지
    };

    // 보상 합계 (품목마다 수량 + 등급마다 장비 · 장신구 개수)
    struct RewardTotal   // 보상 합계
    {
        std::array<std::int64_t, Data::REWARD_ITEM_COUNT> m_items{};          // 품목 수량 (RewardItem 순서)
        std::array<std::int64_t, Data::EQUIPMENT_GRADE_COUNT> m_equipment{};  // 장비 · 장신구 개수 (EquipmentGrade 순서)

        [[nodiscard]] std::int64_t GetAmount(Data::RewardItem item) const noexcept;               // 품목 수량 (범위 밖 0)
        [[nodiscard]] std::int64_t GetEquipmentCount(Data::EquipmentGrade grade) const noexcept;  // 그 등급 개수 (범위 밖 0)
        [[nodiscard]] std::int64_t GetEquipmentTotal() const noexcept;                            // 모든 등급 개수의 합
        [[nodiscard]] std::optional<Data::EquipmentGrade> FindBestGrade() const noexcept;         // 받는 것 중 가장 높은 등급 (없으면 nullopt)
        [[nodiscard]] bool operator==(const RewardTotal& other) const noexcept = default;         // 같은 합계인지
    };

    // 보석 합성 규칙: 10레벨까지는 같은 레벨 3개, 11레벨부터는 2개가 한 단계 위 1개
    inline constexpr int MAX_GEM_LEVEL{ 12 };           // 가장 높은 보석 레벨 (성휘 12)
    inline constexpr int MAX_RADIANT_GEM_LEVEL{ 10 };   // 광휘의 마지막 레벨 (11부터 성휘)

    // 1레벨 보석을 끝까지 합성했을 때 남는 보석
    struct FusedGems   // 합성 결과
    {
        std::array<std::int64_t, MAX_GEM_LEVEL> m_counts{};   // 레벨마다 개수 (0번 = 1레벨)

        [[nodiscard]] std::int64_t GetCount(int level) const noexcept;   // 그 레벨 개수 (범위 밖 0)
        [[nodiscard]] int FindTopLevel() const noexcept;                 // 가장 높은 레벨 (없으면 0)
    };

    [[nodiscard]] FusedGems FuseGems(std::int64_t levelOneCount) noexcept;  // 1레벨 개수 → 끝까지 합성한 결과 (0 이하면 빈 결과)

    [[nodiscard]] int ClampStage(int stage) noexcept;  // 단계를 0 ~ 15 안으로

    [[nodiscard]] RewardTotal CalculateWeekly(const CharacterInput& input) noexcept;                          // 캐릭터 한 명의 주간 보상 (0단계 · 범위 밖 = 빈 합계)
    [[nodiscard]] RewardTotal CalculateWeeklyTotal(std::span<const CharacterInput> inputs) noexcept;          // 주간 보상 원정대 총합
    [[nodiscard]] RewardTotal CalculateFirstClear(int stage) noexcept;                                        // 캐릭터 한 명의 1 ~ stage 최초 완료 누적 (15보다 크면 15까지)
    [[nodiscard]] RewardTotal CalculateFirstClearTotal(std::span<const CharacterInput> inputs) noexcept;      // 최초 완료 보상 원정대 총합 (택1 재료와 상관없음)
}
