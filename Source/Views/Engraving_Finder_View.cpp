module LostArkMultiTool.Views.EngravingFinderView;

import std;
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Core.Input;
import LostArkMultiTool.Core.Platform;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Views.FinderFormat;          // 금액 · 변동률 글자 · 등락 색 (검색기 공용)
import LostArkMultiTool.Views.MarketFinderViewBase;  // 갱신 버튼 · 자동 갱신 체크 · 프레임 전달 공통 바탕
import LostArkMultiTool.Views.PageLayout;
import LostArkMultiTool.Views.Theme;
import LostArkMultiTool.Views.UI.Button;
import LostArkMultiTool.Views.UI.CheckBox;
import LostArkMultiTool.Views.UI.ComboBox;
import LostArkMultiTool.Views.UI.ControlHost;
import LostArkMultiTool.Views.UI.Grid;
import LostArkMultiTool.Views.UI.LineChart;
import LostArkMultiTool.Views.UI.TextBox;

namespace LostArkMultiTool::Views
{
    namespace
    {
        using FinderFormat::FormatAmount;        // 골드 금액 "12,345"
        using FinderFormat::FormatDiffSuffix;    // 직전 갱신 대비 " (▲123)"
        using FinderFormat::FormatPrice;         // 0 이하는 "-"
        using FinderFormat::FormatRate;          // "+3.2%"
        using FinderFormat::GetStatTrendColor;   // 보조 숫자 아래 설명의 등락 색
        using FinderFormat::GetTrendColor;       // ▲ 빨강 / ▼ 파랑

        // ===== 시세 표 열 =====
        constexpr std::size_t COL_NAME{ 0 };
        constexpr std::size_t COL_CURRENT{ 1 };
        constexpr std::size_t COL_YESTERDAY{ 2 };
        constexpr std::size_t COL_RECENT{ 3 };
        constexpr std::size_t COL_CHANGE{ 4 };
        constexpr std::size_t COL_TREND{ 5 };
        constexpr std::size_t COLUMN_COUNT{ 6 };
        // 열마다 가장 긴 글자 + 칸 여백 20이 들어가는 너비 (DIP, 남는 너비는 이 비율로 나눔)
        constexpr float NAME_COLUMN_WIDTH{ 216.0f };      // 배지 34 + "★ 최대 마나 증가 각인서" 160
        constexpr float CURRENT_COLUMN_WIDTH{ 150.0f };   // "999,999 (▲99,999)" 126
        constexpr float PRICE_COLUMN_WIDTH{ 92.0f };      // 머리글 "전일 평균가" 70
        constexpr float CHANGE_COLUMN_WIDTH{ 78.0f };     // "+199.9%" 56
        constexpr float TREND_COLUMN_WIDTH{ 84.0f };      // 추이 선 64

        constexpr std::size_t SEARCH_MAX_LENGTH{ 20 };
        constexpr std::size_t BADGE_LETTER_LENGTH{ 1 };   // 이름 앞 배지에 넣는 글자 수 (첫 글자)

        // ===== 글자 =====
        constexpr std::wstring_view REFRESHING_TEXT{ L"조회 중…" };   // 조회하는 동안 버튼 글자
        constexpr std::wstring_view AUTO_REFRESH_FORMAT{ L"{}분마다 자동 갱신" };
        constexpr std::wstring_view SEARCH_PLACEHOLDER{ L"각인서 이름 검색" };
        constexpr std::wstring_view CLEAR_TEXT{ L"✕" };
        constexpr std::wstring_view INITIAL_STATUS_TEXT{ L"아직 조회하지 않았어요." };
        constexpr std::wstring_view SEARCH_LABEL{ L"각인서 찾기" };     // 입력칸 이름
        constexpr std::wstring_view SORT_LABEL{ L"정렬" };   // 정렬 목록 상자 이름
        constexpr std::wstring_view TABLE_TITLE{ L"유물 각인서 최저가" };
        constexpr std::wstring_view CHART_PANEL_TITLE{ L"시세 기록 (일별 최저가)" };   // 그래프 카드 제목 (보여 줄 기록이 없을 때)
        constexpr std::wstring_view FOOTER_LEFT_FORMAT{ L"총 {}개의 검색 결과" };
        constexpr std::wstring_view FOOTER_RIGHT_TEXT{ L"최저가 등락은 직전 갱신 대비 · 변동률은 전일 평균가 대비" };   // 표 아래 줄 오른쪽: ▲▼ · 변동률의 비교 기준
        constexpr std::wstring_view EMPTY_SEARCH_TITLE{ L"조건에 맞는 각인서가 없어요" };
        constexpr std::wstring_view EMPTY_SEARCH_HINT{ L"검색어를 줄이거나 ✕ 버튼으로 지운 뒤 다시 찾아 보세요." };
        constexpr std::wstring_view EMPTY_DATA_TITLE{ L"아직 불러온 시세가 없어요" };
        constexpr std::wstring_view EMPTY_DATA_HINT{ L"[시세 갱신]을 누르면 거래소 시세를 불러와요." };
        constexpr std::wstring_view EMPTY_TEXT{ L"-" };
        constexpr std::wstring_view CHART_VALUE_SUFFIX{ L" 골드" };   // 말풍선 값 뒤 단위
        constexpr std::wstring_view FAVORITE_ADD_TEXT{ L"☆ 즐겨찾기" };      // 고른 각인서가 즐겨찾기가 아닐 때 버튼 글자
        constexpr std::wstring_view FAVORITE_REMOVE_TEXT{ L"★ 해제" };       // 고른 각인서가 즐겨찾기일 때 버튼 글자
        constexpr std::wstring_view FAVORITE_ONLY_TEXT{ L"즐겨찾기만" };     // 즐겨찾기만 보기 체크 상자
        constexpr std::wstring_view FAVORITE_NAME_PREFIX{ L"★ " };          // 즐겨찾기 각인서 이름 앞 표시

