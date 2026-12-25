export module LostArkMultiTool.Core.GemPriceCache;  // 보석 최저가 공용 보관함 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기

// 보석 최저가를 여러 탭(보석 최저가 · 전투력 순위)이 함께 쓰는 보관함 (메모리에만 보관)
// 두 탭이 같은 거래소 이름으로 같은 API(MarketAPI::GetLowestBuyPrice)를 부르므로 거래소 이름을 키로 씀
// 스레드 규칙: 읽기 · 쓰기 모두 화면 스레드에서만 (API 호출은 각 탭의 BackgroundTask)
export namespace LostArkMultiTool::Core  // 코어 네임스페이스 내보내기 시작
{
    inline constexpr std::int64_t GEM_PRICE_KEEP_SECONDS{ 600 };   // 같은 보석 시세를 자동으로 다시 부르지 않는 시간 (10분, [시세 갱신]은 상관없이 새로 받음)

    // 보석 하나의 최저가
    struct CachedGemPrice
    {
        std::optional<std::int64_t> m_price;   // 최저가 (매물이 없으면 nullopt)
        std::int64_t m_fetchedAt{};            // 받은 시각 (UTC 초)
    };

    // 보석 최저가 보관함 (ToolContext가 소유)
    class GemPriceCache
    {
    public:
        // 받은 시세 넣기 (이미 더 나중에 받은 값이 있으면 무시, 이름이 비면 무시)
        void Store(const std::string& itemName, std::optional<std::int64_t> price, std::int64_t fetchedAt);

        [[nodiscard]] const CachedGemPrice* Find(const std::string& itemName) const;            // 받아 둔 시세 (없으면 nullptr, 다음 Store까지 유효)
        [[nodiscard]] bool IsFresh(const std::string& itemName, std::int64_t now) const;        // 받은 지 GEM_PRICE_KEEP_SECONDS가 안 지났는지
        [[nodiscard]] std::uint64_t GetPriceRevision() const noexcept;    // 가격이 달라질 때마다 커지는 번호 (순위 다시 계산용)
        [[nodiscard]] std::uint64_t GetUpdateRevision() const noexcept;   // 값을 넣을 때마다 커지는 번호 (시각만 바뀌어도, 안내 줄용)

    private:
        std::map<std::string, CachedGemPrice> m_prices;   // 거래소 이름 → 최저가
        std::uint64_t m_priceRevision{};                  // 가격이 바뀐 번호
        std::uint64_t m_updateRevision{};                 // 값을 넣은 번호
    };
}
