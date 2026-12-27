export module LostArkMultiTool.Views.RefineSimulatorManager;

import std;
import LostArkMultiTool.Core.BackgroundTask;
import LostArkMultiTool.Core.CharacterArmoryStore;   // 캐릭터 무기고 공용 저장소 (전투력 · 마력 주입 탭과 함께 씀)
import LostArkMultiTool.Core.Input;
import LostArkMultiTool.Core.IntervalTimer;
import LostArkMultiTool.Core.RefineSimulationService;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Core.ToolContext;
import LostArkMultiTool.Core.ToolManager;
import LostArkMultiTool.Models.CharacterArmory;
import LostArkMultiTool.Models.RefinePlan;
import LostArkMultiTool.Views.RefineSimulatorView;

export namespace LostArkMultiTool::Views
{
    // 재련 시뮬레이터 최상위 매니저 (2부 <신들의 전쟁> 슬롯 재련: 8슬롯 · 0 → 25단계 · 선택 재료 · 장인의 기운)
    // ToolManager(탭으로 동작) 상속 (Application이 하나만 만들어 소유)
    // 화면구성 · 렌더링 = RefineSimulatorView, 모델 = RefineSimulationService(슬롯 입력 · 1회 비용 · 재료 가격 · 귀속 · 보유, 저장),
    // 계산 = RefineCalculator (백그라운드 스레드, 기대값 + 몬테카를로)
    class RefineSimulatorManager final : public Core::ToolManager
    {
    public:
        RefineSimulatorManager();                                        // 생성 (Application이 소유)
        ~RefineSimulatorManager() override;                              // 소멸
        RefineSimulatorManager(const RefineSimulatorManager&) = delete;            // 복사 금지 (하나만 존재)
        RefineSimulatorManager& operator=(const RefineSimulatorManager&) = delete;   // 복사 대입 금지

        [[nodiscard]] std::wstring_view GetTabTitle() const noexcept override;

        void Initialize(Core::ToolContext& context) override;
        void Shutdown() override;

        void OnActivated() override;
        void OnDeactivated() override;

        void Update(double deltaSeconds) override;
        void UpdateBackground(double deltaSeconds) override;   // 안 보는 탭: 백그라운드 작업 결과 반영 · 자동 갱신만 (화면 갱신 뺌)
        void Render(Core::Renderer& renderer, const Core::RectF& contentArea) override;

        [[nodiscard]] bool HandleInput(const Core::InputEvent& event) override;
        [[nodiscard]] Core::CursorShape GetCursor() const noexcept override;
        [[nodiscard]] std::optional<std::wstring> GetBackgroundStatus() const override;
        void OnAPIKeyChanged() override;

    private:
        // 백그라운드 계산 결과 (요청을 함께 돌려받아 화면이 결과와 입력이 맞는지 확인)
        struct CalculationOutput
        {
            Models::RefineRequest m_request;   // 계산에 쓴 슬롯 입력
            Models::RefineResult m_result;     // 결과
        };

        // ===== 시세 조회 · 자동 갱신 =====
        void RequestRefresh(bool isAuto);
        void SetAutoRefresh(bool isEnabled);
        void FinishRefresh();   // 백그라운드 조회가 끝났을 때 (화면 스레드에서)
        void HandleAPIKeyError(const std::string& message);
        void ShowAutoError(std::wstring_view title, const std::wstring& message);

        // ===== 계산 =====
        void OnCalculateClicked();   // [계산] 버튼: 지금 입력으로 다시 계산 (진행 표시 + 완료 토스트)
        void StartCalculation();
        void FinishCalculation();
        void MarkChanged(bool isPriceChanged);   // 입력이 바뀜 → 저장 + 다시 계산 + 화면 갱신