        // ===== 히어로 · KPI · 요약 =====
        constexpr std::wstring_view PRICE_FORMAT{ L"{} G" };                       // 히어로 금액
        constexpr std::wstring_view HERO_EMPTY_LABEL{ L"유물 각인서" };             // 아직 시세가 없을 때 이름
        constexpr std::wstring_view HERO_EMPTY_VALUE{ L"아직 조회 전" };   // 한 번도 조회하지 않았을 때 히어로 값
        constexpr std::wstring_view HERO_EMPTY_SUB{ L"[시세 갱신]을 누르면 채워져요" };   // 조회 전 히어로 설명: 다음에 할 일
        constexpr std::wstring_view HERO_NO_LISTING{ L"매물 없음" };                // 고른 각인서에 매물이 없음
        constexpr std::wstring_view HERO_TOP_FORMAT{ L"가장 비싼 각인서 · {}" };     // 표에서 고르지 않았을 때
        constexpr std::wstring_view HERO_RATE_FORMAT{ L"전일 평균가 대비 {}" };      // "+3.2%"
        constexpr std::wstring_view HERO_NO_RATE{ L"전일 평균가 정보가 없어요" };   // 변동률을 계산할 수 없을 때 설명
        constexpr std::wstring_view KPI_FALL_LABEL{ L"내린 각인서" };   // KPI 1칸: 어제보다 내린 종류 수
        constexpr std::wstring_view KPI_RISE_LABEL{ L"가장 많이 오름" };   // KPI 2칸: 상승률이 가장 큰 각인서
        constexpr std::wstring_view KPI_RISE_NONE{ L"오른 각인서가 없어요" };   // 오른 각인서가 하나도 없을 때 설명
        constexpr std::wstring_view BOOK_NAME_PREFIX{ L"유물 " };      // 각인서 이름 앞말 (이 탭은 모두 유물이라 좁은 칸에서는 뺌)
        constexpr std::wstring_view BOOK_NAME_SUFFIX{ L" 각인서" };    // 각인서 이름 뒷말

        // "유물 여신의 가호 각인서" → "여신의 가호" (좁은 창의 보조 숫자 칸에서 이름이 잘리지 않게)
        [[nodiscard]] std::wstring ToShortBookName(std::wstring_view name)
        {
            if (name.starts_with(BOOK_NAME_PREFIX)) name.remove_prefix(BOOK_NAME_PREFIX.size());   // 앞말 빼기
            if (name.ends_with(BOOK_NAME_SUFFIX)) name.remove_suffix(BOOK_NAME_SUFFIX.size());     // 뒷말 빼기
            return std::wstring{ name };   // 앞말 · 뒷말을 뺀 이름
        }
        constexpr std::wstring_view KPI_RATE_LABEL{ L"평균 등락" };   // KPI 3칸: 변동률 평균
        constexpr std::wstring_view KPI_RATE_SUB{ L"전일 평균가 대비" };   // 평균 등락의 비교 기준
        constexpr std::wstring_view KPI_TIME_LABEL{ L"마지막 갱신" };   // KPI 4칸 이름
        constexpr std::wstring_view COUNT_FORMAT{ L"{}종" };   // 종류 수 형식
        constexpr std::wstring_view TOTAL_COUNT_FORMAT{ L"전체 {}종" };   // 내린 종류 수 아래 전체 종류 수
        constexpr std::wstring_view AUTO_OFF_TEXT{ L"자동 갱신 꺼짐" };
        constexpr std::wstring_view SUMMARY_TITLE{ L"요약" };   // 요약 카드 제목
        constexpr std::wstring_view SUMMARY_COUNT_LABEL{ L"조회한 각인서" };   // 요약 1줄 이름
        constexpr std::wstring_view SUMMARY_LISTED_LABEL{ L"매물 있는 각인서" };   // 요약 2줄: 지금 살 수 있는 종류 수
        constexpr std::wstring_view SUMMARY_TOP_LABEL{ L"최고가 각인서" };   // 요약 3줄: 가장 비싼 각인서 이름
        constexpr std::wstring_view SUMMARY_TOP_PRICE_LABEL{ L"최고가" };   // 요약 4줄: 그 각인서 가격
        constexpr std::size_t SUMMARY_ROW_COUNT{ 4 };   // 요약 카드 줄 수

