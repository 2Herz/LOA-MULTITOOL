module;

#define NOMINMAX
#include <Windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <d2d1_1.h>
#include <dwrite.h>
#include <dcomp.h>       // DirectComposition (투명 오버레이 창)

#pragma comment(lib, "dcomp.lib")   // DirectComposition
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "d2d1.lib")

module LostArkMultiTool.Views.DX11Renderer;

import std;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Views.DX11COM;          // COM 스마트 포인터 · 실패를 예외로
import LostArkMultiTool.Views.DX11TextLayout;   // 글꼴 · 글자 배치 캐시 · 글자 측정
import LostArkMultiTool.Views.Theme;

namespace LostArkMultiTool::Views
{
    namespace
    {
        constexpr float DEFAULT_DPI{ 96.0f };                 // 배율 100%일 때 DPI (DIP 기준)
        constexpr UINT SWAP_CHAIN_BUFFER_COUNT{ 2 };          // 플립 모델 최소 버퍼 수
        constexpr UINT BACK_BUFFER_INDEX{ 0 };
        constexpr UINT SYNC_INTERVAL_VSYNC{ 1 };              // 모니터 주사율에 맞춰 표시 (불필요한 CPU · GPU 사용 방지)
        constexpr float MIN_OPACITY{ 0.0f };
        constexpr float MAX_OPACITY{ 1.0f };
        constexpr float IDENTITY_SCALE{ 1.0f };               // 변환 행렬 대각선 (변환 없음)
        constexpr float MITER_LIMIT{ 10.0f };                 // 선 모서리 뾰족함 한계 (Direct2D 기본값)
        constexpr UINT32 GRADIENT_STOP_COUNT{ 2 };            // 위 색 → 아래 색
        constexpr float GRADIENT_START{ 0.0f };
        constexpr float GRADIENT_END{ 1.0f };
        constexpr int MIN_SURFACE_SIZE{ 1 };                  // 투명 스왑체인 최소 크기 (0이면 만들 수 없음)
        constexpr std::size_t MAX_CACHED_IMAGES{ 8 };         // 기억해 둘 그림 비트맵 수 (넘으면 모두 비우고 다시 만듦)
        constexpr UINT32 IMAGE_BYTES_PER_PIXEL{ 4 };          // BGRA

        // 그래픽 카드가 지원하는 기능 수준 (높은 것부터 시도)
        constexpr std::array FEATURE_LEVELS{
            D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0
        };

        // 그래픽 장치를 잃은 경우 (드라이버 업데이트 · 장치 분리 등) → 장치를 다시 만들면 복구됨
        [[nodiscard]] bool IsDeviceLost(HRESULT result) noexcept
        {
            return result == DXGI_ERROR_DEVICE_REMOVED || result == DXGI_ERROR_DEVICE_RESET;
        }

        [[nodiscard]] D2D1_COLOR_F ToD2DColor(const Core::Color& color) noexcept
        {
            return D2D1_COLOR_F{ color.m_red, color.m_green, color.m_blue, color.m_alpha };
        }

        [[nodiscard]] D2D1_RECT_F ToD2DRect(const Core::RectF& rect) noexcept
        {
            return D2D1_RECT_F{ rect.m_left, rect.m_top, rect.m_right, rect.m_bottom };
        }

        [[nodiscard]] D2D1_POINT_2F ToD2DPoint(const Core::PointF& point) noexcept
        {
            return D2D1_POINT_2F{ point.m_x, point.m_y };
        }
    }

    // ===== 실제 DirectX 구현 =====
    class DX11Renderer::Impl
    {
    public:
        Impl(HWND window, float dpi, SurfaceMode mode);

        Impl(const Impl&) = delete;
        Impl& operator=(const Impl&) = delete;

        [[nodiscard]] bool BeginFrame();
        void EndFrame();
        void Resize(int pixelWidth, int pixelHeight);
        void SetDPI(float dpi);
        [[nodiscard]] TextLayoutCacheStats GetTextLayoutCacheStats() const noexcept;   // 글자 배치 캐시 진단 값

        [[nodiscard]] float GetWidth() const noexcept;
        [[nodiscard]] float GetHeight() const noexcept;

        void Clear(const Core::Color& color);
        void FillRect(const Core::RectF& rect, const Core::Color& color);
        void DrawRect(const Core::RectF& rect, const Core::Color& color, float strokeWidth);
        void FillRoundedRect(const Core::RectF& rect, float radius, const Core::Color& color);
        void DrawRoundedRect(const Core::RectF& rect, float radius, const Core::Color& color, float strokeWidth);
        void DrawLine(float startX, float startY, float endX, float endY, const Core::Color& color, float strokeWidth);
        void DrawDashedLine(float startX, float startY, float endX, float endY, const Core::Color& color, float strokeWidth);
        void FillEllipse(const Core::PointF& center, float radiusX, float radiusY, const Core::Color& color);
        void DrawEllipse(const Core::PointF& center, float radiusX, float radiusY, const Core::Color& color, float strokeWidth);
        void DrawCurve(const Core::PointF& start, std::span<const Core::BezierSegment> segments, const Core::Color& color, float strokeWidth);
        void FillCurveArea(const Core::PointF& start, std::span<const Core::BezierSegment> segments, float baselineY, float gradientTop,
            const Core::Color& topColor, const Core::Color& bottomColor);
        void DrawString(std::wstring_view text, const Core::RectF& rect, const Core::Color& color, const Core::TextStyle& style);

