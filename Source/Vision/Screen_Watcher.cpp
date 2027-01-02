module LostArkMultiTool.Vision.ScreenWatcher;  // 화면 상시 감시 모듈 구현

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.AppLogger;  // 감시가 끊긴 원인 기록 가져오기
import LostArkMultiTool.Core.TextEncoding;  // 이름 UTF-8 바꾸기 가져오기
import LostArkMultiTool.Vision.BossHealthDetector;  // 보스 체력바 인식기 가져오기
import LostArkMultiTool.Vision.BossTimerDetector;  // 보스 남은 시간 인식기 가져오기
import LostArkMultiTool.Vision.BuffDetector;  // 버프 타이머 인식기 가져오기
import LostArkMultiTool.Vision.CharacterDetector;  // 현재 캐릭터 인식기 가져오기
import LostArkMultiTool.Vision.FrameImage;  // 캡처 프레임 가져오기
import LostArkMultiTool.Vision.GameWindowFinder;  // 게임 창 찾기 가져오기
import LostArkMultiTool.Vision.ScreenCaptureService;  // 화면 캡처 가져오기
import LostArkMultiTool.Vision.TextRecognizer;  // 글자 인식 가져오기

namespace LostArkMultiTool::Vision  // 화면 인식 네임스페이스 시작
{
    namespace  // 이 파일 전용 상수
    {
        constexpr std::chrono::milliseconds MIN_INTERVAL{ 100 };          // 감시 주기 하한 (CPU 보호)
        constexpr std::chrono::milliseconds CAPTURE_POLL_INTERVAL{ 50 };  // 한 장 캡처 때 프레임 확인 간격
        constexpr std::chrono::milliseconds RESTART_DELAY{ 5000 };        // 오류로 감시가 끊기면 이만큼 쉬고 다시 시작
        constexpr std::string_view RESTART_TEXT{ "화면 인식에 문제가 생겨 잠시 뒤 다시 시작해요." };   // 감시가 끊긴 동안의 안내
        constexpr std::string_view UNKNOWN_ERROR_DETAIL{ "알 수 없는 오류" };   // 내용을 알 수 없는 예외
        constexpr std::string_view RESTART_LOG_FORMAT{ "화면 인식 스레드 오류, 다시 시작: {}" };   // 로그 문구
        constexpr int MIN_REQUIRED_REPEATS{ 1 };                          // 확정 연속 횟수 하한
        constexpr std::chrono::milliseconds MIN_CHARACTER_INTERVAL{ 500 };    // 캐릭터 확인 간격 하한 (CPU 보호)
        constexpr int STEADY_INTERVAL_FACTOR{ 2 };                            // 같은 캐릭터를 계속 확인하는 중이면 간격 × 2 (CPU 절약)
        constexpr std::chrono::milliseconds CHARACTER_LOADING_INTERVAL{ 1000 };// 로딩 화면이면 더 자주 (새 캐릭터를 빨리 알아봄)
        constexpr std::chrono::milliseconds PREVIEW_INTERVAL{ 1000 };         // 미리 보기 그림 갱신 간격
        constexpr std::chrono::milliseconds FULL_SCAN_INTERVAL{ 6000 };       // 화면 전체 OCR(정보 창 찾기) 간격 (1초 안팎으로 무거워서 가끔만)
        constexpr std::chrono::milliseconds SAFETY_SCAN_INTERVAL{ 30000 };    // 평소 상태의 화면 전체 OCR 안전망 간격 (사전 확인이 놓친 정보 창 · "팁" 로딩 화면 대비)
        constexpr std::chrono::milliseconds LOBBY_CHECK_INTERVAL{ 6000 };     // 평소 상태의 선택 화면 버튼 확인 간격 (예전 화면 전체 OCR 간격과 같음)
        constexpr std::chrono::milliseconds BOSS_SCAN_INTERVAL{ 500 };        // 보스 체력 읽기 간격 (작은 영역 · 흑백이라 가벼움)
        constexpr std::chrono::milliseconds BOSS_KEEP_DURATION{ 3000 };       // 보스를 못 읽어도 이 시간까지는 마지막 값 유지 (잠깐 가려짐 · 오인식)
        constexpr std::chrono::milliseconds BOSS_TIMER_INTERVAL{ 1000 };      // 광폭화 · 토벌 타이머 읽기 간격 (1초마다 바뀜)
        constexpr std::chrono::milliseconds BOSS_TIMER_KEEP{ 5000 };          // 타이머를 못 읽어도 이 시간까지는 마지막 값에서 줄여 씀
        constexpr std::chrono::milliseconds BOSS_NAME_INTERVAL{ 3000 };       // 타이머가 안 보일 때 보스 이름(광폭화 표) 다시 읽는 간격
        constexpr std::chrono::milliseconds COMBAT_SCAN_INTERVAL{ 1000 };     // 전투 분석기 읽기 간격 (게임도 1초마다 갱신)
        constexpr std::chrono::milliseconds COMBAT_KEEP_DURATION{ 5000 };     // 전투 분석기를 못 읽어도 이 시간까지는 마지막 값 유지
        constexpr std::chrono::milliseconds BUFF_SCAN_INTERVAL{ 250 };        // 버프 · 디버프 읽기 간격 (픽셀 계산만이라 가벼움, 남은 시간이 1초씩 줄어서 자주)
        constexpr std::chrono::milliseconds BUFF_KEEP_DURATION{ 1500 };       // 이 시간 넘게 못 읽었으면 지난 값을 버림 (게임이 뒤로 감 등)
        constexpr int PREVIEW_MAX_WIDTH{ 640 };                               // 미리 보기 그림 가로 상한 (줄여서 메모리 · 시간 절약)
        constexpr double AVERAGE_WEIGHT{ 0.3 };                               // 처리 시간 평균: 새 값 비중 (지수 이동 평균)
        constexpr double MILLISECONDS_PER_SECOND{ 1000.0 };                   // 초 → 밀리초

