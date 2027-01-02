module LostArkMultiTool.Views.Application;

// 프로그램 본체 (Application) 중 생성 · 실행 루프 · 창 이벤트 · 트레이 · 매니저 준비/정리 · API 키 · 프레임 갱신
// 다른 역할은 같은 모듈의 구현 파일로 나눔 (모두 module LostArkMultiTool.Views.Application;)
//   Application_Server_Check.cpp   : 원격 설정(점검 스위치) · 업데이트 안내 · 자동 업데이트
//   Application_Tool_Navigation.cpp: 탭 선택 · 도구 검색 · 마지막 도구 저장
//   Application_Input_Router.cpp   : 단축키 · 입력 나눠 주기 · 모달 상태 · 커서
//   Application_Shell_Render.cpp   : 화면 틀(왼쪽 메뉴 · 머리말) 그리기 · 배치 · 영역 계산

import std;
import LostArkMultiTool.Core.APIKeyStore;
import LostArkMultiTool.Core.APIFormatMonitor;
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Core.AppLogger;
import LostArkMultiTool.Core.BackgroundTask;
import LostArkMultiTool.Core.Input;
import LostArkMultiTool.Core.IntervalTimer;
import LostArkMultiTool.Core.MarketAPI;
import LostArkMultiTool.Core.Notifier;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Core.ServerConfigChecker;
import LostArkMultiTool.Core.TextEncoding;
import LostArkMultiTool.Core.TextTools;   // 예외 메시지 → 화면 문구
import LostArkMultiTool.Core.ToolContext;
import LostArkMultiTool.Core.ToolManager;
import LostArkMultiTool.Models.ServerConfig;
import LostArkMultiTool.Services.DPAPIKeyStore;
import LostArkMultiTool.Services.GistServerConfigChecker;
import LostArkMultiTool.Services.UpdateInstaller;
import LostArkMultiTool.Services.WinHTTPMarketAPI;
import LostArkMultiTool.Views.AccessoryFinderManager;
import LostArkMultiTool.Views.APIKeyDialog;
import LostArkMultiTool.Views.ArkGemFinderManager;
import LostArkMultiTool.Views.CalculatorManager;
import LostArkMultiTool.Views.CombatSimulatorManager;
import LostArkMultiTool.Views.DX11Renderer;
import LostArkMultiTool.Views.EngravingFinderManager;
import LostArkMultiTool.Views.FrontierRewardManager;   // 가디언 프론티어 보상 탭
import LostArkMultiTool.Views.GemFinderManager;
import LostArkMultiTool.Views.InfusionCalculatorManager;   // 마력 주입 계산기 탭
import LostArkMultiTool.Views.MainWindow;
import LostArkMultiTool.Views.RefineBookFinderManager;
import LostArkMultiTool.Views.RefineSimulatorManager;
import LostArkMultiTool.Views.OverlaySetupManager;   // 오버레이 · 인식 설정 탭
import LostArkMultiTool.Views.TrackerManager;
import LostArkMultiTool.Views.UI.Button;
import LostArkMultiTool.Views.UI.ControlHost;
import LostArkMultiTool.Views.UI.Dialog;
import LostArkMultiTool.Views.UI.OverlayNotifier;
import LostArkMultiTool.Views.UI.TextBox;
import LostArkMultiTool.Views.OverlayManager;   // 인게임 오버레이
import LostArkMultiTool.Views.VisionManager;   // 화면 인식 (현재 캐릭터 · 오버레이)

namespace LostArkMultiTool::Views
{
    namespace
    {
        constexpr std::wstring_view WINDOW_TITLE{ L"로스트아크 멀티툴" };

        constexpr int WINDOW_WIDTH{ 1920 };    // 처음 창 안쪽 크기 (DIP)
        constexpr int WINDOW_HEIGHT{ 1080 };

        // ===== 메뉴 로고 (나머지 왼쪽 메뉴 크기는 Application_Shell_Render.cpp) =====
        constexpr int LOGO_ICON_PIXELS{ 64 };            // 로고 아이콘 그림 크기 (픽셀, 큰 배율에서도 또렷하게 줄여 그림)

