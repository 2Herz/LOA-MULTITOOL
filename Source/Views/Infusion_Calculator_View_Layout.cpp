module LostArkMultiTool.Views.InfusionCalculatorView;  // 마력 주입 계산기 화면 모듈 구현 파일

// 마력 주입 계산기 화면 중 배치 · 그리기: 입력 줄 · 목표 칸 · 표 카드 놓기 · 히어로 띠 · 카드 바탕

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.Renderer;  // 렌더러 모듈 가져오기
import LostArkMultiTool.Views.FinderViewBase;   // 부품 묶음 · 프레임 전달 · 세로 스크롤 공통 바탕
import LostArkMultiTool.Views.PageLayout;   // 입력 줄 · 히어로 띠 · 카드 (공통 화면 틀)
import LostArkMultiTool.Views.Theme;        // 색 · 글꼴 크기
import LostArkMultiTool.Views.UI.Button;       // 버튼 부품
import LostArkMultiTool.Views.UI.CheckBox;     // 체크 상자 부품
import LostArkMultiTool.Views.UI.ComboBox;     // 목록 고르기 부품
import LostArkMultiTool.Views.UI.Control;      // 부품 기반 (배치)
import LostArkMultiTool.Views.UI.ControlHost;  // 부품 호스트
import LostArkMultiTool.Views.UI.Grid;         // 표 부품
import LostArkMultiTool.Views.UI.Label;        // 글자 부품
import LostArkMultiTool.Views.UI.TextBox;      // 입력 칸 부품
import LostArkMultiTool.Views.ViewCommon;   // 카드 너비 (화면 공용)

namespace LostArkMultiTool::Views  // 화면 네임스페이스 시작
{
    using namespace InfusionCalculatorViewParts;   // 두 구현 파일이 함께 쓰는 모듈 내부 상수 · 함수 (.ixx에 선언)

    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        using ViewCommon::GetCardWidth;   // 열 너비 합 → 글자가 잘리지 않는 카드 너비

        // ===== 입력칸 위 이름 =====
        enum class InfusionField : std::size_t   // 이름이 붙는 입력칸 (m_fieldLabelBounds 칸 번호)
        {
            FIELD_NAME,              // 캐릭터
            FIELD_GROUP,             // 부위 종류
            FIELD_PART,              // 부위 수
            FIELD_CURRENT,           // 현재 위상
            FIELD_EXP,               // 현재 경험치
            FIELD_TARGET,            // 목표 위상
            FIELD_KIND,              // 노릴 옵션
            FIELD_GRADE,             // 최소 등급
            FIELD_LINE,              // 줄 수
            FIELD_OWNED_RELIC,       // 보유 보구 제어기
            FIELD_OWNED_ACCESSORY,   // 보유 장신구 제어기
            FIELD_PHASE_TRANSMUTE,   // 위상만 올릴 때 변성
            FIELD_COUNT              // 이름 개수 (끝 표식)
        };
        constexpr std::array<std::wstring_view, static_cast<std::size_t>(InfusionField::FIELD_COUNT)> FIELD_TEXTS{   // 입력칸 위 이름 목록
            L"캐릭터", L"부위", L"부위 수", L"현재 위상", L"경험치", L"목표 위상", L"노릴 옵션", L"최소 등급", L"줄 수", L"보유 제어기 · 보구", L"보유 제어기 · 장신구", L"위상만 올릴 때 변성" };   // 이름 글자 (InfusionField 순서)

        // ===== 히어로 · KPI =====
        constexpr std::array<std::wstring_view, INFUSION_STAT_COUNT> STAT_LABELS{
            L"위상까지 (부위당)", L"옵션 성공 확률", L"옵션 평균 주입", L"총 골드", L"마력 제어기" };   // 기본 이름 (골드 · 제어기는 매니저가 부위 수를 붙여 바꿈)
        constexpr std::array<InfusionStat, INFUSION_STAT_COUNT - 1> KPI_ORDER{   // 히어로 띠 오른쪽 KPI 순서 (골드는 히어로)
            InfusionStat::STAT_PHASE, InfusionStat::STAT_CHANCE, InfusionStat::STAT_INFUSION, InfusionStat::STAT_CONTROLLER };   // 위상 · 확률 · 주입 · 제어기
        constexpr std::wstring_view NO_VALUE_TEXT{ L"-" };   // 값 없음

