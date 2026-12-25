export module LostArkMultiTool.Views.MainWindowIcon;

import std;
import LostArkMultiTool.Core.Renderer;

// 메인 창 프로그램 아이콘 (Main_Window.cpp에서 옮김, 동작은 그대로)
// exe에 넣은 아이콘(큰 · 작은)을 꺼내 창 · 트레이에 쓰고, 없으면 Windows 기본 프로그램 아이콘
// 아이콘 핸들은 void*(HICON)로 들고 있음 → Windows 타입은 구현 파일 안에만 둠
export namespace LostArkMultiTool::Views
{
    class MainWindowIcon final
    {
    public:
        MainWindowIcon() noexcept;
        ~MainWindowIcon();   // exe에서 꺼낸 아이콘은 직접 해제 (시스템 공용 아이콘은 해제하지 않음)

        MainWindowIcon(const MainWindowIcon&) = delete;
        MainWindowIcon& operator=(const MainWindowIcon&) = delete;

        // exe에 넣은 아이콘(리소스)을 꺼냄, 없으면 Windows 기본 프로그램 아이콘 (원본 APPIcon과 같은 순서)
        void Load();

        [[nodiscard]] void* GetLarge() const noexcept;   // 창 제목줄 · 작업 표시줄 아이콘 (HICON)
        [[nodiscard]] void* GetSmall() const noexcept;   // 트레이 · 제목줄 작은 아이콘 (HICON)

        // exe에 넣은 프로그램 아이콘 → BGRA 그림 (미리 곱한 알파, 메뉴 로고용, 못 읽으면 nullopt)
        [[nodiscard]] static std::optional<Core::ImageData> LoadProgramImage(int pixelSize);

    private:
        // 아이콘 하나 놓기 (직접 꺼낸 것만 해제) → 빈 상태로
        static void Release(void*& icon, bool& isOwned) noexcept;

        // 아이콘 하나 바꾸기 (전에 있던 것은 놓고 새 것을 받음)
        static void Assign(void*& icon, bool& isOwned, void* newIcon, bool isNewOwned) noexcept;

        void* m_largeIcon{};       // 창 제목줄 · 작업 표시줄
        bool m_isLargeOwned{};     // 직접 해제해야 하는지 (exe에서 꺼낸 아이콘)
        void* m_smallIcon{};       // 트레이 · 제목줄 작은 아이콘
        bool m_isSmallOwned{};     // 직접 해제해야 하는지 (exe에서 꺼낸 아이콘)
    };
}
