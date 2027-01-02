export module LostArkMultiTool.Views.ArkGemFinderManager;

import std;
import LostArkMultiTool.Core.BackgroundTask;
import LostArkMultiTool.Core.BoundGemRepository;
import LostArkMultiTool.Core.MarketAlarmBook;   // 알림 판정용 시세
import LostArkMultiTool.Core.MarketAPI;
import LostArkMultiTool.Core.PriceHistoryRepository;
import LostArkMultiTool.Core.ArkGemPriceService;
import LostArkMultiTool.Core.ToolContext;
import LostArkMultiTool.Models.BoundGemData;  // 젬 · 등급 이름 · 수량
import LostArkMultiTool.Models.BoundGemRosterData;
import LostArkMultiTool.Models.CharacterInfo;
import LostArkMultiTool.Models.MarketAlarm;     // 거래소 품목 알림
import LostArkMultiTool.Models.MarketItem;
import LostArkMultiTool.Views.ArkGemFinderView;
import LostArkMultiTool.Views.MarketFinderManagerBase;   // 조회 · 자동 갱신 · 오류 안내 공통 흐름
import LostArkMultiTool.Views.MarketFinderViewBase;

export namespace LostArkMultiTool::Views
{
    // 젬 시세 검색기 최상위 매니저 (이 툴의 화면구성 · 렌더링 · 모델을 묶어서 관리)
    // MarketFinderManagerBase(탭 · 조회 · 자동 갱신 흐름) 상속 (Application이 하나만 만들어 소유)
    // 화면구성 · 렌더링 = ArkGemFinderView, 모델 = ArkGemPriceService(거래소 질서 · 혼돈의 젬 시세) + BoundGemRepository(귀속 젬 보유 수량)
    class ArkGemFinderManager final : public MarketFinderManagerBase
    {
    public:
        ArkGemFinderManager();                                        // 생성 (Application이 소유)
        ~ArkGemFinderManager() override;                              // 소멸
        ArkGemFinderManager(const ArkGemFinderManager&) = delete;            // 복사 금지 (하나만 존재)
        ArkGemFinderManager& operator=(const ArkGemFinderManager&) = delete;   // 복사 대입 금지

        [[nodiscard]] std::wstring_view GetTabTitle() const noexcept override;

        void Initialize(Core::ToolContext& context) override;
        void Shutdown() override;

    private:
        // ===== 공통 조회 흐름의 단계 (MarketFinderManagerBase) =====
        [[nodiscard]] MarketFinderViewBase* GetMarketView() const noexcept override;
        [[nodiscard]] FetchWork MakeFetchWork(Core::MarketAPI& marketAPI) const override;
        void ApplyQuotes(QuoteList quotes) override;
        void RefreshQuotes(bool isApplied) override;   // 성공했으면 시세 기록 → 표 → 원정대 가치 기록 순서
        void PollExtraTasks() override;                // 원정대 동기화가 끝났는지 확인

        // ===== 목표가 알림 (MarketFinderManagerBase) =====
        [[nodiscard]] std::vector<Core::MarketAlarmQuote> MakeAlarmQuotes() const override;   // 표에 보이는 영웅 등급만
        void ShowAlarmItem(const Models::MarketAlarmItem& item) override;                      // 표 · 그래프를 그 젬으로

        // ===== 화면 갱신 =====
        void RefreshTables();   // 종류별로 나눠 두 표에 채움 (영웅 등급만) + 귀속 젬 계산기 + 상태 글자
        void RefreshBoundGems();   // 수량 × 단가로 계산기 표 채우기
        void ChangeQuantity(std::size_t gemIndex, std::size_t gradeIndex, const std::wstring& text);   // 수량 칸 확정 → 저장 → 다시 계산

        // ===== 귀속 젬 계산기 원정대 · 캐릭터 =====
        void SyncRoster(const std::wstring& mainCharacterName);   // 원정대 동기화 (백그라운드)
        void FinishRosterSync();                                  // 동기화가 끝났을 때 (화면 스레드에서)
        void LoadCharacterList();                                 // 캐릭터 선택 목록 다시 채우기 (★ 원정대 전체 ★ + 캐릭터)
        void SelectCharacter();                                   // 선택에 맞게 수량 잠금 · 표 갱신
        [[nodiscard]] Models::BoundGemCharacter* GetSelectedCharacter();   // 원정대 전체 · 선택 없음이면 nullptr
        void TrySave();

        // ===== 귀속 젬 가치 그래프 =====
        void RecordHistory();   // 시세가 있으면 오늘(06시 기준) 원정대 총 가치를 기록 → 저장 → 그래프 갱신
        void UpdateChart();

        // ===== 젬 시세 일별 최저가 기록 · 그래프 =====
        void RecordPriceHistory();   // 조회가 성공할 때마다 표에 보이는 젬별 오늘(06시 기준) 최저가 기록 + 저장
        void SavePriceHistory();     // 기록 저장 (실패하면 알리고 다음 기회에 다시 시도)
        void SelectPriceRow(bool isOrder, std::size_t row);   // 표에서 고른 행의 젬을 그래프 대상으로
        void RefreshPriceChart();    // 고른 젬의 일별 최저가 그래프

        // 선언 순서 = 생성 순서 (화면은 서비스 결과를 쓰므로 반대 순서로 해제)
        std::unique_ptr<Core::ArkGemPriceService> m_service;
        std::unique_ptr<Core::BoundGemRepository> m_boundGemRepository;
        std::unique_ptr<Core::PriceHistoryRepository> m_priceHistoryRepository;   // 젬 시세 일별 최저가 기록 (ArkGemFinderData.json)
        std::unique_ptr<ArkGemFinderView> m_view;

        Core::BackgroundTask<std::vector<Models::CharacterInfo>> m_rosterTask;   // 원정대 동기화
        double m_rosterValue{};                       // 마지막으로 계산한 원정대 귀속 젬 총 가치 (그래프 기록용)
        std::vector<std::string> m_characterNames;   // 캐릭터 선택 1번부터와 같은 순서의 이름 (0번 = 원정대 전체)

        std::vector<std::string> m_orderKeys;            // 질서 표 행 순서대로의 기록 키
        std::vector<std::string> m_chaosKeys;            // 혼돈 표 행 순서대로의 기록 키
        std::optional<std::string> m_selectedPriceKey;   // 그래프에 보여 줄 젬 (표를 다시 채워도 유지)
        bool m_isPriceHistoryDirty{};                    // 저장하지 못한 기록이 있음 (종료할 때 한 번 더 시도)
    };
}
