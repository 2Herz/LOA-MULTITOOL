export module LostArkMultiTool.Views.GemFinderView;

import std;
import LostArkMultiTool.Core.Input;
import LostArkMultiTool.Core.Platform;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Models.GemCatalog;
import LostArkMultiTool.Models.GemQuote;
import LostArkMultiTool.Views.MarketFinderViewBase;   // 갱신 버튼 · 자동 갱신 체크 · 프레임 전달 공통 바탕
import LostArkMultiTool.Views.PageLayout;
import LostArkMultiTool.Views.UI.Button;
import LostArkMultiTool.Views.UI.CheckBox;
import LostArkMultiTool.Views.UI.ComboBox;
import LostArkMultiTool.Views.UI.ControlHost;
import LostArkMultiTool.Views.UI.Grid;
import LostArkMultiTool.Views.UI.Label;
import LostArkMultiTool.Views.UI.LineChart;
import LostArkMultiTool.Views.UI.TextBox;

export namespace LostArkMultiTool::Views
{
    // 알림 목록 한 행의 상태 (위에서부터 순서대로 판정, 원본 FillAlarmRow)
    enum class AlarmState
    {
        ALARM_OUT_OF_RANGE,   // 조회 범위 밖 (삭제 권장)
        ALARM_NOT_CHECKED,    // 이번 실행에서 아직 확인 전
        ALARM_REACHED,        // 목표가 도달
        ALARM_WAITING         // 대기
    };

    // 알림 목록 한 행
    struct AlarmRow
    {
        std::wstring m_name;                          // "10레벨 겁화"
        std::int64_t m_targetPrice{};
        std::optional<std::int64_t> m_currentPrice;   // 없으면 "-"
        AlarmState m_state{ AlarmState::ALARM_NOT_CHECKED };
    };

    // 상단 바 호출 한도 글자의 강조 정도
    enum class RateLimitLevel
    {
        RATE_NORMAL,    // 기본 글자색
        RATE_CAUTION,   // 예상 호출량이 한도에 가까움 (주황)
        RATE_ALERT      // 일시정지 · 한도 보호 중 (빨강)
    };

    // 최저가 표 정렬 기준 (정렬 콤보 상자 항목 순서와 같음)
    enum class GemSortOrder
    {
        SORT_PRICE_DESC,    // 현재 최저가 높은 순 (기본)
        SORT_PRICE_ASC,     // 현재 최저가 낮은 순
        SORT_CHANGE_DESC,   // 전일 대비 변동률 높은 순
        SORT_CHANGE_ASC     // 전일 대비 변동률 낮은 순
    };

    // 최저가 표 한 행 = 보석 하나 (레벨 × 종류, 값이 없으면 "-")
    struct GemRow
    {
        Models::GemSelection m_gem;                    // 종류 + 레벨 (행을 누르면 그래프 · 알림 대상)
        std::wstring m_name;                           // "10레벨 겁화의 보석"
        std::wstring m_typeText;                       // 분류 칩 글자 "겁화"
        std::optional<std::int64_t> m_price;           // 현재 최저가 (없으면 조회 전이거나 매물 없음)
        bool m_isQueried{};                            // 이번 실행에서 조회했는지 ("-" / "매물 없음" 구분)
        std::optional<std::int64_t> m_diff;            // 직전 전체 갱신 대비 등락
        std::optional<std::int64_t> m_yesterdayPrice;  // 전일 최저가 (일별 기록, 없으면 "-")
        std::optional<double> m_changeRate;            // 전일 최저가 대비 변동률(%)
        std::vector<double> m_trend;                   // 추이 선 값 (일별 최저가 기록 중 최근 날짜들)
        std::optional<std::int64_t> m_nextLevelDiff;   // 다음 레벨 최저가 - 이 보석 최저가 (한쪽이라도 시세가 없거나 최고 레벨이면 nullopt)
    };

