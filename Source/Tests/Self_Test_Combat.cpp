module LostArkMultiTool.Core.SelfTest.Checks;  // 자체 검사 · 전투력 (계수 표 · 2부 상대 모델 · 골드당 순위)

import std;  // 표준 라이브러리
import LostArkMultiTool.Core.SelfTest.Support;  // 검사 공통 도구
import LostArkMultiTool.Models.CombatCoefficientData;
import LostArkMultiTool.Models.CharacterArmory;
import LostArkMultiTool.Models.CombatPhaseData;  // 2부 수치표 검사
import LostArkMultiTool.Models.RefineData;  // 재련 재료 번호
import LostArkMultiTool.Core.CombatPhaseModel;  // 2부 상대 모델 검사
import LostArkMultiTool.Services.CombatEfficiency;  // 골드당 전투력 순위 검사
import LostArkMultiTool.Services.ArmoryParser;
import LostArkMultiTool.Models.InfusionData;  // 마력 주입 표 검사
import LostArkMultiTool.Models.CombatExtraState;  // 아크 그리드 코어 등급 · 젬 효과 이름
import LostArkMultiTool.Services.CombatSimulatorStore;  // 각인 · 아크 그리드 목표 저장 검사
import LostArkMultiTool.Services.JSONValue;  // 저장 글자 다시 읽기
import LostArkMultiTool.Views.CombatSimulatorTargets;  // 목표 ↔ 저장 목표 변환

namespace LostArkMultiTool::Core::SelfTest  // 자체 검사 네임스페이스
{
    namespace Coefficients = Models::CombatCoefficientData;   // 전투력 계수 표

    namespace  // 이 파일에서만 쓰는 상수 · 도우미
    {
        constexpr double SHARE_SUM_TOLERANCE{ 1e-4 };                        // 트리별 랭크 몫 합 허용 오차 (소수 5자리 반올림)

        constexpr double EXPECTED_SHARE_SUM{ 1.0 };                          // 몫 합은 1

        constexpr double TOP_GEM_FACTOR{ 1.0 };                              // 10레벨 보석 계수 = 1 (기준)

        constexpr double GEM_FACTOR_TOLERANCE{ 1e-9 };                       // 계수 비교 허용 오차

        constexpr std::size_t PASSIVE_RANK_COUNT{ 7 };                       // 랭크 0 ~ 6

        constexpr double MAX_UNCERTAINTY_PERCENT{ 5.0 };                     // 계통 오차 추정이 이보다 크면 이상한 값

        // 유한한 수인지 (NaN · 무한대 걸러냄)
        [[nodiscard]] bool IsFiniteValue(double value) noexcept
        {
            return std::isfinite(value);   // 표준 검사
        }

        // 키 · 값 표가 비어 있지 않고 모든 값이 유한한지
        void CheckKeyedTable(Reporter& reporter, std::string_view name, std::span<const Coefficients::KeyedValue> table)
        {
            const bool isFinite{ std::ranges::all_of(table, [](const Coefficients::KeyedValue& row) { return IsFiniteValue(row.m_value); }) };   // 값 검사
            const bool hasEmptyKey{ std::ranges::any_of(table, [](const Coefficients::KeyedValue& row) { return row.m_key.empty(); }) };       // 빈 키
            reporter.Check(!table.empty() && isFinite && !hasEmptyKey, name, std::format("{}줄", table.size()));   // 결과
        }
    }

    // ===== 전투력 계수 =====
    void CheckCombatCoefficients(Reporter& reporter)
    {
        // 아크 패시브 트리별 랭크 몫 합 = 1
        const std::span<const double> shares{ Coefficients::GetPassiveRankTreeShares() };                    // 진화 · 깨달음 · 도약
        const double shareSum{ std::accumulate(shares.begin(), shares.end(), 0.0) };                        // 합
        reporter.Check(std::abs(shareSum - EXPECTED_SHARE_SUM) < SHARE_SUM_TOLERANCE, "아크 패시브 트리 몫 합 = 1", std::format("{:.6f}", shareSum));

        // 랭크 배율: 7칸 · 양수 · 랭크가 오를수록 줄지 않음
        const std::span<const double> rankRatios{ Coefficients::GetPassiveRankRatios() };                   // 랭크 0 ~ 6
        const bool isRankPositive{ std::ranges::all_of(rankRatios, [](double ratio) { return IsFiniteValue(ratio) && ratio > 0.0; }) };   // 양수
        const bool isRankSorted{ std::ranges::is_sorted(rankRatios) };                                      // 단조 증가
        reporter.Check(rankRatios.size() == PASSIVE_RANK_COUNT && isRankPositive && isRankSorted, "아크 패시브 랭크 배율 (7칸 · 양수 · 단조)");

        // 보석 계수: 레벨이 오를수록 커지고 마지막(10레벨) = 1
        const std::span<const double> gemFactors{ Coefficients::GetGemFactors() };                          // 첫 레벨부터
        const bool isGemSorted{ std::ranges::is_sorted(gemFactors) };                                       // 단조 증가
        const bool isGemTopOne{ !gemFactors.empty() && std::abs(gemFactors.back() - TOP_GEM_FACTOR) < GEM_FACTOR_TOLERANCE };   // 기준
        reporter.Check(isGemSorted && isGemTopOne, "보석 레벨 계수 (단조 · 10레벨 = 1)");
        reporter.Check(Coefficients::GetNoGemValue() <= gemFactors.front(), "보석 없음 계수 ≤ 첫 레벨 계수");

        // 장비 · 완갑 · 아크 코어 표가 비어 있지 않음
        reporter.Check(!Coefficients::GetEquipmentTables().empty(), "장비 능력치 표", std::format("{}개", Coefficients::GetEquipmentTables().size()));
        reporter.Check(!Coefficients::GetVambraceGrades().empty(), "완갑 등급 표", std::format("{}개", Coefficients::GetVambraceGrades().size()));
        reporter.Check(!Coefficients::GetArkCorePoints().empty(), "아크 코어 포인트 표", std::format("{}줄", Coefficients::GetArkCorePoints().size()));
        reporter.Check(!Coefficients::GetEngravingBooks().empty(), "각인서 효과 표", std::format("{}개", Coefficients::GetEngravingBooks().size()));

        // 키 · 값 표 (빈 키 · NaN 없음)
        CheckKeyedTable(reporter, "악세 연마 옵션", Coefficients::GetAccessoryOptions());
        CheckKeyedTable(reporter, "팔찌 옵션", Coefficients::GetBraceletOptions());
        CheckKeyedTable(reporter, "스톤 레벨 1 효과", Coefficients::GetStoneLevelOne());
        CheckKeyedTable(reporter, "아크 그리드 젬 레벨당 효과", Coefficients::GetArkGemPerLevel());
        CheckKeyedTable(reporter, "아바타 등급별 주스탯 %", Coefficients::GetAvatarPercent());
        CheckKeyedTable(reporter, "깨달음 포인트 배율", Coefficients::GetEnlightenmentRatios());
        CheckKeyedTable(reporter, "계통별 예상 오차", Coefficients::GetUncertainties());

        // 예상 오차는 0 이상 · 상식적인 크기
        const bool isUncertaintyRange{ std::ranges::all_of(Coefficients::GetUncertainties(),
            [](const Coefficients::KeyedValue& row) { return row.m_value >= 0.0 && row.m_value <= MAX_UNCERTAINTY_PERCENT; }) };   // 0 ~ 5%
        reporter.Check(isUncertaintyRange, "계통별 예상 오차 범위 (0 ~ 5%)");

        // 계수 측정 날짜가 적혀 있음 (앱 안내 문구에 표시)
        reporter.Check(!Coefficients::GetCoefficientMeasuredAt().empty(), "계수 측정 날짜 기록");
    }

    // 2부 수치표 (마력 주입 위상별 값 · 위상 기본 효과 · 보석 · 등급 찾기)
    void CheckPhaseTables(Reporter& reporter)
    {
        namespace Data = Models::CombatPhaseData;   // 2부 수치 데이터
        constexpr double TABLE_TOLERANCE{ 1e-9 };   // 수치 비교 오차
        const auto isValue{ [](std::optional<double> actual, double expected) { return actual.has_value() && std::abs(*actual - expected) < TABLE_TOLERANCE; } };   // 같은 수치인지
        const bool isEnchant{ isValue(Data::GetEnchantValue(Data::EnchantGroup::GROUP_RELIC, Data::EnchantKind::KIND_SKILL_POWER, Data::EnchantGrade::GRADE_HIGHEST, 4), 2.17)
            && isValue(Data::GetEnchantValue(Data::EnchantGroup::GROUP_RELIC, Data::EnchantKind::KIND_BASE_ATTACK, Data::EnchantGrade::GRADE_HIGHEST, 4), 4712.0)
            && isValue(Data::GetEnchantValue(Data::EnchantGroup::GROUP_ACCESSORY, Data::EnchantKind::KIND_SKILL_POWER, Data::EnchantGrade::GRADE_LOW, 5), 0.24)
            && isValue(Data::GetEnchantValue(Data::EnchantGroup::GROUP_RELIC, Data::EnchantKind::KIND_MAIN_STAT, Data::EnchantGrade::GRADE_LOWEST, 2), 2932.0) };   // 마력 주입 수치
        reporter.Check(isEnchant, "2부 수치표 · 마력 주입 (보구 스킬 위력 최상급 4위상 2.17 · 기본 공격력 4712 · 장신구 하급 5위상 0.24 · 힘민지 최하급 2위상 2932)");   // 결과
        const bool isBase{ std::abs(Data::GetPhaseBaseAttackPercent(Data::EnchantGroup::GROUP_RELIC, 11) - 2.33) < TABLE_TOLERANCE
            && std::abs(Data::GetPhaseBaseAttackPercent(Data::EnchantGroup::GROUP_ACCESSORY, 8) - 0.54) < TABLE_TOLERANCE
            && Data::GetPhaseBaseAttackPercent(Data::EnchantGroup::GROUP_RELIC, 1) == 0.0 && Data::GetPhaseBaseAttackPercent(Data::EnchantGroup::GROUP_ACCESSORY, 1) == 0.0 };   // 위상 기본 효과
        reporter.Check(isBase, "2부 수치표 · 위상 기본 효과 (보구 11위상 2.33 · 장신구 8위상 0.54 · 1위상 0)");   // 결과
        const bool isGem{ std::abs(Data::GetGemDamagePercent(8) - 36.0) < TABLE_TOLERANCE && std::abs(Data::GetGemBaseAttackPercent(8) - 0.8) < TABLE_TOLERANCE && std::abs(Data::GetGemDamagePercent(12) - 50.0) < TABLE_TOLERANCE };   // 보석
        reporter.Check(isGem, "2부 수치표 · 보석 (8레벨 피해량 36 · 기본 공격력 0.8 · 12레벨 피해량 50)");   // 결과
        const auto grade{ Data::FindEnchantGrade(Data::EnchantGroup::GROUP_ACCESSORY, Data::EnchantKind::KIND_SKILL_DAMAGE, 1, 0.37) };   // 등급 찾기
        reporter.Check(grade.has_value() && *grade == Data::EnchantGrade::GRADE_HIGH, "2부 수치표 · 등급 찾기 (장신구 스킬 피해 1위상 0.37 = 상급)");   // 결과
    }

