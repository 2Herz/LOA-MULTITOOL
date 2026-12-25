export module LostArkMultiTool.Views.AccessoryFinderManager;

import std;
import LostArkMultiTool.Core.BackgroundTask;
import LostArkMultiTool.Core.ToolContext;
import LostArkMultiTool.Services.EnchantScrollSearchService;   // 마력 주입 주문서 시세 (모델 · 서비스)
import LostArkMultiTool.Views.AccessoryFinderView;
import LostArkMultiTool.Views.FinderManagerBase;   // 탭 전달 · API 키 오류 안내 공통 바탕
import LostArkMultiTool.Views.FinderViewBase;

export namespace LostArkMultiTool::Views
{
    // 악세 검색기 최상위 매니저 (이 툴의 화면구성 · 렌더링 · 모델을 묶어서 관리)
    // FinderManagerBase(탭으로 동작 · 공통 안내) 상속 (Application이 하나만 만들어 소유)
    // 자동 갱신 없이 검색할 때만 조회하므로 MarketFinderManagerBase는 쓰지 않음
    // 2부(12/23)부터 경매장 API 종료 → 같은 탭 자리에서 거래소 마력 주입 주문서 시세를 보여 줌 (클래스 이름 · 탭 위치는 그대로)
    // 화면구성 · 렌더링 = AccessoryFinderView, 모델 = EnchantScrollSearchService(거래소 '주문서' 250000)
    // 매니저는 검색(부위별 거래소 조회) · 등급 거르기 · 페이지 나누기 · 오류 안내를 맡음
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

        void OnActivated() override;   // 포커스 복귀 (조회는 [검색]을 누를 때만)

        void Update(double deltaSeconds) override;
        void UpdateBackground(double deltaSeconds) override;   // 안 보는 탭: 백그라운드 작업 결과 반영 · 자동 갱신만 (화면 갱신 뺌)

        void OnAPIKeyChanged() override;

    private:
        [[nodiscard]] FinderViewBase* GetFinderView() const noexcept override;   // 탭 전달(그리기 · 입력 · 포커스)에 쓰는 화면

        // ===== 검색 =====
        void Search();                 // 화면에서 고른 부위로 거래소 조회
        void MovePage(int pageStep);   // 받아 둔 목록에서 이전 · 다음 페이지 (조회 없음)
        void RequestSearch(std::optional<Models::ScrollPart> part);   // 백그라운드 조회 시작
        void FinishSearch();           // 조회 결과 반영
        void ApplyFilter();            // 부위 · 등급을 바꾸면 받아 둔 목록을 다시 걸러 첫 페이지부터
        void ShowPage(int page);       // 지금 조건으로 거른 목록의 page쪽을 표에 보여 줌

        // ===== 안내 =====
        [[nodiscard]] bool CheckRateLimit();   // 남은 호출이 부족하면 안내하고 false
        void ShowRequestError(const std::exception& error);   // 키 오류면 재입력 안내, 나머지는 메시지
        void UpdatePageInfo();

        // 선언 순서 = 생성 순서 (화면은 서비스 결과를 쓰므로 반대 순서로 해제)
        std::unique_ptr<Services::EnchantScrollSearchService> m_service;   // 주문서 조회 · 해석 · 거르기 · 페이지
        std::unique_ptr<AccessoryFinderView> m_view;                       // 화면

        Core::BackgroundTask<std::vector<Models::EnchantScrollQuote>> m_searchTask;   // 거래소 조회 작업

        std::vector<Models::EnchantScrollQuote> m_quotes;          // 마지막으로 받은 주문서 전체 (같은 이름도 남은 거래 횟수별로 따로)
        bool m_hasResult{};                                         // 한 번이라도 결과를 받았는지
        std::optional<Models::ScrollPart> m_runningPart;            // 조회 중인 부위 (nullopt = 전체)
        std::optional<Models::ScrollPart> m_fetchedPart;            // 지금 m_quotes를 받은 부위 (nullopt = 전체)
        Models::EnchantScrollPage m_page;                           // 지금 보이는 페이지
        std::wstring m_searchedAtText;                              // 마지막 조회 시각 글자
    };
}
