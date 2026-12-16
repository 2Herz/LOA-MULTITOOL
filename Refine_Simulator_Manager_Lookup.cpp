module LostArkMultiTool.Views.RefineSimulatorManager;

// 재련 시뮬레이터 매니저 중 캐릭터 조회: 무기고 조회 시작 · 결과 반영 · 귀속재료 계산기 보유량 불러오기
// (Refine_Simulator_Manager.cpp에서 옮김, 동작은 그대로)

import std;
import LostArkMultiTool.Core.APPExceptions;
import LostArkMultiTool.Core.BackgroundTask;
import LostArkMultiTool.Core.LocalTime;
import LostArkMultiTool.Core.MarketAPI;
import LostArkMultiTool.Core.Notifier;
import LostArkMultiTool.Core.RefineSimulationService;
import LostArkMultiTool.Core.TextEncoding;
import LostArkMultiTool.Core.ToolContext;
import LostArkMultiTool.Models.Character;
import LostArkMultiTool.Models.CharacterArmory;
import LostArkMultiTool.Models.CombatState;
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
        using Models::RefineData::EquipmentState;
        using Models::RefineData::EquipmentTier;
        using Models::RefineData::RefineMaterial;

        // ===== 캐릭터 조회 =====
        constexpr std::wstring_view EMPTY_NAME_TEXT{ L"캐릭터 이름을 입력해 주세요." };   // 이름 입력 요청 안내
        constexpr std::wstring_view HOLDINGS_LOADED_FORMAT{ L"귀속재료 계산기에서 {}의 보유량을 불러왔어요." };   // 보유량 불러오기 완료 안내

        // 귀속재료 계산기 재료 키(MAT_KEYS) → 재련 시뮬레이터 재료 (상위 행 · 하위 행, 둘이 같으면 합산)
        struct RosterMaterialLink
        {
            std::string_view m_key;      // 귀속재료 계산기 재료 키
            RefineMaterial m_top;        // 상위 행 수량이 들어갈 재료 (결정 · 위대한 · 상급)
            RefineMaterial m_bottom;     // 하위 행 수량이 들어갈 재료
        };
        constexpr std::size_t ROSTER_LINK_COUNT{ 7 };   // 귀속재료 계산기 재료 열 수 (운파 ~ 빙숨)
        constexpr std::array<RosterMaterialLink, ROSTER_LINK_COUNT> ROSTER_MATERIAL_LINKS
        { {
            { "Shard", RefineMaterial::MATERIAL_DESTINY_SHARD, RefineMaterial::MATERIAL_DESTINY_SHARD },                               // 운명의 파편 (상 · 하위 합산)
            { "Dest", RefineMaterial::MATERIAL_DESTRUCTION_CRYSTAL, RefineMaterial::MATERIAL_DESTINY_DESTRUCTION_STONE },              // 파괴석 결정 / 운명의 파괴석
            { "Guard", RefineMaterial::MATERIAL_GUARDIAN_CRYSTAL, RefineMaterial::MATERIAL_DESTINY_GUARDIAN_STONE },                   // 수호석 결정 / 운명의 수호석
            { "Leap", RefineMaterial::MATERIAL_GREAT_DESTINY_LEAPSTONE, RefineMaterial::MATERIAL_DESTINY_LEAPSTONE },                  // 위대한 돌파석 / 운명의 돌파석
            { "Fusion", RefineMaterial::MATERIAL_SUPERIOR_ABIDOS_FUSION, RefineMaterial::MATERIAL_ABIDOS_FUSION },                     // 상급 아비도스 / 아비도스
            { "Yong", RefineMaterial::MATERIAL_LAVA_BREATH, RefineMaterial::MATERIAL_LAVA_BREATH },                                    // 용암의 숨결 (상 · 하위 합산)
            { "Bing", RefineMaterial::MATERIAL_GLACIER_BREATH, RefineMaterial::MATERIAL_GLACIER_BREATH }                               // 빙하의 숨결 (상 · 하위 합산)
        } };
        constexpr std::wstring_view LOOKUP_RATE_SHORTAGE_FORMAT{ L"남은 호출이 부족해서 이번 조회는 건너뛰었어요.\n{} 이후 다시 시도해 주세요." };   // 호출 한도 부족 안내
        constexpr std::wstring_view LOOKUP_DONE_FORMAT{ L"'{}' 장비를 불러왔어요 (아이템 레벨 {})" };   // 성공 상태 줄
        constexpr std::wstring_view LOOKUP_SKIPPED_FORMAT{ L"{} · 건너뛴 부위: {}" };   // 일부 부위를 건너뛴 상태 줄
        constexpr std::wstring_view LOOKUP_NONE_FORMAT{ L"'{}' 장비를 반영하지 못했어요 (아이템 레벨 {}) · 건너뛴 부위: {}" };   // 한 부위도 반영하지 못한 상태 줄
        constexpr std::wstring_view SKIPPED_PART_FORMAT{ L"{}({})" };   // "무기(이유)" 형식
        constexpr std::wstring_view SKIP_SEPARATOR{ L", " };   // 건너뛴 부위 사이 구분 글자
        constexpr std::wstring_view SKIP_NO_GEAR_TEXT{ L"장비가 없어요" };   // 건너뛴 이유: 장비 없음
        constexpr std::wstring_view SKIP_ESTHER_TEXT{ L"에스더 무기는 재련할 수 없어요" };   // 건너뛴 이유: 에스더 무기
        constexpr std::wstring_view SKIP_UNSUPPORTED_TEXT{ L"에기르 · 세르카 장비가 아니에요" };   // 건너뛴 이유: 지원하지 않는 장비
        constexpr std::string_view GRADE_ESTHER{ "에스더" };   // API 등급 이름 중 에스더
        constexpr std::string_view SET_SERCA{ "전율" };        // 세르카 = 운명의 전율 (전투력 시뮬레이터 분류 키 앞부분과 같음)
        constexpr std::string_view SET_AEGIR_FATE{ "결단" };   // 에기르 = 운명의 결단
        constexpr std::string_view SET_AEGIR_HELLFIRE{ "업화" };   // 에기르 = 운명의 업화

        // 재련 부위(투구 · 어깨 · 상의 · 하의 · 장갑 · 무기) → 무기고 장비 부위
        constexpr std::array<Models::GearPart, Models::REFINE_SLOT_COUNT> SLOT_GEAR_PARTS{
            Models::GearPart::PART_HELMET, Models::GearPart::PART_SHOULDER, Models::GearPart::PART_CHEST,
            Models::GearPart::PART_PANTS, Models::GearPart::PART_GLOVES, Models::GearPart::PART_WEAPON };

        // 무기고 장비 하나를 재련 상태로 읽은 결과 (읽을 수 없으면 m_state가 비고 이유가 채워짐)
        struct GearReadResult
        {
            std::optional<EquipmentState> m_state;   // 읽은 시작 상태
            std::wstring_view m_skipReason;          // 건너뛴 이유 (읽었으면 빈 글자)
        };

        // 장비 이름 · 등급 → 단계(전투력 시뮬레이터와 같은 분류 규칙) + 강화 · 상급 단계 (표 범위로 맞춤)
        [[nodiscard]] GearReadResult ReadGearState(Models::GearPart part, const Models::GearItem& item)
        {
            if (item.m_grade == GRADE_ESTHER) return GearReadResult{ std::nullopt, SKIP_ESTHER_TEXT };   // 에스더 등급은 재련표에 없음
            const std::string key{ Models::CombatGear::DetectTableKey(part, item.m_name, item.m_grade) };   // "업화_머리" · "전율_무기" ...
            if (key.empty()) return GearReadResult{ std::nullopt, SKIP_UNSUPPORTED_TEXT };   // 분류할 수 없는 장비
            if (Models::CombatGear::IsEsther(key)) return GearReadResult{ std::nullopt, SKIP_ESTHER_TEXT };   // 에스더 무기 (이름으로 판별)

            EquipmentState state;   // 읽어서 채울 상태
            if (key.starts_with(SET_SERCA)) state.m_tier = EquipmentTier::TIER_SERCA;   // 전율 = 세르카
            else if (key.starts_with(SET_AEGIR_FATE) || key.starts_with(SET_AEGIR_HELLFIRE)) state.m_tier = EquipmentTier::TIER_AEGIR;   // 결단 · 업화 = 에기르
            else return GearReadResult{ std::nullopt, SKIP_UNSUPPORTED_TEXT };   // 그 밖의 세트는 재련 시뮬레이터 대상이 아님

            const bool isSerca{ state.m_tier == EquipmentTier::TIER_SERCA };   // 세르카 여부
            const int minLevel{ isSerca ? Models::RefineData::MIN_SERCA_ENHANCEMENT : Models::RefineData::MIN_AEGIR_ENHANCEMENT };   // 단계별 일반 재련 최소
            state.m_enhancement = std::clamp(item.m_enhancement, minLevel, Models::RefineData::MAX_ENHANCEMENT);   // 표 칸을 고칠 때와 같은 범위 맞춤
            state.m_advancedEnhancement = isSerca ? 0 : std::clamp(item.m_advancedEnhancement, 0, Models::RefineData::MAX_ADVANCED_ENHANCEMENT);   // 상급 재련은 에기르만
            return GearReadResult{ state, std::wstring_view{} };   // 읽기 성공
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

        Core::MarketAPI* marketAPI{ &m_context->m_marketAPI };   // 시장 API 포인터 (백그라운드에서 사용)
        m_armoryTask.Start([marketAPI, name = Core::TextEncoding::WideToUTF8(m_lookupName)] { return marketAPI->GetArmory(name); });   // 백그라운드로 조회 (이름은 UTF-8)
    }

    // 조회가 끝남 → 장비 반영 · 오류 처리 (전투력 시뮬레이터와 같은 문구 · 방식)
    void RefineSimulatorManager::FinishLookup()
    {
        m_view->SetLookupBusy(false);   // 조회 중 표시 해제
        std::optional<std::string> keyError;   // API 키 오류 메시지 보관

        try   // 조회 결과 적용 시도
        {
            ApplyArmory(m_armoryTask.TakeResult());   // 백그라운드에서 난 예외는 여기서 다시 던져짐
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

            Models::MaterialAmounts holdings{ m_service->GetHoldings() };   // 지금 보유 수량 (연결되지 않은 재료는 그대로 유지)
            for (const RosterMaterialLink& link : ROSTER_MATERIAL_LINKS)   // 연결된 재료를 먼저 0으로 (같은 재료에 상 · 하위를 합산하므로)
            {
                holdings[Models::RefineData::ToIndex(link.m_top)] = 0.0;
                holdings[Models::RefineData::ToIndex(link.m_bottom)] = 0.0;
            }
            for (const RosterMaterialLink& link : ROSTER_MATERIAL_LINKS)   // 상위 · 하위 수량 더하기
            {
                const Models::ItemData& item{ character->GetMaterial(link.m_key) };   // 계산기의 재료 칸
                holdings[Models::RefineData::ToIndex(link.m_top)] += item.GetTopQty();         // 상위 행
                holdings[Models::RefineData::ToIndex(link.m_bottom)] += item.GetBottomQty();   // 하위 행
            }
            for (std::size_t index{}; index < Models::RefineData::MATERIAL_COUNT; ++index)   // 서비스에 반영
            {
                m_service->SetHolding(static_cast<RefineMaterial>(index), holdings[index]);
            }
            return true;
        }
        catch (const std::exception&)
        {
            return false;   // 파일을 읽지 못하면 불러오기만 건너뜀 (무기고 조회는 그대로 진행)
        }
    }

    // 무기고의 여섯 부위를 시작 상태로 반영 (읽을 수 없는 부위는 지금 값 유지 + 이유를 상태 줄에 안내)
    void RefineSimulatorManager::ApplyArmory(const Models::CharacterArmory& armory)
    {
        std::wstring skippedText;   // "무기(이유), ..." 건너뛴 부위 안내
        std::size_t appliedCount{};   // 반영한 부위 수

        for (std::size_t slot{}; slot < Models::REFINE_SLOT_COUNT; ++slot)   // 여섯 부위를 차례로
        {
            const std::optional<Models::GearItem>& gear{ armory.m_gears.at(Models::ToGearIndex(SLOT_GEAR_PARTS[slot])) };   // 이 부위의 장비 (경계 검사)
            const GearReadResult read{ gear.has_value() ? ReadGearState(SLOT_GEAR_PARTS[slot], *gear) : GearReadResult{ std::nullopt, SKIP_NO_GEAR_TEXT } };   // 장비 → 재련 상태
            if (read.m_state.has_value())   // 읽었으면
            {
                m_service->SetStart(static_cast<Models::RefineSlot>(slot), *read.m_state);   // 표를 고칠 때와 같은 경로로 시작 상태 반영
                ++appliedCount;   // 반영 수 증가
                continue;   // 다음 부위
            }

            if (!skippedText.empty()) skippedText += SKIP_SEPARATOR;   // 앞에 건너뛴 부위가 있으면 구분
            skippedText += std::format(SKIPPED_PART_FORMAT, GetSlotName(static_cast<Models::RefineSlot>(slot)), read.m_skipReason);   // "부위(이유)" 추가
        }

        const std::wstring level{ FormatLevel(armory.m_itemAvgLevel) };   // 아이템 레벨 글자
        if (appliedCount == 0) m_lookupMessage = std::format(LOOKUP_NONE_FORMAT, m_lookupName, level, skippedText);   // 하나도 못 읽음
        else if (skippedText.empty()) m_lookupMessage = std::format(LOOKUP_DONE_FORMAT, m_lookupName, level);   // 모두 반영
        else m_lookupMessage = std::format(LOOKUP_SKIPPED_FORMAT, std::format(LOOKUP_DONE_FORMAT, m_lookupName, level), skippedText);   // 일부만 반영

        if (appliedCount > 0) MarkChanged(false);   // 저장 + 다시 계산 + 표 · 프리셋 갱신 (프리셋과 다르면 "직접" 상태)
    }
}
