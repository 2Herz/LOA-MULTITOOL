module LostArkMultiTool.Views.TrackerView;

import std;
import LostArkMultiTool.Core.NumberFormat;
import LostArkMultiTool.Core.Platform;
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

namespace LostArkMultiTool::Views
{
    namespace
    {
        // ===== 입력 표 열 =====
        constexpr std::size_t COL_WEEK{ 0 };         // 주차 (입력 표 · 통계 표 모두 첫 열)
        constexpr std::size_t FIRST_CHAR_COL{ 1 };   // 보이는 첫 캐릭터

        // ===== 통계 표 열 =====
        constexpr std::size_t STAT_COL_TOTAL{ 1 };        // 총합
        constexpr std::size_t STAT_COL_AVERAGE{ 2 };      // 평균
        constexpr std::size_t STAT_COL_PREV_RATE{ 3 };    // 전주대비
        constexpr std::size_t STAT_COL_FIRST_RATE{ 4 };   // 첫주대비
        constexpr std::size_t STAT_COLUMN_COUNT{ 5 };     // 열 수
        constexpr std::array<std::wstring_view, STAT_COLUMN_COUNT> STAT_HEADERS{ L"주차", L"총합", L"평균", L"전주대비(%)", L"첫주대비(%)" };   // 머리글

        // 열마다 가장 긴 글자(맑은 고딕으로 잰 너비) + 칸 여백 20이 들어가는 너비 (DIP, 남는 너비는 이 비율로 나눔)
        constexpr float WEEK_COLUMN_WIDTH{ 66.0f };        // "12주차" 굵게 44
        constexpr float CHARACTER_COLUMN_WIDTH{ 92.0f };   // 머리글 "(Lv.1740.83)" 69, 값 "9,999,999" 60
        constexpr float PAST_COLUMN_WIDTH{ 178.0f };       // 원정대 제외 캐릭터 이름 12자 156
        constexpr std::array<float, STAT_COLUMN_COUNT> STAT_WIDTHS{ WEEK_COLUMN_WIDTH, 92.0f, 84.0f, 92.0f, 92.0f };   // "99,999,999" 68 · "9,999,999" 60 · 머리글 71

        constexpr int SCORE_DECIMALS{ 0 };   // 원본 "N0"
        constexpr int RATE_DECIMALS{ 1 };    // 원본 증감률 소수 첫째 자리
        constexpr double UNRECORDED_SCORE{ 0.0 };

