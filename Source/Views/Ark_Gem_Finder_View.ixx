export module LostArkMultiTool.Views.ArkGemFinderView;

import std;
import LostArkMultiTool.Core.Input;
import LostArkMultiTool.Core.Platform;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Models.BoundGemData;
import LostArkMultiTool.Views.MarketFinderViewBase;   // 갱신 버튼 · 자동 갱신 체크 · 프레임 전달 공통 바탕
import LostArkMultiTool.Views.PageLayout;             // 카드 · 히어로 띠 배치 값
import LostArkMultiTool.Views.UI.Button;
import LostArkMultiTool.Views.UI.CheckBox;
import LostArkMultiTool.Views.UI.ComboBox;
import LostArkMultiTool.Views.UI.ControlHost;
import LostArkMultiTool.Views.UI.Grid;
import LostArkMultiTool.Views.UI.LineChart;
import LostArkMultiTool.Views.UI.TextBox;

export namespace LostArkMultiTool::Views
{
    // 젬 표 한 행 (값이 0이면 "-"로 표시)
    struct ArkGemRow
    {
        std::wstring m_name;
        std::string m_gradeName;                  // 등급 (UTF-8, 이름 글자색)
        double m_currentMinPrice{};
        std::optional<double> m_diff;             // 직전 갱신 대비 등락 (없으면 등락 표시 없음)
        double m_yesterdayAvgPrice{};
        double m_recentPrice{};
        std::optional<double> m_dayChangeRate;    // 전일 평균가 대비 변동률(%)
        std::string m_key;                        // 일별 기록을 찾는 키 (UTF-8 젬 이름, 화면에는 표시하지 않음)
        std::vector<double> m_trend;              // 일별 최저가 기록 (오래된 날 → 최근, 추이 선 · 2개 미만이면 그리지 않음)
    };

    // 귀속 젬 계산기 표 한 행 (젬 하나의 등급별 수량 · 단가 · 합계)
    struct BoundGemRow
    {
        std::array<int, Models::BoundGemData::GRADE_COUNT> m_quantities{};
        std::array<double, Models::BoundGemData::GRADE_COUNT> m_unitPrices{};   // 0 = 시세 없음
        double m_value{};                                                       // 수량 × 단가의 합
    };

    // 원정대 귀속 젬의 한 분류(질서 · 혼돈) 합계
    struct BoundGemKindTotal
    {
        int m_quantity{};    // 보유 수량 (모든 등급)
        double m_value{};    // 가치 (수량 × 단가)
    };

    // 젬 시세 검색기 화면 구성
    // 위에서부터: 입력 줄 → 히어로 띠 → (왼쪽 시세 표 · 귀속 젬 계산기 | 오른쪽 그래프 둘 · 요약)
    // 좁으면 오른쪽 카드를 아래로 내리고 세로 스크롤
    // 부품 배치 · 표시 형식만 알고, 조회 · 자동 갱신 일정은 ArkGemFinderManager가 맡음
    // 갱신 버튼 · 자동 갱신 체크 · 프레임 전달은 MarketFinderViewBase가 맡음
    class ArkGemFinderView : public MarketFinderViewBase
    {
    public:
        explicit ArkGemFinderView(Core::Platform& platform);
        ~ArkGemFinderView() override;

        // ===== 사용자 동작 알림 (ArkGemFinderManager가 연결) =====
        // 귀속 젬 수량 칸을 고쳐서 확정함 (text = 입력한 글자 그대로, 해석 · 저장은 매니저가)
        void SetOnQuantityEdited(std::function<void(std::size_t gemIndex, std::size_t gradeIndex, const std::wstring& text)> onQuantityEdited);
        void SetOnSyncRoster(std::function<void(const std::wstring& mainCharacterName)> onSyncRoster);   // [원정대 동기화] · 이름 칸 Enter
        void SetOnCharacterSelected(std::function<void()> onCharacterSelected);                           // 캐릭터 선택을 바꿈
        // 시세 표에서 행을 골랐음 (isOrder = 질서의 젬인지, row = 그 분류 목록 안 번호, 그래프 대상)
        void SetOnPriceRowSelected(std::function<void(bool isOrder, std::size_t row)> onPriceRowSelected);

        // ===== 입력 줄 =====
        void SetStatusText(std::wstring text) override;        // 표 카드 제목 오른쪽 글자 (마지막 갱신 · 조회 중)
        void SetUpdatedText(std::wstring text);                // KPI "마지막 갱신" 시각 (빈 글자 = 아직 조회 전)

        // ===== 시세 표 =====
        void ShowOrder(const std::vector<ArkGemRow>& rows);   // 질서의 젬
        void ShowChaos(const std::vector<ArkGemRow>& rows);    // 혼돈의 젬
        void SelectOrderRow(std::optional<std::size_t> row);    // 질서 젬 선택을 코드에서 바꿈 (알림 없음, 값이 없으면 질서 젬 선택만 해제)
        void SelectChaosRow(std::optional<std::size_t> row);    // 혼돈 젬 선택을 코드에서 바꿈 (알림 없음)
        void SetPriceChart(std::wstring title, std::vector<UI::ChartPoint> points);   // 고른 젬의 일별 최저가 (title = 카드 제목, points가 비었으면 카드 안 안내 문구)

