module LostArkMultiTool.Views.TrackerManager;

// 낙원력 트래커 매니저 중 시즌 · 주차: 주차 · 시즌 추가 · 기간 · 지난 주차 수정 · 시즌 고르기 · 낙원력 입력 · 주차 잠금 (Tracker_Manager.cpp에서 나눔)

import std;
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Core.GrowthDataRepository;
import LostArkMultiTool.Core.LocalTime;
import LostArkMultiTool.Core.Notifier;
import LostArkMultiTool.Core.TextTools;   // 화면 문구 (탭 공용)
import LostArkMultiTool.Core.ToolContext;
import LostArkMultiTool.Models.GrowthData;
import LostArkMultiTool.Models.Season;
import LostArkMultiTool.Models.WeeklyRecord;
import LostArkMultiTool.Views.TrackerCommon;   // 함께 쓰는 상수 · 날짜 글자
import LostArkMultiTool.Views.TrackerView;

namespace LostArkMultiTool::Views
{
    using namespace TrackerCommon;        // 함께 쓰는 상수 · 함수 (NEXT_WEEK_STEP · ToDateLabel)
    using Core::TextTools::ToWideMessage;   // 저장 글자(UTF-8) → 화면 문구

    namespace
    {
        // ===== 시즌 추가 · 기간 문구 =====
        constexpr std::wstring_view ADD_SEASON_TITLE_FORMAT{ L"시즌 {} 추가" };
        constexpr std::wstring_view ADD_SEASON_FORMAT{
            L"시즌 {}의 기간을 입력해 주세요. (이전 시즌 기록은 그대로 남아요)\n주차는 시작일(수요일)부터 7일씩(수요일 ~ 화요일) 나뉘고, 이번 주차만 다음 주 수요일 오전 6시 점검 전까지 입력할 수 있어요." };
        constexpr std::wstring_view EDIT_PERIOD_TITLE_FORMAT{ L"시즌 {} 기간" };
        constexpr std::wstring_view EDIT_PERIOD_TEXT{ L"시즌 기간을 바꾸면 주차 날짜가 다시 계산돼요. (입력한 기록은 주차 번호 그대로 남아요)" };
        constexpr std::wstring_view NOT_WEDNESDAY_TEXT{ L"시작일은 수요일이어야 해요. (로스트아크의 한 주 = 수요일 ~ 화요일)" };
        constexpr std::wstring_view SEASON_EXISTS_FORMAT{ L"시즌 {}은(는) 이미 있어요." };

        // ===== 주차 잠금 · 안내 =====
        constexpr std::wstring_view WEEK_CLOSED_TEXT{ L"이 주차는 입력이 마감됐어요. 고치려면 [지난 주차 수정]을 눌러 주세요." };
        constexpr std::wstring_view UNLOCK_TITLE{ L"지난 주차 수정" };
        constexpr std::wstring_view UNLOCK_SELECT_TEXT{ L"수정할 지난 주차의 칸을 먼저 골라 주세요." };
        constexpr std::wstring_view UNLOCK_QUESTION_FORMAT{ L"{}주차 기록을 수정할까요?\n다른 시즌 · 다른 탭으로 가거나 주가 바뀌면 다시 잠겨요." };
        constexpr std::wstring_view SCHEDULE_BEFORE_FORMAT{ L"{} 시작 전이에요 · {}부터 1주차를 입력할 수 있어요" };
        constexpr std::wstring_view SCHEDULE_CURRENT_FORMAT{ L"{}주차 입력 중 · 마감 {} 05:59 (정기점검 전) · 지난 주차는 잠겨요" };
        constexpr std::wstring_view SCHEDULE_ENDED_FORMAT{ L"{} 종료 · 모든 주차가 잠겼어요" };
        constexpr std::wstring_view SCHEDULE_UNLOCKED_FORMAT{ L" · {}주차 수정 중" };

