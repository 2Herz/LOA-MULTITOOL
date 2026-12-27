module LostArkMultiTool.Services.CombatEfficiency;  // 골드당 전투력 순위 계산 모듈 구현 파일

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.CombatPhaseModel;  // 2부 전투력 상대 모델 가져오기
import LostArkMultiTool.Models.CombatPhaseData;  // 2부 수치 데이터 가져오기 (위상 · 보석 범위)
import LostArkMultiTool.Models.InfusionData;  // 마력 주입 확률 · 비용 표 가져오기
import LostArkMultiTool.Models.RefineData;  // 재련 단계 범위 · 슬롯 종류 가져오기
import LostArkMultiTool.Models.RefinePlan;  // 재련 슬롯 · 결과 형식 가져오기
import LostArkMultiTool.Services.InfusionCalculator;  // 위상 평균 주입 수 · 비용 계산 가져오기
import LostArkMultiTool.Services.RefineCalculator;  // 재련 평균 시도 비용 계산 가져오기

namespace LostArkMultiTool::Services  // 서비스 네임스페이스 시작
{
    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        namespace PhaseData = Models::CombatPhaseData;     // 2부 수치 데이터 (짧게 쓰기)
        namespace InfusionData = Models::InfusionData;     // 마력 주입 확률 (짧게 쓰기)
        namespace Infusion = Services::InfusionCalculator; // 마력 주입 계산 (짧게 쓰기)
        namespace RefineData = Models::RefineData;         // 재련 표 (짧게 쓰기)
        namespace Refine = Services::RefineCalculator;     // 재련 계산 (짧게 쓰기)

        constexpr double NO_CHANGE_RATIO{ 1.0 };      // 변화 없음 배율
        constexpr double PERCENT_SCALE{ 100.0 };      // 비율 → 퍼센트
        constexpr double GAIN_EPSILON{ 1e-9 };        // 이보다 작은 오름은 계산 오차로 보고 "안 오름"
        constexpr int ONE_STEP{ 1 };                  // 한 단계
        constexpr std::size_t SINGLE_LINE{ 1 };       // 수치를 만들 때 쓰는 줄 수
        constexpr std::size_t FIRST_LINE{ 0 };        // 첫째 줄 번호
        constexpr std::size_t SECOND_LINE{ 1 };       // 둘째 줄 번호
        constexpr std::size_t THIRD_LINE{ 2 };        // 셋째 줄 번호
        constexpr std::size_t REROLL_LINE_COUNT{ static_cast<std::size_t>(InfusionData::LINE_COUNT) };   // 주입 1회에 나오는 줄 수
        static_assert(REROLL_LINE_COUNT == THIRD_LINE + 1, "옵션 다시 뽑기는 3줄 조합만 계산함");           // 줄 수가 바뀌면 조합 반복문을 고쳐야 함 (컴파일 시간 검사)

        // 세 줄 중복 조합 하나가 나올 수 있는 순서의 수
        constexpr double ORDERS_ALL_SAME{ 1.0 };        // 세 줄이 모두 같음
        constexpr double ORDERS_TWO_SAME{ 3.0 };        // 두 줄만 같음
        constexpr double ORDERS_ALL_DIFFERENT{ 6.0 };   // 세 줄이 모두 다름

        // 장비 Type ↔ 재련 슬롯 연결 하나
        struct RefineSlotLink   // 이름으로 슬롯을 찾기 위한 짝
        {
            std::string_view m_type;       // API 장비 Type (UTF-8)
            Models::RefineSlot m_slot{};   // 재련 슬롯
        };

        // 장비 Type → 재련 슬롯 표 ("어깨" = 예전 API의 견갑 이름)
        constexpr auto REFINE_SLOT_LINKS{ std::to_array<RefineSlotLink>({   // { 장비 Type, 재련 슬롯 } 목록
            { "무기", Models::RefineSlot::SLOT_WEAPON },      // 무기
            { "완갑", Models::RefineSlot::SLOT_VAMBRACE },    // 완갑
            { "투구", Models::RefineSlot::SLOT_HELMET },      // 투구
            { "견갑", Models::RefineSlot::SLOT_SHOULDER },    // 견갑
            { "어깨", Models::RefineSlot::SLOT_SHOULDER },    // 견갑 (예전 이름)
            { "상의", Models::RefineSlot::SLOT_CHEST },       // 상의
            { "장갑", Models::RefineSlot::SLOT_GLOVES },      // 장갑
            { "하의", Models::RefineSlot::SLOT_PANTS },       // 하의
            { "허리띠", Models::RefineSlot::SLOT_BELT } }) };   // 허리띠

