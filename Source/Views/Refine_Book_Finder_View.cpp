module LostArkMultiTool.Views.RefineBookFinderView;

import std;
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Core.Input;
import LostArkMultiTool.Core.Platform;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Views.FinderFormat;          // 금액 · 변동률 글자 · 등락 색 (검색기 공용)
import LostArkMultiTool.Views.FinderTable;           // 가격 네 칸 · 정렬 (거래소 시세 표 공용)
import LostArkMultiTool.Views.MarketAlarmCard;       // 목표가 알림 카드
import LostArkMultiTool.Views.MarketFinderViewBase;  // 갱신 버튼 · 자동 갱신 체크 · 프레임 전달 공통 바탕
import LostArkMultiTool.Views.PageLayout;
import LostArkMultiTool.Views.Theme;
import LostArkMultiTool.Views.UI.Button;
import LostArkMultiTool.Views.UI.CheckBox;
import LostArkMultiTool.Views.UI.ComboBox;
import LostArkMultiTool.Views.UI.ControlHost;
import LostArkMultiTool.Views.UI.Grid;
import LostArkMultiTool.Views.UI.TextBox;
import LostArkMultiTool.Views.ViewCommon;   // 알림 제목 · 저장 오류 · 금액 글자 (탭 공용)

namespace LostArkMultiTool::Views
{
    namespace
    {
        using FinderFormat::FormatRate;         // "+3.2%"
        using FinderFormat::GetTrendColor;      // ▲ 빨강 / ▼ 파랑

        // ===== 시세 표 열 =====
        constexpr std::size_t COL_NAME{ 0 };
        constexpr std::size_t COL_KIND{ 1 };
        constexpr std::size_t COL_CURRENT{ 2 };
        constexpr std::size_t COLUMN_COUNT{ 6 };
        // 열마다 가장 긴 글자 + 칸 여백 20이 들어가는 너비 (DIP, 남는 너비는 이 비율로 나눔)
        constexpr float NAME_COLUMN_WIDTH{ 142.0f };      // "위대한 불씨 (귀속)" 118
        constexpr float KIND_COLUMN_WIDTH{ 110.0f };      // 칩 "위대한 불씨" 70 + 16
        constexpr float CURRENT_COLUMN_WIDTH{ 150.0f };   // "999,999 (▲99,999)" 126
        constexpr float PRICE_COLUMN_WIDTH{ 92.0f };      // 머리글 "전일 평균가" 70
        constexpr float CHANGE_COLUMN_WIDTH{ 78.0f };     // "+199.9%" 56
        constexpr std::array<std::wstring_view, COLUMN_COUNT> COLUMN_HEADERS{ L"강화책", L"분류", L"현재 최저가", L"전일 평균가", L"최근 거래가", L"변동" };
        // 열 너비 비율 (COLUMN_HEADERS 순서)
        constexpr std::array<float, COLUMN_COUNT> COLUMN_WEIGHTS{ NAME_COLUMN_WIDTH, KIND_COLUMN_WIDTH, CURRENT_COLUMN_WIDTH, PRICE_COLUMN_WIDTH, PRICE_COLUMN_WIDTH, CHANGE_COLUMN_WIDTH };

        // ===== 글자 =====
        constexpr std::wstring_view REFRESHING_TEXT{ L"조회 중..." };   // 조회하는 동안 [시세 갱신] 버튼 글자
        constexpr std::wstring_view SEARCH_PLACEHOLDER{ L"강화책 이름 검색" };
        constexpr std::wstring_view METALLURGY_KIND_TEXT{ L"위대한 불씨" };   // 무기 쪽 칸 (2부: 1부 야금술 대신 위대한 불씨)
        constexpr std::wstring_view TAILORING_KIND_TEXT{ L"위대한 바늘" };    // 방어구 쪽 칸 (2부: 1부 재봉술 대신 위대한 바늘)
        constexpr std::wstring_view MARKET_TITLE{ L"위대한 불씨 · 바늘 최저가" };   // 2부 선택 재료 (12/23 공지)
        constexpr std::wstring_view SEARCH_LABEL{ L"강화책 찾기" };   // 입력칸 이름
        constexpr std::wstring_view EMPTY_NO_MATCH_TITLE{ L"조건에 맞는 강화책이 없어요" };
        constexpr std::wstring_view EMPTY_NO_MATCH_HINT{ L"검색어를 줄이거나 ✕로 지우고, 분류를 \"전체 분류\"로 바꿔 보세요." };

