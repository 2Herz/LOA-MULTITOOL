export module LostArkMultiTool.Views.FinderManagerBase;

import std;                                       // std::optional · std::wstring
import LostArkMultiTool.Core.Input;               // Core::InputEvent · Core::CursorShape
import LostArkMultiTool.Core.Renderer;            // Core::Renderer · Core::RectF
import LostArkMultiTool.Core.ToolContext;         // 공용 서비스 묶음
import LostArkMultiTool.Core.ToolManager;         // 탭 매니저 인터페이스
import LostArkMultiTool.Views.FinderViewBase;     // 검색기 화면 공통 바탕

export namespace LostArkMultiTool::Views
{
    // 시세 검색기 5종 매니저의 공통 바탕 (템플릿 메서드 패턴)
    // 탭 활성 · 그리기 · 입력 · 커서는 파생 매니저가 알려 주는 화면(GetFinderView)으로 그대로 넘기고,
    // API 키 오류 안내 · 같은 자동 갱신 오류 반복 방지처럼 5종이 똑같이 하던 안내를 맡음
    // Application은 지금처럼 ToolManager로만 다루므로 공개 인터페이스는 바뀌지 않음
    class FinderManagerBase : public Core::ToolManager
    {
    public:
        ~FinderManagerBase() override;

        void OnActivated() override;     // 화면 포커스 되살리기 (필요하면 파생 매니저가 다시 구현)
        void OnDeactivated() override;   // 화면 포커스 내려놓기

        void Render(Core::Renderer& renderer, const Core::RectF& contentArea) override;   // 화면 그리기

        [[nodiscard]] bool HandleInput(const Core::InputEvent& event) override;   // 화면 입력
        [[nodiscard]] Core::CursorShape GetCursor() const noexcept override;      // 화면 커서 (화면이 없으면 화살표)

    protected:
        FinderManagerBase();   // 파생 매니저만 만들 수 있게

        [[nodiscard]] virtual FinderViewBase* GetFinderView() const noexcept = 0;   // 파생 매니저의 화면 (Initialize 전 · Shutdown 뒤에는 nullptr)

        void HandleAPIKeyError(const std::string& message);                          // API 키 오류(401): 창이 보이면 재입력 질문, 숨어 있으면 풍선 알림
        void ShowAutoError(std::wstring_view title, const std::wstring& message);    // 자동 갱신 오류는 내용이 바뀌었을 때만 알림

        Core::ToolContext* m_context{};                // Application이 소유 (Initialize ~ Shutdown 동안만 유효)
        std::optional<std::wstring> m_lastAutoError;   // 같은 자동 갱신 오류 알림을 반복해서 띄우지 않기 위함
    };
}