    // 히어로 띠의 원본 값 = 표에서 고른 보석(그래프 보석) 하나 (화면이 문구 · 색을 정함)
    struct GemFocus
    {
        std::wstring m_name;                           // "10레벨 광휘" (고른 보석이 없으면 빈 글자)
        std::optional<std::int64_t> m_price;           // 현재 최저가
        bool m_isQueried{};                            // 조회했는지 ("아직 조회 전" / "매물 없음" 구분)
        std::optional<double> m_changeRate;            // 전일 최저가 대비 변동률(%)
        std::optional<std::int64_t> m_targetPrice;     // 이 보석에 걸어 둔 알림의 목표가 (없으면 nullopt)
        int m_level{};                                 // 레벨 (차액 설명 "10 → 11레벨")
        bool m_hasNextLevel{};                         // 한 레벨 위 보석이 조회 대상인지 (최고 레벨이면 false)
        bool m_isPairQueried{};                        // 이 보석과 다음 레벨을 둘 다 조회했는지 (차액이 없는 이유 구분)
        std::optional<std::int64_t> m_nextLevelDiff;   // 다음 레벨까지 차액
        std::size_t m_alarmCount{};                    // 걸어 둔 알림 수
        std::size_t m_reachedCount{};                  // 그중 목표가에 도달한 수
    };

    // 전체 시세 통계의 원본 값 (히어로 띠 · 표 제목 줄 · 표 아래 줄에 나눠 보임, 화면이 형식 · 색을 정함)
    struct GemStats
    {
        std::size_t m_queriedCount{};          // 이번 실행에서 조회한 보석 수
        std::size_t m_listedCount{};           // 그중 매물이 있는 수
        std::optional<double> m_averageRate;   // 전일 최저가 대비 평균 변동률(%) (계산할 수 있는 보석이 없으면 nullopt)
        std::wstring m_topName;                // 현재 최저가가 가장 비싼 보석 이름 (없으면 빈 글자)
        std::int64_t m_topPrice{};             // 그 보석의 현재 최저가
        std::wstring m_updatedText;            // 마지막 갱신 시각 글자 (아직 조회 전이면 빈 글자)
    };

    // 보석 최저가 검색기 화면 구성 (원본 MainForm의 화면 부분)
    // 부품 배치 · 표시 형식만 알고, 조회 · 알림 판정 · 저장 · 검색 · 정렬 · 자동 갱신 일정은 GemFinderManager가 맡음
    // 위에서부터: 입력 줄 → 상태 줄 → 히어로 띠(고른 보석 최저가) → 최저가 표 | 그래프 · 목표가 알림 (좁으면 표 아래로), 길면 세로 스크롤
    // 갱신 버튼 · 자동 갱신 체크 · 프레임 전달은 MarketFinderViewBase, 스크롤은 FinderViewBase가 맡음
    class GemFinderView : public MarketFinderViewBase
    {
    public:
        explicit GemFinderView(Core::Platform& platform);
        ~GemFinderView() override;

        // ===== 사용자 동작 알림 (GemFinderManager가 연결) =====
        void SetOnIntervalChanged(std::function<void()> onIntervalChanged);
        void SetOnFilterChanged(std::function<void()> onFilterChanged);   // 검색어 · 분류 · 정렬이 바뀜
        void SetOnPriceCellClicked(std::function<void(const Models::GemSelection& gem)> onPriceCellClicked);   // 표의 행을 누름
        void SetOnAlarmSelected(std::function<void(std::size_t alarmIndex)> onAlarmSelected);
        void SetOnAddAlarm(std::function<void()> onAddAlarm);
        void SetOnRemoveAlarm(std::function<void()> onRemoveAlarm);
        void SetOnChartGemChanged(std::function<void()> onChartGemChanged);

        // ===== 상단 바 =====
        void SetIntervals(int watchSeconds, int fullMinutes);   // 코드에서 바꿈 (알림 없음, 선택지에 없으면 첫 항목)
        [[nodiscard]] int GetWatchIntervalSeconds() const noexcept;
        [[nodiscard]] int GetFullIntervalMinutes() const noexcept;
        void SetStatusText(std::wstring text) override;
        void SetRateLimitText(std::wstring text, RateLimitLevel level);

        // ===== 검색 · 분류 · 정렬 =====
        [[nodiscard]] const std::wstring& GetSearchText() const noexcept;
        [[nodiscard]] std::optional<std::string> GetCategoryTypeName() const;   // 고른 분류의 보석 종류 이름 (전체 분류면 nullopt)
        [[nodiscard]] GemSortOrder GetSortOrder() const noexcept;

        // ===== 최저가 표 =====
        void ShowRows(const std::vector<GemRow>& rows, std::size_t totalCount);   // totalCount = 거르기 전 전체 보석 수 (빈 안내 문구 선택용)
        void SetStats(GemStats stats);                                             // 평균 변동률 · 최고가 보석 · 마지막 갱신
        void SetFocusGem(GemFocus focus);                                          // 히어로 띠에 보일 보석

