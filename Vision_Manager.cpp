module LostArkMultiTool.Views.VisionManager;  // 화면 인식 매니저 모듈 구현

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.Notifier;  // 알림 가져오기
import LostArkMultiTool.Core.NumberFormat;  // 숫자 글자 가져오기
import LostArkMultiTool.Core.TextEncoding;  // UTF-8 ⇄ 넓은 글자 가져오기
import LostArkMultiTool.Core.ToolContext;  // 공용 서비스 가져오기
import LostArkMultiTool.Models.Character;  // 저장된 캐릭터 (직업 · 레벨) 가져오기
import LostArkMultiTool.Views.CalculatorManager;  // 원정대 이름 목록 · 원정대 갱신 가져오기
import LostArkMultiTool.Views.TrackerManager;  // 낙원력을 기록할 트래커 가져오기
import LostArkMultiTool.Vision.CharacterDetector;  // 현재 캐릭터 인식 결과 이름 가져오기
import LostArkMultiTool.Vision.NameplateMemory;  // 이름표 모양 기억 가져오기
import LostArkMultiTool.Vision.ParadiseDetector;  // 낙원력 인식기 가져오기
import LostArkMultiTool.Vision.ScreenWatcher;  // 화면 인식 감시기 가져오기
import LostArkMultiTool.Vision.VisionSettings;  // 화면 인식 켜기 설정 가져오기

namespace LostArkMultiTool::Views  // 화면 네임스페이스 시작
{
    namespace  // 이 파일 전용 상수 · 도우미
    {
        constexpr std::wstring_view VISION_ON_TEXT{ L"화면 인식을 켰어요. 오버레이에서 현재 캐릭터 · 보스 체력 · 딜 지분 · 버프 타이머를 보여 줘요." };   // 켰을 때 안내
        constexpr std::wstring_view VISION_OFF_TEXT{ L"화면 인식을 껐어요." };                                                       // 껐을 때 안내
        constexpr std::wstring_view VISION_WAIT_CHARACTER_TEXT{ L"화면 인식: 지금 접속한 캐릭터를 확인하는 중이라 반영하지 않았어요. 머리 위 이름이 보이게 하거나 캐릭터 정보 창(P)을 한 번 열어 주세요." };
        constexpr std::wstring_view VISION_SAVE_FAILED_TEXT{ L"화면 인식 설정을 저장하지 못했어요." };                              // 저장 실패
        constexpr std::wstring_view CURRENT_CHARACTER_FORMAT{ L"현재 캐릭터: {}" };                                                 // 캐릭터를 확인했을 때 안내
        constexpr std::wstring_view MANUAL_CHARACTER_FORMAT{ L"현재 캐릭터를 {}(으)로 바꿨어요." };                                 // [변경]으로 골랐을 때
        constexpr std::wstring_view ALIAS_SAVED_FORMAT{ L"'{}'(으)로 읽히는 이름을 {}(으)로 기억했어요. 다음부터는 바로 알아봐요." };   // 별칭 기억
        constexpr std::wstring_view SHAPE_SAVED_FORMAT{ L"{}의 머리 위 이름표 모양을 기억했어요. 다음부터는 바로 알아봐요." };       // 이름표 모양 기억
        constexpr std::wstring_view REFRESH_NO_CHARACTER_TEXT{ L"현재 캐릭터를 아직 모르겠어요. 먼저 [변경]으로 골라 주세요." };     // [갱신] 실패
        constexpr std::wstring_view SCAN_PARADISE_FORMAT{ L"{} · 낙원력 {} 기록 (이번 주차)" };                                     // 캐릭터 · 낙원력
        constexpr std::wstring_view SCAN_PARADISE_NO_CHARACTER_FORMAT{ L"낙원력 트래커에 '{}' 캐릭터가 없어서 기록하지 못했어요." };
        constexpr std::wstring_view SCAN_PARADISE_NO_WEEK_TEXT{ L"낙원력 트래커에 이번 주차가 없어서 기록하지 못했어요." };
        constexpr std::wstring_view SCAN_PARADISE_DECREASED_FORMAT{ L"읽은 낙원력 {}이 기록보다 작아서 건너뛰었어요." };
        constexpr std::wstring_view UNKNOWN_ERROR_TEXT{ L"(알 수 없는 오류)" };                                                     // 바꿀 수 없는 오류 글자
        constexpr std::chrono::seconds ALIAS_CANDIDATE_LIFETIME{ 120 };   // 못 맞춘 이름을 별칭 후보로 쓰는 시간 (정보 창을 본 뒤 이 안에 고르면 기억)
        constexpr double ITEM_LEVEL_TOLERANCE{ 0.005 };                   // 아이템 레벨이 이만큼 넘게 다르면 [갱신] 필요
        constexpr int SCAN_NUMBER_DECIMALS{ 0 };                          // 안내 숫자 소수 자리