        // 분류 목록 (번호 = 목록 순서)
        constexpr std::size_t KIND_ALL{ 0 };
        constexpr std::size_t KIND_METALLURGY{ 1 };
        constexpr std::size_t KIND_TAILORING{ 2 };

        // ===== 히어로 · KPI · 요약 =====
        constexpr std::wstring_view PRICE_LABEL_FORMAT{ L"{} 최저가" };         // "위대한 불씨 최저가"
        constexpr std::wstring_view KPI_AUTO_LABEL{ L"자동 갱신" };   // KPI 3칸 이름
        constexpr std::wstring_view AUTO_ON_TEXT{ L"켜짐" };   // 자동 갱신을 켰을 때 값
        constexpr std::wstring_view AUTO_OFF_TEXT{ L"꺼짐" };   // 자동 갱신을 껐을 때 값
        constexpr std::wstring_view AUTO_PERIOD_FORMAT{ L"{}분마다" };   // 자동 갱신 주기 설명
        constexpr std::wstring_view SUMMARY_COUNT_FORMAT{ L"{}종 (불씨 {} · 바늘 {})" };   // 종류별 수 (위대한 불씨 · 위대한 바늘)
        constexpr std::wstring_view SUMMARY_TOP_LABEL{ L"최고가 강화책" };   // 요약 3줄: 가장 비싼 강화책 이름
        constexpr std::wstring_view SUMMARY_TOP_PRICE_LABEL{ L"최고가" };   // 요약 4줄: 그 강화책 가격
        constexpr std::wstring_view SUMMARY_RISE_LABEL{ L"전일 대비 상승" };   // 요약 5줄: 오른 종류 수
        constexpr std::wstring_view SUMMARY_FALL_LABEL{ L"전일 대비 하락" };   // 요약 6줄: 내린 종류 수
        constexpr std::size_t SUMMARY_ROW_COUNT{ 6 };   // 요약 카드 줄 수

        // ===== 배치 (DIP) =====
        constexpr float TABLE_CARD_MIN_WIDTH{ NAME_COLUMN_WIDTH + KIND_COLUMN_WIDTH + CURRENT_COLUMN_WIDTH + PRICE_COLUMN_WIDTH + PRICE_COLUMN_WIDTH   // 표 열 너비 합 + 좌우 여백
            + CHANGE_COLUMN_WIDTH + PageLayout::GRID_CARD_INSET + PageLayout::GRID_CARD_INSET };   // 표 글자가 잘리지 않는 카드 너비 (680)

        [[nodiscard]] std::vector<UI::GridColumn> MakeColumns()
        {
            std::vector<UI::GridColumn> columns;
            columns.reserve(COLUMN_COUNT);
            for (std::size_t column{}; column < COLUMN_COUNT; ++column)
            {
                const bool isLeading{ column == COL_NAME || column == COL_KIND };   // 이름 · 분류는 왼쪽 정렬
                columns.push_back(UI::GridColumn{ std::wstring{ COLUMN_HEADERS[column] }, COLUMN_WEIGHTS[column],
                    isLeading ? Core::TextAlign::LEADING : Core::TextAlign::TRAILING });
            }
            return columns;
        }
    }

