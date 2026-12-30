module LostArkMultiTool.Views.GemFinderView;

import std;
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Core.Input;
import LostArkMultiTool.Core.NumberFormat;
import LostArkMultiTool.Core.Platform;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Core.TextEncoding;
import LostArkMultiTool.Models.GemCatalog;
import LostArkMultiTool.Models.GemQuote;
import LostArkMultiTool.Views.FinderFormat;          // 변동률 글자 · 등락 색 (검색기 공용)
import LostArkMultiTool.Views.MarketFinderViewBase;  // 갱신 버튼 · 자동 갱신 체크 · 프레임 전달 공통 바탕
import LostArkMultiTool.Views.PageLayout;
import LostArkMultiTool.Views.Theme;
import LostArkMultiTool.Views.UI.Button;
import LostArkMultiTool.Views.UI.CheckBox;
import LostArkMultiTool.Views.UI.ComboBox;
import LostArkMultiTool.Views.UI.ControlHost;
import LostArkMultiTool.Views.UI.Grid;
import LostArkMultiTool.Views.UI.Label;
import LostArkMultiTool.Views.UI.LineChart;
import LostArkMultiTool.Views.UI.TextBox;
import LostArkMultiTool.Views.ViewCommon;   // 금액 칸 글자 · 목록 항목 (화면 공용)

namespace LostArkMultiTool::Views
{
    using namespace GemFinderViewParts;   // 두 구현 파일이 함께 쓰는 모듈 내부 상수 · 함수 (.ixx에 선언)

    namespace
    {
        using FinderFormat::FormatDiffSuffix;    // 직전 갱신 대비 " (▲123)"
        using FinderFormat::FormatRate;          // "+3.2%"
        using FinderFormat::GetTrendColor;       // ▲ 빨강 / ▼ 파랑

        // ===== 최저가 표 (행 = 보석 하나, 레벨 × 종류) =====
        constexpr std::size_t PRICE_COL_NAME{ 0 };
        constexpr std::size_t PRICE_COL_TYPE{ 1 };
        constexpr std::size_t PRICE_COL_CURRENT{ 2 };
        constexpr std::size_t PRICE_COL_YESTERDAY{ 3 };
        constexpr std::size_t PRICE_COL_CHANGE{ 4 };
        constexpr std::size_t PRICE_COL_NEXT{ 5 };   // 다음 레벨까지 차액
        constexpr std::size_t PRICE_COL_TREND{ 6 };   // 추이 (작은 꺾은선)
        constexpr std::size_t PRICE_COLUMN_COUNT{ 7 };   // 열 수

        // ===== 알림 표 =====
        constexpr std::size_t ALARM_COL_GEM{ 0 };
        constexpr std::size_t ALARM_COL_TARGET{ 1 };
        constexpr std::size_t ALARM_COL_CURRENT{ 2 };
        constexpr std::size_t ALARM_COL_STATE{ 3 };
        constexpr std::size_t ALARM_COLUMN_COUNT{ 4 };
        constexpr std::size_t TARGET_PRICE_MAX_LENGTH{ 14 };   // "100,000,000" + 여유
        constexpr std::size_t SEARCH_MAX_LENGTH{ 20 };

        // ===== 글자 =====
        constexpr std::wstring_view REFRESHING_TEXT{ L"조회 중…" };   // 조회하는 동안 버튼 글자
        constexpr std::wstring_view AUTO_REFRESH_TEXT{ L"자동 갱신" };
        constexpr std::wstring_view SECONDS_SUFFIX{ L"초" };
        constexpr std::wstring_view MINUTES_SUFFIX{ L"분" };
        constexpr std::wstring_view INITIAL_STATUS_TEXT{ L"아직 조회하지 않았어요." };
        constexpr std::wstring_view SEARCH_PLACEHOLDER{ L"보석 이름 검색" };
        constexpr std::wstring_view CLEAR_TEXT{ L"✕" };
        constexpr std::wstring_view ALL_CATEGORY_TEXT{ L"전체 분류" };
        constexpr std::wstring_view NOT_QUERIED_TEXT{ L"-" };
        constexpr std::wstring_view TARGET_PLACEHOLDER{ L"목표가 (골드)" };
        constexpr std::wstring_view ADD_ALARM_TEXT{ L"추가/변경" };
        constexpr std::wstring_view REMOVE_ALARM_TEXT{ L"삭제" };
        constexpr std::wstring_view CHART_VALUE_SUFFIX{ L" 골드" };

