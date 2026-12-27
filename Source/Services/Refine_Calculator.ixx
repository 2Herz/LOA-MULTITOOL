export module LostArkMultiTool.Services.RefineCalculator;

import std;
import LostArkMultiTool.Models.RefinePlan;

// 재련 시뮬레이터 계산 (2부 슬롯 재련, 데이터를 바꾸지 않는 순수 계산 → 백그라운드 스레드에서 호출해도 안전)
// 1) 단계별: 성공 확률(선택 재료 2배) · 장인의 기운(실패 시 그 시도 확률 × 0.465 누적, 100%면 확정 성공) → 기대 시도 수 · 장기백
// 2) 비용: 단계별 1회 시도 비용(표의 기본값 또는 사용자가 고친 값) + 선택 재료 × 거래소 단가 → 골드 환산
// 3) 보유: 귀속 재료는 보유를 먼저 쓰고 부족분만, 거래 재료는 필요한 만큼 전부 비용 (모든 슬롯 합계에서 한 번만 뺌)
// 4) 분포: 고정 시드 몬테카를로로 슬롯별 · 전체 시도 수와 골드의 평균 · 10% · 50% · 90% 백분위
export namespace LostArkMultiTool::Services::RefineCalculator
{
    // 장기백: 실패할 때마다 gain이 쌓여 ARTISAN_ENERGY_FULL에 닿으면 다음 시도가 확정 성공 → 최대 시도 번호 (rate ≤ 0이면 0)
    [[nodiscard]] int CalculateMaxTries(int successRate) noexcept;

    // 장인의 기운을 반영한 기대 시도 수 = Σ(i = 0 … 장기백 − 1) (1 − p)^i (rate ≤ 0이면 0)
    [[nodiscard]] double CalculateExpectedTries(int successRate) noexcept;

    // 비용을 내야 하는 수량: 귀속 = 필요 − 보유 (모자라지 않으면 0), 거래 = 보유와 상관없이 필요한 만큼 전부
    [[nodiscard]] double GetPurchaseAmount(double needed, double holding, bool isBound) noexcept;   // 계산과 화면이 같은 규칙을 씀

    // 슬롯 하나 · 단계 하나 (fromStage → fromStage + 1) → 기대 시도 · 기대 재료 · 기대 골드 (보유 반영 전, 0 ~ 24 밖이면 nullopt)
    // costTable이 비어 있으면(기본 생성) 표의 기본 비용으로 계산
    [[nodiscard]] std::optional<Models::RefineStageResult> CalculateStage(Models::RefineSlot slot, int fromStage, bool useSupport,   // 재련 한 단계만 따로 계산할 때 사용
        const Models::RefineCostTable& costTable, const Models::RefinePrices& prices);   // 고친 비용 · 재료 단가

    // 입력 전체 → 결과 (holdings = 재료별 보유 수량, 귀속 재료만 기대 소모에서 먼저 씀)
    [[nodiscard]] Models::RefineResult Calculate(const Models::RefineRequest& request, const Models::RefineCostTable& costTable,
        const Models::RefinePrices& prices, const Models::MaterialAmounts& holdings);
}