        // ===== 알림 =====
        void ShowAlarms(const std::vector<AlarmRow>& rows);
        [[nodiscard]] std::optional<std::size_t> GetSelectedAlarmIndex() const noexcept;
        void SelectAlarm(std::optional<std::size_t> alarmIndex);   // 코드에서 바꿈 (알림 없음)

        [[nodiscard]] std::optional<Models::GemSelection> GetAlarmGem() const;
        void SelectAlarmGem(const Models::GemSelection& gem);
        [[nodiscard]] std::int64_t GetTargetPrice() const noexcept;   // 비었거나 읽을 수 없으면 0 (최대값으로 제한)
        void SetTargetPrice(std::int64_t targetPrice);

        // ===== 그래프 =====
        [[nodiscard]] std::optional<Models::GemSelection> GetChartGem() const;
        void SelectChartGem(const Models::GemSelection& gem);
        void SetChart(std::wstring title, std::vector<UI::ChartPoint> points);

        // ===== 프레임 =====
        void Render(Core::Renderer& renderer, const Core::RectF& contentArea) override;

    protected:
        [[nodiscard]] float PlacePage(Core::RectF area, float viewHeight) override;   // 부품 · 카드 놓기 → 내용 아래쪽 y

    private:
        void SetupFilters();                                                       // 갱신 주기 · 검색 · 분류 · 정렬 준비 (생성자에서 한 번)
        void SetupAlarm(const std::vector<std::wstring>& gemItems);                // 알림 입력칸 · 표 준비 (gemItems = 보석 목록 항목)
        void SetupChart(const std::vector<std::wstring>& gemItems);                // 그래프 준비 (gemItems = 보석 목록 항목)
        void PlaceInputs(Core::RectF& area);                                       // 입력 줄 · 상태 줄 (쓴 만큼 area가 줄어듦)
        void PlaceAlarmCard(const Core::RectF& card);                              // 알림 카드 안쪽
        void PlaceChartCard(const Core::RectF& card);                              // 그래프 카드 안쪽
        [[nodiscard]] float GetAlarmCardHeight() const noexcept;                   // 알림 수에 맞춘 카드 높이
        void NotifyFilterChanged() const;
        void SyncRowSelection();   // 표에서 그래프 보석의 행을 선택 상태로 (정렬 · 검색으로 순서가 바뀌어도 따라감)
        [[nodiscard]] PageLayout::HeroCard BuildHero() const;                      // 고른 보석 → 히어로 문구
        [[nodiscard]] std::vector<PageLayout::KpiItem> BuildKpiItems() const;      // 한 레벨 올리기 · 알림 · 평균 변동률 · 마지막 갱신
        void RenderCards(Core::Renderer& renderer) const;                          // 부품 아래에 깔리는 것 (이름 · 히어로 · 카드 바탕 · 제목)
        void RenderTableExtras(Core::Renderer& renderer) const;                    // 표가 차지하지 않는 자리의 글자 (표 아래 줄 · 빈 안내)
        [[nodiscard]] std::optional<std::size_t> FindGemIndex(const Models::GemSelection& gem) const;

        std::vector<Models::GemSelection> m_gems;      // 보석 콤보 상자 항목 순서 (겁화 10 ~ 7, 작열 10 ~ 7)
        std::vector<Models::GemSelection> m_rowGems;   // 표 행 순서대로의 보석 (검색 · 정렬 결과와 같은 순서)

        // 부품은 m_host(FinderViewBase)가 소유 (참조는 배치 · 값 설정용, 추가 순서 = Tab 이동 순서)
        UI::Button& m_refreshButton;
        UI::CheckBox& m_autoRefreshBox;
        UI::ComboBox& m_watchIntervalBox;
        UI::ComboBox& m_fullIntervalBox;
        UI::TextBox& m_searchBox;
        UI::Button& m_clearButton;      // 검색어 한 번에 지우기 (✕)
        UI::ComboBox& m_categoryBox;    // 분류 (전체 분류 / 겁화 / 작열)
        UI::ComboBox& m_sortBox;
        UI::Label& m_statusLabel;
        UI::Label& m_rateLimitLabel;
        UI::Grid& m_priceGrid;
        UI::ComboBox& m_alarmGemBox;
        UI::TextBox& m_targetPriceBox;
        UI::Button& m_addAlarmButton;
        UI::Button& m_removeAlarmButton;
        UI::Grid& m_alarmGrid;
        UI::ComboBox& m_chartGemBox;
        UI::LineChart& m_chart;

