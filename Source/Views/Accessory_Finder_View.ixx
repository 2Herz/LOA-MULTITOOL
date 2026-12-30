export module LostArkMultiTool.Views.AccessoryFinderView;

import std;
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Core.Input;
import LostArkMultiTool.Core.Platform;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Services.EnchantScrollSearchService;   // 마력 주입 주문서 모델 (부위 · 등급 · 한 페이지)
import LostArkMultiTool.Views.FinderViewBase;   // 프레임 전달 공통 바탕
import LostArkMultiTool.Views.PageLayout;       // 카드 · 히어로 띠 배치 값
import LostArkMultiTool.Views.UI.Button;
import LostArkMultiTool.Views.UI.ComboBox;
import LostArkMultiTool.Views.UI.ControlHost;
import LostArkMultiTool.Views.UI.Grid;
import LostArkMultiTool.Views.UI.Label;
import LostArkMultiTool.Views.UI.TextBox;

export namespace LostArkMultiTool::Views
{
    // 히어로 · KPI에 보여 줄 검색 결과 값 (지금 조건에 맞는 주문서 전체 기준, 매물이 없으면 가격은 nullopt)
    struct ScrollStats
    {
        std::wstring m_lowestName;                    // 가장 싼 주문서 이름
        std::optional<std::int64_t> m_lowestPrice;    // 현재 최저가 중 가장 싼 값
        std::optional<std::int64_t> m_averagePrice;   // 현재 최저가 평균
        std::size_t m_listedCount{};                  // 매물이 있는 주문서 수
        bool m_needsSearch{};                         // 고른 부위를 아직 받지 않아 [검색]이 필요한지 ("매물 없음"과 구분)
    };

    // 악세 검색기 탭 화면 구성 (2부(12/23)부터 경매장 API 종료 → 거래소 마력 주입 주문서 시세 화면으로 바뀜)
    // 위에서부터: 입력 줄 → 히어로 띠 → 시세 표 카드(페이지 이동) → 설명, 창이 낮으면 세로 스크롤
    // 부품 배치 · 표시 형식만 알고, 검색 · 거르기 · 페이지 이동은 AccessoryFinderManager가 맡음
    // 예전 악세 검색 부품(역할 · 품질 · 주스탯 · 연마 효과)은 배치 · Tab 순서를 지키려고 숨겨 둔 채 남김 (값을 읽고 쓰는 함수 · 경매장 매물 표는 지움)
    // 프레임 갱신 · 입력 · 커서 · 포커스 전달은 FinderViewBase가 맡음 (자동 갱신이 없어 갱신 부품 바탕은 쓰지 않음)
    class AccessoryFinderView : public FinderViewBase
    {
    public:
        explicit AccessoryFinderView(Core::Platform& platform);
        ~AccessoryFinderView() override;

        // ===== 사용자 동작 알림 (AccessoryFinderManager가 연결) =====
        void SetOnSearch(std::function<void()> onSearch);
        void SetOnPageMove(std::function<void(int pageStep)> onPageMove);                     // -1 = 이전, +1 = 다음
        void SetOnCategoryChanged(std::function<void()> onCategoryChanged);                     // 부위 · 등급을 바꿈 (주문서 목록을 다시 거름)

        // ===== 검색 조건 =====
        [[nodiscard]] std::optional<Models::ScrollPart> GetScrollPart() const noexcept;   // 고른 주문서 부위 (전체 = nullopt)
        [[nodiscard]] std::optional<int> GetScrollGrade() const noexcept;                 // 고른 주문서 등급 1 ~ 6 (전체 = nullopt)

        // ===== 상태 =====
        void SetBusy(bool isBusy) noexcept;   // 조회 중에는 검색 · 페이지 버튼 비활성
        void SetStatusText(std::wstring text);   // 표 카드 제목 오른쪽 글자
        void SetPageInfo(std::wstring text, bool hasPrevious, bool hasNext);

        // ===== 결과 표 =====
        // 주문서 한 페이지 (이름 · 등급 · 남은 거래 횟수 · 현재 최저가 · 전일 평균 · 최근가), searchedAtText = 검색을 마친 시각
        void ShowScrolls(const Models::EnchantScrollPage& page, std::wstring searchedAtText);
        void SetStats(ScrollStats stats);   // 히어로 · KPI 값

