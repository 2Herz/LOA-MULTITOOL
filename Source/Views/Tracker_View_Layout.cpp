module LostArkMultiTool.Views.TrackerView;

// 낙원력 트래커 화면 중 배치 · 그리기: 입력 줄 · 카드 놓기 · 카드 바탕 · 캐릭터 열 나누기

import std;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Views.FinderViewBase;   // 부품 묶음 · 입력 전달 · 세로 스크롤 공통 바탕
import LostArkMultiTool.Views.PageLayout;
import LostArkMultiTool.Views.Theme;
import LostArkMultiTool.Views.UI.Button;
import LostArkMultiTool.Views.UI.ComboBox;
import LostArkMultiTool.Views.UI.ControlHost;
import LostArkMultiTool.Views.UI.Grid;
import LostArkMultiTool.Views.UI.Label;
import LostArkMultiTool.Views.UI.LineChart;
import LostArkMultiTool.Views.UI.TextBox;
import LostArkMultiTool.Views.ViewCommon;   // 카드 너비 (화면 공용)

namespace LostArkMultiTool::Views
{
    using namespace TrackerViewParts;   // 두 구현 파일이 함께 쓰는 모듈 내부 상수 · 함수 (.ixx에 선언)

    namespace
    {
        using ViewCommon::GetCardWidth;   // 열 너비 합 → 글자가 잘리지 않는 카드 너비

        // ===== 글자 =====
        constexpr std::wstring_view NAME_LABEL_TEXT{ L"대표 캐릭터" };      // 입력칸 위 작은 글자
        constexpr std::wstring_view SEASON_LABEL_TEXT{ L"시즌" };           // 시즌 선택 위 작은 글자
        constexpr std::wstring_view FILTER_COUNT_FORMAT{ L"{}개의 캐릭터" };              // 목록 표 아래 왼쪽
        constexpr std::wstring_view FILTER_COUNT_FILTERED_FORMAT{ L"{}개 / 전체 {}개의 캐릭터" };   // 검색어로 걸러졌을 때
        constexpr std::wstring_view ROSTER_FOOTER_TEXT{ L"낙원력 = 가장 최근 기록 · 높은 순" };   // 목록 표 아래 오른쪽
        constexpr std::wstring_view ROSTER_TITLE{ L"캐릭터별 낙원력" };                          // 목록 카드 제목
        constexpr std::wstring_view GROWTH_TITLE{ L"원정대 평균 낙원력 추이" };                   // 추이 카드 제목 (기록이 없을 때)
        constexpr std::wstring_view RECORD_TITLE{ L"주차별 낙원력 입력" };                        // 입력 카드 제목
        constexpr std::wstring_view RECORD_HINT{ L"칸을 눌러 입력 · 자동 저장" };                 // 입력 표 아래 왼쪽
        constexpr std::wstring_view RECORD_PAGE_HINT{ L"◀ ▶로 다른 캐릭터 보기" };               // 입력 표 아래 오른쪽 (캐릭터가 다 안 들어갈 때)
        constexpr std::wstring_view PAGE_TEXT_FORMAT{ L"{} ~ {} / {}명" };                       // 보이는 캐릭터 범위
        constexpr std::wstring_view SUMMARY_TITLE{ L"시즌 요약" };                                // 요약 카드 제목
        constexpr std::wstring_view STATS_TITLE{ L"주차별 통계" };                                // 통계 카드 제목
        constexpr std::wstring_view EMPTY_WEEK_TITLE{ L"아직 입력할 주차가 없어요" };              // 주차가 없을 때
        constexpr std::wstring_view EMPTY_WEEK_HINT{ L"[주차 추가]를 누르거나 시즌이 시작되면 여기에 입력해요." };   // 해결 방법
        constexpr std::wstring_view EMPTY_ROSTER_TITLE{ L"표시할 캐릭터가 없어요" };
        constexpr std::wstring_view EMPTY_ROSTER_SEARCH_HINT{ L"검색어를 지우거나 다른 이름 · 직업으로 찾아보세요." };
        constexpr std::wstring_view EMPTY_ROSTER_DATA_HINT{ L"원정대 동기화 후 위 표에 낙원력을 입력하면 여기에 보여요." };   // 원정대가 비었을 때 할 일

