module LostArkMultiTool.Services.InfusionCombination;  // 마력 주입 조합별 기댓값 모듈 구현 파일

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Models.CombatPhaseData;       // 옵션 등급 · 묶음
import LostArkMultiTool.Models.InfusionData;          // 확률 · 비용 표
import LostArkMultiTool.Services.InfusionCalculator;  // 기하분포 분위수

namespace LostArkMultiTool::Services::InfusionCombination  // 조합별 기댓값 네임스페이스 시작
{
    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        namespace PhaseData = Models::CombatPhaseData;   // 옵션 등급 (짧게 쓰기)
        namespace Data = Models::InfusionData;           // 확률 · 비용 표 (짧게 쓰기)
        namespace Calc = Services::InfusionCalculator;   // 분위수 (짧게 쓰기)

        constexpr std::size_t LINES{ static_cast<std::size_t>(Data::LINE_COUNT) };   // 줄 수 (3)
        constexpr double PROBABILITY_UNIT{ static_cast<double>(Data::PROBABILITY_SCALE) };   // 만분율 → 확률
        constexpr double TIE_TOLERANCE{ 1e-9 };          // 이 비율 안의 차이는 같은 확률로 봄 (InfusionCalculator와 같은 값)
        constexpr double SAME_ORDER_COUNT{ 1.0 };        // 세 줄이 모두 같을 때 줄 순서 수
        constexpr double PAIR_ORDER_COUNT{ 3.0 };        // 두 줄만 같을 때 줄 순서 수
        constexpr double DISTINCT_ORDER_COUNT{ 6.0 };    // 세 줄이 모두 다를 때 줄 순서 수

        using LineSet = std::array<std::size_t, LINES>;   // 세 줄의 상태 번호 (작은 번호부터 → 줄 순서를 구분하지 않음)

        // 남은 변성으로 얻는 결과
        struct Outcome
        {
            double m_chance{};       // 성공 확률
            double m_transmutes{};   // 평균 변성 수
        };

        // 후보가 더 좋은지: 확률이 높은 쪽, 같은 확률이면 변성을 덜 쓰는 쪽
        [[nodiscard]] bool IsBetter(const Outcome& candidate, const std::optional<Outcome>& best) noexcept
        {
            if (!best.has_value()) return true;   // 첫 후보
            const double tolerance{ TIE_TOLERANCE * std::max(candidate.m_chance, best->m_chance) };   // 같은 확률로 볼 차이
            if (candidate.m_chance > best->m_chance + tolerance) return true;                          // 확률이 확실히 높음
            return std::abs(candidate.m_chance - best->m_chance) <= tolerance && candidate.m_transmutes < best->m_transmutes;   // 같은 확률이면 변성 수 비교
        }

        // 목표 하나를 묶은 상태 번호로 바꾼 것
        struct ClassGoal
        {
            std::size_t m_kindClass{};   // 종류 묶음 번호
            std::size_t m_gradeBand{};   // 최소 등급 구간 번호 (이 구간 이상이면 맞음)
        };