        // ===== 탭 전환 애니메이션 =====
        constexpr double INDICATOR_SMOOTHING{ 14.0 };   // 클수록 밑줄이 빨리 따라감 (초당 감쇠 계수)
        constexpr float INDICATOR_SNAP_DISTANCE{ 0.001f };
        constexpr double CONTENT_FADE_SECONDS{ 0.18 };  // 새 탭 내용이 나타나는 시간
        constexpr float NO_FADE{ 0.0f };
        constexpr double MAX_FRAME_SECONDS{ 0.1 };      // 창을 끌거나 멈췄다 돌아왔을 때 애니메이션이 튀지 않게
        constexpr int BACKGROUND_TICK_MS{ 250 };        // 트레이에 숨은 동안 백그라운드 작업 · 자동 갱신을 확인하는 간격
        constexpr int IDLE_TICK_MS{ 33 };               // 메인 창에 바뀐 것이 없을 때 쉬는 간격 (입력이 오면 바로 깨어남)
        constexpr double FORCE_RENDER_SECONDS{ 1.0 };   // 바뀐 것이 없어도 다시 그리는 간격
        constexpr int OVERLAY_TICK_MS{ 33 };            // 트레이에 숨어 있어도 인게임 오버레이가 보이면 이 간격으로 갱신 (초당 약 30번)
        constexpr std::wstring_view OVERLAY_ON_BUTTON_TEXT{ L"🖥  오버레이 켜짐" };     // 오버레이 켜짐 버튼 글자
        constexpr std::wstring_view OVERLAY_OFF_BUTTON_TEXT{ L"🖥  오버레이 꺼짐" };    // 오버레이 꺼짐 버튼 글자
        constexpr std::wstring_view OVERLAY_ON_TOAST_TEXT{ L"인게임 오버레이를 켰어요. 게임이 맨 앞일 때 보이고, Ctrl+Shift+I로 패널을 옮길 수 있어요. (게임은 창 모드 · 전체 창 모드)" };
        constexpr std::wstring_view OVERLAY_OFF_TOAST_TEXT{ L"인게임 오버레이를 껐어요. (Ctrl+Shift+O로 다시 켜요)" };

        // ===== 프레임 간격 측정 =====
        using Clock = std::chrono::steady_clock;        // 시스템 시간을 바꿔도 거꾸로 가지 않는 시계

        // 시계 눈금(tick) 1초당 개수 (눈금 단위 = Clock::period, MSVC는 나노초 → 1'000'000'000)
        constexpr double CLOCK_TICKS_PER_SECOND{ static_cast<double>(Clock::period::den) / static_cast<double>(Clock::period::num) };

        // ===== 문구 =====
        constexpr std::wstring_view API_KEY_BUTTON_TEXT{ L"API 키" };         // 왼쪽 메뉴 아래 버튼 (문제 보고 버튼 오른쪽)
        constexpr std::wstring_view REPORT_BUTTON_TEXT{ L"문제 보고" };      // 로그 폴더 열기 버튼 (API 키 버튼 왼쪽)
        constexpr std::wstring_view REPORT_TITLE{ L"문제 보고" };                // 안내 창 제목
        constexpr std::wstring_view REPORT_OPENED_TEXT{ L"로그 폴더를 열었어요!\n\napp.log (crash_*.dmp 파일이 있으면 함께) 를 첨부해서\n문제 상황과 같이 알려 주세요." };
        constexpr std::wstring_view REPORT_FAILED_TEXT{ L"로그 폴더를 열지 못했어요.\n\n%LocalAppData%\\LostArkMultiTool\\Logs 폴더를 직접 열어 주세요." };
        constexpr std::wstring_view KEY_SAVE_ERROR_TITLE{ L"API 키 저장 실패" };
        constexpr std::wstring_view KEY_SAVE_ERROR_TEXT{ L"API 키를 저장하지 못했어요!\n" };
        constexpr std::wstring_view KEY_SAVED_TEXT{ L"API 키를 저장했어요!" };

        // ===== 트레이 문구 (원격 설정 문구는 Application_Server_Check.cpp) =====
        constexpr std::wstring_view TRAY_HIDDEN_TITLE{ L"로스트아크 멀티툴 백그라운드 실행 중" };
        constexpr std::wstring_view TRAY_HIDDEN_DEFAULT_TEXT{ L"트레이 아이콘을 더블클릭하면 다시 열려요." };
        constexpr std::wstring_view LINE_BREAK{ L"\n" };

        // ===== 화면 틀 문구 (생성자 · 제목 표시줄에서 쓰는 것만, 나머지는 Application_Shell_Render.cpp) =====
        constexpr std::wstring_view TOOL_SEARCH_PLACEHOLDER{ L"⌕  도구 검색   Ctrl+K" };   // 도구 검색칸 안내 글자
        constexpr std::wstring_view TITLE_SEPARATOR_TEXT{ L" - " };                      // 제목 표시줄 "앱 - 탭"

