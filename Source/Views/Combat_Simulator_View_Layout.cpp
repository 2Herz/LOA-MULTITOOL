module LostArkMultiTool.Views.CombatSimulatorView;  // 전투력 시뮬레이터 화면 모듈 구현 파일

// 전투력 시뮬레이터 화면 중 배치 · 그리기: 입력 줄 · 카드 놓기 · 히어로 띠 · 카드 바탕

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.Renderer;  // 렌더러 모듈 가져오기
import LostArkMultiTool.Views.FinderViewBase;  // 부품 묶음 · 프레임 전달 · 세로 스크롤 공통 바탕 가져오기
import LostArkMultiTool.Views.PageLayout;  // 공통 화면 틀 (입력 줄 · 히어로 띠 · 카드) 가져오기
import LostArkMultiTool.Views.Theme;  // 테마(색 · 글꼴 크기) 모듈 가져오기
import LostArkMultiTool.Views.UI.Button;  // 버튼 부품 가져오기
import LostArkMultiTool.Views.UI.ComboBox;  // 선택 상자 부품 가져오기
import LostArkMultiTool.Views.UI.ControlHost;  // 부품 호스트 가져오기
import LostArkMultiTool.Views.UI.Grid;  // 표 부품 가져오기
import LostArkMultiTool.Views.UI.Label;  // 글자 상자 부품 가져오기
import LostArkMultiTool.Views.UI.TextBox;  // 입력 상자 부품 가져오기

namespace LostArkMultiTool::Views  // 화면 네임스페이스 시작
{
    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        // ===== 골드당 전투력 순위 표 =====
        constexpr float RANK_CARD_MIN_WIDTH{ 524.0f };     // 순위 카드 옆에 보석 카드를 놓을 수 있는 너비 (순위 47 · "귀걸이 2 옵션 다시 뽑기 (평균)" 195 + 21 · 76 · 80 · 83 + 카드 여백 16, 모자라면 아래로)

        // ===== 글자 =====
        constexpr std::wstring_view NAME_TEXT{ L"캐릭터" };  // 이름 칸 위 이름
        constexpr std::wstring_view GEM_TARGET_TEXT{ L"모든 보석 목표 레벨" };  // 보석 전체 목표 칸 위 이름
        constexpr std::wstring_view HERO_LABEL{ L"예상 전투력 (추정)" };  // 히어로 이름 (실제 전투력 기준 상대 계산)
        constexpr std::wstring_view KPI_CURRENT_LABEL{ L"실제 전투력 (API)" };  // KPI 실제 전투력 (프로필 CombatPower)
        constexpr std::wstring_view KPI_CHANGE_LABEL{ L"증감" };  // KPI 증감
        constexpr std::wstring_view KPI_ITEM_LEVEL_LABEL{ L"아이템 레벨" };  // KPI 아이템 레벨 (현재 값, 목표 연마로 오르는 레벨은 표시하지 않음)
        constexpr std::wstring_view KPI_TOP_LABEL{ L"1위 1%당 골드" };  // KPI 순위 1위 항목의 1%당 골드
        constexpr std::wstring_view NO_VALUE_TEXT{ L"-" };  // KPI 값 없음