        // 조합 풀이: 줄 상태를 (목표에 나온 종류 · 그 밖) × (목표 등급 경계로 나눈 구간)으로만 묶어 변성 횟수만큼 거꾸로 계산
        class CombinationSolver
        {
        public:
            explicit CombinationSolver(std::span<const LineGoal> goals)
            {
                std::vector<std::size_t> kinds;    // 목표에 나온 종류 (중복 없이)
                std::vector<std::size_t> grades;   // 목표에 나온 최소 등급 (중복 없이)
                for (const LineGoal& goal : goals)   // 목표마다
                {
                    kinds.push_back(goal.m_kindIndex);                            // 종류
                    grades.push_back(static_cast<std::size_t>(goal.m_minGrade));  // 등급
                }
                for (std::vector<std::size_t>* values : { &kinds, &grades })   // 두 목록 모두
                {
                    std::ranges::sort(*values);                                                  // 작은 번호부터
                    values->erase(std::ranges::unique(*values).begin(), values->end());   // 중복 제거
                }

                double otherChance{ 1.0 };   // 목표에 없는 종류가 나올 확률
                for (const std::size_t kind : kinds)   // 목표 종류마다
                {
                    m_kindChances.push_back(static_cast<double>(Data::GetKindChance(Data::GetOptionKinds()[kind])) / PROBABILITY_UNIT);   // 등장 확률
                    otherChance -= m_kindChances.back();   // 나머지에서 뺌
                }
                m_kindChances.push_back(std::max(0.0, otherChance));   // 마지막 묶음 = 그 밖의 종류

                m_gradeChances.assign(grades.size() + 1, 0.0);   // 구간 수 = 경계 수 + 1 (0번 = 어느 목표에도 모자란 등급)
                for (std::size_t grade{}; grade < PhaseData::ENCHANT_GRADE_COUNT; ++grade)   // 등급마다
                {
                    const auto band{ static_cast<std::size_t>(std::ranges::upper_bound(grades, grade) - grades.begin()) };   // 만족하는 경계 수 = 구간 번호
                    m_gradeChances[band] += static_cast<double>(Data::GetGradeChance(static_cast<PhaseData::EnchantGrade>(grade))) / PROBABILITY_UNIT;   // 구간 확률에 더하기
                }
                for (const LineGoal& goal : goals)   // 목표를 묶음 번호로
                {
                    const auto kindClass{ static_cast<std::size_t>(std::ranges::lower_bound(kinds, goal.m_kindIndex) - kinds.begin()) };   // 종류 묶음
                    const auto band{ static_cast<std::size_t>(std::ranges::upper_bound(grades, static_cast<std::size_t>(goal.m_minGrade)) - grades.begin()) };   // 최소 구간
                    m_goals.push_back(ClassGoal{ kindClass, band });   // 묶은 목표
                }
                m_stateCount = m_kindChances.size() * m_gradeChances.size();   // 줄 상태 수 (같은 등급이면 최대 8)
            }

            // 주입 1회의 성공 확률 · 평균 변성 수
            [[nodiscard]] Outcome Solve(int transmuteCount) const
            {
                const std::vector<LineSet> sets{ MakeLineSets() };   // 순서 없는 세 줄 묶음 전부
                std::vector<Outcome> values(m_stateCount * m_stateCount * m_stateCount);   // 남은 변성 0회일 때 결과 (칸 번호 = GetSlot)
                std::vector<bool> successes(values.size());                                // 이미 성공한 묶음
                for (const LineSet& lines : sets)   // 묶음마다
                {
                    const std::size_t slot{ GetSlot(lines) };   // 칸 번호
                    successes[slot] = IsSuccess(lines);          // 목표를 이뤘는지
                    StoreAll(values, lines, Outcome{ successes[slot] ? 1.0 : 0.0, 0.0 });   // 변성이 없으면 지금 줄 그대로
                }

                std::vector<Outcome> next{ values };   // 변성을 하나 더 쓸 수 있을 때 결과
                for (int remaining{}; remaining < transmuteCount; ++remaining)   // 남은 변성을 하나씩 늘림
                {
                    for (const LineSet& lines : sets)   // 묶음마다
                    {
                        const std::size_t slot{ GetSlot(lines) };   // 칸 번호
                        if (!successes[slot]) StoreAll(next, lines, FindBest(lines, values));   // 성공한 묶음은 멈춤 (값 그대로)
                    }
                    values.swap(next);   // 이번 결과를 다음 계산의 바탕으로
                }

                Outcome total;   // 처음 세 줄에 대한 평균
                for (const LineSet& lines : sets)   // 묶음마다
                {
                    const double chance{ GetInitialChance(lines) };   // 주입으로 이 묶음이 나올 확률
                    const Outcome& value{ values[GetSlot(lines)] };   // 그때 결과
                    total.m_chance += chance * value.m_chance;            // 성공 확률
                    total.m_transmutes += chance * value.m_transmutes;    // 평균 변성 수
                }
                return total;   // 주입 1회 결과
            }