        // 줄 하나의 결과 후보 (종류 · 등급 하나, 전투력에 안 들어가는 후보는 하나로 합침)
        struct RerollOption
        {
            Core::PhaseEnchantLine m_line;   // 이 후보의 줄 (지금 위상 수치)
            double m_chance{};         // 줄 하나가 이 후보일 확률
        };

        // 보석 묶음 열쇠 (칸 · 레벨 · 귀속이 같으면 한 줄)
        struct GemGroupKey
        {
            Core::PhaseGemSlot m_slot{};   // 피해 / 가속 칸
            int m_level{};           // 지금 레벨
            bool m_isBound{};        // 귀속 여부

            [[nodiscard]] auto operator<=>(const GemGroupKey& other) const = default;   // 멤버 순서대로 비교 (std::map 정렬용)
        };

        // 보석 묶음 (수치는 첫 보석 하나로 계산)
        struct GemGroup
        {
            std::size_t m_firstIndex{};   // 묶음의 첫 보석 번호
            std::size_t m_count{};        // 보석 수
        };

        // 귀속 여부 (목록이 짧으면 귀속 아님, 경계 검사)
        [[nodiscard]] bool IsBound(const std::vector<bool>& gemBounds, std::size_t index)
        {
            return index < gemBounds.size() && gemBounds[index];   // 범위 안이고 귀속이면 true
        }

        // 한 단계 올릴 수 있는 보석인지 (1 ~ 11레벨)
        [[nodiscard]] bool IsGemUpgradable(int level) noexcept
        {
            return level >= PhaseData::MIN_GEM_LEVEL && level < PhaseData::MAX_GEM_LEVEL;   // 최고 레벨은 올릴 곳이 없음
        }

        // 현재 → 바꾼 상태의 전투력 오르는 비율 (0.01 = 1%)
        [[nodiscard]] double GetGain(const Core::PhaseCombatState& current, const Core::PhaseCombatState& changed)
        {
            return Core::CalculatePhaseCombat(std::nullopt, current, changed).m_totalRatio - NO_CHANGE_RATIO;   // 전체 배율 − 1
        }

        // 보석 최저가 (모르는 레벨이면 nullopt)
        [[nodiscard]] std::optional<double> FindGemPrice(const EfficiencyPrices& prices, int level)
        {
            const auto found{ prices.m_gemPrices.find(level) };   // 레벨로 찾기
            if (found == prices.m_gemPrices.end()) return std::nullopt;   // 시세 없음
            return static_cast<double>(found->second);   // 골드
        }

        // 묶음의 마력핵 시세 (0 이하 · 범위 밖은 시세 없음)
        [[nodiscard]] std::optional<double> FindCorePrice(const EfficiencyPrices& prices, PhaseData::EnchantGroup group)
        {
            const std::size_t index{ static_cast<std::size_t>(group) };   // 묶음 칸 번호
            if (index >= prices.m_corePrices.size()) return std::nullopt;   // 범위 밖 (경계 검사)
            const std::optional<double>& price{ prices.m_corePrices[index] };   // 마력핵 1개 시세
            return price.has_value() && *price > 0.0 ? price : std::nullopt;   // 0 이하면 시세 없음으로
        }

        // 골드를 항목에 넣고 상태 · 1%당 골드를 정함 (전투력 %는 먼저 채워 둠)
        void SetGold(EfficiencyItem& item, std::optional<double> gold)
        {
            item.m_gold = gold;   // 드는 골드
            if (!gold.has_value()) item.m_priceState = EfficiencyPriceState::PRICE_UNKNOWN;       // 시세 없음
            else if (*gold <= 0.0) item.m_priceState = EfficiencyPriceState::PRICE_PROFIT;        // 돈이 안 들거나 남음 → 비율은 뜻이 없음
            else   // 골드가 드는 항목
            {
                item.m_priceState = EfficiencyPriceState::PRICE_KNOWN;     // 비율로 줄 세움
                item.m_goldPerPercent = *gold / item.m_gainPercent;        // 1%당 골드 (전투력 %는 0보다 큼)
            }
        }