        // ===== 글자 =====
        constexpr std::wstring_view WEEK_HEADER{ L"주차" };
        constexpr std::wstring_view NAME_LABEL_TEXT{ L"대표 캐릭터" };      // 입력칸 위 작은 글자
        constexpr std::wstring_view SEASON_LABEL_TEXT{ L"시즌" };           // 시즌 선택 위 작은 글자
        constexpr std::wstring_view NO_RATE_TEXT{ L"-" };     // 첫 주차는 비교 대상 없음
        constexpr std::wstring_view PERCENT_SUFFIX{ L"%" };
        constexpr std::wstring_view NAME_PLACEHOLDER{ L"캐릭터 닉네임" };
        constexpr std::wstring_view SYNC_TEXT{ L"원정대 동기화" };
        constexpr std::wstring_view SYNC_BUSY_TEXT{ L"동기화 중..." };
        constexpr std::wstring_view ADD_WEEK_TEXT{ L"주차 추가" };
        constexpr std::wstring_view ADD_SEASON_TEXT{ L"시즌 추가" };
        constexpr std::wstring_view PERIOD_TEXT{ L"시즌 기간" };
        constexpr std::wstring_view UNLOCK_WEEK_TEXT{ L"지난 주차 수정" };
        constexpr std::wstring_view CHART_VALUE_PREFIX{ L"평균 " };
        constexpr std::wstring_view SEARCH_PLACEHOLDER{ L"캐릭터 이름 · 직업 검색" };
        constexpr std::wstring_view CLEAR_TEXT{ L"✕" };                                   // 검색어 지우기
        constexpr std::wstring_view FILTER_COUNT_FORMAT{ L"{}개의 캐릭터" };              // 목록 표 아래 왼쪽
        constexpr std::wstring_view FILTER_COUNT_FILTERED_FORMAT{ L"{}개 / 전체 {}개의 캐릭터" };   // 검색어로 걸러졌을 때
        constexpr std::wstring_view ROSTER_FOOTER_TEXT{ L"낙원력 = 가장 최근 기록 · 높은 순" };   // 목록 표 아래 오른쪽
        constexpr std::wstring_view ROSTER_TITLE{ L"캐릭터별 낙원력" };                          // 목록 카드 제목
        constexpr std::wstring_view GROWTH_TITLE{ L"원정대 평균 낙원력 추이" };                   // 추이 카드 제목 (기록이 없을 때)
        constexpr std::wstring_view RECORD_TITLE{ L"주차별 낙원력 입력" };                        // 입력 카드 제목
        constexpr std::wstring_view RECORD_HINT{ L"칸을 눌러 입력 · 자동 저장" };                 // 입력 표 아래 왼쪽
        constexpr std::wstring_view RECORD_PAGE_HINT{ L"◀ ▶로 다른 캐릭터 보기" };               // 입력 표 아래 오른쪽 (캐릭터가 다 안 들어갈 때)
        constexpr std::wstring_view PAGE_TEXT_FORMAT{ L"{} ~ {} / {}명" };                       // 보이는 캐릭터 범위
        constexpr std::wstring_view PREVIOUS_TEXT{ L"◀" };                                       // 앞 캐릭터
        constexpr std::wstring_view NEXT_TEXT{ L"▶" };                                           // 다음 캐릭터
        constexpr std::wstring_view SUMMARY_TITLE{ L"시즌 요약" };                                // 요약 카드 제목
        constexpr std::wstring_view STATS_TITLE{ L"주차별 통계" };                                // 통계 카드 제목
        constexpr std::wstring_view EMPTY_WEEK_TITLE{ L"아직 입력할 주차가 없어요" };              // 주차가 없을 때
        constexpr std::wstring_view EMPTY_WEEK_HINT{ L"[주차 추가]를 누르거나 시즌이 시작되면 여기에 입력해요." };   // 해결 방법
        constexpr std::wstring_view DONE_TEXT{ L"완료" };                                        // 이번 주차 입력함
        constexpr std::wstring_view LEFT_TEXT{ L"남음" };                                        // 이번 주차 입력 전
        constexpr std::wstring_view EMPTY_ROSTER_TITLE{ L"표시할 캐릭터가 없어요" };
        constexpr std::wstring_view EMPTY_ROSTER_SEARCH_HINT{ L"검색어를 지우거나 다른 이름 · 직업으로 찾아보세요." };
        constexpr std::wstring_view EMPTY_ROSTER_DATA_HINT{ L"원정대 동기화 후 위 표에 낙원력을 입력하면 여기에 보여요." };   // 원정대가 비었을 때 할 일
        constexpr std::array<std::wstring_view, 4> RANGE_ITEMS{ L"전체 주차", L"최근 4주", L"최근 8주", L"최근 12주" };
        constexpr std::array<std::size_t, 4> RANGE_WEEKS{ 0, 4, 8, 12 };                   // 선택 번호 → 주차 수 (0 = 전체)
        constexpr std::size_t ROSTER_COL_RANK{ 0 };        // 순위
        constexpr std::size_t ROSTER_COL_NAME{ 1 };        // 캐릭터
        constexpr std::size_t ROSTER_COL_DETAIL{ 2 };      // 직업 · 레벨
        constexpr std::size_t ROSTER_COL_WEEK{ 3 };        // 이번 주 입력 여부
        constexpr std::size_t ROSTER_COL_SCORE{ 4 };       // 가장 최근 낙원력
        constexpr std::size_t ROSTER_COL_RATE{ 5 };        // 전주 대비
        constexpr std::size_t ROSTER_COL_TREND{ 6 };       // 추이 선
        constexpr std::size_t ROSTER_COLUMN_COUNT{ 7 };    // 열 수
        constexpr std::array<std::wstring_view, ROSTER_COLUMN_COUNT> ROSTER_HEADERS{ L"#", L"캐릭터", L"직업 · 레벨", L"이번 주", L"낙원력", L"전주 대비", L"추이" };   // 머리글
        constexpr std::array<float, ROSTER_COLUMN_COUNT> ROSTER_WIDTHS{ 40.0f, 224.0f, 166.0f, 66.0f, 86.0f, 92.0f, 84.0f };   // "01" · 배지 34 + 이름 12자 168 · "홀리나이트 · Lv.1,740.8" 144 · 머리글 44 · "9,999,999" 굵게 64 · "+1,234.5%" 굵게 70 · 추이 선
        constexpr std::wstring_view RANK_FORMAT{ L"{:02}" };
        constexpr std::wstring_view SIGNED_RATE_FORMAT{ L"{}{}%" };
        constexpr std::wstring_view PLUS_SIGN{ L"+" };
        constexpr std::array<Core::Color, 5> BADGE_COLORS{ Theme::ACCENT_COLOR, Theme::GEM_CHART_LINE_COLOR, Theme::HIGHLIGHT_TEXT_COLOR,
            Theme::DOWN_TEXT_COLOR, Theme::SPARKLINE_DOWN_COLOR };   // 순위마다 돌아가며 쓰는 이니셜 배지 색

        // ===== 배치 (DIP) =====
        constexpr float SCHEDULE_LINE_HEIGHT{ 20.0f };       // 이번 주 입력 마감 안내 줄
        constexpr float HEADER_HEIGHT{ 44.0f };              // 두 줄 머리글 "직업\n(Lv.1740)"
        constexpr float EXTRA_HEADER_HEIGHT{ HEADER_HEIGHT - Theme::GRID_HEADER_HEIGHT };   // 한 줄 머리글보다 더 높은 만큼
        constexpr float HEADER_CONTROL_HEIGHT{ 32.0f };      // 카드 제목 줄(46) 안에 들어가는 부품 높이
        constexpr float HEADER_CONTROL_GAP{ 6.0f };          // 카드 제목 줄 부품 사이
        constexpr float SMALL_BUTTON_WIDTH{ 34.0f };         // ◀ · ▶ · ✕ 버튼
        constexpr float PAGE_TEXT_WIDTH{ 100.0f };           // "1 ~ 14 / 14명" 81
        constexpr float SEARCH_BOX_WIDTH{ 200.0f };          // 검색칸 (안내 글자 149 + 여백 24)
        constexpr float RANGE_BOX_WIDTH{ 118.0f };           // 그래프 기간 ("최근 12주" 62 + 여백 · 화살표 52)
        constexpr float SIDE_COLUMN_RATIO{ 0.30f };          // 나란히 놓을 때 오른쪽 열 너비 (본문 대비)
        constexpr float HALF{ 0.5f };                        // 가운데 계산
        constexpr Core::TextStyle SCHEDULE_TEXT_STYLE{ Theme::FONT_SIZE_NORMAL, Core::FontWeight::BOLD, Core::TextAlign::LEADING };   // 마감 안내
        constexpr Core::TextStyle PAGE_TEXT_STYLE{ Theme::FONT_SIZE_SMALL, Core::FontWeight::NORMAL, Core::TextAlign::CENTER };       // 보이는 캐릭터 범위

