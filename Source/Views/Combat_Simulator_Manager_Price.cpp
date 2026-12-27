module LostArkMultiTool.Views.CombatSimulatorManager;  // 전투력 시뮬레이터 매니저 모듈 구현 파일

// 전투력 시뮬레이터 매니저 중 골드당 전투력 순위: 보석 시세 조회(보석 최저가 탭과 함께 쓰는 보관함) · 순위 계산 · 안내 줄

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.APPConstants;  // 보석 티어 · 광휘 최고 레벨 상수 가져오기
import LostArkMultiTool.Core.BackgroundTask;  // 백그라운드 작업 모듈 가져오기
import LostArkMultiTool.Core.CharacterArmoryStore;  // 캐릭터 무기고 공용 저장소 가져오기
import LostArkMultiTool.Services.CombatEfficiency;  // 골드당 전투력 순위 계산 가져오기
import LostArkMultiTool.Core.CombatPhaseModel;  // 2부 전투력 상대 모델 가져오기
import LostArkMultiTool.Core.GemPriceCache;  // 보석 최저가 공용 보관함 가져오기
import LostArkMultiTool.Core.LocalTime;  // 현지 시간 모듈 가져오기
import LostArkMultiTool.Core.MarketAPI;  // 시장 API 모듈 가져오기
import LostArkMultiTool.Core.ToolContext;  // 도구 문맥 모듈 가져오기
import LostArkMultiTool.Models.CharacterArmory;  // 캐릭터 무기고 모델 가져오기
import LostArkMultiTool.Models.CombatPhaseData;  // 2부 수치 데이터 가져오기 (위상 · 보석 범위)
import LostArkMultiTool.Models.GemCatalog;  // 거래소 보석 이름 가져오기
import LostArkMultiTool.Models.InfusionData;  // 마력핵 시세 키 가져오기
import LostArkMultiTool.Models.RefineData;  // 재련 재료 시세 키 가져오기
import LostArkMultiTool.Models.RefinePlan;  // 재련 재료 시세 형식 가져오기
import LostArkMultiTool.Models.RateLimitState;  // 호출 한도 상태 모델 가져오기
import LostArkMultiTool.Views.CombatPhaseEditor;  // 2부 목록형 카드 편집기 가져오기
import LostArkMultiTool.Views.CombatSimulatorDisplay;  // 화면 글자 · 표 행 만들기 가져오기
import LostArkMultiTool.Views.CombatSimulatorView;  // 전투력 시뮬레이터 화면 가져오기
import LostArkMultiTool.Views.MaterialPriceProvider;  // 재료 시세 제공 인터페이스 가져오기

namespace LostArkMultiTool::Views  // 화면 네임스페이스 시작
{
    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        namespace Data = Models::CombatPhaseData;  // 2부 수치 데이터 네임스페이스 별칭

        // ===== 골드당 전투력 순위 카드 =====
        constexpr std::string_view RADIANT_GEM_TYPE{ "광휘" };   // 1 ~ 10레벨 보석 종류 이름 (GemCatalog)
        constexpr std::string_view STELLAR_GEM_TYPE{ "성휘" };   // 11 · 12레벨 보석 종류 이름 (GemCatalog)
        constexpr std::wstring_view PRICE_LIMIT_FORMAT{ L"호출 한도 부족, {} 이후 다시" };             // 호출 한도 때문에 건너뜀

        // 보석 레벨 → 거래소 이름 ("8레벨 광휘의 보석" · "11레벨 성휘의 보석", 조회 범위 7 ~ 12와 상관없이 1레벨부터)
        [[nodiscard]] std::string MakeGemItemName(int level)
        {
            const Models::GemType* type{ Models::GemCatalog::FindType(level <= Core::APPConstants::RADIANT_GEM_MAX_LEVEL ? RADIANT_GEM_TYPE : STELLAR_GEM_TYPE) };  // 레벨에 맞는 종류
            return type != nullptr ? Models::GemCatalog::MakeItemName(*type, level) : std::string{};  // 이름 (종류 표가 바뀌어 못 찾으면 빈 글자)
        }

        // 재련 재료 시세 (귀속재료 계산기가 받아 둔 값을 읽기만 함 → API 호출 없음, 모르는 재료는 0)
        [[nodiscard]] Models::RefinePrices ReadRefinePrices(const MaterialPriceProvider& provider)  // provider = 귀속재료 계산기 시세
        {
            Models::RefinePrices prices;  // 결과 (모두 0에서 시작)
            for (std::size_t index{}; index < Models::RefineData::MATERIAL_COUNT; ++index)  // 재료마다
            {
                const std::string_view key{ Models::RefineData::GetMaterialInfo(static_cast<Models::RefineData::RefineMaterial>(index)).m_rosterKey };  // 귀속재료 계산기 키
                if (!key.empty()) prices.m_prices[index] = provider.FindMaterialPrice(key).value_or(0.0);  // 1개 단가 (골드는 키가 없어 건너뜀)
            }
            return prices;  // 시세 반환
        }

