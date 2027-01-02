module LostArkMultiTool.Views.ArkGemFinderView;

// 젬 검색기 화면 중 배치 · 그리기: 입력 줄 · 계산기 카드 놓기 · 히어로 띠 · 요약 문구

import std;
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Models.BoundGemData;
import LostArkMultiTool.Views.FinderFormat;          // 금액 · 변동률 글자 · 등락 색 (검색기 공용)
import LostArkMultiTool.Views.MarketAlarmCard;       // 목표가 알림 카드
import LostArkMultiTool.Views.MarketFinderViewBase;  // 갱신 버튼 · 자동 갱신 체크 · 프레임 전달 공통 바탕
import LostArkMultiTool.Views.PageLayout;
import LostArkMultiTool.Views.Theme;
import LostArkMultiTool.Views.UI.Button;
import LostArkMultiTool.Views.UI.CheckBox;
import LostArkMultiTool.Views.UI.ComboBox;
import LostArkMultiTool.Views.UI.ControlHost;
import LostArkMultiTool.Views.UI.Grid;
import LostArkMultiTool.Views.UI.LineChart;
import LostArkMultiTool.Views.UI.TextBox;
import LostArkMultiTool.Views.ViewCommon;   // 알림 제목 · 저장 오류 · 금액 글자 (탭 공용)

namespace LostArkMultiTool::Views
{
    using namespace ArkGemFinderViewParts;   // 두 구현 파일이 함께 쓰는 모듈 내부 상수 · 함수 (.ixx에 선언)

    namespace
    {
        using FinderFormat::FormatAmount;       // 골드 금액 "12,345"
        using FinderFormat::FormatRate;         // "+3.2%"
        using FinderFormat::GetTrendColor;      // ▲ 빨강 / ▼ 파랑

        // ===== 글자 =====
        constexpr std::wstring_view MARKET_TITLE{ L"질서 · 혼돈의 젬 최저가" };
        constexpr std::wstring_view SEARCH_LABEL{ L"젬 찾기" };   // 입력칸 이름
        constexpr std::wstring_view EMPTY_NO_MATCH_TITLE{ L"조건에 맞는 젬이 없어요" };
        constexpr std::wstring_view EMPTY_NO_MATCH_HINT{ L"검색어를 줄이거나 ✕로 지우고, 분류를 \"전체 분류\"로 바꿔 보세요." };
        constexpr std::wstring_view CALCULATOR_TITLE{ L"귀속 젬 계산기" };
        constexpr std::wstring_view CALCULATOR_RIGHT_TEXT{ L"단가: 세 시세 중 가장 낮은 값" };
        constexpr std::wstring_view CHART_CARD_TITLE{ L"원정대 귀속 젬 가치 그래프" };

        // ===== 히어로 · KPI · 요약 =====
        constexpr std::wstring_view HERO_ROSTER_LABEL{ L"원정대 귀속 젬 가치" };   // 히어로 이름 (귀속 젬 수량과 단가가 있을 때)
        constexpr std::wstring_view HERO_ROSTER_SUB_FORMAT{ L"귀속 젬 {}개" };   // 히어로 설명: 원정대 전체 보유 수량
        constexpr std::wstring_view HERO_TOP_LABEL_FORMAT{ L"가장 비싼 젬 · {}" };   // 귀속 젬이 없을 때
        constexpr std::wstring_view KPI_ORDER_LABEL{ L"질서 합" };   // KPI 1칸: 원정대 질서 젬 가치
        constexpr std::wstring_view KPI_CHAOS_LABEL{ L"혼돈 합" };   // KPI 2칸: 원정대 혼돈 젬 가치
        constexpr std::wstring_view KPI_QUANTITY_FORMAT{ L"귀속 {}개" };   // 질서 · 혼돈 합 아래 보유 수량
        constexpr std::wstring_view KPI_TOP_LABEL{ L"가장 비싼 젬" };   // KPI 3칸 이름
        constexpr std::wstring_view SUMMARY_COUNT_FORMAT{ L"{}종 (질서 {} · 혼돈 {})" };   // 전체 · 질서 · 혼돈 종류 수
        constexpr std::size_t SUMMARY_ROW_COUNT{ 2 };   // 요약 카드 줄 수