        private:
            // 세 줄 묶음 → 결과 칸 번호
            [[nodiscard]] std::size_t GetSlot(const LineSet& lines) const noexcept
            {
                std::size_t slot{};   // 칸 번호
                for (const std::size_t state : lines) slot = slot * m_stateCount + state;   // 상태 수 진법
                return slot;   // 칸 번호
            }

            // 한 묶음의 결과를 줄 순서 6가지 칸에 모두 적기 (한 줄이 바뀐 뒤 정렬하지 않고 바로 찾으려고)
            void StoreAll(std::vector<Outcome>& values, const LineSet& lines, const Outcome& outcome) const noexcept
            {
                const auto [first, second, third] { lines };   // 세 줄
                for (const LineSet& order : { LineSet{ first, second, third }, LineSet{ first, third, second }, LineSet{ second, first, third }, LineSet{ second, third, first }, LineSet{ third, first, second }, LineSet{ third, second, first } }) values[GetSlot(order)] = outcome;   // 순서마다
            }

            // 순서 없는 세 줄 묶음 전부 (작은 번호부터)
            [[nodiscard]] std::vector<LineSet> MakeLineSets() const
            {
                std::vector<LineSet> sets;   // 묶음 목록
                for (std::size_t first{}; first < m_stateCount; ++first)   // 첫 줄
                {
                    for (std::size_t second{ first }; second < m_stateCount; ++second)   // 둘째 줄
                    {
                        for (std::size_t third{ second }; third < m_stateCount; ++third) sets.push_back(LineSet{ first, second, third });   // 셋째 줄
                    }
                }
                return sets;   // 묶음 목록
            }

            // 서로 다른 줄에 목표를 하나씩 맞출 수 있는지 (줄 순서를 모두 시도)
            [[nodiscard]] bool IsSuccess(const LineSet& lines) const
            {
                LineSet order{};   // 목표마다 맞출 줄 번호
                std::ranges::iota(order, std::size_t{});   // 0 · 1 · 2부터
                do
                {
                    bool isMatched{ true };   // 이 순서로 다 맞는지
                    for (std::size_t index{}; index < m_goals.size() && isMatched; ++index)   // 목표마다
                    {
                        const std::size_t state{ lines[order[index]] };   // 맞춰 볼 줄
                        isMatched = state / m_gradeChances.size() == m_goals[index].m_kindClass && state % m_gradeChances.size() >= m_goals[index].m_gradeBand;   // 종류 같음 · 등급 이상
                    }
                    if (isMatched) return true;   // 맞는 순서가 있음
                } while (std::ranges::next_permutation(order).found);   // 다음 순서
                return false;   // 어떤 순서로도 안 맞음
            }

            // 주입으로 이 묶음이 나올 확률 (줄 순서 수 × 줄마다 확률)
            [[nodiscard]] double GetInitialChance(const LineSet& lines) const noexcept
            {
                const bool isFrontSame{ lines[0] == lines[1] };   // 앞 두 줄이 같음
                const bool isBackSame{ lines[1] == lines[2] };    // 뒤 두 줄이 같음 (정렬돼 있어 이 둘만 보면 됨)
                double chance{ isFrontSame && isBackSame ? SAME_ORDER_COUNT : isFrontSame || isBackSame ? PAIR_ORDER_COUNT : DISTINCT_ORDER_COUNT };   // 순서 수
                for (const std::size_t state : lines) chance *= m_kindChances[state / m_gradeChances.size()] * m_gradeChances[state % m_gradeChances.size()];   // 종류 × 등급
                return chance;   // 묶음 확률
            }