        // 부위 화면 이름 (같은 부위를 둘 이상 꼈으면 "반지 1" · "반지 2")
        [[nodiscard]] std::string MakeSlotName(const Core::PhaseCombatState& current, std::size_t slotIndex)
        {
            const std::string& type{ current.m_slots[slotIndex].m_type };   // 장비 Type
            const auto isSameType{ [&type](const Core::PhaseSlot& slot) { return slot.m_type == type; } };   // 같은 부위인지
            if (std::ranges::count_if(current.m_slots, isSameType) <= ONE_STEP) return type;   // 하나뿐이면 번호 없이
            const auto last{ current.m_slots.begin() + static_cast<std::ptrdiff_t>(slotIndex) + ONE_STEP };   // 이 부위 바로 다음
            return std::format("{} {}", type, std::count_if(current.m_slots.begin(), last, isSameType));   // 앞에서부터 몇 번째인지
        }

        // 보석 묶음 만들기 (올릴 수 있는 보석만)
        [[nodiscard]] std::map<GemGroupKey, GemGroup> GroupGems(const Core::PhaseCombatState& current, const std::vector<bool>& gemBounds)
        {
            std::map<GemGroupKey, GemGroup> groups;   // 결과
            for (std::size_t index{}; index < current.m_gemLevels.size(); ++index)   // 보석마다
            {
                const int level{ current.m_gemLevels[index] };   // 지금 레벨
                if (!IsGemUpgradable(level)) continue;           // 최고 레벨 · 잘못된 레벨은 제외
                const Core::PhaseGemSlot slot{ index < current.m_gemSlots.size() ? current.m_gemSlots[index] : Core::PhaseGemSlot::GEM_HASTE };   // 칸 (모르면 계산 모델과 같이 가속)
                const auto [position, isNew] { groups.try_emplace(GemGroupKey{ slot, level, IsBound(gemBounds, index) }, GemGroup{ index, 0 }) };   // 같은 묶음 찾기 (없으면 새로)
                ++position->second.m_count;   // 보석 수
            }
            return groups;   // 묶음 목록
        }

        // A. 보석 한 단계
        void AddGemItems(const Core::PhaseCombatState& current, const std::vector<bool>& gemBounds, const EfficiencyPrices& prices, std::vector<EfficiencyItem>& items)
        {
            Core::PhaseCombatState changed{ current };   // 보석 하나만 바꿔 볼 상태
            for (const auto& [key, group] : GroupGems(current, gemBounds))   // 묶음마다
            {
                EfficiencyItem item;   // 새 항목
                item.m_kind = EfficiencyKind::EFFICIENCY_GEM;   // 보석
                item.m_gemSlot = key.m_slot;                    // 칸
                item.m_isBound = key.m_isBound;                 // 귀속
                item.m_from = key.m_level;                      // 지금 레벨
                item.m_to = key.m_level + ONE_STEP;             // 다음 레벨
                item.m_count = group.m_count;                   // 개수

                changed.m_gemLevels[group.m_firstIndex] = item.m_to;      // 하나만 올림
                item.m_gainPercent = GetGain(current, changed) * PERCENT_SCALE;   // 오르는 %
                changed.m_gemLevels[group.m_firstIndex] = item.m_from;    // 되돌림
                if (item.m_gainPercent <= GAIN_EPSILON) continue;         // 안 오르면 뺌

                const std::optional<double> nextPrice{ FindGemPrice(prices, item.m_to) };   // 살 보석
                const std::optional<double> resalePrice{ key.m_isBound ? std::optional<double>{ 0.0 } : FindGemPrice(prices, item.m_from) };   // 되팔 보석 (귀속은 0)
                std::optional<double> gold;   // 드는 골드
                if (nextPrice.has_value() && resalePrice.has_value()) gold = *nextPrice - *resalePrice;   // 둘 다 알 때만
                SetGold(item, gold);                  // 골드 · 상태
                items.push_back(std::move(item));     // 항목 추가
            }
        }

