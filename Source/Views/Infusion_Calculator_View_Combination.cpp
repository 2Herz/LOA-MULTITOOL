module LostArkMultiTool.Views.InfusionCalculatorView;  // 마력 주입 계산기 화면 모듈 구현: 등급 조합 카드 (고른 옵션들의 모든 수치 조합)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.Renderer;       // 렌더러 (영역 · 글자 정렬)
import LostArkMultiTool.Views.PageLayout;    // 카드 (공통 화면 틀)
import LostArkMultiTool.Views.Theme;         // 색 · 행 높이
import LostArkMultiTool.Views.UI.Grid;       // 표 부품

namespace LostArkMultiTool::Views  // 화면 네임스페이스 시작
{
    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        constexpr std::size_t COLUMN_COUNT{ INFUSION_COMBINATION_VALUE_COUNT + 1 };   // 이름 열 + 값 열
        // 열 너비 = 가장 긴 글자(머리글 13 · 칸 14 DIP 굵게) + 칸 여백 20 + 반올림 1 → 카드 877, 최소 창 본문 884에 들어감
        constexpr std::array<std::wstring_view, COLUMN_COUNT> GRADE_HEADERS{ L"줄별 최소 등급", L"1회 확률", L"평균 주입", L"장신구 골드", L"보구 골드", L"제어기" };   // 머리글
        constexpr std::array<float, COLUMN_COUNT> GRADE_WEIGHTS{ 353.0f, 112.0f, 99.0f, 99.0f, 99.0f, 99.0f };        // 합 861 ("스위 지원 최하급 · 스피 지원 최하급 · 힘민지 최하급" 332 · "0.00000152%" 89 · "9,999,999개" 78)

        constexpr std::size_t MAX_VISIBLE_ROWS{ 10 };     // 한 번에 보이는 행 (더 많으면 표 안에서 스크롤)
        constexpr float ROW_ALLOWANCE{ 2.0f };            // 픽셀 맞춤 때문에 마지막 행이 빠지지 않게 두는 여유

