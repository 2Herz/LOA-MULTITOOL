module LostArkMultiTool.Core.SelfTest.Checks;  // 자체 검사 · 2부 "이미 지나간 목표는 버리기" (저장 → 현재만 바뀐 상태에 복원)

import std;  // 표준 라이브러리
import LostArkMultiTool.Core.SelfTest.Support;  // 검사 공통 도구
import LostArkMultiTool.Core.CombatPhaseModel;  // 2부 상대 모델
import LostArkMultiTool.Models.CombatExtraState;  // 코어 등급
import LostArkMultiTool.Models.CombatPhaseData;  // 2부 수치 데이터
import LostArkMultiTool.Models.InfusionData;  // 마력 주입 옵션 종류
import LostArkMultiTool.Services.CombatSimulatorStore;  // 목표 저장 글자 (파일은 만들지 않음)
import LostArkMultiTool.Services.JSONValue;  // 저장 글자 다시 읽기
import LostArkMultiTool.Views.CombatSimulatorTargets;  // 목표 ↔ 저장 목표

namespace LostArkMultiTool::Core::SelfTest  // 자체 검사 네임스페이스
{
    namespace  // 이 파일에서만 쓰는 상수 · 도우미
    {
        namespace TargetData = Models::CombatPhaseData;       // 2부 수치 데이터
        constexpr double SAMPLE_WEAPON_EFFECT{ 120018.0 };    // 시험 무기 기본 효과
        constexpr std::string_view FROM_KEY{ "\"From\"" };    // 저장 글자의 시작 값 키
        constexpr std::string_view STAGE_KEY{ "\"Stage\"" };  // 저장 글자의 단계 키

        // 무기 재련 · 연마 부위 하나씩인 상태
        [[nodiscard]] Core::PhaseCombatState MakeStageState(int refineStage, int polishStage)   // 시험 상태
        {
            Core::PhaseCombatState state;                                        // 빈 상태
            state.m_baseWeaponAttack = SAMPLE_WEAPON_EFFECT;                     // 무기 공격력
            state.m_refineParts.push_back(Core::PhaseRefinePart{ "무기", TargetData::RefineGroup::GROUP_WEAPON, refineStage,   // 재련 부위
                TargetData::GetAttackAmplify(TargetData::RefineGroup::GROUP_WEAPON, refineStage) });   // 단계에 맞는 증폭력
            Core::PhasePolishPart polish;                                        // 연마 부위
            polish.m_type = "무기";                                              // 장비 Type
            polish.m_group = TargetData::GetPolishGroup("무기");                 // 무기 묶음
            polish.m_stage = polishStage;                                        // 연마 단계
            polish.m_gradeName = TargetData::ANCIENT_GRADE_NAME;                 // 고대 (목표를 바꿀 수 있음)
            polish.m_baseEffect = SAMPLE_WEAPON_EFFECT;                          // 기본 효과
            state.m_polishParts.push_back(std::move(polish));                    // 부위 추가
            return state;                                                        // 상태 반환
        }

        // 목표 → 저장 글자 (2부 묶음이 써지도록 가짜 이름을 넣음)
        [[nodiscard]] std::string SaveTargetText(const Core::PhaseCombatState& current, const Core::PhaseCombatState& target)   // 저장 글자
        {
            Services::CombatSimulatorSettings settings;                                  // 빈 설정
            settings.m_phase.m_characterName = "테스트";                                 // 가짜 이름
            Views::StoreTargets(current, target, settings.m_phase);                      // 목표 기록
            return Services::CombatSimulatorStore::BuildJSONText(settings, Services::JSONValue{});   // 글자
        }

        // 저장 글자 → 현재 상태에 복원
        [[nodiscard]] Core::PhaseCombatState RestoreTargetText(std::string_view text, const Core::PhaseCombatState& current)   // 복원
        {
            const Services::CombatSimulatorSettings settings{ Services::CombatSimulatorStore::ReadSettings(Services::ParseJSONText(text)) };   // 읽기
            Core::PhaseCombatState restored{ current };                  // 다시 조회한 상태
            Views::RestoreTargets(settings.m_phase, restored);           // 복원
            return restored;                                             // 복원 결과
        }

