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

namespace LostArkMultiTool::Views
{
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
        // 열마다 가장 긴 글자 + 칸 여백 20이 들어가는 너비 (DIP, 남는 너비는 이 비율로 나눔)
        constexpr float NAME_COLUMN_WIDTH{ 130.0f };      // "혼돈의 젬 : 왜곡" 102
        constexpr float KIND_COLUMN_WIDTH{ 72.0f };       // 칩 "질서" 26 + 16
        constexpr float CURRENT_COLUMN_WIDTH{ 150.0f };   // "999,999 (▲99,999)" 126
        constexpr float PRICE_COLUMN_WIDTH{ 92.0f };      // 머리글 "전일 평균가" 70
        constexpr float CHANGE_COLUMN_WIDTH{ 78.0f };     // "+199.9%" 56
        constexpr float TREND_COLUMN_WIDTH{ 84.0f };      // 추이 선 64
        // 열 너비 비율 (COLUMN_HEADERS 순서)
        constexpr std::array<float, COLUMN_COUNT> COLUMN_WEIGHTS{ NAME_COLUMN_WIDTH, KIND_COLUMN_WIDTH, CURRENT_COLUMN_WIDTH, PRICE_COLUMN_WIDTH, PRICE_COLUMN_WIDTH, CHANGE_COLUMN_WIDTH, TREND_COLUMN_WIDTH };

        // ===== 귀속 젬 계산기 표 열 (젬 | 등급마다 수량 · 단가 | 합계) =====
        constexpr std::size_t BOUND_COL_NAME{ 0 };
        constexpr std::size_t BOUND_COL_FIRST_GRADE{ 1 };
        constexpr std::size_t COLUMNS_PER_GRADE{ 2 };      // 수량 · 단가
        constexpr std::size_t QUANTITY_OFFSET{ 0 };
        constexpr std::size_t UNIT_PRICE_OFFSET{ 1 };
        constexpr std::size_t BOUND_COL_VALUE{ BOUND_COL_FIRST_GRADE + Models::BoundGemData::GRADE_COUNT * COLUMNS_PER_GRADE };
        constexpr std::size_t TOTAL_ROW{ Models::BoundGemData::GEM_COUNT };   // 고른 대상(캐릭터 · 원정대 전체)의 합계
        constexpr std::size_t ROSTER_TOTAL_ROW{ TOTAL_ROW + 1 };                // 원정대 전체 합계 (항상 표시)
        constexpr std::size_t BOUND_ROW_COUNT{ ROSTER_TOTAL_ROW + 1 };          // 젬 6행 + 합계 행 2개
        constexpr float BOUND_NAME_WIDTH{ 154.0f };    // "★ 원정대 총 가치 ★" 132 + 칸 여백 20
        constexpr float BOUND_CELL_WIDTH{ 78.0f };     // 머리글 "영웅 수량" 57 + 20
        constexpr float BOUND_VALUE_WIDTH{ 94.0f };    // "99,999,999" 73 + 20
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
        constexpr std::wstring_view AUTO_REFRESH_FORMAT{ L"{}분마다 자동 갱신" };
        constexpr std::wstring_view INITIAL_STATUS_TEXT{ L"아직 조회하지 않았어요." };
        constexpr std::wstring_view SEARCH_PLACEHOLDER{ L"젬 이름 검색" };
        constexpr std::wstring_view CLEAR_TEXT{ L"✕" };
        constexpr std::wstring_view ALL_KIND_TEXT{ L"전체 분류" };
        constexpr std::wstring_view ORDER_KIND_TEXT{ L"질서" };
        constexpr std::wstring_view CHAOS_KIND_TEXT{ L"혼돈" };
        constexpr std::wstring_view EMPTY_TEXT{ L"-" };
        constexpr std::wstring_view MARKET_TITLE{ L"질서 · 혼돈의 젬 최저가" };
        constexpr std::wstring_view SEARCH_LABEL{ L"젬 찾기" };   // 입력칸 이름
        constexpr std::wstring_view KIND_LABEL{ L"분류" };   // 분류 목록 상자 이름
        constexpr std::wstring_view SORT_LABEL{ L"정렬" };   // 정렬 목록 상자 이름
        constexpr std::wstring_view FOOTER_COUNT_FORMAT{ L"총 {}개의 검색 결과" };
        constexpr std::wstring_view FOOTER_RIGHT_TEXT{ L"최저가 등락은 직전 갱신 대비 · 변동률은 전일 평균가 대비" };   // 표 아래 줄 오른쪽: ▲▼ · 변동률의 비교 기준
        constexpr std::wstring_view EMPTY_NO_DATA_TITLE{ L"아직 불러온 시세가 없어요" };
        constexpr std::wstring_view EMPTY_NO_DATA_HINT{ L"[시세 갱신]을 눌러 거래소 시세를 불러와 보세요." };
        constexpr std::wstring_view EMPTY_NO_MATCH_TITLE{ L"조건에 맞는 젬이 없어요" };
        constexpr std::wstring_view EMPTY_NO_MATCH_HINT{ L"검색어를 줄이거나 ✕로 지우고, 분류를 \"전체 분류\"로 바꿔 보세요." };
        constexpr std::wstring_view CALCULATOR_TITLE{ L"귀속 젬 계산기" };
        constexpr std::wstring_view CALCULATOR_RIGHT_TEXT{ L"단가: 세 시세 중 가장 낮은 값" };
        constexpr std::wstring_view PRICE_CHART_CARD_TITLE{ L"시세 기록 (일별 최저가)" };
        constexpr std::wstring_view CHART_CARD_TITLE{ L"원정대 귀속 젬 가치 그래프" };

