export module LostArkMultiTool.Vision.ScreenWatcher;  // 화면 상시 감시 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.Renderer;  // 미리 보기 그림 형식 가져오기
import LostArkMultiTool.Vision.BossHealthDetector;  // 보스 체력 형식 가져오기
import LostArkMultiTool.Vision.CharacterDetector;  // 현재 캐릭터 별칭 형식 가져오기
import LostArkMultiTool.Vision.BuffDetector;  // 버프 타이머 형식 가져오기
import LostArkMultiTool.Vision.CombatAnalyzerDetector;  // 전투 분석기 형식 가져오기
import LostArkMultiTool.Vision.FrameImage;  // 캡처 프레임 가져오기
import LostArkMultiTool.Vision.NameplateMemory;  // 이름표 모양 기억 가져오기
import LostArkMultiTool.Vision.TextRecognizer;  // 글자 인식 가져오기

// 게임 화면 상시 감시
// - 감시 스레드가 짧은 주기로 게임 창을 보고, 켜진 인식(보스 체력 · 전투 분석기 · 버프 · 현재 캐릭터)의 차례가 온 주기에만 프레임을 받음
// - 같은 결과가 연속으로 나와야 확정 (깜빡임 · 애니메이션 중간 장면 오인식 방지)
// - 현재 캐릭터: 커서와 상관없이 몇 초마다 화면 전체를 읽어 원정대 이름 · 로딩 화면을 찾음 (CharacterDetector)
// - 확정 결과는 잠금으로 보호된 큐에 쌓이고, 화면 스레드가 TakeResults로 가져감 (데이터는 화면 스레드에서만 바꿈 → 데이터 레이스 없음)
export namespace LostArkMultiTool::Vision  // 화면 인식 네임스페이스 내보내기 시작
{
    // 읽은 값 하나 (예: { "item_level", 175000 })
    struct ScanValue
    {
        std::string m_key;          // 값 이름 (찾은 곳 · 아이템 레벨 등, 인식기가 정함)
        std::int64_t m_value{};     // 읽은 수
        [[nodiscard]] bool operator==(const ScanValue&) const = default;   // 값 비교
    };

    // 화면 한 장에서 읽은 결과
    struct ScanResult
    {
        std::string m_screenName;                          // 화면 이름 ("character" · "character_loading" 등)
        std::string m_characterName;                       // 화면에서 읽은 캐릭터 이름 (UTF-8, 못 읽으면 빈 글자)
        std::vector<ScanValue> m_values;                   // 읽은 값들
        std::chrono::system_clock::time_point m_capturedAt;// 캡처 시각

        [[nodiscard]] bool HasSameContent(const ScanResult& other) const noexcept;   // 시각을 뺀 내용이 같은지
    };

    // 연속으로 같은 결과가 나와야 확정하는 도구 (화면 이름별로 따로 셈)
    class ScanConfirmer
    {
    public:
        static constexpr int DEFAULT_REQUIRED_REPEATS{ 2 };                       // 기본: 2프레임 연속

        explicit ScanConfirmer(int requiredRepeats = DEFAULT_REQUIRED_REPEATS);   // 생성자

        // 새 결과 넣기 → 이번에 확정되면 결과 (이미 확정한 것과 같으면 다시 내지 않음)
        [[nodiscard]] std::optional<ScanResult> Feed(const ScanResult& result);
        void Reset(std::string_view screenName);                                  // 화면이 사라졌을 때 연속 횟수 초기화

    private:
        // 화면 하나의 확정 상태
        struct State
        {
            ScanResult m_candidate;                  // 지금 세고 있는 후보
            int m_count{};                           // 연속 횟수
            std::optional<ScanResult> m_confirmed;   // 마지막으로 확정한 결과
        };

        int m_requiredRepeats;                                  // 필요한 연속 횟수
        std::map<std::string, State, std::less<>> m_states;     // 화면별 상태
    };

    // 현재 캐릭터 출처 우선순위: 정보 창으로 확인한 캐릭터는 이름표 오인식으로 바뀌지 않게 지킴 (로딩 · 선택 화면이면 처음부터)
    class CharacterArbiter   // 출처 우선순위 도구
    {
    public:
        static constexpr int PLATE_OVERRIDE_REPEATS{ 10 };                        // 다른 이름표가 글자까지 똑같이 이만큼 이어지면 이름표를 따름 (로딩을 놓친 경우)

