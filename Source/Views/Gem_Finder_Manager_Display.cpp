module LostArkMultiTool.Views.GemFinderManager;

// 보석 최저가 검색기 매니저 중 화면 갱신: 최저가 표 · 통계 · 히어로 띠 · 알림 목록 · 그래프 · 상태 줄 · 호출 한도 (Gem_Finder_Manager.cpp에서 나눔)

import std;
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Core.GemPriceService;
import LostArkMultiTool.Core.LocalTime;
import LostArkMultiTool.Core.MarketAPI;
import LostArkMultiTool.Core.TextEncoding;
import LostArkMultiTool.Core.ToolContext;
import LostArkMultiTool.Models.GemCatalog;
import LostArkMultiTool.Models.GemQuote;
import LostArkMultiTool.Models.PriceAlarm;
import LostArkMultiTool.Models.RateLimitState;
import LostArkMultiTool.Services.RefreshScheduler;
import LostArkMultiTool.Views.GemFinderView;
import LostArkMultiTool.Views.UI.LineChart;

namespace LostArkMultiTool::Views
{
    namespace
    {
        // ===== 상태 줄 · 호출 한도 · 그래프 문구 =====
        constexpr std::wstring_view NOT_UPDATED_TEXT{ L"아직 조회하지 않았어요." };
        constexpr std::wstring_view FULL_NOT_YET_TEXT{ L"전체 -" };
        constexpr std::wstring_view AUTO_OFF_TEXT{ L"자동 갱신 꺼짐" };
        constexpr std::wstring_view PAUSE_RATE_LIMIT_TEXT{ L"호출 한도 초과" };
        constexpr std::wstring_view PAUSE_MAINTENANCE_TEXT{ L"API 서버 점검 중" };
        constexpr std::wstring_view FULL_STATUS_FORMAT{ L"전체 {}" };
        constexpr std::wstring_view WATCH_STATUS_FORMAT{ L" · 감시 {}" };
        constexpr std::wstring_view PAUSED_FORMAT{ L"⏸ {} ({} 이후 재시도)" };
        constexpr std::wstring_view RATE_PROTECT_FORMAT{ L"⏸ 호출 한도 보호 중 ({} 이후 재개)" };
        constexpr std::wstring_view REMAINING_CALLS_FORMAT{ L"남은 호출 {}/{} · " };
        constexpr std::wstring_view ESTIMATE_FORMAT{ L"예상 분당 약 {}회" };
        constexpr std::wstring_view CHART_TITLE_FORMAT{ L"{} 일별 최저가" };   // 그래프 카드 제목
        constexpr std::wstring_view CHART_EMPTY_FORMAT{ L"{} — 아직 기록이 없어요" };   // 그래프 자리 안내

        // ===== 표 계산 =====
        constexpr std::size_t TREND_DAY_COUNT{ 14 };                                          // 추이 선에 쓰는 최근 기록 일수
        constexpr int YESTERDAY_OFFSET_DAYS{ -1 };                                            // 전일 = 게임 날짜(오전 6시 기준)의 하루 전
        constexpr double PERCENT_FACTOR{ 100.0 };                                             // 비율 → 퍼센트
        constexpr std::wstring_view SEARCH_IGNORED_CHARACTERS{ L" \t" };                       // 검색할 때 무시하는 글자 (띄어쓰기 차이)

        // ===== 날짜 키 "yyyy-MM-dd" → 그래프 글자 "MM/dd" =====
        constexpr std::size_t DATE_KEY_LENGTH{ 10 };
        constexpr std::size_t DATE_KEY_MONTH_POSITION{ 5 };
        constexpr std::size_t DATE_KEY_DAY_POSITION{ 8 };
        constexpr std::size_t DATE_PART_LENGTH{ 2 };
        constexpr wchar_t CHART_DATE_SEPARATOR{ L'/' };

        [[nodiscard]] std::wstring ToDisplayName(const Models::GemSelection& gem)
        {
            return Core::TextEncoding::UTF8ToWide(Models::GemCatalog::MakeDisplayName(gem));
        }