        // 분류 · 정렬 목록 (번호 = 목록 순서)
        constexpr std::size_t KIND_ALL{ 0 };
        constexpr std::size_t KIND_ORDER{ 1 };
        constexpr std::size_t KIND_CHAOS{ 2 };
        constexpr std::size_t SORT_DEFAULT{ 0 };
        constexpr std::size_t SORT_PRICE_HIGH{ 1 };
        constexpr std::size_t SORT_PRICE_LOW{ 2 };
        constexpr std::size_t SORT_CHANGE{ 3 };

        // ===== 히어로 · KPI · 요약 =====
        constexpr std::wstring_view PRICE_FORMAT{ L"{} G" };                    // 금액
        constexpr std::wstring_view HERO_ROSTER_LABEL{ L"원정대 귀속 젬 가치" };   // 히어로 이름 (귀속 젬 수량과 단가가 있을 때)
        constexpr std::wstring_view HERO_ROSTER_SUB_FORMAT{ L"귀속 젬 {}개" };   // 히어로 설명: 원정대 전체 보유 수량
        constexpr std::wstring_view HERO_TOP_LABEL_FORMAT{ L"가장 비싼 젬 · {}" };   // 귀속 젬이 없을 때
        constexpr std::wstring_view HERO_RATE_FORMAT{ L"전일 평균가 대비 {}" };  // "+3.2%"
        constexpr std::wstring_view HERO_NO_RATE{ L"전일 평균가 정보가 없어요" };   // 가장 비싼 젬의 변동률을 계산할 수 없을 때
        constexpr std::wstring_view HERO_EMPTY_VALUE{ L"아직 조회 전" };   // 한 번도 조회하지 않았을 때 값
        constexpr std::wstring_view HERO_EMPTY_SUB{ L"[시세 갱신]을 누르면 채워져요" };   // 조회 전 히어로 설명: 다음에 할 일
        constexpr std::wstring_view HERO_NO_LISTING{ L"매물 없음" };   // 조회했지만 팔고 있는 젬이 없을 때 값
        constexpr std::wstring_view KPI_ORDER_LABEL{ L"질서 합" };   // KPI 1칸: 원정대 질서 젬 가치
        constexpr std::wstring_view KPI_CHAOS_LABEL{ L"혼돈 합" };   // KPI 2칸: 원정대 혼돈 젬 가치
        constexpr std::wstring_view KPI_QUANTITY_FORMAT{ L"귀속 {}개" };   // 질서 · 혼돈 합 아래 보유 수량
        constexpr std::wstring_view KPI_TOP_LABEL{ L"가장 비싼 젬" };   // KPI 3칸 이름
        constexpr std::wstring_view KPI_TIME_LABEL{ L"마지막 갱신" };   // KPI 4칸 이름
        constexpr std::wstring_view AUTO_OFF_TEXT{ L"자동 갱신 꺼짐" };
        constexpr std::wstring_view SUMMARY_TITLE{ L"요약" };   // 요약 카드 제목
        constexpr std::wstring_view SUMMARY_COUNT_LABEL{ L"조회 종류" };   // 요약 1줄 이름
        constexpr std::wstring_view SUMMARY_COUNT_FORMAT{ L"{}종 (질서 {} · 혼돈 {})" };   // 전체 · 질서 · 혼돈 종류 수
        constexpr std::wstring_view SUMMARY_AVERAGE_LABEL{ L"평균 전일 대비" };   // 요약 2줄: 변동률 평균 이름
        constexpr std::size_t SUMMARY_ROW_COUNT{ 2 };   // 요약 카드 줄 수

