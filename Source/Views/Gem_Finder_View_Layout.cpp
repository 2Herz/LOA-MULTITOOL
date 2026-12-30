module LostArkMultiTool.Views.GemFinderView;

// 보석 검색기 화면 중 배치 · 그리기: 입력 줄 · 카드 놓기 · 히어로 띠 문구 · 카드 바탕 · 빈 안내

import std;
import LostArkMultiTool.Core.Renderer;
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
    using namespace GemFinderViewParts;   // 두 구현 파일이 함께 쓰는 모듈 내부 상수 · 함수 (.ixx에 선언)

    namespace
    {
        using FinderFormat::FormatRate;          // "+3.2%"
        using FinderFormat::GetStatTrendColor;   // 보조 숫자 아래 설명의 등락 색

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
}
