module LostArkMultiTool.Views.MarketAlarmCard;

import std;                                     // std::function · std::vector
import LostArkMultiTool.Core.Platform;          // 입력칸이 쓰는 운영체제 기능
import LostArkMultiTool.Core.Renderer;          // Core::Renderer · Core::RectF
import LostArkMultiTool.Views.FinderAlarm;      // 알림 표 모양 · 글자
import LostArkMultiTool.Views.PageLayout;       // 카드 배치 · 그리기
import LostArkMultiTool.Views.UI.Button;        // 추가/변경 · 삭제
import LostArkMultiTool.Views.UI.ComboBox;      // 품목 고르기
import LostArkMultiTool.Views.UI.ControlHost;   // 부품 추가
import LostArkMultiTool.Views.UI.Grid;          // 알림 표
import LostArkMultiTool.Views.UI.TextBox;       // 목표가

namespace LostArkMultiTool::Views
{
    namespace
    {
        // ===== 글자 (보석 탭과 다른 것만) =====
        constexpr std::wstring_view NAME_HEADER{ L"품목" };                        // 알림 표 첫 열 머리글
        constexpr std::wstring_view RIGHT_TEXT{ L"시세 갱신 때마다 확인" };        // 카드 제목 오른쪽 (이 탭들은 감시 갱신이 따로 없음)
        constexpr std::wstring_view RANGE_FOOTER_TEXT{ L"범위 밖 = 지금 조회 결과에 없는 품목" };   // 표 아래 안내 (범위 밖 알림이 있을 때)
        constexpr std::wstring_view ALARM_EMPTY_TEXT{ L"걸어 둔 알림이 없어요.\n품목과 목표가를 고르고 [추가/변경]을 누르세요." };   // 알림이 하나도 없을 때

        // ===== 배치 (DIP) =====
        constexpr float CONTROL_GAP{ 8.0f };            // 부품 사이
        constexpr float ADD_BUTTON_WIDTH{ 90.0f };      // "추가/변경" 62 + 여백 28
        constexpr float REMOVE_BUTTON_WIDTH{ 60.0f };   // "삭제" 28 + 여백 32
        constexpr float INPUT_HEIGHT{ PageLayout::CONTROL_HEIGHT + CONTROL_GAP + PageLayout::CONTROL_HEIGHT + CONTROL_GAP };   // 입력 두 줄 (보석 카드와 같은 높이)
        constexpr float ANY_HEIGHT{ 0.0f };             // 화면 높이와 상관없이 8행까지 다 보임 (그 이상은 표 안에서 스크롤)
    }

    MarketAlarmCard::MarketAlarmCard(UI::ControlHost& host, Core::Platform& platform)   // 부품 추가
        : m_choiceBox{ host.Emplace<UI::ComboBox>() }   // 품목
        , m_targetBox{ host.Emplace<UI::TextBox>(platform, std::wstring{ FinderAlarm::TARGET_PLACEHOLDER }) }   // 목표가
        , m_addButton{ host.Emplace<UI::Button>(std::wstring{ FinderAlarm::ADD_TEXT }, UI::ButtonStyle::BUTTON_SECONDARY, nullptr) }         // [추가/변경]
        , m_removeButton{ host.Emplace<UI::Button>(std::wstring{ FinderAlarm::REMOVE_TEXT }, UI::ButtonStyle::BUTTON_SECONDARY, nullptr) }   // [삭제]
        , m_grid{ host.Emplace<UI::Grid>(platform, FinderAlarm::MakeColumns(NAME_HEADER, NAME_COLUMN_WIDTH), 0) }   // 알림 표
    {
        const auto notifyAdd{ [this]   // 버튼 · Enter 공통
        {
            if (const auto onAdd{ m_onAdd }) onAdd();   // 복사본으로 호출 (알림 중에 연결이 바뀌어도 안전)
        } };
        FinderAlarm::SetupTargetBox(m_targetBox, notifyAdd);   // 숫자 칸 + Enter
        m_addButton.SetOnClick(notifyAdd);                     // [추가/변경]
        m_removeButton.SetOnClick([this]                       // [삭제]
        {
            if (const auto onRemove{ m_onRemove }) onRemove();   // 매니저가 확인을 받고 지움
        });
        FinderAlarm::SetupGrid(m_grid, [this](std::size_t alarmIndex)   // 목록에서 고름
        {
            if (const auto onSelected{ m_onSelected }) onSelected(alarmIndex);   // 매니저가 입력칸 · 표를 맞춤
        });
    }

    void MarketAlarmCard::SetOnAdd(std::function<void()> onAdd)   // 추가 · 변경 알림 연결
    {
        m_onAdd = std::move(onAdd);   // 받을 곳
    }

    void MarketAlarmCard::SetOnRemove(std::function<void()> onRemove)   // 삭제 알림 연결
    {
        m_onRemove = std::move(onRemove);   // 받을 곳
    }

    void MarketAlarmCard::SetOnAlarmSelected(std::function<void(std::size_t alarmIndex)> onSelected)   // 선택 알림 연결
    {
        m_onSelected = std::move(onSelected);   // 받을 곳
    }

