export module LostArkMultiTool.Views.Application;

import std;
import LostArkMultiTool.Core.APIKeyStore;
import LostArkMultiTool.Core.BackgroundTask;
import LostArkMultiTool.Core.Input;
import LostArkMultiTool.Core.IntervalTimer;
import LostArkMultiTool.Core.MarketAPI;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Core.ServerConfigChecker;
import LostArkMultiTool.Core.SingleInstance;   // 중복 실행 막기 (창 보이기 신호)
import LostArkMultiTool.Core.ToolContext;
import LostArkMultiTool.Core.ToolManager;
import LostArkMultiTool.Models.ServerConfig;
import LostArkMultiTool.Services.UpdateInstaller;
import LostArkMultiTool.Views.UI.TextBox;
import LostArkMultiTool.Views.OverlayPlaceholderTool;   // 오버레이에서 사용 중 안내 탭
import LostArkMultiTool.Views.APIKeyDialog;
import LostArkMultiTool.Views.DX11Renderer;
import LostArkMultiTool.Views.MainWindow;
import LostArkMultiTool.Views.UI.Button;
import LostArkMultiTool.Views.UI.ControlHost;
import LostArkMultiTool.Views.UI.Dialog;
import LostArkMultiTool.Views.UI.OverlayNotifier;
import LostArkMultiTool.Views.AccessoryFinderManager;     // 악세 검색기 탭 (소유)
import LostArkMultiTool.Views.ArkGemFinderManager;        // 젬 시세 검색기 탭 (소유)
import LostArkMultiTool.Views.CalculatorManager;          // 귀속재료 계산기 탭 (소유, 화면 인식에 원정대 목록 제공)
import LostArkMultiTool.Views.CombatSimulatorManager;    // 전투력 시뮬레이터 탭 (소유)
import LostArkMultiTool.Views.EngravingFinderManager;    // 유각 시세 검색기 탭 (소유)
import LostArkMultiTool.Views.FrontierRewardManager;     // 가디언 프론티어 보상 탭 (소유, 계산기 원정대 목록을 빌려 씀)
import LostArkMultiTool.Views.GemFinderManager;          // 보석 최저가 검색기 탭 (소유)
import LostArkMultiTool.Views.InfusionCalculatorManager; // 마력 주입 계산기 탭 (소유, 계산기 마력핵 시세를 빌려 씀)
import LostArkMultiTool.Views.OverlayManager;            // 인게임 오버레이 (소유)
import LostArkMultiTool.Views.OverlaySetupManager;       // 오버레이 · 인식 설정 탭 (소유)
import LostArkMultiTool.Views.RefineBookFinderManager;   // 강화책 검색기 탭 (소유)
import LostArkMultiTool.Views.RefineSimulatorManager;    // 재련 시뮬레이터 탭 (소유)
import LostArkMultiTool.Views.TrackerManager;            // 낙원력 트래커 탭 (소유, 오버레이에 낙원력 요약 제공)
import LostArkMultiTool.Views.VisionManager;             // 화면 인식 (소유)

export namespace LostArkMultiTool::Views
{
    // 프로그램 본체 (xmind의 Main)
    // 창 · 렌더러 · 공용 서비스(API 키 · API · 알림)와 탭 매니저 · 화면 인식 · 오버레이를 소유하고, 탭을 전환하며
    // 매 프레임 갱신 · 그리기 · 입력 나눠 주기를 맡김 (구현 클래스를 만드는 곳은 여기 한 곳 → 매니저는 인터페이스만 앎)
    class Application final : public WindowEventHandler
    {
    public:
        explicit Application(const Core::SingleInstance& instance);   // instance: 두 번째로 켠 프로그램이 보낸 신호를 받음 (이 객체보다 오래 살아야 함)
        ~Application() override;

        Application(const Application&) = delete;
        Application& operator=(const Application&) = delete;