    // 2부 상대 모델 (V11 축소본 실측값 · 시나리오 배율 · 연마 배율)
    void CheckPhaseModel(Reporter& reporter, const std::filesystem::path& reportPath)
    {
        namespace Data = Models::CombatPhaseData;   // 2부 수치 데이터
        constexpr double MEASURE_TOLERANCE{ 0.01 };   // 측정값 비교 오차
        constexpr double RATIO_TOLERANCE{ 1e-6 };     // 배율 비교 오차
        constexpr double POWER_TOLERANCE{ 0.01 };     // 전투력 비교 오차
        const std::optional<std::filesystem::path> fixture{ SecondUpdateFixture::FindFixture(reportPath.parent_path(), SecondUpdateFixture::ARMORY_FILE) };   // 축소본
        if (!fixture.has_value()) { reporter.Check(true, "2부 상대 모델 (건너뜀)", "축소본 없음"); return; }   // 데이터 없는 PC
        const Models::CharacterArmory armory{ Services::ParseArmory(SecondUpdateFixture::ReadText(*fixture)) };   // 실제 앱 해석기
        const Core::PhaseCombatState current{ Core::BuildPhaseState(armory) };   // 현재 상태
        const Core::PhaseMeasure measure{ Core::MeasurePhaseState(current) };    // 잰 값
        const auto isNear{ [](double actual, double expected, double tolerance) { return std::abs(actual - expected) < tolerance; } };   // 오차 안인지
        const bool isMeasure{ isNear(measure.m_mainStat, 1960221.0, MEASURE_TOLERANCE) && isNear(measure.m_weaponAttack, 469294.0, MEASURE_TOLERANCE)
            && isNear(measure.m_flatBaseAttack, 1600.0, MEASURE_TOLERANCE) && isNear(measure.m_baseAttackPercent, 9.50, RATIO_TOLERANCE)
            && isNear(measure.m_skillPercent, 6.30, RATIO_TOLERANCE) && isNear(measure.m_gemDamageMean, 1.36, RATIO_TOLERANCE)
            && isNear(measure.m_prowessFactor, 1.0, RATIO_TOLERANCE) && isNear(measure.m_attack, 430511.26, MEASURE_TOLERANCE) };   // 측정값
        reporter.Check(isMeasure, "2부 상대 모델 · 축소본 측정값 (주스탯 · 무기 공격력 · 기본 공격력 · 스킬 % · 보석 평균 · 기량 · 공격력)",
            std::format("주스탯 {} · 무기 {} · 기본 {} · 기본% {} · 스킬% {} · 보석 {} · 기량 {:.6f} · 공격력 {:.2f}", measure.m_mainStat, measure.m_weaponAttack,
                measure.m_flatBaseAttack, measure.m_baseAttackPercent, measure.m_skillPercent, measure.m_gemDamageMean, measure.m_prowessFactor, measure.m_attack));   // 실제 값

        // 시나리오: 실제 전투력 6,205.77 기준 (배율 · 예상 전투력)
        constexpr double ACTUAL_POWER{ 6205.77 };   // 실제 전투력
        reporter.Check(armory.m_combatPower.has_value() && isNear(*armory.m_combatPower, ACTUAL_POWER, POWER_TOLERANCE), "2부 상대 모델 · 축소본 실제 전투력 6,205.77",
            std::format("{}", armory.m_combatPower.value_or(-1.0)));   // 결과
        struct Scenario { std::string_view m_name; double m_ratio; double m_power; Core::PhaseCombatState m_target; };   // 시나리오 하나
        const auto findSlot{ [](Core::PhaseCombatState& state, std::string_view type) -> Core::PhaseSlot* { for (Core::PhaseSlot& slot : state.m_slots) { if (slot.m_type == type) return &slot; } return nullptr; } };   // 슬롯 찾기
        Core::PhaseCombatState unchanged{ current };                                            // 바꾼 것 없음
        Core::PhaseCombatState gemsTen{ current };                                              // 보석 전부 10레벨
        std::ranges::fill(gemsTen.m_gemLevels, 10);                                             // 10레벨
        Core::PhaseCombatState prowess{ current };                                              // 기량 171
        prowess.m_prowess = 171.0;                                                              // 171
        Core::PhaseCombatState sigil{ current };                                                // 인장 위상 5
        if (Core::PhaseSlot* slot{ findSlot(sigil, "인장") }) Core::ApplySlotPhase(*slot, 5);   // 위상 5
        Core::PhaseCombatState necklace{ current };                                             // 목걸이 1줄 → 스킬 위력 최상급
        if (Core::PhaseSlot* slot{ findSlot(necklace, "목걸이") }) Core::ApplyEnchantLine(*slot, 0, Data::EnchantKind::KIND_SKILL_POWER, Data::EnchantGrade::GRADE_HIGHEST);   // 첫 줄
        constexpr std::size_t FIXTURE_GEM_COUNT{ 11 };   // 축소본 보석 수 (모두 8레벨)
        constexpr double FIXTURE_BASE_PERCENT{ 9.50 };   // 축소본 기본 공격력 % 합
        constexpr double TEN_GEM_PERCENT{ FIXTURE_BASE_PERCENT + 11 * (1.2 - 0.8) };   // 보석 기본 공격력 % 8레벨 0.8 → 10레벨 1.2
        const double gemsTenRatio{ SecondUpdateFixture::WithOrb((1.0 + TEN_GEM_PERCENT / 100.0) / (1.0 + FIXTURE_BASE_PERCENT / 100.0)   // 공격력 몫
            * std::exp(static_cast<double>(FIXTURE_GEM_COUNT) * (ExpectedRates::DEALER_GEM_LOGS[10] - ExpectedRates::DEALER_GEM_LOGS[8]))) };   // 보석 로그 몫 (1.133371 → 보주 점수를 빼고 1.129884)
        constexpr double SIGIL_RATIO{ SecondUpdateFixture::WithOrb(1.005595) };      // 인장 위상 5 배율
        constexpr double NECKLACE_RATIO{ SecondUpdateFixture::WithOrb(1.0028555) };   // 목걸이 첫 줄 배율
        const std::array<Scenario, 5> scenarios{ {
            { "바꾼 것 없음", 1.0, 6205.77, unchanged }, { "보석 전부 10레벨", gemsTenRatio, ACTUAL_POWER * gemsTenRatio, gemsTen }, { "기량 171 (계산 제외 · 배율 1.0)", 1.0, 6205.77, prowess },   // 기대값 (추정 계수 식)
            { "인장 위상 5", SIGIL_RATIO, ACTUAL_POWER * SIGIL_RATIO, sigil }, { "목걸이 1줄 스킬 위력 최상급", NECKLACE_RATIO, ACTUAL_POWER * NECKLACE_RATIO, necklace } } };   // 기대값 (추정 계수 식)
        for (const Scenario& scenario : scenarios)   // 시나리오마다
        {
            const Core::PhaseCombatResult result{ Core::CalculatePhaseCombat(armory.m_combatPower, current, scenario.m_target) };   // 계산
            const bool isPassed{ isNear(result.m_totalRatio, scenario.m_ratio, RATIO_TOLERANCE) && result.m_predictedPower.has_value() && isNear(*result.m_predictedPower, scenario.m_power, POWER_TOLERANCE) };   // 배율 · 전투력
            reporter.Check(isPassed, std::format("2부 상대 모델 · {} (배율 {:.6f} · 전투력 {:.2f})", scenario.m_name, scenario.m_ratio, scenario.m_power),
                std::format("배율 {:.6f} · 전투력 {:.2f}", result.m_totalRatio, result.m_predictedPower.value_or(-1.0)));   // 실제 값
        }

        // 기량은 계산에서 제외: 목표를 크게 바꿔도 기량 배율은 늘 1.0
        constexpr double HUGE_PROWESS{ 5000.0 };                   // 매우 큰 기량 목표
        Core::PhaseCombatState hugeProwess{ current };             // 기량만 바꾼 목표
        hugeProwess.m_prowess = HUGE_PROWESS;                      // 큰 값
        Core::PhaseCombatState zeroProwess{ current };             // 기량 0 목표
        zeroProwess.m_prowess = 0.0;                               // 0
        const Core::PhaseMeasure hugeMeasure{ Core::MeasurePhaseState(hugeProwess) };   // 큰 값 측정
        const Core::PhaseMeasure zeroMeasure{ Core::MeasurePhaseState(zeroProwess) };   // 0 측정
        const Core::PhaseCombatResult hugeResult{ Core::CalculatePhaseCombat(armory.m_combatPower, current, hugeProwess) };   // 큰 값 계산
        reporter.Check(isNear(hugeMeasure.m_prowessFactor, 1.0, RATIO_TOLERANCE) && isNear(zeroMeasure.m_prowessFactor, 1.0, RATIO_TOLERANCE) && isNear(hugeResult.m_totalRatio, 1.0, RATIO_TOLERANCE),
            "2부 상대 모델 · 기량 목표를 바꿔도 배율 1.0 (계산 제외)",
            std::format("큰 값 {:.6f} · 0 {:.6f} · 총 배율 {:.6f}", hugeMeasure.m_prowessFactor, zeroMeasure.m_prowessFactor, hugeResult.m_totalRatio));   // 실제 값

        // 연마 배율: 직접 만든 상태 (주스탯 1,000,000 · 무기 공격력 100,000 · 무기 줄 하나)
        constexpr double POLISH_MAIN_STAT{ 1000000.0 };    // 주스탯
        constexpr double POLISH_WEAPON_ATTACK{ 100000.0 }; // 무기 공격력
        struct PolishScenario { std::string_view m_name; Data::PolishKind m_kind; bool m_isPercent; double m_from; double m_to; double m_ratio; };   // 연마 시나리오
        const std::array<PolishScenario, 3> polishScenarios{ {
            { "무기 공격력 0.30% → 0.90%", Data::PolishKind::KIND_WEAPON_ATTACK_PERCENT, true, 0.30, 0.90, 1.0029866 },
            { "기본 공격력 600 → 1800", Data::PolishKind::KIND_BASE_ATTACK, false, 600.0, 1800.0, 1.0092522 },
            { "힘민지 3900 → 11700", Data::PolishKind::KIND_MAIN_STAT, false, 3900.0, 11700.0, 1.0038773 } } };   // 기대 배율
        for (const PolishScenario& scenario : polishScenarios)   // 시나리오마다
        {
            Core::PhaseCombatState before;                       // 연마 전
            before.m_baseMainStat = POLISH_MAIN_STAT;            // 주스탯
            before.m_baseWeaponAttack = POLISH_WEAPON_ATTACK;    // 무기 공격력
            Core::PhasePolishPart part;                          // 무기 연마 부위
            part.m_type = "무기";                                // 무기
            part.m_group = Data::PolishGroup::GROUP_WEAPON;      // 무기 묶음
            part.m_lines.push_back(Core::PhasePolishLine{ scenario.m_kind, scenario.m_from, scenario.m_isPercent, std::string{ Data::GetPolishKindName(scenario.m_kind) } });   // 줄 하나
            before.m_polishParts.push_back(part);                // 부위 추가
            Core::PhaseCombatState after{ before };              // 연마 뒤
            after.m_polishParts[0].m_lines[0].m_value = scenario.m_to;   // 수치 바꿈
            const Core::PhaseCombatResult result{ Core::CalculatePhaseCombat(std::nullopt, before, after) };   // 계산
            reporter.Check(isNear(result.m_totalRatio, scenario.m_ratio, RATIO_TOLERANCE), std::format("2부 상대 모델 · 연마 {} (배율 {:.7f})", scenario.m_name, scenario.m_ratio),
                std::format("배율 {:.7f}", result.m_totalRatio));   // 실제 값
        }
        reporter.Note("전투력 시뮬레이터 저장 파일 보존은 CheckSaveFilePreservation에서 순수 변환 함수로 검사");   // 따로 검사
    }