    void MarketAlarmCard::SetChoices(std::vector<std::wstring> names, std::optional<std::size_t> selectedIndex)   // 품목 목록 바꾸기
    {
        m_choiceBox.SetItems(std::move(names));         // 새 목록 (선택이 풀림)
        m_choiceBox.SetSelectedIndex(selectedIndex);    // 고르던 품목 되살리기
    }

    void MarketAlarmCard::SelectChoice(std::optional<std::size_t> index)   // 품목 고르기
    {
        m_choiceBox.SetSelectedIndex(index);   // 범위를 벗어나면 선택 없음
    }

    std::optional<std::size_t> MarketAlarmCard::GetChoice() const noexcept   // 고른 품목
    {
        return m_choiceBox.GetSelectedIndex();   // 목록이 비었으면 nullopt
    }

    std::int64_t MarketAlarmCard::GetTargetPrice() const noexcept   // 입력한 목표가
    {
        return FinderAlarm::ReadTargetPrice(m_targetBox);   // 보석 탭과 같은 해석
    }

    void MarketAlarmCard::SetTargetPrice(std::int64_t targetPrice)   // 목표가 채우기
    {
        FinderAlarm::WriteTargetPrice(m_targetBox, targetPrice);   // 콤마 형식
    }

    bool MarketAlarmCard::ShowAlarms(const std::vector<AlarmRow>& rows)   // 알림 목록 다시 채우기
    {
        const bool isResized{ m_alarmCount != rows.size() };   // 카드 높이가 바뀌는지
        m_alarmCount = rows.size();                            // 높이 계산 · 빈 안내에 씀
        m_hasOutOfRange = FinderAlarm::HasOutOfRange(rows);    // 표 아래 줄 문구 선택용
        FinderAlarm::FillGrid(m_grid, rows);                   // 표
        return isResized;                                      // 화면이 다시 배치할지
    }

    void MarketAlarmCard::SelectAlarm(std::optional<std::size_t> alarmIndex)   // 알림 선택
    {
        m_grid.SelectRow(alarmIndex);   // 없으면 선택 해제
    }

    float MarketAlarmCard::GetHeight() const noexcept   // 카드 높이
    {
        return PageLayout::FitTableCardHeight(m_alarmCount, ANY_HEIGHT) + INPUT_HEIGHT;   // 표 카드 + 입력 두 줄
    }

    void MarketAlarmCard::Place(const Core::RectF& card)   // 카드 안 부품 놓기
    {
        m_bounds = card;   // 카드 바탕을 그릴 자리
        const float left{ card.m_left + PageLayout::CARD_PADDING };                      // 안쪽 왼쪽
        const float right{ std::max(left, card.m_right - PageLayout::CARD_PADDING) };    // 안쪽 오른쪽
        Core::RectF inputs{ left, card.m_top + PageLayout::CARD_HEADER_HEIGHT, right, card.m_bottom };   // 제목 아래
        m_choiceBox.SetBounds(PageLayout::TakeTop(inputs, PageLayout::CONTROL_HEIGHT, CONTROL_GAP));      // 첫 줄 = 품목

        const Core::RectF row{ PageLayout::TakeTop(inputs, PageLayout::CONTROL_HEIGHT, CONTROL_GAP) };    // 둘째 줄
        const float removeLeft{ std::max(left, right - REMOVE_BUTTON_WIDTH) };                            // [삭제] 왼쪽
        const float addRight{ std::max(left, removeLeft - CONTROL_GAP) };                                 // [추가/변경] 오른쪽
        const float addLeft{ std::max(left, addRight - ADD_BUTTON_WIDTH) };                               // [추가/변경] 왼쪽
        m_targetBox.SetBounds(Core::RectF{ left, row.m_top, std::max(left, addLeft - CONTROL_GAP), row.m_bottom });   // 나머지 너비 = 목표가
        m_addButton.SetBounds(Core::RectF{ addLeft, row.m_top, addRight, row.m_bottom });                 // [추가/변경]
        m_removeButton.SetBounds(Core::RectF{ removeLeft, row.m_top, right, row.m_bottom });              // [삭제]

        m_table = PageLayout::LayoutTableCard(Core::RectF{ card.m_left, card.m_top + INPUT_HEIGHT, card.m_right, card.m_bottom }, m_alarmCount == 0);   // 입력 두 줄만큼 내린 표
        m_grid.SetBounds(m_table.m_gridBounds);   // 표 부품 자리
    }

    const Core::RectF& MarketAlarmCard::GetBounds() const noexcept   // 놓은 자리
    {
        return m_bounds;   // 화면 높이 계산에 씀
    }

    void MarketAlarmCard::Render(Core::Renderer& renderer) const   // 카드 바탕 · 글자
    {
        PageLayout::DrawCard(renderer, m_bounds);   // 바탕
        static_cast<void>(PageLayout::DrawCardTitle(renderer, m_bounds, FinderAlarm::CARD_TITLE, RIGHT_TEXT));   // 제목 + 언제 확인하는지
        PageLayout::DrawTableFooter(renderer, m_table.m_footerBounds, m_hasOutOfRange ? RANGE_FOOTER_TEXT : FinderAlarm::FOOTER_TEXT, {});   // 범위 밖 알림이 있으면 그 뜻을 먼저
        if (m_alarmCount == 0) PageLayout::DrawCardMessage(renderer, m_table.m_emptyBounds, ALARM_EMPTY_TEXT);   // 알림을 거는 방법
    }
}
