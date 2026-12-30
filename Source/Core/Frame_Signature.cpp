module LostArkMultiTool.Core.FrameSignature;

import std;
import LostArkMultiTool.Core.Renderer;

namespace LostArkMultiTool::Core
{
    namespace
    {
        // 64비트 섞기 상수 (splitmix64: 입력이 조금만 달라도 결과가 크게 달라짐)
        constexpr std::uint64_t INITIAL_VALUE{ 0x9E3779B97F4A7C15ULL };      // 시작 값 (황금비)
        constexpr std::uint64_t MIX_MULTIPLIER_FIRST{ 0xBF58476D1CE4E5B9ULL };    // 첫 번째 곱
        constexpr std::uint64_t MIX_MULTIPLIER_SECOND{ 0x94D049BB133111EBULL };   // 두 번째 곱
        constexpr int MIX_SHIFT_FIRST{ 30 };    // 첫 번째 밀기
        constexpr int MIX_SHIFT_SECOND{ 27 };   // 두 번째 밀기
        constexpr int MIX_SHIFT_THIRD{ 31 };    // 세 번째 밀기
    }

    FrameSignature::FrameSignature(Renderer& measurer) noexcept
        : m_measurer{ measurer }   // 크기 재기용
        , m_value{ INITIAL_VALUE } // 시작 값
    {}

    std::uint64_t FrameSignature::GetValue() const noexcept
    {
        return m_value;   // 요약 값
    }

    float FrameSignature::GetWidth() const noexcept
    {
        return m_measurer.GetWidth();   // 실제 화면 너비
    }

    float FrameSignature::GetHeight() const noexcept
    {
        return m_measurer.GetHeight();   // 실제 화면 높이
    }

    void FrameSignature::Clear(const Color& color)
    {
        Mix(DrawCommand::CLEAR);   // 명령 종류
        Mix(color);   // 색
    }

    void FrameSignature::FillRect(const RectF& rect, const Color& color)
    {
        Mix(DrawCommand::FILL_RECT);   // 명령 종류
        Mix(rect);   // 위치
        Mix(color);   // 색
    }

    void FrameSignature::DrawRect(const RectF& rect, const Color& color, float strokeWidth)
    {
        Mix(DrawCommand::DRAW_RECT);   // 명령 종류
        Mix(rect);   // 위치
        Mix(color);   // 색
        Mix(strokeWidth);   // 선 굵기
    }

    void FrameSignature::FillRoundedRect(const RectF& rect, float radius, const Color& color)
    {
        Mix(DrawCommand::FILL_ROUNDED_RECT);   // 명령 종류
        Mix(rect);   // 위치
        Mix(radius);   // 모서리
        Mix(color);   // 색
    }

    void FrameSignature::DrawRoundedRect(const RectF& rect, float radius, const Color& color, float strokeWidth)
    {
        Mix(DrawCommand::DRAW_ROUNDED_RECT);   // 명령 종류
        Mix(rect);   // 위치
        Mix(radius);   // 모서리
        Mix(color);   // 색
        Mix(strokeWidth);   // 선 굵기
    }

    void FrameSignature::DrawLine(float startX, float startY, float endX, float endY, const Color& color, float strokeWidth)
    {
        Mix(DrawCommand::DRAW_LINE);   // 명령 종류
        Mix(PointF{ startX, startY });   // 시작점
        Mix(PointF{ endX, endY });   // 끝점
        Mix(color);   // 색
        Mix(strokeWidth);   // 선 굵기
    }

    void FrameSignature::DrawDashedLine(float startX, float startY, float endX, float endY, const Color& color, float strokeWidth)
    {
        Mix(DrawCommand::DRAW_DASHED_LINE);   // 명령 종류
        Mix(PointF{ startX, startY });   // 시작점
        Mix(PointF{ endX, endY });   // 끝점
        Mix(color);   // 색
        Mix(strokeWidth);   // 선 굵기
    }

    void FrameSignature::FillEllipse(const PointF& center, float radiusX, float radiusY, const Color& color)
    {
        Mix(DrawCommand::FILL_ELLIPSE);   // 명령 종류
        Mix(center);   // 가운데
        Mix(PointF{ radiusX, radiusY });   // 반지름
        Mix(color);   // 색
    }

    void FrameSignature::DrawEllipse(const PointF& center, float radiusX, float radiusY, const Color& color, float strokeWidth)
    {
        Mix(DrawCommand::DRAW_ELLIPSE);   // 명령 종류
        Mix(center);   // 가운데
        Mix(PointF{ radiusX, radiusY });   // 반지름
        Mix(color);   // 색
        Mix(strokeWidth);   // 선 굵기
    }

    void FrameSignature::DrawCurve(const PointF& start, std::span<const BezierSegment> segments, const Color& color, float strokeWidth)
    {
        Mix(DrawCommand::DRAW_CURVE);   // 명령 종류
        Mix(start);   // 시작점
        Mix(segments);   // 곡선 구간
        Mix(color);   // 색
        Mix(strokeWidth);   // 선 굵기
    }

    void FrameSignature::FillCurveArea(const PointF& start, std::span<const BezierSegment> segments, float baselineY, float gradientTop,
        const Color& topColor, const Color& bottomColor)
    {
        Mix(DrawCommand::FILL_CURVE_AREA);   // 명령 종류
        Mix(start);   // 시작점
        Mix(segments);   // 곡선 구간
        Mix(baselineY);   // 기준선
        Mix(gradientTop);   // 그라데이션 위
        Mix(topColor);   // 위 색
        Mix(bottomColor);   // 아래 색
    }