        constexpr std::array<std::wstring_view, ALARM_COLUMN_COUNT> ALARM_HEADERS{ L"보석", L"목표가", L"현재 최저가", L"상태" };
        constexpr std::array<std::wstring_view, PRICE_COLUMN_COUNT> PRICE_HEADERS{ L"보석", L"분류", L"현재 최저가", L"전일 최저가", L"변동", L"다음 레벨까지", L"추이" };   // 머리글
        constexpr std::array<float, PRICE_COLUMN_COUNT> PRICE_WEIGHTS{ NAME_COLUMN_WEIGHT, TYPE_COLUMN_WEIGHT, CURRENT_COLUMN_WEIGHT,
            YESTERDAY_COLUMN_WEIGHT, CHANGE_COLUMN_WEIGHT, NEXT_COLUMN_WEIGHT, TREND_COLUMN_WEIGHT };   // 순서는 머리글과 같음
        constexpr std::array<float, ALARM_COLUMN_COUNT> ALARM_WEIGHTS{ ALARM_GEM_WEIGHT, ALARM_TARGET_WEIGHT, ALARM_CURRENT_WEIGHT, ALARM_STATE_WEIGHT };   // 알림 표 열 너비
        constexpr std::wstring_view ALARM_STATE_OUT_OF_RANGE{ L"범위 밖" };   // 뜻은 표 아래 줄에 풀어 씀
        constexpr std::wstring_view ALARM_STATE_NOT_CHECKED{ L"확인 전" };
        constexpr std::wstring_view ALARM_STATE_REACHED{ L"✔ 도달" };
        constexpr std::wstring_view ALARM_STATE_WAITING{ L"대기" };

        // ===== 히어로 오른쪽 보조 숫자 =====

        // 정렬 콤보 상자 항목 (GemSortOrder 순서와 같음)
        constexpr std::size_t SORT_OPTION_COUNT{ 4 };
        constexpr std::array<std::wstring_view, SORT_OPTION_COUNT> SORT_ITEMS{ L"가격 높은 순", L"가격 낮은 순", L"등락 높은 순", L"등락 낮은 순" };
        constexpr std::size_t DEFAULT_SORT_INDEX{ static_cast<std::size_t>(GemSortOrder::SORT_PRICE_DESC) };

        // ===== 배치 (DIP) =====

        constexpr Core::TextStyle BAR_TEXT_STYLE{ Theme::FONT_SIZE_SMALL, Core::FontWeight::NORMAL, Core::TextAlign::LEADING };   // 상태 · 호출 한도 줄 글자

        // 주기 콤보 상자 항목 ("10초", "1분" …)
        template <std::size_t Count>
        [[nodiscard]] std::vector<std::wstring> MakeIntervalItems(const std::array<int, Count>& options, std::wstring_view suffix)
        {
            std::vector<std::wstring> items;
            items.reserve(Count);
            for (const int value : options) items.push_back(std::format(L"{}{}", value, suffix));
            return items;
        }

        // 선택지에서 값의 번호 (없으면 첫 항목)
        template <std::size_t Count>
        [[nodiscard]] std::size_t FindOptionIndex(const std::array<int, Count>& options, int value) noexcept
        {
            const auto found{ std::find(options.begin(), options.end(), value) };
            return found != options.end() ? static_cast<std::size_t>(std::distance(options.begin(), found)) : 0;
        }

        // 선택된 번호의 값 (선택이 없으면 기본값)
        template <std::size_t Count>
        [[nodiscard]] int GetOptionValue(const std::array<int, Count>& options, std::optional<std::size_t> index, int fallback) noexcept
        {
            return index.has_value() && *index < Count ? options[*index] : fallback;
        }

        // ===== 보석 레벨 → 게임 등급 (7 = 전설 · 8~9 = 유물 · 10 ~ 12 = 고대, 2부 거래소 등급과 같음) =====
        constexpr int LEGENDARY_MAX_GEM_LEVEL{ 7 };    // 이 레벨까지 전설 등급
        constexpr int ANCIENT_MIN_GEM_LEVEL{ 10 };     // 이 레벨부터 고대 등급 (그 사이는 유물)

        // 레벨 배지 · 이름 글자색 (강화책 · 젬 이름과 같은 게임 등급 색)
        [[nodiscard]] const Core::Color& GetLevelGradeColor(int level) noexcept
        {
            if (level <= LEGENDARY_MAX_GEM_LEVEL) return Theme::GRADE_LEGENDARY_COLOR;   // 전설
            if (level >= ANCIENT_MIN_GEM_LEVEL) return Theme::GRADE_ANCIENT_COLOR;       // 고대
            return Theme::GRADE_RELIC_COLOR;                                             // 유물
        }

        [[nodiscard]] std::wstring_view GetStateText(AlarmState state) noexcept
        {
            switch (state)
            {
                case AlarmState::ALARM_OUT_OF_RANGE: return ALARM_STATE_OUT_OF_RANGE;
                case AlarmState::ALARM_NOT_CHECKED:  return ALARM_STATE_NOT_CHECKED;
                case AlarmState::ALARM_REACHED:      return ALARM_STATE_REACHED;
                default:                             return ALARM_STATE_WAITING;
            }
        }

