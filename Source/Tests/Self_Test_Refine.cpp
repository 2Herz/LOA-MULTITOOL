module LostArkMultiTool.Core.SelfTest.Checks;  // 자체 검사 · 재련 · 귀속재료

import std;  // 표준 라이브러리
import LostArkMultiTool.Core.SelfTest.Support;  // 검사 공통 도구
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Core.APPExceptions;  // API 키 오류 문구 검사
import LostArkMultiTool.Models.RefineData;
import LostArkMultiTool.Services.JSONValue;
import LostArkMultiTool.Views.ArkGemFinderManager;  // 탭 매니저 헤드리스 생성 검사
import LostArkMultiTool.Views.EngravingFinderManager;  // 탭 매니저 헤드리스 생성 검사
import LostArkMultiTool.Views.RefineBookFinderManager;  // 탭 매니저 헤드리스 생성 검사
import LostArkMultiTool.Views.APIKeyDialog;  // API 키 정리 · 형식 검사
import LostArkMultiTool.Models.Character;  // 2부 재료 키 · 옛 재료 키 보존 검사
import LostArkMultiTool.Models.ItemData;  // 재료 수량
import LostArkMultiTool.Models.UserData;  // 메모리 저장소 검사용
import LostArkMultiTool.Models.MarketItem;  // 강화책 시세 검사용
import LostArkMultiTool.Models.RefineBookQuote;  // 강화책 정렬 결과
import LostArkMultiTool.Services.JSONDataRepository;  // 귀속재료 저장 변환 검사
import LostArkMultiTool.Services.JSONGemDataRepository;  // 보석 저장 변환 검사
import LostArkMultiTool.Services.CombatSimulatorStore;  // 전투력 시뮬레이터 저장 변환 검사
import LostArkMultiTool.Services.InfusionCalculator;  // 마력 주입 계산 검사
import LostArkMultiTool.Core.DataRepository;  // 메모리 저장소 (파일에 쓰지 않음)
import LostArkMultiTool.Services.AssetCalculationService;  // 재료 시세 요청 수 검사
import LostArkMultiTool.Services.MarketRefineBookPriceService;  // 강화책 정렬 검사
import LostArkMultiTool.Core.GemDataRepository;  // 메모리 보석 저장소
import LostArkMultiTool.Models.RefinePlan;  // 재련 입력 · 결과 형식
import LostArkMultiTool.Services.RefineCalculator;  // 재련 계산
import LostArkMultiTool.Services.MarketRefineSimulationService;  // 재련 시세 갱신 검사

namespace LostArkMultiTool::Core::SelfTest  // 자체 검사 네임스페이스
{
    namespace Refine = Models::RefineData;                    // 재련 표

    namespace  // 이 파일에서만 쓰는 상수 · 도우미
    {
        // 메모리에만 있는 저장소 (파일을 읽거나 쓰지 않음)
        class MemoryRepository final : public Core::DataRepository
        {
        public:
            [[nodiscard]] Models::UserData& GetData() override { return m_data; }                                   // 데이터
            [[nodiscard]] const Models::UserData& GetData() const override { return m_data; }                       // 데이터 (읽기)
            [[nodiscard]] const std::optional<std::string>& GetLoadWarning() const noexcept override { return m_warning; }   // 경고 없음
            void Save() override {}                                                                                  // 저장하지 않음

        private:
            Models::UserData m_data;               // 메모리 데이터
            std::optional<std::string> m_warning;  // 읽기 경고 (항상 없음)
        };
    }