        constexpr std::array<std::wstring_view, COLUMN_COUNT> COLUMN_HEADERS{ L"각인서", L"현재 최저가", L"전일 평균가", L"최근 거래가", L"변동", L"추이" };
        // 열 너비 비율 (COLUMN_HEADERS 순서)
        constexpr std::array<float, COLUMN_COUNT> COLUMN_WEIGHTS{ NAME_COLUMN_WIDTH, CURRENT_COLUMN_WIDTH, PRICE_COLUMN_WIDTH, PRICE_COLUMN_WIDTH, CHANGE_COLUMN_WIDTH, TREND_COLUMN_WIDTH };

        // 정렬 콤보 상자 항목 (EngravingSortOrder 순서와 같음)
        constexpr std::size_t SORT_OPTION_COUNT{ 5 };
        constexpr std::array<std::wstring_view, SORT_OPTION_COUNT> SORT_ITEMS{ L"가격 높은 순", L"가격 낮은 순", L"상승률 높은 순", L"하락률 높은 순", L"이름 순" };
        constexpr std::size_t DEFAULT_SORT_INDEX{ static_cast<std::size_t>(EngravingSortOrder::SORT_PRICE_DESC) };

        // ===== 배치 (DIP) =====
        constexpr float CLEAR_BUTTON_WIDTH{ 38.0f };       // ✕ 버튼 (검색칸 오른쪽에 붙임)
        constexpr float CLEAR_BUTTON_GAP{ 6.0f };          // 검색칸 · ✕ 사이
        constexpr float TABLE_CARD_MIN_WIDTH{ NAME_COLUMN_WIDTH + CURRENT_COLUMN_WIDTH + PRICE_COLUMN_WIDTH + PRICE_COLUMN_WIDTH + CHANGE_COLUMN_WIDTH   // 표 열 너비 합 + 좌우 여백
            + TREND_COLUMN_WIDTH + PageLayout::GRID_CARD_INSET + PageLayout::GRID_CARD_INSET };   // 표 글자가 잘리지 않는 카드 너비 (728)
        constexpr std::size_t STACKED_COLUMN_COUNT{ 2 };                                      // 좁을 때 표 아래 카드 수 (그래프 · 요약)
        constexpr std::array<float, STACKED_COLUMN_COUNT> STACKED_WEIGHTS{ 1.7f, 1.0f };      // 그래프 : 요약 너비 비율

        // 입력 줄 칸 (순서 = FieldIndex): 최소 너비 · 남는 너비를 나눠 가질 비율
        enum FieldIndex : std::size_t { FIELD_SEARCH, FIELD_SORT, FIELD_FAVORITE, FIELD_FAVORITE_ONLY, FIELD_AUTO_REFRESH, FIELD_REFRESH, FIELD_COUNT };
        constexpr std::array<PageLayout::FieldSize, FIELD_COUNT> FIELDS{ {   // 칸마다 { 최소 너비, 남는 너비 비율 }
            { 184.0f, 2.0f },   // 검색칸 140 (안내 글자 108 + 여백 24) + 6 + ✕ 38
            { 150.0f, 1.0f },   // 정렬 ("하락률 높은 순" 94 + 여백 · 화살표 52)
            { 104.0f, 0.0f },   // [☆ 즐겨찾기]
            { 100.0f, 0.0f },   // 즐겨찾기만
            { 146.0f, 0.0f },   // 5분마다 자동 갱신
            { 104.0f, 0.0f }    // [시세 갱신]
        } };   // 최소 합 848 (간격 5개 포함) → 본문 너비 884에서도 한 줄

        // 등락이 0으로 반올림되면 표시하지 않음 (부동소수 오차로 "▲0"이 뜨지 않게)
        [[nodiscard]] std::int64_t RoundDiff(const std::optional<double>& diff) noexcept
        {
            return diff.has_value() ? std::llround(*diff) : 0;
        }

        [[nodiscard]] std::vector<UI::GridColumn> MakeColumns()
        {
            std::vector<UI::GridColumn> columns;
            columns.reserve(COLUMN_COUNT);
            for (std::size_t column{}; column < COLUMN_COUNT; ++column)
            {
                const Core::TextAlign align{ column == COL_NAME || column == COL_TREND ? Core::TextAlign::LEADING : Core::TextAlign::TRAILING };   // 이름 · 추이 선은 왼쪽부터, 숫자는 오른쪽 끝
                columns.push_back(UI::GridColumn{ std::wstring{ COLUMN_HEADERS[column] }, COLUMN_WEIGHTS[column], align });
            }
            return columns;
        }

        [[nodiscard]] std::vector<std::wstring> MakeSortItems()
        {
            std::vector<std::wstring> items;
            items.reserve(SORT_ITEMS.size());
            for (const std::wstring_view item : SORT_ITEMS) items.emplace_back(item);
            return items;
        }
    }