    RefineBookFinderView::RefineBookFinderView(Core::Platform& platform)
        : MarketFinderViewBase{ REFRESHING_TEXT }
        , m_searchBox{ m_host.Emplace<UI::TextBox>(platform, std::wstring{ SEARCH_PLACEHOLDER }) }
        , m_clearButton{ m_host.Emplace<UI::Button>(std::wstring{ FinderTexts::CLEAR_TEXT }, UI::ButtonStyle::BUTTON_SECONDARY, nullptr) }
        , m_kindBox{ m_host.Emplace<UI::ComboBox>() }
        , m_sortBox{ m_host.Emplace<UI::ComboBox>() }
        , m_autoRefreshBox{ EmplaceAutoRefreshBox(std::format(FinderTexts::AUTO_REFRESH_FORMAT, Core::APPConstants::AUTO_REFRESH_MINUTES)) }   // 바꾸면 매니저에 알림
        , m_refreshButton{ EmplaceRefreshButton() }                                                                              // 누르면 매니저에 알림
        , m_grid{ m_host.Emplace<UI::Grid>(platform, MakeColumns(), 0) }
        , m_alarmCard{ EmplaceAlarmCard(platform) }   // 목표가 알림 (표 다음 Tab 순서)
        , m_statusText{ ViewCommon::INITIAL_STATUS_TEXT }
    {
        // 검색어가 바뀔 때마다 표에 바로 반영
        m_searchBox.SetOnCard(false);   // 카드 밖 입력 줄 색
        m_searchBox.SetOnTextChanged([this] { ApplyFilter(); });
        m_clearButton.SetOnClick([this] { ClearSearch(); });

        // 분류 · 정렬 목록 (처음은 전체 분류 · 기본 순서)
        m_kindBox.SetOnCard(false);     // 카드 밖 입력 줄 색
        m_kindBox.SetItems({ std::wstring{ FinderTexts::ALL_KIND_TEXT }, std::wstring{ METALLURGY_KIND_TEXT }, std::wstring{ TAILORING_KIND_TEXT } });
        m_kindBox.SetSelectedIndex(KIND_ALL);
        m_kindBox.SetOnSelectionChanged([this] { ApplyFilter(); });
        m_sortBox.SetOnCard(false);     // 카드 밖 입력 줄 색
        m_sortBox.SetItems(ViewCommon::MakeItems(FinderTable::SORT_ITEMS));   // 정렬 기준
        m_sortBox.SetSelectedIndex(FinderTable::SORT_DEFAULT);
        m_sortBox.SetOnSelectionChanged([this] { ApplyFilter(); });

        // 시세 표: 읽기 전용, 행 단위 선택 (고르면 알림 입력칸에 그 책)
        m_grid.SetSelectionMode(UI::GridSelectionMode::SELECT_ROW);
        m_grid.SetRowHeight(PageLayout::GRID_ROW_HEIGHT);
        m_grid.SetSelectionAlwaysVisible(true);   // 알림 입력칸이 가리키는 행을 계속 표시
        m_grid.SetOnSelectionChanged([this] { HandleRowSelected(); });   // 마우스 · 키보드 선택 모두
    }

    RefineBookFinderView::~RefineBookFinderView() = default;

    void RefineBookFinderView::SetOnRowSelected(std::function<void(const std::string& name, const std::string& gradeName)> onRowSelected)   // 표 선택 알림 연결
    {
        m_onRowSelected = std::move(onRowSelected);   // 받을 곳
    }

    void RefineBookFinderView::SelectBook(std::string name, std::string gradeName)   // 코드에서 책 고르기
    {
        m_selectedBook = std::pair{ std::move(name), std::move(gradeName) };   // 이름 · 등급을 함께 기억
        ReselectRow();   // 표에 보이면 바로 선택
    }

    // 표에서 고른 책을 기억하고 매니저에 알림
    void RefineBookFinderView::HandleRowSelected()
    {
        const std::optional<std::size_t> row{ m_grid.GetSelectedRow() };   // 고른 행
        if (!row.has_value() || *row >= m_shownEntries.size()) return;     // 선택이 풀린 경우는 알리지 않음 (경계 검사)

        m_selectedBook = std::pair{ m_shownEntries[*row]->m_row.m_key, m_shownEntries[*row]->m_row.m_gradeName };   // 정렬이 바뀌어도 따라가게 기억
        if (const auto onRowSelected{ m_onRowSelected }) onRowSelected(m_selectedBook->first, m_selectedBook->second);   // 알림 입력칸에 반영
    }

