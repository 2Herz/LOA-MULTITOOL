module LostArkMultiTool.Views.InfusionCalculatorView;  // 마력 주입 계산기 화면 모듈 구현: 줄별 기댓값 카드 (줄마다 옵션 | 수치 고르기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.Renderer;       // 렌더러 (영역 · 글자)
import LostArkMultiTool.Views.PageLayout;    // 카드 (공통 화면 틀)
import LostArkMultiTool.Views.Theme;         // 색 · 글꼴 크기
import LostArkMultiTool.Views.UI.ComboBox;   // 목록 고르기 부품
import LostArkMultiTool.Views.UI.Control;    // 부품 기반 (배치 · 잠금)
import LostArkMultiTool.Views.UI.ControlHost;   // 부품 호스트

namespace LostArkMultiTool::Views  // 화면 네임스페이스 시작
{
    namespace  // 파일 내부 전용 상수 영역 시작
    {
        // ===== 문구 =====
        constexpr std::wstring_view CARD_TITLE{ L"줄별 기댓값" };       // 카드 제목
        constexpr std::wstring_view FOOTER_TEXT{ L"고른 등급 이상이면 맞은 줄로 계산해요. 줄 순서는 상관없어요." };   // 계산 기준
        constexpr std::wstring_view EMPTY_TEXT{ L"옵션을 골라 주세요" };   // 모두 상관없음
        constexpr std::wstring_view KIND_LABEL{ L"옵션" };               // 옵션 목록 이름
        constexpr std::wstring_view GRADE_LABEL{ L"수치" };              // 수치 목록 이름
        constexpr std::wstring_view ANY_KIND_TEXT{ L"상관없음" };        // 옵션 목록 첫 항목
        constexpr std::array<std::wstring_view, INFUSION_LINE_COUNT> LINE_TEXTS{ L"1줄", L"2줄", L"3줄" };   // 줄 이름
        constexpr std::array<std::wstring_view, 5> GRADE_ITEMS{ L"최하급", L"하급", L"중급", L"상급", L"최상급" };   // 수치 목록 (칸 번호 = EnchantGrade)
        constexpr std::array<std::wstring_view, INFUSION_LINE_STAT_COUNT> STAT_LABELS{ L"1회 확률", L"평균 주입", L"50% 지점", L"90% 지점", L"장신구 골드", L"보구 골드", L"제어기" };   // 결과 이름 (InfusionLineStat 순서)

        // ===== 목록 번호 =====
        constexpr std::size_t ANY_ITEM{ 0 };          // 상관없음
        constexpr std::size_t FIRST_KIND_ITEM{ 1 };   // 첫 옵션 종류 (스킬 위력)
        constexpr std::size_t TOP_GRADE_ITEM{ GRADE_ITEMS.size() - 1 };   // 최상급

        // ===== 배치 (DIP) =====
        constexpr float LINE_LABEL_WIDTH{ 32.0f };   // 줄 이름 ("1줄" 22)
        constexpr float KIND_BOX_WIDTH{ 160.0f };    // 옵션 목록 ("힘 / 민첩 / 지능" 102 + 여백 · 화살표 40)
        constexpr float GRADE_BOX_WIDTH{ 104.0f };   // 수치 목록 ("최하급" 42 + 40)
        constexpr float BOX_GAP{ 8.0f };             // 목록 사이 · 줄 사이
        constexpr float LABEL_ROW_HEIGHT{ PageLayout::FIELD_LABEL_HEIGHT + PageLayout::FIELD_LABEL_GAP };   // 목록 위 이름 줄
        constexpr float ROW_STEP{ PageLayout::CONTROL_HEIGHT + BOX_GAP };   // 줄 하나 간격
        constexpr float BODY_HEIGHT{ LABEL_ROW_HEIGHT + ROW_STEP * static_cast<float>(INFUSION_LINE_COUNT) - BOX_GAP };   // 이름 줄 + 세 줄
        constexpr float CARD_HEIGHT{ PageLayout::CARD_HEADER_HEIGHT + BODY_HEIGHT + PageLayout::TABLE_FOOTER_HEIGHT };     // 카드 높이
        constexpr float RESULT_LEFT_GAP{ 24.0f };    // 목록과 결과 사이
        constexpr float RESULT_GAP{ 12.0f };         // 결과 칸 사이
        constexpr std::size_t RESULT_COLUMNS{ 4 };   // 한 줄에 놓는 결과 수 (확률 · 평균 · 50% · 90% / 골드 2 · 제어기)
        constexpr std::size_t RESULT_ROWS{ (INFUSION_LINE_STAT_COUNT + RESULT_COLUMNS - 1) / RESULT_COLUMNS };   // 결과 줄 수 (2)
        constexpr float RESULT_VALUE_HEIGHT{ 30.0f };   // 결과 값 한 줄 높이
        // 최소 창 카드 884: 결과 자리 = 884 - 36 - (32 + 160 + 8 + 104) - 24 = 520 → 한 칸 121 (가장 긴 값 "0.00000152%" 17 DIP 굵게 108)
        constexpr Core::TextStyle VALUE_STYLE{ Theme::FONT_SIZE_CHART_TITLE, Core::FontWeight::BOLD, Core::TextAlign::LEADING };   // 결과 값
        constexpr Core::TextStyle LINE_STYLE{ Theme::FONT_SIZE_NORMAL, Core::FontWeight::BOLD, Core::TextAlign::LEADING };         // 줄 이름
    }