        // ===== 사용자 입력 =====
        void RequestLookup(const std::wstring& characterName);   // 캐릭터 이름으로 무기고 조회 시작 (백그라운드)
        void FinishLookup();                                      // 조회가 끝났을 때 (화면 스레드에서)
        void ApplySharedArmory(const Models::CharacterArmory& armory);   // 다른 탭이 조회한 캐릭터 반영 (보유 재료 · 목표는 그대로, 토스트 없음)
        void ApplyArmory(const Models::CharacterArmory& armory, bool isShared);  // 무기고 장비 → 슬롯 현재 단계 (표를 직접 고친 것과 같은 경로, isShared면 목표가 바뀌는 슬롯은 건너뜀)
        [[nodiscard]] bool LoadRosterHoldings(const std::wstring& characterName);   // 귀속재료 계산기에 같은 캐릭터가 있으면 보유량 불러오기 (없으면 false)
        void OnBulkTarget(const std::wstring& text);   // 포함 슬롯 목표 일괄 적용
        void OnSlotCellClicked(std::size_t row, RefineSlotColumn column);
        void OnSlotCellEdited(std::size_t row, RefineSlotColumn column, const std::wstring& text);
        void OnMaterialCellClicked(std::size_t row, RefineMaterialColumn column);
        void OnMaterialCellEdited(std::size_t row, RefineMaterialColumn column, const std::wstring& text);
        void OnCostCellEdited(std::size_t row, RefineCostColumn column, const std::wstring& text);   // 1회 시도 비용 입력 (비우면 기본값)
        void OnCostKindChanged(std::size_t kindIndex);   // 1회 시도 비용 표의 묶음 고르기 (COST_KIND_ORDER 번호)

        // ===== 화면 갱신 =====
        void RefreshAll();
        void RefreshSetup();
        void RefreshSlots();
        void RefreshMaterials();
        void RefreshCosts();    // 1회 시도 비용 표
        void RefreshStages();   // 단계별 상세 표 (m_focusSlot)
        void RefreshStatus();
        void SaveData();

        Core::ToolContext* m_context{};   // Application이 소유 (Initialize ~ Shutdown 동안만 유효)

        // 선언 순서 = 생성 순서 (화면은 서비스 결과를 쓰므로 반대 순서로 해제)
        std::unique_ptr<Core::RefineSimulationService> m_service;
        std::unique_ptr<RefineSimulatorView> m_view;

        Core::BackgroundTask<std::vector<Core::RefinePriceQuote>> m_refreshTask;
        Core::BackgroundTask<CalculationOutput> m_calculationTask;
        Core::ArmoryLookup m_armoryTask;                              // 무기고 조회 (결과는 화면 스레드에서 받고 공용 저장소를 거쳐 다른 탭도 씀)
        std::wstring m_lookupName;                                    // 지금 조회 중인(또는 마지막으로 조회한) 캐릭터 이름
        std::optional<std::wstring> m_lookupMessage;                  // 조회 결과 · 오류 안내 (상태 줄에 표시)
        Core::IntervalTimer m_autoTimer;                 // 자동 갱신 주기 (5분)

        std::optional<Models::RefineResult> m_result;                 // 마지막 계산 결과
        Models::RefineRequest m_resultRequest;                        // 그 결과의 입력 (계산 중 입력이 바뀌어도 화면은 결과와 맞게)
        std::optional<std::wstring> m_calculationError;
        bool m_isCalculationDirty{ true };
        bool m_isManualCalculation{};                                 // [계산] 버튼으로 시작한 계산이 끝나기를 기다리는 중 (끝나면 토스트)
        std::size_t m_focusSlot{};                                    // 단계별 상세에 보이는 슬롯 번호 (RefineSlot 순서, 기본 = 무기)
        std::size_t m_costKindIndex{};                                // 1회 시도 비용 표에 보이는 묶음 번호 (COST_KIND_ORDER 순서, 기본 = 무기)

        bool m_isRunningAuto{};
        bool m_isAutoRefreshWanted{};
        std::optional<std::wstring> m_lastAutoError;
    };
}