    // 기억해 둔 책이 지금 표에 보이면 그 행을 선택 (걸러 내서 안 보이면 선택 없음, 기억은 유지)
    void RefineBookFinderView::ReselectRow()
    {
        std::optional<std::size_t> visibleRow;   // 선택할 행
        for (std::size_t row{}; m_selectedBook.has_value() && row < m_shownEntries.size(); ++row)   // 보이는 책마다
        {
            const RefineBookRow& book{ m_shownEntries[row]->m_row };   // 그 행의 책
            if (book.m_key == m_selectedBook->first && book.m_gradeName == m_selectedBook->second) visibleRow = row;   // 이름 · 등급이 모두 같음
        }
        m_grid.SelectRow(visibleRow);   // 알림 없이 바꿈
    }

    void RefineBookFinderView::SetStatusText(std::wstring text)
    {
        m_statusText = std::move(text);
    }

    void RefineBookFinderView::SetUpdatedText(std::wstring text)   // 마지막 갱신 시각을 KPI에 반영
    {
        m_updatedText = std::move(text);   // KPI "마지막 갱신"
    }

    void RefineBookFinderView::ShowMetallurgy(const std::vector<RefineBookRow>& rows)
    {
        m_metallurgyEntries.clear();
        for (const RefineBookRow& row : rows) m_metallurgyEntries.push_back(Entry{ true, row });
        RefreshStats();   // 불씨 시세가 바뀌었으니 요약 값 다시 계산
        ApplyFilter();
    }

    void RefineBookFinderView::ShowTailoring(const std::vector<RefineBookRow>& rows)
    {
        m_tailoringEntries.clear();
        for (const RefineBookRow& row : rows) m_tailoringEntries.push_back(Entry{ false, row });
        RefreshStats();   // 바늘 시세가 바뀌었으니 요약 값 다시 계산
        ApplyFilter();
    }

    // 검색어 · 분류에 맞는 책만 모아 정렬 → 표 채우기 (정렬을 고르지 않으면 서비스가 정한 순서 그대로)
    void RefineBookFinderView::ApplyFilter()
    {
        const std::wstring& keyword{ m_searchBox.GetText() };
        const std::size_t kind{ m_kindBox.GetSelectedIndex().value_or(KIND_ALL) };
        const std::size_t sort{ m_sortBox.GetSelectedIndex().value_or(FinderTable::SORT_DEFAULT) };

        std::vector<const Entry*> shown;
        for (const std::vector<Entry>* group : { &m_metallurgyEntries, &m_tailoringEntries })
        {
            for (const Entry& entry : *group)
            {
                if (kind == KIND_METALLURGY && !entry.m_isMetallurgy) continue;   // 야금술만
                if (kind == KIND_TAILORING && entry.m_isMetallurgy) continue;     // 재봉술만
                if (!keyword.empty() && entry.m_row.m_name.find(keyword) == std::wstring::npos) continue;   // 검색어 포함
                shown.push_back(&entry);
            }
        }

        FinderTable::SortEntries(shown, sort);   // 가격 · 변동률이 없는 책은 항상 맨 아래
        m_shownEntries = std::move(shown);       // 표 행 → 책
        FillGrid(m_shownEntries);
        ReselectRow();                           // 고른 책이 아직 보이면 그 행 선택 유지
        InvalidateLayout();    // 행 수가 바뀌면 표 높이 · 안내 자리를 다시 계산
    }