        // 열 너비 합 + 카드 안쪽 여백 = 표 글자가 잘리지 않는 카드 너비
        template <std::size_t Count>
        [[nodiscard]] constexpr float GetCardMinWidth(const std::array<float, Count>& widths) noexcept   // 카드 최소 너비 계산
        {
            float width{ PageLayout::GRID_CARD_INSET + PageLayout::GRID_CARD_INSET };   // 좌우 여백
            for (const float columnWidth : widths) width += columnWidth;                // 열 너비
            return width;   // 필요한 카드 너비
        }
        constexpr float ROSTER_CARD_MIN_WIDTH{ GetCardMinWidth(ROSTER_WIDTHS) };   // 캐릭터별 목록 카드 (774)
        constexpr float STATS_CARD_MIN_WIDTH{ GetCardMinWidth(STAT_WIDTHS) };      // 주차별 통계 카드 (442)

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

        constexpr std::size_t FIRST_BADGE_CHARACTER{ 0 };   // 이니셜 배지에 쓸 글자 위치

        // 낙원력 칸에 받을 글자 (숫자 · 콤마 · 소수점)
        [[nodiscard]] bool IsScoreCharacter(wchar_t character) noexcept
        {
            return (character >= L'0' && character <= L'9') || character == L',' || character == L'.';
        }

        // 낙원력 글자 해석: 빈칸 = 0(미기록), 천 단위 콤마 허용, 숫자가 아니면 nullopt (원본 TryParseScore)
        [[nodiscard]] std::optional<double> ParseScore(std::wstring_view text)
        {
            std::string digits;
            for (const wchar_t character : text)
            {
                if (character == L',' || character == L' ') continue;
                if (!IsScoreCharacter(character)) return std::nullopt;
                digits.push_back(static_cast<char>(character));   // 숫자 · 소수점만 남으므로 ASCII
            }
            if (digits.empty()) return UNRECORDED_SCORE;

            double score{};
            const char* first{ digits.data() };
            const char* last{ digits.data() + digits.size() };
            const auto [ptr, ec] { std::from_chars(first, last, score) };
            if (ec != std::errc{} || ptr != last || score < UNRECORDED_SCORE) return std::nullopt;
            return score;
        }

        [[nodiscard]] std::wstring FormatRate(const std::optional<double>& rate)
        {
            if (!rate.has_value()) return std::wstring{ NO_RATE_TEXT };
            return Core::NumberFormat::FormatNumber(*rate, RATE_DECIMALS) + std::wstring{ PERCENT_SUFFIX };
        }

        // 대소문자를 가리지 않고 글자가 들어 있는지 (검색어가 비어 있으면 항상 true)
        [[nodiscard]] bool ContainsIgnoreCase(std::wstring_view text, std::wstring_view keyword)
        {
            if (keyword.empty()) return true;
            const auto isSame{ [](wchar_t left, wchar_t right) { return std::towlower(left) == std::towlower(right); } };
            return !std::ranges::search(text, keyword, isSame).empty();
        }

        // 증감률 글자 "+12.8%" / "-1.3%" (없으면 "-")
        [[nodiscard]] std::wstring FormatSignedRate(const std::optional<double>& rate)
        {
            if (!rate.has_value()) return std::wstring{ NO_RATE_TEXT };
            return std::format(SIGNED_RATE_FORMAT, *rate > 0.0 ? PLUS_SIGN : std::wstring_view{}, Core::NumberFormat::FormatNumber(*rate, RATE_DECIMALS));
        }

        // 목록 표 열 (머리글 · 너비 · 정렬)
        [[nodiscard]] std::vector<UI::GridColumn> MakeRosterColumns()
        {
            std::vector<UI::GridColumn> columns;                                  // 결과
            columns.reserve(ROSTER_COLUMN_COUNT);                                 // 열 수만큼
            for (std::size_t column{}; column < ROSTER_COLUMN_COUNT; ++column)    // 열마다
            {
                const bool isTrailing{ column == ROSTER_COL_SCORE || column == ROSTER_COL_RATE };   // 숫자 열만 오른쪽 정렬
                columns.push_back(UI::GridColumn{ std::wstring{ ROSTER_HEADERS[column] }, ROSTER_WIDTHS[column],   // 머리글 · 너비
                    isTrailing ? Core::TextAlign::TRAILING : Core::TextAlign::LEADING });           // 이름 · 상태 · 추이는 왼쪽부터
            }
            return columns;   // 완성된 열
        }

        // 통계 표 열 (주차는 왼쪽, 숫자는 오른쪽 정렬)
        [[nodiscard]] std::vector<UI::GridColumn> MakeStatColumns()
        {
            std::vector<UI::GridColumn> columns;                                // 결과
            columns.reserve(STAT_COLUMN_COUNT);                                 // 열 수만큼
            for (std::size_t column{}; column < STAT_COLUMN_COUNT; ++column)    // 열마다
            {
                columns.push_back(UI::GridColumn{ std::wstring{ STAT_HEADERS[column] }, STAT_WIDTHS[column],   // 열 하나 추가
                    column == COL_WEEK ? Core::TextAlign::LEADING : Core::TextAlign::TRAILING });   // 머리글 · 너비 · 정렬
            }
            return columns;   // 완성된 열
        }

        // 카드 제목 줄 오른쪽 끝에서 offset만큼 떨어진 부품 자리
        [[nodiscard]] Core::RectF GetHeaderControlBounds(const Core::RectF& card, float offset, float width) noexcept
        {
            const float right{ card.m_right - PageLayout::CARD_PADDING - offset };                              // 부품 오른쪽
            const float top{ card.m_top + (PageLayout::CARD_HEADER_HEIGHT - HEADER_CONTROL_HEIGHT) * HALF };    // 제목 줄 세로 가운데
            return Core::RectF{ right - width, top, right, top + HEADER_CONTROL_HEIGHT };                       // 부품 자리
        }
    }

