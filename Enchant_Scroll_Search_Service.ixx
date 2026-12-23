export module LostArkMultiTool.Services.EnchantScrollSearchService;  // 마력 주입 주문서 시세 검색 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.MarketAPI;  // 로스트아크 Open API 인터페이스 가져오기
import LostArkMultiTool.Models.MarketItem;  // 거래소 아이템 모델 가져오기

export namespace LostArkMultiTool::Models  // 모델 네임스페이스 내보내기 시작
{
    // 주문서 부위 (거래소 '주문서' 하위 카테고리 3개, 인장 주문서는 거래소에 없음)
    enum class ScrollPart
    {
        PART_NECKLACE,   // 목걸이 (250020)
        PART_EARRING,    // 귀걸이 (250010)
        PART_RING        // 반지 (250030)
    };

    // 주문서 이름에서 읽은 부위 · 등급 ("3등급 귀걸이 마력 주입 주문서" → 귀걸이 · 3)
    struct ScrollNameInfo
    {
        ScrollPart m_part{ ScrollPart::PART_NECKLACE };   // 부위
        int m_grade{};                                     // 등급 1 ~ 6 (1등급이 가장 비쌈)
        [[nodiscard]] bool operator==(const ScrollNameInfo& other) const = default;  // 모든 칸이 같으면 같음
    };

    // 주문서 시세 한 줄 (같은 이름이라도 남은 거래 횟수가 다르면 다른 줄)
    struct EnchantScrollQuote
    {
        MarketItem m_item;              // 거래소 원본 (이름 · 현재 최저가 · 전일 평균 · 최근가 · 등급 · 남은 거래 횟수)
        ScrollNameInfo m_info;          // 이름에서 읽은 부위 · 등급
    };

    // 화면에 보여 줄 한 페이지 (목록은 한 번에 받고 화면에서 나눔)
    struct EnchantScrollPage
    {
        std::vector<EnchantScrollQuote> m_quotes;   // 이 페이지의 줄 (최대 SCROLL_PAGE_SIZE개)
        int m_page{};                               // 이 페이지 번호 (1부터, 결과가 없으면 0)
        int m_pageCount{};                          // 전체 페이지 수 (결과가 없으면 0)
        int m_totalCount{};                         // 조건에 맞는 전체 줄 수
    };
}

export namespace LostArkMultiTool::Services  // 서비스 네임스페이스 내보내기 시작
{
    // 거래소 '주문서'(250000) 기반 마력 주입 주문서 시세 검색 (2부, 경매장 악세 검색기 자리)
    // FetchQuotes만 네트워크를 쓰므로 백그라운드 스레드에서 호출, 나머지는 데이터를 건드리지 않는 순수 함수
    class EnchantScrollSearchService final
    {
    public:
        EnchantScrollSearchService();  // 생성 (보관하는 상태 없음)

        // 이름 → 부위 · 등급 ("N등급 {목걸이|귀걸이|반지} 마력 주입 주문서"가 아니면 nullopt)
        [[nodiscard]] static std::optional<Models::ScrollNameInfo> ParseScrollName(std::string_view name);

        // 부위 → 거래소 카테고리 코드 (nullopt = 주문서 전체 250000)
        [[nodiscard]] static int GetCategoryCode(std::optional<Models::ScrollPart> part) noexcept;

        // 거래소에서 그 부위의 주문서를 모두 받아 해석 (이름 형식이 다른 항목은 버림, 정렬: 부위 → 등급 → 남은 거래 횟수 많은 순)
        [[nodiscard]] std::vector<Models::EnchantScrollQuote> FetchQuotes(Core::MarketAPI& api, std::optional<Models::ScrollPart> part) const;

        // 부위 · 등급 조건으로 거르기 (nullopt = 그 조건 없음, 순서 유지)
        [[nodiscard]] static std::vector<Models::EnchantScrollQuote> Filter(const std::vector<Models::EnchantScrollQuote>& quotes,
            std::optional<Models::ScrollPart> part, std::optional<int> grade);

        // 한 페이지 잘라 내기 (page는 1부터, 범위를 벗어나면 첫 · 마지막 페이지로 맞춤)
        [[nodiscard]] static Models::EnchantScrollPage MakePage(const std::vector<Models::EnchantScrollQuote>& quotes, int page);
    };
}
