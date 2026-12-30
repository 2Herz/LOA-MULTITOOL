module LostArkMultiTool.Views.ArkGemFinderView;

import std;
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Core.Input;
import LostArkMultiTool.Core.Platform;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Core.TextEncoding;
import LostArkMultiTool.Models.BoundGemData;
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
import LostArkMultiTool.Views.ViewCommon;   // 수량 칸 글자 (화면 공용)

namespace LostArkMultiTool::Views
{
    using namespace ArkGemFinderViewParts;   // 두 구현 파일이 함께 쓰는 모듈 내부 상수 · 함수 (.ixx에 선언)

    namespace
    {
        using FinderFormat::FormatAmount;       // 골드 금액 "12,345"
        using FinderFormat::FormatDiffSuffix;   // 직전 갱신 대비 " (▲123)"
        using FinderFormat::FormatPrice;        // 0 이하는 "-"
        using FinderFormat::FormatRate;         // "+3.2%"
        using FinderFormat::GetTrendColor;      // ▲ 빨강 / ▼ 파랑

        // ===== 시세 표 열 =====
        constexpr std::size_t COL_NAME{ 0 };
        constexpr std::size_t COL_KIND{ 1 };
        constexpr std::size_t COL_CURRENT{ 2 };
        constexpr std::size_t COL_YESTERDAY{ 3 };
        constexpr std::size_t COL_RECENT{ 4 };
        constexpr std::size_t COL_CHANGE{ 5 };
        constexpr std::size_t COL_TREND{ 6 };
        constexpr std::size_t COLUMN_COUNT{ 7 };
        constexpr std::array<std::wstring_view, COLUMN_COUNT> COLUMN_HEADERS{ L"젬", L"분류", L"현재 최저가", L"전일 평균가", L"최근 거래가", L"변동", L"추이" };
        // 열 너비 비율 (COLUMN_HEADERS 순서)
        constexpr std::array<float, COLUMN_COUNT> COLUMN_WEIGHTS{ NAME_COLUMN_WIDTH, KIND_COLUMN_WIDTH, CURRENT_COLUMN_WIDTH, PRICE_COLUMN_WIDTH, PRICE_COLUMN_WIDTH, CHANGE_COLUMN_WIDTH, TREND_COLUMN_WIDTH };

        // ===== 귀속 젬 계산기 표 열 (젬 | 등급마다 수량 · 단가 | 합계) =====
        constexpr std::size_t BOUND_COL_NAME{ 0 };
        constexpr std::size_t BOUND_COL_FIRST_GRADE{ 1 };
        constexpr std::size_t QUANTITY_OFFSET{ 0 };
        constexpr std::size_t UNIT_PRICE_OFFSET{ 1 };
        constexpr std::size_t BOUND_COL_VALUE{ BOUND_COL_FIRST_GRADE + Models::BoundGemData::GRADE_COUNT * COLUMNS_PER_GRADE };
        constexpr std::wstring_view QUANTITY_HEADER_FORMAT{ L"{} 수량" };
        constexpr std::wstring_view UNIT_PRICE_HEADER_FORMAT{ L"{} 단가" };
        constexpr std::wstring_view VALUE_HEADER{ L"합계(골드)" };
        constexpr std::wstring_view CHARACTER_TOTAL_ROW_TEXT{ L"★ 캐릭터 가치 ★" };
        constexpr std::wstring_view SELECTED_ROSTER_ROW_TEXT{ L"★ 원정대 전체 ★" };   // 원정대 전체를 골랐을 때 합계 행 이름
        constexpr std::wstring_view ROSTER_TOTAL_ROW_TEXT{ L"★ 원정대 총 가치 ★" };

        // ===== 원정대 동기화 · 캐릭터 선택 (귀속재료 계산기와 같은 글자) =====
        constexpr std::wstring_view NAME_PLACEHOLDER{ L"대표 캐릭터 이름" };
        constexpr std::wstring_view SYNC_TEXT{ L"원정대 동기화" };
        constexpr std::wstring_view SYNC_BUSY_TEXT{ L"동기화 중..." };

        // ===== 글자 =====
        constexpr std::wstring_view REFRESHING_TEXT{ L"조회 중..." };
        constexpr std::wstring_view INITIAL_STATUS_TEXT{ L"아직 조회하지 않았어요." };
        constexpr std::wstring_view SEARCH_PLACEHOLDER{ L"젬 이름 검색" };
        constexpr std::wstring_view CLEAR_TEXT{ L"✕" };
        constexpr std::wstring_view ALL_KIND_TEXT{ L"전체 분류" };
        constexpr std::wstring_view ORDER_KIND_TEXT{ L"질서" };
        constexpr std::wstring_view CHAOS_KIND_TEXT{ L"혼돈" };

