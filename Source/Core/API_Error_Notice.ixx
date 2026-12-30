export module LostArkMultiTool.Core.APIErrorNotice;

import std;                                 // std::exception · std::wstring
import LostArkMultiTool.Core.Notifier;      // NoticeKind · Notifier
import LostArkMultiTool.Core.ToolContext;   // 공용 서비스 묶음 (창 상태 · API 키 입력 창)

// 시세 · 캐릭터 조회에서 난 예외 → (종류, 제목, 안내 문구)로 바꾸고 대화상자로 알리는 공용 함수
// 탭마다 반복되던 catch 묶음(키 오류 · 호출 한도 · 점검 · 그 밖)을 한곳에 모음
// 상태 줄 · 자동 갱신 중지 · 재시도 대기처럼 탭마다 다른 동작은 각 매니저가 종류를 보고 정함
export namespace LostArkMultiTool::Core
{
    // 조회 오류 종류
    enum class APIErrorKind
    {
        API_ERROR_KEY,           // API 키가 잘못됨 (401)
        API_ERROR_RATE_LIMIT,    // 호출 한도 초과 (429)
        API_ERROR_MAINTENANCE,   // API 서버 점검 (503)
        API_ERROR_OTHER          // 그 밖 (없는 캐릭터 · 통신 오류 등)
    };

    // 예외 하나를 화면에 알릴 내용
    struct APIErrorInfo
    {
        APIErrorKind m_kind{ APIErrorKind::API_ERROR_OTHER };    // 종류
        std::wstring_view m_title;                               // 대화상자 제목 (상수 문자열을 가리킴)
        NoticeKind m_noticeKind{ NoticeKind::NOTICE_ERROR };     // 대화상자 그림 (한도 = 경고 · 점검 = 안내 · 그 밖 = 오류)
        std::wstring m_message;                                  // 안내 문구 (예외 메시지 그대로)
    };

    // 예외 → 알릴 내용
    [[nodiscard]] APIErrorInfo DescribeAPIError(const std::exception& error);

    // 확인 버튼 하나짜리 대화상자로 알림 (키 오류는 AskAPIKeyAgain을 씀)
    void ShowAPIError(Notifier& notifier, const APIErrorInfo& info);

    // API 키 오류: 창이 보이면 다시 입력할지 묻고(예 → 키 입력 창), 트레이에 숨어 있으면 풍선 알림만
    void AskAPIKeyAgain(ToolContext& context, const std::wstring& reason);
}