        // 위상 · 옵션 줄 하나를 가진 목걸이 상태
        [[nodiscard]] Core::PhaseCombatState MakeSlotState(int phase)   // 시험 상태
        {
            Core::PhaseSlot slot;                                        // 슬롯
            slot.m_type = "목걸이";                                      // 장비 Type
            slot.m_phase = phase;                                        // 위상
            slot.m_lines.resize(1);                                      // 줄 하나
            Core::ApplyEnchantLine(slot, 0, Models::InfusionData::GetOptionKinds()[0], static_cast<TargetData::EnchantGrade>(TargetData::ENCHANT_GRADE_COUNT - 1));   // 최고 등급 줄
            Core::PhaseCombatState state;                                // 빈 상태
            state.m_slots.push_back(std::move(slot));                    // 슬롯 추가
            return state;                                                // 상태 반환
        }

        // 각인 · 코어 · 젬 효과가 하나씩 있는 상태
        [[nodiscard]] Core::PhaseCombatState MakeGrowthState(int bookLevel, int slotLevel, Models::ArkCoreGrade grade, int points, int firstGem, int secondGem)   // 시험 상태
        {
            Core::PhaseCombatState state;                                                        // 빈 상태
            state.m_engravings.push_back(Core::PhaseEngraving{ "원한", bookLevel, slotLevel, true });   // 유물 각인
            state.m_arkCores.push_back(Core::PhaseArkCore{ 0, "시험 코어", grade, points });     // 코어
            const auto effects{ Core::GetRoleArkGems(false) };                                   // 딜러가 쓰는 젬 효과
            state.m_arkGemLevels[effects[0]] = firstGem;                                         // 첫 효과 레벨 합
            state.m_arkGemLevels[effects[1]] = secondGem;                                        // 둘째 효과 레벨 합
            return state;                                                                        // 상태 반환
        }
    }