        [[nodiscard]] bool IsHeld(const CharacterReading& reading);               // 이번 이름을 넘길지 (정보 창으로 확인한 뒤의 이름표면 true)
        void Confirm(std::wstring_view name, CharacterSource source);             // 확정한 캐릭터 기록
        void Reset() noexcept;                                                    // 처음부터 (로딩 · 선택 화면)

    private:
        std::wstring m_name;            // 정보 창으로 확인한 캐릭터 (없으면 빈 글자)
        std::wstring m_disputedName;    // 이어서 보이는 다른 이름표
        int m_disputeCount{};           // 그 연속 횟수
    };

    // 현재 캐릭터 판단 (프레임을 차례대로 받아 로딩 · 선택 화면 · 정보 창 · 이름표를 보고 확정, 감시 스레드 전용 · 자체 검사도 같은 코드로 확인)
    class CharacterTracker   // 현재 캐릭터 판단 도구
    {
    public:
        [[nodiscard]] bool IsDue(std::chrono::steady_clock::time_point now) const noexcept;   // 확인할 차례인지
        // 프레임 한 장을 읽고 판단 → 화면 스레드에 알릴 결과들 (없으면 빈 목록)
        [[nodiscard]] std::vector<ScanResult> Step(const CharacterDetector& detector, const FrameImage& frame, const TextRecognizer& text,   // 인식기 · 프레임 · 글자 인식
            std::chrono::steady_clock::time_point now, std::chrono::milliseconds interval);   // 지금 시각 · 확인 간격
        [[nodiscard]] const std::optional<PixelRect>& GetPlateBounds() const noexcept;         // 마지막으로 찾은 이름표 위치

    private:
        // 이번에 화면 전체 OCR을 할지 (시작 · 로딩 · 선택 화면 뒤 · 확정 전에는 주기마다, 평소에는 정보 창 · 선택 화면이 보이거나 안전망 차례일 때만)
        [[nodiscard]] bool IsFullScanNeeded(const FrameImage& frame, const TextRecognizer& text, std::chrono::steady_clock::time_point now);   // 화면 전체 OCR 결정
        // 프레임 읽기 (화면 전체 OCR을 건너뛰었는데 이름표가 다른 캐릭터면 화면 전체로 다시 확인)
        [[nodiscard]] CharacterReading ReadFrame(const CharacterDetector& detector, const FrameImage& frame, const TextRecognizer& text, std::chrono::steady_clock::time_point now);   // 프레임 읽기
        void ForgetConfirmed();   // 확정 기록 지우기 (로딩 · 선택 화면 뒤에는 처음부터 다시 확정)
        void EnterLoading(std::chrono::steady_clock::time_point now, ScanResult result, std::vector<ScanResult>& results);   // 로딩 화면을 봄 → 처음이면 로딩 알림
        void EnterLobby(ScanResult result, std::vector<ScanResult>& results);     // 캐릭터 선택 화면을 봄 → 막 들어왔으면 로딩 알림 재사용
        void ReportMissing(const CharacterReading& reading, ScanResult result, std::vector<ScanResult>& results);   // 이름을 못 찾음 → 못 맞춘 글자 · 이름표가 있으면 알림

