module LostArkMultiTool.Models.RefineData;

import std;

namespace LostArkMultiTool::Models::RefineData
{
    namespace
    {
        // ===== 재료 정보 (RefineMaterial 순서, 이름은 거래소 실측 이름 그대로 · 모두 묶음 1개 단위) =====
        constexpr std::array<MaterialInfo, MATERIAL_COUNT> MATERIAL_INFOS{
            MaterialInfo{ "골드", "", "" },                                           // 골드 (조회 · 불러오기 없음)
            MaterialInfo{ "생명의 파괴석", "생명의 파괴석", "LifeDest" },              // 무기 슬롯 재료 (ID 66420011)
            MaterialInfo{ "생명의 수호석", "생명의 수호석", "LifeGuard" },             // 방어구 슬롯 재료 (ID 66420012)
            MaterialInfo{ "루멘테르 융화 재료", "루멘테르 융화 재료", "LifeFusion" },  // 공통 재료 (ID 66420015)
            MaterialInfo{ "위대한 불씨", "위대한 불씨", "Ember" },                     // 무기 선택 재료 (ID 66420013)
            MaterialInfo{ "위대한 바늘", "위대한 바늘", "Needle" }                     // 방어구 선택 재료 (ID 66420014)
        };

        // ===== 확률 구간 (정재 제보 2026-12-23, 만분율, 실패해도 확률 증가 없음) =====
        constexpr int RATE_30_PERCENT{ 3'000 };   // 30%
        constexpr int RATE_20_PERCENT{ 2'000 };   // 20%
        constexpr int RATE_10_PERCENT{ 1'000 };   // 10%
        constexpr int RATE_8_PERCENT{ 800 };      // 8%
        constexpr int RATE_6_PERCENT{ 600 };      // 6%
        constexpr int RATE_3_PERCENT{ 300 };      // 3%
        constexpr int RATE_1_5_PERCENT{ 150 };    // 1.5%

        constexpr std::array<ProbabilityBand, BAND_COUNT> BANDS{
            ProbabilityBand{ 0, 4, RATE_30_PERCENT },     // 0 → 1 ~ 4 → 5
            ProbabilityBand{ 5, 10, RATE_20_PERCENT },    // 5 → 6 ~ 10 → 11
            ProbabilityBand{ 11, 12, RATE_10_PERCENT },   // 11 → 12 ~ 12 → 13
            ProbabilityBand{ 13, 15, RATE_8_PERCENT },    // 13 → 14 ~ 15 → 16
            ProbabilityBand{ 16, 18, RATE_6_PERCENT },    // 16 → 17 ~ 18 → 19
            ProbabilityBand{ 19, 21, RATE_3_PERCENT },    // 19 → 20 ~ 21 → 22
            ProbabilityBand{ 22, 24, RATE_1_5_PERCENT }   // 22 → 23 ~ 24 → 25
        };
    }

    // 재료 정보 (경계 검사)
    const MaterialInfo& GetMaterialInfo(RefineMaterial material)
    {
        return MATERIAL_INFOS.at(ToIndex(material));   // 범위 밖이면 std::out_of_range
    }

    // 구간 수
    std::size_t GetBandCount() noexcept
    {
        return BANDS.size();   // 7구간
    }

    // 구간 하나 (경계 검사)
    const ProbabilityBand& GetBand(std::size_t bandIndex)
    {
        return BANDS.at(bandIndex);   // 범위 밖이면 std::out_of_range
    }

    // 시작 단계 → 구간 번호
    std::optional<std::size_t> FindBandIndex(int fromStage) noexcept
    {
        for (std::size_t index{}; index < BANDS.size(); ++index)   // 구간을 차례로
        {
            if (fromStage >= BANDS[index].m_firstFrom && fromStage <= BANDS[index].m_lastFrom) return index;   // 구간 안이면 그 번호
        }
        return std::nullopt;   // 0 ~ 24 밖
    }

    // 성공 확률 (선택 재료면 2배, 100%를 넘지 않음)
    int GetSuccessRate(int fromStage, bool useSupport) noexcept
    {
        const std::optional<std::size_t> bandIndex{ FindBandIndex(fromStage) };   // 구간 찾기
        if (!bandIndex.has_value()) return 0;   // 범위 밖은 0
        const int baseRate{ BANDS[*bandIndex].m_baseRate };   // 기본 확률
        return std::min(useSupport ? baseRate * SUPPORT_RATE_MULTIPLIER : baseRate, RATE_SCALE);   // 선택 재료 반영 · 최대 100%
    }

    // 실패 1회에 쌓이는 장인의 기운
    int GetArtisanGain(int successRate) noexcept
    {
        return successRate * ARTISAN_ENERGY_GAIN_NUMERATOR / ARTISAN_ENERGY_GAIN_DENOMINATOR;   // 성공 확률 × 누적 비율
    }

    // 종류 → 강화석
    RefineMaterial GetStoneMaterial(EquipmentKind kind) noexcept
    {
        return kind == EquipmentKind::KIND_WEAPON ? RefineMaterial::MATERIAL_LIFE_DESTRUCTION : RefineMaterial::MATERIAL_LIFE_GUARDIAN;   // 무기 = 파괴석, 방어구 = 수호석
    }

    // 종류 → 선택 재료
    RefineMaterial GetSupportMaterial(EquipmentKind kind) noexcept
    {
        return kind == EquipmentKind::KIND_WEAPON ? RefineMaterial::MATERIAL_GREAT_EMBER : RefineMaterial::MATERIAL_GREAT_NEEDLE;   // 무기 = 불씨, 방어구 = 바늘
    }

    // 종류 → 1회 시도 선택 재료 수
    int GetSupportCount(EquipmentKind kind) noexcept
    {
        return kind == EquipmentKind::KIND_WEAPON ? SUPPORT_EMBER_COUNT : SUPPORT_NEEDLE_COUNT;   // 불씨 25 · 바늘 20
    }

    // 단계 범위 확인
    bool IsValidStage(int stage) noexcept
    {
        return stage >= MIN_STAGE && stage <= MAX_STAGE;   // 0 ~ 25
    }
}