        // 도달: 다크 초록 + 밝은 초록 글자 / 조회 범위 밖: 흐린 글자
        [[nodiscard]] UI::GridCellStyle GetAlarmRowStyle(AlarmState state) noexcept
        {
            switch (state)
            {
                case AlarmState::ALARM_REACHED:      return UI::GridCellStyle{ Theme::REACHED_BACK_COLOR, Theme::REACHED_TEXT_COLOR };
                case AlarmState::ALARM_OUT_OF_RANGE: return UI::GridCellStyle{ Theme::CELL_BACK_COLOR, Theme::MUTED_TEXT_COLOR };
                default:                             return UI::GridCellStyle{ Theme::CELL_BACK_COLOR, Theme::TEXT_COLOR };
            }
        }

        [[nodiscard]] const Core::Color& GetRateLimitColor(RateLimitLevel level) noexcept
        {
            switch (level)
            {
                case RateLimitLevel::RATE_CAUTION: return Theme::CAUTION_TEXT_COLOR;
                case RateLimitLevel::RATE_ALERT:   return Theme::ALERT_TEXT_COLOR;
                default:                           return Theme::MUTED_TEXT_COLOR;
            }
        }

        [[nodiscard]] std::vector<UI::GridColumn> MakePriceColumns()
        {
            std::vector<UI::GridColumn> columns;
            columns.reserve(PRICE_COLUMN_COUNT);
            for (std::size_t column{}; column < PRICE_COLUMN_COUNT; ++column)
            {
                Core::TextAlign align{ Core::TextAlign::TRAILING };   // 숫자 열은 오른쪽
                if (column == PRICE_COL_NAME) align = Core::TextAlign::LEADING;
                else if (column == PRICE_COL_TYPE || column == PRICE_COL_TREND) align = Core::TextAlign::CENTER;
                columns.push_back(UI::GridColumn{ std::wstring{ PRICE_HEADERS[column] }, PRICE_WEIGHTS[column], align });
            }
            return columns;
        }

        [[nodiscard]] std::vector<UI::GridColumn> MakeAlarmColumns()
        {
            std::vector<UI::GridColumn> columns;
            for (std::size_t column{}; column < ALARM_HEADERS.size(); ++column)
            {
                columns.push_back(UI::GridColumn{ std::wstring{ ALARM_HEADERS[column] }, ALARM_WEIGHTS[column],   // 머리글 · 너비
                    column == ALARM_COL_GEM ? Core::TextAlign::LEADING : Core::TextAlign::TRAILING });
            }
            return columns;
        }

        [[nodiscard]] std::vector<std::wstring> MakeGemItems(const std::vector<Models::GemSelection>& gems)
        {
            std::vector<std::wstring> items;
            items.reserve(gems.size());
            for (const Models::GemSelection& gem : gems) items.push_back(Core::TextEncoding::UTF8ToWide(Models::GemCatalog::MakeDisplayName(gem)));
            return items;
        }

        // 분류 콤보 상자 항목 ("전체 분류" + 보석 종류들)
        [[nodiscard]] std::vector<std::wstring> MakeCategoryItems()
        {
            std::vector<std::wstring> items{ std::wstring{ ALL_CATEGORY_TEXT } };
            for (const Models::GemType& type : Models::GemCatalog::GEM_TYPES) items.push_back(Core::TextEncoding::UTF8ToWide(std::string{ type.m_shortName }));
            return items;
        }
    }

    // 골드 금액 "12,345"
    std::wstring GemFinderViewParts::FormatAmount(std::int64_t value)
    {
        return FinderFormat::FormatAmount(static_cast<double>(value));   // 검색기 공용 형식
    }