        ScanConfirmer m_confirmer;                                // 확정 도구 (로딩 화면이면 새로 만듦)
        CharacterArbiter m_arbiter;                               // 정보 창 · 이름표 우선순위
        std::chrono::steady_clock::time_point m_nextScan{};       // 다음 확인 시각
        std::chrono::steady_clock::time_point m_nextFullScan{};   // 다음 화면 전체 OCR 시각
        std::chrono::steady_clock::time_point m_nextSafetyScan{}; // 평소 상태에서도 화면 전체 OCR을 꼭 하는 시각 (사전 확인이 놓친 것 대비)
        std::chrono::steady_clock::time_point m_nextLobbyCheck{}; // 다음 선택 화면 버튼 확인 시각
        std::optional<ScanResult> m_lastInfo;                     // 마지막으로 확정한 정보 창 결과 (같은 내용이면 다시 읽지 않음)
        std::string m_lastName;                                   // 마지막으로 확정한 캐릭터 (같으면 확인 간격을 늘림)
        std::optional<PixelRect> m_plateBounds;                   // 마지막 이름표 위치
        bool m_wasLoading{};                                      // 직전 확인이 로딩 화면이었는지 (로딩 알림은 한 번만)
        bool m_isLobby{};                                         // 캐릭터 선택 화면에 있는지 (이 동안은 이름을 무시 → 접속한 뒤부터 확정)
        bool m_isScreenChecked{};                                 // 화면 전체 OCR로 선택 화면이 아님을 봤는지 (시작 · 로딩 · 선택 화면 뒤엔 다시 봐야 함)
    };

    // 영역 변경 감지 (지난번 표본과 픽셀 차이 평균(SAD / 픽셀 수)을 비교 → 같으면 OCR을 건너뛰고 지난 결과를 씀)
    class RegionChangeDetector
    {
    public:
        static constexpr int SAMPLE_STEP{ 4 };                  // 가로 · 세로 4칸마다 한 픽셀만 봄
        static constexpr double MAX_SAME_DIFFERENCE{ 1.5 };     // 픽셀 차이 평균이 이 이하면 같은 화면

        [[nodiscard]] bool IsSame(const FrameImage& frame, const PixelRect& area);   // 지난번과 같은지 (표본은 이번 것으로 바꿈)
        void Reset() noexcept;                                                     // 표본 지우기 (다음엔 무조건 "바뀜")

    private:
        PixelRect m_rect;                       // 지난 영역
        std::vector<std::uint8_t> m_samples;    // 지난 표본 픽셀
    };

    // 감시 상태
    enum class WatcherState
    {
        WATCHER_STOPPED,       // 멈춤
        WATCHER_UNSUPPORTED,   // 이 윈도우에서 창 캡처를 못 씀
        WATCHER_NO_GAME,       // 게임 창이 없음
        WATCHER_BACKGROUND,    // 게임이 맨 앞이 아니거나 최소화됨 (쉬는 중)
        WATCHER_WATCHING,      // 감시 중
        WATCHER_ERROR          // 캡처 오류 (다음 주기에 다시 시도)
    };

    // 감시 상태 + 안내
    struct WatcherStatus
    {
        WatcherState m_state{ WatcherState::WATCHER_STOPPED };   // 상태
        std::string m_message;                                   // 안내 문구 (오류 이유 등, UTF-8)
        std::chrono::system_clock::time_point m_lastFrameAt;     // 마지막으로 프레임을 받은 시각
    };

    // 설정 탭 "인식 설정"에 보여 줄 감시 상태 (복사본)
    struct WatcherDiagnostics
    {
        std::shared_ptr<const Core::ImageData> m_preview;   // 줄인 게임 화면 (미리 보기를 켰을 때만, 없으면 nullptr)
        int m_frameWidth{};                                  // 원래 프레임 가로
        int m_frameHeight{};                                 // 원래 프레임 세로
        std::optional<PixelRect> m_nameplate;                // 마지막으로 찾은 내 이름표 (프레임 기준)
        double m_characterScanMs{};                          // 캐릭터 확인 평균 시간 (밀리초)
    };

    // 마지막으로 읽은 보스 체력 (시각 포함 → 깎이는 속도 계산용)
    struct BossHealthSample
    {
        BossHealthReading m_reading;                          // 체력 · 줄 수
        std::chrono::steady_clock::time_point m_capturedAt;   // 읽은 시각
        std::optional<double> m_timeLeft;                     // 그 시각의 남은 시간 (초, 레이드 광폭화 · 가디언 토벌 제한 시간, 모르면 nullopt)
        bool m_isEnrage{};                                    // 남은 시간이 레이드 광폭화인지
        std::optional<int> m_raidSize;                        // 콘텐츠 인원 (가디언 토벌 · 성당 · 세르카 4, 그 외 레이드 8, 모르면 nullopt)
    };

