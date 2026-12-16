export module LostArkMultiTool.Views.VisionManager;  // 화면 인식 매니저 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.ToolContext;  // 공용 서비스 가져오기
import LostArkMultiTool.Vision.FrameImage;  // 픽셀 사각형 가져오기
import LostArkMultiTool.Vision.NameplateMemory;  // 이름표 모양 기억 가져오기
import LostArkMultiTool.Vision.ScreenWatcher;  // 화면 인식 감시기 가져오기
import LostArkMultiTool.Vision.VisionSettings;  // 화면 인식 켜기 설정 가져오기
import LostArkMultiTool.Views.RosterProvider;  // 원정대 목록 제공 인터페이스 가져오기 (귀속재료 계산기가 구현)

// 화면 인식 매니저: 게임 화면 감시기를 맡아 오버레이(현재 캐릭터 · 보스 체력 · 딜 지분 · 버프)에 결과를 넘김
// - 귀속재료 계산기 · 귀속 젬 계산기 · 낙원력 트래커는 직접 입력 방식이라 화면 인식을 쓰지 않음 (원정대 이름 목록만 빌려 옴)
export namespace LostArkMultiTool::Views  // 화면 네임스페이스 내보내기 시작
{
    // 화면 인식으로 알아낸 현재 캐릭터 상태
    enum class CurrentCharacterState
    {
        CHARACTER_VISION_OFF,   // 화면 인식이 꺼져 있음
        CHARACTER_NO_ROSTER,    // 원정대를 아직 불러오지 않음 (비교할 이름이 없음)
        CHARACTER_CHECKING,     // 확인 중 (켠 직후 · 로딩 화면 뒤)
        CHARACTER_KNOWN         // 확인됨
    };

    // 현재 캐릭터를 알아본 방법
    enum class CurrentCharacterSource
    {
        SOURCE_NAMEPLATE,      // 머리 위 이름표
        SOURCE_INFO_WINDOW,    // 캐릭터 정보 창
        SOURCE_MANUAL          // 직접 고름 ([변경])
    };

    // 인게임 오버레이 현재 캐릭터 패널 · 설정 탭 내용
    struct CurrentCharacterSummary
    {
        CurrentCharacterState m_state{ CurrentCharacterState::CHARACTER_VISION_OFF };   // 상태
        CurrentCharacterSource m_source{ CurrentCharacterSource::SOURCE_NAMEPLATE };    // 알아본 방법 (확인됐을 때)
        std::wstring m_name;                         // 캐릭터 이름 (확인됐을 때)
        std::wstring m_className;                    // 직업 (모르면 빈 글자)
        double m_itemLevel{};                        // 저장된 아이템 레벨 (모르면 0)
        std::optional<double> m_readItemLevel;       // 캐릭터 정보 창에서 읽은 아이템 레벨 (안 읽었으면 nullopt)
        bool m_isOutdated{};                         // 읽은 레벨이 저장된 레벨과 다름 → [갱신] 필요
        bool m_isSyncing{};                          // 원정대 갱신 중
        bool m_isAutoEnabled{ true };                // 자동 인식 켜짐
        std::vector<std::wstring> m_candidates;      // [변경]으로 고를 원정대 이름 (계산기 선택 순서)
        std::optional<std::size_t> m_currentIndex;   // 후보 중 현재 캐릭터 번호
        std::size_t m_aliasCount{};                  // 직접 고른 캐릭터(읽은 글자 별칭) 수
        std::size_t m_shapeCount{};                  // 이름표 모양을 기억한 캐릭터 수
    };

    // 설정 탭 "인식 설정"에 보여 줄 화면 인식 상태
    struct VisionStatusSnapshot
    {
        Vision::WatcherStatus m_status;            // 감시 상태 · 안내
        Vision::WatcherDiagnostics m_diagnostics;  // 미리 보기 · 상자 · 처리 시간 · 마지막 값
    };

    // 화면 인식 매니저 (프로그램에 하나만 존재, Application이 소유하고 초기화 · 갱신 · 정리)
    class VisionManager final
    {
    public:
        explicit VisionManager(RosterProvider& roster);           // 생성 (roster: 원정대 목록을 빌려줄 계산기, 이 매니저보다 오래 살아야 함)
        ~VisionManager();                                          // 소멸
        VisionManager(const VisionManager&) = delete;              // 복사 금지 (하나만 존재)
        VisionManager& operator=(const VisionManager&) = delete;   // 복사 대입 금지

        void Initialize(Core::ToolContext& context);   // 설정 불러오기 · 켜 두었으면 감시 시작 (탭 매니저 초기화 뒤)
        void Shutdown();                               // 감시 스레드 정리 (탭 매니저 정리 전)
        void Update(double deltaSeconds);              // 원정대 목록 변경 확인 · 확정 결과 반영 (화면 스레드에서)

        // ===== 현재 캐릭터 =====
        [[nodiscard]] CurrentCharacterSummary GetCurrentCharacter() const;  // 화면 인식으로 알아낸 현재 캐릭터
        void PickCurrentCharacter(std::size_t index);                       // [변경]: 후보 번호로 현재 캐릭터 직접 고르기 (방금 못 맞춘 이름은 별칭으로 기억)
        void RefreshCurrentCharacter();                                     // [갱신]: 현재 캐릭터 기준으로 원정대 정보 다시 받기