        // 오류 글자(UTF-8) → 화면 문구 (바꿀 수 없으면 기본 문구)
        [[nodiscard]] std::wstring ToWideMessage(const std::string& message)
        {
            try
            {
                return Core::TextEncoding::UTF8ToWide(message);   // 변환
            }
            catch (const std::exception&)
            {
                return std::wstring{ UNKNOWN_ERROR_TEXT };        // 기본 문구
            }
        }
    }

    VisionManager::VisionManager() = default;    // 기본 생성
    VisionManager::~VisionManager() = default;   // 기본 소멸

    void VisionManager::Initialize(Core::ToolContext& context)
    {
        m_context = &context;                                                   // 공용 서비스
        m_visionSettings = std::make_unique<Vision::VisionSettings>();          // 설정 불러오기
        m_nameplateMemory = std::make_shared<Vision::NameplateMemory>();        // 이름표 모양 기억 (꺼져 있어도 설정 탭에서 개수 · 초기화)
        SyncRosterNames();                                                      // 원정대 이름 (계산기가 먼저 불러 둠)
        if (m_visionSettings->IsEnabled()) StartVision();                       // 지난번에 켜 두었으면 바로 시작
    }

    void VisionManager::Shutdown()
    {
        m_screenWatcher.reset();     // 감시 스레드를 멈추고 기다림 (탭 매니저 정리 전에)
        m_visionSettings.reset();    // 설정
        m_nameplateMemory.reset();   // 감시 스레드가 끝난 뒤 놓음
        m_context = nullptr;         // 공용 서비스 놓기
    }

    void VisionManager::Update([[maybe_unused]] double deltaSeconds)
    {
        if (!m_context) return;                       // 초기화 전
        SyncRosterNames();                            // 원정대를 다시 불러왔으면 이름 목록 갱신
        if (m_screenWatcher) ApplyScanResults();      // 화면 인식 결과 반영
    }

    // 설정 저장 (실패해도 켜기 · 끄기는 그대로, 안내만)
    void VisionManager::SaveSettings()
    {
        try
        {
            m_visionSettings->Save();                 // 저장
        }
        catch (const std::exception&)
        {
            m_context->m_notifier.ShowToast(std::wstring{ VISION_SAVE_FAILED_TEXT }, Core::NoticeKind::NOTICE_WARNING);   // 저장 실패 안내
        }
    }

    // 감시기를 만들고 인식기(낙원력)를 등록해 시작 (현재 캐릭터 · 보스 체력 · 전투 분석기 · 버프는 감시기 안에 있음)
    void VisionManager::StartVision()
    {
        if (m_screenWatcher) return;                                        // 이미 감시 중
        m_screenWatcher = std::make_unique<Vision::ScreenWatcher>();        // 감시기
        m_screenWatcher->AddDetector(std::make_unique<Vision::ParadiseDetector>());   // 현재 낙원력
        PushCharacterNames();                                               // 현재 캐릭터 비교용 원정대 이름 · 별칭
        m_screenWatcher->SetCharacterScanEnabled(m_visionSettings->IsCharacterAutoEnabled());   // 자동 인식을 껐으면 캐릭터 확인 안 함
        m_screenWatcher->SetCharacterInterval(std::chrono::seconds{ m_visionSettings->GetCharacterIntervalSeconds() });   // 확인 간격
        m_screenWatcher->SetPreviewEnabled(m_isPreviewWanted);              // 설정 탭 미리 보기
        m_screenWatcher->SetCombatScanEnabled(m_isCombatWanted);            // 딜 지분 패널 전투 분석기
        m_screenWatcher->SetBuffScanEnabled(m_isBuffWanted);                // 버프 타이머 패널 버프 · 디버프
        m_screenWatcher->Start();                                           // 감시 스레드 시작
    }

