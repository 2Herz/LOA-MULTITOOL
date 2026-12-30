export module LostArkMultiTool.Views.TrackerView;

import std;
import LostArkMultiTool.Core.Platform;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Views.FinderViewBase;   // 부품 묶음 · 입력 전달 · 세로 스크롤 공통 바탕
import LostArkMultiTool.Views.PageLayout;
import LostArkMultiTool.Views.UI.Button;
import LostArkMultiTool.Views.UI.ComboBox;
import LostArkMultiTool.Views.UI.Grid;
import LostArkMultiTool.Views.UI.Label;
import LostArkMultiTool.Views.UI.LineChart;
import LostArkMultiTool.Views.UI.TextBox;

export namespace LostArkMultiTool::Views
{
    // 주차 하나의 통계 칸 (총합 · 평균 · 전주대비 · 첫주대비, 첫 주차는 증감률 없음)
    struct WeekStats
    {
        double m_total{};
        double m_average{};
        std::optional<double> m_previousRate;   // 전주대비(%)
        std::optional<double> m_firstRate;      // 첫주대비(%)
    };

    // 캐릭터별 낙원력 목록 한 줄 (저장된 주차 기록에서 계산한 값만)
    struct RosterEntry
    {
        std::wstring m_name;                 // 캐릭터 이름
        std::wstring m_detail;               // "직업 · Lv.1740.0" (원정대에서 빠졌으면 "원정대 제외")
        double m_score{};                    // 가장 최근에 기록한 낙원력
        std::optional<double> m_changeRate;  // 직전 기록 대비(%) (기록이 하나뿐이면 없음)
        std::vector<double> m_history;       // 최근 기록 (오래된 것부터, 추이 선 그래프용)
        std::optional<bool> m_isThisWeekDone;   // 이번 주차를 입력했는지 (이번 주차가 없거나 원정대 제외면 nullopt)
    };

    // 히어로 띠 · 시즌 요약 카드 내용 (매니저가 저장된 기록에서 계산)
    struct TrackerOverview
    {
        PageLayout::HeroCard m_hero;                     // 이번 주 진행 "N / M명"
        std::vector<PageLayout::KpiItem> m_kpis;         // 원정대 평균 · 가장 높은 낙원력 · 주차 총합 증감 · 마감까지
        std::vector<PageLayout::KeyValueRow> m_rows;     // 시즌 요약 (원정대 캐릭터 · 기록한 주차 · 시즌 최고 평균)
    };

    // 낙원력 트래커 화면 구성 (원본 Form1의 화면 부분)
    // 입력 표: 주차 | 현재 원정대(입력) | 원정대 제외(읽기 전용) → 글자가 잘리지 않는 만큼만 보이고 나머지 캐릭터는 [◀] [▶]로 넘김
    // 통계 표: 주차 | 총합 · 평균 · 전주대비 · 첫주대비 (캐릭터를 넘겨도 항상 보이게 따로 둠)
    // 부품 배치 · 표시 형식만 알고, 계산 · 저장 · API 요청 · 시즌 관리는 TrackerManager가 맡음
    // 캐릭터 번호(characterIndex) = 캐릭터 열 순서 (0부터, 앞쪽 editableCount개가 입력 가능한 현재 원정대)
    class TrackerView final : public FinderViewBase
    {
    public:
        explicit TrackerView(Core::Platform& platform);
        ~TrackerView() override;   // 정의는 .cpp에 (부품은 바탕 클래스가 정리)

        // ===== 사용자 동작 알림 (TrackerManager가 연결) =====
        void SetOnSyncRoster(std::function<void(const std::wstring& characterName)> onSyncRoster);
        void SetOnAddWeek(std::function<void()> onAddWeek);
        void SetOnAddSeason(std::function<void()> onAddSeason);
        void SetOnEditPeriod(std::function<void()> onEditPeriod);   // [시즌 기간] (기간이 있는 시즌의 시작일 · 종료일 바꾸기)
        void SetOnUnlockWeek(std::function<void()> onUnlockWeek);   // [지난 주차 수정] (고른 지난 주차를 확인 후 잠깐 풀기)
        void SetOnSeasonSelected(std::function<void()> onSeasonSelected);
        void SetOnChartRangeChanged(std::function<void()> onChartRangeChanged);   // 추이 그래프 기간(4 · 8 · 12주) 선택이 바뀜
        // 낙원력 칸 편집 확정 (score = nullopt면 숫자가 아님 → 받는 쪽이 안내하고 원래 값을 다시 씀, 빈칸 = 0 = 미기록)
        void SetOnScoreEdited(std::function<void(std::size_t weekIndex, std::size_t characterIndex, std::optional<double> score)> onScoreEdited);