    // 줄마다 옵션 → 수치 목록을 차례로 만듦 (생성자 초기화 목록에서 한 번)
    std::array<InfusionCalculatorView::LineBox, INFUSION_LINE_COUNT> InfusionCalculatorView::EmplaceLineBoxes()
    {
        std::array<LineBox, INFUSION_LINE_COUNT> boxes{};   // 만든 목록 (호스트 소유)
        for (LineBox& box : boxes)   // 줄마다
        {
            box.m_kind = &m_host.Emplace<UI::ComboBox>();    // 옵션
            box.m_grade = &m_host.Emplace<UI::ComboBox>();   // 수치
        }
        return boxes;   // 세 줄
    }

    // 항목 · 알림 연결, 처음 값 = 세 줄 모두 스킬 위력 최상급
    void InfusionCalculatorView::SetupLines()
    {
        SyncLineKinds();   // 옵션 이름 채우기
        for (const LineBox& box : m_lineBoxes)   // 줄마다
        {
            box.m_grade->SetItems(std::vector<std::wstring>(GRADE_ITEMS.begin(), GRADE_ITEMS.end()));   // 최하급 ~ 최상급
            box.m_kind->SetSelectedIndex(FIRST_KIND_ITEM);   // 스킬 위력
            box.m_grade->SetSelectedIndex(TOP_GRADE_ITEM);   // 최상급
            box.m_kind->SetOnSelectionChanged([this, box]    // 옵션을 바꿈
            {
                box.m_grade->SetEnabled(box.m_kind->GetSelectedIndex().value_or(ANY_ITEM) != ANY_ITEM);   // 상관없음이면 수치 잠금
                if (const auto onChanged{ m_onLineInputChanged }) onChanged();   // 매니저에 알림
            });
            box.m_grade->SetOnSelectionChanged([this]        // 수치를 바꿈
            {
                if (const auto onChanged{ m_onLineInputChanged }) onChanged();   // 매니저에 알림
            });
        }
    }

    // 역할이 바뀌었을 때만 옵션 이름을 다시 채움 (고른 칸은 그대로)
    void InfusionCalculatorView::SyncLineKinds()
    {
        const bool isSupporter{ m_supporterBox.IsChecked() };   // 서포터 여부
        if (m_isLineSupporter == isSupporter) return;            // 이미 맞는 이름
        m_isLineSupporter = isSupporter;                          // 기억
        std::vector<std::wstring> items{ std::wstring{ ANY_KIND_TEXT } };   // 첫 항목 = 상관없음
        for (std::size_t kind{}; kind < m_kindNames.size(); ++kind) items.push_back(isSupporter && kind < m_supportNames.size() ? m_supportNames[kind] : m_kindNames[kind]);   // 종류마다
        for (const LineBox& box : m_lineBoxes)   // 줄마다
        {
            const std::optional<std::size_t> selected{ box.m_kind->GetSelectedIndex() };   // 고른 칸
            box.m_kind->SetItems(items);               // 이름 바꾸기 (선택이 풀림)
            box.m_kind->SetSelectedIndex(selected);    // 고른 칸 되돌리기
        }
    }