        // 분류 · 정렬 목록 (번호 = 목록 순서)
        constexpr std::size_t KIND_ALL{ 0 };
        constexpr std::size_t KIND_ORDER{ 1 };
        constexpr std::size_t KIND_CHAOS{ 2 };
        constexpr std::size_t SORT_DEFAULT{ 0 };
        constexpr std::size_t SORT_PRICE_HIGH{ 1 };
        constexpr std::size_t SORT_PRICE_LOW{ 2 };
        constexpr std::size_t SORT_CHANGE{ 3 };

        // ===== 배치 (DIP) =====
        constexpr std::size_t MIN_TREND_POINTS{ 2 };    // 추이 선을 그리는 데 필요한 기록 수

        // ===== 그래프 =====
        constexpr std::wstring_view CHART_VALUE_SUFFIX{ L" 골드" };

        [[nodiscard]] std::size_t GetQuantityColumn(std::size_t gradeIndex) noexcept
        {
            return BOUND_COL_FIRST_GRADE + gradeIndex * COLUMNS_PER_GRADE + QUANTITY_OFFSET;
        }

        [[nodiscard]] std::size_t GetUnitPriceColumn(std::size_t gradeIndex) noexcept
        {
            return BOUND_COL_FIRST_GRADE + gradeIndex * COLUMNS_PER_GRADE + UNIT_PRICE_OFFSET;
        }

        // 귀속 젬 표 열: 젬 | 고급 수량 · 단가 | 희귀 수량 · 단가 | 영웅 수량 · 단가 | 합계
        [[nodiscard]] std::vector<UI::GridColumn> MakeBoundGemColumns()
        {
            std::vector<UI::GridColumn> columns{ UI::GridColumn{ std::wstring{ COLUMN_HEADERS[COL_NAME] }, BOUND_NAME_WIDTH, Core::TextAlign::LEADING } };   // 첫 열: 젬 이름
            for (const std::string_view gradeName : Models::BoundGemData::GRADE_NAMES)
            {
                const std::wstring grade{ Core::TextEncoding::UTF8ToWide(gradeName) };
                columns.push_back(UI::GridColumn{ std::format(QUANTITY_HEADER_FORMAT, grade), BOUND_CELL_WIDTH, Core::TextAlign::TRAILING });   // 이 등급의 수량 열
                columns.push_back(UI::GridColumn{ std::format(UNIT_PRICE_HEADER_FORMAT, grade), BOUND_CELL_WIDTH, Core::TextAlign::TRAILING });   // 이 등급의 단가 열
            }
            columns.push_back(UI::GridColumn{ std::wstring{ VALUE_HEADER }, BOUND_VALUE_WIDTH, Core::TextAlign::TRAILING });   // 마지막 열: 합계
            return columns;
        }

        [[nodiscard]] std::vector<UI::GridColumn> MakeColumns()
        {
            std::vector<UI::GridColumn> columns;
            columns.reserve(COLUMN_COUNT);
            for (std::size_t column{}; column < COLUMN_COUNT; ++column)
            {
                const bool isLeading{ column == COL_NAME || column == COL_KIND || column == COL_TREND };   // 이름 · 분류 · 추이 선은 왼쪽 정렬
                columns.push_back(UI::GridColumn{ std::wstring{ COLUMN_HEADERS[column] }, COLUMN_WEIGHTS[column],
                    isLeading ? Core::TextAlign::LEADING : Core::TextAlign::TRAILING });
            }
            return columns;
        }
    }

