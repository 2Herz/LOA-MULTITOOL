module LostArkMultiTool.Views.FinderViewBase;

import std;                                       // 표준 라이브러리
import LostArkMultiTool.Core.Input;               // Core::InputEvent · Core::CursorShape
import LostArkMultiTool.Core.Renderer;            // Core::Renderer
import LostArkMultiTool.Views.UI.ControlHost;     // 부품 묶음

namespace LostArkMultiTool::Views
{
    FinderViewBase::FinderViewBase() = default;    // 부품 묶음만 준비 (부품은 파생 화면이 추가)

    FinderViewBase::~FinderViewBase() = default;   // 부품은 m_host가 정리

    // 부품 갱신
    void FinderViewBase::Update(double deltaSeconds)   // 부품 갱신
    {
        m_host.Update(deltaSeconds);   // 모든 부품에 경과 시간 전달
    }

    // 입력 전달
    bool FinderViewBase::HandleInput(const Core::InputEvent& event)   // 입력 전달 (처리했으면 true)
    {
        return m_host.HandleInput(event);   // 포커스 · 마우스 위치에 맞는 부품이 처리
    }

    // 커서 모양
    Core::CursorShape FinderViewBase::GetCursor() const noexcept   // 마우스를 올린 부품의 커서 모양
    {
        return m_host.GetCursor();   // 마우스를 올린 부품의 커서
    }

    // 입력을 넘길 때 포커스 내려놓기
    void FinderViewBase::SuspendFocus()   // 포커스 내려놓기
    {
        m_host.SuspendFocus();   // 조합 확정 · IME 끔
    }

    // 입력을 다시 받을 때 포커스 되살리기
    void FinderViewBase::RestoreFocus()   // 포커스 되살리기
    {
        m_host.RestoreFocus();   // 내려놓았던 부품으로 포커스 복귀
    }
}