    TrackerView::TrackerView(Core::Platform& platform)
        : m_nameBox{ m_host.Emplace<UI::TextBox>(platform, std::wstring{ NAME_PLACEHOLDER }) }
        , m_syncButton{ m_host.Emplace<UI::Button>(std::wstring{ SYNC_TEXT }, UI::ButtonStyle::BUTTON_PRIMARY, nullptr) }
        , m_addWeekButton{ m_host.Emplace<UI::Button>(std::wstring{ ADD_WEEK_TEXT }, UI::ButtonStyle::BUTTON_SECONDARY, nullptr) }
        , m_addSeasonButton{ m_host.Emplace<UI::Button>(std::wstring{ ADD_SEASON_TEXT }, UI::ButtonStyle::BUTTON_SECONDARY, nullptr) }
        , m_seasonBox{ m_host.Emplace<UI::ComboBox>() }
        , m_periodButton{ m_host.Emplace<UI::Button>(std::wstring{ PERIOD_TEXT }, UI::ButtonStyle::BUTTON_SECONDARY, nullptr) }
        , m_unlockButton{ m_host.Emplace<UI::Button>(std::wstring{ UNLOCK_WEEK_TEXT }, UI::ButtonStyle::BUTTON_SECONDARY, nullptr) }
        , m_scheduleLabel{ m_host.Emplace<UI::Label>(std::wstring{}, SCHEDULE_TEXT_STYLE, Theme::HIGHLIGHT_TEXT_COLOR) }
        , m_previousButton{ m_host.Emplace<UI::Button>(std::wstring{ PREVIOUS_TEXT }, UI::ButtonStyle::BUTTON_SECONDARY, [this] { MoveCharacterPage(false); }) }   // 앞 캐릭터
        , m_nextButton{ m_host.Emplace<UI::Button>(std::wstring{ NEXT_TEXT }, UI::ButtonStyle::BUTTON_SECONDARY, [this] { MoveCharacterPage(true); }) }           // 다음 캐릭터
        , m_grid{ m_host.Emplace<UI::Grid>(platform, std::vector<UI::GridColumn>{}, std::size_t{}) }
        , m_searchBox{ m_host.Emplace<UI::TextBox>(platform, std::wstring{ SEARCH_PLACEHOLDER }) }
        , m_clearButton{ m_host.Emplace<UI::Button>(std::wstring{ CLEAR_TEXT }, UI::ButtonStyle::BUTTON_SECONDARY, nullptr) }
        , m_rosterGrid{ m_host.Emplace<UI::Grid>(platform, MakeRosterColumns(), std::size_t{}) }
        , m_rangeBox{ m_host.Emplace<UI::ComboBox>() }
        , m_chart{ m_host.Emplace<UI::LineChart>() }
        , m_statsGrid{ m_host.Emplace<UI::Grid>(platform, MakeStatColumns(), std::size_t{}) }   // 주차별 통계
    {
        // 카드 밖 입력 줄 색
        m_nameBox.SetOnCard(false);     // 닉네임
        m_seasonBox.SetOnCard(false);   // 시즌

        // 캐릭터 이름은 한글 → IME 켜 둠, Enter = 원정대 동기화
        m_nameBox.SetOnSubmit([this]
        {
            if (const auto onSyncRoster{ m_onSyncRoster }) onSyncRoster(m_nameBox.GetText());
        });
        m_syncButton.SetOnClick([this]
        {
            if (const auto onSyncRoster{ m_onSyncRoster }) onSyncRoster(m_nameBox.GetText());
        });
        m_addWeekButton.SetOnClick([this]
        {
            if (const auto onAddWeek{ m_onAddWeek }) onAddWeek();
        });
        m_addSeasonButton.SetOnClick([this]
        {
            if (const auto onAddSeason{ m_onAddSeason }) onAddSeason();
        });
        m_seasonBox.SetOnSelectionChanged([this]
        {
            if (const auto onSeasonSelected{ m_onSeasonSelected }) onSeasonSelected();
        });
        m_periodButton.SetOnClick([this]
        {
            if (const auto onEditPeriod{ m_onEditPeriod }) onEditPeriod();
        });
        m_unlockButton.SetOnClick([this]
        {
            if (const auto onUnlockWeek{ m_onUnlockWeek }) onUnlockWeek();
        });
        SetPeriodMode(false);   // 처음엔 기간 없는 시즌 기준 (매니저가 시즌을 고르면 다시 정함)

        // 검색: 글자가 바뀔 때마다 목록을 바로 걸러 냄 · ✕ = 한 번에 지우고 다시 입력 상태로
        m_searchBox.SetOnTextChanged([this] { RebuildRoster(); });
        m_clearButton.SetOnClick([this]
        {
            m_searchBox.SetText(std::wstring{});
            m_host.SetFocus(&m_searchBox);
            RebuildRoster();
        });

        // 캐릭터별 목록 · 통계 표: 읽기 전용, 행 전체 선택
        m_rosterGrid.SetSelectionMode(UI::GridSelectionMode::SELECT_ROW);
        m_statsGrid.SetSelectionMode(UI::GridSelectionMode::SELECT_ROW);   // 통계 표도 행 단위
        m_statsGrid.SetRowHeight(Theme::GRID_ROW_HEIGHT_COMPACT);   // 입력 표와 같은 행 높이

        // 그래프 기간: 전체 · 최근 4 · 8 · 12주
        std::vector<std::wstring> rangeItems;
        for (const std::wstring_view item : RANGE_ITEMS) rangeItems.emplace_back(item);
        m_rangeBox.SetItems(std::move(rangeItems));
        m_rangeBox.SetSelectedIndex(std::size_t{ 0 });
        m_rangeBox.SetOnSelectionChanged([this]
        {
            if (const auto onChartRangeChanged{ m_onChartRangeChanged }) onChartRangeChanged();
        });

        // 표: 두 줄 머리글 + 숫자 칸 (IME 끔 → 한/영 상태와 상관없이 숫자 입력)
        m_grid.SetRowHeight(Theme::GRID_ROW_HEIGHT_COMPACT);   // 칸이 많은 입력 표
        m_grid.SetHeaderHeight(HEADER_HEIGHT);
        m_grid.SetEditInput(false, IsScoreCharacter);
        m_grid.SetOnCellEdited([this](std::size_t row, std::size_t column, const std::wstring& text) { HandleCellEdited(row, column, text); });

        // 그래프: 원본 낙원력 그래프 (주황 곡선 + "평균 N" + 직전 기록 대비 + 최고 기록선)
        m_chart.SetSeriesColor(Theme::PARADISE_CHART_LINE_COLOR);
        m_chart.SetValuePrefix(std::wstring{ CHART_VALUE_PREFIX });
        m_chart.SetChangeShown(true);
        m_chart.SetPeakLineShown(true);

        SetCharacterColumns({}, 0);
    }

