module LostArkMultiTool.Views.FinderViewBase;

import std;                                       // 표준 라이브러리
import LostArkMultiTool.Core.Input;               // Core::InputEvent · Core::CursorShape
import LostArkMultiTool.Core.Renderer;            // Core::Renderer
import LostArkMultiTool.Views.PageLayout;         // 내용 영역 여백
import LostArkMultiTool.Views.Theme;              // 스크롤 막대 색
import LostArkMultiTool.Views.UI.ControlHost;     // 부품 묶음

namespace LostArkMultiTool::Views
{
    namespace
    {
        // ===== 세로 스크롤 (DIP, 마력 주입 계산기와 같은 값) =====
        constexpr float OPEN_AREA_HEIGHT{ 20000.0f };        // 스크롤하는 내용이 쓸 수 있는 넉넉한 높이
        constexpr float SCROLL_PER_NOTCH{ 96.0f };           // 휠 한 칸에 움직이는 높이
        constexpr float SCROLL_THUMB_WIDTH{ 4.0f };          // 스크롤 막대 너비
        constexpr float SCROLL_THUMB_MARGIN{ 4.0f };         // 스크롤 막대 여백
        constexpr float SCROLL_THUMB_MIN_HEIGHT{ 32.0f };    // 스크롤 막대 최소 높이
        constexpr float HALF{ 0.5f };                        // 막대 모서리 = 너비의 절반
        constexpr float BOTH_SIDES{ 2.0f };                  // 위아래 여백
    }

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
        if (m_host.HandleInput(event)) return true;                        // 포커스 · 마우스 위치에 맞는 부품이 먼저 처리 (표 · 펼친 목록의 휠 포함)
        const auto* wheel{ std::get_if<Core::MouseWheelEvent>(&event) };   // 남은 휠은 화면 스크롤
        if (wheel == nullptr || m_maxScroll <= 0.0f) return false;         // 휠이 아니거나 다 보임 (스크롤을 안 쓰는 화면 포함)
        m_scrollOffset = std::clamp(m_scrollOffset - wheel->m_notches * SCROLL_PER_NOTCH, 0.0f, m_maxScroll);   // 위로 굴리면 위쪽
        InvalidateLayout();                                                // 새 위치로 다시 배치
        return true;                                                       // 휠을 처리함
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

    // 다음 Render에서 다시 배치
    void FinderViewBase::InvalidateLayout() noexcept
    {
        m_hasPageLayout = false;   // 배치가 오래됨
    }

    // 배치 + 스크롤 범위 맞추기 (내용이 짧아져 스크롤이 끝을 넘었으면 끝으로 당겨 한 번 더)
    void FinderViewBase::LayoutPage(const Core::RectF& contentArea)
    {
        if (m_hasPageLayout && m_pageArea == contentArea) return;   // 크기 · 내용이 같으면 그대로
        m_pageArea = contentArea;                                   // 배치 영역 기억
        m_hasPageLayout = true;                                     // 배치함

        const Core::RectF page{ PageLayout::GetPageArea(contentArea) };   // 좌우 · 아래 여백을 뺀 영역
        const float viewHeight{ page.m_bottom - page.m_top };             // 한 화면 높이
        const auto place{ [this, &page, viewHeight]                       // 지금 스크롤 위치로 배치 → 내용 전체 높이
        {
            const float top{ page.m_top - m_scrollOffset };                                                  // 스크롤한 만큼 위로
            return PlacePage(Core::RectF{ page.m_left, top, page.m_right, top + OPEN_AREA_HEIGHT }, viewHeight) - top;   // 스크롤과 무관한 높이
        } };

        m_maxScroll = std::max(0.0f, place() - viewHeight);   // 내릴 수 있는 높이
        if (m_scrollOffset <= m_maxScroll) return;            // 범위 안
        m_scrollOffset = m_maxScroll;                         // 끝으로 당김
        static_cast<void>(place());                           // 당긴 위치로 다시 배치 (높이는 같음)
    }

    // 스크롤을 쓰지 않는 화면의 기본값 (놓을 것 없음)
    float FinderViewBase::PlacePage(Core::RectF area, [[maybe_unused]] float viewHeight)
    {
        return area.m_top;   // 내용 높이 0
    }

    // 화면 오른쪽 얇은 스크롤 막대
    void FinderViewBase::RenderScrollThumb(Core::Renderer& renderer) const
    {
        if (m_maxScroll <= 0.0f) return;   // 다 보임
        const float viewHeight{ m_pageArea.m_bottom - m_pageArea.m_top };                                     // 화면 높이
        const float trackHeight{ std::max(0.0f, viewHeight - SCROLL_THUMB_MARGIN * BOTH_SIDES) };             // 막대가 움직이는 높이
        const float thumbHeight{ std::min(trackHeight, std::max(SCROLL_THUMB_MIN_HEIGHT, trackHeight * viewHeight / (viewHeight + m_maxScroll))) };   // 보이는 비율만큼
        const float thumbTop{ m_pageArea.m_top + SCROLL_THUMB_MARGIN + (trackHeight - thumbHeight) * m_scrollOffset / m_maxScroll };   // 막대 위
        const float thumbRight{ m_pageArea.m_right - SCROLL_THUMB_MARGIN };                                   // 막대 오른쪽
        renderer.FillRoundedRect(Core::RectF{ thumbRight - SCROLL_THUMB_WIDTH, thumbTop, thumbRight, thumbTop + thumbHeight },   // 막대 자리
            SCROLL_THUMB_WIDTH * HALF, Theme::MUTED_TEXT_COLOR);                                              // 표 스크롤 막대와 같은 색
    }
}