    GemFinderView::GemFinderView(Core::Platform& platform)
        : MarketFinderViewBase{ REFRESHING_TEXT }
        , m_gems{ Models::GemCatalog::GetAllGems() }
        , m_refreshButton{ EmplaceRefreshButton() }                                       // 누르면 매니저에 알림
        , m_autoRefreshBox{ EmplaceAutoRefreshBox(std::wstring{ AUTO_REFRESH_TEXT }) }   // 바꾸면 매니저에 알림
        , m_watchIntervalBox{ m_host.Emplace<UI::ComboBox>() }
        , m_fullIntervalBox{ m_host.Emplace<UI::ComboBox>() }
        , m_searchBox{ m_host.Emplace<UI::TextBox>(platform, std::wstring{ SEARCH_PLACEHOLDER }) }
        , m_clearButton{ m_host.Emplace<UI::Button>(std::wstring{ CLEAR_TEXT }, UI::ButtonStyle::BUTTON_SECONDARY, nullptr) }
        , m_categoryBox{ m_host.Emplace<UI::ComboBox>() }
        , m_sortBox{ m_host.Emplace<UI::ComboBox>() }
        , m_statusLabel{ m_host.Emplace<UI::Label>(std::wstring{ INITIAL_STATUS_TEXT }, BAR_TEXT_STYLE, Theme::MUTED_TEXT_COLOR) }
        , m_rateLimitLabel{ m_host.Emplace<UI::Label>(std::wstring{}, BAR_TEXT_STYLE, Theme::MUTED_TEXT_COLOR) }
        , m_priceGrid{ m_host.Emplace<UI::Grid>(platform, MakePriceColumns(), 0) }
        , m_alarmGemBox{ m_host.Emplace<UI::ComboBox>() }
        , m_targetPriceBox{ m_host.Emplace<UI::TextBox>(platform, std::wstring{ TARGET_PLACEHOLDER }) }
        , m_addAlarmButton{ m_host.Emplace<UI::Button>(std::wstring{ ADD_ALARM_TEXT }, UI::ButtonStyle::BUTTON_SECONDARY, nullptr) }
        , m_removeAlarmButton{ m_host.Emplace<UI::Button>(std::wstring{ REMOVE_ALARM_TEXT }, UI::ButtonStyle::BUTTON_SECONDARY, nullptr) }
        , m_alarmGrid{ m_host.Emplace<UI::Grid>(platform, MakeAlarmColumns(), 0) }
        , m_chartGemBox{ m_host.Emplace<UI::ComboBox>() }
        , m_chart{ m_host.Emplace<UI::LineChart>() }
    {
        SetupFilters();   // 갱신 주기 · 검색 · 분류 · 정렬

        // 최저가 표: 읽기 전용, 행 단위 선택, 행을 누르면 그 보석을 그래프 · 알림 입력칸에 바로 선택
        m_priceGrid.SetSelectionMode(UI::GridSelectionMode::SELECT_ROW);
        m_priceGrid.SetRowHeight(PageLayout::GRID_ROW_HEIGHT);
        m_priceGrid.SetOnCellClicked([this](std::size_t row, std::size_t)
        {
            if (row >= m_rowGems.size()) return;   // 경계 검사 (표 · 행 목록이 어긋난 순간 방어)
            if (const auto onPriceCellClicked{ m_onPriceCellClicked }) onPriceCellClicked(m_rowGems[row]);
        });

        // 알림 · 그래프의 보석 콤보 상자는 항목이 같음
        const std::vector<std::wstring> gemItems{ MakeGemItems(m_gems) };
        SetupAlarm(gemItems);   // 알림 입력 · 목록
        SetupChart(gemItems);   // 시세 기록 그래프
    }

    GemFinderView::~GemFinderView() = default;

    // 입력 줄 준비: 갱신 주기 · 검색 · 분류 · 정렬 (생성자에서 한 번)
    void GemFinderView::SetupFilters()
    {
        // 주기 콤보 상자 (선택은 SetIntervals로 저장된 설정을 채움)
        m_watchIntervalBox.SetItems(MakeIntervalItems(Core::APPConstants::WATCH_INTERVAL_SECONDS_OPTIONS, SECONDS_SUFFIX));
        m_fullIntervalBox.SetItems(MakeIntervalItems(Core::APPConstants::FULL_INTERVAL_MINUTES_OPTIONS, MINUTES_SUFFIX));
        SetIntervals(Core::APPConstants::DEFAULT_WATCH_INTERVAL_SECONDS, Core::APPConstants::DEFAULT_FULL_INTERVAL_MINUTES);
        const auto notifyIntervalChanged{ [this]
        {
            if (const auto onIntervalChanged{ m_onIntervalChanged }) onIntervalChanged();
        } };
        m_watchIntervalBox.SetOnSelectionChanged(notifyIntervalChanged);
        m_fullIntervalBox.SetOnSelectionChanged(notifyIntervalChanged);

        // 검색: 글자가 바뀔 때마다 바로 거름, ✕ = 한 번에 지우고 다시 입력할 수 있게 포커스
        m_searchBox.SetMaxLength(SEARCH_MAX_LENGTH);
        m_searchBox.SetOnTextChanged([this] { NotifyFilterChanged(); });
        m_clearButton.SetOnClick([this]
        {
            m_searchBox.SetText(std::wstring{});   // 검색어 비움
            NotifyFilterChanged();                  // 표를 전체로 되돌림
            m_host.SetFocus(&m_searchBox);          // 바로 다시 입력할 수 있게
        });

        // 분류 · 정렬: 기본은 전체 분류 + 가격 높은 순
        m_categoryBox.SetItems(MakeCategoryItems());
        m_categoryBox.SetSelectedIndex(0);
        m_categoryBox.SetOnSelectionChanged([this] { NotifyFilterChanged(); });
        m_sortBox.SetItems(ViewCommon::MakeItems(SORT_ITEMS));   // 정렬 기준
        m_sortBox.SetSelectedIndex(DEFAULT_SORT_INDEX);
        m_sortBox.SetOnSelectionChanged([this] { NotifyFilterChanged(); });

        // 입력 줄은 카드 밖이라 카드색 바탕으로
        for (UI::ComboBox* comboBox : { &m_watchIntervalBox, &m_fullIntervalBox, &m_categoryBox, &m_sortBox }) comboBox->SetOnCard(false);
        m_searchBox.SetOnCard(false);   // 검색칸도 같은 바탕
    }