    // 마지막으로 읽은 전투 분석기 (내 피해량 · DPS)
    struct CombatSample
    {
        CombatReading m_reading;                              // 피해량 · DPS
        std::chrono::steady_clock::time_point m_capturedAt;   // 읽은 시각
    };

    // 마지막으로 읽은 버프 · 디버프 (시각 포함 → 남은 시간을 그 뒤로 줄여 보여 줌)
    struct BuffSample
    {
        BuffReading m_reading;                                // 알아본 아이콘 · 남은 시간
        std::chrono::steady_clock::time_point m_capturedAt;   // 읽은 시각
    };

    // 상시 감시기
    class ScreenWatcher
    {
    public:
        static constexpr std::chrono::milliseconds DEFAULT_INTERVAL{ 200 };    // 기본 감시 주기 (게임 창 확인 · 인식 차례 확인)

        ScreenWatcher();    // 생성자
        ~ScreenWatcher();   // 소멸자 (감시 스레드를 멈추고 기다림 → RAII)

        ScreenWatcher(const ScreenWatcher&) = delete;              // 복사 금지
        ScreenWatcher& operator=(const ScreenWatcher&) = delete;   // 복사 대입 금지

        void SetInterval(std::chrono::milliseconds interval) noexcept;// 감시 주기 (다음 주기부터)
        // 현재 캐릭터 인식에 쓸 원정대 이름 · 별칭 · 이름표 모양 기억 (이름이 비면 로딩 화면만 봄)
        // itemLevels: 저장된 아이템 레벨 (이름과 같은 순서, 정보 창에서 비슷한 이름을 가릴 때 씀)
        void SetCharacterNames(std::vector<std::wstring> names, std::vector<CharacterAlias> aliases = {}, std::shared_ptr<NameplateMemory> memory = nullptr, std::vector<double> itemLevels = {});   // 원정대 이름 바꾸기
        void SetCharacterScanEnabled(bool isEnabled) noexcept;        // 현재 캐릭터 확인 켜기 · 끄기 (끄면 화면 전체 OCR을 하지 않음)
        void SetCharacterInterval(std::chrono::milliseconds interval) noexcept;   // 현재 캐릭터 확인 간격 (같은 캐릭터를 계속 보면 두 배로 늘어남)
        void SetPreviewEnabled(bool isEnabled) noexcept;              // 미리 보기 그림 만들기 켜기 · 끄기 (설정 탭이 보일 때만)
        [[nodiscard]] WatcherDiagnostics GetDiagnostics() const;      // 감시 상태 복사본
        void SetBossScanEnabled(bool isEnabled) noexcept;             // 보스 체력 읽기 켜기 · 끄기
        [[nodiscard]] std::optional<BossHealthSample> GetBossHealth() const;   // 마지막 보스 체력 (보스가 안 보인 지 오래면 nullopt)
        void SetCombatScanEnabled(bool isEnabled) noexcept;           // 전투 분석기 읽기 켜기 · 끄기 (딜 지분 패널이 켜져 있을 때만)
        [[nodiscard]] std::optional<CombatSample> GetCombatStats() const;      // 마지막 전투 분석기 (안 보인 지 오래면 nullopt)
        void SetBuffScanEnabled(bool isEnabled) noexcept;             // 버프 · 디버프 읽기 켜기 · 끄기 (버프 타이머 패널이 켜져 있을 때만)
        [[nodiscard]] std::optional<BuffSample> GetBuffs() const;     // 마지막 버프 · 디버프 (오래됐으면 nullopt)

        void Start();                                  // 감시 시작 (이미 감시 중이면 그대로)
        void Stop();                                   // 감시 멈춤 (스레드가 끝날 때까지 기다림)
        [[nodiscard]] bool IsRunning() const noexcept; // 감시 중인지

        [[nodiscard]] std::vector<ScanResult> TakeResults();   // 확정된 결과 가져가기 (가져간 것은 큐에서 빠짐)
        [[nodiscard]] WatcherStatus GetStatus() const;         // 지금 상태

        // 게임 화면 한 장 캡처 (교정 · 샘플 저장용, 별도 스레드에서 최대 timeout 동안 기다림, 실패하면 nullopt + error)
        [[nodiscard]] static std::optional<FrameImage> CaptureOnce(std::chrono::milliseconds timeout, std::string& error);

