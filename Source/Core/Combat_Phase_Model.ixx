export module LostArkMultiTool.Core.CombatPhaseModel;  // 2부 전투력 상대 모델 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Models.CharacterArmory;  // 캐릭터 무기고 모델 가져오기
import LostArkMultiTool.Models.CombatExtraState;  // 아크 그리드 코어 등급 · 젬 효과 개수 가져오기
import LostArkMultiTool.Models.CombatPhaseData;  // 2부 수치 데이터 가져오기

// 2부 전투력 시뮬레이터의 상대 모델 (2부 전투력 공식이 공개되지 않아서 절대값을 만들지 않음)
//   예상 전투력 = 실제 전투력(API) × (바꾼 뒤 피해 배율 ÷ 지금 피해 배율)
//   피해 배율 = 공격력 × 공격 증폭력 × 스킬 × 보석 피해 × 보석 가속 × 각인 × 아크 그리드 × 연마 특수 × 엘라 요소 (서로 곱함)
//     공격력 = (√(주스탯 × 무기 공격력 ÷ 6) + 기본 공격력 합) × (1 + 기본 공격력 % 합)
//       주스탯 = 장비 기본 효과 힘 · 민첩 · 지능 합 + 목표 연마 단계로 늘어난 기본 효과 + 마력 주입 · 연마 힘민지 줄
//       무기 공격력 = (기본 효과 무기 공격력 합(무기 · 완갑 · 인장 · 성물) + 목표 연마 단계로 늘어난 기본 효과) × (1 + 연마 무기 공격력 % 합)
//       목표 연마 기본 효과 = 현재 기본 효과 × 1.0283467^(목표 단계 − 현재 단계) (5단계 = 1.15배, 새로 생기는 연마 효과 줄은 넣지 않음)
//       기본 공격력 합 = 마력 주입 · 연마 기본 공격력 줄 / 기본 공격력 % 합 = 보석 슬롯 공용 효과 + 위상 기본 효과
//     공격 증폭력 = 1 + 0.00007 × 슬롯 재련 8부위 공격 증폭력 합
//     딜러: 스킬 = 1 + 스킬 피해 % 합 + 1.35 × 스킬 위력 % 합
//           보석 = exp(보석마다 레벨의 로그값 합) (피해 칸 · 가속 칸이 같은 표: 6레벨 0.0180 · 7 0.0224 · 8 0.0268 · 9 0.0306 · 10 0.0346 · 11 0.0389 · 12 0.0414)
//                  1 ~ 5레벨은 자료가 없어 6레벨에서 한 레벨마다 0.0040씩 내림 (0 아래로는 안 감)
//     서포터: 스킬 = (1 + (스킬 위력 지원 + 스킬 피해 지원 %) 합)^3.2
//             보석 = exp(0.40 × 보석 레벨 합 ÷ 100)
//     보석은 역할과 상관없이 피해 칸 몫 = 보석 피해 요소, 가속 칸 몫 = 보석 가속 요소 (보석의 기본 공격력 %는 공격력에 따로 들어감)
//     각인 (유물만): 딜러 = 각인마다 1 + 비중 × (0.15 + 0.0075 × (각인서 단계 + 슬롯 레벨)) (비중: 유효 각인 1 · 부러진 뼈와 시선 집중 0.5 · 각성과 그 밖 0)
//             서포터 = exp(0.0064 × (슬롯 레벨 합 + 각인서 단계 합))
//     아크 그리드 = 코어 몫 × 젬마다 (1 + 젬 %)^k
//       딜러 코어 = 칸마다 10P · 14P · 17P 표 (고대 17P부터 +0.01 · 20P까지 +0.005), 혼돈의 별은 "공격" · "무기" 툴팁 값을 공격력 · 무기 공격력에 더함
//       서포터 코어 = exp(0.0099 × 고대 코어 수 + 0.0013 × 17P를 넘은 포인트 합) (고대 · 유물 17P 이상만)
//       k: 딜러 공격력 · 보스 피해 · 추가 피해 1 / 서포터 아군 피해 강화 0.9 · 아군 공격 강화 0.7 · 낙인력 0.3
//     연마 특수 = exp(0.0002 × 특수 효과 점수 합) (딜러 = 극대화 + 숙련도, 서포터 = 가호 + 성흔, 역할에 안 맞는 줄은 계산 제외)
//     치명 · 특화 · 신속 · 기량은 넣지 않음: 배율 1 + 0.02517 × 쓴 특성 포인트 합 (32 → 31포인트 게임 실측), 특성끼리 옮겨도 같고 실제 전투력에 이미 들어 있음
// 계수는 모두 추정: 장비를 실제로 바꾼 딜러 358명 · 서포터 40명의 바꾸기 전 / 후로 검증 (아이템 레벨 1740 이상, tools/Check-Phase2Pairs.py)
//   연마 특수 = 특수 효과가 바뀐 딜러 195명 · 서포터 25명 전후 / 딜러 보석 = 보석이 바뀐 162명 / 각인 = 슬롯이 바뀐 224명
// 화면 · API를 모르는 순수 계산 (CombatSimulatorManager가 상태를 만들어 넘김)
export namespace LostArkMultiTool::Core  // 코어 네임스페이스 내보내기 시작
{
    // 보석 칸 (2부 광휘 · 성휘는 한 종류 → 어느 칸에 꼈는지로 구분)
    enum class PhaseGemSlot
    {
        GEM_DAMAGE,  // 피해 칸 (피해량 % + 기본 공격력 %)
        GEM_HASTE    // 가속 칸 (재사용 대기시간 감소 % + 기본 공격력 %)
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
        std::string m_name;                                         // 툴팁 효과 이름 (UTF-8, 특수 효과는 이 이름으로 역할에 맞는지 구분)

