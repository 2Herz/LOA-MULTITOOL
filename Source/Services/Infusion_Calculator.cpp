module LostArkMultiTool.Services.InfusionCalculator;  // 마력 주입 계산기 모듈 구현 파일

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Models.CombatPhaseData;  // 옵션 종류 · 등급 · 묶음 · 위상 범위
import LostArkMultiTool.Models.InfusionData;     // 확률 · 경험치 · 비용 표

namespace LostArkMultiTool::Services::InfusionCalculator  // 마력 주입 계산 네임스페이스 시작
{
    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        namespace PhaseData = Models::CombatPhaseData;  // 위상 · 옵션 표 (짧게 쓰기)
        namespace Data = Models::InfusionData;          // 확률 · 경험치 · 비용 표 (짧게 쓰기)

        // ===== 단위 =====
        constexpr double PROBABILITY_UNIT{ static_cast<double>(Data::PROBABILITY_SCALE) };   // 만분율 → 확률
        constexpr double CERTAIN{ 1.0 };      // 확률 1
        constexpr double IMPOSSIBLE{ 0.0 };   // 확률 0
        constexpr double NO_TRANSMUTE{ 0.0 }; // 변성을 쓰지 않음
        constexpr double ONE_TRANSMUTE{ 1.0 };   // 변성 한 번
        constexpr double TIE_TOLERANCE{ 1.0e-9 }; // 두 행동의 성공 확률이 같은지 볼 때의 상대 오차 (같으면 변성을 덜 쓰는 쪽)
        constexpr int FIRST_TRY{ 1 };         // 첫 시도 번호 (기하분포는 1부터)
        constexpr int MIN_EXP{ 0 };           // 경험치 하한
        constexpr int EXP_REMAINDER{ 1 };     // 필요 경험치 − 1 = 현재 경험치 상한 (가득 차면 이미 다음 위상)
        constexpr int STEP_COUNT_ONE{ 1 };    // 다음 위상 / 줄 하나 / 변성 하나

        // ===== 줄 상태 DP 크기 =====
        constexpr int STATE_SIZE{ Data::LINE_COUNT + 1 };                // 상태별 줄 수 칸 (0 ~ 3줄)
        constexpr int TRANSMUTE_SIZE{ Data::MAX_TRANSMUTE_COUNT + 1 };   // 남은 변성 칸 (0 ~ 3회)
        constexpr std::size_t MEMO_SIZE{ static_cast<std::size_t>(STATE_SIZE * STATE_SIZE * STATE_SIZE * TRANSMUTE_SIZE) };   // 맞음 · 종류만 틀림 · 등급만 틀림 · 남은 변성 (둘 다 틀림은 나머지)
        constexpr std::array<double, STATE_SIZE> FACTORIALS{ 1.0, 1.0, 2.0, 6.0 };   // 0! ~ 3! (다항 계수용)

        // 줄 3개의 상태별 개수
        struct LineState
        {
            int m_ok{};          // 종류 · 등급 모두 맞음
            int m_kindWrong{};   // 등급은 맞고 종류만 틀림
            int m_gradeWrong{};  // 종류는 맞고 등급만 틀림
            int m_bothWrong{};   // 둘 다 틀림
        };

        // 상태 하나의 값 (최적 정책 기준)
        struct StateValue
        {
            double m_chance{};      // 이 상태 · 남은 변성에서 목표를 이룰 확률
            double m_transmutes{};  // 이 상태에서 앞으로 쓸 평균 변성 수
        };

        // 변성 정책 DP (줄 상태 개수 · 남은 변성 → 최대 성공 확률, 같으면 변성을 덜 쓰는 행동)
        // 변성 1회 = 틀린 줄 하나의 종류 또는 등급을 다시 굴림 (맞을 확률은 주입과 같음, 같은 결과도 나올 수 있음 → 실패하면 상태 그대로)
        // 맞은 줄은 건드리지 않음 (다시 굴리면 틀어질 수만 있음), 이룰 수 없는 상태면 변성을 멈춤 (제어기를 쓰지 않음)
        class TransmuteSolver
        {
        public:
            TransmuteSolver(double kindChance, double gradeChance, int requiredLines) noexcept  // 줄 하나의 종류 · 등급 확률과 필요한 줄 수
                : m_kindChance{ kindChance }        // 종류 재굴림 성공 확률
                , m_gradeChance{ gradeChance }      // 등급 재굴림 성공 확률
                , m_requiredLines{ requiredLines }  // 맞아야 하는 줄 수
            {}

