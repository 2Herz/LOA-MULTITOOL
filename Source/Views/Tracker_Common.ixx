export module LostArkMultiTool.Views.TrackerCommon;

import std;

// 낙원력 트래커 매니저의 구현 파일들(Tracker_Manager*.cpp)이 함께 쓰는 상수 · 글자 변환
// 낙원력 트래커 매니저 구현 파일만 import함 → 다른 모듈은 쓰지 않음
export namespace LostArkMultiTool::Views::TrackerCommon
{
    inline constexpr std::size_t NEXT_WEEK_STEP{ 1 };   // 다음 주차 = 지금 주차 번호 + 1

    // 날짜 → "11/12(수)"
    [[nodiscard]] std::wstring ToDateLabel(const std::chrono::year_month_day& date);
}
