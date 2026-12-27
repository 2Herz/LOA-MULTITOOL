export module LostArkMultiTool.Models.FrontierRewardData;  // 가디언 프론티어 보상표 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기

// 가디언 프론티어 보상표 (주간 보상 · 최초 완료 보상)
// 출처: Verify/patch/2026-12-23/2부_가이드_정리.md 4-9절, 캡처 reward_tables/frontier_weekly.png · frontier_first_clear.png
export namespace LostArkMultiTool::Models::FrontierRewardData  // 프론티어 보상 데이터 네임스페이스 내보내기 시작
{
    // ===== 단계 범위 =====
    inline constexpr int NO_STAGE{ 0 };    // 하지 않음 (보상 없음)
    inline constexpr int MIN_STAGE{ 1 };   // 보상이 있는 첫 단계
    inline constexpr int MAX_STAGE{ 15 };  // 마지막 단계

    // 보상 품목 (화면에 보이는 순서)
    enum class RewardItem : std::size_t   // 보상 품목
    {
        ITEM_GEM,               // 1레벨 광휘의 보석
        ITEM_DESTRUCTION,       // 생명의 파괴석
        ITEM_GUARDIAN,          // 생명의 수호석
        ITEM_WEAPON_TUNING,     // 고대 무기 조율석
        ITEM_ARMOR_TUNING,      // 고대 방어구 조율석
        ITEM_RELIC_CORE,        // 보구 마력핵
        ITEM_ACCESSORY_CORE,    // 장신구 마력핵
        ITEM_RELIC_TUNING,      // 고대 보구 조율석
        ITEM_ACCESSORY_TUNING,  // 고대 장신구 조율석
        ITEM_BOUND_GOLD,        // 귀속 골드
        ITEM_SILVER,            // 실링
        ITEM_FUSION,            // 루멘테르 융화 재료
        ITEM_GROWTH_ELIXIR,     // 성장의 비약
        ITEM_EPIC_ELIXIR,       // 영웅 각성의 비약
        ITEM_LEGENDARY_ELIXIR,  // 전설 각성의 비약
        ITEM_ENGRAVING_BOOK,    // 각인 비법서
        ITEM_EPIC_GEM_BOX,      // 영웅 젬 선택 상자
        ITEM_FIXED_GEM_BOX,     // 고정형 영웅 젬 선택 상자
        ITEM_COUNT              // 품목 수 (배열 크기용)
    };
    inline constexpr std::size_t REWARD_ITEM_COUNT{ static_cast<std::size_t>(RewardItem::ITEM_COUNT) };  // 품목 수

    // 장비 · 장신구 등급 (낮은 순)
    enum class EquipmentGrade : std::size_t   // 장비 · 장신구 등급
    {
        GRADE_RARE,       // 희귀 1700
        GRADE_EPIC,       // 영웅 1725
        GRADE_LEGENDARY,  // 전설 1750
        GRADE_RELIC,      // 유물 1775
        GRADE_ANCIENT,    // 고대 1800
        GRADE_COUNT       // 등급 수 (배열 크기용)
    };
    inline constexpr std::size_t EQUIPMENT_GRADE_COUNT{ static_cast<std::size_t>(EquipmentGrade::GRADE_COUNT) };  // 등급 수

    // 택1 재료 묶음
    enum class MaterialKind : std::size_t   // 택1 재료 묶음
    {
        MATERIAL_EQUIPMENT,  // 장비 재료 (파괴석 · 수호석 · 무기 · 방어구 조율석)
        MATERIAL_ACCESSORY,  // 장신구 재료 (보구 · 장신구 마력핵 · 보구 · 장신구 조율석)
        MATERIAL_COUNT       // 묶음 수 (배열 크기용)
    };
    inline constexpr std::size_t MATERIAL_KIND_COUNT{ static_cast<std::size_t>(MaterialKind::MATERIAL_COUNT) };  // 묶음 수
    inline constexpr std::size_t MATERIAL_ITEM_COUNT{ 4 };  // 묶음 하나에 든 재료 종류 수

    // 품목 하나와 수량
    struct ItemAmount   // 품목 하나와 수량
    {
        RewardItem m_item{ RewardItem::ITEM_GEM };  // 품목
        int m_amount{};                             // 수량
    };

    // 한 단계의 주간 보상
    struct WeeklyReward   // 주간 보상 한 단계
    {
        int m_gemCount{};                                                         // 1레벨 광휘의 보석 수
        EquipmentGrade m_grade{ EquipmentGrade::GRADE_RARE };                     // 장비 · 장신구 1개의 등급
        std::array<int, MATERIAL_ITEM_COUNT> m_equipmentMaterials{};              // 장비 재료 수량 (GetMaterialItems 순서)
        std::array<int, MATERIAL_ITEM_COUNT> m_accessoryMaterials{};              // 장신구 재료 수량 (GetMaterialItems 순서)
    };

    // ===== 보상표 =====
    [[nodiscard]] const WeeklyReward* FindWeeklyReward(int stage) noexcept;                       // 단계의 주간 보상 (1 ~ 15 밖이면 nullptr)
    [[nodiscard]] std::span<const ItemAmount> GetFirstClearReward(int stage) noexcept;            // 그 단계 하나의 최초 완료 보상 (1 ~ 15 밖이면 빈 목록)
    [[nodiscard]] std::span<const RewardItem> GetMaterialItems(MaterialKind kind) noexcept;       // 묶음에 든 재료 4종 (범위 밖이면 빈 목록)

    // ===== 이름 (UTF-8) =====
    [[nodiscard]] std::string_view GetItemName(RewardItem item) noexcept;             // 품목 전체 이름 (범위 밖 빈 글자)
    [[nodiscard]] std::string_view GetItemShortName(RewardItem item) noexcept;        // 좁은 표 칸용 짧은 이름 (따로 없으면 전체 이름)
    [[nodiscard]] std::string_view GetGradeName(EquipmentGrade grade) noexcept;       // 등급 이름 ("고대", 범위 밖 빈 글자)
    [[nodiscard]] int GetGradeItemLevel(EquipmentGrade grade) noexcept;               // 등급의 아이템 레벨 (1800, 범위 밖 0)

    // ===== 저장 키 =====
    [[nodiscard]] std::string_view GetMaterialKey(MaterialKind kind) noexcept;                    // 저장 키 ("EQUIPMENT" · "ACCESSORY")
    [[nodiscard]] std::optional<MaterialKind> ParseMaterialKey(std::string_view key) noexcept;    // 저장 키 → 묶음 (모르면 nullopt)
}
