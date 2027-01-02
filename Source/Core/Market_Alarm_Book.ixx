export module LostArkMultiTool.Core.MarketAlarmBook;

import std;                                            // std::span · std::vector
import LostArkMultiTool.Core.GemPriceService;          // RefreshResult · ReachedAlarm (보석 알림과 같은 결과 형식)
import LostArkMultiTool.Core.MarketAlarmRepository;    // 알림 저장소
import LostArkMultiTool.Models.MarketAlarm;            // 거래소 품목 알림

export namespace LostArkMultiTool::Core
{
    // 조회한 품목 하나의 판정용 시세
    struct MarketAlarmQuote
    {
        Models::MarketAlarmItem m_item;        // 품목 (탭 · 이름 · 등급)
        std::optional<std::int64_t> m_price;   // 현재 최저가 (매물이 없으면 nullopt)
    };

    // 탭 하나의 목표가 알림 (추가 · 변경 · 삭제 · 판정, 화면을 모르므로 그대로 단위 검사할 수 있음)
    // 저장소는 세 탭이 함께 쓰고, 이 객체는 자기 탭의 알림만 보고 고침
    class MarketAlarmBook
    {
    public:
        MarketAlarmBook(Models::MarketAlarmTab tab, MarketAlarmRepository& repository) noexcept;   // 저장소는 이 객체보다 오래 살아야 함

        [[nodiscard]] std::vector<Models::MarketAlarm> GetAlarms() const;   // 이 탭의 알림 (추가한 순서, 복사본)

        // 조회에 성공한 시세로 판정 → 새로 도달한 알림 + 저장 실패 문구 (상태가 바뀐 게 있을 때만 저장)
        // 목록에 없는 품목은 시세 없음으로 봄 (조회에 실패했으면 부르지 않음)
        [[nodiscard]] RefreshResult Apply(std::span<const MarketAlarmQuote> quotes);

        // 알림 추가 / 목표가 변경 (price = 지금 시세, 저장에 실패하면 되돌린 뒤 예외 전달)
        void SetAlarm(const Models::MarketAlarmItem& item, std::int64_t targetPrice, const std::optional<std::int64_t>& price);
        // 알림 삭제 (없으면 아무 일도 안 함, 저장에 실패하면 원래 위치에 되돌린 뒤 예외 전달)
        void RemoveAlarm(const Models::MarketAlarmItem& item);

    private:
        Models::MarketAlarmTab m_tab;           // 맡은 탭
        MarketAlarmRepository& m_repository;    // 세 탭이 함께 쓰는 저장소
    };
}