        // 창을 띄우고 닫힐 때까지 실행 (반환값: 프로그램 종료 코드)
        [[nodiscard]] int Run(int showCommand);

        // ===== WindowEventHandler =====
        void OnResize(int pixelWidth, int pixelHeight) override;
        void OnDPIChanged(float dpi) override;
        void OnInput(const Core::InputEvent& event) override;
        void OnTrayCommand(TrayCommand command) override;
        void OnHiddenToTray() override;

    private:
        const Core::SingleInstance& m_instance;             // 중복 실행 막기 (main 소유)
        static constexpr std::size_t TOOL_COUNT{ 12 };   // 귀속재료 계산기 · 보석 최저가 검색기 · 낙원력 트래커 · 유각 시세 검색기 · 악세 검색기 · 강화책 검색기 · 젬 시세 검색기 · 전투력 시뮬레이터 · 재련 시뮬레이터 · 마력 주입 계산기 · 오버레이 · 인식 설정 · 가디언 프론티어 보상
        static constexpr std::size_t OVERLAY_TOOL_COUNT{ TOOL_COUNT - 1 };   // 오버레이 미니 탭으로 띄울 수 있는 탭 수 (설정 탭은 빼고)

        // 미니 탭 번호 → 도구 번호 (설정 탭 10번만 빠짐)
        // 미니 탭 번호는 OverlaySettings.json에 저장되므로 앞 번호는 바꾸지 않고 새 탭은 끝에 붙임
        static constexpr std::array<std::size_t, OVERLAY_TOOL_COUNT> OVERLAY_TOOL_ORDER{ 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 11 };   // 10번(설정)을 뺀 미니 탭 순서

        static constexpr std::size_t TOOL_GROUP_COUNT{ 4 };   // 왼쪽 메뉴 묶음 수 (시세 · 계산 · 내 원정대 · 게임 중)

        // 화면에 보이는 도구 순서 (값 = 도구 번호 = m_tools 순서, 같은 묶음끼리 이어져 있어야 함)
        // 도구 번호 · LastTool 저장값은 그대로 두고 왼쪽 메뉴 · 검색 결과 · Ctrl+Tab · Alt+↑/↓ 순서만 여기서 정함
        static constexpr std::array<std::size_t, TOOL_COUNT> TOOL_DISPLAY_ORDER{
            1, 3, 4, 5, 6,   // 시세: 보석 · 유각 · 주문서 · 강화책 · 젬
            7, 8, 9,         // 계산: 전투력 · 재련 · 마력 주입
            0, 2, 11,        // 내 원정대: 귀속재료 · 낙원력 · 프론티어
            10               // 게임 중: 오버레이
        };

        // 도구 하나의 메뉴 · 머리말 문구
        struct ToolMenuInfo
        {
            std::wstring_view m_icon;        // 메뉴 아이콘 (유니코드 기호)
            std::wstring_view m_menuName;    // 메뉴에 보이는 짧은 이름
            std::wstring_view m_pageTitle;   // 페이지 머리말 큰 제목
            std::wstring_view m_question;    // 제목 오른쪽 한 줄 질문
            std::size_t m_group{};           // 메뉴 묶음 번호 (0 ~ TOOL_GROUP_COUNT - 1)
        };

        // 마우스를 누른 곳 (뗄 때까지 같은 곳으로 입력을 보냄 → 탭 화면에서 끌다가 탭 막대로 넘어가도 끊기지 않음)
        enum class PointerOwner
        {
            POINTER_NONE,
            POINTER_HEADER,   // 왼쪽 메뉴 · 페이지 머리말
            POINTER_TOOL      // 탭 내용
        };

