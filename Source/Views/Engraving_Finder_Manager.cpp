module LostArkMultiTool.Views.EngravingFinderManager;

import std;
import LostArkMultiTool.Core.EngravingPriceService;
import LostArkMultiTool.Core.LocalTime;
import LostArkMultiTool.Core.Notifier;
import LostArkMultiTool.Core.MarketAPI;
import LostArkMultiTool.Core.Platform;
import LostArkMultiTool.Core.PriceHistoryRepository;
import LostArkMultiTool.Core.ToolContext;
import LostArkMultiTool.Models.EngravingQuote;
import LostArkMultiTool.Models.MarketItem;
import LostArkMultiTool.Models.PriceHistory;
import LostArkMultiTool.Services.JSONPriceHistoryRepository;
import LostArkMultiTool.Services.MarketEngravingPriceService;
import LostArkMultiTool.Views.EngravingFinderView;
import LostArkMultiTool.Views.FinderFormat;
import LostArkMultiTool.Views.MarketFinderManagerBase;
import LostArkMultiTool.Views.MarketFinderViewBase;
import LostArkMultiTool.Views.PriceHistoryChart;

namespace LostArkMultiTool::Views
{
    namespace
    {
        using FinderFormat::ToWideMessage;   // 예외 메시지(UTF-8) → 화면 문구 (검색기 공용)

        constexpr std::wstring_view TAB_TITLE{ L"유각 시세 검색기" };

        // ===== 문구 =====
        constexpr std::wstring_view NOT_UPDATED_TEXT{ L"아직 조회하지 않았어요." };
        constexpr std::wstring_view STATUS_FORMAT{ L"{}종 · 마지막 갱신 {}" };
        constexpr std::wstring_view FILTERED_STATUS_FORMAT{ L"검색 결과 {}/{}종 · 마지막 갱신 {}" };
        constexpr std::wstring_view LOAD_WARNING_TITLE{ L"저장 파일 안내" };   // 손상된 기록 파일을 백업으로 복구했을 때
        constexpr std::wstring_view SAVE_ERROR_TITLE{ L"저장 오류" };
        constexpr std::wstring_view SAVE_ERROR_TEXT{ L"각인서 시세 기록을 저장하지 못했어요.\n" };
        constexpr std::wstring_view CHART_TITLE_FORMAT{ L"{} 최저가 추이" };               // 그래프 제목 (각인서 이름)
        constexpr std::wstring_view CHART_EMPTY_FORMAT{ L"{} — 아직 기록이 없어요" };      // 고른 각인서에 기록이 없을 때
        constexpr std::wstring_view CHART_HINT_TEXT{ L"표에서 각인서를 고르면 일별 최저가 그래프가 보여요" };   // 아직 아무것도 고르지 않았을 때
        constexpr std::wstring_view SEARCH_IGNORED_CHARACTERS{ L" \t" };   // 검색할 때 무시하는 글자 (띄어쓰기 차이)
        constexpr std::size_t TREND_DAY_COUNT{ 14 };                                     // 추이 선에 쓰는 최근 기록 일수

        // 공통 조회 흐름에 넘길 유각 검색기 글자 (트레이 안내 · 조회 중 · 자동 갱신 실패 · 완료 토스트)
        constexpr MarketFinderTexts FINDER_TEXTS{ L"유각", L"유물 각인서 시세 조회 중...", L"유각 시세 자동 갱신 실패", L"유각 시세를 갱신했어요." };

        // 일별 최저가 기록 → 추이 선 값 (날짜순 마지막 TREND_DAY_COUNT일)
        [[nodiscard]] std::vector<double> MakeTrend(const std::map<std::string, std::int64_t>& days)
        {
            std::vector<double> trend;                                         // 결과
            const std::size_t skip{ days.size() > TREND_DAY_COUNT ? days.size() - TREND_DAY_COUNT : 0 };   // 오래된 날은 건너뜀
            std::size_t index{};                                               // 지금까지 본 날 수
            for (const auto& [dateKey, price] : days)
            {
                if (index++ < skip) continue;
                trend.push_back(static_cast<double>(price));
            }
            return trend;
        }

        // 띄어쓰기를 뺀 글자 ("아드 레날린" → "아드레날린", 검색어 · 이름 비교용)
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

