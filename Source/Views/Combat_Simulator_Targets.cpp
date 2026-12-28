module LostArkMultiTool.Views.CombatSimulatorTargets;  // 전투력 시뮬레이터 목표 저장 · 복원 모듈 구현 파일

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.CombatPhaseModel;  // 2부 전투력 상대 모델 가져오기
import LostArkMultiTool.Models.CombatExtraState;  // 아크 그리드 젬 효과 이름 · 코어 등급 가져오기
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

        // 저장된 목표 하나를 지금 값과 비교해 복원할 값 고르기 (단계 · 레벨 · 등급처럼 클수록 좋은 값에만 씀)
        //   올리는 목표(시작 < 목표) = 지금 값이 이미 목표 이상이면 지나간 목표라 버림, 낮춘 목표(목표 < 시작) = 일부러 정한 것이라 유지
        //   안 바꾼 칸(목표 = 시작) = 현재 유지, 시작 값을 모르는 예전 파일 = 지금보다 높은 목표만 유지
        template <typename T>  // 정수 단계 또는 등급 열거형
        [[nodiscard]] T PickTarget(const std::optional<T>& goal, const std::optional<T>& start, T now)  // 복원할 값 고르기
        {
            if (!goal.has_value()) return now;  // 저장된 목표가 없으면 현재 유지
            const bool isLowered{ start.has_value() && *goal < *start };  // 일부러 낮춘 목표인지
            if (isLowered) return *goal;  // 낮춘 목표는 유지
            const bool isUnchanged{ start.has_value() && *goal == *start };  // 정할 때 바꾸지 않은 칸인지
            return !isUnchanged && *goal > now ? *goal : now;  // 아직 못 미친 목표만 유지, 이미 지났으면 현재로
        }

        // 각인 · 코어 · 젬 효과 목표 복원 (같은 이름 · 같은 칸일 때만, 계산 제외 항목은 Apply 함수가 거름)
        void RestoreSetup(const Services::CombatPhaseSettings& phase, Core::PhaseCombatState& target)  // 각인 · 아크 그리드 목표 복원
        {
            for (const Services::CombatEngravingTarget& saved : phase.m_engravingTargets)  // 저장된 각인마다
            {
                const auto found{ std::ranges::find(target.m_engravings, saved.m_name, &Core::PhaseEngraving::m_name) };  // 같은 이름의 각인 찾기
                if (found == target.m_engravings.end()) continue;  // 각인을 바꿨으면 건너뜀
                (void)Core::ApplyEngraving(*found, PickTarget(saved.m_bookLevel, saved.m_startBook, found->m_bookLevel), PickTarget(saved.m_slotLevel, saved.m_startSlot, found->m_slotLevel));  // 저장된 칸만 목표로 (없는 칸 · 지나간 목표는 현재 유지)
            }
            for (const Services::CombatArkCoreTarget& saved : phase.m_arkCoreTargets)  // 저장된 코어마다
            {
                const auto found{ std::ranges::find_if(target.m_arkCores, [&saved](const Core::PhaseArkCore& core) { return core.m_slotIndex == static_cast<std::size_t>(saved.m_slotIndex) && core.m_name == saved.m_name; }) };  // 같은 칸 · 같은 이름의 코어 찾기
                if (found == target.m_arkCores.end()) continue;  // 코어를 바꿨으면 건너뜀
                if (saved.m_grade.has_value() && *saved.m_grade != Models::ArkCoreGrade::CORE_RELIC && *saved.m_grade != Models::ArkCoreGrade::CORE_ANCIENT) continue;  // 유물 · 고대가 아닌 목표 등급은 잘못된 값이라 통째로 건너뜀
                Core::ApplyArkCore(*found, PickTarget(saved.m_grade, saved.m_startGrade, found->m_grade), PickTarget(saved.m_points, saved.m_startPoints, found->m_points));  // 저장된 칸만 목표로 (지나간 목표는 현재 유지)
            }
            if (!Core::HasArkGems(target)) return;  // 젬 정보가 없으면 젬 목표는 복원하지 않음 (아직 현재 값 그대로라 여기서 판단)
            for (const Services::CombatArkGemTarget& saved : phase.m_arkGemTargets)  // 저장된 젬 효과마다
            {
                const auto name{ std::ranges::find(Models::ARK_GEM_EFFECT_NAMES, std::string_view{ saved.m_name }) };  // 효과 이름 찾기
                if (name == Models::ARK_GEM_EFFECT_NAMES.end()) continue;  // 모르는 효과면 건너뜀
                const std::size_t effect{ static_cast<std::size_t>(std::distance(Models::ARK_GEM_EFFECT_NAMES.begin(), name)) };  // 효과 번호
                (void)Core::ApplyArkGemLevel(target, effect, PickTarget(std::optional{ saved.m_level }, saved.m_startLevel, target.m_arkGemLevels[effect]));  // 목표 레벨 합으로 (역할에 안 맞는 효과는 그대로)
            }
        }

        // 각인 · 코어 · 젬 효과 목표 저장 (현재와 다른 칸만)
        void StoreSetup(const Core::PhaseCombatState& current, const Core::PhaseCombatState& target, Services::CombatPhaseSettings& phase)  // 각인 · 아크 그리드 목표 저장
        {
            const auto changed{ [](const auto& now, const auto& goal) { return goal != now ? std::optional{ goal } : std::nullopt; } };  // 바뀐 값만 남기는 람다
            const auto started{ [](const auto& now, const auto& goal) { return goal != now ? std::optional{ now } : std::nullopt; } };   // 바뀐 칸의 시작 값(현재)만 남기는 람다

            phase.m_engravingTargets.clear();  // 다시 만듦
            for (std::size_t index{}; index < target.m_engravings.size() && index < current.m_engravings.size(); ++index)  // 각인마다
            {
                const Core::PhaseEngraving& now{ current.m_engravings[index] };   // 현재 각인
                const Core::PhaseEngraving& goal{ target.m_engravings[index] };   // 목표 각인
                if (goal != now) phase.m_engravingTargets.push_back(Services::CombatEngravingTarget{ goal.m_name, changed(now.m_bookLevel, goal.m_bookLevel), changed(now.m_slotLevel, goal.m_slotLevel),  // 바뀐 칸 저장
                    started(now.m_bookLevel, goal.m_bookLevel), started(now.m_slotLevel, goal.m_slotLevel) });  // 바뀐 칸의 시작 값
            }

            phase.m_arkCoreTargets.clear();  // 다시 만듦
            for (std::size_t index{}; index < target.m_arkCores.size() && index < current.m_arkCores.size(); ++index)  // 코어마다
            {
                const Core::PhaseArkCore& now{ current.m_arkCores[index] };   // 현재 코어
                const Core::PhaseArkCore& goal{ target.m_arkCores[index] };   // 목표 코어
                if (goal != now) phase.m_arkCoreTargets.push_back(Services::CombatArkCoreTarget{ static_cast<int>(goal.m_slotIndex), goal.m_name, changed(now.m_grade, goal.m_grade), changed(now.m_points, goal.m_points),  // 바뀐 칸 저장
                    started(now.m_grade, goal.m_grade), started(now.m_points, goal.m_points) });  // 바뀐 칸의 시작 값
            }

            phase.m_arkGemTargets.clear();  // 다시 만듦
            for (std::size_t index{}; index < target.m_arkGemLevels.size(); ++index)  // 젬 효과마다
            {
                if (target.m_arkGemLevels[index] == current.m_arkGemLevels[index]) continue;  // 안 바꾼 효과는 저장하지 않음
                phase.m_arkGemTargets.push_back(Services::CombatArkGemTarget{ std::string{ Models::ARK_GEM_EFFECT_NAMES[index] }, target.m_arkGemLevels[index], current.m_arkGemLevels[index] });  // 효과 이름 · 목표 레벨 합 · 시작 레벨 합
            }
        }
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
                if (!IsGemLevelInRange(phase.m_gemTargets[index])) continue;  // 범위 밖 값은 현재 유지
                const std::optional<int> start{ index < phase.m_gemStarts.size() && IsGemLevelInRange(phase.m_gemStarts[index]) ? std::optional{ phase.m_gemStarts[index] } : std::nullopt };  // 시작 레벨 (예전 파일이면 모름)
                target.m_gemLevels[index] = PickTarget(std::optional{ phase.m_gemTargets[index] }, start, target.m_gemLevels[index]);  // 지나간 목표 · 안 바꾼 보석은 현재 유지
            }
        }

        // 기량: 계산 제외라 저장된 목표(Phase2.Prowess)는 읽기만 하고 반영하지 않음 (저장소가 값을 그대로 보존)

        // 마력 주입 슬롯: 같은 순서 · 같은 부위일 때만 위상 → 줄 순서로 반영
        for (std::size_t index{}; index < phase.m_slotTargets.size() && index < target.m_slots.size(); ++index)  // 슬롯마다
        {
            const Services::CombatPhaseSlotTarget& saved{ phase.m_slotTargets[index] };  // 저장된 슬롯 목표
            Core::PhaseSlot& slot{ target.m_slots[index] };  // 목표 슬롯
            if (saved.m_type != slot.m_type) continue;  // 부위가 바뀌었으면 건너뜀
            if (saved.m_phase >= Data::MIN_PHASE)  // 저장된 목표 위상이 있으면 (0 = 현재 유지)
            {
                if (const int goalPhase{ PickTarget(std::optional{ saved.m_phase }, saved.m_startPhase, slot.m_phase) }; goalPhase != slot.m_phase) Core::ApplySlotPhase(slot, goalPhase);  // 목표 위상으로 (지나간 목표면 현재 줄 수치 그대로)
            }
            for (std::size_t line{}; line < saved.m_lines.size() && line < slot.m_lines.size(); ++line)  // 줄마다
            {
                const std::optional<Data::EnchantKind> kind{ Data::ParseEnchantKind(saved.m_lines[line].m_kind) };     // 저장된 종류
                const std::optional<Data::EnchantGrade> grade{ Data::ParseEnchantGrade(saved.m_lines[line].m_grade) };  // 저장된 등급
                if (kind.has_value() && grade.has_value()) Core::ApplyEnchantLine(slot, line, *kind, *grade);  // 둘 다 읽혔을 때만 반영 (빈 종류 = 현재 유지)
            }
        }

        // 연마 부위: 같은 순서 · 같은 부위일 때만 목표 단계 + 줄마다 번뜩임 종류 반영
        for (std::size_t index{}; index < phase.m_polishTargets.size() && index < target.m_polishParts.size(); ++index)  // 부위마다
        {
            const Services::CombatPolishPartTarget& saved{ phase.m_polishTargets[index] };  // 저장된 부위 목표
            Core::PhasePolishPart& part{ target.m_polishParts[index] };  // 목표 부위
            if (saved.m_type != part.m_type) continue;  // 부위가 바뀌었으면 건너뜀
            const Core::PhasePolishPart now{ part };  // 현재 부위 복사 (아직 현재 값 그대로)
            if (saved.m_grade.has_value() && now.m_grade.has_value())  // 저장된 목표 등급이 있고 지금 등급을 알면
            {
                const int nowGrade{ static_cast<int>(*now.m_grade) };  // 지금 등급 칸 번호
                Core::ApplyGearGrade(part, now, static_cast<std::size_t>(PickTarget(saved.m_grade, saved.m_startGrade, nowGrade)));  // 목표 등급으로 (지나간 목표 · 잠긴 부위면 그대로)
            }
            if (saved.m_stage.has_value())  // 저장된 목표 단계가 있으면
            {
                Core::ApplyPolishStage(part, now, PickTarget(saved.m_stage, saved.m_startStage, now.m_stage));  // 목표 단계로 (지나간 목표 · 잠긴 부위면 그대로)
            }
            for (std::size_t line{}; line < saved.m_lines.size() && line < part.m_lines.size(); ++line)  // 줄마다
            {
                const auto found{ std::ranges::find(POLISH_KIND_KEYS, std::string_view{ saved.m_lines[line] }) };  // 종류 키 찾기
                if (found == POLISH_KIND_KEYS.end()) continue;  // 빈 키 · 모르는 키 = 현재 유지
                (void)Core::ApplyPolishFlash(part, line, static_cast<Data::PolishKind>(std::distance(POLISH_KIND_KEYS.begin(), found)), target.m_isSupporter);  // 번뜩임 값으로 (그 줄에 나올 수 없으면 그대로)
            }
        }

        // 슬롯 재련: 같은 Type의 부위에 목표 단계 반영 (안 낀 부위는 건너뜀)
        for (const Services::CombatRefineTarget& saved : phase.m_refineTargets)  // 저장된 부위마다
        {
            const std::optional<std::size_t> index{ FindRefineIndex(target, saved.m_type) };  // 같은 부위 찾기
            if (!index.has_value()) continue;  // 없으면 건너뜀
            Core::PhaseRefinePart& part{ target.m_refineParts[*index] };  // 목표 부위 (아직 현재 값 그대로)
            const Core::PhaseRefinePart now{ part };  // 현재 부위 복사
            Core::ApplyRefineStage(part, now, PickTarget(std::optional{ saved.m_stage }, saved.m_startStage, now.m_stage));  // 목표 단계로 (지나간 목표면 현재 그대로)
        }
        RestoreSetup(phase, target);  // 각인 · 아크 그리드 목표
    }

    // 목표 → 2부 저장 설정 (현재와 다른 값만 + 그때의 현재 값 → 게임에서 올린 뒤 다시 조회해도 낮은 옛 목표로 덮지 않음)
    void StoreTargets(const Core::PhaseCombatState& current, const Core::PhaseCombatState& target, Services::CombatPhaseSettings& phase)
    {
        const bool hasGemChange{ target.m_gemLevels != current.m_gemLevels };  // 보석 목표를 바꿨는지
        phase.m_gemTargets = hasGemChange ? target.m_gemLevels : std::vector<int>{};   // 현재와 같으면 저장 안 함
        phase.m_gemStarts = hasGemChange ? current.m_gemLevels : std::vector<int>{};   // 목표를 정할 때의 레벨 (안 바꾼 보석도 구분할 수 있게 전부)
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
            if (goal.m_phase != now.m_phase) saved.m_startPhase = now.m_phase;  // 바뀐 위상의 시작 값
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

        // 연마 부위: 바뀐 단계 · 바뀐 줄의 종류 키만
        phase.m_polishTargets.clear();  // 다시 만듦
        for (std::size_t index{}; index < target.m_polishParts.size() && index < current.m_polishParts.size(); ++index)  // 부위마다
        {
            const Core::PhasePolishPart& now{ current.m_polishParts[index] };   // 현재 부위
            const Core::PhasePolishPart& goal{ target.m_polishParts[index] };   // 목표 부위
            Services::CombatPolishPartTarget saved{ goal.m_type, {} };  // Type
            if (goal.m_stage != now.m_stage)  // 연마 단계를 바꿨으면 (안 바꾸면 현재 유지)
            {
                saved.m_stage = goal.m_stage;  // 목표 단계
                saved.m_startStage = now.m_stage;  // 시작 단계
            }
            if (goal.m_grade != now.m_grade && goal.m_grade.has_value() && now.m_grade.has_value())  // 등급을 바꿨으면 (안 바꾸면 현재 유지)
            {
                saved.m_grade = static_cast<int>(*goal.m_grade);  // 목표 등급 칸 번호
                saved.m_startGrade = static_cast<int>(*now.m_grade);  // 시작 등급 칸 번호
            }
            for (std::size_t line{}; line < goal.m_lines.size(); ++line)  // 줄마다 (목표에서 새로 열린 줄까지)
            {
                const Core::PhasePolishLine nowLine{ line < now.m_lines.size() ? now.m_lines[line] : Core::MakeOpenedPolishLine() };  // 현재 줄 (새 줄이면 공식 확률 평균)
                const Core::PhasePolishLine& goalLine{ goal.m_lines[line] };  // 목표 줄
                const bool isChanged{ goalLine != nowLine && goalLine.m_kind.has_value() };  // 바뀐 줄인지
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
            const int startStage{ current.m_refineParts[index].m_stage };  // 시작 단계 (지금 현재)
            if (goal.m_stage != startStage) phase.m_refineTargets.push_back(Services::CombatRefineTarget{ goal.m_type, goal.m_stage, startStage });  // 바뀐 단계 · 시작 단계 저장
        }
        StoreSetup(current, target, phase);  // 각인 · 아크 그리드 목표
    }
}