        // 프레임을 가로 PREVIEW_MAX_WIDTH 이하로 줄인 그림 (가까운 픽셀 고르기, 알파는 불투명)
        [[nodiscard]] std::shared_ptr<const Core::ImageData> MakePreview(const FrameImage& frame, std::uint64_t version)
        {
            const int sourceWidth = frame.GetWidth();                          // 원래 가로
            const int sourceHeight = frame.GetHeight();                        // 원래 세로
            if (sourceWidth <= 0 || sourceHeight <= 0) return nullptr;         // 빈 프레임
            const int width = std::min(sourceWidth, PREVIEW_MAX_WIDTH);        // 줄인 가로
            const int height = std::max(1, static_cast<int>(static_cast<long long>(sourceHeight) * width / sourceWidth));   // 비율 유지
            auto image = std::make_shared<Core::ImageData>();                   // 결과
            image->m_width = width;                                            // 가로
            image->m_height = height;                                          // 세로
            image->m_version = version;                                        // 버전 (렌더러 캐시용)
            image->m_pixels.resize(static_cast<std::size_t>(width) * height * FrameImage::BYTES_PER_PIXEL);   // 자리
            const auto source = frame.GetPixels();                             // 원래 픽셀
            constexpr int ALPHA_CHANNEL{ 3 };                                  // BGRA 알파 위치
            constexpr std::uint8_t OPAQUE_ALPHA{ 255 };                        // 불투명
            for (int y = 0; y < height; ++y)                                   // 줄마다
            {
                const int sourceY = static_cast<int>(static_cast<long long>(y) * sourceHeight / height);   // 원래 줄
                for (int x = 0; x < width; ++x)                                // 칸마다
                {
                    const int sourceX = static_cast<int>(static_cast<long long>(x) * sourceWidth / width);   // 원래 칸
                    const std::size_t from = (static_cast<std::size_t>(sourceY) * sourceWidth + sourceX) * FrameImage::BYTES_PER_PIXEL;   // 원래 위치
                    const std::size_t to = (static_cast<std::size_t>(y) * width + x) * FrameImage::BYTES_PER_PIXEL;                      // 새 위치
                    std::copy_n(source.begin() + static_cast<std::ptrdiff_t>(from), FrameImage::BYTES_PER_PIXEL, image->m_pixels.begin() + static_cast<std::ptrdiff_t>(to));   // BGRA 복사
                    image->m_pixels[to + ALPHA_CHANNEL] = OPAQUE_ALPHA;        // 불투명 (미리 곱한 알파 그대로)
                }
            }
            return image;   // 미리 보기
        }

        // 지수 이동 평균 (처음 값이면 그대로)
        [[nodiscard]] double Average(double previous, double sample) noexcept
        {
            return previous <= 0.0 ? sample : previous + (sample - previous) * AVERAGE_WEIGHT;   // 평균
        }
        constexpr std::string_view NO_GAME_TEXT{ "로스트아크 창을 찾지 못했어요" };                 // 게임 없음 안내
        constexpr std::string_view BACKGROUND_TEXT{ "게임이 맨 앞에 있을 때만 읽어요" };              // 쉬는 중 안내
        constexpr std::string_view WATCHING_TEXT{ "게임 화면을 읽고 있어요" };   // 감시 중 안내
        constexpr std::string_view UNSUPPORTED_TEXT{ "이 윈도우는 창 캡처를 지원하지 않아요 (윈도우 10 1903 이상 필요)" };   // 미지원 안내
        constexpr std::string_view NO_OCR_TEXT{ "윈도우 한국어 OCR이 없어요 (설정 → 시간 및 언어 → 언어에서 한국어 설치)" };   // OCR 없음 안내
        constexpr std::string_view NO_FRAME_TEXT{ "게임 화면을 받지 못했어요 (최소화돼 있거나 화면이 멈춰 있어요)" };          // 한 장 캡처 실패 안내

        // 읽은 캐릭터 → 알릴 결과 (이름을 찾았으면 이름 · 찾은 곳 · 레벨까지 채움)
        [[nodiscard]] ScanResult MakeResult(const CharacterReading& reading)   // 결과 만들기
        {
            ScanResult result;                                            // 결과
            result.m_capturedAt = std::chrono::system_clock::now();       // 시각
            if (reading.m_signal == CharacterSignal::SIGNAL_NAME)                                                      // 이름을 찾았으면 내용 채우기
            {
                result.m_screenName = std::string{ CharacterDetector::SCREEN_NAME };        // 캐릭터
                result.m_characterName = Core::TextEncoding::WideToUTF8(reading.m_name);    // 이름 (UTF-8)
                result.m_values.push_back(ScanValue{ std::string{ CharacterDetector::SOURCE_VALUE_KEY }, static_cast<std::int64_t>(reading.m_source) });   // 찾은 곳
                if (reading.m_itemLevel) result.m_values.push_back(ScanValue{ std::string{ CharacterDetector::ITEM_LEVEL_VALUE_KEY },   // 레벨을 읽었으면 값 추가
                    std::llround(*reading.m_itemLevel * CharacterDetector::ITEM_LEVEL_SCALE) });     // 정보 창 아이템 레벨 (× 100)
            }
            return result;                                                         // 결과
        }
    }

    // ===== ScanResult =====

    bool ScanResult::HasSameContent(const ScanResult& other) const noexcept
    {
        return m_screenName == other.m_screenName            // 같은 화면
            && m_characterName == other.m_characterName      // 같은 캐릭터
            && m_values == other.m_values;                   // 같은 값
    }

    // ===== ScanConfirmer =====

    ScanConfirmer::ScanConfirmer(int requiredRepeats)
        : m_requiredRepeats{ std::max(requiredRepeats, MIN_REQUIRED_REPEATS) }   // 1 미만은 1
    {
    }

    std::optional<ScanResult> ScanConfirmer::Feed(const ScanResult& result)
    {
        State& state = m_states[result.m_screenName];                         // 화면별 상태 (없으면 만듦)
        if (state.m_count > 0 && state.m_candidate.HasSameContent(result)) ++state.m_count;   // 같은 결과면 횟수 증가
        else                                                                   // 다르면
        {
            state.m_candidate = result;                                        // 새 후보
            state.m_count = 1;                                                 // 처음부터 셈
        }
        if (state.m_count < m_requiredRepeats) return std::nullopt;            // 아직 모자람
        if (state.m_confirmed && state.m_confirmed->HasSameContent(result)) return std::nullopt;   // 이미 낸 결과
        state.m_confirmed = result;                                            // 확정 기록
        return result;                                                         // 이번에 확정
    }

    void ScanConfirmer::Reset(std::string_view screenName)
    {
        const auto found = m_states.find(screenName);   // 화면 상태 찾기
        if (found != m_states.end()) found->second.m_count = 0;   // 연속 횟수만 초기화 (마지막 확정은 유지 → 같은 화면을 다시 열어도 중복 반영 안 함)
    }

    // ===== CharacterArbiter =====

    bool CharacterArbiter::IsHeld(const CharacterReading& reading)   // 이번 이름을 넘길지
    {
        if (m_name.empty()) return false;                                      // 정보 창으로 확인한 적 없음 → 이름표도 그대로 씀
        const bool isDisputed = reading.m_source == CharacterSource::SOURCE_NAMEPLATE && reading.m_name != m_name;   // 다른 이름표
        if (!isDisputed) m_disputeCount = 0;                                   // 정보 창이거나 같은 이름 → 다시 셈
        if (reading.m_source != CharacterSource::SOURCE_NAMEPLATE) return false;   // 정보 창은 늘 받아들임
        if (!isDisputed) return true;                                          // 이미 아는 캐릭터 (출처 · 읽은 레벨을 이름표로 덮지 않음)
        if (!reading.m_isExact) { m_disputeCount = 0; return true; }           // 비슷하게만 읽은 이름표로는 못 바꿈
        m_disputeCount = m_disputedName == reading.m_name ? m_disputeCount + 1 : 1;   // 같은 이름이 이어지는지
        m_disputedName = reading.m_name;                                       // 기록
        return m_disputeCount < PLATE_OVERRIDE_REPEATS;                        // 오래 이어지면 이름표를 따름
    }