        // ===== 배치 (DIP) =====
        constexpr float SCHEDULE_LINE_HEIGHT{ 20.0f };       // 이번 주 입력 마감 안내 줄
        constexpr float EXTRA_HEADER_HEIGHT{ HEADER_HEIGHT - Theme::GRID_HEADER_HEIGHT };   // 한 줄 머리글보다 더 높은 만큼
        constexpr float HEADER_CONTROL_HEIGHT{ 32.0f };      // 카드 제목 줄(46) 안에 들어가는 부품 높이
        constexpr float HEADER_CONTROL_GAP{ 6.0f };          // 카드 제목 줄 부품 사이
        constexpr float SMALL_BUTTON_WIDTH{ 34.0f };         // ◀ · ▶ · ✕ 버튼
        constexpr float PAGE_TEXT_WIDTH{ 100.0f };           // "1 ~ 14 / 14명" 81
        constexpr float SEARCH_BOX_WIDTH{ 200.0f };          // 검색칸 (안내 글자 149 + 여백 24)
        constexpr float RANGE_BOX_WIDTH{ 118.0f };           // 그래프 기간 ("최근 12주" 62 + 여백 · 화살표 52)
        constexpr float SIDE_COLUMN_RATIO{ 0.30f };          // 나란히 놓을 때 오른쪽 열 너비 (본문 대비)
        constexpr float HALF{ 0.5f };                        // 가운데 계산
        constexpr Core::TextStyle PAGE_TEXT_STYLE{ Theme::FONT_SIZE_SMALL, Core::FontWeight::NORMAL, Core::TextAlign::CENTER };       // 보이는 캐릭터 범위
        constexpr float ROSTER_CARD_MIN_WIDTH{ GetCardWidth(ROSTER_WIDTHS) };   // 캐릭터별 목록 카드 (774)
        constexpr float STATS_CARD_MIN_WIDTH{ GetCardWidth(STAT_WIDTHS) };      // 주차별 통계 카드 (442)

        // 입력 줄 칸 (순서 = FieldIndex): 최소 너비 · 남는 너비를 나눠 가질 비율
        enum FieldIndex : std::size_t { FIELD_NAME, FIELD_SYNC, FIELD_SEASON, FIELD_ADD_WEEK, FIELD_ADD_SEASON, FIELD_PERIOD, FIELD_UNLOCK, FIELD_COUNT };
        constexpr std::array<PageLayout::FieldSize, FIELD_COUNT> FIELDS{ {   // 칸마다 최소 너비 · 비율
            { 150.0f, 1.0f },   // 닉네임 (안내 글자 89 + 여백 24)
            { 120.0f, 0.0f },   // [원정대 동기화] 89
            { 110.0f, 0.5f },   // 시즌 ("시즌 10" + 여백 · 화살표 52)
            { 88.0f, 0.0f },    // [주차 추가] 61
            { 88.0f, 0.0f },    // [시즌 추가] 61
            { 88.0f, 0.0f },    // [시즌 기간] 61
            { 120.0f, 0.0f }    // [지난 주차 수정] 94
        } };   // 최소 합 836 (간격 6개 포함) → 본문 너비 884에서도 한 줄

        // 카드 제목 줄 오른쪽 끝에서 offset만큼 떨어진 부품 자리
        [[nodiscard]] Core::RectF GetHeaderControlBounds(const Core::RectF& card, float offset, float width) noexcept
        {
            const float right{ card.m_right - PageLayout::CARD_PADDING - offset };                              // 부품 오른쪽
            const float top{ card.m_top + (PageLayout::CARD_HEADER_HEIGHT - HEADER_CONTROL_HEIGHT) * HALF };    // 제목 줄 세로 가운데
            return Core::RectF{ right - width, top, right, top + HEADER_CONTROL_HEIGHT };                       // 부품 자리
        }
    }

    // 카드 · 글자를 먼저 그리고 그 위에 부품(입력칸 · 표 · 그래프)을 그림 → 펼친 목록이 항상 맨 위
    void TrackerView::Render(Core::Renderer& renderer, const Core::RectF& contentArea)
    {
        LayoutPage(contentArea);   // 크기 · 행 수가 바뀌었으면 다시 배치

        PageLayout::DrawFieldLabel(renderer, m_nameLabelBounds, NAME_LABEL_TEXT);                      // 닉네임 입력칸 이름
        PageLayout::DrawFieldLabel(renderer, m_seasonLabelBounds, SEASON_LABEL_TEXT);                  // 시즌 선택 이름
        PageLayout::DrawHeroBand(renderer, m_heroBounds, m_overview.m_hero, m_overview.m_kpis);        // 이번 주 진행 + 보조 숫자
        RenderCards(renderer);                                                                         // 카드 바탕 · 제목 · 안내

        m_host.Render(renderer);       // 부품 + 펼친 목록
        RenderScrollThumb(renderer);   // 내용이 창보다 길 때만
    }

