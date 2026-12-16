module LostArkMultiTool.Views.Application;

// Application 구현 중 입력 처리: 단축키 · 화면 틀/탭 내용으로 입력 나눠 주기 · 대화상자(모달) 상태 · 커서 모양
// (Application.cpp에서 옮김, 동작은 그대로)

import std;
import LostArkMultiTool.Core.Input;
import LostArkMultiTool.Core.ToolManager;
import LostArkMultiTool.Views.MainWindow;
import LostArkMultiTool.Views.UI.ControlHost;
import LostArkMultiTool.Views.UI.OverlayNotifier;

namespace LostArkMultiTool::Views
{
    namespace
    {
        // ===== 단축키 =====
        constexpr std::size_t NEXT_TAB_STEP{ 1 };
    }

    bool Application::HandleShortcut(const Core::KeyEvent& event)
    {
        // Alt+↑/↓: 도구 간 빠른 이동 (검색으로 걸러진 목록 안에서)
        if (event.m_isAltDown && (event.m_key == Core::Key::KEY_UP || event.m_key == Core::Key::KEY_DOWN))
        {
            SelectAdjacentTool(event.m_key == Core::Key::KEY_DOWN);   // 아래 = 다음
            return true;
        }

        // 검색칸에서 Esc = 검색어 초기화 후 탭 화면으로, ↓ = 탭 화면으로 (Enter는 검색칸이 처리)
        if (IsToolSearchFocused() && event.m_key == Core::Key::KEY_ESCAPE)
        {
            LeaveToolSearch(true);
            return true;
        }

        if (!event.m_isCtrlDown) return false;

        // Ctrl+K: 도구 검색칸으로 바로 포커스
        if (event.m_key == Core::Key::KEY_K)
        {
            FocusToolSearch();
            return true;
        }

        // Ctrl+Tab: 다음 탭, Ctrl+Shift+Tab: 이전 탭 (끝에서 처음으로 돌아감)
        if (event.m_key == Core::Key::KEY_TAB)
        {
            const std::size_t step{ event.m_isShiftDown ? TOOL_COUNT - NEXT_TAB_STEP : NEXT_TAB_STEP };
            SelectTool((m_activeIndex + step) % TOOL_COUNT);
            return true;
        }

        // Ctrl+1 ~ Ctrl+3: 해당 탭으로 바로 이동 (Ctrl+A · C · V · X는 입력칸으로 보냄)
        const int tabIndex{ std::to_underlying(event.m_key) - std::to_underlying(Core::Key::KEY_1) };
        if (tabIndex >= 0 && static_cast<std::size_t>(tabIndex) < TOOL_COUNT)
        {
            SelectTool(static_cast<std::size_t>(tabIndex));
            return true;
        }
        return false;
    }

    // 탭 막대(위) · 탭 내용(아래)으로 입력을 나눠 줌 (키보드 · 글자 입력은 탭 내용으로)
    void Application::RouteInput(const Core::InputEvent& event)
    {
        Core::ToolManager& tool{ GetVisibleTool() };

        std::visit(Core::Overloaded{
            [&](const Core::MouseMoveEvent& move)
            {
                m_isPointerInHeader = IsInHeader(move.m_x, move.m_y);   // 왼쪽 메뉴 · 위 막대 · 머리말 위인지

                // 누른 채 움직이면 누른 곳으로만 보냄
                if (m_pointerOwner == PointerOwner::POINTER_TOOL)
                {
                    static_cast<void>(tool.HandleInput(event));
                    return;
                }
                if (m_pointerOwner == PointerOwner::POINTER_HEADER)
                {
                    m_headerHost.HandleInput(event);
                    return;
                }

                m_hoverIndex = FindTabAt(move.m_x, move.m_y);
                m_headerHost.HandleInput(event);
                static_cast<void>(tool.HandleInput(m_isPointerInHeader ? Core::InputEvent{ Core::MouseLeaveEvent{} } : event));
            },
            [&](const Core::MouseLeaveEvent&)
            {
                m_isPointerInHeader = false;
                m_hoverIndex.reset();
                m_headerHost.HandleInput(event);
                static_cast<void>(tool.HandleInput(event));
            },
            [&](const Core::MouseButtonEvent& button) { RouteMouseButton(event, button); },
            [&](const Core::MouseWheelEvent& wheel)
            {
                if (IsInHeader(wheel.m_x, wheel.m_y)) m_headerHost.HandleInput(event);   // 화면 틀 위 휠은 틀로
                else static_cast<void>(tool.HandleInput(event));
            },
            [&](const auto&)
            {
                if (IsToolSearchFocused()) m_headerHost.HandleInput(event);   // 도구 검색칸 입력
                else static_cast<void>(tool.HandleInput(event));              // 키 · 글자 · 한글 조합
            }
            }, event);
    }

