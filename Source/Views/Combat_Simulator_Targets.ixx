export module LostArkMultiTool.Views.CombatSimulatorTargets;  // 전투력 시뮬레이터 목표 저장 · 복원 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.CombatPhaseModel;  // 2부 전투력 상태 (현재 · 목표)
import LostArkMultiTool.Services.CombatSimulatorStore;  // 저장 목표 모양 (CombatPhaseSettings)

// 전투력 시뮬레이터 목표 상태 ↔ 저장 목표 변환 (상태 없음, 파일 · 화면은 모름)
export namespace LostArkMultiTool::Views  // 화면 네임스페이스 내보내기 시작
{
    // 보석 레벨이 허용 범위(광휘 1 ~ 성휘 12) 안인지
    [[nodiscard]] bool IsGemLevelInRange(int level) noexcept;

    // 장비 Type → 재련 부위 번호 (없으면 nullopt)
    [[nodiscard]] std::optional<std::size_t> FindRefineIndex(const Core::PhaseCombatState& state, std::string_view type);

    // 저장된 2부 목표를 목표 상태에 다시 넣음 (보석 개수 · 슬롯 부위 · 각인 이름 · 코어가 지금과 같을 때만, 범위 밖 값 · 계산 제외 항목은 맞추거나 건너뜀)
    // 올리는 목표인데 지금 값이 이미 목표 이상이면 버리고 현재로, 일부러 낮춘 목표는 유지 (시작 값이 없는 예전 파일은 지금보다 낮은 목표를 버림)
    void RestoreTargets(const Services::CombatPhaseSettings& phase, Core::PhaseCombatState& target);

    // 목표 → 저장 목표 (현재와 다른 값 + 그때의 현재 값만, 캐릭터 이름 · 예전 기량 목표는 건드리지 않음)
    void StoreTargets(const Core::PhaseCombatState& current, const Core::PhaseCombatState& target, Services::CombatPhaseSettings& phase);
}