        // ===== 매니저 =====
        void InitializeTools();
        void InitializeOverlay();   // 인게임 오버레이 준비 (실패해도 메인 기능은 계속)
        void ShutdownTools();
        void SelectTool(std::size_t index);
        void SelectAdjacentTool(bool isNext);           // Alt+↑/↓: 보이는 도구 목록에서 위 · 아래로 이동
        void ApplyToolFilter();                         // 도구 검색어로 왼쪽 메뉴 목록 걸러냄
        void FocusToolSearch();                         // Ctrl+K: 도구 검색칸으로 포커스
        void LeaveToolSearch(bool isClearing);          // 검색칸에서 탭 화면으로 포커스 돌려줌
        [[nodiscard]] bool IsToolSearchFocused() const noexcept;
        void LoadLastTool();                            // 마지막으로 쓴 도구 불러오기 (실행 시)
        void SaveLastTool() const noexcept;             // 마지막으로 쓴 도구 저장 (도구를 바꿀 때)
        void SyncWindowTitle();                         // 제목 표시줄 = "로스트아크 멀티툴 v… - 탭 이름"

        // ===== 원격 설정 (점검 스위치 · 업데이트 · 공지) =====
        void StartServerCheck(bool isStartup);   // isStartup: 실행 직후 확인 (확인 대화상자 표시)
        void FinishServerCheck();
        void LockForMaintenance(const std::optional<std::string>& maintenanceMessage);
        void ShowStartupNotices(const Models::ServerConfig& config);
        void AskOpenDownloadPage(const std::wstring& message);           // 다운로드 페이지 열기 질문
        void StartAutoUpdate(const Services::UpdatePackage& package);    // zip 받기 · 검증 (백그라운드)
        void FinishAutoUpdate();                                         // 설치 스크립트 실행 후 종료 또는 실패 안내
        void OpenProblemReport();                                        // [문제 보고] 로그 폴더 열기

        // ===== API 키 =====
        void OpenAPIKeyDialog(APIKeyDialogMode mode);
        [[nodiscard]] bool SaveAPIKey(const std::string& apiKey);

        // ===== 입력 =====
        [[nodiscard]] bool HandleShortcut(const Core::KeyEvent& event);
        void RouteInput(const Core::InputEvent& event);
        void RouteMouseButton(const Core::InputEvent& event, const Core::MouseButtonEvent& button);
        void SyncModalState();
        void UpdateCursor();

        // ===== 프레임 =====
        void Update(double deltaSeconds);
        bool Render(bool isForced);                     // 화면이 바뀌었을 때만 그림 (그렸으면 true, isForced면 항상)
        void PaintFrame(Core::Renderer& renderer);      // 한 화면의 그리기 명령 (요약용 · 실제 그리기용으로 두 번 부름)
        void RenderSidebar(Core::Renderer& renderer);      // 왼쪽 메뉴 (로고 · 묶음별 도구 목록 · 아래 버튼 · API 상태와 버전)
        void RenderPageHeader(Core::Renderer& renderer);   // 탭 내용 위 머리말 (큰 제목 + 한 줄 질문)
        void LayoutHeader();       // 도구 검색칸 · 메뉴 아래 버튼 배치

        [[nodiscard]] static const ToolMenuInfo& GetToolMenuInfo(std::size_t index) noexcept;   // 도구 번호 → 메뉴 · 머리말 문구
        [[nodiscard]] bool IsGroupStart(std::size_t position) const noexcept;     // 보이는 목록에서 묶음의 첫 항목인지 (위에 묶음 이름이 붙음)
        [[nodiscard]] Core::RectF GetTabRect(std::size_t position) const noexcept;   // 왼쪽 메뉴에서 항목 하나의 영역 (보이는 순서 기준, 묶음 이름 자리 포함해 계산)
        [[nodiscard]] float GetIndicatorTop() const noexcept;                     // 미끄러지는 선택 표시의 위쪽 (m_indicatorPosition → 화면 위치)
        [[nodiscard]] Core::RectF GetContentRect() const noexcept;
        [[nodiscard]] Core::RectF GetScreenRect() const noexcept;
        [[nodiscard]] std::optional<std::size_t> FindTabAt(float x, float y) const noexcept;
        [[nodiscard]] bool IsInHeader(float x, float y) const noexcept;   // 왼쪽 메뉴 · 페이지 머리말 안인지 (탭 내용 밖)
        [[nodiscard]] Core::ToolManager& GetActiveTool() const noexcept;
        [[nodiscard]] std::optional<std::size_t> GetMiniToolIndex() const noexcept;   // 오버레이 미니 모드로 띄운 도구 번호 (m_tools 순서, 안 띄웠으면 nullopt)
        [[nodiscard]] Core::ToolManager& GetVisibleTool() const noexcept;   // 메인 창에 그릴 탭 (미니 모드로 띄운 탭이면 안내 탭)