    ArkGemFinderView::ArkGemFinderView(Core::Platform& platform)
        : MarketFinderViewBase{ REFRESHING_TEXT }
        , m_searchBox{ m_host.Emplace<UI::TextBox>(platform, std::wstring{ SEARCH_PLACEHOLDER }) }
        , m_clearButton{ m_host.Emplace<UI::Button>(std::wstring{ CLEAR_TEXT }, UI::ButtonStyle::BUTTON_SECONDARY, nullptr) }
        , m_kindBox{ m_host.Emplace<UI::ComboBox>() }
        , m_sortBox{ m_host.Emplace<UI::ComboBox>() }
        , m_autoRefreshBox{ EmplaceAutoRefreshBox(std::format(AUTO_REFRESH_FORMAT, Core::APPConstants::AUTO_REFRESH_MINUTES)) }   // 바꾸면 매니저에 알림
        , m_refreshButton{ EmplaceRefreshButton() }                                                                              // 누르면 매니저에 알림
        , m_marketGrid{ m_host.Emplace<UI::Grid>(platform, MakeColumns(), 0) }
        , m_nameBox{ m_host.Emplace<UI::TextBox>(platform, std::wstring{ NAME_PLACEHOLDER }) }
        , m_syncButton{ m_host.Emplace<UI::Button>(std::wstring{ SYNC_TEXT }, UI::ButtonStyle::BUTTON_SECONDARY, nullptr) }
        , m_characterBox{ m_host.Emplace<UI::ComboBox>() }
        , m_boundGemGrid{ m_host.Emplace<UI::Grid>(platform, MakeBoundGemColumns(), BOUND_ROW_COUNT) }
        , m_chart{ m_host.Emplace<UI::LineChart>() }
        , m_priceChart{ m_host.Emplace<UI::LineChart>() }
        , m_statusText{ INITIAL_STATUS_TEXT }
    {
        // 그래프: 귀속재료 계산기와 같은 골드 곡선 + 말풍선 "N 골드" + 직전 기록 대비
        m_chart.SetSeriesColor(Theme::CHART_LINE_COLOR);
        m_chart.SetValueSuffix(std::wstring{ CHART_VALUE_SUFFIX });
        m_chart.SetChangeShown(true);

        // 시세 기록 그래프: 젬 색(보라) 곡선 + 말풍선 "N 골드" (보석 검색기 그래프와 같은 형식)
        m_priceChart.SetSeriesColor(Theme::GEM_CHART_LINE_COLOR);
        m_priceChart.SetValueSuffix(std::wstring{ CHART_VALUE_SUFFIX });
        m_chart.SetVisible(false);        // 기록이 들어오기 전에는 안내 문구만
        m_priceChart.SetVisible(false);   // 시세 기록도 마찬가지

        // 검색어가 바뀔 때마다 표에 바로 반영
        m_searchBox.SetOnCard(false);   // 카드 밖 입력 줄 색
        m_searchBox.SetOnTextChanged([this] { ApplyFilter(); });
        m_clearButton.SetOnClick([this] { ClearSearch(); });

        // 분류 · 정렬 목록 (처음은 전체 분류 · 기본 순서)
        m_kindBox.SetOnCard(false);     // 카드 밖 입력 줄 색
        m_kindBox.SetItems({ std::wstring{ ALL_KIND_TEXT }, std::wstring{ ORDER_KIND_TEXT }, std::wstring{ CHAOS_KIND_TEXT } });
        m_kindBox.SetSelectedIndex(KIND_ALL);
        m_kindBox.SetOnSelectionChanged([this] { ApplyFilter(); });
        m_sortBox.SetOnCard(false);     // 카드 밖 입력 줄 색
        m_sortBox.SetItems({ L"기본 정렬", L"가격 높은 순", L"가격 낮은 순", L"등락 순" });
        m_sortBox.SetSelectedIndex(SORT_DEFAULT);
        m_sortBox.SetOnSelectionChanged([this] { ApplyFilter(); });

        // 원정대 동기화: 버튼 · 이름 칸 Enter (이름 해석 · 요청은 매니저가)
        m_nameBox.SetOnSubmit([this]
        {
            if (const auto onSyncRoster{ m_onSyncRoster }) onSyncRoster(m_nameBox.GetText());
        });
        m_syncButton.SetOnClick([this]
        {
            if (const auto onSyncRoster{ m_onSyncRoster }) onSyncRoster(m_nameBox.GetText());
        });
        m_characterBox.SetOnSelectionChanged([this]
        {
            m_boundGemGrid.CommitEdit();   // 입력 중이던 수량은 바꾸기 전 캐릭터에 반영
            if (const auto onCharacterSelected{ m_onCharacterSelected }) onCharacterSelected();
        });

        // 시세 표: 읽기 전용, 행 단위 선택 (행을 고르면 그 젬의 그래프)
        m_marketGrid.SetSelectionMode(UI::GridSelectionMode::SELECT_ROW);
        m_marketGrid.SetRowHeight(PageLayout::GRID_ROW_HEIGHT);
        m_marketGrid.SetSelectionAlwaysVisible(true);   // 그래프가 가리키는 행을 계속 표시
        m_marketGrid.SetOnSelectionChanged([this] { HandlePriceRowSelected(); });

        InitializeBoundGemGrid();
    }

    ArkGemFinderView::~ArkGemFinderView() = default;

    void ArkGemFinderView::SetOnQuantityEdited(std::function<void(std::size_t gemIndex, std::size_t gradeIndex, const std::wstring& text)> onQuantityEdited)
    {
        m_onQuantityEdited = std::move(onQuantityEdited);
    }

    void ArkGemFinderView::SetOnSyncRoster(std::function<void(const std::wstring& mainCharacterName)> onSyncRoster)
    {
        m_onSyncRoster = std::move(onSyncRoster);
    }

