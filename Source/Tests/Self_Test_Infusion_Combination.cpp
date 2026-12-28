module LostArkMultiTool.Core.SelfTest.Checks;  // 자체 검사 · 마력 주입 조합별 기댓값

import std;  // 표준 라이브러리
import LostArkMultiTool.Core.SelfTest.Support;  // 검사 공통 도구
import LostArkMultiTool.Models.CombatPhaseData;  // 옵션 등급 · 묶음
import LostArkMultiTool.Models.InfusionData;  // 옵션 종류 수
import LostArkMultiTool.Services.InfusionCalculator;  // 한 번에 계산하는 확률
import LostArkMultiTool.Services.InfusionCombination;  // 조합 계산
import LostArkMultiTool.Views.InfusionCalculatorDisplay;  // 줄별 기댓값 글자
import LostArkMultiTool.Views.InfusionCalculatorView;  // 결과 칸 번호

namespace LostArkMultiTool::Core::SelfTest  // 자체 검사 네임스페이스
{
    // 조합별 기댓값: 개수 · 따로 계산한 값 · 기존 함수와 비교 · 잘못된 입력 · 골드 · 속도
    void CheckInfusionCombination(Reporter& reporter)
    {
        namespace Combination = Services::InfusionCombination;   // 조합 계산
        namespace Calc = Services::InfusionCalculator;           // 한 번에 계산
        namespace Table = Models::InfusionData;                  // 확률 표
        using Grade = Models::CombatPhaseData::EnchantGrade;     // 옵션 등급
        using Goals = std::vector<Combination::LineGoal>;        // 목표 줄들
        constexpr double SAME_TOLERANCE{ 1e-9 };                 // 두 함수가 같아야 하는 상대 오차
        constexpr double VALUE_TOLERANCE{ 2e-6 };                // 따로 계산해 둔 값의 상대 오차 (유효 숫자 7자리)
        constexpr int TRANSMUTES{ Table::MAX_TRANSMUTE_COUNT };  // 변성 최대 횟수
        const auto isClose{ [](double actual, double expected, double tolerance) { return std::abs(actual - expected) <= std::abs(expected) * tolerance; } };   // 상대 비교

        // 조합 개수
        const auto countGrades{ [](std::vector<std::size_t> kinds) { return Combination::EnumerateGrades(kinds).size(); } };   // 등급 조합 수
        reporter.Check(countGrades({ 0 }) == 5 && countGrades({ 0, 0 }) == 15 && countGrades({ 0, 1 }) == 25 && countGrades({ 0, 0, 0 }) == 35 && countGrades({ 0, 0, 1 }) == 75 && countGrades({ 0, 1, 2 }) == 125,   // 종류별
            "마력 주입 조합 · 등급 조합 5 · 15 · 25 · 35 · 75 · 125개");   // 결과

        // 종류 하나 = 한 번에 계산하는 함수와 같은 값 (종류 7 × 등급 5 × 줄 3 × 변성 유무)
        double worst{};   // 가장 큰 상대 차이
        int caseCount{};  // 비교한 경우 수
        for (std::size_t kind{}; kind < Table::OPTION_KIND_COUNT; ++kind)   // 종류마다
        {
            for (std::size_t grade{}; grade < Models::CombatPhaseData::ENCHANT_GRADE_COUNT; ++grade)   // 등급마다
            {
                for (int lines{ 1 }; lines <= Table::LINE_COUNT; ++lines)   // 줄 수마다
                {
                    for (const int transmutes : { 0, TRANSMUTES })   // 변성 유무
                    {
                        Calc::InfusionRequest request;                                    // 종류 선택 모양
                        std::ranges::fill(request.m_kinds, false);                        // 모두 끔
                        request.m_kinds[kind] = true;                                     // 이 종류만
                        const Calc::OptionChance single{ Calc::CalculateOptionChance(Calc::OptionGoal{ request.m_kinds, static_cast<Grade>(grade), lines }, transmutes) };   // 기존 함수
                        const Goals goals(static_cast<std::size_t>(lines), Combination::LineGoal{ kind, static_cast<Grade>(grade) });   // 같은 목표
                        const Combination::CombinationChance chance{ Combination::CalculateCombination(goals, transmutes) };   // 새 함수
                        worst = std::max({ worst, std::abs(chance.m_successChance / single.m_successChance - 1.0), transmutes == 0 ? 0.0 : std::abs(chance.m_transmutesPerInfusion / single.m_transmutesPerInfusion - 1.0) });   // 확률 · 변성 수
                        ++caseCount;   // 한 경우
                    }
                }
            }
        }
        reporter.Check(worst < SAME_TOLERANCE, "마력 주입 조합 · 종류 하나면 한 번에 계산하는 값과 같음", std::format("{}건 · 최대 차이 {:.2e}", caseCount, worst));   // 결과

        // 따로 계산한 값 (줄 상태 35가지를 묶지 않은 전수 계산, 변성 3회): 확률 · 평균 주입 · 제어기
        struct Expected { std::string_view m_name; Goals m_goals; double m_chance; double m_mean; double m_controllers; };   // 기대값
        const std::vector<Expected> expectations{   // 옵션 번호: 0 스킬 위력 · 1 스킬 피해 · 2 기본 공격력 · 3 힘민지 · 4 마나 · 5 물리 방어 · 6 마법 방어
            { "스위 최상급", { { 0, Grade::GRADE_HIGHEST } }, 0.04920465224, 20.323282, 46.08951 },   // 1줄
            { "스위 최상급 2줄", { { 0, Grade::GRADE_HIGHEST }, { 0, Grade::GRADE_HIGHEST } }, 0.0004600530756, 2173.6622, 679.3849 },   // 같은 종류
            { "스위 + 스피 최상급", { { 0, Grade::GRADE_HIGHEST }, { 1, Grade::GRADE_HIGHEST } }, 0.001340333623, 746.083, 382.679 },   // 다른 종류
            { "스위 최상급 + 스피 중급", { { 0, Grade::GRADE_HIGHEST }, { 1, Grade::GRADE_MIDDLE } }, 0.007372854449, 135.633, 160.599 },   // 등급이 다름
            { "스위 최상급 + 스위 중급", { { 0, Grade::GRADE_HIGHEST }, { 0, Grade::GRADE_MIDDLE } }, 0.004070436031, 245.674, 258.939 },   // 같은 종류 · 다른 등급
            { "스위 최상급 + 스피 상급 + 힘민지 하급", { { 0, Grade::GRADE_HIGHEST }, { 1, Grade::GRADE_HIGH }, { 3, Grade::GRADE_LOW } }, 0.0009502453982, 1052.36, 281.735 },   // 3줄
            { "마나 + 물방 + 마방 최하급", { { 4, Grade::GRADE_LOWEST }, { 5, Grade::GRADE_LOWEST }, { 6, Grade::GRADE_LOWEST } }, 0.34944, 2.86172, 6.69414 } };   // 흔한 3줄
        constexpr double ROUNDED_TOLERANCE{ 5e-6 };   // 여섯 자리로 적어 둔 평균 · 제어기의 상대 오차
        for (const Expected& expected : expectations)   // 조합마다
        {
            const Combination::CombinationChance chance{ Combination::CalculateCombination(expected.m_goals, TRANSMUTES) };   // 계산
            Goals reversed{ expected.m_goals };   // 순서를 뒤집은 목표
            std::ranges::reverse(reversed);       // 뒤집기
            const bool isSameOrder{ isClose(Combination::CalculateCombination(reversed, TRANSMUTES).m_successChance, chance.m_successChance, SAME_TOLERANCE) };   // 순서 무관
            reporter.Check(isClose(chance.m_successChance, expected.m_chance, VALUE_TOLERANCE) && isClose(chance.m_mean, expected.m_mean, ROUNDED_TOLERANCE) && isClose(chance.m_controllers, expected.m_controllers, ROUNDED_TOLERANCE) && isSameOrder,   // 세 값 · 순서
                std::format("마력 주입 조합 · {} (전수 계산과 같음 · 순서 무관)", expected.m_name), std::format("확률 {:.10g} · 평균 {:.6g} · 제어기 {:.6g}", chance.m_successChance, chance.m_mean, chance.m_controllers));   // 결과
        }
        const double plainPair{ Combination::CalculateCombination(Goals{ { 0, Grade::GRADE_HIGHEST }, { 1, Grade::GRADE_HIGHEST } }, 0).m_successChance };   // 변성 없음
        reporter.Check(isClose(plainPair, 5.699169197e-05, VALUE_TOLERANCE), "마력 주입 조합 · 변성 없이 스위 + 스피 최상급 = 0.005699%", std::format("{:.10g}", plainPair));   // 결과

        // 잘못된 입력
        const auto isEmpty{ [](const Combination::CombinationChance& chance) { return chance.m_successChance == 0.0 && std::isinf(chance.m_mean) && !chance.m_median.has_value() && chance.m_controllers == 0.0; } };   // 이룰 수 없음
        reporter.Check(isEmpty(Combination::CalculateCombination(Goals{}, TRANSMUTES)) && isEmpty(Combination::CalculateCombination(Goals(4), TRANSMUTES)) && isEmpty(Combination::CalculateCombination(Goals{ { Table::OPTION_KIND_COUNT, Grade::GRADE_LOWEST } }, TRANSMUTES)),   // 0개 · 4개 · 없는 종류
            "마력 주입 조합 · 목표 0개 · 4개 · 없는 종류 = 확률 0");   // 결과

        // 골드 (스킬 위력 최상급 1줄)
        constexpr double CORE_PRICE{ 300.0 };   // 시험 마력핵 시세
        constexpr double GOLD_TOLERANCE{ 0.1 }; // 골드 비교 오차
        using Group = Models::CombatPhaseData::EnchantGroup;   // 보구 · 장신구
        const Combination::CombinationChance top{ Combination::CalculateCombination(expectations.front().m_goals, TRANSMUTES) };   // 기댓값
        const Combination::CombinationCost priced{ Combination::CalculateCost(top, Group::GROUP_ACCESSORY, CORE_PRICE) };           // 장신구 · 시세 있음
        const Combination::CombinationCost missing{ Combination::CalculateCost(top, Group::GROUP_RELIC, std::nullopt) };            // 보구 · 시세 없음
        reporter.Check(std::abs(priced.m_gold - 81293.13) < GOLD_TOLERANCE && !priced.m_isPriceMissing && std::abs(missing.m_gold - 60969.84) < GOLD_TOLERANCE && missing.m_isPriceMissing,   // 골드 · 시세 표시
            "마력 주입 조합 · 골드 (장신구 시세 300 = 81,293 · 보구 시세 없음 = 60,970)", std::format("{:.2f} · {:.2f}", priced.m_gold, missing.m_gold));   // 결과

        // 고른 줄 ↔ 등급 조합 행
        const Goals picked{ { 3, Grade::GRADE_LOW }, { 0, Grade::GRADE_HIGHEST }, { 0, Grade::GRADE_MIDDLE } };           // 화면 순서 (힘민지 하급 · 스위 최상급 · 스위 중급)
        const Goals sorted{ { 0, Grade::GRADE_MIDDLE }, { 0, Grade::GRADE_HIGHEST }, { 3, Grade::GRADE_LOW } };           // 표 순서
        const std::vector<Goals> gradeRows{ Combination::EnumerateGrades(std::vector<std::size_t>{ 0, 0, 3 }) };           // 표 행 75개
        Goals applied{ picked };   // 행을 누른 뒤 줄
        Combination::ApplyGrades(applied, Goals{ { 0, Grade::GRADE_LOWEST }, { 0, Grade::GRADE_HIGH }, { 3, Grade::GRADE_HIGHEST } });   // 스위 최하급 · 상급 · 힘민지 최상급
        const Goals expectedApplied{ { 3, Grade::GRADE_HIGHEST }, { 0, Grade::GRADE_LOWEST }, { 0, Grade::GRADE_HIGH } };   // 화면 순서는 그대로
        reporter.Check(Combination::SortGoals(picked) == sorted && std::ranges::count(gradeRows, sorted) == 1 && applied == expectedApplied && Combination::SortGoals(Goals{}).empty(),   // 정렬 · 행 찾기 · 등급 옮기기
            "마력 주입 줄별 기댓값 · 고른 줄이 등급 조합 한 행과 맞음 · 행을 누르면 같은 옵션 줄에 등급이 들어감");   // 결과

        // 줄별 기댓값 카드 글자 (스킬 위력 최상급 1줄 · 장신구 시세만 있음)
        const Views::InfusionCombinationSource source{ .m_corePrices = { std::nullopt, CORE_PRICE }, .m_useTransmute = true, .m_isSupporter = true };   // 칸 번호 = 보구 · 장신구
        const Views::InfusionLineResult lineResult{ Views::BuildLineResult(source, &top) };      // 고른 옵션 있음
        const Views::InfusionLineResult emptyResult{ Views::BuildLineResult(source, nullptr) };   // 모두 상관없음
        const auto at{ [](Views::InfusionLineStat stat) { return static_cast<std::size_t>(stat); } };   // 칸 번호
        reporter.Check(lineResult.m_hasGoal && std::ranges::none_of(lineResult.m_values, &std::wstring::empty) && lineResult.m_isCaution[at(Views::InfusionLineStat::LINE_RELIC_GOLD)]   // 값 7칸 · 보구 시세 없음
            && !lineResult.m_isCaution[at(Views::InfusionLineStat::LINE_ACCESSORY_GOLD)] && !lineResult.m_notice.empty() && !emptyResult.m_hasGoal && !emptyResult.m_guide.empty(),   // 장신구 시세 있음 · 안내
            "마력 주입 줄별 기댓값 · 값 7칸 · 시세 없는 골드만 주의 · 모두 상관없음이면 값 없음");   // 결과
        const std::vector<std::size_t> supportKinds{ 0, 0 };   // 스킬 위력 지원 두 줄
        const Goals pair{ { 0, Grade::GRADE_MIDDLE }, { 0, Grade::GRADE_HIGHEST } };   // 한 행
        const Views::InfusionCombinationTable gradeTable{ Views::BuildGradeTable(source, supportKinds, std::vector<Goals>{ pair }, std::vector<Combination::CombinationChance>{ top }) };   // 등급 조합 표
        reporter.Check(gradeTable.m_title == L"등급 조합 · 스킬 위력 지원 ×2" && gradeTable.m_rows.size() == 1 && gradeTable.m_rows.front().m_name == L"스위 지원 중급 · 스위 지원 최상급",   // 제목 · 행 이름
            "마력 주입 등급 조합 · 서포터 이름 (제목 · 행)");   // 결과

        // 속도: 옵션 하나를 바꿀 때마다 도는 계산 (서로 다른 3종 등급 조합 125개)
        constexpr std::chrono::milliseconds MAX_DURATION{ 2000 };   // Debug 빌드 기준 상한
        const auto start{ std::chrono::steady_clock::now() };       // 시작
        double sum{};                                               // 계산을 건너뛰지 않게 더함
        for (const Goals& goals : Combination::EnumerateGrades(std::vector<std::size_t>{ 0, 1, 2 })) sum += Combination::CalculateCombination(goals, TRANSMUTES).m_successChance;          // 등급 표
        const auto elapsed{ std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start) };   // 걸린 시간
        reporter.Check(sum > 0.0 && elapsed < MAX_DURATION, "마력 주입 조합 · 등급 조합 125개 계산 시간", std::format("{}ms", elapsed.count()));   // 결과
    }

    // ===== 위상 계산의 변성 경험치 · 즉시 상승 (기대값 = 경험치를 하나씩 옮기는 다른 방법으로 따로 구한 값) =====
    void CheckInfusionTransmutePhase(Reporter& reporter)
    {
        namespace Phase = Services::InfusionCalculator;   // 위상 · 옵션 계산 (짧게 쓰기)
        constexpr double TOLERANCE{ 2e-6 };               // 소수 여섯째 자리까지 받은 값의 허용 오차
        constexpr int FROM_PHASE{ 1 };                    // 시작 위상
        constexpr int TO_PHASE{ 11 };                     // 목표 위상
        constexpr std::array<double, 4> FIXED_MEANS{ 516.057361, 413.106362, 344.744985, 295.487023 };   // 주입마다 변성 0 ~ 3회일 때 1 → 11 평균
        const auto isNear{ [](double actual, double expected) { return std::abs(actual - expected) <= TOLERANCE; } };   // 절대 오차 비교

        // 주입마다 같은 횟수
        bool isFixed{ true };        // 평균 · 분포 합 · 구간 합이 모두 맞는지
        std::string fixedDetail;     // 실제 값
        for (std::size_t count{}; count < FIXED_MEANS.size(); ++count)   // 변성 수마다
        {
            Phase::TransmuteCounts counts{};   // 확률표
            counts[count] = 1.0;               // 항상 이만큼
            const Phase::PhasePlan plan{ Phase::CalculatePhase(FROM_PHASE, 0, TO_PHASE, counts) };   // 계산
            const double sum{ std::accumulate(plan.m_distribution.begin(), plan.m_distribution.end(), 0.0) };   // 분포 합
            double distributionMean{};   // 분포로 다시 구한 평균
            for (std::size_t tries{}; tries < plan.m_distribution.size(); ++tries) distributionMean += static_cast<double>(tries) * plan.m_distribution[tries];   // 주입 수 × 확률
            isFixed = isFixed && isNear(plan.m_mean, FIXED_MEANS[count]) && isNear(sum, 1.0) && isNear(distributionMean, plan.m_mean);   // 셋 다
            fixedDetail += std::format("{}회 {:.6f} (천장 {}) · ", count, plan.m_mean, plan.m_ceiling);   // 기록
        }
        reporter.Check(isFixed, "마력 주입 · 위상 1→11에 변성 0 ~ 3회 (평균 516.06 · 413.11 · 344.74 · 295.49 · 분포 합 1)", fixedDetail);   // 세부

        const Phase::PhasePlan partial{ Phase::CalculatePhase(3, 5000, 6, Phase::TransmuteCounts{ 0.0, 0.0, 0.0, 1.0 }) };   // 경험치가 있는 위상에서 시작
        reporter.Check(isNear(partial.m_mean, 59.322471), "마력 주입 · 경험치 5,000에서 3→6 · 변성 3회 (평균 59.322471)", std::format("{:.6f}", partial.m_mean));   // 세부

        // 옵션과 함께 (스킬 위력 상급 이상 1줄)
        Phase::InfusionRequest request;   // 기본 = 장신구 · 1 → 11 · 스킬 위력 상급 이상 1줄 · 변성 사용
        const Phase::InfusionPlan plain{ Phase::Calculate(request) };   // 옵션을 이룬 뒤 변성 안 씀
        request.m_phaseTransmuteCount = Models::InfusionData::MAX_TRANSMUTE_COUNT;   // 매번 3회
        const Phase::InfusionPlan full{ Phase::Calculate(request) };    // 옵션을 이룬 뒤에도 변성
        const Phase::BothPlan shortBoth{ Phase::CalculateBoth(1, 0, 3, full.m_option, 2) };   // 1 → 3 · 이룬 뒤 2회
        reporter.Check(isNear(plain.m_phase.m_mean, 324.914785) && isNear(plain.m_bothMean, 511.312257) && isNear(plain.m_controllersPerPart, 19.479244)
            && isNear(full.m_bothMean, 296.266099) && std::abs(full.m_controllersPerPart - 883.568933) <= TOLERANCE * 10.0
            && isNear(shortBoth.m_mean, 39.969528) && isNear(shortBoth.m_phaseFirstChance, 0.065166) && isNear(shortBoth.m_afterOptionMean, 31.733326),
            "마력 주입 · 옵션을 노리는 동안과 이룬 뒤의 변성 (둘 다 평균 511.31 / 296.27 · 제어기 19.48 / 883.57)",
            std::format("{:.6f} · {:.6f} · {:.6f} · {:.6f} · {:.6f} · {:.6f} · {:.8f} · {:.6f}", plain.m_phase.m_mean, plain.m_bothMean, plain.m_controllersPerPart, full.m_bothMean,
                full.m_controllersPerPart, shortBoth.m_mean, shortBoth.m_phaseFirstChance, shortBoth.m_afterOptionMean));   // 실제 값

        // 위상만 · 변성을 끄면 고른 횟수를 쓰지 않음
        request.m_kinds.fill(false);   // 옵션 목표 없음
        const Phase::InfusionPlan phaseOnly{ Phase::Calculate(request) };   // 매번 3회
        request.m_useTransmute = false;                                     // 변성 끔
        const Phase::InfusionPlan off{ Phase::Calculate(request) };         // 변성 없음
        reporter.Check(isNear(phaseOnly.m_bothMean, FIXED_MEANS.back()) && isNear(phaseOnly.m_controllersPerPart, phaseOnly.m_bothMean * 3.0)
            && isNear(off.m_bothMean, FIXED_MEANS.front()) && isNear(off.m_controllersPerPart, 0.0) && !Phase::UsesController(request, true),
            "마력 주입 · 위상만 올릴 때 변성 3회 (제어기 = 주입 × 3) · 변성을 끄면 0회", std::format("{:.6f} · {:.6f} · {:.6f} · {}", phaseOnly.m_bothMean, phaseOnly.m_controllersPerPart, off.m_bothMean, off.m_controllersPerPart));   // 세부
    }
}
