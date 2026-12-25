module LostArkMultiTool.Views.GemFinderView;

import std;
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Core.Input;
import LostArkMultiTool.Core.NumberFormat;
import LostArkMultiTool.Core.Platform;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Core.TextEncoding;
import LostArkMultiTool.Models.GemCatalog;
import LostArkMultiTool.Models.GemQuote;
import LostArkMultiTool.Views.FinderFormat;          // 변동률 글자 · 등락 색 (검색기 공용)
import LostArkMultiTool.Views.MarketFinderViewBase;  // 갱신 버튼 · 자동 갱신 체크 · 프레임 전달 공통 바탕
import LostArkMultiTool.Views.PageLayout;
import LostArkMultiTool.Views.Theme;
import LostArkMultiTool.Views.UI.Button;
import LostArkMultiTool.Views.UI.CheckBox;
import LostArkMultiTool.Views.UI.ComboBox;
import LostArkMultiTool.Views.UI.ControlHost;
import LostArkMultiTool.Views.UI.Grid;
import LostArkMultiTool.Views.UI.Label;
import LostArkMultiTool.Views.UI.LineChart;
import LostArkMultiTool.Views.UI.TextBox;

namespace LostArkMultiTool::Views
{
    namespace
    {
        using FinderFormat::FormatDiffSuffix;    // 직전 갱신 대비 " (▲123)"
        using FinderFormat::FormatRate;          // "+3.2%"
        using FinderFormat::GetStatTrendColor;   // 보조 숫자 아래 설명의 등락 색
        using FinderFormat::GetTrendColor;       // ▲ 빨강 / ▼ 파랑

        // ===== 최저가 표 (행 = 보석 하나, 레벨 × 종류) =====
        constexpr std::size_t PRICE_COL_NAME{ 0 };
        constexpr std::size_t PRICE_COL_TYPE{ 1 };
        constexpr std::size_t PRICE_COL_CURRENT{ 2 };
        constexpr std::size_t PRICE_COL_YESTERDAY{ 3 };
        constexpr std::size_t PRICE_COL_CHANGE{ 4 };
        constexpr std::size_t PRICE_COL_NEXT{ 5 };   // 다음 레벨까지 차액
        constexpr std::size_t PRICE_COL_TREND{ 6 };   // 추이 (작은 꺾은선)
        constexpr std::size_t PRICE_COLUMN_COUNT{ 7 };   // 열 수

        // 열 너비 = 가장 긴 글자(맑은 고딕 실측, DIP) + 칸 좌우 여백 20 → 합계가 표 최소 너비
        constexpr float NAME_COLUMN_WEIGHT{ 180.0f };      // 배지 24 + 간격 10 + "12레벨 성휘의 보석" 굵게 124 + 20
        constexpr float TYPE_COLUMN_WEIGHT{ 66.0f };       // "성휘" 28 + 칩 안쪽 여백 16 + 20
        constexpr float CURRENT_COLUMN_WEIGHT{ 187.0f };   // "99,999,999 (▲9,999,999)" 굵게 166 + 20
        constexpr float YESTERDAY_COLUMN_WEIGHT{ 92.0f };  // 머리글 "전일 최저가" 70 + 20
        constexpr float CHANGE_COLUMN_WEIGHT{ 78.0f };     // "+100.0%" 56 + 20
        constexpr float NEXT_COLUMN_WEIGHT{ 104.0f };      // 머리글 "다음 레벨까지" 83 + 20
        constexpr float TREND_COLUMN_WEIGHT{ 84.0f };      // 추이 선 64 + 20

        // ===== 알림 표 =====
        constexpr std::size_t ALARM_COL_GEM{ 0 };
        constexpr std::size_t ALARM_COL_TARGET{ 1 };
        constexpr std::size_t ALARM_COL_CURRENT{ 2 };
        constexpr std::size_t ALARM_COL_STATE{ 3 };
        constexpr std::size_t ALARM_COLUMN_COUNT{ 4 };
        constexpr float ALARM_GEM_WEIGHT{ 98.0f };         // "10레벨 광휘" 77 + 20
        constexpr float ALARM_TARGET_WEIGHT{ 89.0f };      // "99,999,999" 68 + 20
        constexpr float ALARM_CURRENT_WEIGHT{ 91.0f };     // 머리글 "현재 최저가" 70 + 20
        constexpr float ALARM_STATE_WEIGHT{ 68.0f };       // "확인 전" · "범위 밖" 47 + 20

        constexpr int AMOUNT_DECIMALS{ 0 };              // 원본 "N0"
        constexpr std::size_t TARGET_PRICE_MAX_LENGTH{ 14 };   // "100,000,000" + 여유
        constexpr std::size_t SEARCH_MAX_LENGTH{ 20 };

        // ===== 글자 =====
        constexpr std::wstring_view REFRESHING_TEXT{ L"조회 중…" };   // 조회하는 동안 버튼 글자
        constexpr std::wstring_view AUTO_REFRESH_TEXT{ L"자동 갱신" };
        constexpr std::wstring_view SECONDS_SUFFIX{ L"초" };
        constexpr std::wstring_view MINUTES_SUFFIX{ L"분" };
        constexpr std::wstring_view INITIAL_STATUS_TEXT{ L"아직 조회하지 않았어요." };
        constexpr std::wstring_view SEARCH_PLACEHOLDER{ L"보석 이름 검색" };
        constexpr std::wstring_view CLEAR_TEXT{ L"✕" };
        constexpr std::wstring_view ALL_CATEGORY_TEXT{ L"전체 분류" };
        constexpr std::wstring_view NOT_QUERIED_TEXT{ L"-" };
        constexpr std::wstring_view NO_LISTING_TEXT{ L"매물 없음" };
        constexpr std::wstring_view TARGET_PLACEHOLDER{ L"목표가 (골드)" };
        constexpr std::wstring_view ADD_ALARM_TEXT{ L"추가/변경" };
        constexpr std::wstring_view REMOVE_ALARM_TEXT{ L"삭제" };
        constexpr std::wstring_view CHART_VALUE_SUFFIX{ L" 골드" };

        constexpr std::array<std::wstring_view, ALARM_COLUMN_COUNT> ALARM_HEADERS{ L"보석", L"목표가", L"현재 최저가", L"상태" };
        constexpr std::array<std::wstring_view, PRICE_COLUMN_COUNT> PRICE_HEADERS{ L"보석", L"분류", L"현재 최저가", L"전일 최저가", L"변동", L"다음 레벨까지", L"추이" };   // 머리글
        constexpr std::array<float, PRICE_COLUMN_COUNT> PRICE_WEIGHTS{ NAME_COLUMN_WEIGHT, TYPE_COLUMN_WEIGHT, CURRENT_COLUMN_WEIGHT,
            YESTERDAY_COLUMN_WEIGHT, CHANGE_COLUMN_WEIGHT, NEXT_COLUMN_WEIGHT, TREND_COLUMN_WEIGHT };   // 순서는 머리글과 같음
        constexpr std::array<float, ALARM_COLUMN_COUNT> ALARM_WEIGHTS{ ALARM_GEM_WEIGHT, ALARM_TARGET_WEIGHT, ALARM_CURRENT_WEIGHT, ALARM_STATE_WEIGHT };   // 알림 표 열 너비
        constexpr std::wstring_view ALARM_STATE_OUT_OF_RANGE{ L"범위 밖" };   // 뜻은 표 아래 줄에 풀어 씀
        constexpr std::wstring_view ALARM_STATE_NOT_CHECKED{ L"확인 전" };
        constexpr std::wstring_view ALARM_STATE_REACHED{ L"✔ 도달" };
        constexpr std::wstring_view ALARM_STATE_WAITING{ L"대기" };

