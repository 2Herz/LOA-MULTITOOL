module LostArkMultiTool.Views.OverlayPanel;  // 인게임 오버레이 패널 기반 모듈 구현

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.Input;  // 입력 이벤트 가져오기
import LostArkMultiTool.Core.Renderer;  // 렌더러 가져오기
import LostArkMultiTool.Views.Theme;  // 색 · 글꼴 크기 가져오기

namespace LostArkMultiTool::Views  // 화면 네임스페이스 시작
{
    namespace  // 이 파일 전용 상수
    {
        constexpr float HEADER_HEIGHT{ 28.0f };          // 머리말 높이
        constexpr float MIN_ALPHA{ 0.1f };               // 요소 투명도 최소 (10%)
        constexpr float MAX_ALPHA{ 1.0f };               // 요소 투명도 최대 (100%, 그대로)
        constexpr float CORNER_RADIUS{ 10.0f };          // 카드 모서리
        constexpr float BORDER_WIDTH{ 1.0f };            // 테두리 두께
        constexpr float PADDING{ 10.0f };                // 안쪽 여백
        constexpr float CLOSE_SIZE{ 20.0f };             // 닫기 단추 크기
        constexpr float GRIP_SIZE{ 14.0f };              // 크기 조절 손잡이 크기
        constexpr float GRIP_LINE_GAP{ 4.0f };           // 손잡이 빗금 간격
        constexpr float MIN_PANEL_WIDTH{ 220.0f };       // 최소 가로
        constexpr float MIN_PANEL_HEIGHT{ 120.0f };      // 최소 세로
        constexpr float TITLE_FONT_SIZE{ 13.0f };        // 제목 글자 크기
        constexpr float CLOSE_FONT_SIZE{ 14.0f };        // × 글자 크기
        constexpr float CONTENT_TOP_GAP{ 2.0f };         // 머리말과 내용 사이
        constexpr float CONTENT_BOTTOM_GAP{ 8.0f };      // 내용과 카드 아래 사이
        constexpr float HOVER_BACK_ALPHA{ 0.25f };       // 마우스 올림 바탕 투명도
        constexpr float GRIP_ALPHA{ 0.7f };              // 손잡이 선 투명도
        constexpr int GRIP_LINE_COUNT{ 3 };              // 손잡이 빗금 수
        constexpr float HALF{ 0.5f };                    // 절반
        constexpr float GRIP_INSET{ 2.0f };              // 빗금을 모서리에서 띄우는 거리
        constexpr float SIDE_COUNT{ 2.0f };              // 왼쪽 · 오른쪽
        constexpr float MIN_FIT_SIZE{ 9.0f };            // 너비에 맞춰 줄일 때 글자 크기 하한
        constexpr float FIT_STEP{ 0.5f };                // 줄인 글자 크기 단위 (글꼴 캐시가 잘게 늘지 않게)
        constexpr float LABEL_FONT_SIZE{ 12.0f };        // 값 앞에 붙는 작은 이름 글자 크기
        constexpr float LABEL_GAP{ 5.0f };               // 이름과 값 사이
        constexpr float BASELINE_RATIO{ 0.42f };         // 세로 가운데에서 밑선까지 거리 ÷ 글자 크기 (맑은 고딕: 1.089 - 1.331 / 2)
        constexpr double MAX_RATIO{ 1.0 };               // 막대 비율 상한
        constexpr float METER_TRACK_ALPHA{ 0.9f };       // 빈 막대 불투명도
        constexpr std::wstring_view CLOSE_TEXT{ L"×" };  // 닫기 글자
        constexpr Core::TextStyle TITLE_STYLE{ TITLE_FONT_SIZE, Core::FontWeight::BOLD };   // 제목 글꼴
        constexpr Core::TextStyle CLOSE_STYLE{ CLOSE_FONT_SIZE, Core::FontWeight::BOLD, Core::TextAlign::CENTER };   // × 글꼴