    void FrameSignature::DrawString(std::wstring_view text, const RectF& rect, const Color& color, const TextStyle& style)
    {
        Mix(DrawCommand::DRAW_STRING);   // 명령 종류
        Mix(text);   // 글자
        Mix(rect);   // 위치
        Mix(color);   // 색
        Mix(style);   // 글자 모양
    }

    SizeF FrameSignature::MeasureString(std::wstring_view text, const TextStyle& style, float maxWidth)
    {
        return m_measurer.MeasureString(text, style, maxWidth);   // 실제 렌더러가 잼 (같은 글자는 배치 캐시에서)
    }

    std::vector<float> FrameSignature::MeasureCaretPositions(std::wstring_view text, const TextStyle& style)
    {
        return m_measurer.MeasureCaretPositions(text, style);   // 실제 렌더러가 잼
    }

    void FrameSignature::DrawImage(const ImageData& image, const RectF& rect, float opacity)
    {
        Mix(DrawCommand::DRAW_IMAGE);   // 명령 종류
        Mix(static_cast<std::uint64_t>(std::bit_cast<std::uintptr_t>(&image)));   // 어느 그림인지
        Mix(image.m_version);   // 그림 내용 버전
        Mix(static_cast<std::uint64_t>(image.m_width));   // 그림 가로
        Mix(static_cast<std::uint64_t>(image.m_height));   // 그림 세로
        Mix(rect);   // 위치
        Mix(opacity);   // 투명도
    }

    void FrameSignature::PushClip(const RectF& rect)
    {
        Mix(DrawCommand::PUSH_CLIP);   // 명령 종류
        Mix(rect);   // 위치
    }

    void FrameSignature::PopClip()
    {
        Mix(DrawCommand::POP_CLIP);   // 명령 종류
    }

    void FrameSignature::PushOpacity(float opacity)
    {
        Mix(DrawCommand::PUSH_OPACITY);   // 명령 종류
        Mix(opacity);   // 투명도
    }

    void FrameSignature::PopOpacity()
    {
        Mix(DrawCommand::POP_OPACITY);   // 명령 종류
    }

    void FrameSignature::Mix(std::uint64_t value) noexcept
    {
        std::uint64_t mixed{ m_value + INITIAL_VALUE + value };                     // 앞 값과 합침 → 순서가 달라도 다른 값
        mixed = (mixed ^ (mixed >> MIX_SHIFT_FIRST)) * MIX_MULTIPLIER_FIRST;        // 첫 번째 섞기
        mixed = (mixed ^ (mixed >> MIX_SHIFT_SECOND)) * MIX_MULTIPLIER_SECOND;      // 두 번째 섞기
        m_value = mixed ^ (mixed >> MIX_SHIFT_THIRD);                               // 마무리
    }

    void FrameSignature::Mix(DrawCommand command) noexcept
    {
        Mix(std::to_underlying(command));   // 종류 번호
    }

    void FrameSignature::Mix(float value) noexcept
    {
        Mix(static_cast<std::uint64_t>(std::bit_cast<std::uint32_t>(value)));   // 비트 그대로 (반올림 없음)
    }

    void FrameSignature::Mix(const Color& color) noexcept
    {
        Mix(color.m_red);     // 빨강
        Mix(color.m_green);   // 초록
        Mix(color.m_blue);    // 파랑
        Mix(color.m_alpha);   // 불투명도
    }

    void FrameSignature::Mix(const RectF& rect) noexcept
    {
        Mix(rect.m_left);     // 왼쪽
        Mix(rect.m_top);      // 위
        Mix(rect.m_right);    // 오른쪽
        Mix(rect.m_bottom);   // 아래
    }

    void FrameSignature::Mix(const PointF& point) noexcept
    {
        Mix(point.m_x);   // 가로
        Mix(point.m_y);   // 세로
    }

    void FrameSignature::Mix(std::span<const BezierSegment> segments) noexcept
    {
        Mix(static_cast<std::uint64_t>(segments.size()));   // 구간 수
        for (const BezierSegment& segment : segments)       // 구간마다
        {
            Mix(segment.m_control1);   // 첫 조절점
            Mix(segment.m_control2);   // 둘째 조절점
            Mix(segment.m_end);        // 끝점
        }
    }

    void FrameSignature::Mix(std::wstring_view text) noexcept
    {
        Mix(static_cast<std::uint64_t>(text.size()));   // 글자 수 (앞뒤 글자가 이어져도 구분되게)
        for (const wchar_t character : text) Mix(static_cast<std::uint64_t>(character));   // 글자마다
    }

    void FrameSignature::Mix(const TextStyle& style) noexcept
    {
        Mix(style.m_size);   // 크기
        Mix(static_cast<std::uint64_t>(std::to_underlying(style.m_weight)));          // 굵기
        Mix(static_cast<std::uint64_t>(std::to_underlying(style.m_align)));           // 가로 정렬
        Mix(static_cast<std::uint64_t>(std::to_underlying(style.m_verticalAlign)));   // 세로 정렬
        Mix(static_cast<std::uint64_t>(std::to_underlying(style.m_wrap)));            // 줄바꿈
    }
}