    void CharacterArbiter::Confirm(std::wstring_view name, CharacterSource source)   // 확정한 캐릭터 기록
    {
        if (source == CharacterSource::SOURCE_INFO_WINDOW) m_name = name;      // 정보 창으로 확인
        else if (m_name != name) m_name.clear();                               // 이름표로 바뀜 → 정보 창 확인은 옛날 것
        m_disputeCount = 0;                                                    // 다시 셈
    }

    void CharacterArbiter::Reset() noexcept   // 처음부터
    {
        m_name.clear();            // 확인한 캐릭터
        m_disputedName.clear();    // 다른 이름표
        m_disputeCount = 0;        // 횟수
    }

    // ===== CharacterTracker =====

    bool CharacterTracker::IsDue(std::chrono::steady_clock::time_point now) const noexcept   // 확인할 차례인지
    {
        return now >= m_nextScan;   // 확인할 차례인지
    }

    const std::optional<PixelRect>& CharacterTracker::GetPlateBounds() const noexcept   // 이름표 위치 돌려주기
    {
        return m_plateBounds;   // 마지막 이름표 위치
    }

    std::vector<ScanResult> CharacterTracker::Step(const CharacterDetector& detector, const FrameImage& frame, const TextRecognizer& text,   // 프레임 한 장 판단 (인식기 · 프레임 · 글자 인식)
        std::chrono::steady_clock::time_point now, std::chrono::milliseconds interval)   // 지금 시각 · 확인 간격
    {
        std::vector<ScanResult> results;                                       // 이번에 알릴 결과
        m_nextScan = now + interval;                                           // 다음 확인 시각
        const CharacterReading reading = ReadFrame(detector, frame, text, now);   // 로딩 · 이름표 (+ 필요할 때만 화면 전체)
        const bool isName = reading.m_signal == CharacterSignal::SIGNAL_NAME;                          // 이름을 찾음
        const bool isInfo = isName && reading.m_source == CharacterSource::SOURCE_INFO_WINDOW;         // 정보 창에서 찾음
        ScanResult characterResult = MakeResult(reading);                      // 결과 (이름을 찾았으면 내용까지)
        const bool isKnownName = isName && characterResult.m_characterName == m_lastName;        // 이미 확정한 캐릭터
        const bool isInfoRepeated = m_lastInfo && isKnownName && (!reading.m_itemLevel || m_lastInfo->HasSameContent(characterResult));   // 이미 반영한 정보 창 내용 (레벨을 못 읽은 것도 새 내용 아님)
        const bool isInfoNew = isInfo && !isInfoRepeated;                      // 새 캐릭터 · 새 레벨 → 바로 한 번 더 읽어 확정
        const bool isHeld = isName && !m_isLobby && m_arbiter.IsHeld(reading); // 정보 창으로 확인한 뒤의 이름표 → 넘김
        const bool isSettled = !isName || isHeld || (isKnownName && !isInfoNew);   // 더 볼 것이 없는지
        if (reading.m_isFullScanned && isSettled) m_nextFullScan = now + FULL_SCAN_INTERVAL;     // 한동안 쉼 (이름표로 알아도 정보 창은 가끔 확인, 픽셀 로딩 화면은 안 봤으니 로딩이 끝나면 바로 봄)
        if (reading.m_isFullScanned) m_nextSafetyScan = isSettled ? now + SAFETY_SCAN_INTERVAL : now;   // 안전망 다시 셈 (더 볼 것이 남았으면 사전 확인 없이 바로 이어서 봄)
        if (reading.m_isFullScanned && reading.m_signal != CharacterSignal::SIGNAL_LOBBY && reading.m_signal != CharacterSignal::SIGNAL_LOADING)   // 화면 전체를 봤는데 선택 화면이 아님
        {
            const bool isSlotName = reading.m_signal == CharacterSignal::SIGNAL_NAME && reading.m_source == CharacterSource::SOURCE_INFO_WINDOW;   // 정보 창 모양 이름 (선택 화면 슬롯도 이렇게 보임)
            if (!m_isLobby || !isSlotName)                               // 선택 화면 중 버튼 글자만 놓친 경우는 그대로 둠
            {
                m_isLobby = false;                                       // 선택 화면을 벗어남 (로딩을 놓쳐도 게임 화면이면 풀림)
                m_isScreenChecked = true;                                // 확인함 → 이제 이름표 이름을 바로 씀
            }
        }
        if (reading.m_signal == CharacterSignal::SIGNAL_LOADING) EnterLoading(now, std::move(characterResult), results);   // 로딩 화면 → 캐릭터가 바뀌었을 수 있음
        else if (reading.m_signal == CharacterSignal::SIGNAL_LOBBY) EnterLobby(std::move(characterResult), results);        // 캐릭터 선택 화면 → 아직 접속 전
        else if (isName && (m_isLobby || !m_isScreenChecked))   // 선택 화면 중이거나 아직 확인 전에 찾은 이름 → 무시
        {
            m_confirmer.Reset(CharacterDetector::SCREEN_NAME);  // 캐릭터 연속 횟수 초기화 (선택 화면 슬롯 이름이 확정되지 않게)
        }
        else if (isHeld)                                               // 정보 창으로 확인한 캐릭터를 지킴
        {
            m_wasLoading = false;                                        // 로딩 끝
            m_confirmer.Reset(CharacterDetector::SCREEN_NAME);  // 이름표 연속 횟수는 세지 않음
            if (isKnownName) m_nextScan = now + interval * STEADY_INTERVAL_FACTOR;   // 같은 캐릭터면 천천히
        }
        else if (isName)                                               // 원정대 이름을 찾음
        {
            m_wasLoading = false;                                        // 로딩 끝
            if (auto confirmed = m_confirmer.Feed(characterResult))   // 두 번 연속 같으면 확정
            {
                m_lastName = confirmed->m_characterName;        // 확정 이름 기록
                m_arbiter.Confirm(reading.m_name, reading.m_source);   // 출처 기록 (정보 창이면 이름표보다 먼저)
                m_lastInfo = isInfo ? confirmed : std::nullopt;        // 정보 창 내용 기록
                results.push_back(std::move(*confirmed));            // 결과에 추가
            }
            else if (isInfoNew) m_nextScan = now;                        // 정보 창 내용이 새로움 → 기다리지 않고 바로 한 번 더 읽어 확정
            else if (isKnownName) m_nextScan = now + interval * STEADY_INTERVAL_FACTOR;   // 같은 캐릭터면 천천히
        }
        else ReportMissing(reading, std::move(characterResult), results);   // 못 찾음 → 연속 횟수만 초기화 (지금 캐릭터는 유지)
        if (reading.m_signal != CharacterSignal::SIGNAL_LOADING) m_plateBounds = reading.m_plateBounds;   // 이름표 위치 (없으면 지움)
        return results;                                                        // 결과
    }