    // 알림 카드 준비: 입력칸 · 버튼 · 알림 표 (생성자에서 한 번)
    void GemFinderView::SetupAlarm(const std::vector<std::wstring>& gemItems)
    {
        // 알림 입력: 보석 선택 + 목표가 (숫자 칸이라 IME 끔, Enter = 추가/변경)
        m_alarmGemBox.SetItems(gemItems);
        m_alarmGemBox.SetSelectedIndex(0);
        m_targetPriceBox.SetIMEAllowed(false);
        m_targetPriceBox.SetInputFilter(ViewCommon::IsIntegerCharacter);   // 숫자 · 콤마만
        m_targetPriceBox.SetMaxLength(TARGET_PRICE_MAX_LENGTH);
        m_targetPriceBox.SetOnSubmit([this]
        {
            if (const auto onAddAlarm{ m_onAddAlarm }) onAddAlarm();
        });
        m_addAlarmButton.SetOnClick([this]
        {
            if (const auto onAddAlarm{ m_onAddAlarm }) onAddAlarm();
        });
        m_removeAlarmButton.SetOnClick([this]
        {
            if (const auto onRemoveAlarm{ m_onRemoveAlarm }) onRemoveAlarm();
        });

        // 알림 목록: 행 단위 선택, 삭제 버튼을 눌러도 선택이 보이게 (마우스 · 키보드 선택 모두 반영)
        m_alarmGrid.SetSelectionMode(UI::GridSelectionMode::SELECT_ROW);
        m_alarmGrid.SetSelectionAlwaysVisible(true);
        m_alarmGrid.SetOnSelectionChanged([this]
        {
            const std::optional<std::size_t> row{ m_alarmGrid.GetSelectedRow() };
            if (const auto onAlarmSelected{ m_onAlarmSelected }; row.has_value() && onAlarmSelected) onAlarmSelected(*row);
        });
    }

    // 그래프 카드 준비: 보석 고르기 · 곡선 모양 (생성자에서 한 번)
    void GemFinderView::SetupChart(const std::vector<std::wstring>& gemItems)
    {
        // 그래프: 보석을 바꾸면 그래프 갱신, 보석 = 보라 곡선
        m_chartGemBox.SetItems(gemItems);
        m_chartGemBox.SetSelectedIndex(0);
        m_chartGemBox.SetOnSelectionChanged([this]
        {
            SyncRowSelection();   // 표에서도 같은 보석 행이 선택되게
            if (const auto onChartGemChanged{ m_onChartGemChanged }) onChartGemChanged();
        });
        m_chart.SetSeriesColor(Theme::GEM_CHART_LINE_COLOR);
        m_chart.SetValueSuffix(std::wstring{ CHART_VALUE_SUFFIX });
    }

    void GemFinderView::SetOnIntervalChanged(std::function<void()> onIntervalChanged)
    {
        m_onIntervalChanged = std::move(onIntervalChanged);
    }

    void GemFinderView::SetOnFilterChanged(std::function<void()> onFilterChanged)
    {
        m_onFilterChanged = std::move(onFilterChanged);
    }

    void GemFinderView::SetOnPriceCellClicked(std::function<void(const Models::GemSelection& gem)> onPriceCellClicked)
    {
        m_onPriceCellClicked = std::move(onPriceCellClicked);
    }

    void GemFinderView::SetOnAlarmSelected(std::function<void(std::size_t alarmIndex)> onAlarmSelected)
    {
        m_onAlarmSelected = std::move(onAlarmSelected);
    }

    void GemFinderView::SetOnAddAlarm(std::function<void()> onAddAlarm)
    {
        m_onAddAlarm = std::move(onAddAlarm);
    }

    void GemFinderView::SetOnRemoveAlarm(std::function<void()> onRemoveAlarm)
    {
        m_onRemoveAlarm = std::move(onRemoveAlarm);
    }

    void GemFinderView::SetOnChartGemChanged(std::function<void()> onChartGemChanged)
    {
        m_onChartGemChanged = std::move(onChartGemChanged);
    }