        // ===== 배치 (DIP) =====
        constexpr float CARD_INSETS{ PageLayout::GRID_CARD_INSET + PageLayout::GRID_CARD_INSET };   // 표 좌우 카드 여백
        constexpr float MARKET_CARD_MIN_WIDTH{ NAME_COLUMN_WIDTH + KIND_COLUMN_WIDTH + CURRENT_COLUMN_WIDTH + PRICE_COLUMN_WIDTH + PRICE_COLUMN_WIDTH   // 시세 표 열 너비 합 + 좌우 여백
            + CHANGE_COLUMN_WIDTH + TREND_COLUMN_WIDTH + CARD_INSETS };   // 시세 표 글자가 잘리지 않는 카드 너비 (714)
        constexpr float CALCULATOR_CARD_MIN_WIDTH{ BOUND_NAME_WIDTH + BOUND_CELL_WIDTH * static_cast<float>(Models::BoundGemData::GRADE_COUNT * COLUMNS_PER_GRADE)   // 계산기 표 열 너비 합 + 좌우 여백
            + BOUND_VALUE_WIDTH + CARD_INSETS };                          // 계산기 표 글자가 잘리지 않는 카드 너비 (732)
        constexpr float MAIN_MIN_WIDTH{ std::max(MARKET_CARD_MIN_WIDTH, CALCULATOR_CARD_MIN_WIDTH) };   // 왼쪽 열 최소 너비

        constexpr float CALCULATOR_BAR_GAP{ 8.0f };     // 동기화 줄과 표 사이
        constexpr float CALCULATOR_GRID_ALLOWANCE{ 2.0f };   // 픽셀 맞춤 때문에 마지막 행이 빠지지 않게 두는 여유
        constexpr float CALCULATOR_HEIGHT{ PageLayout::CARD_HEADER_HEIGHT + PageLayout::CONTROL_HEIGHT + CALCULATOR_BAR_GAP + Theme::GRID_HEADER_HEIGHT   // 제목 · 동기화 줄 · 머리글 · 행 높이를 더한 값
            + Theme::GRID_ROW_HEIGHT_COMPACT * static_cast<float>(BOUND_ROW_COUNT) + CALCULATOR_GRID_ALLOWANCE + PageLayout::GRID_CARD_INSET };   // 계산기 카드 (8행이 모두 보임)
        constexpr float ROSTER_GAP{ 12.0f };            // 이름 · 동기화 · 캐릭터 사이
        constexpr float NAME_BOX_WIDTH{ 180.0f };       // 대표 캐릭터 이름 (안내 글자 108 + 24)
        constexpr float SYNC_BUTTON_WIDTH{ 120.0f };    // [원정대 동기화] 89
        constexpr float CHARACTER_BOX_WIDTH{ 380.0f };  // 캐릭터 선택 최대 (12글자 이름 311 + 여백 · 화살표 52)
    }

