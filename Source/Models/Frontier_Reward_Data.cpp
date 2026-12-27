module LostArkMultiTool.Models.FrontierRewardData;  // 가디언 프론티어 보상표 모듈 구현 파일

import std;  // 표준 라이브러리 모듈 가져오기

namespace LostArkMultiTool::Models::FrontierRewardData  // 프론티어 보상 데이터 네임스페이스 시작
{
    namespace  // 파일 내부 전용 표 영역 시작
    {
        using enum RewardItem;      // 품목 이름 짧게 쓰기
        using enum EquipmentGrade;  // 등급 이름 짧게 쓰기

        // 주간 보상표: { 보석, 등급, { 파괴석, 수호석, 무기 조율석, 방어구 조율석 }, { 보구 마력핵, 장신구 마력핵, 보구 조율석, 장신구 조율석 } }
        constexpr std::array<WeeklyReward, MAX_STAGE> WEEKLY_REWARDS{ {  // 0번 = 1단계
            { 41, GRADE_RARE, { 51, 153, 0, 0 }, { 7, 21, 0, 0 } },          // 1단계
            { 45, GRADE_RARE, { 60, 180, 0, 0 }, { 8, 24, 0, 0 } },          // 2단계
            { 50, GRADE_RARE, { 69, 207, 0, 0 }, { 9, 27, 0, 0 } },          // 3단계
            { 70, GRADE_EPIC, { 78, 234, 0, 0 }, { 10, 30, 0, 0 } },         // 4단계
            { 87, GRADE_EPIC, { 87, 261, 3, 9 }, { 11, 33, 3, 9 } },         // 5단계
            { 100, GRADE_LEGENDARY, { 96, 288, 3, 9 }, { 11, 33, 3, 9 } },   // 6단계
            { 108, GRADE_LEGENDARY, { 105, 315, 3, 9 }, { 12, 36, 3, 9 } },  // 7단계
            { 116, GRADE_LEGENDARY, { 114, 342, 4, 12 }, { 13, 39, 4, 12 } },  // 8단계
            { 125, GRADE_RELIC, { 123, 369, 4, 12 }, { 15, 45, 4, 12 } },    // 9단계
            { 133, GRADE_RELIC, { 132, 396, 4, 12 }, { 16, 48, 4, 12 } },    // 10단계
            { 141, GRADE_ANCIENT, { 141, 423, 4, 12 }, { 17, 51, 4, 12 } },  // 11단계
            { 149, GRADE_ANCIENT, { 150, 450, 4, 12 }, { 18, 54, 4, 12 } },  // 12단계
            { 158, GRADE_ANCIENT, { 159, 477, 5, 15 }, { 20, 60, 5, 15 } },  // 13단계
            { 166, GRADE_ANCIENT, { 168, 504, 6, 18 }, { 22, 66, 6, 18 } },  // 14단계
            { 208, GRADE_ANCIENT, { 211, 633, 7, 21 }, { 28, 84, 7, 21 } }   // 15단계
        } };

