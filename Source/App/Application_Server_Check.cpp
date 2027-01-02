module LostArkMultiTool.Views.Application;

// Application 구현 중 원격 설정 처리: 점검 스위치 확인 · 점검 잠금 · 업데이트 · 공지 안내 · 자동 업데이트
// (Application.cpp에서 옮김, 동작은 그대로)

import std;
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Core.AppLogger;
import LostArkMultiTool.Core.BackgroundTask;
import LostArkMultiTool.Core.IntervalTimer;
import LostArkMultiTool.Core.Notifier;
import LostArkMultiTool.Core.ServerConfigChecker;
import LostArkMultiTool.Core.TextEncoding;
import LostArkMultiTool.Models.ServerConfig;
import LostArkMultiTool.Services.UpdateInstaller;
import LostArkMultiTool.Views.APIKeyDialog;
import LostArkMultiTool.Views.MainWindow;
import LostArkMultiTool.Views.ServerCheckDialog;
import LostArkMultiTool.Views.UI.Dialog;
import LostArkMultiTool.Views.UI.OverlayNotifier;

namespace LostArkMultiTool::Views
{
    namespace
    {
        // 원격 점검 상태를 따를지 (작업 중에는 점검을 켜 두므로 Debug 빌드는 무시하고 바로 테스트, Release 배포판은 항상 따름)
#ifdef _DEBUG  // Debug 빌드에서만 적용
        constexpr bool IS_MAINTENANCE_LOCK_ENABLED{ false };  // Debug 빌드는 원격 점검 상태를 따르지 않음 (바로 테스트)
#else  // Release 빌드에서는
        constexpr bool IS_MAINTENANCE_LOCK_ENABLED{ true };  // 원격 점검 상태를 항상 따름
#endif  // 빌드 구성 분기 끝

        // ===== 원격 설정 · 업데이트 문구 =====
        constexpr std::wstring_view PARAGRAPH_BREAK{ L"\n\n" };
        constexpr std::wstring_view MAINTENANCE_TITLE{ L"서버 점검 안내" };
        constexpr std::wstring_view MAINTENANCE_EXIT_TEXT{ L"\n\n프로그램을 종료해요." };
        constexpr std::wstring_view UPDATE_TITLE{ L"업데이트 안내" };
        constexpr std::wstring_view UPDATE_TEXT_FORMAT{ L"새로운 버전({})이 출시됐어요!\n최신 버전으로 업데이트를 권장해요." };
        constexpr std::wstring_view UPDATE_QUESTION_TEXT{ L"\n\n다운로드 페이지를 열까요?" };
        constexpr std::wstring_view UPDATE_OPEN_FAILED_TEXT{ L"다운로드 페이지를 열지 못했어요.\n" };
        constexpr std::wstring_view AUTO_UPDATE_QUESTION_TEXT{ L"\n\n지금 자동으로 업데이트할까요?\n(받은 파일을 검사한 뒤 프로그램을 다시 시작해요. [아니오]를 누르면 다운로드 페이지를 열지 물어봐요)" };
        constexpr std::wstring_view AUTO_UPDATE_PROGRESS_TEXT{ L"업데이트 파일을 받고 있어요… 끝나면 자동으로 다시 시작해요." };
        constexpr std::wstring_view AUTO_UPDATE_FAILED_FORMAT{ L"자동 업데이트를 하지 못했어요.\n{}\n\n[확인]을 누르면 다운로드 페이지를 열어요." };
        constexpr std::wstring_view AUTO_UPDATE_LAUNCH_FAILED_TEXT{ L"업데이트 설치를 시작하지 못했어요." };
        constexpr std::wstring_view NOTICE_TITLE{ L"공지" };
        constexpr std::wstring_view HTTPS_PREFIX{ L"https://" };
        constexpr std::wstring_view HTTP_PREFIX{ L"http://" };
        constexpr std::wstring_view TRIM_CHARACTERS{ L" \t\r\n" };

        // 원격 설정 글자(UTF-8) → 화면 문구 (앞뒤 공백 제거, 비었거나 변환할 수 없으면 빈 문자열)
        [[nodiscard]] std::wstring ToTrimmedText(const std::optional<std::string>& text)
        {
            if (!text.has_value()) return {};

            try
            {
                const std::wstring wideText{ Core::TextEncoding::UTF8ToWide(*text) };
                const std::size_t first{ wideText.find_first_not_of(TRIM_CHARACTERS) };
                if (first == std::wstring::npos) return {};
                return wideText.substr(first, wideText.find_last_not_of(TRIM_CHARACTERS) - first + 1);
            }
            catch (const std::exception&)
            {
                return {};
            }
        }