        // 저장 키 "yyyy-MM-dd" → 그래프 표시 "MM/dd" (형식이 다르면 그대로)
        [[nodiscard]] std::wstring ToChartDateLabel(const std::string& dateKey)
        {
            const std::wstring wideKey{ Core::TextEncoding::UTF8ToWide(dateKey) };
            if (wideKey.size() != DATE_KEY_LENGTH) return wideKey;

            std::wstring label{ wideKey.substr(DATE_KEY_MONTH_POSITION, DATE_PART_LENGTH) };
            label.push_back(CHART_DATE_SEPARATOR);
            label += wideKey.substr(DATE_KEY_DAY_POSITION, DATE_PART_LENGTH);
            return label;
        }

        // 띄어쓰기를 뺀 글자 (검색어 · 이름 비교용)
        [[nodiscard]] std::wstring RemoveSpaces(std::wstring_view text)
        {
            std::wstring compact;
            compact.reserve(text.size());
            for (const wchar_t character : text)
            {
                if (!SEARCH_IGNORED_CHARACTERS.contains(character)) compact.push_back(character);
            }
            return compact;
        }

        // 일별 최저가 기록 → 추이 선 값 (날짜순 마지막 TREND_DAY_COUNT일)
        [[nodiscard]] std::vector<double> MakeTrend(const std::map<std::string, std::int64_t>& history)
        {
            std::vector<double> trend;                                          // 결과
            const std::size_t skip{ history.size() > TREND_DAY_COUNT ? history.size() - TREND_DAY_COUNT : 0 };   // 오래된 날은 건너뜀
            std::size_t index{};                                                // 지금까지 본 날 수
            for (const auto& [dateKey, price] : history)
            {
                if (index++ < skip) continue;
                trend.push_back(static_cast<double>(price));
            }
            return trend;
        }

        // 변동률이 없는 행은 정렬 방향과 상관없이 맨 아래로
        [[nodiscard]] bool CompareChange(const GemRow& left, const GemRow& right, bool isDescending) noexcept
        {
            if (left.m_changeRate.has_value() != right.m_changeRate.has_value()) return left.m_changeRate.has_value();
            if (!left.m_changeRate.has_value()) return false;
            return isDescending ? *left.m_changeRate > *right.m_changeRate : *left.m_changeRate < *right.m_changeRate;
        }

        // 매물이 없는 행은 정렬 방향과 상관없이 맨 아래로
        [[nodiscard]] bool ComparePrice(const GemRow& left, const GemRow& right, bool isDescending) noexcept
        {
            if (left.m_price.has_value() != right.m_price.has_value()) return left.m_price.has_value();
            if (!left.m_price.has_value()) return false;
            return isDescending ? *left.m_price > *right.m_price : *left.m_price < *right.m_price;
        }

        // 정렬 기준에 맞게 정렬 (같은 값이면 레벨 높은 순 → 종류 순, 갱신할 때마다 순서가 흔들리지 않게)
        void SortRows(std::vector<GemRow>& rows, GemSortOrder order)
        {
            std::ranges::stable_sort(rows, [](const GemRow& left, const GemRow& right)
            {
                if (left.m_gem.m_level != right.m_gem.m_level) return left.m_gem.m_level > right.m_gem.m_level;
                return left.m_gem.m_typeName < right.m_gem.m_typeName;
            });
            std::ranges::stable_sort(rows, [order](const GemRow& left, const GemRow& right)
            {
                switch (order)
                {
                    case GemSortOrder::SORT_PRICE_ASC:   return ComparePrice(left, right, false);
                    case GemSortOrder::SORT_CHANGE_DESC: return CompareChange(left, right, true);
                    case GemSortOrder::SORT_CHANGE_ASC:  return CompareChange(left, right, false);
                    default:                             return ComparePrice(left, right, true);
                }
            });
        }

        // 전일 최저가 대비 변동률(%) (한쪽이라도 없으면 nullopt)
        [[nodiscard]] std::optional<double> CalculateChangeRate(const std::optional<std::int64_t>& price, const std::optional<std::int64_t>& yesterdayPrice) noexcept
        {
            if (!price.has_value() || !yesterdayPrice.has_value() || *yesterdayPrice <= 0) return std::nullopt;   // 계산할 수 없음
            return static_cast<double>(*price - *yesterdayPrice) / static_cast<double>(*yesterdayPrice) * PERCENT_FACTOR;   // 전일 대비 퍼센트
        }

