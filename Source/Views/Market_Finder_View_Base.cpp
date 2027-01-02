module LostArkMultiTool.Views.MarketFinderViewBase;

import std;                                       // std::function · std::wstring
import LostArkMultiTool.Core.Platform;            // 알림 카드 입력칸이 쓰는 운영체제 기능
import LostArkMultiTool.Core.Renderer;            // Core::RectF
import LostArkMultiTool.Views.FinderViewBase;     // 검색기 화면 공통 바탕
import LostArkMultiTool.Views.FinderAlarm;        // 알림 목록 한 행
import LostArkMultiTool.Views.MarketAlarmCard;    // 목표가 알림 카드
import LostArkMultiTool.Views.PageLayout;         // 입력 줄 · 카드 나누기
import LostArkMultiTool.Views.UI.Button;          // [시세 갱신] 버튼
import LostArkMultiTool.Views.UI.CheckBox;        // 자동 갱신 체크 상자
import LostArkMultiTool.Views.UI.ComboBox;        // 분류 · 정렬 목록 상자
import LostArkMultiTool.Views.UI.ControlHost;     // 부품 추가
import LostArkMultiTool.Views.UI.TextBox;         // 검색칸
import LostArkMultiTool.Views.ViewCommon;         // 작업 중 버튼 상태

namespace LostArkMultiTool::Views
{
    namespace
    {
        constexpr std::wstring_view REFRESH_TEXT{ L"시세 갱신" };   // [시세 갱신] 버튼 기본 글자 (4개 화면 공통)

        // ===== 배치 (DIP) =====
        constexpr float CLEAR_BUTTON_WIDTH{ 38.0f };      // ✕ 버튼 (검색칸 오른쪽에 붙임)
        constexpr float CLEAR_BUTTON_GAP{ 6.0f };         // 검색칸 · ✕ 사이
        constexpr std::size_t PAIR_COLUMN_COUNT{ 2 };     // 좁은 창에서 나란히 놓는 카드 수
        constexpr float HALF{ 0.5f };                     // 반쪽

        // 젬 · 강화책 입력 줄 칸 (순서 = FilterField): 최소 너비 · 남는 너비를 나눠 가질 비율
        enum FilterField : std::size_t { FIELD_SEARCH, FIELD_KIND, FIELD_SORT, FIELD_AUTO_REFRESH, FIELD_REFRESH, FIELD_COUNT };
        constexpr std::array<PageLayout::FieldSize, FIELD_COUNT> FILTER_FIELDS{ {   // 칸마다 { 최소 너비, 남는 너비 비율 }
            { 184.0f, 2.0f },   // 검색칸 140 (안내 글자 108 + 여백 24) + 6 + ✕ 38
            { 140.0f, 1.0f },   // 분류 ("위대한 불씨" 75 + 여백 · 화살표 52)
            { 140.0f, 1.0f },   // 정렬 ("가격 높은 순" 80 + 52)
            { 146.0f, 0.0f },   // 5분마다 자동 갱신
            { 104.0f, 0.0f }    // [시세 갱신]
        } };   // 최소 합 762 (간격 4개 포함)
    }

    MarketFinderViewBase::MarketFinderViewBase(std::wstring_view refreshingText)   // 생성 (조회 중에 보일 글자를 받음)
        : m_refreshingText{ refreshingText }   // 조회 중 글자 기억 (상수 문자열을 가리킴)
    {
    }

    MarketFinderViewBase::~MarketFinderViewBase() = default;   // 부품은 m_host가 정리

    void MarketFinderViewBase::SetOnRefresh(std::function<void()> onRefresh)   // [시세 갱신] 알림 받을 곳 연결
    {
        m_onRefresh = std::move(onRefresh);   // [시세 갱신] 알림 받을 곳
    }

    void MarketFinderViewBase::SetOnAutoRefreshChanged(std::function<void(bool isEnabled)> onAutoRefreshChanged)   // 자동 갱신 체크 알림 받을 곳 연결
    {
        m_onAutoRefreshChanged = std::move(onAutoRefreshChanged);   // 자동 갱신 체크 알림 받을 곳
    }

    void MarketFinderViewBase::SetAutoRefreshChecked(bool isChecked) noexcept   // 자동 갱신 체크 상태 바꾸기 (알림 없음)
    {
        if (m_autoRefreshControl) m_autoRefreshControl->SetChecked(isChecked);   // 코드에서 바꿈 (알림 없음)
    }

    bool MarketFinderViewBase::IsAutoRefreshChecked() const noexcept   // 자동 갱신 체크 상태 읽기
    {
        return m_autoRefreshControl && m_autoRefreshControl->IsChecked();   // 체크 상자가 없으면 꺼진 것으로
    }

    // 조회 중에는 버튼을 끄고 글자도 바꿔 알림
    void MarketFinderViewBase::SetRefreshEnabled(bool isEnabled)   // [시세 갱신] 버튼 켜기 · 끄기
    {
        if (!m_refreshControl) return;                                                          // 버튼이 없으면 할 일 없음
        ViewCommon::SetButtonBusy(*m_refreshControl, !isEnabled, m_refreshingText, REFRESH_TEXT);   // 조회 중에는 잠그고 "조회 중" 글자로
    }

    // [시세 갱신] 버튼 추가 (파생 화면의 생성자 초기화 목록에서 Tab 순서에 맞게 호출)
    UI::Button& MarketFinderViewBase::EmplaceRefreshButton()   // [시세 갱신] 버튼 추가
    {
        UI::Button& button{ m_host.Emplace<UI::Button>(std::wstring{ REFRESH_TEXT }, UI::ButtonStyle::BUTTON_PRIMARY, nullptr) };   // 주 버튼 모양
        button.SetOnClick([this]
        {
            if (const auto onRefresh{ m_onRefresh }) onRefresh();   // 복사본으로 호출 (알림 중에 연결이 바뀌어도 안전)
        });
        m_refreshControl = &button;   // 상태 바꾸기용으로 기억
        return button;
    }