    // 원정대 목록이 바뀌었으면 이름을 다시 받고, 빠진 캐릭터의 모양 기억 · 현재 캐릭터를 정리
    void VisionManager::SyncRosterNames()
    {
        const CalculatorManager& calculator = CalculatorManager::GetInstance();   // 원정대를 가진 계산기
        if (calculator.GetRosterRevision() == m_rosterRevision) return;         // 그대로
        m_rosterRevision = calculator.GetRosterRevision();                      // 기록
        m_characterNames = calculator.GetRosterNames();                         // 이름 (계산기 선택 순서)
        if (m_currentCharacter.has_value() && std::ranges::find(m_characterNames, *m_currentCharacter) == m_characterNames.end())
            ClearCurrentCharacter();                                            // 원정대에서 빠짐 → 다시 확인
        if (m_nameplateMemory) m_nameplateMemory->RemoveMissing(m_characterNames);   // 원정대에서 빠진 캐릭터 모양은 지움
        PushCharacterNames();                                                   // 화면 인식에 새 이름 목록
    }

    // 감시기에 원정대 이름 넘기기 (원정대를 다시 불러오거나 별칭이 바뀌면 다시 부름)
    void VisionManager::PushCharacterNames()
    {
        if (!m_screenWatcher || !m_visionSettings) return;                  // 화면 인식이 꺼져 있음
        std::vector<std::wstring> names;                                    // 넓은 글자 이름들
        names.reserve(m_characterNames.size());                             // 자리 확보
        for (const std::string& name : m_characterNames) names.push_back(Core::TextEncoding::UTF8ToWide(name));   // UTF-8 → 넓은 글자
        std::vector<Vision::CharacterAlias> aliases;                        // 별칭 (넓은 글자)
        for (const Vision::SavedCharacterAlias& alias : m_visionSettings->GetCharacterAliases())   // 저장된 별칭마다
        {
            if (std::ranges::find(m_characterNames, alias.m_name) == m_characterNames.end()) continue;   // 원정대에 없는 캐릭터는 뺌
            aliases.push_back(Vision::CharacterAlias{ Core::TextEncoding::UTF8ToWide(alias.m_readText), Core::TextEncoding::UTF8ToWide(alias.m_name) });
        }
        m_screenWatcher->SetCharacterNames(std::move(names), std::move(aliases), m_nameplateMemory);   // 넘기기 (모양 기억은 공유)
    }

    // 현재 캐릭터 바꾸기 → 오버레이 패널이 그 캐릭터로 (같은 캐릭터면 알아본 방법 · 읽은 레벨만 갱신)
    void VisionManager::SetCurrentCharacter(const std::string& name, CurrentCharacterSource source, std::optional<double> readItemLevel)
    {
        const bool isChanged{ m_currentCharacter != name };                 // 다른 캐릭터로 바뀌는지
        m_currentSource = source;                                           // 알아본 방법
        if (isChanged) m_readItemLevel = readItemLevel;                     // 새 캐릭터면 읽은 레벨도 새로
        else if (readItemLevel.has_value()) m_readItemLevel = readItemLevel;   // 같은 캐릭터면 새로 읽었을 때만 바꿈
        if (!isChanged) return;                                             // 같은 캐릭터
        m_currentCharacter = name;                                          // 기록
        m_isWaitNoticeShown = false;                                        // 다음 확인 대기 때 다시 안내
        if (source != CurrentCharacterSource::SOURCE_MANUAL)                // 자동으로 알아봤을 때만 (직접 고르면 따로 안내)
            m_context->m_notifier.ShowToast(std::format(CURRENT_CHARACTER_FORMAT, Core::TextEncoding::UTF8ToWide(name)), Core::NoticeKind::NOTICE_INFO);
    }

    void VisionManager::ClearCurrentCharacter()
    {
        m_currentCharacter.reset();                                         // 다시 확인
        m_readItemLevel.reset();                                            // 읽은 레벨
        m_isWaitNoticeShown = false;                                        // 안내 초기화
    }

