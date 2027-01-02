export module LostArkMultiTool.Views.FinderFormat;

import std;                                // std::wstring · std::int64_t
import LostArkMultiTool.Core.Renderer;     // Core::Color

// 시세 검색기 화면 · 매니저가 똑같이 쓰는 글자 (탭마다 따로 적혀 있던 것을 모음, 계산 탭과도 겹치는 글자는 ViewCommon에 있음)
export namespace LostArkMultiTool::Views::FinderTexts
{
    // ===== 입력 줄 =====
    inline constexpr std::wstring_view CLEAR_TEXT{ L"✕" };                          // 검색어 지우기 버튼
    inline constexpr std::wstring_view SORT_LABEL{ L"정렬" };                       // 정렬 목록 상자 이름
    inline constexpr std::wstring_view KIND_LABEL{ L"분류" };                       // 분류 목록 상자 이름
    inline constexpr std::wstring_view ALL_KIND_TEXT{ L"전체 분류" };               // 분류 조건 없음
    inline constexpr std::wstring_view AUTO_REFRESH_FORMAT{ L"{}분마다 자동 갱신" };   // 자동 갱신 체크 상자 · 마지막 갱신 설명

    // ===== 상태 · 빈 값 =====
    inline constexpr std::wstring_view EMPTY_TEXT{ L"-" };                                  // 값이 없는 칸
    inline constexpr std::wstring_view NO_LISTING_TEXT{ L"매물 없음" };                     // 조회했지만 팔고 있는 게 없음
    inline constexpr std::wstring_view UPDATED_STATUS_FORMAT{ L"마지막 갱신 {}" };          // 조회한 뒤 상태 글자 (시각)
    inline constexpr std::wstring_view AUTO_REFRESH_OFF_TEXT{ L"자동 갱신 꺼짐" };          // 자동 갱신 체크가 꺼졌을 때

    // ===== 히어로 · 보조 숫자 · 요약 =====
    inline constexpr std::wstring_view NOT_QUERIED_HINT{ L"[시세 갱신]을 누르면 채워져요" };   // 조회 전에 할 일
    inline constexpr std::wstring_view DAY_RATE_FORMAT{ L"전일 평균가 대비 {}" };           // "+3.2%"
    inline constexpr std::wstring_view NO_DAY_RATE_TEXT{ L"전일 평균가 정보가 없어요" };    // 변동률을 계산할 수 없을 때
    inline constexpr std::wstring_view KPI_TIME_LABEL{ L"마지막 갱신" };                    // 갱신 시각 칸 이름
    inline constexpr std::wstring_view SUMMARY_TITLE{ L"요약" };                            // 요약 카드 제목
    inline constexpr std::wstring_view SUMMARY_COUNT_LABEL{ L"조회 종류" };                 // 요약: 조회한 종류 수
    inline constexpr std::wstring_view SUMMARY_AVERAGE_LABEL{ L"평균 전일 대비" };          // 요약: 변동률 평균
    inline constexpr std::wstring_view COUNT_FORMAT{ L"{}종" };                             // 종류 수

    // ===== 표 =====
    inline constexpr std::wstring_view FOOTER_COUNT_FORMAT{ L"총 {}개의 검색 결과" };       // 표 아래 왼쪽
    inline constexpr std::wstring_view MARKET_FOOTER_TEXT{ L"최저가 등락은 직전 갱신 대비 · 변동률은 전일 평균가 대비" };   // 거래소 표 아래 오른쪽: ▲▼ · 변동률의 비교 기준
    inline constexpr std::wstring_view EMPTY_NO_DATA_TITLE{ L"아직 불러온 시세가 없어요" };     // 조회 전 빈 표 제목
    inline constexpr std::wstring_view EMPTY_NO_DATA_HINT{ L"[시세 갱신]을 눌러 거래소 시세를 불러와 보세요." };   // 조회 전 빈 표: 다음에 할 일

    // ===== 그래프 =====
    inline constexpr std::wstring_view CHART_VALUE_SUFFIX{ L" 골드" };                      // 말풍선 값 뒤 단위
    inline constexpr std::wstring_view PRICE_CHART_CARD_TITLE{ L"시세 기록 (일별 최저가)" };   // 기록이 없을 때 그래프 카드 제목
    inline constexpr std::wstring_view PRICE_CHART_FORMAT{ L"{} 최저가 추이" };             // 거래소 품목 그래프 제목 (이름)
    inline constexpr std::wstring_view PRICE_CHART_EMPTY_FORMAT{ L"{} — 아직 기록이 없어요" };   // 고른 품목에 기록이 없을 때
}

// 시세 검색기(보석 · 젬 · 유각 · 악세 · 강화책)이 함께 쓰는 글자 형식 · 등락 색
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