        // ===== 배치 (DIP) =====
        constexpr float CLEAR_BUTTON_WIDTH{ 38.0f };    // ✕ 버튼 (검색칸 오른쪽에 붙임)
        constexpr float CLEAR_BUTTON_GAP{ 6.0f };       // 검색칸 · ✕ 사이
        constexpr std::size_t MIN_TREND_POINTS{ 2 };    // 추이 선을 그리는 데 필요한 기록 수
        constexpr float CARD_INSETS{ PageLayout::GRID_CARD_INSET + PageLayout::GRID_CARD_INSET };   // 표 좌우 카드 여백
        constexpr float MARKET_CARD_MIN_WIDTH{ NAME_COLUMN_WIDTH + KIND_COLUMN_WIDTH + CURRENT_COLUMN_WIDTH + PRICE_COLUMN_WIDTH + PRICE_COLUMN_WIDTH   // 시세 표 열 너비 합 + 좌우 여백
            + CHANGE_COLUMN_WIDTH + TREND_COLUMN_WIDTH + CARD_INSETS };   // 시세 표 글자가 잘리지 않는 카드 너비 (714)
        constexpr float CALCULATOR_CARD_MIN_WIDTH{ BOUND_NAME_WIDTH + BOUND_CELL_WIDTH * static_cast<float>(Models::BoundGemData::GRADE_COUNT * COLUMNS_PER_GRADE)   // 계산기 표 열 너비 합 + 좌우 여백
            + BOUND_VALUE_WIDTH + CARD_INSETS };                          // 계산기 표 글자가 잘리지 않는 카드 너비 (732)
        constexpr float MAIN_MIN_WIDTH{ std::max(MARKET_CARD_MIN_WIDTH, CALCULATOR_CARD_MIN_WIDTH) };   // 왼쪽 열 최소 너비

        constexpr float CALCULATOR_BAR_GAP{ 8.0f };     // 동기화 줄과 표 사이
        constexpr float CALCULATOR_GRID_ALLOWANCE{ 2.0f };   // 픽셀 맞춤 때문에 마지막 행이 빠지지 않게 두는 여유
        constexpr float CALCULATOR_HEIGHT{ PageLayout::CARD_HEADER_HEIGHT + PageLayout::CONTROL_HEIGHT + CALCULATOR_BAR_GAP + Theme::GRID_HEADER_HEIGHT   // 제목 · 동기화 줄 · 머리글 · 행 높이를 더한 값
            + Theme::GRID_ROW_HEIGHT_COMPACT * static_cast<float>(BOUND_ROW_COUNT) + CALCULATOR_GRID_ALLOWANCE + PageLayout::GRID_CARD_INSET };   // 계산기 카드 (8행이 모두 보임)
        constexpr float ROSTER_GAP{ 12.0f };            // 이름 · 동기화 · 캐릭터 사이
        constexpr float NAME_BOX_WIDTH{ 180.0f };       // 대표 캐릭터 이름 (안내 글자 108 + 24)
        constexpr float SYNC_BUTTON_WIDTH{ 120.0f };    // [원정대 동기화] 89
        constexpr float CHARACTER_BOX_WIDTH{ 380.0f };  // 캐릭터 선택 최대 (12글자 이름 311 + 여백 · 화살표 52)

