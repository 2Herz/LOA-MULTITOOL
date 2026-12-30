module LostArkMultiTool.Views.TrackerManager;

// 낙원력 트래커 매니저 중 화면 갱신: 시즌 목록 · 표 · 통계 · 그래프 · 히어로 띠 · 캐릭터별 목록 · 오버레이 요약 (Tracker_Manager.cpp에서 나눔)

import std;
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Core.GrowthCalculator;
import LostArkMultiTool.Core.GrowthDataRepository;
import LostArkMultiTool.Core.LocalTime;
import LostArkMultiTool.Core.NumberFormat;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Core.RosterService;
import LostArkMultiTool.Core.TextTools;   // 화면 문구 (탭 공용)
import LostArkMultiTool.Models.CharacterInfo;
import LostArkMultiTool.Models.GrowthData;
import LostArkMultiTool.Models.Season;
import LostArkMultiTool.Models.WeeklyRecord;
import LostArkMultiTool.Views.PageLayout;
import LostArkMultiTool.Views.Theme;
import LostArkMultiTool.Views.TrackerCommon;   // 함께 쓰는 상수 · 날짜 글자
import LostArkMultiTool.Views.TrackerView;
import LostArkMultiTool.Views.UI.LineChart;

namespace LostArkMultiTool::Views
{
    using namespace TrackerCommon;        // 함께 쓰는 상수 · 함수 (NEXT_WEEK_STEP · ToDateLabel)
    using Core::TextTools::ToWideMessage;   // 저장 글자(UTF-8) → 화면 문구

    namespace
    {
        constexpr double UNRECORDED_SCORE{ 0.0 };
        constexpr std::size_t FIRST_WEEK_INDEX{ 0 };

        // ===== 표 · 그래프 문구 =====
        constexpr std::wstring_view WEEK_LABEL_FORMAT{ L"{}주차" };              // 표의 주차 열
        constexpr std::wstring_view CHART_LABEL_FORMAT{ L"{}주" };               // 그래프 x축
        constexpr std::wstring_view CHARACTER_HEADER_FORMAT{ L"{}\n(Lv.{})" };   // 현재 원정대 열: 직업 + 레벨 (원본과 같음)
        constexpr std::wstring_view PAST_CHARACTER_HEADER_FORMAT{ L"{}\n(원정대 제외)" };   // 원정대에서 빠졌지만 기록이 있는 캐릭터
        constexpr std::wstring_view OVERLAY_WEEK_FORMAT{ L"{}주차" };   // 인게임 오버레이 낙원력 패널 주차 이름
        constexpr std::wstring_view CHART_TITLE_FORMAT{ L"{} · 주차별 평균 낙원력" };