    // 2부 추정 계수 · 슬롯 재련 (수치표 · 축소본 요소 값 · 재련 단계 바꾸기 · 역할별 식)
    void CheckPhaseRefine(Reporter& reporter, const std::filesystem::path& reportPath)
    {
        namespace Data = Models::CombatPhaseData;   // 2부 수치 데이터
        constexpr double TABLE_TOLERANCE{ 1e-9 };   // 표 값 비교 오차
        constexpr double RATIO_TOLERANCE{ 1e-6 };   // 배율 비교 오차
        constexpr double POWER_TOLERANCE{ 0.01 };   // 전투력 비교 오차
        const auto isNear{ [](double actual, double expected, double tolerance) { return std::abs(actual - expected) < tolerance; } };   // 오차 안인지

        // 공격 증폭력 표: 대표 단계 · 범위 밖 · 단조 증가
        struct AmplifyCase { int m_stage; double m_weapon; double m_armor; };   // 단계별 기대값
        constexpr std::array<AmplifyCase, 6> AMPLIFY_CASES{ {
            { 1, 70.0, 22.0 }, { 20, 1830.0, 609.0 }, { 25, 2679.0, 892.0 }, { 0, 0.0, 0.0 }, { -1, 0.0, 0.0 }, { 26, 0.0, 0.0 } } };   // 대표 단계 · 범위 밖
        bool isAmplifyTable{ true };   // 대표 값 일치
        for (const AmplifyCase& testCase : AMPLIFY_CASES)   // 단계마다
        {
            isAmplifyTable = isAmplifyTable && isNear(Data::GetAttackAmplify(Data::RefineGroup::GROUP_WEAPON, testCase.m_stage), testCase.m_weapon, TABLE_TOLERANCE)
                && isNear(Data::GetAttackAmplify(Data::RefineGroup::GROUP_ARMOR, testCase.m_stage), testCase.m_armor, TABLE_TOLERANCE);   // 두 묶음
        }
        bool isIncreasing{ true };   // 단계가 오르면 값도 오름
        for (int stage{ Data::MIN_REFINE_STAGE + 1 }; stage <= Data::MAX_REFINE_STAGE; ++stage)   // 1 ~ 25단계
        {
            isIncreasing = isIncreasing && Data::GetAttackAmplify(Data::RefineGroup::GROUP_WEAPON, stage) > Data::GetAttackAmplify(Data::RefineGroup::GROUP_WEAPON, stage - 1)
                && Data::GetAttackAmplify(Data::RefineGroup::GROUP_ARMOR, stage) > Data::GetAttackAmplify(Data::RefineGroup::GROUP_ARMOR, stage - 1);   // 앞 단계보다 큼
        }
        reporter.Check(isAmplifyTable && isIncreasing, "2부 수치표 · 공격 증폭력 (무기 1/20/25 = 70/1830/2679 · 방어구 22/609/892 · 범위 밖 0 · 단조 증가)",
            std::format("대표 {} · 증가 {}", isAmplifyTable, isIncreasing));   // 결과
        const bool isRefineGroup{ Data::FindRefineGroup("무기") == Data::RefineGroup::GROUP_WEAPON && Data::FindRefineGroup("완갑") == Data::RefineGroup::GROUP_WEAPON
            && Data::FindRefineGroup("허리띠") == Data::RefineGroup::GROUP_ARMOR && Data::FindRefineGroup("견갑") == Data::RefineGroup::GROUP_ARMOR
            && !Data::FindRefineGroup("목걸이").has_value() };   // 부위 → 묶음
        reporter.Check(isRefineGroup, "2부 수치표 · 재련 묶음 (무기 · 완갑 = 무기 / 허리띠 · 견갑 = 방어구 / 목걸이 없음)");   // 결과

        // 보석 재사용 대기시간 감소 %
        constexpr std::array<std::pair<int, double>, 6> HASTE_CASES{ { { 0, 0.0 }, { 1, 6.0 }, { 5, 14.0 }, { 6, 16.0 }, { 12, 27.0 }, { 13, 0.0 } } };   // 레벨 · 기대 %
        const bool isHaste{ std::ranges::all_of(HASTE_CASES, [&isNear](const std::pair<int, double>& testCase) { return isNear(Data::GetGemHastePercent(testCase.first), testCase.second, TABLE_TOLERANCE); }) };   // 모두 일치
        reporter.Check(isHaste, "2부 수치표 · 보석 가속 (레벨 0/1/5/6/12/13 = 0/6/14/16/27/0)");   // 결과

        // 서포터 · 딜러 역할별 식 (직접 만든 상태, 주스탯 · 무기 공격력이 없어 공격력 요소는 1)
        constexpr double SUPPORT_FROM{ 6.30 };            // 지원 합 (전)
        constexpr double SUPPORT_TO{ 6.67 };              // 지원 합 (후)
        const auto supportFactor{ [](double weight, double percent) { return 1.0 + weight * percent / 100.0; } };   // 서포터 스킬 요소 (1 + 가중치 × 지원 %)
        const double SUPPORT_GEM_RATIO{ std::exp(ExpectedRates::SUPPORT_GEM_RATE / 100.0) };   // 레벨 합 +1 (1.004008)
        constexpr int ROLE_GEM_LEVEL{ 8 };                // 시험 보석 레벨
        const auto makeState{ [](bool isSupporter, Data::EnchantKind kind, double value) {   // 마력 주입 줄 하나짜리 상태
            Core::PhaseCombatState state;                                            // 빈 상태
            state.m_isSupporter = isSupporter;                                       // 역할
            Core::PhaseSlot slot;                                                    // 슬롯
            slot.m_type = "목걸이";                                                  // 장신구
            slot.m_group = Data::EnchantGroup::GROUP_ACCESSORY;                      // 장신구 묶음
            slot.m_phase = Data::MIN_PHASE;                                          // 1위상
            Core::PhaseEnchantLine line;                                             // 줄
            line.m_kind = kind;                                                      // 종류
            line.m_value = value;                                                    // 수치
            line.m_isPercent = true;                                                 // % 옵션
            slot.m_lines.push_back(line);                                            // 줄 추가
            state.m_slots.push_back(slot);                                           // 슬롯 추가
            return state;                                                            // 상태 반환
        } };
        const auto totalRatio{ [](const Core::PhaseCombatState& before, const Core::PhaseCombatState& after) { return Core::CalculatePhaseCombat(std::nullopt, before, after).m_totalRatio; } };   // 총 배율
        const double supporterPower{ totalRatio(makeState(true, Data::EnchantKind::KIND_SKILL_POWER, SUPPORT_FROM), makeState(true, Data::EnchantKind::KIND_SKILL_POWER, SUPPORT_TO)) };   // 서포터의 스킬 위력 줄
        const double dealerSupport{ totalRatio(makeState(false, Data::EnchantKind::KIND_SKILL_POWER_SUPPORT, SUPPORT_FROM), makeState(false, Data::EnchantKind::KIND_SKILL_POWER_SUPPORT, SUPPORT_TO)) };   // 딜러의 지원 줄
        reporter.Check(isNear(supporterPower, 1.0, RATIO_TOLERANCE) && isNear(dealerSupport, 1.0, RATIO_TOLERANCE), "2부 상대 모델 · 역할에 안 맞는 줄은 배율 1.0 (서포터 스킬 위력 · 딜러 지원)",
            std::format("서포터 {:.6f} · 딜러 {:.6f}", supporterPower, dealerSupport));   // 실제 값
        struct SupportCase { std::string_view m_name; Data::EnchantKind m_kind; double m_weight; };   // 지원 종류마다 기대 가중치
        constexpr std::array<SupportCase, 2> SUPPORT_CASES{ { { "위력", Data::EnchantKind::KIND_SKILL_POWER_SUPPORT, ExpectedRates::SUPPORT_POWER_WEIGHT },   // 스킬 위력 지원
            { "피해", Data::EnchantKind::KIND_SKILL_DAMAGE_SUPPORT, ExpectedRates::SUPPORT_DAMAGE_WEIGHT } } };   // 스킬 피해 지원
        for (const SupportCase& testCase : SUPPORT_CASES)   // 종류마다
        {
            const double expected{ supportFactor(testCase.m_weight, SUPPORT_TO) / supportFactor(testCase.m_weight, SUPPORT_FROM) };   // 기대 배율
            const Core::PhaseCombatResult result{ Core::CalculatePhaseCombat(std::nullopt, makeState(true, testCase.m_kind, SUPPORT_FROM), makeState(true, testCase.m_kind, SUPPORT_TO)) };   // 지원 % 변화
            const double skill{ result.m_ratios[static_cast<std::size_t>(Core::PhaseFactorKind::FACTOR_SKILL)] };   // 스킬 요소 배율
            reporter.Check(isNear(skill, expected, RATIO_TOLERANCE) && isNear(result.m_totalRatio, expected, RATIO_TOLERANCE),   // 요소 · 총 배율
                std::format("2부 상대 모델 · 서포터 스킬 {} 지원 6.30% → 6.67% (가중치 {})", testCase.m_name, testCase.m_weight), std::format("스킬 {:.6f} · 총 {:.6f} · 기대 {:.6f}", skill, result.m_totalRatio, expected));   // 실제 값
        }
        Core::PhaseCombatState gemBefore;                                                              // 서포터 보석 상태
        gemBefore.m_isSupporter = true;                                                                // 서포터
        gemBefore.m_gemLevels = { ROLE_GEM_LEVEL, ROLE_GEM_LEVEL };                                    // 보석 2개
        gemBefore.m_gemSlots = { Core::PhaseGemSlot::GEM_DAMAGE, Core::PhaseGemSlot::GEM_HASTE };      // 피해 칸 · 가속 칸
        bool isSupportGem{ true };                                                                     // 두 칸 모두 일치
        std::string supportGemDetail;                                                                  // 세부
        for (std::size_t index{}; index < gemBefore.m_gemLevels.size(); ++index)                       // 칸마다
        {
            Core::PhaseCombatState gemAfter{ gemBefore };                                              // 목표
            ++gemAfter.m_gemLevels[index];                                                             // 레벨 합 +1
            const Core::PhaseCombatResult result{ Core::CalculatePhaseCombat(std::nullopt, gemBefore, gemAfter) };   // 계산
            const Core::PhaseFactorKind kind{ index == 0 ? Core::PhaseFactorKind::FACTOR_GEM_DAMAGE : Core::PhaseFactorKind::FACTOR_GEM_HASTE };   // 바뀐 칸의 요소
            const double ratio{ result.m_ratios[static_cast<std::size_t>(kind)] };                     // 요소 배율
            isSupportGem = isSupportGem && isNear(ratio, SUPPORT_GEM_RATIO, RATIO_TOLERANCE);          // 요소 일치
            supportGemDetail += std::format("{:.6f} ", ratio);                                         // 실제 값
        }
        reporter.Check(isSupportGem, std::format("2부 상대 모델 · 서포터 보석 레벨 합 +1 (보석 요소 {:.6f}, 피해 · 가속 칸)", SUPPORT_GEM_RATIO), supportGemDetail);   // 결과

        // 축소본: 현재 요소 값 · 재련 단계 바꾸기
        const std::optional<std::filesystem::path> fixture{ SecondUpdateFixture::FindFixture(reportPath.parent_path(), SecondUpdateFixture::ARMORY_FILE) };   // 축소본
        if (!fixture.has_value()) { reporter.Check(true, "2부 슬롯 재련 · 축소본 (건너뜀)", "축소본 없음"); return; }   // 데이터 없는 PC
        const Models::CharacterArmory armory{ Services::ParseArmory(SecondUpdateFixture::ReadText(*fixture)) };   // 실제 앱 해석기
        const Core::PhaseCombatState current{ Core::BuildPhaseState(armory) };   // 현재 상태
        const Core::PhaseMeasure measure{ Core::MeasurePhaseState(current) };    // 잰 값
        constexpr double AMPLIFY_SUM{ 7314.0 };          // 8부위 증폭력 합
        constexpr double AMPLIFY_RATE{ ExpectedRates::AMPLIFY_RATE };   // 공격 증폭력 1당 배율
        constexpr double AMPLIFY_FACTOR{ 1.0 + AMPLIFY_RATE * AMPLIFY_SUM };   // 증폭력 요소 (1.511980)
        constexpr double SKILL_FACTOR{ 1.0 + 0.0484 + 1.35 * 0.0146 };   // 스킬 요소 (피해 4.84% · 위력 1.46% → 1.068110)
        const double GEM_DAMAGE_FACTOR{ std::exp(6.0 * ExpectedRates::DEALER_GEM_LOGS[8]) };   // 보석 피해 요소 (8레벨 6개, 1.174450)
        const double GEM_HASTE_FACTOR{ std::exp(5.0 * ExpectedRates::DEALER_GEM_LOGS[8]) };    // 보석 가속 요소 (8레벨 5개, 1.143393)
        constexpr std::size_t REFINE_PART_COUNT{ 8 };    // 재련 부위 수
        reporter.Check(!current.m_isSupporter && current.m_refineParts.size() == REFINE_PART_COUNT && isNear(measure.m_amplify, AMPLIFY_SUM, TABLE_TOLERANCE)
            && isNear(measure.m_amplifyFactor, AMPLIFY_FACTOR, RATIO_TOLERANCE) && isNear(measure.m_skillFactor, SKILL_FACTOR, RATIO_TOLERANCE)
            && isNear(measure.m_gemDamageFactor, GEM_DAMAGE_FACTOR, RATIO_TOLERANCE) && isNear(measure.m_gemHasteFactor, GEM_HASTE_FACTOR, RATIO_TOLERANCE),
            std::format("2부 상대 모델 · 축소본 요소 값 (딜러 8부위 · 증폭력 7314 · {:.6f} · 스킬 1.068110 · 보석 피해 {:.6f} · 가속 {:.6f})", AMPLIFY_FACTOR, GEM_DAMAGE_FACTOR, GEM_HASTE_FACTOR),   // 검사 이름 (요소 값은 상수에서)
            std::format("부위 {} · 합 {} · {:.6f} · {:.6f} · {:.6f} · {:.6f}", current.m_refineParts.size(), measure.m_amplify, measure.m_amplifyFactor,
                measure.m_skillFactor, measure.m_gemDamageFactor, measure.m_gemHasteFactor));   // 실제 값

        const auto weapon{ std::ranges::find(current.m_refineParts, std::string{ "무기" }, &Core::PhaseRefinePart::m_type) };   // 무기 부위
        if (weapon == current.m_refineParts.end()) { reporter.Check(false, "2부 상대 모델 · 재련 단계 바꾸기", "무기 부위 없음"); return; }   // 부위 없음
        const std::size_t weaponIndex{ static_cast<std::size_t>(std::distance(current.m_refineParts.begin(), weapon)) };   // 무기 번호
        constexpr int OVER_STAGE{ 30 };     // 최고 단계를 넘는 입력
        constexpr int UNDER_STAGE{ -3 };    // 최저 단계보다 낮은 입력
        Core::PhaseRefinePart part{ *weapon };                  // 목표 부위
        Core::ApplyRefineStage(part, *weapon, OVER_STAGE);      // 30
        const bool isUpper{ part.m_stage == Data::MAX_REFINE_STAGE && isNear(part.m_amplify, Data::GetAttackAmplify(part.m_group, Data::MAX_REFINE_STAGE), TABLE_TOLERANCE) };   // 25로 맞춤
        Core::ApplyRefineStage(part, *weapon, UNDER_STAGE);     // -3
        const bool isLower{ part.m_stage == Data::MIN_REFINE_STAGE && part.m_amplify == 0.0 };   // 0단계 = 증폭력 0
        Core::ApplyRefineStage(part, *weapon, weapon->m_stage); // 현재 단계로
        reporter.Check(isUpper && isLower && part == *weapon, "2부 상대 모델 · 재련 단계 30 → 25 · −3 → 0 (증폭력 0) · 현재 단계로 되돌리면 현재 부위",
            std::format("상한 {} · 하한 {} · 되돌리기 {}", isUpper, isLower, part == *weapon));   // 결과

        constexpr int FIXTURE_WEAPON_STAGE{ 20 };           // 축소본 무기 재련
        constexpr double FIXTURE_POWER{ 6205.77 };          // 축소본 실제 전투력
        const double amplifyGain{ Data::GetAttackAmplify(Data::RefineGroup::GROUP_WEAPON, Data::MAX_REFINE_STAGE) - Data::GetAttackAmplify(Data::RefineGroup::GROUP_WEAPON, FIXTURE_WEAPON_STAGE) };   // 무기 20 → 25 증폭력 증가 (2679 − 1830)
        const double weaponUpRatio{ SecondUpdateFixture::WithOrb((1.0 + AMPLIFY_RATE * (AMPLIFY_SUM + amplifyGain)) / AMPLIFY_FACTOR) };   // 무기 20 → 25 배율 (1.039306 → 보주 점수를 빼고 1.038279)
        const double weaponUpPower{ FIXTURE_POWER * weaponUpRatio };   // 무기 20 → 25 전투력 (6443.32)
        Core::PhaseCombatState weaponUp{ current };         // 무기만 올린 목표
        Core::ApplyRefineStage(weaponUp.m_refineParts[weaponIndex], *weapon, Data::MAX_REFINE_STAGE);   // 25단계
        const Core::PhaseCombatResult upResult{ Core::CalculatePhaseCombat(armory.m_combatPower, current, weaponUp) };   // 계산
        reporter.Check(weapon->m_stage == FIXTURE_WEAPON_STAGE && isNear(upResult.m_totalRatio, weaponUpRatio, RATIO_TOLERANCE)   // 무기 단계 · 배율
            && upResult.m_predictedPower.has_value() && isNear(*upResult.m_predictedPower, weaponUpPower, POWER_TOLERANCE),   // 예상 전투력
            std::format("2부 상대 모델 · 무기 재련 20 → 25 (배율 {:.6f} · 전투력 {:.2f})", weaponUpRatio, weaponUpPower),   // 검사 이름 (기대값 표시)
            std::format("단계 {} · 배율 {:.6f} · 전투력 {:.2f}", weapon->m_stage, upResult.m_totalRatio, upResult.m_predictedPower.value_or(-1.0)));   // 실제 값
    }