    void ArkGemFinderView::SetOnCharacterSelected(std::function<void()> onCharacterSelected)
    {
        m_onCharacterSelected = std::move(onCharacterSelected);
    }

    void ArkGemFinderView::SetOnPriceRowSelected(std::function<void(bool isOrder, std::size_t row)> onPriceRowSelected)
    {
        m_onPriceRowSelected = std::move(onPriceRowSelected);
    }

    // 표에서 고른 행의 젬을 기억하고 매니저에 알림
    void ArkGemFinderView::HandlePriceRowSelected()
    {
        const std::optional<std::size_t> row{ m_marketGrid.GetSelectedRow() };
        if (!row.has_value() || *row >= m_shownEntries.size()) return;   // 선택이 풀린 경우는 알리지 않음 (경계 검사)

        const Entry& entry{ *m_shownEntries[*row] };
        m_selectedGem = std::pair{ entry.m_isOrder, entry.m_kindIndex };
        if (const auto onPriceRowSelected{ m_onPriceRowSelected }) onPriceRowSelected(entry.m_isOrder, entry.m_kindIndex);
    }

    // 기억해 둔 젬이 지금 표에 보이면 그 행을 선택 (걸러 내서 안 보이면 선택 없음, 기억은 유지)
    void ArkGemFinderView::ReselectRow()
    {
        std::optional<std::size_t> visibleRow;
        if (m_selectedGem.has_value())
        {
            for (std::size_t row{}; row < m_shownEntries.size(); ++row)
            {
                if (m_shownEntries[row]->m_isOrder == m_selectedGem->first && m_shownEntries[row]->m_kindIndex == m_selectedGem->second)
                {
                    visibleRow = row;
                    break;
                }
            }
        }
        m_marketGrid.SelectRow(visibleRow);
    }

    // 매니저가 질서 쪽 선택을 알려 줌 (값이 없으면 질서 젬 선택이었을 때만 해제)
    void ArkGemFinderView::SelectOrderRow(std::optional<std::size_t> row)
    {
        if (row.has_value()) m_selectedGem = std::pair{ true, *row };
        else if (m_selectedGem.has_value() && m_selectedGem->first) m_selectedGem.reset();
        ReselectRow();
    }

    void ArkGemFinderView::SelectChaosRow(std::optional<std::size_t> row)
    {
        if (row.has_value()) m_selectedGem = std::pair{ false, *row };
        else if (m_selectedGem.has_value() && !m_selectedGem->first) m_selectedGem.reset();
        ReselectRow();
    }

    void ArkGemFinderView::SetPriceChart(std::wstring title, std::vector<UI::ChartPoint> points)
    {
        m_priceChartText = std::move(title);         // 카드 제목 (기록이 없으면 안내 문구)
        m_hasPricePoints = !points.empty();          // 그릴 기록이 있는지
        m_priceChart.SetVisible(m_hasPricePoints);   // 없으면 그래프를 숨기고 안내 문구를 그림
        m_priceChart.SetPoints(std::move(points));
    }

    void ArkGemFinderView::SetCharacterItems(std::vector<std::wstring> items, std::optional<std::size_t> selectedIndex)
    {
        m_characterBox.SetItems(std::move(items));
        m_characterBox.SetSelectedIndex(selectedIndex);
    }

    std::optional<std::size_t> ArkGemFinderView::GetSelectedCharacterIndex() const noexcept
    {
        return m_characterBox.GetSelectedIndex();
    }

    void ArkGemFinderView::SetSyncBusy(bool isBusy)
    {
        m_syncButton.SetEnabled(!isBusy);
        m_syncButton.SetText(std::wstring{ isBusy ? SYNC_BUSY_TEXT : SYNC_TEXT });
    }

    // 수량 칸 편집 가능 여부 + 합계 행 이름 (캐릭터 = ★ 캐릭터 가치 ★ / 원정대 전체 = ★ 원정대 전체 ★)
    void ArkGemFinderView::SetQuantityEditable(bool isEditable)
    {
        if (!isEditable) m_boundGemGrid.CommitEdit();
        m_isQuantityEditable = isEditable;

        for (std::size_t row{}; row < Models::BoundGemData::GEM_COUNT; ++row)
        {
            for (std::size_t gradeIndex{}; gradeIndex < Models::BoundGemData::GRADE_COUNT; ++gradeIndex)
            {
                m_boundGemGrid.SetCellEditable(row, GetQuantityColumn(gradeIndex), isEditable);
            }
        }
        m_boundGemGrid.SetCellText(TOTAL_ROW, BOUND_COL_NAME, std::wstring{ isEditable ? CHARACTER_TOTAL_ROW_TEXT : SELECTED_ROSTER_ROW_TEXT });
    }

