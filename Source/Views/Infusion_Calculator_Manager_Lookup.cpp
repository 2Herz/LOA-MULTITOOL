module LostArkMultiTool.Views.InfusionCalculatorManager;  // 마력 주입 계산기 매니저 모듈 구현 파일

// 마력 주입 계산기 매니저 중 캐릭터 조회: 무기고 조회 시작 · 부위 목록 만들기 · 서포터 판별 · 부위 선택 복원 · 기록 · 다른 탭의 조회 결과 반영

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.APPExceptions;   // API 예외 종류 (키 오류 · 호출 한도 · 점검)
import LostArkMultiTool.Core.CharacterArmoryStore;   // 다른 탭과 함께 쓰는 무기고 조회
import LostArkMultiTool.Core.LocalTime;     // 호출 한도 초기화 시각
import LostArkMultiTool.Core.MarketAPI;     // 무기고 조회 API (전투력 시뮬레이터와 같은 경로)
import LostArkMultiTool.Core.Notifier;      // 알림 (저장 오류 · 불러오기 경고)
import LostArkMultiTool.Core.Platform;      // 플랫폼 (화면 생성)
import LostArkMultiTool.Core.TextEncoding;  // UTF-8 ↔ 화면 글자
import LostArkMultiTool.Core.ToolContext;   // 공용 서비스 묶음
import LostArkMultiTool.Models.CharacterArmory;   // 캐릭터 무기고 (장신구 · 팔찌 · 인장 · 성물 위상 · 마력 주입 줄)
import LostArkMultiTool.Models.CombatExtraState;  // 역할 (딜러 · 서포터, 아크 패시브 칭호로 판별된 값)
import LostArkMultiTool.Models.CombatPhaseData;   // 옵션 이름 · 수치 (GetEnchantValue · FindEnchantGrade) · 위상 기본 효과
import LostArkMultiTool.Models.RateLimitState;    // API 호출 한도 상태
import LostArkMultiTool.Services.InfusionCalculator;       // 계산
import LostArkMultiTool.Services.InfusionCalculatorStore;  // 저장
import LostArkMultiTool.Views.InfusionCalculatorDisplay;   // 카드 · 표 행 · 안내 문구
import LostArkMultiTool.Views.InfusionCalculatorFormat;    // 숫자 · 옵션 글자, 입력 변환
import LostArkMultiTool.Views.InfusionCalculatorView;      // 화면

namespace LostArkMultiTool::Views  // 화면 네임스페이스 시작
{
    using namespace InfusionCalculatorFormat;   // 글자 형식 함수 · 함께 쓰는 상수 (InfusionCalculatorFormat 모듈)

    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        namespace PhaseData = Models::CombatPhaseData;   // 옵션 종류 · 등급 · 수치 (짧게 쓰기)
        namespace Calc = Services::InfusionCalculator;   // 계산 (짧게 쓰기)

        // ===== 캐릭터 조회 (문구는 전투력 시뮬레이터와 같게) =====
        constexpr std::wstring_view NOTICE_TITLE{ L"알림" };                 // 알림 제목
        constexpr std::wstring_view ERROR_TITLE{ L"오류" };                  // 오류 제목
        constexpr std::wstring_view RATE_LIMIT_TITLE{ L"호출 한도" };        // 호출 한도 제목
        constexpr std::wstring_view MAINTENANCE_TITLE{ L"API 서버 점검" };   // API 서버 점검 제목
        constexpr std::wstring_view API_KEY_ERROR_TITLE{ L"API 키 오류" };   // API 키 오류 제목
        constexpr std::wstring_view API_KEY_RETRY_TEXT{ L"\n\nAPI 키를 다시 입력할까요?" };   // API 키 재입력 질문
        constexpr std::wstring_view EMPTY_NAME_TEXT{ L"캐릭터 이름을 입력해 주세요." };   // 이름 입력 요청
        constexpr std::wstring_view RATE_SHORTAGE_FORMAT{ L"남은 호출이 부족해서 이번 조회는 건너뛰었어요.\n{} 이후 다시 시도해 주세요." };   // 호출 한도 부족
        constexpr std::wstring_view SEARCHING_FORMAT{ L"'{}' 무기고 조회 중..." };   // 조회 중 상태
        constexpr std::wstring_view SEARCH_DONE_FORMAT{ L"'{}' 조회를 마쳤어요." };   // 조회 완료 토스트
        constexpr std::wstring_view TRIM_CHARACTERS{ L" 　" };   // 이름 양 끝에서 지울 글자 (일반 · 전각 공백)

