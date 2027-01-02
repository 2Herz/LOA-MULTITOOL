export module LostArkMultiTool.Views.RefineBookFinderView;

import std;
import LostArkMultiTool.Core.Input;
import LostArkMultiTool.Core.Platform;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Views.MarketAlarmCard;        // 목표가 알림 카드
import LostArkMultiTool.Views.MarketFinderViewBase;   // 갱신 버튼 · 자동 갱신 체크 · 프레임 전달 공통 바탕
import LostArkMultiTool.Views.PageLayout;             // 카드 · 히어로 띠 배치 값
import LostArkMultiTool.Views.UI.Button;
import LostArkMultiTool.Views.UI.CheckBox;
import LostArkMultiTool.Views.UI.ComboBox;
import LostArkMultiTool.Views.UI.ControlHost;
import LostArkMultiTool.Views.UI.Grid;
import LostArkMultiTool.Views.UI.TextBox;

export namespace LostArkMultiTool::Views
{
    // 강화책 표 한 행 (값이 0이면 "-"로 표시)
    struct RefineBookRow
    {
        std::wstring m_name;
        std::string m_gradeName;                  // 등급 (UTF-8, 이름 글자색)
        double m_currentMinPrice{};
        std::optional<double> m_diff;             // 직전 갱신 대비 등락 (없으면 등락 표시 없음)
        double m_yesterdayAvgPrice{};
        double m_recentPrice{};
        std::optional<double> m_dayChangeRate;    // 전일 평균가 대비 변동률(%)
        std::string m_key;                        // 거래소 이름 (UTF-8, 등급과 함께 품목을 구분 · 화면에는 표시하지 않음)
    };

    // 강화책 검색기 화면 구성
    // 위에서부터: 입력 줄 → 히어로 띠 → (왼쪽 시세 표 | 오른쪽 목표가 알림 · 요약), 좁으면 오른쪽 카드를 표 아래로 내리고 세로 스크롤
    // 부품 배치 · 표시 형식만 알고, 조회 · 자동 갱신 일정은 RefineBookFinderManager가 맡음
    // 갱신 버튼 · 자동 갱신 체크 · 프레임 전달은 MarketFinderViewBase가 맡음
    class RefineBookFinderView : public MarketFinderViewBase
    {
    public:
        explicit RefineBookFinderView(Core::Platform& platform);
        ~RefineBookFinderView() override;

        // ===== 사용자 동작 알림 (RefineBookFinderManager가 연결) =====
        void SetOnRowSelected(std::function<void(const std::string& name, const std::string& gradeName)> onRowSelected);   // 시세 표에서 책을 골랐음 (알림 대상)

        // ===== 입력 줄 =====
        void SetStatusText(std::wstring text) override;        // 표 카드 제목 오른쪽 글자 (마지막 갱신 · 조회 중)
        void SetUpdatedText(std::wstring text);                // KPI "마지막 갱신" 시각 (빈 글자 = 아직 조회 전)

        // ===== 시세 표 =====
        void ShowMetallurgy(const std::vector<RefineBookRow>& rows);   // 야금술 (무기)
        void ShowTailoring(const std::vector<RefineBookRow>& rows);    // 재봉술 (방어구)
        void SelectBook(std::string name, std::string gradeName);      // 코드에서 바꿈 (알림 없음, 걸러 내서 안 보이면 다시 보일 때 선택)

        // ===== 프레임 =====
        void Render(Core::Renderer& renderer, const Core::RectF& contentArea) override;

    private:
        // 표에 올릴 책 한 권 (분류 + 시세)
        struct Entry
        {
            bool m_isMetallurgy{};
            RefineBookRow m_row;
        };

        void ApplyFilter();                                    // 검색어 · 분류 · 정렬에 맞게 표 다시 채우기
        void FillGrid(const std::vector<const Entry*>& entries);
        void HandleRowSelected();                              // 표에서 고른 책을 기억하고 매니저에 알림
        void ReselectRow();                                    // 기억해 둔 책이 표에 보이면 그 행을 선택
        void ClearSearch();                                    // 검색어 지우고 입력칸으로 포커스
        void RefreshStats();                                   // 요약 카드 값 계산 (전체 시세 기준, 검색 · 분류와 상관없음)
        [[nodiscard]] float PlacePage(Core::RectF area, float viewHeight) override;   // 입력 줄 · 히어로 · 본문 놓기
        void PlaceFields(Core::RectF& area);                   // 입력 줄 놓기
        [[nodiscard]] PageLayout::HeroCard BuildHero() const;               // 위대한 불씨 최저가
        [[nodiscard]] std::vector<PageLayout::KpiItem> BuildKpis() const;   // 위대한 바늘 최저가 · 마지막 갱신 · 자동 갱신
        [[nodiscard]] std::vector<PageLayout::KeyValueRow> BuildSummary() const;   // 요약 카드 줄

        // 부품은 m_host(FinderViewBase)가 소유 (참조는 배치 · 값 설정용, 추가 순서 = Tab 이동 순서)
        UI::TextBox& m_searchBox;
        UI::Button& m_clearButton;
        UI::ComboBox& m_kindBox;
        UI::ComboBox& m_sortBox;
        UI::CheckBox& m_autoRefreshBox;
        UI::Button& m_refreshButton;
        UI::Grid& m_grid;
        MarketAlarmCard& m_alarmCard;             // 목표가 알림 (바탕 화면이 소유)

        std::vector<Entry> m_metallurgyEntries;   // 서비스가 정한 순서 그대로
        std::vector<Entry> m_tailoringEntries;
        std::vector<const Entry*> m_shownEntries; // 지금 표 행 순서대로 (두 목록 안을 가리킴)
        std::optional<std::pair<std::string, std::string>> m_selectedBook;   // 고른 책 (이름, 등급) → 걸러 내거나 다시 채워도 기억
        std::wstring m_statusText;

        std::wstring m_updatedText;               // 마지막 갱신 시각 (빈 글자 = 아직)

        // 요약 카드 값 (RefreshStats가 계산)
        std::size_t m_riseCount{};                // 전일 평균가보다 오른 종류 수
        std::size_t m_fallCount{};                // 전일 평균가보다 내린 종류 수
        std::optional<double> m_averageRate;      // 전일 평균가 대비 변동률 평균(%)
        std::wstring m_topName;                   // 현재 최저가가 가장 높은 책 이름 (매물이 없으면 빈 글자)
        std::string m_topGradeName;               // 그 책의 등급 (UTF-8, 글자색)
        double m_topPrice{};                      // 그 책의 현재 최저가

        // 마지막 배치 (Render에서 카드 · 글자를 그림)
        Core::RectF m_searchLabelBounds;          // "강화책 찾기" 이름 자리
        Core::RectF m_kindLabelBounds;            // "분류" 이름 자리
        Core::RectF m_sortLabelBounds;            // "정렬" 이름 자리
        Core::RectF m_heroBounds;                 // 히어로 띠
        PageLayout::TableCard m_tableCard;        // 시세 표 카드
        Core::RectF m_summaryBounds;              // 요약 카드

        std::function<void(const std::string&, const std::string&)> m_onRowSelected;   // 표 선택 알림
    };
}