        // ===== 카드 머리말 · 표 아래 줄 · 빈 안내 =====
        constexpr std::wstring_view PRICE_TITLE{ L"광휘 · 성휘 최저가" };   // 2부 보석 (7 ~ 10 광휘, 11 · 12 성휘)
        constexpr std::wstring_view TOP_GEM_FORMAT{ L"최고가 {} {} 골드" };   // 표 제목 오른쪽 (이름 · 가격)
        constexpr std::wstring_view ALARM_TITLE{ L"목표가 알림" };
        constexpr std::wstring_view ALARM_RIGHT_TEXT{ L"감시 갱신 대상" };
        constexpr std::wstring_view ALARM_FOOTER_TEXT{ L"목표가 이하가 되면 트레이 알림으로 알려요" };   // 알림 표 아래 안내 (평소)
        constexpr std::wstring_view ALARM_RANGE_FOOTER_TEXT{ L"범위 밖 = 조회하지 않는 보석 (삭제 권장)" };   // 알림 표 아래 안내 (범위 밖 알림이 있을 때)
        constexpr std::wstring_view ALARM_EMPTY_TEXT{ L"걸어 둔 알림이 없어요.\n보석과 목표가를 고르고 [추가/변경]을 누르세요." };   // 알림이 하나도 없을 때
        constexpr std::wstring_view CHART_TITLE{ L"일별 최저가 기록" };   // 기록이 없을 때 카드 제목 (있으면 "10레벨 광휘 일별 최저가")
        constexpr std::wstring_view FOOTER_COUNT_FORMAT{ L"총 {}개의 검색 결과" };
        constexpr std::wstring_view FOOTER_QUERIED_FORMAT{ L"총 {}개의 검색 결과 · 조회 {}종 · 매물 {}종" };   // 표 아래 왼쪽 (조회한 뒤)
        constexpr std::wstring_view FOOTER_RIGHT_TEXT{ L"▲▼는 직전 전체 갱신 · 변동률은 전일 최저가 대비" };   // 표 아래 오른쪽 (기호 뜻)
        constexpr std::wstring_view EMPTY_SEARCH_TITLE{ L"조건에 맞는 보석이 없어요" };
        constexpr std::wstring_view EMPTY_SEARCH_HINT{ L"검색어를 줄이거나 분류를 [전체 분류]로 바꿔 보세요." };

        // ===== 히어로 띠 (고른 보석 하나) =====
        constexpr std::wstring_view HERO_DEFAULT_LABEL{ L"보석 최저가" };                      // 고른 보석이 없을 때
        constexpr std::wstring_view HERO_LABEL_FORMAT{ L"{} 최저가" };                         // "10레벨 광휘 최저가"
        constexpr std::wstring_view GOLD_FORMAT{ L"{} G" };
        constexpr std::wstring_view HERO_NOT_QUERIED_TEXT{ L"아직 조회 전" };   // 히어로 값: 시세를 받기 전
        constexpr std::wstring_view HERO_NOT_QUERIED_HINT{ L"[시세 갱신]을 누르면 채워져요" };   // 조회 전에 할 일
        constexpr std::wstring_view HERO_NO_LISTING_HINT{ L"지금 살 수 있는 매물이 없어요" };   // 조회했지만 매물이 없을 때
        constexpr std::wstring_view HERO_TARGET_FORMAT{ L"목표가까지 {} G" };   // 목표가보다 비쌀 때 남은 차액
        constexpr std::wstring_view HERO_REACHED_FORMAT{ L"목표가 {} G 이하로 내려왔어요" };   // 목표가에 도달했을 때
        constexpr std::wstring_view HERO_RATE_FORMAT{ L"어제보다 {} · 목표가 미설정" };   // 알림이 없고 변동률만 알 때
        constexpr std::wstring_view HERO_NO_TARGET_TEXT{ L"목표가를 걸면 남은 차액이 보여요" };   // 알림도 전일 기록도 없을 때

        // ===== 히어로 오른쪽 보조 숫자 =====
        constexpr std::wstring_view KPI_NEXT_LABEL{ L"한 레벨 올리기" };
        constexpr std::wstring_view KPI_NEXT_SUB_FORMAT{ L"{} → {}레벨 차액" };   // 예: "9 → 10레벨 차액"
        constexpr std::wstring_view KPI_MAX_LEVEL_TEXT{ L"최고 레벨" };   // 더 올릴 레벨이 없을 때 값
        constexpr std::wstring_view KPI_MAX_LEVEL_SUB{ L"다음 레벨이 없어요" };   // 더 올릴 레벨이 없을 때 설명
        constexpr std::wstring_view KPI_NOT_QUERIED_TEXT{ L"조회 전" };   // 시세를 받기 전 값
        constexpr std::wstring_view KPI_NOT_QUERIED_SUB{ L"시세가 아직 없어요" };   // 시세를 받기 전 설명
        constexpr std::wstring_view KPI_NO_LISTING_SUB{ L"비교할 매물이 없어요" };   // 조회했지만 한쪽 매물이 없을 때
        constexpr std::wstring_view KPI_ALARM_LABEL{ L"걸어 둔 알림" };   // 알림 수 칸 이름
        constexpr std::wstring_view KPI_ALARM_FORMAT{ L"{}개" };   // 알림 수
        constexpr std::wstring_view KPI_REACHED_FORMAT{ L"목표가 도달 {}개" };   // 그중 목표가에 도달한 수
        constexpr std::wstring_view KPI_NO_ALARM_TEXT{ L"없음" };   // 알림이 없을 때 값
        constexpr std::wstring_view KPI_NO_ALARM_SUB{ L"목표가를 걸어 보세요" };   // 알림이 없을 때 할 일
        constexpr std::wstring_view KPI_RATE_LABEL{ L"평균 변동률" };   // 변동률 칸 이름
        constexpr std::wstring_view KPI_RATE_SUB{ L"전일 최저가 대비" };   // 무엇과 비교했는지
        constexpr std::wstring_view KPI_NO_RATE_TEXT{ L"계산 전" };   // 변동률을 낼 수 없을 때 값
        constexpr std::wstring_view KPI_NO_RATE_SUB{ L"전일 기록이 필요해요" };   // 변동률을 낼 수 없는 이유
        constexpr std::wstring_view KPI_TIME_LABEL{ L"마지막 갱신" };   // 갱신 시각 칸 이름
        constexpr std::wstring_view KPI_AUTO_ON_TEXT{ L"자동 갱신 켜짐" };   // 자동 갱신 체크가 켜졌을 때
        constexpr std::wstring_view KPI_AUTO_OFF_TEXT{ L"자동 갱신 꺼짐" };   // 자동 갱신 체크가 꺼졌을 때

        // 정렬 콤보 상자 항목 (GemSortOrder 순서와 같음)
        constexpr std::size_t SORT_OPTION_COUNT{ 4 };
        constexpr std::array<std::wstring_view, SORT_OPTION_COUNT> SORT_ITEMS{ L"가격 높은 순", L"가격 낮은 순", L"등락 높은 순", L"등락 낮은 순" };
        constexpr std::size_t DEFAULT_SORT_INDEX{ static_cast<std::size_t>(GemSortOrder::SORT_PRICE_DESC) };

        // ===== 입력 줄 (왼쪽부터, 칸 너비 = 가장 긴 글자 + 부품 안쪽 여백) =====
        constexpr std::size_t FIELD_REFRESH{ 0 };
        constexpr std::size_t FIELD_AUTO{ 1 };   // 자동 갱신 체크
        constexpr std::size_t FIELD_WATCH{ 2 };   // 감시 간격 목록
        constexpr std::size_t FIELD_FULL{ 3 };   // 전체 간격 목록
        constexpr std::size_t FIELD_SEARCH{ 4 };   // 검색칸 + ✕
        constexpr std::size_t FIELD_CATEGORY{ 5 };   // 분류 목록
        constexpr std::size_t FIELD_SORT{ 6 };   // 정렬 목록
        constexpr std::size_t FIELD_COUNT{ 7 };   // 칸 수
        constexpr std::array<std::wstring_view, FIELD_COUNT> FIELD_NAMES{ L"", L"", L"감시 간격", L"전체 간격", L"검색", L"분류", L"정렬" };   // 버튼 · 체크는 이름 없음
        constexpr std::array<PageLayout::FieldSize, FIELD_COUNT> FIELD_SIZES{ {   // 칸마다 최소 너비 · 남는 너비를 받는 비율
            { 104.0f, 0.0f },     // [시세 갱신] 굵게 61 + 여백
            { 96.0f, 0.0f },      // 체크 26 + "자동 갱신" 61
            { 84.0f, 0.0f },      // "10초" 30 + 콤보 여백 40
            { 84.0f, 0.0f },      // "5분" + 콤보 여백 40
            { 166.0f, 1.0f },     // "보석 이름 검색" 94 + 여백 24 + ✕ 버튼 자리 44 (남는 너비를 모두 받음)
            { 112.0f, 0.0f },     // "전체 분류" 61 + 콤보 여백 40
            { 128.0f, 0.0f } } };   // "가격 높은 순" 80 + 콤보 여백 40 → 합계 774 + 간격 72 = 846 (본문 884에서 한 줄)

