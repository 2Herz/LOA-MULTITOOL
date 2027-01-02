module LostArkMultiTool.Views.FinderNotice;

import std;                                             // std::format · std::span
import LostArkMultiTool.Core.APPConstants;              // 풍선 줄 수 제한
import LostArkMultiTool.Core.GemPriceService;           // Core::ReachedAlarm
import LostArkMultiTool.Core.Notifier;                  // 대화상자 · 토스트
import LostArkMultiTool.Core.Platform;                  // 트레이 풍선
import LostArkMultiTool.Core.PriceHistoryRepository;    // 일별 최저가 기록 저장소
import LostArkMultiTool.Views.FinderFormat;             // 금액 · 예외 문구 변환
import LostArkMultiTool.Views.ViewCommon;               // 알림 제목 (탭 공용)

namespace LostArkMultiTool::Views::FinderNotice
{
    namespace
    {
        using FinderFormat::ToWideMessage;   // UTF-8 → 화면 문구

        // ===== 문구 (보석 탭에서 옮김, 글자는 그대로) =====
        constexpr std::wstring_view PRICE_SAVE_ERROR_TEXT{ L"시세는 갱신됐지만 파일 저장에 실패했어요.\n" };   // 시세는 반영됨
        constexpr std::wstring_view NO_ALARM_ITEM_TEXT{ L"알림을 걸 품목을 먼저 골라 주세요.\n[시세 갱신]을 누르면 품목이 채워져요." };   // 조회 전이라 고를 품목이 없음
        constexpr std::wstring_view EMPTY_TARGET_TEXT{ L"목표가를 입력해 주세요." };                          // 목표가가 비었거나 0
        constexpr std::wstring_view NO_ALARM_SELECTED_TEXT{ L"삭제할 알림을 목록에서 먼저 선택해 주세요." };   // 고른 알림 없음
        constexpr std::wstring_view REMOVE_ALARM_TITLE{ L"알림 삭제" };                                       // 삭제 확인 제목
        constexpr std::wstring_view REMOVE_ALARM_FORMAT{ L"'{}' 알림 (목표가 {})을 삭제할까요?" };            // 삭제 확인 질문
        constexpr std::wstring_view REACHED_TITLE{ L"💎 목표가 도달" };                                       // 풍선 제목
        constexpr std::wstring_view REACHED_LINE_FORMAT{ L"{}: {} 골드 (목표 {})" };                          // 풍선 한 줄
        constexpr std::wstring_view HIDDEN_ALARMS_FORMAT{ L"외 {}개 (창을 열어 확인)" };                      // 줄 수를 넘긴 나머지
        constexpr std::wstring_view ALARM_SAVED_FORMAT{ L"'{}' 알림을 저장했어요. (목표가 {})" };             // 추가 · 변경 토스트
        constexpr std::wstring_view ALARM_REMOVED_FORMAT{ L"'{}' 알림을 삭제했어요." };                       // 삭제 토스트
        constexpr wchar_t LINE_BREAK{ L'\n' };                                                                // 풍선 줄바꿈

        // 정수 골드 → "12,345"
        [[nodiscard]] std::wstring FormatInteger(std::int64_t value)
        {
            return FinderFormat::FormatAmount(static_cast<double>(value));   // 검색기 공용 형식
        }
    }

    void ShowLoadWarning(Core::Notifier& notifier, const std::optional<std::string>& warning)   // 손상 복구 안내
    {
        if (!warning.has_value()) return;   // 문제가 없었음
        notifier.ShowMessage(std::wstring{ ViewCommon::LOAD_WARNING_TITLE }, ToWideMessage(warning->c_str()), Core::NoticeKind::NOTICE_WARNING, nullptr);   // 무엇을 복구했는지
    }

    std::wstring MakePriceSaveError(const std::string& error)   // 시세 반영 뒤 저장 실패 문구
    {
        return std::wstring{ PRICE_SAVE_ERROR_TEXT } + ToWideMessage(error.c_str());   // 안내 + 원인
    }

    bool SaveHistory(Core::PriceHistoryRepository& repository, Core::Notifier& notifier, std::wstring_view errorText)   // 일별 기록 저장
    {
        try
        {
            repository.Save();   // 임시 파일 → 교체 방식 저장
            return true;         // 저장함
        }
        catch (const std::exception& error)
        {
            notifier.ShowToast(std::wstring{ errorText } + ToWideMessage(error.what()), Core::NoticeKind::NOTICE_ERROR);   // 조회를 막지 않게 토스트로
            return false;        // 다음 기회에 다시 저장
        }
    }

