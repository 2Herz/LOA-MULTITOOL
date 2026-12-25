module LostArkMultiTool.Views.CombatSimulatorManager;  // 전투력 시뮬레이터 매니저 모듈 구현 파일

// 전투력 시뮬레이터 매니저 중 캐릭터 조회: 무기고 조회 시작 · 결과 · 오류 처리 · 현재 상태와 목표 만들기 · 다른 탭의 조회 결과 반영

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.APPExceptions;  // 앱 예외 모듈 가져오기
import LostArkMultiTool.Core.CharacterArmoryStore;  // 캐릭터 무기고 공용 저장소 가져오기
import LostArkMultiTool.Core.CombatPhaseModel;  // 2부 전투력 상대 모델 가져오기
import LostArkMultiTool.Core.LocalTime;  // 현지 시간 모듈 가져오기
import LostArkMultiTool.Core.MarketAPI;  // 시장 API 모듈 가져오기
import LostArkMultiTool.Core.Notifier;  // 알림 모듈 가져오기
import LostArkMultiTool.Core.Platform;  // 플랫폼 모듈 가져오기
import LostArkMultiTool.Core.TextEncoding;  // 글자 인코딩 모듈 가져오기
import LostArkMultiTool.Core.ToolContext;  // 도구 문맥 모듈 가져오기
import LostArkMultiTool.Models.CharacterArmory;  // 캐릭터 무기고 모델 가져오기
import LostArkMultiTool.Models.RateLimitState;  // 호출 한도 상태 모델 가져오기
import LostArkMultiTool.Services.CombatSimulatorStore;  // 전투력 시뮬레이터 저장소 가져오기
import LostArkMultiTool.Views.CombatPhaseEditor;  // 2부 목록형 카드 편집기 가져오기
import LostArkMultiTool.Views.CombatSimulatorDisplay;  // 화면 글자 · 표 행 만들기 가져오기
import LostArkMultiTool.Views.CombatSimulatorTargets;  // 목표 저장 · 복원 가져오기
import LostArkMultiTool.Views.CombatSimulatorView;  // 전투력 시뮬레이터 화면 가져오기

namespace LostArkMultiTool::Views  // 화면 네임스페이스 시작
{
    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        // ===== 문구 =====
        constexpr std::wstring_view SEARCHING_FORMAT{ L"'{}' 무기고 조회 중..." };  // 조회 중 서식
        constexpr std::wstring_view SEARCH_DONE_FORMAT{ L"'{}' 조회를 마쳤어요." };  // 조회 완료 토스트 서식
        constexpr std::wstring_view NOTICE_TITLE{ L"알림" };  // 알림 제목
        constexpr std::wstring_view ERROR_TITLE{ L"오류" };  // 오류 제목
        constexpr std::wstring_view RATE_LIMIT_TITLE{ L"호출 한도" };  // 호출 한도 제목
        constexpr std::wstring_view MAINTENANCE_TITLE{ L"API 서버 점검" };  // API 서버 점검 제목
        constexpr std::wstring_view RATE_SHORTAGE_FORMAT{ L"남은 호출이 부족해서 이번 조회는 건너뛰었어요.\n{} 이후 다시 시도해 주세요." };  // 호출 한도 부족 안내 서식
        constexpr std::wstring_view API_KEY_ERROR_TITLE{ L"API 키 오류" };  // API 키 오류 제목
        constexpr std::wstring_view API_KEY_RETRY_TEXT{ L"\n\nAPI 키를 다시 입력할까요?" };  // API 키 재입력 질문
        constexpr std::wstring_view EMPTY_NAME_TEXT{ L"캐릭터 이름을 입력해 주세요." };  // 이름 입력 요청 안내
        constexpr std::wstring_view TRIM_CHARACTERS{ L" 　" };   // 일반 공백 · 전각 공백