        // ===== 표 =====
        constexpr std::size_t COST_MANUAL_VALUE_COUNT{ 2 };   // 수동 값 열 수 (부위당 · 합계)

        // ===== 배치 (DIP) =====
        constexpr float NAME_BOX_WIDTH{ 200.0f };           // 캐릭터 이름 칸 (12자 169 + 안쪽 여백 24)
        constexpr float LOOKUP_BUTTON_WIDTH{ 96.0f };       // 조회 버튼 ("조회 중..." 58)
        constexpr float CHARACTER_MODE_WIDTH{ 200.0f };     // 캐릭터 기준 체크 (상자 26 + 글자 169)
        constexpr float SUPPORTER_WIDTH{ 146.0f };          // 서포터 체크 (26 + 116)
        constexpr float GROUP_BOX_WIDTH{ 276.0f };          // 부위 종류 목록 ("장신구 (목걸이 · 귀걸이 · 반지 · 팔찌)" 234 + 여백 · 화살표 40)
        constexpr float PART_BOX_WIDTH{ 64.0f };            // 부위 수 칸
        constexpr float PHASE_BOX_WIDTH{ 72.0f };           // 위상 칸 (이름 "현재 위상" 57)
        constexpr float EXP_BOX_WIDTH{ 84.0f };             // 경험치 칸 ("18999" 39 + 24)
        constexpr float GRADE_BOX_WIDTH{ 192.0f };          // 최소 등급 목록 ("최하급 이상 (모든 등급)" 149 + 40)
        constexpr float LINE_BOX_WIDTH{ 100.0f };           // 줄 수 목록 ("2줄 이상" 55 + 40)
        constexpr float TRANSMUTE_WIDTH{ 160.0f };          // 변성 체크 (26 + 129)
        constexpr float PHASE_TRANSMUTE_WIDTH{ 126.0f };    // 위상용 변성 목록 (이름 "위상만 올릴 때 변성" 약 115)
        constexpr float OWNED_RELIC_WIDTH{ 112.0f };        // 보유 보구 제어기 칸 (이름 "보유 제어기 · 보구" 108)
        constexpr float OWNED_ACCESSORY_WIDTH{ 126.0f };    // 보유 장신구 제어기 칸 (이름 "보유 제어기 · 장신구" 121)
        constexpr std::array<float, INFUSION_KIND_BOX_COUNT> KIND_BOX_WIDTHS{ 88.0f, 88.0f, 102.0f, 128.0f, 88.0f, 102.0f, 102.0f };   // 옵션 체크 (26 + 글자, 확률표 순서: 스킬 위력 · 스킬 피해 · 기본 공격력 · 힘/민첩/지능 · 최대 마나 · 물리 · 마법 방어력)
        constexpr float SUPPORT_BOX_WIDTH{ 121.0f };        // 서포터 이름 체크 ("스킬 위력 지원" 26 + 94, 넷째 칸까지 넓어도 한 줄 합 838 ≤ 884)
        constexpr float REFRESH_BUTTON_WIDTH{ 96.0f };      // 시세 갱신 버튼 ("시세 갱신" 61)
        constexpr float MESSAGE_GAP{ 6.0f };                // 글자 줄 사이 간격 · 입력 줄과 바로 아래 글자 사이
        constexpr float MESSAGE_MIN_HEIGHT{ 20.0f };        // 글자 한 줄 최소 높이
        constexpr float INNER_GAP{ 8.0f };                  // 카드 안 줄 사이 간격
        constexpr float GRID_HEIGHT_ALLOWANCE{ 2.0f };      // 픽셀 맞춤 때문에 마지막 행이 빠지지 않게 두는 여유
        constexpr float HALF{ 0.5f };                       // 절반
        constexpr float PHASE_CARD_WIDTH{ GetCardWidth(PHASE_WEIGHTS) };                  // 위상 카드 (670)
        constexpr float PART_CARD_WIDTH{ GetCardWidth(PART_WEIGHTS) };                    // 부위 카드 (1050)
        constexpr float PART_WRAPPED_CARD_WIDTH{ GetCardWidth(PART_WRAPPED_WEIGHTS) };    // 부위 카드 최소 (846)
        constexpr float VALUE_CARD_WIDTH{ GetCardWidth(VALUE_WEIGHTS) };                  // 수치 카드 (470)
        constexpr float COST_CARD_WIDTH{ GetCardWidth(std::array{ COST_NAME_WEIGHT, COST_VALUE_WEIGHT * static_cast<float>(COST_MANUAL_VALUE_COUNT) }) };                // 비용 카드 (수동 508)
        constexpr float COST_GROUP_CARD_WIDTH{ GetCardWidth(std::array{ COST_NAME_WEIGHT, COST_GROUP_VALUE_WEIGHT * static_cast<float>(COST_GROUP_VALUE_COUNT) }) };   // 비용 카드 (캐릭터 536)

