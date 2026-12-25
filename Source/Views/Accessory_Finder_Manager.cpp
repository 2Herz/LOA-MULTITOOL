module LostArkMultiTool.Views.AccessoryFinderManager;

import std;
import LostArkMultiTool.Core.APPExceptions;
import LostArkMultiTool.Core.BackgroundTask;
import LostArkMultiTool.Core.LocalTime;
import LostArkMultiTool.Core.MarketAPI;
import LostArkMultiTool.Core.Notifier;
import LostArkMultiTool.Core.Platform;
import LostArkMultiTool.Core.ToolContext;
import LostArkMultiTool.Models.MarketItem;   // 주문서 줄의 거래소 원본 (이름 · 현재 최저가)
import LostArkMultiTool.Models.RateLimitState;
import LostArkMultiTool.Services.EnchantScrollSearchService;   // 마력 주입 주문서 시세 (모델 · 서비스)
import LostArkMultiTool.Views.AccessoryFinderView;
import LostArkMultiTool.Views.FinderFormat;
import LostArkMultiTool.Views.FinderManagerBase;
import LostArkMultiTool.Views.FinderViewBase;

namespace LostArkMultiTool::Views
{
    namespace
    {
        using FinderFormat::ToWideMessage;   // 예외 메시지(UTF-8) → 화면 문구 (검색기 공용)

        constexpr std::wstring_view TAB_TITLE{ L"악세 검색기" };   // 탭 이름 (탭 위치 · 이름은 그대로)
        constexpr int FIRST_PAGE{ 1 };                              // 첫 페이지 번호

        // ===== 문구 =====
        // 2부(12/23, 오픈 API V11.0.0)부터 경매장 API(GET /auctions/options · POST /auctions/items)가 없어짐
        // → 같은 탭 자리에서 거래소 '주문서'(250000) 마력 주입 주문서 시세를 보여 줌 (경매장 검색 서비스는 지웠고, WinHTTP_Market_API의 경매장 함수는 요청 없이 종료 안내만 던짐)
        constexpr std::wstring_view READY_TEXT{ L"2부부터 경매장 악세 검색 대신 마력 주입 주문서 시세를 보여 줘요. 부위를 고르고 [검색]을 눌러 주세요." };   // 처음 상태
        constexpr std::wstring_view SEARCHING_TEXT{ L"거래소 주문서 검색 중..." };          // 조회 중
        constexpr std::wstring_view SEARCH_DONE_FORMAT{ L"검색 완료 · {}" };                // 조회 끝 ("{}" = 시각)
        constexpr std::wstring_view NO_RESULT_TEXT{ L"조건에 맞는 주문서가 없어요." };      // 0건
        constexpr std::wstring_view SEARCH_FAILED_TEXT{ L"검색하지 못했어요." };            // 실패
        constexpr std::wstring_view PART_CHANGED_TEXT{ L"부위를 바꿨어요. [검색]을 눌러 그 부위 주문서를 불러와 주세요." };   // 받아 둔 목록에 없는 부위
        constexpr std::wstring_view PAGE_INFO_FORMAT{ L"{} / {} 페이지 (총 {}개)" };        // 페이지 글자

        constexpr std::wstring_view NOTICE_TITLE{ L"알림" };
        constexpr std::wstring_view ERROR_TITLE{ L"오류" };
        constexpr std::wstring_view RATE_LIMIT_TITLE{ L"호출 한도" };
        constexpr std::wstring_view MAINTENANCE_TITLE{ L"API 서버 점검" };
        constexpr std::wstring_view RATE_SHORTAGE_FORMAT{ L"남은 호출이 부족해서 이번 검색은 건너뛰었어요.\n{} 이후 다시 시도해 주세요." };