    EngravingFinderView::EngravingFinderView(Core::Platform& platform)
        : MarketFinderViewBase{ REFRESHING_TEXT }
        , m_searchBox{ m_host.Emplace<UI::TextBox>(platform, std::wstring{ SEARCH_PLACEHOLDER }) }
        , m_clearButton{ m_host.Emplace<UI::Button>(std::wstring{ CLEAR_TEXT }, UI::ButtonStyle::BUTTON_SECONDARY, nullptr) }
        , m_sortBox{ m_host.Emplace<UI::ComboBox>() }
        , m_favoriteButton{ m_host.Emplace<UI::Button>(std::wstring{ FAVORITE_ADD_TEXT }, UI::ButtonStyle::BUTTON_SECONDARY, nullptr) }
        , m_favoriteOnlyBox{ m_host.Emplace<UI::CheckBox>(std::wstring{ FAVORITE_ONLY_TEXT }, [this](bool) { NotifyFilterChanged(); }) }   // 바꾸면 표를 다시 거름
        , m_autoRefreshBox{ EmplaceAutoRefreshBox(std::format(AUTO_REFRESH_FORMAT, Core::APPConstants::AUTO_REFRESH_MINUTES)) }   // 바꾸면 매니저에 알림
        , m_refreshButton{ EmplaceRefreshButton() }                                                                              // 누르면 매니저에 알림
        , m_priceGrid{ m_host.Emplace<UI::Grid>(platform, MakeColumns(), 0) }
        , m_chart{ m_host.Emplace<UI::LineChart>() }
        , m_statusText{ INITIAL_STATUS_TEXT }
    {
        // 검색: 한글 입력, 글자가 바뀔 때마다 바로 거름
        m_searchBox.SetOnCard(false);   // 카드 밖 입력 줄 색
        m_searchBox.SetMaxLength(SEARCH_MAX_LENGTH);
        m_searchBox.SetOnTextChanged([this] { NotifyFilterChanged(); });

        // ✕ 버튼: 검색어를 한 번에 지우고 입력칸에 다시 포커스
        m_clearButton.SetOnClick([this]
        {
            m_searchBox.SetText(std::wstring{});   // 검색어 비움
            NotifyFilterChanged();                  // 표를 전체로 되돌림
            m_host.SetFocus(&m_searchBox);          // 바로 다시 입력할 수 있게
        });

        // 정렬: 기본은 가격 높은 순
        m_sortBox.SetOnCard(false);     // 카드 밖 입력 줄 색
        m_sortBox.SetItems(MakeSortItems());
        m_sortBox.SetSelectedIndex(DEFAULT_SORT_INDEX);
        m_sortBox.SetOnSelectionChanged([this] { NotifyFilterChanged(); });

        // 즐겨찾기 버튼: 고른 행이 있을 때만 누를 수 있음 (처음엔 고른 행이 없음)
        m_favoriteButton.SetOnClick([this]
        {
            if (const auto onFavoriteToggled{ m_onFavoriteToggled }) onFavoriteToggled();   // 매니저가 추가 ↔ 해제
        });
        m_favoriteButton.SetEnabled(false);

        // 시세 표: 읽기 전용, 행 단위 선택
        m_priceGrid.SetSelectionMode(UI::GridSelectionMode::SELECT_ROW);
        m_priceGrid.SetSelectionAlwaysVisible(true);   // 히어로 · 그래프가 가리키는 행을 계속 표시
        m_priceGrid.SetOnSelectionChanged([this]
        {
            if (const auto onRowSelected{ m_onRowSelected }) onRowSelected();   // 고른 각인서의 그래프로 바꿈
        });

        // 그래프: 유물 등급색 곡선 + 말풍선 "N 골드" (보석 검색기 그래프와 같은 형식)
        m_chart.SetSeriesColor(Theme::GRADE_RELIC_COLOR);
        m_chart.SetValueSuffix(std::wstring{ CHART_VALUE_SUFFIX });
        m_chart.SetVisible(false);   // 각인서를 고르기 전에는 안내 문구만
    }

    EngravingFinderView::~EngravingFinderView() = default;

    void EngravingFinderView::SetOnFilterChanged(std::function<void()> onFilterChanged)
    {
        m_onFilterChanged = std::move(onFilterChanged);
    }

    void EngravingFinderView::SetOnRowSelected(std::function<void()> onRowSelected)
    {
        m_onRowSelected = std::move(onRowSelected);
    }

    void EngravingFinderView::SetOnFavoriteToggled(std::function<void()> onFavoriteToggled)
    {
        m_onFavoriteToggled = std::move(onFavoriteToggled);
    }

    bool EngravingFinderView::IsFavoriteOnly() const noexcept
    {
        return m_favoriteOnlyBox.IsChecked();   // 즐겨찾기만 보기
    }

    void EngravingFinderView::SetFavoriteButton(bool hasSelection, bool isFavorite)
    {
        m_favoriteButton.SetEnabled(hasSelection);                                                           // 고른 행이 없으면 비활성
        m_favoriteButton.SetText(std::wstring{ hasSelection && isFavorite ? FAVORITE_REMOVE_TEXT : FAVORITE_ADD_TEXT });   // 추가 / 해제 글자
    }

    std::optional<std::size_t> EngravingFinderView::GetSelectedRow() const noexcept
    {
        return m_priceGrid.GetSelectedRow();
    }

    void EngravingFinderView::SelectRow(std::optional<std::size_t> row)
    {
        m_priceGrid.SelectRow(row);
    }

