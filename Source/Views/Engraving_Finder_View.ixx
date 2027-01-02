export module LostArkMultiTool.Views.EngravingFinderView;

import std;
import LostArkMultiTool.Core.Input;
import LostArkMultiTool.Core.Platform;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Views.MarketAlarmCard;        // 목표가 알림 카드
import LostArkMultiTool.Views.MarketFinderViewBase;   // 갱신 버튼 · 자동 갱신 체크 · 프레임 전달 공통 바탕
import LostArkMultiTool.Views.PageLayout;
import LostArkMultiTool.Views.UI.Button;
import LostArkMultiTool.Views.UI.CheckBox;
import LostArkMultiTool.Views.UI.ComboBox;
import LostArkMultiTool.Views.UI.ControlHost;
import LostArkMultiTool.Views.UI.Grid;
import LostArkMultiTool.Views.UI.LineChart;
import LostArkMultiTool.Views.UI.TextBox;

export namespace LostArkMultiTool::Views
{
    // 시세 표 정렬 기준 (정렬 콤보 상자 항목 순서와 같음)
    enum class EngravingSortOrder
    {
        SORT_PRICE_DESC,    // 현재 최저가 높은 순 (기본)
        SORT_PRICE_ASC,     // 현재 최저가 낮은 순
        SORT_CHANGE_DESC,   // 전일 대비 상승률 높은 순
        SORT_CHANGE_ASC,    // 전일 대비 하락률 높은 순
        SORT_NAME           // 이름 가나다 순
    };

    // 시세 표 한 행 (값이 0이면 "-"로 표시)
    struct EngravingRow
    {
        std::wstring m_name;
        double m_currentMinPrice{};
        std::optional<double> m_diff;             // 직전 갱신 대비 등락 (없으면 등락 표시 없음)
        double m_yesterdayAvgPrice{};
        double m_recentPrice{};
        std::optional<double> m_dayChangeRate;    // 전일 평균가 대비 변동률(%)
        std::string m_key;                        // 일별 기록을 찾는 키 (UTF-8 각인서 이름, 화면에는 표시하지 않음)
        std::vector<double> m_trend;              // 추이 선 값 (일별 최저가 기록 중 최근 날짜들, 2개 미만이면 선을 그리지 않음)
        bool m_isFavorite{};                      // 즐겨찾기 각인서인지 (이름 앞 ★, 표 맨 위)
    };

    // 히어로 띠 오른쪽 KPI · 요약 카드의 원본 값 (화면이 형식 · 색을 정함, 값이 없으면 "-")
    struct EngravingStats
    {
        std::size_t m_quoteCount{};            // 조회한 각인서 종류 수
        std::size_t m_listedCount{};           // 그중 매물이 있는 종류 수
        std::optional<double> m_averageRate;   // 전일 평균가 대비 평균 변동률(%) (계산할 수 있는 종류가 없으면 nullopt)
        std::size_t m_fallCount{};             // 전일 평균가보다 내린 종류 수
        std::wstring m_riseName;               // 전일 평균가보다 가장 많이 오른 각인서 이름 (오른 게 없으면 빈 글자)
        double m_riseRate{};                   // 그 각인서의 변동률(%)
        std::wstring m_topName;                // 현재 최저가가 가장 비싼 각인서 이름 (없으면 빈 글자)
        double m_topPrice{};                   // 그 각인서의 현재 최저가
        std::wstring m_updatedText;            // 마지막 갱신 시각 글자 (아직 조회 전이면 빈 글자)
    };

    // 히어로에 크게 보여 줄 각인서 (표에서 고른 각인서, 고르지 않았으면 가장 비싼 각인서)
    struct EngravingHero
    {
        std::wstring m_name;                      // 각인서 이름 (비어 있으면 아직 시세 없음)
        double m_price{};                         // 현재 최저가 (0 = 매물 없음)
        std::optional<double> m_dayChangeRate;    // 전일 평균가 대비 변동률(%)
        bool m_isSelected{};                      // 표에서 고른 각인서인지
    };

    // "유물 여신의 가호 각인서" → "여신의 가호" (좁은 칸에서 이름이 잘리지 않게: 보조 숫자 · 알림 목록)
    [[nodiscard]] std::wstring ToShortBookName(std::wstring_view name);

    // 유각 시세 검색기 화면 구성
    // 위에서부터: 입력 줄 → 히어로 띠 → (왼쪽 시세 표 | 오른쪽 그래프 · 목표가 알림 · 요약), 좁으면 오른쪽 카드를 아래로 내리고 세로 스크롤
    // 부품 배치 · 표시 형식만 알고, 조회 · 검색 · 정렬 · 자동 갱신 일정은 EngravingFinderManager가 맡음
    // 갱신 버튼 · 자동 갱신 체크 · 프레임 전달은 MarketFinderViewBase가 맡음
    class EngravingFinderView : public MarketFinderViewBase
    {
    public:
        explicit EngravingFinderView(Core::Platform& platform);
        ~EngravingFinderView() override;

