module LostArkMultiTool.Services.RefineCalculator;

import std;
import LostArkMultiTool.Models.RefineData;
import LostArkMultiTool.Models.RefinePlan;

namespace LostArkMultiTool::Services::RefineCalculator
{
    namespace
    {
        namespace RefineData = Models::RefineData;   // 재련 표 별칭
        using RefineData::EquipmentKind;
        using RefineData::RefineMaterial;

        // ===== 시뮬레이션 =====
        constexpr int SIMULATION_TRIAL_COUNT{ 10'000 };                  // 몬테카를로 반복 수 (백그라운드 계산 1초 안쪽)
        constexpr std::uint64_t SIMULATION_SEED{ 0x5EED'2026'1223ULL };  // 고정 시드 (같은 입력이면 같은 분포 → QA 재현)
        constexpr double LUCKY_PERCENTILE{ 0.10 };                       // 운 좋은 10%
        constexpr double MEDIAN_PERCENTILE{ 0.50 };                      // 중앙값
        constexpr double UNLUCKY_PERCENTILE{ 0.90 };                     // 운 나쁜 10%
        constexpr double GOLD_UNIT_PRICE{ 1.0 };                         // 골드 1 = 1골드

        // 단계 하나를 시뮬레이션에서 빨리 돌리기 위한 값
        struct StageRule
        {
            int m_successRate{};   // 1회 성공 확률 (만분율)
            int m_gain{};          // 실패 1회 장인의 기운 (RefineData::ARTISAN_ENERGY_FULL이 100%)
        };

        // 백분위 위치의 값 (정렬된 목록, 비면 기본값)
        template <typename T>
        [[nodiscard]] T PickPercentile(const std::vector<T>& sorted, double percentile)
        {
            if (sorted.empty()) return T{};   // 빈 목록
            const double position{ percentile * static_cast<double>(sorted.size() - 1) };   // 0 ~ 마지막 번호 사이 위치
            const std::size_t index{ static_cast<std::size_t>(std::llround(position)) };       // 가장 가까운 번호
            return sorted[std::min(index, sorted.size() - 1)];                                  // 경계 검사
        }

        // 시뮬레이션 결과 (시도 수 · 골드 목록) → 분포
        [[nodiscard]] Models::RefineDistribution MakeDistribution(std::vector<int> tries, std::vector<double> costs)   // 목록을 정렬해서 쓰므로 값으로 받음
        {
            Models::RefineDistribution distribution;   // 채울 분포
            if (tries.empty()) return distribution;   // 시뮬레이션 없음

            std::ranges::sort(tries);   // 백분위용 정렬
            const double triesSum{ std::accumulate(tries.begin(), tries.end(), 0.0) };   // 합계 (double로 넘침 방지)
            distribution.m_meanTries = triesSum / static_cast<double>(tries.size());   // 평균
            distribution.m_luckyTries = PickPercentile(tries, LUCKY_PERCENTILE);       // 10%
            distribution.m_medianTries = PickPercentile(tries, MEDIAN_PERCENTILE);     // 50%
            distribution.m_unluckyTries = PickPercentile(tries, UNLUCKY_PERCENTILE);   // 90%

            if (costs.empty()) return distribution;   // 골드 목록이 없으면 시도 수만
            std::ranges::sort(costs);   // 백분위용 정렬
            distribution.m_meanCost = std::accumulate(costs.begin(), costs.end(), 0.0) / static_cast<double>(costs.size());   // 평균 골드
            distribution.m_luckyCost = PickPercentile(costs, LUCKY_PERCENTILE);       // 10% 골드
            distribution.m_medianCost = PickPercentile(costs, MEDIAN_PERCENTILE);     // 50% 골드
            distribution.m_unluckyCost = PickPercentile(costs, UNLUCKY_PERCENTILE);   // 90% 골드
            return distribution;
        }

        // 재료 1개의 골드 환산 단가 (귀속 여부와 상관없음 → 귀속은 살 수량에서만 반영)
        [[nodiscard]] double GetUnitPrice(const Models::RefinePrices& prices, RefineMaterial material) noexcept   // 1개당 골드
        {
            return material == RefineMaterial::MATERIAL_GOLD ? GOLD_UNIT_PRICE : prices.m_prices[RefineData::ToIndex(material)];   // 골드는 항상 1
        }

        // 재료 묶음 → 골드 환산 (보유 반영 전)
        [[nodiscard]] double GetMaterialCost(const Models::MaterialAmounts& amounts, const Models::RefinePrices& prices) noexcept   // 재료마다 수량 × 단가를 더함
        {
            double cost{};   // 합계
            for (std::size_t index{}; index < RefineData::MATERIAL_COUNT; ++index)   // 재료마다
            {
                cost += amounts[index] * GetUnitPrice(prices, static_cast<RefineMaterial>(index));   // 수량 × 단가
            }
            return cost;   // 골드 합계 돌려줌
        }

        // 비용이 드는데 시세가 없는 재료가 있는지
        [[nodiscard]] bool HasMissingPrice(const Models::MaterialAmounts& amounts, const Models::RefinePrices& prices) noexcept   // amounts = 비용이 드는 수량
        {
            for (std::size_t index{}; index < RefineData::MATERIAL_COUNT; ++index)   // 재료마다
            {
                if (amounts[index] > 0.0 && GetUnitPrice(prices, static_cast<RefineMaterial>(index)) <= 0.0) return true;   // 시세 0인 재료를 씀
            }
            return false;   // 모두 시세가 있음
        }

        // 필요한 재료 묶음 → 비용을 내야 하는 수량 묶음 (귀속 재료만 보유를 뺌)
        [[nodiscard]] Models::MaterialAmounts GetPurchaseAmounts(const Models::MaterialAmounts& needed, const Models::RefinePrices& prices,   // needed = 모든 슬롯의 소모 합계
            const Models::MaterialAmounts& holdings) noexcept   // 보유는 모든 슬롯이 함께 쓰는 재고
        {
            Models::MaterialAmounts purchases{};   // 결과
            for (std::size_t index{}; index < RefineData::MATERIAL_COUNT; ++index)   // 재료마다
            {
                purchases[index] = GetPurchaseAmount(needed[index], holdings[index], prices.m_isBound[index]);   // 재료별 규칙
            }
            return purchases;   // 재료별 구매 수량 돌려줌
        }

        // 슬롯 하나 시뮬레이션 1회: 단계마다 성공할 때까지 시도 (장인의 기운 100%면 확정 성공) → 단계별 시도 수를 stageTries에 기록
        void SimulateSlot(const std::vector<StageRule>& rules, std::mt19937_64& random, std::uniform_int_distribution<int>& roll, std::vector<int>& stageTries)
        {
            stageTries.assign(rules.size(), 0);   // 단계별 시도 수 초기화
            for (std::size_t stage{}; stage < rules.size(); ++stage)   // 단계를 차례로
            {
                const StageRule& rule{ rules[stage] };   // 이 단계 규칙
                int energy{};   // 장인의 기운 (성공하면 다음 단계에서 0부터)
                int tries{};    // 시도 수
                while (true)
                {
                    ++tries;   // 한 번 시도
                    if (energy >= RefineData::ARTISAN_ENERGY_FULL) break;   // 기운 100% → 확정 성공
                    if (roll(random) < rule.m_successRate) break;           // 확률 성공 (0 ~ 9999 중 rate 미만)
                    energy += rule.m_gain;                                  // 실패 → 기운 누적
                }
                stageTries[stage] = tries;   // 기록
            }
        }

        // 입력 확인: 목표가 현재보다 낮은 선택 슬롯이 있거나 계산할 슬롯이 없으면 실패 이유를 적고 false
        [[nodiscard]] bool CheckRequest(const Models::RefineRequest& request, Models::RefineResult& result)
        {
            bool hasActive{};   // 계산할 슬롯이 있는지
            for (const Models::RefineSlotSetting& setting : request.m_slots)   // 슬롯을 차례로
            {
                if (!setting.m_isSelected) continue;   // 선택하지 않은 슬롯
                if (setting.m_target < setting.m_start)   // 낮추기는 안 됨
                {
                    result.m_failure = Models::RefineFailure::FAILURE_REGRESSION;   // 실패 이유
                    return false;
                }
                hasActive = hasActive || setting.m_target > setting.m_start;   // 한 단계라도 올리면 계산 대상
            }
            if (!hasActive)   // 계산할 슬롯 없음
            {
                result.m_failure = Models::RefineFailure::FAILURE_NO_SLOT;   // 실패 이유
                return false;
            }
            return true;   // 계산할 수 있음
        }

        // 슬롯 하나의 단계별 기대값 · 비용 합 + 시뮬레이션 규칙 (rules에 단계 순서대로 추가)
        void AccumulateStages(Models::RefineSlot slot, const Models::RefineSlotSetting& setting, const Models::RefineCostTable& costTable, const Models::RefinePrices& prices,   // 입력
            Models::RefineSlotResult& slotResult, std::vector<StageRule>& rules)   // 결과
        {
            for (int fromStage{ setting.m_start }; fromStage < setting.m_target; ++fromStage)   // 현재 → 목표
            {
                const std::optional<Models::RefineStageResult> stage{ CalculateStage(slot, fromStage, setting.m_useSupport, costTable, prices) };   // 단계 하나
                if (!stage.has_value()) continue;   // 표에 없는 단계 (0 ~ 24 밖)

                slotResult.m_expectedTries += stage->m_expectedTries;   // 슬롯 기대 시도
                slotResult.m_maxTries += stage->m_maxTries;             // 슬롯 장기백
                slotResult.m_expectedCost += stage->m_expectedCost;     // 슬롯 기대 골드 (보유 반영 전)
                for (std::size_t index{}; index < RefineData::MATERIAL_COUNT; ++index) slotResult.m_materials[index] += stage->m_expectedMaterials[index];   // 슬롯 기대 재료
                rules.push_back(StageRule{ stage->m_successRate, RefineData::GetArtisanGain(stage->m_successRate) });   // 시뮬레이션 규칙
                slotResult.m_stages.push_back(*stage);   // 단계별 상세 목록에 추가
            }
        }

        // 몬테카를로 (슬롯 순서 · 시드 고정 → 같은 입력이면 같은 결과): 슬롯별 · 전체 시도 수와 골드 분포를 result에 채움
        void SimulateDistributions(const std::array<std::vector<StageRule>, Models::REFINE_SLOT_COUNT>& slotRules, const Models::RefinePrices& prices,   // 단계 규칙 · 단가
            const Models::MaterialAmounts& holdings, Models::RefineResult& result)   // 보유 · 결과
        {
            std::mt19937_64 random{ SIMULATION_SEED };   // 난수 엔진
            std::uniform_int_distribution<int> roll{ 0, RefineData::RATE_SCALE - 1 };   // 0 ~ 9999
            std::array<std::vector<int>, Models::REFINE_SLOT_COUNT> slotTries{};          // 슬롯별 시도 수 목록
            std::array<std::vector<double>, Models::REFINE_SLOT_COUNT> slotCosts{};       // 슬롯별 골드 목록
            std::vector<int> totalTries(static_cast<std::size_t>(SIMULATION_TRIAL_COUNT), 0);   // 전체 시도 수 목록
            std::vector<double> totalCosts(static_cast<std::size_t>(SIMULATION_TRIAL_COUNT), 0.0);   // 전체 골드 목록
            std::vector<int> stageTries;   // 1회 시뮬레이션의 단계별 시도 수 (재사용)
            for (std::size_t slotIndex{}; slotIndex < Models::REFINE_SLOT_COUNT; ++slotIndex)
            {
                if (!result.m_slots[slotIndex].m_isActive) continue;   // 대상 아님
                slotTries[slotIndex].reserve(static_cast<std::size_t>(SIMULATION_TRIAL_COUNT));   // 미리 확보
                slotCosts[slotIndex].reserve(static_cast<std::size_t>(SIMULATION_TRIAL_COUNT));
            }
            for (std::size_t trial{}; trial < static_cast<std::size_t>(SIMULATION_TRIAL_COUNT); ++trial)   // 반복
            {
                Models::MaterialAmounts trialMaterials{};   // 이번 시행에서 모든 슬롯이 쓴 재료
                for (std::size_t slotIndex{}; slotIndex < Models::REFINE_SLOT_COUNT; ++slotIndex)   // 슬롯마다
                {
                    if (!result.m_slots[slotIndex].m_isActive) continue;   // 대상 아님
                    SimulateSlot(slotRules[slotIndex], random, roll, stageTries);   // 1회 진행
                    const std::vector<Models::RefineStageResult>& stages{ result.m_slots[slotIndex].m_stages };   // 단계별 1회 재료 · 골드 (규칙과 같은 순서)
                    int tries{};      // 이 슬롯 시도 합
                    double cost{};    // 이 슬롯 골드 합 (보유 반영 전)
                    for (std::size_t stage{}; stage < stageTries.size(); ++stage)
                    {
                        tries += stageTries[stage];   // 시도 합
                        const double stageCount{ static_cast<double>(stageTries[stage]) };   // 이 단계 시도 수
                        cost += stageCount * stages[stage].m_attemptCost;   // 골드 합
                        for (std::size_t index{}; index < RefineData::MATERIAL_COUNT; ++index) trialMaterials[index] += stageCount * stages[stage].m_attemptMaterials[index];   // 이번 시행의 재료 소모
                    }
                    slotTries[slotIndex].push_back(tries);   // 슬롯 목록
                    slotCosts[slotIndex].push_back(cost);
                    totalTries[trial] += tries;   // 전체 목록
                }
                totalCosts[trial] = GetMaterialCost(GetPurchaseAmounts(trialMaterials, prices, holdings), prices);   // 모든 슬롯 소모 합계에서 보유를 한 번만 뺀 골드
            }
            for (std::size_t slotIndex{}; slotIndex < Models::REFINE_SLOT_COUNT; ++slotIndex)   // 슬롯 분포
            {
                Models::RefineSlotResult& slotResult{ result.m_slots[slotIndex] };
                if (!slotResult.m_isActive) continue;   // 대상 아님
                slotResult.m_distribution = MakeDistribution(std::move(slotTries[slotIndex]), std::move(slotCosts[slotIndex]));   // 보유 반영 전
            }
            result.m_distribution = MakeDistribution(std::move(totalTries), std::move(totalCosts));   // 전체 분포 (보유 반영 후)
            result.m_trialCount = SIMULATION_TRIAL_COUNT;
        }

        // 보유 재료: 귀속 재료만 기대 소모 합계에서 먼저 쓰고 부족분만 비용 (슬롯마다 빼지 않아 이중으로 빠지지 않음)
        void ApplyHoldings(const Models::RefinePrices& prices, const Models::MaterialAmounts& holdings, Models::RefineResult& result)
        {
            const Models::MaterialAmounts purchases{ GetPurchaseAmounts(result.m_materials, prices, holdings) };   // 비용을 내야 하는 수량
            for (std::size_t index{}; index < RefineData::MATERIAL_COUNT; ++index)   // 재료마다
            {
                result.m_usedHoldings[index] = result.m_materials[index] - purchases[index];   // 보유에서 쓴 수량 (거래 재료는 0)
            }
            result.m_holdingSavings = GetMaterialCost(result.m_usedHoldings, prices);   // 줄어든 골드
            result.m_totalCost = GetMaterialCost(purchases, prices);                    // 재료별 비용의 합
            result.m_isPriceMissing = HasMissingPrice(purchases, prices);               // 비용이 드는데 시세가 없는 재료
        }
    }