        // ===== 소유 매니저 (예전 싱글톤 → Application이 소유하고 필요한 곳에 참조로 넘김) =====
        // 선언 순서 = 생성 순서, 해제는 반대 순서:
        //   ① 탭 매니저 11종 (마력 주입 계산기는 ①의 계산기 시세를, 프론티어 보상은 계산기 원정대를 읽음 → 계산기보다 뒤에 선언) → ② 화면 인식(①의 계산기 원정대를 읽음) → ③ 오버레이(②와 ①의 트래커를 읽음)
        //   → ④ 오버레이 · 인식 설정 탭(②③을 씀) → ⑤ 탭 목록(①④를 가리킴)
        // 쓰는 쪽이 쓰이는 쪽보다 늦게 생성되고 먼저 해제되므로 참조가 끊기지 않음
        // 창 · 렌더러 · 공용 서비스보다 앞에 선언 → 그것들이 모두 정리된 뒤 마지막에 해제 (Initialize · Shutdown 순서는 Run · ShutdownTools가 정함)
        std::unique_ptr<CalculatorManager> m_calculatorManager;              // 귀속재료 계산기
        std::unique_ptr<GemFinderManager> m_gemFinderManager;                // 보석 최저가 검색기
        std::unique_ptr<TrackerManager> m_trackerManager;                    // 낙원력 트래커
        std::unique_ptr<EngravingFinderManager> m_engravingFinderManager;    // 유각 시세 검색기
        std::unique_ptr<AccessoryFinderManager> m_accessoryFinderManager;    // 악세 검색기
        std::unique_ptr<RefineBookFinderManager> m_refineBookFinderManager;  // 강화책 검색기
        std::unique_ptr<ArkGemFinderManager> m_arkGemFinderManager;          // 젬 시세 검색기
        std::unique_ptr<CombatSimulatorManager> m_combatSimulatorManager;    // 전투력 시뮬레이터
        std::unique_ptr<RefineSimulatorManager> m_refineSimulatorManager;    // 재련 시뮬레이터
        std::unique_ptr<InfusionCalculatorManager> m_infusionCalculatorManager;   // 마력 주입 계산기 (계산기 마력핵 시세를 빌려 씀)
        std::unique_ptr<FrontierRewardManager> m_frontierRewardManager;      // 가디언 프론티어 보상 (계산기 원정대 목록을 빌려 씀)
        std::unique_ptr<VisionManager> m_visionManager;                      // 화면 인식 (계산기 원정대를 빌려 씀)
        std::unique_ptr<OverlayManager> m_overlayManager;                    // 인게임 오버레이 (화면 인식 · 트래커 요약을 읽음)
        std::unique_ptr<OverlaySetupManager> m_overlaySetupManager;          // 오버레이 · 인식 설정 탭 (화면 인식 · 오버레이를 씀)
        std::array<std::reference_wrapper<Core::ToolManager>, TOOL_COUNT> m_tools;   // 탭 순서 (매니저는 위 멤버가 소유)