        [[nodiscard]] bool operator==(const PhasePolishLine& other) const = default;  // 모든 멤버가 같으면 같은 줄 (기본 비교 연산)
    };

    // 연마한 부위 하나 (16부위 중 장착한 것)
    struct PhasePolishPart
    {
        std::string m_type;                                // 장비 Type (UTF-8)
        Models::CombatPhaseData::PolishGroup m_group{};    // 무기 묶음 / 방어구 묶음 (번뜩임 값 표)
        int m_stage{};                                     // 연마 단계 (0 ~ 5)
        std::vector<PhasePolishLine> m_lines;              // 연마 효과 줄 (T4 고대부터, 유물은 빈 목록)
        std::string m_gradeName;                           // 현재 장비 등급 이름 (UTF-8)
        double m_baseEffect{};                             // 현재 기본 효과 (무기 묶음 = 무기 공격력, 방어구 묶음 = 힘민지, 못 읽었으면 0)
        double m_effectIncrease{};                         // 목표 단계 · 등급으로 늘어난 기본 효과 (장비 기본 효과 %까지 곱한 값의 차이, 현재 그대로면 0, 내리면 음수)
        double m_basePercent{};                            // 현재 장비의 "장비 기본 효과 +N%" (m_baseEffect에는 안 들어 있음, 없으면 0)
        std::optional<std::size_t> m_grade;                // 등급 칸 번호 (GEAR_GRADE_OPTIONS, 현재 부위 = 현재 등급 · 목표 부위 = 목표 등급, 모르는 등급이면 nullopt)

        [[nodiscard]] bool operator==(const PhasePolishPart& other) const = default;  // 모든 멤버가 같으면 같은 부위 (기본 비교 연산)
    };

    // 슬롯 재련 부위 하나 (무기 · 투구 · 견갑 · 상의 · 하의 · 장갑 · 완갑 · 허리띠 중 장착한 것)
    struct PhaseRefinePart
    {
        std::string m_type;                                // 장비 Type (UTF-8)
        Models::CombatPhaseData::RefineGroup m_group{};    // 무기 · 완갑 묶음 / 방어구 묶음 (공격 증폭력 표)
        int m_stage{};                                     // 슬롯 재련 단계 (0 ~ 25)
        double m_amplify{};                                // 공격 증폭력 (현재 = 툴팁 값, 단계를 바꾼 목표 = 표 값)