        // 제목 표시줄: "로스트아크 멀티툴 v1.1.0"
        [[nodiscard]] std::wstring BuildWindowTitle()
        {
            return std::wstring{ WINDOW_TITLE } + L" v" + Core::TextEncoding::UTF8ToWide(Core::APPConstants::APP_VERSION);
        }

        // 현재 시각을 시계 눈금 수로 (duration 변환 템플릿을 거치지 않아 편집기가 해석하지 못하는 부분이 없음)
        [[nodiscard]] Clock::rep GetClockTicks() noexcept
        {
            return Clock::now().time_since_epoch().count();
        }

        // 두 눈금 사이 시간 (초) — duration<double> 변환과 같은 계산 (정수 눈금 → double → 1초당 눈금 수로 나눔)
        [[nodiscard]] double TicksToSeconds(Clock::rep elapsedTicks) noexcept
        {
            return static_cast<double>(elapsedTicks) / CLOCK_TICKS_PER_SECOND;
        }
    }

    Application::Application(const Core::SingleInstance& instance)
        : m_instance{ instance }                                                       // 중복 실행 신호 확인용
        , m_calculatorManager{ std::make_unique<CalculatorManager>() }                 // 귀속재료 계산기 (생성만, 준비는 InitializeTools)
        , m_gemFinderManager{ std::make_unique<GemFinderManager>() }                   // 보석 최저가 검색기
        , m_trackerManager{ std::make_unique<TrackerManager>() }                       // 낙원력 트래커
        , m_engravingFinderManager{ std::make_unique<EngravingFinderManager>() }       // 유각 시세 검색기
        , m_accessoryFinderManager{ std::make_unique<AccessoryFinderManager>() }       // 악세 검색기
        , m_refineBookFinderManager{ std::make_unique<RefineBookFinderManager>() }     // 강화책 검색기
        , m_arkGemFinderManager{ std::make_unique<ArkGemFinderManager>() }             // 젬 시세 검색기
        , m_combatSimulatorManager{ std::make_unique<CombatSimulatorManager>(*m_calculatorManager) }       // 전투력 시뮬레이터 (마력핵 시세를 귀속재료 계산기에서 빌림)
        , m_refineSimulatorManager{ std::make_unique<RefineSimulatorManager>() }       // 재련 시뮬레이터
        , m_infusionCalculatorManager{ std::make_unique<InfusionCalculatorManager>(*m_calculatorManager) }   // 마력 주입 계산기 ← 계산기 마력핵 시세 (MaterialPriceProvider)
        , m_frontierRewardManager{ std::make_unique<FrontierRewardManager>(*m_calculatorManager) }   // 가디언 프론티어 보상 ← 계산기 원정대 목록 (RosterProvider)
        , m_visionManager{ std::make_unique<VisionManager>(*m_calculatorManager) }     // 화면 인식 ← 계산기 원정대 목록 (RosterProvider)
        , m_overlayManager{ std::make_unique<OverlayManager>(*m_visionManager, *m_trackerManager) }   // 오버레이 ← 화면 인식 · 트래커 낙원력 요약 (ParadiseSummaryProvider)
        , m_overlaySetupManager{ std::make_unique<OverlaySetupManager>(*m_visionManager, *m_overlayManager) }   // 설정 탭 ← 화면 인식 · 오버레이
        , m_tools{ *m_calculatorManager, *m_gemFinderManager, *m_trackerManager, *m_engravingFinderManager, *m_accessoryFinderManager, *m_refineBookFinderManager, *m_arkGemFinderManager, *m_combatSimulatorManager, *m_refineSimulatorManager, *m_infusionCalculatorManager, *m_overlaySetupManager, *m_frontierRewardManager }  // 탭 순서대로 매니저 목록 초기화 (오버레이 설정 탭 포함, 매니저는 위 멤버가 소유)
    {
        // 창을 만드는 도중에도 WM_SIZE가 OnResize로 들어오므로, 모든 unique_ptr가 비어 있는 상태로 만들어진 뒤에 생성
        m_window = std::make_unique<MainWindow>(BuildWindowTitle(), WINDOW_WIDTH, WINDOW_HEIGHT, *this);
        m_renderer = std::make_unique<DX11Renderer>(m_window->GetNativeHandle(), m_window->GetDPI());
        m_logoImage = MainWindow::LoadProgramIconImage(LOGO_ICON_PIXELS);   // 메뉴 로고 = 프로그램 아이콘

        // 공용 서비스 (세 툴이 API 키 하나 · API 하나 · 알림 층 하나를 공유)
        m_keyStore = std::make_unique<Services::DPAPIKeyStore>();
        const std::optional<std::string> savedKey{ m_keyStore->Load() };
        m_hasAPIKey = savedKey.has_value() && !savedKey->empty();
        m_marketAPI = std::make_unique<Services::WinHTTPMarketAPI>(savedKey.value_or(std::string{}));
        m_notifier = std::make_unique<UI::OverlayNotifier>(*m_window);   // 창이 숨어 있으면 토스트 → 트레이 풍선 알림
        m_configChecker = std::make_unique<Services::GistServerConfigChecker>();

        m_toolContext = std::make_unique<Core::ToolContext>(Core::ToolContext{ *m_window, *m_notifier, *m_marketAPI,
            [this] { OpenAPIKeyDialog(APIKeyDialogMode::API_KEY_CHANGE); } });

        // 왼쪽 메뉴 도구 검색칸 (입력하면 바로 메뉴 목록이 걸러짐, Enter = 첫 결과로 이동)
        m_toolSearchBox = &m_headerHost.Emplace<UI::TextBox>(*m_window, std::wstring{ TOOL_SEARCH_PLACEHOLDER });
        m_toolSearchBox->SetOnCard(false);                                                        // 카드 밖(메뉴 위) 입력칸 색
        m_toolSearchBox->SetOnTextChanged([this] { ApplyToolFilter(); });                         // 입력마다 목록 갱신
        m_toolSearchBox->SetOnSubmit([this]
        {
            if (!m_visibleTools.empty()) SelectTool(m_visibleTools.front());                     // 첫 결과 도구로
            LeaveToolSearch(false);                                                               // 탭 화면으로 포커스
        });
        m_visibleTools.assign(TOOL_DISPLAY_ORDER.begin(), TOOL_DISPLAY_ORDER.end());            // 처음엔 전부 보임 (메뉴 순서대로)

        // 왼쪽 메뉴 아래 버튼 (키보드 포커스를 가져가지 않음 → 탭 화면 입력칸의 포커스 유지)
        m_apiKeyButton = &m_headerHost.Emplace<UI::Button>(std::wstring{ API_KEY_BUTTON_TEXT }, UI::ButtonStyle::BUTTON_SECONDARY,
            [this] { OpenAPIKeyDialog(APIKeyDialogMode::API_KEY_CHANGE); });
        m_apiKeyButton->SetFocusable(false);

        // 문제 보고: 로그 · 크래시 덤프 폴더를 열어 첨부하기 쉽게 (포커스는 가져가지 않음)
        m_reportButton = &m_headerHost.Emplace<UI::Button>(std::wstring{ REPORT_BUTTON_TEXT }, UI::ButtonStyle::BUTTON_SECONDARY,
            [this] { OpenProblemReport(); });
        m_reportButton->SetFocusable(false);   // 탭 화면 입력칸 포커스 유지

        // 인게임 오버레이 켜기 · 끄기 (문제 보고 버튼 위, 포커스는 가져가지 않음)
        m_overlayButton = &m_headerHost.Emplace<UI::Button>(std::wstring{ OVERLAY_OFF_BUTTON_TEXT }, UI::ButtonStyle::BUTTON_SECONDARY,
            [this] { m_overlayManager->SetEnabled(!m_overlayManager->IsEnabled()); });   // 누르면 반대로
        m_overlayButton->SetFocusable(false);   // 탭 화면 입력칸 포커스 유지
    }