    // 표 다시 채우기 (이름 = 등급색, 분류 = 칩, 현재 최저가 = 등락색 + ▲▼, 변동 = 전일 평균가 대비 변동률)
    void RefineBookFinderView::FillGrid(const std::vector<const Entry*>& entries)
    {
        m_grid.SetRowCount(entries.size());
        for (std::size_t row{}; row < entries.size(); ++row)
        {
            const Entry& entry{ *entries[row] };
            const RefineBookRow& book{ entry.m_row };

            m_grid.SetCellText(row, COL_NAME, book.m_name);
            m_grid.SetCellStyle(row, COL_NAME, UI::GridCellStyle{ Theme::CELL_BACK_COLOR, Theme::GetGradeColor(book.m_gradeName), Core::FontWeight::BOLD });

            // 분류 칩
            m_grid.SetCellText(row, COL_KIND, std::wstring{ entry.m_isMetallurgy ? METALLURGY_KIND_TEXT : TAILORING_KIND_TEXT });
            m_grid.SetCellStyle(row, COL_KIND, UI::GridCellStyle{ Theme::CELL_BACK_COLOR, Theme::MUTED_TEXT_COLOR, Core::FontWeight::NORMAL,
                UI::GridDecoration::DECORATION_CHIP, std::wstring{}, Theme::ACCENT_COLOR });

            // 현재 최저가(▲▼) · 전일 평균가 · 최근 거래가 · 변동률
            FinderTable::FillPriceCells(m_grid, row, COL_CURRENT, FinderTable::PriceCells{ book.m_currentMinPrice, book.m_diff,
                book.m_yesterdayAvgPrice, book.m_recentPrice, book.m_dayChangeRate });
        }
    }

    // 검색어를 한 번에 지우고 입력칸으로 포커스
    void RefineBookFinderView::ClearSearch()
    {
        m_searchBox.SetText(std::wstring{});
        ApplyFilter();
        m_host.SetFocus(&m_searchBox);
    }

    // 요약 카드 값 (전체 시세 기준, 검색 · 분류와 상관없음)
    void RefineBookFinderView::RefreshStats()
    {
        m_riseCount = 0;          // 오른 종류
        m_fallCount = 0;          // 내린 종류
        m_averageRate.reset();    // 변동률 평균
        m_topName.clear();        // 최고가 책 이름
        m_topGradeName.clear();   // 최고가 책 등급
        m_topPrice = 0.0;         // 최고가

        double rateSum{};          // 변동률 합
        std::size_t rateCount{};   // 변동률이 있는 종류 수
        for (const std::vector<Entry>* group : { &m_metallurgyEntries, &m_tailoringEntries })
        {
            for (const Entry& entry : *group)
            {
                const RefineBookRow& book{ entry.m_row };
                if (book.m_dayChangeRate.has_value())   // 전일 평균가와 비교할 수 있는 책만
                {
                    rateSum += *book.m_dayChangeRate;   // 평균을 내려고 변동률을 더함
                    ++rateCount;
                    if (*book.m_dayChangeRate > 0.0) ++m_riseCount;   // 어제보다 오름
                    else if (*book.m_dayChangeRate < 0.0) ++m_fallCount;   // 어제보다 내림
                }
                if (book.m_currentMinPrice > m_topPrice)   // 매물이 있는 책 중 가장 비싼 책
                {
                    m_topPrice = book.m_currentMinPrice;   // 지금까지 가장 비싼 가격
                    m_topName = book.m_name;   // 그 책 이름
                    m_topGradeName = book.m_gradeName;   // 그 책 등급 (글자색용)
                }
            }
        }
        if (rateCount > 0) m_averageRate = rateSum / static_cast<double>(rateCount);   // 변동률이 하나도 없으면 평균도 없음 ("-" 표시)
    }