        // ===== 시즌 선택 =====
        void SetSeasonItems(std::vector<std::wstring> items, std::optional<std::size_t> selectedIndex);
        [[nodiscard]] std::optional<std::size_t> GetSelectedSeasonIndex() const noexcept;

        // ===== 표 =====
        // 캐릭터 열 다시 만들기 (headers = 캐릭터 열 머리글, 앞쪽 editableCount개는 입력 가능 · 나머지는 원정대 제외 열)
        void SetCharacterColumns(std::vector<std::wstring> headers, std::size_t editableCount);
        void SetWeekCount(std::size_t weekCount);   // 행 수 = 주차 수 (칸 색 · 편집 가능 여부도 다시 정함)
        void ShowWeekLabel(std::size_t weekIndex, std::wstring label);
        void ShowScore(std::size_t weekIndex, std::size_t characterIndex, double score);
        void ShowStats(std::size_t weekIndex, const WeekStats& stats);
        void CommitEdit();   // 편집 중인 칸 확정 (동기화 · 주차 추가 · 시즌 전환 전)

        // ===== 시즌 기간 (주차 잠금) =====
        // editableWeeks: 주차마다 입력 가능 여부 (nullopt = 기간 없는 시즌 → 모든 주차 입력 가능), currentWeek = 이번 주차 (주차 열 강조)
        void SetWeekLock(std::optional<std::vector<bool>> editableWeeks, std::optional<std::size_t> currentWeek);
        void FocusWeek(std::size_t weekIndex);                         // 그 주차의 첫 캐릭터 칸을 고르고 표 안에서 보이게 스크롤
        [[nodiscard]] std::optional<std::size_t> GetSelectedWeek() const noexcept;
        void SetPeriodMode(bool hasPeriod);                            // 기간 있음: [주차 추가] 끔 · [시즌 기간] · [지난 주차 수정] 켬
        void SetScheduleText(std::wstring text);                       // 입력 줄 아래 안내 줄 (빈 글자면 줄을 숨김)

        // ===== 그래프 · 버튼 상태 =====
        void SetChart(std::wstring title, std::vector<UI::ChartPoint> points);
        [[nodiscard]] std::optional<std::size_t> GetChartWeekLimit() const noexcept;   // 그래프에 보일 최근 주차 수 (nullopt = 전체)

        // ===== 요약 (히어로 띠 · 시즌 요약 · 캐릭터별 목록) =====
        void SetOverview(TrackerOverview overview);                    // 히어로 · KPI · 시즌 요약
        void SetRoster(std::vector<RosterEntry> entries);              // 낙원력 높은 순으로 받음 (검색어로 걸러서 보여 줌)
        void SetSyncBusy(bool isBusy);

        // ===== 프레임 (갱신 · 입력 · 커서 · 포커스는 FinderViewBase가 맡음) =====
        void Render(Core::Renderer& renderer, const Core::RectF& contentArea) override;   // 카드 · 히어로 띠 · 부품 그리기

    private:
        // 화면 한 쪽에 보이는 캐릭터 열 범위 [m_first, m_last)
        struct CharacterPage
        {
            std::size_t m_first{};   // 첫 캐릭터 번호
            std::size_t m_last{};    // 마지막 캐릭터의 다음 번호

            [[nodiscard]] bool operator==(const CharacterPage& other) const noexcept = default;   // 범위가 같은지
        };

