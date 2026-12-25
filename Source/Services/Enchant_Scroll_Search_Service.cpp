module LostArkMultiTool.Services.EnchantScrollSearchService;  // 마력 주입 주문서 시세 검색 모듈 구현 파일

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.APPConstants;  // 카테고리 코드 · 등급 범위 · 페이지 크기 가져오기
import LostArkMultiTool.Core.MarketAPI;  // 로스트아크 Open API 인터페이스 가져오기
import LostArkMultiTool.Models.MarketItem;  // 거래소 아이템 모델 가져오기

namespace LostArkMultiTool::Services  // 서비스 네임스페이스 시작
{
    namespace  // 파일 내부 전용 상수 · 보조 함수
    {
        // ===== 이름 형식 "N등급 {부위} 마력 주입 주문서" =====
        constexpr std::string_view GRADE_SUFFIX{ "등급 " };               // 등급 숫자 뒤 글자 (공백 포함)
        constexpr std::string_view SCROLL_SUFFIX{ " 마력 주입 주문서" };   // 이름 끝 글자
        constexpr int DECIMAL_BASE{ 10 };                                 // 10진수 자리 올림

        // 부위 이름 ↔ 부위 (이름은 거래소 표기 그대로)
        struct ScrollPartName
        {
            std::string_view m_name;     // 이름 속 부위 글자
            Models::ScrollPart m_part;   // 부위
        };
        constexpr std::size_t SCROLL_PART_COUNT{ 3 };   // 부위 수 (목걸이 · 귀걸이 · 반지)
        constexpr std::array<ScrollPartName, SCROLL_PART_COUNT> SCROLL_PART_NAMES{ {
            { "목걸이", Models::ScrollPart::PART_NECKLACE },   // 목걸이
            { "귀걸이", Models::ScrollPart::PART_EARRING },    // 귀걸이
            { "반지", Models::ScrollPart::PART_RING },         // 반지
        } };

        constexpr int NO_TRADE_COUNT_ORDER{ -1 };   // 남은 거래 횟수가 없는(null) 줄의 정렬 값 (횟수 있는 줄 뒤로)

        // 정렬 비교: 부위 → 등급(1등급 먼저) → 남은 거래 횟수 많은 순 → 이름
        [[nodiscard]] bool IsQuoteBefore(const Models::EnchantScrollQuote& left, const Models::EnchantScrollQuote& right) noexcept
        {
            if (left.m_info.m_part != right.m_info.m_part) return left.m_info.m_part < right.m_info.m_part;   // 부위 순
            if (left.m_info.m_grade != right.m_info.m_grade) return left.m_info.m_grade < right.m_info.m_grade;   // 등급 순
            const int leftCount{ left.m_item.m_tradeRemainCount.value_or(NO_TRADE_COUNT_ORDER) };     // 왼쪽 남은 횟수
            const int rightCount{ right.m_item.m_tradeRemainCount.value_or(NO_TRADE_COUNT_ORDER) };   // 오른쪽 남은 횟수
            if (leftCount != rightCount) return leftCount > rightCount;   // 많이 남은 것 먼저
            return left.m_item.m_name < right.m_item.m_name;              // 마지막은 이름순
        }
    }

    EnchantScrollSearchService::EnchantScrollSearchService() = default;  // 보관하는 상태가 없어 기본 생성

    std::optional<Models::ScrollNameInfo> EnchantScrollSearchService::ParseScrollName(std::string_view name)
    {
        // 앞의 숫자 (등급)
        std::size_t position{};   // 읽는 위치
        int grade{};              // 등급
        while (position < name.size() && name[position] >= '0' && name[position] <= '9')   // 숫자인 동안
        {
            grade = grade * DECIMAL_BASE + (name[position] - '0');   // 자리 올림
            ++position;                                              // 다음 글자
            if (grade > Core::APPConstants::MAX_SCROLL_GRADE) return std::nullopt;   // 너무 큰 숫자 (넘침 방지 겸)
        }
        if (position == 0 || grade < Core::APPConstants::MIN_SCROLL_GRADE) return std::nullopt;   // 숫자가 없거나 0등급

        // "등급 " → 부위 → " 마력 주입 주문서"
        std::string_view rest{ name.substr(position) };              // 숫자 뒤
        if (!rest.starts_with(GRADE_SUFFIX)) return std::nullopt;    // "등급 "이 아님
        rest.remove_prefix(GRADE_SUFFIX.size());                     // 떼기
        if (!rest.ends_with(SCROLL_SUFFIX)) return std::nullopt;     // 마력 주입 주문서가 아님
        rest.remove_suffix(SCROLL_SUFFIX.size());                    // 떼기 → 부위 글자만 남음

        const auto found{ std::ranges::find(SCROLL_PART_NAMES, rest, &ScrollPartName::m_name) };   // 부위 찾기
        if (found == SCROLL_PART_NAMES.end()) return std::nullopt;   // 모르는 부위 (인장 등)
        return Models::ScrollNameInfo{ found->m_part, grade };       // 부위 · 등급
    }