        // ===== 배치 (DIP) =====
        constexpr float CONTROL_GAP{ 8.0f };
        constexpr float CLEAR_BUTTON_GAP{ 6.0f };        // 검색칸과 ✕ 사이
        constexpr float CLEAR_BUTTON_WIDTH{ 38.0f };   // ✕ 버튼 너비
        constexpr float STATUS_ROW_HEIGHT{ 20.0f };      // 입력 줄 아래 상태 · 호출 한도 줄
        constexpr float STATUS_WIDTH{ 280.0f };          // "전체 23:59:59 · 감시 23:59:59"가 들어가는 너비
        constexpr float STATUS_GAP{ 12.0f };             // 상태와 호출 한도 사이
        constexpr float GEM_BOX_WIDTH{ 126.0f };         // "10레벨 광휘" 77 + 콤보 여백 40
        constexpr float PRICE_CARD_MIN_WIDTH{ NAME_COLUMN_WEIGHT + TYPE_COLUMN_WEIGHT + CURRENT_COLUMN_WEIGHT + YESTERDAY_COLUMN_WEIGHT   // 보석 표 열 너비 합 + 카드와 표 사이 여백
            + CHANGE_COLUMN_WEIGHT + NEXT_COLUMN_WEIGHT + TREND_COLUMN_WEIGHT + PageLayout::GRID_CARD_INSET + PageLayout::GRID_CARD_INSET };   // 표 글자가 다 들어가는 카드 너비 (807)
        constexpr float ALARM_CARD_MIN_WIDTH{ ALARM_GEM_WEIGHT + ALARM_TARGET_WEIGHT + ALARM_CURRENT_WEIGHT + ALARM_STATE_WEIGHT   // 알림 표 열 너비 합 + 카드와 표 사이 여백
            + PageLayout::GRID_CARD_INSET + PageLayout::GRID_CARD_INSET };                                                                    // 알림 표 글자가 다 들어가는 카드 너비 (362)
        constexpr float ALARM_INPUT_HEIGHT{ PageLayout::CONTROL_HEIGHT + CONTROL_GAP + PageLayout::CONTROL_HEIGHT + CONTROL_GAP };           // 알림 입력 두 줄 (보석 · 목표가 / 버튼 둘)
        constexpr float ANY_HEIGHT{ 0.0f };              // 알림 표는 화면 높이와 상관없이 8행까지 다 보임 (그 이상은 표 안에서 스크롤)
        constexpr std::size_t HALF_COLUMN_COUNT{ 2 };    // 좁은 창에서 표 아래 두 칸 (그래프 | 알림) · 알림 버튼 두 칸

        constexpr Core::TextStyle BAR_TEXT_STYLE{ Theme::FONT_SIZE_SMALL, Core::FontWeight::NORMAL, Core::TextAlign::LEADING };   // 상태 · 호출 한도 줄 글자

        // 목표가 칸에 받을 글자 (숫자 · 콤마)
        [[nodiscard]] bool IsPriceCharacter(wchar_t character) noexcept
        {
            return (character >= L'0' && character <= L'9') || character == L',';
        }

        [[nodiscard]] std::wstring FormatAmount(std::int64_t value)
        {
            return Core::NumberFormat::FormatNumber(static_cast<double>(value), AMOUNT_DECIMALS);
        }

        // 주기 콤보 상자 항목 ("10초", "1분" …)
        template <std::size_t Count>
        [[nodiscard]] std::vector<std::wstring> MakeIntervalItems(const std::array<int, Count>& options, std::wstring_view suffix)
        {
            std::vector<std::wstring> items;
            items.reserve(Count);
            for (const int value : options) items.push_back(std::format(L"{}{}", value, suffix));
            return items;
        }

        // 선택지에서 값의 번호 (없으면 첫 항목)
        template <std::size_t Count>
        [[nodiscard]] std::size_t FindOptionIndex(const std::array<int, Count>& options, int value) noexcept
        {
            const auto found{ std::find(options.begin(), options.end(), value) };
            return found != options.end() ? static_cast<std::size_t>(std::distance(options.begin(), found)) : 0;
        }

        // 선택된 번호의 값 (선택이 없으면 기본값)
        template <std::size_t Count>
        [[nodiscard]] int GetOptionValue(const std::array<int, Count>& options, std::optional<std::size_t> index, int fallback) noexcept
        {
            return index.has_value() && *index < Count ? options[*index] : fallback;
        }

        // ===== 보석 레벨 → 게임 등급 (7 = 전설 · 8~9 = 유물 · 10 ~ 12 = 고대, 2부 거래소 등급과 같음) =====
        constexpr int LEGENDARY_MAX_GEM_LEVEL{ 7 };    // 이 레벨까지 전설 등급
        constexpr int ANCIENT_MIN_GEM_LEVEL{ 10 };     // 이 레벨부터 고대 등급 (그 사이는 유물)

        // 레벨 배지 · 이름 글자색 (강화책 · 젬 이름과 같은 게임 등급 색)
        [[nodiscard]] const Core::Color& GetLevelGradeColor(int level) noexcept
        {
            if (level <= LEGENDARY_MAX_GEM_LEVEL) return Theme::GRADE_LEGENDARY_COLOR;   // 전설
            if (level >= ANCIENT_MIN_GEM_LEVEL) return Theme::GRADE_ANCIENT_COLOR;       // 고대
            return Theme::GRADE_RELIC_COLOR;                                             // 유물
        }

        [[nodiscard]] std::wstring_view GetStateText(AlarmState state) noexcept
        {
            switch (state)
            {
                case AlarmState::ALARM_OUT_OF_RANGE: return ALARM_STATE_OUT_OF_RANGE;
                case AlarmState::ALARM_NOT_CHECKED:  return ALARM_STATE_NOT_CHECKED;
                case AlarmState::ALARM_REACHED:      return ALARM_STATE_REACHED;
                default:                             return ALARM_STATE_WAITING;
            }
        }

        // 도달: 다크 초록 + 밝은 초록 글자 / 조회 범위 밖: 흐린 글자
        [[nodiscard]] UI::GridCellStyle GetAlarmRowStyle(AlarmState state) noexcept
        {
            switch (state)
            {
                case AlarmState::ALARM_REACHED:      return UI::GridCellStyle{ Theme::REACHED_BACK_COLOR, Theme::REACHED_TEXT_COLOR };
                case AlarmState::ALARM_OUT_OF_RANGE: return UI::GridCellStyle{ Theme::CELL_BACK_COLOR, Theme::MUTED_TEXT_COLOR };
                default:                             return UI::GridCellStyle{ Theme::CELL_BACK_COLOR, Theme::TEXT_COLOR };
            }
        }

        [[nodiscard]] const Core::Color& GetRateLimitColor(RateLimitLevel level) noexcept
        {
            switch (level)
            {
                case RateLimitLevel::RATE_CAUTION: return Theme::CAUTION_TEXT_COLOR;
                case RateLimitLevel::RATE_ALERT:   return Theme::ALERT_TEXT_COLOR;
                default:                           return Theme::MUTED_TEXT_COLOR;
            }
        }

        [[nodiscard]] std::vector<UI::GridColumn> MakePriceColumns()
        {
            std::vector<UI::GridColumn> columns;
            columns.reserve(PRICE_COLUMN_COUNT);
            for (std::size_t column{}; column < PRICE_COLUMN_COUNT; ++column)
            {
                Core::TextAlign align{ Core::TextAlign::TRAILING };   // 숫자 열은 오른쪽
                if (column == PRICE_COL_NAME) align = Core::TextAlign::LEADING;
                else if (column == PRICE_COL_TYPE || column == PRICE_COL_TREND) align = Core::TextAlign::CENTER;
                columns.push_back(UI::GridColumn{ std::wstring{ PRICE_HEADERS[column] }, PRICE_WEIGHTS[column], align });
            }
            return columns;
        }

        [[nodiscard]] std::vector<UI::GridColumn> MakeAlarmColumns()
        {
            std::vector<UI::GridColumn> columns;
            for (std::size_t column{}; column < ALARM_HEADERS.size(); ++column)
            {
                columns.push_back(UI::GridColumn{ std::wstring{ ALARM_HEADERS[column] }, ALARM_WEIGHTS[column],   // 머리글 · 너비
                    column == ALARM_COL_GEM ? Core::TextAlign::LEADING : Core::TextAlign::TRAILING });
            }
            return columns;
        }

        [[nodiscard]] std::vector<std::wstring> MakeGemItems(const std::vector<Models::GemSelection>& gems)
        {
            std::vector<std::wstring> items;
            items.reserve(gems.size());
            for (const Models::GemSelection& gem : gems) items.push_back(Core::TextEncoding::UTF8ToWide(Models::GemCatalog::MakeDisplayName(gem)));
            return items;
        }

        // 분류 콤보 상자 항목 ("전체 분류" + 보석 종류들)
        [[nodiscard]] std::vector<std::wstring> MakeCategoryItems()
        {
            std::vector<std::wstring> items{ std::wstring{ ALL_CATEGORY_TEXT } };
            for (const Models::GemType& type : Models::GemCatalog::GEM_TYPES) items.push_back(Core::TextEncoding::UTF8ToWide(std::string{ type.m_shortName }));
            return items;
        }

        [[nodiscard]] std::vector<std::wstring> MakeSortItems()
        {
            std::vector<std::wstring> items;
            items.reserve(SORT_ITEMS.size());
            for (const std::wstring_view item : SORT_ITEMS) items.emplace_back(item);
            return items;
        }
    }