    bool CharacterTracker::IsFullScanNeeded(const FrameImage& frame, const TextRecognizer& text, std::chrono::steady_clock::time_point now)   // 화면 전체 OCR 결정
    {
        if (now < m_nextFullScan) return false;                                // 아직 쉬는 중
        const bool isSteady = m_isScreenChecked && !m_isLobby && !m_lastName.empty();   // 선택 화면이 아님을 확인했고 캐릭터도 확정한 평소 상태
        if (!isSteady || now >= m_nextSafetyScan) return true;                 // 시작 · 로딩 · 선택 화면 뒤 · 확정 전 · 안전망 차례 → 그대로 전체
        if (CharacterDetector::HasInfoPanel(frame)) return true;               // 정보 창이 열린 것 같음 (픽셀만 봐서 확인할 때마다)
        if (now < m_nextLobbyCheck) return false;                              // 선택 화면 버튼은 가끔만
        m_nextLobbyCheck = now + LOBBY_CHECK_INTERVAL;                         // 다음 버튼 확인 시각
        return CharacterDetector::IsLobbyShown(frame, text);                   // 선택 화면 버튼이 보이면 전체로 확인
    }

    CharacterReading CharacterTracker::ReadFrame(const CharacterDetector& detector, const FrameImage& frame, const TextRecognizer& text, std::chrono::steady_clock::time_point now)   // 프레임 읽기
    {
        const bool isVerifyRequired = !m_isScreenChecked;                      // 시작 · 로딩 · 선택 화면 뒤 → 이름표로 찾아도 화면 전체로 선택 화면이 아닌지 봄
        const bool isFullScanNeeded = IsFullScanNeeded(frame, text, now);      // 화면 전체 OCR을 할지
        CharacterReading reading = detector.Detect(frame, text, isFullScanNeeded, isVerifyRequired);   // 로딩 · 이름표 (+ 필요하면 화면 전체)
        const bool isSkipped = !isFullScanNeeded && now >= m_nextFullScan;     // 볼 차례였는데 사전 확인으로 건너뜀
        const bool isOtherName = reading.m_signal == CharacterSignal::SIGNAL_NAME && Core::TextEncoding::WideToUTF8(reading.m_name) != m_lastName;   // 확정한 캐릭터와 다른 이름표
        if (isSkipped && isOtherName) reading = detector.Detect(frame, text, true, isVerifyRequired);   // 캐릭터가 바뀌었을 수 있음 → 예전처럼 화면 전체로 확인
        return reading;                                                        // 읽은 결과
    }

    void CharacterTracker::ForgetConfirmed()   // 확정 기록 지우기
    {
        m_confirmer = ScanConfirmer{};   // 연속 횟수 · 확정 내용
        m_lastName.clear();              // 확정 이름도 지움
        m_arbiter.Reset();               // 우선순위도 처음부터
        m_lastInfo.reset();              // 정보 창 내용도 지움
    }

    void CharacterTracker::EnterLoading(std::chrono::steady_clock::time_point now, ScanResult result, std::vector<ScanResult>& results)   // 로딩 화면을 봄
    {
        m_nextScan = now + CHARACTER_LOADING_INTERVAL;// 로딩 중엔 자주 확인
        ForgetConfirmed();                                           // 확정 기록 지움 (로딩 뒤 같은 캐릭터도 다시 확정)
        m_isLobby = false;                                           // 로딩 = 선택 화면에서 접속함 (또는 지역 이동)
        m_isScreenChecked = false;                                   // 로딩 뒤 첫 화면 전체 OCR까지 이름표 이름 보류
        if (!m_wasLoading)                                           // 이번 로딩에서 처음 봄
        {
            result.m_screenName = std::string{ CharacterDetector::LOADING_SCREEN_NAME };   // 로딩 알림
            results.push_back(std::move(result));       // 바로 알림 (확정 기다리지 않음)
        }
        m_wasLoading = true;                                         // 기록
    }

    void CharacterTracker::EnterLobby(ScanResult result, std::vector<ScanResult>& results)   // 캐릭터 선택 화면을 봄
    {
        ForgetConfirmed();                                           // 확정 기록 지움 (접속한 뒤 다시 확정)
        m_isScreenChecked = false;                                   // 다시 화면 전체로 확인해야 함
        m_wasLoading = false;                                        // 다음 로딩(접속)은 다시 알림
        if (!m_isLobby)                                              // 선택 화면에 막 들어옴
        {
            result.m_screenName = std::string{ CharacterDetector::LOADING_SCREEN_NAME };   // 로딩 알림 재사용 (화면 쪽은 현재 캐릭터를 비움)
            results.push_back(std::move(result));       // 바로 알림 (확정 기다리지 않음)
        }
        m_isLobby = true;                                            // 기록 (로딩 · 게임 화면을 볼 때까지 이름 무시)
    }

    void CharacterTracker::ReportMissing(const CharacterReading& reading, ScanResult result, std::vector<ScanResult>& results)   // 이름을 못 찾음
    {
        m_confirmer.Reset(CharacterDetector::SCREEN_NAME);  // 캐릭터 연속 횟수 초기화
        if (!m_isLobby && (!reading.m_unknownName.empty() || reading.m_hasUnknownPlate))   // 이름을 못 맞춤 → 직접 고를 때 별칭 · 모양으로 쓰도록 알림 (선택 화면 글자는 별칭 후보로 안 씀)
        {
            result.m_screenName = std::string{ CharacterDetector::UNKNOWN_SCREEN_NAME };   // 못 맞춘 이름
            result.m_characterName = Core::TextEncoding::WideToUTF8(reading.m_unknownName);   // 읽은 글자
            if (auto confirmed = m_confirmer.Feed(result))   // 두 번 연속 같으면
            {
                results.push_back(std::move(*confirmed));        // 결과에 추가
            }
        }
    }

    // ===== ScreenWatcher =====

    ScreenWatcher::ScreenWatcher() = default;   // 기본 생성

    ScreenWatcher::~ScreenWatcher()
    {
        Stop();   // 감시 스레드 정리 (RAII)
    }