        // 표의 모든 행이 보이는 카드 높이 (제목 · 표 · 안내 줄)
        [[nodiscard]] float GetCardHeight(const UI::Grid& grid)
        {
            return PageLayout::CARD_HEADER_HEIGHT + grid.GetPreferredHeight() + GRID_HEIGHT_ALLOWANCE + PageLayout::TABLE_FOOTER_HEIGHT;   // 위에서부터 더하기
        }

        // 표 자리: 위쪽 top부터 아래 안내 줄 위까지
        [[nodiscard]] Core::RectF GetGridBounds(const Core::RectF& card, float top) noexcept
        {
            const float left{ card.m_left + PageLayout::GRID_CARD_INSET };   // 표 왼쪽
            return Core::RectF{ left, top, std::max(left, card.m_right - PageLayout::GRID_CARD_INSET), std::max(top, card.m_bottom - PageLayout::TABLE_FOOTER_HEIGHT) };   // 뒤집히지 않게
        }
    }

    void InfusionCalculatorView::Render(Core::Renderer& renderer, const Core::RectF& contentArea)
    {
        m_measureRenderer = &renderer;   // 배치하는 동안 글자 높이를 잴 렌더러
        LayoutPage(contentArea);         // 크기 · 내용이 바뀌었으면 다시 배치
        m_measureRenderer = nullptr;     // 배치가 끝나면 비움

        RenderFieldLabels(renderer);     // 입력칸 위 이름
        RenderHero(renderer);            // 히어로 띠
        RenderPanels(renderer);          // 카드 · 제목 · 안내 줄
        RenderLines(renderer);           // 줄별 기댓값 카드
        RenderCombination(renderer);     // 등급 조합 카드
        m_host.Render(renderer);         // 부품 (펼친 목록은 맨 위)
        RenderScrollThumb(renderer);     // 화면 스크롤 막대 (내용이 창보다 길 때만)
    }

    // 입력 줄 → 히어로 띠 → 줄별 기댓값 → 입력 요약 · 안내 줄 → 표 카드 → 등급 조합
    float InfusionCalculatorView::PlacePage(Core::RectF area, [[maybe_unused]] float viewHeight)
    {
        PlaceInputs(area);   // 입력 줄
        m_heroBounds = PageLayout::TakeTop(area, PageLayout::HERO_BAND_HEIGHT);   // 히어로 띠
        PlaceLines(area);         // 줄별 기댓값
        PlaceMessages(area);      // 입력 요약 · 안내
        const float bodyBottom{ PlaceBody(area) };   // 표 카드
        return PlaceCombination(Core::RectF{ area.m_left, bodyBottom + PageLayout::CARD_GAP, area.m_right, area.m_bottom });   // 그 아래 등급 조합
    }

    // 캐릭터 줄 · 조회 상태 → 목표 입력
    void InfusionCalculatorView::PlaceInputs(Core::RectF& area)
    {
        constexpr std::array<PageLayout::FieldSize, 4> CHARACTER_FIELDS{ { { NAME_BOX_WIDTH, 0.0f }, { LOOKUP_BUTTON_WIDTH, 0.0f }, { CHARACTER_MODE_WIDTH, 0.0f }, { SUPPORTER_WIDTH, 0.0f } } };   // 캐릭터 줄 (합 678)
        const std::vector<PageLayout::FieldLabel> slots{ PageLayout::LayoutFieldRow(area, CHARACTER_FIELDS) };   // 자리 계산
        const std::array<UI::Control*, CHARACTER_FIELDS.size()> controls{ &m_nameBox, &m_lookupButton, &m_characterModeBox, &m_supporterBox };   // 놓는 순서
        for (std::size_t index{}; index < controls.size() && index < slots.size(); ++index) controls[index]->SetBounds(slots[index].m_controlBounds);   // 부품 놓기
        m_fieldLabelBounds[static_cast<std::size_t>(InfusionField::FIELD_NAME)] = slots.front().m_labelBounds;   // "캐릭터"

        // 조회 상태: 캐릭터 줄 바로 아래 전체 너비 (가장 긴 상태 825 → 본문 884에 한 줄, 오류가 더 길면 줄바꿈)
        area.m_top -= PageLayout::CARD_GAP - MESSAGE_GAP;   // 줄 간격을 좁힘
        m_lookupStatusLabel.SetBounds(PageLayout::TakeTop(area, GetTextHeight(m_lookupStatusLabel, area.GetWidth())));   // 조회 상태
        PlaceGoalFields(area);   // 목표 입력
    }

    // 부위 · 위상 목표 / 노릴 옵션 / 등급 · 줄 수 · 변성 · 보유 제어기 (넓으면 첫 줄과 마지막 줄을 한 줄로)
    void InfusionCalculatorView::PlaceGoalFields(Core::RectF& area)
    {
        struct Item   // 놓을 입력칸 하나
        {
            UI::Control* m_control;                  // 부품
            float m_width;                           // 너비
            std::optional<InfusionField> m_field;    // 위에 붙일 이름 (체크 상자는 없음)
        };
        const std::array<Item, 5> goalItems{ { { &m_groupBox, GROUP_BOX_WIDTH, InfusionField::FIELD_GROUP }, { &m_partBox, PART_BOX_WIDTH, InfusionField::FIELD_PART },   // 부위 종류 · 부위 수
            { &m_currentBox, PHASE_BOX_WIDTH, InfusionField::FIELD_CURRENT }, { &m_expBox, EXP_BOX_WIDTH, InfusionField::FIELD_EXP }, { &m_targetBox, PHASE_BOX_WIDTH, InfusionField::FIELD_TARGET } } };   // 목표 줄 (합 616)
        const std::array<Item, 6> optionItems{ { { &m_gradeBox, GRADE_BOX_WIDTH, InfusionField::FIELD_GRADE }, { &m_lineBox, LINE_BOX_WIDTH, InfusionField::FIELD_LINE }, { &m_transmuteBox, TRANSMUTE_WIDTH, std::nullopt },   // 최소 등급 · 줄 수 · 변성
            { &m_phaseTransmuteBox, PHASE_TRANSMUTE_WIDTH, InfusionField::FIELD_PHASE_TRANSMUTE },   // 위상만 올릴 때 변성
            { &m_ownedBox, OWNED_RELIC_WIDTH, InfusionField::FIELD_OWNED_RELIC }, { &m_ownedAccessoryBox, OWNED_ACCESSORY_WIDTH, InfusionField::FIELD_OWNED_ACCESSORY } } };   // 옵션 · 보유 줄 (합 876 ≤ 884)

        const auto placeItems{ [this, &area](std::span<const Item> items)   // 입력칸 묶음을 한 줄로 놓는 람다
        {
            std::vector<PageLayout::FieldSize> sizes;   // 칸 너비
            sizes.reserve(items.size());                // 칸 수만큼
            for (const Item& item : items) sizes.push_back(PageLayout::FieldSize{ item.m_width, 0.0f });   // 고정 너비
            const std::vector<PageLayout::FieldLabel> slots{ PageLayout::LayoutFieldRow(area, sizes) };     // 자리 계산
            for (std::size_t index{}; index < items.size() && index < slots.size(); ++index)   // 칸마다
            {
                items[index].m_control->SetBounds(slots[index].m_controlBounds);   // 부품
                if (items[index].m_field.has_value()) m_fieldLabelBounds[static_cast<std::size_t>(*items[index].m_field)] = slots[index].m_labelBounds;   // 이름 자리
            }
        } };

        float singleRowWidth{ -PageLayout::FIELD_GAP };   // 두 묶음을 한 줄에 놓을 때 너비 (칸 사이 간격은 칸 수보다 하나 적음)
        for (const std::span<const Item> items : { std::span<const Item>{ goalItems }, std::span<const Item>{ optionItems } })   // 묶음마다
        {
            for (const Item& item : items) singleRowWidth += item.m_width + PageLayout::FIELD_GAP;   // 칸 + 간격
        }
        if (singleRowWidth <= area.GetWidth())   // 한 줄에 다 들어감
        {
            std::vector<Item> allItems(goalItems.begin(), goalItems.end());                 // 목표 묶음
            allItems.insert(allItems.end(), optionItems.begin(), optionItems.end());        // + 옵션 · 보유 묶음
            placeItems(allItems);   // 한 줄
            PlaceKindBoxes(area);   // 노릴 옵션
            return;                 // 끝
        }
        placeItems(goalItems);     // 목표 줄
        PlaceKindBoxes(area);      // 노릴 옵션 줄
        placeItems(optionItems);   // 옵션 · 보유 줄
    }

    // 노릴 옵션 체크: 이름 줄 아래 왼쪽부터, 넘치면 다음 줄 (지원 이름 상자는 같은 자리에 겹쳐 두고 하나만 보임)
    void InfusionCalculatorView::PlaceKindBoxes(Core::RectF& area)
    {
        const bool isSupporter{ m_supporterBox.IsChecked() };   // 서포터면 앞 두 상자가 넓음
        const float labelBottom{ area.m_top + PageLayout::FIELD_LABEL_HEIGHT };   // 이름 줄 아래
        m_fieldLabelBounds[static_cast<std::size_t>(InfusionField::FIELD_KIND)] = Core::RectF{ area.m_left, area.m_top, area.m_right, labelBottom };   // "노릴 옵션"
        float left{ area.m_left };     // 다음 상자 왼쪽
        float rowTop{ labelBottom };   // 지금 줄 위
        for (std::size_t index{}; index < INFUSION_KIND_BOX_COUNT; ++index)   // 상자마다
        {
            const float width{ isSupporter && index < INFUSION_SUPPORT_BOX_COUNT ? SUPPORT_BOX_WIDTH : KIND_BOX_WIDTHS[index] };   // 상자 너비
            if (left > area.m_left && left + width > area.m_right)   // 남은 자리에 안 들어가면
            {
                left = area.m_left;                    // 줄 처음
                rowTop += PageLayout::CONTROL_HEIGHT;  // 다음 줄
            }
            const Core::RectF bounds{ left, rowTop, std::min(left + width, area.m_right), rowTop + PageLayout::CONTROL_HEIGHT };   // 상자 자리
            m_kindBoxes[index]->SetBounds(bounds);   // 딜러 이름 상자
            if (index < INFUSION_SUPPORT_BOX_COUNT) m_supportBoxes[index]->SetBounds(bounds);   // 지원 이름 상자도 같은 자리
            left += width + PageLayout::FIELD_GAP;   // 다음 상자
        }
        area.m_top = rowTop + PageLayout::CONTROL_HEIGHT + MESSAGE_GAP;   // 다음 줄 위 (체크 상자는 위아래가 비어 있어 간격을 좁힘)
    }

    // 히어로 아래: 입력 요약 (회색) · 안내 · 경고 (굵게)
    void InfusionCalculatorView::PlaceMessages(Core::RectF& area)
    {
        const float width{ area.GetWidth() };   // 본문 너비
        m_summaryLabel.SetBounds(PageLayout::TakeTop(area, GetTextHeight(m_summaryLabel, width), MESSAGE_GAP));   // 입력 요약
        m_noticeLabel.SetBounds(PageLayout::TakeTop(area, GetTextHeight(m_noticeLabel, width)));                  // 안내 · 경고
    }

    // 여러 줄 글자가 다 들어가는 높이 (빈 글자도 한 줄 자리는 둠 → 글자가 생길 때 화면이 덜 움직임)
    float InfusionCalculatorView::GetTextHeight(const UI::Label& label, float width) const
    {
        if (label.GetText().empty()) return MESSAGE_MIN_HEIGHT;   // 빈 글자
        return std::max(MESSAGE_MIN_HEIGHT, std::ceil(label.MeasureHeight(*m_measureRenderer, width)));   // 줄 수에 맞는 높이
    }

    // 표 카드 (비용이 늘 먼저): 넓으면 비용 | 첫 표 + 수치, 중간이면 비용 | 수치 아래 첫 표, 좁으면 비용 → 첫 표 → 수치 → 아래 끝
    float InfusionCalculatorView::PlaceBody(const Core::RectF& area)
    {
        const float width{ area.GetWidth() };   // 본문 너비
        Panel& mainPanel{ m_isCharacterMode ? m_partPanel : m_phasePanel };   // 첫 표 카드
        UI::Grid& mainGrid{ m_isCharacterMode ? m_partGrid : m_phaseGrid };   // 첫 표
        const float mainWidth{ m_isCharacterMode ? PART_WRAPPED_CARD_WIDTH : PHASE_CARD_WIDTH };   // 첫 표 카드에 필요한 너비
        const float costWidth{ m_isCharacterMode ? COST_GROUP_CARD_WIDTH : COST_CARD_WIDTH };      // 비용 카드에 필요한 너비
        const bool isWide{ width >= costWidth + PageLayout::CARD_GAP + mainWidth };                // 비용 옆에 첫 표가 들어가는지
        const bool isMiddle{ !isWide && width >= costWidth + PageLayout::CARD_GAP + VALUE_CARD_WIDTH };   // 비용 옆에 수치가 들어가는지

        // 비용 | 오른쪽 열 (필요한 너비 비율로 나눔)
        const std::array<float, 2> weights{ costWidth, isWide ? mainWidth : VALUE_CARD_WIDTH };   // 두 열 비율
        const std::vector<Core::RectF> columns{ isWide || isMiddle ? PageLayout::SplitColumns(area, weights.size(), PageLayout::CARD_GAP, weights) : std::vector<Core::RectF>{ area, area } };   // 쌓을 때는 둘 다 전체 너비
        const Core::RectF& costColumn{ columns.front() };   // 비용 열
        const Core::RectF& sideColumn{ columns.back() };    // 오른쪽 열

        const float mainCardWidth{ isWide ? sideColumn.GetWidth() : width };             // 첫 표 카드 너비
        if (m_isCharacterMode) FillPartGrid(mainCardWidth < PART_CARD_WIDTH);            // 3줄이 한 줄에 안 들어가면 세 줄로 (행 높이가 바뀌니 먼저)
        const float mainHeight{ GetCardHeight(mainGrid) };       // 첫 표 카드 높이
        const float valueHeight{ GetCardHeight(m_valueGrid) };   // 수치 카드 높이
        const float costHeight{ GetCardHeight(m_costGrid) + GetTextHeight(m_priceLabel, costColumn.GetWidth() - PageLayout::CARD_PADDING - PageLayout::CARD_PADDING) + INNER_GAP };   // 비용 카드 높이 (시세 줄 포함)
        const float costBottom{ area.m_top + costHeight };       // 비용 카드 아래

        PlaceCostCard(Core::RectF{ costColumn.m_left, area.m_top, costColumn.m_right, costBottom });   // 비용은 늘 왼쪽 위
        if (isWide)   // 비용 | 첫 표 + 수치
        {
            const float mainBottom{ area.m_top + mainHeight };                  // 첫 표 아래
            const float valueTop{ mainBottom + PageLayout::CARD_GAP };          // 수치 위
            PlaceTableCard(mainPanel, mainGrid, Core::RectF{ sideColumn.m_left, area.m_top, sideColumn.m_right, mainBottom });          // 첫 표
            PlaceTableCard(m_valuePanel, m_valueGrid, Core::RectF{ sideColumn.m_left, valueTop, sideColumn.m_right, valueTop + valueHeight });   // 수치
            return std::max(costBottom, valueTop + valueHeight);   // 더 긴 쪽
        }
        if (isMiddle)   // 비용 | 수치, 그 아래 첫 표
        {
            PlaceTableCard(m_valuePanel, m_valueGrid, Core::RectF{ sideColumn.m_left, area.m_top, sideColumn.m_right, area.m_top + valueHeight });   // 수치
            const float mainTop{ std::max(costBottom, area.m_top + valueHeight) + PageLayout::CARD_GAP };   // 첫 표 위
            PlaceTableCard(mainPanel, mainGrid, Core::RectF{ area.m_left, mainTop, area.m_right, mainTop + mainHeight });   // 첫 표
            return mainTop + mainHeight;   // 첫 표 아래
        }
        const float mainTop{ costBottom + PageLayout::CARD_GAP };            // 첫 표 위
        const float valueTop{ mainTop + mainHeight + PageLayout::CARD_GAP };   // 수치 위
        PlaceTableCard(mainPanel, mainGrid, Core::RectF{ area.m_left, mainTop, area.m_right, mainTop + mainHeight });              // 첫 표
        PlaceTableCard(m_valuePanel, m_valueGrid, Core::RectF{ area.m_left, valueTop, area.m_right, valueTop + valueHeight });     // 수치
        return valueTop + valueHeight;   // 수치 아래
    }

    // 비용 카드: 제목 오른쪽 [시세 갱신] / 마력핵 시세 / 표
    void InfusionCalculatorView::PlaceCostCard(const Core::RectF& bounds)
    {
        m_costPanel.m_bounds = bounds;   // 카드 영역 기억
        const float left{ bounds.m_left + PageLayout::CARD_PADDING };                        // 안쪽 왼쪽
        const float right{ std::max(left, bounds.m_right - PageLayout::CARD_PADDING) };      // 안쪽 오른쪽
        const float buttonTop{ bounds.m_top + (PageLayout::CARD_HEADER_HEIGHT - PageLayout::CONTROL_HEIGHT) * HALF };   // 버튼 위 (제목 줄 세로 가운데)
        m_refreshButton.SetBounds(Core::RectF{ right - REFRESH_BUTTON_WIDTH, buttonTop, right, buttonTop + PageLayout::CONTROL_HEIGHT });   // [시세 갱신]
        const float priceTop{ bounds.m_top + PageLayout::CARD_HEADER_HEIGHT };               // 시세 줄 위
        const float priceBottom{ priceTop + GetTextHeight(m_priceLabel, right - left) };     // 시세 줄 아래
        m_priceLabel.SetBounds(Core::RectF{ left, priceTop, right, priceBottom });           // 마력핵 시세
        m_costGrid.SetBounds(GetGridBounds(bounds, priceBottom + INNER_GAP));                // 비용 표
    }

    // 표만 있는 카드
    void InfusionCalculatorView::PlaceTableCard(Panel& panel, UI::Grid& grid, const Core::RectF& bounds) const
    {
        panel.m_bounds = bounds;   // 카드 영역 기억
        grid.SetBounds(GetGridBounds(bounds, bounds.m_top + PageLayout::CARD_HEADER_HEIGHT));   // 제목 아래부터 안내 줄 위까지
    }

    // 입력칸 위 이름
    void InfusionCalculatorView::RenderFieldLabels(Core::Renderer& renderer) const
    {
        static_assert(FIELD_TEXTS.size() == FIELD_LABEL_COUNT, "이름 글자 수 = 이름 자리 수");   // 목록이 어긋나면 컴파일에서 막음
        for (std::size_t index{}; index < FIELD_TEXTS.size(); ++index) PageLayout::DrawFieldLabel(renderer, m_fieldLabelBounds[index], FIELD_TEXTS[index]);   // 이름마다
    }

    // 히어로 = 총 골드, KPI = 위상 · 확률 · 주입 · 제어기 (값이 비어 있으면 "-")
    void InfusionCalculatorView::RenderHero(Core::Renderer& renderer) const
    {
        const auto getLabel{ [this](std::size_t index) { return m_stats[index].m_label.empty() ? std::wstring{ STAT_LABELS[index] } : m_stats[index].m_label; } };   // 이름 (비면 기본 이름)
        const auto getValue{ [this](std::size_t index) { return m_stats[index].m_value.empty() ? std::wstring{ NO_VALUE_TEXT } : m_stats[index].m_value; } };         // 값 (비면 "-")
        constexpr std::size_t GOLD_INDEX{ static_cast<std::size_t>(InfusionStat::STAT_GOLD) };   // 골드 번호
        const PageLayout::HeroCard hero{ getLabel(GOLD_INDEX), getValue(GOLD_INDEX), m_stats[GOLD_INDEX].m_sub,   // 이름 · 값 · 설명
            m_stats[GOLD_INDEX].m_isCaution ? Theme::CAUTION_TEXT_COLOR : Theme::HIGHLIGHT_TEXT_COLOR };   // 총 골드 (시세가 없으면 주의 색)

        std::array<PageLayout::KpiItem, KPI_ORDER.size()> items{};   // KPI 네 칸
        for (std::size_t item{}; item < items.size(); ++item)        // 칸마다
        {
            const std::size_t index{ static_cast<std::size_t>(KPI_ORDER[item]) };   // 숫자 번호
            items[item] = PageLayout::KpiItem{ getLabel(index), getValue(index), m_stats[index].m_sub, m_stats[index].m_isCaution ? Theme::CAUTION_TEXT_COLOR : Theme::MUTED_TEXT_COLOR };   // 이름 · 값 · 설명
        }
        PageLayout::DrawHeroBand(renderer, m_heroBounds, hero, items);   // 띠 그리기
    }

    // 카드: 바탕 · 제목 · 표 아래 안내 줄
    void InfusionCalculatorView::RenderPanels(Core::Renderer& renderer) const
    {
        for (const Panel* panel : { &m_costPanel, m_isCharacterMode ? &m_partPanel : &m_phasePanel, &m_valuePanel })   // 카드마다 (둘째는 모드에 따라)
        {
            PageLayout::DrawCard(renderer, panel->m_bounds);   // 바탕
            static_cast<void>(PageLayout::DrawCardTitle(renderer, panel->m_bounds, panel->m_title, std::wstring_view{}, panel == &m_costPanel ? REFRESH_BUTTON_WIDTH + INNER_GAP : 0.0f));   // 제목 (비용 카드는 버튼 자리를 비움)
            if (panel->m_footer.empty()) continue;   // 안내 줄 없음
            PageLayout::DrawTableFooter(renderer, Core::RectF{ panel->m_bounds.m_left, panel->m_bounds.m_bottom - PageLayout::TABLE_FOOTER_HEIGHT,
                panel->m_bounds.m_right, panel->m_bounds.m_bottom }, panel->m_footer, std::wstring_view{});   // 카드 맨 아래 안내 줄
        }
    }
}