    int EnchantScrollSearchService::GetCategoryCode(std::optional<Models::ScrollPart> part) noexcept
    {
        if (!part.has_value()) return Core::APPConstants::SCROLL_CATEGORY_CODE;   // 전체
        switch (*part)   // 부위별 하위 카테고리
        {
            case Models::ScrollPart::PART_NECKLACE: return Core::APPConstants::NECKLACE_SCROLL_CATEGORY_CODE;   // 목걸이 250020
            case Models::ScrollPart::PART_EARRING:  return Core::APPConstants::EARRING_SCROLL_CATEGORY_CODE;    // 귀걸이 250010
            case Models::ScrollPart::PART_RING:     return Core::APPConstants::RING_SCROLL_CATEGORY_CODE;       // 반지 250030
        }
        return Core::APPConstants::SCROLL_CATEGORY_CODE;   // 알 수 없는 값이면 전체
    }

    std::vector<Models::EnchantScrollQuote> EnchantScrollSearchService::FetchQuotes(Core::MarketAPI& api, std::optional<Models::ScrollPart> part) const
    {
        // 등급 · 이름 조건 없이 카테고리 전체 (마지막 페이지까지 모음, 50건 = 거래소 5페이지)
        std::vector<Models::MarketItem> items{ api.SearchMarketItems(GetCategoryCode(part), std::string_view{}, std::string_view{}) };

        std::vector<Models::EnchantScrollQuote> quotes;   // 해석 결과
        quotes.reserve(items.size());                      // 미리 확보
        for (Models::MarketItem& item : items)              // 받은 항목마다
        {
            const std::optional<Models::ScrollNameInfo> info{ ParseScrollName(item.m_name) };   // 이름 해석
            if (!info.has_value()) continue;                                                     // 다른 형식은 버림
            quotes.push_back(Models::EnchantScrollQuote{ std::move(item), *info });              // 같은 이름이라도 남은 횟수별로 따로 둠
        }
        std::ranges::stable_sort(quotes, IsQuoteBefore);   // 부위 → 등급 → 남은 횟수
        return quotes;   // 결과
    }

    std::vector<Models::EnchantScrollQuote> EnchantScrollSearchService::Filter(const std::vector<Models::EnchantScrollQuote>& quotes,
        std::optional<Models::ScrollPart> part, std::optional<int> grade)
    {
        std::vector<Models::EnchantScrollQuote> filtered;   // 거른 결과
        for (const Models::EnchantScrollQuote& quote : quotes)   // 줄마다
        {
            if (part.has_value() && quote.m_info.m_part != *part) continue;     // 부위 조건
            if (grade.has_value() && quote.m_info.m_grade != *grade) continue;  // 등급 조건
            filtered.push_back(quote);                                          // 남김
        }
        return filtered;   // 순서 유지
    }

    Models::EnchantScrollPage EnchantScrollSearchService::MakePage(const std::vector<Models::EnchantScrollQuote>& quotes, int page)
    {
        Models::EnchantScrollPage result;                                     // 결과 페이지
        result.m_totalCount = static_cast<int>(quotes.size());               // 전체 줄 수
        if (quotes.empty()) return result;                                    // 결과 없음 → 페이지 0

        const std::size_t pageSize{ Core::APPConstants::SCROLL_PAGE_SIZE };   // 한 페이지 줄 수
        result.m_pageCount = static_cast<int>((quotes.size() + pageSize - 1) / pageSize);   // 올림 나눗셈
        result.m_page = std::clamp(page, 1, result.m_pageCount);             // 범위 안으로 (경계 검사)

        const std::size_t begin{ static_cast<std::size_t>(result.m_page - 1) * pageSize };   // 시작 줄
        const std::size_t end{ std::min(begin + pageSize, quotes.size()) };                   // 끝 줄 (넘지 않게)
        result.m_quotes.assign(quotes.begin() + static_cast<std::ptrdiff_t>(begin), quotes.begin() + static_cast<std::ptrdiff_t>(end));   // 복사
        return result;   // 한 페이지
    }
}