    void ArkGemFinderView::Render(Core::Renderer& renderer, const Core::RectF& contentArea)
    {
        LayoutPage(contentArea);   // 크기 · 행 수가 바뀌었으면 다시 배치

        // 입력칸 이름 · 히어로 띠
        PageLayout::DrawFieldLabel(renderer, m_searchLabelBounds, SEARCH_LABEL);
        PageLayout::DrawFieldLabel(renderer, m_kindLabelBounds, FinderTexts::KIND_LABEL);   // 분류 목록 상자 위 이름
        PageLayout::DrawFieldLabel(renderer, m_sortLabelBounds, FinderTexts::SORT_LABEL);   // 정렬 목록 상자 위 이름
        PageLayout::DrawHeroBand(renderer, m_heroBounds, BuildHero(), BuildKpis());   // 가장 큰 답 하나 + 보조 숫자 4칸

        // 시세 표 카드 (결과가 없으면 표 머리글 아래에 해결 방법 안내)
        PageLayout::DrawCard(renderer, m_tableCard.m_bounds);
        static_cast<void>(PageLayout::DrawCardTitle(renderer, m_tableCard.m_bounds, MARKET_TITLE, m_statusText));   // 카드 제목 + 오른쪽 상태 글자 (마지막 갱신 · 조회 중)
        if (m_shownEntries.empty())
        {
            const bool hasAnyGem{ !m_orderEntries.empty() || !m_chaosEntries.empty() };
            PageLayout::DrawEmptyState(renderer, m_tableCard.m_emptyBounds, hasAnyGem ? EMPTY_NO_MATCH_TITLE : FinderTexts::EMPTY_NO_DATA_TITLE,   // 시세가 있는데 걸러져서 없는 경우와 아직 시세가 없는 경우를 구분
                hasAnyGem ? EMPTY_NO_MATCH_HINT : FinderTexts::EMPTY_NO_DATA_HINT);
        }
        PageLayout::DrawTableFooter(renderer, m_tableCard.m_footerBounds, std::format(FinderTexts::FOOTER_COUNT_FORMAT, m_shownEntries.size()), FinderTexts::MARKET_FOOTER_TEXT);   // 검색 결과 수 + 비교 기준 안내

        // 귀속 젬 계산기 카드
        PageLayout::DrawCard(renderer, m_calculatorBounds);
        static_cast<void>(PageLayout::DrawCardTitle(renderer, m_calculatorBounds, CALCULATOR_TITLE, CALCULATOR_RIGHT_TEXT));   // 카드 제목 + 오른쪽 단가 기준 안내

        m_alarmCard.Render(renderer);   // 목표가 알림 카드 바탕 · 안내

        // 그래프 카드 둘 + 요약 카드
        DrawChartCard(renderer, m_priceChartBounds, FinderTexts::PRICE_CHART_CARD_TITLE, m_priceChartText, m_hasPricePoints);
        DrawChartCard(renderer, m_chartBounds, CHART_CARD_TITLE, m_chartText, m_hasChartPoints);   // 원정대 귀속 젬 가치 그래프
        PageLayout::DrawCard(renderer, m_summaryBounds);   // 요약 카드 바탕
        PageLayout::DrawKeyValueRows(renderer, PageLayout::DrawCardTitle(renderer, m_summaryBounds, FinderTexts::SUMMARY_TITLE), BuildSummary());   // 요약 제목 + 이름 · 값 줄

        m_host.Render(renderer);       // 부품 (펼친 목록이 맨 위)
        RenderScrollThumb(renderer);   // 내용이 창보다 길 때만
    }

    // 그래프 카드: 기록이 있으면 text가 제목, 없으면 emptyTitle 제목 아래에 text를 안내로
    void ArkGemFinderView::DrawChartCard(Core::Renderer& renderer, const Core::RectF& card, std::wstring_view emptyTitle, const std::wstring& text, bool hasPoints) const
    {
        PageLayout::DrawCard(renderer, card);   // 카드 바탕
        static_cast<void>(PageLayout::DrawCardTitle(renderer, card, hasPoints ? std::wstring_view{ text } : emptyTitle));   // 기록이 있으면 젬 이름 · 최근 가치가 든 제목, 없으면 기본 제목
        if (!hasPoints) PageLayout::DrawCardMessage(renderer, PageLayout::GetChartBounds(card), text);   // 기록이 없을 때 그래프 자리 안내
    }

