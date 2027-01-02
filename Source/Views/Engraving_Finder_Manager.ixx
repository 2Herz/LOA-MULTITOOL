export module LostArkMultiTool.Views.EngravingFinderManager;

import std;
import LostArkMultiTool.Core.EngravingPriceService;
import LostArkMultiTool.Core.MarketAlarmBook;   // 알림 판정용 시세
import LostArkMultiTool.Core.MarketAPI;
import LostArkMultiTool.Core.PriceHistoryRepository;
import LostArkMultiTool.Core.ToolContext;
import LostArkMultiTool.Models.EngravingQuote;
import LostArkMultiTool.Models.MarketAlarm;     // 거래소 품목 알림
import LostArkMultiTool.Models.MarketItem;
import LostArkMultiTool.Views.EngravingFinderView;
import LostArkMultiTool.Views.MarketFinderManagerBase;   // 조회 · 자동 갱신 · 오류 안내 공통 흐름
import LostArkMultiTool.Views.MarketFinderViewBase;

export namespace LostArkMultiTool::Views
{
    // 유각 시세 검색기 최상위 매니저 (이 툴의 화면구성 · 렌더링 · 모델을 묶어서 관리)
    // MarketFinderManagerBase(탭 · 조회 · 자동 갱신 흐름) 상속 (Application이 하나만 만들어 소유)
    // 화면구성 · 렌더링 = EngravingFinderView, 모델 = EngravingPriceService(거래소 유물 각인서 시세)
    // 매니저는 사용자 동작 → 조회 · 검색 · 정렬 → 화면 갱신을 이어 줌
    class EngravingFinderManager final : public MarketFinderManagerBase
    {
    public:
        EngravingFinderManager();                                        // 생성 (Application이 소유)
        ~EngravingFinderManager() override;                              // 소멸
        EngravingFinderManager(const EngravingFinderManager&) = delete;            // 복사 금지 (하나만 존재)
        EngravingFinderManager& operator=(const EngravingFinderManager&) = delete;   // 복사 대입 금지

        [[nodiscard]] std::wstring_view GetTabTitle() const noexcept override;

        void Initialize(Core::ToolContext& context) override;
        void Shutdown() override;

    private:
        // ===== 공통 조회 흐름의 단계 (MarketFinderManagerBase) =====
        [[nodiscard]] MarketFinderViewBase* GetMarketView() const noexcept override;
        [[nodiscard]] FetchWork MakeFetchWork(Core::MarketAPI& marketAPI) const override;
        void ApplyQuotes(QuoteList quotes) override;
        void OnQuotesApplied() override;           // 새 시세로 오늘의 각인서별 최저가 기록
        void RefreshQuotes(bool isApplied) override;

        // ===== 목표가 알림 (MarketFinderManagerBase) =====
        [[nodiscard]] std::vector<Core::MarketAlarmQuote> MakeAlarmQuotes() const override;
        [[nodiscard]] std::wstring MakeAlarmName(const Models::MarketAlarmItem& item) const override;   // "여신의 가호" (앞말 · 뒷말 뺌)
        void ShowAlarmItem(const Models::MarketAlarmItem& item) override;                                // 표 · 그래프를 그 각인서로

        // ===== 화면 갱신 =====
        void RefreshTable();    // 검색어로 거르고 정렬해서 표에 채움 + 상태 글자
        [[nodiscard]] EngravingStats BuildStats(const std::vector<Models::EngravingQuote>& quotes) const;   // KPI · 요약 값 계산
        void RefreshHero();     // 히어로 = 고른 각인서 (없으면 가장 비싼 각인서)

        // ===== 일별 최저가 기록 · 그래프 =====
        void RecordHistory();    // 조회가 성공할 때마다 각인서별 오늘(06시 기준) 최저가 기록 + 저장
        void SaveHistory();      // 기록 저장 (실패하면 알리고 다음 기회에 다시 시도)
        void SelectRow();        // 표에서 고른 행의 각인서를 그래프 대상으로
        void RefreshChart();     // 고른 각인서의 일별 최저가 그래프

        // ===== 즐겨찾기 =====
        void ToggleFavorite();          // 고른 각인서 즐겨찾기 추가 ↔ 해제 + 저장
        void RefreshFavoriteButton();   // 고른 각인서에 맞게 [즐겨찾기] 버튼 글자 · 활성 상태

        // 선언 순서 = 생성 순서 (화면은 서비스 결과를 쓰므로 반대 순서로 해제)
        std::unique_ptr<Core::EngravingPriceService> m_service;
        std::unique_ptr<Core::PriceHistoryRepository> m_historyRepository;   // 일별 최저가 기록 (EngravingFinderData.json)
        std::unique_ptr<EngravingFinderView> m_view;

        std::vector<std::string> m_rowKeys;              // 표 행 순서대로의 기록 키 (정렬 · 검색 결과와 같은 순서)
        std::optional<std::string> m_selectedKey;        // 그래프에 보여 줄 각인서 (표를 다시 채워도 유지)
        bool m_isHistoryDirty{};                         // 저장하지 못한 기록이 있음 (종료할 때 한 번 더 시도)
    };
}
