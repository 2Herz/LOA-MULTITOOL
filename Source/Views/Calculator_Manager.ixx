export module LostArkMultiTool.Views.CalculatorManager;

import std;
import LostArkMultiTool.Core.AssetCalculator;
import LostArkMultiTool.Core.BackgroundTask;
import LostArkMultiTool.Core.DataRepository;
import LostArkMultiTool.Core.Input;
import LostArkMultiTool.Core.IntervalTimer;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Core.ToolContext;
import LostArkMultiTool.Core.ToolManager;
import LostArkMultiTool.Models.Character;
import LostArkMultiTool.Models.CharacterInfo;
import LostArkMultiTool.Views.CalculatorView;
import LostArkMultiTool.Views.RosterProvider;   // 원정대 목록 제공 인터페이스 (화면 인식이 씀)
import LostArkMultiTool.Views.MaterialPriceProvider;   // 재료 시세 제공 인터페이스 (마력 주입 계산기가 마력핵 시세에 씀)

export namespace LostArkMultiTool::Views
{
    // 귀속재료 계산기 최상위 매니저 (이 툴의 화면구성 · 렌더링 · 모델을 묶어서 관리)
    // ToolManager(탭으로 동작) + RosterProvider(화면 인식에 원정대 목록 제공) + MaterialPriceProvider(마력 주입 계산기에 시세 제공) 다중 상속, Application이 하나만 만들어 소유
    // 화면구성 · 렌더링 = CalculatorView, 모델 = DataRepository(저장 파일) + AssetCalculator(시세 · 계산)
    // 매니저는 둘 사이에서 사용자 동작 → 모델 변경 → 화면 갱신을 이어 줌 (원본 Form1의 이벤트 처리 부분)
    class CalculatorManager final : public Core::ToolManager, public RosterProvider, public MaterialPriceProvider
    {
    public:
        CalculatorManager();                                          // 생성 (Application이 소유)
        ~CalculatorManager() override;                                // 소멸
        CalculatorManager(const CalculatorManager&) = delete;         // 복사 금지 (하나만 존재)
        CalculatorManager& operator=(const CalculatorManager&) = delete;   // 복사 대입 금지

        [[nodiscard]] std::wstring_view GetTabTitle() const noexcept override;

        void Initialize(Core::ToolContext& context) override;
        void Shutdown() override;

        void OnActivated() override;
        void OnDeactivated() override;

        void Update(double deltaSeconds) override;
        void UpdateBackground(double deltaSeconds) override;   // 안 보는 탭: 시세 · 원정대 결과 반영 · 자동 갱신만 (화면 갱신 뺌)
        void Render(Core::Renderer& renderer, const Core::RectF& contentArea) override;

        [[nodiscard]] bool HandleInput(const Core::InputEvent& event) override;
        [[nodiscard]] Core::CursorShape GetCursor() const noexcept override;
        [[nodiscard]] std::optional<std::wstring> GetBackgroundStatus() const override;

        // ===== 원정대 목록 (RosterProvider: 오버레이 화면 인식이 현재 캐릭터 비교에 씀) =====
        [[nodiscard]] const std::vector<std::string>& GetRosterNames() const noexcept override;    // 캐릭터 선택 순서의 이름 (UTF-8)
        [[nodiscard]] std::uint64_t GetRosterRevision() const noexcept override;                  // 목록을 다시 만들 때마다 바뀌는 번호
        [[nodiscard]] const Models::Character* FindCharacter(const std::string& name) const override;   // 저장된 캐릭터 (없으면 nullptr)
        [[nodiscard]] bool IsRosterSyncing() const noexcept override;                             // 원정대 불러오는 중
        void RefreshRoster(const std::wstring& mainCharacterName) override;                       // 이 캐릭터 기준으로 원정대 다시 받기 ([갱신])
        void RequestRefresh();                                              // 시세 갱신 (단축키 Ctrl+Shift+F5)

        // ===== 재료 시세 (MaterialPriceProvider: 마력 주입 계산기가 마력핵 시세를 빌려 씀 → API 호출을 늘리지 않음) =====
        [[nodiscard]] std::optional<double> FindMaterialPrice(std::string_view materialKey) const override;   // 저장 키 → 1개 단가 (시세 전이면 nullopt)
        [[nodiscard]] std::uint64_t GetPriceRevision() const noexcept override;                                // 시세 갱신이 끝날 때마다 바뀌는 번호
        [[nodiscard]] bool IsPriceRefreshing() const noexcept override;                                        // 시세 갱신 중
        void RefreshPrices() override;                                                                          // 시세 갱신 요청 ([시세 갱신]과 같은 흐름)

    private:
        // ===== 사용자 동작 =====
        void SyncRoster(const std::wstring& mainCharacterName);   // 원정대 동기화 (백그라운드)
        void StartRefresh(bool isAuto);                             // 시세 갱신 (백그라운드)
        void SetAutoRefresh(bool isEnabled);
        void SelectCharacter();
        void ResetInput();   // [입력 초기화] (고른 캐릭터의 수량을 확인 후 모두 0으로)
        void EditQuantity(std::size_t materialIndex, double quantity);   // 보유수량 칸 하나 수정 (재료마다 수량 하나)

        // ===== 백그라운드 작업이 끝났을 때 (화면 스레드에서) =====
        void FinishRefresh();
        void FinishRosterSync();
        void HandleAPIKeyError(const std::string& message);

        // ===== 화면 갱신 =====
        void LoadCharacterList();
        void RefreshView();   // 계산이 끝날 때마다 호출 (원본 RefreshUI)
        [[nodiscard]] double UpdateChart();
        void UpdateSummary();   // 히어로 · KPI · 캐릭터별 자산 값 모으기 (읽기만 함)

        [[nodiscard]] std::vector<const Models::Character*> GetDisplayedCharacters() const;
        [[nodiscard]] double CalculateRosterTotal() const;   // 모든 캐릭터의 재료값 합계
        void ShowRosterQuantities();                         // 재료마다 모든 캐릭터의 보유수량 합계 → 원정대 보유 열
        [[nodiscard]] std::optional<std::string> GetSelectedCharacterName() const;
        void TrySave();

        Core::ToolContext* m_context{};   // Application이 소유 (Initialize ~ Shutdown 동안만 유효)

        // 선언 순서 = 생성 순서 (계산기는 저장소를, 화면은 둘을 쓰므로 반대 순서로 해제)
        std::unique_ptr<Core::DataRepository> m_repository;
        std::unique_ptr<Core::AssetCalculator> m_calculator;
        std::unique_ptr<CalculatorView> m_view;

        std::vector<std::string> m_characterNames;   // 캐릭터 선택 목록과 같은 순서의 이름 (선택 번호 = 이름 번호)

        Core::BackgroundTask<void> m_refreshTask;                                     // 시세 갱신
        Core::BackgroundTask<std::vector<Models::CharacterInfo>> m_rosterTask;        // 원정대 동기화
        Core::IntervalTimer m_autoRefreshTimer;
        bool m_isAutoRefreshEnabled{};
        bool m_isAutoRefreshRun{};   // 지금 진행 중인 시세 갱신이 자동 갱신인지 (완료 · 오류 알림 방식이 다름)

        std::wstring m_refreshedText;       // 이번 실행에서 마지막으로 시세를 갱신한 시각 (아직이면 빈 글자)
        std::uint64_t m_rosterRevision{};   // 캐릭터 목록 번호 (LoadCharacterList마다 1씩)
        std::uint64_t m_priceRevision{};    // 시세 번호 (시세 갱신이 끝날 때마다 1씩, 마력 주입 계산기가 다시 읽을지 판단)
    };
}
