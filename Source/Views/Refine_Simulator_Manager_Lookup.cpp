module LostArkMultiTool.Views.RefineSimulatorManager;

// 재련 시뮬레이터 매니저 중 캐릭터 조회: 무기고 조회 시작 · 8슬롯 재련 단계 반영 · 다른 탭의 조회 결과 반영 · 귀속재료 계산기 보유량(2부 키) 불러오기

import std;
import LostArkMultiTool.Core.APPExceptions;
import LostArkMultiTool.Core.CharacterArmoryStore;   // 캐릭터 무기고 공용 저장소
import LostArkMultiTool.Core.LocalTime;
import LostArkMultiTool.Core.MarketAPI;
import LostArkMultiTool.Core.Notifier;
import LostArkMultiTool.Core.RefineSimulationService;
import LostArkMultiTool.Core.TextEncoding;
import LostArkMultiTool.Core.ToolContext;
import LostArkMultiTool.Models.Character;
import LostArkMultiTool.Models.CharacterArmory;
import LostArkMultiTool.Models.CombatExtraState;   // 완갑 재련 단계 (m_extra.m_vambraceLevel)
import LostArkMultiTool.Models.RateLimitState;
import LostArkMultiTool.Models.RefineData;
import LostArkMultiTool.Models.ItemData;
import LostArkMultiTool.Models.RefinePlan;
import LostArkMultiTool.Models.UserData;
import LostArkMultiTool.Services.JSONDataRepository;
import LostArkMultiTool.Views.RefineSimulatorCommon;   // 함께 쓰는 상수 · 문구 · 글자 변환
import LostArkMultiTool.Views.RefineSimulatorView;

namespace LostArkMultiTool::Views
{
    using namespace RefineSimulatorCommon;   // 함께 쓰는 상수 · 함수 (FormatShortGold · ToWideMessage · 알림 제목 등)

    namespace
    {
        namespace RefineData = Models::RefineData;   // 재련 표 별칭
        using RefineData::RefineMaterial;

        // ===== 캐릭터 조회 =====
        constexpr std::wstring_view EMPTY_NAME_TEXT{ L"캐릭터 이름을 입력해 주세요." };   // 이름 입력 요청 안내
        constexpr std::wstring_view HOLDINGS_LOADED_FORMAT{ L"귀속재료 계산기에서 {}의 보유량을 불러왔어요." };   // 보유량 불러오기 완료 안내
        constexpr std::wstring_view LOOKUP_RATE_SHORTAGE_FORMAT{ L"남은 호출이 부족해서 이번 조회는 건너뛰었어요.\n{} 이후 다시 시도해 주세요." };   // 호출 한도 부족 안내
        constexpr std::wstring_view LOOKUP_DONE_FORMAT{ L"'{}' 슬롯 재련 단계를 불러왔어요 (아이템 레벨 {})" };   // 성공 상태 줄
        constexpr std::wstring_view LOOKUP_SKIPPED_FORMAT{ L"{} · 직접 입력: {}" };   // 일부 슬롯을 건너뛴 상태 줄
        constexpr std::wstring_view LOOKUP_NONE_FORMAT{ L"'{}' 슬롯 재련 단계를 반영하지 못했어요 (아이템 레벨 {}) · 직접 입력: {}" };   // 한 슬롯도 반영하지 못한 상태 줄
        constexpr std::wstring_view SKIPPED_PART_FORMAT{ L"{}({})" };   // "무기(이유)" 형식
        constexpr std::wstring_view SKIP_SEPARATOR{ L", " };   // 건너뛴 슬롯 사이 구분 글자
        constexpr std::wstring_view SKIP_NO_GEAR_TEXT{ L"장비가 없어요" };   // 건너뛴 이유: 장비 없음
        constexpr std::wstring_view SKIP_ESTHER_TEXT{ L"에스더 무기" };      // 건너뛴 이유: 에스더 무기 (연마 단계로 슬롯 단계가 정해져 API 값과 다를 수 있음)
        constexpr std::wstring_view SKIP_TARGET_TEXT{ L"넣어 둔 목표보다 높아요" };   // 건너뛴 이유: 다른 탭의 조회 결과로 사용자가 정한 목표가 밀려 올라감
        constexpr std::string_view GRADE_ESTHER{ "에스더" };   // API 등급 이름 중 에스더