    void RefineBookFinderView::Render(Core::Renderer& renderer, const Core::RectF& contentArea)
    {
        LayoutPage(contentArea);   // 크기 · 행 수가 바뀌었으면 다시 배치

        // 입력칸 이름 · 히어로 띠
        PageLayout::DrawFieldLabel(renderer, m_searchLabelBounds, SEARCH_LABEL);
        PageLayout::DrawFieldLabel(renderer, m_kindLabelBounds, FinderTexts::KIND_LABEL);   // 분류 목록 상자 위 이름
        PageLayout::DrawFieldLabel(renderer, m_sortLabelBounds, FinderTexts::SORT_LABEL);   // 정렬 목록 상자 위 이름
        PageLayout::DrawHeroBand(renderer, m_heroBounds, BuildHero(), BuildKpis());   // 위대한 불씨 최저가 + 보조 숫자 3칸

        // 시세 표 카드 (결과가 없으면 표 머리글 아래에 해결 방법 안내)
        PageLayout::DrawCard(renderer, m_tableCard.m_bounds);
        static_cast<void>(PageLayout::DrawCardTitle(renderer, m_tableCard.m_bounds, MARKET_TITLE, m_statusText));   // 카드 제목 + 오른쪽 상태 글자 (마지막 갱신 · 조회 중)
        if (m_shownEntries.empty())
        {
            const bool hasAnyBook{ !m_metallurgyEntries.empty() || !m_tailoringEntries.empty() };
            PageLayout::DrawEmptyState(renderer, m_tableCard.m_emptyBounds, hasAnyBook ? EMPTY_NO_MATCH_TITLE : FinderTexts::EMPTY_NO_DATA_TITLE,   // 시세가 있는데 걸러져서 없는 경우와 아직 시세가 없는 경우를 구분
                hasAnyBook ? EMPTY_NO_MATCH_HINT : FinderTexts::EMPTY_NO_DATA_HINT);
        }
        PageLayout::DrawTableFooter(renderer, m_tableCard.m_footerBounds, std::format(FinderTexts::FOOTER_COUNT_FORMAT, m_shownEntries.size()), FinderTexts::MARKET_FOOTER_TEXT);   // 검색 결과 수 + 비교 기준 안내

        m_alarmCard.Render(renderer);   // 목표가 알림 카드 바탕 · 안내

        // 요약 카드
        PageLayout::DrawCard(renderer, m_summaryBounds);
        PageLayout::DrawKeyValueRows(renderer, PageLayout::DrawCardTitle(renderer, m_summaryBounds, FinderTexts::SUMMARY_TITLE), BuildSummary());   // 요약 제목 + 이름 · 값 줄

        m_host.Render(renderer);       // 부품 (펼친 목록이 맨 위)
        RenderScrollThumb(renderer);   // 내용이 창보다 길 때만
    }

    // 히어로: 위대한 불씨 최저가 + 전일 평균가 대비 (서비스가 이름이 똑같은 매물을 맨 앞에 둠)
    PageLayout::HeroCard RefineBookFinderView::BuildHero() const
    {
        std::wstring label{ std::format(PRICE_LABEL_FORMAT, METALLURGY_KIND_TEXT) };   // "위대한 불씨 최저가"
        if (m_metallurgyEntries.empty())   // 조회 전이면 다음에 할 일, 조회했는데 없으면 매물 없음
        {
            const bool hasUpdated{ !m_updatedText.empty() };   // 한 번이라도 조회했는지
            return PageLayout::HeroCard{ std::move(label), std::wstring{ hasUpdated ? FinderTexts::NO_LISTING_TEXT : ViewCommon::HERO_EMPTY_VALUE },   // 매물 없음 또는 아직 조회 전
                std::wstring{ hasUpdated ? FinderTexts::NO_DAY_RATE_TEXT : FinderTexts::NOT_QUERIED_HINT }, Theme::MUTED_TEXT_COLOR };   // 설명 + 흐린 글자색
        }
        const RefineBookRow& book{ m_metallurgyEntries.front().m_row };   // 위대한 불씨
        const bool hasPrice{ book.m_currentMinPrice > 0.0 };              // 매물이 있는지
        return PageLayout::HeroCard{ std::move(label), hasPrice ? ViewCommon::FormatGold(book.m_currentMinPrice) : std::wstring{ FinderTexts::NO_LISTING_TEXT },   // 최저가 (팔고 있는 게 없으면 매물 없음)
            book.m_dayChangeRate.has_value() ? std::format(FinderTexts::DAY_RATE_FORMAT, FormatRate(*book.m_dayChangeRate)) : std::wstring{ FinderTexts::NO_DAY_RATE_TEXT },   // 전일 평균가 대비 변동률 (없으면 안내)
            hasPrice ? Theme::HIGHLIGHT_TEXT_COLOR : Theme::MUTED_TEXT_COLOR };   // 값이 있을 때만 골드색
    }