    GemFinderView::GemFinderView(Core::Platform& platform)
        : MarketFinderViewBase{ REFRESHING_TEXT }
        , m_gems{ Models::GemCatalog::GetAllGems() }
        , m_refreshButton{ EmplaceRefreshButton() }                                       // 누르면 매니저에 알림
        , m_autoRefreshBox{ EmplaceAutoRefreshBox(std::wstring{ AUTO_REFRESH_TEXT }) }   // 바꾸면 매니저에 알림
        , m_watchIntervalBox{ m_host.Emplace<UI::ComboBox>() }
        , m_fullIntervalBox{ m_host.Emplace<UI::ComboBox>() }
        , m_searchBox{ m_host.Emplace<UI::TextBox>(platform, std::wstring{ SEARCH_PLACEHOLDER }) }
        , m_clearButton{ m_host.Emplace<UI::Button>(std::wstring{ CLEAR_TEXT }, UI::ButtonStyle::BUTTON_SECONDARY, nullptr) }
        , m_categoryBox{ m_host.Emplace<UI::ComboBox>() }
        , m_sortBox{ m_host.Emplace<UI::ComboBox>() }
        , m_statusLabel{ m_host.Emplace<UI::Label>(std::wstring{ INITIAL_STATUS_TEXT }, BAR_TEXT_STYLE, Theme::MUTED_TEXT_COLOR) }
        , m_rateLimitLabel{ m_host.Emplace<UI::Label>(std::wstring{}, BAR_TEXT_STYLE, Theme::MUTED_TEXT_COLOR) }
        , m_priceGrid{ m_host.Emplace<UI::Grid>(platform, MakePriceColumns(), 0) }
        , m_alarmGemBox{ m_host.Emplace<UI::ComboBox>() }
        , m_targetPriceBox{ m_host.Emplace<UI::TextBox>(platform, std::wstring{ TARGET_PLACEHOLDER }) }
        , m_addAlarmButton{ m_host.Emplace<UI::Button>(std::wstring{ ADD_ALARM_TEXT }, UI::ButtonStyle::BUTTON_SECONDARY, nullptr) }
        , m_removeAlarmButton{ m_host.Emplace<UI::Button>(std::wstring{ REMOVE_ALARM_TEXT }, UI::ButtonStyle::BUTTON_SECONDARY, nullptr) }
        , m_alarmGrid{ m_host.Emplace<UI::Grid>(platform, MakeAlarmColumns(), 0) }
        , m_chartGemBox{ m_host.Emplace<UI::ComboBox>() }
        , m_chart{ m_host.Emplace<UI::LineChart>() }
    {
        // 주기 콤보 상자 (선택은 SetIntervals로 저장된 설정을 채움)
        m_watchIntervalBox.SetItems(MakeIntervalItems(Core::APPConstants::WATCH_INTERVAL_SECONDS_OPTIONS, SECONDS_SUFFIX));
        m_fullIntervalBox.SetItems(MakeIntervalItems(Core::APPConstants::FULL_INTERVAL_MINUTES_OPTIONS, MINUTES_SUFFIX));
        SetIntervals(Core::APPConstants::DEFAULT_WATCH_INTERVAL_SECONDS, Core::APPConstants::DEFAULT_FULL_INTERVAL_MINUTES);
        const auto notifyIntervalChanged{ [this]
        {
            if (const auto onIntervalChanged{ m_onIntervalChanged }) onIntervalChanged();
        } };
        m_watchIntervalBox.SetOnSelectionChanged(notifyIntervalChanged);
        m_fullIntervalBox.SetOnSelectionChanged(notifyIntervalChanged);

        // 검색: 글자가 바뀔 때마다 바로 거름, ✕ = 한 번에 지우고 다시 입력할 수 있게 포커스
        m_searchBox.SetMaxLength(SEARCH_MAX_LENGTH);
        m_searchBox.SetOnTextChanged([this] { NotifyFilterChanged(); });
        m_clearButton.SetOnClick([this]
        {
            m_searchBox.SetText(std::wstring{});   // 검색어 비움
            NotifyFilterChanged();                  // 표를 전체로 되돌림
            m_host.SetFocus(&m_searchBox);          // 바로 다시 입력할 수 있게
        });

        // 분류 · 정렬: 기본은 전체 분류 + 가격 높은 순
        m_categoryBox.SetItems(MakeCategoryItems());
        m_categoryBox.SetSelectedIndex(0);
        m_categoryBox.SetOnSelectionChanged([this] { NotifyFilterChanged(); });
        m_sortBox.SetItems(MakeSortItems());
        m_sortBox.SetSelectedIndex(DEFAULT_SORT_INDEX);
        m_sortBox.SetOnSelectionChanged([this] { NotifyFilterChanged(); });

        // 입력 줄은 카드 밖이라 카드색 바탕으로
        for (UI::ComboBox* comboBox : { &m_watchIntervalBox, &m_fullIntervalBox, &m_categoryBox, &m_sortBox }) comboBox->SetOnCard(false);
        m_searchBox.SetOnCard(false);   // 검색칸도 같은 바탕

        // 최저가 표: 읽기 전용, 행 단위 선택, 행을 누르면 그 보석을 그래프 · 알림 입력칸에 바로 선택
        m_priceGrid.SetSelectionMode(UI::GridSelectionMode::SELECT_ROW);
        m_priceGrid.SetRowHeight(PageLayout::GRID_ROW_HEIGHT);
        m_priceGrid.SetOnCellClicked([this](std::size_t row, std::size_t)
        {
            if (row >= m_rowGems.size()) return;   // 경계 검사 (표 · 행 목록이 어긋난 순간 방어)
            if (const auto onPriceCellClicked{ m_onPriceCellClicked }) onPriceCellClicked(m_rowGems[row]);
        });

        // 알림 입력: 보석 선택 + 목표가 (숫자 칸이라 IME 끔, Enter = 추가/변경)
        const std::vector<std::wstring> gemItems{ MakeGemItems(m_gems) };
        m_alarmGemBox.SetItems(gemItems);
        m_alarmGemBox.SetSelectedIndex(0);
        m_targetPriceBox.SetIMEAllowed(false);
        m_targetPriceBox.SetInputFilter(IsPriceCharacter);
        m_targetPriceBox.SetMaxLength(TARGET_PRICE_MAX_LENGTH);
        m_targetPriceBox.SetOnSubmit([this]
        {
            if (const auto onAddAlarm{ m_onAddAlarm }) onAddAlarm();
        });
        m_addAlarmButton.SetOnClick([this]
        {
            if (const auto onAddAlarm{ m_onAddAlarm }) onAddAlarm();
        });
        m_removeAlarmButton.SetOnClick([this]
        {
            if (const auto onRemoveAlarm{ m_onRemoveAlarm }) onRemoveAlarm();
        });

        // 알림 목록: 행 단위 선택, 삭제 버튼을 눌러도 선택이 보이게 (마우스 · 키보드 선택 모두 반영)
        m_alarmGrid.SetSelectionMode(UI::GridSelectionMode::SELECT_ROW);
        m_alarmGrid.SetSelectionAlwaysVisible(true);
        m_alarmGrid.SetOnSelectionChanged([this]
        {
            const std::optional<std::size_t> row{ m_alarmGrid.GetSelectedRow() };
            if (const auto onAlarmSelected{ m_onAlarmSelected }; row.has_value() && onAlarmSelected) onAlarmSelected(*row);
        });

        // 그래프: 보석을 바꾸면 그래프 갱신, 보석 = 보라 곡선
        m_chartGemBox.SetItems(gemItems);
        m_chartGemBox.SetSelectedIndex(0);
        m_chartGemBox.SetOnSelectionChanged([this]
        {
            SyncRowSelection();   // 표에서도 같은 보석 행이 선택되게
            if (const auto onChartGemChanged{ m_onChartGemChanged }) onChartGemChanged();
        });
        m_chart.SetSeriesColor(Theme::GEM_CHART_LINE_COLOR);
        m_chart.SetValueSuffix(std::wstring{ CHART_VALUE_SUFFIX });
    }

    GemFinderView::~GemFinderView() = default;

    void GemFinderView::SetOnIntervalChanged(std::function<void()> onIntervalChanged)
    {
        m_onIntervalChanged = std::move(onIntervalChanged);
    }

    void GemFinderView::SetOnFilterChanged(std::function<void()> onFilterChanged)
    {
        m_onFilterChanged = std::move(onFilterChanged);
    }

    void GemFinderView::SetOnPriceCellClicked(std::function<void(const Models::GemSelection& gem)> onPriceCellClicked)
    {
        m_onPriceCellClicked = std::move(onPriceCellClicked);
    }

    void GemFinderView::SetOnAlarmSelected(std::function<void(std::size_t alarmIndex)> onAlarmSelected)
    {
        m_onAlarmSelected = std::move(onAlarmSelected);
    }