    void EngravingFinderView::SetChart(std::wstring title, std::vector<UI::ChartPoint> points)
    {
        m_chartText = std::move(title);           // 카드 제목 (기록이 없으면 안내 문구)
        m_hasChartPoints = !points.empty();       // 그릴 기록이 있는지
        m_chart.SetVisible(m_hasChartPoints);     // 없으면 그래프를 숨기고 안내 문구를 그림
        m_chart.SetPoints(std::move(points));     // 그래프 안 제목은 비워 둠 (카드 제목이 대신함)
    }

    void EngravingFinderView::SetStatusText(std::wstring text)
    {
        m_statusText = std::move(text);   // 표 카드 제목 오른쪽에 그림
    }

    const std::wstring& EngravingFinderView::GetSearchText() const noexcept
    {
        return m_searchBox.GetText();
    }

    EngravingSortOrder EngravingFinderView::GetSortOrder() const noexcept
    {
        const std::size_t index{ m_sortBox.GetSelectedIndex().value_or(DEFAULT_SORT_INDEX) };
        return index < SORT_OPTION_COUNT ? static_cast<EngravingSortOrder>(index) : EngravingSortOrder::SORT_PRICE_DESC;
    }

    // 표 다시 채우기 (행 수가 바뀌면 표가 맞춰 줄고 늘어남)
    void EngravingFinderView::ShowRows(const std::vector<EngravingRow>& rows, std::size_t totalCount)
    {
        if (m_rowCount != rows.size()) InvalidateLayout();   // 행 수에 맞춰 표 카드 높이 다시 계산
        m_rowCount = rows.size();    // 표 아래 "총 N개" · 빈 안내 판단용
        m_totalCount = totalCount;
        m_priceGrid.SetRowCount(rows.size());
        for (std::size_t row{}; row < rows.size(); ++row)
        {
            const EngravingRow& engraving{ rows[row] };
            const UI::GridCellStyle normalStyle{ Theme::CELL_BACK_COLOR, Theme::TEXT_COLOR };
            const UI::GridCellStyle mutedStyle{ Theme::CELL_BACK_COLOR, Theme::MUTED_TEXT_COLOR };

            // 이름 (조회 대상이 유물 각인서뿐이라 유물 등급색 + 굵게, 앞에 이름 첫 글자 배지)
            m_priceGrid.SetCellText(row, COL_NAME, engraving.m_isFavorite ? std::wstring{ FAVORITE_NAME_PREFIX } + engraving.m_name : engraving.m_name);   // 즐겨찾기면 앞에 ★
            m_priceGrid.SetCellStyle(row, COL_NAME, UI::GridCellStyle{ Theme::CELL_BACK_COLOR, Theme::GRADE_RELIC_COLOR, Core::FontWeight::BOLD,
                UI::GridDecoration::DECORATION_BADGE, engraving.m_name.substr(0, BADGE_LETTER_LENGTH), Theme::GRADE_RELIC_COLOR });

            // 현재 최저가 + 직전 갱신 대비 등락 (▲ 빨강 / ▼ 파랑, 원본 보석 검색기와 같은 형식)
            std::wstring currentText{ FormatPrice(engraving.m_currentMinPrice) };
            const std::int64_t diff{ RoundDiff(engraving.m_diff) };
            currentText += FormatDiffSuffix(diff);   // " (▲123)" / " (▼45)" / 변화 없으면 없음
            m_priceGrid.SetCellText(row, COL_CURRENT, std::move(currentText));
            m_priceGrid.SetCellStyle(row, COL_CURRENT, engraving.m_currentMinPrice > 0.0
                ? UI::GridCellStyle{ Theme::CELL_BACK_COLOR, GetTrendColor(static_cast<double>(diff)), Core::FontWeight::BOLD } : mutedStyle);

            // 전일 평균가 · 최근 거래가
            m_priceGrid.SetCellText(row, COL_YESTERDAY, FormatPrice(engraving.m_yesterdayAvgPrice));
            m_priceGrid.SetCellStyle(row, COL_YESTERDAY, engraving.m_yesterdayAvgPrice > 0.0 ? normalStyle : mutedStyle);
            m_priceGrid.SetCellText(row, COL_RECENT, FormatPrice(engraving.m_recentPrice));
            m_priceGrid.SetCellStyle(row, COL_RECENT, engraving.m_recentPrice > 0.0 ? normalStyle : mutedStyle);

            // 전일 대비 변동률 ("+3.2%" 빨강 / "-1.5%" 파랑, 계산할 수 없으면 "-")
            if (engraving.m_dayChangeRate.has_value())
            {
                const double rate{ *engraving.m_dayChangeRate };
                m_priceGrid.SetCellText(row, COL_CHANGE, FormatRate(rate));
                m_priceGrid.SetCellStyle(row, COL_CHANGE, UI::GridCellStyle{ Theme::CELL_BACK_COLOR, GetTrendColor(rate) });
            }
            else
            {
                m_priceGrid.SetCellText(row, COL_CHANGE, std::wstring{ EMPTY_TEXT });
                m_priceGrid.SetCellStyle(row, COL_CHANGE, mutedStyle);
            }

            // 추이: 일별 최저가 기록 (기록이 2개 미만이면 선 없음)
            m_priceGrid.SetCellText(row, COL_TREND, std::wstring{});
            m_priceGrid.SetCellStyle(row, COL_TREND, normalStyle);
            m_priceGrid.SetCellSparkline(row, COL_TREND, engraving.m_trend);
        }
    }