        [[nodiscard]] Core::SizeF MeasureString(std::wstring_view text, const Core::TextStyle& style, float maxWidth);
        [[nodiscard]] std::vector<float> MeasureCaretPositions(std::wstring_view text, const Core::TextStyle& style);

        void DrawImage(const Core::ImageData& image, const Core::RectF& rect, float opacity);
        void PushClip(const Core::RectF& rect);
        void PopClip();
        void PushOpacity(float opacity);
        void PopOpacity();

    private:
        // 그림 비트맵 캐시 한 칸 (그림 주소별)
        struct CachedImage
        {
            std::uint64_t m_version{};          // 만들 때의 그림 버전
            int m_width{};                      // 만들 때의 가로
            int m_height{};                     // 만들 때의 세로
            COMPtr<ID2D1Bitmap1> m_bitmap;      // Direct2D 비트맵
        };

        // 장치 자원: 그래픽 장치를 잃으면 버리고 다시 만듦
        void CreateDeviceResources();
        void ReleaseDeviceResources() noexcept;
        void HandleDeviceLost();

        // 스왑체인 뒷버퍼를 Direct2D 그리기 대상으로 연결 (크기 · 배율이 바뀔 때마다 다시 만듦)
        void CreateTargetBitmap();
        void ReleaseTargetBitmap() noexcept;

        [[nodiscard]] HRESULT CreateD3DDevice(D3D_DRIVER_TYPE driverType);
        [[nodiscard]] ID2D1SolidColorBrush* PrepareBrush(const Core::Color& color);
        // 곡선 도형 만들기 (isClosedToBaseline이면 곡선 끝에서 기준선으로 내려와 시작점 아래로 닫힌 영역)
        [[nodiscard]] COMPtr<ID2D1PathGeometry> CreateCurveGeometry(const Core::PointF& start, std::span<const Core::BezierSegment> segments,
            bool isClosedToBaseline, float baselineY);

        HWND m_window{};
        SurfaceMode m_mode{ SurfaceMode::SURFACE_OPAQUE };   // 일반 · 투명 창
        float m_dpi{ DEFAULT_DPI };
        int m_pixelWidth{};
        int m_pixelHeight{};
        bool m_isDrawing{};

        // 장치와 무관한 자원 (한 번만 만듦)
        COMPtr<ID2D1Factory1> m_d2dFactory;
        std::optional<DX11TextLayout> m_textLayout;   // 글꼴 · 글자 배치 캐시 (장치와 무관 → 장치를 잃어도 유지, Direct2D 팩토리 다음에 만듦)
        COMPtr<ID2D1StrokeStyle> m_dashStrokeStyle;   // 점선 (그래프 눈금선)

        // 장치 자원 (선언 순서대로 만들고 반대 순서로 해제)
        COMPtr<ID3D11Device> m_d3dDevice;
        COMPtr<ID3D11DeviceContext> m_d3dContext;
        COMPtr<IDXGISwapChain1> m_swapChain;
        COMPtr<IDCompositionDevice> m_compositionDevice;   // 투명 창: 합성 장치
        COMPtr<IDCompositionTarget> m_compositionTarget;   // 투명 창: 창에 붙인 합성 대상
        COMPtr<IDCompositionVisual> m_compositionVisual;   // 투명 창: 스왑체인을 담는 화면 요소
        COMPtr<ID2D1Device> m_d2dDevice;
        COMPtr<ID2D1DeviceContext> m_d2dContext;
        COMPtr<ID2D1SolidColorBrush> m_brush;     // 색만 바꿔 가며 재사용
        COMPtr<ID2D1Bitmap1> m_targetBitmap;
        std::map<const Core::ImageData*, CachedImage> m_imageCache;   // 그림 비트맵 (장치를 잃으면 비움)
    };