        constexpr std::wstring_view INVALID_SCORE_TEXT{ L"0 이상의 숫자만 입력할 수 있어요." };

        constexpr int DEFAULT_SEASON_WEEKS{ 8 };              // 새 시즌 기간 입력칸의 처음 종료일 (시작일 + 8주 - 1일)
        constexpr int LAST_DAY_OFFSET{ 1 };                    // 종료일 = 다음 시작일 - 1일

        [[nodiscard]] bool IsWednesday(const std::chrono::year_month_day& date) noexcept
        {
            return std::chrono::weekday{ std::chrono::sys_days{ date } } == std::chrono::Wednesday;
        }

        // 이번 주의 수요일 (로스트아크 날짜 기준, 오늘이 수요일이면 오늘)
        [[nodiscard]] std::chrono::year_month_day GetThisWednesday(const std::chrono::year_month_day& gameDay)
        {
            const std::chrono::sys_days day{ gameDay };
            return std::chrono::year_month_day{ day - (std::chrono::weekday{ day } - std::chrono::Wednesday) };
        }
    }

    // 주차 추가 (지금 보고 있는 시즌에, 원본 Button2_Click) — 기간 있는 시즌은 날짜에 맞춰 자동으로 늘어나므로 손으로 추가하지 않음
    void TrackerManager::AddWeek()
    {
        if (GetCurrentSeason().HasPeriod()) return;

        m_view->CommitEdit();
        GetCurrentSeason().AddWeek();
        TrySave();
        PopulateGridData();
    }

    // 시즌 추가 = 가장 큰 번호 + 1 (시즌 4 다음은 시즌 5) · 기간(시작일 ~ 종료일)을 함께 입력
    void TrackerManager::AddSeason()
    {
        m_view->CommitEdit();
        const int newSeasonNumber{ m_repository->GetData().GetNextSeasonNumber() };

        // 처음 값: 새 시즌 번호가 지금 게임 시즌(시즌 5)이면 공지 기간(12/23 ~ 3/16), 아니면 이번 주 수요일 ~ 8주 뒤 화요일
        const bool isLiveSeason{ newSeasonNumber == Core::APPConstants::LIVE_SEASON_NUMBER };   // 시즌 5를 추가하는지
        const std::chrono::year_month_day startDate{ isLiveSeason ? Core::APPConstants::LIVE_SEASON_START : GetThisWednesday(Core::LocalTime::GetGameToday()) };   // 처음 시작일
        const std::chrono::year_month_day endDate{ isLiveSeason ? Core::APPConstants::LIVE_SEASON_END
            : Core::LocalTime::AddDays(startDate, DEFAULT_SEASON_WEEKS * Models::Season::DAYS_PER_WEEK - LAST_DAY_OFFSET) };   // 처음 종료일 (마지막 주 화요일)

        m_context->m_notifier.AskDateRange(std::format(ADD_SEASON_TITLE_FORMAT, newSeasonNumber), std::format(ADD_SEASON_FORMAT, newSeasonNumber),
            startDate, endDate, [this, newSeasonNumber](const std::chrono::year_month_day& start, const std::chrono::year_month_day& end) -> std::optional<std::wstring>
        {
            if (!m_repository) return std::nullopt;
            if (!IsWednesday(start)) return std::wstring{ NOT_WEDNESDAY_TEXT };   // 창을 연 채 다시 고르게

            Models::GrowthData& data{ m_repository->GetData() };
            if (data.HasSeason(newSeasonNumber)) return std::format(SEASON_EXISTS_FORMAT, newSeasonNumber);

            Models::Season season{ newSeasonNumber };
            season.SetPeriod(start, end);
            data.GetSeasons().push_back(std::move(season));
            data.SetSelectedSeasonNumber(newSeasonNumber);
            m_unlockedWeek.reset();
            m_lastWeekIndex.reset();
            TrySave();

            RefreshSeasonList();
            RefreshGridStructure();
            PopulateGridData();
            ApplyWeekSchedule(true);
            return std::nullopt;
        });
    }