    Application::~Application()
    {
        // 예외로 Run을 빠져나온 경우에도 매니저 저장 기회를 줌 (소멸자 밖으로 예외를 던지지 않음)
        try
        {
            ShutdownTools();
        }
        catch (...)
        {
        }

        // 원격 설정 확인이 진행 중이면 끝날 때까지 기다림 (확인 객체보다 먼저)
        m_configTask.Wait();
        m_updateTask.Wait();   // 업데이트 받기가 진행 중이면 끝날 때까지

        // 서비스 · 렌더러(스왑체인)를 먼저 놓고 창을 닫음 → 창이 닫히며 오는 메시지는 빈 포인터 검사로 무시됨
        m_toolContext.reset();
        m_notifier.reset();
        m_renderer.reset();
        m_window.reset();
    }

    int Application::Run(int showCommand)
    {
        InitializeTools();
        InitializeOverlay();             // 인게임 오버레이 (탭이 다 준비된 뒤: 미니 모드 · 패널이 탭 매니저를 씀)
        LoadLastTool();                  // 마지막으로 쓴 도구부터 (없으면 첫 탭)
        GetActiveTool().OnActivated();
        SyncWindowTitle();               // 제목 표시줄에 탭 이름
        m_window->Show(showCommand);

        // 서버 상태부터 확인 (원본 ServerCheckForm) → 점검이면 안내 후 종료, 아니면 API 키 확인 · 업데이트 안내
        StartServerCheck(true);

        bool wasMinimized{};   // 직전까지 트레이에 숨어 있었는지
        Clock::rep previousTicks{ GetClockTicks() };
        while (m_window->ProcessMessages())
        {
            const Clock::rep currentTicks{ GetClockTicks() };
            const double deltaSeconds{ TicksToSeconds(currentTicks - previousTicks) };
            previousTicks = currentTicks;

            // 트레이에 숨어 있어도 갱신은 계속 (백그라운드 작업 결과 · 자동 갱신 · 점검 확인)
            Update(std::min(deltaSeconds, MAX_FRAME_SECONDS));

            if (m_window->IsMinimized())
            {
                // 메인 창은 그리지 않고 잠깐씩만 깨어남 (메시지가 오면 바로 깨어남 → CPU · GPU 사용 0에 가깝게)
                // 게임 위 오버레이가 보이면 오버레이만 그리면서 조금 더 자주 깨어남
                wasMinimized = true;   // 다시 보일 때 한 번은 꼭 그림
                const bool isOverlayVisible{ m_overlayManager->IsVisible() };
                if (isOverlayVisible) m_overlayManager->Render();
                m_window->WaitForMessage(isOverlayVisible ? OVERLAY_TICK_MS : BACKGROUND_TICK_MS);
                continue;
            }

            // 화면이 바뀌었을 때만 그림 (그리면 EndFrame의 수직 동기화가 속도를 모니터 주사율로 맞춤)
            // 그래도 가끔은 다시 그림: 그래픽 장치를 잃었는지 확인하고 빈 화면이 남지 않게
            m_sinceRenderSeconds += deltaSeconds;
            const bool isRendered{ Render(wasMinimized || m_sinceRenderSeconds >= FORCE_RENDER_SECONDS) };
            wasMinimized = false;
            m_overlayManager->Render();   // 인게임 오버레이 (보일 때만, 초당 20번까지)
            if (!isRendered && !m_overlayManager->IsEditing()) m_window->WaitForMessage(IDLE_TICK_MS);   // 바뀐 것이 없으면 쉼 (입력이 오면 바로 깨어남)
        }

        if (!m_isModal) GetActiveTool().OnDeactivated();   // 대화상자가 열려 있었다면 이미 내려놓은 상태
        ShutdownTools();
        return m_window->GetExitCode();
    }