        // 변동률이 없는 행은 정렬 방향과 상관없이 맨 아래로
        [[nodiscard]] bool CompareChange(const EngravingRow& left, const EngravingRow& right, bool isDescending) noexcept
        {
            if (left.m_dayChangeRate.has_value() != right.m_dayChangeRate.has_value()) return left.m_dayChangeRate.has_value();
            if (!left.m_dayChangeRate.has_value()) return false;
            return isDescending ? *left.m_dayChangeRate > *right.m_dayChangeRate : *left.m_dayChangeRate < *right.m_dayChangeRate;
        }

        // 매물이 없는(0) 행은 정렬 방향과 상관없이 맨 아래로
        [[nodiscard]] bool ComparePrice(const EngravingRow& left, const EngravingRow& right, bool isDescending) noexcept
        {
            const bool hasLeft{ left.m_currentMinPrice > 0.0 };
            const bool hasRight{ right.m_currentMinPrice > 0.0 };
            if (hasLeft != hasRight) return hasLeft;
            return isDescending ? left.m_currentMinPrice > right.m_currentMinPrice : left.m_currentMinPrice < right.m_currentMinPrice;
        }

        // 정렬 기준에 맞게 정렬 (같은 값이면 이름 순 → 갱신할 때마다 순서가 흔들리지 않게)
        void SortRows(std::vector<EngravingRow>& rows, EngravingSortOrder order)
        {
            std::ranges::stable_sort(rows, [](const EngravingRow& left, const EngravingRow& right) { return left.m_name < right.m_name; });
            if (order == EngravingSortOrder::SORT_NAME) return;

            std::ranges::stable_sort(rows, [order](const EngravingRow& left, const EngravingRow& right)
            {
                switch (order)
                {
                    case EngravingSortOrder::SORT_PRICE_ASC:   return ComparePrice(left, right, false);
                    case EngravingSortOrder::SORT_CHANGE_DESC: return CompareChange(left, right, true);
                    case EngravingSortOrder::SORT_CHANGE_ASC:  return CompareChange(left, right, false);
                    default:                                   return ComparePrice(left, right, true);
                }
            });
        }
    }

    EngravingFinderManager::EngravingFinderManager()
        : MarketFinderManagerBase{ FINDER_TEXTS }   // 유각 검색기 글자로 공통 흐름 준비
    {
    }

    // 진행 중인 조회가 서비스를 쓰고 있을 수 있으므로 서비스보다 먼저 끝냄 (Shutdown 없이 종료되는 경우 대비)
    EngravingFinderManager::~EngravingFinderManager()
    {
        StopRefresh();
    }

    std::wstring_view EngravingFinderManager::GetTabTitle() const noexcept
    {
        return TAB_TITLE;
    }

    void EngravingFinderManager::Initialize(Core::ToolContext& context)
    {
        m_context = &context;

        // 모델: 거래소 유물 각인서 시세 (실행 중에만 보관)
        m_service = std::make_unique<Services::MarketEngravingPriceService>();

        // 모델: 각인서별 일별 최저가 기록 (EngravingFinderData.json, 손상되면 백업으로 복구하고 안내)
        m_historyRepository = std::make_unique<Services::JSONPriceHistoryRepository>(Services::PriceHistoryFiles::ENGRAVING_FILE_NAME);
        if (const std::optional<std::string>& warning{ m_historyRepository->GetLoadWarning() }; warning.has_value())
        {
            context.m_notifier.ShowMessage(std::wstring{ LOAD_WARNING_TITLE }, ToWideMessage(warning->c_str()), Core::NoticeKind::NOTICE_WARNING, nullptr);
        }

        // 화면: 사용자 동작을 매니저 함수로 연결
        m_view = std::make_unique<EngravingFinderView>(context.m_platform);
        ConnectRefreshControls();   // [시세 갱신] · 자동 갱신 체크 → 공통 조회 흐름
        m_view->SetOnFilterChanged([this] { RefreshTable(); });
        m_view->SetOnRowSelected([this] { SelectRow(); });   // 표 행을 고르면 그 각인서의 그래프
        m_view->SetOnFavoriteToggled([this] { ToggleFavorite(); });   // [즐겨찾기] 버튼 → 고른 각인서 추가 ↔ 해제

        RefreshTable();
    }

