export module LostArkMultiTool.Views.MarketAlarmCard;

import std;                                     // std::function · std::vector
import LostArkMultiTool.Core.Platform;          // 입력칸이 쓰는 운영체제 기능
import LostArkMultiTool.Core.Renderer;          // Core::Renderer · Core::RectF
import LostArkMultiTool.Views.FinderAlarm;      // 알림 한 행 · 열 너비
import LostArkMultiTool.Views.PageLayout;       // 표 카드 자리
import LostArkMultiTool.Views.UI.Button;        // 추가/변경 · 삭제
import LostArkMultiTool.Views.UI.ComboBox;      // 품목 고르기
import LostArkMultiTool.Views.UI.ControlHost;   // 부품 추가
import LostArkMultiTool.Views.UI.Grid;          // 알림 표
import LostArkMultiTool.Views.UI.TextBox;       // 목표가

export namespace LostArkMultiTool::Views
{
    // 유각 · 젬 · 강화책 탭이 함께 쓰는 목표가 알림 카드 (컴포넌트)
    // 위에서부터: 제목 → [품목] → [목표가][추가/변경][삭제] → 알림 표 → 안내 줄 (긴 품목 이름이 잘리지 않게 품목이 한 줄을 모두 씀)
    // 부품은 화면의 부품 묶음이 소유하고 그리기 · 입력도 화면이 넘김 → 이 카드는 배치 · 값 · 카드 바탕만 맡음
    class MarketAlarmCard
    {
    public:
        // 알림 표 이름 열: "위대한 불씨 (귀속)" 117 + 칸 여백 20 (젬 "혼돈의 젬 : 왜곡" 102, 각인서는 앞뒷말을 뺀 이름 94)
        static constexpr float NAME_COLUMN_WIDTH{ 137.0f };
        static constexpr float MIN_WIDTH{ FinderAlarm::GetCardMinWidth(NAME_COLUMN_WIDTH) };   // 글자가 잘리지 않는 카드 너비 (406)

        MarketAlarmCard(UI::ControlHost& host, Core::Platform& platform);   // 부품을 host에 추가 (추가한 자리가 Tab 순서)
        MarketAlarmCard(const MarketAlarmCard&) = delete;                   // 부품 참조를 들고 있어 복사 금지
        MarketAlarmCard& operator=(const MarketAlarmCard&) = delete;        // 대입도 금지

        // ===== 사용자 동작 알림 (매니저 바탕이 연결) =====
        void SetOnAdd(std::function<void()> onAdd);                                     // [추가/변경] · 목표가 칸 Enter
        void SetOnRemove(std::function<void()> onRemove);                               // [삭제]
        void SetOnAlarmSelected(std::function<void(std::size_t alarmIndex)> onSelected);   // 목록에서 알림을 고름

        // ===== 입력칸 =====
        void SetChoices(std::vector<std::wstring> names, std::optional<std::size_t> selectedIndex);   // 고를 수 있는 품목 (알림 없음)
        void SelectChoice(std::optional<std::size_t> index);                       // 코드에서 바꿈 (알림 없음)
        [[nodiscard]] std::optional<std::size_t> GetChoice() const noexcept;       // 고른 품목 번호
        [[nodiscard]] std::int64_t GetTargetPrice() const noexcept;                // 비었거나 읽을 수 없으면 0
        void SetTargetPrice(std::int64_t targetPrice);                             // 콤마 형식으로 채움

        // ===== 알림 목록 =====
        [[nodiscard]] bool ShowAlarms(const std::vector<AlarmRow>& rows);          // 다시 채우기 (행 수가 바뀌어 카드 높이가 달라지면 true)
        void SelectAlarm(std::optional<std::size_t> alarmIndex);                   // 코드에서 바꿈 (알림 없음)

        // ===== 배치 · 그리기 =====
        [[nodiscard]] float GetHeight() const noexcept;              // 알림 수에 맞춘 카드 높이
        void Place(const Core::RectF& card);                         // 카드 안 부품 놓기
        [[nodiscard]] const Core::RectF& GetBounds() const noexcept; // 마지막으로 놓은 자리
        void Render(Core::Renderer& renderer) const;                 // 카드 바탕 · 제목 · 안내 (부품보다 먼저 그림)

    private:
        // 부품은 화면의 m_host가 소유 (추가 순서 = Tab 이동 순서)
        UI::ComboBox& m_choiceBox;      // 품목
        UI::TextBox& m_targetBox;       // 목표가
        UI::Button& m_addButton;        // [추가/변경]
        UI::Button& m_removeButton;     // [삭제]
        UI::Grid& m_grid;               // 알림 표

        Core::RectF m_bounds;                // 카드 전체
        PageLayout::TableCard m_table;       // 카드 안의 알림 표 (입력 두 줄 아래부터)
        std::size_t m_alarmCount{};          // 알림 표 행 수
        bool m_hasOutOfRange{};              // "범위 밖" 알림이 있는지 (표 아래에 뜻을 풀어 씀)

        std::function<void()> m_onAdd;                   // 추가 · 변경 알림
        std::function<void()> m_onRemove;                // 삭제 알림
        std::function<void(std::size_t)> m_onSelected;   // 목록 선택 알림
    };
}