        // 귀속재료 계산기 2부 재료 키 → 재련 시뮬레이터 재료 (계산기가 상위 · 하위 구분을 없애서 Top + Bottom 합계를 그대로 읽음)
        // 키는 RefineData::MaterialInfo::m_rosterKey에 있음 (LifeDest · LifeGuard · LifeFusion · Ember · Needle), 마력핵(AccCore · RelicCore)은 재련에 쓰지 않아 무시

        // 슬롯별 무기고 읽는 방법
        enum class ArmorySource
        {
            SOURCE_GEAR,       // 장비 부위 (EnhanceLevel = 슬롯 재련 단계)
            SOURCE_VAMBRACE,   // 완갑 (m_extra.m_vambraceLevel)
            SOURCE_BELT        // 허리띠 (m_beltItem)
        };

        // 슬롯 하나의 무기고 연결
        struct SlotArmoryLink
        {
            ArmorySource m_source{};                                 // 읽는 방법
            Models::GearPart m_part{ Models::GearPart::PART_WEAPON }; // 장비 부위 (SOURCE_GEAR일 때만)
        };

        // 재련 슬롯(무기 · 완갑 · 투구 · 견갑 · 상의 · 장갑 · 하의 · 허리띠) → 무기고
        constexpr std::array<SlotArmoryLink, Models::REFINE_SLOT_COUNT> SLOT_ARMORY_LINKS{
            SlotArmoryLink{ ArmorySource::SOURCE_GEAR, Models::GearPart::PART_WEAPON },     // 무기
            SlotArmoryLink{ ArmorySource::SOURCE_VAMBRACE, Models::GearPart::PART_WEAPON }, // 완갑
            SlotArmoryLink{ ArmorySource::SOURCE_GEAR, Models::GearPart::PART_HELMET },     // 투구
            SlotArmoryLink{ ArmorySource::SOURCE_GEAR, Models::GearPart::PART_SHOULDER },   // 견갑
            SlotArmoryLink{ ArmorySource::SOURCE_GEAR, Models::GearPart::PART_CHEST },      // 상의
            SlotArmoryLink{ ArmorySource::SOURCE_GEAR, Models::GearPart::PART_GLOVES },     // 장갑
            SlotArmoryLink{ ArmorySource::SOURCE_GEAR, Models::GearPart::PART_PANTS },      // 하의
            SlotArmoryLink{ ArmorySource::SOURCE_BELT, Models::GearPart::PART_WEAPON }      // 허리띠
        };

        // 무기고에서 슬롯 하나를 읽은 결과 (읽을 수 없으면 m_stage가 비고 이유가 채워짐)
        struct SlotReadResult
        {
            std::optional<int> m_stage;        // 슬롯 재련 단계
            std::wstring_view m_skipReason;    // 건너뛴 이유 (읽었으면 빈 글자)
        };