    void ArkGemFinderView::CommitEdit()
    {
        m_boundGemGrid.CommitEdit();
    }

    void ArkGemFinderView::SetStatusText(std::wstring text)
    {
        m_statusText = std::move(text);
    }

    void ArkGemFinderView::SetUpdatedText(std::wstring text)   // 마지막 갱신 시각을 KPI에 반영
    {
        m_updatedText = std::move(text);   // KPI "마지막 갱신"
    }

    void ArkGemFinderView::ShowKindTotals(const BoundGemKindTotal& order, const BoundGemKindTotal& chaos)   // 원정대 질서 · 혼돈 합계를 KPI에 반영
    {
        m_orderTotal = order;   // 질서 합
        m_chaosTotal = chaos;   // 혼돈 합
    }

    void ArkGemFinderView::ShowOrder(const std::vector<ArkGemRow>& rows)
    {
        m_orderEntries.clear();
        for (std::size_t index{}; index < rows.size(); ++index) m_orderEntries.push_back(Entry{ true, index, rows[index] });
        RefreshStats();   // 질서 시세가 바뀌었으니 평균 · 최고가 다시 계산
        ApplyFilter();
    }

    void ArkGemFinderView::ShowChaos(const std::vector<ArkGemRow>& rows)
    {
        m_chaosEntries.clear();
        for (std::size_t index{}; index < rows.size(); ++index) m_chaosEntries.push_back(Entry{ false, index, rows[index] });
        RefreshStats();   // 혼돈 시세가 바뀌었으니 평균 · 최고가 다시 계산
        ApplyFilter();
    }

    // 검색어 · 분류에 맞는 젬만 모아 정렬 → 표 채우기 (정렬을 고르지 않으면 서비스가 정한 순서 그대로)
    void ArkGemFinderView::ApplyFilter()
    {
        const std::wstring& keyword{ m_searchBox.GetText() };
        const std::size_t kind{ m_kindBox.GetSelectedIndex().value_or(KIND_ALL) };
        const std::size_t sort{ m_sortBox.GetSelectedIndex().value_or(SORT_DEFAULT) };

        std::vector<const Entry*> shown;
        for (const std::vector<Entry>* group : { &m_orderEntries, &m_chaosEntries })
        {
            for (const Entry& entry : *group)
            {
                if (kind == KIND_ORDER && !entry.m_isOrder) continue;   // 질서만
                if (kind == KIND_CHAOS && entry.m_isOrder) continue;    // 혼돈만
                if (!keyword.empty() && entry.m_row.m_name.find(keyword) == std::wstring::npos) continue;   // 검색어 포함
                shown.push_back(&entry);
            }
        }

        // 정렬: 가격 · 변동률이 없는 젬은 항상 맨 아래
        if (sort == SORT_PRICE_HIGH || sort == SORT_PRICE_LOW)
        {
            const bool isHigh{ sort == SORT_PRICE_HIGH };
            std::ranges::stable_sort(shown, [isHigh](const Entry* left, const Entry* right)
            {
                const double leftPrice{ left->m_row.m_currentMinPrice };
                const double rightPrice{ right->m_row.m_currentMinPrice };
                if ((leftPrice > 0.0) != (rightPrice > 0.0)) return leftPrice > 0.0;   // 시세 있는 쪽이 먼저
                return isHigh ? leftPrice > rightPrice : leftPrice < rightPrice;
            });
        }
        else if (sort == SORT_CHANGE)
        {
            std::ranges::stable_sort(shown, [](const Entry* left, const Entry* right)
            {
                const bool hasLeft{ left->m_row.m_dayChangeRate.has_value() };
                const bool hasRight{ right->m_row.m_dayChangeRate.has_value() };
                if (hasLeft != hasRight) return hasLeft;   // 변동률 있는 쪽이 먼저
                return hasLeft && *left->m_row.m_dayChangeRate > *right->m_row.m_dayChangeRate;   // 많이 오른 순
            });
        }

        m_shownEntries = std::move(shown);
        FillGrid(m_shownEntries);
        ReselectRow();         // 고른 젬이 아직 보이면 그 행 선택 유지
        InvalidateLayout();    // 행 수가 바뀌면 시세 카드 높이 · 안내 자리를 다시 계산
    }

    // 검색어를 한 번에 지우고 입력칸으로 포커스
    void ArkGemFinderView::ClearSearch()
    {
        m_searchBox.SetText(std::wstring{});
        ApplyFilter();
        m_host.SetFocus(&m_searchBox);
    }

