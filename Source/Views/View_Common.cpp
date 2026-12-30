module LostArkMultiTool.Views.ViewCommon;   // 탭 화면 공용 도우미 구현 파일

import std;

namespace LostArkMultiTool::Views::ViewCommon   // 공용 도우미 네임스페이스
{
    // 숫자만
    bool IsDigitCharacter(wchar_t character) noexcept
    {
        return character >= L'0' && character <= L'9';   // 0 ~ 9
    }

    // 숫자 · 콤마
    bool IsIntegerCharacter(wchar_t character) noexcept
    {
        return IsDigitCharacter(character) || character == L',';   // 천 단위 콤마 허용
    }

    // 숫자 · 콤마 · 소수점
    bool IsDecimalCharacter(wchar_t character) noexcept
    {
        return IsIntegerCharacter(character) || character == L'.';   // 소수점까지 허용
    }

    // 글자 배열 → 콤보 상자 항목
    std::vector<std::wstring> MakeItems(std::span<const std::wstring_view> texts)
    {
        return std::vector<std::wstring>(texts.begin(), texts.end());   // 글자 그대로 복사
    }
}
