module LostArkMultiTool.Views.RefineSimulatorManager;

// 재련 시뮬레이터 매니저 중 사용자 입력: 시작 프리셋 · 목표 기준 · 목표 레벨 · 부위 표 · 재료 표 편집
// (Refine_Simulator_Manager.cpp에서 옮김, 동작은 그대로)

import std;
import LostArkMultiTool.Core.RefineSimulationService;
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

        // ===== 입력 범위 =====
        constexpr int MIN_TARGET_ITEM_LEVEL{ 1600 };
        constexpr int MAX_TARGET_ITEM_LEVEL{ 1800 };
        constexpr EquipmentState DEFAULT_SERCA_STATE{ EquipmentTier::TIER_SERCA, Models::RefineData::MIN_SERCA_ENHANCEMENT, 0 };
        constexpr EquipmentState DEFAULT_AEGIR_STATE{ EquipmentTier::TIER_AEGIR, Models::RefineData::INHERIT_ENHANCEMENT, Models::RefineData::INHERIT_ADVANCED_ENHANCEMENT };

        // 입력 글자 → 숫자 (쉼표는 무시, 숫자가 아니면 nullopt)
        [[nodiscard]] std::optional<double> ParseNumber(const std::wstring& text)
        {
            std::string narrow;
            narrow.reserve(text.size());
            for (const wchar_t character : text)
            {
                if (character == L',') continue;
                if ((character < L'0' || character > L'9') && character != L'.') return std::nullopt;
                narrow.push_back(static_cast<char>(character));
            }
            if (narrow.empty()) return std::nullopt;

            double value{};
            const auto [end, error]{ std::from_chars(narrow.data(), narrow.data() + narrow.size(), value) };
            if (error != std::errc{} || end != narrow.data() + narrow.size()) return std::nullopt;
            return value;
        }
    }

    // ===================== 사용자 입력 =====================

    void RefineSimulatorManager::OnStartPresetSelected(std::size_t presetIndex)
    {
        if (presetIndex >= START_PRESETS.size()) return;
        m_lookupMessage.reset();   // 프리셋을 고르면 조회 안내는 지움
        m_service->ApplyStartPreset(START_PRESETS[presetIndex]);
        MarkChanged(false);
    }

    // 부위별 단계로 바꾸면 목표 칸을 지난 계산의 목표(없으면 시작 상태)로 채워서 시작
    void RefineSimulatorManager::OnTargetModeSelected(std::size_t modeIndex)
    {
        const Models::RefineTargetMode mode{ modeIndex == TARGET_MODE_STAGE_INDEX ? Models::RefineTargetMode::TARGET_STAGE : Models::RefineTargetMode::TARGET_ITEM_LEVEL };
        if (mode == m_service->GetRequest().m_targetMode) return;

        if (mode == Models::RefineTargetMode::TARGET_STAGE)
        {
            for (std::size_t slot{}; slot < Models::REFINE_SLOT_COUNT; ++slot)
            {
                const bool hasResult{ m_result.has_value() && m_result->m_failure == Models::RefineFailure::FAILURE_NONE };
                m_service->SetTarget(static_cast<Models::RefineSlot>(slot), hasResult ? m_result->m_slots[slot].m_terminal : m_service->GetRequest().m_starts[slot]);
            }
        }
        m_service->SetTargetMode(mode);
        MarkChanged(false);
    }

    // 목표 아이템 레벨: 범위 안의 숫자일 때만 반영 (입력 중인 "17" 같은 값은 무시)
    void RefineSimulatorManager::OnTargetItemLevelChanged(const std::wstring& text)
    {
        const std::optional<double> value{ ParseNumber(text) };
        if (!value.has_value()) return;

        const int level{ static_cast<int>(*value) };
        if (level < MIN_TARGET_ITEM_LEVEL || level > MAX_TARGET_ITEM_LEVEL || level == m_service->GetRequest().m_targetItemLevel) return;
        m_service->SetTargetItemLevel(level);
        MarkChanged(false);
    }

    // 장비 칸을 누르면 에기르 ↔ 세르카 (에기르 → 세르카 +11, 세르카 → 에기르 +20 · 상급 40)
    void RefineSimulatorManager::OnSlotCellClicked(std::size_t row, RefineSlotColumn column)
    {
        if (row >= Models::REFINE_SLOT_COUNT) return;
        const Models::RefineSlot slot{ static_cast<Models::RefineSlot>(row) };
        const Models::RefineRequest& request{ m_service->GetRequest() };
        const auto toggle{ [](const EquipmentState& state)
        {
            return state.m_tier == EquipmentTier::TIER_AEGIR ? DEFAULT_SERCA_STATE : DEFAULT_AEGIR_STATE;
        } };

        if (column == RefineSlotColumn::COLUMN_START_TIER)
        {
            m_service->SetStart(slot, toggle(request.m_starts[row]));
            MarkChanged(false);
        }
        else if (column == RefineSlotColumn::COLUMN_TARGET_TIER && request.m_targetMode == Models::RefineTargetMode::TARGET_STAGE)
        {
            m_service->SetTarget(slot, toggle(request.m_targets[row]));
            MarkChanged(false);
        }
    }

    // 강화 · 상급 숫자 입력 → 표 범위 안으로 맞춰서 반영
    void RefineSimulatorManager::OnSlotCellEdited(std::size_t row, RefineSlotColumn column, const std::wstring& text)
    {
        if (row >= Models::REFINE_SLOT_COUNT) return;
        const std::optional<double> value{ ParseNumber(text) };
        if (!value.has_value())
        {
            RefreshSlots();   // 숫자가 아니면 원래 값으로 되돌림
            return;
        }

        const Models::RefineSlot slot{ static_cast<Models::RefineSlot>(row) };
        const Models::RefineRequest& request{ m_service->GetRequest() };
        const bool isStart{ column == RefineSlotColumn::COLUMN_START_ENHANCEMENT || column == RefineSlotColumn::COLUMN_START_ADVANCED };
        const bool isAdvanced{ column == RefineSlotColumn::COLUMN_START_ADVANCED || column == RefineSlotColumn::COLUMN_TARGET_ADVANCED };
        EquipmentState state{ isStart ? request.m_starts[row] : request.m_targets[row] };

        const int number{ static_cast<int>(*value) };
        if (isAdvanced)
        {
            if (state.m_tier == EquipmentTier::TIER_SERCA) return;
            state.m_advancedEnhancement = std::clamp(number, 0, Models::RefineData::MAX_ADVANCED_ENHANCEMENT);
        }
        else
        {
            const int minLevel{ state.m_tier == EquipmentTier::TIER_SERCA ? Models::RefineData::MIN_SERCA_ENHANCEMENT : Models::RefineData::MIN_AEGIR_ENHANCEMENT };
            state.m_enhancement = std::clamp(number, minLevel, Models::RefineData::MAX_ENHANCEMENT);
        }

        if (isStart) m_service->SetStart(slot, state);
        else m_service->SetTarget(slot, state);
        MarkChanged(false);
    }

    // 거래 칸을 누르면 거래 ↔ 귀속 (귀속 재료는 비용 0)
    void RefineSimulatorManager::OnMaterialCellClicked(std::size_t row, RefineMaterialColumn column)
    {
        if (row >= Models::RefineData::MATERIAL_COUNT || column != RefineMaterialColumn::COLUMN_TRADE) return;
        const RefineMaterial material{ static_cast<RefineMaterial>(row) };
        m_service->SetBound(material, !m_service->GetPrices().m_isBound[row]);
        MarkChanged(true);
    }

    // 가격 직접 입력 (다음 시세 갱신 때 거래소 시세로 덮어씀) · 보유 수량 직접 입력
    void RefineSimulatorManager::OnMaterialCellEdited(std::size_t row, RefineMaterialColumn column, const std::wstring& text)
    {
        if (row >= Models::RefineData::MATERIAL_COUNT) return;   // 경계 검사

        if (column == RefineMaterialColumn::COLUMN_OWNED)   // 보유 수량 칸
        {
            const std::wstring_view trimmed{ TrimSpaces(text) };   // 양 끝 공백 제거
            const std::optional<double> owned{ trimmed.empty() ? std::optional<double>{ 0.0 } : ParseNumber(std::wstring{ trimmed }) };   // 비우면 0
            if (owned.has_value())   // 숫자일 때만 반영
            {
                m_service->SetHolding(static_cast<RefineMaterial>(row), *owned);   // 보유 수량 설정
                MarkChanged(true);    // 저장 + 보유 반영해서 다시 계산 + 재료 표 갱신 (가격표 캐시는 그대로)
                return;
            }
            RefreshMaterials();   // 잘못 입력했으면 원래 값으로 되돌림
            return;
        }

        if (column != RefineMaterialColumn::COLUMN_PRICE) return;   // 그 밖의 칸은 편집 없음
        const std::optional<double> value{ ParseNumber(text) };
        if (!value.has_value())
        {
            RefreshMaterials();
            return;
        }

        m_service->SetPrice(static_cast<RefineMaterial>(row), *value);
        MarkChanged(true);
    }
}