        // B. 위상 한 단계 (평균 주입 수 · 비용은 마력 주입 계산기 그대로)
        void AddPhaseItem(const Core::PhaseCombatState& current, std::size_t slotIndex, const EfficiencyPrices& prices, std::vector<EfficiencyItem>& items)
        {
            const Core::PhaseSlot& slot{ current.m_slots[slotIndex] };   // 지금 부위
            if (slot.m_phase >= PhaseData::MAX_PHASE) return;      // 최고 위상

            EfficiencyItem item;   // 새 항목
            item.m_kind = EfficiencyKind::EFFICIENCY_PHASE;        // 위상
            item.m_slotIndex = slotIndex;                          // 부위 번호
            item.m_slotName = MakeSlotName(current, slotIndex);    // 부위 이름
            item.m_from = slot.m_phase;                            // 지금 위상
            item.m_to = slot.m_phase + ONE_STEP;                   // 다음 위상

            Core::PhaseCombatState changed{ current };                           // 이 부위만 바꿔 볼 상태
            Core::ApplySlotPhase(changed.m_slots[slotIndex], item.m_to);         // 위상 + 1 (줄 수치 · 기본 효과도 함께)
            item.m_gainPercent = GetGain(current, changed) * PERCENT_SCALE;   // 오르는 %
            if (item.m_gainPercent <= GAIN_EPSILON) return;                // 안 오르면 뺌

            constexpr bool IS_PHASE_ONLY{ true };   // 옵션 목표 없이 위상만 계산
            Infusion::InfusionRequest request;      // 마력 주입 계산기 입력
            request.m_targetPhase = item.m_to;      // 한 단계 위까지
            const Infusion::PartPlan plan{ Infusion::CalculatePart(request, slot.m_group, item.m_from, IS_PHASE_ONLY, FindCorePrice(prices, slot.m_group)) };   // 경험치 0에서 평균 주입 수 · 비용
            SetGold(item, plan.m_cost.m_totalGold);   // 주입 골드 + 마력핵 환산 (마력핵 시세를 모르면 시세 없음)
            items.push_back(std::move(item));         // 항목 추가
        }

        // 줄 하나의 결과 후보 만들기 (종류 7 × 등급 5 = 35가지, 계산에 안 들어가는 종류는 전투력이 같으니 하나로 합침)
        [[nodiscard]] std::vector<RerollOption> BuildRerollOptions(const Core::PhaseSlot& slot, bool isSupporter)
        {
            constexpr double CHANCE_UNIT{ static_cast<double>(InfusionData::PROBABILITY_SCALE) * InfusionData::PROBABILITY_SCALE };   // 만분율 × 만분율

            Core::PhaseSlot sample;                     // 수치를 만들 임시 부위
            sample.m_group = slot.m_group;        // 같은 묶음
            sample.m_phase = slot.m_phase;        // 위상은 지금 그대로
            sample.m_lines.resize(SINGLE_LINE);   // 줄 하나

            std::vector<RerollOption> options;    // 전투력이 달라지는 후보
            RerollOption uncounted;               // 전투력에 안 들어가는 후보 묶음 (종류 없음 = 계산 제외 줄)
            for (const PhaseData::EnchantKind kind : InfusionData::GetOptionKinds())   // 종류마다
            {
                const PhaseData::EnchantKind shownKind{ isSupporter ? InfusionData::ToSupportKind(kind) : kind };   // 서포터는 지원 줄로 나옴
                for (std::size_t gradeIndex{}; gradeIndex < PhaseData::ENCHANT_GRADE_COUNT; ++gradeIndex)   // 등급마다
                {
                    const PhaseData::EnchantGrade grade{ static_cast<PhaseData::EnchantGrade>(gradeIndex) };   // 등급
                    const double chance{ static_cast<double>(InfusionData::GetKindChance(kind)) * InfusionData::GetGradeChance(grade) / CHANCE_UNIT };   // 종류 확률 × 등급 확률
                    Core::ApplyEnchantLine(sample, FIRST_LINE, shownKind, grade);   // 지금 위상의 표 값으로 줄 만들기
                    Core::PhaseEnchantLine& line{ sample.m_lines[FIRST_LINE] };     // 만든 줄
                    if (!Core::IsEnchantLineCounted(line, isSupporter))   // 마나 · 방어력
                    {
                        uncounted.m_chance += chance;   // 확률만 합침
                        continue;                       // 다음 등급
                    }
                    line.m_name.clear();   // 이름은 계산에 안 씀 (조합마다 글자를 복사하지 않게)
                    options.push_back(RerollOption{ line, chance });   // 후보 추가
                }
            }
            options.push_back(std::move(uncounted));   // 합친 후보
            return options;   // 후보 목록 (확률 합 = 1)
        }

