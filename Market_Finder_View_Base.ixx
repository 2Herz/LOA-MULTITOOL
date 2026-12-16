export module LostArkMultiTool.Views.MarketFinderViewBase;

import std;                                       // std::function · std::wstring
import LostArkMultiTool.Views.FinderViewBase;     // 검색기 화면 공통 바탕
import LostArkMultiTool.Views.UI.Button;          // [시세 갱신] 버튼
import LostArkMultiTool.Views.UI.CheckBox;        // 자동 갱신 체크 상자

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

    protected:
        explicit MarketFinderViewBase(std::wstring_view refreshingText);   // refreshingText = 조회 중 버튼 글자

        [[nodiscard]] UI::Button& EmplaceRefreshButton();                       // [시세 갱신] 버튼을 m_host에 추가 (누르면 SetOnRefresh 알림)
        [[nodiscard]] UI::CheckBox& EmplaceAutoRefreshBox(std::wstring text);   // 자동 갱신 체크 상자를 m_host에 추가 (바꾸면 SetOnAutoRefreshChanged 알림)

    private:
        std::wstring_view m_refreshingText;   // 조회 중 버튼 글자 (화면마다 "…" / "..." 차이가 있어 그대로 받음)
        UI::Button* m_refreshControl{};       // m_host가 소유하는 [시세 갱신] 버튼
        UI::CheckBox* m_autoRefreshControl{}; // m_host가 소유하는 자동 갱신 체크 상자

        std::function<void()> m_onRefresh;              // [시세 갱신] 알림
        std::function<void(bool)> m_onAutoRefreshChanged;   // 자동 갱신 체크 알림
    };
}
