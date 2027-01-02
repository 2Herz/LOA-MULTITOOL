export module LostArkMultiTool.Views.MarketFinderManagerBase;

import std;                                          // std::function · std::vector · std::optional
import LostArkMultiTool.Core.BackgroundTask;         // 백그라운드 조회
import LostArkMultiTool.Core.IntervalTimer;          // 자동 갱신 주기
import LostArkMultiTool.Core.MarketAlarmBook;        // 탭별 목표가 알림 (추가 · 삭제 · 판정)
import LostArkMultiTool.Core.MarketAlarmRepository;  // 알림 저장소 (세 탭 공용)
import LostArkMultiTool.Core.MarketAPI;              // 거래소 API
import LostArkMultiTool.Models.MarketAlarm;          // 거래소 품목 알림
import LostArkMultiTool.Models.MarketItem;           // 거래소 시세 한 품목
import LostArkMultiTool.Views.FinderManagerBase;     // 검색기 매니저 공통 바탕
import LostArkMultiTool.Views.FinderViewBase;        // 검색기 화면 공통 바탕
import LostArkMultiTool.Views.MarketFinderViewBase;  // 갱신 버튼 · 자동 갱신 체크가 있는 화면 바탕

export namespace LostArkMultiTool::Views
{
    // 검색기마다 다른 안내 글자 (나머지 문구는 3종이 같아서 바탕 클래스에 둠)
    struct MarketFinderTexts
    {
        std::wstring_view m_shortName;          // 트레이 안내 앞 이름 ("유각" → "유각: 5분마다 시세를 자동으로 갱신해요.")
        std::wstring_view m_refreshingText;     // 조회 중 상태 글자 ("유물 각인서 시세 조회 중...")
        std::wstring_view m_autoFailedTitle;    // 자동 갱신 실패 토스트 제목 ("유각 시세 자동 갱신 실패")
        std::wstring_view m_refreshDoneText;    // 직접 갱신을 눌렀을 때 완료 토스트 ("유각 시세를 갱신했어요.")
    };

    // 거래소 시세를 5분마다 자동 갱신하는 검색기 매니저(젬 · 유각 · 강화책)의 공통 바탕 (템플릿 메서드 패턴)
    // 조회 요청 → 백그라운드 조회 → 결과 반영 · 오류 안내 → 자동 갱신 일정 흐름을 한곳에서 맡고,
    // 서비스마다 다른 "조회 · 반영 · 화면 채우기"만 파생 매니저가 구현함
    // (보석 검색기는 감시 / 전체 두 단계 스케줄러를 써서 흐름이 달라 FinderManagerBase만 씀)
    class MarketFinderManagerBase : public FinderManagerBase
    {
    public:
        ~MarketFinderManagerBase() override;

        void Update(double deltaSeconds) override;                                  // 화면 갱신 · 조회 결과 반영 · 자동 갱신 주기
        void UpdateBackground(double deltaSeconds) override;                        // 안 보는 탭: 조회 결과 반영 · 자동 갱신 주기만 (화면 갱신 뺌)
        [[nodiscard]] std::optional<std::wstring> GetBackgroundStatus() const override;   // 자동 갱신이 켜져 있으면 트레이 안내
        void OnAPIKeyChanged() override;                                            // 키 오류로 멈춘 자동 갱신을 다시 켬

    protected:
        using QuoteList = std::vector<Models::MarketItem>;   // 한 번 조회한 시세 목록
        using FetchWork = std::function<QuoteList()>;        // 백그라운드에서 실행할 조회

        explicit MarketFinderManagerBase(const MarketFinderTexts& texts);   // texts = 검색기마다 다른 안내 글자

        // ===== 파생 매니저가 구현하는 단계 =====
        [[nodiscard]] virtual MarketFinderViewBase* GetMarketView() const noexcept = 0;           // 파생 매니저의 화면
        [[nodiscard]] virtual FetchWork MakeFetchWork(Core::MarketAPI& marketAPI) const = 0;      // 서비스 조회 (서비스 포인터만 담아 백그라운드로)
        virtual void ApplyQuotes(QuoteList quotes) = 0;                                           // 받은 시세를 서비스에 반영 (실패하면 예외)
        virtual void OnQuotesApplied();                                                           // 반영 직후 (기본: 없음, 예외는 조회 실패와 같이 안내)
        virtual void RefreshQuotes(bool isApplied) = 0;                                           // 조회가 끝난 뒤 표 · 상태 다시 채우기
        virtual void PollExtraTasks();                                                            // 조회 결과 반영 뒤 · 자동 갱신 주기 앞에 확인할 다른 작업 (기본: 없음)