        [[nodiscard]] std::wstring_view GetPauseText(Services::PauseReason reason) noexcept
        {
            return reason == Services::PauseReason::PAUSE_MAINTENANCE ? PAUSE_MAINTENANCE_TEXT : PAUSE_RATE_LIMIT_TEXT;
        }
    }

    // 검색어(띄어쓰기 무시) · 분류로 거르고 정렬 기준대로 표 채우기 + 통계 · 히어로 갱신
    void GemFinderManager::RefreshPriceGrid()
    {
        if (!m_view) return;

        const std::map<std::string, Models::GemQuote>& quotes{ m_service->GetQuotes() };
        const std::wstring keyword{ RemoveSpaces(m_view->GetSearchText()) };
        const std::optional<std::string> category{ m_view->GetCategoryTypeName() };

        std::vector<GemRow> rows;
        rows.reserve(quotes.size());
        for (const auto& [key, quote] : quotes)
        {
            const Models::GemSelection& gem{ quote.GetGem() };
            const Models::GemType* type{ Models::GemCatalog::FindType(gem.m_typeName) };
            if (type == nullptr) continue;                                  // 조회 범위 밖 종류는 표에 없음
            if (category.has_value() && gem.m_typeName != *category) continue;

            std::wstring name{ Core::TextEncoding::UTF8ToWide(Models::GemCatalog::MakeItemName(*type, gem.m_level)) };
            std::wstring typeText{ Core::TextEncoding::UTF8ToWide(gem.m_typeName) };
            if (!keyword.empty() && !RemoveSpaces(name + typeText).contains(keyword)) continue;

            // 전일 최저가 = 일별 기록의 어제 값, 변동률 = 현재가가 그 값보다 몇 % 높은지
            const std::optional<std::int64_t> yesterdayPrice{ GetYesterdayPrice(key) };
            const ShownPrice shown{ GetShownPrice(quote) };   // 보일 시세
            rows.push_back(GemRow{ gem, std::move(name), std::move(typeText), shown.m_price, shown.m_isQueried, quote.GetDiff(),   // 보석 · 분류 · 시세 · 직전 갱신 대비
                yesterdayPrice, CalculateChangeRate(shown.m_price, yesterdayPrice), MakeTrend(m_service->GetHistory(key)), GetNextLevelDiff(gem, shown.m_price) });   // 전일 최저가 · 변동률 · 추이 · 다음 레벨 차액
        }

        SortRows(rows, m_view->GetSortOrder());
        m_view->ShowRows(rows, quotes.size());
        m_view->SetStats(BuildStats());   // 통계는 검색과 상관없이 전체 시세 기준
        RefreshFocus();                   // 고른 보석의 시세도 바뀌었을 수 있음
    }

    // 전일 최저가 = 일별 기록의 어제 값 (게임 날짜 기준)
    std::optional<std::int64_t> GemFinderManager::GetYesterdayPrice(const std::string& gemKey) const
    {
        const std::string yesterdayKey{ Core::LocalTime::MakeDateKey(Core::LocalTime::AddDays(Core::LocalTime::GetGameToday(), YESTERDAY_OFFSET_DAYS)) };   // 전일 날짜 키
        const std::map<std::string, std::int64_t>& history{ m_service->GetHistory(gemKey) };   // 일별 기록
        const auto found{ history.find(yesterdayKey) };                                      // 어제 기록
        return found != history.end() ? std::optional<std::int64_t>{ found->second } : std::nullopt;   // 기록이 없으면 빈 값
    }

    // 한 레벨 위 보석의 시세 (레벨마다 종류가 하나뿐이라 레벨만으로 찾음, 최고 레벨이면 nullptr)
    const Models::GemQuote* GemFinderManager::FindNextLevelQuote(const Models::GemSelection& gem) const
    {
        for (const auto& [key, quote] : m_service->GetQuotes())
        {
            const Models::GemSelection& candidate{ quote.GetGem() };                          // 비교할 보석
            if (candidate.m_level == gem.m_level + 1 && Models::GemCatalog::FindType(candidate.m_typeName) != nullptr) return &quote;   // 조회 대상 종류만
        }
        return nullptr;
    }