        // ===== 히어로 · KPI · 시즌 요약 · 목록 =====
        constexpr std::size_t ROSTER_TREND_WEEKS{ 12 };                    // 목록 추이 선에 쓰는 최근 기록 수
        constexpr int AVERAGE_DECIMALS{ 0 };
        constexpr int CARD_RATE_DECIMALS{ 1 };
        constexpr std::wstring_view NO_VALUE_TEXT{ L"-" };                 // 기록이 없을 때 큰 값
        constexpr std::wstring_view NO_RECORD_TEXT{ L"기록 없음" };
        constexpr std::wstring_view PLUS_TEXT{ L"+" };
        constexpr std::wstring_view HERO_LABEL{ L"이번 주 진행" };                              // 히어로 이름 (이번 주차가 없을 때)
        constexpr std::wstring_view HERO_WEEK_FORMAT{ L"이번 주 진행 · {}" };                    // 이번 주차
        constexpr std::wstring_view HERO_LAST_WEEK_FORMAT{ L"마지막 주차 진행 · {}" };            // 게임 시즌이 끝난 시즌 (오버레이 패널과 같은 주차)
        constexpr std::wstring_view HERO_VALUE_FORMAT{ L"{} / {}명" };                           // 입력한 수 / 원정대 수
        constexpr std::wstring_view HERO_LEFT_FORMAT{ L"{}명 남음" };                            // 아직 안 한 수
        constexpr std::wstring_view HERO_DONE_TEXT{ L"모두 입력했어요" };                         // 남은 캐릭터 없음
        constexpr std::wstring_view HERO_NO_ROSTER_VALUE{ L"원정대 없음" };                       // 캐릭터가 없음
        constexpr std::wstring_view HERO_NO_ROSTER_SUB{ L"[원정대 동기화]로 불러와 주세요" };      // 다음에 할 일
        constexpr std::wstring_view HERO_NO_WEEK_VALUE{ L"이번 주차 없음" };                      // 이번 주차 행이 없음
        constexpr std::wstring_view HERO_ADD_WEEK_SUB{ L"[주차 추가]를 눌러 주세요" };            // 기간 없는 시즌
        constexpr std::wstring_view HERO_BEFORE_SUB{ L"시즌 시작 전이에요" };                     // 기간 있는 시즌: 시작 전
        constexpr std::wstring_view HERO_ENDED_SUB{ L"시즌이 끝났어요" };                         // 기간 있는 시즌: 종료
        constexpr std::wstring_view KPI_AVERAGE_LABEL{ L"원정대 평균" };                          // KPI 1
        constexpr std::wstring_view KPI_BEST_LABEL{ L"가장 높은 낙원력" };                        // KPI 2
        constexpr std::wstring_view KPI_GROWTH_LABEL{ L"주차 총합 증감" };                        // KPI 3
        constexpr std::wstring_view KPI_DEADLINE_LABEL{ L"마감까지" };                            // KPI 4
        constexpr std::wstring_view KPI_RATE_WEEK_FORMAT{ L"{}% · {}주차" };                      // 평균 증감률 · 주차
        constexpr std::wstring_view KPI_VS_PREVIOUS_FORMAT{ L"{}주차 · 전주 대비" };               // 총합 증감 설명
        constexpr std::wstring_view KPI_DEADLINE_FORMAT{ L"{} 05:59까지" };                       // 마감 날짜
        constexpr std::wstring_view KPI_NO_PERIOD_TEXT{ L"기간 없는 시즌" };                       // 마감이 없음
        constexpr std::wstring_view KPI_NO_WEEK_TEXT{ L"입력 중인 주차 없음" };                    // 시작 전 · 종료
        constexpr std::wstring_view LEFT_DAYS_FORMAT{ L"{}일 {}시간" };                           // 하루 이상 남음
        constexpr std::wstring_view LEFT_HOURS_FORMAT{ L"{}시간 {}분" };                          // 하루 안
        constexpr std::wstring_view LEFT_MINUTES_FORMAT{ L"{}분" };                               // 한 시간 안
        constexpr std::wstring_view SUMMARY_COUNT_LABEL{ L"원정대 캐릭터" };                      // 시즌 요약 1
        constexpr std::wstring_view SUMMARY_WEEKS_LABEL{ L"기록한 주차" };                        // 시즌 요약 2
        constexpr std::wstring_view SUMMARY_BEST_LABEL{ L"시즌 최고 평균" };                      // 시즌 요약 3
        constexpr std::wstring_view SUMMARY_COUNT_FORMAT{ L"{}개" };                              // 캐릭터 수
        constexpr std::wstring_view SUMMARY_WEEKS_FORMAT{ L"{}주" };                              // 주차 수
        constexpr std::wstring_view SUMMARY_BEST_FORMAT{ L"{} ({}주차)" };                        // 평균 · 주차
        constexpr std::wstring_view ROSTER_DETAIL_FORMAT{ L"{} · Lv.{}" };
        constexpr std::wstring_view ROSTER_PAST_TEXT{ L"원정대 제외" };
        constexpr std::wstring_view CHART_EMPTY_FORMAT{ L"{} · 아직 기록이 없어요 · 주차 칸에 입력해 주세요" };   // 그래프 카드 제목 (시즌에 기록이 없을 때)
        constexpr std::size_t MIN_COMPARE_COUNT{ 2 };                      // 직전 대비를 계산할 수 있는 최소 기록 수

        // 이번 주차 번호 (0부터): 기간 있는 시즌은 그 기간, 기간 없는 시즌은 지금 게임 시즌 기간(LIVE_SEASON_*)으로 계산 (수요일 06시에 바뀜)
        // 기간 없이 기록한 시즌 4는 예전 시즌 4 기간(PREVIOUS_SEASON_*)으로 계산 → 시즌 5가 시작돼도 시즌 4 기록 · 주차가 1주차로 바뀌지 않음
        [[nodiscard]] std::optional<std::size_t> FindThisWeekIndex(const Models::Season& season)
        {
            const auto today = Core::LocalTime::GetGameToday();                            // 06시 기준 오늘
            if (season.HasPeriod()) return season.FindWeekIndex(today);                     // 시즌 기간
            const bool isPreviousSeason{ season.GetSeasonNumber() == Core::APPConstants::PREVIOUS_SEASON_NUMBER };   // 시즌 4인지
            Models::Season live;                                                            // 게임 시즌 기간 (계산용)
            if (isPreviousSeason) live.SetPeriod(Core::APPConstants::PREVIOUS_SEASON_START, Core::APPConstants::PREVIOUS_SEASON_END);   // 시즌 4: 9/9 ~ 12/16
            else live.SetPeriod(Core::APPConstants::LIVE_SEASON_START, Core::APPConstants::LIVE_SEASON_END);                          // 그 밖: 지금 시즌 (시즌 5: 12/23 ~ 3/16)
            return live.FindWeekIndex(today);                                               // 시즌 시작일부터 몇 번째 주 (끝났으면 nullopt)
        }

