export module LostArkMultiTool.Views.FinderAlarm;

import std;                                     // std::vector · std::optional
import LostArkMultiTool.Views.PageLayout;       // 카드 테두리와 표 사이
import LostArkMultiTool.Views.UI.Grid;          // 알림 표
import LostArkMultiTool.Views.UI.TextBox;       // 목표가 입력칸

// 목표가 알림 목록의 행 · 상태 · 표 모양 (보석 · 유각 · 젬 · 강화책 공통, 보석 화면에서 옮김)
export namespace LostArkMultiTool::Views
{
    // 알림 목록 한 행의 상태 (위에서부터 순서대로 판정)
    enum class AlarmState
    {
        ALARM_OUT_OF_RANGE,   // 조회 범위 밖
        ALARM_NOT_CHECKED,    // 이번 실행에서 아직 확인 전
        ALARM_REACHED,        // 목표가 도달
        ALARM_WAITING         // 대기
    };

    // 알림 목록 한 행
    struct AlarmRow
    {
        std::wstring m_name;                          // "10레벨 겁화"
        std::int64_t m_targetPrice{};                 // 목표가
        std::optional<std::int64_t> m_currentPrice;   // 없으면 "-"
        AlarmState m_state{ AlarmState::ALARM_NOT_CHECKED };   // 상태
    };
}

export namespace LostArkMultiTool::Views::FinderAlarm
{
    // ===== 열 너비 = 가장 긴 글자(맑은 고딕 실측, DIP) + 칸 좌우 여백 20 =====
    inline constexpr float TARGET_COLUMN_WIDTH{ 89.0f };      // "99,999,999" 68 + 20
    inline constexpr float CURRENT_COLUMN_WIDTH{ 91.0f };     // 머리글 "현재 최저가" 70 + 20
    inline constexpr float STATE_COLUMN_WIDTH{ 73.0f };       // "✔ 도달" 52.1 + 20 ("확인 전" · "범위 밖"은 47)

    // 이름 열 너비 → 알림 표 글자가 잘리지 않는 카드 너비
    [[nodiscard]] constexpr float GetCardMinWidth(float nameWidth) noexcept
    {
        return nameWidth + TARGET_COLUMN_WIDTH + CURRENT_COLUMN_WIDTH + STATE_COLUMN_WIDTH + PageLayout::GRID_CARD_INSET + PageLayout::GRID_CARD_INSET;   // 열 너비 합 + 좌우 여백
    }

    // ===== 카드 글자 =====
    inline constexpr std::wstring_view CARD_TITLE{ L"목표가 알림" };             // 카드 제목
    inline constexpr std::wstring_view FOOTER_TEXT{ L"목표가 이하가 되면 트레이 알림으로 알려요" };   // 표 아래 안내 (평소)
    inline constexpr std::wstring_view TARGET_PLACEHOLDER{ L"목표가 (골드)" };   // 목표가 칸 안내 글자
    inline constexpr std::wstring_view ADD_TEXT{ L"추가/변경" };                 // 추가 · 변경 버튼
    inline constexpr std::wstring_view REMOVE_TEXT{ L"삭제" };                   // 삭제 버튼

    // ===== 알림 표 =====
    [[nodiscard]] std::vector<UI::GridColumn> MakeColumns(std::wstring_view nameHeader, float nameWidth);   // 이름 · 목표가 · 현재 최저가 · 상태
    void SetupGrid(UI::Grid& grid, std::function<void(std::size_t alarmIndex)> onSelected);                 // 행 단위 선택 + 고른 행 알림
    void FillGrid(UI::Grid& grid, const std::vector<AlarmRow>& rows);                                       // 행 다시 채우기 (도달 = 초록, 범위 밖 = 흐림)
    [[nodiscard]] bool HasOutOfRange(const std::vector<AlarmRow>& rows) noexcept;                           // "범위 밖" 알림이 있는지

    // ===== 목표가 입력칸 =====
    void SetupTargetBox(UI::TextBox& box, std::function<void()> onSubmit);      // 숫자 · 콤마만, Enter = 추가/변경
    [[nodiscard]] std::int64_t ReadTargetPrice(const UI::TextBox& box) noexcept;   // 비었거나 읽을 수 없으면 0 (최대값으로 제한)
    void WriteTargetPrice(UI::TextBox& box, std::int64_t targetPrice);          // 콤마 형식으로 채움 (0 ~ 최대값)
}
