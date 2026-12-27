module LostArkMultiTool.Core.SelfTest.Checks;  // 자체 검사 · 골드당 전투력 순위의 재련 항목

import std;  // 표준 라이브러리
import LostArkMultiTool.Core.SelfTest.Support;  // 검사 공통 도구
import LostArkMultiTool.Core.CombatPhaseModel;  // 2부 상대 모델
import LostArkMultiTool.Models.CombatPhaseData;  // 증폭력 표 · 등급 이름
import LostArkMultiTool.Models.CharacterArmory;  // 축소본 해석 결과
import LostArkMultiTool.Models.RefineData;  // 재련 재료 번호
import LostArkMultiTool.Models.RefinePlan;  // 재련 슬롯
import LostArkMultiTool.Services.ArmoryParser;  // 실제 앱 해석기
import LostArkMultiTool.Services.CombatEfficiency;  // 골드당 순위
import LostArkMultiTool.Views.CombatSimulatorDisplay;  // 순위 화면 행
import LostArkMultiTool.Views.CombatSimulatorView;  // 순위 행 모양

namespace LostArkMultiTool::Core::SelfTest  // 자체 검사 네임스페이스
{
    namespace  // 이 파일에서만 쓰는 상수 · 도우미
    {
        namespace EfficiencyData = Models::CombatPhaseData;   // 2부 수치 데이터
        constexpr int TEST_STAGE{ 20 };                       // 시험 재련 단계
        constexpr double STONE_PRICE{ 71.0 };                 // 파괴석 시세
        constexpr double FUSION_PRICE{ 216.0 };               // 루멘테르 시세
        constexpr double EMBER_PRICE{ 373.0 };                // 불씨 시세
        constexpr double GOLD_TOLERANCE{ 1.0 };               // 골드 비교 오차 (정수로 반올림한 기대값)
        constexpr std::array<std::string_view, 6> ARMOR_TYPES{ "투구", "견갑", "상의", "장갑", "하의", "허리띠" };   // 방어구 6부위

        // 재련 부위 하나
        [[nodiscard]] Core::PhaseRefinePart MakeRefinePart(std::string_view type, int stage)   // 시험 부위
        {
            Core::PhaseRefinePart part;                                  // 빈 부위
            part.m_type = type;                                          // 장비 Type
            part.m_group = *EfficiencyData::FindRefineGroup(type);       // 증폭력 묶음
            part.m_stage = stage;                                        // 단계
            part.m_amplify = EfficiencyData::GetAttackAmplify(part.m_group, stage);   // 그 단계의 증폭력
            return part;                                                 // 부위 반환
        }

        // 재료 시세 묶음
        [[nodiscard]] Services::EfficiencyPrices MakeWeaponPrices(double stone, double ember)   // 무기 시세
        {
            using Material = Models::RefineData::RefineMaterial;   // 재료 이름 줄임
            Services::EfficiencyPrices prices;                     // 시세
            prices.m_refinePrices.m_prices[Models::RefineData::ToIndex(Material::MATERIAL_LIFE_DESTRUCTION)] = stone;          // 파괴석
            prices.m_refinePrices.m_prices[Models::RefineData::ToIndex(Material::MATERIAL_LUMENTER_FUSION)] = FUSION_PRICE;    // 루멘테르
            prices.m_refinePrices.m_prices[Models::RefineData::ToIndex(Material::MATERIAL_GREAT_EMBER)] = ember;               // 불씨
            return prices;                                         // 시세 반환
        }

        // 재련 항목만 고르기
        [[nodiscard]] std::vector<Services::EfficiencyItem> PickRefine(std::vector<Services::EfficiencyItem> items)   // 재련 항목
        {
            std::erase_if(items, [](const Services::EfficiencyItem& item) { return item.m_kind != Services::EfficiencyKind::EFFICIENCY_REFINE; });   // 다른 종류 제거
            return items;   // 남은 항목
        }
    }