        // Core::LocalTime::MakeTimestamp "yyyyMMdd_HHmmss"의 자리 (시작 위치)
        constexpr std::size_t STAMP_YEAR{ 0 };            // 연도
        constexpr std::size_t STAMP_MONTH{ 4 };           // 월
        constexpr std::size_t STAMP_DAY{ 6 };             // 일
        constexpr std::size_t STAMP_HOUR{ 9 };            // 시
        constexpr std::size_t STAMP_MINUTE{ 11 };         // 분
        constexpr std::size_t STAMP_YEAR_LENGTH{ 4 };     // 연도 글자 수
        constexpr std::size_t STAMP_FIELD_LENGTH{ 2 };    // 나머지 글자 수

        // 이 PC의 지금 날짜 · 시각 (분 단위, 날짜와 시각을 한 번에 읽어 자정에도 어긋나지 않음)
        [[nodiscard]] std::chrono::sys_time<std::chrono::minutes> ReadLocalMinutes()
        {
            const std::string stamp{ Core::LocalTime::MakeTimestamp() };                      // "20261225_083015"
            const auto read{ [&stamp](std::size_t offset, std::size_t length)                 // 숫자 한 칸
            {
                int value{};                                                                  // 결과
                static_cast<void>(std::from_chars(stamp.data() + offset, stamp.data() + offset + length, value));   // 형식이 고정이라 실패하지 않음
                return value;                                                                 // 숫자
            } };
            const std::chrono::year_month_day date{ std::chrono::year{ read(STAMP_YEAR, STAMP_YEAR_LENGTH) },   // 연 · 월 · 일
                std::chrono::month{ static_cast<unsigned>(read(STAMP_MONTH, STAMP_FIELD_LENGTH)) }, std::chrono::day{ static_cast<unsigned>(read(STAMP_DAY, STAMP_FIELD_LENGTH)) } };   // 날짜
            return std::chrono::sys_days{ date } + std::chrono::hours{ read(STAMP_HOUR, STAMP_FIELD_LENGTH) } + std::chrono::minutes{ read(STAMP_MINUTE, STAMP_FIELD_LENGTH) };         // 날짜 + 시각
        }

        // 마감(그날 오전 6시)까지 남은 시간 "5일 21시간" · "3시간 20분" · "20분"
        [[nodiscard]] std::wstring MakeTimeLeft(const std::chrono::year_month_day& deadline)
        {
            const auto end{ std::chrono::sys_days{ deadline } + std::chrono::hours{ Core::APPConstants::DAILY_RESET_HOUR } };           // 마감 시각
            const std::chrono::minutes left{ std::max(std::chrono::minutes{ end - ReadLocalMinutes() }, std::chrono::minutes{ 0 }) };   // 지났으면 0
            const auto days{ std::chrono::duration_cast<std::chrono::days>(left) };                                                     // 일
            const auto hours{ std::chrono::duration_cast<std::chrono::hours>(left - days) };                                            // 나머지 시간
            const auto minutes{ std::chrono::duration_cast<std::chrono::minutes>(left - days - hours) };                                // 나머지 분
            if (days.count() > 0) return std::format(LEFT_DAYS_FORMAT, days.count(), hours.count());                                    // 하루 이상
            if (hours.count() > 0) return std::format(LEFT_HOURS_FORMAT, hours.count(), minutes.count());                               // 하루 안
            return std::format(LEFT_MINUTES_FORMAT, minutes.count());                                                                   // 한 시간 안
        }

        // 현재 원정대 열 머리글: 직업이 없으면 이름으로 (원본 "{직업}\n(Lv.{레벨})")
        [[nodiscard]] std::wstring MakeCharacterHeader(const Models::CharacterInfo& character)
        {
            const std::optional<std::string>& className{ character.GetCharacterClassName() };
            const std::wstring title{ ToWideMessage(className.has_value() && !className->empty() ? *className : character.GetCharacterName()) };
            const double level{ character.GetNumericItemLevel() };
            return std::format(CHARACTER_HEADER_FORMAT, title, level);
        }

