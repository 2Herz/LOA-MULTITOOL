export module LostArkMultiTool.Views.MarketFinderViewBase;

import std;                                       // std::function · std::wstring
import LostArkMultiTool.Core.Platform;            // 알림 카드 입력칸이 쓰는 운영체제 기능
import LostArkMultiTool.Core.Renderer;            // Core::RectF
import LostArkMultiTool.Views.FinderViewBase;     // 검색기 화면 공통 바탕
import LostArkMultiTool.Views.FinderAlarm;        // 알림 목록 한 행
import LostArkMultiTool.Views.MarketAlarmCard;    // 목표가 알림 카드
import LostArkMultiTool.Views.UI.Button;          // [시세 갱신] 버튼
import LostArkMultiTool.Views.UI.CheckBox;        // 자동 갱신 체크 상자
import LostArkMultiTool.Views.UI.ComboBox;        // 분류 · 정렬 목록 상자
import LostArkMultiTool.Views.UI.TextBox;         // 검색칸

export namespace LostArkMultiTool::Views
{
    // 거래소 시세를 갱신하는 검색기 화면(보석 · 젬 · 유각 · 강화책)의 공통 바탕
    // [시세 갱신] 버튼 · 자동 갱신 체크 상자와 그 알림 연결, 조회 중 버튼 글자 바꾸기를 맡음
    // 부품의 Tab 순서는 화면마다 달라서, 파생 화면이 원하는 순서에 EmplaceRefreshButton / EmplaceAutoRefreshBox를 부름
    class MarketFinderViewBase : public FinderViewBase
    {
    public:
        ~MarketFinderViewBase() override;

        // ===== 사용자 동작 알림 (매니저가 연결) =====
        void SetOnRefresh(std::function<void()> onRefresh);                                         // [시세 갱신]을 누름
        void SetOnAutoRefreshChanged(std::function<void(bool isEnabled)> onAutoRefreshChanged);     // 자동 갱신 체크를 바꿈

        // ===== 갱신 부품 상태 =====
        void SetAutoRefreshChecked(bool isChecked) noexcept;   // 코드에서 바꿈 (알림 없음)
        [[nodiscard]] bool IsAutoRefreshChecked() const noexcept;
        void SetRefreshEnabled(bool isEnabled);                // 조회 중에는 [시세 갱신] 비활성 + "조회 중" 글자
        virtual void SetStatusText(std::wstring text) = 0;     // 마지막 갱신 · 조회 중 글자 (화면마다 표시 위치가 다름)

        // ===== 목표가 알림 카드 (유각 · 젬 · 강화책, 보석은 자기 카드를 씀) =====
        [[nodiscard]] MarketAlarmCard* GetAlarmCard() const noexcept;    // 카드가 없는 화면이면 nullptr
        void ShowMarketAlarms(const std::vector<AlarmRow>& rows);        // 알림 목록 다시 채우기 (카드 높이가 바뀌면 다시 배치)

    protected:
        // [검색][✕] [분류] [정렬] [자동 갱신] [시세 갱신] 줄의 부품 (젬 · 강화책이 같은 모양)
        struct FilterRowControls
        {
            UI::TextBox& m_searchBox;         // 검색칸
            UI::Button& m_clearButton;        // ✕
            UI::ComboBox& m_kindBox;          // 분류
            UI::ComboBox& m_sortBox;          // 정렬
            UI::CheckBox& m_autoRefreshBox;   // 자동 갱신
            UI::Button& m_refreshButton;      // [시세 갱신]
        };

        // 그 줄에서 입력칸 위에 그릴 이름 자리
        struct FilterRowLabels
        {
            Core::RectF m_searchBounds;   // 검색칸 이름
            Core::RectF m_kindBounds;     // "분류"
            Core::RectF m_sortBounds;     // "정렬"
        };

        explicit MarketFinderViewBase(std::wstring_view refreshingText);   // refreshingText = 조회 중 버튼 글자

        [[nodiscard]] UI::Button& EmplaceRefreshButton();                       // [시세 갱신] 버튼을 m_host에 추가 (누르면 SetOnRefresh 알림)
        [[nodiscard]] UI::CheckBox& EmplaceAutoRefreshBox(std::wstring text);   // 자동 갱신 체크 상자를 m_host에 추가 (바꾸면 SetOnAutoRefreshChanged 알림)
        [[nodiscard]] MarketAlarmCard& EmplaceAlarmCard(Core::Platform& platform);   // 목표가 알림 카드의 부품을 m_host에 추가 (추가한 자리가 Tab 순서)

        // ===== 배치 도우미 =====
        static void PlaceSearchBox(const Core::RectF& field, UI::TextBox& searchBox, UI::Button& clearButton);   // 칸 하나에 [검색칸][✕]
        [[nodiscard]] static FilterRowLabels PlaceFilterRow(Core::RectF& area, const FilterRowControls& controls);   // 입력 줄 한 줄 (쓴 만큼 area가 줄어듦)
        [[nodiscard]] static bool CanPairCards(const Core::RectF& area) noexcept;   // 반으로 나눠도 알림 카드 글자가 다 들어가는지
        // 좁은 창: 카드 둘을 반씩 나란히 (반쪽이 모자라면 왼쪽 카드 → 오른쪽 카드 순서로 쌓음)
        [[nodiscard]] static std::pair<Core::RectF, Core::RectF> PlaceCardPair(Core::RectF& area, float leftHeight, float rightHeight);

    private:
        std::wstring_view m_refreshingText;   // 조회 중 버튼 글자 (화면마다 "…" / "..." 차이가 있어 그대로 받음)
        UI::Button* m_refreshControl{};       // m_host가 소유하는 [시세 갱신] 버튼
        UI::CheckBox* m_autoRefreshControl{}; // m_host가 소유하는 자동 갱신 체크 상자
        std::unique_ptr<MarketAlarmCard> m_alarmCard;   // 목표가 알림 카드 (부품은 m_host가 소유, 안 쓰는 화면은 비어 있음)

        std::function<void()> m_onRefresh;              // [시세 갱신] 알림
        std::function<void(bool)> m_onAutoRefreshChanged;   // 자동 갱신 체크 알림
    };
}