    bool RegionChangeDetector::IsSame(const FrameImage& frame, const PixelRect& area)
    {
        constexpr int SAMPLE_CHANNEL{ 1 };                                             // BGRA 초록 (밝기에 가장 가까움)
        const PixelRect rect = ClampRect(area, frame.GetWidth(), frame.GetHeight());   // 프레임 안
        std::vector<std::uint8_t> samples;                                             // 이번 표본
        samples.reserve(static_cast<std::size_t>(rect.m_width / SAMPLE_STEP + 1) * (rect.m_height / SAMPLE_STEP + 1));
        const auto pixels = frame.GetPixels();                                         // BGRA
        for (int y = rect.m_y; y < rect.GetBottom(); y += SAMPLE_STEP)
            for (int x = rect.m_x; x < rect.GetRight(); x += SAMPLE_STEP)
                samples.push_back(pixels[(static_cast<std::size_t>(y) * frame.GetWidth() + x) * FrameImage::BYTES_PER_PIXEL + SAMPLE_CHANNEL]);
        bool isSame = !samples.empty() && m_rect == rect && m_samples.size() == samples.size();   // 같은 자리 · 크기
        if (isSame)
        {
            std::uint64_t difference = 0;                                              // 차이 합 (SAD)
            for (std::size_t index = 0; index < samples.size(); ++index)
                difference += static_cast<std::uint64_t>(std::abs(static_cast<int>(samples[index]) - static_cast<int>(m_samples[index])));
            isSame = static_cast<double>(difference) / static_cast<double>(samples.size()) <= MAX_SAME_DIFFERENCE;   // 평균 차이
        }
        m_rect = rect;                                                                 // 이번 영역
        m_samples = std::move(samples);                                                // 이번 표본
        return isSame;
    }

    void RegionChangeDetector::Reset() noexcept
    {
        m_samples.clear();   // 다음엔 "바뀜"
    }

    void ScreenWatcher::SetInterval(std::chrono::milliseconds interval) noexcept
    {
        m_intervalMs = std::max(interval, MIN_INTERVAL).count();   // 하한 적용 후 저장
    }

    void ScreenWatcher::SetCharacterNames(std::vector<std::wstring> names, std::vector<CharacterAlias> aliases, std::shared_ptr<NameplateMemory> memory, std::vector<double> itemLevels)   // 원정대 이름 바꾸기
    {
        const std::scoped_lock lock{ m_mutex };       // 감시 스레드와 공유
        m_characterNames = std::move(names);          // 새 이름들
        m_characterAliases = std::move(aliases);      // 새 별칭들
        m_nameplateMemory = std::move(memory);        // 이름표 모양 기억
        m_characterLevels = std::move(itemLevels);    // 저장된 레벨
        ++m_characterNamesVersion;                    // 바뀜 표시 (감시 스레드가 다음 확인 때 새로 받음)
    }

    void ScreenWatcher::SetCharacterScanEnabled(bool isEnabled) noexcept
    {
        m_isCharacterScanEnabled = isEnabled;   // 다음 주기부터
    }

    void ScreenWatcher::SetCharacterInterval(std::chrono::milliseconds interval) noexcept
    {
        m_characterIntervalMs = std::max(interval, MIN_CHARACTER_INTERVAL).count();   // 하한 적용 (다음 확인부터)
    }

    void ScreenWatcher::SetPreviewEnabled(bool isEnabled) noexcept
    {
        m_isPreviewEnabled = isEnabled;   // 다음 주기부터
    }

    void ScreenWatcher::SetBossScanEnabled(bool isEnabled) noexcept
    {
        m_isBossScanEnabled = isEnabled;   // 다음 주기부터
    }

    std::optional<BossHealthSample> ScreenWatcher::GetBossHealth() const
    {
        const std::scoped_lock lock{ m_mutex };                                                   // 보호
        if (!m_bossHealth || std::chrono::steady_clock::now() - m_bossHealth->m_capturedAt > BOSS_KEEP_DURATION) return std::nullopt;   // 오래됨
        return m_bossHealth;                                                                      // 복사본
    }

    void ScreenWatcher::SetCombatScanEnabled(bool isEnabled) noexcept
    {
        m_isCombatScanEnabled = isEnabled;   // 다음 주기부터
    }

    std::optional<CombatSample> ScreenWatcher::GetCombatStats() const
    {
        const std::scoped_lock lock{ m_mutex };                                                   // 보호
        if (!m_combatStats || std::chrono::steady_clock::now() - m_combatStats->m_capturedAt > COMBAT_KEEP_DURATION) return std::nullopt;   // 오래됨
        return m_combatStats;                                                                     // 복사본
    }

    void ScreenWatcher::SetBuffScanEnabled(bool isEnabled) noexcept
    {
        m_isBuffScanEnabled = isEnabled;   // 다음 주기부터
    }

    std::optional<BuffSample> ScreenWatcher::GetBuffs() const
    {
        const std::scoped_lock lock{ m_mutex };                                                   // 보호
        if (!m_buffs || std::chrono::steady_clock::now() - m_buffs->m_capturedAt > BUFF_KEEP_DURATION) return std::nullopt;   // 오래됨
        return m_buffs;                                                                           // 복사본
    }

    WatcherDiagnostics ScreenWatcher::GetDiagnostics() const
    {
        const std::scoped_lock lock{ m_mutex };   // 보호
        return m_diagnostics;                     // 복사본 (그림은 공유 포인터라 가벼움)
    }

    void ScreenWatcher::Start()
    {
        if (m_isRunning) return;                                                      // 이미 감시 중
        if (m_thread.joinable()) m_thread.join();                                     // 끝난 예전 스레드 정리
        m_isRunning = true;                                                           // 감시 중 표시
        m_thread = std::jthread{ [this](std::stop_token stopToken)                   // 감시 스레드 시작
        {
            std::string lastDetail;                                                   // 마지막으로 기록한 오류 (같은 오류를 되풀이해 적지 않게)
            RunWithRestart(stopToken, RESTART_DELAY, [this, &stopToken] { Run(stopToken); }, [this, &lastDetail](std::string_view detail)   // 오류가 나면
            {
                SetStatus(WatcherState::WATCHER_ERROR, std::string{ RESTART_TEXT });  // 안내
                if (lastDetail == detail) return;                                     // 이미 기록한 오류
                lastDetail = detail;                                                  // 기억
                Core::AppLogger::GetInstance().Error(std::format(RESTART_LOG_FORMAT, detail));   // 원인 기록
            });
            m_isRunning = false;                                                      // 감시 끝
        } };
    }

    // 예외가 스레드 밖으로 나가면 프로그램 전체가 꺼지므로 여기서 모두 잡음
    void ScreenWatcher::RunWithRestart(std::stop_token stopToken, std::chrono::milliseconds delay, const std::function<void()>& work,
        const std::function<void(std::string_view)>& onError)
    {
        std::mutex waitMutex;                     // 대기용 잠금
        std::condition_variable_any waitSignal;   // 멈춤 요청이 오면 바로 깨어남
        while (!stopToken.stop_requested())       // 멈춤 요청 전까지
        {
            try
            {
                work();                           // 감시 (정상으로 끝나면 돌아옴)
                return;                           // 멈춤 요청 · 지원하지 않는 환경 → 다시 시작하지 않음
            }
            catch (const std::exception& error)
            {
                onError(error.what());            // 원인 알림
            }
            catch (...)                           // WinRT 오류 등
            {
                onError(UNKNOWN_ERROR_DETAIL);    // 내용은 알 수 없음
            }
            std::unique_lock lock{ waitMutex };   // 대기용 잠금
            waitSignal.wait_for(lock, stopToken, delay, [] { return false; });   // 잠깐 쉬고 다시
        }
    }