        // ===== 배치 (DIP) =====
        constexpr float NAME_BOX_WIDTH{ 200.0f };  // 이름 입력 칸 최소 너비 (이름 12자 "가나다…" 169 + 안쪽 여백 24)
        constexpr float SEARCH_BUTTON_WIDTH{ 96.0f };  // 조회 버튼 너비 ("조회 중..." 58)
        constexpr float GEM_TARGET_BOX_WIDTH{ 160.0f };  // 보석 전체 목표 선택 상자 너비 ("개별 설정" 61 + 여백 · 화살표 40, 위 이름 118)
        constexpr float STATUS_MIN_WIDTH{ 340.0f };  // 상태 글자 최소 너비 (가장 긴 상태 549가 두 줄에 들어감, 모자라면 다음 줄로)
        constexpr float STATUS_WEIGHT{ 1.0f };  // 남는 너비는 상태 글자가 모두 가져감
        constexpr float FACTOR_LINE_HEIGHT{ 20.0f };  // 배율 내역 한 줄 높이 (요소 7개가 모두 바뀌면 1030 → 본문 852에서는 두 줄로 늘어남)
        constexpr float NOTE_MIN_HEIGHT{ 36.0f };  // 추정 안내 · 순위 안내 최소 높이 (두 줄)
        constexpr float SUMMARY_MIN_HEIGHT{ 20.0f };  // 보석 요약 최소 높이 (한 줄)
        constexpr float HINT_HEIGHT{ 36.0f };  // 선택한 행 안내 높이 (두 줄: 가장 긴 안내 661 → 카드 안쪽 632 두 줄)
        constexpr float INNER_GAP{ 8.0f };  // 카드 안 줄 사이 간격 · 표 아래 여백
        constexpr float LABEL_GAP{ 6.0f };  // 안내 글자와 부품 사이 간격
        constexpr float QUALITY_BOX_WIDTH{ 64.0f };  // 기량 칸 너비 ("9999" 32 + 여백 24)
        constexpr float CHOICE_BOX_MAX_WIDTH{ 360.0f };  // 선택 상자 최대 너비 ("특수 효과 · 번뜩임 +1,234 (계산 제외)" 239 + 여백 · 화살표 40)
        constexpr float GEAR_GRADE_BOX_WIDTH{ 180.0f };  // 장비 목표 등급 선택 상자 너비 (가장 긴 "고대 (1800) · 현재" 121 + 여백 · 화살표 40)
        constexpr float PRICE_BUTTON_WIDTH{ 96.0f };  // 시세 갱신 버튼 너비 ("시세 갱신" 61)
        constexpr float GRID_HEIGHT_ALLOWANCE{ 2.0f };  // 픽셀 맞춤 때문에 마지막 행이 빠지지 않게 두는 여유
        constexpr float EMPTY_CARD_HEIGHT{ 118.0f };  // 표가 없는 카드 높이 (제목 46 + 안내)
        constexpr float TWO_COLUMN_MIN_WIDTH{ 1350.0f };  // 카드를 두 칸으로 놓는 본문 너비 (고치는 카드 표 652 + 카드 여백 16 = 668 두 장 + 간격 14)
        constexpr std::size_t TWO_COLUMNS{ 2 };  // 두 칸 배치 칸 수
        constexpr std::size_t MIN_RANK_ROWS{ 5 };  // 순위가 적어도 확보하는 행 수 (빈 안내 자리)
        constexpr std::size_t MAX_RANK_ROWS{ 12 };  // 한 번에 보여 주는 순위 행 수 (더 있으면 표 안에서 스크롤)
        constexpr std::size_t MAX_LIST_ROWS{ 12 };  // 고치는 카드가 한 번에 보여 주는 행 수 (더 있으면 표 안에서 스크롤)
        constexpr float HALF{ 0.5f };  // 가운데 계산

        // 표 카드 높이 = 제목 + 머리글 + 행 + 여유 + 아래 여백
        [[nodiscard]] float GetGridCardHeight(std::size_t rowCount, float rowHeight) noexcept
        {
            return PageLayout::CARD_HEADER_HEIGHT + Theme::GRID_HEADER_HEIGHT + rowHeight * static_cast<float>(rowCount) + GRID_HEIGHT_ALLOWANCE + INNER_GAP;  // 위에서부터 더하기
        }

        // 카드 안 표 자리 (좌우는 카드 테두리에서 GRID_CARD_INSET, 아래는 여백)
        [[nodiscard]] Core::RectF GetGridBounds(const Core::RectF& card, float top) noexcept
        {
            const float left{ card.m_left + PageLayout::GRID_CARD_INSET };  // 표 왼쪽
            return Core::RectF{ left, top, std::max(left, card.m_right - PageLayout::GRID_CARD_INSET), std::max(top, card.m_bottom - INNER_GAP) };  // 뒤집히지 않게
        }