    namespace  // 이 파일에서만 쓰는 상수 · 도우미
    {
        // 각인 1개 · 코어 1개짜리 시험 상태 (주스탯 · 보석이 없어 다른 요소는 1)
        [[nodiscard]] Core::PhaseCombatState MakeSetupState(bool isSupporter)   // 시험 상태 만들기
        {
            constexpr int BASE_GEM_LEVEL{ 60 };         // 시험 젬 레벨 합
            Core::PhaseCombatState state;               // 빈 상태
            state.m_isSupporter = isSupporter;          // 역할
            state.m_engravings.push_back(Core::PhaseEngraving{ "원한", 0, 0, true });   // 유물 각인 (0단계 · 0레벨)
            state.m_arkCores.push_back(Core::PhaseArkCore{ 0, "시험 코어", Models::ArkCoreGrade::CORE_RELIC, Models::CombatPhaseData::MIN_ARK_CORE_POINT });   // 유물 17P 코어
            state.m_arkGemLevels.fill(BASE_GEM_LEVEL);  // 여섯 효과 모두 60
            return state;                               // 상태 반환
        }
    }

    // 2부 각인 · 아크 그리드 (역할별 배율 · 젬 % 표 · 계산 제외 잠금)
    void CheckPhaseSetup(Reporter& reporter)   // 각인 · 아크 그리드 계산 검사
    {
        namespace Data = Models::CombatPhaseData;   // 2부 수치 데이터
        constexpr double RATIO_TOLERANCE{ 1e-6 };   // 배율 비교 오차
        constexpr double TABLE_TOLERANCE{ 1e-9 };   // 표 값 비교 오차
        constexpr std::size_t ENGRAVING_FACTOR{ static_cast<std::size_t>(Core::PhaseFactorKind::FACTOR_ENGRAVING) };   // 각인 요소 번호
        constexpr std::size_t ARK_GRID_FACTOR{ static_cast<std::size_t>(Core::PhaseFactorKind::FACTOR_ARK_GRID) };    // 아크 그리드 요소 번호
        const auto isNear{ [](double actual, double expected, double tolerance) { return std::abs(actual - expected) < tolerance; } };   // 오차 안인지

        // 한 칸만 바꿨을 때 그 요소 배율 (딜러 | 서포터), 총 배율도 같아야 함
        using Change = std::function<void(Core::PhaseCombatState&)>;   // 상태를 바꾸는 함수
        struct SetupCase { std::string_view m_name; std::size_t m_factor; Change m_before; Change m_after; double m_dealer; double m_supporter; };   // 한 경우
        const auto setSlot{ [](int level) -> Change { return [level](Core::PhaseCombatState& state) { state.m_engravings[0].m_slotLevel = level; }; } };   // 슬롯 레벨 지정
        const auto setBook{ [](int level) -> Change { return [level](Core::PhaseCombatState& state) { state.m_engravings[0].m_bookLevel = level; }; } };   // 각인서 단계 지정
        const auto setCore{ [](Models::ArkCoreGrade grade, int points) -> Change { return [grade, points](Core::PhaseCombatState& state) { state.m_arkCores[0].m_grade = grade; state.m_arkCores[0].m_points = points; }; } };   // 코어 지정
        const auto setGems{ [](int level) -> Change { return [level](Core::PhaseCombatState& state) {   // 젬 효과 지정
            state.m_arkGemLevels[state.m_isSupporter ? 5 : 0] = level; }; } };   // 서포터 = 아군 피해 강화, 딜러 = 공격력
        const auto setHalf{ [](int level) -> Change { return [level](Core::PhaseCombatState& state) { state.m_engravings[0].m_name = "부러진 뼈"; state.m_engravings[0].m_slotLevel = level; }; } };   // 절반 각인 지정
        const auto setAwaken{ [](int level) -> Change { return [level](Core::PhaseCombatState& state) { state.m_engravings[0].m_name = "각성"; state.m_engravings[0].m_slotLevel = level; }; } };   // 각성 지정
        const auto setSlotCore{ [](std::size_t index, std::string_view name, Models::ArkCoreGrade grade, int points) -> Change { return [index, name, grade, points](Core::PhaseCombatState& state) {   // 칸 · 이름까지 지정
            if (!state.m_isSupporter) state.m_arkCores[0] = Core::PhaseArkCore{ index, std::string{ name }, grade, points }; }; } };   // 딜러만 바꿈
        const auto setSupportCore{ [](std::size_t index, std::string_view name, int points) -> Change { return [index, name, points](Core::PhaseCombatState& state) {   // 서포터 칸 · 이름 지정
            if (state.m_isSupporter) state.m_arkCores[0] = Core::PhaseArkCore{ index, std::string{ name }, Models::ArkCoreGrade::CORE_RELIC, points }; }; } };   // 서포터만 바꿈
        const double oneStep{ std::exp(ExpectedRates::ENGRAVING_STEP_RATE) };          // 서포터 각인 한 단계 (1.006421)
        const double sevenSteps{ std::exp(7.0 * ExpectedRates::ENGRAVING_STEP_RATE) };  // 서포터 슬롯 0 → 7 (1.045819)
        const std::array<SetupCase, 20> cases{ {   // 스무 경우
            { "질서 해 유물 14 → 17P", ARK_GRID_FACTOR, setCore(Models::ArkCoreGrade::CORE_RELIC, 14), setCore(Models::ArkCoreGrade::CORE_RELIC, 17), 1.075 / 1.04, 1.075 / 1.04 },   // 서포터도 17P 미만
            { "질서 해 전설 20P → 유물 17P", ARK_GRID_FACTOR, setCore(Models::ArkCoreGrade::CORE_LEGENDARY, 20), setCore(Models::ArkCoreGrade::CORE_RELIC, 17), 1.075 / 1.04, 1.075 / 1.04 },   // 전설은 14P까지
            { "질서 해 영웅 20P → 전설 14P", ARK_GRID_FACTOR, setCore(Models::ArkCoreGrade::CORE_EPIC, 20), setCore(Models::ArkCoreGrade::CORE_LEGENDARY, 14), 1.04 / 1.015, 1.04 / 1.015 },   // 영웅은 10P까지
            { "서포터 혼돈 해 10 → 17P", ARK_GRID_FACTOR, setSupportCore(3, "시험", 10), setSupportCore(3, "시험", 17), 1.0, 1.025 / 1.005 },   // 혼돈의 해 표
            { "서포터 혼돈 별 무기 10 → 14P", ARK_GRID_FACTOR, setSupportCore(5, "무기", 10), setSupportCore(5, "무기", 14), 1.0, 1.0055 / 1.001 },   // 혼돈의 별 표
            { "서포터 혼돈 별 속도 10 → 14P", ARK_GRID_FACTOR, setSupportCore(5, "속도", 10), setSupportCore(5, "속도", 14), 1.0, 1.0 },   // 전투력에 안 들어감
            { "원한 → 각성 (7레벨)", ENGRAVING_FACTOR, setSlot(7), setAwaken(7), 1.0 / 1.2025, 1.0 },   // 전투력에 안 들어가는 각인
            { "부러진 뼈 슬롯 0 → 7", ENGRAVING_FACTOR, setHalf(0), setHalf(7), 1.10125 / 1.075, sevenSteps },   // 절반 각인
            { "원한 → 부러진 뼈 (7레벨)", ENGRAVING_FACTOR, setSlot(7), setHalf(7), 1.10125 / 1.2025, 1.0 },   // 종류 교체
            { "질서 별 유물 10 → 14P", ARK_GRID_FACTOR, setSlotCore(2, "시험", Models::ArkCoreGrade::CORE_RELIC, 10), setSlotCore(2, "시험", Models::ArkCoreGrade::CORE_RELIC, 14), 1.025 / 1.01, 1.0 },   // 17P 미만
            { "혼돈 달 유물 9 → 고대 17P", ARK_GRID_FACTOR, setSlotCore(4, "시험", Models::ArkCoreGrade::CORE_RELIC, 9), setSlotCore(4, "시험", Models::ArkCoreGrade::CORE_ANCIENT, 17), 1.035, 1.0 },   // 효과 없음에서
            { "혼돈 별 공격 고대 14 → 20P (젬 공격력 3.25%)", ARK_GRID_FACTOR, setSlotCore(5, "공격", Models::ArkCoreGrade::CORE_ANCIENT, 14), setSlotCore(5, "공격", Models::ArkCoreGrade::CORE_ANCIENT, 20), 1.0593 / 1.0380, 1.0 },   // 젬 공격력 %와 더함
            { "혼돈 별 속도 고대 14 → 20P", ARK_GRID_FACTOR, setSlotCore(5, "속도", Models::ArkCoreGrade::CORE_ANCIENT, 14), setSlotCore(5, "속도", Models::ArkCoreGrade::CORE_ANCIENT, 20), 1.0, 1.0 },   // 전투력에 안 들어감
            { "슬롯 0 → 1", ENGRAVING_FACTOR, setSlot(0), setSlot(1), 1.1575 / 1.15, oneStep },   // 첫 레벨
            { "슬롯 1 → 2", ENGRAVING_FACTOR, setSlot(1), setSlot(2), 1.165 / 1.1575, oneStep },   // 다음 레벨
            { "슬롯 0 → 7", ENGRAVING_FACTOR, setSlot(0), setSlot(7), 1.2025 / 1.15, sevenSteps },   // 0레벨에서 최고 레벨
            { "각인서 +1단계", ENGRAVING_FACTOR, setBook(0), setBook(1), 1.1575 / 1.15, oneStep },   // 각인서
            { "코어 유물 → 고대", ARK_GRID_FACTOR, setCore(Models::ArkCoreGrade::CORE_RELIC, 17), setCore(Models::ArkCoreGrade::CORE_ANCIENT, 17), 1.085 / 1.075, 1.009949 },   // 코어 등급
            { "코어 17 → 20P", ARK_GRID_FACTOR, setCore(Models::ArkCoreGrade::CORE_RELIC, 17), setCore(Models::ArkCoreGrade::CORE_RELIC, 20), 1.080 / 1.075, 1.003908 },   // 코어 포인트
            { "젬 60 → 72레벨 (딜러 공격력 · 서포터 아군 피해 강화)", ARK_GRID_FACTOR, setGems(60), setGems(72), 1.006295, 1.005495 } } };   // 경우 표
        for (const SetupCase& testCase : cases)   // 경우마다
        {
            std::array<double, 2> ratios{};   // 딜러 · 서포터 요소 배율
            bool isTotal{ true };             // 총 배율 = 요소 배율
            for (std::size_t role{}; role < ratios.size(); ++role)   // 역할마다
            {
                Core::PhaseCombatState before{ MakeSetupState(role != 0) };   // 바꾸기 전
                testCase.m_before(before);                                    // 전 값
                Core::PhaseCombatState after{ before };                       // 바꾼 뒤
                testCase.m_after(after);                                      // 뒤 값
                const Core::PhaseCombatResult result{ Core::CalculatePhaseCombat(std::nullopt, before, after) };   // 계산
                ratios[role] = result.m_ratios[testCase.m_factor];            // 요소 배율
                isTotal = isTotal && isNear(result.m_totalRatio, ratios[role], TABLE_TOLERANCE);   // 다른 요소는 안 바뀜
            }
            reporter.Check(isTotal && isNear(ratios[0], testCase.m_dealer, RATIO_TOLERANCE) && isNear(ratios[1], testCase.m_supporter, RATIO_TOLERANCE),   // 딜러 · 서포터 · 총 배율
                std::format("2부 각인 · 그리드 · {} (딜러 {:.6f} · 서포터 {:.6f})", testCase.m_name, testCase.m_dealer, testCase.m_supporter),   // 검사 이름
                std::format("딜러 {:.6f} · 서포터 {:.6f} · 총 배율 일치 {}", ratios[0], ratios[1], isTotal));   // 실제 값
        }

        // 현재 = 목표 · 데이터 없음이면 정확히 1.0
        bool isExactOne{ true };   // 네 경우 모두
        for (const bool isSupporter : { false, true })   // 역할마다
        {
            Core::PhaseCombatState filled{ MakeSetupState(isSupporter) };   // 값이 있는 상태
            filled.m_engravings[0].m_slotLevel = 7;                         // 0이 아닌 값
            Core::PhaseCombatState empty;                                   // 각인 · 코어 · 젬이 없는 상태
            empty.m_isSupporter = isSupporter;                              // 역할
            for (const Core::PhaseCombatState* state : { &filled, &empty })   // 두 상태
            {
                const Core::PhaseCombatResult result{ Core::CalculatePhaseCombat(std::nullopt, *state, *state) };   // 현재 = 목표
                isExactOne = isExactOne && result.m_ratios[ENGRAVING_FACTOR] == 1.0 && result.m_ratios[ARK_GRID_FACTOR] == 1.0 && result.m_totalRatio == 1.0;   // 정확히 1
            }
            const Core::PhaseMeasure measure{ Core::MeasurePhaseState(empty) };   // 빈 상태 요소 값
            isExactOne = isExactOne && measure.m_engravingFactor == 1.0 && measure.m_arkGridFactor == 1.0;   // 요소 값도 1
        }
        reporter.Check(isExactOne, "2부 각인 · 그리드 · 현재 = 목표 · 데이터 없음이면 정확히 1.0 (딜러 · 서포터)");   // 결과

        // 젬 효과 레벨 합 → % (효과 번호, 레벨, 기대 %)
        struct GemCase { std::size_t m_effect; int m_level; double m_percent; };   // 한 경우
        constexpr std::array<GemCase, 6> GEM_CASES{ { { 0, 60, 3.25 }, { 1, 52, 4.20 }, { 2, 60, 6.50 }, { 3, 60, 10.00 }, { 4, 60, 7.80 }, { 5, 60, 3.15 } } };   // 기대 표
        std::string gemDetail;   // 실제 값
        bool isGemTable{ true }; // 모두 일치
        for (const GemCase& testCase : GEM_CASES)   // 경우마다
        {
            const double percent{ Data::GetArkGemPercent(testCase.m_effect, testCase.m_level) };   // 실제 %
            isGemTable = isGemTable && isNear(percent, testCase.m_percent, TABLE_TOLERANCE);       // 일치
            gemDetail += std::format("{:.2f} ", percent);                                          // 기록
        }
        reporter.Check(isGemTable, "2부 수치표 · 젬 효과 % (0/60=3.25 · 1/52=4.20 · 2/60=6.50 · 3/60=10.00 · 4/60=7.80 · 5/60=3.15)", gemDetail);   // 결과

        // 잠금: 유물 아닌 각인 · 딜러의 낙인력
        constexpr std::size_t BRAND_EFFECT{ 3 };     // 낙인력 효과 번호
        Core::PhaseEngraving legendBook{ "원한", 2, 3, false };   // 유물이 아닌 각인
        const Core::PhaseEngraving legendBookBefore{ legendBook };   // 바꾸기 전
        Core::PhaseCombatState dealer{ MakeSetupState(false) };   // 딜러
        const Core::PhaseCombatState dealerBefore{ dealer };      // 바꾸기 전
        const bool isLockedBook{ !Core::ApplyEngraving(legendBook, 4, 7) && legendBook == legendBookBefore };   // 각인 잠금
        const bool isLockedGem{ !Core::ApplyArkGemLevel(dealer, BRAND_EFFECT, 120) && dealer == dealerBefore };   // 딜러 낙인력 잠금
        reporter.Check(isLockedBook && isLockedGem, "2부 각인 · 그리드 · 잠금 (유물 아닌 각인 · 딜러 낙인력 → false · 값 그대로)",   // 결과 판정
            std::format("각인 {} · 낙인력 {}", isLockedBook, isLockedGem));   // 결과

        // 범위를 넘는 목표는 맞춤
        Core::PhaseCombatState clamped{ MakeSetupState(false) };   // 바꿀 상태
        const bool isBookClamped{ Core::ApplyEngraving(clamped.m_engravings[0], 9, -1) && clamped.m_engravings[0].m_bookLevel == 4 && clamped.m_engravings[0].m_slotLevel == 0 };   // 각인 범위
        Core::ApplyArkCore(clamped.m_arkCores[0], Models::ArkCoreGrade::CORE_ANCIENT, 30);   // 범위를 넘는 포인트
        const bool isCoreClamped{ clamped.m_arkCores[0].m_points == 20 && clamped.m_arkCores[0].m_grade == Models::ArkCoreGrade::CORE_ANCIENT };   // 코어 범위
        const bool isGemClamped{ Core::ApplyArkGemLevel(clamped, 0, 999) && clamped.m_arkGemLevels[0] == Data::MAX_ARK_GEM_LEVEL };   // 젬 범위
        reporter.Check(isBookClamped && isCoreClamped && isGemClamped, "2부 각인 · 그리드 · 목표 범위 (각인서 9 → 4 · 슬롯 −1 → 0 · 30P → 20 · 젬 999 → 120)",   // 결과 판정
            std::format("각인 {} · 코어 {} · 젬 {}", isBookClamped, isCoreClamped, isGemClamped));   // 결과
    }