    // [변경]: 후보 번호로 현재 캐릭터를 직접 고르기 (방금 정보 창에서 못 맞춘 이름이 있으면 그 글자를 이 캐릭터로 기억)
    void VisionManager::PickCurrentCharacter(std::size_t index)
    {
        if (!m_context || index >= m_characterNames.size()) return;         // 초기화 전 · 경계 검사
        const std::string name{ m_characterNames[index] };                  // 고른 캐릭터
        const bool isRecentUnknown{ m_lastUnknownName.has_value()
            && std::chrono::steady_clock::now() - m_lastUnknownAt <= ALIAS_CANDIDATE_LIFETIME };   // 방금 못 맞춘 이름
        if (isRecentUnknown && m_visionSettings)                            // 별칭으로 기억
        {
            m_visionSettings->AddCharacterAlias(*m_lastUnknownName, name);  // "읽은 글자 → 캐릭터"
            SaveSettings();                                                 // 저장
            m_context->m_notifier.ShowToast(std::format(ALIAS_SAVED_FORMAT, Core::TextEncoding::UTF8ToWide(*m_lastUnknownName),
                Core::TextEncoding::UTF8ToWide(name)), Core::NoticeKind::NOTICE_SUCCESS);   // 안내
            m_lastUnknownName.reset();                                      // 한 번만
            PushCharacterNames();                                           // 감시기에 새 별칭
        }
        if (m_nameplateMemory && m_nameplateMemory->LearnPending(name, ALIAS_CANDIDATE_LIFETIME))   // 방금 본 내 이름표 모양을 이 캐릭터로 기억
            m_context->m_notifier.ShowToast(std::format(SHAPE_SAVED_FORMAT, Core::TextEncoding::UTF8ToWide(name)), Core::NoticeKind::NOTICE_SUCCESS);   // 안내
        SetCurrentCharacter(name, CurrentCharacterSource::SOURCE_MANUAL, std::nullopt);   // 직접 고름
        if (m_screenWatcher) m_screenWatcher->NotifyCharacterPicked();      // 이름표를 못 봐도 붙잡은 값을 내보내게
        m_context->m_notifier.ShowToast(std::format(MANUAL_CHARACTER_FORMAT, Core::TextEncoding::UTF8ToWide(name)), Core::NoticeKind::NOTICE_INFO);   // 안내
    }

    // [갱신]: 현재 캐릭터 이름으로 원정대 정보를 다시 받음 (아이템 레벨 · 직업 · 새 캐릭터)
    void VisionManager::RefreshCurrentCharacter()
    {
        if (!m_context) return;                                             // 초기화 전
        if (!m_currentCharacter.has_value())                                // 현재 캐릭터를 모름
        {
            m_context->m_notifier.ShowToast(std::wstring{ REFRESH_NO_CHARACTER_TEXT }, Core::NoticeKind::NOTICE_WARNING);   // 안내
            return;                                                         // 끝
        }
        CalculatorManager::GetInstance().RefreshRoster(Core::TextEncoding::UTF8ToWide(*m_currentCharacter));   // 원정대 동기화와 같은 흐름 (끝나면 목록 · 레벨 갱신)
    }

    // 인식 값을 넣을 캐릭터 = 화면에서 확인한 현재 캐릭터 (모르면 다른 캐릭터에 잘못 넣지 않도록 건너뜀)
    std::optional<std::string> VisionManager::GetScanTarget()
    {
        if (!m_currentCharacter.has_value())                                // 아직 확인 못 함
        {
            if (!m_isWaitNoticeShown)                                       // 안내는 한 번만
            {
                m_context->m_notifier.ShowToast(std::wstring{ VISION_WAIT_CHARACTER_TEXT }, Core::NoticeKind::NOTICE_WARNING);   // 안내
                m_isWaitNoticeShown = true;                                 // 띄움
            }
            return std::nullopt;                                            // 넣지 않음
        }
        return m_currentCharacter;                                          // 현재 캐릭터
    }