    // KPI 3칸: 위대한 바늘 최저가 · 마지막 갱신 · 자동 갱신
    std::vector<PageLayout::KpiItem> RefineBookFinderView::BuildKpis() const
    {
        const std::wstring emptyText{ FinderTexts::EMPTY_TEXT };   // 값 없음
        PageLayout::KpiItem needle{ std::format(PRICE_LABEL_FORMAT, TAILORING_KIND_TEXT), emptyText, std::wstring{} };   // 위대한 바늘
        if (!m_tailoringEntries.empty())   // 조회한 바늘 시세가 있으면 "-" 대신 실제 값
        {
            const RefineBookRow& book{ m_tailoringEntries.front().m_row };   // 이름이 똑같은 매물이 맨 앞
            needle.m_value = book.m_currentMinPrice > 0.0 ? ViewCommon::FormatGold(book.m_currentMinPrice) : std::wstring{ FinderTexts::NO_LISTING_TEXT };   // 최저가 (팔고 있는 게 없으면 매물 없음)
            if (book.m_dayChangeRate.has_value()) needle.m_sub = std::format(FinderTexts::DAY_RATE_FORMAT, FormatRate(*book.m_dayChangeRate));   // 아래에 전일 평균가 대비 변동률
        }

        std::vector<PageLayout::KpiItem> items;   // 결과
        items.push_back(std::move(needle));   // 1칸: 위대한 바늘 최저가
        items.push_back(PageLayout::KpiItem{ std::wstring{ FinderTexts::KPI_TIME_LABEL }, m_updatedText.empty() ? emptyText : m_updatedText, std::wstring{} });   // 2칸: 마지막으로 조회한 시각
        items.push_back(PageLayout::KpiItem{ std::wstring{ KPI_AUTO_LABEL }, std::wstring{ m_autoRefreshBox.IsChecked() ? AUTO_ON_TEXT : AUTO_OFF_TEXT },   // 3칸: 자동 갱신 켜짐 · 꺼짐
            std::format(AUTO_PERIOD_FORMAT, Core::APPConstants::AUTO_REFRESH_MINUTES) });   // 아래에 갱신 주기
        return items;
    }

    // 요약 카드 (SUMMARY_ROW_COUNT줄): 조회 종류 · 평균 등락 · 최고가 강화책 · 최고가 · 상승 · 하락
    std::vector<PageLayout::KeyValueRow> RefineBookFinderView::BuildSummary() const
    {
        const std::wstring emptyText{ FinderTexts::EMPTY_TEXT };                                        // 값 없음
        const std::size_t metallurgyCount{ m_metallurgyEntries.size() };                   // 불씨 종류 수
        const std::size_t tailoringCount{ m_tailoringEntries.size() };                     // 바늘 종류 수
        const bool hasRates{ m_averageRate.has_value() };                                  // 변동률을 계산할 수 있었는지
        const bool hasTop{ !m_topName.empty() };                                           // 매물이 있는 책이 있는지
        return std::vector<PageLayout::KeyValueRow>{   // 요약 카드에 그릴 줄
            { std::wstring{ FinderTexts::SUMMARY_COUNT_LABEL }, std::format(SUMMARY_COUNT_FORMAT, metallurgyCount + tailoringCount, metallurgyCount, tailoringCount) },   // 조회한 종류 수 (불씨 · 바늘 따로)
            { std::wstring{ FinderTexts::SUMMARY_AVERAGE_LABEL }, hasRates ? FormatRate(*m_averageRate) : emptyText, hasRates ? GetTrendColor(*m_averageRate) : Theme::TEXT_COLOR },   // 변동률 평균 (오르면 상승색 · 내리면 하락색)
            { std::wstring{ SUMMARY_TOP_LABEL }, hasTop ? m_topName : emptyText, hasTop ? Theme::GetGradeColor(m_topGradeName) : Theme::TEXT_COLOR },   // 가장 비싼 강화책 이름 (등급색)
            { std::wstring{ SUMMARY_TOP_PRICE_LABEL }, hasTop ? ViewCommon::FormatGold(m_topPrice) : emptyText },   // 그 강화책 가격
            { std::wstring{ SUMMARY_RISE_LABEL }, hasRates ? std::format(FinderTexts::COUNT_FORMAT, m_riseCount) : emptyText },   // 어제보다 오른 종류 수
            { std::wstring{ SUMMARY_FALL_LABEL }, hasRates ? std::format(FinderTexts::COUNT_FORMAT, m_fallCount) : emptyText } };   // 어제보다 내린 종류 수
    }