        // 선언 순서 = 생성 순서, 해제는 반대 순서 (알림 · 렌더러가 창보다 먼저 해제됨)
        std::unique_ptr<MainWindow> m_window;
        std::unique_ptr<DX11Renderer> m_renderer;
        std::optional<Core::ImageData> m_logoImage;   // 메뉴 로고 (exe 프로그램 아이콘, 못 읽으면 글자 로고)
        std::unique_ptr<Core::APIKeyStore> m_keyStore;
        std::unique_ptr<Core::MarketAPI> m_marketAPI;
        std::unique_ptr<UI::OverlayNotifier> m_notifier;
        std::unique_ptr<Core::ToolContext> m_toolContext;   // 매니저에 빌려주는 공용 서비스 묶음 (주소가 바뀌지 않게 힙에)
        std::unique_ptr<Core::ServerConfigChecker> m_configChecker;
        std::stop_source m_shutdownSource;                  // 종료 신호 (원격 설정 확인 · 업데이트 받기를 바로 끊음)
        Core::BackgroundTask<std::optional<Models::ServerConfig>> m_configTask;   // m_configChecker보다 먼저 해제 (끝날 때까지 기다림)
        Core::IntervalTimer m_configTimer;                  // 실행 중 점검 스위치 확인 (30분)
        UI::Dialog* m_serverCheckDialog{};                  // 실행 직후 확인 대화상자 (m_notifier가 소유, 닫으면 비움)
        UI::ControlHost m_headerHost;                       // 왼쪽 메뉴의 검색칸 · 아래 버튼
        UI::Button* m_apiKeyButton{};                       // [API 키] 버튼 (m_headerHost가 소유)
        UI::Button* m_reportButton{};                       // [문제 보고] 버튼 (m_headerHost가 소유)
        UI::Button* m_overlayButton{};                      // [인게임 오버레이] 켜기 · 끄기 버튼 (m_headerHost가 소유)
        mutable OverlayPlaceholderTool m_overlayPlaceholder;   // 미니 모드로 띄운 탭 대신 메인 창에 그리는 안내 탭
        UI::TextBox* m_toolSearchBox{};                     // 왼쪽 메뉴 도구 검색칸 (m_headerHost가 소유)
        std::vector<std::size_t> m_visibleTools;            // 검색어에 맞는 도구 번호 (메뉴에 보이는 순서)
        Core::BackgroundTask<std::filesystem::path> m_updateTask;   // 자동 업데이트 받기 · 검증
        std::wstring m_downloadURL;                         // 업데이트 다운로드 페이지 (자동 업데이트 실패 때 안내)

        std::size_t m_activeIndex{};
        std::optional<std::size_t> m_hoverIndex;            // 마우스를 올린 탭
        std::size_t m_initializedToolCount{};               // Initialize가 끝난 매니저 수 (그만큼만 Shutdown)
        PointerOwner m_pointerOwner{ PointerOwner::POINTER_NONE };
        bool m_isPointerInHeader{};
        bool m_isModal{};                                   // 대화상자가 열려 있음 (탭 · 단축키 입력 막힘)
        bool m_hasAPIKey{};
        bool m_isAPIKeyDialogOpen{};                        // API 키 창이 두 번 열리지 않게
        bool m_isStartupCheck{};                            // 지금 진행 중인 원격 설정 확인이 실행 직후 확인인지
        bool m_isMaintenanceLocked{};                       // 점검 중 → 안내만 보여 주고 종료 (탭 화면 갱신 · 자동 갱신 멈춤)
        float m_indicatorPosition{};                        // 왼쪽 메뉴 선택 표시 위치 (보이는 순서 단위, 선택한 탭을 부드럽게 따라감)
        std::optional<std::uint64_t> m_frameSignature;      // 지금 창에 보이는 화면의 요약 값 (아직 안 그렸으면 nullopt)
        double m_sinceRenderSeconds{};                      // 마지막으로 그린 뒤 지난 시간
        float m_contentFade{};                              // 탭을 바꾼 직후 내용 영역을 덮는 배경색 투명도 (1 → 0)
    };
}