    void Application::RouteMouseButton(const Core::InputEvent& event, const Core::MouseButtonEvent& button)
    {
        Core::ToolManager& tool{ GetVisibleTool() };
        const bool isLeft{ button.m_button == Core::MouseButton::MOUSE_BUTTON_LEFT };

        if (button.m_isPressed)
        {
            const bool isHeader{ IsInHeader(button.m_x, button.m_y) };   // 화면 틀(메뉴 · 위 막대 · 머리말)을 눌렀는지
            if (isLeft) m_pointerOwner = isHeader ? PointerOwner::POINTER_HEADER : PointerOwner::POINTER_TOOL;

            if (!isHeader)
            {
                if (IsToolSearchFocused()) LeaveToolSearch(false);   // 검색칸에서 탭 화면으로
                static_cast<void>(tool.HandleInput(event));
                return;
            }

            if (const auto index{ FindTabAt(button.m_x, button.m_y) }; index.has_value() && isLeft) SelectTool(*index);
            m_headerHost.HandleInput(event);
            return;
        }

        // 뗄 때는 누른 곳으로 (누른 적이 없으면 마우스 위치 기준)
        PointerOwner owner{ isLeft ? m_pointerOwner : PointerOwner::POINTER_NONE };
        if (owner == PointerOwner::POINTER_NONE) owner = IsInHeader(button.m_x, button.m_y) ? PointerOwner::POINTER_HEADER : PointerOwner::POINTER_TOOL;   // 누른 적 없으면 위치로 판단
        if (isLeft) m_pointerOwner = PointerOwner::POINTER_NONE;

        if (owner == PointerOwner::POINTER_HEADER) m_headerHost.HandleInput(event);
        else static_cast<void>(tool.HandleInput(event));
    }

    // 대화상자가 열리고 닫힐 때 탭 화면의 입력 상태를 맞춤 (열리면 포커스 내려놓기, 닫히면 되돌리기)
    void Application::SyncModalState()
    {
        const bool isModal{ m_notifier->HasDialog() };
        if (isModal == m_isModal) return;

        m_isModal = isModal;
        m_pointerOwner = PointerOwner::POINTER_NONE;
        m_hoverIndex.reset();

        if (isModal)
        {
            m_headerHost.SuspendFocus();
            GetActiveTool().OnDeactivated();
        }
        else
        {
            GetActiveTool().OnActivated();
        }
    }

    // 마우스 위치 · 누른 곳에 맞는 커서 (글자 입력칸 = I자, 버튼 · 탭 = 손 모양)
    void Application::UpdateCursor()
    {
        Core::CursorShape shape{ Core::CursorShape::CURSOR_ARROW };
        if (m_isModal) shape = m_notifier->GetCursor();
        else if (m_pointerOwner == PointerOwner::POINTER_TOOL) shape = GetVisibleTool().GetCursor();
        else if (m_pointerOwner == PointerOwner::POINTER_HEADER) shape = m_headerHost.GetCursor();
        else if (m_isPointerInHeader) shape = m_hoverIndex.has_value() ? Core::CursorShape::CURSOR_HAND : m_headerHost.GetCursor();
        else shape = GetVisibleTool().GetCursor();

        m_window->SetCursor(shape);
    }
}