    // 장기백 (정수라 오차 없음: 3% → 실패마다 1.395% → 실패 72번째에 100.44% ≥ 100% → 73번째 시도 확정)
    int CalculateMaxTries(int successRate) noexcept
    {
        if (successRate <= 0) return 0;   // 확률 0은 계산 불가
        if (successRate >= RefineData::RATE_SCALE) return 1;   // 100%는 첫 시도
        const int gain{ RefineData::GetArtisanGain(successRate) };   // 실패 1회 누적
        if (gain <= 0) return 0;   // 누적이 없으면 장기백 없음 (방어)
        const int failuresToFull{ (RefineData::ARTISAN_ENERGY_FULL + gain - 1) / gain };   // 기운이 100%에 닿는 실패 수 (올림)
        return failuresToFull + 1;   // 그다음 시도가 확정 성공
    }

    // 기대 시도 수 = Σ(i = 0 … N − 1) q^i (N = 장기백, q = 실패 확률)
    double CalculateExpectedTries(int successRate) noexcept
    {
        const int maxTries{ CalculateMaxTries(successRate) };   // 장기백
        if (maxTries <= 0) return 0.0;   // 계산 불가
        const double failRate{ 1.0 - static_cast<double>(successRate) / static_cast<double>(RefineData::RATE_SCALE) };   // 실패 확률
        double expected{};   // 기대 시도 수
        double reachProbability{ 1.0 };   // i번째 시도까지 올 확률 = q^i
        for (int index{}; index < maxTries; ++index)   // 각 시도에 도달할 확률을 더함
        {
            expected += reachProbability;   // P(시도 수 > i)
            reachProbability *= failRate;   // 다음 시도까지 올 확률
        }
        return expected;
    }