    // 히어로: 원정대 귀속 젬 가치 (보유 수량이 없으면 가장 비싼 젬 시세)
    PageLayout::HeroCard ArkGemFinderView::BuildHero() const
    {
        if (m_rosterValue > 0.0)   // 수량과 단가가 모두 있음
        {
            return PageLayout::HeroCard{ std::wstring{ HERO_ROSTER_LABEL }, ViewCommon::FormatGold(m_rosterValue),   // 원정대 전체 가치
                std::format(HERO_ROSTER_SUB_FORMAT, FormatAmount(static_cast<double>(m_orderTotal.m_quantity) + static_cast<double>(m_chaosTotal.m_quantity))) };   // 질서 + 혼돈 보유 수량
        }
        if (!m_topName.empty())    // 시세만 있음
        {
            return PageLayout::HeroCard{ std::format(HERO_TOP_LABEL_FORMAT, m_topName), ViewCommon::FormatGold(m_topPrice),   // 귀속 젬이 없으면 가장 비싼 젬 시세
                m_topRate.has_value() ? std::format(FinderTexts::DAY_RATE_FORMAT, FormatRate(*m_topRate)) : std::wstring{ FinderTexts::NO_DAY_RATE_TEXT } };   // 전일 평균가 대비 변동률 (없으면 안내)
        }
        const bool hasUpdated{ !m_updatedText.empty() };   // 조회했는데 매물이 없는 경우와 조회 전을 구분
        return PageLayout::HeroCard{ std::wstring{ HERO_ROSTER_LABEL }, std::wstring{ hasUpdated ? FinderTexts::NO_LISTING_TEXT : ViewCommon::HERO_EMPTY_VALUE },   // 보여 줄 값이 없음
            std::wstring{ hasUpdated ? FinderTexts::NO_DAY_RATE_TEXT : FinderTexts::NOT_QUERIED_HINT }, Theme::MUTED_TEXT_COLOR };   // 설명 + 흐린 글자색
    }

    // KPI 4칸: 질서 합 · 혼돈 합 · 가장 비싼 젬 · 마지막 갱신 (값이 없으면 "-")
    std::vector<PageLayout::KpiItem> ArkGemFinderView::BuildKpis() const
    {
        const std::wstring emptyText{ FinderTexts::EMPTY_TEXT };   // 값 없음
        const auto makeKind{ [&emptyText](std::wstring_view label, const BoundGemKindTotal& total)   // 분류 합계 한 칸
        {
            return PageLayout::KpiItem{ std::wstring{ label }, total.m_value > 0.0 ? ViewCommon::FormatGold(total.m_value) : emptyText,   // 분류 이름 + 가치 (0이면 "-")
                std::format(KPI_QUANTITY_FORMAT, FormatAmount(static_cast<double>(total.m_quantity))) };   // 아래에 보유 수량
        } };
        const bool hasTop{ !m_topName.empty() };      // 매물이 있는 젬이 있는지

        std::vector<PageLayout::KpiItem> items;       // 결과
        items.push_back(makeKind(KPI_ORDER_LABEL, m_orderTotal));   // 질서 젬 가치 · 수량
        items.push_back(makeKind(KPI_CHAOS_LABEL, m_chaosTotal));   // 혼돈 젬 가치 · 수량
        items.push_back(PageLayout::KpiItem{ std::wstring{ KPI_TOP_LABEL }, hasTop ? ViewCommon::FormatGold(m_topPrice) : emptyText, m_topName });   // 가장 비싼 젬 가격 · 이름
        items.push_back(PageLayout::KpiItem{ std::wstring{ FinderTexts::KPI_TIME_LABEL }, m_updatedText.empty() ? emptyText : m_updatedText,   // 마지막으로 조회한 시각
            m_autoRefreshBox.IsChecked() ? std::format(FinderTexts::AUTO_REFRESH_FORMAT, Core::APPConstants::AUTO_REFRESH_MINUTES) : std::wstring{ FinderTexts::AUTO_REFRESH_OFF_TEXT } });   // 아래에 자동 갱신 주기 (꺼져 있으면 꺼짐)
        return items;
    }

    // 요약 카드 (SUMMARY_ROW_COUNT줄): 조회 종류 · 평균 전일 대비
    std::vector<PageLayout::KeyValueRow> ArkGemFinderView::BuildSummary() const
    {
        const bool hasRates{ m_averageRate.has_value() };   // 변동률을 계산할 수 있었는지
        return std::vector<PageLayout::KeyValueRow>{   // 요약 카드에 그릴 줄
            { std::wstring{ FinderTexts::SUMMARY_COUNT_LABEL }, std::format(SUMMARY_COUNT_FORMAT, m_orderEntries.size() + m_chaosEntries.size(), m_orderEntries.size(), m_chaosEntries.size()) },   // 조회한 젬 종류 수 (질서 · 혼돈 따로)
            // 변동률 평균 (오르면 상승색 · 내리면 하락색)
            { std::wstring{ FinderTexts::SUMMARY_AVERAGE_LABEL }, hasRates ? FormatRate(*m_averageRate) : std::wstring{ FinderTexts::EMPTY_TEXT }, hasRates ? GetTrendColor(*m_averageRate) : Theme::TEXT_COLOR } };
    }