        // 받아 둔 목록이 지금 고른 부위를 담고 있는지 (전체로 받았으면 모든 부위, 부위로 받았으면 같은 부위만)
        [[nodiscard]] bool IsCovered(const std::optional<Models::ScrollPart>& fetched, const std::optional<Models::ScrollPart>& selected) noexcept
        {
            return !fetched.has_value() || fetched == selected;   // 전체로 받음 또는 같은 부위
        }

        // 결과가 있을 때 상태 글자 (받지 않은 부위 → [검색] 안내, 0건 → 없음, 그 외 → 조회 시각)
        [[nodiscard]] std::wstring MakeStatusText(bool isCovered, bool isEmpty, const std::wstring& searchedAtText)
        {
            if (!isCovered) return std::wstring{ PART_CHANGED_TEXT };   // 다른 부위는 다시 조회 필요
            if (isEmpty) return std::wstring{ NO_RESULT_TEXT };         // 조건에 맞는 주문서 없음
            return std::format(SEARCH_DONE_FORMAT, searchedAtText);     // 검색 완료 시각
        }

        // 거른 주문서 전체 → 히어로 · KPI 값 (현재 최저가가 있는 주문서만 셈)
        [[nodiscard]] ScrollStats MakeStats(const std::vector<Models::EnchantScrollQuote>& quotes)
        {
            ScrollStats stats;          // 결과
            std::int64_t priceSum{};    // 현재 최저가 합
            for (const Models::EnchantScrollQuote& quote : quotes)   // 걸러진 주문서 전체 (보이는 페이지만이 아님)
            {
                if (quote.m_item.m_currentMinPrice <= 0.0) continue;                       // 매물 없음
                const std::int64_t price{ std::llround(quote.m_item.m_currentMinPrice) };   // 골드 정수
                priceSum += price;   // 평균을 내려고 더함
                ++stats.m_listedCount;
                if (stats.m_lowestPrice.has_value() && *stats.m_lowestPrice <= price) continue;   // 더 싸지 않음
                stats.m_lowestPrice = price;   // 지금까지 가장 싼 값
                stats.m_lowestName = ToWideMessage(quote.m_item.m_name.c_str());   // 그 주문서 이름 (히어로 설명용)
            }
            if (stats.m_listedCount > 0) stats.m_averagePrice = priceSum / static_cast<std::int64_t>(stats.m_listedCount);   // 평균 (정수 골드)
            return stats;
        }
    }

    AccessoryFinderManager::AccessoryFinderManager() = default;

    AccessoryFinderManager::~AccessoryFinderManager() = default;

    FinderViewBase* AccessoryFinderManager::GetFinderView() const noexcept
    {
        return m_view.get();   // 탭 전달(그리기 · 입력 · 포커스)에 쓰는 화면
    }

    std::wstring_view AccessoryFinderManager::GetTabTitle() const noexcept
    {
        return TAB_TITLE;
    }

    void AccessoryFinderManager::Initialize(Core::ToolContext& context)
    {
        m_context = &context;

        // 모델: 거래소 마력 주입 주문서 시세 (결과는 저장하지 않음)
        m_service = std::make_unique<Services::EnchantScrollSearchService>();

        // 화면: 사용자 동작을 매니저 함수로 연결
        m_view = std::make_unique<AccessoryFinderView>(context.m_platform);
        m_view->SetOnSearch([this] { Search(); });                              // [검색]
        m_view->SetOnPageMove([this](int pageStep) { MovePage(pageStep); });   // 이전 · 다음
        m_view->SetOnCategoryChanged([this] { ApplyFilter(); });               // 부위 · 등급 바꿈
        m_view->SetStatusText(std::wstring{ READY_TEXT });                      // 처음 안내
        UpdatePageInfo();
    }

    void AccessoryFinderManager::Shutdown()
    {
        // 진행 중인 요청이 끝날 때까지 기다린 뒤 정리 (Application이 공용 API를 지우기 전에 → 사라진 객체를 쓰지 않게)
        m_searchTask.Wait();

        m_view.reset();
        m_service.reset();
        m_context = nullptr;
    }