    // 비용을 내야 하는 수량
    double GetPurchaseAmount(double needed, double holding, bool isBound) noexcept   // 재료 하나의 수량
    {
        if (!isBound) return needed;   // 거래 가능 = 가진 것도 팔 수 있는 골드라서 전부 비용
        return std::max(0.0, needed - std::max(0.0, holding));   // 귀속 = 보유를 먼저 쓰고 부족분만
    }

    // 슬롯 하나 · 단계 하나
    std::optional<Models::RefineStageResult> CalculateStage(Models::RefineSlot slot, int fromStage, bool useSupport,   // 보유 반영 전 값
        const Models::RefineCostTable& costTable, const Models::RefinePrices& prices)   // 고친 비용 · 재료 단가
    {
        const EquipmentKind kind{ Models::GetSlotKind(slot) };   // 무기 · 완갑 · 방어구
        const std::optional<RefineData::StageInfo> info{ RefineData::FindStageInfo(kind, fromStage) };   // 표의 한 줄
        if (!info.has_value()) return std::nullopt;   // 0 ~ 24 밖

        Models::RefineStageResult stage;   // 단계 결과
        stage.m_fromStage = fromStage;   // 시작 단계
        stage.m_successRate = RefineData::GetSuccessRate(kind, fromStage, useSupport);   // 확률 (선택 재료 반영)
        stage.m_expectedTries = CalculateExpectedTries(stage.m_successRate);             // 기대 시도
        stage.m_maxTries = CalculateMaxTries(stage.m_successRate);                       // 장기백

        // 1회 재료: 강화석 · 루멘테르 · 골드 + 선택 재료 전량
        const Models::RefineAttemptCost cost{ Models::ResolveCost(*info, costTable[RefineData::ToKindIndex(kind)][RefineData::ToStageIndex(fromStage)]) };   // 기본값 + 고친 값 (번호는 위에서 확인)
        Models::MaterialAmounts& attempt{ stage.m_attemptMaterials };   // 채울 칸
        attempt[RefineData::ToIndex(RefineData::GetStoneMaterial(kind))] = cost.m_amounts[static_cast<std::size_t>(Models::RefineCostField::FIELD_STONE)];           // 파괴석 · 수호석
        attempt[RefineData::ToIndex(RefineMaterial::MATERIAL_LUMENTER_FUSION)] = cost.m_amounts[static_cast<std::size_t>(Models::RefineCostField::FIELD_FUSION)];   // 루멘테르
        attempt[RefineData::ToIndex(RefineMaterial::MATERIAL_GOLD)] = cost.m_amounts[static_cast<std::size_t>(Models::RefineCostField::FIELD_GOLD)];                // 골드
        if (useSupport) attempt[RefineData::ToIndex(RefineData::GetSupportMaterial(kind))] = info->m_supportCount;                                                  // 불씨 · 바늘 전량

        for (std::size_t index{}; index < RefineData::MATERIAL_COUNT; ++index)   // 재료마다
        {
            stage.m_expectedMaterials[index] = attempt[index] * stage.m_expectedTries;   // 기대 소모
        }
        stage.m_attemptCost = GetMaterialCost(attempt, prices);                    // 1회 골드 환산
        stage.m_expectedCost = stage.m_attemptCost * stage.m_expectedTries;        // 기대 골드
        stage.m_isPriceMissing = HasMissingPrice(attempt, prices);                 // 시세 없는 재료
        return stage;   // 단계 결과 돌려줌
    }