    // 표 다시 채우기 (이름 = 등급색, 분류 = 칩, 현재 최저가 = 등락색 + ▲▼, 변동 = 전일 평균가 대비 변동률, 추이 = 일별 최저가 선)
    void ArkGemFinderView::FillGrid(const std::vector<const Entry*>& entries)
    {
        const UI::GridCellStyle normalStyle{ Theme::CELL_BACK_COLOR, Theme::TEXT_COLOR };
        const UI::GridCellStyle mutedStyle{ Theme::CELL_BACK_COLOR, Theme::MUTED_TEXT_COLOR };

        m_marketGrid.SetRowCount(entries.size());
        for (std::size_t row{}; row < entries.size(); ++row)
        {
            const Entry& entry{ *entries[row] };
            const ArkGemRow& gem{ entry.m_row };

            m_marketGrid.SetCellText(row, COL_NAME, gem.m_name);
            m_marketGrid.SetCellStyle(row, COL_NAME, UI::GridCellStyle{ Theme::CELL_BACK_COLOR, Theme::GetGradeColor(gem.m_gradeName), Core::FontWeight::BOLD });

            // 분류 칩
            m_marketGrid.SetCellText(row, COL_KIND, std::wstring{ entry.m_isOrder ? ORDER_KIND_TEXT : CHAOS_KIND_TEXT });
            m_marketGrid.SetCellStyle(row, COL_KIND, UI::GridCellStyle{ Theme::CELL_BACK_COLOR, Theme::MUTED_TEXT_COLOR, Core::FontWeight::NORMAL,
                UI::GridDecoration::DECORATION_CHIP, std::wstring{}, Theme::ACCENT_COLOR });

            // 현재 최저가 + 직전 갱신 대비 등락 (0으로 반올림되면 표시하지 않음)
            std::wstring currentText{ FormatPrice(gem.m_currentMinPrice) };
            const std::int64_t diff{ gem.m_diff.has_value() ? std::llround(*gem.m_diff) : 0 };
            currentText += FormatDiffSuffix(diff);   // " (▲123)" / " (▼45)" / 변화 없으면 없음
            m_marketGrid.SetCellText(row, COL_CURRENT, std::move(currentText));
            m_marketGrid.SetCellStyle(row, COL_CURRENT, gem.m_currentMinPrice > 0.0
                ? UI::GridCellStyle{ Theme::CELL_BACK_COLOR, GetTrendColor(static_cast<double>(diff)), Core::FontWeight::BOLD } : mutedStyle);

            m_marketGrid.SetCellText(row, COL_YESTERDAY, FormatPrice(gem.m_yesterdayAvgPrice));
            m_marketGrid.SetCellStyle(row, COL_YESTERDAY, gem.m_yesterdayAvgPrice > 0.0 ? normalStyle : mutedStyle);
            m_marketGrid.SetCellText(row, COL_RECENT, FormatPrice(gem.m_recentPrice));
            m_marketGrid.SetCellStyle(row, COL_RECENT, gem.m_recentPrice > 0.0 ? normalStyle : mutedStyle);

            // 변동률 (빨강 상승 / 파랑 하락)
            if (gem.m_dayChangeRate.has_value())
            {
                m_marketGrid.SetCellText(row, COL_CHANGE, FormatRate(*gem.m_dayChangeRate));
                m_marketGrid.SetCellStyle(row, COL_CHANGE, UI::GridCellStyle{ Theme::CELL_BACK_COLOR, GetTrendColor(*gem.m_dayChangeRate) });
            }
            else
            {
                m_marketGrid.SetCellText(row, COL_CHANGE, std::wstring{ EMPTY_TEXT });
                m_marketGrid.SetCellStyle(row, COL_CHANGE, mutedStyle);
            }

            // 추이: 기록이 2일 이상 쌓였을 때만 선을 그림
            m_marketGrid.SetCellText(row, COL_TREND, std::wstring{});
            m_marketGrid.SetCellStyle(row, COL_TREND, normalStyle);
            if (gem.m_trend.size() >= MIN_TREND_POINTS) m_marketGrid.SetCellSparkline(row, COL_TREND, gem.m_trend);
        }
    }

