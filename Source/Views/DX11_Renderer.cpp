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
#pragma comment(lib, "dwrite.lib")

module LostArkMultiTool.Views.DX11Renderer;

import std;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Views.Theme;

namespace LostArkMultiTool::Views
{
    namespace
    {
        constexpr float DEFAULT_DPI{ 96.0f };                 // 배율 100%일 때 DPI (DIP 기준)
        constexpr UINT SWAP_CHAIN_BUFFER_COUNT{ 2 };          // 플립 모델 최소 버퍼 수
        constexpr UINT BACK_BUFFER_INDEX{ 0 };
        constexpr UINT SYNC_INTERVAL_VSYNC{ 1 };              // 모니터 주사율에 맞춰 표시 (불필요한 CPU · GPU 사용 방지)
        constexpr float FONT_SIZE_KEY_SCALE{ 10.0f };         // 글꼴 캐시 키: 크기를 0.1 단위 정수로
        constexpr float UNBOUNDED_LAYOUT_SIZE{ 100000.0f };   // 글자 측정용 배치 영역 (사실상 무제한, DIP)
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
        constexpr std::size_t MAX_CACHED_TEXT_LAYOUTS{ 1024 };   // 기억해 둘 글자 배치 수 (넘으면 가장 오래 안 쓴 것부터 버림)
        constexpr std::size_t HASH_COMBINE_GOLDEN{ 0x9E3779B97F4A7C15ull };   // 해시 섞기용 황금비 상수 (64비트, boost::hash_combine 방식)
        constexpr int HASH_COMBINE_LEFT_SHIFT{ 6 };            // 해시 섞기: 왼쪽 밀기 칸 수
        constexpr int HASH_COMBINE_RIGHT_SHIFT{ 2 };           // 해시 섞기: 오른쪽 밀기 칸 수
        constexpr float POSITIVE_ZERO{ 0.0f };                 // -0.0을 +0.0으로 맞출 때 쓰는 값 (비트 비교용)

        // 그래픽 카드가 지원하는 기능 수준 (높은 것부터 시도)
        constexpr std::array FEATURE_LEVELS{
            D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0
        };

        // COM 객체 전용 스마트 포인터 (소멸 시 Release 자동 호출 → 해제 누락 없음, 이동만 허용)
        // WRL ComPtr 대신 직접 구현: <wrl/client.h>는 C++ 표준 헤더(<new>)를 끌어와 import std와 같은 파일에서 섞이면 안 되기 때문
        template <typename T>
        class COMPtr
        {
        public:
            COMPtr() noexcept = default;

            ~COMPtr()
            {
                Reset();
            }

            COMPtr(const COMPtr&) = delete;
            COMPtr& operator=(const COMPtr&) = delete;

            COMPtr(COMPtr&& other) noexcept
                : m_pointer{ std::exchange(other.m_pointer, nullptr) }
            {}

            COMPtr& operator=(COMPtr&& other) noexcept
            {
                if (this != &other)
                {
                    Reset();
                    m_pointer = std::exchange(other.m_pointer, nullptr);
                }
                return *this;
            }

            [[nodiscard]] T* Get() const noexcept
            {
                return m_pointer;
            }

            [[nodiscard]] T* operator->() const noexcept
            {
                return m_pointer;
            }

            [[nodiscard]] explicit operator bool() const noexcept
            {
                return m_pointer != nullptr;
            }

            // DirectX 함수의 출력 매개변수용 주소 (갖고 있던 객체는 먼저 놓아줌)
            [[nodiscard]] T** ReleaseAndGetAddressOf() noexcept
            {
                Reset();
                return &m_pointer;
            }

            void Reset() noexcept
            {
                if (m_pointer != nullptr)
                {
                    m_pointer->Release();
                    m_pointer = nullptr;
                }
            }

            // 같은 객체를 다른 인터페이스로 받기 (QueryInterface)
            template <typename U>
            [[nodiscard]] HRESULT As(COMPtr<U>& target) const noexcept
            {
                return m_pointer->QueryInterface(__uuidof(U), reinterpret_cast<void**>(target.ReleaseAndGetAddressOf()));
            }

        private:
            T* m_pointer{ nullptr };
        };

