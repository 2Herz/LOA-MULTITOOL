module LostArkMultiTool.Views.TrackerCommon;

// 낙원력 트래커 매니저 구현 파일들이 함께 쓰는 글자 변환 정의 (Tracker_Manager.cpp에서 옮김, 동작은 그대로)

import std;

namespace LostArkMultiTool::Views::TrackerCommon
{
    namespace
    {
        constexpr std::wstring_view DATE_LABEL_FORMAT{ L"{:02}/{:02}({})" };
        constexpr std::array<std::wstring_view, 7> WEEKDAY_NAMES{ L"일", L"월", L"화", L"수", L"목", L"금", L"토" };   // c_encoding 순서 (일요일 = 0)
    }

    // "11/12(수)"
    std::wstring ToDateLabel(const std::chrono::year_month_day& date)
    {
        const std::chrono::weekday weekday{ std::chrono::sys_days{ date } };
        return std::format(DATE_LABEL_FORMAT, static_cast<unsigned>(date.month()), static_cast<unsigned>(date.day()),
            WEEKDAY_NAMES.at(weekday.c_encoding()));
    }
}