        // 부위 표 순서 = 보구 2 → 장신구 6 (저장 키 · 무기고 칸)
        enum class ArmorySlot
        {
            SLOT_RELIC,       // 성물
            SLOT_SIGIL,       // 인장
            SLOT_NECKLACE,    // 목걸이 (m_accessoryItems[0])
            SLOT_EARRING_1,   // 귀걸이 1 ([1])
            SLOT_EARRING_2,   // 귀걸이 2 ([2])
            SLOT_RING_1,      // 반지 1 ([3])
            SLOT_RING_2,      // 반지 2 ([4])
            SLOT_BRACELET,    // 팔찌
            SLOT_COUNT        // 부위 수 (끝 표식)
        };
        constexpr std::size_t ARMORY_SLOT_COUNT{ static_cast<std::size_t>(ArmorySlot::SLOT_COUNT) };   // 부위 수 (8)
        constexpr std::array<std::string_view, ARMORY_SLOT_COUNT> SLOT_KEYS{ "성물", "인장", "목걸이", "귀걸이 1", "귀걸이 2", "반지 1", "반지 2", "팔찌" };   // 저장 키 · 화면 이름 (UTF-8)
        constexpr std::size_t FIRST_ACCESSORY_SLOT{ static_cast<std::size_t>(ArmorySlot::SLOT_NECKLACE) };   // 장신구 5칸이 시작하는 표 번호