            [[nodiscard]] StateValue Solve(const LineState& state, int remaining)  // 상태 값 (메모 사용)
            {
                if (state.m_ok >= m_requiredLines) return StateValue{ CERTAIN, NO_TRANSMUTE };   // 이미 성공 → 변성 안 씀
                if (remaining <= 0) return StateValue{ IMPOSSIBLE, NO_TRANSMUTE };                // 변성이 없으면 실패

                const std::size_t memoIndex{ ToMemoIndex(state, remaining) };   // 메모 칸 번호
                if (const std::optional<StateValue>& cached{ m_memo[memoIndex] }; cached.has_value()) return *cached;   // 이미 계산한 상태

                const StateValue failed{ Solve(state, remaining - STEP_COUNT_ONE) };   // 재굴림 실패 → 같은 상태, 변성 하나 줄어듦
                std::optional<StateValue> best;   // 가장 좋은 행동의 값

                // 행동 하나를 평가해서 더 좋으면 고름 (성공 확률이 크면 우선, 같으면 변성을 덜 쓰는 쪽)
                const auto consider{ [&](double chance, const LineState& success)
                {
                    const StateValue next{ Solve(success, remaining - STEP_COUNT_ONE) };   // 재굴림 성공 뒤 상태
                    const StateValue value{ chance * next.m_chance + (CERTAIN - chance) * failed.m_chance,                 // 성공 확률
                        ONE_TRANSMUTE + chance * next.m_transmutes + (CERTAIN - chance) * failed.m_transmutes };          // 이번 변성 1회 + 이후 평균
                    if (!best.has_value()) { best = value; return; }   // 첫 행동
                    const double tolerance{ TIE_TOLERANCE * std::max(value.m_chance, best->m_chance) };   // 같은 확률로 볼 오차
                    if (value.m_chance > best->m_chance + tolerance) best = value;   // 확률이 더 높음
                    else if (std::abs(value.m_chance - best->m_chance) <= tolerance && value.m_transmutes < best->m_transmutes) best = value;   // 같은 확률이면 변성을 덜 씀
                } };

                if (state.m_kindWrong > 0)   // 종류만 틀린 줄의 종류 재굴림 → 맞음
                    consider(m_kindChance, LineState{ state.m_ok + STEP_COUNT_ONE, state.m_kindWrong - STEP_COUNT_ONE, state.m_gradeWrong, state.m_bothWrong });
                if (state.m_gradeWrong > 0)  // 등급만 틀린 줄의 등급 재굴림 → 맞음
                    consider(m_gradeChance, LineState{ state.m_ok + STEP_COUNT_ONE, state.m_kindWrong, state.m_gradeWrong - STEP_COUNT_ONE, state.m_bothWrong });
                if (state.m_bothWrong > 0)   // 둘 다 틀린 줄의 종류 재굴림 → 등급만 틀림
                    consider(m_kindChance, LineState{ state.m_ok, state.m_kindWrong, state.m_gradeWrong + STEP_COUNT_ONE, state.m_bothWrong - STEP_COUNT_ONE });
                if (state.m_bothWrong > 0)   // 둘 다 틀린 줄의 등급 재굴림 → 종류만 틀림
                    consider(m_gradeChance, LineState{ state.m_ok, state.m_kindWrong + STEP_COUNT_ONE, state.m_gradeWrong, state.m_bothWrong - STEP_COUNT_ONE });

                const StateValue result{ (best.has_value() && best->m_chance > IMPOSSIBLE) ? *best : StateValue{ IMPOSSIBLE, NO_TRANSMUTE } };   // 이룰 수 없으면 변성을 멈춤
                m_memo[memoIndex] = result;   // 메모에 기록
                return result;                // 상태 값
            }

        private:
            [[nodiscard]] static std::size_t ToMemoIndex(const LineState& state, int remaining) noexcept  // 상태 → 메모 칸 번호
            {
                const int index{ ((state.m_ok * STATE_SIZE + state.m_kindWrong) * STATE_SIZE + state.m_gradeWrong) * TRANSMUTE_SIZE + remaining };   // 둘 다 틀림은 나머지라 칸이 필요 없음
                return static_cast<std::size_t>(index);   // 칸 번호
            }