        // ===== 프레임 =====
        void Render(Core::Renderer& renderer, const Core::RectF& contentArea) override;

    private:
        // 연마 효과 조건 칸 하나 (옵션 + 최소 값)
        struct OptionSlot
        {
            UI::ComboBox* m_optionBox{};   // m_host가 소유
            UI::ComboBox* m_valueBox{};    // m_host가 소유
        };

        // 연마 효과 칸 부품 만들기 (생성자 초기화 목록에서 호출 → 옵션 · 값 상자가 Tab 순서대로 m_host에 추가됨)
        [[nodiscard]] std::array<OptionSlot, Core::APPConstants::MAX_ACCESSORY_OPTION_FILTERS> MakeOptionSlots();

        void SetupChoices();                                                  // 부위 · 등급 · 역할 · 품질 목록 준비 (생성자에서 한 번)
        [[nodiscard]] float PlacePage(Core::RectF area, float viewHeight) override;   // 입력 줄 · 히어로 · 표 카드 놓기
        void PlaceFooter();                                                   // 표 아래 줄 (페이지 글자 · 이전 · 다음)
        [[nodiscard]] PageLayout::HeroCard BuildHero() const;                 // 가장 싼 주문서
        [[nodiscard]] std::vector<PageLayout::KpiItem> BuildKpis() const;     // 찾은 수 · 평균가 · 마지막 검색
        void RenderEmptyState(Core::Renderer& renderer) const;   // 매물이 없을 때 표 위 안내
        void UpdatePageButtons() noexcept;

        // 부품은 m_host(FinderViewBase)가 소유 (참조는 배치 · 값 설정용, 추가 순서 = Tab 이동 순서)
        UI::Label& m_roleLabel;          // "역할"
        UI::ComboBox& m_roleBox;         // 딜러 · 서포터
        UI::ComboBox& m_categoryBox;     // 주문서 부위 (전체 · 목걸이 · 귀걸이 · 반지)
        UI::ComboBox& m_gradeBox;        // 주문서 등급 (전체 · 1 ~ 6등급)
        UI::Label& m_qualityLabel;
        UI::ComboBox& m_qualityBox;
        UI::Label& m_mainStatLabel;      // "주스탯"
        UI::TextBox& m_mainStatBox;      // 주스탯 최소 수치 (숫자만, 비우면 조건 없음)
        UI::Button& m_searchButton;
        UI::Label& m_optionLabel;
        std::array<OptionSlot, Core::APPConstants::MAX_ACCESSORY_OPTION_FILTERS> m_optionSlots;
        UI::Grid& m_listingGrid;
        UI::Button& m_previousButton;
        UI::Label& m_pageLabel;
        UI::Button& m_nextButton;

        bool m_isBusy{};
        bool m_hasPrevious{};
        bool m_hasNext{};

        // 마지막 배치 (Render에서 카드 · 글자를 그림)
        Core::RectF m_categoryLabelBounds;   // "부위" 이름 자리
        Core::RectF m_gradeLabelBounds;      // "등급" 이름 자리
        Core::RectF m_heroBounds;            // 히어로 띠
        PageLayout::TableCard m_tableCard;   // 시세 표 카드 (표 + 페이지 이동 줄)
        Core::RectF m_noteBounds;            // 표 카드 아래 설명 줄

        // 히어로 · KPI에 보여 줄 실제 검색 결과 값
        bool m_hasSearched{};                    // 한 번이라도 결과를 받았는지
        int m_totalCount{};                      // 조건에 맞는 전체 매물 수
        std::size_t m_rowCount{};                // 이 페이지에 보이는 줄 수
        ScrollStats m_stats;                     // 가장 싼 값 · 평균가
        std::wstring m_searchedAtText;           // 마지막 검색 시각
        std::wstring m_statusText;               // 표 카드 제목 오른쪽 글자

        std::function<void()> m_onSearch;
        std::function<void(int)> m_onPageMove;
        std::function<void()> m_onCategoryChanged;
    };
}