        // 슬롯 하나 읽기 (단계는 0 ~ 25로 맞춤)
        [[nodiscard]] SlotReadResult ReadSlotStage(const Models::CharacterArmory& armory, const SlotArmoryLink& link)
        {
            switch (link.m_source)
            {
            case ArmorySource::SOURCE_GEAR:
            {
                const std::optional<Models::GearItem>& gear{ armory.m_gears.at(Models::ToGearIndex(link.m_part)) };   // 이 부위의 장비 (경계 검사)
                if (!gear.has_value()) return SlotReadResult{ std::nullopt, SKIP_NO_GEAR_TEXT };   // 장비 없음
                if (gear->m_grade == GRADE_ESTHER) return SlotReadResult{ std::nullopt, SKIP_ESTHER_TEXT };   // 에스더 무기는 직접 입력
                return SlotReadResult{ std::clamp(gear->m_enhancement, RefineData::MIN_STAGE, RefineData::MAX_STAGE), std::wstring_view{} };   // V11 EnhanceLevel
            }
            case ArmorySource::SOURCE_VAMBRACE:
            {
                const std::optional<int>& level{ armory.m_extra.m_vambraceLevel };   // 완갑 재련 단계
                if (!level.has_value()) return SlotReadResult{ std::nullopt, SKIP_NO_GEAR_TEXT };   // 완갑 없음
                return SlotReadResult{ std::clamp(*level, RefineData::MIN_STAGE, RefineData::MAX_STAGE), std::wstring_view{} };   // 범위 맞춤
            }
            case ArmorySource::SOURCE_BELT:   // 허리띠 (재련 단계 = EnhanceLevel)
            {
                const std::optional<Models::GearItem>& belt{ armory.m_beltItem };   // 허리띠
                if (!belt.has_value()) return SlotReadResult{ std::nullopt, SKIP_NO_GEAR_TEXT };   // 허리띠 없음
                return SlotReadResult{ std::clamp(belt->m_enhancement, RefineData::MIN_STAGE, RefineData::MAX_STAGE), std::wstring_view{} };   // 범위 맞춤
            }
            }
            return SlotReadResult{ std::nullopt, SKIP_NO_GEAR_TEXT };   // 모르는 방법 (표에는 없음)
        }
    }

    // 캐릭터 조회 시작: 이름 확인 → 호출 한도 확인 → 백그라운드로 무기고 조회 (전투력 시뮬레이터와 같은 방식)
    void RefineSimulatorManager::RequestLookup(const std::wstring& characterName)
    {
        const std::wstring_view trimmedName{ TrimSpaces(characterName) };   // 양 끝 공백을 뺀 이름
        if (trimmedName.empty())   // 이름이 비어 있으면
        {
            m_context->m_notifier.ShowMessage(std::wstring{ NOTICE_TITLE }, std::wstring{ EMPTY_NAME_TEXT }, Core::NoticeKind::NOTICE_INFO, nullptr);   // 이름 입력 안내
            return;   // 조회하지 않고 종료
        }
        if (m_armoryTask.IsRunning()) return;   // 이미 조회 중이면 겹치지 않게 건너뜀

        // 귀속재료 계산기에 같은 이름의 캐릭터가 있으면 보유량 불러오기 (API 호출 없이 저장 파일만 읽음 → 한도와 상관없이)
        if (LoadRosterHoldings(std::wstring{ trimmedName }))
        {
            MarkChanged(true);     // 불러온 보유량 저장 + 보유 반영해서 다시 계산 + 재료 표 갱신 (가격표 캐시는 그대로)
            m_context->m_notifier.ShowToast(std::format(HOLDINGS_LOADED_FORMAT, trimmedName), Core::NoticeKind::NOTICE_SUCCESS);   // 완료 알림
        }

        // 남은 호출이 안전 여유분 이하면 건너뜀 (다른 툴과 키를 함께 쓰므로)
        const std::int64_t now{ Core::LocalTime::GetUnixSeconds() };   // 현재 시각(초)
        const Models::RateLimitState rate{ m_context->m_marketAPI.GetRateLimit() };   // API 호출 한도 상태
        if (rate.IsExhausted(now))   // 남은 호출이 부족하면
        {
            m_context->m_notifier.ShowMessage(std::wstring{ NOTICE_TITLE },   // 부족 안내 (초기화 시각 포함)
                std::format(LOOKUP_RATE_SHORTAGE_FORMAT, Core::LocalTime::FormatClock(rate.GetResetAtLocal().value_or(now))), Core::NoticeKind::NOTICE_INFO, nullptr);
            return;   // 조회하지 않고 종료
        }

        m_lookupName = std::wstring{ trimmedName };   // 조회할 이름 기억 (결과 안내에 사용)
        m_lookupMessage.reset();   // 이전 조회 안내 지움
        m_service->SetCharacterName(m_lookupName);   // 마지막 조회 이름으로 기억
        SaveData();   // 이름도 바로 저장
        m_view->SetLookupBusy(true);   // 버튼을 "조회 중..."으로
        RefreshStatus();   // 상태 줄에 조회 중 표시

        m_armoryTask.Start(m_context->m_armoryStore, m_context->m_marketAPI, Core::TextEncoding::WideToUTF8(m_lookupName));   // 백그라운드로 조회 (이름은 UTF-8, 다른 탭이 같은 이름을 조회 중이면 합류)
    }