    // 귀속 젬 표 첫 모양: 젬 이름 (구분 열) · 수량 칸 편집 가능 · 합계 행 2개 강조
    void ArkGemFinderView::InitializeBoundGemGrid()
    {
        m_boundGemGrid.SetRowHeight(Theme::GRID_ROW_HEIGHT_COMPACT);   // 8행이 한눈에 들어오게 낮은 행
        for (std::size_t row{}; row < BOUND_ROW_COUNT; ++row)
        {
            const bool isTotal{ row >= TOTAL_ROW };
            const UI::GridCellStyle labelStyle{ isTotal ? Theme::HIGHLIGHT_BACK_COLOR : Theme::LABEL_BACK_COLOR,
                isTotal ? Theme::HIGHLIGHT_TEXT_COLOR : Theme::HEADER_TEXT_COLOR, Core::FontWeight::BOLD };
            std::wstring label;
            if (row == TOTAL_ROW) label = CHARACTER_TOTAL_ROW_TEXT;
            else if (row == ROSTER_TOTAL_ROW) label = ROSTER_TOTAL_ROW_TEXT;
            else label = Core::TextEncoding::UTF8ToWide(Models::BoundGemData::GEM_NAMES[row]);
            m_boundGemGrid.SetCellText(row, BOUND_COL_NAME, std::move(label));
            m_boundGemGrid.SetCellStyle(row, BOUND_COL_NAME, labelStyle);

            if (isTotal) continue;
            for (std::size_t gradeIndex{}; gradeIndex < Models::BoundGemData::GRADE_COUNT; ++gradeIndex)
            {
                m_boundGemGrid.SetCellEditable(row, GetQuantityColumn(gradeIndex), true);
            }
        }

        // 숫자 칸: IME 끔, 확정하면 젬 · 등급 번호로 바꿔서 매니저에 알림 (단가 · 합계 · 합계 행은 편집 불가)
        m_boundGemGrid.SetEditInput(false, ViewCommon::IsIntegerCharacter);
        m_boundGemGrid.SetOnCellEdited([this](std::size_t row, std::size_t column, const std::wstring& text)
        {
            if (row >= Models::BoundGemData::GEM_COUNT || column < BOUND_COL_FIRST_GRADE || column >= BOUND_COL_VALUE) return;
            if ((column - BOUND_COL_FIRST_GRADE) % COLUMNS_PER_GRADE != QUANTITY_OFFSET) return;

            const std::size_t gradeIndex{ (column - BOUND_COL_FIRST_GRADE) / COLUMNS_PER_GRADE };
            if (const auto onQuantityEdited{ m_onQuantityEdited }) onQuantityEdited(row, gradeIndex, text);
        });
    }

    // 수량 · 단가 · 합계 채우기 + 맨 아래 합계 행 (등급별 수량 합 · 총 가치)
    void ArkGemFinderView::ShowBoundGems(const std::vector<BoundGemRow>& rows)
    {
        // 고칠 수 있는 수량 칸은 입력칸 색, 원정대 전체(읽기 전용)면 읽기 전용 색
        const UI::GridCellStyle quantityStyle{ m_isQuantityEditable ? Theme::INPUT_BACK_COLOR : Theme::READONLY_BACK_COLOR, Theme::TEXT_COLOR };
        const UI::GridCellStyle priceStyle{ Theme::READONLY_BACK_COLOR, Theme::MUTED_TEXT_COLOR };
        const UI::GridCellStyle valueStyle{ Theme::TOTAL_BACK_COLOR, Theme::TOTAL_TEXT_COLOR, Core::FontWeight::BOLD };
        const UI::GridCellStyle totalStyle{ Theme::HIGHLIGHT_BACK_COLOR, Theme::HIGHLIGHT_TEXT_COLOR, Core::FontWeight::BOLD };

        std::array<int, Models::BoundGemData::GRADE_COUNT> gradeTotals{};
        double totalValue{};
        const std::size_t rowCount{ std::min(rows.size(), Models::BoundGemData::GEM_COUNT) };
        for (std::size_t row{}; row < rowCount; ++row)
        {
            const BoundGemRow& gem{ rows[row] };
            for (std::size_t gradeIndex{}; gradeIndex < Models::BoundGemData::GRADE_COUNT; ++gradeIndex)
            {
                const int quantity{ gem.m_quantities[gradeIndex] };
                gradeTotals[gradeIndex] += quantity;
                m_boundGemGrid.SetCellText(row, GetQuantityColumn(gradeIndex), FormatAmount(static_cast<double>(quantity)));
                m_boundGemGrid.SetCellStyle(row, GetQuantityColumn(gradeIndex), quantityStyle);
                m_boundGemGrid.SetCellText(row, GetUnitPriceColumn(gradeIndex), FormatPrice(gem.m_unitPrices[gradeIndex]));
                m_boundGemGrid.SetCellStyle(row, GetUnitPriceColumn(gradeIndex), priceStyle);
            }
            totalValue += gem.m_value;
            m_boundGemGrid.SetCellText(row, BOUND_COL_VALUE, FormatAmount(gem.m_value));
            m_boundGemGrid.SetCellStyle(row, BOUND_COL_VALUE, valueStyle);
        }

        // 합계 행 (단가 칸은 비움)
        for (std::size_t gradeIndex{}; gradeIndex < Models::BoundGemData::GRADE_COUNT; ++gradeIndex)
        {
            m_boundGemGrid.SetCellText(TOTAL_ROW, GetQuantityColumn(gradeIndex), FormatAmount(static_cast<double>(gradeTotals[gradeIndex])));
            m_boundGemGrid.SetCellStyle(TOTAL_ROW, GetQuantityColumn(gradeIndex), totalStyle);
            m_boundGemGrid.SetCellText(TOTAL_ROW, GetUnitPriceColumn(gradeIndex), std::wstring{});
            m_boundGemGrid.SetCellStyle(TOTAL_ROW, GetUnitPriceColumn(gradeIndex), totalStyle);
        }
        m_boundGemGrid.SetCellText(TOTAL_ROW, BOUND_COL_VALUE, FormatAmount(totalValue));
        m_boundGemGrid.SetCellStyle(TOTAL_ROW, BOUND_COL_VALUE, totalStyle);
    }