        // 공개한 틀 크기와 실제 배치가 어긋나지 않는지 (기본 크기 계산이 FRAME_HEIGHT · SIDE_PADDING을 씀)
        static_assert(HEADER_HEIGHT + CONTENT_TOP_GAP + CONTENT_BOTTOM_GAP == OverlayPanel::FRAME_HEIGHT);   // 세로 틀
        static_assert(PADDING * SIDE_COUNT == OverlayPanel::SIDE_PADDING);                                   // 가로 틀

        // 사각형을 영역 안으로 끌어온 사본 (원본은 안 바꿈, 영역보다 크면 영역 크기로 줄임)
        [[nodiscard]] Core::RectF ClampRect(const Core::RectF& rect, const Core::RectF& area) noexcept
        {
            const float width = std::min(rect.GetWidth(), area.GetWidth());     // 영역보다 크면 줄임
            const float height = std::min(rect.GetHeight(), area.GetHeight());  // 영역보다 크면 줄임
            const float left = std::clamp(rect.m_left, area.m_left, std::max(area.m_left, area.m_right - width));    // 가로 위치
            const float top = std::clamp(rect.m_top, area.m_top, std::max(area.m_top, area.m_bottom - height));     // 세로 위치
            return Core::RectF{ left, top, left + width, top + height };        // 영역 안 사각형
        }

        // 끌어올 수 있는 영역인지 (가로 · 세로가 0보다 커야 함)
        [[nodiscard]] bool IsValidArea(const Core::RectF& area) noexcept
        {
            return area.GetWidth() > 0.0f && area.GetHeight() > 0.0f;         // 크기가 있음
        }
    }

    OverlayPanel::OverlayPanel(std::string id, std::wstring title, Core::SizeF defaultSize, bool isResizable)
        : m_id{ std::move(id) }                 // 이름
        , m_title{ std::move(title) }           // 제목
        , m_defaultSize{ defaultSize }          // 기본 크기
        , m_isResizable{ isResizable }          // 크기 조절
        , m_bounds{ 0.0f, 0.0f, defaultSize.m_width, defaultSize.m_height }   // 처음 그리는 위치 (매니저가 다시 정함)
        , m_userBounds{ m_bounds }                                            // 처음 사용자 위치 (그리는 위치와 같음)
    {
    }

    OverlayPanel::~OverlayPanel() = default;   // 기본 소멸

    const std::string& OverlayPanel::GetId() const noexcept { return m_id; }                  // 이름
    const Core::RectF& OverlayPanel::GetBounds() const noexcept { return m_bounds; }          // 그리는 위치 · 크기
    const Core::RectF& OverlayPanel::GetUserBounds() const noexcept { return m_userBounds; }  // 사용자 위치 · 크기 (저장용)

    void OverlayPanel::SetBounds(const Core::RectF& bounds) noexcept
    {
        m_userBounds = bounds;   // 사용자 위치 (불러오기 · 기본 배치 · 패널 자체 크기 맞춤)
        m_bounds = bounds;       // 그리는 위치도 같이 (다음 ClampInto에서 화면 안으로)
    }

    bool OverlayPanel::IsVisible() const noexcept { return m_isVisible; }                     // 보임
    void OverlayPanel::SetVisible(bool isVisible) noexcept { m_isVisible = isVisible; }       // 보이기 · 숨기기
    Core::SizeF OverlayPanel::GetDefaultSize() const noexcept { return m_defaultSize; }       // 기본 크기
    void OverlayPanel::Update(double) {}                                                       // 기본: 할 일 없음
    std::wstring OverlayPanel::GetTitleText() const { return m_title; }                       // 기본: 제목
    bool OverlayPanel::HandleContentInput(const Core::InputEvent&, const Core::RectF&) { return false; }   // 기본: 안 받음

    bool OverlayPanel::IsContentAvailable() const noexcept
    {
        return true;   // 기본: 늘 보여 줌
    }

    bool OverlayPanel::IsChanged() noexcept
    {
        return std::exchange(m_isChanged, false);   // 확인하면 초기화
    }

    void OverlayPanel::ClampInto(const Core::RectF& area) noexcept
    {
        if (!IsValidArea(area)) { m_bounds = m_userBounds; return; }           // 영역을 모르면 사용자 위치 그대로 그림
        m_clampArea = area;                                                     // 드래그 끝 처리에 쓸 영역 기억
        m_bounds = ClampRect(m_userBounds, area);                               // 그리는 위치만 영역 안으로 (사용자 위치는 그대로 → 창이 커지면 원래 자리로)
    }