        constexpr std::size_t STACKED_COLUMN_COUNT{ 2 };   // 좁을 때 계산기 아래 나란히 놓는 그래프 수

        // 입력 줄 칸 (순서 = FieldIndex): 최소 너비 · 남는 너비를 나눠 가질 비율
        enum FieldIndex : std::size_t { FIELD_SEARCH, FIELD_KIND, FIELD_SORT, FIELD_AUTO_REFRESH, FIELD_REFRESH, FIELD_COUNT };
        constexpr std::array<PageLayout::FieldSize, FIELD_COUNT> FIELDS{ {   // 칸마다 { 최소 너비, 남는 너비 비율 }
            { 184.0f, 2.0f },   // 검색칸 140 + 6 + ✕ 38
            { 140.0f, 1.0f },   // 분류 ("전체 분류" 61 + 여백 · 화살표 52)
            { 140.0f, 1.0f },   // 정렬 ("가격 높은 순" 80 + 52)
            { 146.0f, 0.0f },   // 5분마다 자동 갱신
            { 104.0f, 0.0f }    // [시세 갱신]
        } };   // 최소 합 762 (간격 4개 포함)

        // ===== 그래프 =====
        constexpr std::wstring_view CHART_VALUE_SUFFIX{ L" 골드" };

        // 수량 칸에 받을 글자 (숫자 · 콤마)
        [[nodiscard]] bool IsQuantityCharacter(wchar_t character) noexcept
        {
            return (character >= L'0' && character <= L'9') || character == L',';
        }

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
        m_boundGemGrid.SetEditInput(false, IsQuantityCharacter);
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

    void ArkGemFinderView::Render(Core::Renderer& renderer, const Core::RectF& contentArea)
    {
        LayoutPage(contentArea);   // 크기 · 행 수가 바뀌었으면 다시 배치

        // 입력칸 이름 · 히어로 띠
        PageLayout::DrawFieldLabel(renderer, m_searchLabelBounds, SEARCH_LABEL);
        PageLayout::DrawFieldLabel(renderer, m_kindLabelBounds, KIND_LABEL);   // 분류 목록 상자 위 이름
        PageLayout::DrawFieldLabel(renderer, m_sortLabelBounds, SORT_LABEL);   // 정렬 목록 상자 위 이름
        PageLayout::DrawHeroBand(renderer, m_heroBounds, BuildHero(), BuildKpis());   // 가장 큰 답 하나 + 보조 숫자 4칸

        // 시세 표 카드 (결과가 없으면 표 머리글 아래에 해결 방법 안내)
        PageLayout::DrawCard(renderer, m_tableCard.m_bounds);
        static_cast<void>(PageLayout::DrawCardTitle(renderer, m_tableCard.m_bounds, MARKET_TITLE, m_statusText));   // 카드 제목 + 오른쪽 상태 글자 (마지막 갱신 · 조회 중)
        if (m_shownEntries.empty())
        {
            const bool hasAnyGem{ !m_orderEntries.empty() || !m_chaosEntries.empty() };
            PageLayout::DrawEmptyState(renderer, m_tableCard.m_emptyBounds, hasAnyGem ? EMPTY_NO_MATCH_TITLE : EMPTY_NO_DATA_TITLE,   // 시세가 있는데 걸러져서 없는 경우와 아직 시세가 없는 경우를 구분
                hasAnyGem ? EMPTY_NO_MATCH_HINT : EMPTY_NO_DATA_HINT);
        }
        PageLayout::DrawTableFooter(renderer, m_tableCard.m_footerBounds, std::format(FOOTER_COUNT_FORMAT, m_shownEntries.size()), FOOTER_RIGHT_TEXT);   // 검색 결과 수 + 비교 기준 안내

        // 귀속 젬 계산기 카드
        PageLayout::DrawCard(renderer, m_calculatorBounds);
        static_cast<void>(PageLayout::DrawCardTitle(renderer, m_calculatorBounds, CALCULATOR_TITLE, CALCULATOR_RIGHT_TEXT));   // 카드 제목 + 오른쪽 단가 기준 안내

        // 그래프 카드 둘 + 요약 카드
        DrawChartCard(renderer, m_priceChartBounds, PRICE_CHART_CARD_TITLE, m_priceChartText, m_hasPricePoints);
        DrawChartCard(renderer, m_chartBounds, CHART_CARD_TITLE, m_chartText, m_hasChartPoints);   // 원정대 귀속 젬 가치 그래프
        PageLayout::DrawCard(renderer, m_summaryBounds);   // 요약 카드 바탕
        PageLayout::DrawKeyValueRows(renderer, PageLayout::DrawCardTitle(renderer, m_summaryBounds, SUMMARY_TITLE), BuildSummary());   // 요약 제목 + 이름 · 값 줄

        m_host.Render(renderer);       // 부품 (펼친 목록이 맨 위)
        RenderScrollThumb(renderer);   // 내용이 창보다 길 때만
    }