        // "+384,520" / "-1,200" 숫자 글자 (0 이하는 부호 없이 FormatNumber가 "-"를 붙임)
        [[nodiscard]] std::wstring FormatSigned(double value, int decimals)
        {
            return std::wstring{ value > 0.0 ? PLUS_TEXT : std::wstring_view{} } + Core::NumberFormat::FormatNumber(value, decimals);
        }

        // 증감 글자 색 (상승 · 하락 · 변동 없음 회색)
        [[nodiscard]] Core::Color PickChangeColor(double value) noexcept
        {
            if (value > 0.0) return Theme::SPARKLINE_UP_COLOR;
            return value < 0.0 ? Theme::SPARKLINE_DOWN_COLOR : Theme::MUTED_TEXT_COLOR;
        }

        // 평균이 기록된 주차 번호 (오래된 것부터)
        [[nodiscard]] std::vector<std::size_t> FindRecordedWeeks(const Core::GrowthCalculator& calculator, const std::vector<Models::WeeklyRecord>& records)
        {
            std::vector<std::size_t> recorded;   // 결과
            for (std::size_t weekIndex{}; weekIndex < records.size(); ++weekIndex)   // 주차마다
            {
                if (calculator.GetAverage(records[weekIndex]) > UNRECORDED_SCORE) recorded.push_back(weekIndex);   // 기록이 있는 주차만
            }
            return recorded;   // 기록된 주차
        }

        // 히어로: 이번 주차를 입력한 캐릭터 수 (오버레이 낙원력 패널과 같은 계산)
        [[nodiscard]] PageLayout::HeroCard MakeHero(const TrackerOverlaySummary& week, const Models::Season& season, bool hasRoster, bool hasThisWeek)
        {
            PageLayout::HeroCard hero{ std::wstring{ HERO_LABEL }, std::wstring{ HERO_NO_WEEK_VALUE }, std::wstring{ HERO_ADD_WEEK_SUB }, Theme::MUTED_TEXT_COLOR };   // 이번 주차 없음 (기본)
            if (!hasRoster)                                            // 원정대를 아직 안 불러옴
            {
                hero.m_value = HERO_NO_ROSTER_VALUE;                   // "원정대 없음"
                hero.m_sub = HERO_NO_ROSTER_SUB;                       // 다음에 할 일
            }
            else if (!week.m_weekLabel.empty())                        // 셀 주차가 있음
            {
                const std::size_t leftCount{ week.m_rows.size() - week.m_recordedCount };   // 아직 안 한 수
                hero = PageLayout::HeroCard{ hasThisWeek ? std::format(HERO_WEEK_FORMAT, week.m_weekLabel) : std::format(HERO_LAST_WEEK_FORMAT, week.m_weekLabel),   // 이번 주차 또는 마지막 주차
                    std::format(HERO_VALUE_FORMAT, week.m_recordedCount, week.m_rows.size()),   // 입력한 수 / 전체 수
                    leftCount == 0 ? std::wstring{ HERO_DONE_TEXT } : std::format(HERO_LEFT_FORMAT, leftCount) };   // "N / M명"
            }
            else if (season.HasPeriod())                               // 기간 있는 시즌인데 이번 주차가 없음
            {
                const bool isBeforeStart{ std::chrono::sys_days{ Core::LocalTime::GetGameToday() } < std::chrono::sys_days{ *season.GetStartDate() } };   // 시작 전인지
                hero.m_sub = isBeforeStart ? HERO_BEFORE_SUB : HERO_ENDED_SUB;                                                                            // 시작 전 · 종료
            }
            return hero;   // 히어로 카드
        }

        // 최근 주차 평균 · 총합 증감 KPI + 시즌 최고 평균 글자 (한 번에 계산)
        struct AverageSummary
        {
            PageLayout::KpiItem m_average{ std::wstring{ KPI_AVERAGE_LABEL }, std::wstring{ NO_VALUE_TEXT }, std::wstring{ NO_RECORD_TEXT } };   // 원정대 평균
            PageLayout::KpiItem m_growth{ std::wstring{ KPI_GROWTH_LABEL }, std::wstring{ NO_VALUE_TEXT }, std::wstring{ NO_RECORD_TEXT } };     // 주차 총합 증감
            std::wstring m_bestAverageText{ NO_RECORD_TEXT };                                                                                    // 시즌 최고 평균
        };

