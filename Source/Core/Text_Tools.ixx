export module LostArkMultiTool.Core.TextTools;

import std;   // std::wstring · std::wstring_view · std::chrono

// 여러 탭이 똑같이 갖고 있던 작은 글자 도우미 (공백 정리 · 화면 문구 변환 · 날짜 글자)
// 각 매니저 .cpp의 익명 함수를 한곳에 모음 (결과 글자는 예전과 같음)
export namespace LostArkMultiTool::Core::TextTools
{
    // 이름 양 끝에서 지울 글자 (일반 공백 · 전각 공백)
    inline constexpr std::wstring_view NAME_SPACES{ L" \u3000" };

    // 양 끝에서 characters에 든 글자를 뺀 부분 (모두 지울 글자면 빈 글자, 돌려준 글자는 text를 가리킴)
    [[nodiscard]] std::wstring_view TrimSpaces(std::wstring_view text, std::wstring_view characters = NAME_SPACES) noexcept;

    // 띄어쓰기(공백 · 탭)를 모두 뺀 글자 ("아드 레날린" → "아드레날린", 검색어 · 이름 비교용)
    [[nodiscard]] std::wstring RemoveSpaces(std::wstring_view text);

    // 예외 메시지 · 저장 글자(UTF-8) → 화면 문구 (변환할 수 없으면 "(알 수 없는 오류)")
    [[nodiscard]] std::wstring ToWideMessage(std::string_view message);

    // 저장 키 "yyyy-MM-dd" → 그래프 글자 "MM/dd" (길이가 다르면 그대로)
    [[nodiscard]] std::wstring ToChartDateLabel(std::string_view dateKey);

    // 날짜 → "11/12(수)"
    [[nodiscard]] std::wstring ToDateLabel(const std::chrono::year_month_day& date);
}