    // 위에서부터: 입력 줄 → 히어로 띠 → (왼쪽 시세 표 · 계산기 · 요약 | 오른쪽 시세 그래프 · 목표가 알림 · 가치 그래프)
    // 좁으면 시세 표 → 계산기 → 그래프 둘 나란히 → 알림 | 요약
    float ArkGemFinderView::PlacePage(Core::RectF area, float viewHeight)
    {
        const float viewBottom{ area.m_top + viewHeight };   // 스크롤하지 않았을 때 화면 아래
        PlaceFields(area);                                   // 입력 줄
        m_heroBounds = PageLayout::TakeTop(area, PageLayout::HERO_BAND_HEIGHT);   // 히어로 띠

        const PageLayout::BodyColumns body{ PageLayout::SplitBody(area) };                                          // 두 단으로 나눈 자리
        const bool isSplit{ PageLayout::CanSplitBody(area, MAIN_MIN_WIDTH) && body.m_side.GetWidth() >= MarketAlarmCard::MIN_WIDTH };   // 나란히 놓아도 양쪽 글자가 다 들어가는지
        const float tableHeight{ PageLayout::FitTableCardHeight(m_shownEntries.size(), viewBottom - area.m_top) };   // 행 수에 맞춘 표 카드 높이
        const float summaryHeight{ PageLayout::GetKeyValueCardHeight(SUMMARY_ROW_COUNT) };                          // 요약 카드 높이
        const float alarmHeight{ m_alarmCard.GetHeight() };                                                         // 알림 수에 맞춘 카드 높이

        // 왼쪽 열 (좁으면 전체 너비): 시세 표 · 계산기
        Core::RectF mainArea{ isSplit ? body.m_main : area };
        m_tableCard = PageLayout::LayoutTableCard(PageLayout::TakeTop(mainArea, tableHeight), m_shownEntries.empty());   // 시세 표 카드 (행이 없으면 안내 자리)
        m_calculatorBounds = PageLayout::TakeTop(mainArea, CALCULATOR_HEIGHT);   // 시세 표 아래 귀속 젬 계산기 카드

        if (isSplit)   // 왼쪽 계산기 아래 요약, 오른쪽 열: 시세 그래프 → 알림 → 가치 그래프
        {
            m_summaryBounds = PageLayout::TakeTop(mainArea, summaryHeight);   // 계산기 아래 요약 카드
            Core::RectF side{ body.m_side };   // 위에서부터 떼어 쓸 오른쪽 열
            m_priceChartBounds = PageLayout::TakeTop(side, std::clamp(tableHeight, PageLayout::CHART_CARD_MIN_HEIGHT, PageLayout::CHART_CARD_MAX_HEIGHT));   // 시세 표 옆 고른 젬 그래프
            m_alarmCard.Place(PageLayout::TakeTop(side, alarmHeight));   // 그 아래 목표가 알림
            // 가치 그래프 (왼쪽 계산기 + 요약 높이에서 알림을 뺀 만큼)
            m_chartBounds = PageLayout::TakeTop(side, std::clamp(CALCULATOR_HEIGHT + summaryHeight - alarmHeight, PageLayout::CHART_CARD_MIN_HEIGHT, PageLayout::CHART_CARD_MAX_HEIGHT));
        }
        else           // 계산기 아래: 그래프 둘 나란히 → 알림 | 요약
        {
            const auto [priceChartBounds, valueChartBounds]{ PlaceCardPair(mainArea, PageLayout::CHART_CARD_MIN_HEIGHT, PageLayout::CHART_CARD_MIN_HEIGHT) };   // 계산기 아래를 반씩
            m_priceChartBounds = priceChartBounds;   // 왼쪽: 고른 젬 시세 그래프
            m_chartBounds = valueChartBounds;        // 오른쪽: 원정대 가치 그래프
            const auto [alarmBounds, summaryBounds]{ PlaceCardPair(mainArea, alarmHeight, summaryHeight) };   // 그 아래를 다시 반씩
            m_alarmCard.Place(alarmBounds);          // 왼쪽: 목표가 알림
            m_summaryBounds = summaryBounds;         // 오른쪽: 요약
        }

        m_marketGrid.SetBounds(m_tableCard.m_gridBounds);   // 시세 표를 카드 안에 맞춤
        m_priceChart.SetBounds(PageLayout::GetChartBounds(m_priceChartBounds));   // 시세 그래프를 카드 제목 아래에
        m_chart.SetBounds(PageLayout::GetChartBounds(m_chartBounds));   // 가치 그래프를 카드 제목 아래에
        PlaceCalculator(m_calculatorBounds);   // 계산기 카드 안 부품
        return std::max({ m_summaryBounds.m_bottom, m_alarmCard.GetBounds().m_bottom, m_chartBounds.m_bottom });   // 마지막 카드 아래
    }

