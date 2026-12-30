export module LostArkMultiTool.Core.FrameSignature;

import std;
import LostArkMultiTool.Core.Renderer;

// 화면 내용을 숫자 하나로 요약 (지난 프레임과 같으면 다시 그릴 필요가 없음을 알아냄)
// 실제로 그리지 않고 그리기 명령의 종류 · 위치 · 색 · 글자를 차례로 섞기만 함 → 화면 코드는 바뀐 곳을 따로 알릴 필요가 없음
export namespace LostArkMultiTool::Core
{
    class FrameSignature final : public Renderer
    {
    public:
        // measurer: 화면 크기 · 글자 크기를 대신 재 줄 실제 렌더러 (이 객체보다 오래 살아야 함)
        explicit FrameSignature(Renderer& measurer) noexcept;

        [[nodiscard]] std::uint64_t GetValue() const noexcept;   // 지금까지 받은 그리기 명령의 요약 값

        // ===== Renderer (크기 재기는 실제 렌더러에 맡기고, 그리기는 요약만) =====
        [[nodiscard]] float GetWidth() const noexcept override;
        [[nodiscard]] float GetHeight() const noexcept override;
        void Clear(const Color& color) override;
        void FillRect(const RectF& rect, const Color& color) override;
        void DrawRect(const RectF& rect, const Color& color, float strokeWidth) override;
        void FillRoundedRect(const RectF& rect, float radius, const Color& color) override;
        void DrawRoundedRect(const RectF& rect, float radius, const Color& color, float strokeWidth) override;
        void DrawLine(float startX, float startY, float endX, float endY, const Color& color, float strokeWidth) override;
        void DrawDashedLine(float startX, float startY, float endX, float endY, const Color& color, float strokeWidth) override;
        void FillEllipse(const PointF& center, float radiusX, float radiusY, const Color& color) override;
        void DrawEllipse(const PointF& center, float radiusX, float radiusY, const Color& color, float strokeWidth) override;
        void DrawCurve(const PointF& start, std::span<const BezierSegment> segments, const Color& color, float strokeWidth) override;
        void FillCurveArea(const PointF& start, std::span<const BezierSegment> segments, float baselineY, float gradientTop,
            const Color& topColor, const Color& bottomColor) override;
        void DrawString(std::wstring_view text, const RectF& rect, const Color& color, const TextStyle& style) override;
        [[nodiscard]] SizeF MeasureString(std::wstring_view text, const TextStyle& style, float maxWidth) override;
        [[nodiscard]] std::vector<float> MeasureCaretPositions(std::wstring_view text, const TextStyle& style) override;
        void DrawImage(const ImageData& image, const RectF& rect, float opacity) override;
        void PushClip(const RectF& rect) override;
        void PopClip() override;
        void PushOpacity(float opacity) override;
        void PopOpacity() override;

    private:
        // 그리기 명령 종류 (같은 좌표라도 명령이 다르면 다른 값이 되게)
        enum class DrawCommand : std::uint64_t
        {
            CLEAR = 1,
            FILL_RECT,
            DRAW_RECT,
            FILL_ROUNDED_RECT,
            DRAW_ROUNDED_RECT,
            DRAW_LINE,
            DRAW_DASHED_LINE,
            FILL_ELLIPSE,
            DRAW_ELLIPSE,
            DRAW_CURVE,
            FILL_CURVE_AREA,
            DRAW_STRING,
            DRAW_IMAGE,
            PUSH_CLIP,
            POP_CLIP,
            PUSH_OPACITY,
            POP_OPACITY
        };

        void Mix(std::uint64_t value) noexcept;                    // 정수 하나 섞기
        void Mix(DrawCommand command) noexcept;                    // 명령 종류
        void Mix(float value) noexcept;                            // 실수 (비트 그대로)
        void Mix(const Color& color) noexcept;                     // 색
        void Mix(const RectF& rect) noexcept;                      // 사각형
        void Mix(const PointF& point) noexcept;                    // 점
        void Mix(std::span<const BezierSegment> segments) noexcept;   // 곡선 구간들
        void Mix(std::wstring_view text) noexcept;                 // 글자
        void Mix(const TextStyle& style) noexcept;                 // 글자 모양

        Renderer& m_measurer;       // 크기 재기용 실제 렌더러
        std::uint64_t m_value;      // 요약 값
    };
}
