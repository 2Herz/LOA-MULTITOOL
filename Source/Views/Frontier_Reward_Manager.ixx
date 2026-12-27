export module LostArkMultiTool.Views.FrontierRewardManager;  // 가디언 프론티어 보상 매니저 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.FrontierRewardCalculator;  // 캐릭터 입력 · 보상 계산
import LostArkMultiTool.Core.Input;                     // 입력 이벤트
import LostArkMultiTool.Core.Renderer;                  // 렌더러
import LostArkMultiTool.Core.ToolContext;               // 공용 서비스 묶음
import LostArkMultiTool.Core.ToolManager;               // 탭 매니저 인터페이스
import LostArkMultiTool.Services.FrontierRewardStore;   // 입력 저장소 (FrontierRewardData.json)
import LostArkMultiTool.Views.FrontierRewardView;       // 화면
import LostArkMultiTool.Views.RosterProvider;           // 원정대 목록 (귀속재료 계산기가 빌려줌)

export namespace LostArkMultiTool::Views  // 화면 네임스페이스 내보내기 시작
{
    // 가디언 프론티어 보상 최상위 매니저 (원정대 동기화 → 캐릭터마다 최고 단계 입력 → 원정대 총합 보상)
    // 원정대 목록 · 동기화는 RosterProvider(귀속재료 계산기)를 함께 씀 → 목록을 따로 저장하거나 API를 새로 부르지 않음
    // 계산 = FrontierRewardCalculator (표는 Models::FrontierRewardData), 저장 = FrontierRewardStore, 화면 = FrontierRewardView
    class FrontierRewardManager final : public Core::ToolManager   // 프론티어 보상 탭 매니저
    {
    public:
        FrontierRewardManager();                                          // 원정대 연결 없이 생성 (자체 검사 헤드리스 탭용)
        explicit FrontierRewardManager(RosterProvider& rosterProvider);   // 원정대 제공자와 함께 생성 (제공자가 이 매니저보다 오래 삶)
        ~FrontierRewardManager() override;                                // 소멸
        FrontierRewardManager(const FrontierRewardManager&) = delete;             // 복사 금지 (하나만 존재)
        FrontierRewardManager& operator=(const FrontierRewardManager&) = delete;  // 복사 대입 금지

        [[nodiscard]] std::wstring_view GetTabTitle() const noexcept override;  // 탭 제목

        void Initialize(Core::ToolContext& context) override;  // 저장소 · 화면 생성, 이미 저장된 원정대 표시
        void Shutdown() override;                              // 저장하지 못한 입력을 다시 저장하고 정리

        void OnActivated() override;    // 탭이 선택됨 (포커스 복원)
        void OnDeactivated() override;  // 탭 선택이 풀림 (편집 확정 · 포커스 내려놓기)

        void Update(double deltaSeconds) override;            // 보는 탭: 화면 + 원정대 변경 확인
        void UpdateBackground(double deltaSeconds) override;  // 안 보는 탭: 원정대 변경 확인만
        void Render(Core::Renderer& renderer, const Core::RectF& contentArea) override;  // 화면 그리기

        [[nodiscard]] bool HandleInput(const Core::InputEvent& event) override;  // 입력 처리
        [[nodiscard]] Core::CursorShape GetCursor() const noexcept override;     // 커서 모양

    private:
        // 표에 보이는 캐릭터 한 명
        struct RosterMember   // 원정대 캐릭터 한 명
        {
            std::string m_name;                                      // 이름 (UTF-8, 저장 키)
            std::wstring m_detail;                                   // "직업\nLv.1,740.83"
            Core::FrontierRewardCalculator::CharacterInput m_input;  // 최고 단계 · 택1 재료
        };

        // ===== 사용자 동작 =====
        void OnSyncRoster(const std::wstring& characterName);         // [원정대 동기화]
        void OnStageEdited(std::size_t row, const std::wstring& text);  // 최고 단계 입력
        void OnMaterialClicked(std::size_t row);                      // 한 캐릭터 재료 바꾸기
        void OnAllMaterialSelected(std::size_t materialIndex);        // 모든 캐릭터 재료 바꾸기

        void CheckRoster();     // 원정대 목록 번호 · 동기화 상태 확인 (바뀌었을 때만 반영)
        void RebuildMembers();  // 원정대 목록 + 저장된 입력 → 표
        void RefreshView();     // 다시 계산해 화면에 넘김
        void SaveData();        // 저장 (실패하면 안내하고 다음 기회에 다시)

        RosterProvider* m_rosterProvider{};   // 원정대 제공자 (소유하지 않음, 없으면 nullptr)
        Core::ToolContext* m_context{};       // 공용 서비스 (소유하지 않음)
        std::unique_ptr<Services::FrontierRewardStore> m_store;  // 입력 저장소
        std::unique_ptr<FrontierRewardView> m_view;              // 화면
        std::vector<RosterMember> m_members;                     // 지금 원정대 (표 순서)
        std::optional<std::uint64_t> m_rosterRevision;           // 마지막으로 반영한 목록 번호 (nullopt = 아직 없음)
        bool m_isSyncing{};                                      // 동기화 중으로 표시했는지
        bool m_isDirty{};                                        // 저장하지 못한 입력이 있는지
    };
}
