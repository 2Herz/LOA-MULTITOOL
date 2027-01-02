export module LostArkMultiTool.Core.MarketAPI;

import std;
import LostArkMultiTool.Models.CharacterArmory;
import LostArkMultiTool.Models.CharacterInfo;
import LostArkMultiTool.Models.MarketItem;
import LostArkMultiTool.Models.RateLimitState;

export namespace LostArkMultiTool::Core
{
    // 로스트아크 Open API (거래소 시세 · 거래소 목록 · 원정대 목록 · 무기고 · 거래소 보석 최저가)
    // 2부(12/23, 오픈 API V11.0.0)부터 경매장 API가 없어짐 → 보석은 거래소 '보석'(210000), 경매장 악세 검색 · 옵션 함수는 지움 (악세 검색기는 거래소 주문서 시세)
    // 메서드는 블로킹이므로 화면(UI) 스레드가 아닌 백그라운드 스레드에서 호출할 것
    // 세 툴이 키 하나를 함께 쓰므로 호출 한도(분당 100회)도 이 객체 하나가 모든 응답 헤더로 추적함
    class MarketAPI
    {
    public:
        virtual ~MarketAPI();

        virtual void SetAPIKey(std::string apiKey) = 0;

        // 프로그램을 끝낼 때 한 번: 기다리던 요청을 바로 끝내고 이후 요청 · 재시도 · 다음 페이지도 막음 (되돌릴 수 없음, 어느 스레드에서 불러도 안전)
        // 끊긴 요청은 RequestCanceledException → 부른 뒤에는 화면 갱신(Update) 없이 바로 탭을 Shutdown할 것 (결과를 꺼내면 오류로 안내될 수 있음)
        virtual void CancelRequests() noexcept = 0;

        [[nodiscard]] virtual double GetPrice(std::string_view itemName, bool isShard, bool isBundle) = 0;
        [[nodiscard]] virtual std::vector<Models::CharacterInfo> GetRoster(std::string_view charName) = 0;

        // 캐릭터 무기고 (프로필 · 장비 · 보석 → 전투력 시뮬레이터, 없는 캐릭터면 std::runtime_error)
        [[nodiscard]] virtual Models::CharacterArmory GetArmory(std::string_view charName) = 0;

        // 거래소 카테고리의 아이템 전체 (현재 최저가 높은 순, 마지막 페이지까지 넘겨서 모음 → 유각 · 강화책 검색기)
        // itemGrade · itemName이 비어 있으면 그 조건 없이 (itemName은 부분 일치)
        [[nodiscard]] virtual std::vector<Models::MarketItem> SearchMarketItems(int categoryCode, std::string_view itemGrade, std::string_view itemName) = 0;

        // 보석 최저가 (2부부터 거래소 '보석' 현재 최저가, itemName = "N레벨 광휘의 보석" · "N레벨 성휘의 보석", itemTier는 쓰지 않음, 매물이 없으면 nullopt)
        // 같은 회차의 다른 요청이 실패하면 stopToken으로 나머지를 중단 (중단되면 RequestCanceledException → 결과는 버려짐)
        [[nodiscard]] virtual std::optional<std::int64_t> GetLowestBuyPrice(std::string_view itemName, int itemTier, std::stop_token stopToken) = 0;

        // 마지막 응답 헤더 기준 호출 한도 상태 (복사본 → 읽는 도중 값이 바뀌지 않음, 어느 스레드에서 불러도 안전)
        [[nodiscard]] virtual Models::RateLimitState GetRateLimit() const = 0;
    };
}