        // ===== 설정 탭 (오버레이 · 인식 설정) =====
        [[nodiscard]] bool IsVisionEnabled() const noexcept;                 // 화면 인식 켜짐
        void SetVisionEnabled(bool isEnabled);                              // 화면 인식 켜기 · 끄기 (설정 저장 · 안내)
        void RestartVision();                                               // [다시 찾기]: 감시를 처음부터 다시 (게임 창 다시 찾기)
        void SetCharacterAutoEnabled(bool isEnabled);                       // 현재 캐릭터 자동 인식 켜기 · 끄기 (저장)
        void ClearNameplateShapes();                                        // 기억한 이름표 모양 모두 지우기
        void ClearCharacterAliases();                                       // 기억한 읽은 글자(별칭) 모두 지우기
        [[nodiscard]] int GetCharacterIntervalSeconds() const noexcept;      // 현재 캐릭터 확인 간격 (초)
        void SetCharacterIntervalSeconds(int seconds);                      // 간격 바꾸기 (저장)
        void SetVisionPreview(bool isEnabled);                              // 미리 보기 그림 만들기 (설정 탭이 보일 때만)
        [[nodiscard]] std::optional<VisionStatusSnapshot> GetVisionStatus() const;   // 화면 인식 상태 (꺼져 있으면 nullopt)
        [[nodiscard]] std::size_t GetRosterCount() const;                   // 원정대 캐릭터 수

        // ===== 오버레이 패널 =====
        [[nodiscard]] std::optional<Vision::BossHealthSample> GetBossHealth() const;   // 마지막 보스 체력 (화면 인식이 꺼졌거나 보스가 없으면 nullopt)
        [[nodiscard]] std::optional<Vision::CombatSample> GetCombatStats() const;      // 마지막 전투 분석기 (화면 인식이 꺼졌거나 안 보이면 nullopt)
        void SetCombatScan(bool isEnabled);                                 // 전투 분석기 읽기 (딜 지분 패널이 보일 때만)
        [[nodiscard]] std::optional<Vision::BuffSample> GetBuffs() const;   // 마지막 버프 · 디버프 (화면 인식이 꺼졌거나 오래됐으면 nullopt)
        void SetBuffScan(bool isEnabled);                                   // 버프 · 디버프 읽기 (버프 타이머 패널이 보일 때만)

    private:
        void SaveSettings();                                  // 설정 저장 (실패하면 안내)
        void StartVision();                                   // 감시기 만들고 시작
        void ApplyScanResults();                              // 확정된 인식 결과 반영 (화면 스레드에서)
        void SetCurrentCharacter(const std::string& name, CurrentCharacterSource source, std::optional<double> readItemLevel);   // 현재 캐릭터 바꾸기
        void ClearCurrentCharacter();                         // 현재 캐릭터 지우기 (로딩 화면 · 화면 인식 켜고 끄기)
        void SyncRosterNames();                               // 원정대 목록이 바뀌었으면 이름 · 모양 기억 · 현재 캐릭터 정리
        void PushCharacterNames();                            // 감시기에 원정대 이름 넘기기 (현재 캐릭터 비교용)

        RosterProvider& m_roster;                                   // 원정대 목록 (귀속재료 계산기, Application이 소유 · 이 매니저보다 먼저 생성되고 늦게 해제)
        Core::ToolContext* m_context{};                             // Application이 소유 (Initialize ~ Shutdown 동안만 유효)
        std::unique_ptr<Vision::VisionSettings> m_visionSettings;   // 화면 인식 켜기 설정
        std::unique_ptr<Vision::ScreenWatcher> m_screenWatcher;     // 화면 인식 감시기 (켜져 있을 때만)
        std::shared_ptr<Vision::NameplateMemory> m_nameplateMemory; // 이름표 모양 기억 (감시 스레드와 공유)
        std::vector<std::string> m_characterNames;                  // 원정대 이름 (귀속재료 계산기 선택 순서, UTF-8)
        std::uint64_t m_rosterRevision{};                           // 마지막으로 받은 원정대 목록 번호
        std::optional<std::string> m_currentCharacter;              // 화면에서 확인한 현재 캐릭터 (모르면 nullopt)
        CurrentCharacterSource m_currentSource{ CurrentCharacterSource::SOURCE_NAMEPLATE };   // 알아본 방법
        std::optional<double> m_readItemLevel;                      // 캐릭터 정보 창에서 읽은 아이템 레벨
        std::optional<std::string> m_lastUnknownName;               // 정보 창 이름 자리에서 읽었지만 원정대와 안 맞은 글자 (UTF-8)
        std::chrono::steady_clock::time_point m_lastUnknownAt;      // 그 글자를 읽은 시각 (오래되면 별칭으로 쓰지 않음)
        bool m_isPreviewWanted{};                                   // 설정 탭이 미리 보기를 원하는지 (감시를 다시 만들어도 유지)
        bool m_isCombatWanted{};                                    // 딜 지분 패널이 전투 분석기 읽기를 원하는지 (감시를 다시 만들어도 유지)
        bool m_isBuffWanted{};                                      // 버프 타이머 패널이 버프 읽기를 원하는지 (감시를 다시 만들어도 유지)
    };
}