    // 탭을 열면 포커스만 되돌림 (주문서 조회는 [검색]을 누를 때만 → 호출 한도 절약)
    void AccessoryFinderManager::OnActivated()
    {
        if (!m_view) return;
        m_view->RestoreFocus();
    }

    void AccessoryFinderManager::Update(double deltaSeconds)
    {
        if (!m_view) return;

        m_view->Update(deltaSeconds);
        UpdateBackground(deltaSeconds);   // 백그라운드 작업은 안 보는 탭과 같은 흐름
    }

    void AccessoryFinderManager::UpdateBackground([[maybe_unused]] double deltaSeconds)   // 안 보는 탭의 가벼운 갱신 (화면 갱신 없음)
    {
        if (!m_view) return;   // 초기화 전 · 정리 뒤
        if (m_searchTask.IsReady()) FinishSearch();   // 검색 결과 반영 (표는 바로 채워 둠 → 탭을 다시 열면 최신)
    }

    // 키를 바꿔도 자동으로 조회하지 않음 (다음 [검색]부터 새 키 사용)
    void AccessoryFinderManager::OnAPIKeyChanged()
    {
    }

    void AccessoryFinderManager::Search()
    {
        if (!m_view) return;
        RequestSearch(m_view->GetScrollPart());   // 고른 부위 (전체면 250000)
    }

    // 받아 둔 목록 안에서만 넘김 (거래소 조회 없음)
    void AccessoryFinderManager::MovePage(int pageStep)
    {
        if (!m_hasResult) return;              // 아직 결과 없음
        ShowPage(m_page.m_page + pageStep);   // 범위는 MakePage가 맞춤
    }

    void AccessoryFinderManager::RequestSearch(std::optional<Models::ScrollPart> part)
    {
        if (m_searchTask.IsRunning() || !CheckRateLimit()) return;   // 조회 중 · 한도 부족

        m_runningPart = part;                                         // 조회 중인 부위
        m_view->SetBusy(true);                                        // 버튼 잠금
        m_view->SetStatusText(std::wstring{ SEARCHING_TEXT });        // 상태

        const Services::EnchantScrollSearchService* service{ m_service.get() };   // 서비스 (작업보다 오래 삶, Shutdown이 기다림)
        Core::MarketAPI* marketAPI{ &m_context->m_marketAPI };                     // 공용 API
        m_searchTask.Start([service, marketAPI, part]
        {
            return service->FetchQuotes(*marketAPI, part);   // 그 부위 주문서 전체 (마지막 페이지까지)
        });
    }

    // 결과를 받으면 지금 조건으로 걸러 첫 페이지 (실패하면 이전 결과를 그대로 둠)
    void AccessoryFinderManager::FinishSearch()
    {
        m_view->SetBusy(false);   // 버튼 풀기

        try
        {
            m_quotes = m_searchTask.TakeResult();                                                    // 받은 주문서
            m_fetchedPart = m_runningPart;                                                           // 받은 부위
            m_hasResult = true;                                                                      // 결과 있음
            m_searchedAtText = Core::LocalTime::FormatClock(Core::LocalTime::GetUnixSeconds());     // 조회 시각
            ShowPage(FIRST_PAGE);                                                                    // 첫 페이지
            m_view->SetStatusText(MakeStatusText(IsCovered(m_fetchedPart, m_view->GetScrollPart()), m_page.m_totalCount == 0, m_searchedAtText));   // 상태 (조회 중에 부위를 바꿨을 수 있음)
        }
        catch (const std::exception& error)
        {
            m_view->SetStatusText(std::wstring{ SEARCH_FAILED_TEXT });
            ShowRequestError(error);
        }

        m_runningPart.reset();   // 조회 끝
        UpdatePageInfo();
    }