    TrackerView::~TrackerView() = default;

    void TrackerView::SetOnSyncRoster(std::function<void(const std::wstring& characterName)> onSyncRoster)
    {
        m_onSyncRoster = std::move(onSyncRoster);
    }

    void TrackerView::SetOnAddWeek(std::function<void()> onAddWeek)
    {
        m_onAddWeek = std::move(onAddWeek);
    }

    void TrackerView::SetOnAddSeason(std::function<void()> onAddSeason)
    {
        m_onAddSeason = std::move(onAddSeason);
    }

    void TrackerView::SetOnEditPeriod(std::function<void()> onEditPeriod)
    {
        m_onEditPeriod = std::move(onEditPeriod);
    }

    void TrackerView::SetOnUnlockWeek(std::function<void()> onUnlockWeek)
    {
        m_onUnlockWeek = std::move(onUnlockWeek);
    }

    void TrackerView::SetOnSeasonSelected(std::function<void()> onSeasonSelected)
    {
        m_onSeasonSelected = std::move(onSeasonSelected);
    }

    void TrackerView::SetOnChartRangeChanged(std::function<void()> onChartRangeChanged)
    {
        m_onChartRangeChanged = std::move(onChartRangeChanged);
    }

    void TrackerView::SetOnScoreEdited(std::function<void(std::size_t weekIndex, std::size_t characterIndex, std::optional<double> score)> onScoreEdited)
    {
        m_onScoreEdited = std::move(onScoreEdited);
    }

    void TrackerView::SetSeasonItems(std::vector<std::wstring> items, std::optional<std::size_t> selectedIndex)
    {
        m_seasonBox.SetItems(std::move(items));
        m_seasonBox.SetSelectedIndex(selectedIndex);
    }

    std::optional<std::size_t> TrackerView::GetSelectedSeasonIndex() const noexcept
    {
        return m_seasonBox.GetSelectedIndex();
    }

    // 캐릭터 열 내용을 바꾸고 첫 캐릭터부터 다시 보여 줌 (낙원력 글자는 이어서 ShowScore로 채움)
    void TrackerView::SetCharacterColumns(std::vector<std::wstring> headers, std::size_t editableCount)
    {
        m_grid.CancelEdit();                                                                  // 열 뜻이 바뀌므로 편집 중이던 칸은 취소 (예전과 같음)
        m_characterHeaders = std::move(headers);                                              // 머리글
        m_characterCount = m_characterHeaders.size();                                         // 캐릭터 수
        m_editableCount = std::min(editableCount, m_characterCount);                          // 입력 가능한 앞쪽 수
        m_scoreTexts.assign(m_weekLabels.size() * m_characterCount, std::wstring{});          // 글자 비움
        m_characterPages.assign(1, CharacterPage{ 0, m_characterCount });                     // 다음 배치에서 너비에 맞춰 나눔
        ShowCharacterPage(m_characterPages.front());                                          // 열 다시 만들기
        InvalidateLayout();                                                                   // 너비에 맞춰 다시 나누게
    }

    void TrackerView::SetWeekCount(std::size_t weekCount)
    {
        m_weekLabels.resize(weekCount);                                                       // 주차 이름
        m_scoreTexts.resize(weekCount * m_characterCount);                                    // 주차 우선 순서라 뒤에서만 늘고 줄어듦
        m_grid.SetRowCount(weekCount);                                                        // 입력 표
        m_statsGrid.SetRowCount(weekCount);                                                   // 통계 표
        for (std::size_t row{}; row < weekCount; ++row) ApplyRowStyle(row);                   // 칸 색 · 편집 여부
        InvalidateLayout();   // 행 수에 따라 표 높이가 바뀜 → 다음 그리기에서 다시 배치
    }

    void TrackerView::ShowWeekLabel(std::size_t weekIndex, std::wstring label)
    {
        m_statsGrid.SetCellText(weekIndex, COL_WEEK, label);   // 통계 표
        m_grid.SetCellText(weekIndex, COL_WEEK, label);        // 입력 표
        m_weekLabels.at(weekIndex) = std::move(label);         // 캐릭터를 넘길 때 다시 씀
    }

