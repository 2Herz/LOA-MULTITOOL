export module LostArkMultiTool.Views.InfusionCalculatorManager;  // 마력 주입 계산기 매니저 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.BackgroundTask;   // 무기고 조회 (백그라운드)
import LostArkMultiTool.Core.Input;        // 입력 모듈 가져오기
import LostArkMultiTool.Core.Renderer;     // 렌더러 모듈 가져오기
import LostArkMultiTool.Core.ToolContext;  // 공용 서비스 묶음 가져오기
import LostArkMultiTool.Core.ToolManager;  // 탭 매니저 인터페이스 가져오기
import LostArkMultiTool.Models.CharacterArmory;   // 캐릭터 무기고 (조회 결과)
import LostArkMultiTool.Models.CombatPhaseData;   // 슬롯 묶음 (보구 · 장신구)
import LostArkMultiTool.Services.InfusionCalculator;       // 계산 입력 · 결과
import LostArkMultiTool.Services.InfusionCalculatorStore;  // 입력 저장소 (InfusionCalculatorData.json)
import LostArkMultiTool.Views.InfusionCalculatorView;      // 화면
import LostArkMultiTool.Views.MaterialPriceProvider;       // 마력핵 시세 (귀속재료 계산기가 빌려줌)

export namespace LostArkMultiTool::Views  // 화면 네임스페이스 내보내기 시작
{
    // 마력 주입 계산기 최상위 매니저 (위상 · 옵션 목표까지 주입 횟수 · 골드 · 마력핵 · 마력 제어기)
    // ToolManager(탭으로 동작) 상속 (Application이 하나만 만들어 소유)
    // 화면 = InfusionCalculatorView, 계산 = InfusionCalculator (표는 Models::InfusionData · CombatPhaseData), 저장 = InfusionCalculatorStore
    // 캐릭터 조회 = MarketAPI::GetArmory (전투력 시뮬레이터와 같은 경로, 조회 1번에 API 1회) → 성물 · 인장 · 장신구 6부위의 위상 · 지금 3줄
    //   조회 전 · 실패 · 캐릭터 기준을 끄면 수동 입력(부위 종류 · 부위 수 · 현재 위상)으로 계산
    // 마력핵 시세는 MaterialPriceProvider(귀속재료 계산기)의 캐시를 읽기만 함 → 시세 API 호출을 새로 만들지 않음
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
        void Shutdown() override;                               // 조회 대기 · 바뀐 입력 저장 후 정리

        void OnActivated() override;     // 탭이 선택됨 (포커스 복원)
        void OnDeactivated() override;   // 탭 선택이 풀림 (포커스 내려놓기 · 바뀐 입력 저장)

        void Update(double deltaSeconds) override;             // 보는 탭: 화면 + 조회 결과 · 시세 반영 + 저장 지연
        void UpdateBackground(double deltaSeconds) override;   // 안 보는 탭: 조회 결과 · 시세 반영 · 저장 지연만
        void Render(Core::Renderer& renderer, const Core::RectF& contentArea) override;   // 화면 그리기

        [[nodiscard]] bool HandleInput(const Core::InputEvent& event) override;   // 입력 처리
        [[nodiscard]] Core::CursorShape GetCursor() const noexcept override;      // 커서 모양

    private:
        // 조회한 캐릭터의 마력 주입 부위 하나 (성물 · 인장 · 목걸이 · 귀걸이 1 · 2 · 반지 1 · 2 · 팔찌 중 장착한 것)
        struct ArmoryPart
        {
            std::string m_key;                                    // 저장 키 ("성물" · "귀걸이 1" …, UTF-8)
            std::string m_itemName;                               // 아이템 이름 (UTF-8)
            std::string m_gradeName;                              // 아이템 등급 ("유물" · "고대", 글자색)
            Models::CombatPhaseData::EnchantGroup m_group{};      // 보구 / 장신구
            int m_phase{};                                        // 무기고 위상 (0 = 정보 없음 → 1위상으로 계산)
            std::vector<Services::InfusionCalculator::CurrentLine> m_lines;   // 지금 3줄 (종류 · 등급)
            std::wstring m_linesText;                             // 지금 3줄 표시 글자 ("스위 최상급 · 마나 하급 · …")
        };

