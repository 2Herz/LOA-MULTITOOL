module LostArkMultiTool.Core.FrontierRewardCalculator;  // 가디언 프론티어 보상 계산 모듈 구현 파일

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Models.FrontierRewardData;  // 보상표

namespace LostArkMultiTool::Core::FrontierRewardCalculator  // 프론티어 보상 계산 네임스페이스 시작
{
    namespace  // 파일 내부 전용 보조 함수 영역 시작
    {
        constexpr std::int64_t RADIANT_FUSION_COUNT{ 3 };  // 10레벨까지 합성에 드는 개수
        constexpr std::int64_t STELLAR_FUSION_COUNT{ 2 };  // 11레벨부터 합성에 드는 개수
        constexpr std::int64_t EQUIPMENT_PER_WEEK{ 1 };  // 캐릭터 한 명이 한 주에 받는 장비 · 장신구 수

        // 품목 수량 더하기 (경계 검사 포함)
        void AddItem(RewardTotal& total, Data::RewardItem item, std::int64_t amount) noexcept  // 품목 수량 더하기 (경계 검사 포함)
        {
            const std::size_t index{ static_cast<std::size_t>(item) };     // 품목 번호
            if (index < total.m_items.size()) total.m_items[index] += amount;  // 범위 안만
        }

        // 다른 합계를 모두 더하기
        void AddTotal(RewardTotal& total, const RewardTotal& other) noexcept  // 다른 합계를 모두 더하기
        {
            for (std::size_t index{}; index < total.m_items.size(); ++index) total.m_items[index] += other.m_items[index];              // 품목마다
            for (std::size_t index{}; index < total.m_equipment.size(); ++index) total.m_equipment[index] += other.m_equipment[index];  // 등급마다
        }
    }

    std::int64_t RewardTotal::GetAmount(Data::RewardItem item) const noexcept  // 품목 수량 (범위 밖 0)
    {
        const std::size_t index{ static_cast<std::size_t>(item) };  // 품목 번호
        return index < m_items.size() ? m_items[index] : 0;         // 범위 밖이면 0
    }

    std::int64_t RewardTotal::GetEquipmentCount(Data::EquipmentGrade grade) const noexcept  // 그 등급 개수 (범위 밖 0)
    {
        const std::size_t index{ static_cast<std::size_t>(grade) };  // 등급 번호
        return index < m_equipment.size() ? m_equipment[index] : 0;  // 범위 밖이면 0
    }

    std::int64_t RewardTotal::GetEquipmentTotal() const noexcept  // 모든 등급 개수의 합
    {
        std::int64_t count{};                                         // 합
        for (const std::int64_t amount : m_equipment) count += amount;  // 등급마다
        return count;                                                 // 모든 등급 합
    }

    std::optional<Data::EquipmentGrade> RewardTotal::FindBestGrade() const noexcept  // 받는 것 중 가장 높은 등급 (없으면 nullopt)
    {
        for (std::size_t index{ m_equipment.size() }; index > 0; --index)  // 높은 등급부터
        {
            if (m_equipment[index - 1] > 0) return static_cast<Data::EquipmentGrade>(index - 1);  // 처음 나온 등급
        }
        return std::nullopt;  // 받는 것 없음
    }

    std::int64_t FusedGems::GetCount(int level) const noexcept  // 그 레벨 개수 (범위 밖 0)
    {
        return level >= 1 && level <= MAX_GEM_LEVEL ? m_counts[static_cast<std::size_t>(level - 1)] : 0;  // 1레벨이 0번
    }

    int FusedGems::FindTopLevel() const noexcept  // 가장 높은 레벨 (없으면 0)
    {
        for (int level{ MAX_GEM_LEVEL }; level > 0; --level)  // 높은 레벨부터
        {
            if (GetCount(level) > 0) return level;            // 처음 나온 레벨
        }
        return 0;                                             // 보석 없음
    }