        [[nodiscard]] bool IsWebURL(std::wstring_view url) noexcept
        {
            return url.starts_with(HTTPS_PREFIX) || url.starts_with(HTTP_PREFIX);
        }
    }

    // 원격 설정 받기 시작 (블로킹 요청이라 백그라운드에서, 실행 직후면 확인 중 대화상자를 띄움)
    void Application::StartServerCheck(bool isStartup)
    {
        if (m_configTask.IsRunning() || m_isMaintenanceLocked) return;

        m_isStartupCheck = isStartup;
        if (isStartup)
        {
            auto dialog{ std::make_unique<ServerCheckDialog>() };
            m_serverCheckDialog = dialog.get();
            m_notifier->OpenDialog(std::move(dialog));
        }

        Core::ServerConfigChecker* checker{ m_configChecker.get() };
        m_configTask.Start([checker, stopToken = m_shutdownSource.get_token()] { return checker->Fetch(stopToken); });
    }

    // 원격 설정을 받음 → 점검이면 종료 안내, 실행 직후면 주기 확인 시작 · 공지 · 첫 실행 키 입력
    void Application::FinishServerCheck()
    {
        std::optional<Models::ServerConfig> config;
        try
        {
            config = m_configTask.TakeResult();
        }
        catch (const std::exception&)
        {
            config.reset();   // 확인 실패는 점검 아님으로 취급 (원본과 같음 → 서버 문제로 프로그램이 막히지 않게)
        }

        const bool isStartup{ m_isStartupCheck };
        if (m_serverCheckDialog != nullptr)
        {
            m_serverCheckDialog->Close();   // 실제 삭제는 다음 Update에서 (OverlayNotifier)
            m_serverCheckDialog = nullptr;
        }

        // Debug 빌드는 점검 중이어도 잠그지 않음 (작업 중 테스트용, IS_MAINTENANCE_LOCK_ENABLED 참고)
        if (IS_MAINTENANCE_LOCK_ENABLED && config.has_value() && config->IsMaintenance())
        {
            LockForMaintenance(config->GetMaintenanceMessage());
            return;
        }
        if (!isStartup) return;

        m_configTimer.Start(Core::APPConstants::CONFIG_CHECK_INTERVAL_MS);

        // 대화상자는 나중에 연 것이 위 → 키 입력 창을 맨 위로, 업데이트 · 공지는 그다음에 보이게
        if (config.has_value()) ShowStartupNotices(*config);
        if (!m_hasAPIKey) OpenAPIKeyDialog(APIKeyDialogMode::API_KEY_FIRST_RUN);
    }

    // 점검 중: 숨어 있어도 창을 꺼내 안내 → [확인]을 누르면 종료 (원본: 실행 중 점검 감지 → 안내 후 Application.Exit)
    void Application::LockForMaintenance(const std::optional<std::string>& maintenanceMessage)
    {
        m_isMaintenanceLocked = true;
        m_configTimer.Stop();
        m_window->RestoreWindow();

        std::wstring message{ ToTrimmedText(maintenanceMessage) };
        if (message.empty()) message = ToTrimmedText(std::string{ Core::APPConstants::DEFAULT_MAINTENANCE_MESSAGE });

        m_notifier->ShowMessage(std::wstring{ MAINTENANCE_TITLE }, message + std::wstring{ MAINTENANCE_EXIT_TEXT }, Core::NoticeKind::NOTICE_WARNING,
            [this] { m_window->RequestClose(); });
    }

