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
}