    // 2부 귀속재료 (12/23): 재료 키 표 · 옛 키 보존 · 시세 요청 수
    void CheckMaterialsSecondUpdate(Reporter& reporter)
    {
        constexpr std::size_t EXPECTED_COLUMNS{ 8 };           // 구분 + 재료 7
        constexpr double LEGACY_DEST_AMOUNT{ 100.0 };          // 옛 파일의 Dest 수량
        constexpr double SHARD_AMOUNT{ 7.0 };                  // Shard 수량
        constexpr int EXPECTED_REQUESTS{ 14 };                 // 확인된 재료 7종 × (검색 1 + 통계 1)
        const bool isColumns{ Core::APPConstants::MAT_COLUMN_COUNT == EXPECTED_COLUMNS && Core::APPConstants::MAT_KEYS.size() == EXPECTED_COLUMNS
            && Core::APPConstants::MAT_KEYS[1] == "LifeDest" && Core::APPConstants::MAT_KEYS[5] == "Needle"
            && Core::APPConstants::MAT_KEYS[6] == "AccCore" && Core::APPConstants::MAT_KEYS[7] == "RelicCore"
            && !std::ranges::contains(Core::APPConstants::MAT_KEYS, std::string_view{ "Shard" }) };   // 열 8개 (운파 열 없음)
        const bool isLegacyKeys{ Core::APPConstants::LEGACY_MAT_COUNT == Core::APPConstants::LEGACY_MAT_KEYS.size() && std::ranges::contains(Core::APPConstants::LEGACY_MAT_KEYS, std::string_view{ "Dest" })
            && std::ranges::contains(Core::APPConstants::LEGACY_MAT_KEYS, std::string_view{ "Yong" })
            && std::ranges::contains(Core::APPConstants::LEGACY_MAT_KEYS, std::string_view{ "Shard" }) };   // 옛 7키 보존 목록 (Shard 포함)
        reporter.Check(isColumns && isLegacyKeys, "2부 재료 키 (열 8개 · LifeDest ... RelicCore · 옛 7키(Shard 포함) 보존 목록)");

        // 옛 재료 키 JSON ("Yong": null 포함)은 읽힘
        bool isParsed{};   // 해석 성공 여부
        try
        {
            const Services::JSONValue root{ Services::ParseJSONText(R"({"Dest":{"TopQty":100},"Yong":null,"Shard":{"TopQty":7}})") };   // 옛 재료 묶음
            isParsed = root.GetType() == Services::JSONType::OBJECT_VALUE && root.FindMember("Dest").FindMember("TopQty").GetNumber() == LEGACY_DEST_AMOUNT
                && root.FindMember("Yong").GetType() == Services::JSONType::NULL_VALUE;   // 값 확인
        }
        catch (const std::exception&)
        {
            isParsed = false;   // 해석 실패
        }

        // 옛 키 보존: Dest 100 · Shard 7을 넣어도 새 키(LifeDest 0)가 생기고 옛 키(Dest 100)가 남음
        Models::Character character;   // 새 캐릭터
        std::unordered_map<std::string, Models::ItemData> materials;   // 옛 파일에서 읽은 재료 (Yong 없음)
        Models::ItemData destItem;     // Dest 100
        destItem.SetTopQty(LEGACY_DEST_AMOUNT);
        Models::ItemData shardItem;    // Shard 7
        shardItem.SetTopQty(SHARD_AMOUNT);
        materials.emplace("Dest", destItem);
        materials.emplace("Shard", shardItem);
        character.SetMaterials(std::move(materials));   // 빠진 키는 채워짐
        const bool isKept{ character.GetMaterial("LifeDest").GetTopQty() == 0.0 && character.GetMaterial("Dest").GetTopQty() == LEGACY_DEST_AMOUNT
            && character.GetMaterial("Yong").GetTopQty() == 0.0 && character.GetMaterial("Shard").GetTopQty() == SHARD_AMOUNT };   // 보존
        reporter.Check(isParsed && isKept, "옛 재료 키 JSON 읽기 · 보존 (Dest 100 유지 · LifeDest 0 · Yong null 허용)", std::format("{} · {}", isParsed, isKept));

        // MAT_KEYS · LEGACY_MAT_KEYS 전부 읽기 예외 없음 (새 캐릭터 · 옛 파일에서 읽은 캐릭터 둘 다)
        bool isReadable{ true };   // 예외 없음
        try
        {
            const Models::Character freshCharacter;   // 새 캐릭터
            for (const std::string_view key : Core::APPConstants::MAT_KEYS)
            {
                if (key.empty()) continue;   // 구분 열
                static_cast<void>(freshCharacter.GetMaterial(key));       // 새 캐릭터
                static_cast<void>(character.GetMaterial(key));            // 옛 파일 캐릭터
            }
            for (const std::string_view key : Core::APPConstants::LEGACY_MAT_KEYS)
            {
                static_cast<void>(freshCharacter.GetMaterial(key));       // 새 캐릭터
                static_cast<void>(character.GetMaterial(key));            // 옛 파일 캐릭터
            }
        }
        catch (const std::exception&)
        {
            isReadable = false;   // 키가 빠져 있음
        }
        reporter.Check(isReadable, "재료 키 전부 GetMaterial 읽기 예외 없음 (MAT_KEYS · LEGACY_MAT_KEYS)");

        // 시세 요청 수: 이름이 확인된 재료만 조회
        MemoryRepository repository;   // 메모리 저장소
        const Services::AssetCalculationService service{ repository };   // 재료 자산 서비스
        reporter.Check(service.GetRequestCount() == EXPECTED_REQUESTS, "재료 시세 요청 수 (확인된 재료 7종 = 14)", std::format("{}", service.GetRequestCount()));
    }