            // 가장 좋은 변성: 모든 줄 × (종류 · 등급) 재굴림 비교 (성공할 길이 없으면 변성을 쓰지 않음)
            [[nodiscard]] Outcome FindBest(const LineSet& lines, const std::vector<Outcome>& values) const
            {
                std::optional<Outcome> best;   // 지금까지 가장 좋은 결과
                const std::array<std::size_t, LINES> weights{ m_stateCount * m_stateCount, m_stateCount, 1 };   // 줄마다 칸 번호 자릿값 (GetSlot과 같은 진법)
                const std::size_t slot{ GetSlot(lines) };   // 지금 묶음의 칸 번호
                for (std::size_t line{}; line < LINES; ++line)   // 줄마다
                {
                    if (line > 0 && lines[line] == lines[line - 1]) continue;   // 앞 줄과 같은 상태면 결과도 같음
                    const std::size_t kindClass{ lines[line] / m_gradeChances.size() };   // 지금 종류 묶음
                    const std::size_t band{ lines[line] % m_gradeChances.size() };        // 지금 등급 구간
                    const std::size_t baseSlot{ slot - lines[line] * weights[line] };     // 이 줄을 뺀 칸 번호
                    Outcome kindReroll{ 0.0, 1.0 };    // 종류 재굴림 (변성 1회 사용)
                    for (std::size_t kind{}; kind < m_kindChances.size(); ++kind) AddResult(kindReroll, m_kindChances[kind], values[baseSlot + (kind * m_gradeChances.size() + band) * weights[line]]);   // 나올 종류마다
                    Outcome gradeReroll{ 0.0, 1.0 };   // 등급 재굴림 (변성 1회 사용)
                    for (std::size_t grade{}; grade < m_gradeChances.size(); ++grade) AddResult(gradeReroll, m_gradeChances[grade], values[baseSlot + (kindClass * m_gradeChances.size() + grade) * weights[line]]);   // 나올 구간마다
                    if (IsBetter(kindReroll, best)) best = kindReroll;     // 종류 재굴림이 더 좋음
                    if (IsBetter(gradeReroll, best)) best = gradeReroll;   // 등급 재굴림이 더 좋음
                }
                return best.has_value() && best->m_chance > 0.0 ? *best : Outcome{};   // 가망이 없으면 멈춤
            }

            // 다시 굴린 뒤 결과를 확률만큼 더하기
            static void AddResult(Outcome& total, double chance, const Outcome& value) noexcept
            {
                total.m_chance += chance * value.m_chance;            // 성공 확률
                total.m_transmutes += chance * value.m_transmutes;    // 이어서 쓰는 변성 수
            }

            std::vector<double> m_kindChances;    // 종류 묶음 확률 (마지막 = 그 밖)
            std::vector<double> m_gradeChances;   // 등급 구간 확률 (0번 = 모자란 등급)
            std::vector<ClassGoal> m_goals;       // 묶음 번호로 바꾼 목표
            std::size_t m_stateCount{};           // 줄 상태 수 (종류 묶음 × 등급 구간)
        };

        // 계산할 수 있는 목표인지 (1 ~ 3개 · 종류와 등급이 범위 안)
        [[nodiscard]] bool IsValid(std::span<const LineGoal> goals) noexcept
        {
            return !goals.empty() && goals.size() <= LINES && std::ranges::all_of(goals, [](const LineGoal& goal) {   // 개수
                return goal.m_kindIndex < Data::OPTION_KIND_COUNT && static_cast<std::size_t>(goal.m_minGrade) < PhaseData::ENCHANT_GRADE_COUNT; });   // 범위 (경계 검사)
        }

        // 1회 확률 · 주입당 변성 → 평균 · 50% · 90% 지점 · 제어기
        [[nodiscard]] CombinationChance MakeChance(double successChance, double transmutesPerInfusion)
        {
            CombinationChance chance;   // 결과
            chance.m_successChance = successChance;                      // 1회 확률
            chance.m_transmutesPerInfusion = transmutesPerInfusion;      // 주입당 변성
            chance.m_mean = successChance > 0.0 ? 1.0 / successChance : std::numeric_limits<double>::infinity();   // 평균 주입
            chance.m_median = Calc::GetGeometricQuantile(successChance, Calc::MEDIAN_PROBABILITY);      // 50% 지점
            chance.m_unlucky = Calc::GetGeometricQuantile(successChance, Calc::UNLUCKY_PROBABILITY);    // 90% 지점
            chance.m_controllers = transmutesPerInfusion > 0.0 ? chance.m_mean * transmutesPerInfusion * Data::CONTROLLER_PER_TRANSMUTE : 0.0;   // 제어기 (무한대 × 0 방지)
            return chance;   // 결과
        }