        // ===== 귀속 젬 계산기 =====
        // 캐릭터 선택 목록 (0번 = ★ 원정대 전체 ★, 1번부터 캐릭터, 선택이 없으면 nullopt)
        void SetCharacterItems(std::vector<std::wstring> items, std::optional<std::size_t> selectedIndex);
        [[nodiscard]] std::optional<std::size_t> GetSelectedCharacterIndex() const noexcept;
        void SetSyncBusy(bool isBusy);                              // 동기화 중에는 버튼 비활성 + "동기화 중..."
        void SetQuantityEditable(bool isEditable);                  // 캐릭터를 골랐을 때만 수량 입력 (원정대 전체는 합계라 읽기 전용)
        void CommitEdit();                                          // 편집 중인 칸 확정 (캐릭터를 바꾸기 전)
        void ShowBoundGems(const std::vector<BoundGemRow>& rows);   // 젬 6행 (BoundGemData::GEM_NAMES 순서) + 고른 대상의 합계 행
        // 맨 아래 ★ 원정대 총 가치 ★ 행 (등급별 원정대 전체 수량 + 총 가치)
        void ShowRosterTotal(const std::array<int, Models::BoundGemData::GRADE_COUNT>& quantities, double value);
        void ShowKindTotals(const BoundGemKindTotal& order, const BoundGemKindTotal& chaos);   // KPI: 원정대 질서 합 · 혼돈 합
        void SetChart(std::wstring title, std::vector<UI::ChartPoint> points);   // 날짜별 원정대 귀속 젬 총 가치 (title 쓰임은 SetPriceChart와 같음)

        // ===== 프레임 =====
        void Render(Core::Renderer& renderer, const Core::RectF& contentArea) override;

    private:
        // 표에 올릴 젬 하나 (분류 + 시세)
        struct Entry
        {
            bool m_isOrder{};            // 질서의 젬인지 (false = 혼돈)
            std::size_t m_kindIndex{};   // 매니저가 넘긴 그 분류 목록에서의 번호 (그래프 대상 찾기용)
            ArkGemRow m_row;
        };

        void ApplyFilter();                                  // 검색어 · 분류 · 정렬에 맞게 표 다시 채우기
        void FillGrid(const std::vector<const Entry*>& entries);
        void ClearSearch();                                  // 검색어 지우고 입력칸으로 포커스
        void HandlePriceRowSelected();                       // 표에서 행을 고르면 그 젬을 매니저에 알림
        void ReselectRow();                                  // 기억해 둔 젬이 보이는 표에 있으면 그 행을 선택
        void InitializeBoundGemGrid();
        void RefreshStats();                                 // KPI · 요약 값 계산 (전체 시세 기준, 검색 · 분류와 상관없음)
        [[nodiscard]] float PlacePage(Core::RectF area, float viewHeight) override;   // 입력 줄 · 히어로 · 본문 놓기
        void PlaceFields(Core::RectF& area);                 // 입력 줄 놓기
        void PlaceCalculator(const Core::RectF& card);       // 계산기 카드 안 (동기화 줄 + 표)
        [[nodiscard]] PageLayout::HeroCard BuildHero() const;               // 원정대 귀속 젬 가치 (없으면 가장 비싼 젬)
        [[nodiscard]] std::vector<PageLayout::KpiItem> BuildKpis() const;   // 질서 합 · 혼돈 합 · 가장 비싼 젬 · 마지막 갱신
        [[nodiscard]] std::vector<PageLayout::KeyValueRow> BuildSummary() const;   // 요약 카드 줄
        void DrawChartCard(Core::Renderer& renderer, const Core::RectF& card, std::wstring_view emptyTitle, const std::wstring& text, bool hasPoints) const;   // 그래프 카드 (기록이 없으면 안내 문구)

        // 부품은 m_host(FinderViewBase)가 소유 (참조는 배치 · 값 설정용, 추가 순서 = Tab 이동 순서)
        UI::TextBox& m_searchBox;
        UI::Button& m_clearButton;
        UI::ComboBox& m_kindBox;
        UI::ComboBox& m_sortBox;
        UI::CheckBox& m_autoRefreshBox;
        UI::Button& m_refreshButton;
        UI::Grid& m_marketGrid;
        UI::TextBox& m_nameBox;          // 대표 캐릭터 이름
        UI::Button& m_syncButton;        // [원정대 동기화]
        UI::ComboBox& m_characterBox;    // 캐릭터 선택 (★ 원정대 전체 ★ + 캐릭터)
        UI::Grid& m_boundGemGrid;
        UI::LineChart& m_chart;          // 원정대 귀속 젬 총 가치 그래프
        UI::LineChart& m_priceChart;     // 고른 젬의 일별 최저가 그래프