    // 지금 시즌의 기간 바꾸기 (기간이 있는 시즌만 → 시즌 4처럼 기간 없는 시즌은 지금처럼 자유 입력)
    void TrackerManager::EditPeriod()
    {
        const Models::Season& season{ GetCurrentSeason() };
        if (!season.HasPeriod()) return;

        m_view->CommitEdit();
        const int seasonNumber{ season.GetSeasonNumber() };
        m_context->m_notifier.AskDateRange(std::format(EDIT_PERIOD_TITLE_FORMAT, seasonNumber), std::wstring{ EDIT_PERIOD_TEXT },
            *season.GetStartDate(), *season.GetEndDate(),
            [this, seasonNumber](const std::chrono::year_month_day& start, const std::chrono::year_month_day& end) -> std::optional<std::wstring>
        {
            if (!m_repository) return std::nullopt;
            if (!IsWednesday(start)) return std::wstring{ NOT_WEDNESDAY_TEXT };

            // 묻는 사이에 시즌을 바꿨을 수 있음 → 번호로 다시 찾음
            std::vector<Models::Season>& seasons{ m_repository->GetData().GetSeasons() };
            const auto found{ std::ranges::find(seasons, seasonNumber, &Models::Season::GetSeasonNumber) };
            if (found == seasons.end()) return std::nullopt;

            found->SetPeriod(start, end);
            m_unlockedWeek.reset();
            m_lastWeekIndex.reset();
            TrySave();
            ApplyWeekSchedule(true);
            return std::nullopt;
        });
    }

    // 고른 지난 주차를 확인 후 잠깐 풀기 (다른 시즌 · 다른 탭으로 가거나 주가 바뀌면 다시 잠김)
    void TrackerManager::UnlockWeek()
    {
        Models::Season& season{ GetCurrentSeason() };
        if (!season.HasPeriod()) return;

        m_view->CommitEdit();
        const std::optional<std::size_t> selectedWeek{ m_view->GetSelectedWeek() };
        const std::optional<std::size_t> currentWeek{ season.FindWeekIndex(Core::LocalTime::GetGameToday()) };

        // 지난 주차 = 행이 있고, 이번 주차보다 앞 (시즌이 끝났으면 모든 주차)
        const bool isPastWeek{ selectedWeek.has_value() && *selectedWeek < season.GetRecords().size()
            && (!currentWeek.has_value() || *selectedWeek < *currentWeek) };
        if (!isPastWeek)
        {
            m_context->m_notifier.ShowMessage(std::wstring{ UNLOCK_TITLE }, std::wstring{ UNLOCK_SELECT_TEXT }, Core::NoticeKind::NOTICE_INFO, nullptr);
            return;
        }

        const std::size_t weekIndex{ *selectedWeek };
        const int seasonNumber{ season.GetSeasonNumber() };
        m_context->m_notifier.AskYesNo(std::wstring{ UNLOCK_TITLE },
            std::format(UNLOCK_QUESTION_FORMAT, season.GetRecords()[weekIndex].GetWeekNumber()), [this, weekIndex, seasonNumber](bool isYes)
        {
            if (!isYes || !m_repository || GetCurrentSeason().GetSeasonNumber() != seasonNumber) return;   // 묻는 사이에 시즌이 바뀌면 무시

            m_unlockedWeek = weekIndex;
            ApplyWeekSchedule(false);
            m_view->FocusWeek(weekIndex);
        });
    }