    // 오버레이 현재 캐릭터 패널 · 설정 탭용 상태
    CurrentCharacterSummary VisionManager::GetCurrentCharacter() const
    {
        CurrentCharacterSummary summary;                                    // 결과 (기본: 화면 인식 꺼짐)
        if (!m_screenWatcher) return summary;                               // 꺼짐
        if (m_characterNames.empty()) { summary.m_state = CurrentCharacterState::CHARACTER_NO_ROSTER; return summary; }       // 원정대 없음
        const CalculatorManager& calculator = CalculatorManager::GetInstance();   // 원정대를 가진 계산기
        summary.m_isAutoEnabled = m_visionSettings && m_visionSettings->IsCharacterAutoEnabled();   // 자동 인식
        summary.m_aliasCount = m_visionSettings ? m_visionSettings->GetCharacterAliases().size() : 0;   // 별칭 수
        summary.m_shapeCount = m_nameplateMemory ? m_nameplateMemory->GetCharacterCount() : 0;           // 모양을 기억한 캐릭터 수
        summary.m_isSyncing = calculator.IsRosterSyncing();                 // 원정대 갱신 중
        summary.m_candidates.reserve(m_characterNames.size());              // 자리 확보
        for (const std::string& name : m_characterNames) summary.m_candidates.push_back(Core::TextEncoding::UTF8ToWide(name));   // [변경] 후보
        if (!m_currentCharacter.has_value()) { summary.m_state = CurrentCharacterState::CHARACTER_CHECKING; return summary; }  // 확인 중
        summary.m_state = CurrentCharacterState::CHARACTER_KNOWN;           // 확인됨
        summary.m_source = m_currentSource;                                 // 알아본 방법
        summary.m_name = Core::TextEncoding::UTF8ToWide(*m_currentCharacter);   // 이름
        if (const auto found{ std::ranges::find(m_characterNames, *m_currentCharacter) }; found != m_characterNames.end())
            summary.m_currentIndex = static_cast<std::size_t>(found - m_characterNames.begin());   // 후보 중 번호
        summary.m_readItemLevel = m_readItemLevel;                          // 정보 창에서 읽은 레벨
        if (const Models::Character* character{ calculator.FindCharacter(*m_currentCharacter) }; character != nullptr)   // 저장된 캐릭터
        {
            if (const auto& className{ character->GetClassName() }; className.has_value()) summary.m_className = Core::TextEncoding::UTF8ToWide(*className);   // 직업
            summary.m_itemLevel = character->GetItemLevel();                // 레벨
            summary.m_isOutdated = m_readItemLevel.has_value() && std::abs(*m_readItemLevel - summary.m_itemLevel) > ITEM_LEVEL_TOLERANCE;   // 저장된 정보가 옛날 것
        }
        return summary;   // 상태
    }

    bool VisionManager::IsVisionEnabled() const noexcept
    {
        return m_screenWatcher != nullptr;   // 감시 중이면 켜짐
    }

    // 화면 인식 켜기 · 끄기 → 감시 시작 · 멈춤 + 설정 저장
    void VisionManager::SetVisionEnabled(bool isEnabled)
    {
        if (!m_context || !m_visionSettings || IsVisionEnabled() == isEnabled) return;   // 초기화 전 · 그대로
        m_visionSettings->SetEnabled(isEnabled);                            // 설정 바꾸기
        SaveSettings();                                                     // 저장
        if (isEnabled) StartVision();                                       // 감시 시작
        else m_screenWatcher.reset();                                       // 감시 멈춤 (스레드 정리)
        ClearCurrentCharacter();                                            // 켜고 끌 때마다 현재 캐릭터는 다시 확인
        m_context->m_notifier.ShowToast(std::wstring{ isEnabled ? VISION_ON_TEXT : VISION_OFF_TEXT }, Core::NoticeKind::NOTICE_INFO);   // 안내
    }

    void VisionManager::RestartVision()
    {
        if (!m_screenWatcher) return;                 // 꺼져 있으면 할 일 없음
        m_screenWatcher.reset();                      // 감시 멈춤 (스레드 정리)
        ClearCurrentCharacter();                      // 현재 캐릭터도 다시 확인
        StartVision();                                // 처음부터 다시 (게임 창 다시 찾기)
    }

    void VisionManager::SetCharacterAutoEnabled(bool isEnabled)
    {
        if (!m_visionSettings || m_visionSettings->IsCharacterAutoEnabled() == isEnabled) return;   // 초기화 전 · 그대로
        m_visionSettings->SetCharacterAutoEnabled(isEnabled);                         // 바꾸기
        SaveSettings();                                                               // 저장
        if (m_screenWatcher) m_screenWatcher->SetCharacterScanEnabled(isEnabled);     // 감시 반영 (끄면 화면 전체 OCR 안 함)
    }

    void VisionManager::ClearNameplateShapes()
    {
        if (m_nameplateMemory) m_nameplateMemory->Clear();   // 모두 지움 (저장 포함)
    }

