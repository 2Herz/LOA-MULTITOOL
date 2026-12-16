export module LostArkMultiTool.Views.MainWindowTray;

import std;
import LostArkMultiTool.Core.Notifier;
import LostArkMultiTool.Views.MainWindow;   // TrayCommand (트레이 메뉴에서 고른 항목)

// 메인 창 트레이 아이콘: 등록 · 해제 · 풍선 알림 · 마우스 올림 글자 · 오른쪽 클릭 메뉴 (Main_Window.cpp에서 옮김, 동작은 그대로)
// 창 · 아이콘 핸들은 void*(HWND · HICON)로 받음 → Windows 타입은 구현 파일 안에만 둠
export namespace LostArkMultiTool::Views
{
    class MainWindowTray final
    {
    public:
        // 트레이 아이콘 등록 (창이 없으면 건너뜀, callbackMessage: 아이콘 마우스 알림을 받을 창 메시지)
        void Add(void* window, void* icon, std::uint32_t callbackMessage);

        // 트레이 아이콘 해제 (종료 후 트레이에 유령 아이콘이 남지 않게)
        void Remove(void* window) noexcept;

        // 탐색기가 다시 시작돼 아이콘이 사라짐 → 등록 안 된 상태로 표시 (다시 Add 해야 함)
        void MarkRemoved() noexcept;

        [[nodiscard]] bool IsAdded() const noexcept;   // 트레이 아이콘이 등록돼 있는지

        // 트레이 풍선 알림 (아이콘이 없으면 건너뜀)
        void ShowBalloon(void* window, std::wstring_view title, std::wstring_view message, Core::NoticeKind kind);

        // 마우스를 올렸을 때 글자 (같은 글자면 다시 보내지 않음, 아이콘이 없으면 기억만 해 두고 등록할 때 사용)
        void SetTooltip(void* window, std::wstring_view text);

        // 오른쪽 클릭 메뉴를 띄우고 고른 항목을 돌려줌 (메뉴 밖을 눌러 닫거나 메뉴를 만들지 못하면 nullopt)
        [[nodiscard]] std::optional<TrayCommand> ShowMenu(void* window);

    private:
        bool m_isAdded{};          // 트레이 아이콘이 등록돼 있는지
        std::wstring m_tooltip;    // 탐색기가 다시 시작돼도 같은 글자로 다시 등록
    };
}