    void GemFinderView::SetOnAddAlarm(std::function<void()> onAddAlarm)
    {
        m_onAddAlarm = std::move(onAddAlarm);
    }

    void GemFinderView::SetOnRemoveAlarm(std::function<void()> onRemoveAlarm)
    {
        m_onRemoveAlarm = std::move(onRemoveAlarm);
    }

    void GemFinderView::SetOnChartGemChanged(std::function<void()> onChartGemChanged)
    {
        m_onChartGemChanged = std::move(onChartGemChanged);
    }

    void GemFinderView::SetIntervals(int watchSeconds, int fullMinutes)
    {
        m_watchIntervalBox.SetSelectedIndex(FindOptionIndex(Core::APPConstants::WATCH_INTERVAL_SECONDS_OPTIONS, watchSeconds));
        m_fullIntervalBox.SetSelectedIndex(FindOptionIndex(Core::APPConstants::FULL_INTERVAL_MINUTES_OPTIONS, fullMinutes));
    }

    int GemFinderView::GetWatchIntervalSeconds() const noexcept
    {
        return GetOptionValue(Core::APPConstants::WATCH_INTERVAL_SECONDS_OPTIONS, m_watchIntervalBox.GetSelectedIndex(),
            Core::APPConstants::DEFAULT_WATCH_INTERVAL_SECONDS);
    }

    int GemFinderView::GetFullIntervalMinutes() const noexcept
    {
        return GetOptionValue(Core::APPConstants::FULL_INTERVAL_MINUTES_OPTIONS, m_fullIntervalBox.GetSelectedIndex(),
            Core::APPConstants::DEFAULT_FULL_INTERVAL_MINUTES);
    }

    void GemFinderView::SetStatusText(std::wstring text)
    {
        m_statusLabel.SetText(std::move(text));
    }

    void GemFinderView::SetRateLimitText(std::wstring text, RateLimitLevel level)
    {
        m_rateLimitLabel.SetText(std::move(text));
        m_rateLimitLabel.SetColor(GetRateLimitColor(level));
    }

    const std::wstring& GemFinderView::GetSearchText() const noexcept
    {
        return m_searchBox.GetText();
    }

    // 분류 콤보 상자 0번 = 전체 분류, 1번부터 보석 종류 순서
    std::optional<std::string> GemFinderView::GetCategoryTypeName() const
    {
        const std::optional<std::size_t> index{ m_categoryBox.GetSelectedIndex() };
        if (!index.has_value() || *index == 0 || *index > Models::GemCatalog::GEM_TYPES.size()) return std::nullopt;
        return std::string{ Models::GemCatalog::GEM_TYPES[*index - 1].m_shortName };
    }

    GemSortOrder GemFinderView::GetSortOrder() const noexcept
    {
        const std::size_t index{ m_sortBox.GetSelectedIndex().value_or(DEFAULT_SORT_INDEX) };
        return index < SORT_OPTION_COUNT ? static_cast<GemSortOrder>(index) : GemSortOrder::SORT_PRICE_DESC;
    }

    // 표 다시 채우기: 보석 한 줄 = 레벨 배지 + 이름 · 분류 칩 · 현재 최저가(▲▼) · 전일 최저가 · 변동 % · 추이 선
    void GemFinderView::ShowRows(const std::vector<GemRow>& rows, std::size_t totalCount)
    {
        if (m_rowCount != rows.size()) InvalidateLayout();   // 행 수가 바뀌면 카드 높이도 바뀜
        m_rowCount = rows.size();    // 표 아래 "총 N개" · 빈 안내 판단용
        m_totalCount = totalCount;
        m_rowGems.clear();
        m_rowGems.reserve(rows.size());
        m_priceGrid.SetRowCount(rows.size());

        for (std::size_t row{}; row < rows.size(); ++row)
        {
            const GemRow& gemRow{ rows[row] };
            m_rowGems.push_back(gemRow.m_gem);
            const UI::GridCellStyle normalStyle{ Theme::CELL_BACK_COLOR, Theme::TEXT_COLOR };
            const UI::GridCellStyle mutedStyle{ Theme::CELL_BACK_COLOR, Theme::MUTED_TEXT_COLOR };

            // 이름: 레벨 배지 + 등급색 이름 (7 전설 · 8~9 유물 · 10 고대)
            const Core::Color& gradeColor{ GetLevelGradeColor(gemRow.m_gem.m_level) };
            m_priceGrid.SetCellText(row, PRICE_COL_NAME, gemRow.m_name);
            m_priceGrid.SetCellStyle(row, PRICE_COL_NAME, UI::GridCellStyle{ Theme::CELL_BACK_COLOR, gradeColor, Core::FontWeight::BOLD,
                UI::GridDecoration::DECORATION_BADGE, std::format(L"{}", gemRow.m_gem.m_level), gradeColor });

            // 분류: 테두리 칩
            m_priceGrid.SetCellText(row, PRICE_COL_TYPE, gemRow.m_typeText);
            m_priceGrid.SetCellStyle(row, PRICE_COL_TYPE, UI::GridCellStyle{ Theme::CELL_BACK_COLOR, Theme::TEXT_COLOR, Core::FontWeight::NORMAL,
                UI::GridDecoration::DECORATION_CHIP, std::wstring{}, Theme::MUTED_TEXT_COLOR });

            // 현재 최저가 (▲ 빨강 / ▼ 파랑 / 매물 없음 회색, 원본 FormatPriceCell)
            std::wstring currentText;
            Core::Color currentColor{ Theme::TEXT_COLOR };
            if (!gemRow.m_price.has_value())
            {
                currentText = std::wstring{ gemRow.m_isQueried ? NO_LISTING_TEXT : NOT_QUERIED_TEXT };   // 조회 전이면 "-"
                currentColor = Theme::MUTED_TEXT_COLOR;
            }
            else
            {
                const std::int64_t diff{ gemRow.m_diff.value_or(0) };
                currentText = FormatAmount(*gemRow.m_price);
                currentText += FormatDiffSuffix(diff);   // " (▲123)" / " (▼45)" / 변화 없으면 없음
                currentColor = GetTrendColor(static_cast<double>(diff));
            }
            m_priceGrid.SetCellText(row, PRICE_COL_CURRENT, std::move(currentText));
            m_priceGrid.SetCellStyle(row, PRICE_COL_CURRENT, UI::GridCellStyle{ Theme::CELL_BACK_COLOR, currentColor,
                gemRow.m_price.has_value() ? Core::FontWeight::BOLD : Core::FontWeight::NORMAL });

            // 전일 최저가 (일별 기록에 어제 값이 있을 때만)
            m_priceGrid.SetCellText(row, PRICE_COL_YESTERDAY, gemRow.m_yesterdayPrice.has_value() ? FormatAmount(*gemRow.m_yesterdayPrice) : std::wstring{ NOT_QUERIED_TEXT });
            m_priceGrid.SetCellStyle(row, PRICE_COL_YESTERDAY, gemRow.m_yesterdayPrice.has_value() ? normalStyle : mutedStyle);

            // 전일 대비 변동률 ("+3.2%" 빨강 / "-1.5%" 파랑, 계산할 수 없으면 "-")
            if (gemRow.m_changeRate.has_value())
            {
                const double rate{ *gemRow.m_changeRate };
                m_priceGrid.SetCellText(row, PRICE_COL_CHANGE, FormatRate(rate));
                m_priceGrid.SetCellStyle(row, PRICE_COL_CHANGE, UI::GridCellStyle{ Theme::CELL_BACK_COLOR, GetTrendColor(rate) });
            }
            else
            {
                m_priceGrid.SetCellText(row, PRICE_COL_CHANGE, std::wstring{ NOT_QUERIED_TEXT });
                m_priceGrid.SetCellStyle(row, PRICE_COL_CHANGE, mutedStyle);
            }

            // 다음 레벨까지 차액 (한쪽이라도 시세가 없거나 최고 레벨이면 "-")
            m_priceGrid.SetCellText(row, PRICE_COL_NEXT, gemRow.m_nextLevelDiff.has_value() ? FormatAmount(*gemRow.m_nextLevelDiff) : std::wstring{ NOT_QUERIED_TEXT });
            m_priceGrid.SetCellStyle(row, PRICE_COL_NEXT, gemRow.m_nextLevelDiff.has_value() ? normalStyle : mutedStyle);   // 차액이 없으면 흐린 글자

            // 추이: 일별 최저가 기록 (기록이 2개 미만이면 선 없음)
            m_priceGrid.SetCellText(row, PRICE_COL_TREND, std::wstring{});
            m_priceGrid.SetCellStyle(row, PRICE_COL_TREND, normalStyle);
            m_priceGrid.SetCellSparkline(row, PRICE_COL_TREND, gemRow.m_trend);
        }

        SyncRowSelection();   // 그래프 보석의 행을 다시 선택 상태로
    }