    // 조회가 끝남 → 장비 반영 · 오류 처리 (전투력 시뮬레이터와 같은 문구 · 방식)
    void RefineSimulatorManager::FinishLookup()
    {
        m_view->SetLookupBusy(false);   // 조회 중 표시 해제
        std::optional<std::string> keyError;   // API 키 오류 메시지 보관

        try   // 조회 결과 적용 시도
        {
            ApplyArmory(*m_armoryTask.TakeResult(), false);   // 백그라운드에서 난 예외는 여기서 다시 던져짐
        }
        catch (const Core::APIKeyInvalidException& error)   // API 키 오류
        {
            keyError = error.what();   // 키 오류 메시지 보관
            m_lookupMessage = ToWideMessage(error.what());   // 상태 줄에 표시할 오류
        }
        catch (const Core::APIRateLimitException& error)   // 호출 한도 초과
        {
            m_lookupMessage = ToWideMessage(error.what());   // 상태 줄에 표시할 오류
            m_context->m_notifier.ShowMessage(std::wstring{ RATE_LIMIT_TITLE }, *m_lookupMessage, Core::NoticeKind::NOTICE_WARNING, nullptr);   // 경고 알림
        }
        catch (const Core::APIMaintenanceException& error)   // 서버 점검
        {
            m_lookupMessage = ToWideMessage(error.what());   // 상태 줄에 표시할 오류
            m_context->m_notifier.ShowMessage(std::wstring{ MAINTENANCE_TITLE }, *m_lookupMessage, Core::NoticeKind::NOTICE_INFO, nullptr);   // 안내 알림
        }
        catch (const std::exception& error)   // 그 밖의 오류 (없는 캐릭터 · 통신 오류 등)
        {
            m_lookupMessage = ToWideMessage(error.what());   // 상태 줄에 표시할 오류
            m_context->m_notifier.ShowMessage(std::wstring{ ERROR_TITLE }, *m_lookupMessage, Core::NoticeKind::NOTICE_ERROR, nullptr);   // 오류 알림
        }

        RefreshStatus();   // 상태 줄 갱신

        if (keyError.has_value()) HandleAPIKeyError(*keyError);   // 조회가 끝난 뒤에 키 재입력 안내
    }

    // 귀속재료 계산기 저장 파일에서 같은 이름의 캐릭터 보유 수량을 읽어 보유 칸에 반영 (없으면 false, 연결된 재료만 덮어씀)
    bool RefineSimulatorManager::LoadRosterHoldings(const std::wstring& characterName)
    {
        try
        {
            const Services::JSONDataRepository repository;   // 읽기 전용으로 저장 파일을 엶 (계산기는 수정할 때마다 저장하므로 최신 값)
            const Models::Character* character{ repository.GetData().FindCharacter(Core::TextEncoding::WideToUTF8(characterName)) };   // 이름은 UTF-8 키
            if (character == nullptr) return false;   // 계산기에 없는 캐릭터

            const auto& materials{ character->GetMaterials() };   // 계산기 재료 칸 전체 (키가 없을 수도 있어 find로 읽음)
            for (std::size_t index{}; index < RefineData::MATERIAL_COUNT; ++index)   // 재련 재료마다
            {
                const RefineMaterial material{ static_cast<RefineMaterial>(index) };   // 재료
                const std::string_view key{ RefineData::GetMaterialInfo(material).m_rosterKey };   // 계산기 키
                if (key.empty()) continue;   // 골드는 불러오지 않음
                const auto found{ materials.find(std::string{ key }) };   // 계산기 칸
                if (found == materials.end()) continue;   // 칸이 없으면 지금 값 유지
                m_service->SetHolding(material, found->second.GetTopQty() + found->second.GetBottomQty());   // 상위 · 하위 합계 (계산기는 Top에 합쳐 두고 Bottom = 0)
            }
            return true;
        }
        catch (const std::exception&)
        {
            return false;   // 파일을 읽지 못하면 불러오기만 건너뜀 (무기고 조회는 그대로 진행)
        }
    }

