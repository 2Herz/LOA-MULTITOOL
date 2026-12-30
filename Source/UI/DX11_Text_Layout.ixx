export module LostArkMultiTool.Views.DX11TextLayout;

import std;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Views.DX11Renderer;   // TextLayoutCacheStats (진단 값)

// DX11 렌더러의 글자 부분: 글꼴 재사용 · 글자 배치 LRU 캐시 · 글자 측정 (DX11_Renderer.cpp에서 옮김, 동작은 그대로)
// DirectWrite 객체는 void*로 주고받음 → Windows 타입은 구현 파일 안에만 둠
export namespace LostArkMultiTool::Views
{
    // 렌더러 하나마다 따로 가짐 (화면 스레드에서만 씀), DirectWrite는 그래픽 장치와 무관해서 장치를 잃어도 그대로 둠
    class DX11TextLayout final
    {
    public:
        DX11TextLayout();    // DirectWrite 팩토리 생성 (실패하면 예외)
        ~DX11TextLayout();   // 배치 · 글꼴 · 팩토리 해제

        DX11TextLayout(const DX11TextLayout&) = delete;
        DX11TextLayout& operator=(const DX11TextLayout&) = delete;

        // 정렬 · 줄바꿈을 맞춘 글꼴 (IDWriteTextFormat*, 소유는 이 객체)
        [[nodiscard]] void* PrepareTextFormat(const Core::TextStyle& style);

        // 그리기용 글자 배치 (IDWriteTextLayout*, 소유는 캐시 → 다음 배치 요청 전까지만 유효, 수정 금지)
        [[nodiscard]] void* GetDrawLayout(std::wstring_view text, const Core::TextStyle& style, float layoutWidth, float layoutHeight);

        [[nodiscard]] Core::SizeF MeasureString(std::wstring_view text, const Core::TextStyle& style, float maxWidth);                  // 글자 크기
        [[nodiscard]] std::vector<float> MeasureCaretPositions(std::wstring_view text, const Core::TextStyle& style);                   // 글자 경계마다 x 위치
        [[nodiscard]] TextLayoutCacheStats GetCacheStats() const noexcept;                                                              // 캐시 진단 값

    private:
        class Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