    void GemFinderView::SetIntervals(int watchSeconds, int fullMinutes)
    {
        m_watchIntervalBox.SetSelectedIndex(FindOptionIndex(Core::APPConstants::WATCH_INTERVAL_SECONDS_OPTIONS, watchSeconds));
        m_fullIntervalBox.SetSelectedIndex(FindOptionIndex(Core::APPConstants::FULL_INTERVAL_MINUTES_OPTIONS, fullMinutes));
    }

    int GemFinderView::GetWatchIntervalSeconds() const noexcept
    {
        return GetOptionValue(Core::APPConstants::WATCH_INTERVAL_SECONDS_OPTIONS, m_watchIntervalBox.GetSelectedIndex(),
            Core::APPConstants::DEFAULT_WATCH_INTERVAL_SECONDS);
    }

    int GemFinderView::GetFullIntervalMinutes() const noexcept
    {
        return GetOptionValue(Core::APPConstants::FULL_INTERVAL_MINUTES_OPTIONS, m_fullIntervalBox.GetSelectedIndex(),
            Core::APPConstants::DEFAULT_FULL_INTERVAL_MINUTES);
    }

    void GemFinderView::SetStatusText(std::wstring text)
    {
        m_statusLabel.SetText(std::move(text));
    }

    void GemFinderView::SetRateLimitText(std::wstring text, RateLimitLevel level)
    {
        m_rateLimitLabel.SetText(std::move(text));
        m_rateLimitLabel.SetColor(GetRateLimitColor(level));
    }

    const std::wstring& GemFinderView::GetSearchText() const noexcept
    {
        return m_searchBox.GetText();
    }

    // 분류 콤보 상자 0번 = 전체 분류, 1번부터 보석 종류 순서
    std::optional<std::string> GemFinderView::GetCategoryTypeName() const
    {
        const std::optional<std::size_t> index{ m_categoryBox.GetSelectedIndex() };
        if (!index.has_value() || *index == 0 || *index > Models::GemCatalog::GEM_TYPES.size()) return std::nullopt;
        return std::string{ Models::GemCatalog::GEM_TYPES[*index - 1].m_shortName };
    }

    GemSortOrder GemFinderView::GetSortOrder() const noexcept
    {
        const std::size_t index{ m_sortBox.GetSelectedIndex().value_or(DEFAULT_SORT_INDEX) };
        return index < SORT_OPTION_COUNT ? static_cast<GemSortOrder>(index) : GemSortOrder::SORT_PRICE_DESC;
    }