    void EngravingFinderManager::Shutdown()
    {
        // 진행 중인 요청이 끝날 때까지 기다린 뒤 정리 (Application이 공용 API를 지우기 전에 → 사라진 객체를 쓰지 않게)
        StopRefresh();

        // 저장하지 못한 기록이 남아 있으면 마지막으로 한 번 더 저장 (종료 중이라 실패해도 알리지 않음)
        if (m_historyRepository && m_isHistoryDirty)
        {
            try
            {
                m_historyRepository->Save();
            }
            catch (const std::exception&)
            {
                // 종료 중에는 알림을 띄울 수 없어 건너뜀
            }
        }

        m_view.reset();
        m_historyRepository.reset();
        m_service.reset();
        m_context = nullptr;
    }

    MarketFinderViewBase* EngravingFinderManager::GetMarketView() const noexcept
    {
        return m_view.get();   // 공통 흐름 · 그리기 · 입력이 쓰는 화면
    }

    // 서비스 포인터만 담아 백그라운드에서 조회 (매니저 상태는 건드리지 않음)
    auto EngravingFinderManager::MakeFetchWork(Core::MarketAPI& marketAPI) const -> FetchWork
    {
        const Core::EngravingPriceService* service{ m_service.get() };
        return [service, &marketAPI]
        {
            return service->FetchQuotes(marketAPI);
        };
    }

    void EngravingFinderManager::ApplyQuotes(QuoteList quotes)
    {
        m_service->ApplyQuotes(std::move(quotes));   // 직전 시세와 비교해 등락 계산
    }

    void EngravingFinderManager::OnQuotesApplied()
    {
        RecordHistory();   // 새 시세로 오늘의 각인서별 최저가 기록
    }

    void EngravingFinderManager::RefreshQuotes(bool)
    {
        RefreshTable();   // 성공 · 실패와 상관없이 표 · 상태 글자를 다시 채움
    }

    // 전체 시세 → KPI · 요약 값 (실제 시세만 사용, 계산할 수 없는 값은 비워 둠)
    EngravingStats EngravingFinderManager::BuildStats(const std::vector<Models::EngravingQuote>& quotes) const
    {
        EngravingStats stats;                                   // 결과
        stats.m_quoteCount = quotes.size();                     // 조회한 종류 수
        double rateSum{};                                       // 변동률 합
        std::size_t rateCount{};                                // 변동률을 계산할 수 있는 종류 수
        for (const Models::EngravingQuote& quote : quotes)
        {
            if (quote.GetCurrentMinPrice() > 0.0) ++stats.m_listedCount;   // 매물이 있는 종류
            if (const std::optional<double> rate{ quote.GetDayChangeRate() }; rate.has_value())
            {
                rateSum += *rate;
                ++rateCount;
                if (*rate < 0.0) ++stats.m_fallCount;                      // 전일보다 내린 종류
                if (*rate > stats.m_riseRate)                              // 가장 많이 오른 각인서 (0보다 큰 것만)
                {
                    stats.m_riseRate = *rate;   // 지금까지 가장 큰 상승률
                    stats.m_riseName = ToWideMessage(quote.GetName().c_str());   // 그 각인서 이름
                }
            }
            if (quote.GetCurrentMinPrice() > stats.m_topPrice)             // 가장 비싼 각인서
            {
                stats.m_topPrice = quote.GetCurrentMinPrice();
                stats.m_topName = ToWideMessage(quote.GetName().c_str());
            }
        }
        if (rateCount > 0) stats.m_averageRate = rateSum / static_cast<double>(rateCount);   // 평균 변동률

        if (const std::optional<std::int64_t>& lastUpdated{ m_service->GetLastUpdated() }; lastUpdated.has_value())
        {
            stats.m_updatedText = Core::LocalTime::FormatClock(*lastUpdated);   // 마지막 갱신 시각
        }
        return stats;
    }