    void TrackerView::ShowScore(std::size_t weekIndex, std::size_t characterIndex, double score)
    {
        if (characterIndex >= m_characterCount) throw std::out_of_range{ "캐릭터 번호가 범위를 벗어났어요!" };   // 경계 검사
        std::wstring& text{ m_scoreTexts.at(weekIndex * m_characterCount + characterIndex) };                   // 보관 자리
        text = Core::NumberFormat::FormatNumber(score, SCORE_DECIMALS);                                         // "123,456"
        if (characterIndex < m_shownPage.m_first || characterIndex >= m_shownPage.m_last) return;               // 지금 안 보이는 캐릭터
        m_grid.SetCellText(weekIndex, FIRST_CHAR_COL + characterIndex - m_shownPage.m_first, text);             // 보이는 칸
    }

    void TrackerView::ShowStats(std::size_t weekIndex, const WeekStats& stats)
    {
        m_statsGrid.SetCellText(weekIndex, STAT_COL_TOTAL, Core::NumberFormat::FormatNumber(stats.m_total, SCORE_DECIMALS));       // 총합
        m_statsGrid.SetCellText(weekIndex, STAT_COL_AVERAGE, Core::NumberFormat::FormatNumber(stats.m_average, SCORE_DECIMALS));   // 평균
        m_statsGrid.SetCellText(weekIndex, STAT_COL_PREV_RATE, FormatRate(stats.m_previousRate));                                  // 전주대비
        m_statsGrid.SetCellText(weekIndex, STAT_COL_FIRST_RATE, FormatRate(stats.m_firstRate));                                    // 첫주대비
    }

    void TrackerView::CommitEdit()
    {
        m_grid.CommitEdit();
    }

    void TrackerView::SetWeekLock(std::optional<std::vector<bool>> editableWeeks, std::optional<std::size_t> currentWeek)
    {
        m_editableWeeks = std::move(editableWeeks);
        m_currentWeek = currentWeek;
        for (std::size_t row{}; row < m_grid.GetRowCount(); ++row) ApplyRowStyle(row);
    }

    // 현재 원정대의 보이는 첫 캐릭터 칸 (캐릭터가 없으면 주차 칸)
    void TrackerView::FocusWeek(std::size_t weekIndex)
    {
        const bool isShownEditable{ IsEditableCharacter(m_shownPage.m_first) };                        // 지금 쪽의 첫 캐릭터를 입력할 수 있는지
        if (m_editableCount > 0 && !isShownEditable) ShowCharacterPage(m_characterPages.front());      // 원정대 제외 캐릭터를 보고 있었으면 첫 쪽으로
        m_grid.SelectCell(weekIndex, m_editableCount > 0 ? FIRST_CHAR_COL : COL_WEEK);                 // 보이는 첫 캐릭터 칸
    }

    std::optional<std::size_t> TrackerView::GetSelectedWeek() const noexcept
    {
        return m_grid.GetSelectedRow();
    }

    void TrackerView::SetPeriodMode(bool hasPeriod)
    {
        m_addWeekButton.SetEnabled(!hasPeriod);   // 기간 있는 시즌은 주차가 날짜에 맞춰 자동으로 늘어남
        m_periodButton.SetEnabled(hasPeriod);
        m_unlockButton.SetEnabled(hasPeriod);
    }

    void TrackerView::SetScheduleText(std::wstring text)
    {
        if (text.empty() != m_scheduleLabel.GetText().empty()) InvalidateLayout();   // 안내 줄이 생기거나 사라지면 다시 배치
        m_scheduleLabel.SetText(std::move(text));
    }

    void TrackerView::SetChart(std::wstring title, std::vector<UI::ChartPoint> points)
    {
        m_chartText = std::move(title);           // 카드 제목 (기록이 없으면 안내 문구)
        m_hasChartPoints = !points.empty();       // 그릴 기록이 있는지
        m_chart.SetPoints(std::move(points));     // 그래프 안 제목은 비워 둠 (카드 제목이 대신함)
        m_chart.SetVisible(m_hasChartPoints);     // 기록이 없으면 그래프 자리에 안내만
    }

    // 선택한 기간의 최근 주차 수 (전체면 nullopt)
    std::optional<std::size_t> TrackerView::GetChartWeekLimit() const noexcept
    {
        const std::optional<std::size_t> selected{ m_rangeBox.GetSelectedIndex() };
        if (!selected.has_value() || *selected >= RANGE_WEEKS.size() || RANGE_WEEKS[*selected] == 0) return std::nullopt;   // 경계 검사
        return RANGE_WEEKS[*selected];
    }

    // 히어로 · KPI · 시즌 요약
    void TrackerView::SetOverview(TrackerOverview overview)
    {
        if (overview.m_rows.size() != m_overview.m_rows.size()) InvalidateLayout();   // 줄 수가 바뀌면 카드 높이 다시 계산
        m_overview = std::move(overview);                                             // 다음 Render부터 보임
    }

    void TrackerView::SetRoster(std::vector<RosterEntry> entries)
    {
        m_rosterEntries = std::move(entries);
        RebuildRoster();
    }