    // 강화책 (12/23): 위대한 불씨 · 바늘만 남기고 정확한 이름 먼저 정렬
    void CheckRefineBookSecondUpdate(Reporter& reporter)
    {
        constexpr std::size_t EXPECTED_QUOTES{ 3 };   // 야금술 빼고 3개
        Services::MarketRefineBookPriceService service;   // 강화책 시세 서비스
        std::vector<Models::MarketItem> items;            // 거래소 응답 (메모리)
        for (const std::string_view name : { "야금술 : 업화 [15-18]", "위대한 바늘", "위대한 불씨 (귀속)", "위대한 불씨" })
        {
            Models::MarketItem item;
            item.m_name = std::string{ name };   // 이름
            items.push_back(std::move(item));
        }
        service.ApplyQuotes(std::move(items));   // 정리
        const auto& quotes{ service.GetQuotes() };   // 결과
        const bool isSorted{ quotes.size() == EXPECTED_QUOTES && quotes[0].m_item.m_name == "위대한 불씨" && quotes[1].m_item.m_name == "위대한 불씨 (귀속)"
            && quotes[2].m_item.m_name == "위대한 바늘" };   // 불씨 → 불씨(귀속) → 바늘
        reporter.Check(isSorted, "강화책 정렬 (야금술 버림 · 불씨 → 불씨(귀속) → 바늘)", std::format("{}개", quotes.size()));
    }

    // 4. 자산 계산: 재료 7종만 · 묶음 아님 · 한 재료 실패는 나머지 반영 · API 오류는 위로
    void CheckAssetFetch(Reporter& reporter)
    {
        constexpr int EXPECTED_REQUESTS{ 14 };               // 재료 7종 × 2
        constexpr std::size_t EXPECTED_CALLS{ 7 };           // GetPrice 호출 수
        constexpr std::size_t EXPECTED_KEYS_AFTER_FAIL{ 6 }; // 하나 실패 뒤 반영된 재료 수
        constexpr std::string_view SHARD_NAME{ "운명의 파편 주머니" };   // 거래소에 없는 재료
        const std::array<std::string_view, EXPECTED_CALLS> expectedNames{ "생명의 파괴석", "생명의 수호석", "루멘테르 융화 재료", "위대한 불씨", "위대한 바늘", "장신구 마력핵", "보구 마력핵" };   // 조회해야 할 이름

        MemoryRepository repository;                                       // 메모리 저장소
        Services::AssetCalculationService service{ repository };           // 자산 서비스
        FakeMarketAPI api;                                                 // 가짜 API
        service.FetchMarketPrices(api);                                    // 시세 갱신
        bool isNames{ api.m_priceCalls.size() == EXPECTED_CALLS };         // 호출 7번
        bool isNoBundle{ true };                                           // 묶음 아님
        bool isNoShard{ true };                                            // 파편 주머니 호출 없음
        for (const FakeMarketAPI::PriceCall& call : api.m_priceCalls)      // 호출마다
        {
            isNames = isNames && std::ranges::contains(expectedNames, std::string_view{ call.m_name });   // 기대 이름 안
            isNoBundle = isNoBundle && !call.m_isBundle;                   // 묶음 false
            isNoShard = isNoShard && call.m_name != SHARD_NAME && !call.m_isShard;   // 파편 주머니 아님
        }
        reporter.Check(service.GetRequestCount() == EXPECTED_REQUESTS && isNames && isNoBundle && isNoShard, "2부 자산 계산 · 요청 수 14 · 재료 7종만 · 묶음 아님 · 파편 주머니 호출 없음",
            std::format("요청 수 {} · 호출 {}번", service.GetRequestCount(), api.m_priceCalls.size()));   // 결과

        // 한 재료가 runtime_error → 나머지 6개 반영
        MemoryRepository failRepository;                                   // 메모리 저장소
        Services::AssetCalculationService failService{ failRepository };   // 자산 서비스
        FakeMarketAPI failApi;                                             // 가짜 API
        failApi.m_runtimeFailName = "위대한 불씨";                          // 이 재료만 실패
        failService.FetchMarketPrices(failApi);                            // 시세 갱신 (예외 없이 끝나야 함)
        const auto topPrices{ failService.GetTopPrices() };                // 반영된 단가
        reporter.Check(topPrices.size() == EXPECTED_KEYS_AFTER_FAIL && !topPrices.contains("Ember") && topPrices.contains("Needle"), "2부 자산 계산 · 한 재료 시세 없음이어도 나머지 6개 반영", std::format("{}개", topPrices.size()));   // 결과

        // APIRequestException은 위로 전달
        MemoryRepository throwRepository;                                  // 메모리 저장소
        Services::AssetCalculationService throwService{ throwRepository }; // 자산 서비스
        FakeMarketAPI throwApi;                                            // 가짜 API
        throwApi.m_requestFailName = "생명의 수호석";                       // 이 재료에서 요청 오류
        bool isPropagated{};                                               // 위로 전달됐는지
        try { throwService.FetchMarketPrices(throwApi); }                  // 시세 갱신
        catch (const APIRequestException&) { isPropagated = true; }        // 기대한 오류
        reporter.Check(isPropagated && !throwService.HasPrices(), "2부 자산 계산 · APIRequestException은 위로 전달 (부분 반영 없음)", std::format("{}", isPropagated));   // 결과
    }

