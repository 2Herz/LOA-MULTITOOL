export module LostArkMultiTool.Views.ViewCommon;   // 탭 화면 공용 도우미 모듈

import std;                                // std::vector · std::wstring · std::span
import LostArkMultiTool.Views.PageLayout;   // 카드 테두리와 표 사이 간격

// 탭 화면 여러 개가 함께 쓰는 작은 도우미 (입력칸 글자 판별 · 목록 항목 · 열 번호 · 카드 너비)
// 각 화면 .cpp에 똑같이 들어 있던 것을 한곳에 모음 (결과는 예전과 같음)
export namespace LostArkMultiTool::Views::ViewCommon
{
    // ===== 입력칸에 받을 글자 =====
    [[nodiscard]] bool IsDigitCharacter(wchar_t character) noexcept;     // 숫자만
    [[nodiscard]] bool IsIntegerCharacter(wchar_t character) noexcept;   // 숫자 · 콤마
    [[nodiscard]] bool IsDecimalCharacter(wchar_t character) noexcept;   // 숫자 · 콤마 · 소수점

    // 글자 배열 → 콤보 상자 항목
    [[nodiscard]] std::vector<std::wstring> MakeItems(std::span<const std::wstring_view> texts);

    // 열 열거값 → 열 번호
    template <typename Column>
    [[nodiscard]] constexpr std::size_t ToColumn(Column column) noexcept
    {
        return static_cast<std::size_t>(column);   // 열거 값 그대로
    }

    // 열 너비 합 + 카드 테두리와 표 사이 = 글자가 잘리지 않는 카드 너비
    template <std::size_t Count>
    [[nodiscard]] constexpr float GetCardWidth(const std::array<float, Count>& widths) noexcept   // 표 카드 최소 너비
    {
        float width{ PageLayout::GRID_CARD_INSET + PageLayout::GRID_CARD_INSET };   // 좌우 여백
        for (const float columnWidth : widths) width += columnWidth;                // 열 너비
        return width;   // 필요한 카드 너비
    }
}