    // 시즌 선택이 바뀌면 그 시즌의 표 · 그래프로 전환 (마지막으로 본 시즌은 저장, 원본 CboSeason_SelectedIndexChanged)
    void TrackerManager::SelectSeason()
    {
        const std::optional<std::size_t> selectedIndex{ m_view->GetSelectedSeasonIndex() };
        if (!selectedIndex.has_value() || *selectedIndex >= m_seasonNumbers.size()) return;   // 경계 검사

        Models::GrowthData& data{ m_repository->GetData() };
        const int seasonNumber{ m_seasonNumbers[*selectedIndex] };
        if (seasonNumber == data.GetSelectedSeasonNumber()) return;

        m_view->CommitEdit();
        data.SetSelectedSeasonNumber(seasonNumber);
        m_unlockedWeek.reset();     // 다른 시즌으로 가면 다시 잠금
        m_lastWeekIndex.reset();
        TrySave();

        RefreshGridStructure();
        PopulateGridData();
        ApplyWeekSchedule(true);    // 그 시즌의 이번 주차로 포커스
    }

    // 낙원력 칸 하나 수정 → 통계 · 그래프 · 저장 (표 전체를 다시 만들지 않음 → 선택 위치 · 스크롤 유지, 원본 CellValueChanged)
    void TrackerManager::EditScore(std::size_t weekIndex, std::size_t characterIndex, std::optional<double> score)
    {
        std::vector<Models::WeeklyRecord>& records{ GetCurrentSeason().GetRecords() };
        if (weekIndex >= records.size() || characterIndex >= m_columnCharacterNames.size()) return;   // 경계 검사

        Models::WeeklyRecord& record{ records[weekIndex] };
        const std::string& characterName{ m_columnCharacterNames[characterIndex] };

        // 입력 마감된 주차 (편집 중에 수요일 06시가 지난 경우 등) → 안내하고 원래 값으로 되돌림
        if (!IsWeekEditable(weekIndex))
        {
            m_context->m_notifier.ShowToast(std::wstring{ WEEK_CLOSED_TEXT }, Core::NoticeKind::NOTICE_WARNING);
            m_view->ShowScore(weekIndex, characterIndex, record.GetScore(characterName));
            return;
        }

        // 숫자가 아님 → 안내하고 원래 값으로 되돌림 (원본: 편집 상태 유지 + 칸 아래 안내)
        if (!score.has_value())
        {
            m_context->m_notifier.ShowToast(std::wstring{ INVALID_SCORE_TEXT }, Core::NoticeKind::NOTICE_WARNING);
            m_view->ShowScore(weekIndex, characterIndex, record.GetScore(characterName));
            return;
        }

        record.SetScore(characterName, *score);   // 0 · 빈칸 = 미기록 (평균 계산에서 제외)
        m_view->ShowScore(weekIndex, characterIndex, record.GetScore(characterName));

        UpdateStatCells();
        UpdateChart();
        UpdateOverview();
        TrySave();
    }

    // 1분마다: 로스트아크 날짜(06시 기준)가 바뀌었을 때만 다시 적용 (수요일 06시 = 주차 전환)
    void TrackerManager::CheckSchedule()
    {
        if (!m_view || !GetCurrentSeason().HasPeriod()) return;
        if (m_lastGameDay == Core::LocalTime::GetGameToday()) return;

        m_view->CommitEdit();   // 편집 중이던 값은 지금 시각 기준으로 받거나(이번 주) 마감 안내(지난 주)
        ApplyWeekSchedule(false);
    }