    // 그래프 카드: 기록이 있으면 text가 제목, 없으면 emptyTitle 제목 아래에 text를 안내로
    void ArkGemFinderView::DrawChartCard(Core::Renderer& renderer, const Core::RectF& card, std::wstring_view emptyTitle, const std::wstring& text, bool hasPoints) const
    {
        PageLayout::DrawCard(renderer, card);   // 카드 바탕
        static_cast<void>(PageLayout::DrawCardTitle(renderer, card, hasPoints ? std::wstring_view{ text } : emptyTitle));   // 기록이 있으면 젬 이름 · 최근 가치가 든 제목, 없으면 기본 제목
        if (!hasPoints) PageLayout::DrawCardMessage(renderer, PageLayout::GetChartBounds(card), text);   // 기록이 없을 때 그래프 자리 안내
    }

    // 히어로: 원정대 귀속 젬 가치 (보유 수량이 없으면 가장 비싼 젬 시세)
    PageLayout::HeroCard ArkGemFinderView::BuildHero() const
    {
        if (m_rosterValue > 0.0)   // 수량과 단가가 모두 있음
        {
            return PageLayout::HeroCard{ std::wstring{ HERO_ROSTER_LABEL }, std::format(PRICE_FORMAT, FormatAmount(m_rosterValue)),   // 원정대 전체 가치
                std::format(HERO_ROSTER_SUB_FORMAT, FormatAmount(static_cast<double>(m_orderTotal.m_quantity) + static_cast<double>(m_chaosTotal.m_quantity))) };   // 질서 + 혼돈 보유 수량
        }
        if (!m_topName.empty())    // 시세만 있음
        {
            return PageLayout::HeroCard{ std::format(HERO_TOP_LABEL_FORMAT, m_topName), std::format(PRICE_FORMAT, FormatAmount(m_topPrice)),   // 귀속 젬이 없으면 가장 비싼 젬 시세
                m_topRate.has_value() ? std::format(HERO_RATE_FORMAT, FormatRate(*m_topRate)) : std::wstring{ HERO_NO_RATE } };   // 전일 평균가 대비 변동률 (없으면 안내)
        }
        const bool hasUpdated{ !m_updatedText.empty() };   // 조회했는데 매물이 없는 경우와 조회 전을 구분
        return PageLayout::HeroCard{ std::wstring{ HERO_ROSTER_LABEL }, std::wstring{ hasUpdated ? HERO_NO_LISTING : HERO_EMPTY_VALUE },   // 보여 줄 값이 없음
            std::wstring{ hasUpdated ? HERO_NO_RATE : HERO_EMPTY_SUB }, Theme::MUTED_TEXT_COLOR };   // 설명 + 흐린 글자색
    }

