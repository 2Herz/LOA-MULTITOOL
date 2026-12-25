export module LostArkMultiTool.Views.GemFinderManager;

import std;
import LostArkMultiTool.Core.BackgroundTask;
import LostArkMultiTool.Core.GemDataRepository;
import LostArkMultiTool.Core.GemPriceService;
import LostArkMultiTool.Core.Input;
import LostArkMultiTool.Core.IntervalTimer;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Core.ToolContext;
import LostArkMultiTool.Models.GemCatalog;
import LostArkMultiTool.Models.GemQuote;   // 보석 시세 (공용 보관함 값과 함께 고름)
import LostArkMultiTool.Services.RefreshScheduler;
import LostArkMultiTool.Views.FinderManagerBase;   // 탭 전달 · API 키 오류 · 자동 갱신 오류 안내 공통 바탕
import LostArkMultiTool.Views.FinderViewBase;
import LostArkMultiTool.Views.GemFinderView;

export namespace LostArkMultiTool::Views
{
    // 보석 최저가 검색기 최상위 매니저 (이 툴의 화면구성 · 렌더링 · 모델을 묶어서 관리)
    // FinderManagerBase(탭으로 동작 · 공통 안내) 상속 (Application이 하나만 만들어 소유)
    // 감시 / 전체 두 단계 스케줄러를 써서 조회 흐름은 다른 검색기와 달라 MarketFinderManagerBase는 쓰지 않음
    // 화면구성 · 렌더링 = GemFinderView, 모델 = GemDataRepository(저장 파일) + GemPriceService(시세 · 알림 · 기록)
    // 매니저는 사용자 동작 → 모델 변경 → 화면 갱신을 이어 주고, 자동 갱신 일정은 RefreshScheduler에 맡김 (원본 MainForm의 이벤트 처리 부분)
    class GemFinderManager final : public FinderManagerBase
    {
    public:
        GemFinderManager();                                        // 생성 (Application이 소유)
        ~GemFinderManager() override;                              // 소멸
        GemFinderManager(const GemFinderManager&) = delete;            // 복사 금지 (하나만 존재)
        GemFinderManager& operator=(const GemFinderManager&) = delete;   // 복사 대입 금지

        [[nodiscard]] std::wstring_view GetTabTitle() const noexcept override;

        void Initialize(Core::ToolContext& context) override;
        void Shutdown() override;

        void Update(double deltaSeconds) override;
        void UpdateBackground(double deltaSeconds) override;   // 안 보는 탭: 백그라운드 작업 결과 반영 · 자동 갱신만 (화면 갱신 뺌)

        [[nodiscard]] std::optional<std::wstring> GetBackgroundStatus() const override;
        void OnAPIKeyChanged() override;

    private:
        [[nodiscard]] FinderViewBase* GetFinderView() const noexcept override;   // 탭 전달(그리기 · 입력 · 포커스)에 쓰는 화면

        // ===== 자동 갱신 · 조회 =====
        void RequestRefresh(Services::RefreshMode requestedMode, bool isAuto);   // 전체 / 감시 갱신 공통 (원본 RefreshPricesAsync 앞부분)
        void SetAutoRefresh(bool isEnabled, bool isPersisted);                   // isPersisted = false면 설정 파일에 남기지 않음
        void ChangeIntervals();
        void SaveSettings();

        // ===== 백그라운드 조회가 끝났을 때 (화면 스레드에서) =====
        void FinishRefresh();
        void SharePrices(const std::vector<Core::FetchedPrice>& prices);   // 받은 시세를 공용 보관함에 (전투력 탭이 같은 보석을 다시 부르지 않게)

        // 표에 보일 시세 (이 탭에서 조회했으면 그 값, 아니면 전투력 탭이 10분 안에 받은 값 · 알림 · 기록에는 쓰지 않음)
        struct ShownPrice
        {
            std::optional<std::int64_t> m_price;   // 최저가 (매물 없음 · 조회 전이면 nullopt)
            bool m_isQueried{};                    // 조회한 값인지 ("매물 없음" / "-" 구분)
        };
        [[nodiscard]] ShownPrice GetShownPrice(const Models::GemQuote& quote) const;   // 표 · 히어로 · 통계가 함께 쓰는 시세

        // ===== 알림 · 보석 선택 =====
        void SelectGem(const Models::GemSelection& gem);   // 표의 칸 클릭 → 그래프 · 알림 입력칸에 그 보석
        void SelectAlarm(std::size_t alarmIndex);
        void AddAlarm();
        void RemoveAlarm();

        // ===== 화면 갱신 =====
        void RefreshView();   // 갱신이 끝날 때마다 호출 (원본 RefreshUI)
        void RefreshPriceGrid();   // 검색어 · 분류 · 정렬을 적용해 최저가 표를 채움 + 통계 · 히어로
        [[nodiscard]] GemStats BuildStats() const;   // 전체 시세 통계 계산
        void RefreshFocus();                         // 히어로 띠 (표에서 고른 보석)
        [[nodiscard]] GemFocus BuildFocus() const;   // 히어로 띠 값 계산
        [[nodiscard]] std::optional<std::int64_t> GetYesterdayPrice(const std::string& gemKey) const;             // 일별 기록의 어제 값 (없으면 nullopt)
        [[nodiscard]] const Models::GemQuote* FindNextLevelQuote(const Models::GemSelection& gem) const;          // 한 레벨 위 보석 (최고 레벨이면 nullptr)
        [[nodiscard]] std::optional<std::int64_t> GetNextLevelDiff(const Models::GemSelection& gem, const std::optional<std::int64_t>& price) const;   // 다음 레벨까지 차액
        void RefreshAlarmList();
        void RefreshChart();
        void UpdateStatusText();
        void UpdateRateLimitText();
        void NotifyAlarms(const std::vector<Core::ReachedAlarm>& reached);
        void ShowSaveError(const std::exception& error);

        // 선언 순서 = 생성 순서 (서비스는 저장소를, 화면은 서비스 결과를 쓰므로 반대 순서로 해제)
        std::unique_ptr<Core::GemDataRepository> m_repository;
        std::unique_ptr<Core::GemPriceService> m_service;
        std::unique_ptr<GemFinderView> m_view;

        Services::RefreshScheduler m_scheduler;
        Core::BackgroundTask<std::vector<Core::FetchedPrice>> m_refreshTask;
        Core::IntervalTimer m_autoTimer;                 // 감시 주기마다 (전체 주기 판단은 스케줄러가 누적 시간으로)

        Services::RefreshMode m_runningMode{ Services::RefreshMode::REFRESH_FULL };   // 진행 중인 조회 종류
        std::int64_t m_refreshStartedAt{};  // 진행 중인 조회를 시작한 시각 (UTC 초, 공용 보관함에 받은 시각으로 적음)
        std::uint64_t m_gemPriceRevision{}; // 표에 마지막으로 반영한 공용 보관함의 갱신 번호
        bool m_isRunningAuto{};             // 진행 중인 조회가 자동 갱신인지 (오류 알림 방식이 다름)
        bool m_isFullRefreshPending{};      // 조회 중에 전체 갱신 요청이 오면 끝나고 바로 실행
        bool m_isPendingFullAuto{ true };   // 예약된 전체 갱신이 자동 요청인지 (자동 갱신을 끄면 취소)
        bool m_isAutoRestorePending{};      // 지난번에 켜 둔 자동 갱신을 첫 프레임에 다시 켬
        std::optional<std::string> m_selectedAlarmKey;   // 알림 목록에서 선택한 알림 (보석 키, 마우스 · 키보드 모두 반영)
    };
}