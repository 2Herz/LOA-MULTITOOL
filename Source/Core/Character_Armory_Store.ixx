export module LostArkMultiTool.Core.CharacterArmoryStore;  // 캐릭터 무기고 공용 저장소 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.BackgroundTask;     // 백그라운드 조회
import LostArkMultiTool.Core.MarketAPI;          // 무기고 조회 API
import LostArkMultiTool.Models.CharacterArmory;  // 캐릭터 무기고

// 캐릭터 조회 결과를 여러 탭(전투력 · 재련 · 마력 주입)이 함께 쓰는 저장소
// - 한 탭이 조회에 성공하면 그 결과가 "마지막 결과"가 되고, 다른 탭은 보일 때 TakeShared로 가져가 적용
// - 같은 이름을 이미 조회 중이면 새로 부르지 않고 그 조회에 합류
// - 저장된 이름을 스스로 조회하지 않음 (앱을 켤 때는 비어 있음 → API 호출이 늘지 않음), 파일에 저장하지 않음
// 스레드 규칙: 백그라운드에서는 MarketAPI::GetArmory만 실행, 저장소 · 조회 상태를 읽고 쓰는 일은 모두 화면 스레드에서만
export namespace LostArkMultiTool::Core  // 코어 네임스페이스 내보내기 시작
{
    using SharedArmory = std::shared_ptr<const Models::CharacterArmory>;   // 여러 탭이 함께 읽는 무기고 (바꿀 수 없음)

    // 조회 하나 (같은 이름에 합류한 탭들이 함께 가짐)
    struct ArmoryRequest
    {
        std::uint64_t m_number{};                       // 조회 순번 (1부터, 클수록 나중 조회)
        std::string m_name;                             // 조회한 이름 (UTF-8)
        BackgroundTask<Models::CharacterArmory> m_task; // 백그라운드 조회
        SharedArmory m_armory;                          // 성공한 결과 (진행 중 · 실패면 비어 있음)
        std::exception_ptr m_error;                     // 실패한 이유 (합류한 탭마다 다시 던짐)
        bool m_isCollected{};                           // 결과를 꺼냈는지
    };

    // 무기고 공용 저장소 (ToolContext가 소유)
    class CharacterArmoryStore
    {
    public:
        CharacterArmoryStore();                                              // 빈 저장소
        ~CharacterArmoryStore();                                             // 진행 중인 조회가 끝날 때까지 기다린 뒤 정리
        CharacterArmoryStore(const CharacterArmoryStore&) = delete;             // 복사 금지 (탭들이 하나를 함께 씀)
        CharacterArmoryStore& operator=(const CharacterArmoryStore&) = delete;  // 복사 대입 금지

        // 조회 시작 (같은 이름을 조회 중이면 그 조회를 돌려줌, 끝난 결과는 다시 쓰지 않음 → [조회]는 항상 새로 받기)
        [[nodiscard]] std::shared_ptr<ArmoryRequest> Request(MarketAPI& api, const std::string& name);

        // 조회가 끝났는지 확인 (끝났으면 결과를 꺼내고, 성공이면 마지막 결과로 기록)
        [[nodiscard]] bool Collect(ArmoryRequest& request);

        [[nodiscard]] const SharedArmory& GetLatest() const noexcept;       // 마지막으로 성공한 결과 (없으면 빈 포인터)
        [[nodiscard]] std::uint64_t GetLatestNumber() const noexcept;       // 그 조회의 순번 (없으면 0)

    private:
        std::vector<std::shared_ptr<ArmoryRequest>> m_running;   // 진행 중인 조회
        SharedArmory m_latest;                                   // 마지막으로 성공한 결과
        std::uint64_t m_latestNumber{};                          // 그 조회의 순번
        std::uint64_t m_lastNumber{};                            // 마지막으로 붙인 순번
    };

    // 탭 하나의 조회 상태 (BackgroundTask와 같은 방식으로 씀: Start → IsReady → TakeResult)
    class ArmoryLookup
    {
    public:
        // 조회 시작 (api는 조회가 끝날 때까지 유효해야 함 → Shutdown에서 Wait, 저장소는 함께 소유)
        void Start(std::shared_ptr<CharacterArmoryStore> store, MarketAPI& api, const std::string& name);

        [[nodiscard]] bool IsRunning() const noexcept;   // 시작했고 아직 결과를 가져가지 않음
        [[nodiscard]] bool IsReady() const;              // 결과를 가져갈 수 있음 (기다리지 않음)
        SharedArmory TakeResult();                       // 결과 가져가기 (조회 중 생긴 예외는 여기서 다시 던져짐)
        void Wait() const;                               // 끝날 때까지 기다림 (Shutdown에서 공용 API가 사라지기 전에)

        // 다른 탭이 이 탭보다 나중에 성공한 결과 (한 번만 돌려줌, 없거나 이 탭이 조회 중이면 빈 포인터)
        [[nodiscard]] SharedArmory TakeShared(const CharacterArmoryStore& store);

    private:
        std::shared_ptr<CharacterArmoryStore> m_store;   // 조회를 맡긴 저장소 (ToolContext가 먼저 사라져도 안전하게 함께 소유)
        std::shared_ptr<ArmoryRequest> m_request;  // 이 탭이 기다리는 조회
        std::uint64_t m_seenNumber{};              // 이 탭이 이미 반영했거나 지나간 조회 순번
    };
}