        // 중복 조합(first ≤ second ≤ third)이 나올 수 있는 순서의 수
        [[nodiscard]] constexpr double GetOrderCount(std::size_t first, std::size_t second, std::size_t third) noexcept
        {
            if (first == third) return ORDERS_ALL_SAME;                        // 번호가 작은 순이라 처음 = 끝이면 모두 같음
            if (first == second || second == third) return ORDERS_TWO_SAME;    // 두 줄만 같음
            return ORDERS_ALL_DIFFERENT;                                       // 모두 다름
        }

        // C. 옵션 다시 뽑기 (평균값)
        void AddRerollItem(const Core::PhaseCombatState& current, std::size_t slotIndex, const EfficiencyPrices& prices, std::vector<EfficiencyItem>& items)
        {
            const RerollOutcome outcome{ CalculateReroll(current, slotIndex) };   // P · G
            if (outcome.m_successChance <= 0.0) return;   // 더 오를 조합이 없음 (최고 3줄)

            const Core::PhaseSlot& slot{ current.m_slots[slotIndex] };   // 지금 부위
            EfficiencyItem item;   // 새 항목
            item.m_kind = EfficiencyKind::EFFICIENCY_REROLL;       // 옵션
            item.m_slotIndex = slotIndex;                          // 부위 번호
            item.m_slotName = MakeSlotName(current, slotIndex);    // 부위 이름
            item.m_from = item.m_to = slot.m_phase;                // 위상은 그대로
            item.m_successChance = outcome.m_successChance;        // P
            item.m_gainPercent = outcome.m_expectedGain / outcome.m_successChance * PERCENT_SCALE;   // 평균 전투력 = G ÷ P

            std::optional<double> gold;   // 평균 골드
            if (const std::optional<double> corePrice{ FindCorePrice(prices, slot.m_group) }; corePrice.has_value())   // 마력핵 시세를 알 때만
            {
                const double attemptGold{ InfusionData::GetInfusionGold(slot.m_group) + InfusionData::CORE_PER_INFUSION * *corePrice };   // 1회 비용 = 주입 골드 + 마력핵 10개
                gold = attemptGold / outcome.m_successChance;   // 오를 때까지 평균 골드 = 1회 비용 ÷ P
            }
            SetGold(item, gold);                // 골드 · 상태 (1%당 골드 = 1회 비용 ÷ G와 같음)
            items.push_back(std::move(item));   // 항목 추가
        }

        // 에스더 장비인지 (연마 부위 목록의 등급으로 확인, 재련 부위 Type은 서로 겹치지 않음)
        [[nodiscard]] bool IsEstherPart(const Core::PhaseCombatState& current, std::string_view type)   // type = 장비 Type (UTF-8)
        {
            const auto found{ std::ranges::find(current.m_polishParts, type, &Core::PhasePolishPart::m_type) };   // 같은 부위
            return found != current.m_polishParts.end() && found->m_gradeName == PhaseData::ESTHER_GRADE_NAME;    // 등급이 에스더
        }

        // 재련 한 단계의 평균 골드 (선택 재료를 넣는 쪽 · 안 넣는 쪽 중 싼 쪽, 시세가 없는 쪽은 뺌 · 둘 다 없으면 골드 없음)
        void SetRefineGold(EfficiencyItem& item, const EfficiencyPrices& prices)   // item의 골드 · 상태 · 선택 재료 여부를 채움
        {
            const Models::RefineCostTable defaultCosts{};   // 비어 있는 표 = 기본 비용
            std::optional<double> gold;                     // 더 싼 쪽의 골드
            for (const bool useSupport : { false, true })   // 안 넣음 → 전량 넣음
            {
                const std::optional<Models::RefineStageResult> stage{ Refine::CalculateStage(item.m_refineSlot, item.m_from, useSupport, defaultCosts, prices.m_refinePrices) };   // 평균 시도 비용
                if (!stage.has_value() || stage->m_isPriceMissing) continue;               // 단계를 모르거나 시세가 없는 재료를 씀
                if (gold.has_value() && stage->m_expectedCost >= *gold) continue;          // 더 싸지 않음 (같으면 안 넣는 쪽)
                gold = stage->m_expectedCost;         // 더 싼 골드
                item.m_isSupportUsed = useSupport;    // 그때 선택 재료를 넣는지
            }
            SetGold(item, gold);   // 골드 · 상태
        }

