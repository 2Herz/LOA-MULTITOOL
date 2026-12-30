export module LostArkMultiTool.Views.FinderFormat;

import std;                                // std::wstring · std::int64_t
import LostArkMultiTool.Core.Renderer;     // Core::Color

// 시세 검색기 5종(보석 · 젬 · 유각 · 악세 · 강화책)이 함께 쓰는 글자 형식 · 등락 색
// 각 화면 · 매니저 .cpp에 똑같이 들어 있던 작은 도우미를 한곳에 모음 (결과 글자 · 색은 예전과 같음)
export namespace LostArkMultiTool::Views::FinderFormat
{
    [[nodiscard]] std::wstring ToWideMessage(const char* message);   // 예외 메시지(UTF-8) → 화면 문구 (변환할 수 없으면 "(알 수 없는 오류)")

    [[nodiscard]] std::wstring FormatAmount(double value);           // 골드 금액 ("12,345", 소수점 없음)
    [[nodiscard]] std::wstring FormatPrice(double value);            // 0 이하(거래 · 매물 없음)는 "-"
    [[nodiscard]] std::wstring FormatRate(double rate);              // 변동률 ("+3.2%" / "-1.5%")
    [[nodiscard]] std::wstring FormatDiffSuffix(std::int64_t diff);  // 직전 갱신 대비 등락 (" (▲123)" / " (▼45)", 0이면 빈 글자)

    [[nodiscard]] std::vector<double> MakeTrend(const std::map<std::string, std::int64_t>& days);   // 일별 최저가 기록 → 추이 선 값 (최근 14일)
    [[nodiscard]] bool CompareChange(const std::optional<double>& left, const std::optional<double>& right, bool isDescending) noexcept;   // 변동률 정렬 (값이 없는 행은 항상 맨 아래)

    [[nodiscard]] const Core::Color& GetTrendColor(double value) noexcept;       // 표 글자색 (▲ 빨강 / ▼ 파랑 / 변화 없음 기본색)
    [[nodiscard]] const Core::Color& GetStatTrendColor(double value) noexcept;   // 통계 카드 작은 글자색 (오르면 청록 · 내리면 분홍 · 그 외 회색)
}