        // 이름 양 끝 공백 제거
        [[nodiscard]] std::wstring_view TrimSpaces(std::wstring_view text) noexcept
        {
            const std::size_t first{ text.find_first_not_of(TRIM_CHARACTERS) };   // 첫 글자
            if (first == std::wstring_view::npos) return {};                        // 전부 공백
            const std::size_t last{ text.find_last_not_of(TRIM_CHARACTERS) };     // 마지막 글자
            return text.substr(first, last - first + 1);                            // 공백을 뺀 부분
        }
    }

    // ===================== 캐릭터 조회 =====================

    void InfusionCalculatorManager::RequestLookup(const std::wstring& characterName)
    {
        if (!m_context || !m_view) return;   // 초기화 전
        const std::wstring_view trimmedName{ TrimSpaces(characterName) };   // 양 끝 공백을 뺀 이름
        if (trimmedName.empty())   // 이름이 비었으면
        {
            m_context->m_notifier.ShowMessage(std::wstring{ NOTICE_TITLE }, std::wstring{ EMPTY_NAME_TEXT }, Core::NoticeKind::NOTICE_INFO, nullptr);   // 이름 입력 안내
            return;
        }
        if (m_armoryTask.IsRunning()) return;   // 이미 조회 중이면 겹치지 않게

        // 남은 호출이 안전 여유분 이하면 건너뜀 (다른 툴과 키를 함께 쓰므로, 전투력 시뮬레이터와 같은 확인)
        const std::int64_t now{ Core::LocalTime::GetUnixSeconds() };   // 지금 시각 (초)
        const Models::RateLimitState rate{ m_context->m_marketAPI.GetRateLimit() };   // 호출 한도 상태
        if (rate.IsExhausted(now))   // 남은 호출이 부족하면
        {
            m_context->m_notifier.ShowMessage(std::wstring{ NOTICE_TITLE },
                std::format(RATE_SHORTAGE_FORMAT, Core::LocalTime::FormatClock(rate.GetResetAtLocal().value_or(now))), Core::NoticeKind::NOTICE_INFO, nullptr);   // 부족 안내
            return;
        }

        m_lookupError.reset();                // 이전 오류 지움
        m_view->SetLookupBusy(true);          // 조회 중 표시
        m_view->SetLookupStatus(std::format(SEARCHING_FORMAT, trimmedName), false);   // 조회 중 상태
        m_sharedArmory.reset();               // 직접 조회가 우선 (기다리던 다른 탭의 결과는 버림)
        m_armoryTask.Start(m_context->m_armoryStore, m_context->m_marketAPI, Core::TextEncoding::WideToUTF8(trimmedName));   // 무기고 조회 1회 (다른 탭이 같은 이름을 조회 중이면 합류)
    }

    // 조회가 끝남 → 반영 · 오류 안내 (전투력 시뮬레이터와 같은 방식)
    void InfusionCalculatorManager::FinishLookup()
    {
        m_view->SetLookupBusy(false);   // 조회 중 표시 해제
        std::optional<std::string> keyError;   // API 키 오류 메시지
        try
        {
            const Core::SharedArmory armory{ m_armoryTask.TakeResult() };   // 백그라운드 예외는 여기서 다시 던져짐
            ApplyArmory(*armory, false);   // 부위 목록 · 서포터 · 선택 복원
            m_context->m_notifier.ShowToast(std::format(SEARCH_DONE_FORMAT, ToWideMessage(armory->m_characterName)), Core::NoticeKind::NOTICE_SUCCESS);   // 조회 완료 토스트
        }
        catch (const Core::APIKeyInvalidException& error)   // API 키 오류
        {
            keyError = error.what();                    // 화면 갱신 뒤에 재입력 질문
            m_lookupError = ToWideMessage(error.what());   // 조회 줄에 표시
        }
        catch (const Core::APIRateLimitException& error)   // 호출 한도 초과
        {
            m_lookupError = ToWideMessage(error.what());   // 조회 줄에 표시
            m_context->m_notifier.ShowMessage(std::wstring{ RATE_LIMIT_TITLE }, *m_lookupError, Core::NoticeKind::NOTICE_WARNING, nullptr);   // 경고
        }
        catch (const Core::APIMaintenanceException& error)   // 서버 점검
        {
            m_lookupError = ToWideMessage(error.what());   // 조회 줄에 표시
            m_context->m_notifier.ShowMessage(std::wstring{ MAINTENANCE_TITLE }, *m_lookupError, Core::NoticeKind::NOTICE_INFO, nullptr);   // 안내
        }
        catch (const std::exception& error)   // 없는 캐릭터 · 통신 오류 등
        {
            m_lookupError = ToWideMessage(error.what());   // 조회 줄에 표시
            m_context->m_notifier.ShowMessage(std::wstring{ ERROR_TITLE }, *m_lookupError, Core::NoticeKind::NOTICE_ERROR, nullptr);   // 오류
        }

        Recalculate();   // 화면 전체 갱신 (실패하면 이전 조회 결과 · 수동 입력 그대로)
        if (keyError.has_value()) HandleAPIKeyError(*keyError);   // 키 오류면 다시 입력할지 질문
    }

    // API 키 오류(401): 창이 보이면 다시 입력할지 묻고, 숨어 있으면 토스트 (다른 탭과 같음)
    void InfusionCalculatorManager::HandleAPIKeyError(const std::string& message)
    {
        const std::wstring reason{ ToWideMessage(message) };   // 오류 이유
        if (!m_context->m_platform.IsWindowShown())   // 창이 숨어 있으면
        {
            m_context->m_notifier.ShowToast(reason, Core::NoticeKind::NOTICE_ERROR);   // 토스트만
            return;
        }
        m_context->m_notifier.AskYesNo(std::wstring{ API_KEY_ERROR_TITLE }, reason + std::wstring{ API_KEY_RETRY_TEXT },
            [openAPIKeyDialog = m_context->m_openAPIKeyDialog](bool isYes)   // 예 → API 키 입력창
        {
            if (isYes && openAPIKeyDialog) openAPIKeyDialog();   // 입력창 열기
        });
    }

    // 다른 탭이 조회한 캐릭터 확인: 캐릭터 기준을 쓰는 중이면 부위까지, 수동 입력 중이면 이름 칸만 (캐릭터 기준을 켜면 그때 반영, API 호출 없음)
    void InfusionCalculatorManager::CheckSharedArmory()
    {
        if (Core::SharedArmory shared{ m_armoryTask.TakeShared(*m_context->m_armoryStore) })   // 새 결과가 있으면
        {
            m_sharedArmory = std::move(shared);   // 반영할 때까지 보관
            m_view->SetCharacterName(Core::TextEncoding::UTF8ToWide(m_sharedArmory->m_characterName));   // 이름 칸은 바로
        }
        if (m_sharedArmory == nullptr || m_isManualInput || !m_store->GetCharacter().m_useCharacter) return;   // 반영할 것이 없거나 수동 입력을 쓰는 중

        const Core::SharedArmory armory{ std::exchange(m_sharedArmory, nullptr) };   // 한 번만 반영
        if (m_isDirty) SaveData();      // 이전 캐릭터 기준으로 고친 입력을 먼저 저장
        m_lookupError.reset();          // 이전 조회 오류 지움
        ApplyArmory(*armory, true);     // 부위 목록 · 선택
        Recalculate();                  // 다시 계산 · 화면 갱신
    }

    // 무기고 → 부위 목록 (보구 2 → 장신구 6 순서, 장착한 부위만) · 서포터 자동 판별 · 같은 캐릭터면 저장한 선택 복원
    void InfusionCalculatorManager::ApplyArmory(const Models::CharacterArmory& armory, bool isShared)
    {
        // 표 순서대로 무기고 칸 (성물 · 인장 · 장신구 5칸 · 팔찌)
        std::array<const std::optional<Models::GearItem>*, ARMORY_SLOT_COUNT> items{};   // 부위별 장비 (없으면 nullopt를 가리킴)
        items[static_cast<std::size_t>(ArmorySlot::SLOT_RELIC)] = &armory.m_relicItem;        // 성물
        items[static_cast<std::size_t>(ArmorySlot::SLOT_SIGIL)] = &armory.m_sigilItem;        // 인장
        for (std::size_t index{}; index < armory.m_accessoryItems.size() && FIRST_ACCESSORY_SLOT + index < static_cast<std::size_t>(ArmorySlot::SLOT_BRACELET); ++index)   // 장신구 5칸 (목걸이 · 귀걸이 2 · 반지 2)
        {
            items[FIRST_ACCESSORY_SLOT + index] = &armory.m_accessoryItems[index];   // 목걸이 · 귀걸이 1 · 2 · 반지 1 · 2
        }
        items[static_cast<std::size_t>(ArmorySlot::SLOT_BRACELET)] = &armory.m_braceletItem;  // 팔찌

        std::vector<InfusionArmoryPart> parts;   // 새 부위 목록
        for (std::size_t slot{}; slot < ARMORY_SLOT_COUNT; ++slot)   // 표 순서대로
        {
            if (items[slot] == nullptr || !items[slot]->has_value()) continue;   // 안 낀 부위는 뺌
            const Models::GearItem& item{ **items[slot] };   // 장비
            const std::optional<PhaseData::EnchantGroup> group{ PhaseData::FindEnchantGroup(item.m_type) };   // 보구 / 장신구 (Type으로 판별)
            if (!group.has_value()) continue;   // 마력 주입 부위가 아니면 뺌

            InfusionArmoryPart part;   // 부위 하나
            part.m_key = std::string{ SLOT_KEYS[slot] };   // 저장 키
            part.m_itemName = item.m_name;                 // 아이템 이름
            part.m_gradeName = item.m_grade;               // 아이템 등급
            part.m_group = *group;                         // 묶음
            part.m_phase = item.m_enchantLevel;            // 위상 (0 = 정보 없음)
            for (const Models::GearEffectLine& effect : item.m_enchantLines)   // 툴팁 마력 주입 줄마다 (전투력 시뮬레이터와 같은 해석)
            {
                Calc::CurrentLine line;   // 줄 하나
                line.m_kind = PhaseData::ParseEnchantKind(effect.m_name);   // 이름 → 종류
                if (line.m_kind.has_value()) line.m_grade = PhaseData::FindEnchantGrade(*group, *line.m_kind, part.m_phase, effect.m_value);   // 그 위상 표에서 등급 찾기
                part.m_lines.push_back(line);   // 줄 추가
            }
            part.m_linesText = FormatCurrentLines(part.m_lines);   // 표시 글자
            parts.push_back(std::move(part));   // 목록에 추가
        }

        // 선택 복원: 같은 캐릭터를 다시 조회했고 저장한 선택이 있으면 그대로, 아니면 장착 부위 전부
        Services::InfusionCharacterSettings settings{ m_store->GetCharacter() };   // 저장된 설정
        const bool isStoredCharacter{ settings.m_characterName == armory.m_characterName };   // 마지막으로 쓰던 캐릭터 그대로인지
        std::optional<bool> keptSupporter;   // 다른 탭의 결과일 때 되살릴 서포터 체크 (없으면 자동 판별)
        if (isStoredCharacter) keptSupporter = m_request.m_isSupporter;   // 같은 캐릭터면 지금 체크 그대로
        else   // 다른 캐릭터
        {
            if (isShared && settings.m_hasSelection && !settings.m_characterName.empty())   // 이 탭에서 조회한 게 아니면 이전 캐릭터 값을 남겨 둠
            {
                m_keptCharacters.insert_or_assign(settings.m_characterName, KeptCharacter{ settings.m_selectedParts, m_request.m_isSupporter });   // 부위 선택 · 서포터 체크
            }
            if (const auto kept{ m_keptCharacters.find(armory.m_characterName) }; kept != m_keptCharacters.end())   // 남겨 둔 캐릭터로 돌아왔으면
            {
                settings.m_characterName = armory.m_characterName;          // 아래에서 같은 캐릭터로 봄
                settings.m_selectedParts = kept->second.m_selectedParts;    // 부위 선택 되돌림
                settings.m_hasSelection = true;                             // 선택 기록 있음
                keptSupporter = kept->second.m_isSupporter;                 // 서포터 체크 되돌림
                m_keptCharacters.erase(kept);                               // 되돌린 값은 지움
            }
        }
        const bool isSameCharacter{ settings.m_characterName == armory.m_characterName && settings.m_hasSelection };   // 같은 캐릭터 · 선택 기록 있음
        m_partSelected.assign(parts.size(), true);   // 기본 = 전부 포함
        if (isSameCharacter)   // 저장한 선택 복원
        {
            for (std::size_t index{}; index < parts.size(); ++index) m_partSelected[index] = std::ranges::contains(settings.m_selectedParts, parts[index].m_key);   // 저장 목록에 있는 부위만
        }
        settings.m_characterName = armory.m_characterName;   // 마지막 조회 이름
        settings.m_useCharacter = true;                      // 조회에 성공하면 캐릭터 기준으로
        m_store->SetCharacter(std::move(settings));          // 저장소에 반영

        m_parts = std::move(parts);                          // 부위 목록 확정
        m_partPlans.clear();                                 // 계산 결과는 다시
        m_characterName = armory.m_characterName;            // 조회한 이름
        m_className = armory.m_className;                    // 직업
        m_hasArmory = true;                                  // 조회 성공
        StoreSelection();                                    // 지금 선택 기록 (처음 조회면 전부)

        // 서포터 자동 판별 (아크 패시브 칭호 → 역할, 전투력 시뮬레이터와 같은 값) → 지원 옵션 이름 (수동 체크로 다시 바꿀 수 있음)
        m_isAutoSupporter = armory.m_extra.m_role == Models::CombatRole::ROLE_SUPPORTER;   // 서포터인지
        m_request.m_isSupporter = isShared ? keptSupporter.value_or(m_isAutoSupporter) : m_isAutoSupporter;   // 공통 입력에 반영 (다른 탭의 결과면 사용자가 바꾼 체크를 지킴)
        m_store->SetRequest(m_request);                // 저장소에 반영
        m_view->SetInput(ToInputState(m_request, true));   // 화면 입력 (서포터 체크 · 캐릭터 기준 체크)
        m_view->SetCharacterName(Core::TextEncoding::UTF8ToWide(armory.m_characterName));   // 이름 칸 = 실제 캐릭터 이름
        m_view->SetCharacterMode(!m_parts.empty(), true);   // 부위가 있으면 캐릭터 기준
        m_isManualInput = false;   // 캐릭터 기준으로 바뀜
        if (isShared) return;      // 다른 탭의 결과는 저장 예약 없음 (이 탭에서 입력을 고치면 그때 함께 저장)
        m_isDirty = true;          // 저장할 것 있음
        m_saveDelaySeconds = 0.0;  // 지연 초기화
    }

    void InfusionCalculatorManager::StoreSelection()
    {
        if (!m_store) return;   // 정리 뒤
        Services::InfusionCharacterSettings settings{ m_store->GetCharacter() };   // 지금 설정
        settings.m_selectedParts.clear();   // 다시 채움
        for (std::size_t index{}; index < m_parts.size() && index < m_partSelected.size(); ++index)   // 부위마다
        {
            if (m_partSelected[index]) settings.m_selectedParts.push_back(m_parts[index].m_key);   // 포함한 부위 키
        }
        settings.m_hasSelection = true;            // 선택 기록 있음
        m_store->SetCharacter(std::move(settings)); // 저장소에 반영
    }

    bool InfusionCalculatorManager::IsCharacterMode() const noexcept
    {
        return m_hasArmory && !m_parts.empty() && m_store && m_store->GetCharacter().m_useCharacter;   // 조회 성공 · 부위 있음 · 캐릭터 기준 켬
    }
}