    void InfusionCalculatorView::SetOnLineInputChanged(std::function<void()> onLineInputChanged)
    {
        m_onLineInputChanged = std::move(onLineInputChanged);   // 줄별 입력 변경 알림 연결
    }

    InfusionLineInputs InfusionCalculatorView::GetLineInputs() const
    {
        InfusionLineInputs lines{};   // 결과
        for (std::size_t index{}; index < lines.size(); ++index)   // 줄마다
        {
            const std::size_t item{ m_lineBoxes[index].m_kind->GetSelectedIndex().value_or(ANY_ITEM) };   // 옵션 항목 (선택 없으면 상관없음)
            if (item >= FIRST_KIND_ITEM) lines[index].m_kindIndex = item - FIRST_KIND_ITEM;                 // 종류 번호
            lines[index].m_gradeIndex = m_lineBoxes[index].m_grade->GetSelectedIndex().value_or(TOP_GRADE_ITEM);   // 등급 번호
        }
        return lines;   // 세 줄
    }

    void InfusionCalculatorView::SetLineInputs(const InfusionLineInputs& lines)
    {
        for (std::size_t index{}; index < lines.size(); ++index)   // 줄마다
        {
            const InfusionLineInput& line{ lines[index] };   // 넣을 값
            m_lineBoxes[index].m_kind->SetSelectedIndex(line.m_kindIndex.has_value() ? *line.m_kindIndex + FIRST_KIND_ITEM : ANY_ITEM);   // 옵션 (알림 없음)
            m_lineBoxes[index].m_grade->SetSelectedIndex(line.m_gradeIndex);         // 수치 (알림 없음)
            m_lineBoxes[index].m_grade->SetEnabled(line.m_kindIndex.has_value());    // 상관없음이면 잠금
        }
    }

    void InfusionCalculatorView::ShowLineResult(InfusionLineResult result)
    {
        m_lineResult = std::move(result);   // 그릴 때 사용 (카드 높이는 늘 같음)
    }

    // 카드 왼쪽에 세 줄 목록 (줄 이름 | 옵션 | 수치), 오른쪽은 결과 자리
    void InfusionCalculatorView::PlaceLines(Core::RectF& area)
    {
        m_lineBounds = PageLayout::TakeTop(area, CARD_HEIGHT);   // 전체 너비 카드
        const float kindLeft{ m_lineBounds.m_left + PageLayout::CARD_PADDING + LINE_LABEL_WIDTH };   // 옵션 목록 왼쪽
        const float gradeLeft{ kindLeft + KIND_BOX_WIDTH + BOX_GAP };                                // 수치 목록 왼쪽
        float top{ m_lineBounds.m_top + PageLayout::CARD_HEADER_HEIGHT + LABEL_ROW_HEIGHT };         // 첫 줄 위
        for (const LineBox& box : m_lineBoxes)   // 줄마다
        {
            box.m_kind->SetBounds(Core::RectF{ kindLeft, top, kindLeft + KIND_BOX_WIDTH, top + PageLayout::CONTROL_HEIGHT });       // 옵션
            box.m_grade->SetBounds(Core::RectF{ gradeLeft, top, gradeLeft + GRADE_BOX_WIDTH, top + PageLayout::CONTROL_HEIGHT });   // 수치
            top += ROW_STEP;   // 다음 줄
        }
    }