    // ===== 골드당 순위의 재련 항목 =====
    void CheckRefineEfficiency(Reporter& reporter, const std::filesystem::path& reportPath)   // 재련 순위 검사
    {
        // 무기 20 → 21: 1회 = 9252 + 874 × 71 + 42 × 216 = 80,378 G
        //   불씨 없음 3% → 기대 29.7258회 = 2,389,297 G / 불씨 30개 6% → (80,378 + 30 × 373) × 14.9779 = 1,371,493 G
        constexpr double SUPPORT_GOLD{ 1'371'493.0 };     // 불씨 씀
        constexpr double PLAIN_GOLD{ 2'389'297.0 };       // 불씨 안 씀
        Core::PhaseCombatState weapon;                    // 무기만 있는 상태
        weapon.m_refineParts.push_back(MakeRefinePart("무기", TEST_STAGE));   // 무기 20단계
        const auto build{ [](const Core::PhaseCombatState& state, const Services::EfficiencyPrices& prices) { return PickRefine(Services::BuildEfficiencyItems(state, {}, prices)); } };   // 재련 순위

        const std::vector<Services::EfficiencyItem> cheap{ build(weapon, MakeWeaponPrices(STONE_PRICE, EMBER_PRICE)) };   // 모든 시세
        const double cheapGold{ cheap.size() == 1 ? cheap[0].m_gold.value_or(0.0) : 0.0 };   // 골드
        reporter.Check(cheap.size() == 1 && cheap[0].m_from == TEST_STAGE && cheap[0].m_to == TEST_STAGE + 1 && cheap[0].m_isSupportUsed && std::abs(cheapGold - SUPPORT_GOLD) < GOLD_TOLERANCE,   // 단계 · 불씨 · 골드
            "골드당 순위 · 재련 무기 20 → 21 = 1,371,493 G (불씨 씀)", std::format("{}개 · {:.1f} G", cheap.size(), cheapGold));   // 결과

        const std::vector<Services::EfficiencyItem> plain{ build(weapon, MakeWeaponPrices(STONE_PRICE, 0.0)) };   // 불씨 시세 없음
        const double plainGold{ plain.size() == 1 ? plain[0].m_gold.value_or(0.0) : 0.0 };   // 골드
        reporter.Check(plain.size() == 1 && !plain[0].m_isSupportUsed && std::abs(plainGold - PLAIN_GOLD) < GOLD_TOLERANCE,   // 불씨 안 씀
            "골드당 순위 · 재련 · 불씨 시세 0이면 2,389,297 G (안 씀)", std::format("{:.1f} G", plainGold));   // 결과

        const std::vector<Services::EfficiencyItem> unknown{ build(weapon, MakeWeaponPrices(0.0, EMBER_PRICE)) };   // 파괴석 시세 없음
        reporter.Check(unknown.size() == 1 && !unknown[0].m_gold.has_value() && unknown[0].m_priceState == Services::EfficiencyPriceState::PRICE_UNKNOWN,   // 골드 없음
            "골드당 순위 · 재련 · 파괴석 시세 0이면 시세 없음");   // 결과

        // 최고 단계 · 에스더
        Core::PhaseCombatState top;                       // 25단계 무기
        top.m_refineParts.push_back(MakeRefinePart("무기", EfficiencyData::MAX_REFINE_STAGE));   // 25단계
        Core::PhaseCombatState esther{ weapon };          // 에스더 무기
        Core::PhasePolishPart estherPart;                 // 등급을 알려 주는 연마 부위
        estherPart.m_type = "무기";                       // 무기
        estherPart.m_gradeName = EfficiencyData::ESTHER_GRADE_NAME;   // 에스더
        esther.m_polishParts.push_back(estherPart);       // 부위 추가
        const Services::EfficiencyPrices allPrices{ MakeWeaponPrices(STONE_PRICE, EMBER_PRICE) };   // 시세
        reporter.Check(build(top, allPrices).empty() && build(esther, allPrices).empty(), "골드당 순위 · 재련 · 25단계 · 에스더 무기는 항목 없음");   // 결과

        // 방어구 6개: 단계가 같으면 한 줄, 하나만 다르면 두 줄
        Core::PhaseCombatState armor;                     // 방어구 6부위
        for (const std::string_view type : ARMOR_TYPES) armor.m_refineParts.push_back(MakeRefinePart(type, TEST_STAGE));   // 모두 20단계
        const std::vector<Services::EfficiencyItem> grouped{ build(armor, allPrices) };   // 순위
        reporter.Check(grouped.size() == 1 && grouped[0].m_count == ARMOR_TYPES.size() && grouped[0].m_slotName == ARMOR_TYPES.front(),   // 개수 · 첫 부위
            "골드당 순위 · 재련 · 방어구 6개가 20단계면 한 줄 ×6", std::format("{}줄 · ×{}", grouped.size(), grouped.empty() ? 0 : grouped[0].m_count));   // 결과
        Core::PhaseCombatState mixed{ armor };            // 하나만 21단계
        mixed.m_refineParts.back() = MakeRefinePart(ARMOR_TYPES.back(), TEST_STAGE + 1);   // 허리띠 21
        const std::vector<Services::EfficiencyItem> split{ build(mixed, allPrices) };   // 순위
        const auto five{ std::ranges::find(split, ARMOR_TYPES.size() - 1, &Services::EfficiencyItem::m_count) };   // ×5 줄
        const auto one{ std::ranges::find(split, std::size_t{ 1 }, &Services::EfficiencyItem::m_count) };          // 1개 줄
        reporter.Check(split.size() == 2 && five != split.end() && five->m_from == TEST_STAGE && one != split.end() && one->m_from == TEST_STAGE + 1,   // ×5 · 1개
            "골드당 순위 · 재련 · 하나만 21단계면 ×5 줄과 1개 줄", std::format("{}줄", split.size()));   // 결과

        // 화면 이름: 묶은 방어구
        const std::vector<Views::CombatEfficiencyRow> shown{ Views::BuildEfficiencyRows(grouped) };   // 화면 행
        const std::wstring expectedName{ !grouped.empty() && grouped[0].m_isSupportUsed ? L"방어구 재련 20 → 21 ×6 바늘" : L"방어구 재련 20 → 21 ×6" };   // 기대 이름
        reporter.Check(shown.size() == 1 && shown[0].m_name == expectedName, "골드당 순위 · 재련 · 묶은 방어구 이름 \"방어구 재련 20 → 21 ×6\"");   // 결과

        // 보석 · 위상 · 옵션과 섞여도 1%당 골드 순
        const std::optional<std::filesystem::path> fixture{ SecondUpdateFixture::FindFixture(reportPath.parent_path(), SecondUpdateFixture::ARMORY_FILE) };   // 축소본
        if (!fixture.has_value()) { reporter.Check(true, "골드당 순위 · 재련 섞인 순서 (건너뜀)", "축소본 없음"); return; }   // 데이터 없는 PC
        const Models::CharacterArmory armory{ Services::ParseArmory(SecondUpdateFixture::ReadText(*fixture)) };   // 실제 앱 해석기
        constexpr std::int64_t GEM_STEP_PRICE{ 100'000 };   // 보석 레벨마다 시험 가격
        constexpr double CORE_PRICE{ 1000.0 };              // 마력핵 시험 시세
        constexpr double MATERIAL_PRICE{ 100.0 };           // 재련 재료 시험 시세
        Services::EfficiencyPrices prices;                  // 시세
        for (int level{ EfficiencyData::MIN_GEM_LEVEL }; level <= EfficiencyData::MAX_GEM_LEVEL; ++level) prices.m_gemPrices[level] = GEM_STEP_PRICE * level * level;   // 높을수록 비쌈
        prices.m_corePrices.fill(CORE_PRICE);                          // 마력핵
        prices.m_refinePrices.m_prices.fill(MATERIAL_PRICE);           // 재련 재료
        const std::vector<Services::EfficiencyItem> all{ Services::BuildEfficiencyItems(Core::BuildPhaseState(armory), armory.m_gemBounds, prices) };   // 전체 순위
        const auto countKind{ [&all](Services::EfficiencyKind kind) { return std::ranges::count(all, kind, &Services::EfficiencyItem::m_kind); } };   // 종류별 개수
        const bool isAllKinds{ countKind(Services::EfficiencyKind::EFFICIENCY_GEM) > 0 && countKind(Services::EfficiencyKind::EFFICIENCY_PHASE) > 0   // 보석 · 위상
            && countKind(Services::EfficiencyKind::EFFICIENCY_REROLL) > 0 && countKind(Services::EfficiencyKind::EFFICIENCY_REFINE) > 0 };   // 네 종류 모두
        const bool isOrdered{ std::ranges::is_sorted(all, [](const Services::EfficiencyItem& left, const Services::EfficiencyItem& right) {   // 순서 확인
            if (left.m_priceState != right.m_priceState) return left.m_priceState < right.m_priceState;   // 상태 순
            return left.m_goldPerPercent.has_value() && right.m_goldPerPercent.has_value() && *left.m_goldPerPercent < *right.m_goldPerPercent; }) };   // 1%당 골드 순
        reporter.Check(isAllKinds && isOrdered, "골드당 순위 · 보석 · 위상 · 옵션 · 재련이 섞여도 1%당 골드 순", std::format("네 종류 {} · 순서 {}", isAllKinds, isOrdered));   // 결과
    }
}
