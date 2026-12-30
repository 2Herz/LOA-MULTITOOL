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
import LostArkMultiTool.Views.ViewCommon;   // 낙원력 칸 글자 · 목록 항목 (화면 공용)

namespace LostArkMultiTool::Views
{
    using namespace TrackerViewParts;   // 두 구현 파일이 함께 쓰는 모듈 내부 상수 · 함수 (.ixx에 선언)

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
        constexpr std::array<std::wstring_view, STAT_COLUMN_COUNT> STAT_HEADERS{ L"주차", L"총합", L"평균", L"전주대비(%)", L"첫주대비(%)" };   // 머리글

        constexpr int SCORE_DECIMALS{ 0 };   // 원본 "N0"
        constexpr int RATE_DECIMALS{ 1 };    // 원본 증감률 소수 첫째 자리
        constexpr double UNRECORDED_SCORE{ 0.0 };

        // ===== 글자 =====
        constexpr std::wstring_view WEEK_HEADER{ L"주차" };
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
        constexpr std::wstring_view PREVIOUS_TEXT{ L"◀" };                                       // 앞 캐릭터
        constexpr std::wstring_view NEXT_TEXT{ L"▶" };                                           // 다음 캐릭터
        constexpr std::wstring_view DONE_TEXT{ L"완료" };                                        // 이번 주차 입력함
        constexpr std::wstring_view LEFT_TEXT{ L"남음" };                                        // 이번 주차 입력 전
        constexpr std::array<std::wstring_view, 4> RANGE_ITEMS{ L"전체 주차", L"최근 4주", L"최근 8주", L"최근 12주" };
        constexpr std::array<std::size_t, 4> RANGE_WEEKS{ 0, 4, 8, 12 };                   // 선택 번호 → 주차 수 (0 = 전체)
        constexpr std::size_t ROSTER_COL_RANK{ 0 };        // 순위
        constexpr std::size_t ROSTER_COL_NAME{ 1 };        // 캐릭터
        constexpr std::size_t ROSTER_COL_DETAIL{ 2 };      // 직업 · 레벨
        constexpr std::size_t ROSTER_COL_WEEK{ 3 };        // 이번 주 입력 여부
        constexpr std::size_t ROSTER_COL_SCORE{ 4 };       // 가장 최근 낙원력
        constexpr std::size_t ROSTER_COL_RATE{ 5 };        // 전주 대비
        constexpr std::size_t ROSTER_COL_TREND{ 6 };       // 추이 선
        constexpr std::array<std::wstring_view, ROSTER_COLUMN_COUNT> ROSTER_HEADERS{ L"#", L"캐릭터", L"직업 · 레벨", L"이번 주", L"낙원력", L"전주 대비", L"추이" };   // 머리글
        constexpr std::wstring_view RANK_FORMAT{ L"{:02}" };
        constexpr std::wstring_view SIGNED_RATE_FORMAT{ L"{}{}%" };
        constexpr std::wstring_view PLUS_SIGN{ L"+" };
        constexpr std::array<Core::Color, 5> BADGE_COLORS{ Theme::ACCENT_COLOR, Theme::GEM_CHART_LINE_COLOR, Theme::HIGHLIGHT_TEXT_COLOR,
            Theme::DOWN_TEXT_COLOR, Theme::SPARKLINE_DOWN_COLOR };   // 순위마다 돌아가며 쓰는 이니셜 배지 색

        // ===== 배치 (DIP) =====
        constexpr Core::TextStyle SCHEDULE_TEXT_STYLE{ Theme::FONT_SIZE_NORMAL, Core::FontWeight::BOLD, Core::TextAlign::LEADING };   // 마감 안내

        constexpr std::size_t FIRST_BADGE_CHARACTER{ 0 };   // 이니셜 배지에 쓸 글자 위치

        // 낙원력 글자 해석: 빈칸 = 0(미기록), 천 단위 콤마 허용, 숫자가 아니면 nullopt (원본 TryParseScore)
        [[nodiscard]] std::optional<double> ParseScore(std::wstring_view text)
        {
            std::string digits;
            for (const wchar_t character : text)
            {
                if (character == L',' || character == L' ') continue;
                if (!ViewCommon::IsDecimalCharacter(character)) return std::nullopt;   // 숫자가 아닌 글자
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

        SetupInputs();   // 원정대 동기화 · 주차 · 시즌 버튼
        SetPeriodMode(false);   // 처음엔 기간 없는 시즌 기준 (매니저가 시즌을 고르면 다시 정함)

        SetupRoster();   // 검색 · 목록 · 통계 · 그래프 기간

        // 표: 두 줄 머리글 + 숫자 칸 (IME 끔 → 한/영 상태와 상관없이 숫자 입력)
        m_grid.SetRowHeight(Theme::GRID_ROW_HEIGHT_COMPACT);   // 칸이 많은 입력 표
        m_grid.SetHeaderHeight(HEADER_HEIGHT);
        m_grid.SetEditInput(false, ViewCommon::IsDecimalCharacter);   // 숫자 · 콤마 · 소수점만 (IME 끔)
        m_grid.SetOnCellEdited([this](std::size_t row, std::size_t column, const std::wstring& text) { HandleCellEdited(row, column, text); });

        // 그래프: 원본 낙원력 그래프 (주황 곡선 + "평균 N" + 직전 기록 대비 + 최고 기록선)
        m_chart.SetSeriesColor(Theme::PARADISE_CHART_LINE_COLOR);
        m_chart.SetValuePrefix(std::wstring{ CHART_VALUE_PREFIX });
        m_chart.SetChangeShown(true);
        m_chart.SetPeakLineShown(true);

        SetCharacterColumns({}, 0);
    }

    TrackerView::~TrackerView() = default;

    // 입력 줄 버튼 · 시즌 목록 연결 (생성자에서 한 번)
    void TrackerView::SetupInputs()
    {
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
    }

    // 캐릭터 검색 · 목록 · 통계 표 · 그래프 기간 준비 (생성자에서 한 번)
    void TrackerView::SetupRoster()
    {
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
        m_rangeBox.SetItems(ViewCommon::MakeItems(RANGE_ITEMS));
        m_rangeBox.SetSelectedIndex(std::size_t{ 0 });
        m_rangeBox.SetOnSelectionChanged([this]
        {
            if (const auto onChartRangeChanged{ m_onChartRangeChanged }) onChartRangeChanged();
        });
    }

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