    // 다음 레벨까지 차액 (표에 보이는 시세끼리 뺌, 한쪽이라도 없으면 nullopt)
    std::optional<std::int64_t> GemFinderManager::GetNextLevelDiff(const Models::GemSelection& gem, const std::optional<std::int64_t>& price) const
    {
        const Models::GemQuote* nextQuote{ FindNextLevelQuote(gem) };                         // 한 레벨 위
        if (nextQuote == nullptr || !price.has_value()) return std::nullopt;                  // 최고 레벨 · 시세 없음
        const std::optional<std::int64_t> nextPrice{ GetShownPrice(*nextQuote).m_price };      // 한 레벨 위 시세
        return nextPrice.has_value() ? std::optional<std::int64_t>{ *nextPrice - *price } : std::nullopt;   // 매물이 없으면 차액도 없음
    }

    // 히어로 띠: 표에서 고른 보석(그래프 보석)의 시세 · 목표가 · 다음 레벨 차액 + 알림 개수
    void GemFinderManager::RefreshFocus()
    {
        m_view->SetFocusGem(BuildFocus());   // 지금 고른 보석 기준으로 다시 만듦
    }

    GemFocus GemFinderManager::BuildFocus() const   // 히어로 띠 내용 만들기
    {
        const std::map<std::string, Models::GemQuote>& quotes{ m_service->GetQuotes() };       // 보석 키 → 시세
        GemFocus focus;                                                                       // 결과
        focus.m_alarmCount = m_service->GetAlarms().size();   // 걸어 둔 알림 수
        for (const Models::PriceAlarm& alarm : m_service->GetAlarms())                         // 도달 수 (알림 표의 "✔ 도달"과 같은 기준)
        {
            const auto quote{ quotes.find(alarm.GetGemKey()) };                               // 알림 보석의 시세
            if (quote != quotes.end() && quote->second.IsQueried() && alarm.IsTriggered()) ++focus.m_reachedCount;   // 시세를 확인한 알림만 셈
        }

        const std::optional<Models::GemSelection> gem{ m_view->GetChartGem() };                // 고른 보석
        if (!gem.has_value()) return focus;                                                   // 고른 보석 없음
        focus.m_name = ToDisplayName(*gem);   // 화면 이름 (예: "10레벨 광휘")
        focus.m_level = gem->m_level;   // 다음 레벨 차액 설명에 씀

        const std::string gemKey{ Models::GemCatalog::MakeKey(*gem) };                         // 이 보석의 키
        for (const Models::PriceAlarm& alarm : m_service->GetAlarms())   // 이 보석에 건 알림 찾기
        {
            if (alarm.GetGemKey() == gemKey) focus.m_targetPrice = alarm.GetTargetPrice();     // 걸어 둔 목표가 (보석마다 하나)
        }

        const auto quote{ quotes.find(gemKey) };                                              // 이 보석의 시세
        if (quote == quotes.end()) return focus;                                              // 조회 범위 밖
        const ShownPrice shown{ GetShownPrice(quote->second) };                                // 표에 보이는 값과 같게
        focus.m_price = shown.m_price;   // 현재 최저가
        focus.m_isQueried = shown.m_isQueried;   // 매물 없음 · 조회 전 구분용
        focus.m_changeRate = CalculateChangeRate(shown.m_price, GetYesterdayPrice(gemKey));   // 전일 대비 변동률
        focus.m_nextLevelDiff = GetNextLevelDiff(*gem, shown.m_price);   // 다음 레벨까지 차액
        if (const Models::GemQuote* nextQuote{ FindNextLevelQuote(*gem) }; nextQuote != nullptr)   // 한 레벨 위가 있으면
        {
            focus.m_hasNextLevel = true;   // 최고 레벨이 아님
            focus.m_isPairQueried = shown.m_isQueried && GetShownPrice(*nextQuote).m_isQueried;   // 둘 다 조회했는데 차액이 없으면 매물이 없는 것
        }
        return focus;   // 히어로 띠에 보일 값
    }

