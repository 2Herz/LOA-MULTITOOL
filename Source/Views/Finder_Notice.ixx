export module LostArkMultiTool.Views.FinderNotice;

import std;                                             // std::optional · std::wstring_view
import LostArkMultiTool.Core.GemPriceService;           // Core::ReachedAlarm
import LostArkMultiTool.Core.Notifier;                  // 대화상자 · 토스트
import LostArkMultiTool.Core.Platform;                  // 트레이 풍선
import LostArkMultiTool.Core.PriceHistoryRepository;    // 일별 최저가 기록 저장소

// 시세 검색기 매니저가 똑같이 띄우는 안내 (저장 파일 · 일별 기록 저장 · 목표가 알림)
// 제목과 저장 실패 대화상자는 ViewCommon 것을 쓰고, 여기에는 검색기에만 있는 안내를 둠
export namespace LostArkMultiTool::Views::FinderNotice
{
    // ===== 저장 파일 =====
    void ShowLoadWarning(Core::Notifier& notifier, const std::optional<std::string>& warning);   // 손상 복구 안내 (문구가 없으면 띄우지 않음)
    inline constexpr std::wstring_view SAVE_ERROR_TEXT{ L"저장에 실패했어요.\n" };   // ViewCommon::ShowSaveError에 넘길 앞 문구 (보석 설정 · 목표가 알림)
    [[nodiscard]] std::wstring MakePriceSaveError(const std::string& error);   // 시세는 반영됐지만 저장에 실패했을 때의 문구

    // 일별 기록 저장: 실패하면 토스트로 알리고 false (부른 쪽이 기억했다가 다음 기회에 다시 저장)
    [[nodiscard]] bool SaveHistory(Core::PriceHistoryRepository& repository, Core::Notifier& notifier, std::wstring_view errorText);
    // 종료할 때 마지막 저장 (알림을 띄울 수 없어 실패해도 조용히 넘어감)
    void SaveHistoryQuietly(Core::PriceHistoryRepository& repository) noexcept;

    // ===== 목표가 알림 (보석 · 유각 · 젬 · 강화책 공통) =====
    void ShowNoAlarmItem(Core::Notifier& notifier);                                                        // 고를 품목이 아직 없을 때 [추가/변경]
    void ShowEmptyTarget(Core::Notifier& notifier);                                                        // 목표가를 비우고 [추가/변경]
    void ShowNoAlarmSelected(Core::Notifier& notifier);                                                    // 목록에서 고르지 않고 [삭제]
    void ShowAlarmSaved(Core::Notifier& notifier, std::wstring_view name, std::int64_t targetPrice);       // 추가 · 변경 토스트
    void ShowAlarmRemoved(Core::Notifier& notifier, std::wstring_view name);                               // 삭제 토스트
    void AskRemoveAlarm(Core::Notifier& notifier, std::wstring_view name, std::int64_t targetPrice, std::function<void(bool isYes)> onAnswer);   // 삭제 확인
    void NotifyReached(Core::Platform& platform, std::span<const Core::ReachedAlarm> reached);             // 새로 도달한 알림을 트레이 풍선 하나로 (없으면 띄우지 않음)
}