        std::vector<Entry> m_orderEntries;        // 서비스가 정한 순서 그대로
        std::vector<Entry> m_chaosEntries;
        std::vector<const Entry*> m_shownEntries; // 지금 표 행 순서대로 (두 목록 안을 가리킴)
        std::optional<std::pair<bool, std::size_t>> m_selectedGem;   // 고른 젬 (질서 여부, 분류 안 번호) → 걸러 내도 기억
        double m_rosterValue{};                   // 원정대 귀속 젬 총 가치 (히어로)
        std::wstring m_statusText;

        std::wstring m_updatedText;               // 마지막 갱신 시각 (빈 글자 = 아직)

        // KPI · 요약 값
        BoundGemKindTotal m_orderTotal;           // 원정대 질서 젬 합
        BoundGemKindTotal m_chaosTotal;           // 원정대 혼돈 젬 합
        std::optional<double> m_averageRate;      // 전일 평균가 대비 변동률 평균(%)
        std::wstring m_topName;                   // 현재 최저가가 가장 높은 젬 이름 (매물이 없으면 빈 글자)
        double m_topPrice{};                      // 그 젬의 현재 최저가
        std::optional<double> m_topRate;          // 그 젬의 변동률(%)
        std::wstring m_chartText;                 // 가치 그래프 카드 제목 (기록이 없으면 안내 문구)
        std::wstring m_priceChartText;            // 시세 그래프 카드 제목 (기록이 없으면 안내 문구)
        bool m_hasChartPoints{};                  // 가치 그래프에 그릴 기록이 있는지
        bool m_hasPricePoints{};                  // 시세 그래프에 그릴 기록이 있는지

        // 마지막 배치 (Render에서 카드 · 글자를 그림)
        Core::RectF m_searchLabelBounds;          // "젬 찾기" 이름 자리
        Core::RectF m_kindLabelBounds;            // "분류" 이름 자리
        Core::RectF m_sortLabelBounds;            // "정렬" 이름 자리
        Core::RectF m_heroBounds;                 // 히어로 띠
        PageLayout::TableCard m_tableCard;        // 시세 표 카드
        Core::RectF m_calculatorBounds;           // 귀속 젬 계산기 카드
        Core::RectF m_priceChartBounds;           // 고른 젬 시세 그래프 카드
        Core::RectF m_chartBounds;                // 원정대 가치 그래프 카드
        Core::RectF m_summaryBounds;              // 요약 카드
        bool m_isQuantityEditable{ true };   // 수량 칸 편집 가능 여부 (원정대 전체를 고르면 false)

        std::function<void(std::size_t, std::size_t, const std::wstring&)> m_onQuantityEdited;
        std::function<void(const std::wstring&)> m_onSyncRoster;
        std::function<void()> m_onCharacterSelected;
        std::function<void(bool, std::size_t)> m_onPriceRowSelected;
    };
}

// 모듈 내부에서만 쓰는 상수 · 함수 (내보내지 않음: 화면 구현 파일들이 함께 씀)
namespace LostArkMultiTool::Views::ArkGemFinderViewParts
{
    // ===== 시세 표 열 =====
    // 열마다 가장 긴 글자 + 칸 여백 20이 들어가는 너비 (DIP, 남는 너비는 이 비율로 나눔)
    inline constexpr float NAME_COLUMN_WIDTH{ 130.0f };      // "혼돈의 젬 : 왜곡" 102
    inline constexpr float KIND_COLUMN_WIDTH{ 72.0f };       // 칩 "질서" 26 + 16
    inline constexpr float CURRENT_COLUMN_WIDTH{ 150.0f };   // "999,999 (▲99,999)" 126
    inline constexpr float PRICE_COLUMN_WIDTH{ 92.0f };      // 머리글 "전일 평균가" 70
    inline constexpr float CHANGE_COLUMN_WIDTH{ 78.0f };     // "+199.9%" 56
    inline constexpr float TREND_COLUMN_WIDTH{ 84.0f };      // 추이 선 64

    // ===== 귀속 젬 계산기 표 열 (젬 | 등급마다 수량 · 단가 | 합계) =====
    inline constexpr std::size_t COLUMNS_PER_GRADE{ 2 };      // 수량 · 단가
    inline constexpr std::size_t TOTAL_ROW{ Models::BoundGemData::GEM_COUNT };   // 고른 대상(캐릭터 · 원정대 전체)의 합계
    inline constexpr std::size_t ROSTER_TOTAL_ROW{ TOTAL_ROW + 1 };                // 원정대 전체 합계 (항상 표시)
    inline constexpr std::size_t BOUND_ROW_COUNT{ ROSTER_TOTAL_ROW + 1 };          // 젬 6행 + 합계 행 2개
    inline constexpr float BOUND_NAME_WIDTH{ 154.0f };    // "★ 원정대 총 가치 ★" 132 + 칸 여백 20
    inline constexpr float BOUND_CELL_WIDTH{ 78.0f };     // 머리글 "영웅 수량" 57 + 20
    inline constexpr float BOUND_VALUE_WIDTH{ 94.0f };    // "99,999,999" 73 + 20

    // ===== 글자 =====
    inline constexpr std::wstring_view AUTO_REFRESH_FORMAT{ L"{}분마다 자동 갱신" };
    inline constexpr std::wstring_view EMPTY_TEXT{ L"-" };   // 값이 없는 칸
}
