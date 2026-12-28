module LostArkMultiTool.Core.SelfTest.Checks;  // 자체 검사 · 2부 목표 연마 단계 (계산 · 잠금 · 저장 · 장비 표)

import std;  // 표준 라이브러리
import LostArkMultiTool.Core.SelfTest.Support;  // 검사 공통 도구
import LostArkMultiTool.Core.CombatPhaseModel;  // 2부 상대 모델
import LostArkMultiTool.Core.TextEncoding;  // 부위 이름 글자 변환
import LostArkMultiTool.Models.CombatPhaseData;  // 연마 단계 상수 · 등급 이름
import LostArkMultiTool.Models.CharacterArmory;  // 축소본 해석 결과
import LostArkMultiTool.Services.ArmoryParser;  // 실제 앱 해석기
import LostArkMultiTool.Services.CombatSimulatorStore;  // 목표 저장 글자
import LostArkMultiTool.Services.JSONValue;  // 저장 글자 다시 읽기
import LostArkMultiTool.Views.CombatSimulatorTargets;  // 목표 ↔ 저장 목표
import LostArkMultiTool.Views.CombatSimulatorDisplay;  // 장비 표 행 · 연마 부위 찾기
import LostArkMultiTool.Views.CombatSimulatorView;  // 장비 표 행 모양 · 카드 행
import LostArkMultiTool.Views.CombatPhaseEditor;  // 계산 제외 카드 행

namespace LostArkMultiTool::Core::SelfTest  // 자체 검사 네임스페이스
{
    namespace  // 이 파일에서만 쓰는 상수 · 도우미
    {
        namespace PolishData = Models::CombatPhaseData;       // 2부 수치 데이터
        constexpr double POLISH_RATIO_TOLERANCE{ 1e-6 };     // 배율 비교 오차
        constexpr double EFFECT_TOLERANCE{ 1.0 };            // 기본 효과 비교 오차 (툴팁 정수 반올림)
        constexpr double WEAPON_EFFECT{ 120018.0 };          // 연마 2단계 무기 기본 효과
        constexpr double TOP_EFFECT{ 158469.0 };             // 연마 3단계 상의 기본 효과
        constexpr double HIGH_WEAPON_EFFECT{ 150094.0 };     // 연마 5단계 무기 기본 효과
        constexpr double MAIN_STAT_SUM{ 1000000.0 };         // 시험 주스탯 합
        constexpr int WEAPON_STAGE{ 2 };                     // 시험 무기 단계
        constexpr int TOP_STAGE{ 3 };                        // 시험 상의 단계
        constexpr std::string_view RELIC_GRADE{ "유물" };     // 연마 효과 줄이 없는 등급 이름
        constexpr std::size_t PAIR_COUNT{ 2 };               // 귀걸이 · 반지 개수

        // 연마 부위 하나 만들기 (효과 줄 없음)
        [[nodiscard]] Core::PhasePolishPart MakePolishPart(std::string_view type, int stage, double baseEffect, std::string_view grade = RELIC_GRADE)   // 시험 부위
        {
            Core::PhasePolishPart part;                               // 빈 부위
            part.m_type = type;                                       // 장비 Type
            part.m_group = PolishData::GetPolishGroup(type);          // 무기 / 방어구 묶음
            part.m_stage = stage;                                     // 현재 단계
            part.m_gradeName = grade;                                 // 등급
            part.m_baseEffect = baseEffect;                           // 기본 효과
            return part;                                              // 부위 반환
        }

        // 부위 하나짜리 상태
        [[nodiscard]] Core::PhaseCombatState MakePolishState(const Core::PhasePolishPart& part, double mainStat, double weaponAttack)   // 시험 상태
        {
            Core::PhaseCombatState state;                 // 빈 상태
            state.m_baseMainStat = mainStat;              // 주스탯
            state.m_baseWeaponAttack = weaponAttack;      // 무기 공격력
            state.m_polishParts.push_back(part);          // 부위 하나
            return state;                                 // 상태 반환
        }

