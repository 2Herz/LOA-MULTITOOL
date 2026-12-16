module LostArkMultiTool.Views.RefineSimulatorManager;

// 재련 시뮬레이터 매니저 중 화면 갱신: 설정 · 요약 · 부위 표 · 재료 표 · 경로 표 · 상태 줄
// (Refine_Simulator_Manager.cpp에서 옮김, 동작은 그대로)

import std;
import LostArkMultiTool.Core.BackgroundTask;
import LostArkMultiTool.Core.LocalTime;
import LostArkMultiTool.Core.NumberFormat;
import LostArkMultiTool.Core.RefineSimulationService;
import LostArkMultiTool.Core.TextEncoding;
import LostArkMultiTool.Models.RefineData;
import LostArkMultiTool.Models.RefinePlan;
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

        // ===== 선택지 =====
        constexpr std::size_t ARMOR_SLOT_COUNT{ Models::REFINE_SLOT_COUNT - 1 };   // 무기를 뺀 방어구 부위 수

        // ===== 숫자 표시 =====
        constexpr double SMALL_PRICE_LIMIT{ 1.0 };       // 1골드 미만 가격은 소수 넷째 자리까지 (파편 · 수호석)
        constexpr double MIDDLE_PRICE_LIMIT{ 100.0 };    // 100골드 미만은 소수 둘째 자리까지
        constexpr int SMALL_PRICE_DECIMALS{ 4 };
        constexpr int MIDDLE_PRICE_DECIMALS{ 2 };
        constexpr double SMALL_AMOUNT_LIMIT{ 10.0 };     // 10개 미만 기대 소모는 소수 첫째 자리까지 (책 · 숨결)
        constexpr int SMALL_AMOUNT_DECIMALS{ 1 };
        constexpr double MIN_SHOWN_AMOUNT{ 0.05 };       // 이보다 적은 기대 소모는 "-"

        // ===== 문구 =====
        constexpr std::wstring_view TIER_AEGIR_TEXT{ L"에기르" };
        constexpr std::wstring_view TIER_SERCA_TEXT{ L"세르카" };
        constexpr std::wstring_view EMPTY_TEXT{ L"-" };
        constexpr std::wstring_view NO_CHANGE_TEXT{ L"변화 없음" };
        constexpr std::wstring_view STAGE_CHANGE_FORMAT{ L"+{}단계" };
        constexpr std::wstring_view ADVANCED_CHANGE_FORMAT{ L"상급 +{}" };
        constexpr std::wstring_view INHERIT_CHANGE_FORMAT{ L"계승 → 세르카 +{}" };
        constexpr std::wstring_view CHANGE_SEPARATOR{ L" · " };
        constexpr std::wstring_view SLOT_COST_FORMAT{ L"{} · {}회" };
        constexpr std::wstring_view TRADE_TEXT{ L"거래" };
        constexpr std::wstring_view BOUND_TEXT{ L"귀속" };
        constexpr std::wstring_view GOLD_TRADE_TEXT{ L"일반 골드" };
        constexpr std::wstring_view GOLD_BOUND_TEXT{ L"귀속 골드" };
        constexpr std::wstring_view ARMOR_ALL_TEXT{ L"방어구 전체" };
        constexpr std::wstring_view SLOT_JOIN_TEXT{ L", " };
        constexpr std::wstring_view REGULAR_ROUTE_FORMAT{ L"{} {} +{} → +{}" };
        constexpr std::wstring_view ADVANCED_ROUTE_FORMAT{ L"{} 상급 재련 {} → {}" };
        constexpr std::wstring_view INHERIT_ROUTE_FORMAT{ L"{} 계승 (에기르 +{} → 세르카 +{})" };
        constexpr std::wstring_view ORDER_RANGE_FORMAT{ L"{}~{}" };
        constexpr std::wstring_view TOTAL_FORMAT{ L"총 소요 재화  {} G   ({} → {})" };
        constexpr std::wstring_view TOTAL_HOLDING_FORMAT{ L"총 소요 재화  {} G   (보유 재료 −{} G 반영 · {} → {})" };   // 보유 재료로 줄어든 골드 포함
        constexpr std::wstring_view TOTAL_EMPTY_TEXT{ L"총 소요 재화  -" };
        constexpr std::wstring_view SUMMARY_FORMAT{ L"평균 {} → {}" };
        constexpr std::wstring_view SUMMARY_TARGET_FORMAT{ L"평균 {} → {} (목표 {})" };

        constexpr std::wstring_view NO_PRICE_TEXT{ L"[시세 갱신]을 누르면 재료 시세를 받아 계산해요." };
        constexpr std::wstring_view REFRESHING_TEXT{ L"재료 시세 조회 중..." };
        constexpr std::wstring_view CALCULATING_TEXT{ L"계산 중..." };
        constexpr std::wstring_view STATUS_FORMAT{ L"마지막 시세 갱신 {} · 비용 최소 경로 (기대값)" };
        constexpr std::wstring_view STATUS_NO_UPDATE_TEXT{ L"직접 입력한 가격으로 계산했어요." };

        constexpr std::wstring_view FAILURE_INVALID_TEXT{ L"시작 · 목표 단계가 재련표 범위를 벗어났어요. (에기르 +10~+25 · 상급 0~40, 세르카 +11~+25)" };
        constexpr std::wstring_view FAILURE_REGRESSION_TEXT{ L"목표가 시작보다 낮은 부위가 있어요. (세르카 → 에기르, 단계 낮추기는 안 돼요)" };
        constexpr std::wstring_view FAILURE_NOT_PREPARED_TEXT{ L"세르카 재련 · 계승은 모든 부위가 에기르 +20 · 상급 40 이상이어야 해요." };
        constexpr std::wstring_view FAILURE_UNREACHABLE_TEXT{ L"목표 아이템 레벨에 닿을 수 없어요." };

        // ===== 캐릭터 조회 상태 줄 =====
        constexpr std::wstring_view LOOKING_UP_FORMAT{ L"'{}' 조회 중..." };   // 조회 중 상태 줄

        [[nodiscard]] std::wstring FormatPrice(double price)
        {
            if (price <= 0.0) return std::wstring{ EMPTY_TEXT };
            if (price < SMALL_PRICE_LIMIT) return Core::NumberFormat::FormatNumber(price, SMALL_PRICE_DECIMALS);
            if (price < MIDDLE_PRICE_LIMIT) return Core::NumberFormat::FormatNumber(price, MIDDLE_PRICE_DECIMALS);
            return Core::NumberFormat::FormatNumber(price, GOLD_DECIMALS);
        }

        [[nodiscard]] std::wstring FormatAmount(double amount)
        {
            if (amount < MIN_SHOWN_AMOUNT) return std::wstring{ EMPTY_TEXT };
            return Core::NumberFormat::FormatNumber(amount, amount < SMALL_AMOUNT_LIMIT ? SMALL_AMOUNT_DECIMALS : GOLD_DECIMALS);
        }

        [[nodiscard]] std::wstring_view GetTierText(EquipmentTier tier) noexcept
        {
            return tier == EquipmentTier::TIER_SERCA ? TIER_SERCA_TEXT : TIER_AEGIR_TEXT;
        }

        // 시작 → 목표 변화 글자 ("+5단계", "+2단계 · 상급 +20", "계승 → 세르카 +15", "변화 없음")
        [[nodiscard]] std::wstring MakeChangeText(const EquipmentState& start, const EquipmentState& terminal)
        {
            if (start == terminal) return std::wstring{ NO_CHANGE_TEXT };
            if (start.m_tier != terminal.m_tier) return std::format(INHERIT_CHANGE_FORMAT, terminal.m_enhancement);

            std::vector<std::wstring> parts;
            if (terminal.m_enhancement > start.m_enhancement) parts.push_back(std::format(STAGE_CHANGE_FORMAT, terminal.m_enhancement - start.m_enhancement));
            if (terminal.m_advancedEnhancement > start.m_advancedEnhancement) parts.push_back(std::format(ADVANCED_CHANGE_FORMAT, terminal.m_advancedEnhancement - start.m_advancedEnhancement));

            std::wstring text;
            for (const std::wstring& part : parts)
            {
                if (!text.empty()) text += CHANGE_SEPARATOR;
                text += part;
            }
            return text.empty() ? std::wstring{ NO_CHANGE_TEXT } : text;
        }

        [[nodiscard]] double GetAverageLevel(const Models::RefineStates& states) noexcept
        {
            int sum{};
            for (const EquipmentState& state : states) sum += Models::RefineData::CalculateItemLevel(state);
            return static_cast<double>(sum) / static_cast<double>(Models::REFINE_SLOT_COUNT);
        }

        // 지금 시작 상태가 프리셋과 같으면 그 번호 (직접 바꿨으면 nullopt)
        [[nodiscard]] std::optional<std::size_t> FindStartPreset(const Models::RefineStates& starts)
        {
            for (std::size_t index{}; index < START_PRESETS.size(); ++index)
            {
                const EquipmentState presetState{ Core::GetStartPresetState(START_PRESETS[index]) };
                if (std::ranges::all_of(starts, [&presetState](const EquipmentState& state) { return state == presetState; })) return index;
            }
            return std::nullopt;
        }

        // 경로 한 덩어리 (같은 부위의 이어지는 상급 재련은 하나로, 나머지는 걸음 하나)
        struct RouteRun
        {
            std::size_t m_first{};
            std::size_t m_last{};
            Models::RefineSlot m_slot{};
            Models::RefineAction m_action{};
            EquipmentTier m_tier{};
            int m_fromValue{};   // 일반 · 계승 = 강화 단계, 상급 = 상급 단계
            int m_toValue{};
        };

        [[nodiscard]] int GetRunValue(const Models::RefineStep& step, const EquipmentState& state) noexcept
        {
            return step.m_action == Models::RefineAction::ACTION_ADVANCED ? state.m_advancedEnhancement : state.m_enhancement;
        }

        // 걸음 → 덩어리 (같은 부위 상급 재련이 이어지면 합침)
        [[nodiscard]] std::vector<RouteRun> BuildRuns(const std::vector<Models::RefineStep>& steps)
        {
            std::vector<RouteRun> runs;
            for (std::size_t index{}; index < steps.size(); ++index)
            {
                const Models::RefineStep& step{ steps[index] };
                if (!runs.empty() && step.m_action == Models::RefineAction::ACTION_ADVANCED)
                {
                    RouteRun& last{ runs.back() };
                    if (last.m_action == step.m_action && last.m_slot == step.m_slot && last.m_toValue == step.m_from.m_advancedEnhancement)
                    {
                        last.m_last = index;
                        last.m_toValue = step.m_to.m_advancedEnhancement;
                        continue;
                    }
                }
                runs.push_back(RouteRun{ index, index, step.m_slot, step.m_action, step.m_from.m_tier, GetRunValue(step, step.m_from), GetRunValue(step, step.m_to) });
            }
            return runs;
        }

        // 화면 한 행으로 묶을 수 있는 덩어리인지 (방어구끼리 같은 동작 · 같은 범위, 부위는 서로 다름)
        [[nodiscard]] bool CanMerge(const RouteRun& head, const RouteRun& next, const std::vector<Models::RefineSlot>& slots) noexcept
        {
            const bool isArmor{ head.m_slot != Models::RefineSlot::SLOT_WEAPON && next.m_slot != Models::RefineSlot::SLOT_WEAPON };
            return isArmor && head.m_action == next.m_action && head.m_tier == next.m_tier && head.m_fromValue == next.m_fromValue
                && head.m_toValue == next.m_toValue && std::ranges::find(slots, next.m_slot) == slots.end();
        }

        // 묶음의 부위 이름 ("방어구 전체" 또는 "투구, 어깨")
        [[nodiscard]] std::wstring JoinSlotNames(const std::vector<Models::RefineSlot>& slots)
        {
            if (slots.size() == ARMOR_SLOT_COUNT && std::ranges::none_of(slots, [](Models::RefineSlot slot) { return slot == Models::RefineSlot::SLOT_WEAPON; }))
            {
                return std::wstring{ ARMOR_ALL_TEXT };
            }

            std::wstring text;
            for (const Models::RefineSlot slot : slots)
            {
                if (!text.empty()) text += SLOT_JOIN_TEXT;
                text += GetSlotName(slot);
            }
            return text;
        }
    }

    // ===================== 화면 갱신 =====================

    void RefineSimulatorManager::RefreshAll()
    {
        if (!m_view) return;
        RefreshSetup();
        RefreshSlots();
        RefreshMaterials();
        RefreshRoute();
        RefreshStatus();
    }

    // 시작 프리셋 · 목표 기준 · 목표 레벨 · 요약
    void RefineSimulatorManager::RefreshSetup()
    {
        const Models::RefineRequest& request{ m_service->GetRequest() };
        const bool isStageMode{ request.m_targetMode == Models::RefineTargetMode::TARGET_STAGE };

        m_view->SetStartPresetIndex(FindStartPreset(request.m_starts));
        m_view->SetTargetModeIndex(isStageMode ? TARGET_MODE_STAGE_INDEX : TARGET_MODE_ITEM_LEVEL_INDEX);
        m_view->SetTargetItemLevelText(std::to_wstring(request.m_targetItemLevel));
        m_view->SetTargetItemLevelEnabled(!isStageMode);

        // 요약: 실패 이유 또는 "평균 시작 → 달성 (목표)"
        if (m_calculationError.has_value())
        {
            m_view->SetSummaryText(*m_calculationError, true);
            return;
        }
        if (!m_result.has_value())
        {
            m_view->SetSummaryText(std::format(SUMMARY_FORMAT, FormatLevel(GetAverageLevel(request.m_starts)), EMPTY_TEXT), false);
            return;
        }

        switch (m_result->m_failure)
        {
        case Models::RefineFailure::FAILURE_INVALID_STATE: m_view->SetSummaryText(std::wstring{ FAILURE_INVALID_TEXT }, true); return;
        case Models::RefineFailure::FAILURE_REGRESSION: m_view->SetSummaryText(std::wstring{ FAILURE_REGRESSION_TEXT }, true); return;
        case Models::RefineFailure::FAILURE_NOT_PREPARED: m_view->SetSummaryText(std::wstring{ FAILURE_NOT_PREPARED_TEXT }, true); return;
        case Models::RefineFailure::FAILURE_UNREACHABLE: m_view->SetSummaryText(std::wstring{ FAILURE_UNREACHABLE_TEXT }, true); return;
        case Models::RefineFailure::FAILURE_NONE: break;
        }

        const std::wstring start{ FormatLevel(m_result->m_startItemLevel) };
        const std::wstring achieved{ FormatLevel(m_result->m_achievedItemLevel) };
        if (m_resultRequest.m_targetMode == Models::RefineTargetMode::TARGET_ITEM_LEVEL)
        {
            m_view->SetSummaryText(std::format(SUMMARY_TARGET_FORMAT, start, achieved, m_resultRequest.m_targetItemLevel), false);
        }
        else
        {
            m_view->SetSummaryText(std::format(SUMMARY_FORMAT, start, achieved), false);
        }
    }

    // 부위 표: 시작 = 지금 입력, 목표 = 부위별 단계면 입력 / 아이템 레벨이면 계산 결과
    void RefineSimulatorManager::RefreshSlots()
    {
        const Models::RefineRequest& request{ m_service->GetRequest() };
        const bool isStageMode{ request.m_targetMode == Models::RefineTargetMode::TARGET_STAGE };
        const bool hasResult{ m_result.has_value() && m_result->m_failure == Models::RefineFailure::FAILURE_NONE && m_resultRequest.m_starts == request.m_starts };

        std::vector<RefineSlotRow> rows;
        rows.reserve(Models::REFINE_SLOT_COUNT);
        for (std::size_t slot{}; slot < Models::REFINE_SLOT_COUNT; ++slot)
        {
            const EquipmentState& start{ request.m_starts[slot] };
            const bool isStartSerca{ start.m_tier == EquipmentTier::TIER_SERCA };

            RefineSlotRow row;
            row.m_slotName = std::wstring{ SLOT_NAMES[slot] };
            row.m_startTier = std::wstring{ GetTierText(start.m_tier) };
            row.m_isStartSerca = isStartSerca;
            row.m_startEnhancement = std::to_wstring(start.m_enhancement);
            row.m_startAdvanced = isStartSerca ? std::wstring{ EMPTY_TEXT } : std::to_wstring(start.m_advancedEnhancement);
            row.m_isStartAdvancedEditable = !isStartSerca;
            row.m_isTargetEditable = isStageMode;

            // 목표 상태 (부위별 단계 = 입력값, 아이템 레벨 = 계산 결과가 있을 때만)
            std::optional<EquipmentState> terminal;
            if (isStageMode) terminal = request.m_targets[slot];
            else if (hasResult) terminal = m_result->m_slots[slot].m_terminal;

            if (terminal.has_value())
            {
                const bool isTargetSerca{ terminal->m_tier == EquipmentTier::TIER_SERCA };
                row.m_targetTier = std::wstring{ GetTierText(terminal->m_tier) };
                row.m_isTargetSerca = isTargetSerca;
                row.m_targetEnhancement = std::to_wstring(terminal->m_enhancement);
                row.m_targetAdvanced = isTargetSerca ? std::wstring{ EMPTY_TEXT } : std::to_wstring(terminal->m_advancedEnhancement);
                row.m_isTargetAdvancedEditable = !isTargetSerca;
                row.m_change = MakeChangeText(start, *terminal);
                row.m_hasChange = !(start == *terminal);
            }
            else
            {
                row.m_targetTier = std::wstring{ EMPTY_TEXT };
                row.m_targetEnhancement = std::wstring{ EMPTY_TEXT };
                row.m_targetAdvanced = std::wstring{ EMPTY_TEXT };
                row.m_change = std::wstring{ EMPTY_TEXT };
            }

            // 비용은 지금 입력과 같은 계산 결과가 있을 때만
            const bool isResultCurrent{ hasResult && (!isStageMode || m_resultRequest.m_targets[slot] == request.m_targets[slot]) };
            if (isResultCurrent && row.m_hasChange)
            {
                const Models::RefineSlotPlan& plan{ m_result->m_slots[slot] };
                row.m_cost = std::format(SLOT_COST_FORMAT, FormatShortGold(plan.m_expectedCost), plan.m_stepCount);
            }
            else
            {
                row.m_cost = std::wstring{ EMPTY_TEXT };
            }
            rows.push_back(std::move(row));
        }
        m_view->ShowSlots(rows);
    }

    // 재료 표: 가격 · 거래 여부 · 기대 소모 · 기대 골드
    void RefineSimulatorManager::RefreshMaterials()
    {
        const Models::RefinePrices& prices{ m_service->GetPrices() };
        const bool hasResult{ m_result.has_value() && m_result->m_failure == Models::RefineFailure::FAILURE_NONE };

        std::vector<RefineMaterialRow> rows;
        rows.reserve(Models::RefineData::MATERIAL_COUNT);
        for (std::size_t index{}; index < Models::RefineData::MATERIAL_COUNT; ++index)
        {
            const RefineMaterial material{ static_cast<RefineMaterial>(index) };
            const bool isGold{ material == RefineMaterial::MATERIAL_GOLD };
            const bool isBound{ prices.m_isBound[index] };
            const double amount{ hasResult ? m_result->m_materials[index] : 0.0 };

            RefineMaterialRow row;
            row.m_name = Core::TextEncoding::UTF8ToWide(Models::RefineData::GetMaterialInfo(material).m_name);
            row.m_price = FormatPrice(prices.m_prices[index]);
            row.m_isPriceEditable = !isGold;
            row.m_isBound = isBound;
            row.m_trade = std::wstring{ isGold ? (isBound ? GOLD_BOUND_TEXT : GOLD_TRADE_TEXT) : (isBound ? BOUND_TEXT : TRADE_TEXT) };
            const double owned{ m_service->GetHoldings()[index] };   // 보유 수량
            row.m_owned = Core::NumberFormat::FormatNumber(owned, GOLD_DECIMALS);   // 보유 칸 (0도 그대로 표시)
            row.m_amount = FormatAmount(amount);
            row.m_isShort = amount >= MIN_SHOWN_AMOUNT && owned < amount;   // 예상 소모보다 적게 가지고 있으면 강조
            const double used{ (hasResult && !isGold) ? m_result->m_usedHoldings[index] : 0.0 };   // 보유분에서 쓴 수량 (골드는 차감 없음)
            const double purchase{ std::max(0.0, amount - used) };                                // 새로 사야 하는 수량
            row.m_cost = (isBound || purchase < MIN_SHOWN_AMOUNT) ? std::wstring{ EMPTY_TEXT } : FormatGold(purchase * prices.m_prices[index]);   // 부족분만 골드로
            rows.push_back(std::move(row));
        }
        m_view->ShowMaterials(rows);
    }

    // 경로 표: 같은 걸음은 한 행으로 묶고 달성 레벨 · 골드 · 누적 골드
    void RefineSimulatorManager::RefreshRoute()
    {
        if (!m_result.has_value() || m_result->m_failure != Models::RefineFailure::FAILURE_NONE)
        {
            m_view->ShowRoute(std::wstring{ TOTAL_EMPTY_TEXT }, {});
            return;
        }

        const std::vector<Models::RefineStep>& steps{ m_result->m_steps };
        const bool isItemLevelMode{ m_resultRequest.m_targetMode == Models::RefineTargetMode::TARGET_ITEM_LEVEL };
        Models::RefineStates states{ m_resultRequest.m_starts };
        std::vector<RefineRouteRow> rows;
        double cumulative{};
        bool hasReached{};

        const std::vector<RouteRun> runs{ BuildRuns(steps) };
        std::size_t rowNumber{};
        for (std::size_t firstRun{}; firstRun < runs.size();)
        {
            // 같은 행으로 묶을 덩어리 끝 찾기
            const RouteRun& head{ runs[firstRun] };
            std::vector<Models::RefineSlot> slots{ head.m_slot };
            std::size_t lastRun{ firstRun };
            while (lastRun + 1 < runs.size() && CanMerge(head, runs[lastRun + 1], slots))
            {
                ++lastRun;
                slots.push_back(runs[lastRun].m_slot);
            }

            double groupCost{};
            for (std::size_t index{ head.m_first }; index <= runs[lastRun].m_last; ++index)
            {
                const Models::RefineStep& step{ steps[index] };
                groupCost += step.m_expectedCost;
                states[static_cast<std::size_t>(step.m_slot)] = step.m_to;
            }
            cumulative += groupCost;

            // 행 번호: 묶인 덩어리 수 기준 ("1~5" = 5부위)
            const std::size_t firstNumber{ rowNumber + 1 };
            rowNumber += lastRun - firstRun + 1;
            RefineRouteRow row;
            row.m_order = firstNumber == rowNumber ? std::to_wstring(firstNumber) : std::format(ORDER_RANGE_FORMAT, firstNumber, rowNumber);
            switch (head.m_action)
            {
            case Models::RefineAction::ACTION_REGULAR:
                row.m_description = std::format(REGULAR_ROUTE_FORMAT, JoinSlotNames(slots), GetTierText(head.m_tier), head.m_fromValue, head.m_toValue);
                break;
            case Models::RefineAction::ACTION_ADVANCED:
                row.m_description = std::format(ADVANCED_ROUTE_FORMAT, JoinSlotNames(slots), head.m_fromValue, head.m_toValue);
                break;
            case Models::RefineAction::ACTION_INHERIT:
                row.m_description = std::format(INHERIT_ROUTE_FORMAT, JoinSlotNames(slots), head.m_fromValue, head.m_toValue);
                row.m_isInherit = true;
                break;
            }

            const double level{ GetAverageLevel(states) };
            row.m_itemLevel = FormatLevel(level);
            row.m_cost = FormatShortGold(groupCost);
            row.m_cumulative = FormatShortGold(cumulative);
            if (isItemLevelMode && !hasReached && level >= static_cast<double>(m_resultRequest.m_targetItemLevel))
            {
                row.m_isReached = true;
                hasReached = true;
            }
            rows.push_back(std::move(row));
            firstRun = lastRun + 1;
        }

        const std::wstring totalGold{ Core::NumberFormat::FormatNumber(m_result->m_totalCost, GOLD_DECIMALS) };   // 보유 반영 후 총 골드
        const std::wstring startLevel{ FormatLevel(m_result->m_startItemLevel) };
        const std::wstring achievedLevel{ FormatLevel(m_result->m_achievedItemLevel) };
        std::wstring totalText{ m_result->m_holdingSavings >= MIN_SHOWN_AMOUNT   // 보유 재료로 줄어든 골드가 있으면 함께 표시
            ? std::format(TOTAL_HOLDING_FORMAT, totalGold, Core::NumberFormat::FormatNumber(m_result->m_holdingSavings, GOLD_DECIMALS), startLevel, achievedLevel)
            : std::format(TOTAL_FORMAT, totalGold, startLevel, achievedLevel) };
        m_view->ShowRoute(std::move(totalText), rows);
    }

    // 상단 상태: 조회 중 · 계산 중 · 가격 없음 · 마지막 갱신 시각
    void RefineSimulatorManager::RefreshStatus()
    {
        if (!m_view) return;
        m_view->SetCalculateBusy(m_isManualCalculation && (m_calculationTask.IsRunning() || m_isCalculationDirty));   // 계산 버튼 진행 상태
        if (m_refreshTask.IsRunning())
        {
            m_view->SetStatusText(std::wstring{ REFRESHING_TEXT });
            return;
        }
        if (m_armoryTask.IsRunning())   // 캐릭터 조회 중이면
        {
            m_view->SetStatusText(std::format(LOOKING_UP_FORMAT, m_lookupName));   // "'이름' 조회 중..."
            return;
        }
        if (m_lookupMessage.has_value())   // 조회 결과 · 오류 안내가 있으면 먼저 보여 줌
        {
            m_view->SetStatusText(*m_lookupMessage);
            return;
        }
        if (!m_service->HasPrices())
        {
            m_view->SetStatusText(std::wstring{ NO_PRICE_TEXT });
            return;
        }
        if (m_calculationTask.IsRunning() || m_isCalculationDirty)
        {
            m_view->SetStatusText(std::wstring{ CALCULATING_TEXT });
            return;
        }

        const std::optional<std::int64_t>& lastUpdated{ m_service->GetLastUpdated() };
        m_view->SetStatusText(lastUpdated.has_value() ? std::format(STATUS_FORMAT, Core::LocalTime::FormatClock(*lastUpdated)) : std::wstring{ STATUS_NO_UPDATE_TEXT });
    }
}