    void ScreenWatcher::Stop()
    {
        if (!m_thread.joinable()) return;   // 스레드 없음
        m_thread.request_stop();            // 멈춤 요청 (대기 중이면 바로 깨어남)
        m_thread.join();                    // 끝날 때까지 기다림
        m_isRunning = false;                // 멈춤 표시
        SetStatus(WatcherState::WATCHER_STOPPED, {});   // 상태 갱신
    }

    bool ScreenWatcher::IsRunning() const noexcept
    {
        return m_isRunning;   // 감시 중인지
    }

    std::vector<ScanResult> ScreenWatcher::TakeResults()
    {
        const std::scoped_lock lock{ m_mutex };   // 큐 보호
        return std::exchange(m_results, {});      // 통째로 가져가고 비움
    }

    WatcherStatus ScreenWatcher::GetStatus() const
    {
        const std::scoped_lock lock{ m_mutex };   // 상태 보호
        return m_status;                          // 복사본
    }

    void ScreenWatcher::SetStatus(WatcherState state, std::string message)
    {
        const std::scoped_lock lock{ m_mutex };   // 상태 보호
        m_status.m_state = state;                 // 상태
        m_status.m_message = std::move(message);  // 안내
    }

    // 감시 스레드가 주기 사이에 이어 쓰는 값 (감시 스레드 전용이라 잠금 없음, 감시가 다시 시작되면 새로 만듦)
    struct ScreenWatcher::WatchState
    {
        const TextRecognizer& m_text;   // 글자 인식기 (Run이 가짐)
        ScreenCaptureService m_capture;                                                                      // 캡처 서비스 (이 스레드 전용)
        CharacterTracker m_characterTracker;                                                                 // 현재 캐릭터 판단 (로딩 · 선택 화면 · 정보 창 · 이름표)
        std::optional<CharacterDetector> m_characterDetector;                                                // 현재 캐릭터 인식기 (이름을 받으면 만듦)
        std::uint64_t m_characterNamesVersion{};                                                             // 받은 이름 버전
        std::chrono::steady_clock::time_point m_nextPreview{ std::chrono::steady_clock::now() };             // 다음 미리 보기 그림 시각
        std::chrono::steady_clock::time_point m_nextBossScan{ std::chrono::steady_clock::now() };            // 다음 보스 체력 읽기 시각
        std::chrono::steady_clock::time_point m_nextCombatScan{ std::chrono::steady_clock::now() };          // 다음 전투 분석기 읽기 시각
        std::chrono::steady_clock::time_point m_nextBuffScan{ std::chrono::steady_clock::now() };            // 다음 버프 · 디버프 읽기 시각
        BossHealthTracker m_bossTracker;                                                                     // 보스 체력 투표 (오인식 걸러내기)
        RegionChangeDetector m_bossChange;                                                                   // 보스 체력바 영역 변경 감지
        std::optional<BossHealthReading> m_lastBossReading;                                                  // 그 영역에서 마지막으로 읽은 값 (같은 화면이면 다시 씀)
        RegionChangeDetector m_combatChange;                                                                 // 전투 분석기 영역 변경 감지
        std::optional<CombatReading> m_lastCombatReading;                                                    // 마지막으로 읽은 전투 분석기
        std::optional<PixelRect> m_combatStrip;                                                              // 전투 분석기 머리글 · 값 띠 (찾으면 다음부터 그 띠만 읽음)
        std::chrono::steady_clock::time_point m_lastBossSeen{ std::chrono::steady_clock::now() };            // 마지막으로 체력바를 읽은 시각
        std::chrono::steady_clock::time_point m_nextTimerScan{ std::chrono::steady_clock::now() };           // 다음 타이머 읽기 시각
        std::chrono::steady_clock::time_point m_nextNameScan{ std::chrono::steady_clock::now() };            // 다음 보스 이름 읽기 시각
        std::optional<BossTimerReading> m_lastTimer;                                                         // 마지막으로 읽은 화면 타이머
        std::chrono::steady_clock::time_point m_lastTimerAt{ std::chrono::steady_clock::now() };             // 그 시각
        std::optional<std::int64_t> m_fightMaximum;                                                          // 지금 싸우는 보스의 최대 체력 (바뀌면 새 전투)
        std::chrono::steady_clock::time_point m_fightStart{ std::chrono::steady_clock::now() };              // 그 보스를 처음 본 시각 (표로 광폭화 남은 시간 계산)
        std::optional<int> m_enrageFromName;                                                                 // 보스 이름으로 찾은 광폭화 시간 (초)
        std::optional<int> m_raidSize;                                                                       // 지금 콘텐츠 인원 (4 · 8)
        std::chrono::steady_clock::time_point m_nextRaidScan{ std::chrono::steady_clock::now() };            // 다음 인원 확인 시각
        std::uint64_t m_previewVersion{};                                                                    // 미리 보기 그림 버전
        std::optional<GameWindowInfo> m_gameWindow;                                                          // 지난번에 찾은 게임 창
    };

    void ScreenWatcher::Run(std::stop_token stopToken)
    {
        const VisionApartment apartment;                                           // 이 스레드의 WinRT · DPI 준비
        if (!ScreenCaptureService::IsSupported())                                  // 창 캡처를 못 쓰면
        {
            SetStatus(WatcherState::WATCHER_UNSUPPORTED, std::string{ UNSUPPORTED_TEXT });   // 안내
            m_isRunning = false;                                                   // 끝
            return;                                                                // 스레드 종료
        }

        const TextRecognizer text;                                                // 글자 인식기 (이 스레드 전용)
        if (!text.IsAvailable())                                                   // OCR을 못 쓰면
        {
            SetStatus(WatcherState::WATCHER_UNSUPPORTED, std::string{ NO_OCR_TEXT });   // 안내
            m_isRunning = false;                                                   // 끝
            return;                                                                // 스레드 종료
        }
        WatchState state{ text };                                                  // 이 스레드 전용 상태 (캡처 서비스 · 다음 읽기 시각 · 마지막 값)

        while (!stopToken.stop_requested())                                        // 멈춤 요청 전까지
        {
            const std::chrono::milliseconds interval{ m_intervalMs.load() };       // 이번 주기

            if (PrepareGame(state)) ScanFrame(state);                              // 게임이 맨 앞이고 캡처 중이면 차례가 온 인식만

            std::unique_lock lock{ m_mutex };                                      // 대기용 잠금
            m_wakeUp.wait_for(lock, stopToken, interval, [] { return false; });    // 주기만큼 쉬기 (멈춤 요청이면 바로 깸)
        }
        m_isRunning = false;   // 감시 끝
    }