        // 첫 부위의 연마 단계를 바꾼 목표
        [[nodiscard]] Core::PhaseCombatState RaisePolish(const Core::PhaseCombatState& current, int stage)   // 목표 만들기
        {
            Core::PhaseCombatState target{ current };                                             // 현재 복사
            Core::ApplyPolishStage(target.m_polishParts[0], current.m_polishParts[0], stage);     // 단계 바꿈
            return target;                                                                        // 목표 반환
        }

        // 목표 → 저장 글자
        [[nodiscard]] std::string SavePolishText(const Core::PhaseCombatState& current, const Core::PhaseCombatState& target)   // 저장 글자
        {
            Services::CombatSimulatorSettings settings;                                  // 빈 설정
            settings.m_phase.m_characterName = "테스트";                                 // 이름이 있어야 2부 묶음을 씀
            Views::StoreTargets(current, target, settings.m_phase);                      // 목표 기록
            return Services::CombatSimulatorStore::BuildJSONText(settings, Services::JSONValue{});   // 글자
        }

        // 저장 글자 → 현재 상태에 복원
        [[nodiscard]] Core::PhaseCombatState RestorePolish(std::string_view text, const Core::PhaseCombatState& current)   // 복원
        {
            const Services::CombatSimulatorSettings settings{ Services::CombatSimulatorStore::ReadSettings(Services::ParseJSONText(text)) };   // 읽기
            Core::PhaseCombatState restored{ current };                  // 다시 조회한 상태
            Views::RestoreTargets(settings.m_phase, restored);           // 복원
            return restored;                                             // 복원 결과
        }
    }