    // 표 다시 채우기: 보석 한 줄 = 레벨 배지 + 이름 · 분류 칩 · 현재 최저가(▲▼) · 전일 최저가 · 변동 % · 추이 선
    void GemFinderView::ShowRows(const std::vector<GemRow>& rows, std::size_t totalCount)
    {
        if (m_rowCount != rows.size()) InvalidateLayout();   // 행 수가 바뀌면 카드 높이도 바뀜
        m_rowCount = rows.size();    // 표 아래 "총 N개" · 빈 안내 판단용
        m_totalCount = totalCount;
        m_rowGems.clear();
        m_rowGems.reserve(rows.size());
        m_priceGrid.SetRowCount(rows.size());

        for (std::size_t row{}; row < rows.size(); ++row)
        {
            const GemRow& gemRow{ rows[row] };
            m_rowGems.push_back(gemRow.m_gem);
            const UI::GridCellStyle normalStyle{ Theme::CELL_BACK_COLOR, Theme::TEXT_COLOR };
            const UI::GridCellStyle mutedStyle{ Theme::CELL_BACK_COLOR, Theme::MUTED_TEXT_COLOR };

            // 이름: 레벨 배지 + 등급색 이름 (7 전설 · 8~9 유물 · 10 고대)
            const Core::Color& gradeColor{ GetLevelGradeColor(gemRow.m_gem.m_level) };
            m_priceGrid.SetCellText(row, PRICE_COL_NAME, gemRow.m_name);
            m_priceGrid.SetCellStyle(row, PRICE_COL_NAME, UI::GridCellStyle{ Theme::CELL_BACK_COLOR, gradeColor, Core::FontWeight::BOLD,
                UI::GridDecoration::DECORATION_BADGE, std::format(L"{}", gemRow.m_gem.m_level), gradeColor });

            // 분류: 테두리 칩
            m_priceGrid.SetCellText(row, PRICE_COL_TYPE, gemRow.m_typeText);
            m_priceGrid.SetCellStyle(row, PRICE_COL_TYPE, UI::GridCellStyle{ Theme::CELL_BACK_COLOR, Theme::TEXT_COLOR, Core::FontWeight::NORMAL,
                UI::GridDecoration::DECORATION_CHIP, std::wstring{}, Theme::MUTED_TEXT_COLOR });

            // 현재 최저가 (▲ 빨강 / ▼ 파랑 / 매물 없음 회색, 원본 FormatPriceCell)
            std::wstring currentText;
            Core::Color currentColor{ Theme::TEXT_COLOR };
            if (!gemRow.m_price.has_value())
            {
                currentText = std::wstring{ gemRow.m_isQueried ? NO_LISTING_TEXT : NOT_QUERIED_TEXT };   // 조회 전이면 "-"
                currentColor = Theme::MUTED_TEXT_COLOR;
            }
            else
            {
                const std::int64_t diff{ gemRow.m_diff.value_or(0) };
                currentText = FormatAmount(*gemRow.m_price);
                currentText += FormatDiffSuffix(diff);   // " (▲123)" / " (▼45)" / 변화 없으면 없음
                currentColor = GetTrendColor(static_cast<double>(diff));
            }
            m_priceGrid.SetCellText(row, PRICE_COL_CURRENT, std::move(currentText));
            m_priceGrid.SetCellStyle(row, PRICE_COL_CURRENT, UI::GridCellStyle{ Theme::CELL_BACK_COLOR, currentColor,
                gemRow.m_price.has_value() ? Core::FontWeight::BOLD : Core::FontWeight::NORMAL });

            // 전일 최저가 (일별 기록에 어제 값이 있을 때만)
            m_priceGrid.SetCellText(row, PRICE_COL_YESTERDAY, gemRow.m_yesterdayPrice.has_value() ? FormatAmount(*gemRow.m_yesterdayPrice) : std::wstring{ NOT_QUERIED_TEXT });
            m_priceGrid.SetCellStyle(row, PRICE_COL_YESTERDAY, gemRow.m_yesterdayPrice.has_value() ? normalStyle : mutedStyle);

            // 전일 대비 변동률 ("+3.2%" 빨강 / "-1.5%" 파랑, 계산할 수 없으면 "-")
            if (gemRow.m_changeRate.has_value())
            {
                const double rate{ *gemRow.m_changeRate };
                m_priceGrid.SetCellText(row, PRICE_COL_CHANGE, FormatRate(rate));
                m_priceGrid.SetCellStyle(row, PRICE_COL_CHANGE, UI::GridCellStyle{ Theme::CELL_BACK_COLOR, GetTrendColor(rate) });
            }
            else
            {
                m_priceGrid.SetCellText(row, PRICE_COL_CHANGE, std::wstring{ NOT_QUERIED_TEXT });
                m_priceGrid.SetCellStyle(row, PRICE_COL_CHANGE, mutedStyle);
            }

            // 다음 레벨까지 차액 (한쪽이라도 시세가 없거나 최고 레벨이면 "-")
            m_priceGrid.SetCellText(row, PRICE_COL_NEXT, gemRow.m_nextLevelDiff.has_value() ? FormatAmount(*gemRow.m_nextLevelDiff) : std::wstring{ NOT_QUERIED_TEXT });
            m_priceGrid.SetCellStyle(row, PRICE_COL_NEXT, gemRow.m_nextLevelDiff.has_value() ? normalStyle : mutedStyle);   // 차액이 없으면 흐린 글자

            // 추이: 일별 최저가 기록 (기록이 2개 미만이면 선 없음)
            m_priceGrid.SetCellText(row, PRICE_COL_TREND, std::wstring{});
            m_priceGrid.SetCellStyle(row, PRICE_COL_TREND, normalStyle);
            m_priceGrid.SetCellSparkline(row, PRICE_COL_TREND, gemRow.m_trend);
        }

        SyncRowSelection();   // 그래프 보석의 행을 다시 선택 상태로
    }

    void GemFinderView::SetStats(GemStats stats)
    {
        m_stats = std::move(stats);
    }

    void GemFinderView::SetFocusGem(GemFocus focus)   // 히어로 띠에 보일 보석 바꾸기
    {
        m_focus = std::move(focus);   // 다음 Render에서 히어로 띠에 보임
    }

    // 알림 목록 다시 채우기 (행 수가 바뀌면 표가 맞춰 줄고 늘어남, 선택은 관리자가 SelectAlarm으로 되돌림)
    void GemFinderView::ShowAlarms(const std::vector<AlarmRow>& rows)
    {
        if (m_alarmCount != rows.size()) InvalidateLayout();   // 알림 수가 바뀌면 카드 높이도 바뀜
        m_alarmCount = rows.size();   // 카드 높이 계산 · 빈 안내에 씀
        m_hasOutOfRangeAlarm = std::ranges::any_of(rows, [](const AlarmRow& alarm) { return alarm.m_state == AlarmState::ALARM_OUT_OF_RANGE; });   // 표 아래 줄 문구 선택용
        m_alarmGrid.SetRowCount(rows.size());
        for (std::size_t row{}; row < rows.size(); ++row)
        {
            const AlarmRow& alarm{ rows[row] };
            m_alarmGrid.SetCellText(row, ALARM_COL_GEM, alarm.m_name);
            m_alarmGrid.SetCellText(row, ALARM_COL_TARGET, FormatAmount(alarm.m_targetPrice));
            m_alarmGrid.SetCellText(row, ALARM_COL_CURRENT, alarm.m_currentPrice.has_value() ? FormatAmount(*alarm.m_currentPrice) : std::wstring{ NOT_QUERIED_TEXT });
            m_alarmGrid.SetCellText(row, ALARM_COL_STATE, std::wstring{ GetStateText(alarm.m_state) });

            const UI::GridCellStyle style{ GetAlarmRowStyle(alarm.m_state) };
            for (std::size_t column{}; column < ALARM_HEADERS.size(); ++column) m_alarmGrid.SetCellStyle(row, column, style);
        }
    }