        [[nodiscard]] bool operator==(const PhaseRefinePart& other) const = default;  // 모든 멤버가 같으면 같은 부위 (기본 비교 연산)
    };

    // 장착 각인 하나
    struct PhaseEngraving  // 각인 구조체
    {
        std::string m_name;       // 각인 이름 (UTF-8)
        int m_bookLevel{};        // 각인서 단계 (0 ~ 4)
        int m_slotLevel{};        // 각인 슬롯 레벨 (0 ~ 7)
        bool m_isRelic{};         // 유물 각인서인지 (아니면 계산 제외)

        [[nodiscard]] bool operator==(const PhaseEngraving& other) const = default;  // 모든 멤버가 같으면 같은 각인 (기본 비교 연산)
    };

    // 아크 그리드 코어 하나
    struct PhaseArkCore  // 코어 구조체
    {
        std::size_t m_slotIndex{};                                       // 코어 칸 번호 (질서 해 · 달 · 별, 혼돈 해 · 달 · 별)
        std::string m_name;                                              // 코어 이름 (UTF-8)
        Models::ArkCoreGrade m_grade{ Models::ArkCoreGrade::CORE_RELIC };   // 코어 등급 (서포터는 고대 · 유물이 아니면 계산 제외)
        int m_points{};                                                  // 코어 포인트 (서포터는 17P 미만이면 계산 제외)

        [[nodiscard]] bool operator==(const PhaseArkCore& other) const = default;  // 모든 멤버가 같으면 같은 코어 (기본 비교 연산)
    };

    // 2부 계산 입력 한 벌 (현재 · 목표가 같은 모양, 목표는 현재를 복사한 뒤 고침)
    struct PhaseCombatState
    {
        double m_baseMainStat{};                  // 장비 기본 효과 힘 · 민첩 · 지능 합 (장비 기본 효과 % 포함, 마력 주입 · 연마 줄 제외)
        double m_baseWeaponAttack{};              // 기본 효과 무기 공격력 합 (무기 · 완갑 · 인장 · 성물, 장비 기본 효과 % 포함)
        std::vector<int> m_gemLevels;             // 보석 레벨 (장착 순서)
        std::vector<PhaseGemSlot> m_gemSlots;     // 보석 칸 (m_gemLevels와 같은 순서)
        std::vector<PhaseSlot> m_slots;           // 마력 주입 슬롯
        std::vector<PhasePolishPart> m_polishParts;   // 연마 부위
        double m_orbScore{};                      // 보주 전투력 점수 (배율을 곱하지 않고 더하는 값, 시즌 5 보주 · 보주 없음은 0)
        double m_orbShare{};                      // 실제 전투력에서 보주 점수가 차지하는 비율 (0 ~ 1, 실제 전투력을 모르면 0)
        double m_orbFlatAttack{};                 // 시즌 5 보주의 기본 공격력 (그 밖의 보주는 0)
        double m_prowess{};                       // 기량 (프로필 Stats, 화면 표시용 · 계산에 쓰지 않음)
        bool m_isSupporter{};                     // 서포터인지 (아크 패시브 칭호로 판별, 스킬 · 보석 요소 식이 달라짐)
        std::vector<PhaseRefinePart> m_refineParts;   // 슬롯 재련 부위
        std::vector<PhaseEngraving> m_engravings;     // 장착 각인
        std::vector<PhaseArkCore> m_arkCores;         // 장착한 아크 그리드 코어
        std::array<int, Models::ARK_GEM_EFFECT_COUNT> m_arkGemLevels{};   // 젬 효과 레벨 합 (ARK_GEM_EFFECT_NAMES 순서)

        [[nodiscard]] bool operator==(const PhaseCombatState& other) const = default;  // 모든 멤버가 같으면 같은 상태 (기본 비교 연산)
    };