    void VisionManager::ClearCharacterAliases()
    {
        if (!m_visionSettings) return;                       // 초기화 전
        m_visionSettings->ClearCharacterAliases();           // 모두 지움
        SaveSettings();                                      // 저장
        PushCharacterNames();                                // 감시기에도 반영
    }

    int VisionManager::GetCharacterIntervalSeconds() const noexcept
    {
        return m_visionSettings ? m_visionSettings->GetCharacterIntervalSeconds() : Vision::VisionSettings::DEFAULT_CHARACTER_INTERVAL_SECONDS;   // 확인 간격
    }

    void VisionManager::SetCharacterIntervalSeconds(int seconds)
    {
        if (!m_visionSettings) return;                                                // 초기화 전
        m_visionSettings->SetCharacterIntervalSeconds(seconds);                       // 바꾸기 (범위 제한)
        SaveSettings();                                                               // 저장
        if (m_screenWatcher) m_screenWatcher->SetCharacterInterval(std::chrono::seconds{ m_visionSettings->GetCharacterIntervalSeconds() });   // 감시 반영
    }

    void VisionManager::SetVisionPreview(bool isEnabled)
    {
        m_isPreviewWanted = isEnabled;                                    // 기억 (감시를 다시 만들 때도)
        if (m_screenWatcher) m_screenWatcher->SetPreviewEnabled(isEnabled);   // 감시 반영
    }

    std::optional<VisionStatusSnapshot> VisionManager::GetVisionStatus() const
    {
        if (!m_screenWatcher) return std::nullopt;                        // 꺼짐
        VisionStatusSnapshot snapshot;                                    // 결과
        snapshot.m_status = m_screenWatcher->GetStatus();                 // 상태
        snapshot.m_diagnostics = m_screenWatcher->GetDiagnostics();       // 진단
        return snapshot;                                                  // 상태
    }

    std::size_t VisionManager::GetRosterCount() const
    {
        return m_characterNames.size();   // 원정대 캐릭터 수
    }

    std::optional<Vision::BossHealthSample> VisionManager::GetBossHealth() const
    {
        return m_screenWatcher ? m_screenWatcher->GetBossHealth() : std::nullopt;   // 감시 중일 때만
    }

    std::optional<Vision::CombatSample> VisionManager::GetCombatStats() const
    {
        return m_screenWatcher ? m_screenWatcher->GetCombatStats() : std::nullopt;  // 감시 중일 때만
    }

    void VisionManager::SetCombatScan(bool isEnabled)
    {
        if (m_isCombatWanted == isEnabled) return;                                  // 그대로
        m_isCombatWanted = isEnabled;                                               // 기억 (감시를 다시 만들 때도)
        if (m_screenWatcher) m_screenWatcher->SetCombatScanEnabled(isEnabled);      // 감시 반영
    }

    std::optional<Vision::BuffSample> VisionManager::GetBuffs() const
    {
        return m_screenWatcher ? m_screenWatcher->GetBuffs() : std::nullopt;        // 감시 중일 때만
    }

    void VisionManager::SetBuffScan(bool isEnabled)
    {
        if (m_isBuffWanted == isEnabled) return;                                    // 그대로
        m_isBuffWanted = isEnabled;                                                 // 기억 (감시를 다시 만들 때도)
        if (m_screenWatcher) m_screenWatcher->SetBuffScanEnabled(isEnabled);        // 감시 반영
    }

