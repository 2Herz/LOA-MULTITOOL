module LostArkMultiTool.Services.MarketRefineBookPriceService;

import std;
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Core.LocalTime;
import LostArkMultiTool.Core.MarketAPI;
import LostArkMultiTool.Core.RefineBookPriceService;
import LostArkMultiTool.Models.MarketItem;
import LostArkMultiTool.Models.RefineBookQuote;

namespace LostArkMultiTool::Services
{
    namespace
    {
        // ===== 표에 보여 줄 재료 · 순서 (2부 <신들의 전쟁>, 12/23 공지) =====
        // 1부 야금술 · 재봉술은 2부에서 안 써서 목록에서 뺌 → 위대한 불씨 · 위대한 바늘만 조회
        // 12/23 오픈 API 확인: 거래소 '성장 재료'(50000)에 "위대한 불씨"(66420013) · "위대한 바늘"(66420014) 한 종류씩, 영웅 · 묶음 1
        // → 이름에 검색어가 들어간 매물은 모두 보여 주고 (나중에 단계 · 귀속 이름이 생겨도 따라가게),
        //    이름이 검색어와 똑같은 매물을 맨 위, 나머지는 이름순
        constexpr std::size_t EXACT_NAME_ORDER{ 0 };   // 이름이 검색어와 똑같은 매물 ("위대한 불씨")
        constexpr std::size_t OTHER_NAME_ORDER{ 1 };   // 검색어가 들어간 다른 이름 (단계 · 귀속 표시 등)

        constexpr std::string_view IGNORED_CHARACTERS{ " \t" };   // 이름을 비교할 때 무시하는 글자

        // 띄어쓰기를 뺀 이름 ("위대한 불씨" → "위대한불씨")
        [[nodiscard]] std::string RemoveSpaces(std::string_view text)
        {
            std::string compact;   // 결과
            compact.reserve(text.size());   // 미리 확보
            for (const char character : text)   // 글자마다
            {
                if (!IGNORED_CHARACTERS.contains(character)) compact.push_back(character);   // 공백 · 탭은 건너뜀
            }
            return compact;   // 띄어쓰기를 뺀 이름
        }

        // 정렬 번호 (검색어와 같은 이름 = 0, 그 밖 = 1)
        [[nodiscard]] std::size_t GetOrderIndex(std::string_view name, std::string_view keyword)
        {
            return RemoveSpaces(name) == RemoveSpaces(keyword) ? EXACT_NAME_ORDER : OTHER_NAME_ORDER;   // 띄어쓰기는 무시하고 비교
        }

        // 이름으로 종류 판정 (위대한 불씨 = 무기 쪽 칸, 위대한 바늘 = 방어구 쪽 칸, 둘 다 아니면 nullopt → 다른 재료 · 1부 책은 버림)
        // 열거형 이름(BOOK_METALLURGY · BOOK_TAILORING)은 저장 · 다른 화면과 맞추려고 그대로 두고, 뜻만 "무기 쪽 · 방어구 쪽"으로 씀
        [[nodiscard]] std::optional<Models::RefineBookKind> FindKind(std::string_view name) noexcept
        {
            if (name.contains(Core::APPConstants::GREAT_EMBER_KEYWORD)) return Models::RefineBookKind::BOOK_METALLURGY;    // 위대한 불씨
            if (name.contains(Core::APPConstants::GREAT_NEEDLE_KEYWORD)) return Models::RefineBookKind::BOOK_TAILORING;    // 위대한 바늘
            return std::nullopt;   // 표에 넣지 않음
        }

        [[nodiscard]] std::string_view GetKeyword(Models::RefineBookKind kind) noexcept
        {
            return kind == Models::RefineBookKind::BOOK_METALLURGY ? Core::APPConstants::GREAT_EMBER_KEYWORD : Core::APPConstants::GREAT_NEEDLE_KEYWORD;   // 종류 → 검색어
        }
    }