        // 실패한 DirectX 호출을 예외로 (어떤 단계에서 실패했는지 + HRESULT 값)
        void ThrowIfFailed(HRESULT result, std::string_view stepName)
        {
            if (SUCCEEDED(result)) return;

            const auto code{ static_cast<unsigned long>(result) };
            throw std::runtime_error{ std::vformat("{} 실패 (HRESULT 0x{:08X})", std::make_format_args(stepName, code)) };
        }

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

        [[nodiscard]] DWRITE_TEXT_ALIGNMENT ToTextAlignment(Core::TextAlign align) noexcept
        {
            switch (align)
            {
                case Core::TextAlign::CENTER:   return DWRITE_TEXT_ALIGNMENT_CENTER;
                case Core::TextAlign::TRAILING: return DWRITE_TEXT_ALIGNMENT_TRAILING;
                default:                        return DWRITE_TEXT_ALIGNMENT_LEADING;
            }
        }

        [[nodiscard]] DWRITE_PARAGRAPH_ALIGNMENT ToParagraphAlignment(Core::VerticalAlign align) noexcept
        {
            switch (align)
            {
                case Core::VerticalAlign::ALIGN_TOP:    return DWRITE_PARAGRAPH_ALIGNMENT_NEAR;
                case Core::VerticalAlign::ALIGN_BOTTOM: return DWRITE_PARAGRAPH_ALIGNMENT_FAR;
                default:                                return DWRITE_PARAGRAPH_ALIGNMENT_CENTER;
            }
        }

        [[nodiscard]] DWRITE_WORD_WRAPPING ToWordWrapping(Core::TextWrap wrap) noexcept
        {
            return wrap == Core::TextWrap::WORD_WRAP ? DWRITE_WORD_WRAPPING_WRAP : DWRITE_WORD_WRAPPING_NO_WRAP;
        }

        [[nodiscard]] DWRITE_FONT_WEIGHT ToFontWeight(Core::FontWeight weight) noexcept
        {
            return weight == Core::FontWeight::BOLD ? DWRITE_FONT_WEIGHT_BOLD : DWRITE_FONT_WEIGHT_NORMAL;
        }

        // 글자 배치를 어디에 쓰는지 (그리기용과 측정용은 정렬이 달라서 캐시에서 따로 구분)
        enum class LayoutPurpose : std::uint8_t
        {
            LAYOUT_DRAW,      // 그리기용: 스타일의 정렬 · 세로 정렬을 그대로 씀
            LAYOUT_MEASURE    // 측정용: 정렬을 왼쪽 위로 고정
        };

        // 글자 배치 캐시 키 (글자 내용 + 배치에 영향을 주는 값 전부)
        // m_text는 캐시 칸(std::list 노드) 안 문자열을 가리킴 → 리스트 노드는 옮겨지지 않으므로 칸이 살아 있는 동안 항상 유효
        struct TextLayoutKey
        {
            std::wstring_view m_text;                                        // 글자 내용
            LayoutPurpose m_purpose{ LayoutPurpose::LAYOUT_DRAW };           // 그리기 · 측정 구분
            int m_sizeKey{};                                                 // 글자 크기 (글꼴 캐시와 같은 0.1 단위 정수 → 같은 글꼴 객체를 쓰는 크기끼리는 배치도 같음)
            Core::FontWeight m_weight{ Core::FontWeight::NORMAL };           // 굵기
            Core::TextAlign m_align{ Core::TextAlign::LEADING };             // 가로 정렬
            Core::VerticalAlign m_verticalAlign{ Core::VerticalAlign::ALIGN_MIDDLE };   // 세로 정렬
            Core::TextWrap m_wrap{ Core::TextWrap::SINGLE_LINE };            // 줄바꿈
            std::uint32_t m_widthBits{};                                     // 배치 너비 (float 비트 그대로)
            std::uint32_t m_heightBits{};                                    // 배치 높이 (float 비트 그대로)

            [[nodiscard]] bool operator==(const TextLayoutKey&) const noexcept = default;   // 모든 값이 같아야 같은 키 (문자열은 내용 비교)
        };