        std::vector<PageLayout::FieldLabel> m_fieldLabels;   // 입력 줄 칸 자리 (FIELD_NAMES 순서)
        Core::RectF m_heroBounds;                // 히어로 띠
        PageLayout::TableCard m_priceCard;       // 최저가 표 카드
        PageLayout::TableCard m_alarmTable;      // 알림 카드 안의 알림 표 (m_bounds는 입력 두 줄 아래부터)
        Core::RectF m_alarmCardBounds;           // 목표가 알림 카드
        Core::RectF m_chartCardBounds;           // 시세 기록 그래프 카드
        GemStats m_stats;                        // 전체 시세 통계
        GemFocus m_focus;                        // 히어로 띠에 보일 보석
        std::wstring m_chartTitle;               // 그래프 카드 제목 (기록이 없으면 안내 문구)
        bool m_hasChartPoints{};                 // 그래프에 그릴 기록이 있는지
        std::size_t m_alarmCount{};              // 알림 표 행 수
        bool m_hasOutOfRangeAlarm{};             // "범위 밖" 알림이 있는지 (표 아래에 뜻을 풀어 씀)
        std::size_t m_rowCount{};                // 지금 표에 보이는 행 수
        std::size_t m_totalCount{};              // 거르기 전 전체 보석 수

        std::function<void()> m_onIntervalChanged;
        std::function<void()> m_onFilterChanged;
        std::function<void(const Models::GemSelection&)> m_onPriceCellClicked;
        std::function<void(std::size_t)> m_onAlarmSelected;
        std::function<void()> m_onAddAlarm;
        std::function<void()> m_onRemoveAlarm;
        std::function<void()> m_onChartGemChanged;
    };
}

// 모듈 내부에서만 쓰는 상수 · 함수 (내보내지 않음: 화면 구현 파일들이 함께 씀)
namespace LostArkMultiTool::Views::GemFinderViewParts
{
    // ===== 최저가 표 (행 = 보석 하나, 레벨 × 종류) =====

    // 열 너비 = 가장 긴 글자(맑은 고딕 실측, DIP) + 칸 좌우 여백 20 → 합계가 표 최소 너비
    inline constexpr float NAME_COLUMN_WEIGHT{ 180.0f };      // 배지 24 + 간격 10 + "12레벨 성휘의 보석" 굵게 124 + 20
    inline constexpr float TYPE_COLUMN_WEIGHT{ 66.0f };       // "성휘" 28 + 칩 안쪽 여백 16 + 20
    inline constexpr float CURRENT_COLUMN_WEIGHT{ 187.0f };   // "99,999,999 (▲9,999,999)" 굵게 166 + 20
    inline constexpr float YESTERDAY_COLUMN_WEIGHT{ 92.0f };  // 머리글 "전일 최저가" 70 + 20
    inline constexpr float CHANGE_COLUMN_WEIGHT{ 78.0f };     // "+100.0%" 56 + 20
    inline constexpr float NEXT_COLUMN_WEIGHT{ 104.0f };      // 머리글 "다음 레벨까지" 83 + 20
    inline constexpr float TREND_COLUMN_WEIGHT{ 84.0f };      // 추이 선 64 + 20

    // ===== 알림 표 =====
    inline constexpr float ALARM_GEM_WEIGHT{ 98.0f };         // "10레벨 광휘" 77 + 20
    inline constexpr float ALARM_TARGET_WEIGHT{ 89.0f };      // "99,999,999" 68 + 20
    inline constexpr float ALARM_CURRENT_WEIGHT{ 91.0f };     // 머리글 "현재 최저가" 70 + 20
    inline constexpr float ALARM_STATE_WEIGHT{ 68.0f };       // "확인 전" · "범위 밖" 47 + 20

    // ===== 글자 =====
    inline constexpr std::wstring_view NO_LISTING_TEXT{ L"매물 없음" };

    [[nodiscard]] std::wstring FormatAmount(std::int64_t value);   // 골드 금액 "12,345"
}