    void EngravingFinderView::SetStats(EngravingStats stats)
    {
        m_stats = std::move(stats);
    }

    void EngravingFinderView::SetHero(EngravingHero hero)   // 매니저가 고른 각인서(없으면 가장 비싼 각인서) 시세를 넘김
    {
        m_hero = std::move(hero);   // 다음 Render부터 보임
    }

    void EngravingFinderView::Render(Core::Renderer& renderer, const Core::RectF& contentArea)
    {
        LayoutPage(contentArea);   // 크기 · 행 수가 바뀌었으면 다시 배치

        // 입력칸 이름 · 히어로 띠
        PageLayout::DrawFieldLabel(renderer, m_searchLabelBounds, SEARCH_LABEL);
        PageLayout::DrawFieldLabel(renderer, m_sortLabelBounds, SORT_LABEL);   // 정렬 목록 상자 위 이름
        PageLayout::DrawHeroBand(renderer, m_heroBounds, BuildHero(), BuildKpis());   // 가장 큰 답 하나 + 보조 숫자 4칸

        // 시세 표 카드
        PageLayout::DrawCard(renderer, m_tableCard.m_bounds);
        static_cast<void>(PageLayout::DrawCardTitle(renderer, m_tableCard.m_bounds, TABLE_TITLE, m_statusText));   // 카드 제목 + 오른쪽 상태 글자 (종류 수 · 마지막 갱신 · 조회 중)

        // 그래프 카드 (기록이 없으면 그래프 대신 안내)
        PageLayout::DrawCard(renderer, m_chartCardBounds);
        static_cast<void>(PageLayout::DrawCardTitle(renderer, m_chartCardBounds, m_hasChartPoints ? std::wstring_view{ m_chartText } : CHART_PANEL_TITLE));   // 기록이 있으면 각인서 이름이 든 제목, 없으면 기본 제목

        // 요약 카드
        PageLayout::DrawCard(renderer, m_summaryBounds);
        PageLayout::DrawKeyValueRows(renderer, PageLayout::DrawCardTitle(renderer, m_summaryBounds, SUMMARY_TITLE), BuildSummary());   // 요약 제목 + 이름 · 값 줄

        // 안내 글자는 부품보다 먼저 (펼친 정렬 목록이 글자에 가려지지 않게)
        RenderTableExtras(renderer);                                                                      // "총 N개" 줄 · 빈 안내
        if (!m_hasChartPoints) PageLayout::DrawCardMessage(renderer, m_chart.GetBounds(), m_chartText);   // 기록이 없으면 그래프 자리에 안내
        m_host.Render(renderer);
        RenderScrollThumb(renderer);                                                                      // 내용이 창보다 길 때만
    }

    // 위에서부터: 입력 줄 → 히어로 띠 → (왼쪽 시세 표 | 오른쪽 그래프 · 요약), 좁으면 표 아래에 그래프 | 요약
    float EngravingFinderView::PlacePage(Core::RectF area, float viewHeight)
    {
        const float viewBottom{ area.m_top + viewHeight };   // 스크롤하지 않았을 때 화면 아래
        PlaceFields(area);                                   // 입력 줄
        m_heroBounds = PageLayout::TakeTop(area, PageLayout::HERO_BAND_HEIGHT);   // 히어로 띠

        const float availableHeight{ viewBottom - area.m_top };                                            // 본문에 남은 높이
        const float tableHeight{ PageLayout::FitTableCardHeight(m_rowCount, availableHeight) };            // 행 수에 맞춘 표 카드 높이
        const float summaryHeight{ PageLayout::GetKeyValueCardHeight(SUMMARY_ROW_COUNT) };                 // 요약 카드 높이
        float contentBottom{};                                                                             // 마지막 내용의 아래

        if (PageLayout::CanSplitBody(area, TABLE_CARD_MIN_WIDTH))   // 나란히 놓아도 표 글자가 다 들어감
        {
            const PageLayout::BodyColumns body{ PageLayout::SplitBody(area) };   // 왼쪽 표 | 오른쪽 그래프 · 요약
            const float chartHeight{ std::clamp(availableHeight - summaryHeight - PageLayout::CARD_GAP, PageLayout::CHART_CARD_MIN_HEIGHT, PageLayout::CHART_CARD_MAX_HEIGHT) };   // 그래프 높이
            Core::RectF side{ body.m_side };                                     // 오른쪽 열
            m_chartCardBounds = PageLayout::TakeTop(side, chartHeight);          // 오른쪽 위
            m_summaryBounds = PageLayout::TakeTop(side, summaryHeight);          // 오른쪽 아래
            m_tableCard = PageLayout::LayoutTableCard(Core::RectF{ body.m_main.m_left, body.m_main.m_top, body.m_main.m_right, body.m_main.m_top + tableHeight }, m_rowCount == 0);   // 왼쪽 표
            contentBottom = std::max(m_tableCard.m_bounds.m_bottom, m_summaryBounds.m_bottom);   // 두 열 중 더 긴 쪽이 내용의 끝
        }
        else                                                        // 좁으면 표를 한 줄로 쓰고 그 아래 그래프 | 요약
        {
            m_tableCard = PageLayout::LayoutTableCard(PageLayout::TakeTop(area, tableHeight), m_rowCount == 0);   // 전체 너비 시세 표 카드
            // 표 아래를 그래프 | 요약으로 나눔
            const std::vector<Core::RectF> columns{ PageLayout::SplitColumns(PageLayout::TakeTop(area, PageLayout::CHART_CARD_MIN_HEIGHT), STACKED_COLUMN_COUNT, PageLayout::CARD_GAP, STACKED_WEIGHTS) };
            m_chartCardBounds = columns.front();   // 왼쪽: 그래프
            m_summaryBounds = columns.back();   // 오른쪽: 요약
            m_summaryBounds.m_bottom = m_summaryBounds.m_top + summaryHeight;    // 요약은 줄 수만큼만
            contentBottom = std::max(m_chartCardBounds.m_bottom, m_summaryBounds.m_bottom);   // 두 카드 중 더 긴 쪽이 내용의 끝
        }

        m_priceGrid.SetBounds(m_tableCard.m_gridBounds);   // 시세 표를 카드 안에 맞춤
        m_chart.SetBounds(PageLayout::GetChartBounds(m_chartCardBounds));   // 그래프를 카드 제목 아래에
        return contentBottom;   // 스크롤 범위 계산에 쓰임
    }