    FusedGems FuseGems(std::int64_t levelOneCount) noexcept  // 1레벨 개수 → 끝까지 합성한 결과
    {
        FusedGems result;                                                    // 빈 결과
        std::int64_t remaining{ std::max<std::int64_t>(levelOneCount, 0) };  // 이번 레벨 개수 (1레벨부터)
        for (int level{ 1 }; level < MAX_GEM_LEVEL; ++level)                 // 마지막 레벨은 더 합성하지 못함
        {
            const std::int64_t required{ level <= MAX_RADIANT_GEM_LEVEL ? RADIANT_FUSION_COUNT : STELLAR_FUSION_COUNT };  // 합성에 드는 개수
            result.m_counts[static_cast<std::size_t>(level - 1)] = remaining % required;  // 짝이 안 맞아 남는 보석
            remaining /= required;                                                        // 한 단계 위로 올라간 보석
        }
        result.m_counts.back() = remaining;                                  // 가장 높은 레벨
        return result;                                                       // 레벨마다 개수
    }

    int ClampStage(int stage) noexcept  // 단계를 0 ~ 15 안으로
    {
        return std::clamp(stage, Data::NO_STAGE, Data::MAX_STAGE);  // 0 ~ 15
    }

    RewardTotal CalculateWeekly(const CharacterInput& input) noexcept  // 캐릭터 한 명의 주간 보상 (0단계 · 범위 밖 = 빈 합계)
    {
        RewardTotal total;                                                           // 빈 합계
        const Data::WeeklyReward* reward{ Data::FindWeeklyReward(input.m_stage) };   // 그 단계 하나만 (누적 아님)
        if (!reward) return total;                                                   // 안 함 · 범위 밖

        AddItem(total, Data::RewardItem::ITEM_GEM, reward->m_gemCount);              // 광휘의 보석
        if (const std::size_t grade{ static_cast<std::size_t>(reward->m_grade) }; grade < total.m_equipment.size()) total.m_equipment[grade] += EQUIPMENT_PER_WEEK;  // 장비 · 장신구 1개

        const std::span<const Data::RewardItem> items{ Data::GetMaterialItems(input.m_material) };   // 고른 묶음의 재료
        const std::array<int, Data::MATERIAL_ITEM_COUNT>& amounts{ input.m_material == Data::MaterialKind::MATERIAL_ACCESSORY ? reward->m_accessoryMaterials : reward->m_equipmentMaterials };  // 고른 묶음의 수량
        for (std::size_t index{}; index < items.size() && index < amounts.size(); ++index) AddItem(total, items[index], amounts[index]);  // 재료마다
        return total;                                                                // 캐릭터 한 명 몫
    }

    RewardTotal CalculateWeeklyTotal(std::span<const CharacterInput> inputs) noexcept  // 주간 보상 원정대 총합
    {
        RewardTotal total;                                                               // 빈 합계
        for (const CharacterInput& input : inputs) AddTotal(total, CalculateWeekly(input));  // 캐릭터마다 더함
        return total;                                                                    // 원정대 합
    }

    RewardTotal CalculateFirstClear(int stage) noexcept  // 캐릭터 한 명의 1 ~ stage 최초 완료 누적 (15보다 크면 15까지)
    {
        RewardTotal total;                                                               // 빈 합계
        const int lastStage{ ClampStage(stage) };                                        // 0 ~ 15
        for (int current{ Data::MIN_STAGE }; current <= lastStage; ++current)            // 건너뛴 단계도 포함해 1단계부터
        {
            for (const Data::ItemAmount& reward : Data::GetFirstClearReward(current)) AddItem(total, reward.m_item, reward.m_amount);  // 그 단계 보상
        }
        return total;                                                                    // 누적
    }

    RewardTotal CalculateFirstClearTotal(std::span<const CharacterInput> inputs) noexcept  // 최초 완료 보상 원정대 총합 (택1 재료와 상관없음)
    {
        RewardTotal total;                                                                           // 빈 합계
        for (const CharacterInput& input : inputs) AddTotal(total, CalculateFirstClear(input.m_stage));  // 캐릭터마다 누적을 더함
        return total;                                                                                // 원정대 합
    }
}
