module LostArkMultiTool.Models.RefineData;

import std;

namespace LostArkMultiTool::Models::RefineData
{
    namespace
    {
        // ===== 재료 정보 (RefineMaterial 순서, 이름은 거래소 실측 이름 그대로 · 모두 묶음 1개 단위) =====
        constexpr std::array<MaterialInfo, MATERIAL_COUNT> MATERIAL_INFOS{
            MaterialInfo{ "골드", "", "" },                                           // 골드 (조회 · 불러오기 없음)
            MaterialInfo{ "생명의 파괴석", "생명의 파괴석", "LifeDest" },              // 무기 · 완갑 슬롯 재료 (ID 66420011)
            MaterialInfo{ "생명의 수호석", "생명의 수호석", "LifeGuard" },             // 방어구 슬롯 재료 (ID 66420012)
            MaterialInfo{ "루멘테르 융화 재료", "루멘테르 융화 재료", "LifeFusion" },  // 공통 재료 (ID 66420015)
            MaterialInfo{ "위대한 불씨", "위대한 불씨", "Ember" },                     // 무기 · 완갑 선택 재료 (ID 66420013)
            MaterialInfo{ "위대한 바늘", "위대한 바늘", "Needle" }                     // 방어구 선택 재료 (ID 66420014)
        };