    // 입력 줄: [각인서 찾기][✕] [정렬] [☆ 즐겨찾기] [즐겨찾기만] [5분마다 자동 갱신] [시세 갱신]
    void EngravingFinderView::PlaceFields(Core::RectF& area)
    {
        const std::vector<PageLayout::FieldLabel> slots{ PageLayout::LayoutFieldRow(area, FIELDS) };   // 칸 자리 (좁으면 다음 줄로)
        const Core::RectF& search{ slots[FIELD_SEARCH].m_controlBounds };                              // 검색칸 + ✕ 자리
        const float clearLeft{ search.m_right - CLEAR_BUTTON_WIDTH };                                  // ✕ 왼쪽
        m_searchBox.SetBounds(Core::RectF{ search.m_left, search.m_top, clearLeft - CLEAR_BUTTON_GAP, search.m_bottom });   // 검색칸 (✕ 버튼 자리를 뺀 나머지)
        m_clearButton.SetBounds(Core::RectF{ clearLeft, search.m_top, search.m_right, search.m_bottom });   // ✕ 버튼 (칸 오른쪽 끝)
        m_sortBox.SetBounds(slots[FIELD_SORT].m_controlBounds);   // 정렬 목록 상자
        m_favoriteButton.SetBounds(slots[FIELD_FAVORITE].m_controlBounds);   // 즐겨찾기 추가 · 해제 버튼
        m_favoriteOnlyBox.SetBounds(slots[FIELD_FAVORITE_ONLY].m_controlBounds);   // 즐겨찾기만 보기 체크 상자
        m_autoRefreshBox.SetBounds(slots[FIELD_AUTO_REFRESH].m_controlBounds);   // 자동 갱신 체크 상자
        m_refreshButton.SetBounds(slots[FIELD_REFRESH].m_controlBounds);   // [시세 갱신] 버튼
        m_searchLabelBounds = slots[FIELD_SEARCH].m_labelBounds;   // 이름 자리
        m_sortLabelBounds = slots[FIELD_SORT].m_labelBounds;   // 정렬 이름 자리
    }

    // 히어로: 고른 각인서(없으면 가장 비싼 각인서)의 현재 최저가 + 전일 평균가 대비
    PageLayout::HeroCard EngravingFinderView::BuildHero() const
    {
        if (m_hero.m_name.empty())   // 아직 시세 없음 → 다음에 할 일
        {
            return PageLayout::HeroCard{ std::wstring{ HERO_EMPTY_LABEL }, std::wstring{ HERO_EMPTY_VALUE }, std::wstring{ HERO_EMPTY_SUB }, Theme::MUTED_TEXT_COLOR };   // 조회 전 안내 (흐린 글자색)
        }
        const bool hasPrice{ m_hero.m_price > 0.0 };   // 매물이 있는지
        return PageLayout::HeroCard{ m_hero.m_isSelected ? m_hero.m_name : std::format(HERO_TOP_FORMAT, m_hero.m_name),   // 고른 각인서면 이름만, 아니면 "가장 비싼 각인서"를 앞에
            hasPrice ? std::format(PRICE_FORMAT, FormatAmount(m_hero.m_price)) : std::wstring{ HERO_NO_LISTING },   // 최저가 (팔고 있는 게 없으면 매물 없음)
            m_hero.m_dayChangeRate.has_value() ? std::format(HERO_RATE_FORMAT, FormatRate(*m_hero.m_dayChangeRate)) : std::wstring{ HERO_NO_RATE },   // 전일 평균가 대비 변동률 (없으면 안내)
            hasPrice ? Theme::HIGHLIGHT_TEXT_COLOR : Theme::MUTED_TEXT_COLOR };   // 값이 있을 때만 골드색
    }

