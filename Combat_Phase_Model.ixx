export module LostArkMultiTool.Core.CombatPhaseModel;  // 2부 전투력 상대 모델 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Models.CharacterArmory;  // 캐릭터 무기고 모델 가져오기
import LostArkMultiTool.Models.CombatPhaseData;  // 2부 수치 데이터 가져오기

// 2부 전투력 시뮬레이터의 상대 모델 (2부 전투력 공식이 공개되지 않아서 절대값을 만들지 않음)
//   예상 전투력 = 실제 전투력(API) × (바꾼 뒤 피해 배율 ÷ 지금 피해 배율)
//   피해 배율 = 공격력 요소 × 스킬 요소 × 보석 피해 요소 (서로 곱함, 수치가 공개된 효과만 넣음)
//     공격력 = (√(주스탯 × 무기 공격력 ÷ 6) + 기본 공격력 합) × (1 + 기본 공격력 % 합)
//       주스탯 = 장비 기본 효과 힘 · 민첩 · 지능 합 + 마력 주입 · 연마 힘민지 줄
//       무기 공격력 = 기본 효과 무기 공격력 합(무기 · 완갑 · 인장 · 성물) × (1 + 연마 무기 공격력 % 합)
//       기본 공격력 합 = 마력 주입 · 연마 기본 공격력 줄 / 기본 공격력 % 합 = 보석 슬롯 공용 효과 + 위상 기본 효과
//     스킬 = 1 + (마력 주입 스킬 위력 + 스킬 피해 %) 합
//     보석 피해 = 피해 칸 보석들의 (1 + 피해량 %) 평균 (스킬마다 피해 비중이 같다고 가정)
//     기량은 넣지 않음 (2부 전투력 회귀 1,200명에서 영향 확인 안 됨, v1.17.2)
// 화면 · API를 모르는 순수 계산 (CombatSimulatorManager가 상태를 만들어 넘김)
export namespace LostArkMultiTool::Core  // 코어 네임스페이스 내보내기 시작
{
    // 보석 칸 (2부 광휘 · 성휘는 한 종류 → 어느 칸에 꼈는지로 구분)
    enum class PhaseGemSlot
    {
        GEM_DAMAGE,  // 피해 칸 (피해량 % + 기본 공격력 %)
        GEM_HASTE    // 가속 칸 (재사용 대기시간 · 시전 속도 = 계산 제외, 기본 공격력 %만)
    };

    // 마력 주입 효과 줄 하나
    struct PhaseEnchantLine
    {
        std::optional<Models::CombatPhaseData::EnchantKind> m_kind;    // 옵션 종류 (모르는 옵션이면 nullopt → 계산 제외)
        std::optional<Models::CombatPhaseData::EnchantGrade> m_grade;  // 옵션 등급 (표에 없는 수치면 nullopt → 위상이 바뀌면 비례로 옮김)
        double m_value{};                                              // 지금 위상에서의 수치 (% 옵션은 0.37 = 0.37%)
        bool m_isPercent{};                                            // 퍼센트 옵션인지 (툴팁 수치 끝 '%')
        std::string m_name;                                            // 툴팁 효과 이름 (UTF-8, 종류를 모를 때 화면에 그대로 보여 줌)

        [[nodiscard]] bool operator==(const PhaseEnchantLine& other) const = default;  // 모든 멤버가 같으면 같은 줄 (기본 비교 연산)
    };

    // 마력 주입 슬롯 하나 (목걸이 · 귀걸이 × 2 · 반지 × 2 · 팔찌 · 인장 · 성물 중 장착한 것)
    struct PhaseSlot
    {
        std::string m_type;                                 // 장비 Type ("목걸이" …, UTF-8)
        std::string m_itemName;                             // 장비 이름 (UTF-8)
        std::string m_gradeName;                            // 장비 등급 ("유물" · "고대", 글자색용)
        Models::CombatPhaseData::EnchantGroup m_group{};    // 보구 / 장신구
        int m_phase{};                                      // 위상 (0 = 위상 정보 없음 → 위상 편집 · 기본 효과 없음)
        int m_polishStage{};                                // 연마 단계 (장비 표 표시용)
        std::vector<PhaseEnchantLine> m_lines;              // 마력 주입 효과 줄 (보통 3줄)