    // ===== 재련 시뮬레이터 2부 슬롯 재련 (확률표 · 장인의 기운 · 몬테카를로 · 시세 5종) =====
    void CheckRefineTables(Reporter& reporter)
    {
        // 확률 구간 7개 (시작 단계 범위 → 만분율)
        struct RateBand
        {
            int m_first;   // 구간 첫 시작 단계
            int m_last;    // 구간 마지막 시작 단계
            int m_rate;    // 기대 성공 확률 (만분율)
        };
        constexpr std::size_t BAND_COUNT{ 7 };   // 구간 수
        constexpr std::array<RateBand, BAND_COUNT> BANDS{ { { 0, 4, 3000 }, { 5, 10, 2000 }, { 11, 12, 1000 }, { 13, 15, 800 }, { 16, 18, 600 }, { 19, 21, 300 }, { 22, 24, 150 } } };   // 정재 제보 표
        constexpr int LAST_FROM_STAGE{ 24 };      // 마지막 시작 단계 (24 → 25)
        constexpr int OUT_OF_RANGE_HIGH{ 25 };    // 범위 밖 (시작 단계로는 불가)
        constexpr int OUT_OF_RANGE_LOW{ -1 };     // 범위 밖
        constexpr int SUPPORT_FACTOR{ 2 };        // 선택 재료 배수

        int wrongRates{};      // 틀린 단계 수
        int checkedStages{};   // 확인한 단계 수
        for (const RateBand& band : BANDS)   // 구간마다
        {
            for (int stage{ band.m_first }; stage <= band.m_last; ++stage)   // 구간 안 단계마다
            {
                ++checkedStages;                                               // 확인 수
                if (Refine::GetSuccessRate(stage, false) != band.m_rate) ++wrongRates;   // 확률이 다름
            }
        }
        const bool isOutside{ Refine::GetSuccessRate(OUT_OF_RANGE_HIGH, false) == 0 && Refine::GetSuccessRate(OUT_OF_RANGE_LOW, false) == 0 };   // 범위 밖은 0
        reporter.Check(checkedStages == LAST_FROM_STAGE + 1 && wrongRates == 0 && isOutside, "재련 확률표 (0 ~ 24단계 7구간 · 25 · -1은 0)", std::format("{}단계 · 틀림 {}", checkedStages, wrongRates));   // 결과

        int wrongSupport{};   // 선택 재료가 2배가 아닌 단계 수
        for (int stage{ OUT_OF_RANGE_LOW }; stage <= OUT_OF_RANGE_HIGH; ++stage)   // 범위 밖 포함 전부
        {
            if (Refine::GetSuccessRate(stage, true) != SUPPORT_FACTOR * Refine::GetSuccessRate(stage, false)) ++wrongSupport;   // 2배 확인
        }
        reporter.Check(wrongSupport == 0, "재련 선택 재료 확률 2배 (모든 단계)", std::format("틀림 {}", wrongSupport));   // 결과

        // 장기백 · 기대 시도
        struct TryCase
        {
            int m_rate;           // 성공 확률 (만분율)
            int m_maxTries;       // 기대 장기백
            double m_expected;    // 기대 시도 수
            double m_tolerance;   // 허용 오차
        };
        constexpr std::size_t TRY_CASE_COUNT{ 7 };   // 확률 종류 수
        constexpr double TIGHT_TOLERANCE{ 0.001 };   // 일반 허용 오차
        constexpr double LOOSE_TOLERANCE{ 0.01 };    // 1.5% 허용 오차
        constexpr std::array<TryCase, TRY_CASE_COUNT> TRY_CASES{ { { 3000, 5, 2.7731, TIGHT_TOLERANCE }, { 2000, 6, 3.6893, TIGHT_TOLERANCE }, { 1000, 11, 6.8619, TIGHT_TOLERANCE },
            { 800, 14, 8.6099, TIGHT_TOLERANCE }, { 600, 18, 11.1947, TIGHT_TOLERANCE }, { 300, 35, 21.854, TIGHT_TOLERANCE }, { 150, 68, 42.81, LOOSE_TOLERANCE } } };   // 세라 B 계산값
        std::string tryFailures;   // 틀린 것
        for (const TryCase& testCase : TRY_CASES)   // 확률마다
        {
            const int maxTries{ Services::RefineCalculator::CalculateMaxTries(testCase.m_rate) };                    // 장기백
            const double expected{ Services::RefineCalculator::CalculateExpectedTries(testCase.m_rate) };            // 기대 시도
            if (maxTries != testCase.m_maxTries || std::abs(expected - testCase.m_expected) > testCase.m_tolerance)   // 다름
            {
                tryFailures += std::format(" [{}: 장기백 {} (정답 {}) · 기대 {:.4f} (정답 {})]", testCase.m_rate, maxTries, testCase.m_maxTries, expected, testCase.m_expected);   // 기록
            }
        }
        reporter.Check(tryFailures.empty(), "재련 장기백 · 기대 시도 (3000 ~ 150)", tryFailures);   // 결과

        // 한 슬롯 0 → 25 · 선택 재료 없음 · 비용표 전부 0
        constexpr double FULL_EXPECTED{ 303.1 };      // 0 → 25 기대 시도 합
        constexpr double FULL_TOLERANCE{ 0.2 };       // 허용 오차
        constexpr int FULL_MAX_TRIES{ 488 };          // 0 → 25 장기백 합
        constexpr int FULL_MISSING_STAGES{ 25 };      // 비용 미입력 단계 수
        Models::RefineRequest request;   // 입력 (나머지 슬롯은 0 → 0이라 계산 대상 아님)
        Models::RefineSlotSetting& weapon{ request.m_slots[static_cast<std::size_t>(Models::RefineSlot::SLOT_WEAPON)] };   // 무기 슬롯
        weapon.m_start = Refine::MIN_STAGE;    // 0단계부터
        weapon.m_target = Refine::MAX_STAGE;   // 25단계까지
        const Models::RefineCostTable emptyCosts{};          // 비용표 전부 0
        const Models::RefinePrices noPrices{};               // 시세 없음
        const Models::MaterialAmounts noHoldings{};          // 보유 없음
        const Models::RefineResult full{ Services::RefineCalculator::Calculate(request, emptyCosts, noPrices, noHoldings) };   // 계산
        const Models::RefineSlotResult& weaponResult{ full.m_slots[static_cast<std::size_t>(Models::RefineSlot::SLOT_WEAPON)] };   // 무기 결과
        reporter.Check(full.m_failure == Models::RefineFailure::FAILURE_NONE && std::abs(weaponResult.m_expectedTries - FULL_EXPECTED) <= FULL_TOLERANCE && weaponResult.m_maxTries == FULL_MAX_TRIES,
            "재련 한 슬롯 0 → 25 (기대 시도 ≈ 303.1 · 장기백 합 488)", std::format("기대 {:.3f} · 장기백 {}", weaponResult.m_expectedTries, weaponResult.m_maxTries));   // 결과
        reporter.Check(!full.m_totalCost.has_value() && full.m_missingCostStages == FULL_MISSING_STAGES && full.m_distribution.m_meanTries > 0.0 && !full.m_distribution.m_meanCost.has_value(),
            "재련 비용표 전부 0 (총 골드 없음 · 비용 미입력 25단계 · 시도 분포는 있음 · 평균 골드 없음)", std::format("미입력 {}", full.m_missingCostStages));   // 결과

        // 비용 입력: 무기 구간 0에 1회 골드 100 → 0 → 1 기대 골드 = 100 × 2.7731
        constexpr double ONE_STAGE_GOLD{ 100.0 };        // 1회 시도 골드
        constexpr double ONE_STAGE_EXPECTED{ 277.31 };   // 기대 골드
        constexpr double ONE_STAGE_TOLERANCE{ 0.05 };    // 허용 오차
        constexpr double GOLD_UNIT_PRICE{ 1.0 };         // 골드 1은 1골드
        Models::RefineCostTable costs{};                 // 비용표
        costs[Refine::ToKindIndex(Refine::EquipmentKind::KIND_WEAPON)][0].m_amounts[static_cast<std::size_t>(Models::RefineCostField::FIELD_GOLD)] = ONE_STAGE_GOLD;   // 구간 0 골드
        Models::RefinePrices goldPrices{};               // 골드 단가
        goldPrices.m_prices[Refine::ToIndex(Refine::RefineMaterial::MATERIAL_GOLD)] = GOLD_UNIT_PRICE;   // 골드 = 1
        Models::RefineRequest oneStage;                  // 0 → 1 입력
        oneStage.m_slots[static_cast<std::size_t>(Models::RefineSlot::SLOT_WEAPON)].m_target = 1;   // 목표 1단계
        const Models::RefineResult oneResult{ Services::RefineCalculator::Calculate(oneStage, costs, goldPrices, noHoldings) };   // 계산
        reporter.Check(oneResult.m_totalCost.has_value() && std::abs(*oneResult.m_totalCost - ONE_STAGE_EXPECTED) <= ONE_STAGE_TOLERANCE,
            "재련 비용 입력 (무기 구간 0 골드 100 → 0 → 1 기대 골드 ≈ 277.31)", oneResult.m_totalCost.has_value() ? std::format("{:.3f}", *oneResult.m_totalCost) : std::string{ "없음" });   // 결과

        // 실패 이유
        Models::RefineRequest regression;   // 목표 < 현재
        Models::RefineSlotSetting& regressionSlot{ regression.m_slots[static_cast<std::size_t>(Models::RefineSlot::SLOT_WEAPON)] };   // 무기 슬롯
        regressionSlot.m_start = 5;    // 현재 5
        regressionSlot.m_target = 3;   // 목표 3
        Models::RefineRequest noSlot;       // 선택한 슬롯 없음
        for (Models::RefineSlotSetting& slot : noSlot.m_slots) { slot.m_isSelected = false; slot.m_target = 1; }   // 전부 선택 해제
        const Models::RefineRequest sameStage;   // 모두 목표 = 현재 (0 = 0)
        const bool isFailureOk{ Services::RefineCalculator::Calculate(regression, emptyCosts, noPrices, noHoldings).m_failure == Models::RefineFailure::FAILURE_REGRESSION
            && Services::RefineCalculator::Calculate(noSlot, emptyCosts, noPrices, noHoldings).m_failure == Models::RefineFailure::FAILURE_NO_SLOT
            && Services::RefineCalculator::Calculate(sameStage, emptyCosts, noPrices, noHoldings).m_failure == Models::RefineFailure::FAILURE_NO_SLOT };   // 세 경우
        reporter.Check(isFailureOk, "재련 계산 실패 이유 (목표 < 현재 = 되돌림 · 포함 슬롯 없음 · 목표 = 현재 = 슬롯 없음)");   // 결과

        // 고정 시드: 같은 입력은 같은 분포 · 10% ≤ 중앙 ≤ 90% ≤ 장기백 합
        const Models::RefineResult again{ Services::RefineCalculator::Calculate(request, emptyCosts, noPrices, noHoldings) };   // 같은 입력 다시
        const Models::RefineDistribution& first{ full.m_distribution };   // 첫 결과
        const Models::RefineDistribution& second{ again.m_distribution }; // 두 번째 결과
        const bool isSame{ first.m_meanTries == second.m_meanTries && first.m_luckyTries == second.m_luckyTries && first.m_medianTries == second.m_medianTries && first.m_unluckyTries == second.m_unluckyTries };   // 같은 분포
        const bool isOrdered{ first.m_luckyTries <= first.m_medianTries && first.m_medianTries <= first.m_unluckyTries && first.m_unluckyTries <= full.m_maxTries };   // 순서
        reporter.Check(isSame && isOrdered, "재련 몬테카를로 (같은 입력 = 같은 분포 · 10% ≤ 중앙 ≤ 90% ≤ 장기백 합)",
            std::format("{} · {} · {} · 장기백 {}", first.m_luckyTries, first.m_medianTries, first.m_unluckyTries, full.m_maxTries));   // 결과

        // 시세 갱신 1회 = GetPrice 5번 (골드 제외, 가짜 API)
        constexpr std::size_t EXPECTED_PRICE_CALLS{ 5 };   // 재료 5종
        const Services::MarketRefineSimulationService service;   // 재련 시뮬레이터 모델 (읽기만, 저장 안 함)
        FakeMarketAPI api;                                        // 가짜 API
        const auto quotes{ service.FetchPrices(api) };            // 시세 갱신
        reporter.Check(api.m_priceCalls.size() == EXPECTED_PRICE_CALLS && quotes.size() == EXPECTED_PRICE_CALLS, "재련 시세 갱신 1회 = GetPrice 5번 (골드 제외)", std::format("{}번 · 시세 {}건", api.m_priceCalls.size(), quotes.size()));   // 결과
    }