    Core::RectF OverlayPanel::GetHeaderRect() const noexcept
    {
        return Core::RectF{ m_bounds.m_left, m_bounds.m_top, m_bounds.m_right, m_bounds.m_top + HEADER_HEIGHT };   // 위쪽 띠
    }

    Core::RectF OverlayPanel::GetCloseRect() const noexcept
    {
        const float top = m_bounds.m_top + (HEADER_HEIGHT - CLOSE_SIZE) * HALF;   // 세로 가운데
        return Core::RectF{ m_bounds.m_right - PADDING * HALF - CLOSE_SIZE, top, m_bounds.m_right - PADDING * HALF, top + CLOSE_SIZE };   // 오른쪽 끝
    }

    Core::RectF OverlayPanel::GetGripRect() const noexcept
    {
        return Core::RectF{ m_bounds.m_right - GRIP_SIZE, m_bounds.m_bottom - GRIP_SIZE, m_bounds.m_right, m_bounds.m_bottom };   // 오른쪽 아래
    }

    Core::RectF OverlayPanel::GetContentRect() const noexcept
    {
        return Core::RectF{ m_bounds.m_left + PADDING, m_bounds.m_top + HEADER_HEIGHT + CONTENT_TOP_GAP,   // 왼쪽 · 위
            m_bounds.m_right - PADDING, m_bounds.m_bottom - CONTENT_BOTTOM_GAP };   // 머리말 · 여백을 뺀 영역
    }

    const std::wstring& OverlayPanel::GetTitle() const noexcept
    {
        return m_title;   // 기본 제목
    }

    float OverlayPanel::GetAlpha() const noexcept
    {
        return m_alpha;   // 요소 투명도
    }

    void OverlayPanel::SetAlpha(float alpha) noexcept
    {
        m_alpha = std::clamp(alpha, MIN_ALPHA, MAX_ALPHA);   // 범위 제한
    }

    bool OverlayPanel::IsInteractive() const noexcept
    {
        return m_isInteractive;   // 조작 모드 여부
    }

    void OverlayPanel::SetHeight(float height) noexcept
    {
        const float panelHeight = FRAME_HEIGHT + height;                         // 내용 높이 + 머리말 + 여백
        m_userBounds.m_bottom = m_userBounds.m_top + panelHeight;                // 사용자 위치 높이 (저장 값도 내용에 맞춤)
        m_bounds.m_bottom = m_bounds.m_top + panelHeight;                        // 그리는 위치 높이 (다음 ClampInto 전까지 바로 반영)
    }

    float OverlayPanel::GetUserContentHeight() const noexcept   // 사용자가 정한 높이에서 내용 몫만
    {
        return m_userBounds.GetHeight() - FRAME_HEIGHT;   // 저장된 높이 - 틀
    }

    Core::TextStyle OverlayPanel::FitStyle(Core::Renderer& renderer, std::wstring_view text, Core::TextStyle style, float maxWidth)   // 자리보다 긴 글자의 크기를 줄인 모양
    {
        if (static_cast<float>(text.size()) * style.m_size <= maxWidth) return style;                 // 한 글자는 글자 크기보다 넓지 않음 → 재지 않아도 들어감 (배치를 더 만들지 않게)
        const float width = renderer.MeasureString(text, style, maxWidth).m_width;                    // 실제 너비 (같은 글자면 배치 캐시에서 꺼냄)
        if (width <= maxWidth || width <= 0.0f) return style;                                         // 그대로 들어감
        const float fitted = std::floor(style.m_size * maxWidth / width / FIT_STEP) * FIT_STEP;       // 너비 비율만큼 줄임 (반 단위로 내림)
        style.m_size = std::max(std::min(MIN_FIT_SIZE, style.m_size), fitted);                        // 하한
        return style;                                                                                 // 줄인 모양
    }