        // 표 높이: 모든 행, 많으면 MAX_VISIBLE_ROWS까지만
        [[nodiscard]] float GetLimitedHeight(const UI::Grid& grid)
        {
            constexpr float LIMIT{ Theme::GRID_HEADER_HEIGHT + Theme::GRID_ROW_HEIGHT_COMPACT * static_cast<float>(MAX_VISIBLE_ROWS) };   // 머리글 + 10행
            return std::min(grid.GetPreferredHeight(), LIMIT) + ROW_ALLOWANCE;   // 여유 포함
        }
    }

    // 등급 조합 표 열 (이름 열은 왼쪽, 값 열은 오른쪽 정렬)
    std::vector<UI::GridColumn> InfusionCalculatorView::MakeGradeColumns()
    {
        std::vector<UI::GridColumn> columns;   // 열 목록
        columns.reserve(COLUMN_COUNT);         // 열 수만큼
        for (std::size_t column{}; column < COLUMN_COUNT; ++column) columns.push_back(UI::GridColumn{ std::wstring{ GRADE_HEADERS[column] }, GRADE_WEIGHTS[column], column == 0 ? Core::TextAlign::LEADING : Core::TextAlign::TRAILING });   // 열마다
        return columns;   // 완성된 열 목록
    }

    // 생성자에서 한 번: 표 모양 · 알림 연결
    void InfusionCalculatorView::SetupCombination()
    {
        m_gradeGrid.SetRowHeight(Theme::GRID_ROW_HEIGHT_COMPACT);           // 결과 표 행 높이
        m_gradeGrid.SetSelectionMode(UI::GridSelectionMode::SELECT_ROW);    // 행 단위 선택
        m_gradeGrid.SetSelectionAlwaysVisible(true);   // 지금 고른 등급 조합을 늘 강조
        m_gradeGrid.SetOnSelectionChanged([this]       // 마우스 · 방향키로 행을 고름
        {
            const std::optional<std::size_t> row{ m_gradeGrid.GetSelectedRow() };   // 고른 행
            if (!row.has_value()) return;   // 선택이 풀림
            if (const auto onSelected{ m_onGradeRowSelected }) onSelected(*row);   // 매니저에 알림
        });
    }

    void InfusionCalculatorView::SetOnGradeRowSelected(std::function<void(std::size_t row)> onGradeRowSelected)
    {
        m_onGradeRowSelected = std::move(onGradeRowSelected);   // 등급 조합 행 선택 알림 연결
    }

    // 등급 조합 표 다시 채우기 (고른 행 = 선택 표시, 시세 없는 골드 = 주의 색)
    void InfusionCalculatorView::ShowGradeRows(const std::vector<InfusionCombinationRow>& rows, std::wstring title, std::wstring footer, std::optional<std::size_t> selectedRow, bool isMoved)
    {
        m_gradePanel.m_title = std::move(title);     // 카드 제목 (고른 옵션)
        m_gradePanel.m_footer = std::move(footer);   // 아래 안내 줄
        m_gradeGrid.SetRowCount(rows.size());        // 행 수
        for (std::size_t row{}; row < rows.size(); ++row)   // 행마다
        {
            const InfusionCombinationRow& item{ rows[row] };   // 행 내용
            m_gradeGrid.SetCellText(row, 0, item.m_name);      // 줄별 등급
            m_gradeGrid.SetCellStyle(row, 0, UI::GridCellStyle{ Theme::LABEL_BACK_COLOR, Theme::HEADER_TEXT_COLOR });   // 이름 칸
            for (std::size_t value{}; value < item.m_values.size(); ++value)   // 값마다
            {
                m_gradeGrid.SetCellText(row, value + 1, item.m_values[value]);   // 값
                m_gradeGrid.SetCellStyle(row, value + 1, UI::GridCellStyle{ Theme::CELL_BACK_COLOR, item.m_isCaution[value] ? Theme::CAUTION_TEXT_COLOR : Theme::TEXT_COLOR });   // 값 칸
            }
        }
        if (isMoved)   // 고른 조합이 바뀜 (시세만 바뀌면 사용자가 스크롤한 자리를 그대로 둠)
        {
            m_gradeGrid.SelectRow(selectedRow);   // 강조할 행 (알림 없음)
            m_isGradeScrollPending = true;        // 표 높이가 정해진 뒤 그 행이 보이게
        }
        InvalidateLayout();   // 행 수에 맞춰 카드 높이 다시 계산
    }

    // 등급 조합 카드 (표가 넓어 늘 전체 너비) → 아래 끝
    float InfusionCalculatorView::PlaceCombination(const Core::RectF& area)
    {
        const float bottom{ area.m_top + PageLayout::CARD_HEADER_HEIGHT + GetLimitedHeight(m_gradeGrid) + PageLayout::TABLE_FOOTER_HEIGHT };   // 제목 · 표 · 안내 줄
        PlaceTableCard(m_gradePanel, m_gradeGrid, Core::RectF{ area.m_left, area.m_top, area.m_right, bottom });   // 카드 놓기
        if (m_isGradeScrollPending)   // 고른 행이 바뀐 뒤 첫 배치
        {
            m_gradeGrid.SelectRow(m_gradeGrid.GetSelectedRow());   // 고른 행이 보이게 스크롤
            m_isGradeScrollPending = false;   // 한 번만
        }
        return bottom;   // 카드 아래
    }

    // 바탕 · 제목 · 안내 줄
    void InfusionCalculatorView::RenderCombination(Core::Renderer& renderer) const
    {
        const Core::RectF& bounds{ m_gradePanel.m_bounds };   // 카드 영역
        PageLayout::DrawCard(renderer, bounds);               // 바탕
        static_cast<void>(PageLayout::DrawCardTitle(renderer, bounds, m_gradePanel.m_title));   // 제목
        PageLayout::DrawTableFooter(renderer, Core::RectF{ bounds.m_left, bounds.m_bottom - PageLayout::TABLE_FOOTER_HEIGHT, bounds.m_right, bounds.m_bottom }, m_gradePanel.m_footer, std::wstring_view{});   // 안내 줄
    }
}