    bool ScreenWatcher::PrepareGame(WatchState& state)   // 게임 창 · 캡처 준비
    {
        std::optional<GameWindowInfo> info = state.m_gameWindow ? GameWindowFinder::Refresh(*state.m_gameWindow) : std::nullopt;   // 지난 창 확인
        if (!info) info = GameWindowFinder::Find();                            // 없으면 새로 찾기

        if (!info)                                                             // 게임이 없음
        {
            state.m_gameWindow.reset();                                                // 기록 지움
            state.m_capture.Stop();                                                    // 캡처 정리
            SetStatus(WatcherState::WATCHER_NO_GAME, std::string{ NO_GAME_TEXT });   // 안내
        }
        else if (!info->m_isForeground || info->m_isMinimized)                 // 게임이 뒤에 있거나 최소화
        {
            state.m_gameWindow = info;                                                 // 창 기록
            state.m_capture.Stop();                                                    // 쉬는 동안 캡처도 멈춤 (자원 절약)
            SetStatus(WatcherState::WATCHER_BACKGROUND, std::string{ BACKGROUND_TEXT });   // 쉬는 중
        }
        else if (state.m_gameWindow = info; !state.m_capture.Start(info->m_handle))            // 캡처 시작 실패
        {
            SetStatus(WatcherState::WATCHER_ERROR, state.m_capture.GetLastError());    // 오류 안내 (다음 주기에 다시)
        }
        else                                                                   // 감시 중
        {
            SetStatus(WatcherState::WATCHER_WATCHING, std::string{ WATCHING_TEXT });   // 안내
            return true;                                                       // 프레임을 받아도 됨
        }
        return false;                                                          // 이번 주기는 쉼
    }

    void ScreenWatcher::ScanFrame(WatchState& state)   // 프레임 한 장 받아 차례가 온 인식 하기
    {
        const auto planNow = std::chrono::steady_clock::now();             // 이번 주기에 할 일이 있는지 보는 시각
        const bool isFrameNeeded = (m_isPreviewEnabled && planNow >= state.m_nextPreview)   // 미리 보기
            || (m_isBossScanEnabled && planNow >= state.m_nextBossScan)                 // 보스 체력
            || (m_isCombatScanEnabled && planNow >= state.m_nextCombatScan)             // 전투 분석기
            || (m_isBuffScanEnabled && planNow >= state.m_nextBuffScan)                 // 버프 · 디버프
            || (m_isCharacterScanEnabled && state.m_characterTracker.IsDue(planNow));      // 캐릭터 확인
        auto frame = state.m_capture.TakeLatestFrame(isFrameNeeded);               // 최신 프레임 (할 일이 없으면 쌓인 프레임만 비우고 복사 안 함)
        if (!frame) return;                                                    // 새 프레임 없음 · 할 일 없음
        {
            const std::scoped_lock lock{ m_mutex };                        // 상태 보호
            m_status.m_lastFrameAt = std::chrono::system_clock::now();     // 마지막 프레임 시각
            m_diagnostics.m_frameWidth = frame->GetWidth();                // 프레임 크기
            m_diagnostics.m_frameHeight = frame->GetHeight();
        }
        if (m_isPreviewEnabled && std::chrono::steady_clock::now() >= state.m_nextPreview) UpdatePreview(state, *frame);   // 미리 보기 그림 (설정 탭이 보일 때만)

        const auto steadyNow = std::chrono::steady_clock::now();               // 지금 (캐릭터 확인 주기용)
        if (m_isBossScanEnabled && steadyNow >= state.m_nextBossScan) ScanBoss(state, *frame, steadyNow);           // 보스 체력 (커서와 상관없이)
        if (m_isCombatScanEnabled && steadyNow >= state.m_nextCombatScan) ScanCombat(state, *frame, steadyNow);     // 전투 분석기 (커서와 상관없이)
        if (m_isBuffScanEnabled && steadyNow >= state.m_nextBuffScan) ScanBuffs(state, *frame, steadyNow);          // 버프 · 디버프 (커서와 상관없이, OCR 없는 픽셀 계산)
        if (m_isCharacterScanEnabled && state.m_characterTracker.IsDue(steadyNow)) ScanCharacter(state, *frame, steadyNow);   // 캐릭터 확인할 때 (커서와 상관없이)
    }

    void ScreenWatcher::UpdatePreview(WatchState& state, const FrameImage& frame)   // 미리 보기 그림 만들기
    {
        state.m_nextPreview = std::chrono::steady_clock::now() + PREVIEW_INTERVAL;   // 다음 시각
        auto preview = MakePreview(frame, ++state.m_previewVersion);          // 줄인 그림 (잠금 밖에서 만듦)
        const std::scoped_lock lock{ m_mutex };                        // 보호
        m_diagnostics.m_preview = std::move(preview);                  // 교체
    }

    void ScreenWatcher::ScanBoss(WatchState& state, const FrameImage& frame, std::chrono::steady_clock::time_point steadyNow)   // 보스 체력 · 남은 시간 · 인원 읽기
    {
        state.m_nextBossScan = steadyNow + BOSS_SCAN_INTERVAL;                 // 다음 시각
        const bool isSameBoss = state.m_bossChange.IsSame(frame, BossHealthDetector::GetBarArea(frame.GetWidth(), frame.GetHeight()));   // 지난번과 같은 화면
        if (!isSameBoss) state.m_lastBossReading = BossHealthDetector::Detect(frame, state.m_text);   // 바뀌었을 때만 OCR
        if (const auto& boss = state.m_lastBossReading)                        // 체력바 (같은 화면이면 지난 값)
        {
            state.m_lastBossSeen = steadyNow;                                  // 봤음
            if (const auto confirmed = state.m_bossTracker.Feed(*boss))        // 투표로 믿을 만한 값만
            {
                if (state.m_fightMaximum != confirmed->m_maximum)              // 새 보스 · 관문
                {
                    state.m_fightMaximum = confirmed->m_maximum;               // 기록
                    state.m_fightStart = steadyNow;                            // 전투 시작
                    state.m_enrageFromName.reset();                            // 이름 표 다시
                    state.m_nextNameScan = steadyNow;
                    state.m_raidSize.reset();                                  // 인원 다시
                    state.m_nextRaidScan = steadyNow;
                }
                if (steadyNow >= state.m_nextTimerScan)                        // 화면 타이머 (1초마다)
                {
                    state.m_nextTimerScan = steadyNow + BOSS_TIMER_INTERVAL;
                    if (const auto timer = BossTimerDetector::Detect(frame, state.m_text)) { state.m_lastTimer = timer; state.m_lastTimerAt = steadyNow; }   // 읽음
                }
                const bool isTimerFresh = state.m_lastTimer && steadyNow - state.m_lastTimerAt <= BOSS_TIMER_KEEP;   // 최근에 읽은 타이머
                if (!isTimerFresh && !state.m_enrageFromName && confirmed->m_textBounds && steadyNow >= state.m_nextNameScan)   // 타이머가 안 보임 → 보스 이름으로 표 찾기
                {
                    state.m_nextNameScan = steadyNow + BOSS_NAME_INTERVAL;
                    state.m_enrageFromName = BossTimerDetector::ReadEnrageFromName(frame, state.m_text, *confirmed->m_textBounds);
                }
                if (!state.m_raidSize && steadyNow >= state.m_nextRaidScan)            // 인원 (가디언 토벌 · 보스 이름, 알 때까지 가끔)
                {
                    state.m_nextRaidScan = steadyNow + BOSS_NAME_INTERVAL;
                    state.m_raidSize = BossTimerDetector::DetectRaidSize(frame, state.m_text, confirmed->m_textBounds);
                }
                BossHealthSample sample{ *confirmed, steadyNow };      // 기록할 값
                sample.m_raidSize = state.m_raidSize;                          // 인원
                if (isTimerFresh)                                      // 화면 타이머에서 지난 시간만큼 줄임
                {
                    sample.m_timeLeft = std::max(0.0, state.m_lastTimer->m_seconds - std::chrono::duration<double>(steadyNow - state.m_lastTimerAt).count());
                    sample.m_isEnrage = state.m_lastTimer->m_isEnrage;
                }
                else if (state.m_enrageFromName)                               // 표의 광폭화 시간 - 싸운 시간
                {
                    sample.m_timeLeft = std::max(0.0, *state.m_enrageFromName - std::chrono::duration<double>(steadyNow - state.m_fightStart).count());
                    sample.m_isEnrage = true;
                }
                const std::scoped_lock lock{ m_mutex };                // 보호
                m_bossHealth = std::move(sample);                      // 기록
            }
        }
        else if (steadyNow - state.m_lastBossSeen > BOSS_KEEP_DURATION) state.m_bossTracker.Reset();   // 보스가 사라짐 → 투표 새로
    }