    // 검색어(띄어쓰기 무시)로 거르고 정렬 기준대로 표 채우기
    void EngravingFinderManager::RefreshTable()
    {
        if (!m_view) return;

        const std::vector<Models::EngravingQuote>& quotes{ m_service->GetQuotes() };
        const std::wstring keyword{ RemoveSpaces(m_view->GetSearchText()) };
        const Models::PriceHistory& history{ m_historyRepository->GetHistory() };   // 기록 · 즐겨찾기
        const bool isFavoriteOnly{ m_view->IsFavoriteOnly() };                      // 즐겨찾기만 보기

        std::vector<EngravingRow> rows;
        rows.reserve(quotes.size());
        for (const Models::EngravingQuote& quote : quotes)
        {
            const bool isFavorite{ history.IsFavorite(quote.GetName()) };          // 즐겨찾기 각인서인지
            if (isFavoriteOnly && !isFavorite) continue;                            // 즐겨찾기만 보기면 나머지는 숨김

            std::wstring name{ ToWideMessage(quote.GetName().c_str()) };
            if (!keyword.empty() && !RemoveSpaces(name).contains(keyword)) continue;

            rows.push_back(EngravingRow{ std::move(name), quote.GetCurrentMinPrice(), quote.GetDiff(),
                quote.GetYesterdayAvgPrice(), quote.GetRecentPrice(), quote.GetDayChangeRate(), quote.GetName(),
                MakeTrend(history.GetDays(quote.GetName())), isFavorite });   // 추이 선 = 일별 최저가 기록
        }

        SortRows(rows, m_view->GetSortOrder());
        std::ranges::stable_partition(rows, &EngravingRow::m_isFavorite);   // 즐겨찾기를 맨 위로 (정렬 순서는 그대로)
        m_view->ShowRows(rows, quotes.size());
        m_view->SetStats(BuildStats(quotes));   // KPI · 요약 (검색과 상관없이 전체 시세 기준)

        // 표 행 순서대로 기록 키를 보관하고, 고른 각인서가 아직 표에 있으면 선택을 유지 (정렬 · 검색으로 순서가 바뀌어도)
        m_rowKeys.clear();
        for (const EngravingRow& row : rows) m_rowKeys.push_back(row.m_key);
        std::optional<std::size_t> selectedRow;   // 표에서 다시 선택할 행
        if (m_selectedKey.has_value())
        {
            if (const auto found{ std::ranges::find(m_rowKeys, *m_selectedKey) }; found != m_rowKeys.end())
            {
                selectedRow = static_cast<std::size_t>(std::distance(m_rowKeys.begin(), found));
            }
        }
        m_view->SelectRow(selectedRow);
        RefreshHero();    // 고른 각인서의 새 시세
        RefreshChart();   // 시세가 바뀌면 그래프도 새 기록으로
        RefreshFavoriteButton();   // 고른 행이 사라졌거나 즐겨찾기 상태가 바뀌었을 수 있음

        // 상태: 조회 중이면 그대로, 아니면 종류 수 + 마지막 갱신 시각
        if (IsRefreshing()) return;

        const std::optional<std::int64_t>& lastUpdated{ m_service->GetLastUpdated() };
        if (!lastUpdated.has_value())
        {
            m_view->SetStatusText(std::wstring{ NOT_UPDATED_TEXT });
            return;
        }

        const std::wstring clock{ Core::LocalTime::FormatClock(*lastUpdated) };
        m_view->SetStatusText(keyword.empty() ? std::format(STATUS_FORMAT, quotes.size(), clock)
                                              : std::format(FILTERED_STATUS_FORMAT, rows.size(), quotes.size(), clock));
    }

    // 조회가 성공했을 때: 매물이 있는(현재 최저가 > 0) 각인서마다 오늘(오전 6시 기준) 최저가를 기록 (그날 더 싸면 갱신)
    void EngravingFinderManager::RecordHistory()
    {
        const std::string dayKey{ Core::LocalTime::MakeDateKey(Core::LocalTime::GetGameToday()) };   // 오늘 날짜 키
        Models::PriceHistory& history{ m_historyRepository->GetHistory() };                           // 기록
        bool isChanged{};   // 새로 기록하거나 갱신한 값이 있는지

        for (const Models::EngravingQuote& quote : m_service->GetQuotes())
        {
            if (quote.GetCurrentMinPrice() <= 0.0) continue;   // 매물이 없으면 기록하지 않음
            if (history.RecordLowest(quote.GetName(), dayKey, std::llround(quote.GetCurrentMinPrice()))) isChanged = true;
        }

        // 바뀐 게 있거나 지난번 저장에 실패했으면 저장
        if (isChanged || m_isHistoryDirty) SaveHistory();
    }

    // 기록 저장 (실패하면 알리고, 다음 조회 · 종료 때 다시 시도)
    void EngravingFinderManager::SaveHistory()
    {
        try
        {
            m_historyRepository->Save();   // 임시 파일 → 교체 방식 저장
            m_isHistoryDirty = false;
        }
        catch (const std::exception& error)
        {
            m_isHistoryDirty = true;       // 다음 기회에 다시 저장
            m_context->m_notifier.ShowToast(std::wstring{ SAVE_ERROR_TEXT } + ToWideMessage(error.what()), Core::NoticeKind::NOTICE_ERROR);
        }
    }