    // 전체 시세 → 통계 값 (실제 시세 · 기록만 사용, 계산할 수 없는 값은 비워 둠)
    GemStats GemFinderManager::BuildStats() const
    {
        const std::string yesterdayKey{ Core::LocalTime::MakeDateKey(Core::LocalTime::AddDays(Core::LocalTime::GetGameToday(), YESTERDAY_OFFSET_DAYS)) };   // 전일 날짜 키
        GemStats stats;                                       // 결과
        double rateSum{};                                     // 변동률 합
        std::size_t rateCount{};                              // 변동률을 계산할 수 있는 보석 수
        for (const auto& [key, quote] : m_service->GetQuotes())
        {
            const ShownPrice shown{ GetShownPrice(quote) };   // 표 · 히어로에 보이는 값과 같게 (전투력 탭이 받은 시세 포함)
            if (shown.m_isQueried) ++stats.m_queriedCount;    // 시세를 아는 보석
            if (!shown.m_price.has_value()) continue;         // 이하 매물이 있는 보석만

            ++stats.m_listedCount;
            if (*shown.m_price > stats.m_topPrice)            // 가장 비싼 보석
            {
                stats.m_topPrice = *shown.m_price;   // 최고가 갱신
                stats.m_topName = ToDisplayName(quote.GetGem());
            }

            const std::map<std::string, std::int64_t>& history{ m_service->GetHistory(key) };
            if (const auto found{ history.find(yesterdayKey) }; found != history.end() && found->second > 0)
            {
                rateSum += static_cast<double>(*shown.m_price - found->second) / static_cast<double>(found->second) * PERCENT_FACTOR;   // 전일 대비 퍼센트를 더함
                ++rateCount;
            }
        }
        if (rateCount > 0) stats.m_averageRate = rateSum / static_cast<double>(rateCount);   // 평균 변동률

        // 마지막 갱신 = 전체 · 감시 갱신 중 더 늦은 시각
        const std::optional<std::int64_t>& lastFull{ m_service->GetLastFullUpdated() };
        const std::optional<std::int64_t>& lastWatch{ m_service->GetLastWatchUpdated() };
        if (lastFull.has_value() || lastWatch.has_value())
        {
            stats.m_updatedText = Core::LocalTime::FormatClock(std::max(lastFull.value_or(0), lastWatch.value_or(0)));
        }
        return stats;
    }

    // 알림 목록: 상태는 위에서부터 순서대로 판정 (범위 밖 → 확인 전 → 도달 → 대기, 원본 FillAlarmRow)
    void GemFinderManager::RefreshAlarmList()
    {
        const std::vector<Models::PriceAlarm>& alarms{ m_service->GetAlarms() };
        const std::map<std::string, Models::GemQuote>& quotes{ m_service->GetQuotes() };

        std::vector<AlarmRow> rows;
        rows.reserve(alarms.size());
        std::optional<std::size_t> selectedIndex;
        for (const Models::PriceAlarm& alarm : alarms)
        {
            const std::string gemKey{ alarm.GetGemKey() };
            const auto quote{ quotes.find(gemKey) };
            const bool isInRange{ quote != quotes.end() };
            const bool isQueried{ isInRange && quote->second.IsQueried() };   // 지난 실행 상태를 그대로 보여 주지 않음

            AlarmState state{ AlarmState::ALARM_WAITING };
            if (!isInRange) state = AlarmState::ALARM_OUT_OF_RANGE;
            else if (!isQueried) state = AlarmState::ALARM_NOT_CHECKED;
            else if (alarm.IsTriggered()) state = AlarmState::ALARM_REACHED;

            if (m_selectedAlarmKey == gemKey) selectedIndex = rows.size();
            rows.push_back(AlarmRow{ ToDisplayName(alarm.GetGem()), alarm.GetTargetPrice(),
                isInRange ? quote->second.GetPrice() : std::nullopt, state });
        }

        if (!selectedIndex.has_value()) m_selectedAlarmKey.reset();   // 목록에서 사라진 알림이면 선택 해제
        m_view->ShowAlarms(rows);
        m_view->SelectAlarm(selectedIndex);
        RefreshFocus();   // 목표가 · 알림 수가 바뀌었을 수 있음
    }