    void OverlayPanel::DrawMeter(Core::Renderer& renderer, const Core::RectF& track, double ratio, const Core::Color& color)   // 둥근 비율 막대 (빈 막대 위에 채운 부분)
    {
        const float radius = track.GetHeight() * HALF;                                                // 양 끝을 둥글게
        renderer.FillRoundedRect(track, radius, Core::WithAlpha(Theme::PANEL_BORDER_COLOR, METER_TRACK_ALPHA));   // 빈 막대
        const float width = track.GetWidth() * static_cast<float>(std::clamp(ratio, 0.0, MAX_RATIO)); // 채울 너비
        if (width <= 0.0f) return;                                                                    // 채울 게 없음
        renderer.FillRoundedRect(Core::RectF{ track.m_left, track.m_top, track.m_left + width, track.m_bottom }, std::min(radius, width * HALF), color);   // 채운 부분
    }

    Core::RectF OverlayPanel::AlignBaseline(const Core::RectF& rect, float largeSize, float smallSize) noexcept   // 큰 글자 옆 작은 글자의 밑선을 맞춘 자리
    {
        const float shift = (largeSize - smallSize) * BASELINE_RATIO;                                 // 세로 가운데 맞춤에서 밑선 차이
        return Core::RectF{ rect.m_left, rect.m_top + shift, rect.m_right, rect.m_bottom + shift };   // 그만큼 내림
    }

    void OverlayPanel::DrawLabelValue(Core::Renderer& renderer, const Core::RectF& rect, std::wstring_view label, std::wstring_view value,   // "작은 이름 + 굵은 값" 한 줄 (자리 · 이름 · 값)
        float valueSize, const Core::Color& valueColor, Core::TextAlign align)   // 값 크기 · 값 색 · 맞춤
    {
        Core::TextStyle labelStyle{ LABEL_FONT_SIZE };                                                // 이름
        Core::TextStyle valueStyle{ valueSize, Core::FontWeight::BOLD };                              // 값
        float labelWidth = renderer.MeasureString(label, labelStyle, rect.GetWidth()).m_width;        // 이름 너비
        float valueWidth = renderer.MeasureString(value, valueStyle, rect.GetWidth()).m_width;        // 값 너비
        const float room = rect.GetWidth() - LABEL_GAP;                                               // 글자가 쓸 수 있는 너비
        if (labelWidth + valueWidth > room && room > 0.0f)                                            // 넘치면 둘을 같은 비율로 줄임
        {
            const float scale = room / (labelWidth + valueWidth);                                     // 비율
            labelStyle.m_size = std::max(MIN_FIT_SIZE, std::floor(labelStyle.m_size * scale / FIT_STEP) * FIT_STEP);   // 이름 크기
            valueStyle.m_size = std::max(MIN_FIT_SIZE, std::floor(valueStyle.m_size * scale / FIT_STEP) * FIT_STEP);   // 값 크기
            labelWidth = renderer.MeasureString(label, labelStyle, rect.GetWidth()).m_width;          // 줄인 이름 너비
            valueWidth = renderer.MeasureString(value, valueStyle, rect.GetWidth()).m_width;          // 줄인 값 너비
        }
        const float total = labelWidth + LABEL_GAP + valueWidth;                                      // 전체 너비
        float left = rect.m_left;                                                                     // 왼쪽 맞춤
        if (align == Core::TextAlign::CENTER) left += (rect.GetWidth() - total) * HALF;               // 가운데 맞춤
        else if (align == Core::TextAlign::TRAILING) left = rect.m_right - total;                     // 오른쪽 맞춤
        const float valueLeft = left + labelWidth + LABEL_GAP;                                        // 값 자리
        renderer.DrawString(label, AlignBaseline(Core::RectF{ left, rect.m_top, valueLeft, rect.m_bottom }, valueStyle.m_size, labelStyle.m_size),   // 값과 밑선을 맞춘 이름 자리
            Theme::MUTED_TEXT_COLOR, labelStyle);                                                     // 이름 (흐리게)
        renderer.DrawString(value, Core::RectF{ valueLeft, rect.m_top, valueLeft + valueWidth + LABEL_GAP, rect.m_bottom }, valueColor, valueStyle);   // 값 (굵게, 반올림으로 끝이 잘리지 않게 여유)
    }