    // KPI 4칸: 내린 각인서 · 가장 많이 오름 · 평균 등락 · 마지막 갱신 (값이 없으면 "-")
    std::vector<PageLayout::KpiItem> EngravingFinderView::BuildKpis() const
    {
        const std::wstring emptyText{ EMPTY_TEXT };              // 값 없음
        const bool hasRates{ m_stats.m_averageRate.has_value() };   // 변동률을 계산할 수 있었는지
        const bool hasRise{ !m_stats.m_riseName.empty() };       // 오른 각인서가 있는지

        std::vector<PageLayout::KpiItem> items;                  // 결과
        items.push_back(PageLayout::KpiItem{ std::wstring{ KPI_FALL_LABEL }, hasRates ? std::format(COUNT_FORMAT, m_stats.m_fallCount) : emptyText,   // 어제보다 내린 종류 수
            m_stats.m_quoteCount > 0 ? std::format(TOTAL_COUNT_FORMAT, m_stats.m_quoteCount) : std::wstring{} });   // 아래에 전체 종류 수
        items.push_back(PageLayout::KpiItem{ std::wstring{ KPI_RISE_LABEL }, hasRise ? FormatRate(m_stats.m_riseRate) : emptyText,   // 가장 많이 오른 변동률
            hasRise ? ToShortBookName(m_stats.m_riseName) : (hasRates ? std::wstring{ KPI_RISE_NONE } : std::wstring{}) });   // 아래에 그 각인서 이름 (오른 게 없으면 안내)
        items.push_back(PageLayout::KpiItem{ std::wstring{ KPI_RATE_LABEL }, hasRates ? FormatRate(*m_stats.m_averageRate) : emptyText, std::wstring{ KPI_RATE_SUB },   // 전체 변동률 평균
            hasRates ? GetStatTrendColor(*m_stats.m_averageRate) : Theme::MUTED_TEXT_COLOR });   // 오르면 빨강 · 내리면 파랑
        items.push_back(PageLayout::KpiItem{ std::wstring{ KPI_TIME_LABEL }, m_stats.m_updatedText.empty() ? emptyText : m_stats.m_updatedText,   // 마지막으로 조회한 시각
            m_autoRefreshBox.IsChecked() ? std::format(AUTO_REFRESH_FORMAT, Core::APPConstants::AUTO_REFRESH_MINUTES) : std::wstring{ AUTO_OFF_TEXT } });   // 아래에 자동 갱신 주기 (꺼져 있으면 꺼짐)
        return items;
    }

    // 요약 카드: 조회한 종류 · 매물이 있는 종류 · 최고가 각인서와 가격 (SUMMARY_ROW_COUNT줄)
    std::vector<PageLayout::KeyValueRow> EngravingFinderView::BuildSummary() const
    {
        const std::wstring emptyText{ EMPTY_TEXT };             // 값 없음
        const bool hasQuotes{ m_stats.m_quoteCount > 0 };       // 조회했는지
        const bool hasTop{ !m_stats.m_topName.empty() };        // 매물이 있는 각인서가 있는지
        return std::vector<PageLayout::KeyValueRow>{   // 요약 카드에 그릴 줄
            { std::wstring{ SUMMARY_COUNT_LABEL }, hasQuotes ? std::format(COUNT_FORMAT, m_stats.m_quoteCount) : emptyText },   // 조회한 종류 수
            { std::wstring{ SUMMARY_LISTED_LABEL }, hasQuotes ? std::format(COUNT_FORMAT, m_stats.m_listedCount) : emptyText },   // 지금 살 수 있는 종류 수
            { std::wstring{ SUMMARY_TOP_LABEL }, hasTop ? m_stats.m_topName : emptyText, hasTop ? Theme::GRADE_RELIC_COLOR : Theme::TEXT_COLOR },   // 가장 비싼 각인서 이름 (유물 등급색)
            { std::wstring{ SUMMARY_TOP_PRICE_LABEL }, hasTop ? std::format(PRICE_FORMAT, FormatAmount(m_stats.m_topPrice)) : emptyText } };   // 그 각인서 가격
    }

    // 표 아래 "총 N개의 검색 결과" 줄 + 표가 비었을 때 해결 방법 안내
    void EngravingFinderView::RenderTableExtras(Core::Renderer& renderer) const
    {
        PageLayout::DrawTableFooter(renderer, m_tableCard.m_footerBounds, std::format(FOOTER_LEFT_FORMAT, m_rowCount), FOOTER_RIGHT_TEXT);   // 검색 결과 수 + 비교 기준 안내
        if (m_rowCount > 0) return;

        // 거른 결과가 없는 경우와 아직 시세를 불러오지 못한 경우의 안내가 다름
        if (m_totalCount > 0) PageLayout::DrawEmptyState(renderer, m_tableCard.m_emptyBounds, EMPTY_SEARCH_TITLE, EMPTY_SEARCH_HINT);
        else PageLayout::DrawEmptyState(renderer, m_tableCard.m_emptyBounds, EMPTY_DATA_TITLE, EMPTY_DATA_HINT);   // 아직 시세를 못 받음 → 갱신 안내
    }

    void EngravingFinderView::NotifyFilterChanged() const
    {
        if (const auto onFilterChanged{ m_onFilterChanged }) onFilterChanged();
    }
}