        // D. 재련 한 단계 (평균값, 단계 · 전투력 폭이 같은 방어구는 재료도 같아서 한 줄로 묶음)
        void AddRefineItems(const Core::PhaseCombatState& current, const EfficiencyPrices& prices, std::vector<EfficiencyItem>& items)   // items 뒤에 붙임
        {
            std::vector<EfficiencyItem> refineItems;     // 재련 항목
            Core::PhaseCombatState changed{ current };   // 슬롯 하나만 바꿔 볼 상태
            for (std::size_t index{}; index < current.m_refineParts.size(); ++index)   // 재련 부위마다
            {
                const Core::PhaseRefinePart& now{ current.m_refineParts[index] };   // 지금 부위
                const auto link{ std::ranges::find(REFINE_SLOT_LINKS, std::string_view{ now.m_type }, &RefineSlotLink::m_type) };   // 재련 슬롯 찾기
                if (link == REFINE_SLOT_LINKS.end() || IsEstherPart(current, now.m_type)) continue;                // 모르는 부위 · 재련으로 못 올리는 에스더
                if (now.m_stage < RefineData::MIN_STAGE || now.m_stage >= RefineData::MAX_STAGE) continue;         // 최고 단계 · 잘못된 단계

                EfficiencyItem item;   // 새 항목
                item.m_kind = EfficiencyKind::EFFICIENCY_REFINE;   // 재련
                item.m_refineSlot = link->m_slot;                  // 슬롯
                item.m_slotName = now.m_type;                      // 부위 이름
                item.m_from = now.m_stage;                         // 지금 단계
                item.m_to = now.m_stage + ONE_STEP;                // 다음 단계

                Core::ApplyRefineStage(changed.m_refineParts[index], now, item.m_to);   // 이 슬롯만 한 단계 올림
                item.m_gainPercent = GetGain(current, changed) * PERCENT_SCALE;         // 오르는 %
                changed.m_refineParts[index] = now;                                     // 되돌림
                if (item.m_gainPercent <= GAIN_EPSILON) continue;                       // 안 오르면 뺌

                if (Models::GetSlotKind(item.m_refineSlot) == RefineData::EquipmentKind::KIND_ARMOR)   // 방어구면 묶을 줄 찾기
                {
                    const auto same{ std::ranges::find_if(refineItems, [&item](const EfficiencyItem& other)   // 단계 · 전투력 폭이 같은 방어구
                    {
                        return Models::GetSlotKind(other.m_refineSlot) == RefineData::EquipmentKind::KIND_ARMOR && other.m_from == item.m_from   // 같은 방어구 묶음이고 시작 단계가 같음
                            && std::abs(other.m_gainPercent - item.m_gainPercent) <= GAIN_EPSILON;   // 방어구는 슬롯마다 재료가 같아 단계가 같으면 골드도 같음
                    }) };   // 묶을 줄 찾기 끝
                    if (same != refineItems.end())   // 이미 있으면
                    {
                        ++same->m_count;   // 개수만 늘림
                        continue;          // 다음 부위
                    }
                }
                SetRefineGold(item, prices);              // 골드 · 상태
                refineItems.push_back(std::move(item));   // 항목 추가
            }
            std::ranges::move(refineItems, std::back_inserter(items));   // 전체 목록에 붙임
        }