        // 기록된 주차(recorded) → 평균 · 증감 · 최고 평균 (기록이 없으면 "-" · "기록 없음")
        [[nodiscard]] AverageSummary MakeAverageSummary(const Core::GrowthCalculator& calculator, const std::vector<Models::WeeklyRecord>& records, const std::vector<std::size_t>& recorded)
        {
            AverageSummary summary;   // 기본값 = 기록 없음
            if (recorded.empty()) return summary;

            const Models::WeeklyRecord& latest{ records[recorded.back()] };
            const double latestAverage{ std::round(calculator.GetAverage(latest)) };
            summary.m_average.m_value = Core::NumberFormat::FormatNumber(latestAverage, AVERAGE_DECIMALS);   // 최근 주차의 평균 낙원력
            summary.m_average.m_sub = std::format(WEEK_LABEL_FORMAT, latest.GetWeekNumber());   // 직전 기록이 없을 때 설명

            // 시즌 최고 평균 (가장 높은 주차)
            std::size_t bestIndex{ recorded.front() };
            for (const std::size_t weekIndex : recorded)
            {
                if (calculator.GetAverage(records[weekIndex]) > calculator.GetAverage(records[bestIndex])) bestIndex = weekIndex;
            }
            // 시즌 최고 평균과 그 주차
            summary.m_bestAverageText = std::format(SUMMARY_BEST_FORMAT, Core::NumberFormat::FormatNumber(std::round(calculator.GetAverage(records[bestIndex])), AVERAGE_DECIMALS),
                records[bestIndex].GetWeekNumber());   // "123,456 (12주차)"

            if (recorded.size() < MIN_COMPARE_COUNT) return summary;   // 비교할 직전 기록이 없음

            const Models::WeeklyRecord& previous{ records[recorded[recorded.size() - MIN_COMPARE_COUNT]] };   // 직전 기록된 주차와 비교
            const double rate{ calculator.GetChangeRate(calculator.GetAverage(latest), calculator.GetAverage(previous)) };
            summary.m_average.m_sub = std::format(KPI_RATE_WEEK_FORMAT, FormatSigned(rate, CARD_RATE_DECIMALS), latest.GetWeekNumber());   // "+1.2% · 14주차"
            summary.m_average.m_subColor = PickChangeColor(rate);   // 오름 · 내림 색

            const double totalChange{ calculator.GetTotal(latest) - calculator.GetTotal(previous) };
            summary.m_growth.m_value = FormatSigned(totalChange, AVERAGE_DECIMALS);   // 직전 주차보다 늘거나 준 총합
            summary.m_growth.m_sub = std::format(KPI_VS_PREVIOUS_FORMAT, latest.GetWeekNumber());   // 어느 주차를 비교했는지
            summary.m_growth.m_subColor = PickChangeColor(totalChange);   // 오름 · 내림 색
            return summary;
        }

        // 이 시즌에서 가장 높은 낙원력 한 칸 (표에 있는 캐릭터만)
        [[nodiscard]] PageLayout::KpiItem MakeBestItem(const std::vector<Models::WeeklyRecord>& records, const std::vector<std::string>& names)
        {
            PageLayout::KpiItem item{ std::wstring{ KPI_BEST_LABEL }, std::wstring{ NO_VALUE_TEXT }, std::wstring{ NO_RECORD_TEXT } };   // 가장 높은 낙원력
            double bestScore{ UNRECORDED_SCORE };                        // 지금까지 가장 높은 값
            for (const Models::WeeklyRecord& record : records)           // 주차마다
            {
                for (const std::string& name : names)                    // 캐릭터마다
                {
                    const double score{ record.GetScore(name) };         // 기록 (없으면 0)
                    if (score <= bestScore) continue;                    // 더 높지 않음
                    bestScore = score;                                   // 새 최고
                    item.m_value = Core::NumberFormat::FormatNumber(score, AVERAGE_DECIMALS);   // 값
                    item.m_sub = ToWideMessage(name);                    // 캐릭터 이름
                }
            }
            return item;   // KPI 한 칸
        }

        // 마감: 기간 있는 시즌의 이번 주차 = 다음 주차 시작일(수요일) 오전 6시
        [[nodiscard]] PageLayout::KpiItem MakeDeadlineItem(const Models::Season& season, const std::optional<std::size_t>& thisWeek)
        {
            PageLayout::KpiItem item{ std::wstring{ KPI_DEADLINE_LABEL }, std::wstring{ NO_VALUE_TEXT },   // 마감까지 남은 시간 칸
                std::wstring{ season.HasPeriod() ? KPI_NO_WEEK_TEXT : KPI_NO_PERIOD_TEXT } };              // 마감까지
            if (!season.HasPeriod() || !thisWeek.has_value()) return item;                                 // 마감 없음
            if (const std::optional<std::chrono::year_month_day> deadline{ season.GetWeekStartDate(*thisWeek + NEXT_WEEK_STEP) }; deadline.has_value())   // 마감 날짜
            {
                item.m_value = MakeTimeLeft(*deadline);                                       // "5일 21시간"
                item.m_sub = std::format(KPI_DEADLINE_FORMAT, ToDateLabel(*deadline));        // "12/30(수) 05:59까지"
            }
            return item;   // KPI 한 칸
        }