        // work를 실행하고, 예외가 나면 onError로 알린 뒤 delay만큼 쉬고 다시 실행 (정상으로 끝나거나 멈춤 요청이 오면 끝, 예외를 밖으로 내보내지 않음)
        static void RunWithRestart(std::stop_token stopToken, std::chrono::milliseconds delay, const std::function<void()>& work,
            const std::function<void(std::string_view)>& onError);

    private:
        struct WatchState;                                // 감시 스레드가 주기 사이에 이어 쓰는 값 (구현 파일에만)

        void Run(std::stop_token stopToken);              // 감시 스레드 본문
        [[nodiscard]] bool PrepareGame(WatchState& state);   // 게임 창 찾기 · 캡처 시작 · 상태 안내 (프레임을 받아도 되면 true)
        void ScanFrame(WatchState& state);                // 최신 프레임을 받아 차례가 온 인식 하기
        void UpdatePreview(WatchState& state, const FrameImage& frame);   // 미리 보기 그림 만들기
        void ScanBoss(WatchState& state, const FrameImage& frame, std::chrono::steady_clock::time_point steadyNow);        // 보스 체력 · 남은 시간 · 인원
        void ScanCombat(WatchState& state, const FrameImage& frame, std::chrono::steady_clock::time_point steadyNow);      // 전투 분석기
        void ScanBuffs(WatchState& state, const FrameImage& frame, std::chrono::steady_clock::time_point steadyNow);       // 버프 · 디버프
        void ScanCharacter(WatchState& state, const FrameImage& frame, std::chrono::steady_clock::time_point steadyNow);   // 현재 캐릭터
        void SetStatus(WatcherState state, std::string message);   // 상태 바꾸기 (잠금 안에서)

        mutable std::mutex m_mutex;                                    // 큐 · 상태 보호
        std::condition_variable_any m_wakeUp;                          // 주기 대기 · 멈춤 알림
        std::vector<ScanResult> m_results;                             // 확정 결과 큐
        WatcherStatus m_status;                                        // 지금 상태
        std::atomic<std::int64_t> m_intervalMs{ DEFAULT_INTERVAL.count() };   // 감시 주기 (밀리초)
        std::atomic<bool> m_isCharacterScanEnabled{ true };            // 현재 캐릭터 확인 켜짐
        std::atomic<std::int64_t> m_characterIntervalMs{ 2000 };      // 현재 캐릭터 확인 간격 (밀리초)
        std::atomic<bool> m_isPreviewEnabled{};                        // 미리 보기 그림 만들기
        std::atomic<bool> m_isBossScanEnabled{ true };                 // 보스 체력 읽기
        std::optional<BossHealthSample> m_bossHealth;                  // 마지막 보스 체력 (m_mutex로 보호)
        std::atomic<bool> m_isCombatScanEnabled{};                     // 전투 분석기 읽기
        std::optional<CombatSample> m_combatStats;                     // 마지막 전투 분석기 (m_mutex로 보호)
        std::atomic<bool> m_isBuffScanEnabled{};                       // 버프 · 디버프 읽기
        std::optional<BuffSample> m_buffs;                             // 마지막 버프 · 디버프 (m_mutex로 보호)
        WatcherDiagnostics m_diagnostics;                              // 감시 상태 (m_mutex로 보호)
        std::vector<std::wstring> m_characterNames;                    // 원정대 이름 (m_mutex로 보호)
        std::vector<CharacterAlias> m_characterAliases;                // 별칭 (m_mutex로 보호)
        std::vector<double> m_characterLevels;                       // 저장된 아이템 레벨 (이름과 같은 순서, 잠금 보호)
        std::shared_ptr<NameplateMemory> m_nameplateMemory;            // 이름표 모양 기억 (m_mutex로 보호, 기억 자체는 스스로 잠금)
        std::uint64_t m_characterNamesVersion{};                       // 이름이 바뀐 횟수 (감시 스레드가 새로 받을 때 비교, m_mutex로 보호)
        std::atomic<bool> m_isRunning{};                               // 감시 중인지
        std::jthread m_thread;                                         // 감시 스레드 (소멸 때 멈춤 요청 + 기다림)
    };
}