    // 다른 탭에서 조회한 캐릭터 → 현재 단계만 반영 (보유 재료는 사용자가 이 탭에서 [조회]를 누를 때만 불러옴)
    void RefineSimulatorManager::ApplySharedArmory(const Models::CharacterArmory& armory)
    {
        m_lookupName = Core::TextEncoding::UTF8ToWide(armory.m_characterName);   // 상태 줄에 쓸 이름
        m_service->SetCharacterName(m_lookupName);   // 마지막 조회 이름으로 기억
        SaveData();                                  // 이름 저장 (직접 조회할 때와 같음)
        m_view->SetCharacterName(m_lookupName);      // 이름 칸도 같은 캐릭터로
        ApplyArmory(armory, true);                   // 현재 단계 (목표가 바뀌는 슬롯은 건너뜀)
        RefreshStatus();                             // 상태 줄 갱신 (반영한 슬롯이 없을 때도)
    }

    // 무기고의 8슬롯 재련 단계를 현재 단계로 반영 (읽을 수 없는 슬롯은 지금 값 유지 + 이유를 상태 줄에 안내)
    void RefineSimulatorManager::ApplyArmory(const Models::CharacterArmory& armory, bool isShared)
    {
        std::wstring skippedText;     // "허리띠(이유), ..." 건너뛴 슬롯 안내
        std::size_t appliedCount{};   // 반영한 슬롯 수

        for (std::size_t slot{}; slot < Models::REFINE_SLOT_COUNT; ++slot)   // 8슬롯을 차례로
        {
            SlotReadResult read{ ReadSlotStage(armory, SLOT_ARMORY_LINKS[slot]) };   // 무기고 → 단계
            const Models::RefineSlotSetting& setting{ m_service->GetRequest().m_slots[slot] };   // 지금 넣어 둔 현재 · 목표 단계
            if (isShared && read.m_stage.has_value() && setting.m_target > setting.m_start && *read.m_stage > setting.m_target)   // 다른 탭의 결과가 사용자가 정한 목표를 밀어 올리는 경우
            {
                read = SlotReadResult{ std::nullopt, SKIP_TARGET_TEXT };   // 이 슬롯은 그대로 두고 이유만 안내
            }
            if (read.m_stage.has_value())   // 읽었으면
            {
                m_service->SetStartStage(static_cast<Models::RefineSlot>(slot), *read.m_stage);   // 표를 고칠 때와 같은 경로로 현재 단계 반영
                ++appliedCount;   // 반영 수 증가
                continue;   // 다음 슬롯
            }

            if (!skippedText.empty()) skippedText += SKIP_SEPARATOR;   // 앞에 건너뛴 슬롯이 있으면 구분
            skippedText += std::format(SKIPPED_PART_FORMAT, GetSlotName(static_cast<Models::RefineSlot>(slot)), read.m_skipReason);   // "슬롯(이유)" 추가
        }

        const std::wstring level{ FormatLevel(armory.m_itemAvgLevel) };   // 아이템 레벨 글자
        if (appliedCount == 0) m_lookupMessage = std::format(LOOKUP_NONE_FORMAT, m_lookupName, level, skippedText);   // 하나도 못 읽음
        else if (skippedText.empty()) m_lookupMessage = std::format(LOOKUP_DONE_FORMAT, m_lookupName, level);   // 모두 반영
        else m_lookupMessage = std::format(LOOKUP_SKIPPED_FORMAT, std::format(LOOKUP_DONE_FORMAT, m_lookupName, level), skippedText);   // 일부만 반영

        if (appliedCount > 0) MarkChanged(false);   // 저장 + 다시 계산 + 표 갱신
    }
}