        // 카드 너비 → 안쪽 글자 너비
        [[nodiscard]] constexpr float GetInnerWidth(float cardWidth) noexcept
        {
            return std::max(cardWidth - PageLayout::CARD_PADDING - PageLayout::CARD_PADDING, 0.0f);  // 좌우 여백을 뺌
        }
    }

    void CombatSimulatorView::Render(Core::Renderer& renderer, const Core::RectF& contentArea)  // 화면 그리기
    {
        m_measureRenderer = &renderer;  // 배치하는 동안 글자 폭을 잴 렌더러
        LayoutPage(contentArea);  // 배치 계산 (크기 · 내용이 같으면 건너뜀)
        m_measureRenderer = nullptr;  // 배치가 끝나면 비움

        PageLayout::DrawFieldLabel(renderer, m_nameLabelBounds, NAME_TEXT);  // "캐릭터"
        PageLayout::DrawFieldLabel(renderer, m_gemTargetLabelBounds, GEM_TARGET_TEXT);  // "모든 보석 목표 레벨"
        RenderHero(renderer);  // 히어로 띠
        RenderCards(renderer);  // 카드 바탕 · 제목 · 빈 안내
        m_host.Render(renderer);  // 부품 그리기 (펼친 목록은 맨 위)
        RenderScrollThumb(renderer);  // 화면 스크롤 막대
    }

    // 입력 줄 → 히어로 띠 → 배율 내역 → 순위 | 보석 → 장비 | 연마 → 마력 주입 | 각인 · 아크 그리드 → 계산 내역 → 계산 제외 → 추정 안내
    float CombatSimulatorView::PlacePage(Core::RectF area, [[maybe_unused]] float viewHeight)
    {
        const float width{ area.m_right - area.m_left };  // 본문 너비
        PlaceInputs(area);  // 입력 줄
        m_heroBounds = PageLayout::TakeTop(area, PageLayout::HERO_BAND_HEIGHT);  // 히어로 띠

        // 배율 내역 (조회 전이면 자리도 없음)
        const bool hasFactors{ !m_factorLabel.GetText().empty() };  // 보여 줄 글자가 있는지
        m_factorLabel.SetVisible(hasFactors);  // 없으면 숨김
        if (hasFactors) m_factorLabel.SetBounds(PageLayout::TakeTop(area, GetTextHeight(m_factorLabel, width, FACTOR_LINE_HEIGHT)));  // 보통 한 줄

        // 순위(크게) | 보석: 오른쪽 열이 300보다 좁아지면 아래로
        if (PageLayout::CanSplitBody(area, RANK_CARD_MIN_WIDTH))  // 옆에 놓을 수 있으면
        {
            const PageLayout::BodyColumns columns{ PageLayout::SplitBody(area) };  // 왼쪽 넓게 · 오른쪽 좁게
            const float height{ std::max(GetRankHeight(columns.m_main.GetWidth()), GetGemHeight(columns.m_side.GetWidth())) };  // 두 카드 아래를 맞춤
            const float bottom{ area.m_top + height };  // 카드 아래
            PlaceRankCard(Core::RectF{ columns.m_main.m_left, area.m_top, columns.m_main.m_right, bottom });  // 순위 카드
            PlaceGemCard(Core::RectF{ columns.m_side.m_left, area.m_top, columns.m_side.m_right, bottom });  // 보석 카드
            static_cast<void>(PageLayout::TakeTop(area, height));  // 쓴 만큼 아래로
        }
        else  // 좁으면 한 줄에 하나씩
        {
            PlaceRankCard(PageLayout::TakeTop(area, GetRankHeight(width)));  // 순위 카드
            PlaceGemCard(PageLayout::TakeTop(area, GetGemHeight(width)));  // 보석 카드
        }

        ListCard& enchantCard{ m_cards[static_cast<std::size_t>(CombatCard::CARD_ACCESSORY)] };  // 마력 주입 효과
        ListCard& polishCard{ m_cards[static_cast<std::size_t>(CombatCard::CARD_ARK_GRID)] };  // 연마 효과
        ListCard& excludedCard{ m_cards[static_cast<std::size_t>(CombatCard::CARD_BRACELET)] };  // 계산 제외
        ListCard& breakdownCard{ m_cards[static_cast<std::size_t>(CombatCard::CARD_PASSIVE)] };  // 계산 내역
        ListCard& setupCard{ m_cards[static_cast<std::size_t>(CombatCard::CARD_ENGRAVING)] };  // 각인 · 아크 그리드
        if (width >= TWO_COLUMN_MIN_WIDTH)  // 넓으면 두 칸씩 (아래를 맞춤)
        {
            const auto takeRow{ [&area](float height) { return PageLayout::SplitColumns(PageLayout::TakeTop(area, height), TWO_COLUMNS, PageLayout::CARD_GAP); } };  // 한 줄을 두 칸으로
            const float columnWidth{ (width - PageLayout::CARD_GAP) * HALF };  // 한 칸 너비
            const std::vector<Core::RectF> upper{ takeRow(std::max(GetGearHeight(), GetListHeight(polishCard, columnWidth))) };  // 장비 | 연마 효과 (누른 장비의 연마가 바로 옆에 보이게)
            PlaceGearCard(upper.front());  // 장비 카드
            PlaceListCard(polishCard, upper.back());  // 연마 효과 카드
            const std::vector<Core::RectF> lower{ takeRow(std::max(GetListHeight(enchantCard, columnWidth), GetListHeight(setupCard, columnWidth))) };  // 마력 주입 효과 | 각인 · 아크 그리드
            PlaceListCard(enchantCard, lower.front());  // 마력 주입 효과 카드
            PlaceListCard(setupCard, lower.back());  // 각인 · 아크 그리드 카드
        }
        else  // 좁으면 한 줄에 하나씩
        {
            PlaceGearCard(PageLayout::TakeTop(area, GetGearHeight()));  // 장비 카드
            for (ListCard* card : { &polishCard, &enchantCard, &setupCard }) PlaceListCard(*card, PageLayout::TakeTop(area, GetListHeight(*card, width)));  // 연마 · 마력 주입 · 각인과 아크 그리드
        }
        PlaceListCard(breakdownCard, PageLayout::TakeTop(area, GetListHeight(breakdownCard, width)));  // 계산 내역 (행이 많아 한 줄 전체)
        PlaceListCard(excludedCard, PageLayout::TakeTop(area, GetListHeight(excludedCard, width)));  // 계산 제외 (이유가 길어 늘 한 줄 전체)

        const Core::RectF noteBounds{ PageLayout::TakeTop(area, GetTextHeight(m_noteLabel, width, NOTE_MIN_HEIGHT)) };  // 추정 안내
        m_noteLabel.SetBounds(noteBounds);  // 안내 문구 놓기
        return noteBounds.m_bottom;  // 마지막 내용의 아래쪽
    }

    // 입력 줄: 캐릭터 · [조회] · 모든 보석 목표 레벨 · 상태 글자
    void CombatSimulatorView::PlaceInputs(Core::RectF& area)
    {
        constexpr std::array<PageLayout::FieldSize, 4> FIELDS{ { { NAME_BOX_WIDTH, 0.0f }, { SEARCH_BUTTON_WIDTH, 0.0f }, { GEM_TARGET_BOX_WIDTH, 0.0f }, { STATUS_MIN_WIDTH, STATUS_WEIGHT } } };  // 놓는 순서 (합 832 → 가장 좁은 본문 852에 한 줄)
        const std::vector<PageLayout::FieldLabel> slots{ PageLayout::LayoutFieldRow(area, FIELDS) };  // 자리 계산
        std::size_t index{};  // 놓을 순서
        m_nameLabelBounds = slots[index].m_labelBounds;  // "캐릭터" 자리
        m_nameBox.SetBounds(slots[index++].m_controlBounds);  // 이름 칸
        m_searchButton.SetBounds(slots[index++].m_controlBounds);  // 조회 버튼
        m_gemTargetLabelBounds = slots[index].m_labelBounds;  // "모든 보석 목표 레벨" 자리
        m_gemTargetBox.SetBounds(slots[index++].m_controlBounds);  // 보석 전체 목표
        m_statusLabel.SetBounds(slots[index].m_controlBounds);  // 상태 글자는 남은 너비
    }

    float CombatSimulatorView::GetTextHeight(const UI::Label& label, float width, float minHeight) const   // 줄바꿈까지 넣은 글자 높이
    {
        if (label.GetText().empty()) return minHeight;  // 글자가 없으면 최소 높이
        return std::max(minHeight, std::ceil(label.MeasureHeight(*m_measureRenderer, width)));  // 줄 수에 맞는 높이
    }

    // 순위 카드 높이: 제목 / 안내 / 표 (행이 많으면 표 안에서 스크롤)
    float CombatSimulatorView::GetRankHeight(float width)
    {
        FillEfficiencyGrid(std::max(width - PageLayout::GRID_CARD_INSET - PageLayout::GRID_CARD_INSET, 0.0f));  // 행 높이가 이름 줄 수에 달려 있어 먼저 채움
        const std::size_t rows{ std::clamp(m_efficiencyRows.size(), MIN_RANK_ROWS, MAX_RANK_ROWS) };  // 보이는 행 수
        return GetGridCardHeight(rows, m_efficiencyRowHeight) + GetTextHeight(m_efficiencyNote, GetInnerWidth(width), NOTE_MIN_HEIGHT) + INNER_GAP;  // 안내 줄까지
    }

    // 보석 카드 높이: 제목 / 요약 / 기량 / 표 (보석이 없으면 표 없이)
    float CombatSimulatorView::GetGemHeight(float width) const
    {
        const float headHeight{ GetTextHeight(m_gemLabel, GetInnerWidth(width), SUMMARY_MIN_HEIGHT) + INNER_GAP + Theme::CONTROL_HEIGHT + INNER_GAP };  // 요약 · 기량 줄
        if (m_gemGrid.GetRowCount() == 0) return PageLayout::CARD_HEADER_HEIGHT + headHeight + INNER_GAP;  // 표 없음
        return GetGridCardHeight(m_gemGrid.GetRowCount(), Theme::GRID_ROW_HEIGHT_COMPACT) + headHeight;  // 표까지
    }

    float CombatSimulatorView::GetGearHeight() const   // 장비 카드 높이
    {
        return GetGridCardHeight(m_gearGrid.GetRowCount(), Theme::GRID_ROW_HEIGHT_COMPACT) + Theme::CONTROL_HEIGHT + INNER_GAP;  // 등급 선택 줄 + 모든 부위가 보이는 높이
    }

    // 목록형 카드 높이: 고치는 카드 = 선택 상자 · 안내 + 표 (12행까지), 읽기 전용 카드 = 모든 행
    float CombatSimulatorView::GetListHeight(ListCard& card, float width)
    {
        if (!card.m_emptyText.empty()) return EMPTY_CARD_HEIGHT;  // 안내만
        if (card.m_isReadOnly)  // 읽기 전용이면
        {
            FillReadOnlyGrid(card, std::max(width - PageLayout::GRID_CARD_INSET - PageLayout::GRID_CARD_INSET, 0.0f));  // 행 높이가 줄 수에 달려 있어 먼저 채움
            return PageLayout::CARD_HEADER_HEIGHT + card.m_grid->GetPreferredHeight() + GRID_HEIGHT_ALLOWANCE + INNER_GAP;  // 모든 행
        }
        return GetGridCardHeight(std::min(card.m_rows.size(), MAX_LIST_ROWS), Theme::GRID_ROW_HEIGHT_COMPACT) + Theme::CONTROL_HEIGHT + INNER_GAP + HINT_HEIGHT + INNER_GAP;  // 선택 상자 · 안내까지
    }

    // 순위 카드: 제목 오른쪽 [시세 갱신] / 안내 / 표
    void CombatSimulatorView::PlaceRankCard(const Core::RectF& bounds)
    {
        m_rankPanel.m_bounds = bounds;  // 카드 영역 기록
        const float left{ bounds.m_left + PageLayout::CARD_PADDING };  // 안쪽 왼쪽
        const float right{ std::max(left, bounds.m_right - PageLayout::CARD_PADDING) };  // 안쪽 오른쪽
        const float buttonTop{ bounds.m_top + (PageLayout::CARD_HEADER_HEIGHT - Theme::CONTROL_HEIGHT) * HALF };  // 버튼 위쪽 (제목 줄 세로 가운데)
        m_priceButton.SetBounds(Core::RectF{ right - PRICE_BUTTON_WIDTH, buttonTop, right, buttonTop + Theme::CONTROL_HEIGHT });  // 시세 갱신 버튼

        const float noteTop{ bounds.m_top + PageLayout::CARD_HEADER_HEIGHT };  // 안내 위쪽
        const float noteBottom{ noteTop + GetTextHeight(m_efficiencyNote, right - left, NOTE_MIN_HEIGHT) };  // 안내 아래쪽
        m_efficiencyNote.SetBounds(Core::RectF{ left, noteTop, right, noteBottom });  // 안내 글자
        const Core::RectF gridBounds{ GetGridBounds(bounds, noteBottom + INNER_GAP) };  // 표 자리
        m_efficiencyGrid.SetBounds(gridBounds);  // 표
        m_rankEmptyBounds = gridBounds;  // 순위가 없으면 같은 자리에 안내
    }

    // 보석 카드: 요약 / 기량 (계산 제외) / 표
    void CombatSimulatorView::PlaceGemCard(const Core::RectF& bounds)
    {
        m_gemPanel.m_bounds = bounds;  // 카드 영역 기록
        const float left{ bounds.m_left + PageLayout::CARD_PADDING };  // 안쪽 왼쪽
        const float right{ std::max(left, bounds.m_right - PageLayout::CARD_PADDING) };  // 안쪽 오른쪽
        float top{ bounds.m_top + PageLayout::CARD_HEADER_HEIGHT };  // 줄 위쪽 위치
        const float summaryBottom{ top + GetTextHeight(m_gemLabel, right - left, SUMMARY_MIN_HEIGHT) };  // 요약 아래쪽
        m_gemLabel.SetBounds(Core::RectF{ left, top, right, summaryBottom });  // 보석 요약
        top = summaryBottom + INNER_GAP;  // 다음 줄로 이동
        const float boxLeft{ std::max(left, right - QUALITY_BOX_WIDTH) };  // 기량 칸 왼쪽
        m_qualityLabel.SetBounds(Core::RectF{ left, top, std::max(left, boxLeft - LABEL_GAP), top + Theme::CONTROL_HEIGHT });  // 기량 안내 (가장 긴 글자 183 → 카드 300에서 194)
        m_qualityBox.SetBounds(Core::RectF{ boxLeft, top, right, top + Theme::CONTROL_HEIGHT });  // 기량 칸
        m_gemGrid.SetBounds(GetGridBounds(bounds, top + Theme::CONTROL_HEIGHT + INNER_GAP));  // 보석 표
    }

    void CombatSimulatorView::PlaceGearCard(const Core::RectF& bounds)   // 장비 카드와 표 놓기
    {
        m_gearPanel.m_bounds = bounds;  // 카드 영역 기록
        const float left{ bounds.m_left + PageLayout::CARD_PADDING };  // 안쪽 왼쪽
        const float right{ std::max(left, bounds.m_right - PageLayout::CARD_PADDING) };  // 안쪽 오른쪽
        const float top{ bounds.m_top + PageLayout::CARD_HEADER_HEIGHT };  // 등급 선택 줄 위쪽
        const float boxRight{ std::min(right, left + GEAR_GRADE_BOX_WIDTH) };  // 선택 상자 오른쪽
        m_gearGradeBox.SetBounds(Core::RectF{ left, top, boxRight, top + Theme::CONTROL_HEIGHT });  // 등급 선택 상자 (펼친 목록이 표 위에 덮임)
        m_gearGradeHint.SetBounds(Core::RectF{ std::min(right, boxRight + INNER_GAP), top, right, top + Theme::CONTROL_HEIGHT });  // 옆 안내 (두 줄까지)
        m_gearGrid.SetBounds(GetGridBounds(bounds, top + Theme::CONTROL_HEIGHT + INNER_GAP));  // 장비 표
    }

    // 목록형 카드: (고치는 카드) 선택 상자 / 선택한 행 안내 / 표, (읽기 전용 카드) 표만
    void CombatSimulatorView::PlaceListCard(ListCard& card, const Core::RectF& bounds)
    {
        card.m_panel.m_bounds = bounds;  // 카드 영역 기록
        float top{ bounds.m_top + PageLayout::CARD_HEADER_HEIGHT };  // 줄 위쪽 위치
        if (!card.m_isReadOnly)  // 고치는 카드면
        {
            const float left{ bounds.m_left + PageLayout::CARD_PADDING };  // 안쪽 왼쪽
            const float right{ std::max(left, bounds.m_right - PageLayout::CARD_PADDING) };  // 안쪽 오른쪽
            card.m_combo->SetBounds(Core::RectF{ left, top, std::min(right, left + CHOICE_BOX_MAX_WIDTH), top + Theme::CONTROL_HEIGHT });  // 선택 상자 (펼친 목록이 표 위에 덮임)
            top += Theme::CONTROL_HEIGHT + INNER_GAP;  // 다음 줄로 이동
            card.m_hint->SetBounds(Core::RectF{ left, top, right, top + HINT_HEIGHT });  // 선택한 행 안내
            top += HINT_HEIGHT + INNER_GAP;  // 다음 줄로 이동
        }
        card.m_grid->SetBounds(GetGridBounds(bounds, top));  // 표
    }

    // 히어로 = 예상 전투력, KPI = 실제 전투력 · 증감 · 아이템 레벨 · 순위 1위의 1%당 골드
    void CombatSimulatorView::RenderHero(Core::Renderer& renderer) const
    {
        const Core::Color& changeColor{ m_result.m_isUp ? Theme::UP_TEXT_COLOR : (m_result.m_isDown ? Theme::DOWN_TEXT_COLOR : Theme::MUTED_TEXT_COLOR) };  // 오르면 상승색, 내리면 하락색
        const bool hasTop{ !m_efficiencyRows.empty() };  // 순위가 있는지
        const PageLayout::HeroCard hero{ m_result.m_predictedLabel.empty() ? std::wstring{ HERO_LABEL } : m_result.m_predictedLabel, m_result.m_predictedPower, m_result.m_heroSub,  // 이름 · 값 · 설명
            m_result.m_hasResult ? Theme::HIGHLIGHT_TEXT_COLOR : Theme::MUTED_TEXT_COLOR };  // 조회 전이면 흐린 색
        const std::array<PageLayout::KpiItem, 4> items{ {  // 보조 숫자 네 칸
            { std::wstring{ KPI_CURRENT_LABEL }, m_result.m_currentPower, std::wstring{} },  // 실제 전투력
            { std::wstring{ KPI_CHANGE_LABEL }, m_result.m_change, m_result.m_changeSub, changeColor },  // 증감
            { std::wstring{ KPI_ITEM_LEVEL_LABEL }, m_result.m_itemLevel, std::wstring{} },  // 아이템 레벨
            { std::wstring{ KPI_TOP_LABEL }, hasTop ? m_efficiencyRows.front().m_goldPerPercent : std::wstring{ NO_VALUE_TEXT }, hasTop ? m_efficiencyRows.front().m_kpiName : std::wstring{} } } };  // 순위 1위
        PageLayout::DrawHeroBand(renderer, m_heroBounds, hero, items);  // 띠 그리기
    }

    // 카드 바탕 · 제목 · 오른쪽 안내, 내용이 없으면 가운데 안내
    void CombatSimulatorView::RenderCards(Core::Renderer& renderer) const
    {
        const auto drawPanel{ [&renderer](const Panel& panel, float rightReserved)  // 카드 하나를 그리는 람다
        {
            PageLayout::DrawCard(renderer, panel.m_bounds);  // 바탕
            return PageLayout::DrawCardTitle(renderer, panel.m_bounds, panel.m_title, panel.m_hint, rightReserved);  // 제목 → 본문 영역
        } };

        static_cast<void>(drawPanel(m_rankPanel, PRICE_BUTTON_WIDTH + INNER_GAP));  // 순위 카드 (버튼 자리를 비움)
        if (m_efficiencyRows.empty()) PageLayout::DrawEmptyState(renderer, m_rankEmptyBounds, m_efficiencyEmptyTitle, m_efficiencyEmptyHint);  // 순위 없음: 제목 + 해결 방법
        static_cast<void>(drawPanel(m_gemPanel, 0.0f));  // 보석 · 기량 카드
        static_cast<void>(drawPanel(m_gearPanel, 0.0f));  // 장비 카드
        for (const ListCard& card : m_cards)  // 목록형 카드마다
        {
            const Core::RectF body{ drawPanel(card.m_panel, 0.0f) };  // 카드
            if (!card.m_emptyText.empty()) PageLayout::DrawCardMessage(renderer, body, card.m_emptyText);  // 표 대신 안내
        }
    }
}