    // 위에서부터: 입력 줄 → 히어로 띠 → (왼쪽 시세 표 | 오른쪽 목표가 알림 · 요약), 좁으면 표 아래에 [알림 | 요약]
    float RefineBookFinderView::PlacePage(Core::RectF area, float viewHeight)
    {
        const float viewBottom{ area.m_top + viewHeight };   // 스크롤하지 않았을 때 화면 아래
        PlaceFields(area);                                   // 입력 줄
        m_heroBounds = PageLayout::TakeTop(area, PageLayout::HERO_BAND_HEIGHT);   // 히어로 띠

        const PageLayout::BodyColumns body{ PageLayout::SplitBody(area) };                                      // 두 단으로 나눈 자리
        const bool isSplit{ PageLayout::CanSplitBody(area, TABLE_CARD_MIN_WIDTH) && body.m_side.GetWidth() >= MarketAlarmCard::MIN_WIDTH };   // 나란히 놓아도 양쪽 글자가 다 들어가는지
        const float tableHeight{ PageLayout::FitTableCardHeight(m_shownEntries.size(), viewBottom - area.m_top) };       // 행 수에 맞춘 표 카드 높이
        const float alarmHeight{ m_alarmCard.GetHeight() };                                                     // 알림 수에 맞춘 카드 높이
        const float summaryHeight{ PageLayout::GetKeyValueCardHeight(SUMMARY_ROW_COUNT) };                      // 요약 카드 높이 (줄 수에 맞춤)
        Core::RectF mainArea{ isSplit ? body.m_main : area };                                                   // 표가 들어갈 열
        m_tableCard = PageLayout::LayoutTableCard(PageLayout::TakeTop(mainArea, tableHeight), m_shownEntries.empty());   // 시세 표 카드 (행이 없으면 안내 자리)
        if (isSplit)   // 오른쪽 열: 알림 → 요약
        {
            Core::RectF side{ body.m_side };                                    // 위에서부터 떼어 쓸 오른쪽 열
            m_alarmCard.Place(PageLayout::TakeTop(side, alarmHeight));          // 위 = 목표가 알림
            m_summaryBounds = PageLayout::TakeTop(side, summaryHeight);         // 아래 = 요약
        }
        else           // 표 아래: 알림 | 요약
        {
            const auto [alarmBounds, summaryBounds]{ PlaceCardPair(mainArea, alarmHeight, summaryHeight) };   // 반쪽이 모자라면 세로로
            m_alarmCard.Place(alarmBounds);       // 왼쪽 = 목표가 알림
            m_summaryBounds = summaryBounds;      // 오른쪽 = 요약
        }

        m_grid.SetBounds(m_tableCard.m_gridBounds);   // 시세 표를 카드 안에 맞춤
        return std::max({ m_tableCard.m_bounds.m_bottom, m_alarmCard.GetBounds().m_bottom, m_summaryBounds.m_bottom });   // 마지막 카드 아래
    }

    // 입력 줄: [강화책 찾기][✕] [분류] [정렬] [5분마다 자동 갱신] [시세 갱신]
    void RefineBookFinderView::PlaceFields(Core::RectF& area)
    {
        const FilterRowLabels labels{ PlaceFilterRow(area, FilterRowControls{ m_searchBox, m_clearButton, m_kindBox, m_sortBox, m_autoRefreshBox, m_refreshButton }) };   // 부품 놓기 (젬 · 강화책 공통)
        m_searchLabelBounds = labels.m_searchBounds;   // 이름 자리
        m_kindLabelBounds = labels.m_kindBounds;       // 분류 이름 자리
        m_sortLabelBounds = labels.m_sortBounds;       // 정렬 이름 자리
    }
}
