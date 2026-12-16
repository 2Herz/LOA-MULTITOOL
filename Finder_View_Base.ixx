export module LostArkMultiTool.Views.FinderViewBase;

import std;                                       // 표준 라이브러리
import LostArkMultiTool.Core.Input;               // Core::InputEvent · Core::CursorShape
import LostArkMultiTool.Core.Renderer;            // Core::Renderer · Core::RectF
import LostArkMultiTool.Views.UI.ControlHost;     // 부품 묶음 (포커스 · 입력 · 그리기)

export namespace LostArkMultiTool::Views
{
    // 시세 검색기 5종 화면의 공통 바탕 (템플릿 메서드 패턴)
    // 부품 묶음(m_host)을 가지고 프레임 갱신 · 입력 · 커서 · 포커스를 그대로 넘겨 줌
    // 화면마다 다른 그리기(Render)와 배치만 파생 화면이 구현함
    class FinderViewBase
    {
    public:
        virtual ~FinderViewBase();   // 파생 화면을 기반 포인터로 지워도 안전하게

        FinderViewBase(const FinderViewBase&) = delete;              // 부품 참조를 들고 있어 복사 금지
        FinderViewBase& operator=(const FinderViewBase&) = delete;   // 대입도 금지

        // ===== 프레임 =====
        void Update(double deltaSeconds);                                                      // 부품 갱신 (깜빡임 · 애니메이션)
        virtual void Render(Core::Renderer& renderer, const Core::RectF& contentArea) = 0;      // 화면마다 다른 그리기
        [[nodiscard]] bool HandleInput(const Core::InputEvent& event);                          // 처리했으면 true
        [[nodiscard]] Core::CursorShape GetCursor() const noexcept;                             // 마우스를 올린 부품에 맞는 커서
        void SuspendFocus();   // 다른 탭 · 대화상자로 입력을 넘길 때 (조합 확정 · IME 끔)
        void RestoreFocus();   // 다시 입력을 받을 때

    protected:
        FinderViewBase();   // 파생 화면만 만들 수 있게

        UI::ControlHost m_host;   // 부품 묶음 (파생 화면이 생성자 초기화 목록에서 Emplace → 추가 순서 = Tab 이동 순서)
    };
}
