module LostArkMultiTool.Core.TextTools;

import std;                                  // std::wstring · std::exception
import LostArkMultiTool.Core.TextEncoding;   // UTF-8 → UTF-16

namespace LostArkMultiTool::Core::TextTools
{
    namespace
    {
        constexpr std::wstring_view IGNORED_SPACES{ L" \t" };                     // 이름을 비교할 때 무시하는 글자 (띄어쓰기 차이)
        constexpr std::wstring_view UNKNOWN_ERROR_TEXT{ L"(알 수 없는 오류)" };   // 메시지를 바꿀 수 없을 때

        // ===== 날짜 키 "yyyy-MM-dd" → 그래프 글자 "MM/dd" =====
        constexpr std::size_t DATE_KEY_LENGTH{ 10 };           // 날짜 키 글자 수
        constexpr std::size_t DATE_KEY_MONTH_POSITION{ 5 };    // 월이 시작하는 자리
        constexpr std::size_t DATE_KEY_DAY_POSITION{ 8 };      // 일이 시작하는 자리
        constexpr std::size_t DATE_PART_LENGTH{ 2 };           // 월 · 일 글자 수
        constexpr wchar_t CHART_DATE_SEPARATOR{ L'/' };        // 월과 일 사이 글자

        // ===== 날짜 → "11/12(수)" =====
        constexpr std::wstring_view DATE_LABEL_FORMAT{ L"{:02}/{:02}({})" };   // 월 · 일 · 요일
        constexpr std::array<std::wstring_view, 7> WEEKDAY_NAMES{ L"일", L"월", L"화", L"수", L"목", L"금", L"토" };   // c_encoding 순서 (일요일 = 0)
    }

    // 양 끝에서 characters에 든 글자를 뺀 부분
    std::wstring_view TrimSpaces(std::wstring_view text, std::wstring_view characters) noexcept
    {
        const std::size_t first{ text.find_first_not_of(characters) };   // 첫 번째 남길 글자 위치
        if (first == std::wstring_view::npos) return {};                 // 모두 지울 글자면 빈 글자

        const std::size_t last{ text.find_last_not_of(characters) };     // 마지막 남길 글자 위치
        return text.substr(first, last - first + 1);                     // 양 끝을 뺀 부분
    }

    // 띄어쓰기를 뺀 글자
    std::wstring RemoveSpaces(std::wstring_view text)
    {
        std::wstring compact;              // 결과
        compact.reserve(text.size());      // 미리 확보
        for (const wchar_t character : text)   // 글자마다
        {
            if (!IGNORED_SPACES.contains(character)) compact.push_back(character);   // 공백 · 탭은 건너뜀
        }
        return compact;   // 띄어쓰기를 뺀 글자
    }

    // UTF-8 → 화면 문구 (변환할 수 없으면 기본 문구)
    std::wstring ToWideMessage(std::string_view message)
    {
        try
        {
            return TextEncoding::UTF8ToWide(message);   // 정상 변환
        }
        catch (const std::exception&)
        {
            return std::wstring{ UNKNOWN_ERROR_TEXT };   // 변환 함수가 실패했을 때만 (깨진 글자는 대체 글자로 바뀌어 여기로 오지 않음)
        }
    }

    // 저장 키 → 그래프 글자 (길이가 다르면 그대로)
    std::wstring ToChartDateLabel(std::string_view dateKey)
    {
        const std::wstring wideKey{ TextEncoding::UTF8ToWide(dateKey) };   // UTF-8 → 화면 글자
        if (wideKey.size() != DATE_KEY_LENGTH) return wideKey;             // 길이가 다르면 그대로 표시

        std::wstring label{ wideKey.substr(DATE_KEY_MONTH_POSITION, DATE_PART_LENGTH) };   // 월
        label.push_back(CHART_DATE_SEPARATOR);                                              // 구분 글자
        label += wideKey.substr(DATE_KEY_DAY_POSITION, DATE_PART_LENGTH);                   // 일
        return label;                                                                       // "12/25"
    }

    // 날짜 → "11/12(수)"
    std::wstring ToDateLabel(const std::chrono::year_month_day& date)
    {
        const std::chrono::weekday weekday{ std::chrono::sys_days{ date } };   // 요일
        return std::format(DATE_LABEL_FORMAT, static_cast<unsigned>(date.month()), static_cast<unsigned>(date.day()),   // 두 자리 월 · 일
            WEEKDAY_NAMES.at(weekday.c_encoding()));                           // 요일 이름 (경계 검사)
    }
}