    void Application::OnResize(int pixelWidth, int pixelHeight)
    {
        if (!m_renderer) return;   // 창을 만드는 도중 (렌더러 생성 전)

        m_renderer->Resize(pixelWidth, pixelHeight);
        Render(true);   // 창 크기를 끄는 동안(메시지 루프가 멈춘 상태)에도 화면이 따라오게
    }

    void Application::OnDPIChanged(float dpi)
    {
        if (m_renderer) m_renderer->SetDPI(dpi);
        m_frameSignature.reset();   // 그리기 대상을 새로 만들었으므로 다시 그림
    }

    void Application::OnInput(const Core::InputEvent& event)
    {
        if (!m_notifier || !m_window || m_initializedToolCount < TOOL_COUNT) return;   // 만드는 중 · 닫는 중

        SyncModalState();
        if (m_isModal)
        {
            m_notifier->HandleInput(event);   // 대화상자가 열려 있으면 대화상자만 입력을 받음
        }
        else
        {
            const auto* key{ std::get_if<Core::KeyEvent>(&event) };
            if (key == nullptr || !HandleShortcut(*key)) RouteInput(event);
        }

        SyncModalState();   // 입력 처리 중 대화상자가 열리거나 닫혔을 수 있음
        UpdateCursor();
    }

    void Application::OnTrayCommand(TrayCommand command)
    {
        switch (command)
        {
            case TrayCommand::TRAY_OPEN:
                m_window->RestoreWindow();
                break;

            case TrayCommand::TRAY_CHANGE_API_KEY:
                // 창을 꺼내서 키 입력 창을 띄움 (점검 안내 중이거나 아직 시작 전이면 열지 않음)
                m_window->RestoreWindow();
                if (m_notifier && !m_isMaintenanceLocked && m_initializedToolCount == TOOL_COUNT) OpenAPIKeyDialog(APIKeyDialogMode::API_KEY_CHANGE);
                break;

            case TrayCommand::TRAY_EXIT:
                m_window->RequestClose();
                break;

            default:
                break;
        }
    }