        // ===== 사용자 동작 =====
        void OnInputChanged();    // 입력이 바뀜 → 해석 · 저장 예약 · 다시 계산
        void OnGroupChanged();    // 부위 종류가 바뀜 → 부위 수 기본값 (보구 2 · 장신구 6)
        void OnRefreshPrice();    // [시세 갱신] → 귀속재료 계산기의 시세 갱신 요청
        void OnPartClicked(std::size_t row);   // 부위 표 선택 칸 → 포함 ↔ 제외

        // ===== 캐릭터 조회 =====
        void RequestLookup(const std::wstring& characterName);   // 무기고 조회 시작 (백그라운드, API 1회)
        void FinishLookup();                                      // 조회가 끝남 (화면 스레드)
        void ApplyArmory(const Models::CharacterArmory& armory);  // 무기고 → 부위 목록 · 서포터 · 선택 복원
        void HandleAPIKeyError(const std::string& message);       // API 키 오류 (다른 탭과 같은 안내)
        void StoreSelection();                                    // 고른 부위를 저장소에 기록
        [[nodiscard]] bool IsCharacterMode() const noexcept;      // 조회한 캐릭터 기준으로 계산 중인지

        // ===== 계산 · 화면 =====
        void Recalculate();       // 계산 → 모든 화면 갱신
        void RefreshPriceState(); // 시세 갱신 중 · 시세 번호 확인 (바뀌면 다시 계산)
        void RefreshSetup();      // 시세 줄 · 머리말 요약 · 조회 상태
        void RefreshStats();      // 통계 카드 · 안내 한 줄
        void RefreshPhase();      // 위상 구간 표 (수동)
        void RefreshParts();      // 부위 표 (캐릭터)
        void RefreshCost();       // 비용 표
        void RefreshValue();      // 달성 시 수치 표
        void SaveData();          // 저장 (실패하면 안내)
        [[nodiscard]] std::optional<double> FindCorePrice(Models::CombatPhaseData::EnchantGroup group) const;   // 그 묶음 마력핵 시세 (없으면 nullopt)

        Core::ToolContext* m_context{};                  // Application이 소유 (Initialize ~ Shutdown 동안만 유효)
        MaterialPriceProvider* m_priceProvider{};        // 마력핵 시세 제공자 (없으면 nullptr → 시세 없이 개수만, Application이 소유)

        // 선언 순서 = 생성 순서 (화면이 저장소 값을 쓰므로 반대 순서로 해제)
        std::unique_ptr<Services::InfusionCalculatorStore> m_store;   // 입력 저장소
        std::unique_ptr<InfusionCalculatorView> m_view;               // 화면

        Core::BackgroundTask<Models::CharacterArmory> m_armoryTask;   // 무기고 조회
        std::vector<ArmoryPart> m_parts;                              // 조회한 캐릭터의 부위 (표 순서)
        std::vector<bool> m_partSelected;                             // 부위마다 계산에 넣었는지 (m_parts와 같은 순서)
        std::vector<Services::InfusionCalculator::PartPlan> m_partPlans;   // 부위마다 계산 결과 (m_parts와 같은 순서)
        Services::InfusionCalculator::PartTotal m_partTotal;          // 선택 부위 합계
        std::string m_characterName;                                  // 조회한 캐릭터 이름 (UTF-8)
        std::string m_className;                                      // 조회한 캐릭터 직업 (UTF-8)
        bool m_hasArmory{};                                           // 이번 실행에서 조회에 성공했는지
        bool m_isAutoSupporter{};                                     // 조회 때 서포터로 판별됐는지 (안내용)
        std::optional<std::wstring> m_lookupError;                    // 마지막 조회 오류 (조회 줄에 표시)

        Services::InfusionCalculator::InfusionRequest m_request;      // 지금 공통 입력 (범위 안으로 맞춘 값)
        Services::InfusionCalculator::InfusionPlan m_plan;            // 수동 입력 결과 (부위당, 캐릭터 기준이면 옵션 확률 카드에도 씀)
        Services::InfusionCalculator::InfusionCost m_cost;            // 수동 입력 비용 (부위 수 · 시세 반영)
        std::optional<double> m_corePrice;                            // 수동 부위 종류의 마력핵 시세
        std::uint64_t m_priceRevision{};                              // 마지막으로 읽은 시세 번호
        bool m_isPriceRefreshing{};                                   // 마지막으로 본 시세 갱신 중 여부
        bool m_isDirty{};                                             // 저장하지 않은 입력이 있음
        double m_saveDelaySeconds{};                                  // 마지막 입력 뒤 흐른 시간 (일정 시간 입력이 없으면 저장)
    };
}