    void TrackerView::RenderCards(Core::Renderer& renderer) const   // 부품 아래에 깔리는 카드 바탕 · 제목 · 안내
    {
        // 주차별 낙원력 입력 (제목 줄 오른쪽 = 캐릭터 열 넘기기)
        const bool hasPages{ m_characterPages.size() > 1 };                                            // 캐릭터가 한 번에 다 안 들어가는지
        const float pagerWidth{ hasPages ? SMALL_BUTTON_WIDTH + PAGE_TEXT_WIDTH + SMALL_BUTTON_WIDTH : 0.0f };   // [◀] 글자 [▶] 너비
        PageLayout::DrawCard(renderer, m_recordCard.m_bounds);                                         // 카드 바탕
        static_cast<void>(PageLayout::DrawCardTitle(renderer, m_recordCard.m_bounds, RECORD_TITLE, {}, pagerWidth));   // 제목
        if (hasPages)   // 보이는 캐릭터 범위
        {
            PageLayout::DrawFittedString(renderer, std::format(PAGE_TEXT_FORMAT, m_shownPage.m_first + 1, m_shownPage.m_last, m_characterCount),   // 제목 줄 가운데 쪽 글자
                m_pageTextBounds, Theme::TEXT_COLOR, PAGE_TEXT_STYLE, Theme::FONT_SIZE_TINY);          // "1 ~ 8 / 14명"
        }
        if (m_weekLabels.empty()) PageLayout::DrawEmptyState(renderer, m_recordCard.m_emptyBounds, EMPTY_WEEK_TITLE, EMPTY_WEEK_HINT);   // 주차 없음 안내
        PageLayout::DrawTableFooter(renderer, m_recordCard.m_footerBounds, RECORD_HINT, hasPages ? RECORD_PAGE_HINT : std::wstring_view{});   // 입력 안내

        // 캐릭터별 낙원력 (제목 줄 오른쪽 = 검색)
        PageLayout::DrawCard(renderer, m_rosterCard.m_bounds);                                         // 카드 바탕
        static_cast<void>(PageLayout::DrawCardTitle(renderer, m_rosterCard.m_bounds, ROSTER_TITLE, {}, SEARCH_BOX_WIDTH + HEADER_CONTROL_GAP + SMALL_BUTTON_WIDTH));   // 제목
        if (m_shownRosterCount == 0)   // 보여 줄 캐릭터가 없으면 해결 방법 안내
        {
            PageLayout::DrawEmptyState(renderer, m_rosterCard.m_emptyBounds, EMPTY_ROSTER_TITLE,   // 빈 표 안내
                m_rosterEntries.empty() ? EMPTY_ROSTER_DATA_HINT : EMPTY_ROSTER_SEARCH_HINT);          // 원정대 없음 · 검색 결과 없음
        }
        const std::wstring countText{ m_shownRosterCount == m_rosterEntries.size() ? std::format(FILTER_COUNT_FORMAT, m_shownRosterCount)
            : std::format(FILTER_COUNT_FILTERED_FORMAT, m_shownRosterCount, m_rosterEntries.size()) };                       // "N개의 캐릭터"
        PageLayout::DrawTableFooter(renderer, m_rosterCard.m_footerBounds, countText, ROSTER_FOOTER_TEXT);                   // 표 아래 줄

        // 평균 낙원력 추이 (제목 줄 오른쪽 = 기간)
        PageLayout::DrawCard(renderer, m_growthBounds);                                                // 카드 바탕
        static_cast<void>(PageLayout::DrawCardTitle(renderer, m_growthBounds, m_hasChartPoints ? std::wstring_view{ m_chartText } : GROWTH_TITLE, {}, RANGE_BOX_WIDTH + HEADER_CONTROL_GAP));   // "시즌 5 · 주차별 평균 낙원력"
        if (!m_hasChartPoints) PageLayout::DrawCardMessage(renderer, PageLayout::GetChartBounds(m_growthBounds), m_chartText);   // 기록 없음 안내

        // 시즌 요약
        PageLayout::DrawCard(renderer, m_summaryBounds);                                               // 카드 바탕
        PageLayout::DrawKeyValueRows(renderer, PageLayout::DrawCardTitle(renderer, m_summaryBounds, SUMMARY_TITLE), m_overview.m_rows);   // 이름 … 값

        // 주차별 통계
        PageLayout::DrawCard(renderer, m_statsCard.m_bounds);                                          // 카드 바탕
        static_cast<void>(PageLayout::DrawCardTitle(renderer, m_statsCard.m_bounds, STATS_TITLE));     // 제목
        if (m_weekLabels.empty()) PageLayout::DrawEmptyState(renderer, m_statsCard.m_emptyBounds, EMPTY_WEEK_TITLE, {});   // 주차 없음
    }

