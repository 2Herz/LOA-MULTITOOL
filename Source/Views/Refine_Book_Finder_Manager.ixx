export module LostArkMultiTool.Views.RefineBookFinderManager;

import std;
import LostArkMultiTool.Core.MarketAlarmBook;   // 알림 판정용 시세
import LostArkMultiTool.Core.MarketAPI;
import LostArkMultiTool.Core.RefineBookPriceService;
import LostArkMultiTool.Core.ToolContext;
import LostArkMultiTool.Models.MarketAlarm;     // 거래소 품목 알림
import LostArkMultiTool.Models.MarketItem;
import LostArkMultiTool.Views.MarketFinderManagerBase;   // 조회 · 자동 갱신 · 오류 안내 공통 흐름
import LostArkMultiTool.Views.MarketFinderViewBase;
import LostArkMultiTool.Views.RefineBookFinderView;

export namespace LostArkMultiTool::Views
{
    // 강화책 검색기 최상위 매니저 (이 툴의 화면구성 · 렌더링 · 모델을 묶어서 관리)
    // MarketFinderManagerBase(탭 · 조회 · 자동 갱신 흐름) 상속 (Application이 하나만 만들어 소유)
    // 화면구성 · 렌더링 = RefineBookFinderView, 모델 = RefineBookPriceService(거래소 야금술 · 재봉술 시세)
    class RefineBookFinderManager final : public MarketFinderManagerBase
    {
    public:
        RefineBookFinderManager();                                        // 생성 (Application이 소유)
        ~RefineBookFinderManager() override;                              // 소멸
        RefineBookFinderManager(const RefineBookFinderManager&) = delete;            // 복사 금지 (하나만 존재)
        RefineBookFinderManager& operator=(const RefineBookFinderManager&) = delete;   // 복사 대입 금지

        [[nodiscard]] std::wstring_view GetTabTitle() const noexcept override;

        void Initialize(Core::ToolContext& context) override;
        void Shutdown() override;

    private:
        // ===== 공통 조회 흐름의 단계 (MarketFinderManagerBase) =====
        [[nodiscard]] MarketFinderViewBase* GetMarketView() const noexcept override;
        [[nodiscard]] FetchWork MakeFetchWork(Core::MarketAPI& marketAPI) const override;
        void ApplyQuotes(QuoteList quotes) override;
        void RefreshQuotes(bool isApplied) override;

        // ===== 목표가 알림 (MarketFinderManagerBase) =====
        [[nodiscard]] std::vector<Core::MarketAlarmQuote> MakeAlarmQuotes() const override;
        void ShowAlarmItem(const Models::MarketAlarmItem& item) override;   // 표에서 그 책을 선택

        // ===== 화면 갱신 =====
        void RefreshTables();   // 종류별로 나눠 두 표에 채움 + 상태 글자

        // 선언 순서 = 생성 순서 (화면은 서비스 결과를 쓰므로 반대 순서로 해제)
        std::unique_ptr<Core::RefineBookPriceService> m_service;
        std::unique_ptr<RefineBookFinderView> m_view;
    };
}