    // 트레이로 숨으면 백그라운드에서 무엇이 계속 도는지 알려 줌 (원본 Form1_Resize 풍선 알림)
    void Application::OnHiddenToTray()
    {
        std::wstring message;
        if (m_initializedToolCount == TOOL_COUNT)
        {
            for (const Core::ToolManager& tool : m_tools)
            {
                const std::optional<std::wstring> status{ tool.GetBackgroundStatus() };
                if (!status.has_value()) continue;

                if (!message.empty()) message += LINE_BREAK;
                message += *status;
            }
        }
        if (message.empty()) message = TRAY_HIDDEN_DEFAULT_TEXT;

        m_window->ShowTrayBalloon(TRAY_HIDDEN_TITLE, message, Core::NoticeKind::NOTICE_INFO);
    }

    // 문제 보고: 로그 폴더를 열고 무엇을 첨부할지 안내
    void Application::OpenProblemReport()
    {
        Core::AppLogger::GetInstance().Info(std::format("문제 보고 열기 (버전 {})", Core::APPConstants::APP_VERSION));   // 보고 시점의 버전 기록
        const bool isOpened{ Core::AppLogger::OpenLogDirectory() };                                                     // 탐색기로 열기
        m_notifier->ShowMessage(std::wstring{ REPORT_TITLE }, std::wstring{ isOpened ? REPORT_OPENED_TEXT : REPORT_FAILED_TEXT },
            isOpened ? Core::NoticeKind::NOTICE_INFO : Core::NoticeKind::NOTICE_WARNING, nullptr);                       // 안내
    }

    void Application::InitializeTools()
    {
        for (Core::ToolManager& tool : m_tools)
        {
            tool.Initialize(*m_toolContext);
            ++m_initializedToolCount;
        }
        m_visionManager->Initialize(*m_toolContext);   // 화면 인식 (원정대 이름은 귀속재료 계산기가 먼저 불러 둠)
    }

    // 인게임 오버레이 준비: 탭 목록 넘기기 · 메뉴 버튼 글자 · 토스트를 게임 위에도
    void Application::InitializeOverlay()
    {
        OverlayManager& overlay{ *m_overlayManager };   // 소유한 오버레이
        try
        {
            std::vector<std::reference_wrapper<Core::ToolManager>> miniTools;                // 미니 탭으로 띄울 수 있는 탭 (설정 탭 제외)
            miniTools.reserve(OVERLAY_TOOL_COUNT);                                           // 한 번에 확보
            for (const std::size_t toolIndex : OVERLAY_TOOL_ORDER) miniTools.push_back(m_tools.at(toolIndex));   // 미니 탭 번호 순서대로
            overlay.Initialize(miniTools);   // 투명 창 · 렌더러 · 단축키 · 패널 (목록은 오버레이가 복사해 둠)
            overlay.SetOnRefreshHotkey([this] { m_calculatorManager->RequestRefresh(); });   // Ctrl+Shift+F5 = 시세 갱신 (게임 중에도)
        }
        catch (const std::exception& error)
        {
            Core::AppLogger::GetInstance().Error(std::format("오버레이 준비 실패: {}", error.what()));   // 오버레이 없이 계속 (메인 기능은 그대로)
            overlay.Shutdown();
            m_overlayButton->SetEnabled(false);
            return;
        }

        m_overlayButton->SetText(std::wstring{ overlay.IsEnabled() ? OVERLAY_ON_BUTTON_TEXT : OVERLAY_OFF_BUTTON_TEXT });   // 지금 상태
        overlay.SetOnEnabledChanged([this](bool isEnabled)
        {
            m_overlayButton->SetText(std::wstring{ isEnabled ? OVERLAY_ON_BUTTON_TEXT : OVERLAY_OFF_BUTTON_TEXT });   // 버튼 글자
            if (m_notifier) m_notifier->ShowToast(std::wstring{ isEnabled ? OVERLAY_ON_TOAST_TEXT : OVERLAY_OFF_TOAST_TEXT }, Core::NoticeKind::NOTICE_INFO);   // 안내
        });
        m_notifier->SetToastListener([this](const std::wstring& message, Core::NoticeKind kind)
        {
            return m_overlayManager->ShowToast(message, kind);   // 게임 위에 보이면 거기에도 띄움 (알림 층이 오버레이보다 먼저 해제됨)
        });
    }

