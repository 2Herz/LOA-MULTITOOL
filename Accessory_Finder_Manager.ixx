export module LostArkMultiTool.Views.AccessoryFinderManager;

import std;
import LostArkMultiTool.Core.AccessorySearchService;
import LostArkMultiTool.Core.BackgroundTask;
import LostArkMultiTool.Core.ToolContext;
import LostArkMultiTool.Models.AccessoryListing;
import LostArkMultiTool.Models.AccessorySearchQuery;
import LostArkMultiTool.Models.AuctionOption;
import LostArkMultiTool.Views.AccessoryFinderView;
import LostArkMultiTool.Views.FinderManagerBase;   // 탭 전달 · API 키 오류 안내 공통 바탕
import LostArkMultiTool.Views.FinderViewBase;

export namespace LostArkMultiTool::Views
{
    // 악세 검색기 최상위 매니저 (이 툴의 화면구성 · 렌더링 · 모델을 묶어서 관리)
    // FinderManagerBase(탭으로 동작 · 공통 안내) 상속 (Application이 하나만 만들어 소유)
    // 자동 갱신 없이 검색할 때만 조회하므로 MarketFinderManagerBase는 쓰지 않음
    // 화면구성 · 렌더링 = AccessoryFinderView, 모델 = AccessorySearchService(경매장 악세 검색)
    // 매니저는 연마 효과 목록 불러오기 · 검색 조건 만들기 · 페이지 이동 · 오류 안내를 맡음
    class AccessoryFinderManager final : public FinderManagerBase
    {
    public:
        AccessoryFinderManager();                                        // 생성 (Application이 소유)
        ~AccessoryFinderManager() override;                              // 소멸
        AccessoryFinderManager(const AccessoryFinderManager&) = delete;            // 복사 금지 (하나만 존재)
        AccessoryFinderManager& operator=(const AccessoryFinderManager&) = delete;   // 복사 대입 금지

        [[nodiscard]] std::wstring_view GetTabTitle() const noexcept override;

        void Initialize(Core::ToolContext& context) override;
        void Shutdown() override;

        void OnActivated() override;   // 포커스 복귀 + 처음 열 때 연마 효과 목록 불러오기

        void Update(double deltaSeconds) override;
        void UpdateBackground(double deltaSeconds) override;   // 안 보는 탭: 백그라운드 작업 결과 반영 · 자동 갱신만 (화면 갱신 뺌)

        void OnAPIKeyChanged() override;

    private:
        [[nodiscard]] FinderViewBase* GetFinderView() const noexcept override;   // 탭 전달(그리기 · 입력 · 포커스)에 쓰는 화면

        // ===== 연마 효과 목록 =====
        void RequestOptions();         // 아직 불러오지 않았을 때만 (탭을 처음 열 때 · 키를 바꿨을 때)
        void FinishOptions();
        void ChangeOption(std::size_t slotIndex);   // 옵션을 바꾸면 그 옵션의 값 목록으로 값 칸을 채움
        void ApplyCategoryOptions();                // 지금 부위의 딜러 유효옵션만 연마 효과 칸에 채움 (목록을 받았을 때 · 부위를 바꿨을 때)

        // ===== 검색 =====
        void Search();                 // 화면 조건으로 첫 페이지
        void MovePage(int pageStep);   // 지난 조건으로 이전 · 다음 페이지
        void RequestSearch(Models::AccessorySearchQuery query);
        void FinishSearch();
        [[nodiscard]] Models::AccessorySearchQuery BuildQuery() const;

        // ===== 안내 =====
        [[nodiscard]] bool CheckRateLimit();   // 남은 호출이 부족하면 안내하고 false
        void ShowRequestError(const std::exception& error);   // 키 오류면 재입력 안내, 나머지는 메시지
        void UpdatePageInfo();

        // 선언 순서 = 생성 순서 (화면은 서비스 결과를 쓰므로 반대 순서로 해제)
        std::unique_ptr<Core::AccessorySearchService> m_service;
        std::unique_ptr<AccessoryFinderView> m_view;

        Core::BackgroundTask<std::vector<Models::AuctionOption>> m_optionsTask;
        Core::BackgroundTask<Models::AccessorySearchPage> m_searchTask;

        std::vector<Models::AuctionOption> m_allOptions;       // API에서 받은 연마 효과 전체
        std::vector<Models::AuctionOption> m_options;          // 지금 부위의 유효옵션 (콤보 상자 항목 순서)
        bool m_isOptionsLoaded{};
        bool m_isOptionsFailed{};                              // 마지막 불러오기가 실패함 (자동 재시도 멈춤)
        std::optional<Models::AccessorySearchQuery> m_runningQuery;   // 조회 중인 조건
        std::optional<Models::AccessorySearchQuery> m_lastQuery;      // 마지막으로 결과를 받은 조건 (페이지 이동 기준)
        Models::AccessorySearchPage m_page;                           // 지금 보이는 결과
    };
}