    std::optional<std::size_t> GemFinderView::GetSelectedAlarmIndex() const noexcept
    {
        return m_alarmGrid.GetSelectedRow();
    }

    void GemFinderView::SelectAlarm(std::optional<std::size_t> alarmIndex)
    {
        m_alarmGrid.SelectRow(alarmIndex);
    }

    std::optional<Models::GemSelection> GemFinderView::GetAlarmGem() const
    {
        const std::optional<std::size_t> index{ m_alarmGemBox.GetSelectedIndex() };
        if (!index.has_value() || *index >= m_gems.size()) return std::nullopt;
        return m_gems[*index];
    }

    void GemFinderView::SelectAlarmGem(const Models::GemSelection& gem)
    {
        if (const std::optional<std::size_t> index{ FindGemIndex(gem) }; index.has_value()) m_alarmGemBox.SetSelectedIndex(index);
    }

    std::int64_t GemFinderView::GetTargetPrice() const noexcept
    {
        const double value{ Core::NumberFormat::ParseNumber(m_targetPriceBox.GetText()) };
        if (!(value > 0.0)) return 0;
        if (value >= static_cast<double>(Core::APPConstants::MAX_TARGET_PRICE)) return Core::APPConstants::MAX_TARGET_PRICE;
        return static_cast<std::int64_t>(std::llround(value));
    }

    void GemFinderView::SetTargetPrice(std::int64_t targetPrice)
    {
        m_targetPriceBox.SetText(FormatAmount(std::clamp<std::int64_t>(targetPrice, 0, Core::APPConstants::MAX_TARGET_PRICE)));
    }

    std::optional<Models::GemSelection> GemFinderView::GetChartGem() const
    {
        const std::optional<std::size_t> index{ m_chartGemBox.GetSelectedIndex() };
        if (!index.has_value() || *index >= m_gems.size()) return std::nullopt;
        return m_gems[*index];
    }

    void GemFinderView::SelectChartGem(const Models::GemSelection& gem)
    {
        if (const std::optional<std::size_t> index{ FindGemIndex(gem) }; index.has_value()) m_chartGemBox.SetSelectedIndex(index);
        SyncRowSelection();   // 표에서도 같은 보석 행을 선택 상태로
    }

    void GemFinderView::SetChart(std::wstring title, std::vector<UI::ChartPoint> points)
    {
        m_chartTitle = std::move(title);       // 제목은 카드 머리말에 (그래프 안에는 두지 않음 → 그래프가 커짐)
        m_hasChartPoints = !points.empty();   // 기록이 없으면 제목 대신 안내로 씀
        m_chart.SetPoints(std::move(points));
        m_chart.SetVisible(m_hasChartPoints);  // 기록이 없으면 그래프를 숨김 (그래프 바탕이 안내 글자를 덮지 않게)
    }

    void GemFinderView::NotifyFilterChanged() const
    {
        if (const auto onFilterChanged{ m_onFilterChanged }) onFilterChanged();
    }

    // 그래프 보석과 같은 보석의 행을 표에서 선택 상태로 (거르기 · 정렬로 행 순서가 바뀌어도 따라감, 표에 없으면 선택 해제)
    void GemFinderView::SyncRowSelection()
    {
        const std::optional<Models::GemSelection> gem{ GetChartGem() };
        std::optional<std::size_t> selectedRow;
        if (gem.has_value())
        {
            if (const auto found{ std::ranges::find(m_rowGems, *gem) }; found != m_rowGems.end())
            {
                selectedRow = static_cast<std::size_t>(std::distance(m_rowGems.begin(), found));
            }
        }
        m_priceGrid.SelectRow(selectedRow);
    }

    std::optional<std::size_t> GemFinderView::FindGemIndex(const Models::GemSelection& gem) const
    {
        const auto found{ std::find(m_gems.begin(), m_gems.end(), gem) };
        if (found == m_gems.end()) return std::nullopt;
        return static_cast<std::size_t>(std::distance(m_gems.begin(), found));
    }
}
