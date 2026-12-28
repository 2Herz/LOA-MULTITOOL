export module LostArkMultiTool.Services.InfusionCombination;  // 마력 주입 조합별 기댓값 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Models.CombatPhaseData;  // 옵션 등급 · 묶음

// 마력 주입 조합별 기댓값 (상태 없는 함수 모음, 화면 · 저장과 무관 → 자체 검사에서 바로 부를 수 있음)
// 목표 = 줄마다 (옵션 종류, 최소 등급) 1 ~ 3개, 성공 = 서로 다른 줄에 목표를 하나씩 맞춰 줄 수 있음 (순서 무관)
// 확률 가정은 InfusionCalculator와 같음: 3줄 독립, 변성 1회 = 줄 하나의 종류 또는 등급 재굴림, 성공 확률 최대 정책 (같은 확률이면 변성을 덜 쓰는 쪽)
//   종류가 섞이면 이미 맞은 줄을 다시 굴리는 편이 나을 때도 있어 모든 줄 · 두 행동을 다 비교함
export namespace LostArkMultiTool::Services::InfusionCombination  // 조합별 기댓값 네임스페이스 내보내기 시작
{
    // 목표 한 줄
    struct LineGoal
    {
        std::size_t m_kindIndex{};   // 옵션 종류 번호 (InfusionData::GetOptionKinds 순서, 0 ~ 6)
        Models::CombatPhaseData::EnchantGrade m_minGrade{ Models::CombatPhaseData::EnchantGrade::GRADE_LOWEST };   // 최소 등급 (이 등급 이상이면 맞음)

        [[nodiscard]] bool operator==(const LineGoal& other) const noexcept = default;   // 같은 목표인지
    };

    // 조합 하나의 기댓값 (부위 1개 · 옵션만)
    struct CombinationChance
    {
        double m_successChance{};                  // 주입 1회(+ 변성)로 목표를 이룰 확률
        double m_transmutesPerInfusion{};          // 주입 1회당 평균 변성 수
        double m_mean{};                           // 평균 주입 수 (확률 0이면 무한대)
        std::optional<std::int64_t> m_median;      // 50% 지점 (확률 0이면 nullopt)
        std::optional<std::int64_t> m_unlucky;     // 90% 지점 (확률 0이면 nullopt)
        double m_controllers{};                    // 평균 마력 제어기 (변성을 안 쓰면 0)
    };

    // 조합 하나의 골드
    struct CombinationCost
    {
        double m_gold{};            // 평균 주입 × (1회 골드 + 마력핵 시세), 시세가 없으면 1회 골드만
        bool m_isPriceMissing{};    // 마력핵 시세가 없어 1회 골드만 넣음
    };

    // 목표 조합의 기댓값 (transmuteCount = 변성 최대 횟수, 0이면 주입만, 목표가 없거나 3줄을 넘거나 범위 밖이면 확률 0)
    [[nodiscard]] CombinationChance CalculateCombination(std::span<const LineGoal> goals, int transmuteCount);

    // 골드 (corePrice = 그 묶음 마력핵 1개 시세)
    [[nodiscard]] CombinationCost CalculateCost(const CombinationChance& chance, Models::CombatPhaseData::EnchantGroup group, std::optional<double> corePrice);

    // 종류 조합 하나의 줄별 등급 조합 전부 (같은 종류끼리 순서만 다른 건 하나: 2종 25 · 3종 125 · 같은 종류 2줄 15 · 3줄 35)
    [[nodiscard]] std::vector<std::vector<LineGoal>> EnumerateGrades(std::span<const std::size_t> kinds);

    // 목표를 EnumerateGrades 행과 같은 순서로 (종류 번호 → 낮은 등급 먼저) → 고른 줄이 몇 번째 행인지 찾을 때
    [[nodiscard]] std::vector<LineGoal> SortGoals(std::span<const LineGoal> goals);

    // 고른 행의 등급을 화면 줄에 옮기기 (같은 종류끼리 위 줄부터 차례로, 맞는 종류가 없는 줄은 그대로)
    void ApplyGrades(std::span<LineGoal> lines, std::span<const LineGoal> selected);
}