        [[nodiscard]] bool operator==(const PhaseSlot& other) const = default;  // 모든 멤버가 같으면 같은 슬롯 (기본 비교 연산)
    };

    // 연마 효과 줄 하나
    struct PhasePolishLine
    {
        std::optional<Models::CombatPhaseData::PolishKind> m_kind;  // 효과 종류 (모르면 nullopt → 계산 제외)
        double m_value{};                                           // 수치 (% 효과는 0.30 = 0.30%)
        bool m_isPercent{};                                         // 퍼센트 효과인지
        std::string m_name;                                         // 툴팁 효과 이름 (UTF-8)

        [[nodiscard]] bool operator==(const PhasePolishLine& other) const = default;  // 모든 멤버가 같으면 같은 줄 (기본 비교 연산)
    };

    // 연마한 부위 하나 (16부위 중 장착한 것)
    struct PhasePolishPart
    {
        std::string m_type;                                // 장비 Type (UTF-8)
        Models::CombatPhaseData::PolishGroup m_group{};    // 무기 묶음 / 방어구 묶음 (번뜩임 값 표)
        int m_stage{};                                     // 연마 단계 (0 ~ 5)
        std::vector<PhasePolishLine> m_lines;              // 연마 효과 줄 (T4 고대부터, 유물은 빈 목록)

        [[nodiscard]] bool operator==(const PhasePolishPart& other) const = default;  // 모든 멤버가 같으면 같은 부위 (기본 비교 연산)
    };

    // 2부 계산 입력 한 벌 (현재 · 목표가 같은 모양, 목표는 현재를 복사한 뒤 고침)
    struct PhaseCombatState
    {
        double m_baseMainStat{};                  // 장비 기본 효과 힘 · 민첩 · 지능 합 (마력 주입 · 연마 줄 제외)
        double m_baseWeaponAttack{};              // 기본 효과 무기 공격력 합 (무기 · 완갑 · 인장 · 성물)
        std::vector<int> m_gemLevels;             // 보석 레벨 (장착 순서)
        std::vector<PhaseGemSlot> m_gemSlots;     // 보석 칸 (m_gemLevels와 같은 순서)
        std::vector<PhaseSlot> m_slots;           // 마력 주입 슬롯
        std::vector<PhasePolishPart> m_polishParts;   // 연마 부위
        double m_prowess{};                       // 기량 (프로필 Stats, 화면 표시용 · 계산에 쓰지 않음)

        [[nodiscard]] bool operator==(const PhaseCombatState& other) const = default;  // 모든 멤버가 같으면 같은 상태 (기본 비교 연산)
    };

    // 상태 하나를 잰 값 (화면의 계산 내역 · 배율 계산에 씀)
    struct PhaseMeasure
    {
        double m_mainStat{};             // 주스탯 합 (기본 효과 + 마력 주입 · 연마)
        double m_weaponAttack{};         // 무기 공격력 (연마 무기 공격력 % 반영 뒤)
        double m_weaponAttackPercent{};  // 연마 무기 공격력 % 합
        double m_baseAttackPercent{};    // 기본 공격력 % 합 (보석 + 위상 기본 효과)
        double m_flatBaseAttack{};       // 기본 공격력 합 (마력 주입 + 연마)
        double m_attack{};               // 공격력 요소 값 (주스탯 · 무기 공격력이 없으면 0)
        double m_skillPercent{};         // 스킬 위력 + 스킬 피해 % 합
        double m_gemDamageMean{ 1.0 };   // 피해 칸 보석 (1 + 피해량 %) 평균 (피해 칸 보석이 없으면 1)
        double m_prowessFactor{ 1.0 };   // 기량 배율: 늘 1 (1,200명 회귀에서 전투력 영향이 확인 안 돼 계산에서 뺌, 예전 검사 호환으로 칸만 남김)
    };

