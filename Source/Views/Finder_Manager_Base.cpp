module LostArkMultiTool.Views.FinderManagerBase;

import std;                                       // std::format · std::wstring
import LostArkMultiTool.Core.Input;               // Core::InputEvent · Core::CursorShape
import LostArkMultiTool.Core.Notifier;            // 알림 · 질문 · 토스트
import LostArkMultiTool.Core.Platform;            // 창이 보이는지
import LostArkMultiTool.Core.Renderer;            // Core::Renderer
import LostArkMultiTool.Core.ToolContext;         // 공용 서비스 묶음
import LostArkMultiTool.Views.FinderFormat;       // 예외 메시지 → 화면 문구
import LostArkMultiTool.Views.FinderViewBase;     // 검색기 화면 공통 바탕

namespace LostArkMultiTool::Views
{
    namespace
    {
        constexpr std::wstring_view AUTO_ERROR_FORMAT{ L"{}: {}" };                       // 자동 갱신 오류 토스트 "제목: 내용"
        constexpr std::wstring_view API_KEY_ERROR_TITLE{ L"API 키 오류" };                // 키 재입력 질문 제목
        constexpr std::wstring_view API_KEY_RETRY_TEXT{ L"\n\nAPI 키를 다시 입력할까요?" };   // 키 재입력 질문 뒷부분
    }

    FinderManagerBase::FinderManagerBase() = default;    // 공용 서비스는 Initialize에서 받음

    FinderManagerBase::~FinderManagerBase() = default;   // 화면 · 서비스는 파생 매니저가 정리

    void FinderManagerBase::OnActivated()   // 탭이 보임 → 화면 포커스 되살리기
    {
        if (FinderViewBase* view{ GetFinderView() }) view->RestoreFocus();   // 탭을 다시 보면 포커스 복귀
    }

    void FinderManagerBase::OnDeactivated()   // 탭이 가려짐 → 화면 포커스 내려놓기
    {
        if (FinderViewBase* view{ GetFinderView() }) view->SuspendFocus();   // 다른 탭 · 대화상자로 입력을 넘김
    }

    void FinderManagerBase::Render(Core::Renderer& renderer, const Core::RectF& contentArea)   // 화면 그리기
    {
        if (FinderViewBase* view{ GetFinderView() }) view->Render(renderer, contentArea);   // 화면마다 다른 그리기
    }

    bool FinderManagerBase::HandleInput(const Core::InputEvent& event)   // 화면 입력 (처리했으면 true)
    {
        FinderViewBase* view{ GetFinderView() };      // 화면 (없으면 처리 안 함)
        return view && view->HandleInput(event);      // 화면이 처리했으면 true
    }

    Core::CursorShape FinderManagerBase::GetCursor() const noexcept   // 화면 커서 (화면이 없으면 화살표)
    {
        const FinderViewBase* view{ GetFinderView() };                       // 화면 (없으면 기본 커서)
        return view ? view->GetCursor() : Core::CursorShape::CURSOR_ARROW;   // 마우스를 올린 부품의 커서
    }

    // API 키 오류(401): 창이 보이면 다시 입력할지 묻고, 숨어 있으면 풍선 알림 (5종 공통)
    void FinderManagerBase::HandleAPIKeyError(const std::string& message)   // API 키 오류(401) 안내
    {
        const std::wstring reason{ FinderFormat::ToWideMessage(message.c_str()) };   // 서버가 알려 준 이유
        if (!m_context->m_platform.IsWindowShown())
        {
            m_context->m_notifier.ShowToast(reason, Core::NoticeKind::NOTICE_ERROR);   // 트레이에 숨어 있으면 풍선 알림만
            return;
        }

        m_context->m_notifier.AskYesNo(std::wstring{ API_KEY_ERROR_TITLE }, reason + std::wstring{ API_KEY_RETRY_TEXT },
            [openAPIKeyDialog = m_context->m_openAPIKeyDialog](bool isYes)
        {
            if (isYes && openAPIKeyDialog) openAPIKeyDialog();   // "예"면 키 입력 대화상자
        });
    }

    // 자동 갱신 오류는 내용이 바뀌었을 때만 알림 (같은 오류가 반복해서 뜨는 것 방지, 숨어 있으면 풍선 알림)
    void FinderManagerBase::ShowAutoError(std::wstring_view title, const std::wstring& message)   // 자동 갱신 오류 안내 (내용이 바뀌었을 때만)
    {
        if (m_lastAutoError == message) return;   // 같은 오류는 한 번만
        m_lastAutoError = message;                // 이번 오류 기억
        m_context->m_notifier.ShowToast(std::format(AUTO_ERROR_FORMAT, title, message), Core::NoticeKind::NOTICE_ERROR);   // "제목: 내용"
    }
}
