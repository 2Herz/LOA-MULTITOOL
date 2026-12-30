module;

#define NOMINMAX                  // min · max 매크로를 막음 (std::min · std::max와 충돌 방지)
#define WIN32_LEAN_AND_MEAN       // 잘 쓰지 않는 Windows 헤더는 빼고 읽음
#include <Windows.h>              // 가상 키 코드 (VK_*) · LOWORD · HIWORD

module LostArkMultiTool.Views.MainWindowInput;

import std;
import LostArkMultiTool.Core.Input;

namespace LostArkMultiTool::Views::MainWindowInput
{
    namespace
    {
        constexpr WPARAM FIRST_DIGIT_KEY{ '1' };                          // 숫자 키의 가상 키 코드 = 문자 코드
        constexpr WPARAM LAST_DIGIT_KEY{ '9' };                           // 마지막 숫자 키

        constexpr float DEFAULT_DPI{ 96.0f };            // 배율 100%일 때 DPI (DIP 기준)
        constexpr int SINGLE_CLICK_COUNT{ 1 };           // 한 번 누름
        constexpr int DOUBLE_CLICK_COUNT{ 2 };           // 두 번 누름
        constexpr float WHEEL_NOTCH{ static_cast<float>(WHEEL_DELTA) };   // 휠 한 칸 = 120

        // 픽셀 → DIP
        [[nodiscard]] float ToDIP(int pixels, float dpi) noexcept
        {
            return static_cast<float>(pixels) * DEFAULT_DPI / dpi;
        }
    }

    // 마우스 메시지의 lParam → 좌표 (보조 모니터에서는 음수일 수 있어 부호 있는 16비트로 읽음)
    // windowsx.h의 GET_X_LPARAM과 같은 계산: windowsx.h는 IsMinimized 같은 매크로를 정의해 멤버 함수 이름과 충돌하므로 쓰지 않음
    int GetMouseX(std::intptr_t lParam) noexcept
    {
        return static_cast<short>(LOWORD(lParam));                        // 아래 16비트 = x
    }

    int GetMouseY(std::intptr_t lParam) noexcept
    {
        return static_cast<short>(HIWORD(lParam));                        // 위 16비트 = y
    }

    // Windows 가상 키 → 화면 코드용 키 (쓰지 않는 키는 KEY_UNKNOWN → 보내지 않음)
    Core::Key TranslateKey(std::uintptr_t virtualKey) noexcept
    {
        switch (virtualKey)
        {
            case VK_TAB:    return Core::Key::KEY_TAB;
            case VK_RETURN: return Core::Key::KEY_ENTER;
            case VK_ESCAPE: return Core::Key::KEY_ESCAPE;
            case VK_BACK:   return Core::Key::KEY_BACKSPACE;
            case VK_DELETE: return Core::Key::KEY_DELETE;
            case VK_LEFT:   return Core::Key::KEY_LEFT;
            case VK_RIGHT:  return Core::Key::KEY_RIGHT;
            case VK_UP:     return Core::Key::KEY_UP;
            case VK_DOWN:   return Core::Key::KEY_DOWN;
            case VK_HOME:   return Core::Key::KEY_HOME;
            case VK_END:    return Core::Key::KEY_END;
            case VK_PRIOR:  return Core::Key::KEY_PAGE_UP;
            case VK_NEXT:   return Core::Key::KEY_PAGE_DOWN;
            case VK_SPACE:  return Core::Key::KEY_SPACE;
            case 'A':       return Core::Key::KEY_A;
            case 'C':       return Core::Key::KEY_C;
            case 'V':       return Core::Key::KEY_V;
            case 'X':       return Core::Key::KEY_X;
            case 'K':       return Core::Key::KEY_K;
            default:        break;
        }

        if (virtualKey >= FIRST_DIGIT_KEY && virtualKey <= LAST_DIGIT_KEY)
        {
            return static_cast<Core::Key>(std::to_underlying(Core::Key::KEY_1) + static_cast<int>(virtualKey - FIRST_DIGIT_KEY));
        }
        return Core::Key::KEY_UNKNOWN;
    }

