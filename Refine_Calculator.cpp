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

        // 단계 하나를 시뮬레이션에서 빨리 돌리기 위한 값
        struct StageRule
        {
            int m_successRate{};   // 1회 성공 확률 (만분율)
            int m_gain{};          // 실패 1회 장인의 기운 (만분율)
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
        [[nodiscard]] Models::RefineDistribution MakeDistribution(std::vector<int> tries, std::vector<double> costs, bool hasCost)
        {
            Models::RefineDistribution distribution;   // 채울 분포
            if (tries.empty()) return distribution;   // 시뮬레이션 없음

            std::ranges::sort(tries);   // 백분위용 정렬
            const double triesSum{ std::accumulate(tries.begin(), tries.end(), 0.0) };   // 합계 (double로 넘침 방지)
            distribution.m_meanTries = triesSum / static_cast<double>(tries.size());   // 평균
            distribution.m_luckyTries = PickPercentile(tries, LUCKY_PERCENTILE);       // 10%
            distribution.m_medianTries = PickPercentile(tries, MEDIAN_PERCENTILE);     // 50%
            distribution.m_unluckyTries = PickPercentile(tries, UNLUCKY_PERCENTILE);   // 90%

            if (!hasCost || costs.empty()) return distribution;   // 비용 미입력이면 시도 수만
            std::ranges::sort(costs);   // 백분위용 정렬
            distribution.m_meanCost = std::accumulate(costs.begin(), costs.end(), 0.0) / static_cast<double>(costs.size());   // 평균 골드
            distribution.m_luckyCost = PickPercentile(costs, LUCKY_PERCENTILE);       // 10% 골드
            distribution.m_medianCost = PickPercentile(costs, MEDIAN_PERCENTILE);     // 50% 골드
            distribution.m_unluckyCost = PickPercentile(costs, UNLUCKY_PERCENTILE);   // 90% 골드
            return distribution;
        }

        // 재료 1개의 골드 환산 단가 (귀속이면 0)
        [[nodiscard]] double GetUnitCost(const Models::RefinePrices& prices, RefineMaterial material) noexcept
        {
            const std::size_t index{ RefineData::ToIndex(material) };   // 배열 번호
            return prices.m_isBound[index] ? 0.0 : prices.m_prices[index];   // 귀속 = 0
        }

        // 거래 재료인데 시세가 없는지 (골드 · 귀속 제외)
        [[nodiscard]] bool IsPriceMissing(const Models::RefinePrices& prices, RefineMaterial material) noexcept
        {
            const std::size_t index{ RefineData::ToIndex(material) };   // 배열 번호
            return material != RefineMaterial::MATERIAL_GOLD && !prices.m_isBound[index] && prices.m_prices[index] <= 0.0;   // 시세 0인 거래 재료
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
    }

    // 장기백 (정수 만분율이라 오차 없음: 30% → 실패 4번째에 120% ≥ 100% → 5번째 시도 확정)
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

    Models::RefineResult Calculate(const Models::RefineRequest& request, const Models::RefineCostTable& costTable,
        const Models::RefinePrices& prices, const Models::MaterialAmounts& holdings)
    {
        Models::RefineResult result;   // 돌려줄 결과

        // 1) 입력 확인: 목표가 현재보다 낮은 선택 슬롯 → 실패, 계산할 슬롯이 없으면 실패
        bool hasActive{};   // 계산할 슬롯이 있는지
        for (const Models::RefineSlotSetting& setting : request.m_slots)   // 슬롯을 차례로
        {
            if (!setting.m_isSelected) continue;   // 선택하지 않은 슬롯
            if (setting.m_target < setting.m_start)   // 낮추기는 안 됨
            {
                result.m_failure = Models::RefineFailure::FAILURE_REGRESSION;   // 실패 이유
                return result;
            }
            hasActive = hasActive || setting.m_target > setting.m_start;   // 한 단계라도 올리면 계산 대상
        }
        if (!hasActive)   // 계산할 슬롯 없음
        {
            result.m_failure = Models::RefineFailure::FAILURE_NO_SLOT;   // 실패 이유
            return result;
        }

        // 2) 단계별 기대값 · 비용 (슬롯마다)
        std::array<std::vector<StageRule>, Models::REFINE_SLOT_COUNT> slotRules{};          // 시뮬레이션용 단계 규칙
        std::array<std::vector<std::optional<double>>, Models::REFINE_SLOT_COUNT> slotAttemptCosts{};   // 시뮬레이션용 1회 골드
        bool isAllCostSet{ true };   // 모든 계산 단계에 비용이 있는지
        for (std::size_t slotIndex{}; slotIndex < Models::REFINE_SLOT_COUNT; ++slotIndex)   // 슬롯을 차례로
        {
            const Models::RefineSlotSetting& setting{ request.m_slots[slotIndex] };   // 입력
            Models::RefineSlotResult& slotResult{ result.m_slots[slotIndex] };      // 결과
            slotResult.m_isActive = setting.m_isSelected && setting.m_target > setting.m_start;   // 계산 대상 여부
            if (!slotResult.m_isActive) continue;   // 대상이 아니면 건너뜀

            const EquipmentKind kind{ Models::GetSlotKind(static_cast<Models::RefineSlot>(slotIndex)) };   // 무기 · 방어구
            const RefineMaterial stone{ RefineData::GetStoneMaterial(kind) };       // 파괴석 · 수호석
            const RefineMaterial support{ RefineData::GetSupportMaterial(kind) };   // 불씨 · 바늘
            const double supportCount{ setting.m_useSupport ? static_cast<double>(RefineData::GetSupportCount(kind)) : 0.0 };   // 1회 선택 재료 수
            double slotCost{};   // 비용 입력 단계의 기대 골드 합계

            for (int fromStage{ setting.m_start }; fromStage < setting.m_target; ++fromStage)   // 현재 → 목표
            {
                const int rate{ RefineData::GetSuccessRate(fromStage, setting.m_useSupport) };   // 확률
                const std::optional<std::size_t> bandIndex{ RefineData::FindBandIndex(fromStage) };   // 구간
                Models::RefineStageResult stage;   // 단계 결과
                stage.m_fromStage = fromStage;
                stage.m_successRate = rate;
                stage.m_expectedTries = CalculateExpectedTries(rate);
                stage.m_maxTries = CalculateMaxTries(rate);

                // 선택 재료는 수량이 정해져 있어 비용 입력과 관계없이 기대 소모를 셈
                slotResult.m_materials[RefineData::ToIndex(support)] += supportCount * stage.m_expectedTries;   // 기대 불씨 · 바늘
                if (supportCount > 0.0 && IsPriceMissing(prices, support)) result.m_isPriceMissing = true;      // 선택 재료 시세 없음

                const Models::RefineAttemptCost* cost{ bandIndex.has_value()
                    ? &costTable[RefineData::ToKindIndex(kind)][*bandIndex] : nullptr };   // 이 구간의 1회 비용 (경계 검사 끝난 번호)
                if (cost != nullptr && Models::HasAttemptCost(*cost))   // 비용을 입력한 구간
                {
                    const double stoneAmount{ cost->m_amounts[static_cast<std::size_t>(Models::RefineCostField::FIELD_STONE)] };   // 강화석
                    const double fusionAmount{ cost->m_amounts[static_cast<std::size_t>(Models::RefineCostField::FIELD_FUSION)] }; // 루멘테르
                    const double goldAmount{ cost->m_amounts[static_cast<std::size_t>(Models::RefineCostField::FIELD_GOLD)] };     // 골드
                    const double attempt{ stoneAmount * GetUnitCost(prices, stone)
                        + fusionAmount * GetUnitCost(prices, RefineMaterial::MATERIAL_LUMENTER_FUSION)
                        + goldAmount * GetUnitCost(prices, RefineMaterial::MATERIAL_GOLD)
                        + supportCount * GetUnitCost(prices, support) };   // 1회 골드 환산
                    stage.m_attemptCost = attempt;
                    stage.m_expectedCost = attempt * stage.m_expectedTries;   // 기대 골드
                    slotCost += *stage.m_expectedCost;

                    slotResult.m_materials[RefineData::ToIndex(stone)] += stoneAmount * stage.m_expectedTries;                               // 기대 강화석
                    slotResult.m_materials[RefineData::ToIndex(RefineMaterial::MATERIAL_LUMENTER_FUSION)] += fusionAmount * stage.m_expectedTries;   // 기대 루멘테르
                    slotResult.m_materials[RefineData::ToIndex(RefineMaterial::MATERIAL_GOLD)] += goldAmount * stage.m_expectedTries;        // 기대 골드
                    if (stoneAmount > 0.0 && IsPriceMissing(prices, stone)) result.m_isPriceMissing = true;                                   // 강화석 시세 없음
                    if (fusionAmount > 0.0 && IsPriceMissing(prices, RefineMaterial::MATERIAL_LUMENTER_FUSION)) result.m_isPriceMissing = true;   // 루멘테르 시세 없음
                }
                else
                {
                    ++slotResult.m_missingCostStages;   // 비용 미입력 단계
                }

                slotResult.m_expectedTries += stage.m_expectedTries;   // 슬롯 기대 시도
                slotResult.m_maxTries += stage.m_maxTries;             // 슬롯 장기백
                slotRules[slotIndex].push_back(StageRule{ rate, RefineData::GetArtisanGain(rate) });   // 시뮬레이션 규칙
                slotAttemptCosts[slotIndex].push_back(stage.m_attemptCost);                            // 시뮬레이션 1회 골드
                slotResult.m_stages.push_back(stage);
            }

            if (slotResult.m_missingCostStages == 0) slotResult.m_expectedCost = slotCost;   // 모든 단계에 비용이 있을 때만
            else isAllCostSet = false;   // 하나라도 비면 전체도 미입력

            result.m_expectedTries += slotResult.m_expectedTries;            // 전체 기대 시도
            result.m_maxTries += slotResult.m_maxTries;                      // 전체 장기백
            result.m_missingCostStages += slotResult.m_missingCostStages;    // 전체 미입력 단계
            for (std::size_t index{}; index < RefineData::MATERIAL_COUNT; ++index) result.m_materials[index] += slotResult.m_materials[index];   // 재료 합계
        }

        // 3) 몬테카를로 (슬롯 순서 · 시드 고정 → 같은 입력이면 같은 결과)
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
            for (std::size_t slotIndex{}; slotIndex < Models::REFINE_SLOT_COUNT; ++slotIndex)   // 슬롯마다
            {
                if (!result.m_slots[slotIndex].m_isActive) continue;   // 대상 아님
                SimulateSlot(slotRules[slotIndex], random, roll, stageTries);   // 1회 진행
                int tries{};      // 이 슬롯 시도 합
                double cost{};    // 이 슬롯 골드 합 (비용 입력 단계만)
                for (std::size_t stage{}; stage < stageTries.size(); ++stage)
                {
                    tries += stageTries[stage];   // 시도 합
                    cost += static_cast<double>(stageTries[stage]) * slotAttemptCosts[slotIndex][stage].value_or(0.0);   // 골드 합
                }
                slotTries[slotIndex].push_back(tries);   // 슬롯 목록
                slotCosts[slotIndex].push_back(cost);
                totalTries[trial] += tries;   // 전체 목록
                totalCosts[trial] += cost;
            }
        }
        for (std::size_t slotIndex{}; slotIndex < Models::REFINE_SLOT_COUNT; ++slotIndex)   // 슬롯 분포
        {
            Models::RefineSlotResult& slotResult{ result.m_slots[slotIndex] };
            if (!slotResult.m_isActive) continue;   // 대상 아님
            slotResult.m_distribution = MakeDistribution(std::move(slotTries[slotIndex]), std::move(slotCosts[slotIndex]), slotResult.m_missingCostStages == 0);
        }
        result.m_distribution = MakeDistribution(std::move(totalTries), std::move(totalCosts), isAllCostSet);   // 전체 분포
        result.m_trialCount = SIMULATION_TRIAL_COUNT;

        // 4) 보유 재료: 기대 소모에서 먼저 쓰고 그만큼 골드를 뺌 (골드 · 귀속 재료는 원래 비용이 골드 자체거나 0이라 제외)
        double expectedCost{};   // 보유 반영 전 기대 골드
        for (const Models::RefineSlotResult& slotResult : result.m_slots) expectedCost += slotResult.m_expectedCost.value_or(0.0);   // 슬롯 합
        for (std::size_t index{}; index < RefineData::MATERIAL_COUNT; ++index)
        {
            const RefineMaterial material{ static_cast<RefineMaterial>(index) };   // 재료
            if (material == RefineMaterial::MATERIAL_GOLD) continue;   // 골드는 보유 차감 없음
            const double used{ std::clamp(holdings[index], 0.0, result.m_materials[index]) };   // 쓴 보유 수량 (기대 소모를 넘지 않음)
            result.m_usedHoldings[index] = used;
            result.m_holdingSavings += used * GetUnitCost(prices, material);   // 줄어든 골드
        }
        if (isAllCostSet) result.m_totalCost = std::max(0.0, expectedCost - result.m_holdingSavings);   // 비용이 모두 있을 때만 총액
        return result;
    }
}