    MarketRefineBookPriceService::MarketRefineBookPriceService() = default;

    const std::vector<Models::RefineBookQuote>& MarketRefineBookPriceService::GetQuotes() const noexcept
    {
        return m_quotes;
    }

    const std::optional<std::int64_t>& MarketRefineBookPriceService::GetLastUpdated() const noexcept
    {
        return m_lastUpdated;
    }

    // 성장 재료 카테고리(50000)에서 "위대한 불씨" · "위대한 바늘" 이름으로 각각 검색 (등급 조건 없이, 카테고리 코드는 12/23 API로 확인)
    std::vector<Models::MarketItem> MarketRefineBookPriceService::FetchQuotes(Core::MarketAPI& api) const
    {
        std::vector<Models::MarketItem> items{ api.SearchMarketItems(Core::APPConstants::REFINE_MATERIAL_CATEGORY_CODE,
            std::string_view{}, Core::APPConstants::GREAT_EMBER_KEYWORD) };   // 위대한 불씨
        std::vector<Models::MarketItem> tailoringItems{ api.SearchMarketItems(Core::APPConstants::REFINE_MATERIAL_CATEGORY_CODE,
            std::string_view{}, Core::APPConstants::GREAT_NEEDLE_KEYWORD) };  // 위대한 바늘

        items.insert(items.end(), std::make_move_iterator(tailoringItems.begin()), std::make_move_iterator(tailoringItems.end()));
        return items;
    }

    // 종류로 나누고 정해 둔 순서로 정렬 + 같은 이름의 이전 최저가를 등락 기준으로 기억
    void MarketRefineBookPriceService::ApplyQuotes(std::vector<Models::MarketItem> items)
    {
        // 이름 → 이전 최저가 (매물이 없던 책은 비교 기준이 없으므로 제외)
        std::unordered_map<std::string, double> previousPrices;
        previousPrices.reserve(m_quotes.size());
        for (const Models::RefineBookQuote& quote : m_quotes)
        {
            if (quote.m_item.m_currentMinPrice > 0.0) previousPrices.emplace(quote.m_item.m_name, quote.m_item.m_currentMinPrice);
        }

        std::vector<Models::RefineBookQuote> quotes;
        quotes.reserve(items.size());
        std::unordered_set<std::string> seenNames;   // 두 검색 결과에 같은 책이 겹치면 한 번만
        for (Models::MarketItem& item : items)
        {
            const std::optional<Models::RefineBookKind> kind{ FindKind(item.m_name) };
            if (!kind.has_value()) continue;   // 위대한 불씨 · 바늘이 아닌 매물은 제외
            if (!seenNames.insert(item.m_name).second) continue;

            const auto previous{ previousPrices.find(item.m_name) };
            quotes.push_back(Models::RefineBookQuote{ *kind, std::move(item),
                previous != previousPrices.end() ? std::optional<double>{ previous->second } : std::nullopt });
        }

        // 종류(위대한 불씨 → 위대한 바늘) → 검색어와 같은 이름 먼저 → 이름순
        std::ranges::stable_sort(quotes, [](const Models::RefineBookQuote& left, const Models::RefineBookQuote& right)
        {
            if (left.m_kind != right.m_kind) return left.m_kind < right.m_kind;   // 종류 순
            const std::size_t leftOrder{ GetOrderIndex(left.m_item.m_name, GetKeyword(left.m_kind)) };     // 왼쪽 정렬 번호
            const std::size_t rightOrder{ GetOrderIndex(right.m_item.m_name, GetKeyword(right.m_kind)) };  // 오른쪽 정렬 번호
            if (leftOrder != rightOrder) return leftOrder < rightOrder;   // 같은 이름 먼저
            return left.m_item.m_name < right.m_item.m_name;              // 이름순
        });

        m_quotes = std::move(quotes);
        m_lastUpdated = Core::LocalTime::GetUnixSeconds();
    }
}