    void ScreenWatcher::ScanCombat(WatchState& state, const FrameImage& frame, std::chrono::steady_clock::time_point steadyNow)   // 전투 분석기 읽기
    {
        state.m_nextCombatScan = steadyNow + COMBAT_SCAN_INTERVAL;             // 다음 시각
        const bool isSameCombat = state.m_combatChange.IsSame(frame, CombatAnalyzerDetector::GetArea(frame.GetWidth(), frame.GetHeight()));   // 지난번과 같은 화면
        if (!isSameCombat) state.m_lastCombatReading = CombatAnalyzerDetector::Detect(frame, state.m_text, &state.m_combatStrip);   // 바뀌었을 때만 OCR (찾은 띠만)
        if (const auto& combat = state.m_lastCombatReading)                    // 피해량 · DPS (같은 화면이면 지난 값)
        {
            const std::scoped_lock lock{ m_mutex };                    // 보호
            m_combatStats = CombatSample{ *combat, steadyNow };        // 기록
        }
    }

    void ScreenWatcher::ScanBuffs(WatchState& state, const FrameImage& frame, std::chrono::steady_clock::time_point steadyNow)   // 버프 · 디버프 읽기
    {
        state.m_nextBuffScan = steadyNow + BUFF_SCAN_INTERVAL;                 // 다음 시각
        BuffReading buffs = BuffDetector::Detect(frame);              // 읽기 (잠금 밖에서)
        const std::scoped_lock lock{ m_mutex };                        // 보호
        m_buffs = BuffSample{ std::move(buffs), steadyNow };           // 기록 (아무것도 없으면 빈 목록 = 버프 끝남)
    }

    void ScreenWatcher::ScanCharacter(WatchState& state, const FrameImage& frame, std::chrono::steady_clock::time_point steadyNow)   // 현재 캐릭터 확인
    {
        const std::chrono::milliseconds characterInterval{ m_characterIntervalMs.load() };   // 설정한 간격
        {
            const std::scoped_lock lock{ m_mutex };                    // 이름 보호
            if (!state.m_characterDetector || state.m_characterNamesVersion != m_characterNamesVersion)   // 이름이 바뀌었으면
            {
                state.m_characterDetector.emplace(m_characterNames, m_characterAliases, m_nameplateMemory, m_characterLevels);   // 인식기 다시 만들기 (이름 · 별칭 복사, 기억은 공유)
                state.m_characterNamesVersion = m_characterNamesVersion;       // 버전 기록
            }
        }
        const auto scanStart = std::chrono::steady_clock::now();      // 처리 시간 재기
        std::vector<ScanResult> characterResults = state.m_characterTracker.Step(*state.m_characterDetector, frame, state.m_text, steadyNow, characterInterval);   // 읽고 판단 (잠금 밖에서)
        const std::scoped_lock lock{ m_mutex };                        // 큐 · 진단 보호
        const double elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - scanStart).count() * MILLISECONDS_PER_SECOND;   // 밀리초
        m_diagnostics.m_characterScanMs = Average(m_diagnostics.m_characterScanMs, elapsed);   // 평균
        m_diagnostics.m_nameplate = state.m_characterTracker.GetPlateBounds(); // 이름표 위치
        std::ranges::move(characterResults, std::back_inserter(m_results));   // 큐에 추가
    }

    std::optional<FrameImage> ScreenWatcher::CaptureOnce(std::chrono::milliseconds timeout, std::string& error)
    {
        std::optional<FrameImage> result;   // 결과
        std::thread worker{ [&]                                                    // WinRT 아파트를 따로 쓰는 일꾼 스레드
            {
                try                                                                // 예외가 스레드 밖으로 나가면 프로그램이 꺼짐
                {
                    const VisionApartment apartment;                                   // 이 스레드의 WinRT · DPI 준비
                    const auto info = GameWindowFinder::Find();                        // 게임 창 찾기
                    if (!info) { error = NO_GAME_TEXT; return; }                       // 게임 없음
                    ScreenCaptureService capture;                                      // 캡처 서비스
                    if (!capture.Start(info->m_handle)) { error = capture.GetLastError(); return; }   // 시작 실패
                    const auto deadline = std::chrono::steady_clock::now() + timeout;  // 기다릴 한계
                    while (std::chrono::steady_clock::now() < deadline)                // 한계까지
                    {
                        if (auto frame = capture.TakeLatestFrame()) { result = std::move(frame); return; }   // 프레임을 받으면 끝
                        std::this_thread::sleep_for(CAPTURE_POLL_INTERVAL);            // 잠깐 쉬고 다시
                    }
                    error = NO_FRAME_TEXT;                                             // 시간 초과
                }
                catch (const std::exception& exception) { error = exception.what(); }   // 실패 이유 전달
                catch (...) { error = UNKNOWN_ERROR_DETAIL; }                      // 내용을 알 수 없는 오류
            } };
        worker.join();   // 일꾼이 끝날 때까지 기다림 (참조 캡처가 안전하도록)
        return result;   // 프레임 (실패하면 nullopt)
    }
}