    // 피해 배율 요소 (화면 배율 내역 순서)
    enum class PhaseFactorKind : std::size_t
    {
        FACTOR_ATTACK,      // 공격력 (주스탯 · 무기 공격력 · 기본 공격력)
        FACTOR_SKILL,       // 스킬 위력 · 스킬 피해
        FACTOR_GEM_DAMAGE,  // 보석 피해량 (기량 요소는 회귀 결과로 뺌)
        FACTOR_COUNT        // 요소 개수 (끝 표식)
    };
    inline constexpr std::size_t PHASE_FACTOR_COUNT{ static_cast<std::size_t>(PhaseFactorKind::FACTOR_COUNT) };  // 요소 개수

    // 계산 결과
    struct PhaseCombatResult
    {
        std::optional<double> m_actualPower;               // 실제 전투력 (API, 없으면 nullopt)
        std::optional<double> m_predictedPower;            // 예상 전투력 = 실제 × 배율 (실제 전투력이 없으면 nullopt)
        double m_totalRatio{ 1.0 };                        // 요소 배율의 곱
        std::array<double, PHASE_FACTOR_COUNT> m_ratios{}; // 요소별 배율 (목표 ÷ 현재, PhaseFactorKind 순서)
        PhaseMeasure m_current;                            // 현재 상태를 잰 값
        PhaseMeasure m_target;                             // 목표 상태를 잰 값
        bool m_hasAttackBasis{};                           // 주스탯 · 무기 공격력을 읽어서 공격력 요소를 계산했는지 (못 읽으면 공격력 요소 1)
    };

    // 무기고 → 2부 계산 입력 (장비 기본 효과 · 보석 · 마력 주입 줄 · 연마 줄 · 기량)
    [[nodiscard]] PhaseCombatState BuildPhaseState(const Models::CharacterArmory& armory);

    // 상태 하나를 잼 (주스탯 · 무기 공격력 · 기본 공격력 · 스킬 % · 보석 평균 · 기량)
    [[nodiscard]] PhaseMeasure MeasurePhaseState(const PhaseCombatState& state);

    // 현재 → 목표 상대 계산 (실제 전투력이 없으면 배율만)
    [[nodiscard]] PhaseCombatResult CalculatePhaseCombat(std::optional<double> actualPower, const PhaseCombatState& current, const PhaseCombatState& target);

    // 슬롯 위상 바꾸기 (범위로 맞춤, 등급을 아는 줄은 표 값으로 · 모르는 줄은 마력 효과 배율 비례로 수치를 옮김)
    void ApplySlotPhase(PhaseSlot& slot, int phase);

    // 마력 주입 줄 하나를 종류 · 등급으로 바꾸기 (수치 = 슬롯 위상의 표 값, 줄 번호가 범위 밖이면 그대로)
    void ApplyEnchantLine(PhaseSlot& slot, std::size_t lineIndex, Models::CombatPhaseData::EnchantKind kind, Models::CombatPhaseData::EnchantGrade grade);

    // 연마 줄 하나를 종류의 번뜩임 값으로 바꾸기 (그 줄 위치에 나올 수 없는 종류 · 범위 밖 줄이면 그대로, 바꿨으면 true)
    bool ApplyPolishFlash(PhasePolishPart& part, std::size_t lineIndex, Models::CombatPhaseData::PolishKind kind);

    // 계산에 넣는 줄인지 (종류를 알고 딜러 피해 배율에 들어가는 종류)
    [[nodiscard]] bool IsEnchantLineCounted(const PhaseEnchantLine& line) noexcept;
    [[nodiscard]] bool IsPolishLineCounted(const PhasePolishLine& line) noexcept;
}