        void SetupInputs();                                                           // 입력 줄 버튼 · 시즌 목록 연결 (생성자에서 한 번)
        void SetupRoster();                                                           // 검색 · 목록 · 통계 표 · 그래프 기간 준비 (생성자에서 한 번)
        [[nodiscard]] float PlacePage(Core::RectF area, float viewHeight) override;   // 부품 · 카드 배치 (내용 아래쪽 y를 돌려줌)
        void PlaceFields(Core::RectF& area);                                          // 입력 줄 + 마감 안내 줄
        void PlaceRecordCard(Core::RectF& area, float viewBottom);                    // 주차별 입력 표 카드
        void PlaceDetailCards(Core::RectF area);                                      // 캐릭터별 목록 · 추이 · 시즌 요약 · 주차별 통계
        void RenderCards(Core::Renderer& renderer) const;                             // 카드 바탕 · 제목 · 안내

        // ===== 캐릭터 열 넘기기 =====
        void UpdateCharacterPages(float columnsWidth);           // 이 너비에 들어가는 만큼씩 캐릭터를 나눔 (보이는 범위가 달라지면 표를 다시 만듦)
        void ShowCharacterPage(const CharacterPage& page);       // 이 범위의 캐릭터 열로 입력 표를 다시 만듦 (고른 주차는 유지)
        void MoveCharacterPage(bool isForward);                  // [◀] [▶] (편집 중이면 확정한 뒤)
        [[nodiscard]] std::size_t FindCharacterPage() const noexcept;   // 지금 보이는 첫 캐릭터가 들어 있는 쪽 번호

        void ApplyRowStyle(std::size_t row);   // 한 행의 칸 색 · 편집 가능 여부
        void HandleCellEdited(std::size_t row, std::size_t column, const std::wstring& text);   // 낙원력 칸 편집 확정
        void RebuildRoster();                    // 검색어에 맞는 캐릭터만 목록 표에 채우기

        [[nodiscard]] bool IsEditableCharacter(std::size_t characterIndex) const noexcept;   // 현재 원정대 캐릭터인지
        [[nodiscard]] bool IsEditableWeek(std::size_t row) const noexcept;   // 주차 잠금 (기간 없는 시즌이면 항상 true)

        // 부품은 m_host가 소유 (참조는 배치 · 값 설정용, 추가 순서 = Tab 이동 순서)
        UI::TextBox& m_nameBox;
        UI::Button& m_syncButton;
        UI::Button& m_addWeekButton;
        UI::Button& m_addSeasonButton;
        UI::ComboBox& m_seasonBox;
        UI::Button& m_periodButton;      // [시즌 기간]
        UI::Button& m_unlockButton;      // [지난 주차 수정]
        UI::Label& m_scheduleLabel;      // 이번 주 입력 마감 안내
        UI::Button& m_previousButton;    // 앞 캐릭터 열 (◀)
        UI::Button& m_nextButton;        // 다음 캐릭터 열 (▶)
        UI::Grid& m_grid;                // 주차별 입력 표
        UI::TextBox& m_searchBox;        // 캐릭터 이름 · 직업 검색
        UI::Button& m_clearButton;       // 검색어 지우기 (✕)
        UI::Grid& m_rosterGrid;          // 캐릭터별 낙원력 목록 (읽기 전용)
        UI::ComboBox& m_rangeBox;        // 추이 그래프 기간
        UI::LineChart& m_chart;
        UI::Grid& m_statsGrid;           // 주차별 통계 (읽기 전용)

        // 입력 표 내용 (보이지 않는 캐릭터까지 모두 보관 → 넘길 때 다시 채움)
        std::vector<std::wstring> m_characterHeaders;       // 캐릭터 열 머리글
        std::vector<std::wstring> m_weekLabels;             // 주차 이름
        std::vector<std::wstring> m_scoreTexts;             // 낙원력 글자 (주차 우선 순서: 주차 × 캐릭터 수 + 캐릭터)
        std::vector<CharacterPage> m_characterPages;        // 지금 너비에서 나눈 쪽들 (항상 1개 이상)
        CharacterPage m_shownPage;                          // 지금 표에 보이는 범위
        std::size_t m_characterCount{};   // 캐릭터 열 수 (현재 원정대 + 원정대 제외)
        std::size_t m_editableCount{};    // 그중 입력 가능한 현재 원정대 열 수
        std::optional<std::vector<bool>> m_editableWeeks;   // 주차 잠금 (nullopt = 잠금 없음)
        std::optional<std::size_t> m_currentWeek;           // 이번 주차 (강조)