    // 바탕 · 제목 · 목록 이름 · 줄 이름 · 결과 · 안내 줄 (목록은 m_host가 그 위에 그림)
    void InfusionCalculatorView::RenderLines(Core::Renderer& renderer) const
    {
        PageLayout::DrawCard(renderer, m_lineBounds);   // 바탕
        static_cast<void>(PageLayout::DrawCardTitle(renderer, m_lineBounds, CARD_TITLE, m_lineResult.m_guide));   // 제목 · 계산 기준
        const float bodyTop{ m_lineBounds.m_top + PageLayout::CARD_HEADER_HEIGHT };       // 본문 위
        const float labelBottom{ bodyTop + PageLayout::FIELD_LABEL_HEIGHT };              // 이름 줄 아래
        const Core::RectF& kindBounds{ m_lineBoxes.front().m_kind->GetBounds() };         // 첫 줄 옵션 자리
        const Core::RectF& gradeBounds{ m_lineBoxes.front().m_grade->GetBounds() };       // 첫 줄 수치 자리
        PageLayout::DrawFieldLabel(renderer, Core::RectF{ kindBounds.m_left, bodyTop, kindBounds.m_right, labelBottom }, KIND_LABEL);       // "옵션"
        PageLayout::DrawFieldLabel(renderer, Core::RectF{ gradeBounds.m_left, bodyTop, gradeBounds.m_right, labelBottom }, GRADE_LABEL);    // "수치"
        for (std::size_t index{}; index < m_lineBoxes.size(); ++index)   // 줄마다
        {
            const Core::RectF& bounds{ m_lineBoxes[index].m_kind->GetBounds() };   // 옵션 자리
            renderer.DrawString(LINE_TEXTS[index], Core::RectF{ bounds.m_left - LINE_LABEL_WIDTH, bounds.m_top, bounds.m_left, bounds.m_bottom }, Theme::HEADER_TEXT_COLOR, LINE_STYLE);   // "1줄"
        }

        const float resultLeft{ gradeBounds.m_right + RESULT_LEFT_GAP };   // 결과 왼쪽
        RenderLineResult(renderer, Core::RectF{ resultLeft, bodyTop, std::max(resultLeft, m_lineBounds.m_right - PageLayout::CARD_PADDING), bodyTop + BODY_HEIGHT });   // 결과
        PageLayout::DrawTableFooter(renderer, Core::RectF{ m_lineBounds.m_left, m_lineBounds.m_bottom - PageLayout::TABLE_FOOTER_HEIGHT, m_lineBounds.m_right, m_lineBounds.m_bottom },
            FOOTER_TEXT, m_lineResult.m_notice);   // 기준 · 시세 안내
    }

    // 결과 일곱 칸 (위 = 확률 · 평균 · 50% · 90%, 아래 = 장신구 골드 · 보구 골드 · 제어기)
    void InfusionCalculatorView::RenderLineResult(Core::Renderer& renderer, const Core::RectF& bounds) const
    {
        if (!m_lineResult.m_hasGoal)   // 모두 상관없음
        {
            PageLayout::DrawCardMessage(renderer, bounds, EMPTY_TEXT);   // 고르라는 안내
            return;   // 값 없음
        }
        const float cellWidth{ (bounds.GetWidth() - RESULT_GAP * static_cast<float>(RESULT_COLUMNS - 1)) / static_cast<float>(RESULT_COLUMNS) };   // 한 칸 너비
        const float rowHeight{ bounds.GetHeight() / static_cast<float>(RESULT_ROWS) };   // 한 줄 높이
        for (std::size_t index{}; index < m_lineResult.m_values.size(); ++index)   // 결과마다
        {
            const float left{ bounds.m_left + static_cast<float>(index % RESULT_COLUMNS) * (cellWidth + RESULT_GAP) };   // 칸 왼쪽
            const float top{ bounds.m_top + static_cast<float>(index / RESULT_COLUMNS) * rowHeight };                     // 칸 위
            const float valueTop{ top + LABEL_ROW_HEIGHT };   // 값 위
            const bool isGold{ index == static_cast<std::size_t>(InfusionLineStat::LINE_ACCESSORY_GOLD) || index == static_cast<std::size_t>(InfusionLineStat::LINE_RELIC_GOLD) };   // 골드 칸
            const Core::Color& color{ m_lineResult.m_isCaution[index] ? Theme::CAUTION_TEXT_COLOR : isGold ? Theme::HIGHLIGHT_TEXT_COLOR : Theme::HEADER_TEXT_COLOR };   // 시세 없음 · 골드 · 일반
            PageLayout::DrawFieldLabel(renderer, Core::RectF{ left, top, left + cellWidth, top + PageLayout::FIELD_LABEL_HEIGHT }, STAT_LABELS[index]);   // 이름
            PageLayout::DrawFittedString(renderer, m_lineResult.m_values[index], Core::RectF{ left, valueTop, left + cellWidth, valueTop + RESULT_VALUE_HEIGHT }, color, VALUE_STYLE, Theme::FONT_SIZE_SMALL);   // 값
        }
    }
}