    Models::RefineResult Calculate(const Models::RefineRequest& request, const Models::RefineCostTable& costTable,
        const Models::RefinePrices& prices, const Models::MaterialAmounts& holdings)
    {
        Models::RefineResult result;   // 돌려줄 결과

        // 1) 입력 확인: 목표가 현재보다 낮은 선택 슬롯 → 실패, 계산할 슬롯이 없으면 실패
        if (!CheckRequest(request, result)) return result;   // 실패 이유만 담긴 결과

        // 2) 단계별 기대값 · 비용 (슬롯마다)
        std::array<std::vector<StageRule>, Models::REFINE_SLOT_COUNT> slotRules{};          // 시뮬레이션용 단계 규칙
        for (std::size_t slotIndex{}; slotIndex < Models::REFINE_SLOT_COUNT; ++slotIndex)   // 슬롯을 차례로
        {
            const Models::RefineSlotSetting& setting{ request.m_slots[slotIndex] };   // 입력
            Models::RefineSlotResult& slotResult{ result.m_slots[slotIndex] };      // 결과
            slotResult.m_isActive = setting.m_isSelected && setting.m_target > setting.m_start;   // 계산 대상 여부
            if (!slotResult.m_isActive) continue;   // 대상이 아니면 건너뜀

            AccumulateStages(static_cast<Models::RefineSlot>(slotIndex), setting, costTable, prices, slotResult, slotRules[slotIndex]);   // 현재 → 목표 단계 합

            result.m_expectedTries += slotResult.m_expectedTries;            // 전체 기대 시도
            result.m_maxTries += slotResult.m_maxTries;                      // 전체 장기백
            for (std::size_t index{}; index < RefineData::MATERIAL_COUNT; ++index) result.m_materials[index] += slotResult.m_materials[index];   // 재료 합계
        }

        // 3) 몬테카를로 (슬롯 순서 · 시드 고정 → 같은 입력이면 같은 결과)
        SimulateDistributions(slotRules, prices, holdings, result);

        // 4) 보유 재료: 귀속 재료만 기대 소모 합계에서 먼저 쓰고 부족분만 비용 (슬롯마다 빼지 않아 이중으로 빠지지 않음)
        ApplyHoldings(prices, holdings, result);
        return result;
    }
}