        // 실수 너비 · 높이를 키용 비트로 (반올림하지 않음: 줄바꿈 · 정렬 · 잘림 위치가 1비트라도 달라질 수 있어서 그대로 비교)
        // -0.0과 +0.0은 배치 결과가 같으므로 +0.0으로 맞춤, NaN도 비트가 같으면 같은 키로 찾아져 캐시 칸이 새지 않음
        [[nodiscard]] std::uint32_t ToKeyBits(float value) noexcept
        {
            const float normalized{ value == POSITIVE_ZERO ? POSITIVE_ZERO : value };   // -0.0 → +0.0
            return std::bit_cast<std::uint32_t>(normalized);                           // 비트 그대로
        }

        // 해시 값 하나를 기존 해시에 섞음 (boost::hash_combine 방식)
        void CombineHash(std::size_t& seed, std::size_t value) noexcept
        {
            seed ^= value + HASH_COMBINE_GOLDEN + (seed << HASH_COMBINE_LEFT_SHIFT) + (seed >> HASH_COMBINE_RIGHT_SHIFT);   // 섞기
        }

        // 글자 배치 캐시 키 해시 (문자열 해시 + 나머지 값 섞기)
        struct TextLayoutKeyHash
        {
            [[nodiscard]] std::size_t operator()(const TextLayoutKey& key) const noexcept
            {
                std::size_t seed{ std::hash<std::wstring_view>{}(key.m_text) };                       // 글자 내용
                CombineHash(seed, static_cast<std::size_t>(key.m_purpose));                            // 그리기 · 측정
                CombineHash(seed, std::hash<int>{}(key.m_sizeKey));                                    // 크기
                CombineHash(seed, static_cast<std::size_t>(key.m_weight));                             // 굵기
                CombineHash(seed, static_cast<std::size_t>(key.m_align));                              // 가로 정렬
                CombineHash(seed, static_cast<std::size_t>(key.m_verticalAlign));                      // 세로 정렬
                CombineHash(seed, static_cast<std::size_t>(key.m_wrap));                               // 줄바꿈
                CombineHash(seed, std::hash<std::uint32_t>{}(key.m_widthBits));                        // 너비
                CombineHash(seed, std::hash<std::uint32_t>{}(key.m_heightBits));                       // 높이
                return seed;                                                                           // 완성된 해시
            }
        };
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

        // 글자 배치 캐시 한 칸 (LRU 리스트 노드에 들어감 → 조회 맵 키의 m_text가 이 칸의 문자열을 가리킴)
        struct CachedTextLayout
        {
            std::wstring m_text;                       // 글자 내용 (키가 가리키는 원본)
            TextLayoutKey m_key;                       // 이 칸의 키 (m_text는 위 문자열을 가리킴)
            COMPtr<IDWriteTextLayout> m_layout;        // DirectWrite 글자 배치 (만든 뒤 상태를 바꾸지 않음)
        };

        using TextLayoutList = std::list<CachedTextLayout>;   // 앞 = 최근에 쓴 것, 뒤 = 가장 오래 안 쓴 것

        // 장치 자원: 그래픽 장치를 잃으면 버리고 다시 만듦
        void CreateDeviceResources();
        void ReleaseDeviceResources() noexcept;
        void HandleDeviceLost();

        // 스왑체인 뒷버퍼를 Direct2D 그리기 대상으로 연결 (크기 · 배율이 바뀔 때마다 다시 만듦)
        void CreateTargetBitmap();
        void ReleaseTargetBitmap() noexcept;

        [[nodiscard]] HRESULT CreateD3DDevice(D3D_DRIVER_TYPE driverType);
        [[nodiscard]] ID2D1SolidColorBrush* PrepareBrush(const Core::Color& color);
        [[nodiscard]] IDWriteTextFormat* GetTextFormat(const Core::TextStyle& style);
        [[nodiscard]] IDWriteTextFormat* PrepareTextFormat(const Core::TextStyle& style);
        [[nodiscard]] IDWriteTextLayout* CreateMeasureLayout(std::wstring_view text, const Core::TextStyle& style, float maxWidth);   // 반환 포인터는 캐시가 소유 (다음 배치 요청 전까지만 유효)
        [[nodiscard]] IDWriteTextLayout* GetTextLayout(std::wstring_view text, const Core::TextStyle& style, LayoutPurpose purpose,
            float layoutWidth, float layoutHeight);   // 같은 배치는 캐시에서 재사용 (반환 포인터는 캐시가 소유, 다음 배치 요청 전까지만 유효)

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
        COMPtr<IDWriteFactory> m_writeFactory;
        COMPtr<ID2D1StrokeStyle> m_dashStrokeStyle;   // 점선 (그래프 눈금선)
        std::map<std::pair<int, Core::FontWeight>, COMPtr<IDWriteTextFormat>> m_textFormats;   // (크기 × 10, 굵기) → 글꼴
        TextLayoutList m_textLayoutCache;                                                       // 글자 배치 LRU 리스트 (장치와 무관 → 장치를 잃어도 유지)
        std::unordered_map<TextLayoutKey, TextLayoutList::iterator, TextLayoutKeyHash> m_textLayoutLookup;   // 키 → 리스트 칸 (리스트보다 뒤에 선언 → 먼저 소멸)
        TextLayoutCacheStats m_textLayoutStats;                                                 // 글자 배치 캐시 적중 · 실패 · 버림 횟수 (m_entryCount는 조회할 때 채움)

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