        // 캐릭터 한 줄의 기록: 기록된(0보다 큰) 낙원력만 오래된 순으로 → 최근 값 · 직전 대비 · 추이 선
        void FillHistory(RosterEntry& entry, const Core::GrowthCalculator& calculator, const std::vector<Models::WeeklyRecord>& records, const std::string& name)
        {
            for (const Models::WeeklyRecord& record : records)
            {
                if (const double score{ record.GetScore(name) }; score > UNRECORDED_SCORE) entry.m_history.push_back(score);
            }
            if (!entry.m_history.empty()) entry.m_score = entry.m_history.back();
            if (entry.m_history.size() >= MIN_COMPARE_COUNT)
            {
                entry.m_changeRate = calculator.GetChangeRate(entry.m_history.back(), entry.m_history[entry.m_history.size() - MIN_COMPARE_COUNT]);
            }
            if (entry.m_history.size() > ROSTER_TREND_WEEKS)
            {
                entry.m_history.erase(entry.m_history.begin(), entry.m_history.end() - static_cast<std::ptrdiff_t>(ROSTER_TREND_WEEKS));
            }
        }

        // 현재 원정대 캐릭터 설명 "직업 · Lv.1740.0" (직업을 모르면 레벨만)
        [[nodiscard]] std::wstring MakeRosterDetail(const Models::CharacterInfo& character)
        {
            const std::optional<std::string>& className{ character.GetCharacterClassName() };
            const std::wstring level{ Core::NumberFormat::FormatNumber(character.GetNumericItemLevel(), CARD_RATE_DECIMALS) };
            return className.has_value() && !className->empty() ? std::format(ROSTER_DETAIL_FORMAT, ToWideMessage(*className), level) : std::format(L"Lv.{}", level);
        }

        // 캐릭터별 목록: 현재 원정대 + 이 시즌에 기록이 있는 원정대 제외 캐릭터 (names = 표의 캐릭터 열 순서, thisWeek = 이번 주차 기록 · 없으면 nullptr)
        [[nodiscard]] std::vector<RosterEntry> MakeRosterEntries(const Core::GrowthCalculator& calculator, const std::vector<Models::CharacterInfo>& roster,
            const std::vector<Models::WeeklyRecord>& records, const std::vector<std::string>& names, const Models::WeeklyRecord* thisWeek)
        {
            std::vector<RosterEntry> entries;
            entries.reserve(names.size());
            for (std::size_t index{}; index < names.size(); ++index)
            {
                const std::string& name{ names[index] };
                const bool isInRoster{ index < roster.size() };   // 현재 원정대인지 (앞쪽 열)

                RosterEntry entry;
                entry.m_name = ToWideMessage(name);
                entry.m_detail = isInRoster ? MakeRosterDetail(roster[index]) : std::wstring{ ROSTER_PAST_TEXT };   // 직업 · 레벨 또는 "원정대 제외"
                if (thisWeek != nullptr && isInRoster) entry.m_isThisWeekDone = thisWeek->GetScore(name) > UNRECORDED_SCORE;   // 이번 주차 입력 여부 (현재 원정대만)
                FillHistory(entry, calculator, records, name);
                entries.push_back(std::move(entry));
            }
            std::ranges::stable_sort(entries, std::ranges::greater{}, &RosterEntry::m_score);   // 낙원력 높은 순
            return entries;
        }
    }

    // 시즌 선택 목록 다시 채우기 (번호순, 지금 시즌 선택, 원본 RefreshSeasonList)
    void TrackerManager::RefreshSeasonList()
    {
        const Models::GrowthData& data{ m_repository->GetData() };
        const int currentNumber{ GetCurrentSeason().GetSeasonNumber() };

        m_seasonNumbers.clear();
        for (const Models::Season& season : data.GetSeasons()) m_seasonNumbers.push_back(season.GetSeasonNumber());
        std::ranges::sort(m_seasonNumbers);

        std::vector<std::wstring> items;
        items.reserve(m_seasonNumbers.size());
        std::optional<std::size_t> selectedIndex;
        for (std::size_t index{}; index < m_seasonNumbers.size(); ++index)
        {
            items.push_back(ToWideMessage(Models::Season{ m_seasonNumbers[index] }.GetDisplayName()));
            if (m_seasonNumbers[index] == currentNumber) selectedIndex = index;
        }
        m_view->SetSeasonItems(std::move(items), selectedIndex);
    }