        // ===== 목표가 알림에서 파생 매니저가 알려 주는 것 =====
        [[nodiscard]] virtual std::vector<Core::MarketAlarmQuote> MakeAlarmQuotes() const = 0;      // 알림을 걸 수 있는 품목과 현재 최저가 (표와 같은 품목만)
        [[nodiscard]] virtual std::wstring MakeAlarmName(const Models::MarketAlarmItem& item) const;   // 알림 목록에 적을 이름 (기본: 거래소 이름 그대로)
        virtual void ShowAlarmItem(const Models::MarketAlarmItem& item) = 0;                         // 알림을 고르면 표 · 그래프도 그 품목으로

        [[nodiscard]] FinderViewBase* GetFinderView() const noexcept override;   // = GetMarketView()

        // ===== 파생 매니저가 부르는 도구 =====
        void ConnectRefreshControls();                    // 화면의 [시세 갱신] · 자동 갱신 체크를 이 매니저에 연결 (Initialize에서)
        void ConnectAlarmControls(Models::MarketAlarmTab tab);   // 목표가 알림 카드 연결 + 저장된 알림 표시 (Initialize에서, 화면을 만든 뒤)
        void SelectAlarmItem(const std::string& name, std::string_view gradeName);   // 표에서 고른 품목을 알림 입력칸에 + 현재 최저가를 목표가에 미리 채움
        void StopRefresh();                               // 자동 갱신을 멈추고 진행 중인 조회가 끝날 때까지 기다림 (Shutdown · 소멸 때)
        [[nodiscard]] bool IsRefreshing() const noexcept; // 조회 중인지 (상태 글자를 덮어쓰지 않기 위함)

    private:
        void RequestRefresh(bool isAuto);     // 조회 시작 (이미 조회 중이거나 호출 한도가 부족하면 건너뜀)
        void SetAutoRefresh(bool isEnabled);  // 켜면 바로 한 번 + 5분마다
        void FinishRefresh();                 // 백그라운드 조회가 끝났을 때 (화면 스레드에서)

        // ===== 목표가 알림 (Market_Finder_Manager_Base_Alarm.cpp) =====
        [[nodiscard]] bool ApplyAlarms(bool isAuto);   // 새 시세로 판정 · 알림 · 목록 갱신 (상태를 저장하지 못했으면 안내하고 false)
        void AddAlarm();                               // [추가/변경]
        void RemoveAlarm();                            // [삭제] (확인을 받은 뒤)
        void SelectAlarm(std::size_t alarmIndex);      // 알림 목록에서 고름
        void RefreshAlarmChoices();                    // 품목 목록 상자 (조회한 품목 + 목록에 없는 알림 품목)
        void RefreshAlarmList();                       // 알림 표 (상태 · 현재 최저가)
        void SelectAlarmChoice(const Models::MarketAlarmItem& item);   // 입력칸의 품목 바꾸기 (목록에 없으면 그대로)
        [[nodiscard]] const Core::MarketAlarmQuote* FindAlarmQuote(const Models::MarketAlarmItem& item) const noexcept;   // 마지막 조회의 그 품목 (없으면 nullptr)
        [[nodiscard]] std::optional<std::int64_t> GetAlarmPrice(const Models::MarketAlarmItem& item) const noexcept;      // 그 품목의 현재 최저가

        MarketFinderTexts m_texts;                       // 검색기마다 다른 안내 글자
        Core::BackgroundTask<QuoteList> m_refreshTask;   // 시세 조회
        Core::IntervalTimer m_autoTimer;                 // 자동 갱신 주기 (5분)
        bool m_isRunningAuto{};                          // 진행 중인 조회가 자동 갱신인지 (오류 알림 방식이 다름)
        bool m_isAutoRefreshWanted{};                    // 사용자가 켠 상태 (키 오류로 잠시 꺼도 기억 → 키를 바꾸면 다시 켬)

        // 선언 순서 = 생성 순서 (알림 묶음이 저장소를 참조하므로 저장소가 나중에 해제됨)
        std::shared_ptr<Core::MarketAlarmRepository> m_alarmRepository;   // 세 탭이 함께 쓰는 알림 저장소
        std::unique_ptr<Core::MarketAlarmBook> m_alarmBook;               // 이 탭의 알림 (연결 전에는 비어 있음)
        std::vector<Core::MarketAlarmQuote> m_alarmQuotes;                // 마지막으로 조회에 성공한 시세
        std::vector<Models::MarketAlarmItem> m_alarmChoices;              // 품목 목록 상자 순서대로의 품목
        std::optional<Models::MarketAlarmItem> m_selectedAlarm;           // 알림 목록에서 고른 알림 (삭제 대상)
        bool m_hasAlarmQuotes{};                                          // 이번 실행에서 조회에 성공했는지 ("확인 전" 구분)
    };
}
