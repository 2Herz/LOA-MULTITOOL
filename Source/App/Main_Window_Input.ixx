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

    // 메인 창 마우스 메시지 처리: 이동 · 나감 · 버튼 · 휠 → 화면 코드용 입력 (누름 상태 · 마지막 좌표를 기억)
    class MouseMessageHandler final
    {
    public:
        // window: 메시지를 받은 창(HWND) · dpi: 지금 창 배율 · emit: 만든 입력을 받을 함수
        // 처리했으면 창 프로시저 반환값, 마우스 메시지가 아니면 값 없음 (기본 처리로 넘김)
        [[nodiscard]] std::optional<std::intptr_t> Handle(void* window, std::uint32_t message, std::uintptr_t wParam, std::intptr_t lParam,
            float dpi, const std::function<void(const Core::InputEvent&)>& emit);

    private:
        // 버튼 누름 · 뗌 보내기 (좌표도 기억)
        void EmitMouseButton(std::intptr_t lParam, float dpi, Core::MouseButton button, bool isPressed, int clickCount,
            const std::function<void(const Core::InputEvent&)>& emit);
        void TrackMouseLeave(void* window);   // 창 밖으로 나갈 때 알림 요청

        bool m_isTrackingMouse{};     // 나감 추적 중
        bool m_isLeftButtonDown{};    // 왼쪽 버튼 누름
        float m_lastMouseX{};         // 마지막 마우스 X (DIP)
        float m_lastMouseY{};         // 마지막 마우스 Y (DIP)
    };
}