    void Application::ShutdownTools()
    {
        // 기다리던 요청부터 끊음 (서버가 느려도 바로 종료, 이후로는 화면 갱신이 없어 끊긴 결과가 오류로 안내되지 않음)
        m_shutdownSource.request_stop();                     // 원격 설정 확인 · 업데이트 받기
        if (m_marketAPI) m_marketAPI->CancelRequests();      // 시세 · 캐릭터 조회

        m_overlayManager->Shutdown();   // 오버레이 먼저 (미니 모드가 탭 매니저를 그리고 있을 수 있음)
        m_visionManager->Shutdown();    // 화면 인식 감시 스레드 정리 (탭 매니저를 쓰므로 그보다 먼저)

        // 초기화한 역순으로 정리, 하나가 실패해도 나머지는 끝까지 저장하고 첫 예외만 다시 던짐
        std::exception_ptr firstError;
        while (m_initializedToolCount > 0)
        {
            --m_initializedToolCount;
            try
            {
                m_tools[m_initializedToolCount].get().Shutdown();
            }
            catch (...)
            {
                if (!firstError) firstError = std::current_exception();
            }
        }

        if (firstError) std::rethrow_exception(firstError);
    }

    void Application::SyncWindowTitle()
    {
        m_window->SetTitle(std::format(L"{}{}{}", BuildWindowTitle(), TITLE_SEPARATOR_TEXT, GetActiveTool().GetTabTitle()));   // "로스트아크 멀티툴 v1.6.0 - 탭"
    }

    void Application::OpenAPIKeyDialog(APIKeyDialogMode mode)
    {
        if (m_isAPIKeyDialogOpen) return;

        // 재입력이면 기존 키를 채워서 보여 줌 (원본과 같음)
        std::wstring currentKey;
        if (mode == APIKeyDialogMode::API_KEY_CHANGE)
        {
            try
            {
                if (const std::optional<std::string> savedKey{ m_keyStore->Load() }) currentKey = Core::TextEncoding::UTF8ToWide(*savedKey);
            }
            catch (const std::exception&)
            {
                currentKey.clear();   // 읽을 수 없으면 빈칸으로 새로 입력
            }
        }

        m_isAPIKeyDialogOpen = true;
        m_notifier->OpenDialog(std::make_unique<APIKeyDialog>(*m_window, *m_notifier, mode, std::move(currentKey),
            [this](const std::string& apiKey) { return SaveAPIKey(apiKey); },
            [this, mode]
        {
            m_isAPIKeyDialogOpen = false;
            if (mode == APIKeyDialogMode::API_KEY_FIRST_RUN) m_window->RequestClose();   // 처음 실행에서 [종료] → 프로그램 종료 (원본과 같음)
        }));
    }

    bool Application::SaveAPIKey(const std::string& apiKey)
    {
        try
        {
            m_keyStore->Save(apiKey);
        }
        catch (const std::exception& error)
        {
            m_notifier->ShowMessage(std::wstring{ KEY_SAVE_ERROR_TITLE }, std::wstring{ KEY_SAVE_ERROR_TEXT } + Core::TextTools::ToWideMessage(error.what()),
                Core::NoticeKind::NOTICE_ERROR, nullptr);
            return false;
        }

        m_marketAPI->SetAPIKey(apiKey);   // 이후 요청부터 새 키 사용 (세 툴 공용)
        m_hasAPIKey = true;
        m_isAPIKeyDialogOpen = false;
        m_notifier->ShowToast(std::wstring{ KEY_SAVED_TEXT }, Core::NoticeKind::NOTICE_SUCCESS);

        // 키 오류로 멈춘 자동 갱신 등을 툴마다 다시 시작할 수 있게 알림 (초기화가 끝난 툴만)
        for (std::size_t index{}; index < m_initializedToolCount; ++index) m_tools[index].get().OnAPIKeyChanged();
        return true;
    }

