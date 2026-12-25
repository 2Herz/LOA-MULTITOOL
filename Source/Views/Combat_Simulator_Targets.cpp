module LostArkMultiTool.Views.CombatSimulatorTargets;  // 전투력 시뮬레이터 목표 저장 · 복원 모듈 구현 파일

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.CombatPhaseModel;  // 2부 전투력 상대 모델 가져오기
import LostArkMultiTool.Models.CombatPhaseData;  // 2부 수치 데이터 가져오기 (위상 · 보석 범위)
import LostArkMultiTool.Services.CombatSimulatorStore;  // 전투력 시뮬레이터 저장소 가져오기

namespace LostArkMultiTool::Views  // 화면 네임스페이스 시작
{
    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        namespace Data = Models::CombatPhaseData;  // 2부 수치 데이터 네임스페이스 별칭

        // 연마 목표 저장 키 (PolishKind 순서, 저장 파일 "Phase2.Polish[].Lines")
        constexpr std::array<std::string_view, Data::POLISH_KIND_COUNT> POLISH_KIND_KEYS{
            "WEAPON_ATTACK_PERCENT", "BASE_ATTACK", "MAIN_STAT", "MAX_MANA", "MAX_HEALTH", "STAGGER", "SPECIAL" };
    }

    bool IsGemLevelInRange(int level) noexcept  // 보석 레벨이 허용 범위 안인지 검사
    {
        return level >= Data::MIN_GEM_LEVEL && level <= Data::MAX_GEM_LEVEL;  // 최소 ~ 최대 레벨 안이면 true
    }

    // 장비 Type → 재련 부위 번호 (없으면 nullopt, 재련 부위 Type은 서로 겹치지 않음)
    std::optional<std::size_t> FindRefineIndex(const Core::PhaseCombatState& state, std::string_view type)
    {
        const auto found{ std::ranges::find(state.m_refineParts, type, &Core::PhaseRefinePart::m_type) };  // Type이 같은 부위 검색
        if (found == state.m_refineParts.end()) return std::nullopt;  // 없으면 값 없음
        return static_cast<std::size_t>(std::distance(state.m_refineParts.begin(), found));  // 부위 번호 반환
    }

    // 저장된 2부 목표를 목표 상태에 다시 넣음 (보석 개수 · 슬롯 부위가 지금과 같을 때만, 범위 밖 값은 맞추거나 건너뜀)
    void RestoreTargets(const Services::CombatPhaseSettings& phase, Core::PhaseCombatState& target)
    {
        // 보석: 저장된 개수가 지금 장착 개수와 같을 때만 (범위 밖 값 = 현재 그대로 둔 보석)
        if (phase.m_gemTargets.size() == target.m_gemLevels.size())  // 개수가 같으면
        {
            for (std::size_t index{}; index < target.m_gemLevels.size(); ++index)  // 보석마다
            {
                if (IsGemLevelInRange(phase.m_gemTargets[index])) target.m_gemLevels[index] = phase.m_gemTargets[index];  // 범위 안 값만 반영
            }
        }

        // 기량: 계산 제외라 저장된 목표(Phase2.Prowess)는 읽기만 하고 반영하지 않음 (저장소가 값을 그대로 보존)

        // 마력 주입 슬롯: 같은 순서 · 같은 부위일 때만 위상 → 줄 순서로 반영
        for (std::size_t index{}; index < phase.m_slotTargets.size() && index < target.m_slots.size(); ++index)  // 슬롯마다
        {
            const Services::CombatPhaseSlotTarget& saved{ phase.m_slotTargets[index] };  // 저장된 슬롯 목표
            Core::PhaseSlot& slot{ target.m_slots[index] };  // 목표 슬롯
            if (saved.m_type != slot.m_type) continue;  // 부위가 바뀌었으면 건너뜀
            if (saved.m_phase >= Data::MIN_PHASE) Core::ApplySlotPhase(slot, saved.m_phase);  // 목표 위상 (0 = 현재 유지)
            for (std::size_t line{}; line < saved.m_lines.size() && line < slot.m_lines.size(); ++line)  // 줄마다
            {
                const std::optional<Data::EnchantKind> kind{ Data::ParseEnchantKind(saved.m_lines[line].m_kind) };     // 저장된 종류
                const std::optional<Data::EnchantGrade> grade{ Data::ParseEnchantGrade(saved.m_lines[line].m_grade) };  // 저장된 등급
                if (kind.has_value() && grade.has_value()) Core::ApplyEnchantLine(slot, line, *kind, *grade);  // 둘 다 읽혔을 때만 반영 (빈 종류 = 현재 유지)
            }
        }

        // 연마 부위: 같은 순서 · 같은 부위일 때만 줄마다 번뜩임 종류 반영
        for (std::size_t index{}; index < phase.m_polishTargets.size() && index < target.m_polishParts.size(); ++index)  // 부위마다
        {
            const Services::CombatPolishPartTarget& saved{ phase.m_polishTargets[index] };  // 저장된 부위 목표
            Core::PhasePolishPart& part{ target.m_polishParts[index] };  // 목표 부위
            if (saved.m_type != part.m_type) continue;  // 부위가 바뀌었으면 건너뜀
            for (std::size_t line{}; line < saved.m_lines.size() && line < part.m_lines.size(); ++line)  // 줄마다
            {
                const auto found{ std::ranges::find(POLISH_KIND_KEYS, std::string_view{ saved.m_lines[line] }) };  // 종류 키 찾기
                if (found == POLISH_KIND_KEYS.end()) continue;  // 빈 키 · 모르는 키 = 현재 유지
                (void)Core::ApplyPolishFlash(part, line, static_cast<Data::PolishKind>(std::distance(POLISH_KIND_KEYS.begin(), found)));  // 번뜩임 값으로 (그 줄에 나올 수 없으면 그대로)
            }
        }

        // 슬롯 재련: 같은 Type의 부위에 목표 단계 반영 (안 낀 부위는 건너뜀)
        for (const Services::CombatRefineTarget& saved : phase.m_refineTargets)  // 저장된 부위마다
        {
            const std::optional<std::size_t> index{ FindRefineIndex(target, saved.m_type) };  // 같은 부위 찾기
            if (!index.has_value()) continue;  // 없으면 건너뜀
            Core::PhaseRefinePart& part{ target.m_refineParts[*index] };  // 목표 부위 (아직 현재 값 그대로)
            const Core::PhaseRefinePart now{ part };  // 현재 부위 복사
            Core::ApplyRefineStage(part, now, saved.m_stage);  // 목표 단계로
        }
    }

    // 목표 → 2부 저장 설정 (현재와 다른 값만 → 게임에서 올린 뒤 다시 조회해도 낮은 옛 목표로 덮지 않음)
    void StoreTargets(const Core::PhaseCombatState& current, const Core::PhaseCombatState& target, Services::CombatPhaseSettings& phase)
    {
        phase.m_gemTargets = target.m_gemLevels != current.m_gemLevels ? target.m_gemLevels : std::vector<int>{};   // 현재와 같으면 저장 안 함
        // phase.m_prowessTarget은 건드리지 않음 (기량은 계산 제외, 저장 파일에 있던 값을 그대로 다시 씀)

        // 마력 주입 슬롯: 바뀐 위상 · 바뀐 줄만 (위상만 바꿔서 수치가 달라진 줄은 저장하지 않음)
        phase.m_slotTargets.clear();  // 다시 만듦
        for (std::size_t index{}; index < target.m_slots.size() && index < current.m_slots.size(); ++index)  // 슬롯마다
        {
            const Core::PhaseSlot& now{ current.m_slots[index] };   // 현재 슬롯
            const Core::PhaseSlot& goal{ target.m_slots[index] };   // 목표 슬롯
            Core::PhaseSlot moved{ now };  // 현재 줄을 목표 위상으로 옮긴 비교용 슬롯
            Core::ApplySlotPhase(moved, goal.m_phase);  // 목표 위상 수치로 옮김

            Services::CombatPhaseSlotTarget saved{ goal.m_type, goal.m_phase != now.m_phase ? goal.m_phase : 0, {} };  // Type · 바뀐 위상 (0 = 현재 유지)
            for (std::size_t line{}; line < goal.m_lines.size() && line < moved.m_lines.size(); ++line)  // 줄마다
            {
                const Core::PhaseEnchantLine& goalLine{ goal.m_lines[line] };  // 목표 줄
                const bool isChanged{ goalLine != moved.m_lines[line] && goalLine.m_kind.has_value() && goalLine.m_grade.has_value() };  // 종류 · 등급을 바꾼 줄인지
                saved.m_lines.push_back(isChanged  // 바뀐 줄은 종류 · 등급 이름, 아니면 빈 목표(현재 유지)
                    ? Services::CombatPhaseLineTarget{ std::string{ Data::GetEnchantKindName(*goalLine.m_kind) }, std::string{ Data::GetEnchantGradeName(*goalLine.m_grade) } }
                    : Services::CombatPhaseLineTarget{});
            }
            phase.m_slotTargets.push_back(std::move(saved));  // 슬롯 목표 추가
        }

        // 연마 부위: 바뀐 줄의 종류 키만
        phase.m_polishTargets.clear();  // 다시 만듦
        for (std::size_t index{}; index < target.m_polishParts.size() && index < current.m_polishParts.size(); ++index)  // 부위마다
        {
            const Core::PhasePolishPart& now{ current.m_polishParts[index] };   // 현재 부위
            const Core::PhasePolishPart& goal{ target.m_polishParts[index] };   // 목표 부위
            Services::CombatPolishPartTarget saved{ goal.m_type, {} };  // Type
            for (std::size_t line{}; line < goal.m_lines.size() && line < now.m_lines.size(); ++line)  // 줄마다
            {
                const Core::PhasePolishLine& goalLine{ goal.m_lines[line] };  // 목표 줄
                const bool isChanged{ goalLine != now.m_lines[line] && goalLine.m_kind.has_value() };  // 바뀐 줄인지
                const std::size_t kindIndex{ isChanged ? static_cast<std::size_t>(*goalLine.m_kind) : POLISH_KIND_KEYS.size() };  // 종류 번호 (안 바뀌면 범위 밖)
                saved.m_lines.emplace_back(kindIndex < POLISH_KIND_KEYS.size() ? POLISH_KIND_KEYS[kindIndex] : std::string_view{});  // 종류 키 또는 빈 글자
            }
            phase.m_polishTargets.push_back(std::move(saved));  // 부위 목표 추가
        }

        // 슬롯 재련: 단계를 바꾼 부위만
        phase.m_refineTargets.clear();  // 다시 만듦
        for (std::size_t index{}; index < target.m_refineParts.size() && index < current.m_refineParts.size(); ++index)  // 부위마다
        {
            const Core::PhaseRefinePart& goal{ target.m_refineParts[index] };  // 목표 부위
            if (goal.m_stage != current.m_refineParts[index].m_stage) phase.m_refineTargets.push_back(Services::CombatRefineTarget{ goal.m_type, goal.m_stage });  // 바뀐 단계 저장
        }
    }
}
