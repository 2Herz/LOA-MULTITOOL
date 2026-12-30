module;

#define NOMINMAX                  // min · max 매크로를 막음 (std::min · std::max와 충돌 방지)
#include <Windows.h>              // HRESULT · 오류 코드
#include <dwrite.h>               // DirectWrite (글꼴 · 글자 배치)

#pragma comment(lib, "dwrite.lib")

module LostArkMultiTool.Views.DX11TextLayout;

import std;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Views.DX11COM;        // COM 스마트 포인터 · 실패를 예외로
import LostArkMultiTool.Views.DX11Renderer;   // TextLayoutCacheStats
import LostArkMultiTool.Views.Theme;

namespace LostArkMultiTool::Views
{
    namespace
    {
        constexpr float FONT_SIZE_KEY_SCALE{ 10.0f };         // 글꼴 캐시 키: 크기를 0.1 단위 정수로
        constexpr float UNBOUNDED_LAYOUT_SIZE{ 100000.0f };   // 글자 측정용 배치 영역 (사실상 무제한, DIP)
        constexpr std::size_t MAX_CACHED_TEXT_LAYOUTS{ 1024 };   // 기억해 둘 글자 배치 수 (넘으면 가장 오래 안 쓴 것부터 버림)
        constexpr std::size_t HASH_COMBINE_GOLDEN{ 0x9E3779B97F4A7C15ull };   // 해시 섞기용 황금비 상수 (64비트, boost::hash_combine 방식)
        constexpr int HASH_COMBINE_LEFT_SHIFT{ 6 };            // 해시 섞기: 왼쪽 밀기 칸 수
        constexpr int HASH_COMBINE_RIGHT_SHIFT{ 2 };           // 해시 섞기: 오른쪽 밀기 칸 수
        constexpr float POSITIVE_ZERO{ 0.0f };                 // -0.0을 +0.0으로 맞출 때 쓰는 값 (비트 비교용)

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

    // ===== 실제 DirectWrite 구현 =====
    class DX11TextLayout::Impl
    {
    public:
        Impl();

        Impl(const Impl&) = delete;
        Impl& operator=(const Impl&) = delete;

        [[nodiscard]] Core::SizeF MeasureString(std::wstring_view text, const Core::TextStyle& style, float maxWidth);
        [[nodiscard]] std::vector<float> MeasureCaretPositions(std::wstring_view text, const Core::TextStyle& style);
        [[nodiscard]] TextLayoutCacheStats GetCacheStats() const noexcept;   // 글자 배치 캐시 진단 값
        [[nodiscard]] IDWriteTextFormat* GetTextFormat(const Core::TextStyle& style);
        [[nodiscard]] IDWriteTextFormat* PrepareTextFormat(const Core::TextStyle& style);
        [[nodiscard]] IDWriteTextLayout* CreateMeasureLayout(std::wstring_view text, const Core::TextStyle& style, float maxWidth);   // 반환 포인터는 캐시가 소유 (다음 배치 요청 전까지만 유효)
        [[nodiscard]] IDWriteTextLayout* GetTextLayout(std::wstring_view text, const Core::TextStyle& style, LayoutPurpose purpose,
            float layoutWidth, float layoutHeight);   // 같은 배치는 캐시에서 재사용 (반환 포인터는 캐시가 소유, 다음 배치 요청 전까지만 유효)

    private:
        // 글자 배치 캐시 한 칸 (LRU 리스트 노드에 들어감 → 조회 맵 키의 m_text가 이 칸의 문자열을 가리킴)
        struct CachedTextLayout
        {
            std::wstring m_text;                       // 글자 내용 (키가 가리키는 원본)
            TextLayoutKey m_key;                       // 이 칸의 키 (m_text는 위 문자열을 가리킴)
            COMPtr<IDWriteTextLayout> m_layout;        // DirectWrite 글자 배치 (만든 뒤 상태를 바꾸지 않음)
        };

        using TextLayoutList = std::list<CachedTextLayout>;   // 앞 = 최근에 쓴 것, 뒤 = 가장 오래 안 쓴 것

        COMPtr<IDWriteFactory> m_writeFactory;
        std::map<std::pair<int, Core::FontWeight>, COMPtr<IDWriteTextFormat>> m_textFormats;   // (크기 × 10, 굵기) → 글꼴
        TextLayoutList m_textLayoutCache;                                                       // 글자 배치 LRU 리스트 (장치와 무관 → 장치를 잃어도 유지)
        std::unordered_map<TextLayoutKey, TextLayoutList::iterator, TextLayoutKeyHash> m_textLayoutLookup;   // 키 → 리스트 칸 (리스트보다 뒤에 선언 → 먼저 소멸)
        TextLayoutCacheStats m_textLayoutStats;                                                 // 글자 배치 캐시 적중 · 실패 · 버림 횟수 (m_entryCount는 조회할 때 채움)
    };