    // KPI 4칸: 질서 합 · 혼돈 합 · 가장 비싼 젬 · 마지막 갱신 (값이 없으면 "-")
    std::vector<PageLayout::KpiItem> ArkGemFinderView::BuildKpis() const
    {
        const std::wstring emptyText{ EMPTY_TEXT };   // 값 없음
        const auto makeKind{ [&emptyText](std::wstring_view label, const BoundGemKindTotal& total)   // 분류 합계 한 칸
        {
            return PageLayout::KpiItem{ std::wstring{ label }, total.m_value > 0.0 ? std::format(PRICE_FORMAT, FormatAmount(total.m_value)) : emptyText,   // 분류 이름 + 가치 (0이면 "-")
                std::format(KPI_QUANTITY_FORMAT, FormatAmount(static_cast<double>(total.m_quantity))) };   // 아래에 보유 수량
        } };
        const bool hasTop{ !m_topName.empty() };      // 매물이 있는 젬이 있는지

        std::vector<PageLayout::KpiItem> items;       // 결과
        items.push_back(makeKind(KPI_ORDER_LABEL, m_orderTotal));   // 질서 젬 가치 · 수량
        items.push_back(makeKind(KPI_CHAOS_LABEL, m_chaosTotal));   // 혼돈 젬 가치 · 수량
        items.push_back(PageLayout::KpiItem{ std::wstring{ KPI_TOP_LABEL }, hasTop ? std::format(PRICE_FORMAT, FormatAmount(m_topPrice)) : emptyText, m_topName });   // 가장 비싼 젬 가격 · 이름
        items.push_back(PageLayout::KpiItem{ std::wstring{ KPI_TIME_LABEL }, m_updatedText.empty() ? emptyText : m_updatedText,   // 마지막으로 조회한 시각
            m_autoRefreshBox.IsChecked() ? std::format(AUTO_REFRESH_FORMAT, Core::APPConstants::AUTO_REFRESH_MINUTES) : std::wstring{ AUTO_OFF_TEXT } });   // 아래에 자동 갱신 주기 (꺼져 있으면 꺼짐)
        return items;
    }

    // 요약 카드 (SUMMARY_ROW_COUNT줄): 조회 종류 · 평균 전일 대비
    std::vector<PageLayout::KeyValueRow> ArkGemFinderView::BuildSummary() const
    {
        const bool hasRates{ m_averageRate.has_value() };   // 변동률을 계산할 수 있었는지
        return std::vector<PageLayout::KeyValueRow>{   // 요약 카드에 그릴 줄
            { std::wstring{ SUMMARY_COUNT_LABEL }, std::format(SUMMARY_COUNT_FORMAT, m_orderEntries.size() + m_chaosEntries.size(), m_orderEntries.size(), m_chaosEntries.size()) },   // 조회한 젬 종류 수 (질서 · 혼돈 따로)
            // 변동률 평균 (오르면 상승색 · 내리면 하락색)
            { std::wstring{ SUMMARY_AVERAGE_LABEL }, hasRates ? FormatRate(*m_averageRate) : std::wstring{ EMPTY_TEXT }, hasRates ? GetTrendColor(*m_averageRate) : Theme::TEXT_COLOR } };
    }