    // 열 구성: 주차 | 현재 원정대(입력) | 원정대 제외(읽기 전용) | 총합 · 평균 · 전주대비 · 첫주대비 (원본 RefreshGridStructure)
    void TrackerManager::RefreshGridStructure()
    {
        const Models::GrowthData& data{ m_repository->GetData() };
        m_columnCharacterNames.clear();

        std::vector<std::wstring> headers;
        for (const Models::CharacterInfo& character : data.GetCharacters())
        {
            headers.push_back(MakeCharacterHeader(character));
            m_columnCharacterNames.push_back(character.GetCharacterName());
        }
        const std::size_t editableCount{ m_columnCharacterNames.size() };

        // 이 시즌에 기록이 있지만 원정대에서 빠진 캐릭터 → 보이는 칸과 통계가 항상 일치
        for (std::string& pastName : m_rosterService->GetPastCharacters(GetCurrentSeason(), data.GetCharacters()))
        {
            headers.push_back(std::format(PAST_CHARACTER_HEADER_FORMAT, ToWideMessage(pastName)));
            m_columnCharacterNames.push_back(std::move(pastName));
        }

        m_view->SetCharacterColumns(std::move(headers), editableCount);
    }

    // 지금 시즌의 주차별 점수를 표에 채우고 통계 · 그래프 갱신 (구조가 바뀔 때만: 시작 · 동기화 · 주차/시즌 추가 · 시즌 전환)
    void TrackerManager::PopulateGridData()
    {
        const std::vector<Models::WeeklyRecord>& records{ GetCurrentSeason().GetRecords() };
        m_view->SetWeekCount(records.size());

        for (std::size_t weekIndex{}; weekIndex < records.size(); ++weekIndex)
        {
            const Models::WeeklyRecord& record{ records[weekIndex] };
            m_view->ShowWeekLabel(weekIndex, std::format(WEEK_LABEL_FORMAT, record.GetWeekNumber()));

            // 캐릭터별 저장된 점수 (기록이 없으면 0)
            for (std::size_t characterIndex{}; characterIndex < m_columnCharacterNames.size(); ++characterIndex)
            {
                m_view->ShowScore(weekIndex, characterIndex, record.GetScore(m_columnCharacterNames[characterIndex]));
            }
        }

        UpdateStatCells();
        UpdateChart();
        UpdateOverview();
    }

    // 통계 칸만 다시 계산 (첫 주차는 증감률 없음, 원본 UpdateStatCells)
    void TrackerManager::UpdateStatCells()
    {
        const std::vector<Models::WeeklyRecord>& records{ GetCurrentSeason().GetRecords() };
        if (records.empty()) return;

        const double firstTotal{ m_calculator->GetTotal(records[FIRST_WEEK_INDEX]) };
        double previousTotal{};
        for (std::size_t weekIndex{}; weekIndex < records.size(); ++weekIndex)
        {
            WeekStats stats;
            stats.m_total = m_calculator->GetTotal(records[weekIndex]);
            stats.m_average = std::round(m_calculator->GetAverage(records[weekIndex]));   // 원본 Math.Round(avg, 0)
            if (weekIndex > FIRST_WEEK_INDEX)
            {
                stats.m_previousRate = m_calculator->GetChangeRate(stats.m_total, previousTotal);
                stats.m_firstRate = m_calculator->GetChangeRate(stats.m_total, firstTotal);
            }

            m_view->ShowStats(weekIndex, stats);
            previousTotal = stats.m_total;
        }
    }

    // 지금 시즌의 주차별 원정대 평균 낙원력 (기록이 없는 주차는 건너뜀 → 선이 0까지 떨어지지 않음, 원본 UpdateChart)
    void TrackerManager::UpdateChart()
    {
        const Models::Season& season{ GetCurrentSeason() };

        std::vector<UI::ChartPoint> points;
        for (const Models::WeeklyRecord& record : season.GetRecords())
        {
            const double average{ m_calculator->GetAverage(record) };   // 표와 같은 계산식
            if (average <= UNRECORDED_SCORE) continue;

            points.push_back(UI::ChartPoint{ std::format(CHART_LABEL_FORMAT, record.GetWeekNumber()), average });
        }

        // 고른 기간(최근 4 · 8 · 12주)만 남김 (기록된 주차 기준, 전체면 그대로)
        if (const std::optional<std::size_t> weekLimit{ m_view->GetChartWeekLimit() }; weekLimit.has_value() && points.size() > *weekLimit)
        {
            points.erase(points.begin(), points.end() - static_cast<std::ptrdiff_t>(*weekLimit));
        }

        const std::wstring seasonName{ ToWideMessage(season.GetDisplayName()) };
        std::wstring title{ points.empty() ? std::format(CHART_EMPTY_FORMAT, seasonName) : std::format(CHART_TITLE_FORMAT, seasonName) };
        m_view->SetChart(std::move(title), std::move(points));
    }