    // 지나간 목표 버리기: 올린 목표에 이미 닿았으면 현재 유지, 낮춘 목표는 유지, 시작 값을 모르면 지금보다 높은 목표만 유지
    void CheckTargetExpiry(Reporter& reporter)   // 저장 · 복원 검사
    {
        // 1) 시작 값이 없는 예전 파일 (재련 · 연마 모두 단계 4 · 5)
        const auto makeOld{ [](int stage) {   // 예전 모양 글자
            return std::format(R"({{"Phase2":{{"Refine":[{{"Type":"무기","Stage":{0}}}],"Polish":[{{"Type":"무기","Lines":[],"Stage":{0}}}]}}}})", stage); } };   // From 없음
        const Core::PhaseCombatState oldPassed{ RestoreTargetText(makeOld(4), MakeStageState(5, 5)) };   // 목표 4 · 현재 5
        const Core::PhaseCombatState oldAhead{ RestoreTargetText(makeOld(5), MakeStageState(2, 2)) };    // 목표 5 · 현재 2
        reporter.Check(oldPassed == MakeStageState(5, 5) && oldAhead.m_refineParts[0].m_stage == 5 && oldAhead.m_polishParts[0].m_stage == 5,   // 현재 유지 · 목표 적용
            "2부 지난 목표 · 예전 파일 (목표 4 · 현재 5 → 5 / 목표 5 · 현재 2 → 5, 재련 · 연마)",   // 검사 이름
            std::format("재련 {}/{} · 연마 {}/{}", oldPassed.m_refineParts[0].m_stage, oldAhead.m_refineParts[0].m_stage, oldPassed.m_polishParts[0].m_stage, oldAhead.m_polishParts[0].m_stage));   // 실제 값

        // 2) · 3) 2 → 4 저장
        const std::string raised{ SaveTargetText(MakeStageState(2, 2), MakeStageState(4, 4)) };   // 올리는 목표
        const Core::PhaseCombatState onWay{ RestoreTargetText(raised, MakeStageState(3, 3)) };    // 현재 3
        reporter.Check(raised.contains(FROM_KEY) && onWay.m_refineParts[0].m_stage == 4 && onWay.m_polishParts[0].m_stage == 4,   // 시작 값 · 목표 유지
            "2부 지난 목표 · 2 → 4 저장, 현재 3 → 4 유지 (재련 · 연마)", std::format("재련 {} · 연마 {}", onWay.m_refineParts[0].m_stage, onWay.m_polishParts[0].m_stage));   // 결과
        for (const int now : { 4, 5 })   // 목표에 닿음 · 넘음
        {
            const Core::PhaseCombatState current{ MakeStageState(now, now) };               // 현재
            const Core::PhaseCombatState restored{ RestoreTargetText(raised, current) };    // 복원
            const std::string again{ SaveTargetText(current, restored) };                   // 다시 저장
            reporter.Check(restored == current && !again.contains(FROM_KEY) && !again.contains(STAGE_KEY),   // 현재 그대로 · 지난 목표 사라짐
                std::format("2부 지난 목표 · 2 → 4 저장, 현재 {} → 현재 그대로 · 다시 저장하면 Stage · From 없음 (재련 · 연마)", now),   // 검사 이름
                std::format("재련 {} · 연마 {} · From {} · Stage {}", restored.m_refineParts[0].m_stage, restored.m_polishParts[0].m_stage, again.contains(FROM_KEY), again.contains(STAGE_KEY)));   // 실제 값
        }

        // 4) 일부러 낮춘 목표
        const std::string lowered{ SaveTargetText(MakeStageState(3, 3), MakeStageState(1, 1)) };   // 3 → 1
        for (const int now : { 3, 5 })   // 그대로 · 더 올린 뒤
        {
            const Core::PhaseCombatState restored{ RestoreTargetText(lowered, MakeStageState(now, now)) };   // 복원
            reporter.Check(restored.m_refineParts[0].m_stage == 1 && restored.m_polishParts[0].m_stage == 1,   // 낮춘 목표 유지
                std::format("2부 지난 목표 · 3 → 1 저장, 현재 {} → 1 유지 (재련 · 연마)", now),   // 검사 이름
                std::format("재련 {} · 연마 {}", restored.m_refineParts[0].m_stage, restored.m_polishParts[0].m_stage));   // 실제 값
        }

        // 5) 보석: 첫 보석만 바꿈
        Core::PhaseCombatState gemStart;                    // 저장할 때의 현재
        gemStart.m_gemLevels = { 8, 8 };                    // 8 · 8
        Core::PhaseCombatState gemGoal{ gemStart };         // 목표
        gemGoal.m_gemLevels = { 10, 8 };                    // 첫 보석만 10
        Core::PhaseCombatState gemNow{ gemStart };          // 다시 조회한 현재
        gemNow.m_gemLevels = { 8, 9 };                      // 둘째 보석을 게임에서 올림
        const Core::PhaseCombatState gemRestored{ RestoreTargetText(SaveTargetText(gemStart, gemGoal), gemNow) };   // 복원
        reporter.Check(gemRestored.m_gemLevels == std::vector<int>{ 10, 9 }, "2부 지난 목표 · 보석 [8, 8] → 첫 보석 10 저장, 현재 [8, 9] → [10, 9]",   // 결과
            std::format("보석 {}", gemRestored.m_gemLevels));   // 실제 값

        // 6) 위상: 5 → 7 저장, 현재 8
        const Core::PhaseCombatState slotNow{ MakeSlotState(8) };   // 현재 위상 8
        const Core::PhaseCombatState slotRestored{ RestoreTargetText(SaveTargetText(MakeSlotState(5), MakeSlotState(7)), slotNow) };   // 복원
        reporter.Check(slotRestored == slotNow, "2부 지난 목표 · 위상 5 → 7 저장, 현재 8 → 8 · 줄 수치 그대로",   // 위상 · 줄 모두 같음
            std::format("위상 {} · 수치 {} (현재 {})", slotRestored.m_slots[0].m_phase, slotRestored.m_slots[0].m_lines[0].m_value, slotNow.m_slots[0].m_lines[0].m_value));   // 실제 값

        // 7) 각인 · 코어 · 젬 효과: 닿은 칸은 현재, 못 닿은 칸은 목표
        using Grade = Models::ArkCoreGrade;   // 코어 등급 별칭
        const std::string growth{ SaveTargetText(MakeGrowthState(2, 3, Grade::CORE_RELIC, 17, 40, 30), MakeGrowthState(4, 7, Grade::CORE_ANCIENT, 19, 60, 80)) };   // 모두 올리는 목표
        const Core::PhaseCombatState partial{ RestoreTargetText(growth, MakeGrowthState(4, 3, Grade::CORE_ANCIENT, 17, 70, 30)) };   // 각인서 · 등급 · 첫 젬은 올렸음
        reporter.Check(partial == MakeGrowthState(4, 7, Grade::CORE_ANCIENT, 19, 70, 80), "2부 지난 목표 · 각인 · 코어 · 젬 (닿은 칸은 현재 · 남은 칸은 목표)",   // 결과
            std::format("각인 {}/{} · 코어 {}P · 젬 {}", partial.m_engravings[0].m_bookLevel, partial.m_engravings[0].m_slotLevel, partial.m_arkCores[0].m_points, partial.m_arkGemLevels));   // 실제 값
        const std::string shortGoal{ SaveTargetText(MakeGrowthState(2, 3, Grade::CORE_RELIC, 17, 40, 30), MakeGrowthState(3, 3, Grade::CORE_RELIC, 19, 40, 30)) };   // 각인서 3 · 19P
        const Core::PhaseCombatState beyond{ MakeGrowthState(4, 3, Grade::CORE_RELIC, 20, 40, 30) };   // 둘 다 넘어선 현재
        reporter.Check(RestoreTargetText(shortGoal, beyond) == beyond, "2부 지난 목표 · 각인서 2 → 3 · 코어 17P → 19P 저장, 현재 4 · 20P → 낮추지 않음");   // 결과

        // 8) 시작 값이 문자면 "모름" (예외 없음) → 예전 파일처럼 지금보다 높은 목표만 유지
        const std::string textFrom{ R"({"Phase2":{"GemTargets":[10],"GemStarts":["여덟"],"Slots":[{"Type":"목걸이","Phase":7,"From":"x","Lines":[]}],)"   // 보석 · 위상
            R"("Refine":[{"Type":"무기","Stage":4,"From":"x"}],"Polish":[{"Type":"무기","Lines":[],"Stage":4,"From":"x"}],)"   // 재련 · 연마
            R"("Engravings":[{"Name":"원한","Book":3,"BookFrom":"x","Slot":5,"SlotFrom":"x"}],)"   // 각인
            R"("ArkCores":[{"Index":0,"Name":"시험 코어","Grade":3,"GradeFrom":"x","Points":19,"PointsFrom":"x"}],)"   // 코어
            R"("ArkGems":[{"Name":"공격력","Level":50,"From":"x"}]}})" };   // 젬 효과
        try   // 예외가 나면 실패 기록
        {
            const Services::CombatPhaseSettings phase{ Services::CombatSimulatorStore::ReadSettings(Services::ParseJSONText(textFrom)).m_phase };   // 읽기
            const bool isUnknown{ phase.m_slotTargets.size() == 1 && !phase.m_slotTargets[0].m_startPhase && phase.m_refineTargets.size() == 1 && !phase.m_refineTargets[0].m_startStage   // 위상 · 재련
                && phase.m_polishTargets.size() == 1 && !phase.m_polishTargets[0].m_startStage && phase.m_engravingTargets.size() == 1 && !phase.m_engravingTargets[0].m_startBook   // 연마 · 각인
                && !phase.m_engravingTargets[0].m_startSlot && phase.m_arkCoreTargets.size() == 1 && !phase.m_arkCoreTargets[0].m_startGrade && !phase.m_arkCoreTargets[0].m_startPoints   // 코어
                && phase.m_arkGemTargets.size() == 1 && !phase.m_arkGemTargets[0].m_startLevel && phase.m_gemStarts == std::vector<int>{ 0 } };   // 젬 · 보석 (0 = 모름)
            const Core::PhaseCombatState behind{ RestoreTargetText(textFrom, MakeStageState(2, 2)) };   // 목표보다 낮은 현재
            const Core::PhaseCombatState passed{ RestoreTargetText(textFrom, MakeStageState(5, 5)) };   // 목표를 넘은 현재
            reporter.Check(isUnknown && behind.m_refineParts[0].m_stage == 4 && behind.m_polishParts[0].m_stage == 4 && passed == MakeStageState(5, 5),   // 모름 · 복원
                "2부 지난 목표 · 시작 값이 문자면 모름 (예외 없음 · 높은 목표만 유지)", std::format("모름 {} · 재련 {}/{}", isUnknown, behind.m_refineParts[0].m_stage, passed.m_refineParts[0].m_stage));   // 결과
        }
        catch (const std::exception& error) { reporter.Check(false, "2부 지난 목표 · 시작 값이 문자면 모름", error.what()); }   // 예외 실패
    }
}
