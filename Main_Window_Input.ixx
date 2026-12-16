export module LostArkMultiTool.Views.MainWindowInput;

import std;
import LostArkMultiTool.Core.Input;

// 메인 창 메시지 값 → 화면 코드용 입력 값 변환 (Main_Window.cpp에서 옮김, 동작은 그대로)
// Windows 타입(WPARAM · LPARAM)은 구현 파일 안에만 두고, 여기서는 같은 크기의 정수형으로 받음
export namespace LostArkMultiTool::Views::MainWindowInput
{
    // Windows 가상 키 → 화면 코드용 키 (쓰지 않는 키는 KEY_UNKNOWN → 보내지 않음)
    [[nodiscard]] Core::Key TranslateKey(std::uintptr_t virtualKey) noexcept;

    // 마우스 메시지의 lParam → x 좌표 (보조 모니터에서는 음수일 수 있어 부호 있는 16비트로 읽음)
    [[nodiscard]] int GetMouseX(std::intptr_t lParam) noexcept;

    // 마우스 메시지의 lParam → y 좌표 (보조 모니터에서는 음수일 수 있어 부호 있는 16비트로 읽음)
    [[nodiscard]] int GetMouseY(std::intptr_t lParam) noexcept;
}