    void OverlayPanel::Render(Core::Renderer& renderer, float backOpacity, bool isInteractive)
    {
        m_isInteractive = isInteractive;                                                              // 내용 그리기에서 쓸 조작 모드
        const float alpha = isInteractive ? MAX_ALPHA : m_alpha;                                      // 조작 모드에서는 옮기기 쉽게 진하게
        std::optional<Core::OpacityScope> fade;                                                       // 요소 투명도 (100%면 레이어 없이)
        if (alpha < MAX_ALPHA) fade.emplace(renderer, alpha);                                         // 패널 전체를 반투명하게
        renderer.FillRoundedRect(m_bounds, CORNER_RADIUS, Core::WithAlpha(Theme::BACKGROUND_COLOR, backOpacity));                 // 반투명 카드 (진하기는 사용자 설정)
        if (isInteractive) renderer.DrawRoundedRect(m_bounds, CORNER_RADIUS, Theme::ACCENT_COLOR, BORDER_WIDTH);   // 테두리 (조작 모드에서만, 평소엔 게임 화면을 덜 가리게 없음)

        const Core::RectF header = GetHeaderRect();                                                   // 머리말
        if (isInteractive && m_isHoverHeader)                                                         // 끌 수 있는 곳 표시
            renderer.FillRoundedRect(header, CORNER_RADIUS, Core::WithAlpha(Theme::ACCENT_COLOR, HOVER_BACK_ALPHA * HALF));
        const Core::RectF titleRect{ header.m_left + PADDING, header.m_top, header.m_right - PADDING - CLOSE_SIZE, header.m_bottom };   // 제목 자리 (닫기 단추 앞까지)
        const std::wstring title = GetTitleText();                                                    // 제목
        renderer.DrawString(title, titleRect, isInteractive ? Theme::ACCENT_COLOR : Theme::MUTED_TEXT_COLOR, FitStyle(renderer, title, TITLE_STYLE, titleRect.GetWidth()));   // 제목 (평소엔 흐리게 → 숫자가 먼저 보이게)

        if (isInteractive)                                                                            // 조작 모드에서만 닫기 · 손잡이
        {
            const Core::RectF close = GetCloseRect();                                                 // 닫기 단추
            if (m_isHoverClose) renderer.FillRoundedRect(close, CORNER_RADIUS * HALF, Core::WithAlpha(Theme::NOTICE_ERROR_COLOR, HOVER_BACK_ALPHA));
            renderer.DrawString(CLOSE_TEXT, close, Theme::TEXT_COLOR, CLOSE_STYLE);                  // ×
            if (m_isResizable)                                                                        // 크기 조절 빗금
            {
                for (int line = 1; line <= GRIP_LINE_COUNT; ++line)                                   // 빗금마다
                {
                    const float offset = GRIP_LINE_GAP * static_cast<float>(line);                    // 모서리에서 거리
                    renderer.DrawLine(m_bounds.m_right - offset, m_bounds.m_bottom - GRIP_INSET, m_bounds.m_right - GRIP_INSET, m_bounds.m_bottom - offset,
                        Core::WithAlpha(Theme::MUTED_TEXT_COLOR, GRIP_ALPHA), BORDER_WIDTH);          // 빗금
                }
            }
        }

        const Core::RectF content = GetContentRect();                                                 // 내용 영역
        renderer.PushClip(content);                                                                   // 내용이 카드 밖으로 안 나가게
        RenderContent(renderer, content);                                                             // 파생 패널 내용
        renderer.PopClip();                                                                           // 자르기 끝
    }