    // 자동 갱신 체크 상자 추가 (파생 화면의 생성자 초기화 목록에서 Tab 순서에 맞게 호출)
    UI::CheckBox& MarketFinderViewBase::EmplaceAutoRefreshBox(std::wstring text)   // 자동 갱신 체크 상자 추가
    {
        UI::CheckBox& checkBox{ m_host.Emplace<UI::CheckBox>(std::move(text),
            [this](bool isChecked)
            {
                if (const auto onAutoRefreshChanged{ m_onAutoRefreshChanged }) onAutoRefreshChanged(isChecked);   // 사용자가 바꿨을 때만 알림
            }) };
        m_autoRefreshControl = &checkBox;   // 상태 읽기 · 바꾸기용으로 기억
        return checkBox;
    }

    // 목표가 알림 카드 추가 (파생 화면의 생성자 초기화 목록에서 Tab 순서에 맞게 호출)
    MarketAlarmCard& MarketFinderViewBase::EmplaceAlarmCard(Core::Platform& platform)   // 알림 카드 추가
    {
        m_alarmCard = std::make_unique<MarketAlarmCard>(m_host, platform);   // 부품은 m_host에 들어감
        return *m_alarmCard;   // 파생 화면이 배치 · 그리기에 씀
    }

    MarketAlarmCard* MarketFinderViewBase::GetAlarmCard() const noexcept   // 알림 카드 (없으면 nullptr)
    {
        return m_alarmCard.get();   // 매니저 바탕이 입력칸 · 선택에 씀
    }

    void MarketFinderViewBase::ShowMarketAlarms(const std::vector<AlarmRow>& rows)   // 알림 목록 다시 채우기
    {
        if (m_alarmCard && m_alarmCard->ShowAlarms(rows)) InvalidateLayout();   // 행 수가 바뀌면 카드 높이도 바뀜
    }

    void MarketFinderViewBase::PlaceSearchBox(const Core::RectF& field, UI::TextBox& searchBox, UI::Button& clearButton)   // [검색칸][✕]
    {
        const float clearLeft{ std::max(field.m_left, field.m_right - CLEAR_BUTTON_WIDTH) };   // ✕ 왼쪽
        searchBox.SetBounds(Core::RectF{ field.m_left, field.m_top, std::max(field.m_left, clearLeft - CLEAR_BUTTON_GAP), field.m_bottom });   // ✕ 자리를 뺀 나머지
        clearButton.SetBounds(Core::RectF{ clearLeft, field.m_top, field.m_right, field.m_bottom });   // 칸 오른쪽 끝
    }

    auto MarketFinderViewBase::PlaceFilterRow(Core::RectF& area, const FilterRowControls& controls) -> FilterRowLabels   // 젬 · 강화책 입력 줄
    {
        const std::vector<PageLayout::FieldLabel> slots{ PageLayout::LayoutFieldRow(area, FILTER_FIELDS) };   // 칸 자리 (좁으면 다음 줄로)
        PlaceSearchBox(slots[FIELD_SEARCH].m_controlBounds, controls.m_searchBox, controls.m_clearButton);    // 검색칸 + ✕
        controls.m_kindBox.SetBounds(slots[FIELD_KIND].m_controlBounds);                  // 분류 목록 상자
        controls.m_sortBox.SetBounds(slots[FIELD_SORT].m_controlBounds);                  // 정렬 목록 상자
        controls.m_autoRefreshBox.SetBounds(slots[FIELD_AUTO_REFRESH].m_controlBounds);   // 자동 갱신 체크 상자
        controls.m_refreshButton.SetBounds(slots[FIELD_REFRESH].m_controlBounds);         // [시세 갱신] 버튼
        return FilterRowLabels{ slots[FIELD_SEARCH].m_labelBounds, slots[FIELD_KIND].m_labelBounds, slots[FIELD_SORT].m_labelBounds };   // 이름 자리
    }

    bool MarketFinderViewBase::CanPairCards(const Core::RectF& area) noexcept   // 나란히 놓을 수 있는지
    {
        return (area.GetWidth() - PageLayout::CARD_GAP) * HALF >= MarketAlarmCard::MIN_WIDTH;   // 반쪽 너비가 알림 카드 최소 너비 이상
    }

    std::pair<Core::RectF, Core::RectF> MarketFinderViewBase::PlaceCardPair(Core::RectF& area, float leftHeight, float rightHeight)   // 카드 둘 놓기
    {
        if (!CanPairCards(area))   // 미니 창: 세로로 쌓음
        {
            const Core::RectF first{ PageLayout::TakeTop(area, leftHeight) };     // 먼저 왼쪽 카드
            const Core::RectF second{ PageLayout::TakeTop(area, rightHeight) };   // 그 아래 오른쪽 카드
            return { first, second };   // 위 · 아래
        }

        const std::vector<Core::RectF> halves{ PageLayout::SplitColumns(PageLayout::TakeTop(area, std::max(leftHeight, rightHeight)), PAIR_COLUMN_COUNT, PageLayout::CARD_GAP) };   // 더 높은 쪽에 맞춘 줄을 반으로
        std::pair<Core::RectF, Core::RectF> cards{ halves.front(), halves.back() };   // 왼쪽 · 오른쪽
        cards.first.m_bottom = cards.first.m_top + leftHeight;       // 각자 필요한 높이만
        cards.second.m_bottom = cards.second.m_top + rightHeight;    // 오른쪽도 마찬가지
        return cards;   // 위쪽 줄이 맞음
    }
}
