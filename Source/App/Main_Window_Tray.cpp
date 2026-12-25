module;

#define NOMINMAX                  // min · max 매크로를 막음 (std::min · std::max와 충돌 방지)
#define WIN32_LEAN_AND_MEAN       // 잘 쓰지 않는 Windows 헤더는 빼고 읽음
#include <Windows.h>              // 팝업 메뉴 · 커서 위치 · 창 메시지
#include <shellapi.h>             // Shell_NotifyIconW (트레이 아이콘)

#pragma comment(lib, "shell32.lib")   // Shell_NotifyIconW

module LostArkMultiTool.Views.MainWindowTray;

import std;
import LostArkMultiTool.Core.Notifier;
import LostArkMultiTool.Views.MainWindow;

namespace LostArkMultiTool::Views
{
    namespace
    {
        // ===== 트레이 =====
        constexpr UINT TRAY_ICON_ID{ 1 };
        constexpr UINT_PTR TRAY_MENU_OPEN{ 1 };                           // 트레이 메뉴 항목 번호 (0은 "아무것도 안 고름")
        constexpr UINT_PTR TRAY_MENU_CHANGE_API_KEY{ 2 };
        constexpr UINT_PTR TRAY_MENU_EXIT{ 3 };
        constexpr const wchar_t* TRAY_MENU_OPEN_TEXT{ L"열기" };
        constexpr const wchar_t* TRAY_MENU_CHANGE_API_KEY_TEXT{ L"API 키 변경" };
        constexpr const wchar_t* TRAY_MENU_EXIT_TEXT{ L"종료" };

        // 고정 크기 Windows 문자 배열에 복사 (넘치면 잘라서 끝에 0 → 경계 검사)
        template <std::size_t Size>
        void CopyToFixedText(wchar_t(&destination)[Size], std::wstring_view source) noexcept
        {
            const std::size_t length{ std::min(source.size(), Size - 1) };
            std::ranges::copy(source.substr(0, length), destination);
            destination[length] = L'\0';
        }

        // 알림 종류 → 트레이 풍선 아이콘
        DWORD ToBalloonIcon(Core::NoticeKind kind) noexcept
        {
            switch (kind)
            {
                case Core::NoticeKind::NOTICE_WARNING: return NIIF_WARNING;
                case Core::NoticeKind::NOTICE_ERROR:   return NIIF_ERROR;
                default:                               return NIIF_INFO;
            }
        }

        // 팝업 메뉴 (트레이 메뉴, 범위를 벗어나면 자동 해제)
        class PopupMenu
        {
        public:
            PopupMenu() noexcept
                : m_menu{ ::CreatePopupMenu() }
            {}

            ~PopupMenu()
            {
                if (m_menu != nullptr) ::DestroyMenu(m_menu);
            }

            PopupMenu(const PopupMenu&) = delete;
            PopupMenu& operator=(const PopupMenu&) = delete;

            [[nodiscard]] HMENU Get() const noexcept
            {
                return m_menu;
            }

        private:
            HMENU m_menu{};
        };
    }

    void MainWindowTray::Add(void* window, void* icon, std::uint32_t callbackMessage)
    {
        if (window == nullptr) return;

        NOTIFYICONDATAW trayData{};
        trayData.cbSize = sizeof(NOTIFYICONDATAW);
        trayData.hWnd = static_cast<HWND>(window);           // 알림을 받을 메인 창
        trayData.uID = TRAY_ICON_ID;
        trayData.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
        trayData.uCallbackMessage = callbackMessage;         // 트레이 아이콘 마우스 알림 메시지
        trayData.hIcon = static_cast<HICON>(icon);           // 작은 프로그램 아이콘
        CopyToFixedText(trayData.szTip, m_tooltip);
        m_isAdded = (::Shell_NotifyIconW(NIM_ADD, &trayData) != FALSE);
    }