    // 새 버전 안내 (공지 포함) 또는 공지만 (원본 ShowUpdateNotice)
    void Application::ShowStartupNotices(const Models::ServerConfig& config)
    {
        const std::wstring notice{ ToTrimmedText(config.GetNotice()) };
        const std::wstring latestVersion{ ToTrimmedText(config.GetLatestVersion()) };
        const std::string latestVersionText{ config.GetLatestVersion().value_or(std::string{}) };

        if (latestVersion.empty() || !Core::ServerConfigChecker::IsNewerVersion(latestVersionText, Core::ServerConfigChecker::GetCurrentVersion()))
        {
            if (!notice.empty()) m_notifier->ShowMessage(std::wstring{ NOTICE_TITLE }, notice, Core::NoticeKind::NOTICE_INFO, nullptr);
            return;
        }

        std::wstring message{ std::format(UPDATE_TEXT_FORMAT, latestVersion) };
        if (!notice.empty()) message += std::wstring{ PARAGRAPH_BREAK } + notice;

        // 다운로드 주소가 웹 주소일 때만 열지 물어봄 (파일 · 프로그램 실행 방지)
        const std::wstring downloadURL{ ToTrimmedText(config.GetDownloadURL()) };
        if (!IsWebURL(downloadURL))
        {
            m_notifier->ShowMessage(std::wstring{ UPDATE_TITLE }, message, Core::NoticeKind::NOTICE_INFO, nullptr);
            return;
        }

        m_downloadURL = downloadURL;   // 자동 업데이트가 실패하면 이 페이지를 안내

        // 배포 zip 주소 + SHA-256이 있으면 자동 업데이트를 먼저 물어봄 ([아니오] → 다운로드 페이지)
        Services::UpdatePackage package{ latestVersionText, config.GetPackageURL().value_or(std::string{}), config.GetPackageSHA256().value_or(std::string{}) };
        if (Services::UpdateInstaller::IsValidPackage(package))
        {
            m_notifier->AskYesNo(std::wstring{ UPDATE_TITLE }, message + std::wstring{ AUTO_UPDATE_QUESTION_TEXT },
                [this, package, message](bool isYes)
            {
                if (isYes) StartAutoUpdate(package);   // 받기 · 검증 시작
                else AskOpenDownloadPage(message);     // 직접 받기
            });
            return;
        }

        AskOpenDownloadPage(message);   // 자동 업데이트 정보가 없는 버전 → 다운로드 페이지만
    }

    // 다운로드 페이지를 열지 물어봄 (원래 업데이트 안내)
    void Application::AskOpenDownloadPage(const std::wstring& message)
    {
        m_notifier->AskYesNo(std::wstring{ UPDATE_TITLE }, message + std::wstring{ UPDATE_QUESTION_TEXT }, [this](bool isYes)
        {
            if (!isYes || m_window->OpenURL(m_downloadURL)) return;   // 열었거나 원하지 않음
            m_notifier->ShowMessage(std::wstring{ UPDATE_TITLE }, std::wstring{ UPDATE_OPEN_FAILED_TEXT } + m_downloadURL, Core::NoticeKind::NOTICE_WARNING, nullptr);   // 열기 실패
        });
    }

    // 자동 업데이트: 백그라운드에서 zip 받기 + SHA-256 확인
    void Application::StartAutoUpdate(const Services::UpdatePackage& package)
    {
        if (m_updateTask.IsRunning()) return;   // 이미 받는 중
        m_notifier->ShowMessage(std::wstring{ UPDATE_TITLE }, std::wstring{ AUTO_UPDATE_PROGRESS_TEXT }, Core::NoticeKind::NOTICE_INFO, nullptr);   // 진행 안내
        m_updateTask.Start([package, stopToken = m_shutdownSource.get_token()] { return Services::UpdateInstaller::DownloadAndVerify(package, stopToken); });   // 블로킹 요청은 백그라운드 (값 복사)
    }

    // 받기 · 검증 결과 → 성공하면 설치 스크립트를 띄우고 종료, 실패하면 이유 + 다운로드 페이지 안내
    void Application::FinishAutoUpdate()
    {
        std::wstring failure;   // 실패 이유
        try
        {
            const std::filesystem::path zipPath{ m_updateTask.TakeResult() };   // 검증까지 끝난 zip
            if (Services::UpdateInstaller::LaunchInstaller(zipPath))
            {
                m_window->RequestClose();      // 종료 (탭 저장은 평소 종료 흐름) → 설치 스크립트가 덮어쓰고 새 버전 실행
                return;
            }
            failure = std::wstring{ AUTO_UPDATE_LAUNCH_FAILED_TEXT };   // 스크립트 실행 실패
        }
        catch (const std::exception& exception)
        {
            Core::AppLogger::GetInstance().Warning(std::format("자동 업데이트 실패: {}", exception.what()));   // 원인 기록
            failure = Core::TextEncoding::UTF8ToWide(exception.what());                                       // 화면 표시용
        }

        m_notifier->ShowMessage(std::wstring{ UPDATE_TITLE }, std::vformat(AUTO_UPDATE_FAILED_FORMAT, std::make_wformat_args(failure)),
            Core::NoticeKind::NOTICE_WARNING, [this] { if (!m_downloadURL.empty()) (void)m_window->OpenURL(m_downloadURL); });   // 확인 → 다운로드 페이지
    }
}