    void TrackerManager::ApplyWeekSchedule(bool isFocusRequested)
    {
        if (!m_view) return;

        Models::Season& season{ GetCurrentSeason() };
        m_view->SetPeriodMode(season.HasPeriod());

        // 기간 없는 시즌 (시즌 4 이하): 잠금 · 안내 없음 (지금처럼 [주차 추가] · 자유 입력)
        if (!season.HasPeriod())
        {
            m_view->SetWeekLock(std::nullopt, std::nullopt);
            m_view->SetScheduleText({});
            m_lastWeekIndex.reset();
            m_unlockedWeek.reset();
            UpdateOverview();   // 히어로 · KPI (마감 없음)
            return;
        }

        const std::chrono::year_month_day today{ Core::LocalTime::GetGameToday() };
        m_lastGameDay = today;
        const std::optional<std::size_t> currentWeek{ season.FindWeekIndex(today) };
        const bool isBeforeStart{ std::chrono::sys_days{ today } < std::chrono::sys_days{ *season.GetStartDate() } };

        // 주차가 바뀌면 [지난 주차 수정]으로 푼 주차는 다시 잠금
        const bool isWeekChanged{ currentWeek != m_lastWeekIndex };
        if (isWeekChanged) m_unlockedWeek.reset();
        m_lastWeekIndex = currentWeek;

        // 이번 주차까지 행 자동 추가 (시즌이 끝났으면 기간의 모든 주차, 시작 전이면 없음)
        std::size_t neededWeeks{};
        if (currentWeek.has_value()) neededWeeks = *currentWeek + NEXT_WEEK_STEP;
        else if (!isBeforeStart) neededWeeks = season.GetPeriodWeekCount();

        if (season.GetRecords().size() < neededWeeks)
        {
            while (season.GetRecords().size() < neededWeeks) season.AddWeek();
            TrySave();
            PopulateGridData();
        }

        // 잠금: 이번 주차 + 잠깐 푼 주차만 입력 가능
        std::vector<bool> editableWeeks(season.GetRecords().size(), false);
        if (currentWeek.has_value() && *currentWeek < editableWeeks.size()) editableWeeks[*currentWeek] = true;
        if (m_unlockedWeek.has_value() && *m_unlockedWeek < editableWeeks.size()) editableWeeks[*m_unlockedWeek] = true;
        m_view->SetWeekLock(std::move(editableWeeks), currentWeek);

        // 안내 줄: 시작 전 / N주차 입력 중 · 마감 / 종료 (+ 수정 중인 지난 주차)
        const std::wstring seasonName{ ToWideMessage(season.GetDisplayName()) };
        std::wstring scheduleText;
        if (isBeforeStart)
        {
            scheduleText = std::format(SCHEDULE_BEFORE_FORMAT, seasonName, ToDateLabel(*season.GetStartDate()));
        }
        else if (currentWeek.has_value())
        {
            // 마감 = 다음 주차 시작일(수요일) 오전 6시 → 화면에는 "05:59"
            const std::optional<std::chrono::year_month_day> deadline{ season.GetWeekStartDate(*currentWeek + NEXT_WEEK_STEP) };
            scheduleText = std::format(SCHEDULE_CURRENT_FORMAT, *currentWeek + NEXT_WEEK_STEP, deadline.has_value() ? ToDateLabel(*deadline) : std::wstring{});
        }
        else
        {
            scheduleText = std::format(SCHEDULE_ENDED_FORMAT, seasonName);
        }
        if (m_unlockedWeek.has_value() && *m_unlockedWeek < season.GetRecords().size())
        {
            scheduleText += std::format(SCHEDULE_UNLOCKED_FORMAT, season.GetRecords()[*m_unlockedWeek].GetWeekNumber());
        }
        m_view->SetScheduleText(std::move(scheduleText));
        UpdateOverview();   // 히어로 · KPI (이번 주차 · 마감이 바뀌었을 수 있음)

        // 이번 주차로 포커스 (처음 · 시즌 전환 · 새 주차 시작)
        if (currentWeek.has_value() && (isFocusRequested || isWeekChanged)) m_view->FocusWeek(*currentWeek);
    }

    bool TrackerManager::IsWeekEditable(std::size_t weekIndex) const
    {
        const Models::Season& season{ m_repository->GetData().GetCurrentSeason() };
        if (!season.HasPeriod()) return true;
        if (m_unlockedWeek == weekIndex) return true;
        return season.FindWeekIndex(Core::LocalTime::GetGameToday()) == weekIndex;   // 지금 시각 기준 이번 주차만
    }
}