    void GemFinderView::SetStats(GemStats stats)
    {
        m_stats = std::move(stats);
    }

    void GemFinderView::SetFocusGem(GemFocus focus)   // 히어로 띠에 보일 보석 바꾸기
    {
        m_focus = std::move(focus);   // 다음 Render에서 히어로 띠에 보임
    }

    // 알림 목록 다시 채우기 (행 수가 바뀌면 표가 맞춰 줄고 늘어남, 선택은 관리자가 SelectAlarm으로 되돌림)
    void GemFinderView::ShowAlarms(const std::vector<AlarmRow>& rows)
    {
        if (m_alarmCount != rows.size()) InvalidateLayout();   // 알림 수가 바뀌면 카드 높이도 바뀜
        m_alarmCount = rows.size();   // 카드 높이 계산 · 빈 안내에 씀
        m_hasOutOfRangeAlarm = std::ranges::any_of(rows, [](const AlarmRow& alarm) { return alarm.m_state == AlarmState::ALARM_OUT_OF_RANGE; });   // 표 아래 줄 문구 선택용
        m_alarmGrid.SetRowCount(rows.size());
        for (std::size_t row{}; row < rows.size(); ++row)
        {
            const AlarmRow& alarm{ rows[row] };
            m_alarmGrid.SetCellText(row, ALARM_COL_GEM, alarm.m_name);
            m_alarmGrid.SetCellText(row, ALARM_COL_TARGET, FormatAmount(alarm.m_targetPrice));
            m_alarmGrid.SetCellText(row, ALARM_COL_CURRENT, alarm.m_currentPrice.has_value() ? FormatAmount(*alarm.m_currentPrice) : std::wstring{ NOT_QUERIED_TEXT });
            m_alarmGrid.SetCellText(row, ALARM_COL_STATE, std::wstring{ GetStateText(alarm.m_state) });

            const UI::GridCellStyle style{ GetAlarmRowStyle(alarm.m_state) };
            for (std::size_t column{}; column < ALARM_HEADERS.size(); ++column) m_alarmGrid.SetCellStyle(row, column, style);
        }
    }

    std::optional<std::size_t> GemFinderView::GetSelectedAlarmIndex() const noexcept
    {
        return m_alarmGrid.GetSelectedRow();
    }

    void GemFinderView::SelectAlarm(std::optional<std::size_t> alarmIndex)
    {
        m_alarmGrid.SelectRow(alarmIndex);
    }

    std::optional<Models::GemSelection> GemFinderView::GetAlarmGem() const
    {
        const std::optional<std::size_t> index{ m_alarmGemBox.GetSelectedIndex() };
        if (!index.has_value() || *index >= m_gems.size()) return std::nullopt;
        return m_gems[*index];
    }

    void GemFinderView::SelectAlarmGem(const Models::GemSelection& gem)
    {
        if (const std::optional<std::size_t> index{ FindGemIndex(gem) }; index.has_value()) m_alarmGemBox.SetSelectedIndex(index);
    }

    std::int64_t GemFinderView::GetTargetPrice() const noexcept
    {
        const double value{ Core::NumberFormat::ParseNumber(m_targetPriceBox.GetText()) };
        if (!(value > 0.0)) return 0;
        if (value >= static_cast<double>(Core::APPConstants::MAX_TARGET_PRICE)) return Core::APPConstants::MAX_TARGET_PRICE;
        return static_cast<std::int64_t>(std::llround(value));
    }

    void GemFinderView::SetTargetPrice(std::int64_t targetPrice)
    {
        m_targetPriceBox.SetText(FormatAmount(std::clamp<std::int64_t>(targetPrice, 0, Core::APPConstants::MAX_TARGET_PRICE)));
    }

    std::optional<Models::GemSelection> GemFinderView::GetChartGem() const
    {
        const std::optional<std::size_t> index{ m_chartGemBox.GetSelectedIndex() };
        if (!index.has_value() || *index >= m_gems.size()) return std::nullopt;
        return m_gems[*index];
    }

    void GemFinderView::SelectChartGem(const Models::GemSelection& gem)
    {
        if (const std::optional<std::size_t> index{ FindGemIndex(gem) }; index.has_value()) m_chartGemBox.SetSelectedIndex(index);
        SyncRowSelection();   // 표에서도 같은 보석 행을 선택 상태로
    }

    void GemFinderView::SetChart(std::wstring title, std::vector<UI::ChartPoint> points)
    {
        m_chartTitle = std::move(title);       // 제목은 카드 머리말에 (그래프 안에는 두지 않음 → 그래프가 커짐)
        m_hasChartPoints = !points.empty();   // 기록이 없으면 제목 대신 안내로 씀
        m_chart.SetPoints(std::move(points));
        m_chart.SetVisible(m_hasChartPoints);  // 기록이 없으면 그래프를 숨김 (그래프 바탕이 안내 글자를 덮지 않게)
    }

    void GemFinderView::Render(Core::Renderer& renderer, const Core::RectF& contentArea)
    {
        LayoutPage(contentArea);        // 크기 · 행 수가 바뀌었으면 다시 배치
        RenderCards(renderer);          // 이름 · 히어로 · 카드 바탕
        RenderTableExtras(renderer);    // 표 밖 "총 N개" 줄 · 빈 안내 (펼친 목록보다 먼저 그려야 목록 위에 글자가 비치지 않음)
        m_host.Render(renderer);        // 부품 (펼친 목록은 맨 위)
        RenderScrollThumb(renderer);    // 내용이 창보다 길 때만
    }

    // 위에서부터: 입력 줄 → 상태 줄 → 히어로 띠 → (왼쪽 최저가 표 | 오른쪽 그래프 · 알림), 좁으면 표 아래로 (그래프 | 알림)
    float GemFinderView::PlacePage(Core::RectF area, float viewHeight)
    {
        const float pageTop{ area.m_top };                                                       // 내용 맨 위
        PlaceInputs(area);                                                                       // 입력 줄 · 상태 줄
        m_heroBounds = PageLayout::TakeTop(area, PageLayout::HERO_BAND_HEIGHT);                   // 히어로 띠

        const float bodyHeight{ std::max(0.0f, viewHeight - (area.m_top - pageTop)) };            // 첫 화면에 남은 높이
        const float alarmHeight{ GetAlarmCardHeight() };                                         // 알림 수에 맞춘 높이
        const bool isEmpty{ m_rowCount == 0 };                                                   // 검색 결과가 없는지
        const PageLayout::BodyColumns columns{ PageLayout::SplitBody(area) };                     // 두 열로 나눠 봄
        if (PageLayout::CanSplitBody(area, PRICE_CARD_MIN_WIDTH) && columns.m_side.GetWidth() >= ALARM_CARD_MIN_WIDTH)   // 양쪽 글자가 모두 들어가면 두 열
        {
            Core::RectF main{ columns.m_main };                                                  // 왼쪽 열
            Core::RectF side{ columns.m_side };                                                  // 오른쪽 열
            const Core::RectF priceBounds{ PageLayout::TakeTop(main, PageLayout::FitTableCardHeight(m_rowCount, bodyHeight)) };   // 행 수에 맞춘 표 카드
            m_priceCard = PageLayout::LayoutTableCard(priceBounds, isEmpty);   // 카드 안 표 · 아래 줄 자리
            const float chartHeight{ std::clamp(bodyHeight - alarmHeight - PageLayout::CARD_GAP, PageLayout::CHART_CARD_MIN_HEIGHT, PageLayout::CHART_CARD_MAX_HEIGHT) };   // 남는 높이만큼
            PlaceChartCard(PageLayout::TakeTop(side, chartHeight));                               // 오른쪽 위 = 그래프
            PlaceAlarmCard(PageLayout::TakeTop(side, alarmHeight));                               // 오른쪽 아래 = 알림
        }
        else                                                                                     // 좁은 창: 표를 전체 너비로
        {
            m_priceCard = PageLayout::LayoutTableCard(PageLayout::TakeTop(area, PageLayout::FitTableCardHeight(m_rowCount, viewHeight)), isEmpty);   // 한 화면을 넘으면 표 안에서 스크롤
            const std::vector<Core::RectF> halves{ PageLayout::SplitColumns(area, HALF_COLUMN_COUNT, PageLayout::CARD_GAP) };   // 표 아래 두 칸
            if (halves.front().GetWidth() >= ALARM_CARD_MIN_WIDTH)                                // 나란히 들어감 (본문 884이면 한 칸 435)
            {
                Core::RectF left{ halves.front() };                                              // 그래프 칸
                Core::RectF right{ halves.back() };                                              // 알림 칸
                const float lowerHeight{ std::max(alarmHeight, PageLayout::CHART_CARD_MIN_HEIGHT) };   // 두 카드 높이를 같게
                PlaceChartCard(PageLayout::TakeTop(left, lowerHeight));   // 왼쪽 = 그래프
                PlaceAlarmCard(PageLayout::TakeTop(right, lowerHeight));   // 오른쪽 = 알림
            }
            else                                                                                 // 미니 창: 세로로 쌓음
            {
                PlaceChartCard(PageLayout::TakeTop(area, PageLayout::CHART_CARD_MIN_HEIGHT));   // 그래프 먼저
                PlaceAlarmCard(PageLayout::TakeTop(area, alarmHeight));   // 그 아래 알림
            }
        }

        m_priceGrid.SetBounds(m_priceCard.m_gridBounds);                                         // 표 자리
        return std::max({ m_priceCard.m_bounds.m_bottom, m_chartCardBounds.m_bottom, m_alarmCardBounds.m_bottom });   // 가장 아래 카드
    }