    // ===== 연마 단계 계산 · 잠금 · 저장 =====
    void CheckPolishStage(Reporter& reporter)   // 직접 만든 상태 검사
    {
        const auto isNear{ [](double actual, double expected, double tolerance) { return std::abs(actual - expected) <= tolerance; } };   // 오차 안인지
        const auto ratioOf{ [](const Core::PhaseCombatState& before, const Core::PhaseCombatState& after) { return Core::CalculatePhaseCombat(std::nullopt, before, after).m_totalRatio; } };   // 총 배율

        // 무기 2 → 5: 130516 (손 계산: 120018 × 1.0283467^3 = 130516.4), 배율 √(130516 ÷ 120018)
        constexpr double WEAPON_UP_EFFECT{ 130516.0 };     // 5단계 기본 효과
        constexpr double WEAPON_UP_RATIO{ 1.042818 };      // √(130516 ÷ 120018)
        const Core::PhaseCombatState weapon{ MakePolishState(MakePolishPart("무기", WEAPON_STAGE, WEAPON_EFFECT), MAIN_STAT_SUM, WEAPON_EFFECT) };   // 무기 공격력이 그것뿐
        const Core::PhaseCombatState weaponUp{ RaisePolish(weapon, PolishData::MAX_POLISH_STAGE) };   // 5단계
        reporter.Check(weaponUp.m_polishParts[0].m_effectIncrease == WEAPON_UP_EFFECT - WEAPON_EFFECT && isNear(ratioOf(weapon, weaponUp), WEAPON_UP_RATIO, POLISH_RATIO_TOLERANCE),   // 증가분 · 배율
            "2부 연마 · 무기 120018 · 2 → 5 = 130516 (+10498) · 배율 1.042818", std::format("증가 {} · 배율 {:.6f}", weaponUp.m_polishParts[0].m_effectIncrease, ratioOf(weapon, weaponUp)));   // 결과

        // 상의 3 → 5: 167580 (158469 × 1.0283467^2 = 167580.5), 주스탯 1,000,000이면 배율 √(1009111 ÷ 1000000)
        constexpr double TOP_UP_EFFECT{ 167580.0 };        // 5단계 기본 효과
        constexpr double TOP_UP_RATIO{ 1.004545 };         // √(1009111 ÷ 1000000)
        const Core::PhaseCombatState top{ MakePolishState(MakePolishPart("상의", TOP_STAGE, TOP_EFFECT), MAIN_STAT_SUM, WEAPON_EFFECT) };   // 주스탯 합 1,000,000
        const Core::PhaseCombatState topUp{ RaisePolish(top, PolishData::MAX_POLISH_STAGE) };   // 5단계
        const double topEffect{ TOP_EFFECT + topUp.m_polishParts[0].m_effectIncrease };   // 목표 기본 효과
        reporter.Check(isNear(topEffect, TOP_UP_EFFECT, EFFECT_TOLERANCE) && isNear(ratioOf(top, topUp), TOP_UP_RATIO, POLISH_RATIO_TOLERANCE),   // 효과 · 배율
            "2부 연마 · 상의 158469 · 3 → 5 = 167580 (±1) · 주스탯 배율 1.004545", std::format("효과 {} · 배율 {:.6f}", topEffect, ratioOf(top, topUp)));   // 결과

        // 무기 5 → 0: 150094 ÷ 1.15 = 130516.5 (반올림 경계라 ±1), 증가분은 음수
        const Core::PhaseCombatState high{ MakePolishState(MakePolishPart("무기", PolishData::MAX_POLISH_STAGE, HIGH_WEAPON_EFFECT), MAIN_STAT_SUM, HIGH_WEAPON_EFFECT) };   // 5단계 무기
        const Core::PhaseCombatState low{ RaisePolish(high, PolishData::MIN_POLISH_STAGE) };   // 0단계
        const double lowEffect{ HIGH_WEAPON_EFFECT + low.m_polishParts[0].m_effectIncrease };   // 목표 기본 효과
        reporter.Check(isNear(lowEffect, WEAPON_UP_EFFECT, EFFECT_TOLERANCE) && low.m_polishParts[0].m_effectIncrease < 0.0 && ratioOf(high, low) < 1.0,   // 효과 · 음수 · 배율
            "2부 연마 · 무기 150094 · 5 → 0 = 130516 (±1) · 증가분 음수 · 배율 1 미만", std::format("효과 {} · 증가 {}", lowEffect, low.m_polishParts[0].m_effectIncrease));   // 결과

        // 범위 밖 · 되돌리기
        constexpr int OVER_STAGE{ 9 };       // 최고 단계를 넘는 입력
        constexpr int UNDER_STAGE{ -3 };     // 최저 단계보다 낮은 입력
        Core::PhasePolishPart part{ weapon.m_polishParts[0] };                       // 목표 부위
        Core::ApplyPolishStage(part, weapon.m_polishParts[0], OVER_STAGE);           // 9
        const bool isUpper{ part == weaponUp.m_polishParts[0] };                     // 5와 같음
        Core::ApplyPolishStage(part, weapon.m_polishParts[0], UNDER_STAGE);          // -3
        const bool isLower{ part.m_stage == PolishData::MIN_POLISH_STAGE && part.m_effectIncrease < 0.0 };   // 0단계
        Core::ApplyPolishStage(part, weapon.m_polishParts[0], WEAPON_STAGE);         // 현재 단계로
        reporter.Check(isUpper && isLower && part == weapon.m_polishParts[0], "2부 연마 · 단계 9 → 5 · −3 → 0 · 현재 단계로 되돌리면 현재 부위",   // 상한 · 하한 · 되돌리기
            std::format("상한 {} · 하한 {} · 되돌리기 {}", isUpper, isLower, part == weapon.m_polishParts[0]));   // 결과

        // 잠긴 부위
        const std::array<Core::PhasePolishPart, 1> lockedParts{ MakePolishPart("상의", TOP_STAGE, 0.0) };   // 기본 효과를 못 읽음
        const bool isLocked{ std::ranges::all_of(lockedParts, [](const Core::PhasePolishPart& locked) {   // 부위마다
            Core::PhasePolishPart changed{ locked };                              // 목표
            Core::ApplyPolishStage(changed, locked, PolishData::MIN_POLISH_STAGE);   // 바꿔 봄
            return changed == locked && !Core::IsPolishStageEditable(locked); }) };  // 그대로 · 잠김
        reporter.Check(isLocked, "2부 연마 · 기본 효과 0인 부위는 안 바뀜");   // 결과

        // 연마 무기 공격력 %는 늘어난 무기 공격력에도 곱함
        constexpr double WEAPON_PERCENT{ 3.0 };          // 무기 공격력 % 줄
        constexpr double OPENED_PERCENT{ 0.14805 };      // 새로 열린 2 ~ 5번째 줄의 확률 평균 합 (0.023625 × 2 + 0.0504 × 2)
        constexpr double PERCENT_SCALE{ 100.0 };         // % → 비율
        constexpr double ATTACK_TOLERANCE{ 1e-6 };       // 공격력 비교 오차
        Core::PhasePolishPart lined{ weapon.m_polishParts[0] };   // 줄 있는 무기
        lined.m_gradeName = PolishData::ANCIENT_GRADE_NAME;       // 줄이 있는 등급
        lined.m_lines.push_back(Core::PhasePolishLine{ PolishData::PolishKind::KIND_WEAPON_ATTACK_PERCENT, WEAPON_PERCENT, true, "무기 공격력" });   // 3% 줄
        const Core::PhaseCombatState percent{ MakePolishState(lined, MAIN_STAT_SUM, WEAPON_EFFECT) };   // 상태
        const Core::PhaseMeasure percentUp{ Core::MeasurePhaseState(RaisePolish(percent, PolishData::MAX_POLISH_STAGE)) };   // 5단계 측정
        const double expectedAttack{ WEAPON_UP_EFFECT * (1.0 + (WEAPON_PERCENT + OPENED_PERCENT) / PERCENT_SCALE) };   // 130516 × 1.0314805
        reporter.Check(isNear(percentUp.m_weaponAttack, expectedAttack, ATTACK_TOLERANCE), "2부 연마 · 무기 공격력 %는 늘어난 기본 효과에도 곱함 (130516 × 1.0314805, 새 줄 평균 포함)",   // 늘어난 무기 공격력에도 % 적용
            std::format("{:.2f} · 기대 {:.2f}", percentUp.m_weaponAttack, expectedAttack));   // 결과

        // 저장 → 복원: 5단계 · 0단계
        for (const int stage : { PolishData::MAX_POLISH_STAGE, PolishData::MIN_POLISH_STAGE })   // 올림 · 내림
        {
            const Core::PhaseCombatState goal{ RaisePolish(weapon, stage) };                   // 목표
            const Core::PhaseCombatState restored{ RestorePolish(SavePolishText(weapon, goal), weapon) };   // 왕복
            reporter.Check(restored == goal, std::format("저장 파일 · 2부 연마 단계 {} 왕복", stage), std::format("복원 단계 {}", restored.m_polishParts[0].m_stage));   // 결과
        }
        const std::string unchanged{ SavePolishText(weapon, weapon) };   // 안 바꾼 저장
        reporter.Check(!unchanged.contains("\"Stage\""), "저장 파일 · 2부 연마 · 안 바꾸면 Stage 칸 없음");   // 결과

        // 예전 파일 · 이상한 값
        const auto readStage{ [&weapon](std::string_view stageText) {   // Stage 칸만 바꿔 읽기
            const std::string text{ std::format(R"({{"Phase2":{{"CharacterName":"테스트","Polish":[{{"Type":"무기","Lines":[]{}}}]}}}})", stageText) };   // 저장 모양
            return RestorePolish(text, weapon).m_polishParts[0].m_stage; } };   // 복원한 단계
        const int oldStage{ readStage("") };                      // Stage 없는 예전 파일
        const int overStage{ readStage(R"(,"Stage":99)") };       // 범위 밖
        const int textStage{ readStage(R"(,"Stage":"다섯")") };   // 문자
        reporter.Check(oldStage == WEAPON_STAGE && overStage == PolishData::MAX_POLISH_STAGE && textStage == WEAPON_STAGE,   // 예전 · 범위 밖 · 문자
            "저장 파일 · 2부 연마 · Stage 없는 예전 파일 · 문자 = 현재 유지 · 99 → 5", std::format("{} · {} · {}", oldStage, textStage, overStage));   // 결과
    }

