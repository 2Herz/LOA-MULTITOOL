module LostArkMultiTool.Views.RefineBookFinderManager;

import std;
import LostArkMultiTool.Core.LocalTime;
import LostArkMultiTool.Core.MarketAPI;
import LostArkMultiTool.Core.RefineBookPriceService;
import LostArkMultiTool.Core.ToolContext;
import LostArkMultiTool.Models.MarketItem;
import LostArkMultiTool.Models.RefineBookQuote;
import LostArkMultiTool.Services.MarketRefineBookPriceService;
import LostArkMultiTool.Views.FinderFormat;
import LostArkMultiTool.Views.MarketFinderManagerBase;
import LostArkMultiTool.Views.MarketFinderViewBase;
import LostArkMultiTool.Views.RefineBookFinderView;

namespace LostArkMultiTool::Views
{
    namespace
    {
        using FinderFormat::ToWideMessage;   // 예외 메시지(UTF-8) → 화면 문구 (검색기 공용)

        constexpr std::wstring_view TAB_TITLE{ L"강화책 검색기" };
        constexpr double PERCENT_SCALE{ 100.0 };   // 비율 → 퍼센트

        // ===== 문구 =====
        constexpr std::wstring_view NOT_UPDATED_TEXT{ L"아직 조회하지 않았어요." };
        constexpr std::wstring_view STATUS_FORMAT{ L"마지막 갱신 {}" };

        // 공통 조회 흐름에 넘길 강화책 검색기 글자 (트레이 안내 · 조회 중 · 자동 갱신 실패 · 완료 토스트)
        constexpr MarketFinderTexts FINDER_TEXTS{ L"강화책", L"위대한 불씨 · 바늘 시세 조회 중...", L"강화책 시세 자동 갱신 실패", L"강화책 시세를 갱신했어요." };

        // 시세 하나 → 표 한 행 (등락 = 직전 갱신 대비, 변동률 = 전일 평균가 대비)
        [[nodiscard]] RefineBookRow MakeRow(const Models::RefineBookQuote& quote)
        {
            const Models::MarketItem& item{ quote.m_item };
            RefineBookRow row{ ToWideMessage(item.m_name.c_str()), item.m_gradeName, item.m_currentMinPrice, std::nullopt,
                item.m_yesterdayAvgPrice, item.m_recentPrice, std::nullopt };

            if (quote.m_previousMinPrice.has_value() && *quote.m_previousMinPrice > 0.0 && item.m_currentMinPrice > 0.0)
            {
                row.m_diff = item.m_currentMinPrice - *quote.m_previousMinPrice;
            }
            if (item.m_yesterdayAvgPrice > 0.0 && item.m_currentMinPrice > 0.0)
            {
                row.m_dayChangeRate = (item.m_currentMinPrice - item.m_yesterdayAvgPrice) / item.m_yesterdayAvgPrice * PERCENT_SCALE;
            }
            return row;
        }
    }

    RefineBookFinderManager::RefineBookFinderManager()
        : MarketFinderManagerBase{ FINDER_TEXTS }   // 강화책 검색기 글자로 공통 흐름 준비
    {
    }

    // 진행 중인 조회가 서비스를 쓰고 있을 수 있으므로 서비스보다 먼저 끝냄 (Shutdown 없이 종료되는 경우 대비)
    RefineBookFinderManager::~RefineBookFinderManager()
    {
        StopRefresh();
    }

    std::wstring_view RefineBookFinderManager::GetTabTitle() const noexcept
    {
        return TAB_TITLE;
    }

    void RefineBookFinderManager::Initialize(Core::ToolContext& context)
    {
        m_context = &context;

        // 모델: 거래소 위대한 불씨 · 바늘 시세 (실행 중에만 보관, 2부에서 야금술 · 재봉술 대신)
        m_service = std::make_unique<Services::MarketRefineBookPriceService>();

        // 화면: 사용자 동작을 매니저 함수로 연결
        m_view = std::make_unique<RefineBookFinderView>(context.m_platform);
        ConnectRefreshControls();   // [시세 갱신] · 자동 갱신 체크 → 공통 조회 흐름

        RefreshTables();
    }

    void RefineBookFinderManager::Shutdown()
    {
        // 진행 중인 요청이 끝날 때까지 기다린 뒤 정리 (Application이 공용 API를 지우기 전에 → 사라진 객체를 쓰지 않게)
        StopRefresh();

        m_view.reset();
        m_service.reset();
        m_context = nullptr;
    }

    MarketFinderViewBase* RefineBookFinderManager::GetMarketView() const noexcept
    {
        return m_view.get();   // 공통 흐름 · 그리기 · 입력이 쓰는 화면
    }

    // 서비스 포인터만 담아 백그라운드에서 조회 (매니저 상태는 건드리지 않음)
    auto RefineBookFinderManager::MakeFetchWork(Core::MarketAPI& marketAPI) const -> FetchWork
    {
        const Core::RefineBookPriceService* service{ m_service.get() };
        return [service, &marketAPI]
        {
            return service->FetchQuotes(marketAPI);
        };
    }

    void RefineBookFinderManager::ApplyQuotes(QuoteList quotes)
    {
        m_service->ApplyQuotes(std::move(quotes));   // 직전 시세와 비교해 등락 계산
    }

    void RefineBookFinderManager::RefreshQuotes(bool)
    {
        RefreshTables();   // 성공 · 실패와 상관없이 표 · 상태 글자를 다시 채움
    }

    // 서비스가 정해 둔 순서 그대로 종류별로 나눠 채움
    void RefineBookFinderManager::RefreshTables()
    {
        if (!m_view) return;

        std::vector<RefineBookRow> metallurgyRows;
        std::vector<RefineBookRow> tailoringRows;
        for (const Models::RefineBookQuote& quote : m_service->GetQuotes())
        {
            (quote.m_kind == Models::RefineBookKind::BOOK_METALLURGY ? metallurgyRows : tailoringRows).push_back(MakeRow(quote));
        }
        m_view->ShowMetallurgy(metallurgyRows);
        m_view->ShowTailoring(tailoringRows);

        const std::optional<std::int64_t>& lastUpdated{ m_service->GetLastUpdated() };
        m_view->SetUpdatedText(lastUpdated.has_value() ? Core::LocalTime::FormatClock(*lastUpdated) : std::wstring{});   // KPI "마지막 갱신"

        // 상태: 조회 중이면 그대로, 아니면 종류 수 + 마지막 갱신 시각
        if (IsRefreshing()) return;

        if (!lastUpdated.has_value())
        {
            m_view->SetStatusText(std::wstring{ NOT_UPDATED_TEXT });
            return;
        }
        m_view->SetStatusText(std::format(STATUS_FORMAT, Core::LocalTime::FormatClock(*lastUpdated)));
    }
}
