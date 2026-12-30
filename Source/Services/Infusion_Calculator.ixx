export module LostArkMultiTool.Services.InfusionCalculator;  // 마력 주입 계산기 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Models.CombatPhaseData;  // 옵션 종류 · 등급 · 묶음 · 위상 범위
import LostArkMultiTool.Models.InfusionData;     // 확률 · 경험치 · 비용 표

// 마력 주입 계산 (상태 없는 함수 모음, 화면 · 저장과 무관 → 자체 검사에서 바로 부를 수 있음)
// 위상: 구간마다 평균 = (1 − (1 − p)^n) ÷ p, 천장 n = ⌈필요 경험치 ÷ 주입 경험치⌉ (변성을 안 쓸 때 가이드 4-2 검산식과 같음)
//       변성을 쓰면 주입 → 변성 순서로 경험치 · 즉시 상승을 모두 반영 (칸 = 경험치, 주입마다 확률을 옮기는 계산, 위상이 오르면 남은 변성은 다음 위상에)
// 옵션: 주입 1회 = 3줄 독립 (줄마다 종류 확률 × 등급 확률), 변성은 줄 상태(맞음 · 종류만 틀림 · 등급만 틀림 · 둘 다 틀림) DP로
//       남은 변성 횟수에서 성공 확률을 최대화하는 정책 (같은 확률이면 변성을 덜 쓰는 쪽) → 주입당 평균 변성 수도 함께 구함
// 평균 주입 = 1 ÷ 성공 확률, 50% · 90% 지점 = 기하분포 분위수 ⌈ln(1 − q) ÷ ln(1 − P)⌉
export namespace LostArkMultiTool::Services::InfusionCalculator  // 마력 주입 계산 네임스페이스 내보내기 시작
{
    inline constexpr int MIN_PART_COUNT{ 1 };     // 부위 수 하한
    inline constexpr int MAX_PART_COUNT{ 99 };    // 부위 수 상한 (여러 캐릭터를 한 번에 계산할 때도 넉넉하게)
    inline constexpr int MIN_LINE_COUNT{ 1 };     // 노릴 줄 수 하한 (1줄 이상)
    inline constexpr int MAX_OWNED_CONTROLLERS{ 999'999 };   // 보유 제어기 입력 상한 (입력 칸 6자리)
    inline constexpr double MEDIAN_PROBABILITY{ 0.5 };       // 절반 확률로 끝나는 지점
    inline constexpr double UNLUCKY_PROBABILITY{ 0.9 };      // 90% 확률로 끝나는 지점
    inline constexpr std::size_t GROUP_COUNT{ static_cast<std::size_t>(Models::CombatPhaseData::EnchantGroup::GROUP_COUNT) };   // 묶음 수 (보구 · 장신구, 칸 번호 = EnchantGroup)

    // 계산 입력 (저장 파일에도 이 값 그대로 기록)
    struct InfusionRequest
    {
        Models::CombatPhaseData::EnchantGroup m_group{ Models::CombatPhaseData::EnchantGroup::GROUP_ACCESSORY };   // 부위 종류 (보구 · 장신구)
        int m_partCount{ Models::InfusionData::GetSlotCount(Models::CombatPhaseData::EnchantGroup::GROUP_ACCESSORY) };   // 부위 수 (기본 = 장신구 6)
        int m_currentPhase{ Models::CombatPhaseData::MIN_PHASE };   // 현재 위상
        int m_currentExp{};                                         // 현재 위상의 경험치 (선택, 기본 0)
        int m_targetPhase{ Models::CombatPhaseData::MAX_PHASE };    // 목표 위상 (현재 ~ 최고)
        std::array<bool, Models::InfusionData::OPTION_KIND_COUNT> m_kinds{ true };   // 노릴 옵션 종류 (확률표 순서, 기본 = 스킬 위력만)
        Models::CombatPhaseData::EnchantGrade m_minGrade{ Models::CombatPhaseData::EnchantGrade::GRADE_HIGH };   // 최소 등급 (기본 = 상급 이상)
        int m_lineCount{ MIN_LINE_COUNT };                          // 노릴 줄 수 (1 · 2 · 3줄 이상)
        bool m_useTransmute{ true };                                // 변성 사용 여부
        std::array<int, GROUP_COUNT> m_ownedControllers{};          // 보유 마력 제어기 (칸 번호 = EnchantGroup, 보구 · 장신구 제어기는 종류가 달라 따로, 기본 0)
        int m_phaseTransmuteCount{};                                // 옵션을 노리지 않고 위상만 올릴 때 주입마다 쓸 변성 수 (0 ~ 3, 변성을 쓸 때만)
        bool m_isSupporter{};                                       // 서포터 (지원 옵션 이름으로 표시만 바뀜, 확률은 같음)
    };

    // 위상 구간 하나의 결과
    struct PhaseStepResult
    {
        int m_fromPhase{};        // 출발 위상 (→ 다음 위상)
        int m_requiredExp{};      // 구간 필요 경험치
        int m_startExp{};         // 시작 경험치 (첫 구간만 현재 경험치, 나머지 0)
        int m_infusionExp{};      // 주입 1회 경험치
        int m_infusionChance{};   // 주입 즉시 상승 확률 (만분율)
        int m_ceiling{};          // 이 구간에서 시작하는 주입 수의 천장 (즉시 상승이 한 번도 없을 때)
        double m_mean{};          // 이 구간에서 시작하는 주입 수의 평균
    };

    using TransmuteCounts = std::array<double, static_cast<std::size_t>(Models::InfusionData::MAX_TRANSMUTE_COUNT) + 1>;   // 칸 번호 = 주입 1회에 쓴 변성 수 (0 ~ 3), 값 = 확률
    inline constexpr TransmuteCounts INFUSION_ONLY{ 1.0 };   // 변성을 쓰지 않음

    // 위상 목표 결과 (부위 하나 기준)
    struct PhasePlan
    {
        std::vector<PhaseStepResult> m_steps;   // 구간별 결과 (현재 → 목표)
        double m_mean{};                        // 평균 주입 수 합계
        int m_ceiling{};                        // 천장 주입 수 합계
        std::vector<double> m_distribution;     // 칸 번호 = 주입 수, 값 = 정확히 그 주입에서 목표 위상에 도달할 확률 (목표 = 현재면 0번 칸만 1)
    };

    // 옵션 목표 (노릴 종류 · 최소 등급 · 줄 수)
    struct OptionGoal
    {
        std::array<bool, Models::InfusionData::OPTION_KIND_COUNT> m_kinds{};   // 노릴 옵션 종류 (확률표 순서)
        Models::CombatPhaseData::EnchantGrade m_minGrade{ Models::CombatPhaseData::EnchantGrade::GRADE_HIGHEST };   // 최소 등급
        int m_lineCount{ MIN_LINE_COUNT };   // 이만큼 이상의 줄이 맞아야 성공 (1 ~ 3)
    };

    // 옵션 목표 확률 (주입 1회 기준)
    struct OptionChance
    {
        double m_kindChance{};              // 한 줄의 종류가 맞을 확률
        double m_gradeChance{};             // 한 줄의 등급이 맞을 확률
        double m_lineChance{};              // 한 줄이 맞을 확률 (종류 × 등급)
        double m_successChance{};           // 주입 1회(+ 변성)로 목표를 이룰 확률
        double m_transmutesPerInfusion{};   // 주입 1회당 평균 변성 수 (= 제어기 수)
        TransmuteCounts m_successCounts{};  // 변성을 k번 쓰고 목표를 이룰 확률 (합 = 성공 확률)
        TransmuteCounts m_failCounts{};     // 변성을 k번 쓰고 목표를 못 이룰 확률 (합 = 1 − 성공 확률)
    };

    // 전체 결과 (부위 하나 기준, 비용은 CalculateCost에서)
    struct InfusionPlan
    {
        PhasePlan m_phase;                        // 위상 목표
        bool m_hasOptionGoal{};                   // 옵션 종류를 하나 이상 골랐는지 (아니면 위상만 계산)
        OptionChance m_option;                    // 요청한 변성 사용 여부로 계산한 확률
        OptionChance m_optionWithoutTransmute;    // 비교용: 변성을 안 쓸 때
        double m_optionMean{};                    // 옵션 평균 주입 수 (1 ÷ 성공 확률)
        std::optional<std::int64_t> m_optionMedian;   // 옵션 50% 지점 (확률 0이면 nullopt)
        std::optional<std::int64_t> m_optionUnlucky;  // 옵션 90% 지점 (확률 0이면 nullopt)
        double m_withoutTransmuteMean{};          // 비교용: 변성 없이 평균 주입 수
        double m_withTransmuteMean{};             // 비교용: 변성 최대 3회를 쓸 때 평균 주입 수
        double m_bothMean{};                      // 위상 · 옵션 둘 다 이룰 때까지 평균 주입 수 E[max(위상, 옵션)] (옵션 목표가 없으면 위상 평균)
        double m_phaseFirstChance{};              // 옵션을 이루는 주입까지 목표 위상에 도달해 있을 확률 P(위상 ≤ 옵션)
        double m_controllersPerPart{};            // 평균 마력 제어기 (옵션 시도 + 위상만 올리는 주입의 변성, 변성 안 쓰면 0)
    };

    // 비용 (부위 수 · 마력핵 시세 반영)
    struct InfusionCost
    {
        double m_infusions{};                  // 합계 주입 수 (부위당 E[max] × 부위 수)
        double m_gold{};                       // 합계 골드
        double m_cores{};                      // 합계 마력핵 개수
        std::optional<double> m_coreGold;      // 마력핵 골드 환산 (시세 없으면 nullopt)
        std::optional<double> m_totalGold;     // 골드 + 마력핵 환산 (시세 없으면 nullopt)
        double m_controllers{};                // 합계 마력 제어기 (골드 환산 안 함)
        double m_controllerShortage{};         // 보유분을 뺀 부족 제어기
        double m_packageMonths{};              // 부족분을 월 패키지 한도(30개)로 모으는 데 드는 개월
        std::optional<double> m_ownedCoverage; // 보유 제어기로 몇 부위 분량인지 (부위당 제어기가 0이면 nullopt)
    };

    // 위상 · 옵션을 함께 노릴 때의 결과
    struct BothPlan
    {
        double m_mean{};               // 둘 다 이룰 때까지 평균 주입 수 E[max(위상, 옵션)]
        double m_phaseFirstChance{};   // 옵션을 이루는 주입까지 목표 위상에 도달해 있을 확률
        double m_afterOptionMean{};    // 옵션을 이룬 뒤 위상만 더 올리는 평균 주입 수
    };

    // 위상 목표 (현재 경험치는 현재 위상 구간에서만 빼고, 범위 밖 입력은 범위 안으로 맞춤, transmutes = 주입마다 쓰는 변성 수의 확률)
    [[nodiscard]] PhasePlan CalculatePhase(int currentPhase, int currentExp, int targetPhase, const TransmuteCounts& transmutes = INFUSION_ONLY);

    // 옵션 목표 확률 (transmuteCount = 변성 최대 횟수, 0이면 주입만)
    [[nodiscard]] OptionChance CalculateOptionChance(const OptionGoal& goal, int transmuteCount);

    // 기하분포 분위수: probability 확률로 끝나는 시도 수 (successChance ≤ 0이면 nullopt, ≥ 1이면 1)
    [[nodiscard]] std::optional<std::int64_t> GetGeometricQuantile(double successChance, double probability);

    // 위상 · 옵션 함께 (옵션을 이룰 때까지는 option의 변성, 그 뒤에는 주입마다 변성 phaseTransmuteCount번)
    [[nodiscard]] BothPlan CalculateBoth(int currentPhase, int currentExp, int targetPhase, const OptionChance& option, int phaseTransmuteCount);

    // 위상만 올리는 주입에 실제로 쓰는 변성 수 (변성을 안 쓰면 0)
    [[nodiscard]] int GetPhaseTransmuteCount(const InfusionRequest& request) noexcept;

    // 마력 제어기를 쓰는 입력인지 (isOptionTried = 옵션을 노리는 부위가 있는지)
    [[nodiscard]] bool UsesController(const InfusionRequest& request, bool isOptionTried) noexcept;

    // 입력 → 전체 결과 (부위 하나 기준)
    [[nodiscard]] InfusionPlan Calculate(const InfusionRequest& request);

    // 결과 → 비용 (corePrice = 마력핵 1개 시세, 없으면 골드 환산 없이 개수만)
    [[nodiscard]] InfusionCost CalculateCost(const InfusionRequest& request, const InfusionPlan& plan, std::optional<double> corePrice);

    // 입력을 범위 안으로 맞춤 (부위 수 · 위상 · 경험치 · 줄 수 · 보유 제어기)
    [[nodiscard]] InfusionRequest Normalize(const InfusionRequest& request);

    // ===== 캐릭터 조회 기반 (부위마다 현재 위상 · 지금 3줄이 다름) =====

    // 지금 장착한 마력 주입 줄 하나 (무기고 툴팁에서 읽은 종류 · 등급, 모르면 nullopt)
    struct CurrentLine
    {
        std::optional<Models::CombatPhaseData::EnchantKind> m_kind;     // 옵션 종류 (지원 옵션도 그대로)
        std::optional<Models::CombatPhaseData::EnchantGrade> m_grade;   // 옵션 등급 (표에 없는 수치면 nullopt)
    };

    // 부위 하나의 결과 (부위 수 1 기준)
    struct PartPlan
    {
        Models::CombatPhaseData::EnchantGroup m_group{};   // 보구 / 장신구
        int m_currentPhase{};                              // 현재 위상 (범위 안으로 맞춘 값)
        bool m_isOptionReached{};                          // 지금 3줄이 이미 옵션 목표를 만족 (옵션 시도 · 제어기에서 뺌, 위상만 계산)
        InfusionPlan m_plan;                               // 위상 · 옵션 결과
        InfusionCost m_cost;                               // 비용 (부위 1개 · 그 묶음 마력핵 시세)
    };

    // 묶음 하나(보구 · 장신구)의 선택 부위 합계
    struct GroupTotal
    {
        int m_partCount{};                     // 선택한 부위 수
        int m_reachedCount{};                  // 그중 옵션 목표를 이미 만족한 부위 수
        double m_phaseMean{};                  // 위상 평균 주입 합
        int m_phaseCeiling{};                  // 위상 천장 합
        double m_infusions{};                  // 비용 기준 주입 합 (부위마다 E[max] 또는 위상 평균)
        double m_gold{};                       // 골드 합
        double m_cores{};                      // 마력핵 합
        std::optional<double> m_coreGold;      // 마력핵 골드 환산 합 (시세 없으면 nullopt)
        double m_controllers{};                // 제어기 합
        int m_ownedControllers{};              // 보유 제어기 (이 묶음 종류)
        double m_controllerShortage{};         // 부족 제어기
        double m_packageMonths{};              // 부족분을 월 30개로 모으는 개월
        std::optional<double> m_ownedCoverage; // 보유 제어기로 몇 부위 분량인지 (미달성 부위 평균 기준, 제어기를 안 쓰면 nullopt)
    };

    // 선택 부위 전체 합계
    struct PartTotal
    {
        std::array<GroupTotal, GROUP_COUNT> m_groups{};   // 묶음별 합계 (칸 번호 = EnchantGroup)
        int m_partCount{};                     // 선택한 부위 수
        int m_reachedCount{};                  // 옵션 목표를 이미 만족한 부위 수
        double m_phaseMean{};                  // 위상 평균 주입 합
        int m_phaseCeiling{};                  // 위상 천장 합
        double m_infusions{};                  // 비용 기준 주입 합
        double m_gold{};                       // 골드 합
        double m_cores{};                      // 마력핵 합 (보구 · 장신구 마력핵은 종류가 다름, 개수만 더한 값)
        std::optional<double> m_totalGold;     // 골드 + 마력핵 환산 (부위가 있는 묶음의 시세가 하나라도 없으면 nullopt)
        double m_controllers{};                // 제어기 합 (종류가 다름, 개수만 더한 값)
        double m_packageMonths{};              // 기간 (보구 · 장신구 패키지는 따로 사니까 두 묶음 중 긴 쪽)
    };

    // 지금 줄 중 옵션 목표(종류 · 최소 등급)를 만족하는 줄 수 (지원 옵션 = 원래 옵션, 등급을 모르면 맞지 않은 것으로 봄)
    [[nodiscard]] int CountGoalLines(const OptionGoal& goal, std::span<const CurrentLine> lines);

    // 지금 줄이 이미 옵션 목표를 만족하는지 (고른 종류가 없으면 false)
    [[nodiscard]] bool IsOptionReached(const OptionGoal& goal, std::span<const CurrentLine> lines);

    // 부위 하나 계산 (common의 옵션 목표 · 목표 위상 · 변성 · 서포터를 쓰고, 묶음 · 현재 위상은 부위 값, 경험치는 0, 부위 수 1)
    [[nodiscard]] PartPlan CalculatePart(const InfusionRequest& common, Models::CombatPhaseData::EnchantGroup group, int currentPhase, bool isOptionReached, std::optional<double> corePrice);

    // 계산할 부위 하나 (CalculateParts 입력)
    struct PartTarget
    {
        Models::CombatPhaseData::EnchantGroup m_group{};   // 보구 / 장신구
        int m_currentPhase{};                              // 현재 위상
        bool m_isOptionReached{};                          // 이미 옵션 목표를 만족
        [[nodiscard]] bool operator==(const PartTarget&) const = default;   // 셋이 모두 같으면 결과도 같음
    };

    // 여러 부위 계산 (결과는 parts와 같은 순서, 조건이 같은 부위는 한 번만 계산해 나눠 씀, corePrices = 묶음별 마력핵 시세)
    [[nodiscard]] std::vector<PartPlan> CalculateParts(const InfusionRequest& common, std::span<const PartTarget> parts,
        const std::array<std::optional<double>, GROUP_COUNT>& corePrices);

    // 선택 부위 합계 (보유 제어기는 common.m_ownedControllers의 묶음별 값)
    [[nodiscard]] PartTotal SumParts(std::span<const PartPlan> parts, const InfusionRequest& common);
}