    // ===== 축소본: 연마 부위 찾기 · 장비 표 강조 · 계산 제외 안내 =====
    void CheckPolishArmory(Reporter& reporter, const std::filesystem::path& reportPath)   // 축소본 검사
    {
        const std::optional<std::filesystem::path> fixture{ SecondUpdateFixture::FindFixture(reportPath.parent_path(), SecondUpdateFixture::ARMORY_FILE) };   // 축소본
        if (!fixture.has_value()) { reporter.Check(true, "2부 연마 · 축소본 (건너뜀)", "축소본 없음"); return; }   // 데이터 없는 PC
        const Models::CharacterArmory armory{ Services::ParseArmory(SecondUpdateFixture::ReadText(*fixture)) };   // 실제 앱 해석기
        const Core::PhaseCombatState current{ Core::BuildPhaseState(armory) };   // 현재 상태

        // 귀걸이 2개 · 반지 2개는 행마다 다른 부위
        for (const std::string_view type : { "귀걸이", "반지" })   // 두 종류
        {
            std::vector<std::size_t> rows;       // 이 Type의 장비 표 행
            for (std::size_t slot{}; slot < current.m_slots.size(); ++slot)   // 슬롯마다
            {
                if (current.m_slots[slot].m_type == type) rows.push_back(Views::REFINE_ROW_COUNT + slot);   // 아래쪽 행 번호
            }
            const bool hasPair{ rows.size() == PAIR_COUNT };   // 두 개
            const std::optional<std::size_t> first{ hasPair ? Views::FindPolishIndex(armory, current, rows.front()) : std::nullopt };   // 1번
            const std::optional<std::size_t> second{ hasPair ? Views::FindPolishIndex(armory, current, rows.back()) : std::nullopt };   // 2번
            if (!first.has_value() || !second.has_value()) { reporter.Check(false, std::format("2부 연마 · {} 2번만 바꾸기", type), std::format("행 {}개", rows.size())); continue; }   // 못 찾음
            const Core::PhasePolishPart& now{ current.m_polishParts[*second] };   // 2번 현재
            const int newStage{ now.m_stage == PolishData::MIN_POLISH_STAGE ? PolishData::MAX_POLISH_STAGE : PolishData::MIN_POLISH_STAGE };   // 현재와 다른 단계
            Core::PhaseCombatState target{ current };                                     // 목표
            Core::ApplyPolishStage(target.m_polishParts[*second], now, newStage);         // 2번만
            const Core::PhaseCombatState restored{ RestorePolish(SavePolishText(current, target), current) };   // 저장 왕복
            const bool isSecondOnly{ *first != *second && target.m_polishParts[*first] == current.m_polishParts[*first] && target.m_polishParts[*second].m_stage == newStage && restored == target };   // 1번 그대로
            reporter.Check(isSecondOnly, std::format("2부 연마 · {} 2번만 바꾸면 1번은 그대로 (저장 왕복 포함)", type),   // 1번 그대로 · 2번만 · 왕복
                std::format("번호 {} · {} · 2번 {} → {} · 왕복 {}", *first, *second, now.m_stage, target.m_polishParts[*second].m_stage, restored == target));   // 결과
        }

        // 장비 표 강조: 재련만 · 연마만
        const auto weaponRefine{ std::ranges::find(current.m_refineParts, std::string{ "무기" }, &Core::PhaseRefinePart::m_type) };   // 무기 재련 부위
        const auto weaponPolish{ std::ranges::find(current.m_polishParts, std::string{ "무기" }, &Core::PhasePolishPart::m_type) };   // 무기 연마 부위
        if (weaponRefine == current.m_refineParts.end() || weaponPolish == current.m_polishParts.end() || !Core::IsPolishStageEditable(*weaponPolish))   // 시험 조건
        {
            reporter.Check(false, "2부 연마 · 장비 표 강조", "축소본에서 바꿀 무기를 못 찾음");   // 실패
            return;   // 끝
        }
        const int refineStage{ weaponRefine->m_stage == PolishData::MAX_REFINE_STAGE ? PolishData::MIN_REFINE_STAGE : PolishData::MAX_REFINE_STAGE };   // 다른 재련 단계
        const int polishStage{ weaponPolish->m_stage == PolishData::MAX_POLISH_STAGE ? PolishData::MIN_POLISH_STAGE : PolishData::MAX_POLISH_STAGE };   // 다른 연마 단계
        Core::PhaseCombatState refined{ current };    // 재련만
        Core::ApplyRefineStage(refined.m_refineParts[static_cast<std::size_t>(std::distance(current.m_refineParts.begin(), weaponRefine))], *weaponRefine, refineStage);   // 무기 재련
        Core::PhaseCombatState polished{ current };   // 연마만
        Core::ApplyPolishStage(polished.m_polishParts[static_cast<std::size_t>(std::distance(current.m_polishParts.begin(), weaponPolish))], *weaponPolish, polishStage);   // 무기 연마
        const std::vector<Views::CombatGearRow> refineRows{ Views::BuildGearRows(&armory, current, refined) };   // 재련만 바꾼 표
        const std::vector<Views::CombatGearRow> polishRows{ Views::BuildGearRows(&armory, current, polished) };  // 연마만 바꾼 표
        const auto countRows{ [](const std::vector<Views::CombatGearRow>& rows, bool Views::CombatGearRow::* flag) { return std::ranges::count_if(rows, [flag](const Views::CombatGearRow& row) { return row.*flag; }); } };   // 강조 행 수
        const auto refineMain{ countRows(refineRows, &Views::CombatGearRow::m_hasChange) };             // 재련만: 목표 칸 강조
        const auto refinePolish{ countRows(refineRows, &Views::CombatGearRow::m_hasAdvancedChange) };   // 재련만: 연마 칸 강조
        const auto polishMain{ countRows(polishRows, &Views::CombatGearRow::m_hasChange) };             // 연마만: 목표 칸 강조
        const auto polishPolish{ countRows(polishRows, &Views::CombatGearRow::m_hasAdvancedChange) };   // 연마만: 연마 칸 강조
        reporter.Check(refineMain == 1 && refinePolish == 0 && polishMain == 0 && polishPolish == 1, "2부 연마 · 재련만 바꾸면 연마 강조 없음 · 연마만 바꾸면 재련 · 위상 강조 없음",   // 강조 행 수
            std::format("재련만 {}/{} · 연마만 {}/{}", refineMain, refinePolish, polishMain, polishPolish));   // 결과
        const std::wstring changedText{ std::format(L"{} → {}", weaponPolish->m_stage, polishStage) };   // 기대 칸 글자
        const auto changed{ std::ranges::find_if(polishRows, &Views::CombatGearRow::m_hasAdvancedChange) };   // 바뀐 행
        reporter.Check(changed != polishRows.end() && changed->m_targetAdvanced == changedText && changed->m_targetAdvancedEdit == std::to_wstring(polishStage) && changed->m_isTargetAdvancedEditable,   // 칸 글자 · 편집 글자 · 입력 가능
            "2부 연마 · 바뀐 연마 칸 = \"현재 → 목표\" · 편집 글자 = 목표 숫자");   // 결과

        // 연마 효과 카드: 고른 장비의 제목 · 기본 효과 행이 나오고, 고대 장비의 단계를 올리면 줄이 단계 수만큼 열림
        const Views::CombatPhaseEditor editor;                                       // 카드 편집기
        constexpr std::size_t ROWS_PER_PART{ 2 };                                    // 제목 행 + 기본 효과 행
        std::size_t matchedCount{};                                                  // 맞게 나온 부위 수
        for (std::size_t index{}; index < current.m_polishParts.size(); ++index)     // 부위마다 고른 것처럼
        {
            const Core::PhasePolishPart& item{ current.m_polishParts[index] };       // 고른 부위
            const std::vector<Views::CombatListRow> cardRows{ editor.BuildPolishRows(current, current, index) };   // 카드 행
            const std::size_t lineRows{ std::max<std::size_t>(item.m_lines.size(), 1) };   // 줄이 없으면 안내 행 하나
            if (cardRows.size() == ROWS_PER_PART + lineRows && cardRows.front().m_label == std::wstring{ Core::TextEncoding::UTF8ToWide(item.m_type) }) ++matchedCount;   // 그 부위만 나옴
        }
        const std::vector<Views::CombatListRow> emptyRows{ editor.BuildPolishRows(current, current, std::nullopt) };   // 고르기 전
        reporter.Check(!current.m_polishParts.empty() && matchedCount == current.m_polishParts.size() && emptyRows.size() == 1,   // 부위마다 · 안내
            "2부 연마 카드 · 고른 장비 하나만 나옴 (유물이면 줄이 없는 이유, 안 고르면 안내 한 줄)", std::format("부위 {} · 맞음 {} · 안내 {}", current.m_polishParts.size(), matchedCount, emptyRows.size()));   // 결과

        struct OpenCase { std::string_view m_type; double m_effect; double m_baseAttack; double m_weaponPercent; double m_special; std::wstring_view m_name; };   // 부위 · 기본 효과 · 3줄 평균 합(기본 공격력 · 무기 공격력 % · 특수) · 특수 이름
        for (const OpenCase& testCase : { OpenCase{ "무기", WEAPON_EFFECT, 264.6, 0.09765, 1.18125, L"극대화" }, OpenCase{ "상의", TOP_EFFECT, 88.2, 0.0319166667, 0.39375, L"극대화" }, OpenCase{ "인장", WEAPON_EFFECT, 264.6, 0.09765, 1.18125, L"숙련도" }, OpenCase{ "목걸이", TOP_EFFECT, 88.2, 0.0319166667, 0.39375, L"숙련도" } })   // 네 묶음 (공식 확률표로 따로 계산한 값)
        {
            const Core::PhaseCombatState relic{ MakePolishState(MakePolishPart(testCase.m_type, WEAPON_STAGE, testCase.m_effect), MAIN_STAT_SUM, WEAPON_EFFECT) };   // 유물 2단계
            Core::PhaseCombatState now{ relic };                                             // 등급을 아는 현재
            now.m_polishParts[0].m_grade = PolishData::FindGearGrade(RELIC_GRADE, 0.0, 0);   // 유물 칸
            Core::PhaseCombatState goal{ now };                                              // 목표
            const std::optional<std::size_t> ancientGrade{ PolishData::FindGearGrade(PolishData::ANCIENT_GRADE_NAME, 0.0, 0) };   // 고대 칸
            Core::ApplyGearGrade(goal.m_polishParts[0], now.m_polishParts[0], ancientGrade.value_or(0));   // 고대로
            const std::size_t gradeLines{ goal.m_polishParts[0].m_lines.size() };            // 2단계 = 2줄
            Core::ApplyPolishStage(goal.m_polishParts[0], now.m_polishParts[0], TOP_STAGE);  // 3단계 = 3줄
            const std::vector<Core::PhasePolishLine>& opened{ goal.m_polishParts[0].m_lines };   // 열린 줄
            const bool isOpened{ gradeLines == static_cast<std::size_t>(WEAPON_STAGE) && opened.size() == static_cast<std::size_t>(TOP_STAGE)   // 단계 수 = 줄 수
                && std::ranges::all_of(opened, [](const Core::PhasePolishLine& line) { return line.m_isAverage && !line.m_kind.has_value(); }) };   // 확률 평균 줄
            const Core::PhaseMeasure after{ Core::MeasurePhaseState(goal) };    // 목표 잰 값
            const Core::PhaseMeasure before{ Core::MeasurePhaseState(now) };    // 현재 잰 값
            const double flatDifference{ after.m_flatBaseAttack - before.m_flatBaseAttack };              // 늘어난 기본 공격력
            const double percentDifference{ after.m_weaponAttackPercent - before.m_weaponAttackPercent };   // 늘어난 무기 공격력 %
            const double specialDifference{ after.m_polishSpecial - before.m_polishSpecial };             // 늘어난 특수 점수
            const bool isAverage{ std::abs(flatDifference - testCase.m_baseAttack) < POLISH_RATIO_TOLERANCE && std::abs(percentDifference - testCase.m_weaponPercent) < POLISH_RATIO_TOLERANCE && std::abs(specialDifference - testCase.m_special) < POLISH_RATIO_TOLERANCE };   // 셋 다 맞는지
            reporter.Check(isOpened && isAverage, std::format("2부 연마 줄 · {} 유물 2단계 → 고대 3단계 = 공식 확률 평균 3줄 (기본 공격력 +{})", testCase.m_type, testCase.m_baseAttack),   // 줄 · 합
                std::format("줄 {} → {} · 기본 공격력 +{} · 무기 공격력 +{}% · 특수 +{}", gradeLines, opened.size(), flatDifference, percentDifference, specialDifference));   // 결과

            constexpr std::size_t SPECIAL_ROW{ 4 };      // 제목 · 기본 효과 · 1줄 · 2줄 다음 = 3줄
            constexpr std::size_t SPECIAL_LINE{ 2 };     // 3번째 줄 번호
            const std::vector<Views::CombatListRow> goalRows{ editor.BuildPolishRows(now, goal, 0) };   // 목표까지의 카드
            const bool isRows{ goalRows.size() == SPECIAL_ROW + 1 && goalRows[SPECIAL_ROW].m_current == L"-" && goalRows[SPECIAL_ROW].m_hasChange && goalRows[SPECIAL_ROW].m_choices.size() > 1 && goalRows[SPECIAL_ROW].m_selectedChoice == std::size_t{} && goalRows[SPECIAL_ROW].m_target == L"공식 확률 평균" && std::ranges::any_of(goalRows[SPECIAL_ROW].m_choices, [&testCase](const std::wstring& text) { return text.starts_with(testCase.m_name); }) };   // 새 줄 행 · 부위에 맞는 특수 이름
            Core::PhaseCombatState chosen{ goal };       // 특수 효과를 고른 목표
            const bool isChosen{ isRows && editor.ApplyPolish(SPECIAL_ROW, goalRows[SPECIAL_ROW].m_choices[1], now, chosen, 0) && chosen.m_polishParts[0].m_lines[SPECIAL_LINE].m_kind.has_value() };   // 첫 번뜩임 선택지
            const bool isSaved{ isChosen && RestorePolish(SavePolishText(now, chosen), now) == chosen };   // 저장 왕복
            Core::PhaseCombatState undone{ chosen };     // 되돌린 목표
            const bool isUndone{ isChosen && editor.ApplyPolish(SPECIAL_ROW, goalRows[SPECIAL_ROW].m_choices[0], now, undone, 0) && undone == goal };   // 공식 확률 평균으로
            Core::ApplyPolishStage(chosen.m_polishParts[0], now.m_polishParts[0], WEAPON_STAGE);   // 단계를 되돌리고
            Core::ApplyGearGrade(chosen.m_polishParts[0], now.m_polishParts[0], now.m_polishParts[0].m_grade.value_or(0));   // 등급도 되돌림
            reporter.Check(isSaved && isUndone && chosen == now, std::format("2부 연마 줄 · {} 새 줄 고르기 · 저장 왕복 · 되돌리기 · 유물로 돌리면 줄이 닫힘", testCase.m_type),   // 편집 결과
                std::format("행 {} · 고름 {} · 저장 {} · 되돌림 {} · 닫힘 {}", isRows, isChosen, isSaved, isUndone, chosen == now));   // 결과
        }
    }
}