    // 표에서 행을 골랐을 때: 그 행의 각인서가 그래프 대상
    void EngravingFinderManager::SelectRow()
    {
        const std::optional<std::size_t> row{ m_view->GetSelectedRow() };
        if (!row.has_value() || *row >= m_rowKeys.size()) return;   // 선택이 없으면 그대로 둠

        m_selectedKey = m_rowKeys[*row];
        RefreshHero();   // 히어로도 새로 고른 각인서로
        RefreshChart();
        RefreshFavoriteButton();   // 고른 각인서에 맞게 추가 / 해제 글자
    }

    // 히어로: 고른 각인서의 시세 (고르지 않았거나 시세 목록에 없으면 가장 비싼 각인서, 시세가 없으면 빈 값 → 화면이 안내)
    void EngravingFinderManager::RefreshHero()
    {
        if (!m_view) return;
        const std::vector<Models::EngravingQuote>& quotes{ m_service->GetQuotes() };   // 전체 시세
        auto found{ m_selectedKey.has_value() ? std::ranges::find(quotes, *m_selectedKey, &Models::EngravingQuote::GetName) : quotes.end() };   // 고른 각인서
        const bool isSelected{ found != quotes.end() };                                 // 표에서 골랐는지
        if (!isSelected) found = std::ranges::max_element(quotes, {}, &Models::EngravingQuote::GetCurrentMinPrice);   // 가장 비싼 각인서

        EngravingHero hero;   // 시세가 없으면 빈 값
        if (found != quotes.end())   // 보여 줄 각인서가 있음 (시세가 비어 있지 않음)
        {
            hero = EngravingHero{ ToWideMessage(found->GetName().c_str()), found->GetCurrentMinPrice(), found->GetDayChangeRate(), isSelected };   // 이름 · 최저가 · 변동률 · 직접 골랐는지
        }
        m_view->SetHero(std::move(hero));   // 비어 있으면 화면이 조회 전 안내를 보여 줌
    }

    // 고른 각인서를 즐겨찾기에 추가하거나 해제하고 바로 저장 (표에 보이는 행만 대상)
    void EngravingFinderManager::ToggleFavorite()
    {
        const std::optional<std::size_t> row{ m_view->GetSelectedRow() };
        if (!row.has_value() || *row >= m_rowKeys.size()) return;   // 고른 행이 없으면 무시

        m_historyRepository->GetHistory().ToggleFavorite(m_rowKeys[*row]);   // 추가 ↔ 해제
        SaveHistory();                                                       // 즐겨찾기는 바로 저장 (실패하면 다음 기회에 다시)
        RefreshTable();                                                      // ★ 표시 · 순서 · 버튼 글자 갱신
    }

    // [즐겨찾기] 버튼: 표에서 고른 행이 있을 때만 활성, 즐겨찾기면 "해제"
    void EngravingFinderManager::RefreshFavoriteButton()
    {
        if (!m_view) return;
        const std::optional<std::size_t> row{ m_view->GetSelectedRow() };          // 표에서 고른 행
        const bool hasSelection{ row.has_value() && *row < m_rowKeys.size() };     // 고른 행이 표에 있는지
        m_view->SetFavoriteButton(hasSelection, hasSelection && m_historyRepository->GetHistory().IsFavorite(m_rowKeys[*row]));
    }

    // 고른 각인서의 일별 최저가 그래프 (고르지 않았으면 안내 문구)
    void EngravingFinderManager::RefreshChart()
    {
        if (!m_view) return;
        if (!m_selectedKey.has_value())
        {
            m_view->SetChart(std::wstring{ CHART_HINT_TEXT }, {});
            return;
        }

        const std::map<std::string, std::int64_t>& days{ m_historyRepository->GetHistory().GetDays(*m_selectedKey) };
        const std::wstring name{ ToWideMessage(m_selectedKey->c_str()) };
        m_view->SetChart(days.empty() ? std::format(CHART_EMPTY_FORMAT, name) : std::format(CHART_TITLE_FORMAT, name), BuildPriceChartPoints(days));
    }
}