    // 입력 줄: [젬 찾기][✕] [분류] [정렬] [5분마다 자동 갱신] [시세 갱신]
    void ArkGemFinderView::PlaceFields(Core::RectF& area)
    {
        const FilterRowLabels labels{ PlaceFilterRow(area, FilterRowControls{ m_searchBox, m_clearButton, m_kindBox, m_sortBox, m_autoRefreshBox, m_refreshButton }) };   // 부품 놓기 (젬 · 강화책 공통)
        m_searchLabelBounds = labels.m_searchBounds;   // 이름 자리
        m_kindLabelBounds = labels.m_kindBounds;       // 분류 이름 자리
        m_sortLabelBounds = labels.m_sortBounds;       // 정렬 이름 자리
    }

    // 계산기 카드 안: 동기화 줄 [이름] [원정대 동기화] [캐릭터 선택] + 아래 표
    void ArkGemFinderView::PlaceCalculator(const Core::RectF& card)
    {
        const float left{ card.m_left + PageLayout::CARD_PADDING };                        // 동기화 줄 왼쪽
        const float right{ std::max(left, card.m_right - PageLayout::CARD_PADDING) };      // 동기화 줄 오른쪽
        const float barTop{ card.m_top + PageLayout::CARD_HEADER_HEIGHT };                 // 제목 줄 아래
        const float barBottom{ barTop + PageLayout::CONTROL_HEIGHT };   // 동기화 줄 아래
        const float nameRight{ std::min(right, left + NAME_BOX_WIDTH) };                   // 좁은 미니 창에서는 카드 안에서 자름
        const float syncLeft{ std::min(right, nameRight + ROSTER_GAP) };   // 동기화 버튼 왼쪽
        const float syncRight{ std::min(right, syncLeft + SYNC_BUTTON_WIDTH) };   // 동기화 버튼 오른쪽
        const float characterLeft{ std::min(right, syncRight + ROSTER_GAP) };   // 캐릭터 목록 왼쪽
        m_nameBox.SetBounds(Core::RectF{ left, barTop, nameRight, barBottom });   // 대표 캐릭터 이름 칸
        m_syncButton.SetBounds(Core::RectF{ syncLeft, barTop, syncRight, barBottom });   // [원정대 동기화] 버튼
        m_characterBox.SetBounds(Core::RectF{ characterLeft, barTop, std::min(right, characterLeft + CHARACTER_BOX_WIDTH), barBottom });   // 캐릭터 목록 (너무 길어지지 않게 최대 너비까지만)

        // 표는 동기화 줄 아래 남은 높이
        m_boundGemGrid.SetBounds(Core::RectF{ card.m_left + PageLayout::GRID_CARD_INSET, barBottom + CALCULATOR_BAR_GAP,
            card.m_right - PageLayout::GRID_CARD_INSET, card.m_bottom - PageLayout::GRID_CARD_INSET });   // 카드 오른쪽 · 아래 여백 안쪽까지
    }
}