    // ===== 마우스 메시지 처리 =====
    std::optional<std::intptr_t> MouseMessageHandler::Handle(void* window, std::uint32_t message, std::uintptr_t wParam, std::intptr_t lParam,
        float dpi, const std::function<void(const Core::InputEvent&)>& emit)
    {
        switch (message)
        {
            case WM_MOUSEMOVE:
                TrackMouseLeave(window);
                m_lastMouseX = ToDIP(GetMouseX(lParam), dpi);
                m_lastMouseY = ToDIP(GetMouseY(lParam), dpi);
                emit(Core::MouseMoveEvent{ m_lastMouseX, m_lastMouseY });
                return 0;

            case WM_MOUSELEAVE:
                m_isTrackingMouse = false;
                emit(Core::MouseLeaveEvent{});
                return 0;

            case WM_LBUTTONDOWN:
            case WM_LBUTTONDBLCLK:
                // 누른 채 창 밖으로 끌어도 뗄 때까지 메시지를 받도록 마우스를 붙잡음 (입력칸 드래그 선택 등)
                m_isLeftButtonDown = true;
                ::SetCapture(static_cast<HWND>(window));
                EmitMouseButton(lParam, dpi, Core::MouseButton::MOUSE_BUTTON_LEFT, true,
                    message == WM_LBUTTONDBLCLK ? DOUBLE_CLICK_COUNT : SINGLE_CLICK_COUNT, emit);
                return 0;

            case WM_LBUTTONUP:
                if (m_isLeftButtonDown)
                {
                    m_isLeftButtonDown = false;   // ReleaseCapture가 부르는 WM_CAPTURECHANGED에서 한 번 더 보내지 않게 먼저 내림
                    EmitMouseButton(lParam, dpi, Core::MouseButton::MOUSE_BUTTON_LEFT, false, SINGLE_CLICK_COUNT, emit);
                }
                ::ReleaseCapture();
                return 0;

            case WM_CAPTURECHANGED:
                // 누른 상태에서 다른 창이 마우스를 가져감 (Alt+Tab 등) → 누름 상태가 남지 않게 뗀 것으로 처리
                if (m_isLeftButtonDown && reinterpret_cast<HWND>(lParam) != window)
                {
                    m_isLeftButtonDown = false;
                    emit(Core::MouseButtonEvent{ m_lastMouseX, m_lastMouseY, Core::MouseButton::MOUSE_BUTTON_LEFT, false, SINGLE_CLICK_COUNT });
                }
                return 0;

            case WM_RBUTTONDOWN:
                EmitMouseButton(lParam, dpi, Core::MouseButton::MOUSE_BUTTON_RIGHT, true, SINGLE_CLICK_COUNT, emit);
                return 0;

            case WM_RBUTTONUP:
                EmitMouseButton(lParam, dpi, Core::MouseButton::MOUSE_BUTTON_RIGHT, false, SINGLE_CLICK_COUNT, emit);
                return 0;

            case WM_MOUSEWHEEL:
            {
                // 휠 메시지의 좌표는 화면 기준 → 창 안쪽 기준으로 바꿈
                POINT point{ GetMouseX(lParam), GetMouseY(lParam) };
                ::ScreenToClient(static_cast<HWND>(window), &point);
                const float notches{ static_cast<float>(GET_WHEEL_DELTA_WPARAM(wParam)) / WHEEL_NOTCH };
                emit(Core::MouseWheelEvent{ ToDIP(point.x, dpi), ToDIP(point.y, dpi), notches });
                return 0;
            }

            default:
                break;
        }
        return std::nullopt;   // 마우스 메시지가 아님 → 기본 처리로 넘김
    }

    void MouseMessageHandler::EmitMouseButton(std::intptr_t lParam, float dpi, Core::MouseButton button, bool isPressed, int clickCount,
        const std::function<void(const Core::InputEvent&)>& emit)
    {
        m_lastMouseX = ToDIP(GetMouseX(lParam), dpi);
        m_lastMouseY = ToDIP(GetMouseY(lParam), dpi);
        emit(Core::MouseButtonEvent{ m_lastMouseX, m_lastMouseY, button, isPressed, clickCount });
    }

    // 마우스가 창 밖으로 나갈 때 WM_MOUSELEAVE를 한 번 받도록 등록 (탭 · 버튼 강조 해제용)
    void MouseMessageHandler::TrackMouseLeave(void* window)
    {
        if (m_isTrackingMouse) return;

        TRACKMOUSEEVENT trackInfo{};
        trackInfo.cbSize = sizeof(TRACKMOUSEEVENT);
        trackInfo.dwFlags = TME_LEAVE;
        trackInfo.hwndTrack = static_cast<HWND>(window);
        m_isTrackingMouse = (::TrackMouseEvent(&trackInfo) != FALSE);
    }
}