    // 각인 · 아크 그리드 목표 저장 → 글자 → 읽기 → 복원 (파일은 만들지 않음)
    void CheckPhaseSetupStore(Reporter& reporter)   // 각인 · 아크 그리드 저장 검사
    {
        const auto keys{ [](const Services::JSONValue& root) {   // 2부 묶음에 새 키가 있는지
            const Services::JSONValue& phase{ root.FindMember("Phase2") };   // 2부 묶음
            std::size_t count{};   // 있는 새 키 수
            for (const std::string_view key : { "Engravings", "ArkCores", "ArkGems" }) count += phase.FindMember(key).GetType() == Services::JSONType::NULL_VALUE ? 0 : 1;   // 키마다
            return count; } };   // 개수
        const auto save{ [](const Core::PhaseCombatState& current, const Core::PhaseCombatState& target) {   // 목표 → 저장 글자
            Services::CombatSimulatorSettings settings;   // 빈 설정
            settings.m_phase.m_characterName = "테스트";   // 이름이 있어야 2부 묶음을 씀 (앱도 조회한 이름을 넣음)
            Views::StoreTargets(current, target, settings.m_phase);   // 목표 기록
            return Services::CombatSimulatorStore::BuildJSONText(settings, Services::JSONValue{}); } };   // 글자

        for (const bool isSupporter : { false, true })   // 역할마다
        {
            const Core::PhaseCombatState current{ MakeSetupState(isSupporter) };   // 현재
            Core::PhaseCombatState target{ current };   // 목표
            Core::ApplyArkCore(target.m_arkCores[0], Models::ArkCoreGrade::CORE_ANCIENT, 19);   // 코어 적용
            const bool isApplied{ Core::ApplyEngraving(target.m_engravings[0], 3, 5)   // 각인 적용
                && Core::ApplyArkGemLevel(target, isSupporter ? 5 : 0, 88) };   // 세 묶음 모두 바꿈
            const Services::JSONValue root{ Services::ParseJSONText(save(current, target)) };   // 저장 글자 다시 파싱
            const Services::CombatSimulatorSettings again{ Services::CombatSimulatorStore::ReadSettings(root) };   // 읽기
            Core::PhaseCombatState restored{ current };   // 다시 조회한 상태
            Views::RestoreTargets(again.m_phase, restored);   // 복원
            reporter.Check(isApplied && keys(root) == 3 && restored == target,   // 바꿈 · 새 키 · 복원 결과
                std::format("저장 파일 · 2부 각인 · 그리드 목표 왕복 ({})", isSupporter ? "서포터" : "딜러"),   // 검사 이름
                std::format("바꿈 {} · 새 키 {} · 같음 {}", isApplied, keys(root), restored == target));   // 결과

            const Services::JSONValue unchanged{ Services::ParseJSONText(save(current, current)) };   // 안 바꾼 저장
            reporter.Check(keys(unchanged) == 0 && unchanged.FindMember("Phase2").GetType() == Services::JSONType::OBJECT_VALUE, std::format("저장 파일 · 2부 각인 · 그리드 · 안 바꾸면 새 키 없음 ({})", isSupporter ? "서포터" : "딜러"), std::format("새 키 {}", keys(unchanged)));   // 결과

            Core::PhaseCombatState swapped{ current };   // 각인 · 코어를 다른 것으로 바꾼 캐릭터
            swapped.m_engravings[0].m_name = "돌격대장";   // 다른 각인
            swapped.m_arkCores[0].m_name = "다른 코어";    // 다른 코어
            const Core::PhaseCombatState swappedBefore{ swapped };   // 복원 전
            Views::RestoreTargets(again.m_phase, swapped);   // 복원
            reporter.Check(swapped.m_engravings == swappedBefore.m_engravings && swapped.m_arkCores == swappedBefore.m_arkCores,   // 각인 · 코어가 그대로인지
                std::format("저장 파일 · 2부 각인 · 그리드 · 이름이 달라지면 목표를 넣지 않음 ({})", isSupporter ? "서포터" : "딜러"));   // 결과
        }

        // 새 키가 없는 예전 파일
        const std::string oldInput{ R"({"CharacterName":"테스트","Phase2":{"CharacterName":"테스트","Prowess":120,"GemTargets":[10],"Slots":[],"Polish":[],"Refine":[]}})" };   // 예전 모양
        const Services::CombatSimulatorSettings old{ Services::CombatSimulatorStore::ReadSettings(Services::ParseJSONText(oldInput)) };   // 읽기
        Core::PhaseCombatState kept{ MakeSetupState(false) };   // 현재
        Views::RestoreTargets(old.m_phase, kept);   // 복원
        reporter.Check(old.m_phase.m_engravingTargets.empty() && old.m_phase.m_arkCoreTargets.empty() && old.m_phase.m_arkGemTargets.empty() && kept == MakeSetupState(false),   // 빈 목록 · 현재 유지
            "저장 파일 · 2부 각인 · 그리드 · 새 키 없는 예전 파일 (빈 목록 · 현재 유지)");   // 결과

        // 범위 밖 · 문자 · 이름 없음: 예외 없이 맞추거나 건너뜀
        const std::string badInput{ R"({"Phase2":{"Engravings":[{"Name":"원한","Book":99,"Slot":"일곱"},{"Book":1}],"ArkCores":[{"Name":"시험 코어"},{"Index":0,"Name":"시험 코어","Grade":1,"Points":99}],"ArkGems":[{"Name":"공격력","Level":999},{"Name":"추가 피해"},{"Name":"모름","Level":5}]}})" };   // 이상한 값
        const Services::CombatSimulatorSettings bad{ Services::CombatSimulatorStore::ReadSettings(Services::ParseJSONText(badInput)) };   // 읽기
        Core::PhaseCombatState guarded{ MakeSetupState(false) };   // 현재
        Views::RestoreTargets(bad.m_phase, guarded);   // 복원
        const bool isBad{ guarded.m_engravings[0].m_bookLevel == 4 && guarded.m_engravings[0].m_slotLevel == 0   // 각인서만 4로 맞춤
            && guarded.m_arkCores[0] == MakeSetupState(false).m_arkCores[0]   // 전설 목표 등급은 거절
            && guarded.m_arkGemLevels[0] == Models::CombatPhaseData::MAX_ARK_GEM_LEVEL && guarded.m_arkGemLevels[1] == MakeSetupState(false).m_arkGemLevels[1] };   // 젬 120 · 레벨 없는 효과는 그대로
        reporter.Check(isBad, "저장 파일 · 2부 각인 · 그리드 · 이상한 값 (99단계 → 4 · 문자 · 이름 없음 · 전설 등급 · 젬 999 → 120 · 모르는 효과)",   // 결과 판정
            std::format("각인 {}/{} · 코어 {}P · 젬 {}", guarded.m_engravings[0].m_bookLevel, guarded.m_engravings[0].m_slotLevel, guarded.m_arkCores[0].m_points, guarded.m_arkGemLevels[0]));   // 결과
    }