        // 재련 재료 시세가 하나라도 없는지 (골드 제외)
        [[nodiscard]] bool IsRefinePriceMissing(const MaterialPriceProvider& provider)  // 하나라도 없으면 true
        {
            const Models::RefinePrices prices{ ReadRefinePrices(provider) };  // 지금 시세
            for (std::size_t index{}; index < Models::RefineData::MATERIAL_COUNT; ++index)  // 재료마다
            {
                if (index != Models::RefineData::ToIndex(Models::RefineData::RefineMaterial::MATERIAL_GOLD) && prices.m_prices[index] <= 0.0) return true;  // 시세 없는 재료
            }
            return false;  // 모두 있음
        }
    }

    // ===================== 골드당 전투력 순위 =====================

    // 지금 보석 레벨 · 한 단계 위 레벨의 최저가만 백그라운드로 조회 (오류는 카드 안내 줄에만)
    void CombatSimulatorManager::RequestGemPrices(bool isForced)
    {
        if (!m_view || m_armory == nullptr) return;  // 화면이 없거나 조회 전이면 무시
        if (m_gemPriceTask.IsRunning())  // 이미 조회 중이면
        {
            m_isGemPricePending = true;  // 끝난 뒤 모자란 레벨만 한 번 더
            return;  // 겹치지 않게 종료
        }

        const std::int64_t now{ Core::LocalTime::GetUnixSeconds() };  // 현재 시각(초)
        std::vector<int> levels{ Services::GetNeededGemLevels(m_current, m_armory->m_gemBounds) };  // 필요한 레벨 (중복 없음, 최대 12개)
        if (!isForced)  // 자동 조회면 최근에 받은 레벨은 뺌
        {
            const Core::GemPriceCache& cache{ *m_context->m_gemPrices };  // 보석 최저가 탭과 함께 쓰는 보관함
            std::erase_if(levels, [&cache, now](int level) { return cache.IsFresh(MakeGemItemName(level), now); });  // 10분이 안 지났으면 뺌
        }

        m_gemPriceError.reset();  // 이전 오류 지움
        if (!levels.empty())  // 부를 레벨이 있으면
        {
            const Models::RateLimitState rate{ m_context->m_marketAPI.GetRateLimit() };  // API 호출 한도 상태
            if (rate.CanAfford(static_cast<int>(levels.size()), now))  // 남은 호출이 충분하면
            {
                Core::MarketAPI* marketAPI{ &m_context->m_marketAPI };  // 시장 API 포인터 (백그라운드에서 사용)
                m_gemPriceTask.Start([marketAPI, levels = std::move(levels), stopToken = m_gemPriceStop.get_token()]  // 백그라운드로 하나씩 조회
                {
                    GemPriceFetch fetch;  // 조회 결과
                    try  // 조회 시도
                    {
                        for (const int level : levels)  // 레벨마다
                        {
                            const std::optional<std::int64_t> price{ marketAPI->GetLowestBuyPrice(MakeGemItemName(level), Core::APPConstants::GEM_TIER_4, stopToken) };  // 거래소 최저가
                            fetch.m_entries.push_back(GemPriceEntry{ MakeGemItemName(level), price, Core::LocalTime::GetUnixSeconds() });  // 받은 값 · 시각
                        }
                    }
                    catch (const std::exception& error)  // 통신 · 키 · 한도 · 중단 오류
                    {
                        fetch.m_error = error.what();  // 이유만 넘김 (그전까지 받은 값은 그대로 씀)
                    }
                    return fetch;  // 결과 반환
                });
            }
            else m_gemPriceError = std::format(PRICE_LIMIT_FORMAT, Core::LocalTime::FormatClock(rate.GetResetAtLocal().value_or(now)));  // 한도가 모자라면 안내만
        }
        RefreshEfficiencyNote();  // 안내 줄 · 버튼 상태 갱신
    }

    // 보석 시세 조회가 끝남 → 받은 값만 덮어씀 (못 받은 레벨은 이전 값 유지)
    void CombatSimulatorManager::FinishGemPrices()
    {
        GemPriceFetch fetch{ m_gemPriceTask.TakeResult() };  // 조회 결과 (예외는 안에서 글자로 바꿔 둠)
        for (const GemPriceEntry& entry : fetch.m_entries) m_context->m_gemPrices->Store(entry.m_itemName, entry.m_price, entry.m_fetchedAt);  // 받은 레벨 반영 (보석 최저가 탭도 함께 씀)
        m_gemPriceRevision = m_context->m_gemPrices->GetPriceRevision();  // 이 탭이 넣은 값은 아래에서 바로 반영
        m_gemUpdateRevision = m_context->m_gemPrices->GetUpdateRevision();  // 안내 줄도 함께
        if (fetch.m_error.has_value()) m_gemPriceError = ToCombatText(*fetch.m_error);  // 오류는 카드 안내 줄에
        m_isEfficiencyDirty = true;  // 순위 다시 계산

        if (m_isGemPricePending && !fetch.m_error.has_value())  // 조회 중에 다른 캐릭터를 조회했으면 (오류였으면 이어서 부르지 않음)
        {
            RequestGemPrices(false);  // 모자란 레벨만 더 조회
        }
        m_isGemPricePending = false;  // 처리 표시
    }

    // 보석 최저가 탭이 시세를 새로 받았으면 순위 · 안내 줄에 반영 (API 호출 없음)
    void CombatSimulatorManager::CheckSharedPrices()
    {
        const Core::GemPriceCache& cache{ *m_context->m_gemPrices };  // 공용 보관함
        if (cache.GetUpdateRevision() == m_gemUpdateRevision) return;  // 새로 받은 시세 없음
        m_gemUpdateRevision = cache.GetUpdateRevision();  // 번호 기억
        if (cache.GetPriceRevision() != m_gemPriceRevision) m_isEfficiencyDirty = true;  // 가격이 달라졌을 때만 순위를 다시 계산 (계산이 무거움)
        else RefreshEfficiencyNote();  // 시각만 바뀌었으면 안내 줄만
        m_gemPriceRevision = cache.GetPriceRevision();  // 번호 기억
    }

    // 순위 다시 계산: 현재 상태(목표 아님) + 보석 최저가 + 마력핵 · 재련 재료 시세 → 카드 행
    void CombatSimulatorManager::RefreshEfficiency()
    {
        m_isEfficiencyDirty = false;  // 처리 표시
        if (!m_view) return;  // 화면이 없으면 중단

        RefreshEfficiencyNote();  // 안내 줄 · 버튼 상태
        CombatEmptyText empty{ GetEfficiencyEmptyText(m_armory != nullptr) };  // 행이 없을 때 문구
        if (m_armory == nullptr)  // 조회 전이면
        {
            m_view->ShowEfficiency({}, std::move(empty.m_title), std::move(empty.m_hint));  // 조회 안내
            return;  // 처리 끝
        }

        Services::EfficiencyPrices prices;  // 계산에 쓸 시세
        for (int level{ Data::MIN_GEM_LEVEL }; level <= Data::MAX_GEM_LEVEL; ++level)  // 보석 레벨마다
        {
            const Core::CachedGemPrice* entry{ m_context->m_gemPrices->Find(MakeGemItemName(level)) };  // 받아 둔 시세
            if (entry != nullptr && entry->m_price.has_value()) prices.m_gemPrices.emplace(level, *entry->m_price);  // 매물이 있던 레벨만
        }
        for (std::size_t group{}; m_priceProvider != nullptr && group < prices.m_corePrices.size(); ++group)  // 보구 · 장신구 마력핵 (읽기만)
        {
            prices.m_corePrices[group] = m_priceProvider->FindMaterialPrice(Models::InfusionData::GetCoreMaterialKey(static_cast<Data::EnchantGroup>(group)));  // 묶음 마력핵 시세
        }

        if (m_priceProvider != nullptr) prices.m_refinePrices = ReadRefinePrices(*m_priceProvider);  // 재련 재료 (읽기만)

        const std::vector<Services::EfficiencyItem> items{ Services::BuildEfficiencyItems(m_current, m_armory->m_gemBounds, prices) };  // 순위 계산
        m_view->ShowEfficiency(BuildEfficiencyRows(items), std::move(empty.m_title), std::move(empty.m_hint));  // 카드 채우기 (행이 없으면 빈 상태 문구)
    }

    // 순위 카드 안내 줄 · 시세 갱신 버튼 상태
    void CombatSimulatorManager::RefreshEfficiencyNote()
    {
        if (!m_view) return;  // 화면이 없으면 중단

        CombatEfficiencyNote note{ .m_isSearched = m_armory != nullptr, .m_isBusy = m_gemPriceTask.IsRunning() };  // 안내 재료
        m_view->SetPriceRefresh(note.m_isBusy, note.m_isSearched);  // 버튼 상태 (조회 전이면 잠금)
        if (note.m_isSearched)  // 조회했으면 시세 상태까지
        {
            for (const int level : Services::GetNeededGemLevels(m_current, m_armory->m_gemBounds))  // 필요한 레벨마다
            {
                const Core::CachedGemPrice* entry{ m_context->m_gemPrices->Find(MakeGemItemName(level)) };  // 받아 둔 시세
                if (entry != nullptr) note.m_oldestPriceAt = std::min(note.m_oldestPriceAt.value_or(entry->m_fetchedAt), entry->m_fetchedAt);  // 더 오래된 시각
            }
            note.m_priceError = m_gemPriceError;  // 보석 시세 오류
            note.m_isCoreMissing = m_priceProvider == nullptr || std::ranges::any_of(m_current.m_slots, [this](const Core::PhaseSlot& slot)  // 낀 부위의 마력핵 시세가 하나라도 없는지
            {
                return !m_priceProvider->FindMaterialPrice(Models::InfusionData::GetCoreMaterialKey(slot.m_group)).has_value();  // 묶음 시세 확인
            });
            note.m_isRefineMissing = !m_current.m_refineParts.empty() && (m_priceProvider == nullptr || IsRefinePriceMissing(*m_priceProvider));  // 재련 부위가 있는데 재료 시세가 하나라도 없는지
        }
        m_view->SetEfficiencyNote(BuildEfficiencyNote(note), note.m_priceError.has_value());  // 안내 줄 반영 (오류면 강조)
    }
}