    DX11TextLayout::Impl::Impl()
    {
        ThrowIfFailed(::DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
            reinterpret_cast<IUnknown**>(m_writeFactory.ReleaseAndGetAddressOf())), "DirectWrite 팩토리 생성");
    }

    Core::SizeF DX11TextLayout::Impl::MeasureString(std::wstring_view text, const Core::TextStyle& style, float maxWidth)
    {
        IDWriteTextLayout* layout{ CreateMeasureLayout(text, style, maxWidth) };   // 캐시된 측정용 배치 (읽기만 함)

        DWRITE_TEXT_METRICS metrics{};
        ThrowIfFailed(layout->GetMetrics(&metrics), "글자 크기 측정");
        return Core::SizeF{ metrics.widthIncludingTrailingWhitespace, metrics.height };
    }

    // 글자 경계마다 x 위치 (한 글자로 보이는 묶음(클러스터) 안쪽 위치는 묶음의 시작 위치로 맞춤)
    std::vector<float> DX11TextLayout::Impl::MeasureCaretPositions(std::wstring_view text, const Core::TextStyle& style)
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

    // 글꼴은 (크기, 굵기)별로 공유하므로 그릴 때마다 정렬 · 줄바꿈을 맞춤
    IDWriteTextFormat* DX11TextLayout::Impl::PrepareTextFormat(const Core::TextStyle& style)
    {
        IDWriteTextFormat* textFormat{ GetTextFormat(style) };
        textFormat->SetTextAlignment(ToTextAlignment(style.m_align));
        textFormat->SetParagraphAlignment(ToParagraphAlignment(style.m_verticalAlign));
        textFormat->SetWordWrapping(ToWordWrapping(style.m_wrap));
        return textFormat;
    }

    // 측정 전용 배치 (정렬은 왼쪽 위 고정 → 아주 큰 배치 영역에서도 위치 계산이 흔들리지 않음)
    // 반환 포인터는 캐시가 소유 → 호출한 쪽은 바로 읽고 버림 (보관 · 수정 금지)
    IDWriteTextLayout* DX11TextLayout::Impl::CreateMeasureLayout(std::wstring_view text, const Core::TextStyle& style, float maxWidth)
    {
        const float layoutWidth{ style.m_wrap == Core::TextWrap::WORD_WRAP ? std::max(maxWidth, 0.0f) : UNBOUNDED_LAYOUT_SIZE };   // 줄바꿈일 때만 너비 제한
        return GetTextLayout(text, style, LayoutPurpose::LAYOUT_MEASURE, layoutWidth, UNBOUNDED_LAYOUT_SIZE);   // 캐시에서 꺼내거나 새로 만듦
    }

    // 글자 배치 LRU 캐시: 있으면 맨 앞으로 옮겨 재사용, 없으면 만들어 맨 앞에 넣고 넘치면 맨 뒤(가장 오래 안 쓴 것)를 버림
    // 렌더러는 화면 스레드에서만 쓰임 (Direct2D 팩토리도 SINGLE_THREADED) → 잠금 없음
    IDWriteTextLayout* DX11TextLayout::Impl::GetTextLayout(std::wstring_view text, const Core::TextStyle& style, LayoutPurpose purpose,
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

    // 같은 (크기, 굵기) 글꼴은 한 번만 만들어 재사용 (반환 포인터는 캐시가 소유, 정렬 · 줄바꿈은 PrepareTextFormat에서)
    IDWriteTextFormat* DX11TextLayout::Impl::GetTextFormat(const Core::TextStyle& style)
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
    TextLayoutCacheStats DX11TextLayout::Impl::GetCacheStats() const noexcept
    {
        TextLayoutCacheStats stats{ m_textLayoutStats };      // 누적 횟수 복사
        stats.m_entryCount = m_textLayoutCache.size();        // 지금 칸 수
        return stats;                                         // 돌려줌
    }

    // ===== 공개 인터페이스 (구현은 Impl에 위임) =====
    DX11TextLayout::DX11TextLayout()
        : m_impl{ std::make_unique<Impl>() }
    {}

    DX11TextLayout::~DX11TextLayout() = default;

    void* DX11TextLayout::PrepareTextFormat(const Core::TextStyle& style)
    {
        return m_impl->PrepareTextFormat(style);
    }

    void* DX11TextLayout::GetDrawLayout(std::wstring_view text, const Core::TextStyle& style, float layoutWidth, float layoutHeight)
    {
        return m_impl->GetTextLayout(text, style, LayoutPurpose::LAYOUT_DRAW, layoutWidth, layoutHeight);
    }

    Core::SizeF DX11TextLayout::MeasureString(std::wstring_view text, const Core::TextStyle& style, float maxWidth)
    {
        return m_impl->MeasureString(text, style, maxWidth);
    }

    std::vector<float> DX11TextLayout::MeasureCaretPositions(std::wstring_view text, const Core::TextStyle& style)
    {
        return m_impl->MeasureCaretPositions(text, style);
    }

    TextLayoutCacheStats DX11TextLayout::GetCacheStats() const noexcept
    {
        return m_impl->GetCacheStats();
    }
}