    // 위에서부터: 입력 줄 → 마감 안내 → 히어로 띠 → 주차별 입력 표(전체 너비) → 캐릭터별 목록 · 추이 · 시즌 요약 · 주차별 통계
    float TrackerView::PlacePage(Core::RectF area, float viewHeight)
    {
        const float viewBottom{ area.m_top + viewHeight };                        // 스크롤하지 않았을 때 화면 아래
        PlaceFields(area);                                                        // 입력 줄 · 마감 안내
        m_heroBounds = PageLayout::TakeTop(area, PageLayout::HERO_BAND_HEIGHT);   // 히어로 띠
        PlaceRecordCard(area, viewBottom);                                        // 입력 표
        PlaceDetailCards(area);                                                   // 나머지 카드
        return std::max({ m_rosterCard.m_bounds.m_bottom, m_summaryBounds.m_bottom, m_statsCard.m_bounds.m_bottom });   // 마지막 내용의 아래
    }

    // 입력 줄: [닉네임] [원정대 동기화] [시즌] [주차 추가] [시즌 추가] [시즌 기간] [지난 주차 수정] + 아래에 마감 안내
    void TrackerView::PlaceFields(Core::RectF& area)
    {
        const std::vector<PageLayout::FieldLabel> slots{ PageLayout::LayoutFieldRow(area, FIELDS) };   // 칸 자리 (좁으면 다음 줄로)
        m_nameBox.SetBounds(slots[FIELD_NAME].m_controlBounds);                // 닉네임
        m_syncButton.SetBounds(slots[FIELD_SYNC].m_controlBounds);             // 원정대 동기화
        m_seasonBox.SetBounds(slots[FIELD_SEASON].m_controlBounds);            // 시즌
        m_addWeekButton.SetBounds(slots[FIELD_ADD_WEEK].m_controlBounds);      // 주차 추가
        m_addSeasonButton.SetBounds(slots[FIELD_ADD_SEASON].m_controlBounds);  // 시즌 추가
        m_periodButton.SetBounds(slots[FIELD_PERIOD].m_controlBounds);         // 시즌 기간
        m_unlockButton.SetBounds(slots[FIELD_UNLOCK].m_controlBounds);         // 지난 주차 수정
        m_nameLabelBounds = slots[FIELD_NAME].m_labelBounds;                   // 이름 자리
        m_seasonLabelBounds = slots[FIELD_SEASON].m_labelBounds;               // 이름 자리

        const bool hasSchedule{ !m_scheduleLabel.GetText().empty() };          // 기간 있는 시즌만 안내가 있음
        m_scheduleLabel.SetBounds(hasSchedule ? PageLayout::TakeTop(area, SCHEDULE_LINE_HEIGHT) : Core::RectF{});   // 없으면 줄도 없음
    }