    // 상태 하나를 잰 값 (화면의 계산 내역 · 배율 계산에 씀)
    struct PhaseMeasure
    {
        double m_mainStat{};             // 주스탯 합 (기본 효과 + 마력 주입 · 연마)
        double m_weaponAttack{};         // 무기 공격력 (연마 무기 공격력 % 반영 뒤)
        double m_weaponAttackPercent{};  // 연마 무기 공격력 % 합
        double m_baseAttackPercent{};    // 기본 공격력 % 합 (보석 + 위상 기본 효과)
        double m_flatBaseAttack{};       // 기본 공격력 합 (마력 주입 + 연마 + 시즌 5 보주)
        double m_attack{};               // 공격력 요소 값 (주스탯 · 무기 공격력이 없으면 0)
        double m_skillPercent{};         // 계산에 넣은 스킬 % 합 (딜러 = 스킬 위력 + 스킬 피해, 서포터 = 지원 합, 참고용)
        double m_gemDamageMean{ 1.0 };   // 피해 칸 보석 (1 + 피해량 %) 평균 (피해 칸 보석이 없으면 1, 참고용 · 배율은 m_gemDamageFactor를 씀)
        double m_prowessFactor{ 1.0 };   // 기량 배율: 늘 1 (특성은 쓴 포인트 합만 전투력에 들어가서 계산에서 뺌, 예전 검사 호환으로 칸만 남김)
        bool m_isSupporter{};            // 서포터 식으로 쟀는지
        double m_amplify{};              // 슬롯 재련 공격 증폭력 합
        double m_skillPowerPercent{};    // 스킬 위력 % 합 (딜러만)
        double m_skillDamagePercent{};   // 스킬 피해 % 합 (딜러만)
        double m_supportPercent{};       // 스킬 위력 지원 + 스킬 피해 지원 % 합 (서포터만)
        double m_supportPowerPercent{};    // 스킬 위력 지원 % 합 (서포터만)
        double m_supportDamagePercent{};   // 스킬 피해 지원 % 합 (서포터만)
        double m_orbScore{};             // 보주 전투력 점수 (배율을 곱하지 않는 값)
        double m_amplifyFactor{ 1.0 };   // 공격 증폭력 요소 값
        double m_skillFactor{ 1.0 };     // 스킬 요소 값
        double m_gemDamageFactor{ 1.0 }; // 보석 피해 요소 값 (서포터 = 피해 칸 레벨 합 몫)
        double m_gemHasteFactor{ 1.0 };  // 보석 가속 요소 값 (서포터 = 가속 칸 레벨 합 몫)
        double m_engravingFactor{ 1.0 }; // 각인 요소 값 (계산하는 각인이 없으면 1)
        double m_arkGridFactor{ 1.0 };   // 아크 그리드 요소 값 (코어 · 젬 정보가 없으면 1)
        std::array<double, Models::ARK_GEM_EFFECT_COUNT> m_arkGemPercents{};   // 젬 효과 % (툴팁과 같은 값, 역할에 맞는 효과만 · 나머지는 0)
        double m_polishSpecial{};              // 연마 특수 효과 점수 합 (역할에 맞는 줄만)
        double m_polishSpecialFactor{ 1.0 };   // 연마 특수 요소 값 (특수 효과가 없으면 1)
        double m_elaFactor{ 1.0 };             // 엘라 요소 값 (에스더 무기가 아니면 1)
    };

    // 피해 배율 요소 (화면 배율 내역 순서)
    enum class PhaseFactorKind : std::size_t
    {
        FACTOR_ATTACK,      // 공격력 (주스탯 · 무기 공격력 · 기본 공격력)
        FACTOR_AMPLIFY,     // 공격 증폭력 (슬롯 재련)
        FACTOR_SKILL,       // 스킬 위력 · 스킬 피해 (서포터는 지원 합)
        FACTOR_GEM_DAMAGE,  // 보석 피해 칸 (기량 요소는 회귀 결과로 뺌)
        FACTOR_GEM_HASTE,   // 보석 가속 칸
        FACTOR_ENGRAVING,   // 각인 (슬롯 레벨 · 각인서 단계)
        FACTOR_ARK_GRID,    // 아크 그리드 (코어 등급 · 포인트 · 젬)
        FACTOR_POLISH_SPECIAL,   // 연마 특수 효과 (딜러 극대화 · 숙련도, 서포터 가호 · 성흔)
        FACTOR_ELA,         // 에스더 무기의 엘라 효과
        FACTOR_COUNT        // 요소 개수 (끝 표식)
    };
    inline constexpr std::size_t PHASE_FACTOR_COUNT{ static_cast<std::size_t>(PhaseFactorKind::FACTOR_COUNT) };  // 요소 개수