    // 위에서부터: 입력 줄 → 히어로 띠 → (왼쪽 시세 표 · 계산기 | 오른쪽 시세 그래프 · 가치 그래프 · 요약)
    // 좁으면 시세 표 → 계산기 → 그래프 둘 나란히 → 요약
    float ArkGemFinderView::PlacePage(Core::RectF area, float viewHeight)
    {
        const float viewBottom{ area.m_top + viewHeight };   // 스크롤하지 않았을 때 화면 아래
        PlaceFields(area);                                   // 입력 줄
        m_heroBounds = PageLayout::TakeTop(area, PageLayout::HERO_BAND_HEIGHT);   // 히어로 띠

        const bool isSplit{ PageLayout::CanSplitBody(area, MAIN_MIN_WIDTH) };                                       // 나란히 놓아도 표 글자가 다 들어가는지
        const float tableHeight{ PageLayout::FitTableCardHeight(m_shownEntries.size(), viewBottom - area.m_top) };   // 행 수에 맞춘 표 카드 높이
        const float summaryHeight{ PageLayout::GetKeyValueCardHeight(SUMMARY_ROW_COUNT) };                          // 요약 카드 높이
        const PageLayout::BodyColumns body{ PageLayout::SplitBody(area) };                                          // 두 단으로 나눈 자리

        // 왼쪽 열 (좁으면 전체 너비): 시세 표 · 계산기
        Core::RectF mainArea{ isSplit ? body.m_main : area };
        m_tableCard = PageLayout::LayoutTableCard(PageLayout::TakeTop(mainArea, tableHeight), m_shownEntries.empty());   // 시세 표 카드 (행이 없으면 안내 자리)
        m_calculatorBounds = PageLayout::TakeTop(mainArea, CALCULATOR_HEIGHT);   // 시세 표 아래 귀속 젬 계산기 카드

        if (isSplit)   // 오른쪽 열: 시세 그래프는 시세 표, 가치 그래프 · 요약은 계산기 옆 높이에 맞춤
        {
            Core::RectF side{ body.m_side };   // 위에서부터 떼어 쓸 오른쪽 열
            m_priceChartBounds = PageLayout::TakeTop(side, std::clamp(tableHeight, PageLayout::CHART_CARD_MIN_HEIGHT, PageLayout::CHART_CARD_MAX_HEIGHT));   // 시세 표 옆 고른 젬 그래프
            // 계산기 옆 가치 그래프 (요약 카드 자리를 남김)
            m_chartBounds = PageLayout::TakeTop(side, std::clamp(CALCULATOR_HEIGHT - PageLayout::CARD_GAP - summaryHeight, PageLayout::CHART_CARD_MIN_HEIGHT, PageLayout::CHART_CARD_MAX_HEIGHT));
            m_summaryBounds = PageLayout::TakeTop(side, summaryHeight);   // 맨 아래 요약 카드
        }
        else           // 계산기 아래: 그래프 둘 나란히 → 요약
        {
            // 계산기 아래를 반씩 나눔
            const std::vector<Core::RectF> charts{ PageLayout::SplitColumns(PageLayout::TakeTop(mainArea, PageLayout::CHART_CARD_MIN_HEIGHT), STACKED_COLUMN_COUNT, PageLayout::CARD_GAP) };
            m_priceChartBounds = charts.front();   // 왼쪽: 고른 젬 시세 그래프
            m_chartBounds = charts.back();   // 오른쪽: 원정대 가치 그래프
            m_summaryBounds = PageLayout::TakeTop(mainArea, summaryHeight);   // 그래프 아래 요약 카드
        }

        m_marketGrid.SetBounds(m_tableCard.m_gridBounds);   // 시세 표를 카드 안에 맞춤
        m_priceChart.SetBounds(PageLayout::GetChartBounds(m_priceChartBounds));   // 시세 그래프를 카드 제목 아래에
        m_chart.SetBounds(PageLayout::GetChartBounds(m_chartBounds));   // 가치 그래프를 카드 제목 아래에
        PlaceCalculator(m_calculatorBounds);   // 계산기 카드 안 부품
        return std::max(m_calculatorBounds.m_bottom, m_summaryBounds.m_bottom);   // 마지막 카드 아래
    }