    // 부위 · 등급을 바꾸면 받아 둔 목록을 다시 거름 (받지 않은 부위면 [검색] 안내)
    void AccessoryFinderManager::ApplyFilter()
    {
        if (!m_view || !m_hasResult) return;   // 결과가 없으면 거를 것도 없음
        ShowPage(FIRST_PAGE);                  // 첫 페이지부터
        if (m_searchTask.IsRunning()) return;  // 조회 중이면 "검색 중..."을 그대로 둠
        m_view->SetStatusText(MakeStatusText(IsCovered(m_fetchedPart, m_view->GetScrollPart()), m_page.m_totalCount == 0, m_searchedAtText));   // 받은 부위로 돌아오면 안내도 되돌림
    }

    // 지금 화면 조건(부위 · 등급)으로 거른 목록의 page쪽을 표에 보여 줌
    void AccessoryFinderManager::ShowPage(int page)
    {
        const std::vector<Models::EnchantScrollQuote> filtered{
            Services::EnchantScrollSearchService::Filter(m_quotes, m_view->GetScrollPart(), m_view->GetScrollGrade()) };   // 거른 목록
        m_page = Services::EnchantScrollSearchService::MakePage(filtered, page);   // 한 페이지
        m_view->ShowScrolls(m_page, m_searchedAtText);                              // 표
        ScrollStats stats{ MakeStats(filtered) };                                    // 히어로 · KPI (거른 목록 전체 기준)
        stats.m_needsSearch = !IsCovered(m_fetchedPart, m_view->GetScrollPart());     // 아직 받지 않은 부위인지
        m_view->SetStats(std::move(stats));                                          // 화면에 넘김
        UpdatePageInfo();                                                           // 페이지 글자 · 버튼
    }

    bool AccessoryFinderManager::CheckRateLimit()
    {
        const std::int64_t now{ Core::LocalTime::GetUnixSeconds() };
        const Models::RateLimitState rate{ m_context->m_marketAPI.GetRateLimit() };
        if (!rate.IsExhausted(now)) return true;

        m_context->m_notifier.ShowMessage(std::wstring{ NOTICE_TITLE },
            std::format(RATE_SHORTAGE_FORMAT, Core::LocalTime::FormatClock(rate.GetResetAtLocal().value_or(now))), Core::NoticeKind::NOTICE_INFO, nullptr);
        return false;
    }

    // 상황별 안내 (보석 · 유각 검색기의 수동 조회와 같은 방식)
    void AccessoryFinderManager::ShowRequestError(const std::exception& error)
    {
        const std::wstring message{ ToWideMessage(error.what()) };
        if (dynamic_cast<const Core::APIKeyInvalidException*>(&error) != nullptr)
        {
            HandleAPIKeyError(error.what());
        }
        else if (dynamic_cast<const Core::APIRateLimitException*>(&error) != nullptr)
        {
            m_context->m_notifier.ShowMessage(std::wstring{ RATE_LIMIT_TITLE }, message, Core::NoticeKind::NOTICE_WARNING, nullptr);
        }
        else if (dynamic_cast<const Core::APIMaintenanceException*>(&error) != nullptr)
        {
            m_context->m_notifier.ShowMessage(std::wstring{ MAINTENANCE_TITLE }, message, Core::NoticeKind::NOTICE_INFO, nullptr);
        }
        else
        {
            m_context->m_notifier.ShowMessage(std::wstring{ ERROR_TITLE }, message, Core::NoticeKind::NOTICE_ERROR, nullptr);
        }
    }

    // "2 / 5 페이지 (총 48개)" + 이전 · 다음 버튼 사용 여부
    void AccessoryFinderManager::UpdatePageInfo()
    {
        if (!m_hasResult || m_page.m_pageCount == 0)   // 결과 없음
        {
            m_view->SetPageInfo(std::wstring{}, false, false);
            return;
        }

        m_view->SetPageInfo(std::format(PAGE_INFO_FORMAT, m_page.m_page, m_page.m_pageCount, m_page.m_totalCount),
            m_page.m_page > FIRST_PAGE, m_page.m_page < m_page.m_pageCount);
    }
}
