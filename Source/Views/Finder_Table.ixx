export module LostArkMultiTool.Views.FinderTable;

import std;                                     // std::vector · std::optional
import LostArkMultiTool.Models.MarketItem;      // 거래소 시세 한 품목
import LostArkMultiTool.Views.UI.Grid;          // 시세 표

// 거래소 시세 표(유각 · 젬 · 강화책)에서 똑같이 하던 가격 칸 채우기 · 정렬 · 등락 계산
export namespace LostArkMultiTool::Views::FinderTable
{
    // ===== 가격 네 칸 (현재 최저가 · 전일 평균가 · 최근 거래가 · 변동, 이 순서로 붙어 있음) =====
    struct PriceCells
    {
        double m_currentMinPrice{};              // 현재 최저가 (0 = 매물 없음)
        std::optional<double> m_diff;            // 직전 갱신 대비 등락
        double m_yesterdayAvgPrice{};            // 전일 평균가 (0 = 거래 없음)
        double m_recentPrice{};                  // 최근 거래가 (0 = 거래 없음)
        std::optional<double> m_dayChangeRate;   // 전일 평균가 대비 변동률(%)
    };
    void FillPriceCells(UI::Grid& grid, std::size_t row, std::size_t firstColumn, const PriceCells& cells);   // firstColumn = 현재 최저가 열

    // ===== 등락 계산 (젬 · 강화책 매니저) =====
    [[nodiscard]] std::optional<double> CalculateDiff(const Models::MarketItem& item, const std::optional<double>& previousMinPrice) noexcept;   // 직전 갱신 대비 (한쪽이라도 없으면 nullopt)
    [[nodiscard]] std::optional<double> CalculateDayRate(const Models::MarketItem& item) noexcept;   // 전일 평균가 대비 % (한쪽이라도 없으면 nullopt)

    // ===== 정렬 (젬 · 강화책 화면, 번호 = 정렬 목록 순서) =====
    inline constexpr std::size_t SORT_DEFAULT{ 0 };         // 서비스가 정한 순서
    inline constexpr std::size_t SORT_PRICE_HIGH{ 1 };      // 가격 높은 순
    inline constexpr std::size_t SORT_PRICE_LOW{ 2 };       // 가격 낮은 순
    inline constexpr std::size_t SORT_CHANGE{ 3 };          // 많이 오른 순
    inline constexpr std::size_t SORT_ITEM_COUNT{ 4 };      // 정렬 기준 수
    inline constexpr std::array<std::wstring_view, SORT_ITEM_COUNT> SORT_ITEMS{ L"기본 정렬", L"가격 높은 순", L"가격 낮은 순", L"등락 순" };   // 정렬 목록 글자

    // 표에 보일 품목 정렬 (Entry에는 m_row.m_currentMinPrice · m_row.m_dayChangeRate가 있어야 함, 값이 없는 품목은 항상 맨 아래)
    template <typename Entry>
    void SortEntries(std::vector<const Entry*>& shown, std::size_t sort)
    {
        if (sort == SORT_PRICE_HIGH || sort == SORT_PRICE_LOW)   // 가격 순
        {
            const bool isHigh{ sort == SORT_PRICE_HIGH };   // 높은 순인지
            std::ranges::stable_sort(shown, [isHigh](const Entry* left, const Entry* right)   // 같은 값이면 원래 순서
            {
                const double leftPrice{ left->m_row.m_currentMinPrice };     // 왼쪽 가격
                const double rightPrice{ right->m_row.m_currentMinPrice };   // 오른쪽 가격
                if ((leftPrice > 0.0) != (rightPrice > 0.0)) return leftPrice > 0.0;   // 시세 있는 쪽이 먼저
                return isHigh ? leftPrice > rightPrice : leftPrice < rightPrice;       // 높은 순 · 낮은 순
            });
        }
        else if (sort == SORT_CHANGE)   // 등락 순
        {
            std::ranges::stable_sort(shown, [](const Entry* left, const Entry* right)   // 같은 값이면 원래 순서
            {
                const std::optional<double>& leftRate{ left->m_row.m_dayChangeRate };     // 왼쪽 변동률
                const std::optional<double>& rightRate{ right->m_row.m_dayChangeRate };   // 오른쪽 변동률
                if (leftRate.has_value() != rightRate.has_value()) return leftRate.has_value();   // 변동률 있는 쪽이 먼저
                return leftRate.has_value() && *leftRate > *rightRate;                            // 많이 오른 순
            });
        }
    }
}