    // 입력 줄: [시세 갱신] [자동 갱신] 감시 간격 · 전체 간격 · 검색(✕) · 분류 · 정렬 → 그 아래 마지막 갱신 상태 · 호출 한도
    void GemFinderView::PlaceInputs(Core::RectF& area)
    {
        m_fieldLabels = PageLayout::LayoutFieldRow(area, FIELD_SIZES);                            // 좁으면 다음 줄로 넘어감
        m_refreshButton.SetBounds(m_fieldLabels[FIELD_REFRESH].m_controlBounds);   // [시세 갱신]
        m_autoRefreshBox.SetBounds(m_fieldLabels[FIELD_AUTO].m_controlBounds);   // 자동 갱신
        m_watchIntervalBox.SetBounds(m_fieldLabels[FIELD_WATCH].m_controlBounds);   // 감시 간격
        m_fullIntervalBox.SetBounds(m_fieldLabels[FIELD_FULL].m_controlBounds);   // 전체 간격
        m_categoryBox.SetBounds(m_fieldLabels[FIELD_CATEGORY].m_controlBounds);   // 분류
        m_sortBox.SetBounds(m_fieldLabels[FIELD_SORT].m_controlBounds);   // 정렬

        const Core::RectF& search{ m_fieldLabels[FIELD_SEARCH].m_controlBounds };                 // 검색칸 + ✕ 자리
        const float clearLeft{ std::max(search.m_left, search.m_right - CLEAR_BUTTON_WIDTH) };    // ✕ 왼쪽
        m_searchBox.SetBounds(Core::RectF{ search.m_left, search.m_top, std::max(search.m_left, clearLeft - CLEAR_BUTTON_GAP), search.m_bottom });   // ✕ 자리를 뺀 나머지
        m_clearButton.SetBounds(Core::RectF{ clearLeft, search.m_top, search.m_right, search.m_bottom });   // 검색 지우기 ✕

        const Core::RectF status{ PageLayout::TakeTop(area, STATUS_ROW_HEIGHT) };                 // 상태 줄
        const float statusRight{ std::min(status.m_right, status.m_left + STATUS_WIDTH) };        // 갱신 시각 오른쪽
        m_statusLabel.SetBounds(Core::RectF{ status.m_left, status.m_top, statusRight, status.m_bottom });   // 마지막 갱신 상태
        m_rateLimitLabel.SetBounds(Core::RectF{ std::min(status.m_right, statusRight + STATUS_GAP), status.m_top, status.m_right, status.m_bottom });   // 호출 한도
    }

    // 알림 카드: 제목 → [보석] [목표가] → [추가/변경] [삭제] → 알림 표 → 안내 줄 (300 너비에서도 버튼이 카드 안에)
    void GemFinderView::PlaceAlarmCard(const Core::RectF& card)
    {
        m_alarmCardBounds = card;   // 카드 바탕을 그릴 자리
        const float left{ card.m_left + PageLayout::CARD_PADDING };                              // 안쪽 왼쪽
        const float right{ std::max(left, card.m_right - PageLayout::CARD_PADDING) };            // 안쪽 오른쪽
        Core::RectF inputs{ left, card.m_top + PageLayout::CARD_HEADER_HEIGHT, right, card.m_bottom };   // 제목 아래

        const Core::RectF gemRow{ PageLayout::TakeTop(inputs, PageLayout::CONTROL_HEIGHT, CONTROL_GAP) };   // 첫 줄
        const float gemRight{ std::min(right, left + GEM_BOX_WIDTH) };                           // 보석 상자 오른쪽
        m_alarmGemBox.SetBounds(Core::RectF{ left, gemRow.m_top, gemRight, gemRow.m_bottom });   // 왼쪽 = 보석 고르기
        m_targetPriceBox.SetBounds(Core::RectF{ std::min(right, gemRight + CONTROL_GAP), gemRow.m_top, right, gemRow.m_bottom });   // 나머지 너비 = 목표가

        const std::vector<Core::RectF> buttons{ PageLayout::SplitColumns(PageLayout::TakeTop(inputs, PageLayout::CONTROL_HEIGHT, CONTROL_GAP), HALF_COLUMN_COUNT, CONTROL_GAP) };   // 둘째 줄 반씩
        m_addAlarmButton.SetBounds(buttons.front());   // 왼쪽 = [추가/변경]
        m_removeAlarmButton.SetBounds(buttons.back());   // 오른쪽 = [삭제]

        m_alarmTable = PageLayout::LayoutTableCard(Core::RectF{ card.m_left, card.m_top + ALARM_INPUT_HEIGHT, card.m_right, card.m_bottom }, m_alarmCount == 0);   // 입력 두 줄만큼 내린 표
        m_alarmGrid.SetBounds(m_alarmTable.m_gridBounds);   // 표 부품 자리
    }

    // 그래프 카드: 제목 줄 오른쪽에 보석 상자, 아래 전체가 그래프
    void GemFinderView::PlaceChartCard(const Core::RectF& card)
    {
        m_chartCardBounds = card;   // 카드 바탕을 그릴 자리
        const float boxRight{ card.m_right - PageLayout::GRID_CARD_INSET };                       // 제목 줄 오른쪽 끝
        const float boxTop{ card.m_top + PageLayout::GRID_CARD_INSET };                           // 카드 위에서 조금 띄움
        m_chartGemBox.SetBounds(Core::RectF{ std::max(card.m_left, boxRight - GEM_BOX_WIDTH), boxTop, boxRight, boxTop + PageLayout::CONTROL_HEIGHT });   // 제목 줄 오른쪽 = 그래프에 보일 보석
        m_chart.SetBounds(PageLayout::GetChartBounds(card));   // 제목 아래 그래프 자리
    }

    float GemFinderView::GetAlarmCardHeight() const noexcept   // 알림 카드 높이 (입력 두 줄 + 표)
    {
        return PageLayout::FitTableCardHeight(m_alarmCount, ANY_HEIGHT) + ALARM_INPUT_HEIGHT;     // 표 카드 + 입력 두 줄
    }

    // 고른 보석 → 히어로 문구 (시세가 없으면 다음에 할 일)
    PageLayout::HeroCard GemFinderView::BuildHero() const
    {
        PageLayout::HeroCard hero;                                                               // 결과
        hero.m_label = m_focus.m_name.empty() ? std::wstring{ HERO_DEFAULT_LABEL } : std::format(HERO_LABEL_FORMAT, m_focus.m_name);   // 고른 보석 이름
        if (!m_focus.m_price.has_value())                                                        // 조회 전 · 매물 없음
        {
            hero.m_value = std::wstring{ m_focus.m_isQueried ? NO_LISTING_TEXT : HERO_NOT_QUERIED_TEXT };   // 매물 없음 · 조회 전 구분
            hero.m_sub = std::wstring{ m_focus.m_isQueried ? HERO_NO_LISTING_HINT : HERO_NOT_QUERIED_HINT };   // 이유 또는 할 일
            hero.m_valueColor = Theme::MUTED_TEXT_COLOR;                                         // 금액이 아니라서 골드색 대신 다른 탭처럼 회색
            return hero;   // 시세가 없으면 목표가 · 변동률은 보이지 않음
        }

        hero.m_value = std::format(GOLD_FORMAT, FormatAmount(*m_focus.m_price));   // 현재 최저가
        if (m_focus.m_targetPrice.has_value())                                                   // 알림을 걸어 둔 보석
        {
            const std::int64_t gap{ *m_focus.m_price - *m_focus.m_targetPrice };                 // 목표가까지 남은 금액
            hero.m_sub = gap > 0 ? std::format(HERO_TARGET_FORMAT, FormatAmount(gap)) : std::format(HERO_REACHED_FORMAT, FormatAmount(*m_focus.m_targetPrice));   // 남은 차액 또는 도달 안내
        }
        else if (m_focus.m_changeRate.has_value()) hero.m_sub = std::format(HERO_RATE_FORMAT, FormatRate(*m_focus.m_changeRate));   // 알림이 없으면 전일 대비
        else hero.m_sub = std::wstring{ HERO_NO_TARGET_TEXT };   // 보여 줄 비교값이 없으면 알림 안내
        return hero;   // 히어로 띠에 그릴 내용
    }