    // 입력 줄: [젬 찾기][✕] [분류] [정렬] [5분마다 자동 갱신] [시세 갱신]
    void ArkGemFinderView::PlaceFields(Core::RectF& area)
    {
        const std::vector<PageLayout::FieldLabel> slots{ PageLayout::LayoutFieldRow(area, FIELDS) };   // 칸 자리 (좁으면 다음 줄로)
        const Core::RectF& search{ slots[FIELD_SEARCH].m_controlBounds };                              // 검색칸 + ✕ 자리
        const float clearLeft{ search.m_right - CLEAR_BUTTON_WIDTH };                                  // ✕ 왼쪽
        m_searchBox.SetBounds(Core::RectF{ search.m_left, search.m_top, clearLeft - CLEAR_BUTTON_GAP, search.m_bottom });   // 검색칸 (✕ 버튼 자리를 뺀 나머지)
        m_clearButton.SetBounds(Core::RectF{ clearLeft, search.m_top, search.m_right, search.m_bottom });   // ✕ 버튼 (칸 오른쪽 끝)
        m_kindBox.SetBounds(slots[FIELD_KIND].m_controlBounds);   // 분류 목록 상자
        m_sortBox.SetBounds(slots[FIELD_SORT].m_controlBounds);   // 정렬 목록 상자
        m_autoRefreshBox.SetBounds(slots[FIELD_AUTO_REFRESH].m_controlBounds);   // 자동 갱신 체크 상자
        m_refreshButton.SetBounds(slots[FIELD_REFRESH].m_controlBounds);   // [시세 갱신] 버튼
        m_searchLabelBounds = slots[FIELD_SEARCH].m_labelBounds;   // 이름 자리
        m_kindLabelBounds = slots[FIELD_KIND].m_labelBounds;   // 분류 이름 자리
        m_sortLabelBounds = slots[FIELD_SORT].m_labelBounds;   // 정렬 이름 자리
    }

    // 계산기 카드 안: 동기화 줄 [이름] [원정대 동기화] [캐릭터 선택] + 아래 표
    void ArkGemFinderView::PlaceCalculator(const Core::RectF& card)
    {
        const float left{ card.m_left + PageLayout::CARD_PADDING };                        // 동기화 줄 왼쪽
        const float right{ std::max(left, card.m_right - PageLayout::CARD_PADDING) };      // 동기화 줄 오른쪽
        const float barTop{ card.m_top + PageLayout::CARD_HEADER_HEIGHT };                 // 제목 줄 아래
        const float barBottom{ barTop + PageLayout::CONTROL_HEIGHT };   // 동기화 줄 아래
        const float nameRight{ std::min(right, left + NAME_BOX_WIDTH) };                   // 좁은 미니 창에서는 카드 안에서 자름
        const float syncLeft{ std::min(right, nameRight + ROSTER_GAP) };   // 동기화 버튼 왼쪽
        const float syncRight{ std::min(right, syncLeft + SYNC_BUTTON_WIDTH) };   // 동기화 버튼 오른쪽
        const float characterLeft{ std::min(right, syncRight + ROSTER_GAP) };   // 캐릭터 목록 왼쪽
        m_nameBox.SetBounds(Core::RectF{ left, barTop, nameRight, barBottom });   // 대표 캐릭터 이름 칸
        m_syncButton.SetBounds(Core::RectF{ syncLeft, barTop, syncRight, barBottom });   // [원정대 동기화] 버튼
        m_characterBox.SetBounds(Core::RectF{ characterLeft, barTop, std::min(right, characterLeft + CHARACTER_BOX_WIDTH), barBottom });   // 캐릭터 목록 (너무 길어지지 않게 최대 너비까지만)

        // 표는 동기화 줄 아래 남은 높이
        m_boundGemGrid.SetBounds(Core::RectF{ card.m_left + PageLayout::GRID_CARD_INSET, barBottom + CALCULATOR_BAR_GAP,
            card.m_right - PageLayout::GRID_CARD_INSET, card.m_bottom - PageLayout::GRID_CARD_INSET });   // 카드 오른쪽 · 아래 여백 안쪽까지
    }
}
