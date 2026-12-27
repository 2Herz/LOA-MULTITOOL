module LostArkMultiTool.Views.RefineSimulatorManager;

// 재련 시뮬레이터 매니저 중 사용자 입력: 일괄 목표 · 슬롯 표(포함 · 단계 · 선택 재료 · 상세 대상) · 재료 표 · 1회 시도 비용 표 편집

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
        namespace RefineData = Models::RefineData;   // 재련 표 별칭
        using RefineData::RefineMaterial;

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

    // 포함 슬롯 목표 일괄: 0 ~ 25 숫자일 때만, 포함한 슬롯마다 목표를 맞춤 (현재보다 낮으면 현재로)
    void RefineSimulatorManager::OnBulkTarget(const std::wstring& text)
    {
        const std::optional<double> value{ ParseNumber(std::wstring{ TrimSpaces(text) }) };   // 숫자로
        if (!value.has_value()) return;   // 숫자가 아니면 무시
        const int stage{ std::clamp(static_cast<int>(*value), RefineData::MIN_STAGE, RefineData::MAX_STAGE) };   // 범위 맞춤

        bool isChanged{};   // 바뀐 슬롯이 있는지
        for (std::size_t slot{}; slot < Models::REFINE_SLOT_COUNT; ++slot)   // 슬롯마다
        {
            if (!m_service->GetRequest().m_slots[slot].m_isSelected) continue;   // 제외한 슬롯은 그대로
            m_service->SetTargetStage(static_cast<Models::RefineSlot>(slot), stage);   // 목표 (현재 이상으로 맞춰짐)
            isChanged = true;
        }
        if (isChanged) MarkChanged(false);   // 저장 + 다시 계산 + 화면 갱신
    }

    // 슬롯 표 누르기: 이름 = 단계별 상세 대상, 계산 = 포함 ↔ 제외, 선택 재료 = 사용 ↔ 안 씀
    void RefineSimulatorManager::OnSlotCellClicked(std::size_t row, RefineSlotColumn column)
    {
        if (row >= Models::REFINE_SLOT_COUNT) return;   // 경계 검사
        const Models::RefineSlot slot{ static_cast<Models::RefineSlot>(row) };   // 슬롯
        const Models::RefineSlotSetting& setting{ m_service->GetRequest().m_slots[row] };   // 지금 입력

        switch (column)
        {
        case RefineSlotColumn::COLUMN_SLOT:   // 상세 대상만 바꿈 (저장 · 계산 없음)
            m_focusSlot = row;
            RefreshSlots();
            RefreshStages();
            return;
        case RefineSlotColumn::COLUMN_SELECTED:   // 포함 ↔ 제외
            m_service->SetSelected(slot, !setting.m_isSelected);
            MarkChanged(false);
            return;
        case RefineSlotColumn::COLUMN_SUPPORT:   // 선택 재료 사용 ↔ 안 씀
            m_service->SetUseSupport(slot, !setting.m_useSupport);
            MarkChanged(false);
            return;
        default:
            return;   // 그 밖의 칸은 누르기 동작 없음
        }
    }

    // 현재 · 목표 단계 입력 → 0 ~ 25로 맞춰서 반영 (목표는 현재 이상)
    void RefineSimulatorManager::OnSlotCellEdited(std::size_t row, RefineSlotColumn column, const std::wstring& text)
    {
        if (row >= Models::REFINE_SLOT_COUNT) return;   // 경계 검사
        const std::optional<double> value{ ParseNumber(text) };   // 숫자로
        if (!value.has_value())
        {
            RefreshSlots();   // 숫자가 아니면 원래 값으로 되돌림
            return;
        }

        const Models::RefineSlot slot{ static_cast<Models::RefineSlot>(row) };   // 슬롯
        const int stage{ static_cast<int>(*value) };   // 단계 (서비스가 범위를 맞춤)
        if (column == RefineSlotColumn::COLUMN_START) m_service->SetStartStage(slot, stage);         // 현재
        else if (column == RefineSlotColumn::COLUMN_TARGET) m_service->SetTargetStage(slot, stage);  // 목표
        else return;   // 그 밖의 칸은 편집 없음
        m_focusSlot = row;    // 고친 슬롯을 상세에 보여 줌
        MarkChanged(false);   // 저장 + 다시 계산 + 화면 갱신
    }

    // 거래 칸을 누르면 거래 ↔ 귀속 (귀속 = 보유를 먼저 쓰고 부족분만 비용, 보유 수량 · 저장 값은 그대로)
    void RefineSimulatorManager::OnMaterialCellClicked(std::size_t row, RefineMaterialColumn column)
    {
        if (row >= RefineData::MATERIAL_COUNT || column != RefineMaterialColumn::COLUMN_TRADE) return;   // 경계 검사 · 거래 칸만
        const RefineMaterial material{ static_cast<RefineMaterial>(row) };   // 재료
        m_service->SetBound(material, !m_service->GetPrices().m_isBound[row]);   // 전환
        MarkChanged(true);
    }

    // 가격 직접 입력 (다음 시세 갱신 때 거래소 시세로 덮어씀) · 보유 수량 직접 입력
    void RefineSimulatorManager::OnMaterialCellEdited(std::size_t row, RefineMaterialColumn column, const std::wstring& text)
    {
        if (row >= RefineData::MATERIAL_COUNT) return;   // 경계 검사

        if (column == RefineMaterialColumn::COLUMN_OWNED)   // 보유 수량 칸
        {
            const std::wstring_view trimmed{ TrimSpaces(text) };   // 양 끝 공백 제거
            const std::optional<double> owned{ trimmed.empty() ? std::optional<double>{ 0.0 } : ParseNumber(std::wstring{ trimmed }) };   // 비우면 0
            if (owned.has_value())   // 숫자일 때만 반영
            {
                m_service->SetHolding(static_cast<RefineMaterial>(row), *owned);   // 보유 수량 설정
                MarkChanged(true);    // 저장 + 보유 반영해서 다시 계산 + 재료 표 갱신
                return;
            }
            RefreshMaterials();   // 잘못 입력했으면 원래 값으로 되돌림
            return;
        }

        if (column != RefineMaterialColumn::COLUMN_PRICE) return;   // 그 밖의 칸은 편집 없음
        const std::optional<double> value{ ParseNumber(text) };   // 숫자로
        if (!value.has_value())
        {
            RefreshMaterials();   // 되돌림
            return;
        }

        m_service->SetPrice(static_cast<RefineMaterial>(row), *value);   // 가격
        MarkChanged(true);
    }

    // 1회 시도 비용 표의 묶음 고르기 (보이는 표만 바꿈, 저장 · 계산 없음)
    void RefineSimulatorManager::OnCostKindChanged(std::size_t kindIndex)   // kindIndex = 묶음 목록에서 고른 번호
    {
        if (kindIndex >= COST_KIND_ORDER.size()) return;   // 경계 검사
        m_costKindIndex = kindIndex;   // 보일 묶음
        RefreshCosts();                // 표 갱신
    }

    // 1회 시도 비용 입력 (행 = 시작 단계 0 ~ 24, 비우면 표의 기본값으로 되돌림)
    void RefineSimulatorManager::OnCostCellEdited(std::size_t row, RefineCostColumn column, const std::wstring& text)   // row = 시작 단계
    {
        if (row >= RefineData::STAGE_COUNT || m_costKindIndex >= COST_KIND_ORDER.size()) return;   // 경계 검사

        Models::RefineCostField field{};   // 고칠 항목
        switch (column)
        {
        case RefineCostColumn::COLUMN_STONE: field = Models::RefineCostField::FIELD_STONE; break;     // 파괴석 · 수호석
        case RefineCostColumn::COLUMN_FUSION: field = Models::RefineCostField::FIELD_FUSION; break;   // 루멘테르
        case RefineCostColumn::COLUMN_GOLD: field = Models::RefineCostField::FIELD_GOLD; break;       // 골드
        default: return;   // 그 밖의 칸은 편집 없음
        }

        const std::wstring_view trimmed{ TrimSpaces(text) };   // 양 끝 공백 제거
        const std::optional<double> amount{ trimmed.empty() ? std::nullopt : ParseNumber(std::wstring{ trimmed }) };   // 비우면 nullopt = 기본값
        if (!trimmed.empty() && !amount.has_value())   // 글자가 있는데 숫자가 아님
        {
            RefreshCosts();   // 잘못 입력했으면 원래 값으로 되돌림
            return;
        }

        m_service->SetAttemptCost(COST_KIND_ORDER[m_costKindIndex], RefineData::MIN_STAGE + static_cast<int>(row), field, amount);   // 1회 비용 한 칸
        MarkChanged(false);   // 저장 + 다시 계산 + 표 갱신 (1회 비용 표 포함)
    }
}