    bool OverlayPanel::HandleInput(const Core::InputEvent& event, bool isInteractive)
    {
        if (!isInteractive) return false;                                                             // 평소엔 클릭 통과 (입력 없음)

        if (const auto* move = std::get_if<Core::MouseMoveEvent>(&event))                             // 마우스 이동
        {
            if (m_isDragging)                                                                         // 머리말 끌기
            {
                const float width = m_bounds.GetWidth();                                              // 가로 유지
                const float height = m_bounds.GetHeight();                                            // 세로 유지
                m_bounds = Core::RectF{ move->m_x - m_dragOffset.m_x, move->m_y - m_dragOffset.m_y,
                    move->m_x - m_dragOffset.m_x + width, move->m_y - m_dragOffset.m_y + height };    // 새 위치 (보이는 자리 기준)
                m_userBounds = m_bounds;                                                              // 사용자가 직접 옮김 → 사용자 위치 갱신
                m_isMoved = true;                                                                     // 실제로 움직임
                return true;                                                                          // 처리함
            }
            if (m_isResizing)                                                                         // 크기 조절
            {
                m_bounds.m_right = std::max(move->m_x, m_bounds.m_left + MIN_PANEL_WIDTH);            // 새 가로 (보이는 자리 기준)
                m_bounds.m_bottom = std::max(move->m_y, m_bounds.m_top + MIN_PANEL_HEIGHT);           // 새 세로
                m_userBounds = m_bounds;                                                              // 사용자가 직접 크기 조절 → 사용자 위치 갱신
                m_isMoved = true;                                                                     // 실제로 움직임
                return true;                                                                          // 처리함
            }
            m_isHoverClose = GetCloseRect().Contains(move->m_x, move->m_y);                           // 닫기 위
            m_isHoverHeader = !m_isHoverClose && GetHeaderRect().Contains(move->m_x, move->m_y);      // 머리말 위
        }
        else if (const auto* button = std::get_if<Core::MouseButtonEvent>(&event))                    // 마우스 버튼
        {
            const bool isLeft = button->m_button == Core::MouseButton::MOUSE_BUTTON_LEFT;             // 왼쪽 버튼
            if (isLeft && !button->m_isPressed && (m_isDragging || m_isResizing))                     // 끌기 · 조절 끝
            {
                m_isDragging = false;                                                                 // 끌기 끝
                m_isResizing = false;                                                                 // 조절 끝
                if (std::exchange(m_isMoved, false) && IsValidArea(m_clampArea))                      // 움직였고 영역을 알면
                {
                    m_userBounds = ClampRect(m_userBounds, m_clampArea);                              // 화면 밖에 놓았으면 끌어온 자리를 새 사용자 위치로
                    m_bounds = m_userBounds;                                                          // 그리는 위치도 같이
                }
                m_isChanged = true;                                                                   // 저장 신호
                return true;                                                                          // 처리함
            }
            if (isLeft && button->m_isPressed && m_bounds.Contains(button->m_x, button->m_y))         // 패널 안 누름
            {
                if (GetCloseRect().Contains(button->m_x, button->m_y))                                // 닫기
                {
                    m_isVisible = false;                                                              // 숨기기
                    m_isChanged = true;                                                               // 저장 신호
                    return true;                                                                      // 처리함
                }
                if (m_isResizable && GetGripRect().Contains(button->m_x, button->m_y))                // 손잡이
                {
                    m_isResizing = true;                                                              // 조절 시작
                    m_isMoved = false;                                                                // 아직 안 움직임
                    return true;                                                                      // 처리함
                }
                if (GetHeaderRect().Contains(button->m_x, button->m_y))                               // 머리말
                {
                    m_isDragging = true;                                                              // 끌기 시작
                    m_isMoved = false;                                                                // 아직 안 움직임
                    m_dragOffset = Core::PointF{ button->m_x - m_bounds.m_left, button->m_y - m_bounds.m_top };   // 잡은 위치
                    return true;                                                                      // 처리함
                }
            }
        }

        if (HandleContentInput(event, GetContentRect())) return true;                                 // 내용이 처리
        if (const auto* button = std::get_if<Core::MouseButtonEvent>(&event)) return m_bounds.Contains(button->m_x, button->m_y);   // 패널 안 클릭은 삼킴
        if (const auto* wheel = std::get_if<Core::MouseWheelEvent>(&event)) return m_bounds.Contains(wheel->m_x, wheel->m_y);      // 패널 안 휠도 삼킴
        return false;                                                                                 // 처리 안 함
    }

    Core::CursorShape OverlayPanel::GetCursor() const noexcept
    {
        return (m_isHoverClose || m_isHoverHeader || m_isDragging) ? Core::CursorShape::CURSOR_HAND : Core::CursorShape::CURSOR_ARROW;   // 누를 · 끌 곳은 손
    }
}