    // 계산 결과
    struct PhaseCombatResult
    {
        std::optional<double> m_actualPower;               // 실제 전투력 (API, 없으면 nullopt)
        std::optional<double> m_predictedPower;            // 예상 전투력 = (실제 − 보주 점수) × 요소 배율 + 보주 점수 (실제 전투력이 없으면 nullopt)
        double m_totalRatio{ 1.0 };                        // 예상 ÷ 실제 (요소 배율의 곱, 보주 점수 몫은 배율을 받지 않음)
        std::array<double, PHASE_FACTOR_COUNT> m_ratios{}; // 요소별 배율 (목표 ÷ 현재, PhaseFactorKind 순서)
        PhaseMeasure m_current;                            // 현재 상태를 잰 값
        PhaseMeasure m_target;                             // 목표 상태를 잰 값
        bool m_hasAttackBasis{};                           // 주스탯 · 무기 공격력을 읽어서 공격력 요소를 계산했는지 (못 읽으면 공격력 요소 1)
    };

    // 무기고 → 2부 계산 입력 (장비 기본 효과 · 보석 · 마력 주입 줄 · 연마 줄 · 슬롯 재련 · 각인 · 아크 그리드 · 역할 · 기량)
    [[nodiscard]] PhaseCombatState BuildPhaseState(const Models::CharacterArmory& armory);

    // 상태 하나를 잼 (주스탯 · 무기 공격력 · 기본 공격력 · 공격 증폭력 · 스킬 % · 보석, 역할에 맞는 식)
    [[nodiscard]] PhaseMeasure MeasurePhaseState(const PhaseCombatState& state);

    // 현재 → 목표 상대 계산 (실제 전투력이 없으면 배율만)
    [[nodiscard]] PhaseCombatResult CalculatePhaseCombat(std::optional<double> actualPower, const PhaseCombatState& current, const PhaseCombatState& target);

    // 슬롯 위상 바꾸기 (범위로 맞춤, 등급을 아는 줄은 표 값으로 · 모르는 줄은 마력 효과 배율 비례로 수치를 옮김)
    void ApplySlotPhase(PhaseSlot& slot, int phase);

    // 마력 주입 줄 하나를 종류 · 등급으로 바꾸기 (수치 = 슬롯 위상의 표 값, 줄 번호가 범위 밖이면 그대로)
    void ApplyEnchantLine(PhaseSlot& slot, std::size_t lineIndex, Models::CombatPhaseData::EnchantKind kind, Models::CombatPhaseData::EnchantGrade grade);

    // 연마 줄 하나를 종류의 번뜩임 값으로 바꾸기 (그 줄 위치에 나올 수 없는 종류 · 범위 밖 줄이면 그대로, 바꿨으면 true)
    bool ApplyPolishFlash(PhasePolishPart& part, std::size_t lineIndex, Models::CombatPhaseData::PolishKind kind);

    // 슬롯 재련 단계 바꾸기 (0 ~ 25로 맞춤, 현재 단계와 같으면 현재 부위 그대로 · 다르면 공격 증폭력을 표 값으로)
    void ApplyRefineStage(PhaseRefinePart& target, const PhaseRefinePart& current, int stage);

    // 목표 연마 단계를 바꿀 수 있는 부위인지 (기본 효과를 읽은 부위)
    [[nodiscard]] bool IsPolishStageEditable(const PhasePolishPart& part) noexcept;  // 연마 단계 편집 가능 확인 함수 선언