    DX11Renderer::Impl::Impl(HWND window, float dpi, SurfaceMode mode)
        : m_window{ window }
        , m_mode{ mode }
        , m_dpi{ dpi }
    {
        const D2D1_FACTORY_OPTIONS factoryOptions{};
        ThrowIfFailed(::D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory1), &factoryOptions,
            reinterpret_cast<void**>(m_d2dFactory.ReleaseAndGetAddressOf())), "Direct2D 팩토리 생성");

        m_textLayout.emplace();   // DirectWrite 팩토리 생성 (DX11_Text_Layout.cpp)

        // 점선 모양 (끝이 둥근 점 → 눈금선이 부드럽게 보임)
        D2D1_STROKE_STYLE_PROPERTIES dashProperties{};
        dashProperties.startCap = D2D1_CAP_STYLE_ROUND;
        dashProperties.endCap = D2D1_CAP_STYLE_ROUND;
        dashProperties.dashCap = D2D1_CAP_STYLE_ROUND;
        dashProperties.lineJoin = D2D1_LINE_JOIN_ROUND;
        dashProperties.miterLimit = MITER_LIMIT;
        dashProperties.dashStyle = D2D1_DASH_STYLE_DOT;
        dashProperties.dashOffset = 0.0f;
        ThrowIfFailed(m_d2dFactory->CreateStrokeStyle(&dashProperties, nullptr, 0, m_dashStrokeStyle.ReleaseAndGetAddressOf()), "점선 모양 생성");

        CreateDeviceResources();
    }

    HRESULT DX11Renderer::Impl::CreateD3DDevice(D3D_DRIVER_TYPE driverType)
    {
        // Direct2D와 같은 화면을 쓰려면 BGRA 형식 지원이 필요
        return ::D3D11CreateDevice(nullptr, driverType, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
            FEATURE_LEVELS.data(), static_cast<UINT>(FEATURE_LEVELS.size()), D3D11_SDK_VERSION,
            m_d3dDevice.ReleaseAndGetAddressOf(), nullptr, m_d3dContext.ReleaseAndGetAddressOf());
    }

    void DX11Renderer::Impl::CreateDeviceResources()
    {
        // 1) D3D11 장치 (그래픽 카드가 없거나 실패하면 WARP 소프트웨어 장치로 대체)
        HRESULT result{ CreateD3DDevice(D3D_DRIVER_TYPE_HARDWARE) };
        if (FAILED(result)) result = CreateD3DDevice(D3D_DRIVER_TYPE_WARP);
        ThrowIfFailed(result, "Direct3D 11 장치 생성");

        // 2) 스왑체인 (DXGI 장치 → 어댑터 → 팩토리 순서로 올라가 장치를 만든 팩토리에서 생성)
        COMPtr<IDXGIDevice1> dxgiDevice;
        ThrowIfFailed(m_d3dDevice->QueryInterface(__uuidof(IDXGIDevice1), reinterpret_cast<void**>(dxgiDevice.ReleaseAndGetAddressOf())), "DXGI 장치 얻기");

        COMPtr<IDXGIAdapter> adapter;
        ThrowIfFailed(dxgiDevice->GetAdapter(adapter.ReleaseAndGetAddressOf()), "그래픽 어댑터 얻기");

        COMPtr<IDXGIFactory2> dxgiFactory;
        ThrowIfFailed(adapter->GetParent(__uuidof(IDXGIFactory2), reinterpret_cast<void**>(dxgiFactory.ReleaseAndGetAddressOf())),
            "DXGI 팩토리 얻기");

        DXGI_SWAP_CHAIN_DESC1 swapChainDesc{};
        swapChainDesc.Width = 0;                                   // 0이면 창 안쪽 크기를 따름
        swapChainDesc.Height = 0;
        swapChainDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;         // Direct2D가 그릴 수 있는 형식
        swapChainDesc.SampleDesc.Count = 1;
        swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        swapChainDesc.BufferCount = SWAP_CHAIN_BUFFER_COUNT;
        swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;  // 플립 모델 (Windows 10 이상 권장 방식)
        swapChainDesc.Scaling = DXGI_SCALING_NONE;                 // 크기를 바꾸는 동안 화면이 늘어나 보이지 않게
        swapChainDesc.AlphaMode = DXGI_ALPHA_MODE_IGNORE;

        if (m_mode == SurfaceMode::SURFACE_TRANSPARENT)
        {
            // 투명 창: 합성용 스왑체인은 크기를 직접 정해야 하고, 늘이기 · 미리 곱한 알파만 됨
            RECT client{};
            ::GetClientRect(m_window, &client);
            swapChainDesc.Width = static_cast<UINT>(std::max(client.right - client.left, static_cast<LONG>(MIN_SURFACE_SIZE)));    // 0이면 안 됨
            swapChainDesc.Height = static_cast<UINT>(std::max(client.bottom - client.top, static_cast<LONG>(MIN_SURFACE_SIZE)));
            swapChainDesc.Scaling = DXGI_SCALING_STRETCH;
            swapChainDesc.AlphaMode = DXGI_ALPHA_MODE_PREMULTIPLIED;
            ThrowIfFailed(dxgiFactory->CreateSwapChainForComposition(m_d3dDevice.Get(), &swapChainDesc, nullptr,
                m_swapChain.ReleaseAndGetAddressOf()), "투명 스왑체인 생성");

            // DirectComposition: 창 → 대상 → 화면 요소 → 스왑체인 (그리지 않은 곳은 뒤의 게임 화면이 비침)
            ThrowIfFailed(::DCompositionCreateDevice(dxgiDevice.Get(), __uuidof(IDCompositionDevice),
                reinterpret_cast<void**>(m_compositionDevice.ReleaseAndGetAddressOf())), "합성 장치 생성");
            ThrowIfFailed(m_compositionDevice->CreateTargetForHwnd(m_window, TRUE, m_compositionTarget.ReleaseAndGetAddressOf()), "합성 대상 생성");
            ThrowIfFailed(m_compositionDevice->CreateVisual(m_compositionVisual.ReleaseAndGetAddressOf()), "합성 화면 요소 생성");
            ThrowIfFailed(m_compositionVisual->SetContent(m_swapChain.Get()), "합성 내용 연결");
            ThrowIfFailed(m_compositionTarget->SetRoot(m_compositionVisual.Get()), "합성 뿌리 연결");
            ThrowIfFailed(m_compositionDevice->Commit(), "합성 확정");
        }
        else
        {
            ThrowIfFailed(dxgiFactory->CreateSwapChainForHwnd(m_d3dDevice.Get(), m_window, &swapChainDesc, nullptr, nullptr,
                m_swapChain.ReleaseAndGetAddressOf()), "스왑체인 생성");
        }

        // 도구 프로그램이라 Alt+Enter 전체 화면 전환은 막음
        dxgiFactory->MakeWindowAssociation(m_window, DXGI_MWA_NO_ALT_ENTER);

        // 3) Direct2D 장치 · 컨텍스트 (같은 DXGI 장치 위에 만들어 D3D11과 같은 화면을 공유)
        ThrowIfFailed(m_d2dFactory->CreateDevice(dxgiDevice.Get(), m_d2dDevice.ReleaseAndGetAddressOf()), "Direct2D 장치 생성");
        ThrowIfFailed(m_d2dDevice->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, m_d2dContext.ReleaseAndGetAddressOf()),
            "Direct2D 컨텍스트 생성");

        ThrowIfFailed(m_d2dContext->CreateSolidColorBrush(ToD2DColor(Theme::TEXT_COLOR), m_brush.ReleaseAndGetAddressOf()),
            "브러시 생성");

        CreateTargetBitmap();
    }

    void DX11Renderer::Impl::ReleaseDeviceResources() noexcept
    {
        m_imageCache.clear();   // 그림 비트맵은 장치 자원
        // 글자 배치(m_textLayout)는 지우지 않음: IDWriteTextLayout은 DirectWrite 팩토리에서 만든 장치 독립 자원 (글꼴과 같음)
        ReleaseTargetBitmap();
        m_brush.Reset();
        m_d2dContext.Reset();
        m_d2dDevice.Reset();
        m_compositionVisual.Reset();    // 합성 객체는 스왑체인보다 먼저 놓음
        m_compositionTarget.Reset();
        m_compositionDevice.Reset();
        m_swapChain.Reset();
        m_d3dContext.Reset();
        m_d3dDevice.Reset();
    }

    void DX11Renderer::Impl::HandleDeviceLost()
    {
        m_isDrawing = false;
        ReleaseDeviceResources();
        CreateDeviceResources();   // 글꼴(DirectWrite)은 장치와 무관해서 그대로 씀
    }

    void DX11Renderer::Impl::CreateTargetBitmap()
    {
        COMPtr<IDXGISurface> backBuffer;
        ThrowIfFailed(m_swapChain->GetBuffer(BACK_BUFFER_INDEX, __uuidof(IDXGISurface), reinterpret_cast<void**>(backBuffer.ReleaseAndGetAddressOf())),
            "뒷버퍼 얻기");

        D2D1_BITMAP_PROPERTIES1 bitmapProperties{};
        bitmapProperties.pixelFormat = D2D1_PIXEL_FORMAT{ DXGI_FORMAT_B8G8R8A8_UNORM,
            m_mode == SurfaceMode::SURFACE_TRANSPARENT ? D2D1_ALPHA_MODE_PREMULTIPLIED : D2D1_ALPHA_MODE_IGNORE };   // 투명 창은 알파를 씀
        bitmapProperties.dpiX = m_dpi;
        bitmapProperties.dpiY = m_dpi;
        bitmapProperties.bitmapOptions = static_cast<D2D1_BITMAP_OPTIONS>(D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW);

        ThrowIfFailed(m_d2dContext->CreateBitmapFromDxgiSurface(backBuffer.Get(), &bitmapProperties, m_targetBitmap.ReleaseAndGetAddressOf()),
            "그리기 대상 생성");

        m_d2dContext->SetTarget(m_targetBitmap.Get());
        m_d2dContext->SetDpi(m_dpi, m_dpi);   // 그리기 좌표는 DIP → 배율에 맞춰 자동 확대

        DXGI_SWAP_CHAIN_DESC1 currentDesc{};
        m_swapChain->GetDesc1(&currentDesc);
        m_pixelWidth = static_cast<int>(currentDesc.Width);
        m_pixelHeight = static_cast<int>(currentDesc.Height);
    }

    void DX11Renderer::Impl::ReleaseTargetBitmap() noexcept
    {
        // 뒷버퍼를 붙잡고 있는 D2D 대상부터 놓아야 ResizeBuffers가 성공함
        if (m_d2dContext) m_d2dContext->SetTarget(nullptr);
        m_targetBitmap.Reset();
    }

    bool DX11Renderer::Impl::BeginFrame()
    {
        if (!m_targetBitmap || m_isDrawing) return false;

        m_d2dContext->BeginDraw();
        m_isDrawing = true;
        return true;
    }

    void DX11Renderer::Impl::EndFrame()
    {
        if (!m_isDrawing) return;
        m_isDrawing = false;

        const HRESULT drawResult{ m_d2dContext->EndDraw() };
        if (drawResult == D2DERR_RECREATE_TARGET)
        {
            HandleDeviceLost();
            return;
        }
        ThrowIfFailed(drawResult, "Direct2D 그리기");

        const HRESULT presentResult{ m_swapChain->Present(SYNC_INTERVAL_VSYNC, 0) };
        if (IsDeviceLost(presentResult))
        {
            HandleDeviceLost();
            return;
        }
        ThrowIfFailed(presentResult, "화면 표시");
    }

    void DX11Renderer::Impl::Resize(int pixelWidth, int pixelHeight)
    {
        if (pixelWidth <= 0 || pixelHeight <= 0) return;                               // 최소화 등
        if (pixelWidth == m_pixelWidth && pixelHeight == m_pixelHeight) return;         // 크기 변화 없음
        if (m_isDrawing) return;                                                        // 그리는 도중에는 바꾸지 않음

        ReleaseTargetBitmap();

        const HRESULT result{ m_swapChain->ResizeBuffers(0, static_cast<UINT>(pixelWidth), static_cast<UINT>(pixelHeight), DXGI_FORMAT_UNKNOWN, 0) };
        if (IsDeviceLost(result))
        {
            HandleDeviceLost();
            return;
        }
        ThrowIfFailed(result, "스왑체인 크기 변경");

        CreateTargetBitmap();
    }

    void DX11Renderer::Impl::SetDPI(float dpi)
    {
        if (dpi == m_dpi) return;

        // 그리기 대상은 만들 때의 배율을 들고 있으므로 새 배율로 다시 만듦
        m_dpi = dpi;
        ReleaseTargetBitmap();
        CreateTargetBitmap();
    }

    float DX11Renderer::Impl::GetWidth() const noexcept
    {
        return static_cast<float>(m_pixelWidth) * DEFAULT_DPI / m_dpi;
    }

    float DX11Renderer::Impl::GetHeight() const noexcept
    {
        return static_cast<float>(m_pixelHeight) * DEFAULT_DPI / m_dpi;
    }

    void DX11Renderer::Impl::Clear(const Core::Color& color)
    {
        m_d2dContext->Clear(ToD2DColor(color));
    }

    void DX11Renderer::Impl::FillRect(const Core::RectF& rect, const Core::Color& color)
    {
        m_d2dContext->FillRectangle(ToD2DRect(rect), PrepareBrush(color));
    }

    void DX11Renderer::Impl::DrawRect(const Core::RectF& rect, const Core::Color& color, float strokeWidth)
    {
        m_d2dContext->DrawRectangle(ToD2DRect(rect), PrepareBrush(color), strokeWidth);
    }

    void DX11Renderer::Impl::FillRoundedRect(const Core::RectF& rect, float radius, const Core::Color& color)
    {
        const D2D1_ROUNDED_RECT roundedRect{ ToD2DRect(rect), radius, radius };
        m_d2dContext->FillRoundedRectangle(&roundedRect, PrepareBrush(color));
    }

    void DX11Renderer::Impl::DrawRoundedRect(const Core::RectF& rect, float radius, const Core::Color& color, float strokeWidth)
    {
        const D2D1_ROUNDED_RECT roundedRect{ ToD2DRect(rect), radius, radius };
        m_d2dContext->DrawRoundedRectangle(&roundedRect, PrepareBrush(color), strokeWidth, nullptr);
    }

    void DX11Renderer::Impl::DrawLine(float startX, float startY, float endX, float endY, const Core::Color& color, float strokeWidth)
    {
        m_d2dContext->DrawLine(D2D1_POINT_2F{ startX, startY }, D2D1_POINT_2F{ endX, endY }, PrepareBrush(color), strokeWidth);
    }

    void DX11Renderer::Impl::DrawDashedLine(float startX, float startY, float endX, float endY, const Core::Color& color, float strokeWidth)
    {
        m_d2dContext->DrawLine(D2D1_POINT_2F{ startX, startY }, D2D1_POINT_2F{ endX, endY }, PrepareBrush(color), strokeWidth, m_dashStrokeStyle.Get());
    }

    void DX11Renderer::Impl::FillEllipse(const Core::PointF& center, float radiusX, float radiusY, const Core::Color& color)
    {
        const D2D1_ELLIPSE ellipse{ ToD2DPoint(center), radiusX, radiusY };
        m_d2dContext->FillEllipse(&ellipse, PrepareBrush(color));
    }

    void DX11Renderer::Impl::DrawEllipse(const Core::PointF& center, float radiusX, float radiusY, const Core::Color& color, float strokeWidth)
    {
        const D2D1_ELLIPSE ellipse{ ToD2DPoint(center), radiusX, radiusY };
        m_d2dContext->DrawEllipse(&ellipse, PrepareBrush(color), strokeWidth, nullptr);
    }

    void DX11Renderer::Impl::DrawCurve(const Core::PointF& start, std::span<const Core::BezierSegment> segments, const Core::Color& color, float strokeWidth)
    {
        if (segments.empty()) return;

        const COMPtr<ID2D1PathGeometry> geometry{ CreateCurveGeometry(start, segments, false, 0.0f) };
        m_d2dContext->DrawGeometry(geometry.Get(), PrepareBrush(color), strokeWidth, nullptr);
    }

    // 곡선 아래 영역을 위 → 아래 그라데이션으로 채움 (원본 그래프의 반투명 골드 영역)
    void DX11Renderer::Impl::FillCurveArea(const Core::PointF& start, std::span<const Core::BezierSegment> segments, float baselineY, float gradientTop,
        const Core::Color& topColor, const Core::Color& bottomColor)
    {
        if (segments.empty()) return;

        const std::array<D2D1_GRADIENT_STOP, GRADIENT_STOP_COUNT> stops{
            D2D1_GRADIENT_STOP{ GRADIENT_START, ToD2DColor(topColor) },
            D2D1_GRADIENT_STOP{ GRADIENT_END, ToD2DColor(bottomColor) }
        };

        COMPtr<ID2D1GradientStopCollection> stopCollection;
        ThrowIfFailed(m_d2dContext->CreateGradientStopCollection(stops.data(), GRADIENT_STOP_COUNT, stopCollection.ReleaseAndGetAddressOf()),
            "그라데이션 색 생성");

        const D2D1_LINEAR_GRADIENT_BRUSH_PROPERTIES gradientLine{ D2D1_POINT_2F{ start.m_x, gradientTop }, D2D1_POINT_2F{ start.m_x, baselineY } };
        COMPtr<ID2D1LinearGradientBrush> gradientBrush;
        ThrowIfFailed(m_d2dContext->CreateLinearGradientBrush(gradientLine, stopCollection.Get(), gradientBrush.ReleaseAndGetAddressOf()),
            "그라데이션 브러시 생성");

        const COMPtr<ID2D1PathGeometry> geometry{ CreateCurveGeometry(start, segments, true, baselineY) };
        m_d2dContext->FillGeometry(geometry.Get(), gradientBrush.Get(), nullptr);
    }

    void DX11Renderer::Impl::DrawString(std::wstring_view text, const Core::RectF& rect, const Core::Color& color, const Core::TextStyle& style)
    {
        if (text.empty()) return;

        const float layoutWidth{ rect.m_right - rect.m_left };    // 배치 너비 (DrawText가 내부에서 쓰는 값과 같음)
        const float layoutHeight{ rect.m_bottom - rect.m_top };   // 배치 높이 (DrawText가 내부에서 쓰는 값과 같음)
        const bool isCacheable{ std::isfinite(layoutWidth) && std::isfinite(layoutHeight) && layoutWidth > 0.0f && layoutHeight > 0.0f };   // 정상 크기만 캐시

        if (!isCacheable)   // 0 · 음수 · 무한 크기는 원래 경로 그대로 (DrawText의 예외 처리 결과를 바꾸지 않기 위해)
        {
            m_d2dContext->DrawText(text.data(), static_cast<UINT32>(text.size()), static_cast<IDWriteTextFormat*>(m_textLayout->PrepareTextFormat(style)), ToD2DRect(rect), PrepareBrush(color),
                D2D1_DRAW_TEXT_OPTIONS_CLIP);   // 기존 방식 (매번 임시 배치)
            return;                             // 끝
        }

        // DrawText = (사각형 크기로 배치 만들기 + 왼쪽 위에 DrawTextLayout) → 같은 배치를 캐시에서 꺼내 쓰면 결과가 같음
        auto* layout{ static_cast<IDWriteTextLayout*>(m_textLayout->GetDrawLayout(text, style, layoutWidth, layoutHeight)) };   // 캐시된 배치
        m_d2dContext->DrawTextLayout(D2D1_POINT_2F{ rect.m_left, rect.m_top }, layout, PrepareBrush(color),
            D2D1_DRAW_TEXT_OPTIONS_CLIP);   // 배치 영역(= rect)으로 잘라서 그림
    }

    Core::SizeF DX11Renderer::Impl::MeasureString(std::wstring_view text, const Core::TextStyle& style, float maxWidth)
    {
        return m_textLayout->MeasureString(text, style, maxWidth);   // 글자 크기 (DX11_Text_Layout.cpp)
    }

    std::vector<float> DX11Renderer::Impl::MeasureCaretPositions(std::wstring_view text, const Core::TextStyle& style)
    {
        return m_textLayout->MeasureCaretPositions(text, style);   // 글자 경계 위치 (DX11_Text_Layout.cpp)
    }

    // 진단 값 스냅숏
    TextLayoutCacheStats DX11Renderer::Impl::GetTextLayoutCacheStats() const noexcept
    {
        return m_textLayout->GetCacheStats();   // 글자 배치 캐시 (DX11_Text_Layout.cpp)
    }

    void DX11Renderer::Impl::PushClip(const Core::RectF& rect)
    {
        m_d2dContext->PushAxisAlignedClip(ToD2DRect(rect), D2D1_ANTIALIAS_MODE_ALIASED);
    }

    void DX11Renderer::Impl::PopClip()
    {
        m_d2dContext->PopAxisAlignedClip();
    }

    // 레이어를 쌓아 그 안에 그린 것 전체에 투명도 적용 (대화상자 · 알림이 서서히 나타날 때)
    void DX11Renderer::Impl::DrawImage(const Core::ImageData& image, const Core::RectF& rect, float opacity)
    {
        if (!m_isDrawing || !m_d2dContext || image.m_width <= 0 || image.m_height <= 0) return;                // 그릴 수 없음
        const std::size_t expectedBytes{ static_cast<std::size_t>(image.m_width) * static_cast<std::size_t>(image.m_height) * IMAGE_BYTES_PER_PIXEL };
        if (image.m_pixels.size() < expectedBytes) return;                                                       // 픽셀이 모자람 (경계 검사)

        auto found{ m_imageCache.find(&image) };                                                                 // 같은 그림의 비트맵
        const bool isStale{ found == m_imageCache.end() || found->second.m_version != image.m_version
            || found->second.m_width != image.m_width || found->second.m_height != image.m_height || !found->second.m_bitmap };   // 다시 만들어야 함
        if (isStale)
        {
            if (found == m_imageCache.end() && m_imageCache.size() >= MAX_CACHED_IMAGES) m_imageCache.clear();   // 너무 많으면 비움
            D2D1_BITMAP_PROPERTIES1 properties{};                                                                // 비트맵 속성
            properties.pixelFormat = D2D1_PIXEL_FORMAT{ DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED };   // BGRA · 미리 곱한 알파
            properties.dpiX = DEFAULT_DPI;                                                                       // 픽셀 = DIP (그릴 때 사각형에 맞춰 늘림)
            properties.dpiY = DEFAULT_DPI;
            CachedImage entry{ image.m_version, image.m_width, image.m_height, {} };                             // 새 칸
            const HRESULT result{ m_d2dContext->CreateBitmap(D2D1_SIZE_U{ static_cast<UINT32>(image.m_width), static_cast<UINT32>(image.m_height) },
                image.m_pixels.data(), static_cast<UINT32>(image.m_width) * IMAGE_BYTES_PER_PIXEL, &properties, entry.m_bitmap.ReleaseAndGetAddressOf()) };
            if (FAILED(result)) return;                                                                          // 만들기 실패 → 이번엔 안 그림
            found = m_imageCache.insert_or_assign(&image, std::move(entry)).first;                               // 캐시에 넣기
        }
        const D2D1_RECT_F destination{ rect.m_left, rect.m_top, rect.m_right, rect.m_bottom };                   // 그릴 곳 (DIP)
        m_d2dContext->DrawBitmap(found->second.m_bitmap.Get(), &destination, std::clamp(opacity, MIN_OPACITY, MAX_OPACITY),
            D2D1_INTERPOLATION_MODE_LINEAR, nullptr);                                                            // 늘리거나 줄여서 그림
    }

    void DX11Renderer::Impl::PushOpacity(float opacity)
    {
        constexpr float INFINITE_BOUND{ std::numeric_limits<float>::max() };

        D2D1_LAYER_PARAMETERS1 parameters{};
        parameters.contentBounds = D2D1_RECT_F{ -INFINITE_BOUND, -INFINITE_BOUND, INFINITE_BOUND, INFINITE_BOUND };
        parameters.geometricMask = nullptr;
        parameters.maskAntialiasMode = D2D1_ANTIALIAS_MODE_PER_PRIMITIVE;
        parameters.maskTransform._11 = IDENTITY_SCALE;   // 단위 행렬 (나머지 칸은 0)
        parameters.maskTransform._22 = IDENTITY_SCALE;
        parameters.opacity = std::clamp(opacity, MIN_OPACITY, MAX_OPACITY);
        parameters.opacityBrush = nullptr;
        parameters.layerOptions = D2D1_LAYER_OPTIONS1_NONE;

        m_d2dContext->PushLayer(&parameters, nullptr);   // 레이어 객체는 Direct2D가 알아서 관리 (Windows 8 이상)
    }

    void DX11Renderer::Impl::PopOpacity()
    {
        m_d2dContext->PopLayer();
    }

    ID2D1SolidColorBrush* DX11Renderer::Impl::PrepareBrush(const Core::Color& color)
    {
        m_brush->SetColor(ToD2DColor(color));
        return m_brush.Get();
    }

    COMPtr<ID2D1PathGeometry> DX11Renderer::Impl::CreateCurveGeometry(const Core::PointF& start, std::span<const Core::BezierSegment> segments,
        bool isClosedToBaseline, float baselineY)
    {
        COMPtr<ID2D1PathGeometry> geometry;
        ThrowIfFailed(m_d2dFactory->CreatePathGeometry(geometry.ReleaseAndGetAddressOf()), "곡선 도형 생성");

        COMPtr<ID2D1GeometrySink> sink;
        ThrowIfFailed(geometry->Open(sink.ReleaseAndGetAddressOf()), "곡선 도형 열기");

        // 닫힌 영역: 기준선 위 시작점 → 곡선 → 기준선 위 끝점 (채우기용), 열린 곡선: 곡선만 (선 그리기용)
        const D2D1_POINT_2F firstPoint{ isClosedToBaseline ? D2D1_POINT_2F{ start.m_x, baselineY } : ToD2DPoint(start) };
        sink->BeginFigure(firstPoint, isClosedToBaseline ? D2D1_FIGURE_BEGIN_FILLED : D2D1_FIGURE_BEGIN_HOLLOW);
        if (isClosedToBaseline) sink->AddLine(ToD2DPoint(start));

        for (const Core::BezierSegment& segment : segments)
        {
            const D2D1_BEZIER_SEGMENT bezier{ ToD2DPoint(segment.m_control1), ToD2DPoint(segment.m_control2), ToD2DPoint(segment.m_end) };
            sink->AddBezier(&bezier);
        }

        if (isClosedToBaseline) sink->AddLine(D2D1_POINT_2F{ segments.back().m_end.m_x, baselineY });
        sink->EndFigure(isClosedToBaseline ? D2D1_FIGURE_END_CLOSED : D2D1_FIGURE_END_OPEN);
        ThrowIfFailed(sink->Close(), "곡선 도형 닫기");
        return geometry;
    }

    // ===== 공개 인터페이스 (구현은 Impl에 위임) =====
    DX11Renderer::DX11Renderer(void* windowHandle, float dpi, SurfaceMode mode)
        : m_impl{ std::make_unique<Impl>(static_cast<HWND>(windowHandle), dpi, mode) }
    {}

    DX11Renderer::~DX11Renderer() = default;

    bool DX11Renderer::BeginFrame()
    {
        return m_impl->BeginFrame();
    }

    void DX11Renderer::EndFrame()
    {
        m_impl->EndFrame();
    }

    void DX11Renderer::Resize(int pixelWidth, int pixelHeight)
    {
        m_impl->Resize(pixelWidth, pixelHeight);
    }

    void DX11Renderer::SetDPI(float dpi)
    {
        m_impl->SetDPI(dpi);
    }

    float DX11Renderer::GetWidth() const noexcept
    {
        return m_impl->GetWidth();
    }

    float DX11Renderer::GetHeight() const noexcept
    {
        return m_impl->GetHeight();
    }

    void DX11Renderer::Clear(const Core::Color& color)
    {
        m_impl->Clear(color);
    }

    void DX11Renderer::FillRect(const Core::RectF& rect, const Core::Color& color)
    {
        m_impl->FillRect(rect, color);
    }

    void DX11Renderer::DrawRect(const Core::RectF& rect, const Core::Color& color, float strokeWidth)
    {
        m_impl->DrawRect(rect, color, strokeWidth);
    }

    void DX11Renderer::FillRoundedRect(const Core::RectF& rect, float radius, const Core::Color& color)
    {
        m_impl->FillRoundedRect(rect, radius, color);
    }

    void DX11Renderer::DrawRoundedRect(const Core::RectF& rect, float radius, const Core::Color& color, float strokeWidth)
    {
        m_impl->DrawRoundedRect(rect, radius, color, strokeWidth);
    }

    void DX11Renderer::DrawLine(float startX, float startY, float endX, float endY, const Core::Color& color, float strokeWidth)
    {
        m_impl->DrawLine(startX, startY, endX, endY, color, strokeWidth);
    }

    void DX11Renderer::DrawDashedLine(float startX, float startY, float endX, float endY, const Core::Color& color, float strokeWidth)
    {
        m_impl->DrawDashedLine(startX, startY, endX, endY, color, strokeWidth);
    }

    void DX11Renderer::FillEllipse(const Core::PointF& center, float radiusX, float radiusY, const Core::Color& color)
    {
        m_impl->FillEllipse(center, radiusX, radiusY, color);
    }

    void DX11Renderer::DrawEllipse(const Core::PointF& center, float radiusX, float radiusY, const Core::Color& color, float strokeWidth)
    {
        m_impl->DrawEllipse(center, radiusX, radiusY, color, strokeWidth);
    }

    void DX11Renderer::DrawCurve(const Core::PointF& start, std::span<const Core::BezierSegment> segments, const Core::Color& color, float strokeWidth)
    {
        m_impl->DrawCurve(start, segments, color, strokeWidth);
    }

    void DX11Renderer::FillCurveArea(const Core::PointF& start, std::span<const Core::BezierSegment> segments, float baselineY, float gradientTop,
        const Core::Color& topColor, const Core::Color& bottomColor)
    {
        m_impl->FillCurveArea(start, segments, baselineY, gradientTop, topColor, bottomColor);
    }

    void DX11Renderer::DrawString(std::wstring_view text, const Core::RectF& rect, const Core::Color& color, const Core::TextStyle& style)
    {
        m_impl->DrawString(text, rect, color, style);
    }

    Core::SizeF DX11Renderer::MeasureString(std::wstring_view text, const Core::TextStyle& style, float maxWidth)
    {
        return m_impl->MeasureString(text, style, maxWidth);
    }

    TextLayoutCacheStats DX11Renderer::GetTextLayoutCacheStats() const noexcept
    {
        return m_impl->GetTextLayoutCacheStats();   // Impl에 위임
    }

    std::vector<float> DX11Renderer::MeasureCaretPositions(std::wstring_view text, const Core::TextStyle& style)
    {
        return m_impl->MeasureCaretPositions(text, style);
    }

    void DX11Renderer::DrawImage(const Core::ImageData& image, const Core::RectF& rect, float opacity)
    {
        m_impl->DrawImage(image, rect, opacity);
    }

    void DX11Renderer::PushClip(const Core::RectF& rect)
    {
        m_impl->PushClip(rect);
    }

    void DX11Renderer::PopClip()
    {
        m_impl->PopClip();
    }

    void DX11Renderer::PushOpacity(float opacity)
    {
        m_impl->PushOpacity(opacity);
    }

    void DX11Renderer::PopOpacity()
    {
        m_impl->PopOpacity();
    }
}