            double m_kindChance{};      // 종류 재굴림 성공 확률
            double m_gradeChance{};     // 등급 재굴림 성공 확률
            int m_requiredLines{};      // 맞아야 하는 줄 수
            std::array<std::optional<StateValue>, MEMO_SIZE> m_memo{};   // 상태별 계산 결과
        };

        // (1 − p)^count (count가 크고 p가 작아도 정확하게)
        [[nodiscard]] double GetFailPower(double successChance, std::int64_t count) noexcept
        {
            if (count <= 0) return CERTAIN;                        // 0번 실패할 확률 = 1
            if (successChance >= CERTAIN) return IMPOSSIBLE;       // 반드시 성공 → 실패가 이어질 수 없음
            return std::exp(static_cast<double>(count) * std::log1p(-successChance));   // exp(count × ln(1 − p))
        }

        // 1 − (1 − p)^count (작은 확률에서 뺄셈 오차가 없게)
        [[nodiscard]] double GetAnySuccess(double successChance, std::int64_t count) noexcept
        {
            if (count <= 0) return IMPOSSIBLE;                     // 0번 안에 성공할 확률 = 0
            if (successChance >= CERTAIN) return CERTAIN;          // 반드시 성공
            return -std::expm1(static_cast<double>(count) * std::log1p(-successChance));   // −(exp(x) − 1)
        }
    }

    PhasePlan CalculatePhase(int currentPhase, int currentExp, int targetPhase)  // 위상 목표
    {
        const int current{ std::clamp(currentPhase, PhaseData::MIN_PHASE, PhaseData::MAX_PHASE) };   // 현재 위상 (범위 안)
        const int target{ std::clamp(targetPhase, current, PhaseData::MAX_PHASE) };                  // 목표 위상 (현재 ~ 최고)

        PhasePlan plan;                    // 결과
        plan.m_distribution.assign(STEP_COUNT_ONE, CERTAIN);   // 처음엔 0번 주입에서 도달 (목표 = 현재)
        for (int from{ current }; from < target; ++from)   // 구간마다
        {
            const std::optional<Data::PhaseStep> step{ Data::GetPhaseStep(from) };   // 구간 표
            if (!step.has_value()) break;   // 표가 없으면 멈춤 (최고 위상)

            const int startExp{ from == current ? std::clamp(currentExp, MIN_EXP, step->m_requiredExp - EXP_REMAINDER) : MIN_EXP };   // 첫 구간만 현재 경험치
            const int neededExp{ step->m_requiredExp - startExp };   // 남은 경험치 (1 이상)
            const int ceiling{ (neededExp + step->m_infusionExp - STEP_COUNT_ONE) / step->m_infusionExp };   // n = ⌈남은 경험치 ÷ 주입 경험치⌉
            const double chance{ static_cast<double>(step->m_infusionChance) / PROBABILITY_UNIT };   // 즉시 상승 확률 p
            const double mean{ GetAnySuccess(chance, ceiling) / chance };   // (1 − (1 − p)^n) ÷ p

            plan.m_steps.push_back(PhaseStepResult{ from, step->m_requiredExp, startExp, step->m_infusionExp, step->m_infusionChance, ceiling, mean });   // 구간 결과
            plan.m_mean += mean;          // 평균 합계
            plan.m_ceiling += ceiling;    // 천장 합계

            // 이 구간의 주입 수 분포: j < n 이면 p(1 − p)^(j − 1), j = n 이면 (1 − p)^(n − 1) (경험치가 가득 참)
            std::vector<double> next(plan.m_distribution.size() + static_cast<std::size_t>(ceiling), IMPOSSIBLE);   // 합친 분포
            for (std::size_t before{}; before < plan.m_distribution.size(); ++before)   // 이전 구간까지의 주입 수
            {
                const double beforeChance{ plan.m_distribution[before] };   // 그 주입 수일 확률
                if (beforeChance <= IMPOSSIBLE) continue;   // 확률 0이면 건너뜀
                for (int tries{ FIRST_TRY }; tries <= ceiling; ++tries)   // 이 구간 주입 수
                {
                    const double tryChance{ tries < ceiling ? chance * GetFailPower(chance, tries - STEP_COUNT_ONE) : GetFailPower(chance, ceiling - STEP_COUNT_ONE) };   // 이 구간이 tries번에 끝날 확률
                    next[before + static_cast<std::size_t>(tries)] += beforeChance * tryChance;   // 합친 주입 수에 더함
                }
            }
            plan.m_distribution = std::move(next);   // 분포 교체
        }
        return plan;   // 위상 결과
    }

    OptionChance CalculateOptionChance(const OptionGoal& goal, int transmuteCount)  // 옵션 목표 확률
    {
        OptionChance result;   // 결과
        const std::span<const PhaseData::EnchantKind> kinds{ Data::GetOptionKinds() };   // 확률표 순서 종류
        for (std::size_t index{}; index < kinds.size() && index < goal.m_kinds.size(); ++index)   // 고른 종류의 확률 합
        {
            if (goal.m_kinds[index]) result.m_kindChance += static_cast<double>(Data::GetKindChance(kinds[index])) / PROBABILITY_UNIT;   // 종류 확률 더하기
        }
        for (std::size_t grade{ static_cast<std::size_t>(goal.m_minGrade) }; grade < PhaseData::ENCHANT_GRADE_COUNT; ++grade)   // 최소 등급 이상 확률 합
        {
            result.m_gradeChance += static_cast<double>(Data::GetGradeChance(static_cast<PhaseData::EnchantGrade>(grade))) / PROBABILITY_UNIT;   // 등급 확률 더하기
        }
        result.m_kindChance = std::min(result.m_kindChance, CERTAIN);     // 반올림 오차로 1을 넘지 않게
        result.m_gradeChance = std::min(result.m_gradeChance, CERTAIN);   // 반올림 오차로 1을 넘지 않게
        result.m_lineChance = result.m_kindChance * result.m_gradeChance;   // 한 줄이 맞을 확률
        if (result.m_lineChance <= IMPOSSIBLE) return result;   // 고른 종류가 없으면 성공 확률 0

        const int requiredLines{ std::clamp(goal.m_lineCount, MIN_LINE_COUNT, Data::LINE_COUNT) };   // 필요한 줄 수 (1 ~ 3)
        const int transmutes{ std::clamp(transmuteCount, 0, Data::MAX_TRANSMUTE_COUNT) };           // 변성 최대 횟수 (0 ~ 3)
        const double okChance{ result.m_kindChance * result.m_gradeChance };                        // 줄 상태: 맞음
        const double kindWrongChance{ (CERTAIN - result.m_kindChance) * result.m_gradeChance };     // 줄 상태: 종류만 틀림
        const double gradeWrongChance{ result.m_kindChance * (CERTAIN - result.m_gradeChance) };    // 줄 상태: 등급만 틀림
        const double bothWrongChance{ (CERTAIN - result.m_kindChance) * (CERTAIN - result.m_gradeChance) };   // 줄 상태: 둘 다 틀림

        TransmuteSolver solver{ result.m_kindChance, result.m_gradeChance, requiredLines };   // 변성 정책 DP
        for (int ok{}; ok <= Data::LINE_COUNT; ++ok)   // 맞은 줄 수
        {
            for (int kindWrong{}; ok + kindWrong <= Data::LINE_COUNT; ++kindWrong)   // 종류만 틀린 줄 수
            {
                for (int gradeWrong{}; ok + kindWrong + gradeWrong <= Data::LINE_COUNT; ++gradeWrong)   // 등급만 틀린 줄 수
                {
                    const int bothWrong{ Data::LINE_COUNT - ok - kindWrong - gradeWrong };   // 나머지 = 둘 다 틀림
                    const double coefficient{ FACTORIALS[Data::LINE_COUNT] / (FACTORIALS[ok] * FACTORIALS[kindWrong] * FACTORIALS[gradeWrong] * FACTORIALS[bothWrong]) };   // 다항 계수 3! ÷ (a! b! c! d!)
                    const double stateChance{ coefficient * std::pow(okChance, ok) * std::pow(kindWrongChance, kindWrong)
                        * std::pow(gradeWrongChance, gradeWrong) * std::pow(bothWrongChance, bothWrong) };   // 주입 직후 이 상태일 확률 (3줄 독립)
                    const StateValue value{ solver.Solve(LineState{ ok, kindWrong, gradeWrong, bothWrong }, transmutes) };   // 최적 정책 값
                    result.m_successChance += stateChance * value.m_chance;                // 성공 확률에 더함
                    result.m_transmutesPerInfusion += stateChance * value.m_transmutes;    // 평균 변성 수에 더함
                }
            }
        }
        result.m_successChance = std::min(result.m_successChance, CERTAIN);   // 반올림 오차로 1을 넘지 않게
        return result;   // 옵션 결과
    }

    std::optional<std::int64_t> GetGeometricQuantile(double successChance, double probability)  // 기하분포 분위수
    {
        if (!(successChance > IMPOSSIBLE)) return std::nullopt;   // 성공할 수 없으면 지점 없음 (NaN 포함)
        if (successChance >= CERTAIN) return FIRST_TRY;           // 반드시 첫 시도에 성공
        const double tries{ std::ceil(std::log1p(-probability) / std::log1p(-successChance)) };   // ⌈ln(1 − q) ÷ ln(1 − P)⌉
        return std::max<std::int64_t>(FIRST_TRY, static_cast<std::int64_t>(tries));   // 최소 1회
    }

    double CalculateBothMean(const PhasePlan& phase, double successChance)  // E[max(위상, 옵션)]
    {
        if (!(successChance > IMPOSSIBLE)) return std::numeric_limits<double>::infinity();   // 옵션을 이룰 수 없음
        // E[max(X, Y)] = E[Y] + Σ_{m ≥ 0} P(Y ≤ m) · P(X > m) (X = 위상 주입 수 · 유한, Y = 옵션 주입 수 · 기하분포)
        double mean{ CERTAIN / successChance };   // E[Y]
        double phaseAtMost{};                     // P(X ≤ m) 누적
        for (std::size_t tries{}; tries < phase.m_distribution.size(); ++tries)   // 위상 주입 수 칸마다
        {
            phaseAtMost += phase.m_distribution[tries];   // P(X ≤ m)
            const double phaseAbove{ std::max(IMPOSSIBLE, CERTAIN - phaseAtMost) };   // P(X > m) (음수 오차 방지)
            if (phaseAbove <= IMPOSSIBLE) continue;   // 위상이 이미 끝났으면 더할 것 없음
            mean += GetAnySuccess(successChance, static_cast<std::int64_t>(tries)) * phaseAbove;   // P(Y ≤ m) · P(X > m)
        }
        return mean;   // 둘 다 이룰 때까지 평균 주입 수
    }

    double CalculatePhaseFirstChance(const PhasePlan& phase, double successChance)  // P(X ≤ Y)
    {
        if (!(successChance > IMPOSSIBLE)) return CERTAIN;   // 옵션을 이룰 수 없으면 위상이 항상 먼저
        double chance{};   // 누적 확률
        for (std::size_t tries{}; tries < phase.m_distribution.size(); ++tries)   // 위상 주입 수 칸마다
        {
            const std::int64_t failCount{ std::max<std::int64_t>(0, static_cast<std::int64_t>(tries) - STEP_COUNT_ONE) };   // P(Y ≥ x) = (1 − P)^(x − 1), x = 0이면 1
            chance += phase.m_distribution[tries] * GetFailPower(successChance, failCount);   // P(X = x) · P(Y ≥ x)
        }
        return std::min(chance, CERTAIN);   // 반올림 오차로 1을 넘지 않게
    }

    InfusionPlan Calculate(const InfusionRequest& request)  // 입력 → 전체 결과
    {
        const InfusionRequest normalized{ Normalize(request) };   // 범위 안으로 맞춘 입력
        InfusionPlan plan;   // 결과
        plan.m_phase = CalculatePhase(normalized.m_currentPhase, normalized.m_currentExp, normalized.m_targetPhase);   // 위상 목표
        plan.m_hasOptionGoal = std::ranges::any_of(normalized.m_kinds, std::identity{});   // 종류를 하나라도 골랐는지
        plan.m_phaseFirstChance = CERTAIN;    // 옵션 목표가 없으면 위상만
        plan.m_bothMean = plan.m_phase.m_mean;   // 옵션 목표가 없으면 위상 평균
        if (!plan.m_hasOptionGoal) return plan;   // 위상만 계산

        const OptionGoal goal{ normalized.m_kinds, normalized.m_minGrade, normalized.m_lineCount };   // 옵션 목표
        const OptionChance withTransmute{ CalculateOptionChance(goal, Data::MAX_TRANSMUTE_COUNT) };   // 변성 최대 3회
        plan.m_optionWithoutTransmute = CalculateOptionChance(goal, 0);                                // 변성 없이 (비교용)
        plan.m_option = normalized.m_useTransmute ? withTransmute : plan.m_optionWithoutTransmute;     // 요청한 변성 사용 여부

        const auto toMean{ [](double successChance) { return successChance > IMPOSSIBLE ? CERTAIN / successChance : std::numeric_limits<double>::infinity(); } };   // 평균 주입 = 1 ÷ P (0이면 무한대)
        const double chance{ plan.m_option.m_successChance };   // 주입 1회 성공 확률
        plan.m_optionMean = toMean(chance);                                                      // 요청한 방식의 평균
        plan.m_withoutTransmuteMean = toMean(plan.m_optionWithoutTransmute.m_successChance);     // 변성 없이 평균
        plan.m_withTransmuteMean = toMean(withTransmute.m_successChance);                        // 변성 3회 평균
        plan.m_optionMedian = GetGeometricQuantile(chance, MEDIAN_PROBABILITY);     // 50% 지점
        plan.m_optionUnlucky = GetGeometricQuantile(chance, UNLUCKY_PROBABILITY);   // 90% 지점
        plan.m_bothMean = CalculateBothMean(plan.m_phase, chance);                  // 둘 다 이룰 때까지 평균
        plan.m_phaseFirstChance = CalculatePhaseFirstChance(plan.m_phase, chance);  // 옵션 달성 시 목표 위상 도달 확률
        // 제어기 = 옵션 시도 주입 수 × 주입당 평균 변성 (Wald 항등식: 성공으로 멈추는 시도에서도 평균끼리 곱하면 됨)
        plan.m_controllersPerPart = chance > IMPOSSIBLE ? plan.m_optionMean * plan.m_option.m_transmutesPerInfusion * Data::CONTROLLER_PER_TRANSMUTE : IMPOSSIBLE;
        return plan;   // 전체 결과
    }

    InfusionCost CalculateCost(const InfusionRequest& request, const InfusionPlan& plan, std::optional<double> corePrice)  // 비용
    {
        const InfusionRequest normalized{ Normalize(request) };   // 범위 안으로 맞춘 입력
        const double partCount{ static_cast<double>(normalized.m_partCount) };   // 부위 수

        InfusionCost cost;   // 결과
        cost.m_infusions = plan.m_bothMean * partCount;   // 합계 주입 수
        cost.m_gold = cost.m_infusions * Data::GetInfusionGold(normalized.m_group);   // 골드 = 주입 × 1회 골드
        cost.m_cores = cost.m_infusions * Data::CORE_PER_INFUSION;                    // 마력핵 = 주입 × 10
        if (corePrice.has_value() && *corePrice > IMPOSSIBLE)   // 시세가 있으면 골드 환산
        {
            cost.m_coreGold = cost.m_cores * *corePrice;          // 마력핵 × 시세
            cost.m_totalGold = cost.m_gold + *cost.m_coreGold;    // 골드 + 마력핵 환산
        }
        cost.m_controllers = plan.m_controllersPerPart * partCount;   // 합계 제어기
        const double owned{ static_cast<double>(normalized.m_ownedControllers[static_cast<std::size_t>(normalized.m_group)]) };   // 이 묶음 종류의 보유 제어기
        cost.m_controllerShortage = std::max(IMPOSSIBLE, cost.m_controllers - owned);   // 보유분을 뺀 부족분
        cost.m_packageMonths = cost.m_controllerShortage / static_cast<double>(Data::MONTHLY_CONTROLLER_LIMIT);   // 부족분 ÷ 월 30개
        if (plan.m_controllersPerPart > IMPOSSIBLE && std::isfinite(plan.m_controllersPerPart))   // 부위당 제어기가 있으면
        {
            cost.m_ownedCoverage = owned / plan.m_controllersPerPart;   // 보유분 ÷ 부위당 제어기
        }
        return cost;   // 비용
    }

    InfusionRequest Normalize(const InfusionRequest& request)  // 입력을 범위 안으로
    {
        InfusionRequest result{ request };   // 복사본을 고침
        if (static_cast<std::size_t>(result.m_group) >= static_cast<std::size_t>(PhaseData::EnchantGroup::GROUP_COUNT)) result.m_group = PhaseData::EnchantGroup::GROUP_ACCESSORY;   // 잘못된 묶음 → 장신구
        if (static_cast<std::size_t>(result.m_minGrade) >= PhaseData::ENCHANT_GRADE_COUNT) result.m_minGrade = PhaseData::EnchantGrade::GRADE_HIGHEST;   // 잘못된 등급 → 최상급
        result.m_partCount = std::clamp(result.m_partCount, MIN_PART_COUNT, MAX_PART_COUNT);   // 부위 수 1 ~ 99
        result.m_currentPhase = std::clamp(result.m_currentPhase, PhaseData::MIN_PHASE, PhaseData::MAX_PHASE);   // 현재 위상 1 ~ 11
        result.m_targetPhase = std::clamp(result.m_targetPhase, result.m_currentPhase, PhaseData::MAX_PHASE);    // 목표 위상 현재 ~ 11
        const std::optional<Data::PhaseStep> step{ Data::GetPhaseStep(result.m_currentPhase) };   // 현재 위상 구간 (최고 위상이면 없음)
        result.m_currentExp = step.has_value() ? std::clamp(result.m_currentExp, MIN_EXP, step->m_requiredExp - EXP_REMAINDER) : MIN_EXP;   // 경험치 0 ~ 필요 − 1
        result.m_lineCount = std::clamp(result.m_lineCount, MIN_LINE_COUNT, Data::LINE_COUNT);   // 줄 수 1 ~ 3
        for (int& owned : result.m_ownedControllers) owned = std::clamp(owned, 0, MAX_OWNED_CONTROLLERS);   // 묶음별 보유 제어기 0 ~ 999,999
        return result;   // 맞춘 입력
    }

    int CountGoalLines(const OptionGoal& goal, std::span<const CurrentLine> lines)  // 목표를 만족하는 줄 수
    {
        const std::span<const PhaseData::EnchantKind> kinds{ Data::GetOptionKinds() };   // 확률표 순서 종류
        int count{};   // 맞는 줄 수
        for (const CurrentLine& line : lines)   // 줄마다
        {
            if (!line.m_kind.has_value() || !line.m_grade.has_value()) continue;   // 종류 · 등급을 모르면 맞지 않은 것으로
            if (static_cast<std::size_t>(*line.m_grade) < static_cast<std::size_t>(goal.m_minGrade)) continue;   // 최소 등급 미만
            for (std::size_t index{}; index < kinds.size() && index < goal.m_kinds.size(); ++index)   // 고른 종류마다
            {
                if (!goal.m_kinds[index]) continue;   // 안 고른 종류
                if (*line.m_kind == kinds[index] || *line.m_kind == Data::ToSupportKind(kinds[index])) { ++count; break; }   // 딜러 · 지원 이름 모두 같은 종류로
            }
        }
        return count;   // 맞는 줄 수
    }

    bool IsOptionReached(const OptionGoal& goal, std::span<const CurrentLine> lines)  // 이미 목표를 만족하는지
    {
        if (!std::ranges::any_of(goal.m_kinds, std::identity{})) return false;   // 옵션 목표가 없으면 달성 판정 없음
        return CountGoalLines(goal, lines) >= std::clamp(goal.m_lineCount, MIN_LINE_COUNT, Data::LINE_COUNT);   // 맞는 줄이 줄 수 이상
    }

    PartPlan CalculatePart(const InfusionRequest& common, PhaseData::EnchantGroup group, int currentPhase, bool isOptionReached, std::optional<double> corePrice)  // 부위 하나
    {
        InfusionRequest request{ common };   // 공통 입력에서 시작
        request.m_group = group;               // 부위 묶음
        request.m_partCount = MIN_PART_COUNT;  // 부위 1개
        request.m_currentPhase = currentPhase; // 부위 현재 위상
        request.m_currentExp = MIN_EXP;        // 위상 경험치는 API에 없음 → 0
        if (isOptionReached) request.m_kinds.fill(false);   // 이미 달성 → 옵션 시도 없이 위상만
        request = Normalize(request);          // 범위 안으로 (목표 위상 < 현재면 현재로)

        PartPlan part;   // 결과
        part.m_group = request.m_group;                       // 묶음
        part.m_currentPhase = request.m_currentPhase;         // 현재 위상
        part.m_isOptionReached = isOptionReached;             // 달성 여부
        part.m_plan = Calculate(request);                     // 위상 · 옵션
        part.m_cost = CalculateCost(request, part.m_plan, corePrice);   // 비용 (부위 1개)
        return part;   // 부위 결과
    }

    PartTotal SumParts(std::span<const PartPlan> parts, const InfusionRequest& common)  // 선택 부위 합계
    {
        const InfusionRequest normalized{ Normalize(common) };   // 보유 제어기 범위 맞춤
        PartTotal total;   // 결과
        std::array<bool, GROUP_COUNT> isPriceMissing{};   // 묶음별 시세 없음
        std::array<int, GROUP_COUNT> unreachedCounts{};   // 묶음별 옵션 미달성 부위 수 (보유 분량 계산용)
        for (const PartPlan& part : parts)   // 부위마다
        {
            const std::size_t groupIndex{ static_cast<std::size_t>(part.m_group) };   // 묶음 칸
            if (groupIndex >= GROUP_COUNT) continue;   // 잘못된 묶음은 건너뜀 (경계 검사)
            GroupTotal& group{ total.m_groups[groupIndex] };   // 묶음 합계
            ++group.m_partCount;                                            // 부위 수
            if (part.m_isOptionReached) ++group.m_reachedCount;             // 달성 부위 수
            else if (part.m_plan.m_hasOptionGoal) ++unreachedCounts[groupIndex];   // 옵션을 노리는 부위
            group.m_phaseMean += part.m_plan.m_phase.m_mean;                // 위상 평균
            group.m_phaseCeiling += part.m_plan.m_phase.m_ceiling;          // 위상 천장
            group.m_infusions += part.m_cost.m_infusions;                   // 주입
            group.m_gold += part.m_cost.m_gold;                             // 골드
            group.m_cores += part.m_cost.m_cores;                           // 마력핵
            group.m_controllers += part.m_cost.m_controllers;               // 제어기
            if (part.m_cost.m_coreGold.has_value()) group.m_coreGold = group.m_coreGold.value_or(IMPOSSIBLE) + *part.m_cost.m_coreGold;   // 마력핵 환산
            else isPriceMissing[groupIndex] = true;                         // 시세 없음
        }

        bool isTotalPriceMissing{};   // 부위가 있는 묶음 중 시세가 없는 묶음이 있는지
        double coreGold{};            // 마력핵 환산 합
        for (std::size_t groupIndex{}; groupIndex < GROUP_COUNT; ++groupIndex)   // 묶음마다
        {
            GroupTotal& group{ total.m_groups[groupIndex] };   // 묶음 합계
            if (isPriceMissing[groupIndex]) group.m_coreGold.reset();   // 한 부위라도 시세가 없으면 환산 없음
            group.m_ownedControllers = normalized.m_ownedControllers[groupIndex];   // 보유 제어기
            group.m_controllerShortage = std::max(IMPOSSIBLE, group.m_controllers - static_cast<double>(group.m_ownedControllers));   // 부족분
            group.m_packageMonths = group.m_controllerShortage / static_cast<double>(Data::MONTHLY_CONTROLLER_LIMIT);   // 월 30개 기준 개월
            if (group.m_controllers > IMPOSSIBLE && unreachedCounts[groupIndex] > 0 && std::isfinite(group.m_controllers))   // 제어기를 쓰는 부위가 있으면
            {
                group.m_ownedCoverage = static_cast<double>(group.m_ownedControllers) / (group.m_controllers / static_cast<double>(unreachedCounts[groupIndex]));   // 보유분 ÷ 부위당 평균 제어기
            }
            if (group.m_partCount == 0) continue;   // 선택한 부위가 없는 묶음
            total.m_partCount += group.m_partCount;          // 부위 수
            total.m_reachedCount += group.m_reachedCount;    // 달성 부위 수
            total.m_phaseMean += group.m_phaseMean;          // 위상 평균
            total.m_phaseCeiling += group.m_phaseCeiling;    // 위상 천장
            total.m_infusions += group.m_infusions;          // 주입
            total.m_gold += group.m_gold;                    // 골드
            total.m_cores += group.m_cores;                  // 마력핵 개수
            total.m_controllers += group.m_controllers;      // 제어기 개수
            total.m_packageMonths = std::max(total.m_packageMonths, group.m_packageMonths);   // 두 패키지는 따로 사니까 긴 쪽
            if (group.m_coreGold.has_value()) coreGold += *group.m_coreGold;   // 환산 합
            else isTotalPriceMissing = true;                 // 시세 없는 묶음
        }
        if (!isTotalPriceMissing && total.m_partCount > 0) total.m_totalGold = total.m_gold + coreGold;   // 시세가 다 있으면 총 골드
        return total;   // 합계
    }
}