    // 연마 단계 바꾸기 (0 ~ 5로 맞춤, 현재 단계와 같으면 증가분도 현재 그대로 · 다르면 기본 효과 증가분을 계산, 효과 줄은 그대로 · 잠긴 부위면 무시)
    void ApplyPolishStage(PhasePolishPart& target, const PhasePolishPart& current, int stage);  // 연마 목표 함수 선언

    // 목표 등급을 바꿀 수 있는 부위인지 (기본 효과를 읽었고 등급을 앎)
    [[nodiscard]] bool IsGearGradeEditable(const PhasePolishPart& part) noexcept;  // 등급 편집 가능 확인 함수 선언

    // 목표 등급 바꾸기 (gradeIndex = GEAR_GRADE_OPTIONS 칸 번호, 연마 목표 단계 · 효과 줄은 그대로 두고 기본 효과 증가분을 다시 계산 · 잠긴 부위 · 범위 밖 · 무기가 아닌 부위의 에스더면 무시)
    void ApplyGearGrade(PhasePolishPart& target, const PhasePolishPart& current, std::size_t gradeIndex);  // 등급 목표 함수 선언

    // 각인 목표 바꾸기 (각인서 0 ~ 4 · 슬롯 0 ~ 7로 맞춤, 계산 제외 각인이면 그대로 두고 false)
    bool ApplyEngraving(PhaseEngraving& engraving, int bookLevel, int slotLevel);  // 각인 목표 함수 선언

    // 코어 목표 바꾸기 (딜러 0 ~ 20P · 서포터 17 ~ 20P로 맞춤, 서포터의 계산 제외 코어 · 고대와 유물이 아닌 등급이면 그대로 두고 false)
    bool ApplyArkCore(PhaseArkCore& core, Models::ArkCoreGrade grade, int points, bool isSupporter);  // 코어 목표 함수 선언

    // 젬 효과 레벨 합 바꾸기 (0 ~ 120으로 맞춤, 역할에 안 맞는 효과면 그대로 두고 false)
    bool ApplyArkGemLevel(PhaseCombatState& state, std::size_t effectIndex, int level);  // 젬 효과 목표 함수 선언

    // 역할이 계산에 쓰는 젬 효과 번호 (딜러 = 공격력 · 보스 피해 · 추가 피해, 서포터 = 아군 피해 강화 · 아군 공격 강화 · 낙인력)
    [[nodiscard]] std::span<const std::size_t> GetRoleArkGems(bool isSupporter) noexcept;  // 역할별 젬 효과 조회 선언

    // 젬 효과 정보가 있는지 (모두 0이면 API에 정보가 없는 것 → 목표를 못 바꿈)
    [[nodiscard]] bool HasArkGems(const PhaseCombatState& state) noexcept;  // 젬 정보 확인 선언

    // 계산에 넣는 각인 · 코어인지 (자료 범위 밖이면 거짓 → 목표도 못 바꿈)
    [[nodiscard]] bool IsEngravingCounted(const PhaseEngraving& engraving) noexcept;  // 유물 · 자료 범위 안의 각인인지
    [[nodiscard]] bool IsArkCoreCounted(const PhaseArkCore& core, bool isSupporter) noexcept;  // 계산하는 코어인지 (딜러 = 모두, 서포터 = 고대 · 유물 17P 이상)

    // 계산에 넣는 줄인지 (마력 주입 = 역할에 맞는 종류: 딜러는 '지원' 줄 제외 · 서포터는 '지원'이 아닌 스킬 줄 제외, 연마 = 공격력에 들어가는 종류 + 역할에 맞는 특수 효과)
    [[nodiscard]] bool IsEnchantLineCounted(const PhaseEnchantLine& line, bool isSupporter) noexcept;
    [[nodiscard]] bool IsPolishLineCounted(const PhasePolishLine& line, bool isSupporter) noexcept;  // 연마 줄을 계산에 넣는지
}
