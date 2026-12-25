module LostArkMultiTool.Core.GemPriceCache;  // 보석 최저가 공용 보관함 모듈 구현 파일

import std;  // 표준 라이브러리 모듈 가져오기

namespace LostArkMultiTool::Core  // 코어 네임스페이스 시작
{
    void GemPriceCache::Store(const std::string& itemName, std::optional<std::int64_t> price, std::int64_t fetchedAt)   // 받은 시세 넣기 (가격이 없으면 매물 없음)
    {
        if (itemName.empty()) return;   // 이름을 만들지 못한 보석
        const auto [found, isNew]{ m_prices.try_emplace(itemName, CachedGemPrice{ price, fetchedAt }) };   // 처음 받은 보석이면 넣음
        CachedGemPrice& entry{ found->second };   // 보관 칸
        if (!isNew && fetchedAt < entry.m_fetchedAt) return;   // 다른 탭이 더 나중에 받은 값이 있음

        if (isNew || entry.m_price != price) ++m_priceRevision;   // 가격이 달라짐
        entry = CachedGemPrice{ price, fetchedAt };               // 새 값 · 시각
        ++m_updateRevision;                                       // 값을 넣음
    }

    const CachedGemPrice* GemPriceCache::Find(const std::string& itemName) const   // 보석 이름으로 받아 둔 시세 찾기
    {
        const auto found{ m_prices.find(itemName) };                 // 이름으로 찾기
        return found != m_prices.end() ? &found->second : nullptr;   // 없으면 nullptr
    }

    bool GemPriceCache::IsFresh(const std::string& itemName, std::int64_t now) const   // 다시 받지 않아도 되는 시세인지
    {
        const CachedGemPrice* entry{ Find(itemName) };                                       // 받아 둔 시세
        return entry != nullptr && now - entry->m_fetchedAt < GEM_PRICE_KEEP_SECONDS;        // 10분이 안 지났으면 그대로 씀
    }

    std::uint64_t GemPriceCache::GetPriceRevision() const noexcept   // 가격이 달라졌는지 비교할 번호
    {
        return m_priceRevision;   // 가격이 바뀐 번호
    }

    std::uint64_t GemPriceCache::GetUpdateRevision() const noexcept   // 시세를 새로 받았는지 비교할 번호
    {
        return m_updateRevision;   // 값을 넣은 번호
    }
}
