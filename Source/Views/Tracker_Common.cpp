module LostArkMultiTool.Views.TrackerCommon;

// 낙원력 트래커 매니저 구현 파일들이 함께 쓰는 글자 변환 정의 (Tracker_Manager.cpp에서 옮김, 동작은 그대로)

import std;
import LostArkMultiTool.Core.TextTools;   // 날짜 글자 (공용)

namespace LostArkMultiTool::Views::TrackerCommon
{
    // "11/12(수)"
    std::wstring ToDateLabel(const std::chrono::year_month_day& date)
    {
        return Core::TextTools::ToDateLabel(date);   // 공용 변환 (시즌 기간 대화상자와 같은 글자)
    }
}