    void ArkGemFinderView::SetChart(std::wstring title, std::vector<UI::ChartPoint> points)
    {
        m_chartText = std::move(title);         // 카드 제목 (기록이 없으면 안내 문구)
        m_hasChartPoints = !points.empty();     // 그릴 기록이 있는지
        m_chart.SetVisible(m_hasChartPoints);   // 없으면 그래프를 숨기고 안내 문구를 그림
        m_chart.SetPoints(std::move(points));
    }

    // ★ 원정대 총 가치 ★ 행 (단가 칸은 비움)
    void ArkGemFinderView::ShowRosterTotal(const std::array<int, Models::BoundGemData::GRADE_COUNT>& quantities, double value)
    {
        const UI::GridCellStyle totalStyle{ Theme::HIGHLIGHT_BACK_COLOR, Theme::HIGHLIGHT_TEXT_COLOR, Core::FontWeight::BOLD };
        for (std::size_t gradeIndex{}; gradeIndex < Models::BoundGemData::GRADE_COUNT; ++gradeIndex)
        {
            m_boundGemGrid.SetCellText(ROSTER_TOTAL_ROW, GetQuantityColumn(gradeIndex), FormatAmount(static_cast<double>(quantities[gradeIndex])));
            m_boundGemGrid.SetCellStyle(ROSTER_TOTAL_ROW, GetQuantityColumn(gradeIndex), totalStyle);
            m_boundGemGrid.SetCellText(ROSTER_TOTAL_ROW, GetUnitPriceColumn(gradeIndex), std::wstring{});
            m_boundGemGrid.SetCellStyle(ROSTER_TOTAL_ROW, GetUnitPriceColumn(gradeIndex), totalStyle);
        }
        m_rosterValue = value;   // 히어로에도 보여 줌
        m_boundGemGrid.SetCellText(ROSTER_TOTAL_ROW, BOUND_COL_VALUE, FormatAmount(value));
        m_boundGemGrid.SetCellStyle(ROSTER_TOTAL_ROW, BOUND_COL_VALUE, totalStyle);
    }

    // KPI · 요약 값 (전체 시세 기준, 검색 · 분류와 상관없음)
    void ArkGemFinderView::RefreshStats()
    {
        m_averageRate.reset();   // 변동률 평균
        m_topName.clear();       // 가장 비싼 젬 이름
        m_topPrice = 0.0;        // 가장 비싼 젬 가격
        m_topRate.reset();       // 가장 비싼 젬 변동률

        double rateSum{};          // 변동률 합
        std::size_t rateCount{};   // 변동률이 있는 종류 수
        for (const std::vector<Entry>* group : { &m_orderEntries, &m_chaosEntries })
        {
            for (const Entry& entry : *group)
            {
                const ArkGemRow& gem{ entry.m_row };
                if (gem.m_dayChangeRate.has_value())
                {
                    rateSum += *gem.m_dayChangeRate;   // 평균을 내려고 변동률을 더함
                    ++rateCount;
                }
                if (gem.m_currentMinPrice > m_topPrice)   // 매물이 있는 젬 중 가장 비싼 젬
                {
                    m_topPrice = gem.m_currentMinPrice;   // 지금까지 가장 비싼 가격
                    m_topName = gem.m_name;   // 그 젬 이름
                    m_topRate = gem.m_dayChangeRate;   // 그 젬 변동률 (히어로 설명용)
                }
            }
        }
        if (rateCount > 0) m_averageRate = rateSum / static_cast<double>(rateCount);   // 변동률이 하나도 없으면 평균도 없음 ("-" 표시)
    }
}