        // 최초 완료 보상 (단계마다 그 단계에서 새로 받는 것만, 가디언 1종 기준)
        constexpr std::array FIRST_CLEAR_1{ ItemAmount{ ITEM_SILVER, 500'000 }, ItemAmount{ ITEM_GROWTH_ELIXIR, 300 } };              // 1단계
        constexpr std::array FIRST_CLEAR_2{ ItemAmount{ ITEM_DESTRUCTION, 300 }, ItemAmount{ ITEM_GUARDIAN, 900 } };                  // 2단계
        constexpr std::array FIRST_CLEAR_3{ ItemAmount{ ITEM_SILVER, 1'000'000 }, ItemAmount{ ITEM_ENGRAVING_BOOK, 30 } };            // 3단계
        constexpr std::array FIRST_CLEAR_4{ ItemAmount{ ITEM_GROWTH_ELIXIR, 500 }, ItemAmount{ ITEM_EPIC_ELIXIR, 20 } };              // 4단계
        constexpr std::array FIRST_CLEAR_5{ ItemAmount{ ITEM_WEAPON_TUNING, 5 }, ItemAmount{ ITEM_ARMOR_TUNING, 15 } };               // 5단계
        constexpr std::array FIRST_CLEAR_6{ ItemAmount{ ITEM_BOUND_GOLD, 10'000 }, ItemAmount{ ITEM_GROWTH_ELIXIR, 1'000 } };         // 6단계
        constexpr std::array FIRST_CLEAR_7{ ItemAmount{ ITEM_RELIC_CORE, 100 }, ItemAmount{ ITEM_ACCESSORY_CORE, 300 } };             // 7단계
        constexpr std::array FIRST_CLEAR_8{ ItemAmount{ ITEM_SILVER, 2'000'000 }, ItemAmount{ ITEM_EPIC_GEM_BOX, 3 } };               // 8단계
        constexpr std::array FIRST_CLEAR_9{ ItemAmount{ ITEM_WEAPON_TUNING, 10 }, ItemAmount{ ITEM_ARMOR_TUNING, 30 } };              // 9단계
        constexpr std::array FIRST_CLEAR_10{ ItemAmount{ ITEM_BOUND_GOLD, 50'000 }, ItemAmount{ ITEM_FUSION, 50 } };                  // 10단계
        constexpr std::array FIRST_CLEAR_11{ ItemAmount{ ITEM_ENGRAVING_BOOK, 60 }, ItemAmount{ ITEM_LEGENDARY_ELIXIR, 10 } };        // 11단계
        constexpr std::array FIRST_CLEAR_12{ ItemAmount{ ITEM_SILVER, 3'000'000 }, ItemAmount{ ITEM_DESTRUCTION, 2'000 }, ItemAmount{ ITEM_GUARDIAN, 6'000 } };   // 12단계
        constexpr std::array FIRST_CLEAR_13{ ItemAmount{ ITEM_WEAPON_TUNING, 15 }, ItemAmount{ ITEM_ARMOR_TUNING, 45 } };             // 13단계
        constexpr std::array FIRST_CLEAR_14{ ItemAmount{ ITEM_LEGENDARY_ELIXIR, 30 }, ItemAmount{ ITEM_DESTRUCTION, 3'000 }, ItemAmount{ ITEM_GUARDIAN, 9'000 } };   // 14단계
        constexpr std::array FIRST_CLEAR_15{ ItemAmount{ ITEM_BOUND_GOLD, 100'000 }, ItemAmount{ ITEM_FIXED_GEM_BOX, 3 }, ItemAmount{ ITEM_RELIC_CORE, 300 }, ItemAmount{ ITEM_ACCESSORY_CORE, 900 } };   // 15단계

        // 단계 → 위 목록 (0번 = 1단계)
        constexpr std::array<std::span<const ItemAmount>, MAX_STAGE> FIRST_CLEAR_REWARDS{  // 0번 = 1단계
            FIRST_CLEAR_1, FIRST_CLEAR_2, FIRST_CLEAR_3, FIRST_CLEAR_4, FIRST_CLEAR_5,        // 1 ~ 5단계
            FIRST_CLEAR_6, FIRST_CLEAR_7, FIRST_CLEAR_8, FIRST_CLEAR_9, FIRST_CLEAR_10,       // 6 ~ 10단계
            FIRST_CLEAR_11, FIRST_CLEAR_12, FIRST_CLEAR_13, FIRST_CLEAR_14, FIRST_CLEAR_15    // 11 ~ 15단계
        };

        // 택1 묶음마다 든 재료 (주간 보상표의 재료 칸과 같은 순서)
        constexpr std::array<std::array<RewardItem, MATERIAL_ITEM_COUNT>, MATERIAL_KIND_COUNT> MATERIAL_ITEMS{ {  // MaterialKind 순서
            { ITEM_DESTRUCTION, ITEM_GUARDIAN, ITEM_WEAPON_TUNING, ITEM_ARMOR_TUNING },            // 장비 재료
            { ITEM_RELIC_CORE, ITEM_ACCESSORY_CORE, ITEM_RELIC_TUNING, ITEM_ACCESSORY_TUNING }     // 장신구 재료
        } };

        // 품목 이름 한 벌
        struct ItemNames   // 품목 이름 묶음
        {
            std::string_view m_name;       // 전체 이름
            std::string_view m_shortName;  // 짧은 이름
        };

        // 품목 이름 (RewardItem 순서)
        constexpr std::array<ItemNames, REWARD_ITEM_COUNT> ITEM_NAMES{ {  // RewardItem 순서
            { "1레벨 광휘의 보석", "광휘의 보석" },                      // 보석
            { "생명의 파괴석", "파괴석" },                              // 파괴석
            { "생명의 수호석", "수호석" },                              // 수호석
            { "고대 무기 조율석", "무기 조율석" },                      // 무기 조율석
            { "고대 방어구 조율석", "방어구 조율석" },                  // 방어구 조율석
            { "보구 마력핵", "보구 마력핵" },                           // 보구 마력핵
            { "장신구 마력핵", "장신구 마력핵" },                       // 장신구 마력핵
            { "고대 보구 조율석", "보구 조율석" },                      // 보구 조율석
            { "고대 장신구 조율석", "장신구 조율석" },                  // 장신구 조율석
            { "귀속 골드", "귀속 골드" },                               // 귀속 골드
            { "실링", "실링" },                                         // 실링
            { "루멘테르 융화 재료", "융화 재료" },                      // 융화 재료
            { "성장의 비약", "성장의 비약" },                           // 성장의 비약
            { "영웅 각성의 비약", "영웅 각성의 비약" },                 // 영웅 각성의 비약
            { "전설 각성의 비약", "전설 각성의 비약" },                 // 전설 각성의 비약
            { "각인 비법서", "각인 비법서" },                           // 각인 비법서
            { "영웅 젬 선택 상자", "영웅 젬 상자" },                    // 영웅 젬 선택 상자
            { "고정형 영웅 젬 선택 상자", "고정형 젬 상자" }            // 고정형 영웅 젬 선택 상자
        } };
        static_assert(!ITEM_NAMES.back().m_name.empty(), "품목 이름 수가 품목 수보다 적어요");  // 품목을 늘리고 이름을 빠뜨리면 여기서 걸림

        constexpr std::array<std::string_view, EQUIPMENT_GRADE_COUNT> GRADE_NAMES{ "희귀", "영웅", "전설", "유물", "고대" };  // 등급 이름 (EquipmentGrade 순서)
        constexpr std::array<int, EQUIPMENT_GRADE_COUNT> GRADE_ITEM_LEVELS{ 1700, 1725, 1750, 1775, 1800 };                  // 등급별 아이템 레벨
        constexpr std::array<std::string_view, MATERIAL_KIND_COUNT> MATERIAL_KEYS{ "EQUIPMENT", "ACCESSORY" };               // 저장 키 (MaterialKind 순서)

        // 보상이 있는 단계인지
        [[nodiscard]] constexpr bool IsRewardStage(int stage) noexcept  // 보상이 있는 단계인지
        {
            return stage >= MIN_STAGE && stage <= MAX_STAGE;  // 1 ~ 15
        }
    }

    const WeeklyReward* FindWeeklyReward(int stage) noexcept  // 단계의 주간 보상 (1 ~ 15 밖이면 nullptr)
    {
        return IsRewardStage(stage) ? &WEEKLY_REWARDS[static_cast<std::size_t>(stage - MIN_STAGE)] : nullptr;  // 범위 밖이면 보상 없음
    }

    std::span<const ItemAmount> GetFirstClearReward(int stage) noexcept  // 그 단계 하나의 최초 완료 보상 (1 ~ 15 밖이면 빈 목록)
    {
        if (!IsRewardStage(stage)) return {};                                  // 범위 밖이면 빈 목록
        return FIRST_CLEAR_REWARDS[static_cast<std::size_t>(stage - MIN_STAGE)];  // 그 단계에서 새로 받는 것
    }

    std::span<const RewardItem> GetMaterialItems(MaterialKind kind) noexcept  // 묶음에 든 재료 4종 (범위 밖이면 빈 목록)
    {
        const std::size_t index{ static_cast<std::size_t>(kind) };  // 묶음 번호
        if (index >= MATERIAL_ITEMS.size()) return {};              // 범위 밖
        return MATERIAL_ITEMS[index];                               // 재료 4종
    }

    std::string_view GetItemName(RewardItem item) noexcept  // 품목 전체 이름 (범위 밖 빈 글자)
    {
        const std::size_t index{ static_cast<std::size_t>(item) };                              // 품목 번호
        return index < ITEM_NAMES.size() ? ITEM_NAMES[index].m_name : std::string_view{};       // 범위 밖이면 빈 글자
    }

    std::string_view GetItemShortName(RewardItem item) noexcept  // 좁은 표 칸용 짧은 이름 (따로 없으면 전체 이름)
    {
        const std::size_t index{ static_cast<std::size_t>(item) };                              // 품목 번호
        return index < ITEM_NAMES.size() ? ITEM_NAMES[index].m_shortName : std::string_view{};  // 범위 밖이면 빈 글자
    }

    std::string_view GetGradeName(EquipmentGrade grade) noexcept  // 등급 이름 ("고대", 범위 밖 빈 글자)
    {
        const std::size_t index{ static_cast<std::size_t>(grade) };                             // 등급 번호
        return index < GRADE_NAMES.size() ? GRADE_NAMES[index] : std::string_view{};            // 범위 밖이면 빈 글자
    }

    int GetGradeItemLevel(EquipmentGrade grade) noexcept  // 등급의 아이템 레벨 (1800, 범위 밖 0)
    {
        const std::size_t index{ static_cast<std::size_t>(grade) };                             // 등급 번호
        return index < GRADE_ITEM_LEVELS.size() ? GRADE_ITEM_LEVELS[index] : 0;                 // 범위 밖이면 0
    }

    std::string_view GetMaterialKey(MaterialKind kind) noexcept  // 저장 키 ("EQUIPMENT" · "ACCESSORY")
    {
        const std::size_t index{ static_cast<std::size_t>(kind) };                              // 묶음 번호
        return index < MATERIAL_KEYS.size() ? MATERIAL_KEYS[index] : std::string_view{};        // 범위 밖이면 빈 글자
    }

    std::optional<MaterialKind> ParseMaterialKey(std::string_view key) noexcept  // 저장 키 → 묶음 (모르면 nullopt)
    {
        const auto found{ std::ranges::find(MATERIAL_KEYS, key) };                              // 같은 키 찾기
        if (found == MATERIAL_KEYS.end()) return std::nullopt;                                  // 모르는 키
        return static_cast<MaterialKind>(std::ranges::distance(MATERIAL_KEYS.begin(), found));  // 키 위치 = 묶음 번호
    }
}