    void SaveHistoryQuietly(Core::PriceHistoryRepository& repository) noexcept   // 종료할 때 마지막 저장
    {
        try
        {
            repository.Save();   // 한 번 더 시도
        }
        catch (...)
        {
            // 종료 중에는 알림을 띄울 수 없어 건너뜀
        }
    }

    void ShowNoAlarmItem(Core::Notifier& notifier)   // 고른 품목 없음
    {
        notifier.ShowMessage(std::wstring{ ViewCommon::NOTICE_TITLE }, std::wstring{ NO_ALARM_ITEM_TEXT }, Core::NoticeKind::NOTICE_INFO, nullptr);   // 조회 안내
    }

    void ShowEmptyTarget(Core::Notifier& notifier)   // 목표가 없음
    {
        notifier.ShowMessage(std::wstring{ ViewCommon::NOTICE_TITLE }, std::wstring{ EMPTY_TARGET_TEXT }, Core::NoticeKind::NOTICE_INFO, nullptr);   // 입력 요청
    }

    void ShowNoAlarmSelected(Core::Notifier& notifier)   // 고른 알림 없음
    {
        notifier.ShowMessage(std::wstring{ ViewCommon::NOTICE_TITLE }, std::wstring{ NO_ALARM_SELECTED_TEXT }, Core::NoticeKind::NOTICE_INFO, nullptr);   // 선택 요청
    }

    void ShowAlarmSaved(Core::Notifier& notifier, std::wstring_view name, std::int64_t targetPrice)   // 추가 · 변경 완료
    {
        notifier.ShowToast(std::format(ALARM_SAVED_FORMAT, name, FormatInteger(targetPrice)), Core::NoticeKind::NOTICE_SUCCESS);   // 이름 · 목표가
    }

    void ShowAlarmRemoved(Core::Notifier& notifier, std::wstring_view name)   // 삭제 완료
    {
        notifier.ShowToast(std::format(ALARM_REMOVED_FORMAT, name), Core::NoticeKind::NOTICE_SUCCESS);   // 이름
    }

    void AskRemoveAlarm(Core::Notifier& notifier, std::wstring_view name, std::int64_t targetPrice, std::function<void(bool isYes)> onAnswer)   // 삭제 확인
    {
        notifier.AskYesNo(std::wstring{ REMOVE_ALARM_TITLE }, std::format(REMOVE_ALARM_FORMAT, name, FormatInteger(targetPrice)), std::move(onAnswer));   // 예 / 아니요
    }

    // 게임 중에도 보이게 창 상태와 상관없이 풍선으로 (글자 수 제한 때문에 앞의 몇 줄만 보여 주고 나머지는 개수로)
    void NotifyReached(Core::Platform& platform, std::span<const Core::ReachedAlarm> reached)   // 목표가 도달 풍선
    {
        if (reached.empty()) return;   // 새로 도달한 알림 없음

        std::wstring text;   // 풍선 본문
        const std::size_t shownCount{ std::min(reached.size(), Core::APPConstants::MAX_BALLOON_LINES) };   // 보여 줄 줄 수
        for (const Core::ReachedAlarm& alarm : reached.first(shownCount))   // 앞의 몇 개만
        {
            if (!text.empty()) text.push_back(LINE_BREAK);   // 둘째 줄부터 줄바꿈
            text += std::format(REACHED_LINE_FORMAT, ToWideMessage(alarm.m_displayName.c_str()), FormatInteger(alarm.m_price), FormatInteger(alarm.m_targetPrice));   // 이름 · 최저가 · 목표가
        }
        if (const std::size_t hiddenCount{ reached.size() - shownCount }; hiddenCount > 0)   // 다 못 보여 줌
        {
            text.push_back(LINE_BREAK);   // 마지막 줄
            text += std::format(HIDDEN_ALARMS_FORMAT, hiddenCount);   // 나머지 개수
        }
        platform.ShowTrayBalloon(REACHED_TITLE, text, Core::NoticeKind::NOTICE_SUCCESS);   // 트레이 풍선
    }
}
