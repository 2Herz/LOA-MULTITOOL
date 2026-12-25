module LostArkMultiTool.Views.Application;

// Application 구현 중 도구(탭) 이동: 탭 선택 · 이웃 탭 이동 · 도구 검색칸 · 마지막으로 쓴 도구 저장/불러오기
// (Application.cpp에서 옮김, 동작은 그대로)

import std;
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Core.ToolManager;
import LostArkMultiTool.Views.UI.ControlHost;
import LostArkMultiTool.Views.UI.TextBox;

namespace LostArkMultiTool::Views
{
    namespace
    {
        // ===== 탭 전환 애니메이션 · 저장 위치 =====
        constexpr float FULL_FADE{ 1.0f };
        constexpr std::string_view LAST_TOOL_FILE_NAME{ "LastTool.txt" };                // 마지막으로 쓴 도구 번호 (사용자 데이터 폴더)
        constexpr std::wstring_view SEARCH_TEXT_FORMAT{ L"{}\n{}\n{}" };                         // 검색 대상 글자 (이름끼리 이어져 엉뚱하게 맞지 않게 줄바꿈으로 나눔)
    }

    void Application::SelectTool(std::size_t index)
    {
        if (index >= TOOL_COUNT || index == m_activeIndex) return;

        GetActiveTool().OnDeactivated();
        m_activeIndex = index;
        GetActiveTool().OnActivated();

        m_contentFade = FULL_FADE;   // 새 탭 내용이 배경에서 서서히 나타나게
        SyncWindowTitle();           // 제목 표시줄 동기화
        SaveLastTool();              // 다음 실행 때 이 도구부터
    }

    void Application::SelectAdjacentTool(bool isNext)
    {
        if (m_visibleTools.empty()) return;                                                      // 보이는 도구 없음
        const auto found{ std::ranges::find(m_visibleTools, m_activeIndex) };                    // 지금 도구의 목록 위치
        std::size_t position{ found == m_visibleTools.end() ? 0 : static_cast<std::size_t>(found - m_visibleTools.begin()) };   // 목록에 없으면 처음
        const std::size_t count{ m_visibleTools.size() };                                        // 보이는 도구 수
        if (found != m_visibleTools.end()) position = isNext ? (position + 1) % count : (position + count - 1) % count;   // 끝에서 처음으로 순환
        SelectTool(m_visibleTools[position]);                                                    // 이동
    }

    void Application::ApplyToolFilter()
    {
        std::wstring query{ m_toolSearchBox->GetText() };                                        // 검색어
        std::erase(query, L' ');                                                                 // 띄어쓰기 무시
        m_visibleTools.clear();                                                                  // 다시 계산
        for (const std::size_t index : TOOL_DISPLAY_ORDER)                                       // 메뉴에 보이는 순서대로
        {
            const ToolMenuInfo& info{ GetToolMenuInfo(index) };                                  // 메뉴 · 머리말 문구
            std::wstring title{ std::format(SEARCH_TEXT_FORMAT, info.m_menuName, info.m_pageTitle, m_tools[index].get().GetTabTitle()) };   // 짧은 이름 · 큰 제목 · 도구 이름 어느 쪽으로 찾아도 나오게
            std::erase(title, L' ');                                                             // 띄어쓰기 무시
            if (query.empty() || title.find(query) != std::wstring::npos) m_visibleTools.push_back(index);   // 포함하면 보임
        }
        m_hoverIndex.reset();                                                                    // 위치가 바뀌었으니 마우스 표시 초기화
    }

    void Application::FocusToolSearch()
    {
        if (IsToolSearchFocused()) { m_toolSearchBox->SelectAll(); return; }                     // 이미 검색 중이면 전체 선택
        GetActiveTool().OnDeactivated();                                                         // 탭 화면 입력 상태 내려놓기
        m_headerHost.SetFocus(m_toolSearchBox);                                                  // 검색칸으로
        m_toolSearchBox->SelectAll();                                                            // 바로 새 검색어 입력
    }

    void Application::LeaveToolSearch(bool isClearing)
    {
        if (isClearing) m_toolSearchBox->SetText(std::wstring{});                                 // Esc = 검색어 초기화
        ApplyToolFilter();                                                                       // 목록 다시 계산
        if (!IsToolSearchFocused()) return;                                                      // 이미 떠났음
        m_headerHost.SetFocus(nullptr);                                                          // 검색칸 포커스 해제
        GetActiveTool().OnActivated();                                                           // 탭 화면 포커스 되돌리기
    }

    bool Application::IsToolSearchFocused() const noexcept
    {
        return m_toolSearchBox != nullptr && m_headerHost.GetFocused() == m_toolSearchBox;      // 검색칸이 포커스를 가짐
    }

    void Application::LoadLastTool()
    {
        try
        {
            std::ifstream file{ Core::APPConstants::GetUserDataFilePath(LAST_TOOL_FILE_NAME) };  // 숫자 하나
            std::size_t index{};                                                                 // 저장된 도구 번호
            if (file >> index && index < TOOL_COUNT) m_activeIndex = index;                      // 범위 안이면 사용
        }
        catch (...)
        {
            m_activeIndex = 0;                                                                   // 읽기 실패 → 첫 탭
        }
        const auto found{ std::ranges::find(m_visibleTools, m_activeIndex) };                    // 보이는 목록에서 위치
        if (found != m_visibleTools.end()) m_indicatorPosition = static_cast<float>(found - m_visibleTools.begin());   // 선택 표시는 바로 그 자리
    }

    void Application::SaveLastTool() const noexcept
    {
        try
        {
            const std::filesystem::path path{ Core::APPConstants::GetUserDataFilePath(LAST_TOOL_FILE_NAME) };   // 저장 위치
            std::error_code error;                                                               // 폴더 만들기 실패는 쓰기에서 드러남
            std::filesystem::create_directories(path.parent_path(), error);                     // 첫 실행 대비
            std::ofstream file{ path, std::ios::trunc };                                         // 덮어쓰기
            file << m_activeIndex;                                                               // 숫자 하나
        }
        catch (...)
        {
            // 저장 실패는 다음 실행 때 첫 탭으로 열릴 뿐
        }
    }
}