        // 정렬 순서 (이득 → 1%당 골드 적은 순 → 시세 없음, 비율이 없는 묶음은 전투력이 많이 오르는 순)
        [[nodiscard]] bool IsBetter(const EfficiencyItem& left, const EfficiencyItem& right) noexcept
        {
            if (left.m_priceState != right.m_priceState) return left.m_priceState < right.m_priceState;   // 묶음 순서
            if (left.m_goldPerPercent.has_value() && right.m_goldPerPercent.has_value()) return *left.m_goldPerPercent < *right.m_goldPerPercent;   // 1%당 골드 적은 순
            return left.m_gainPercent > right.m_gainPercent;   // 전투력 많이 오르는 순
        }
    }

    std::vector<int> GetNeededGemLevels(const Core::PhaseCombatState& current, const std::vector<bool>& gemBounds)  // 시세가 필요한 보석 레벨
    {
        std::set<int> levels;   // 중복 없이 낮은 순
        for (const auto& [key, group] : GroupGems(current, gemBounds))   // 올릴 수 있는 묶음마다
        {
            levels.insert(key.m_level + ONE_STEP);               // 살 보석
            if (!key.m_isBound) levels.insert(key.m_level);      // 되팔 보석 (귀속은 필요 없음)
        }
        return std::vector<int>(levels.begin(), levels.end());   // 목록으로 (최대 12개)
    }

    RerollOutcome CalculateReroll(const Core::PhaseCombatState& current, std::size_t slotIndex)  // 옵션 다시 뽑기 1회
    {
        RerollOutcome outcome;   // 결과
        if (slotIndex >= current.m_slots.size() || current.m_slots[slotIndex].m_phase < PhaseData::MIN_PHASE) return outcome;   // 범위 밖 · 위상을 모르는 부위

        const std::vector<RerollOption> options{ BuildRerollOptions(current.m_slots[slotIndex], current.m_isSupporter) };   // 줄 하나의 후보
        Core::PhaseCombatState changed{ current };   // 이 부위의 3줄만 바꿔 볼 상태
        std::vector<Core::PhaseEnchantLine>& lines{ changed.m_slots[slotIndex].m_lines };   // 바꿀 줄
        lines.assign(REROLL_LINE_COUNT, Core::PhaseEnchantLine{});   // 주입하면 늘 3줄

        // 순서가 달라도 전투력이 같음 → 번호가 작은 순으로만 만들고 순서의 수를 곱함
        for (std::size_t first{}; first < options.size(); ++first)   // 첫째 줄 후보
        {
            lines[FIRST_LINE] = options[first].m_line;   // 첫째 줄
            for (std::size_t second{ first }; second < options.size(); ++second)   // 둘째 줄 후보
            {
                lines[SECOND_LINE] = options[second].m_line;   // 둘째 줄
                for (std::size_t third{ second }; third < options.size(); ++third)   // 셋째 줄 후보
                {
                    lines[THIRD_LINE] = options[third].m_line;   // 셋째 줄
                    const double gain{ GetGain(current, changed) };   // 지금보다 오르는 비율
                    if (gain <= GAIN_EPSILON) continue;               // 안 오르면 이전 줄을 유지
                    const double chance{ options[first].m_chance * options[second].m_chance * options[third].m_chance * GetOrderCount(first, second, third) };   // 이 조합이 나올 확률
                    outcome.m_successChance += chance;          // P
                    outcome.m_expectedGain += gain * chance;    // G
                }
            }
        }
        return outcome;   // P · G
    }

    std::vector<EfficiencyItem> BuildEfficiencyItems(const Core::PhaseCombatState& current, const std::vector<bool>& gemBounds, const EfficiencyPrices& prices)  // 순위 만들기
    {
        std::vector<EfficiencyItem> items;   // 결과
        AddGemItems(current, gemBounds, prices, items);   // A. 보석
        for (std::size_t slotIndex{}; slotIndex < current.m_slots.size(); ++slotIndex)   // 마력 주입 부위마다
        {
            if (current.m_slots[slotIndex].m_phase < PhaseData::MIN_PHASE) continue;   // 위상을 모르는 부위는 제외
            AddPhaseItem(current, slotIndex, prices, items);    // B. 위상
            AddRerollItem(current, slotIndex, prices, items);   // C. 옵션
        }
        AddRefineItems(current, prices, items);   // D. 재련
        std::ranges::stable_sort(items, IsBetter);   // 순위대로 (같으면 만든 순서 유지)
        return items;   // 순위
    }
}