        // 카드 영역 (PlacePage에서 계산, Render에서 그림)
        Core::RectF m_nameLabelBounds;              // "대표 캐릭터" 작은 글자 자리
        Core::RectF m_seasonLabelBounds;            // "시즌" 작은 글자 자리
        Core::RectF m_heroBounds;                   // 히어로 띠
        PageLayout::TableCard m_recordCard;         // 주차별 낙원력 입력 카드
        Core::RectF m_pageTextBounds;               // [◀] [▶] 사이 "1 ~ 8 / 14명"
        PageLayout::TableCard m_rosterCard;         // 캐릭터별 낙원력 카드
        Core::RectF m_growthBounds;                 // 평균 낙원력 추이 카드
        Core::RectF m_summaryBounds;                // 시즌 요약 카드
        PageLayout::TableCard m_statsCard;          // 주차별 통계 카드

        TrackerOverview m_overview;                 // 히어로 · KPI · 시즌 요약 내용
        std::wstring m_chartText;                   // 그래프 제목 (기록이 없으면 안내 문구)
        bool m_hasChartPoints{};                    // 그릴 기록이 있는지
        std::vector<RosterEntry> m_rosterEntries;         // 목록 전체 (검색 전)
        std::size_t m_shownRosterCount{};                 // 검색어에 맞아 보이는 수

        std::function<void(const std::wstring&)> m_onSyncRoster;
        std::function<void()> m_onAddWeek;
        std::function<void()> m_onAddSeason;
        std::function<void()> m_onEditPeriod;
        std::function<void()> m_onUnlockWeek;
        std::function<void()> m_onSeasonSelected;
        std::function<void()> m_onChartRangeChanged;
        std::function<void(std::size_t, std::size_t, std::optional<double>)> m_onScoreEdited;
    };
}

// 모듈 내부에서만 쓰는 상수 · 함수 (내보내지 않음: 화면 구현 파일들이 함께 씀)
namespace LostArkMultiTool::Views::TrackerViewParts
{
    // ===== 통계 표 열 =====
    inline constexpr std::size_t STAT_COLUMN_COUNT{ 5 };     // 열 수

    // 열마다 가장 긴 글자(맑은 고딕으로 잰 너비) + 칸 여백 20이 들어가는 너비 (DIP, 남는 너비는 이 비율로 나눔)
    inline constexpr float WEEK_COLUMN_WIDTH{ 66.0f };        // "12주차" 굵게 44
    inline constexpr float CHARACTER_COLUMN_WIDTH{ 92.0f };   // 머리글 "(Lv.1740.83)" 69, 값 "9,999,999" 60
    inline constexpr float PAST_COLUMN_WIDTH{ 178.0f };       // 원정대 제외 캐릭터 이름 12자 156
    inline constexpr std::array<float, STAT_COLUMN_COUNT> STAT_WIDTHS{ WEEK_COLUMN_WIDTH, 92.0f, 84.0f, 92.0f, 92.0f };   // "99,999,999" 68 · "9,999,999" 60 · 머리글 71

    // ===== 캐릭터별 목록 표 열 =====
    inline constexpr std::size_t ROSTER_COLUMN_COUNT{ 7 };    // 열 수
    inline constexpr std::array<float, ROSTER_COLUMN_COUNT> ROSTER_WIDTHS{ 40.0f, 224.0f, 166.0f, 66.0f, 86.0f, 92.0f, 84.0f };   // "01" · 배지 34 + 이름 12자 168 · "홀리나이트 · Lv.1,740.8" 144 · 머리글 44 · "9,999,999" 굵게 64 · "+1,234.5%" 굵게 70 · 추이 선

    // ===== 배치 (DIP) =====
    inline constexpr float HEADER_HEIGHT{ 44.0f };              // 두 줄 머리글 "직업\n(Lv.1740)"
}
