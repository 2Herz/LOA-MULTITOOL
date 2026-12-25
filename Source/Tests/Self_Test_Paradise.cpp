module LostArkMultiTool.Core.SelfTest.Checks;  // 자체 검사 · 낙원력

import std;  // 표준 라이브러리
import LostArkMultiTool.Core.SelfTest.Support;  // 검사 공통 도구
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Models.Season;  // 낙원력 이번 주차 계산
import LostArkMultiTool.Models.WeeklyRecord;  // 낙원력 손 입력 기록
import LostArkMultiTool.Views.TrackerManager;  // 탭 매니저 헤드리스 생성 검사

namespace LostArkMultiTool::Core::SelfTest  // 자체 검사 네임스페이스
{
    // 낙원력 이번 주차 (v1.10.7): 지난 시즌 4 기간(2026.9.9 수 ~ 12.16)으로 계산, 수요일 06시(게임 날짜)에 다음 주차
    void CheckParadiseWeek(Reporter& reporter)
    {
        Models::Season live;                                                       // 계산용 시즌 (지난 시즌 4)
        live.SetPeriod(Core::APPConstants::PREVIOUS_SEASON_START, Core::APPConstants::PREVIOUS_SEASON_END);
        const auto weekOf = [&live](int year, unsigned month, unsigned day)        // 그날의 주차 번호 (1부터, 없으면 0)
            {
                const auto index = live.FindWeekIndex(std::chrono::year_month_day{ std::chrono::year{ year }, std::chrono::month{ month }, std::chrono::day{ day } });
                return index ? static_cast<int>(*index) + 1 : 0;
            };
        const int first = weekOf(2026, 9, 9);                                      // 시즌 첫날
        const int now = weekOf(2026, 11, 28);                                      // 11/28 (토)
        const int tuesday = weekOf(2026, 12, 1);                                   // 다음 주 화요일 (아직 12주차)
        const int wednesday = weekOf(2026, 12, 2);                                 // 다음 주 수요일 (13주차)
        reporter.Check(first == 1 && now == 12 && tuesday == 12 && wednesday == 13, "낙원력 이번 주차 (9/9 → 1주차 · 11/28 → 12주차 · 12/2 수요일 → 13주차)",
            std::format("{} · {} · {} · {}", first, now, tuesday, wednesday));
    }

    // 낙원 시즌 5 (12/23 공지): 12주 · 12/23 1주차 · 12/30 2주차 · 3/16 12주차 · 3/17 없음
    void CheckParadiseSeasonFive(Reporter& reporter)
    {
        constexpr std::size_t SEASON_FIVE_WEEKS{ 12 };                             // 시즌 5 주차 수
        Models::Season live;                                                       // 계산용 시즌 (시즌 5)
        live.SetPeriod(Core::APPConstants::LIVE_SEASON_START, Core::APPConstants::LIVE_SEASON_END);
        const auto weekOf = [&live](int year, unsigned month, unsigned day)        // 그날의 주차 번호 (1부터, 없으면 0)
            {
                const auto index = live.FindWeekIndex(std::chrono::year_month_day{ std::chrono::year{ year }, std::chrono::month{ month }, std::chrono::day{ day } });
                return index ? static_cast<int>(*index) + 1 : 0;
            };
        const int eve = weekOf(2026, 12, 22);                                      // 시즌 전날 (없음)
        const int first = weekOf(2026, 12, 23);                                    // 시즌 첫날
        const int tuesday = weekOf(2026, 12, 29);                                  // 첫 화요일 (아직 1주차)
        const int wednesday = weekOf(2026, 12, 30);                                // 다음 수요일 (2주차)
        const int last = weekOf(2027, 3, 16);                                      // 마지막 날
        const int after = weekOf(2027, 3, 17);                                     // 점검일 (없음)
        reporter.Check(live.GetPeriodWeekCount() == SEASON_FIVE_WEEKS && Core::APPConstants::LIVE_SEASON_NUMBER == 5 && Core::APPConstants::PREVIOUS_SEASON_NUMBER == 4
            && eve == 0 && first == 1 && tuesday == 1 && wednesday == 2 && last == static_cast<int>(SEASON_FIVE_WEEKS) && after == 0,
            "낙원 시즌 5 경계 (12주 · 12/22 없음 · 12/23 1주차 · 12/29 1주차 · 12/30 2주차 · 3/16 12주차 · 3/17 없음)",
            std::format("{}주 · {} · {} · {} · {} · {} · {}", live.GetPeriodWeekCount(), eve, first, tuesday, wednesday, last, after));
    }

    // 낙원력 손 입력 (화면 인식 제거 후): 주차 추가 · 점수 기록 · 0 이하는 미기록 (메모리에서만, 저장 파일은 건드리지 않음)
    void CheckParadiseManualInput(Reporter& reporter)
    {
        constexpr double SAMPLE_SCORE{ 29492422.0 };                               // 손으로 넣은 낙원력
        Models::Season season;                                                     // 계산용 시즌 (저장 안 함)
        season.AddWeek();                                                          // 1주차
        season.AddWeek();                                                          // 2주차
        auto& records = season.GetRecords();                                       // 주차 기록
        const bool isWeeks = records.size() == 2 && records[0].GetWeekNumber() == 1 && records[1].GetWeekNumber() == 2;   // 주차 번호
        records[1].SetScore("테스트", SAMPLE_SCORE);                               // 손 입력
        const bool isStored = records[1].GetScore("테스트") == SAMPLE_SCORE && records[0].GetScore("테스트") == 0.0;   // 그 주차에만 저장
        records[1].SetScore("테스트", 0.0);                                        // 0 → 미기록
        const bool isCleared = records[1].GetScores().empty();                     // 지워짐
        reporter.Check(isWeeks && isStored && isCleared, "낙원력 손 입력 (주차 추가 · 점수 기록 · 0은 미기록)",
            std::format("{} · {} · {}", isWeeks, isStored, isCleared));
    }
}
