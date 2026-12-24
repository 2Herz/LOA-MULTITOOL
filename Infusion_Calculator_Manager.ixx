export module LostArkMultiTool.Views.InfusionCalculatorManager;  // 마력 주입 계산기 매니저 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.Input;        // 입력 모듈 가져오기
import LostArkMultiTool.Core.Renderer;     // 렌더러 모듈 가져오기
import LostArkMultiTool.Core.ToolContext;  // 공용 서비스 묶음 가져오기
import LostArkMultiTool.Core.ToolManager;  // 탭 매니저 인터페이스 가져오기
import LostArkMultiTool.Services.InfusionCalculator;       // 계산 입력 · 결과
import LostArkMultiTool.Services.InfusionCalculatorStore;  // 입력 저장소 (InfusionCalculatorData.json)
import LostArkMultiTool.Views.InfusionCalculatorView;      // 화면
import LostArkMultiTool.Views.MaterialPriceProvider;       // 마력핵 시세 (귀속재료 계산기가 빌려줌)

export namespace LostArkMultiTool::Views  // 화면 네임스페이스 내보내기 시작
{
    // 마력 주입 계산기 최상위 매니저 (위상 · 옵션 목표까지 주입 횟수 · 골드 · 마력핵 · 마력 제어기)
    // ToolManager(탭으로 동작) 상속 (Application이 하나만 만들어 소유)
    // 화면 = InfusionCalculatorView, 계산 = InfusionCalculator (표는 Models::InfusionData · CombatPhaseData), 저장 = InfusionCalculatorStore
    // 마력핵 시세는 MaterialPriceProvider(귀속재료 계산기)의 캐시를 읽기만 함 → API 호출을 새로 만들지 않음
    class InfusionCalculatorManager final : public Core::ToolManager
    {
    public:
        InfusionCalculatorManager();                                          // 시세 연결 없이 생성 (자체 검사 헤드리스 탭용)
        explicit InfusionCalculatorManager(MaterialPriceProvider& priceProvider);   // 시세 제공자와 함께 생성 (Application이 소유, 제공자가 이 매니저보다 오래 삶)
        ~InfusionCalculatorManager() override;                                // 소멸
        InfusionCalculatorManager(const InfusionCalculatorManager&) = delete;             // 복사 금지 (하나만 존재)
        InfusionCalculatorManager& operator=(const InfusionCalculatorManager&) = delete;  // 복사 대입 금지

        [[nodiscard]] std::wstring_view GetTabTitle() const noexcept override;   // 탭 제목

        void Initialize(Core::ToolContext& context) override;   // 저장소 · 화면 생성, 저장된 입력 복원
        void Shutdown() override;                               // 바뀐 입력 저장 후 정리

        void OnActivated() override;     // 탭이 선택됨 (포커스 복원)
        void OnDeactivated() override;   // 탭 선택이 풀림 (포커스 내려놓기 · 바뀐 입력 저장)

        void Update(double deltaSeconds) override;             // 보는 탭: 화면 + 시세 반영 + 저장 지연
        void UpdateBackground(double deltaSeconds) override;   // 안 보는 탭: 시세 반영 · 저장 지연만
        void Render(Core::Renderer& renderer, const Core::RectF& contentArea) override;   // 화면 그리기

        [[nodiscard]] bool HandleInput(const Core::InputEvent& event) override;   // 입력 처리
        [[nodiscard]] Core::CursorShape GetCursor() const noexcept override;      // 커서 모양

    private:
        // ===== 사용자 동작 =====
        void OnInputChanged();    // 입력이 바뀜 → 해석 · 저장 예약 · 다시 계산
        void OnGroupChanged();    // 부위 종류가 바뀜 → 부위 수 기본값 (보구 2 · 장신구 6)
        void OnRefreshPrice();    // [시세 갱신] → 귀속재료 계산기의 시세 갱신 요청

        // ===== 계산 · 화면 =====
        void Recalculate();       // 계산 → 모든 화면 갱신
        void RefreshPriceState(); // 시세 갱신 중 · 시세 번호 확인 (바뀌면 다시 계산)
        void RefreshSetup();      // 시세 줄 · 머리말 요약
        void RefreshStats();      // 통계 카드 · 안내 한 줄
        void RefreshPhase();      // 위상 구간 표
        void RefreshCost();       // 비용 표
        void RefreshValue();      // 달성 시 수치 표
        void SaveData();          // 저장 (실패하면 안내)
        [[nodiscard]] std::optional<double> FindCorePrice() const;   // 지금 부위 종류의 마력핵 시세 (없으면 nullopt)

        Core::ToolContext* m_context{};                  // Application이 소유 (Initialize ~ Shutdown 동안만 유효)
        MaterialPriceProvider* m_priceProvider{};        // 마력핵 시세 제공자 (없으면 nullptr → 시세 없이 개수만, Application이 소유)

        // 선언 순서 = 생성 순서 (화면이 저장소 값을 쓰므로 반대 순서로 해제)
        std::unique_ptr<Services::InfusionCalculatorStore> m_store;   // 입력 저장소
        std::unique_ptr<InfusionCalculatorView> m_view;               // 화면

        Services::InfusionCalculator::InfusionRequest m_request;      // 지금 입력 (범위 안으로 맞춘 값)
        Services::InfusionCalculator::InfusionPlan m_plan;            // 마지막 계산 결과 (부위당)
        Services::InfusionCalculator::InfusionCost m_cost;            // 마지막 비용 (부위 수 · 시세 반영)
        std::optional<double> m_corePrice;                            // 마지막으로 쓴 마력핵 시세
        std::uint64_t m_priceRevision{};                              // 마지막으로 읽은 시세 번호
        bool m_isPriceRefreshing{};                                   // 마지막으로 본 시세 갱신 중 여부
        bool m_isDirty{};                                             // 저장하지 않은 입력이 있음
        double m_saveDelaySeconds{};                                  // 마지막 입력 뒤 흐른 시간 (일정 시간 입력이 없으면 저장)
    };
}