        [[nodiscard]] std::wstring_view TrimSpaces(std::wstring_view text) noexcept  // 양 끝 공백 제거
        {
            const std::size_t first{ text.find_first_not_of(TRIM_CHARACTERS) };  // 첫 번째 공백 아닌 글자 위치
            if (first == std::wstring_view::npos) return {};  // 전부 공백이면 빈 글자 반환

            const std::size_t last{ text.find_last_not_of(TRIM_CHARACTERS) };  // 마지막 공백 아닌 글자 위치
            return text.substr(first, last - first + 1);  // 공백을 뺀 부분 반환
        }
    }

    // ===================== 조회 =====================

    void CombatSimulatorManager::RequestSearch(const std::wstring& characterName)
    {
        const std::wstring_view trimmedName{ TrimSpaces(characterName) };  // 양 끝 공백을 뺀 이름
        if (trimmedName.empty())  // 이름이 비어 있으면
        {
            m_context->m_notifier.ShowMessage(std::wstring{ NOTICE_TITLE }, std::wstring{ EMPTY_NAME_TEXT }, Core::NoticeKind::NOTICE_INFO, nullptr);  // 이름 입력 안내 알림 표시
            return;  // 조회하지 않고 종료
        }
        if (m_armoryTask.IsRunning()) return;   // 이미 조회 중이면 겹치지 않게 건너뜀

        // 남은 호출이 안전 여유분 이하면 건너뜀 (다른 툴과 키를 함께 쓰므로)
        const std::int64_t now{ Core::LocalTime::GetUnixSeconds() };  // 현재 시각(초)
        const Models::RateLimitState rate{ m_context->m_marketAPI.GetRateLimit() };  // API 호출 한도 상태
        if (rate.IsExhausted(now))  // 남은 호출이 부족하면
        {
            m_context->m_notifier.ShowMessage(std::wstring{ NOTICE_TITLE },  // 부족 안내 알림 (초기화 시각 포함)
                std::format(RATE_SHORTAGE_FORMAT, Core::LocalTime::FormatClock(rate.GetResetAtLocal().value_or(now))), Core::NoticeKind::NOTICE_INFO, nullptr);
            return;  // 조회하지 않고 종료
        }

        m_searchError.reset();  // 이전 조회 오류 지움
        m_view->SetSearchBusy(true);  // 조회 중 표시
        m_view->SetStatusText(std::format(SEARCHING_FORMAT, trimmedName), false);  // 조회 중 상태 글자 표시

        m_armoryTask.Start(m_context->m_armoryStore, m_context->m_marketAPI, Core::TextEncoding::WideToUTF8(trimmedName));  // 백그라운드로 무기고 조회 시작 (다른 탭이 같은 이름을 조회 중이면 합류)
    }

    // 조회가 끝남 → 무기고 반영 · 오류 처리
    void CombatSimulatorManager::FinishSearch()
    {
        m_view->SetSearchBusy(false);  // 조회 중 표시 해제
        std::optional<std::string> keyError;  // API 키 오류 메시지 보관

        try  // 조회 결과 적용 시도
        {
            ApplyArmory(m_armoryTask.TakeResult(), false);   // 백그라운드에서 난 예외는 여기서 다시 던져짐
            RequestGemPrices(false);  // 순위에 필요한 보석 시세 (10분 안에 받은 레벨은 다시 부르지 않음)
            if (m_armory != nullptr) m_context->m_notifier.ShowToast(std::format(SEARCH_DONE_FORMAT, ToCombatText(m_armory->m_characterName)), Core::NoticeKind::NOTICE_SUCCESS);  // 조회 완료 토스트
        }
        catch (const Core::APIKeyInvalidException& error)  // API 키 오류
        {
            keyError = error.what();  // 키 오류 메시지 보관
            m_searchError = ToCombatText(error.what());  // 상태 줄에 표시할 오류 보관
        }
        catch (const Core::APIRateLimitException& error)  // 호출 한도 초과 오류
        {
            m_searchError = ToCombatText(error.what());  // 상태 줄에 표시할 오류 보관
            m_context->m_notifier.ShowMessage(std::wstring{ RATE_LIMIT_TITLE }, *m_searchError, Core::NoticeKind::NOTICE_WARNING, nullptr);  // 경고 알림 표시
        }
        catch (const Core::APIMaintenanceException& error)  // 서버 점검 오류
        {
            m_searchError = ToCombatText(error.what());  // 상태 줄에 표시할 오류 보관
            m_context->m_notifier.ShowMessage(std::wstring{ MAINTENANCE_TITLE }, *m_searchError, Core::NoticeKind::NOTICE_INFO, nullptr);  // 안내 알림 표시
        }
        catch (const std::exception& error)  // 그 밖의 오류
        {
            m_searchError = ToCombatText(error.what());   // 없는 캐릭터 · 통신 오류 등
            m_context->m_notifier.ShowMessage(std::wstring{ ERROR_TITLE }, *m_searchError, Core::NoticeKind::NOTICE_ERROR, nullptr);  // 오류 알림 표시
        }

        RefreshAll();  // 화면 전체 갱신

        // 조회가 끝난 뒤에 키 재입력 안내
        if (keyError.has_value()) HandleAPIKeyError(*keyError);  // 키 오류였으면 화면 갱신 뒤에 재입력 질문
    }

    // API 키 오류(401): 창이 보이면 다시 입력할지 묻고, 숨어 있으면 풍선 알림 (다른 탭과 같음)
    void CombatSimulatorManager::HandleAPIKeyError(const std::string& message)
    {
        const std::wstring reason{ ToCombatText(message) };  // 오류 이유 글자
        if (!m_context->m_platform.IsWindowShown())  // 창이 숨겨져 있으면
        {
            m_context->m_notifier.ShowToast(reason, Core::NoticeKind::NOTICE_ERROR);  // 토스트 알림으로 오류 표시
            return;  // 질문하지 않고 종료
        }

        m_context->m_notifier.AskYesNo(std::wstring{ API_KEY_ERROR_TITLE }, reason + std::wstring{ API_KEY_RETRY_TEXT },  // API 키를 다시 입력할지 질문
            [openAPIKeyDialog = m_context->m_openAPIKeyDialog](bool isYes)  // 예를 선택하면 API 키 입력창을 열 함수
        {
            if (isYes && openAPIKeyDialog) openAPIKeyDialog();  // 예 선택 시 입력창 열기
        });
    }

    // 다른 탭에서 조회한 캐릭터 → 이 탭에도 반영 (토스트 · 대화상자 · 파일 저장 없음)
    void CombatSimulatorManager::ApplySharedArmory(Core::SharedArmory armory)
    {
        m_searchError.reset();  // 이전 조회 오류 지움
        ApplyArmory(std::move(armory), true);  // 현재 상태 · 목표 (저장 파일의 목표는 그대로)
        m_view->SetCharacterName(ToCombatText(m_armory->m_characterName));  // 이름 칸도 같은 캐릭터로
        RequestGemPrices(false);  // 순위에 필요한 보석 시세 (10분 안에 받은 레벨은 다시 부르지 않음)
        RefreshAll();  // 화면 전체 갱신
    }

    // 무기고 → 2부 현재 상태, 목표 = 현재 (같은 캐릭터를 다시 조회했으면 저장된 2부 목표를 범위 안으로 맞춰서 복원)
    // isShared = 다른 탭의 조회 결과 → 이 탭에서 정한 이전 캐릭터 목표를 메모리에 남기고 파일에는 쓰지 않음 (사용자가 이 탭에서 고치거나 조회할 때만 저장)
    void CombatSimulatorManager::ApplyArmory(Core::SharedArmory armory, bool isShared)
    {
        Core::PhaseCombatState current{ Core::BuildPhaseState(*armory) };  // 현재 상태 (장비 기본 효과 · 보석 · 마력 주입 · 연마 · 슬롯 재련 · 역할, 기량은 표시용)
        Core::PhaseCombatState target{ current };  // 목표 상태는 현재 상태에서 시작

        Services::CombatPhaseSettings& phase{ m_store->GetSettings().m_phase };  // 2부 저장 목표 (1부 목표는 건드리지 않음)
        if (phase.m_characterName != armory->m_characterName)  // 다른 캐릭터이면
        {
            if (isShared && !phase.m_characterName.empty()) m_keptTargets.insert_or_assign(phase.m_characterName, phase);  // 이전 캐릭터 목표를 남겨 둠 (그 캐릭터로 돌아오면 복원)
            const std::optional<int> keptProwess{ phase.m_prowessTarget };  // 예전 기량 목표 (계산에 안 쓰지만 지우지 않음)
            const auto kept{ m_keptTargets.find(armory->m_characterName) };  // 이번 실행에서 남겨 둔 이 캐릭터의 목표
            phase = kept != m_keptTargets.end() ? kept->second : Services::CombatPhaseSettings{};  // 있으면 되돌리고 없으면 2부 목표만 초기화
            if (kept != m_keptTargets.end()) m_keptTargets.erase(kept);  // 되돌린 목표는 지움 (이후 고친 목표보다 옛 값이 나중에 다시 나오지 않게)
            phase.m_characterName = armory->m_characterName;  // 새 캐릭터 이름 기록
            phase.m_prowessTarget = keptProwess;  // 예전 기량 목표 보존
        }
        RestoreTargets(phase, target);  // 저장한 목표 복원 (비어 있으면 현재 그대로)

        m_current = std::move(current);  // 현재 상태 확정
        m_target = std::move(target);  // 목표 상태 확정
        m_armory = std::move(armory);  // 무기고 보관
        StoreTargets();  // 목표를 저장 설정에 기록
        if (!isShared) SaveData();  // 이 탭에서 조회했을 때만 파일에 저장
    }
}
