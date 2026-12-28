module LostArkMultiTool.Views.InfusionCalculatorManager;  // 마력 주입 계산기 매니저 모듈 구현: 줄별 기댓값 · 등급 조합 (계산 보관 · 화면 전달)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Models.CombatPhaseData;   // 등급 · 묶음
import LostArkMultiTool.Models.InfusionData;      // 변성 최대 횟수
import LostArkMultiTool.Services.InfusionCombination;   // 조합 계산
import LostArkMultiTool.Views.InfusionCalculatorDisplay;   // 글자 만들기
import LostArkMultiTool.Views.InfusionCalculatorView;      // 화면

namespace LostArkMultiTool::Views  // 화면 네임스페이스 시작
{
    namespace  // 파일 내부 전용 보조 함수 영역 시작
    {
        namespace PhaseData = Models::CombatPhaseData;          // 등급 · 묶음 (짧게 쓰기)
        namespace Data = Models::InfusionData;                  // 변성 횟수 (짧게 쓰기)
        namespace Combination = Services::InfusionCombination;  // 조합 계산 (짧게 쓰기)

        // 화면의 세 줄 → 계산 목표 (상관없음인 줄은 뺌, 화면 순서 그대로)
        [[nodiscard]] std::vector<Combination::LineGoal> ToGoals(const InfusionLineInputs& lines)
        {
            std::vector<Combination::LineGoal> goals;   // 목표
            for (const InfusionLineInput& line : lines)   // 줄마다
            {
                if (line.m_kindIndex.has_value()) goals.push_back(Combination::LineGoal{ *line.m_kindIndex, static_cast<PhaseData::EnchantGrade>(line.m_gradeIndex) });   // 고른 줄만
            }
            return goals;   // 0 ~ 3개
        }
    }

    // 고른 세 줄 → 기댓값 카드 · 등급 조합 표 (변성 사용은 위 입력의 설정을 따름)
    void InfusionCalculatorManager::ShowCombinations()
    {
        if (!m_view) return;   // 초기화 전
        const std::vector<Combination::LineGoal> goals{ Combination::SortGoals(ToGoals(m_view->GetLineInputs())) };   // 표 행과 같은 순서의 목표
        std::vector<std::size_t> kinds;   // 고른 종류
        for (const Combination::LineGoal& goal : goals) kinds.push_back(goal.m_kindIndex);   // 목표마다
        const int transmuteCount{ m_request.m_useTransmute ? Data::MAX_TRANSMUTE_COUNT : 0 };   // 변성 최대 횟수
        const bool isKindChanged{ kinds != m_combinations.m_kinds };                             // 표의 행이 바뀌는지
        if (isKindChanged || transmuteCount != m_combinations.m_transmuteCount)   // 다시 계산해야 하면
        {
            m_combinations.m_kinds = std::move(kinds);            // 기억
            m_combinations.m_transmuteCount = transmuteCount;     // 기억
            m_combinations.m_gradeGoals = Combination::EnumerateGrades(m_combinations.m_kinds);   // 최대 125개 (고른 옵션이 없으면 빔)
            m_combinations.m_gradeChances.clear();                // 다시 계산
            for (const std::vector<Combination::LineGoal>& row : m_combinations.m_gradeGoals) m_combinations.m_gradeChances.push_back(Combination::CalculateCombination(row, transmuteCount));   // 조합마다
        }

        const auto found{ std::ranges::find(m_combinations.m_gradeGoals, goals) };   // 지금 고른 등급 조합
        const std::optional<std::size_t> selectedRow{ found == m_combinations.m_gradeGoals.end() ? std::nullopt
            : std::optional<std::size_t>{ static_cast<std::size_t>(found - m_combinations.m_gradeGoals.begin()) } };   // 행 번호 (고른 옵션이 없으면 nullopt)
        const bool isMoved{ isKindChanged || selectedRow != m_combinations.m_selectedRow };   // 강조 행이 바뀌는지
        m_combinations.m_selectedRow = selectedRow;   // 기억

        const InfusionCombinationSource source{ .m_corePrices = { FindCorePrice(PhaseData::EnchantGroup::GROUP_RELIC), FindCorePrice(PhaseData::EnchantGroup::GROUP_ACCESSORY) },   // 묶음별 시세 (칸 번호 = EnchantGroup)
            .m_useTransmute = transmuteCount > 0, .m_isSupporter = m_request.m_isSupporter };   // 변성 · 서포터
        m_view->ShowLineResult(BuildLineResult(source, selectedRow.has_value() ? &m_combinations.m_gradeChances[*selectedRow] : nullptr));   // 기댓값 카드
        InfusionCombinationTable table{ BuildGradeTable(source, m_combinations.m_kinds, m_combinations.m_gradeGoals, m_combinations.m_gradeChances) };   // 표 글자
        m_view->ShowGradeRows(table.m_rows, std::move(table.m_title), std::move(table.m_footer), selectedRow, isMoved);   // 등급 조합 표
    }

    // 등급 조합 표의 행 → 위 수치 목록 (같은 옵션끼리 위 줄부터 낮은 등급)
    void InfusionCalculatorManager::OnGradeRowSelected(std::size_t row)
    {
        if (!m_view || row >= m_combinations.m_gradeGoals.size()) return;   // 범위 밖 (경계 검사)
        InfusionLineInputs lines{ m_view->GetLineInputs() };            // 지금 세 줄
        std::vector<Combination::LineGoal> goals{ ToGoals(lines) };     // 화면 순서 목표
        Combination::ApplyGrades(goals, m_combinations.m_gradeGoals[row]);   // 고른 행의 등급으로
        std::size_t next{};   // 다음에 옮길 목표
        for (InfusionLineInput& line : lines)   // 줄마다
        {
            if (line.m_kindIndex.has_value() && next < goals.size()) line.m_gradeIndex = static_cast<std::size_t>(goals[next++].m_minGrade);   // 상관없음인 줄은 건너뜀
        }
        m_view->SetLineInputs(lines);   // 수치 목록 (알림 없음)
        ShowCombinations();             // 카드 · 강조 행
    }
}