    void Application::Update(double deltaSeconds)
    {
        if (m_instance.TakeShowRequest()) m_window->RestoreWindow();   // 프로그램을 또 켬 → 트레이에 있어도 이 창을 앞으로

        // 원격 설정 확인 결과 · 30분 주기 확인 (대화상자를 열 수 있으므로 알림 층 갱신보다 먼저)
        if (m_configTask.IsReady()) FinishServerCheck();
        if (m_configTimer.Poll()) StartServerCheck(false);
        if (m_updateTask.IsReady()) FinishAutoUpdate();   // 자동 업데이트 받기 · 검증 결과

        // 조회 스레드가 신고한 API 형식 변경 → 응답마다 한 번만 알림
        if (const std::optional<std::wstring> formatNotice{ Core::APIFormatMonitor::TakePendingNotice() }; formatNotice.has_value())
            m_notifier->ShowToast(*formatNotice, Core::NoticeKind::NOTICE_WARNING);

        m_notifier->Update(deltaSeconds);   // 닫힌 대화상자 정리 → 모달 상태 확인보다 먼저
        SyncModalState();

        // 메뉴 선택 표시: 남은 거리의 일정 비율씩 다가감 (지수 감쇠 → 프레임 속도가 달라도 같은 빠르기)
        const auto activeIt{ std::ranges::find(m_visibleTools, m_activeIndex) };   // 보이는 목록에서 선택 도구 위치
        const float targetPosition{ activeIt == m_visibleTools.end() ? m_indicatorPosition : static_cast<float>(activeIt - m_visibleTools.begin()) };   // 숨었으면 그대로
        const float followRatio{ static_cast<float>(1.0 - std::exp(-INDICATOR_SMOOTHING * deltaSeconds)) };
        m_indicatorPosition += (targetPosition - m_indicatorPosition) * followRatio;
        if (std::abs(targetPosition - m_indicatorPosition) < INDICATOR_SNAP_DISTANCE) m_indicatorPosition = targetPosition;

        const float fadeStep{ static_cast<float>(deltaSeconds / CONTENT_FADE_SECONDS) };
        m_contentFade = std::max(NO_FADE, m_contentFade - fadeStep);

        m_headerHost.Update(deltaSeconds);

        // 인게임 오버레이: 게임 창 따라가기 · 패널 갱신, 안내(단축키 등록 실패 등)는 메인 창 토스트로
        m_overlayManager->Update(deltaSeconds);
        if (const std::optional<std::wstring> overlayNotice{ m_overlayManager->TakeNotice() }; overlayNotice.has_value())
            m_notifier->ShowToast(*overlayNotice, Core::NoticeKind::NOTICE_WARNING);

        // 모든 탭을 갱신, 점검 중이면 멈춤
        // 보고 있는 탭(메인 창 선택 탭 · 오버레이 미니 탭)은 Update(화면 + 백그라운드 작업),
        // 나머지 탭은 UpdateBackground(백그라운드 작업 결과 · 자동 갱신 · 알림만 → 다른 탭을 보거나 트레이에 숨어 있어도 진행)
        if (!m_isMaintenanceLocked)
        {
            const std::optional<std::size_t> miniToolIndex{ GetMiniToolIndex() };   // 오버레이 미니 모드로 보이는 탭 (없으면 nullopt)
            for (std::size_t index{}; index < TOOL_COUNT; ++index)                                       // 탭 순서대로
            {
                Core::ToolManager& tool{ m_tools[index].get() };                                         // 이 탭
                const bool isShown{ index == m_activeIndex || miniToolIndex == index };                  // 메인 창 · 오버레이 어디선가 보임
                if (isShown) tool.Update(deltaSeconds);                                                  // 화면까지 갱신
                else tool.UpdateBackground(deltaSeconds);                                                // 백그라운드 작업만
            }
        }
        m_visionManager->Update(deltaSeconds);   // 화면 인식 결과 반영 (현재 캐릭터, 오버레이는 점검 중에도 보이므로 멈추면 옛 캐릭터로 굳음)
        UpdateCursor();   // 대화상자가 닫히는 등 마우스를 움직이지 않아도 커서가 바뀔 수 있음
    }

    Core::ToolManager& Application::GetActiveTool() const noexcept
    {
        return m_tools[m_activeIndex].get();   // m_activeIndex는 SelectTool에서 TOOL_COUNT 미만만 허용
    }

    // 미니 탭 번호를 도구 번호로 바꿈 (설정 탭이 빠져 있어 뒤쪽 번호가 서로 다름)
    std::optional<std::size_t> Application::GetMiniToolIndex() const noexcept   // 미니 모드로 띄운 도구 번호 (안 띄웠으면 nullopt)
    {
        const std::optional<std::size_t> miniIndex{ m_overlayManager->GetMiniToolIndex() };   // 오버레이가 아는 미니 탭 번호
        if (!miniIndex.has_value() || *miniIndex >= OVERLAY_TOOL_ORDER.size()) return std::nullopt;   // 안 띄움 · 범위 밖
        return OVERLAY_TOOL_ORDER[*miniIndex];                                                // 도구 번호
    }

    // 메인 창에 그리고 입력을 넘길 탭 (오버레이 미니 모드로 띄운 탭이면 안내 탭 → 같은 탭을 두 창이 동시에 쓰지 않음)
    Core::ToolManager& Application::GetVisibleTool() const noexcept
    {
        if (GetMiniToolIndex() == m_activeIndex) return m_overlayPlaceholder;   // 오버레이에서 사용 중
        return GetActiveTool();                                                                              // 그대로
    }
}