    void MainWindowTray::Remove(void* window) noexcept
    {
        if (!m_isAdded || window == nullptr) return;

        NOTIFYICONDATAW trayData{};
        trayData.cbSize = sizeof(NOTIFYICONDATAW);
        trayData.hWnd = static_cast<HWND>(window);           // 등록할 때 쓴 메인 창
        trayData.uID = TRAY_ICON_ID;
        ::Shell_NotifyIconW(NIM_DELETE, &trayData);
        m_isAdded = false;
    }

    void MainWindowTray::MarkRemoved() noexcept
    {
        m_isAdded = false;   // 탐색기가 다시 시작돼 아이콘이 사라짐
    }

    bool MainWindowTray::IsAdded() const noexcept
    {
        return m_isAdded;    // 등록 여부
    }

    void MainWindowTray::ShowBalloon(void* window, std::wstring_view title, std::wstring_view message, Core::NoticeKind kind)
    {
        if (!m_isAdded) return;

        NOTIFYICONDATAW trayData{};
        trayData.cbSize = sizeof(NOTIFYICONDATAW);
        trayData.hWnd = static_cast<HWND>(window);           // 등록할 때 쓴 메인 창
        trayData.uID = TRAY_ICON_ID;
        trayData.uFlags = NIF_INFO;
        trayData.dwInfoFlags = ToBalloonIcon(kind);
        CopyToFixedText(trayData.szInfoTitle, title);
        CopyToFixedText(trayData.szInfo, message);
        ::Shell_NotifyIconW(NIM_MODIFY, &trayData);
    }

    void MainWindowTray::SetTooltip(void* window, std::wstring_view text)
    {
        if (text == m_tooltip) return;   // 같은 글자면 다시 보내지 않음 (매번 갱신되는 자산 표시)
        m_tooltip = text;
        if (!m_isAdded) return;

        NOTIFYICONDATAW trayData{};
        trayData.cbSize = sizeof(NOTIFYICONDATAW);
        trayData.hWnd = static_cast<HWND>(window);           // 등록할 때 쓴 메인 창
        trayData.uID = TRAY_ICON_ID;
        trayData.uFlags = NIF_TIP;
        CopyToFixedText(trayData.szTip, m_tooltip);
        ::Shell_NotifyIconW(NIM_MODIFY, &trayData);
    }

    std::optional<TrayCommand> MainWindowTray::ShowMenu(void* window)
    {
        const PopupMenu menu;
        if (menu.Get() == nullptr) return std::nullopt;

        ::AppendMenuW(menu.Get(), MF_STRING, TRAY_MENU_OPEN, TRAY_MENU_OPEN_TEXT);
        ::AppendMenuW(menu.Get(), MF_STRING, TRAY_MENU_CHANGE_API_KEY, TRAY_MENU_CHANGE_API_KEY_TEXT);
        ::AppendMenuW(menu.Get(), MF_SEPARATOR, 0, nullptr);
        ::AppendMenuW(menu.Get(), MF_STRING, TRAY_MENU_EXIT, TRAY_MENU_EXIT_TEXT);

        POINT cursor{};
        ::GetCursorPos(&cursor);

        // 메뉴 밖을 누르면 닫히도록 창을 앞으로 가져온 뒤 띄움 (트레이 메뉴의 정해진 순서)
        const HWND handle{ static_cast<HWND>(window) };     // 메인 창
        ::SetForegroundWindow(handle);
        const auto selected{ static_cast<UINT_PTR>(::TrackPopupMenu(menu.Get(), TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON,
            cursor.x, cursor.y, 0, handle, nullptr)) };
        ::PostMessageW(handle, WM_NULL, 0, 0);

        switch (selected)
        {
            case TRAY_MENU_OPEN:
                return TrayCommand::TRAY_OPEN;

            case TRAY_MENU_CHANGE_API_KEY:
                return TrayCommand::TRAY_CHANGE_API_KEY;

            case TRAY_MENU_EXIT:
                return TrayCommand::TRAY_EXIT;

            default:
                return std::nullopt;   // 메뉴 밖을 눌러 닫음
        }
    }
}