    // 히어로 · KPI · 시즌 요약 + 캐릭터별 목록 (지금 시즌에 저장된 기록에서만 계산 → 기록이 없으면 "-" · "기록 없음")
    void TrackerManager::UpdateOverview()
    {
        const Models::GrowthData& data{ m_repository->GetData() };
        const Models::Season& season{ GetCurrentSeason() };                            // 고른 시즌
        const std::vector<Models::WeeklyRecord>& records{ season.GetRecords() };       // 주차별 기록
        const std::optional<std::size_t> thisWeek{ FindThisWeekIndex(season) };        // 날짜 기준 이번 주차
        const bool hasThisWeek{ thisWeek.has_value() && *thisWeek < records.size() };  // 이번 주차 행이 있는지
        const std::vector<std::size_t> recorded{ FindRecordedWeeks(*m_calculator, records) };   // 기록된 주차
        AverageSummary average{ MakeAverageSummary(*m_calculator, records, recorded) };         // 평균 · 증감 · 시즌 최고 평균

        TrackerOverview overview;   // 화면에 넘길 내용
        overview.m_hero = MakeHero(GetOverlaySummary(), season, !data.GetCharacters().empty(), hasThisWeek);                                      // 이번 주 진행
        overview.m_kpis = { std::move(average.m_average), MakeBestItem(records, m_columnCharacterNames), std::move(average.m_growth), MakeDeadlineItem(season, thisWeek) };   // KPI 4칸
        overview.m_rows = { PageLayout::KeyValueRow{ std::wstring{ SUMMARY_COUNT_LABEL }, std::format(SUMMARY_COUNT_FORMAT, data.GetCharacters().size()) },   // 캐릭터 수
            PageLayout::KeyValueRow{ std::wstring{ SUMMARY_WEEKS_LABEL }, std::format(SUMMARY_WEEKS_FORMAT, recorded.size()) },   // 기록한 주차 수
            PageLayout::KeyValueRow{ std::wstring{ SUMMARY_BEST_LABEL }, std::move(average.m_bestAverageText) } };                // 시즌 요약 3줄
        m_view->SetOverview(std::move(overview));                                                                                 // 화면에 넘김

        m_view->SetRoster(MakeRosterEntries(*m_calculator, data.GetCharacters(), records, m_columnCharacterNames, hasThisWeek ? &records[*thisWeek] : nullptr));   // 캐릭터별 목록
    }

    // 인게임 오버레이 낙원력 패널: 이번 주차의 지금 원정대 기록 (높은 순, 미기록은 뒤)
    TrackerOverlaySummary TrackerManager::GetOverlaySummary()
    {
        TrackerOverlaySummary summary;                                                          // 결과
        if (!m_repository) return summary;                                                      // 초기화 전
        Models::Season& season{ GetCurrentSeason() };                                          // 고른 시즌
        const std::vector<Models::WeeklyRecord>& records{ season.GetRecords() };                // 주차 기록
        std::optional<std::size_t> weekIndex{ FindThisWeekIndex(season) };                      // 이번 주차 (날짜 기준)
        if (!weekIndex && !season.HasPeriod() && !records.empty()) weekIndex = records.size() - 1;   // 게임 시즌 기간 밖: 마지막 주차
        if (!weekIndex || *weekIndex >= records.size()) return summary;                         // 이번 주차 없음 (경계 검사)

        summary.m_weekLabel = std::format(OVERLAY_WEEK_FORMAT, *weekIndex + 1);                 // "N주차"
        for (const Models::CharacterInfo& character : m_repository->GetData().GetCharacters())  // 지금 원정대
        {
            const double score{ records[*weekIndex].GetScore(character.GetCharacterName()) };  // 이번 주 기록
            TrackerOverlayRow row{ ToWideMessage(character.GetCharacterName()) };                      // 이름
            if (score > 0.0) { row.m_score = score; ++summary.m_recordedCount; }                // 기록 있음
            summary.m_rows.push_back(std::move(row));                                           // 추가
        }
        std::ranges::stable_sort(summary.m_rows, std::ranges::greater{},
            [](const TrackerOverlayRow& row) { return row.m_score.value_or(-1.0); });           // 높은 순 (미기록은 뒤)
        return summary;   // 요약
    }
}