    // 주차별 입력 표: 전체 너비에 들어가는 만큼 캐릭터를 보이고, 높이는 주차 수만큼 (화면을 넘으면 표 안에서 스크롤 → 방향키로 옮긴 칸이 항상 보임)
    void TrackerView::PlaceRecordCard(Core::RectF& area, float viewBottom)
    {
        const std::size_t weekCount{ m_weekLabels.size() };                                            // 주차 수
        const float availableHeight{ viewBottom - area.m_top - EXTRA_HEADER_HEIGHT };                  // 화면에 남은 높이
        const float cardHeight{ PageLayout::FitTableCardHeight(weekCount, availableHeight, Theme::GRID_ROW_HEIGHT_COMPACT) + EXTRA_HEADER_HEIGHT };   // 카드 높이 (두 줄 머리글 몫을 더함)
        m_recordCard = PageLayout::LayoutTableCard(PageLayout::TakeTop(area, cardHeight), weekCount == 0);   // 표 · 안내 · 아래 줄
        if (weekCount == 0)   // 머리글만 있을 때도 두 줄이 다 보이게
        {
            m_recordCard.m_gridBounds.m_bottom += EXTRA_HEADER_HEIGHT;                                 // 머리글 높이
            m_recordCard.m_emptyBounds.m_top += EXTRA_HEADER_HEIGHT;                                   // 안내는 그 아래
        }
        UpdateCharacterPages(m_recordCard.m_gridBounds.m_right - m_recordCard.m_gridBounds.m_left - WEEK_COLUMN_WIDTH);   // 주차 열을 뺀 너비로 캐릭터 나누기
        m_grid.SetBounds(m_recordCard.m_gridBounds);                                                   // 표 자리

        // 제목 줄 오른쪽: [◀] 1 ~ 8 / 14명 [▶] (한 번에 다 보이면 숨김)
        const Core::RectF& card{ m_recordCard.m_bounds };                                              // 입력 카드
        const bool hasPages{ m_characterPages.size() > 1 };                                            // 넘길 것이 있는지
        m_nextButton.SetBounds(GetHeaderControlBounds(card, 0.0f, SMALL_BUTTON_WIDTH));                // ▶
        m_pageTextBounds = GetHeaderControlBounds(card, SMALL_BUTTON_WIDTH, PAGE_TEXT_WIDTH);          // 범위 글자
        m_previousButton.SetBounds(GetHeaderControlBounds(card, SMALL_BUTTON_WIDTH + PAGE_TEXT_WIDTH, SMALL_BUTTON_WIDTH));   // ◀
        m_previousButton.SetVisible(hasPages);                                                         // 보이기 · 숨기기
        m_nextButton.SetVisible(hasPages);                                                             // 보이기 · 숨기기
    }

    // 넓으면 (왼쪽 목록 | 오른쪽 추이 · 요약 · 통계), 좁으면 목록 아래에 (추이 · 요약 | 통계), 아주 좁으면(미니 모드) 모두 한 줄로
    void TrackerView::PlaceDetailCards(Core::RectF area)
    {
        const float width{ area.m_right - area.m_left };                                               // 본문 너비
        const float fullHeight{ std::numeric_limits<float>::max() };                                   // 읽기 표는 모든 행을 보임 (화면 스크롤로 내려감)
        const float rosterHeight{ PageLayout::FitTableCardHeight(m_shownRosterCount, fullHeight) };    // 목록 카드 높이
        const float statsHeight{ PageLayout::FitTableCardHeight(m_weekLabels.size(), fullHeight, Theme::GRID_ROW_HEIGHT_COMPACT, PageLayout::GRID_CARD_INSET) };   // 통계 카드 높이 (아래 줄 없음)
        const float summaryHeight{ PageLayout::GetKeyValueCardHeight(m_overview.m_rows.size()) };      // 요약 카드 높이
        const bool isWide{ width >= ROSTER_CARD_MIN_WIDTH + PageLayout::CARD_GAP + STATS_CARD_MIN_WIDTH };   // 목록 옆에 통계까지 들어가는지
        const bool isMedium{ width >= PageLayout::SIDE_COLUMN_MIN_WIDTH + PageLayout::CARD_GAP + STATS_CARD_MIN_WIDTH };   // 추이 옆에 통계가 들어가는지

        Core::RectF rosterCard{};                                                                      // 목록 카드
        Core::RectF chartColumn{ area };                                                               // 추이 · 요약을 쌓을 열
        Core::RectF statsColumn{ area };                                                               // 통계를 놓을 열
        if (isWide)   // 넓은 창: 왼쪽 목록 | 오른쪽 추이 · 통계
        {
            const float sideWidth{ std::max(STATS_CARD_MIN_WIDTH, (width - PageLayout::CARD_GAP) * SIDE_COLUMN_RATIO) };   // 오른쪽 열 너비
            chartColumn.m_left = area.m_right - sideWidth;                                             // 오른쪽 열 시작
            rosterCard = Core::RectF{ area.m_left, area.m_top, chartColumn.m_left - PageLayout::CARD_GAP, area.m_top + rosterHeight };   // 왼쪽 목록
        }
        else
        {
            rosterCard = PageLayout::TakeTop(area, rosterHeight);                                      // 전체 너비 목록
            chartColumn = area;                                                                        // 목록 아래부터
            statsColumn = area;                                                                        // 목록 아래부터
            if (isMedium)   // 추이 · 요약 | 통계
            {
                statsColumn.m_left = area.m_right - STATS_CARD_MIN_WIDTH;                              // 오른쪽 통계
                chartColumn.m_right = statsColumn.m_left - PageLayout::CARD_GAP;                       // 왼쪽 추이 · 요약
            }
        }
        m_growthBounds = PageLayout::TakeTop(chartColumn, PageLayout::CHART_CARD_MIN_HEIGHT);          // 추이
        m_summaryBounds = PageLayout::TakeTop(chartColumn, summaryHeight);                             // 시즌 요약
        if (isWide || !isMedium) statsColumn = chartColumn;                                            // 같은 열이면 요약 아래로
        const Core::RectF statsBounds{ PageLayout::TakeTop(statsColumn, statsHeight) };                // 통계 카드

        m_rosterCard = PageLayout::LayoutTableCard(rosterCard, m_shownRosterCount == 0);               // 목록 안쪽
        m_statsCard = PageLayout::LayoutTableCard(statsBounds, m_weekLabels.empty(), PageLayout::GRID_CARD_INSET);   // 통계 안쪽
        m_rosterGrid.SetBounds(m_rosterCard.m_gridBounds);                                             // 목록 표
        m_statsGrid.SetBounds(m_statsCard.m_gridBounds);                                               // 통계 표
        m_chart.SetBounds(PageLayout::GetChartBounds(m_growthBounds));                                 // 그래프

        m_clearButton.SetBounds(GetHeaderControlBounds(rosterCard, 0.0f, SMALL_BUTTON_WIDTH));         // ✕
        const float searchWidth{ std::min(SEARCH_BOX_WIDTH, std::max(0.0f, (rosterCard.m_right - rosterCard.m_left) * HALF)) };   // 미니 모드에서는 절반까지
        m_searchBox.SetBounds(GetHeaderControlBounds(rosterCard, SMALL_BUTTON_WIDTH + HEADER_CONTROL_GAP, searchWidth));   // 검색칸
        m_rangeBox.SetBounds(GetHeaderControlBounds(m_growthBounds, 0.0f, RANGE_BOX_WIDTH));           // 그래프 기간
    }