    namespace  // 이 파일에서만 쓰는 상수 · 도우미
    {
        // 옵션 다시 뽑기를 가장 단순하게 다시 계산 (35 × 35 × 35를 순서대로 전부, 합치기 · 순열 묶기 없음)
        [[nodiscard]] Services::RerollOutcome CalculateRerollNaive(const Core::PhaseCombatState& current, std::size_t slotIndex)   // 검산용 전수 계산
        {
            namespace Data = Models::CombatPhaseData;       // 2부 수치 데이터
            namespace Infusion = Models::InfusionData;      // 마력 주입 확률
            constexpr double GAIN_LIMIT{ 1e-9 };            // 이보다 커야 오른 것으로 봄
            struct Option { Data::EnchantKind m_kind; Data::EnchantGrade m_grade; double m_chance; };   // 줄 하나의 결과
            std::vector<Option> options;                    // 종류 7 × 등급 5
            for (const Data::EnchantKind kind : Infusion::GetOptionKinds())   // 종류마다
            {
                for (std::size_t grade{}; grade < Data::ENCHANT_GRADE_COUNT; ++grade)   // 등급마다
                {
                    const Data::EnchantGrade enchantGrade{ static_cast<Data::EnchantGrade>(grade) };   // 등급 값
                    const double chance{ static_cast<double>(Infusion::GetKindChance(kind)) / Infusion::PROBABILITY_SCALE
                        * static_cast<double>(Infusion::GetGradeChance(enchantGrade)) / Infusion::PROBABILITY_SCALE };   // 줄 확률
                    options.push_back(Option{ current.m_isSupporter ? Infusion::ToSupportKind(kind) : kind, enchantGrade, chance });   // 서포터는 지원 종류
                }
            }
            Core::PhaseCombatState target{ current };       // 목표 상태
            Core::PhaseSlot& slot{ target.m_slots.at(slotIndex) };   // 다시 뽑을 부위
            slot.m_lines.resize(static_cast<std::size_t>(Infusion::LINE_COUNT));   // 주입 결과는 3줄
            Services::RerollOutcome outcome;                    // 합계
            for (const Option& first : options)             // 첫 줄
            {
                Data::EnchantKind kind{ first.m_kind };     // 첫 줄 종류
                Core::ApplyEnchantLine(slot, 0, kind, first.m_grade);   // 첫 줄 반영
                for (const Option& second : options)        // 둘째 줄
                {
                    Core::ApplyEnchantLine(slot, 1, second.m_kind, second.m_grade);   // 둘째 줄 반영
                    for (const Option& third : options)     // 셋째 줄
                    {
                        Core::ApplyEnchantLine(slot, 2, third.m_kind, third.m_grade);   // 셋째 줄 반영
                        const double gain{ Core::CalculatePhaseCombat(std::nullopt, current, target).m_totalRatio - 1.0 };   // 오른 비율
                        if (gain <= GAIN_LIMIT) continue;   // 안 오르면 제외
                        const double chance{ first.m_chance * second.m_chance * third.m_chance };   // 이 결과의 확률
                        outcome.m_successChance += chance;  // 성공 확률
                        outcome.m_expectedGain += gain * chance;   // 기대 상승
                    }
                }
            }
            return outcome;                                 // 검산 결과
        }
    }