    // 히어로 오른쪽 네 칸 (값이 없으면 이유나 할 일을 적음)
    std::vector<PageLayout::KpiItem> GemFinderView::BuildKpiItems() const
    {
        // 한 레벨 올리기: 다음 레벨과의 최저가 차액
        PageLayout::KpiItem nextItem{ std::wstring{ KPI_NEXT_LABEL } };
        if (m_focus.m_nextLevelDiff.has_value())   // 두 레벨 모두 시세가 있음
        {
            nextItem.m_value = std::format(GOLD_FORMAT, FormatAmount(*m_focus.m_nextLevelDiff));   // 올리는 데 드는 차액
            nextItem.m_sub = std::format(KPI_NEXT_SUB_FORMAT, m_focus.m_level, m_focus.m_level + 1);   // 어느 레벨끼리 비교했는지
        }
        else if (!m_focus.m_name.empty() && !m_focus.m_hasNextLevel)                              // 12레벨
        {
            nextItem.m_value = std::wstring{ KPI_MAX_LEVEL_TEXT };   // "최고 레벨"
            nextItem.m_sub = std::wstring{ KPI_MAX_LEVEL_SUB };   // 비교할 다음 레벨이 없음
        }
        else                                                                                     // 둘 중 하나의 시세가 없음
        {
            nextItem.m_value = std::wstring{ m_focus.m_isPairQueried ? NO_LISTING_TEXT : KPI_NOT_QUERIED_TEXT };   // 매물 없음 · 조회 전 구분
            nextItem.m_sub = std::wstring{ m_focus.m_isPairQueried ? KPI_NO_LISTING_SUB : KPI_NOT_QUERIED_SUB };   // 차액이 없는 이유
        }

        // 걸어 둔 알림 수 · 그중 도달
        PageLayout::KpiItem alarmItem{ std::wstring{ KPI_ALARM_LABEL }, std::wstring{ KPI_NO_ALARM_TEXT }, std::wstring{ KPI_NO_ALARM_SUB } };
        if (m_focus.m_alarmCount > 0)   // 알림이 하나라도 있으면
        {
            alarmItem.m_value = std::format(KPI_ALARM_FORMAT, m_focus.m_alarmCount);   // 알림 수
            alarmItem.m_sub = std::format(KPI_REACHED_FORMAT, m_focus.m_reachedCount);   // 도달한 알림 수
            if (m_focus.m_reachedCount > 0) alarmItem.m_subColor = Theme::REACHED_TEXT_COLOR;    // 도달 행과 같은 초록
        }

        // 전일 최저가 대비 평균 변동률
        PageLayout::KpiItem rateItem{ std::wstring{ KPI_RATE_LABEL }, std::wstring{ KPI_NO_RATE_TEXT }, std::wstring{ KPI_NO_RATE_SUB } };
        if (m_stats.m_averageRate.has_value())
        {
            rateItem.m_value = FormatRate(*m_stats.m_averageRate);   // 부호가 붙은 퍼센트
            rateItem.m_sub = std::wstring{ KPI_RATE_SUB };   // 전일 대비 설명
            rateItem.m_subColor = GetStatTrendColor(*m_stats.m_averageRate);   // 오름 · 내림 색
        }

        // 마지막 갱신 시각 + 자동 갱신 상태
        PageLayout::KpiItem timeItem{ std::wstring{ KPI_TIME_LABEL }, m_stats.m_updatedText.empty() ? std::wstring{ KPI_NOT_QUERIED_TEXT } : m_stats.m_updatedText,
            std::wstring{ m_autoRefreshBox.IsChecked() ? KPI_AUTO_ON_TEXT : KPI_AUTO_OFF_TEXT } };   // 체크 상태에 맞춘 설명

        return std::vector<PageLayout::KpiItem>{ std::move(nextItem), std::move(alarmItem), std::move(rateItem), std::move(timeItem) };   // 왼쪽부터 보일 순서
    }

    // 부품 아래에 깔리는 것: 입력칸 이름 · 히어로 띠 · 카드 세 장
    void GemFinderView::RenderCards(Core::Renderer& renderer) const
    {
        for (std::size_t index{}; index < m_fieldLabels.size() && index < FIELD_NAMES.size(); ++index)   // 입력칸마다 위 이름
        {
            PageLayout::DrawFieldLabel(renderer, m_fieldLabels[index].m_labelBounds, FIELD_NAMES[index]);   // 빈 이름은 그리지 않음
        }
        PageLayout::DrawHeroBand(renderer, m_heroBounds, BuildHero(), BuildKpiItems());   // 고른 보석 시세 + 보조 숫자 4칸

        // 최저가 표 카드 (제목 오른쪽 = 가장 비싼 보석)
        PageLayout::DrawCard(renderer, m_priceCard.m_bounds);
        PageLayout::DrawCardTitle(renderer, m_priceCard.m_bounds, PRICE_TITLE,   // 카드 제목
            m_stats.m_topName.empty() ? std::wstring{} : std::format(TOP_GEM_FORMAT, m_stats.m_topName, FormatAmount(m_stats.m_topPrice)));   // 시세가 없으면 오른쪽 글자 비움

        // 그래프 카드 (기록이 없으면 가운데 안내)
        PageLayout::DrawCard(renderer, m_chartCardBounds);
        PageLayout::DrawCardTitle(renderer, m_chartCardBounds, m_hasChartPoints ? std::wstring_view{ m_chartTitle } : CHART_TITLE, {}, GEM_BOX_WIDTH);   // 보석 상자 자리를 뺌
        if (!m_hasChartPoints) PageLayout::DrawCardMessage(renderer, m_chart.GetBounds(), m_chartTitle);   // 기록이 없으면 그래프 자리에 안내

        // 목표가 알림 카드
        PageLayout::DrawCard(renderer, m_alarmCardBounds);
        PageLayout::DrawCardTitle(renderer, m_alarmCardBounds, ALARM_TITLE, ALARM_RIGHT_TEXT);   // 카드 제목 + 감시 대상 안내
    }

    // 표가 차지하지 않는 자리의 글자: 표 아래 줄 · 빈 안내
    void GemFinderView::RenderTableExtras(Core::Renderer& renderer) const
    {
        const std::wstring countText{ m_stats.m_queriedCount > 0 ? std::format(FOOTER_QUERIED_FORMAT, m_rowCount, m_stats.m_queriedCount, m_stats.m_listedCount)   // 결과 수 · 조회 수 · 매물 수
            : std::format(FOOTER_COUNT_FORMAT, m_rowCount) };                                    // 조회 전이면 결과 수만
        PageLayout::DrawTableFooter(renderer, m_priceCard.m_footerBounds, countText, FOOTER_RIGHT_TEXT);   // 표 아래 줄
        if (m_rowCount == 0) PageLayout::DrawEmptyState(renderer, m_priceCard.m_emptyBounds, EMPTY_SEARCH_TITLE, EMPTY_SEARCH_HINT);   // 검색 결과가 없을 때 할 일

        PageLayout::DrawTableFooter(renderer, m_alarmTable.m_footerBounds, m_hasOutOfRangeAlarm ? ALARM_RANGE_FOOTER_TEXT : ALARM_FOOTER_TEXT, {});   // 범위 밖 알림이 있으면 그 뜻을 먼저 안내
        if (m_alarmCount == 0) PageLayout::DrawCardMessage(renderer, m_alarmTable.m_emptyBounds, ALARM_EMPTY_TEXT);   // 알림을 거는 방법 안내
    }

    void GemFinderView::NotifyFilterChanged() const
    {
        if (const auto onFilterChanged{ m_onFilterChanged }) onFilterChanged();
    }

    // 그래프 보석과 같은 보석의 행을 표에서 선택 상태로 (거르기 · 정렬로 행 순서가 바뀌어도 따라감, 표에 없으면 선택 해제)
    void GemFinderView::SyncRowSelection()
    {
        const std::optional<Models::GemSelection> gem{ GetChartGem() };
        std::optional<std::size_t> selectedRow;
        if (gem.has_value())
        {
            if (const auto found{ std::ranges::find(m_rowGems, *gem) }; found != m_rowGems.end())
            {
                selectedRow = static_cast<std::size_t>(std::distance(m_rowGems.begin(), found));
            }
        }
        m_priceGrid.SelectRow(selectedRow);
    }

    std::optional<std::size_t> GemFinderView::FindGemIndex(const Models::GemSelection& gem) const
    {
        const auto found{ std::find(m_gems.begin(), m_gems.end(), gem) };
        if (found == m_gems.end()) return std::nullopt;
        return static_cast<std::size_t>(std::distance(m_gems.begin(), found));
    }
}