    // 선택한 보석의 일별 최저가 그래프
    void GemFinderManager::RefreshChart()
    {
        RefreshFocus();   // 히어로 띠도 같은 보석으로
        const std::optional<Models::GemSelection> gem{ m_view->GetChartGem() };
        if (!gem.has_value())
        {
            m_view->SetChart(std::wstring{}, {});
            return;
        }

        const std::map<std::string, std::int64_t>& history{ m_service->GetHistory(Models::GemCatalog::MakeKey(*gem)) };
        std::vector<UI::ChartPoint> points;
        points.reserve(history.size());
        for (const auto& [dateKey, price] : history) points.push_back(UI::ChartPoint{ ToChartDateLabel(dateKey), static_cast<double>(price) });

        const std::wstring name{ ToDisplayName(*gem) };
        m_view->SetChart(history.empty() ? std::format(CHART_EMPTY_FORMAT, name) : std::format(CHART_TITLE_FORMAT, name), std::move(points));
    }

    // 전체 · 감시 갱신 시각을 따로 표시
    void GemFinderManager::UpdateStatusText()
    {
        const std::optional<std::int64_t>& lastFull{ m_service->GetLastFullUpdated() };
        const std::optional<std::int64_t>& lastWatch{ m_service->GetLastWatchUpdated() };
        if (!lastFull.has_value() && !lastWatch.has_value())
        {
            m_view->SetStatusText(std::wstring{ NOT_UPDATED_TEXT });
            return;
        }

        std::wstring text{ lastFull.has_value() ? std::format(FULL_STATUS_FORMAT, Core::LocalTime::FormatClock(*lastFull)) : std::wstring{ FULL_NOT_YET_TEXT } };
        if (lastWatch.has_value()) text += std::format(WATCH_STATUS_FORMAT, Core::LocalTime::FormatClock(*lastWatch));
        m_view->SetStatusText(std::move(text));
    }

    // 남은 호출 수 + 예상 호출량 + 일시정지 안내
    void GemFinderManager::UpdateRateLimitText()
    {
        const std::int64_t now{ Core::LocalTime::GetUnixSeconds() };
        const Models::RateLimitState rate{ m_context->m_marketAPI.GetRateLimit() };
        const bool isAutoEnabled{ m_view->IsAutoRefreshChecked() };

        // 429 / 점검으로 자동 갱신을 쉬는 중
        if (isAutoEnabled && m_scheduler.IsPaused(now) && m_scheduler.GetPausedUntil().has_value())
        {
            m_view->SetRateLimitText(std::format(PAUSED_FORMAT, GetPauseText(m_scheduler.GetPauseReason()),
                Core::LocalTime::FormatClock(*m_scheduler.GetPausedUntil())), RateLimitLevel::RATE_ALERT);
            return;
        }

        // 남은 호출이 안전 여유분 이하
        if (rate.IsExhausted(now))
        {
            m_view->SetRateLimitText(std::format(RATE_PROTECT_FORMAT, Core::LocalTime::FormatClock(rate.GetResetAtLocal().value_or(now))),
                RateLimitLevel::RATE_ALERT);
            return;
        }

        // 남은 호출 (아직 응답을 받은 적이 없으면 생략)
        std::wstring text;
        if (rate.GetRemaining().has_value())
        {
            text = std::format(REMAINING_CALLS_FORMAT, *rate.GetRemaining(), rate.GetLimit().value_or(Core::APPConstants::RATE_LIMIT_PER_MINUTE));
        }

        const int estimated{ Services::RefreshScheduler::EstimateRequestsPerMinute(m_service->GetAllTargets().size(),
            m_service->GetWatchedTargets().size(), m_view->GetWatchIntervalSeconds(), m_view->GetFullIntervalMinutes()) };
        text += isAutoEnabled ? std::format(ESTIMATE_FORMAT, estimated) : std::wstring{ AUTO_OFF_TEXT };

        // 예상치가 한도에 가까우면 주황색으로 경고
        const bool isNearLimit{ isAutoEnabled && estimated > Core::APPConstants::RATE_LIMIT_PER_MINUTE - Core::APPConstants::RATE_LIMIT_SAFETY_MARGIN };
        m_view->SetRateLimitText(std::move(text), isNearLimit ? RateLimitLevel::RATE_CAUTION : RateLimitLevel::RATE_NORMAL);
    }
}