    // 귀속재료 계산기: 재료 가치 = (상위 + 하위) × 단가 (불러올 때 합치는 함수는 파일 안 전용이라 직접 못 부름)
    void CheckMaterialValue(Reporter& reporter)
    {
        constexpr double TOP_AMOUNT{ 3.0 };          // 상위 수량
        constexpr double BOTTOM_AMOUNT{ 2.0 };       // 하위 수량
        constexpr double UNIT_PRICE{ 10.0 };         // 단가
        constexpr double EXPECTED_VALUE{ 50.0 };     // (3 + 2) × 10
        constexpr double HALF_TOP{ 1.0 };            // 소수 단가 확인용 상위 수량
        constexpr double HALF_BOTTOM{ 1.0 };         // 소수 단가 확인용 하위 수량
        constexpr double HALF_PRICE{ 10.5 };         // 소수 단가
        constexpr double HALF_EXPECTED{ 21.0 };      // floor((1 + 1) × 10.5), 따로 내림하면 20
        const std::string_view characterName{ "테스트" };   // 캐릭터 이름
        const auto valueOf{ [&characterName](double top, double bottom, double price)
        {
            MemoryRepository repository;                                      // 메모리 저장소
            Models::Character character;                                      // 캐릭터
            character.GetMaterial("LifeDest").SetTopQty(top);                 // 상위 수량
            character.GetMaterial("LifeDest").SetBottomQty(bottom);           // 하위 수량
            std::unordered_map<std::string, Models::Character> characters;    // 캐릭터 목록
            characters.emplace(std::string{ characterName }, std::move(character));   // 추가
            repository.GetData().SetCharacters(std::move(characters));        // 저장소에 넣음
            Services::AssetCalculationService service{ repository };          // 자산 서비스
            FakeMarketAPI api;                                                // 가짜 API
            api.m_price = price;                                              // 모든 재료 같은 단가
            service.FetchMarketPrices(api);                                   // 단가 갱신
            service.CalculateCharacterAssets(characterName);                  // 재료 가치 계산
            const Models::ItemData& item{ repository.GetData().FindCharacter(characterName)->GetMaterial("LifeDest") };   // 결과 재료
            return item.GetCalculatedTopValue() + item.GetCalculatedBotValue();   // 가치 합
        } };
        const double plainValue{ valueOf(TOP_AMOUNT, BOTTOM_AMOUNT, UNIT_PRICE) };         // 3 · 2 · 10
        const double halfValue{ valueOf(HALF_TOP, HALF_BOTTOM, HALF_PRICE) };              // 1 · 1 · 10.5
        reporter.Check(plainValue == EXPECTED_VALUE && halfValue == HALF_EXPECTED, "귀속재료 재료 가치 = (상위 + 하위) × 단가 (3 · 2 · 10 = 50 · 1 · 1 · 10.5 = 21)", std::format("{} · {}", plainValue, halfValue));   // 결과
    }
}