    // 골드당 전투력 순위: 보석 · 위상 · 옵션 다시 뽑기 항목, 정렬과 경계
    void CheckCombatEfficiency(Reporter& reporter, const std::filesystem::path& reportPath)   // 순위 검사 본체
    {
        namespace Data = Models::CombatPhaseData;       // 2부 수치 데이터
        const std::optional<std::filesystem::path> fixture{ SecondUpdateFixture::FindFixture(reportPath.parent_path(), SecondUpdateFixture::ARMORY_FILE) };   // 축소본
        if (!fixture.has_value()) { reporter.Check(true, "골드당 전투력 순위 · 축소본 (건너뜀)", "축소본 없음"); return; }   // 데이터 없는 PC
        const Models::CharacterArmory armory{ Services::ParseArmory(SecondUpdateFixture::ReadText(*fixture)) };   // 실제 앱 해석기
        const Core::PhaseCombatState current{ Core::BuildPhaseState(armory) };   // 현재 상태
        const std::vector<bool>& bounds{ armory.m_gemBounds };   // 귀속 여부

        // 귀속 보석 해석
        constexpr std::size_t GEM_COUNT{ 11 };          // 장착 보석 수
        constexpr std::ptrdiff_t BOUND_COUNT{ 8 };      // 귀속 수
        constexpr std::ptrdiff_t TRADABLE_COUNT{ 3 };   // 거래 가능 수
        const std::ptrdiff_t boundCount{ std::ranges::count(bounds, true) };       // 실제 귀속 수
        const std::ptrdiff_t tradableCount{ std::ranges::count(bounds, false) };   // 실제 거래 가능 수
        reporter.Check(bounds.size() == GEM_COUNT && boundCount == BOUND_COUNT && tradableCount == TRADABLE_COUNT, "골드당 순위 · 축소본 귀속 보석 (11개 중 귀속 8 · 거래 가능 3)",
            std::format("크기 {} · 귀속 {} · 거래 가능 {}", bounds.size(), boundCount, tradableCount));   // 실제 값

        constexpr int LOWER_GEM_LEVEL{ 8 };                   // 낀 보석 레벨
        constexpr int UPPER_GEM_LEVEL{ 9 };                  // 올릴 레벨
        constexpr std::int64_t LOW_PRICE{ 282'990 };    // 8레벨 최저가
        constexpr std::int64_t HIGH_PRICE{ 829'999 };   // 9레벨 최저가
        constexpr double RELIC_CORE_PRICE{ 1066.0 };    // 보구 마력핵 시세
        constexpr double ACCESSORY_CORE_PRICE{ 592.0 };   // 장신구 마력핵 시세
        Services::EfficiencyPrices prices;                  // 시세
        prices.m_gemPrices = { { LOWER_GEM_LEVEL, LOW_PRICE }, { UPPER_GEM_LEVEL, HIGH_PRICE } };   // 보석 시세
        prices.m_corePrices.at(static_cast<std::size_t>(Data::EnchantGroup::GROUP_RELIC)) = RELIC_CORE_PRICE;           // 보구
        prices.m_corePrices.at(static_cast<std::size_t>(Data::EnchantGroup::GROUP_ACCESSORY)) = ACCESSORY_CORE_PRICE;   // 장신구
        constexpr double REFINE_TEST_PRICE{ 100.0 };     // 재련 재료 시험 단가 (모든 재료를 알게 함)
        prices.m_refinePrices.m_prices.fill(REFINE_TEST_PRICE);   // 재련 재료 시세

        const std::vector<Services::EfficiencyItem> items{ Services::BuildEfficiencyItems(current, bounds, prices) };   // 전체 순위
        const auto findItem{ [](const std::vector<Services::EfficiencyItem>& list, auto condition) -> const Services::EfficiencyItem* {   // 조건에 맞는 첫 항목
            const auto found{ std::ranges::find_if(list, condition) };   // 찾기
            return found == list.end() ? nullptr : &*found;              // 없으면 빈 포인터
        } };

        // 보석 항목 4묶음
        constexpr double GAIN_TOLERANCE{ 5e-5 };        // % 표기 오차 (소수 넷째 자리)
        constexpr double PER_PERCENT_TOLERANCE{ 1.0 };  // 1%당 골드 오차
        struct GemCase { Core::PhaseGemSlot m_slot; bool m_isBound; std::size_t m_count; double m_gain; double m_gold; std::optional<double> m_perPercent; };   // 기대값
        constexpr double LOWER_PERCENT{ 9.50 };   // 8레벨일 때 기본 공격력 % 합
        constexpr double UPPER_PERCENT{ 9.70 };   // 하나를 9레벨로 (0.8 → 1.0)
        const double gemGain{ (SecondUpdateFixture::WithOrb((1.0 + UPPER_PERCENT / 100.0) / (1.0 + LOWER_PERCENT / 100.0)   // 공격력 몫
            * std::exp(ExpectedRates::DEALER_GEM_LOGS[9] - ExpectedRates::DEALER_GEM_LOGS[8])) - 1.0) * 100.0 };   // 보석 하나 8 → 9 상승 % (0.5641 → 보주 점수를 빼고 0.5493)
        const double tradePerPercent{ static_cast<double>(HIGH_PRICE - LOW_PRICE) / gemGain };   // 거래 가능 1%당 골드 (995,792)
        const std::array<GemCase, 4> gemCases{ {
            { Core::PhaseGemSlot::GEM_DAMAGE, false, 2, gemGain, static_cast<double>(HIGH_PRICE - LOW_PRICE), tradePerPercent },   // 피해 거래 가능
            { Core::PhaseGemSlot::GEM_DAMAGE, true, 4, gemGain, static_cast<double>(HIGH_PRICE), std::nullopt },                // 피해 귀속
            { Core::PhaseGemSlot::GEM_HASTE, false, 1, gemGain, static_cast<double>(HIGH_PRICE - LOW_PRICE), tradePerPercent },    // 가속 거래 가능
            { Core::PhaseGemSlot::GEM_HASTE, true, 4, gemGain, static_cast<double>(HIGH_PRICE), std::nullopt } } };             // 가속 귀속
        bool isGemItems{ true };                        // 모두 일치
        std::string gemDetail;                          // 실제 값
        for (const GemCase& testCase : gemCases)        // 묶음마다
        {
            const Services::EfficiencyItem* item{ findItem(items, [&testCase](const Services::EfficiencyItem& entry) {   // 칸 · 귀속이 같은 보석 항목
                return entry.m_kind == Services::EfficiencyKind::EFFICIENCY_GEM && entry.m_gemSlot == testCase.m_slot && entry.m_isBound == testCase.m_isBound; }) };   // 보석 항목 일치 조건
            if (item == nullptr || !item->m_gold.has_value() || !item->m_goldPerPercent.has_value()) { isGemItems = false; gemDetail += "없음 / "; continue; }   // 항목 없음
            const double perPercent{ testCase.m_perPercent.value_or(testCase.m_gold / item->m_gainPercent) };   // 귀속은 골드 ÷ 상승
            isGemItems = isGemItems && item->m_from == LOWER_GEM_LEVEL && item->m_to == UPPER_GEM_LEVEL && item->m_count == testCase.m_count
                && std::abs(item->m_gainPercent - testCase.m_gain) < GAIN_TOLERANCE && std::abs(*item->m_gold - testCase.m_gold) < PER_PERCENT_TOLERANCE
                && std::abs(*item->m_goldPerPercent - perPercent) < PER_PERCENT_TOLERANCE;   // 값 비교
            gemDetail += std::format("×{} +{:.4f}% {:.0f}G 1%당 {:.0f} / ", item->m_count, item->m_gainPercent, *item->m_gold, *item->m_goldPerPercent);   // 실제 값
        }
        reporter.Check(isGemItems, std::format("골드당 순위 · 보석 8 → 9 (피해 · 가속 +{:.4f}% · 거래 가능 1%당 {:.0f} G · 귀속 829,999 G · 묶음 2/4/1/4)", gemGain, tradePerPercent), gemDetail);   // 결과
        const std::vector<int> levels{ Services::GetNeededGemLevels(current, bounds) };   // 조회할 레벨
        reporter.Check(levels == std::vector<int>{ LOWER_GEM_LEVEL, UPPER_GEM_LEVEL }, "골드당 순위 · 조회할 보석 레벨 {8, 9}", std::format("개수 {}", levels.size()));   // 결과

        // 옵션 다시 뽑기: 기대값 3부위
        constexpr double CHANCE_TOLERANCE{ 5e-7 };      // 확률 오차 (소수 여섯째 자리)
        constexpr double EXPECTED_TOLERANCE{ 5e-9 };    // 기대 상승 오차 (소수 여덟째 자리)
        const auto findSlot{ [&current](std::string_view type) {   // 종류로 부위 번호 찾기
            return static_cast<std::size_t>(std::ranges::distance(current.m_slots.begin(), std::ranges::find(current.m_slots, type, &Core::PhaseSlot::m_type))); } };
        struct RerollCase { std::string_view m_type; double m_chance; double m_gain; };   // 기대값
        constexpr std::array<RerollCase, 3> REROLL_CASES{ { { "팔찌", 0.073428, 0.000112039 }, { "목걸이", 0.013466, 0.000014735 }, { "성물", 0.339554, 0.001387298 } } };   // 따로 계산한 값 (기대 상승은 보주 점수를 빼기 전)
        bool isReroll{ true };                          // 모두 일치
        std::string rerollDetail;                       // 실제 값
        for (const RerollCase& testCase : REROLL_CASES)   // 부위마다
        {
            const std::size_t index{ findSlot(testCase.m_type) };   // 부위 번호
            const Services::RerollOutcome outcome{ Services::CalculateReroll(current, index) };   // 앱 계산
            isReroll = isReroll && index < current.m_slots.size() && std::abs(outcome.m_successChance - testCase.m_chance) < CHANCE_TOLERANCE
                && std::abs(outcome.m_expectedGain - testCase.m_gain * (1.0 - SecondUpdateFixture::ORB_SHARE)) < EXPECTED_TOLERANCE;   // 값 비교
            rerollDetail += std::format("{} P {:.6f} G {:.8f} / ", testCase.m_type, outcome.m_successChance, outcome.m_expectedGain);   // 실제 값
        }
        reporter.Check(isReroll, "골드당 순위 · 옵션 다시 뽑기 (팔찌 · 목걸이 · 성물 성공 확률 · 기대 상승)", rerollDetail);   // 결과

        // 전수 계산으로 검산 (딜러 성물, 서포터 목걸이)
        constexpr double NAIVE_TOLERANCE{ 1e-9 };       // 두 계산의 허용 차이
        const auto compareNaive{ [&reporter, NAIVE_TOLERANCE](const Core::PhaseCombatState& state, std::size_t index, std::string_view name) {   // 앱 ↔ 전수 비교
            const Services::RerollOutcome fast{ Services::CalculateReroll(state, index) };    // 앱 계산
            const Services::RerollOutcome naive{ CalculateRerollNaive(state, index) };    // 전수 계산
            reporter.Check(fast.m_successChance > 0.0 && std::abs(fast.m_successChance - naive.m_successChance) < NAIVE_TOLERANCE
                && std::abs(fast.m_expectedGain - naive.m_expectedGain) < NAIVE_TOLERANCE, name,
                std::format("앱 P {:.9f} G {:.11f} · 전수 P {:.9f} G {:.11f}", fast.m_successChance, fast.m_expectedGain, naive.m_successChance, naive.m_expectedGain));   // 실제 값
        } };
        compareNaive(current, findSlot("성물"), "골드당 순위 · 다시 뽑기 = 35×35×35 전수 계산 (딜러 성물)");   // 딜러
        Core::PhaseCombatState supporter{ current };    // 같은 장비의 서포터
        supporter.m_isSupporter = true;                 // 역할만 바꿈
        compareNaive(supporter, findSlot("목걸이"), "골드당 순위 · 서포터는 지원 줄로 다시 뽑기 (전수 계산과 같음)");   // 서포터

        // 위상 비용
        constexpr double PHASE_GOLD_TOLERANCE{ 0.1 };   // 골드 오차
        struct PhaseCase { std::string_view m_type; int m_from; double m_gold; };   // 기대값
        constexpr std::array<PhaseCase, 2> PHASE_CASES{ { { "목걸이", 1, 200'953.5 }, { "인장", 4, 437'325.9 } } };   // 평균 비용
        bool isPhaseGold{ true };                       // 모두 일치
        std::string phaseDetail;                        // 실제 값
        for (const PhaseCase& testCase : PHASE_CASES)   // 부위마다
        {
            const Services::EfficiencyItem* item{ findItem(items, [&testCase](const Services::EfficiencyItem& entry) {   // 그 부위의 위상 항목
                return entry.m_kind == Services::EfficiencyKind::EFFICIENCY_PHASE && entry.m_slotName == testCase.m_type; }) };   // 위상 항목 일치 조건
            const double gold{ item != nullptr ? item->m_gold.value_or(0.0) : 0.0 };   // 실제 비용
            isPhaseGold = isPhaseGold && item != nullptr && item->m_from == testCase.m_from && item->m_to == testCase.m_from + 1 && std::abs(gold - testCase.m_gold) < PHASE_GOLD_TOLERANCE;   // 비교
            phaseDetail += std::format("{} {:.1f} G / ", testCase.m_type, gold);   // 실제 값
        }
        reporter.Check(isPhaseGold, "골드당 순위 · 위상 평균 비용 (목걸이 1 → 2 200,953.5 G · 인장 4 → 5 437,325.9 G)", phaseDetail);   // 결과

        // 정렬: 상태(이득 → 시세 있음 → 시세 없음) 순, 시세가 있으면 1%당 골드 오름차순
        const auto isSorted{ [](const std::vector<Services::EfficiencyItem>& list) {   // 순서 확인
            return std::ranges::is_sorted(list, [](const Services::EfficiencyItem& left, const Services::EfficiencyItem& right) {   // 앞뒤 비교
                if (left.m_priceState != right.m_priceState) return left.m_priceState < right.m_priceState;   // 상태 순
                return left.m_priceState == Services::EfficiencyPriceState::PRICE_KNOWN && *left.m_goldPerPercent < *right.m_goldPerPercent;   // 1%당 골드 순
            });
        } };
        const auto countState{ [](const std::vector<Services::EfficiencyItem>& list, Services::EfficiencyPriceState state) {   // 상태별 개수
            return std::ranges::count(list, state, &Services::EfficiencyItem::m_priceState); } };   // 시세 상태별 개수
        reporter.Check(!items.empty() && isSorted(items) && countState(items, Services::EfficiencyPriceState::PRICE_KNOWN) == std::ssize(items),   // 모두 시세를 아는 순위
            "골드당 순위 · 1%당 골드 오름차순", std::format("항목 {}", items.size()));   // 결과

        Services::EfficiencyPrices profitPrices{ prices };  // 9레벨이 8레벨보다 싼 시세
        profitPrices.m_gemPrices = { { LOWER_GEM_LEVEL, HIGH_PRICE }, { UPPER_GEM_LEVEL, LOW_PRICE } };   // 뒤바꿈
        const std::vector<Services::EfficiencyItem> profitItems{ Services::BuildEfficiencyItems(current, bounds, profitPrices) };   // 순위
        constexpr std::ptrdiff_t PROFIT_COUNT{ 2 };     // 거래 가능 묶음 수 (피해 · 가속)
        reporter.Check(profitItems.size() > 1 && isSorted(profitItems) && countState(profitItems, Services::EfficiencyPriceState::PRICE_PROFIT) == PROFIT_COUNT   // 이득 항목이 앞에 옴
            && profitItems[0].m_priceState == Services::EfficiencyPriceState::PRICE_PROFIT && !profitItems[0].m_isBound && !profitItems[0].m_goldPerPercent.has_value()   // 이득 항목 상태 · 귀속 여부
            && profitItems[1].m_priceState == Services::EfficiencyPriceState::PRICE_PROFIT && !profitItems[1].m_isBound,   // 둘째도 거래 가능한 이득 항목
            "골드당 순위 · 윗 레벨이 더 싸면 이득으로 맨 위", std::format("이득 {}", countState(profitItems, Services::EfficiencyPriceState::PRICE_PROFIT)));   // 결과

        Services::EfficiencyPrices gemOnly;                 // 마력핵 시세 없음
        gemOnly.m_gemPrices = prices.m_gemPrices;       // 보석만
        const std::vector<Services::EfficiencyItem> gemOnlyItems{ Services::BuildEfficiencyItems(current, bounds, gemOnly) };   // 순위
        const std::vector<Services::EfficiencyItem> noPriceItems{ Services::BuildEfficiencyItems(current, bounds, Services::EfficiencyPrices{}) };   // 시세가 아예 없음
        constexpr std::ptrdiff_t GEM_ITEM_KINDS{ 4 };   // 보석 묶음 수
        reporter.Check(isSorted(gemOnlyItems) && countState(gemOnlyItems, Services::EfficiencyPriceState::PRICE_KNOWN) == GEM_ITEM_KINDS   // 순위 순서 · 시세 있는 항목은 보석 묶음뿐
            && !gemOnlyItems.empty() && gemOnlyItems.back().m_priceState == Services::EfficiencyPriceState::PRICE_UNKNOWN && !gemOnlyItems.back().m_gold.has_value()   // 맨 아래는 시세를 모르는 항목 (골드 없음)
            && !noPriceItems.empty() && countState(noPriceItems, Services::EfficiencyPriceState::PRICE_UNKNOWN) == std::ssize(noPriceItems),   // 시세가 아예 없으면 전부 시세 모름
            "골드당 순위 · 시세 없는 항목은 맨 아래", std::format("보석만 {} 중 시세 있음 {}", gemOnlyItems.size(), countState(gemOnlyItems, Services::EfficiencyPriceState::PRICE_KNOWN)));   // 결과

        // 최고 단계 · 위상 정보 없음 · 빈 상태
        const auto countKind{ [](const std::vector<Services::EfficiencyItem>& list, Services::EfficiencyKind kind) {   // 종류별 개수
            return std::ranges::count(list, kind, &Services::EfficiencyItem::m_kind); } };   // 그 종류인 항목 수
        Core::PhaseCombatState maxState{ current };     // 최고 단계 상태
        std::ranges::fill(maxState.m_gemLevels, Data::MAX_GEM_LEVEL);   // 보석 12레벨
        for (Core::PhaseSlot& slot : maxState.m_slots) Core::ApplySlotPhase(slot, Data::MAX_PHASE);   // 11위상
        const std::vector<Services::EfficiencyItem> maxItems{ Services::BuildEfficiencyItems(maxState, bounds, prices) };   // 순위
        reporter.Check(countKind(maxItems, Services::EfficiencyKind::EFFICIENCY_GEM) == 0 && countKind(maxItems, Services::EfficiencyKind::EFFICIENCY_PHASE) == 0   // 더 올릴 보석 · 위상이 없음
            && countKind(maxItems, Services::EfficiencyKind::EFFICIENCY_REROLL) > 0 && Services::GetNeededGemLevels(maxState, bounds).empty(),   // 다시 뽑기는 남고, 시세가 필요한 보석도 없음
            "골드당 순위 · 12레벨 보석 · 11위상은 보석 · 위상 항목 없음 (다시 뽑기는 있음)", std::format("남은 항목 {}", maxItems.size()));   // 결과

        Core::PhaseCombatState unknownState{ current };   // 위상 정보 없는 상태
        for (Core::PhaseSlot& slot : unknownState.m_slots) slot.m_phase = 0;   // 위상 0
        const std::vector<Services::EfficiencyItem> unknownItems{ Services::BuildEfficiencyItems(unknownState, bounds, prices) };   // 순위
        const std::ptrdiff_t unknownGems{ countKind(unknownItems, Services::EfficiencyKind::EFFICIENCY_GEM) };         // 남은 보석 항목
        const std::ptrdiff_t unknownRefines{ countKind(unknownItems, Services::EfficiencyKind::EFFICIENCY_REFINE) };   // 남은 재련 항목
        reporter.Check(unknownGems > 0 && unknownRefines > 0 && unknownGems + unknownRefines == std::ssize(unknownItems),   // 위상 · 옵션 항목만 빠짐
            "골드당 순위 · 위상 0 부위는 빠짐 (보석 + 재련만 남음)", std::format("남은 {} · 보석 {} · 재련 {}", unknownItems.size(), unknownGems, unknownRefines));   // 결과
        const Core::PhaseCombatState emptyState;        // 빈 상태
        reporter.Check(Services::BuildEfficiencyItems(emptyState, {}, prices).empty() && Services::GetNeededGemLevels(emptyState, {}).empty(), "골드당 순위 · 빈 상태면 빈 목록");   // 결과

        // 걸린 시간 (화면 스레드에서 도는 계산이라 기록만, 판정하지 않음)
        using Clock = std::chrono::steady_clock;        // 시계
        constexpr int TIMING_RUNS{ 5 };                 // 반복 횟수
        double slowest{};                               // 가장 느린 시간
        double total{};                                 // 합
        for (int run{}; run < TIMING_RUNS; ++run)       // 반복
        {
            const Clock::time_point start{ Clock::now() };   // 시작
            const std::size_t count{ Services::BuildEfficiencyItems(current, bounds, prices).size() };   // 계산
            const double elapsed{ std::chrono::duration<double, std::milli>(Clock::now() - start).count() };   // 걸린 ms
            if (count == 0) return;                     // 결과를 써서 계산이 지워지지 않게 함
            slowest = std::max(slowest, elapsed);       // 최대
            total += elapsed;                           // 합
        }
        reporter.Note(std::format("골드당 순위 계산 시간 (부위 {}개, {}회): 평균 {:.1f} ms · 최대 {:.1f} ms", current.m_slots.size(), TIMING_RUNS, total / TIMING_RUNS, slowest));   // 기록
    }
}
