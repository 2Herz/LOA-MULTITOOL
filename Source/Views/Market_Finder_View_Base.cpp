module LostArkMultiTool.Views.MarketFinderViewBase;

import std;                                       // std::function · std::wstring
import LostArkMultiTool.Views.FinderViewBase;     // 검색기 화면 공통 바탕
import LostArkMultiTool.Views.UI.Button;          // [시세 갱신] 버튼
import LostArkMultiTool.Views.UI.CheckBox;        // 자동 갱신 체크 상자
import LostArkMultiTool.Views.UI.ControlHost;     // 부품 추가

namespace LostArkMultiTool::Views
{
    namespace
    {
        constexpr std::wstring_view REFRESH_TEXT{ L"시세 갱신" };   // [시세 갱신] 버튼 기본 글자 (4개 화면 공통)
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
        m_refreshControl->SetEnabled(isEnabled);                                                // 조회 중에는 누를 수 없게
        m_refreshControl->SetText(std::wstring{ isEnabled ? REFRESH_TEXT : m_refreshingText });   // "시세 갱신" ↔ "조회 중"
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
}
