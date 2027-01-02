export module LostArkMultiTool.Models.MarketAlarm;

import std;   // std::string · std::optional

export namespace LostArkMultiTool::Models
{
    // 거래소 시세 탭 (알림 키의 앞부분 → 이름이 같은 품목이 탭끼리 섞이지 않음)
    enum class MarketAlarmTab
    {
        TAB_ENGRAVING,     // 유각 시세 검색기
        TAB_ARK_GEM,       // 젬 시세 검색기
        TAB_REFINE_BOOK    // 강화책 검색기
    };

    // 알림을 거는 품목 (탭 + 이름 + 등급 = 고유 키, 거래소 응답에 번호가 없어 등급까지 비교)
    struct MarketAlarmItem
    {
        MarketAlarmTab m_tab{ MarketAlarmTab::TAB_ENGRAVING };   // 어느 탭의 품목인지
        std::string m_name;        // 거래소 이름 (UTF-8)
        std::string m_gradeName;   // 등급 (UTF-8, 젬은 등급만 다른 같은 이름이 있음)

        [[nodiscard]] bool operator==(const MarketAlarmItem& other) const noexcept = default;   // 셋이 모두 같아야 같은 품목
    };

    // 거래소 품목 목표가 알림 (보석의 PriceAlarm과 같은 규칙, 품목 하나당 알림 하나)
    class MarketAlarm
    {
    public:
        MarketAlarm(MarketAlarmItem item, std::int64_t targetPrice);   // 대기 상태로 만듦

        [[nodiscard]] const MarketAlarmItem& GetItem() const noexcept;      // 알림을 건 품목
        [[nodiscard]] std::int64_t GetTargetPrice() const noexcept;         // 목표가 (골드)

        // 현재 목표가 이하인지 (화면 표시용, 저장됨)
        [[nodiscard]] bool IsTriggered() const noexcept;
        void SetTriggered(bool isTriggered) noexcept;                       // 저장 파일에서 읽은 상태 되살리기

        // 이번 실행에서 도달 알림을 이미 보냈는지 (저장하지 않음 → 재시작하면 첫 갱신 때 한 번 알려 줌)
        [[nodiscard]] bool IsNotified() const noexcept;

        // 목표가 변경: 상태를 처음으로 되돌리고 지금 시세로 다시 판정 (이미 목표가 이하면 표시만 하고 알리지 않음)
        void ChangeTarget(std::int64_t targetPrice, const std::optional<std::int64_t>& price) noexcept;

        // 새 시세로 판정 (price = 현재 최저가, 매물 없음 · 시세 없음이면 nullopt) → 지금 알려야 하면 true
        [[nodiscard]] bool Evaluate(const std::optional<std::int64_t>& price) noexcept;

    private:
        MarketAlarmItem m_item;         // 알림을 건 품목
        std::int64_t m_targetPrice{};   // 목표가
        bool m_isTriggered{};           // 목표가 이하인지
        bool m_isNotified{};            // 이번 실행에서 알렸는지
    };

    // 거래소 최저가 → 판정에 쓰는 정수 골드 (0 이하 · 매물 없음이면 nullopt → 도달로 보지 않음)
    [[nodiscard]] std::optional<std::int64_t> ToAlarmPrice(double currentMinPrice) noexcept;
}
