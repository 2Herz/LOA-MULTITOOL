export module LostArkMultiTool.Services.InfusionCalculator;  // 마력 주입 계산기 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Models.CombatPhaseData;  // 옵션 종류 · 등급 · 묶음 · 위상 범위
import LostArkMultiTool.Models.InfusionData;     // 확률 · 경험치 · 비용 표

// 마력 주입 계산 (상태 없는 함수 모음, 화면 · 저장과 무관 → 자체 검사에서 바로 부를 수 있음)
// 위상: 구간마다 평균 = (1 − (1 − p)^n) ÷ p, 천장 n = ⌈필요 경험치 ÷ 주입 경험치⌉ (가이드 4-2 검산식, 변성 경험치 · 즉시 상승은 넣지 않음)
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
        int m_ownedControllers{};                                   // 보유 마력 제어기 (선택, 기본 0)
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
        int m_ceiling{};          // 천장 주입 수 n
        double m_mean{};          // 평균 주입 수 (1 − (1 − p)^n) ÷ p
    };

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
        double m_controllersPerPart{};            // 옵션 시도 중 평균 마력 제어기 (변성 안 쓰면 0)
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

    // 위상 목표 (현재 경험치는 현재 위상 구간에서만 빼고, 범위 밖 입력은 범위 안으로 맞춤)
    [[nodiscard]] PhasePlan CalculatePhase(int currentPhase, int currentExp, int targetPhase);

    // 옵션 목표 확률 (transmuteCount = 변성 최대 횟수, 0이면 주입만)
    [[nodiscard]] OptionChance CalculateOptionChance(const OptionGoal& goal, int transmuteCount);

    // 기하분포 분위수: probability 확률로 끝나는 시도 수 (successChance ≤ 0이면 nullopt, ≥ 1이면 1)
    [[nodiscard]] std::optional<std::int64_t> GetGeometricQuantile(double successChance, double probability);

    // E[max(위상 주입 수, 옵션 주입 수)] (위상 분포 · 옵션 성공 확률은 서로 독립)
    [[nodiscard]] double CalculateBothMean(const PhasePlan& phase, double successChance);

    // P(위상 주입 수 ≤ 옵션 주입 수): 옵션을 이루는 주입까지 목표 위상에 도달해 있을 확률
    [[nodiscard]] double CalculatePhaseFirstChance(const PhasePlan& phase, double successChance);

    // 입력 → 전체 결과 (부위 하나 기준)
    [[nodiscard]] InfusionPlan Calculate(const InfusionRequest& request);

    // 결과 → 비용 (corePrice = 마력핵 1개 시세, 없으면 골드 환산 없이 개수만)
    [[nodiscard]] InfusionCost CalculateCost(const InfusionRequest& request, const InfusionPlan& plan, std::optional<double> corePrice);

    // 입력을 범위 안으로 맞춤 (부위 수 · 위상 · 경험치 · 줄 수 · 보유 제어기)
    [[nodiscard]] InfusionRequest Normalize(const InfusionRequest& request);
}