    // 왼쪽 캐릭터부터 이 너비에 들어가는 만큼씩 묶음 (열마다 글자가 잘리지 않는 너비 기준, 한 쪽에 적어도 한 명)
    void TrackerView::UpdateCharacterPages(float columnsWidth)
    {
        std::vector<CharacterPage> pages;                                                              // 나눈 결과
        CharacterPage page{};                                                                          // 채우는 중인 쪽
        float usedWidth{};                                                                             // 이 쪽에서 쓴 너비
        for (std::size_t index{}; index < m_characterCount; ++index)                                   // 캐릭터마다
        {
            const float columnWidth{ IsEditableCharacter(index) ? CHARACTER_COLUMN_WIDTH : PAST_COLUMN_WIDTH };   // 필요한 너비
            if (index > page.m_first && usedWidth + columnWidth > columnsWidth)                        // 더 안 들어감
            {
                pages.push_back(page);                                                                 // 여기까지 한 쪽
                page.m_first = index;                                                                  // 다음 쪽 시작
                usedWidth = 0.0f;                                                                      // 너비 다시 세기
            }
            page.m_last = index + 1;                                                                   // 이 캐릭터까지
            usedWidth += columnWidth;                                                                  // 쓴 너비
        }
        pages.push_back(page);                                                                         // 마지막 쪽 (캐릭터가 없으면 빈 쪽)
        m_characterPages = std::move(pages);                                                           // 기록

        const std::size_t pageIndex{ FindCharacterPage() };                                            // 보던 캐릭터가 있는 쪽
        if (m_characterPages[pageIndex] != m_shownPage)                                                // 보이는 범위가 달라짐 (창 크기 · 원정대가 바뀜)
        {
            m_grid.CommitEdit();                                                                       // 편집 중이던 값부터 반영
            ShowCharacterPage(m_characterPages[pageIndex]);                                            // 표 다시 만들기
        }
        m_previousButton.SetEnabled(pageIndex > 0);                                                    // 앞쪽이 있을 때만
        m_nextButton.SetEnabled(pageIndex + 1 < m_characterPages.size());                              // 뒤쪽이 있을 때만
    }
}