        // ===== 사용자 동작 알림 (EngravingFinderManager가 연결) =====
        void SetOnFilterChanged(std::function<void()> onFilterChanged);   // 검색어 · 정렬이 바뀜
        void SetOnRowSelected(std::function<void()> onRowSelected);       // 시세 표에서 행을 골랐음 (그래프 대상)
        void SetOnFavoriteToggled(std::function<void()> onFavoriteToggled);   // [즐겨찾기] 버튼을 눌렀음 (고른 행 추가 ↔ 해제)

        // ===== 입력 줄 =====
        void SetStatusText(std::wstring text) override;   // 표 카드 제목 오른쪽 글자 (종류 수 · 마지막 갱신 · 조회 중)
        [[nodiscard]] const std::wstring& GetSearchText() const noexcept;
        [[nodiscard]] EngravingSortOrder GetSortOrder() const noexcept;
        [[nodiscard]] bool IsFavoriteOnly() const noexcept;                        // [즐겨찾기만] 체크 상태
        void SetFavoriteButton(bool hasSelection, bool isFavorite);                // 고른 행에 맞게 버튼 글자 · 활성 상태

        // ===== 시세 표 =====
        void ShowRows(const std::vector<EngravingRow>& rows, std::size_t totalCount);   // totalCount = 검색으로 거르기 전 전체 종류 수 (빈 안내 문구 선택용)
        void SetStats(EngravingStats stats);                                              // KPI · 요약 카드 값
        void SetHero(EngravingHero hero);                                                 // 히어로에 보여 줄 각인서
        [[nodiscard]] std::optional<std::size_t> GetSelectedRow() const noexcept;   // 고른 행 (없으면 nullopt)
        void SelectRow(std::optional<std::size_t> row);                              // 코드에서 바꿈 (알림 없음)

        // ===== 일별 최저가 그래프 (오른쪽) =====
        void SetChart(std::wstring title, std::vector<UI::ChartPoint> points);   // title = 카드 제목 (points가 비었으면 카드 안 안내 문구)

        // ===== 프레임 =====
        void Render(Core::Renderer& renderer, const Core::RectF& contentArea) override;

    private:
        [[nodiscard]] float PlacePage(Core::RectF area, float viewHeight) override;   // 입력 줄 · 히어로 · 본문 놓기
        void PlaceFields(Core::RectF& area);                                          // 입력 줄 놓기
        void NotifyFilterChanged() const;
        [[nodiscard]] PageLayout::HeroCard BuildHero() const;                 // 히어로 문구
        [[nodiscard]] std::vector<PageLayout::KpiItem> BuildKpis() const;     // 통계 값 → KPI 4칸
        [[nodiscard]] std::vector<PageLayout::KeyValueRow> BuildSummary() const;   // 통계 값 → 요약 카드 줄
        void RenderTableExtras(Core::Renderer& renderer) const;               // 표 아래 "총 N개" 줄 · 빈 안내

        // 부품은 m_host(FinderViewBase)가 소유 (참조는 배치 · 값 설정용, 추가 순서 = Tab 이동 순서)
        UI::TextBox& m_searchBox;
        UI::Button& m_clearButton;   // 검색어 한 번에 지우기 (✕)
        UI::ComboBox& m_sortBox;
        UI::Button& m_favoriteButton;      // 고른 각인서 즐겨찾기 추가 ↔ 해제
        UI::CheckBox& m_favoriteOnlyBox;   // 즐겨찾기만 보기
        UI::CheckBox& m_autoRefreshBox;
        UI::Button& m_refreshButton;
        UI::Grid& m_priceGrid;
        MarketAlarmCard& m_alarmCard;   // 목표가 알림 (바탕 화면이 소유)
        UI::LineChart& m_chart;      // 고른 각인서의 일별 최저가 그래프

        // 마지막 배치 (Render에서 카드 · 글자를 그림)
        Core::RectF m_searchLabelBounds;         // "각인서 찾기" 이름 자리
        Core::RectF m_sortLabelBounds;           // "정렬" 이름 자리
        Core::RectF m_heroBounds;                // 히어로 띠
        PageLayout::TableCard m_tableCard;       // 시세 표 카드
        Core::RectF m_chartCardBounds;           // 그래프 카드
        Core::RectF m_summaryBounds;             // 요약 카드

        EngravingStats m_stats;                  // KPI · 요약 값
        EngravingHero m_hero;                    // 히어로 값
        std::wstring m_statusText;               // 표 카드 제목 오른쪽 글자
        std::wstring m_chartText;                // 그래프 카드 제목 (기록이 없으면 안내 문구)
        bool m_hasChartPoints{};                 // 그래프에 그릴 기록이 있는지
        std::size_t m_rowCount{};                // 지금 표에 보이는 행 수
        std::size_t m_totalCount{};              // 거르기 전 전체 종류 수

        std::function<void()> m_onFilterChanged;
        std::function<void()> m_onRowSelected;
        std::function<void()> m_onFavoriteToggled;
    };
}
