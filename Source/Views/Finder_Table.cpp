module LostArkMultiTool.Views.FinderTable;

import std;                                     // std::llround · std::optional
import LostArkMultiTool.Core.Renderer;          // 글자 굵기
import LostArkMultiTool.Models.MarketItem;      // 거래소 시세 한 품목
import LostArkMultiTool.Views.FinderFormat;     // 금액 · 변동률 글자 · 등락 색
import LostArkMultiTool.Views.Theme;            // 칸 색
import LostArkMultiTool.Views.UI.Grid;          // 시세 표

namespace LostArkMultiTool::Views::FinderTable
{
    namespace
    {
        // 현재 최저가 열에서 몇 칸 오른쪽인지
        constexpr std::size_t YESTERDAY_OFFSET{ 1 };   // 전일 평균가
        constexpr std::size_t RECENT_OFFSET{ 2 };      // 최근 거래가
        constexpr std::size_t CHANGE_OFFSET{ 3 };      // 변동
        constexpr double PERCENT_SCALE{ 100.0 };       // 비율 → 퍼센트
    }

    void FillPriceCells(UI::Grid& grid, std::size_t row, std::size_t firstColumn, const PriceCells& cells)   // 가격 네 칸
    {
        const UI::GridCellStyle normalStyle{ Theme::CELL_BACK_COLOR, Theme::TEXT_COLOR };        // 값이 있는 칸
        const UI::GridCellStyle mutedStyle{ Theme::CELL_BACK_COLOR, Theme::MUTED_TEXT_COLOR };   // 값이 없는 칸

        // 현재 최저가 + 직전 갱신 대비 등락 (0으로 반올림되면 표시하지 않음 → 소수 오차로 "▲0"이 뜨지 않게)
        const std::int64_t diff{ cells.m_diff.has_value() ? std::llround(*cells.m_diff) : 0 };   // 정수 골드
        grid.SetCellText(row, firstColumn, FinderFormat::FormatPrice(cells.m_currentMinPrice) + FinderFormat::FormatDiffSuffix(diff));   // "1,234 (▲123)"
        grid.SetCellStyle(row, firstColumn, cells.m_currentMinPrice > 0.0   // 매물이 있으면 등락 색 + 굵게
            ? UI::GridCellStyle{ Theme::CELL_BACK_COLOR, FinderFormat::GetTrendColor(static_cast<double>(diff)), Core::FontWeight::BOLD } : mutedStyle);

        // 전일 평균가 · 최근 거래가
        grid.SetCellText(row, firstColumn + YESTERDAY_OFFSET, FinderFormat::FormatPrice(cells.m_yesterdayAvgPrice));   // 거래가 없었으면 "-"
        grid.SetCellStyle(row, firstColumn + YESTERDAY_OFFSET, cells.m_yesterdayAvgPrice > 0.0 ? normalStyle : mutedStyle);   // 없으면 흐리게
        grid.SetCellText(row, firstColumn + RECENT_OFFSET, FinderFormat::FormatPrice(cells.m_recentPrice));            // 거래가 없었으면 "-"
        grid.SetCellStyle(row, firstColumn + RECENT_OFFSET, cells.m_recentPrice > 0.0 ? normalStyle : mutedStyle);     // 없으면 흐리게

        // 전일 평균가 대비 변동률 ("+3.2%" 빨강 / "-1.5%" 파랑, 계산할 수 없으면 "-")
        const bool hasRate{ cells.m_dayChangeRate.has_value() };   // 계산할 수 있었는지
        grid.SetCellText(row, firstColumn + CHANGE_OFFSET, hasRate ? FinderFormat::FormatRate(*cells.m_dayChangeRate) : std::wstring{ FinderTexts::EMPTY_TEXT });   // 변동률 글자
        grid.SetCellStyle(row, firstColumn + CHANGE_OFFSET, hasRate   // 오름 · 내림 색
            ? UI::GridCellStyle{ Theme::CELL_BACK_COLOR, FinderFormat::GetTrendColor(*cells.m_dayChangeRate) } : mutedStyle);
    }

    std::optional<double> CalculateDiff(const Models::MarketItem& item, const std::optional<double>& previousMinPrice) noexcept   // 직전 갱신 대비
    {
        if (!previousMinPrice.has_value() || *previousMinPrice <= 0.0 || item.m_currentMinPrice <= 0.0) return std::nullopt;   // 비교할 값이 없음
        return item.m_currentMinPrice - *previousMinPrice;   // 오르면 양수
    }

    std::optional<double> CalculateDayRate(const Models::MarketItem& item) noexcept   // 전일 평균가 대비 %
    {
        if (item.m_yesterdayAvgPrice <= 0.0 || item.m_currentMinPrice <= 0.0) return std::nullopt;   // 비교할 값이 없음
        return (item.m_currentMinPrice - item.m_yesterdayAvgPrice) / item.m_yesterdayAvgPrice * PERCENT_SCALE;   // 오르면 양수
    }
}