    // 검색어(이름 · 직업)에 맞는 캐릭터만 목록 표에 채움 (순위 번호는 전체 기준 그대로)
    void TrackerView::RebuildRoster()
    {
        const std::wstring_view keyword{ m_searchBox.GetText() };

        std::vector<std::size_t> shown;   // 보일 캐릭터의 전체 목록 번호
        for (std::size_t index{}; index < m_rosterEntries.size(); ++index)
        {
            const RosterEntry& entry{ m_rosterEntries[index] };
            if (ContainsIgnoreCase(entry.m_name, keyword) || ContainsIgnoreCase(entry.m_detail, keyword)) shown.push_back(index);
        }
        if (m_shownRosterCount != shown.size()) InvalidateLayout();   // 행 수에 맞춰 카드 높이 다시 계산
        m_shownRosterCount = shown.size();

        m_rosterGrid.SetRowCount(shown.size());
        const UI::GridCellStyle baseStyle{ Theme::CARD_BACK_COLOR, Theme::TEXT_COLOR };   // 카드와 같은 바탕
        for (std::size_t row{}; row < shown.size(); ++row)
        {
            const std::size_t rank{ shown[row] };
            const RosterEntry& entry{ m_rosterEntries[rank] };

            m_rosterGrid.SetCellText(row, ROSTER_COL_RANK, std::format(RANK_FORMAT, rank + 1));
            m_rosterGrid.SetCellStyle(row, ROSTER_COL_RANK, UI::GridCellStyle{ Theme::CARD_BACK_COLOR, Theme::MUTED_TEXT_COLOR });

            const std::wstring initial{ entry.m_name.empty() ? std::wstring{} : entry.m_name.substr(FIRST_BADGE_CHARACTER, 1) };   // 이니셜 배지
            m_rosterGrid.SetCellText(row, ROSTER_COL_NAME, entry.m_name);
            m_rosterGrid.SetCellStyle(row, ROSTER_COL_NAME, UI::GridCellStyle{ Theme::CARD_BACK_COLOR, Theme::HEADER_TEXT_COLOR, Core::FontWeight::BOLD,
                UI::GridDecoration::DECORATION_BADGE, initial, BADGE_COLORS[rank % BADGE_COLORS.size()] });

            m_rosterGrid.SetCellText(row, ROSTER_COL_DETAIL, entry.m_detail);
            m_rosterGrid.SetCellStyle(row, ROSTER_COL_DETAIL, UI::GridCellStyle{ Theme::CARD_BACK_COLOR, Theme::MUTED_TEXT_COLOR });

            // 이번 주차 입력 여부 (이번 주차가 없거나 원정대 제외면 "-")
            const bool isDone{ entry.m_isThisWeekDone.value_or(false) };   // 입력함
            m_rosterGrid.SetCellText(row, ROSTER_COL_WEEK, std::wstring{ !entry.m_isThisWeekDone.has_value() ? NO_RATE_TEXT : isDone ? DONE_TEXT : LEFT_TEXT });   // 완료 · 남음
            m_rosterGrid.SetCellStyle(row, ROSTER_COL_WEEK, UI::GridCellStyle{ Theme::CARD_BACK_COLOR,   // 완료 · 남음 강조
                !entry.m_isThisWeekDone.has_value() ? Theme::MUTED_TEXT_COLOR : isDone ? Theme::ACCENT_COLOR : Theme::HIGHLIGHT_TEXT_COLOR, Core::FontWeight::BOLD });   // 청록 · 골드

            m_rosterGrid.SetCellText(row, ROSTER_COL_SCORE, Core::NumberFormat::FormatNumber(entry.m_score, SCORE_DECIMALS));
            m_rosterGrid.SetCellStyle(row, ROSTER_COL_SCORE, UI::GridCellStyle{ Theme::CARD_BACK_COLOR, Theme::HEADER_TEXT_COLOR, Core::FontWeight::BOLD });

            Core::Color rateColor{ Theme::MUTED_TEXT_COLOR };   // 등락 색 (변동 없음 · 비교 대상 없음 = 회색)
            if (entry.m_changeRate.has_value() && *entry.m_changeRate > 0.0) rateColor = Theme::SPARKLINE_UP_COLOR;
            else if (entry.m_changeRate.has_value() && *entry.m_changeRate < 0.0) rateColor = Theme::SPARKLINE_DOWN_COLOR;
            m_rosterGrid.SetCellText(row, ROSTER_COL_RATE, FormatSignedRate(entry.m_changeRate));
            m_rosterGrid.SetCellStyle(row, ROSTER_COL_RATE, UI::GridCellStyle{ Theme::CARD_BACK_COLOR, rateColor, Core::FontWeight::BOLD });

            m_rosterGrid.SetCellText(row, ROSTER_COL_TREND, std::wstring{});
            m_rosterGrid.SetCellStyle(row, ROSTER_COL_TREND, baseStyle);
            m_rosterGrid.SetCellSparkline(row, ROSTER_COL_TREND, entry.m_history);   // 기록이 2개 이상일 때만 그려짐
        }
        m_rosterGrid.SetVisible(!shown.empty());   // 비어 있으면 표 대신 안내 문구를 그림
    }