    // 확정된 인식 결과를 화면 스레드에서 반영 (현재 캐릭터 · 낙원력)
    void VisionManager::ApplyScanResults()
    {
        const Vision::WatcherStatus status{ m_screenWatcher->GetStatus() };   // 감시 상태
        if (status.m_state == Vision::WatcherState::WATCHER_UNSUPPORTED)      // 이 PC에서 못 씀 (창 캡처 · OCR 없음)
        {
            m_context->m_notifier.ShowToast(ToWideMessage(status.m_message), Core::NoticeKind::NOTICE_WARNING);   // 이유 안내
            m_screenWatcher.reset();                                          // 감시 정리 (설정은 그대로 → 환경을 고치면 다음 실행에 다시 시도)
            return;                                                           // 끝
        }

        for (const Vision::ScanResult& result : m_screenWatcher->TakeResults())   // 확정 결과마다 (들어온 순서대로)
        {
            const bool isAuto{ m_visionSettings->IsCharacterAutoEnabled() };      // 자동 인식 (끄면 직접 고른 캐릭터 유지)
            if (result.m_screenName == Vision::CharacterDetector::LOADING_SCREEN_NAME)   // 로딩 화면 → 캐릭터가 바뀌었을 수 있음
            {
                if (isAuto) ClearCurrentCharacter();                              // 다시 확인
                continue;                                                         // 다음 결과
            }
            if (result.m_screenName == Vision::CharacterDetector::UNKNOWN_SCREEN_NAME)   // 정보 창 이름을 못 맞춤 → [변경] 때 별칭 후보
            {
                m_lastUnknownName = result.m_characterName;                       // 읽은 글자
                m_lastUnknownAt = std::chrono::steady_clock::now();               // 시각
                continue;                                                         // 다음 결과
            }
            if (result.m_screenName == Vision::CharacterDetector::SCREEN_NAME)    // 현재 캐릭터 확인
            {
                if (!isAuto) continue;                                            // 자동 인식 꺼짐
                CurrentCharacterSource source{ CurrentCharacterSource::SOURCE_NAMEPLATE };   // 알아본 방법
                std::optional<double> readItemLevel;                              // 정보 창 레벨
                for (const Vision::ScanValue& value : result.m_values)            // 값마다
                {
                    if (value.m_key == Vision::CharacterDetector::SOURCE_VALUE_KEY
                        && value.m_value == static_cast<std::int64_t>(Vision::CharacterSource::SOURCE_INFO_WINDOW)) source = CurrentCharacterSource::SOURCE_INFO_WINDOW;   // 정보 창
                    if (value.m_key == Vision::CharacterDetector::ITEM_LEVEL_VALUE_KEY)
                        readItemLevel = static_cast<double>(value.m_value) / Vision::CharacterDetector::ITEM_LEVEL_SCALE;   // 아이템 레벨
                }
                SetCurrentCharacter(result.m_characterName, source, readItemLevel);   // 반영
                continue;                                                         // 다음 결과
            }
            for (const Vision::ScanValue& value : result.m_values)                // 값마다
                if (value.m_key == Vision::ParadiseDetector::VALUE_KEY) ApplyParadiseScan(static_cast<double>(value.m_value));   // 낙원력
        }
    }

    // 낙원력 → 낙원력 트래커의 현재 캐릭터 이번 주차
    void VisionManager::ApplyParadiseScan(double score)
    {
        const std::optional<std::string> name{ GetScanTarget() };                      // 현재 캐릭터 (모르면 안내 후 건너뜀)
        if (!name.has_value()) return;                                                 // 반영 안 함

        const std::wstring wideName{ Core::TextEncoding::UTF8ToWide(*name) };          // 안내용 이름
        const std::wstring scoreText{ Core::NumberFormat::FormatNumber(score, SCAN_NUMBER_DECIMALS) };   // 안내용 점수
        switch (TrackerManager::GetInstance().ApplyScannedScore(*name, score))         // 트래커에 기록
        {
        case ScanApplyResult::SCAN_APPLIED:                                            // 기록함
            m_context->m_notifier.ShowToast(std::format(SCAN_PARADISE_FORMAT, wideName, scoreText), Core::NoticeKind::NOTICE_SUCCESS);
            break;
        case ScanApplyResult::SCAN_NO_CHARACTER:                                       // 트래커에 없는 캐릭터
            m_context->m_notifier.ShowToast(std::format(SCAN_PARADISE_NO_CHARACTER_FORMAT, wideName), Core::NoticeKind::NOTICE_WARNING);
            break;
        case ScanApplyResult::SCAN_NO_WEEK:                                            // 이번 주차 없음
            m_context->m_notifier.ShowToast(std::wstring{ SCAN_PARADISE_NO_WEEK_TEXT }, Core::NoticeKind::NOTICE_WARNING);
            break;
        case ScanApplyResult::SCAN_DECREASED:                                          // 줄어든 값 (오인식으로 봄)
            m_context->m_notifier.ShowToast(std::format(SCAN_PARADISE_DECREASED_FORMAT, scoreText), Core::NoticeKind::NOTICE_WARNING);
            break;
        case ScanApplyResult::SCAN_UNCHANGED:                                          // 같은 값 → 조용히 넘어감
            break;
        }
    }
}
