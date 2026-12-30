module LostArkMultiTool.Views.PriceHistoryChart;

import std;
import LostArkMultiTool.Core.TextTools;   // 날짜 키 → 그래프 글자
import LostArkMultiTool.Views.UI.LineChart;

namespace LostArkMultiTool::Views
{
    std::vector<UI::ChartPoint> BuildPriceChartPoints(const std::map<std::string, std::int64_t>& days)
    {
        std::vector<UI::ChartPoint> points;   // 날짜순 점 목록
        points.reserve(days.size());          // 미리 자리 확보
        for (const auto& [dateKey, price] : days) points.push_back(UI::ChartPoint{ Core::TextTools::ToChartDateLabel(dateKey), static_cast<double>(price) });
        return points;
    }
}