    void TrackerView::SetSyncBusy(bool isBusy)
    {
        m_syncButton.SetEnabled(!isBusy);
        m_syncButton.SetText(std::wstring{ isBusy ? SYNC_BUSY_TEXT : SYNC_TEXT });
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

    void TrackerView::ShowCharacterPage(const CharacterPage& page)   // 입력 표를 그 쪽의 캐릭터 열로 다시 만들기
    {
        m_shownPage = page;                                                                            // 보이는 범위
        const std::optional<std::size_t> selectedWeek{ m_grid.GetSelectedRow() };                      // 고른 주차 ([지난 주차 수정]이 씀)

        std::vector<UI::GridColumn> columns;                                                           // 열
        columns.reserve(FIRST_CHAR_COL + page.m_last - page.m_first);                                  // 주차 + 캐릭터
        columns.push_back(UI::GridColumn{ std::wstring{ WEEK_HEADER }, WEEK_COLUMN_WIDTH, Core::TextAlign::LEADING });   // 주차 열
        for (std::size_t index{ page.m_first }; index < page.m_last; ++index)                          // 보이는 캐릭터마다
        {
            columns.push_back(UI::GridColumn{ m_characterHeaders[index], IsEditableCharacter(index) ? CHARACTER_COLUMN_WIDTH : PAST_COLUMN_WIDTH, Core::TextAlign::TRAILING });   // 머리글 · 너비
        }
        m_grid.SetColumns(std::move(columns));                                                         // 모든 칸이 비워짐

        for (std::size_t row{}; row < m_weekLabels.size(); ++row)                                      // 주차마다 다시 채움
        {
            m_grid.SetCellText(row, COL_WEEK, m_weekLabels[row]);                                      // 주차 이름
            for (std::size_t index{ page.m_first }; index < page.m_last; ++index)                      // 보이는 캐릭터마다
            {
                m_grid.SetCellText(row, FIRST_CHAR_COL + index - page.m_first, m_scoreTexts[row * m_characterCount + index]);   // 낙원력
            }
            ApplyRowStyle(row);                                                                        // 칸 색 · 편집 여부
        }
        if (selectedWeek.has_value()) m_grid.SelectCell(*selectedWeek, page.m_last > page.m_first ? FIRST_CHAR_COL : COL_WEEK);   // 고른 주차 유지
    }

    // 앞 · 다음 캐릭터로 넘기기
    void TrackerView::MoveCharacterPage(bool isForward)
    {
        m_grid.CommitEdit();                                                                           // 편집 중이던 값부터 반영
        const std::size_t pageIndex{ FindCharacterPage() };                                            // 지금 쪽
        if (isForward ? pageIndex + 1 >= m_characterPages.size() : pageIndex == 0) return;             // 더 갈 곳 없음
        ShowCharacterPage(m_characterPages[isForward ? pageIndex + 1 : pageIndex - 1]);                // 표 다시 만들기
        InvalidateLayout();                                                                            // 버튼 상태 다시 계산
    }

    std::size_t TrackerView::FindCharacterPage() const noexcept   // 보던 캐릭터가 들어 있는 쪽 번호
    {
        for (std::size_t index{}; index < m_characterPages.size(); ++index)                            // 쪽마다
        {
            if (m_shownPage.m_first < m_characterPages[index].m_last) return index;                    // 보던 첫 캐릭터가 들어 있는 쪽
        }
        return 0;   // 없으면 첫 쪽
    }

    // 주차 열: 이번 주차 강조 / 현재 원정대: 입력 가능(어두운 바탕) / 원정대 제외 · 잠긴 주차: 읽기 전용 회색 / 통계: 청록 글자 (원본 열 스타일)
    void TrackerView::ApplyRowStyle(std::size_t row)
    {
        // 이번 주차는 주차 칸을 강조색으로
        const UI::GridCellStyle weekStyle{ m_currentWeek == row ? UI::GridCellStyle{ Theme::HIGHLIGHT_BACK_COLOR, Theme::HIGHLIGHT_TEXT_COLOR, Core::FontWeight::BOLD }
            : UI::GridCellStyle{ Theme::LABEL_BACK_COLOR, Theme::HEADER_TEXT_COLOR, Core::FontWeight::BOLD } };   // 주차 칸 모양
        m_grid.SetCellStyle(row, COL_WEEK, weekStyle);                                                 // 입력 표
        m_statsGrid.SetCellStyle(row, COL_WEEK, weekStyle);                                            // 통계 표

        const bool isWeekEditable{ IsEditableWeek(row) };                                              // 잠기지 않은 주차인지
        for (std::size_t index{ m_shownPage.m_first }; index < m_shownPage.m_last; ++index)            // 보이는 캐릭터마다
        {
            const std::size_t column{ FIRST_CHAR_COL + index - m_shownPage.m_first };                  // 표의 열
            const bool isEditable{ isWeekEditable && IsEditableCharacter(index) };                     // 입력 가능한 칸
            m_grid.SetCellEditable(row, column, isEditable);                                           // 편집 여부
            m_grid.SetCellStyle(row, column, isEditable ? UI::GridCellStyle{ Theme::INPUT_BACK_COLOR, Theme::TEXT_COLOR }   // 칸 바탕 · 글자색
                : UI::GridCellStyle{ Theme::READONLY_BACK_COLOR, Theme::MUTED_TEXT_COLOR });           // 고칠 수 있는 칸은 어두운 바탕
        }

        for (std::size_t column{ STAT_COL_TOTAL }; column < STAT_COLUMN_COUNT; ++column)               // 통계 칸마다
        {
            m_statsGrid.SetCellStyle(row, column, UI::GridCellStyle{ Theme::TOTAL_BACK_COLOR, Theme::TOTAL_TEXT_COLOR });   // 청록 글자
        }
    }

    // 낙원력 칸 편집 확정 → 해석해서 알림 (보기 좋은 형식으로 다시 쓰는 일은 받는 쪽이 ShowScore로)
    void TrackerView::HandleCellEdited(std::size_t row, std::size_t column, const std::wstring& text)
    {
        if (column < FIRST_CHAR_COL) return;                                                           // 주차 칸
        const std::size_t characterIndex{ m_shownPage.m_first + column - FIRST_CHAR_COL };             // 표의 열 → 캐릭터 번호
        if (!IsEditableCharacter(characterIndex) || !IsEditableWeek(row)) return;                      // 읽기 전용
        if (const auto onScoreEdited{ m_onScoreEdited }) onScoreEdited(row, characterIndex, ParseScore(text));   // 매니저에 알림
    }

    bool TrackerView::IsEditableCharacter(std::size_t characterIndex) const noexcept   // 현재 원정대라 낙원력을 고칠 수 있는지
    {
        return characterIndex < m_editableCount;   // 앞쪽 = 현재 원정대
    }

    bool TrackerView::IsEditableWeek(std::size_t row) const noexcept
    {
        if (!m_editableWeeks.has_value()) return true;                     // 기간 없는 시즌
        return row < m_editableWeeks->size() && (*m_editableWeeks)[row];  // 경계 검사 (목록 밖 주차는 잠금)
    }
}