        // ===== 단계별 1회 시도 정보 (EquipmentKind 순서) =====
        // 출처: 20 → 21단계는 게임 화면 확인, 나머지는 공개 수치표 (공식 발표 아님)
        // 한 줄 = { 기본 확률(만분율), 골드, 파괴석 · 수호석, 루멘테르 융화 재료, 선택 재료 전량 }, 실패해도 확률은 오르지 않음
        constexpr std::array<std::array<StageInfo, STAGE_COUNT>, KIND_COUNT> STAGE_INFOS{ {   // [종류][시작 단계] 표 시작
            // 방어구 (수호석 · 바늘)
            std::array<StageInfo, STAGE_COUNT>{ {   // 방어구 25단계
                { 3'000, 1'747, 254, 2, 20 },           // 0 → 1
                { 3'000, 1'839, 268, 3, 20 },           // 1 → 2
                { 3'000, 1'936, 283, 4, 20 },           // 2 → 3
                { 3'000, 2'038, 298, 5, 20 },           // 3 → 4
                { 3'000, 2'146, 314, 6, 20 },           // 4 → 5
                { 2'000, 2'259, 331, 7, 20 },           // 5 → 6
                { 2'000, 2'378, 349, 8, 20 },           // 6 → 7
                { 2'000, 2'504, 368, 9, 20 },           // 7 → 8
                { 2'000, 2'636, 388, 10, 20 },          // 8 → 9
                { 2'000, 2'775, 409, 11, 20 },          // 9 → 10
                { 2'000, 2'922, 431, 12, 25 },          // 10 → 11
                { 1'000, 3'076, 454, 13, 25 },          // 11 → 12
                { 1'000, 3'389, 502, 15, 25 },          // 12 → 13
                { 800, 3'579, 520, 15, 25 },            // 13 → 14
                { 800, 3'943, 574, 18, 25 },            // 14 → 15
                { 800, 4'247, 616, 19, 25 },            // 15 → 16
                { 600, 4'433, 636, 19, 30 },            // 16 → 17
                { 600, 4'783, 684, 22, 30 },            // 17 → 18
                { 600, 5'170, 718, 23, 30 },            // 18 → 19
                { 300, 5'170, 746, 23, 30 },            // 19 → 20
                { 300, 5'551, 774, 25, 30 },            // 20 → 21
                { 200, 5'778, 794, 26, 40 },            // 21 → 22
                { 200, 6'096, 842, 27, 40 },            // 22 → 23
                { 100, 6'287, 854, 28, 50 },            // 23 → 24
                { 100, 6'597, 900, 30, 50 } } },        // 24 → 25
            // 무기 (파괴석 · 불씨)
            std::array<StageInfo, STAGE_COUNT>{ {   // 무기 25단계
                { 3'000, 2'888, 273, 10, 20 },          // 0 → 1
                { 3'000, 3'040, 288, 11, 20 },          // 1 → 2
                { 3'000, 3'201, 304, 12, 20 },          // 2 → 3
                { 3'000, 3'370, 320, 13, 20 },          // 3 → 4
                { 3'000, 3'548, 337, 14, 20 },          // 4 → 5
                { 2'000, 3'735, 355, 15, 20 },          // 5 → 6
                { 2'000, 3'932, 374, 16, 20 },          // 6 → 7
                { 2'000, 4'139, 394, 17, 20 },          // 7 → 8
                { 2'000, 4'357, 415, 18, 20 },          // 8 → 9
                { 2'000, 4'587, 437, 19, 20 },          // 9 → 10
                { 2'000, 4'829, 461, 20, 25 },          // 10 → 11
                { 1'000, 5'084, 486, 22, 25 },          // 11 → 12
                { 1'000, 5'649, 542, 26, 25 },          // 12 → 13
                { 800, 6'006, 574, 27, 25 },            // 13 → 14
                { 800, 6'552, 626, 30, 25 },            // 14 → 15
                { 800, 7'099, 678, 32, 25 },            // 15 → 16
                { 600, 7'466, 710, 33, 30 },            // 16 → 17
                { 600, 8'049, 766, 37, 30 },            // 17 → 18
                { 600, 8'632, 816, 39, 30 },            // 18 → 19
                { 300, 8'653, 822, 40, 30 },            // 19 → 20
                { 300, 9'252, 874, 42, 30 },            // 20 → 21
                { 200, 9'595, 902, 44, 40 },            // 21 → 22
                { 200, 10'178, 958, 46, 40 },           // 22 → 23
                { 100, 10'462, 982, 48, 50 },           // 23 → 24
                { 100, 11'029, 1'036, 51, 50 } } },     // 24 → 25
            // 완갑 (파괴석 · 불씨, 확률표가 따로 있음)
            std::array<StageInfo, STAGE_COUNT>{ {   // 완갑 25단계
                { 3'000, 7'885, 502, 33, 30 },          // 0 → 1
                { 3'000, 8'189, 516, 34, 30 },          // 1 → 2
                { 3'000, 8'507, 532, 36, 30 },          // 2 → 3
                { 3'000, 8'841, 546, 37, 30 },          // 3 → 4
                { 3'000, 8'981, 562, 38, 30 },          // 4 → 5
                { 2'000, 8'981, 528, 38, 40 },          // 5 → 6
                { 2'000, 9'337, 548, 39, 40 },          // 6 → 7
                { 2'000, 9'604, 566, 40, 40 },          // 7 → 8
                { 2'000, 9'604, 584, 40, 40 },          // 8 → 9
                { 2'000, 9'604, 614, 40, 40 },          // 9 → 10
                { 1'000, 9'604, 534, 40, 40 },          // 10 → 11
                { 1'000, 9'981, 552, 41, 40 },          // 11 → 12
                { 1'000, 10'370, 574, 42, 40 },         // 12 → 13
                { 1'000, 10'785, 596, 45, 40 },         // 13 → 14
                { 1'000, 10'826, 620, 46, 40 },         // 14 → 15
                { 600, 10'826, 580, 46, 50 },           // 15 → 16
                { 600, 11'257, 602, 48, 50 },           // 16 → 17
                { 600, 11'701, 624, 51, 50 },           // 17 → 18
                { 600, 12'167, 648, 53, 50 },           // 18 → 19
                { 600, 12'267, 672, 54, 50 },           // 19 → 20
                { 300, 12'267, 630, 54, 50 },           // 20 → 21
                { 300, 12'757, 652, 57, 50 },           // 21 → 22
                { 300, 13'258, 676, 60, 50 },           // 22 → 23
                { 300, 13'780, 700, 64, 50 },           // 23 → 24
                { 300, 14'325, 726, 67, 50 } } }        // 24 → 25
        } };   // 표 끝
    }

    // 재료 정보 (경계 검사)
    const MaterialInfo& GetMaterialInfo(RefineMaterial material)
    {
        return MATERIAL_INFOS.at(ToIndex(material));   // 범위 밖이면 std::out_of_range
    }

    // 종류 · 시작 단계 → 1회 시도 정보
    std::optional<StageInfo> FindStageInfo(EquipmentKind kind, int fromStage) noexcept   // 0 ~ 24 밖이면 nullopt
    {
        const std::size_t kindIndex{ ToKindIndex(kind) };   // 종류 번호
        if (kindIndex >= KIND_COUNT || fromStage < MIN_STAGE || fromStage >= MAX_STAGE) return std::nullopt;   // 경계 검사 (0 ~ 24만)
        return STAGE_INFOS[kindIndex][ToStageIndex(fromStage)];   // 표의 한 줄
    }

    // 성공 확률 (선택 재료면 2배, 100%를 넘지 않음)
    int GetSuccessRate(EquipmentKind kind, int fromStage, bool useSupport) noexcept   // 만분율로 돌려줌
    {
        const std::optional<StageInfo> info{ FindStageInfo(kind, fromStage) };   // 단계 정보
        if (!info.has_value()) return 0;   // 범위 밖은 0
        return std::min(useSupport ? info->m_baseRate * SUPPORT_RATE_MULTIPLIER : info->m_baseRate, RATE_SCALE);   // 선택 재료 반영 · 최대 100%
    }

    // 실패 1회에 쌓이는 장인의 기운
    int GetArtisanGain(int successRate) noexcept
    {
        return successRate * ARTISAN_ENERGY_GAIN_NUMERATOR;   // 분모는 ARTISAN_ENERGY_FULL에 곱해 둠 → 나눗셈 없이 정확 (3% = 139'500 / 10'000'000)
    }

    // 종류 → 강화석
    RefineMaterial GetStoneMaterial(EquipmentKind kind) noexcept
    {
        return kind == EquipmentKind::KIND_ARMOR ? RefineMaterial::MATERIAL_LIFE_GUARDIAN : RefineMaterial::MATERIAL_LIFE_DESTRUCTION;   // 방어구 = 수호석, 무기 · 완갑 = 파괴석
    }

    // 종류 → 선택 재료
    RefineMaterial GetSupportMaterial(EquipmentKind kind) noexcept
    {
        return kind == EquipmentKind::KIND_ARMOR ? RefineMaterial::MATERIAL_GREAT_NEEDLE : RefineMaterial::MATERIAL_GREAT_EMBER;   // 방어구 = 바늘, 무기 · 완갑 = 불씨
    }

    // 종류 · 시작 단계 → 1회 시도 선택 재료 전량
    int GetSupportCount(EquipmentKind kind, int fromStage) noexcept   // 불씨 · 바늘 수
    {
        const std::optional<StageInfo> info{ FindStageInfo(kind, fromStage) };   // 단계 정보
        return info.has_value() ? info->m_supportCount : 0;   // 범위 밖은 0
    }

    // 단계 범위 확인
    bool IsValidStage(int stage) noexcept
    {
        return stage >= MIN_STAGE && stage <= MAX_STAGE;   // 0 ~ 25
    }
}
