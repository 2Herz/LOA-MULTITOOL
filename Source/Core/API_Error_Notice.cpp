module LostArkMultiTool.Core.APIErrorNotice;

import std;                                   // std::exception · std::wstring
import LostArkMultiTool.Core.APPExceptions;   // API 키 · 호출 한도 · 점검 예외
import LostArkMultiTool.Core.Notifier;        // 알림 · 질문 · 토스트
import LostArkMultiTool.Core.Platform;        // 창이 보이는지
import LostArkMultiTool.Core.TextTools;       // 예외 메시지 → 화면 문구
import LostArkMultiTool.Core.ToolContext;     // 공용 서비스 묶음

namespace LostArkMultiTool::Core
{
    namespace
    {
        constexpr std::wstring_view ERROR_TITLE{ L"오류" };                                     // 그 밖의 오류 제목
        constexpr std::wstring_view RATE_LIMIT_TITLE{ L"호출 한도" };                           // 호출 한도 초과 제목
        constexpr std::wstring_view MAINTENANCE_TITLE{ L"API 서버 점검" };                      // 서버 점검 제목
        constexpr std::wstring_view API_KEY_ERROR_TITLE{ L"API 키 오류" };                      // 키 재입력 질문 제목
        constexpr std::wstring_view API_KEY_RETRY_TEXT{ L"\n\nAPI 키를 다시 입력할까요?" };   // 키 재입력 질문 뒷부분
    }

    // 예외 → 종류 · 제목 · 문구 (예외 종류끼리는 상속 관계가 없어 확인 순서는 결과에 영향 없음)
    APIErrorInfo DescribeAPIError(const std::exception& error)
    {
        std::wstring message{ TextTools::ToWideMessage(error.what()) };   // 예외 메시지 그대로
        if (dynamic_cast<const APIKeyInvalidException*>(&error) != nullptr)   // 키 오류
        {
            return APIErrorInfo{ APIErrorKind::API_ERROR_KEY, API_KEY_ERROR_TITLE, NoticeKind::NOTICE_ERROR, std::move(message) };   // 재입력 질문 대상
        }
        if (dynamic_cast<const APIRateLimitException*>(&error) != nullptr)   // 호출 한도 초과
        {
            return APIErrorInfo{ APIErrorKind::API_ERROR_RATE_LIMIT, RATE_LIMIT_TITLE, NoticeKind::NOTICE_WARNING, std::move(message) };   // 경고
        }
        if (dynamic_cast<const APIMaintenanceException*>(&error) != nullptr)   // 서버 점검
        {
            return APIErrorInfo{ APIErrorKind::API_ERROR_MAINTENANCE, MAINTENANCE_TITLE, NoticeKind::NOTICE_INFO, std::move(message) };   // 안내
        }
        return APIErrorInfo{ APIErrorKind::API_ERROR_OTHER, ERROR_TITLE, NoticeKind::NOTICE_ERROR, std::move(message) };   // 그 밖의 오류
    }

    // 확인 버튼 하나짜리 대화상자
    void ShowAPIError(Notifier& notifier, const APIErrorInfo& info)
    {
        notifier.ShowMessage(std::wstring{ info.m_title }, info.m_message, info.m_noticeKind, nullptr);   // 제목 · 문구 · 그림
    }

    // API 키 오류(401): 창이 보이면 다시 입력할지 묻고, 숨어 있으면 풍선 알림
    void AskAPIKeyAgain(ToolContext& context, const std::wstring& reason)
    {
        if (!context.m_platform.IsWindowShown())   // 트레이에 숨어 있으면
        {
            context.m_notifier.ShowToast(reason, NoticeKind::NOTICE_ERROR);   // 풍선 알림만
            return;                                                           // 질문하지 않음
        }

        context.m_notifier.AskYesNo(std::wstring{ API_KEY_ERROR_TITLE }, reason + std::wstring{ API_KEY_RETRY_TEXT },   // 다시 입력할지 질문
            [openAPIKeyDialog = context.m_openAPIKeyDialog](bool isYes)   // 답을 받으면
        {
            if (isYes && openAPIKeyDialog) openAPIKeyDialog();   // "예"면 키 입력 창
        });
    }
}