        // 등급 조합을 한 줄씩 늘리기 (바로 앞 줄과 같은 종류면 앞 등급 이상만)
        void AppendGrades(std::vector<std::vector<LineGoal>>& result, std::vector<LineGoal>& current, std::span<const std::size_t> kinds)
        {
            if (current.size() == kinds.size()) { result.push_back(current); return; }   // 다 골랐음
            const std::size_t kind{ kinds[current.size()] };   // 이번 줄 종류
            const bool isSameKind{ !current.empty() && current.back().m_kindIndex == kind };   // 앞 줄과 같은 종류
            for (std::size_t grade{ isSameKind ? static_cast<std::size_t>(current.back().m_minGrade) : 0 }; grade < PhaseData::ENCHANT_GRADE_COUNT; ++grade)   // 고를 수 있는 등급
            {
                current.push_back(LineGoal{ kind, static_cast<PhaseData::EnchantGrade>(grade) });   // 고르고
                AppendGrades(result, current, kinds);   // 다음 줄
                current.pop_back();                     // 되돌리기
            }
        }
    }

    CombinationChance CalculateCombination(std::span<const LineGoal> goals, int transmuteCount)
    {
        if (!IsValid(goals)) return MakeChance(0.0, 0.0);   // 이룰 수 없는 목표
        const Outcome outcome{ CombinationSolver{ goals }.Solve(std::clamp(transmuteCount, 0, Data::MAX_TRANSMUTE_COUNT)) };   // 주입 1회 결과
        return MakeChance(outcome.m_chance, outcome.m_transmutes);   // 평균 · 지점 · 제어기
    }

    CombinationCost CalculateCost(const CombinationChance& chance, PhaseData::EnchantGroup group, std::optional<double> corePrice)
    {
        const double infusionGold{ static_cast<double>(Data::GetInfusionGold(group)) };                       // 주입 1회 골드
        const double coreGold{ corePrice.value_or(0.0) * static_cast<double>(Data::CORE_PER_INFUSION) };      // 주입 1회 마력핵 환산
        return CombinationCost{ chance.m_mean * (infusionGold + coreGold), !corePrice.has_value() };          // 평균 주입만큼
    }

    std::vector<std::vector<LineGoal>> EnumerateGrades(std::span<const std::size_t> kinds)
    {
        std::vector<std::vector<LineGoal>> result;   // 조합 목록
        if (kinds.empty() || kinds.size() > LINES) return result;   // 범위 밖
        std::vector<LineGoal> current;               // 고르는 중인 조합
        AppendGrades(result, current, kinds);        // 줄마다 고르기
        return result;   // 최대 125개
    }

    std::vector<LineGoal> SortGoals(std::span<const LineGoal> goals)
    {
        std::vector<LineGoal> sorted(goals.begin(), goals.end());   // 복사
        std::ranges::sort(sorted, {}, [](const LineGoal& goal) { return std::pair{ goal.m_kindIndex, goal.m_minGrade }; });   // 종류 → 등급
        return sorted;   // 정렬한 목표
    }

    void ApplyGrades(std::span<LineGoal> lines, std::span<const LineGoal> selected)
    {
        std::vector<LineGoal> remaining(selected.begin(), selected.end());   // 아직 옮기지 않은 목표
        for (LineGoal& line : lines)   // 위 줄부터
        {
            const auto found{ std::ranges::find(remaining, line.m_kindIndex, &LineGoal::m_kindIndex) };   // 같은 종류의 첫 목표
            if (found == remaining.end()) continue;   // 맞는 종류 없음
            line.m_minGrade = found->m_minGrade;       // 등급 옮기기
            remaining.erase(found);                    // 한 번만 씀
        }
    }
}