        ThrowIfFailed(::DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
            reinterpret_cast<IUnknown**>(m_writeFactory.ReleaseAndGetAddressOf())), "DirectWrite 팩토리 생성");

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
        ThrowIfFailed(m_d3dDevice.As(dxgiDevice), "DXGI 장치 얻기");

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
        // 글자 배치(m_textLayoutCache)는 지우지 않음: IDWriteTextLayout은 DirectWrite 팩토리에서 만든 장치 독립 자원 (글꼴 m_textFormats와 같음)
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
            m_d2dContext->DrawText(text.data(), static_cast<UINT32>(text.size()), PrepareTextFormat(style), ToD2DRect(rect), PrepareBrush(color),
                D2D1_DRAW_TEXT_OPTIONS_CLIP);   // 기존 방식 (매번 임시 배치)
            return;                             // 끝
        }

        // DrawText = (사각형 크기로 배치 만들기 + 왼쪽 위에 DrawTextLayout) → 같은 배치를 캐시에서 꺼내 쓰면 결과가 같음
        IDWriteTextLayout* layout{ GetTextLayout(text, style, LayoutPurpose::LAYOUT_DRAW, layoutWidth, layoutHeight) };   // 캐시된 배치
        m_d2dContext->DrawTextLayout(D2D1_POINT_2F{ rect.m_left, rect.m_top }, layout, PrepareBrush(color),
            D2D1_DRAW_TEXT_OPTIONS_CLIP);   // 배치 영역(= rect)으로 잘라서 그림
    }

    Core::SizeF DX11Renderer::Impl::MeasureString(std::wstring_view text, const Core::TextStyle& style, float maxWidth)
    {
        IDWriteTextLayout* layout{ CreateMeasureLayout(text, style, maxWidth) };   // 캐시된 측정용 배치 (읽기만 함)

        DWRITE_TEXT_METRICS metrics{};
        ThrowIfFailed(layout->GetMetrics(&metrics), "글자 크기 측정");
        return Core::SizeF{ metrics.widthIncludingTrailingWhitespace, metrics.height };
    }

    // 글자 경계마다 x 위치 (한 글자로 보이는 묶음(클러스터) 안쪽 위치는 묶음의 시작 위치로 맞춤)
    std::vector<float> DX11Renderer::Impl::MeasureCaretPositions(std::wstring_view text, const Core::TextStyle& style)
    {
        std::vector<float> positions(text.size() + 1, 0.0f);
        if (text.empty()) return positions;

        Core::TextStyle singleLineStyle{ style };
        singleLineStyle.m_wrap = Core::TextWrap::SINGLE_LINE;
        IDWriteTextLayout* layout{ CreateMeasureLayout(text, singleLineStyle, UNBOUNDED_LAYOUT_SIZE) };   // 캐시된 측정용 배치 (읽기만 함)

        // 1) 묶음 개수 → 2) 묶음별 너비 (첫 호출은 버퍼 부족이 정상)
        UINT32 clusterCount{};
        const HRESULT countResult{ layout->GetClusterMetrics(nullptr, 0, &clusterCount) };
        if (countResult != E_NOT_SUFFICIENT_BUFFER) ThrowIfFailed(countResult, "글자 위치 측정");

        std::vector<DWRITE_CLUSTER_METRICS> clusters(clusterCount);
        ThrowIfFailed(layout->GetClusterMetrics(clusters.data(), clusterCount, &clusterCount), "글자 위치 측정");

        std::size_t position{};
        float x{};
        for (const DWRITE_CLUSTER_METRICS& cluster : clusters)
        {
            const std::size_t clusterEnd{ std::min(position + cluster.length, text.size()) };
            for (std::size_t index{ position }; index < clusterEnd; ++index) positions[index] = x;

            x += cluster.width;
            position = clusterEnd;
        }
        for (std::size_t index{ position }; index < positions.size(); ++index) positions[index] = x;   // 끝 위치

        return positions;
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

    // 글꼴은 (크기, 굵기)별로 공유하므로 그릴 때마다 정렬 · 줄바꿈을 맞춤
    IDWriteTextFormat* DX11Renderer::Impl::PrepareTextFormat(const Core::TextStyle& style)
    {
        IDWriteTextFormat* textFormat{ GetTextFormat(style) };
        textFormat->SetTextAlignment(ToTextAlignment(style.m_align));
        textFormat->SetParagraphAlignment(ToParagraphAlignment(style.m_verticalAlign));
        textFormat->SetWordWrapping(ToWordWrapping(style.m_wrap));
        return textFormat;
    }

    // 측정 전용 배치 (정렬은 왼쪽 위 고정 → 아주 큰 배치 영역에서도 위치 계산이 흔들리지 않음)
    // 반환 포인터는 캐시가 소유 → 호출한 쪽은 바로 읽고 버림 (보관 · 수정 금지)
    IDWriteTextLayout* DX11Renderer::Impl::CreateMeasureLayout(std::wstring_view text, const Core::TextStyle& style, float maxWidth)
    {
        const float layoutWidth{ style.m_wrap == Core::TextWrap::WORD_WRAP ? std::max(maxWidth, 0.0f) : UNBOUNDED_LAYOUT_SIZE };   // 줄바꿈일 때만 너비 제한
        return GetTextLayout(text, style, LayoutPurpose::LAYOUT_MEASURE, layoutWidth, UNBOUNDED_LAYOUT_SIZE);   // 캐시에서 꺼내거나 새로 만듦
    }

    // 글자 배치 LRU 캐시: 있으면 맨 앞으로 옮겨 재사용, 없으면 만들어 맨 앞에 넣고 넘치면 맨 뒤(가장 오래 안 쓴 것)를 버림
    // 렌더러는 화면 스레드에서만 쓰임 (Direct2D 팩토리도 SINGLE_THREADED) → 잠금 없음
    IDWriteTextLayout* DX11Renderer::Impl::GetTextLayout(std::wstring_view text, const Core::TextStyle& style, LayoutPurpose purpose,
        float layoutWidth, float layoutHeight)
    {
        const bool isMeasure{ purpose == LayoutPurpose::LAYOUT_MEASURE };   // 측정용이면 정렬을 왼쪽 위로 고정

        TextLayoutKey key;                                                                         // 찾을 키 (문자열은 호출자 것을 잠깐 가리킴)
        key.m_text = text;                                                                         // 글자 내용
        key.m_purpose = purpose;                                                                   // 그리기 · 측정
        key.m_sizeKey = static_cast<int>(std::lround(style.m_size * FONT_SIZE_KEY_SCALE));         // 글꼴 캐시(GetTextFormat)와 같은 크기 키
        key.m_weight = style.m_weight;                                                             // 굵기
        key.m_align = isMeasure ? Core::TextAlign::LEADING : style.m_align;                        // 측정용은 왼쪽 고정 (스타일 정렬과 무관하게 결과가 같음)
        key.m_verticalAlign = isMeasure ? Core::VerticalAlign::ALIGN_TOP : style.m_verticalAlign;  // 측정용은 위 고정
        key.m_wrap = style.m_wrap;                                                                 // 줄바꿈
        key.m_widthBits = ToKeyBits(layoutWidth);                                                  // 너비 (반올림 없음)
        key.m_heightBits = ToKeyBits(layoutHeight);                                                // 높이 (반올림 없음)

        if (const auto found{ m_textLayoutLookup.find(key) }; found != m_textLayoutLookup.end())   // 캐시 적중
        {
            m_textLayoutCache.splice(m_textLayoutCache.begin(), m_textLayoutCache, found->second);  // 맨 앞으로 (노드는 그대로 → 키의 문자열 주소 유지)
            ++m_textLayoutStats.m_hitCount;                                                        // 적중 횟수
            return found->second->m_layout.Get();                                                  // 재사용
        }

        ++m_textLayoutStats.m_missCount;                                                           // 실패 횟수

        // 새 배치 만들기 (글꼴은 공유 객체라 정렬 · 줄바꿈을 먼저 맞춤 → 만든 배치가 그 값을 복사해 가짐)
        COMPtr<IDWriteTextLayout> layout;                                                          // 새 배치
        ThrowIfFailed(m_writeFactory->CreateTextLayout(text.data(), static_cast<UINT32>(text.size()), PrepareTextFormat(style),
            layoutWidth, layoutHeight, layout.ReleaseAndGetAddressOf()), "글자 배치");                // 실패하면 캐시는 그대로
        if (isMeasure)                                                                             // 측정용
        {
            layout->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);                               // 왼쪽 정렬 고정
            layout->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);                        // 위 정렬 고정
        }
        // 이후로 이 배치의 너비 · 높이 · 정렬은 바꾸지 않음 (키와 항상 일치)

        if (m_textLayoutCache.size() >= MAX_CACHED_TEXT_LAYOUTS)                                    // 가득 찼으면
        {
            m_textLayoutLookup.erase(m_textLayoutCache.back().m_key);                              // 조회 맵에서 먼저 지움 (키가 리스트 문자열을 가리키므로)
            m_textLayoutCache.pop_back();                                                          // 가장 오래 안 쓴 배치 버림
            ++m_textLayoutStats.m_evictCount;                                                      // 버림 횟수
        }

        m_textLayoutCache.emplace_front();                                                         // 맨 앞에 빈 칸
        CachedTextLayout& entry{ m_textLayoutCache.front() };                                      // 새 칸
        try
        {
            entry.m_text.assign(text);                                                             // 글자 내용 복사 (실패하면 아래 catch에서 칸 제거)
            entry.m_key = key;                                                                     // 키 값 복사
            entry.m_key.m_text = entry.m_text;                                                     // 키의 문자열을 칸 안 문자열로 바꿈 (호출자 버퍼에 매달리지 않게)
            entry.m_layout = std::move(layout);                                                    // 배치 소유권 넘김
            m_textLayoutLookup.emplace(entry.m_key, m_textLayoutCache.begin());                    // 조회 맵에 등록
        }
        catch (...)
        {
            m_textLayoutCache.pop_front();                                                         // 등록 실패 → 빈 칸 제거 (리스트 · 맵 불일치 방지)
            throw;                                                                                 // 다시 던짐
        }
        return entry.m_layout.Get();                                                               // 새 배치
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

    // 같은 (크기, 굵기) 글꼴은 한 번만 만들어 재사용 (반환 포인터는 캐시가 소유, 정렬 · 줄바꿈은 PrepareTextFormat에서)
    IDWriteTextFormat* DX11Renderer::Impl::GetTextFormat(const Core::TextStyle& style)
    {
        const std::pair key{ static_cast<int>(std::lround(style.m_size * FONT_SIZE_KEY_SCALE)), style.m_weight };
        if (const auto found{ m_textFormats.find(key) }; found != m_textFormats.end()) return found->second.Get();

        COMPtr<IDWriteTextFormat> textFormat;
        ThrowIfFailed(m_writeFactory->CreateTextFormat(Theme::FONT_FAMILY, nullptr, ToFontWeight(style.m_weight),
            DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, style.m_size, Theme::FONT_LOCALE,
            textFormat.ReleaseAndGetAddressOf()), "글꼴 생성");

        IDWriteTextFormat* rawFormat{ textFormat.Get() };
        m_textFormats.emplace(key, std::move(textFormat));
        return rawFormat;
    }

    // 진단 값 스냅숏 (횟수는 누적값 그대로, 칸 수는 지금 리스트 크기)
    TextLayoutCacheStats DX11Renderer::Impl::GetTextLayoutCacheStats() const noexcept
    {
        TextLayoutCacheStats stats{ m_textLayoutStats };      // 누적 횟수 복사
        stats.m_entryCount = m_textLayoutCache.size();        // 지금 칸 수
        return stats;                                         // 돌려줌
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