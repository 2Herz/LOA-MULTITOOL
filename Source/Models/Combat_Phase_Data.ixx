export module LostArkMultiTool.Models.CombatPhaseData;  // 2부 전투력 수치 데이터 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기

// 2부(12/23) 이후 수치가 공개 · 실측된 효과만 모은 표 (전투력 시뮬레이터 2부 상대 모델이 사용)
// 출처: Verify/patch/2026-12-23/2부_가이드_정리.md 4-2(연마 · 마력 주입) · 4-3(기량) · 4-4(보석),
//       마력주입_위상별_수치표.csv (1 ~ 11위상 770칸 = 1위상 값 × (100 + 15 × (위상 − 1)) ÷ 100 버림과 전부 일치),
//       마력주입_위상별_기본효과.csv (위상 기본 효과 기본 공격력 %),
//       무기고 툴팁 실측 (슬롯 재련 단계별 공격 증폭력 1 ~ 25단계 1,200명 · 가속 칸 보석 재사용 대기시간 감소 % 1 ~ 12레벨 · 아크 그리드 젬 효과 % 5,663건)
// 1부 계수(CombatCoefficientData, 자동 생성 파일)는 건드리지 않고 그대로 둠 → 2부 화면은 이 모듈만 씀
export namespace LostArkMultiTool::Models::CombatPhaseData  // 2부 수치 데이터 네임스페이스 내보내기 시작
{
    // ===== 범위 =====
    inline constexpr int MIN_PHASE{ 1 };     // 마력 주입 최저 위상
    inline constexpr int MAX_PHASE{ 11 };    // 지금 열린 최고 위상 (업데이트로 늘어나면 이 값과 위상 기본 효과 표를 함께 늘림)
    inline constexpr int MIN_GEM_LEVEL{ 1 };   // 보석 최저 레벨 (광휘 1)
    inline constexpr int MAX_GEM_LEVEL{ 12 };  // 보석 최고 레벨 (성휘 12)
    inline constexpr int MIN_REFINE_STAGE{ 0 };   // 슬롯 재련 최저 단계 (재련 안 함)
    inline constexpr int MAX_REFINE_STAGE{ 25 };  // 슬롯 재련 최고 단계
    inline constexpr int MIN_POLISH_STAGE{ 0 };   // 연마 최저 단계 (연마 안 함)
    inline constexpr int MAX_POLISH_STAGE{ 5 };   // 연마 최고 단계
    inline constexpr double POLISH_STAGE_RATIO{ 1.0283467 };   // 연마 1단계마다 장비 기본 효과 배율 (5단계 = 1.15배, 모든 부위 · 등급이 같음 · 툴팁 1,194명으로 확인)
    inline constexpr std::string_view ANCIENT_GRADE_NAME{ "고대" };    // API 장비 등급 이름: 고대 (연마 효과 줄이 있는 등급)
    inline constexpr std::string_view ESTHER_GRADE_NAME{ "에스더" };   // API 장비 등급 이름: 에스더 (무기만 있음)
    inline constexpr double GEAR_GRADE_RATIO{ 1.15 };   // 장비 등급 1단계마다 기본 효과 배율 (고급 → 희귀 → … → 고대, 모든 부위가 같음)

    inline constexpr double ESTHER_EFFECT_SCALE{ 1.2506 };   // 에스더 무기 기본 효과 ÷ 고대 무기 기본 효과 (연마 0단계 163,223 ÷ 130,516, 연마 1 · 5단계도 같은 비율)
    inline constexpr std::string_view WEAPON_TYPE{ "무기" };   // 에스더 등급을 고를 수 있는 장비 Type
    inline constexpr double ELA_THREE_EFFECT_SCALE{ 90751.0 / 130516.0 };   // 엘라 3단계(티어 3) 에스더 무기 공격력 ÷ 고대 무기 공격력
    inline constexpr double ELA_TWO_EFFECT_SCALE{ 49646.0 / 130516.0 };     // 엘라 2단계(티어 2) 에스더 무기 공격력 ÷ 고대 무기 공격력
    inline constexpr double ELA_ONE_EFFECT_SCALE{ 3900.0 / 130516.0 };      // 엘라 1단계(티어 1) 에스더 무기 공격력 ÷ 고대 무기 공격력
    // 에스더 무기 "엘라 부여 N단계" 전투력 배율 (칸 번호 = 단계, 0 = 엘라 없음 · 공식 API 전투력 ÷ 공격력으로 확인, 연마 단계와 무관)
    inline constexpr std::array<double, 5> ELA_FACTORS{ 1.0, 1.0, 1.04, 1.06, 1.08 };

    // 보주: 시즌 3 · 4 보주는 고정 피해가 점수로 더해지고, 시즌 5 보주는 기본 공격력을 올림 (보주를 바꾼 104명의 바꾸기 전 / 후로 확인)
    inline constexpr std::string_view ORB_TYPE{ "보주" };                      // API 장비 Type 이름
    inline constexpr double ORB_DAMAGE_PER_SCORE{ 1'000'000.0 };       // 점수 1점에 드는 고정 피해
    struct OrbScoreWeight  // 보주 종류마다 점수로 받는 몫 구조체
    {
        std::string_view m_name;   // 보주 이름에 들어 있는 글자
        double m_weight{};         // 고정 피해 점수에 곱하는 몫 (재사용 대기시간이 길수록 작음)
    };
    inline constexpr double DEFAULT_ORB_WEIGHT{ 1.0 };                 // 표에 없는 보주의 몫 (확산하는 안개의 보주)
    inline constexpr std::array<OrbScoreWeight, 3> ORB_SCORE_WEIGHTS{ {   // 공식 API 전투력 전체 값으로 확인
        { "운율의 파도", 5.0 / 6.0 },      // 운율의 파도 보주
        { "타오르는 태양", 1.0 / 2.0 },    // 타오르는 태양의 보주
        { "생명의 대지", 20.0 / 9.0 } } }; // 생명의 대지 보주
    inline constexpr int FLAT_ATTACK_ORB_SEASON{ 5 };                  // 기본 공격력을 올리는 보주의 시즌
    inline constexpr double ORB_BASE_FLAT_ATTACK{ 4250.0 };            // 시즌 5 보주의 기본 공격력 (낙원력 0일 때)
    inline constexpr double ORB_ATTACK_PER_PARADISE{ 0.00037 };        // 시즌 5 최대 낙원력 1당 기본 공격력

    // 장비 표에서 고르는 목표 등급 하나
    struct GearGradeOption
    {
        std::string_view m_name;        // 화면 이름 (UTF-8, "유물" · "고대 +3%")
        std::string_view m_gradeName;   // API 장비 등급 이름 (UTF-8)
        int m_step{};                   // 등급 단계 (고급 0 … 고대 5, 1단계마다 GEAR_GRADE_RATIO배)
        double m_basePercent{};         // 추가 효과 "장비 기본 효과 +N%" (고대만 있음)
        int m_itemLevel{};              // 연마 0단계 아이템 레벨
        double m_effectScale{ 1.0 };    // 등급 단계로 설명되지 않는 기본 효과 배율 (에스더만 1이 아님)
        std::size_t m_elaStage{};       // 에스더 무기의 엘라 단계 (ELA_FACTORS 칸 번호, 에스더가 아니면 0)
    };
    // 낮은 등급부터 (저장 파일이 칸 번호를 쓰므로 순서를 바꾸지 않고, 늘릴 때는 뒤에만 추가)
    inline constexpr std::array<GearGradeOption, 13> GEAR_GRADE_OPTIONS{ {
        { "고급", "고급", 0, 0.0, 1675 }, { "희귀", "희귀", 1, 0.0, 1700 }, { "영웅", "영웅", 2, 0.0, 1725 },            // 낮은 등급
        { "전설", "전설", 3, 0.0, 1750 }, { "유물", "유물", 4, 0.0, 1775 }, { "고대", ANCIENT_GRADE_NAME, 5, 0.0, 1800 },   // 높은 등급
        { "고대 +3%", ANCIENT_GRADE_NAME, 5, 3.0, 1800 }, { "고대 +6%", ANCIENT_GRADE_NAME, 5, 6.0, 1800 }, { "고대 +10%", ANCIENT_GRADE_NAME, 5, 10.0, 1800 },   // 장비 기본 효과 %가 붙은 고대
        { "에스더 엘라 4", ESTHER_GRADE_NAME, 5, 10.0, 1840, ESTHER_EFFECT_SCALE, 4 },      // 최종 에스더 무기 (장비 기본 효과 +10%)
        { "에스더 엘라 3", ESTHER_GRADE_NAME, 5, 0.0, 1735, ELA_THREE_EFFECT_SCALE, 3 },    // 티어 3 에스더 무기
        { "에스더 엘라 2", ESTHER_GRADE_NAME, 5, 0.0, 1625, ELA_TWO_EFFECT_SCALE, 2 },      // 티어 2 에스더 무기
        { "에스더 엘라 1", ESTHER_GRADE_NAME, 5, 0.0, 1100, ELA_ONE_EFFECT_SCALE, 1 } } };   // 티어 1 에스더 무기
    inline constexpr int MIN_ENGRAVING_LEVEL{ 0 };        // 각인서 단계 · 각인 슬롯 레벨 최저 값
    inline constexpr int MAX_ENGRAVING_BOOK_LEVEL{ 4 };   // 유물 각인서 최고 단계
    inline constexpr int MAX_ENGRAVING_SLOT_LEVEL{ 7 };   // 각인 슬롯 최고 레벨
    inline constexpr int MIN_ARK_CORE_POINT{ 17 };        // 코어 셋째 효과가 켜지는 포인트
    inline constexpr int MAX_ARK_CORE_POINT{ 20 };        // 코어 최고 포인트
    inline constexpr int MIN_ARK_GEM_LEVEL{ 0 };          // 젬 효과 레벨 합 최저 값
    inline constexpr int MAX_ARK_GEM_LEVEL{ 120 };        // 젬 효과 레벨 합 최고 값 (코어 6개 × 젬 4개 × 효과 5레벨)
    inline constexpr int MAX_PROWESS{ 9999 };  // 저장 파일 기량 목표(Phase2.Prowess)를 읽을 때 상한 (값은 보존만 하고 계산에 쓰지 않음)
    inline constexpr double PROWESS_DAMAGE_PERCENT_PER_100{ 2.86 };   // 기량 100당 적에게 주는 피해 +2.86% (공식 안내) — 계산에 쓰지 않음 (특성은 쓴 포인트 합만 전투력에 들어감)
    inline constexpr std::string_view PROWESS_STAT_TYPE{ "기량" };     // API Stats Type의 기량 이름

    // 마력 주입 슬롯 묶음 (보구 = 인장 · 성물, 장신구 = 목걸이 · 귀걸이 · 반지 · 팔찌)
    enum class EnchantGroup : std::size_t
    {
        GROUP_RELIC,      // 보구 (인장 · 성물)
        GROUP_ACCESSORY,  // 장신구 (목걸이 · 귀걸이 · 반지 · 팔찌)
        GROUP_COUNT       // 묶음 개수 (끝 표식)
    };

    // 마력 주입 옵션 종류 (앞 7개가 수치 표 순서, 지원 옵션은 같은 줄 수치를 씀)
    enum class EnchantKind : std::size_t
    {
        KIND_SKILL_POWER,           // 스킬 위력
        KIND_SKILL_DAMAGE,          // 스킬 피해
        KIND_BASE_ATTACK,           // 기본 공격력 (정수)
        KIND_MAIN_STAT,             // 힘 / 민첩 / 지능 (정수)
        KIND_MAX_MANA,              // 최대 마나 (정수)
        KIND_PHYSICAL_DEFENSE,      // 물리 방어력 (정수)
        KIND_MAGIC_DEFENSE,         // 마법 방어력 (정수)
        KIND_SKILL_POWER_SUPPORT,   // 스킬 위력 지원 (서포터, 스킬 위력과 같은 수치)
        KIND_SKILL_DAMAGE_SUPPORT,  // 스킬 피해 지원 (서포터, 스킬 피해와 같은 수치)
        KIND_COUNT                  // 종류 개수 (끝 표식)
    };

    // 마력 주입 옵션 등급 (낮은 등급부터)
    enum class EnchantGrade : std::size_t
    {
        GRADE_LOWEST,   // 최하급
        GRADE_LOW,      // 하급
        GRADE_MIDDLE,   // 중급
        GRADE_HIGH,     // 상급
        GRADE_HIGHEST,  // 최상급
        GRADE_COUNT     // 등급 개수 (끝 표식)
    };

    // 연마 효과 수치 묶음 (무기 · 완갑 = 성물 · 인장, 방어구 = 장신구 · 팔찌)
    enum class PolishGroup : std::size_t
    {
        GROUP_WEAPON,  // 무기 · 완갑 · 성물 · 인장
        GROUP_ARMOR,   // 방어구(투구 · 견갑 · 상의 · 하의 · 장갑 · 허리띠) · 장신구 · 팔찌
        GROUP_COUNT    // 묶음 개수 (끝 표식)
    };

    // 연마 효과 종류
    enum class PolishKind : std::size_t
    {
        KIND_WEAPON_ATTACK_PERCENT,  // 무기 공격력 %
        KIND_BASE_ATTACK,            // 기본 공격력 (정수)
        KIND_MAIN_STAT,              // 힘 · 민첩 · 지능 (정수, 1 · 2 · 4번째 줄만)
        KIND_MAX_MANA,               // 최대 마나
        KIND_MAX_HEALTH,             // 최대 생명력
        KIND_STAGGER,                // 무력화 피해 %
        KIND_SPECIAL,                // 특수 효과 (딜러 극대화 · 숙련도 / 서포터 가호 · 성흔, 3 · 5번째 줄만, 역할은 IsPolishSpecialForRole로 구분)
        KIND_COUNT                   // 종류 개수 (끝 표식)
    };

    // 슬롯 재련 공격 증폭력 묶음 (재련할 수 있는 8부위)
    enum class RefineGroup : std::size_t
    {
        GROUP_WEAPON,  // 무기 · 완갑
        GROUP_ARMOR,   // 투구 · 견갑 · 상의 · 하의 · 장갑 · 허리띠
        GROUP_COUNT    // 묶음 개수 (끝 표식)
    };

    inline constexpr std::size_t ENCHANT_GRADE_COUNT{ static_cast<std::size_t>(EnchantGrade::GRADE_COUNT) };  // 등급 개수
    inline constexpr std::size_t ENCHANT_KIND_COUNT{ static_cast<std::size_t>(EnchantKind::KIND_COUNT) };     // 마력 주입 종류 개수
    inline constexpr std::size_t POLISH_KIND_COUNT{ static_cast<std::size_t>(PolishKind::KIND_COUNT) };       // 연마 종류 개수

    // ===== 부위 → 묶음 =====
    [[nodiscard]] std::optional<EnchantGroup> FindEnchantGroup(std::string_view type) noexcept;  // 장비 Type → 마력 주입 묶음 (마력 주입 부위가 아니면 nullopt)
    [[nodiscard]] PolishGroup GetPolishGroup(std::string_view type) noexcept;                    // 장비 Type → 연마 수치 묶음 (무기류가 아니면 방어구 묶음)
    [[nodiscard]] std::optional<RefineGroup> FindRefineGroup(std::string_view type) noexcept;    // 장비 Type → 슬롯 재련 묶음 (재련 부위가 아니면 nullopt)

    // ===== 장비 등급 =====
    // 등급 이름 · 장비 기본 효과 % → GEAR_GRADE_OPTIONS 칸 번호 (표에 없는 %면 그보다 낮은 칸, 에스더는 엘라 단계가 같은 칸, 모르는 등급이면 nullopt)
    [[nodiscard]] std::optional<std::size_t> FindGearGrade(std::string_view gradeName, double basePercent, int elaStage = 0) noexcept;  // 목표 등급 칸 찾기
    // 그 부위가 고를 수 있는 등급 칸인지 (에스더는 무기만, 범위 밖 번호면 false)
    [[nodiscard]] bool IsGearGradeAllowed(std::string_view type, std::size_t gradeIndex) noexcept;  // 등급 칸 허용 확인

    // ===== 슬롯 재련 =====
    // 재련 단계의 공격 증폭력 (장비 등급과 무관, 0단계 · 범위 밖은 0)
    [[nodiscard]] double GetAttackAmplify(RefineGroup group, int stage) noexcept;

    // ===== 마력 주입 =====
    [[nodiscard]] std::optional<EnchantKind> ParseEnchantKind(std::string_view name) noexcept;   // 툴팁 효과 이름 → 종류 (모르면 nullopt)
    [[nodiscard]] std::string_view GetEnchantKindName(EnchantKind kind) noexcept;                // 종류 → 화면 이름 (UTF-8)
    [[nodiscard]] std::optional<EnchantGrade> ParseEnchantGrade(std::string_view name) noexcept; // 등급 이름 → 등급 (모르면 nullopt)
    [[nodiscard]] std::string_view GetEnchantGradeName(EnchantGrade grade) noexcept;             // 등급 → 화면 이름 (UTF-8)
    [[nodiscard]] bool IsEnchantPercentKind(EnchantKind kind) noexcept;                          // 퍼센트 옵션인지 (스킬 위력 · 스킬 피해 · 지원)
    [[nodiscard]] bool IsEnchantDamageKind(EnchantKind kind) noexcept;                           // 딜러 피해 배율에 넣는 종류인지 (스킬 위력 · 스킬 피해 · 기본 공격력 · 힘민지)
    [[nodiscard]] bool IsEnchantSupporterKind(EnchantKind kind) noexcept;                        // 서포터 배율에 넣는 종류인지 (스킬 위력 지원 · 스킬 피해 지원 · 기본 공격력 · 힘민지)

    // 묶음 · 종류 · 등급 · 위상의 옵션 수치 (N위상 = 1위상 × (100 + 15 × (N − 1)) ÷ 100 버림, % 옵션은 소수 둘째 자리까지)
    [[nodiscard]] std::optional<double> GetEnchantValue(EnchantGroup group, EnchantKind kind, EnchantGrade grade, int phase) noexcept;
    // 툴팁 수치로 등급 찾기 (그 위상의 표 값과 같은 등급, 없으면 nullopt)
    [[nodiscard]] std::optional<EnchantGrade> FindEnchantGrade(EnchantGroup group, EnchantKind kind, int phase, double value) noexcept;
    // 마력 효과 배율 (1위상 대비, 1 + 0.15 × (위상 − 1), 등급을 모르는 줄을 비례로 옮길 때 사용)
    [[nodiscard]] double GetPhaseEffectRate(int phase) noexcept;
    // 위상 기본 효과 기본 공격력 % (보구 2위상 0.23 … 11위상 2.33, 1위상 · 범위 밖은 0)
    [[nodiscard]] double GetPhaseBaseAttackPercent(EnchantGroup group, int phase) noexcept;

    // ===== 보석 (광휘 1 ~ 10 · 성휘 11 · 12, 범위 밖은 0) =====
    [[nodiscard]] double GetGemDamagePercent(int level) noexcept;       // 피해 칸 효과: 피해량 % (8레벨 36)
    [[nodiscard]] double GetGemHastePercent(int level) noexcept;        // 가속 칸 효과: 재사용 대기시간 감소 % (8레벨 20)
    [[nodiscard]] double GetGemBaseAttackPercent(int level) noexcept;   // 슬롯 공용 효과: 기본 공격력 % (8레벨 0.8)

    // ===== 아크 그리드 =====
    // 젬 효과 레벨 합 → 툴팁 % (소수 둘째 자리에서 버림, 효과 번호 = ARK_GEM_EFFECT_NAMES 순서, 범위 밖은 0)
    [[nodiscard]] double GetArkGemPercent(std::size_t effectIndex, int level) noexcept;  // 젬 % 조회 선언

    // ===== 연마 효과 =====
    [[nodiscard]] std::optional<PolishKind> ParsePolishKind(std::string_view name, bool isPercent) noexcept;  // 툴팁 효과 이름 → 종류 (모르면 nullopt)
    [[nodiscard]] std::string_view GetPolishKindName(PolishKind kind) noexcept;                               // 종류 → 화면 이름 (UTF-8)
    [[nodiscard]] bool IsPolishPercentKind(PolishKind kind) noexcept;                                         // 퍼센트 효과인지 (무기 공격력 · 무력화)
    [[nodiscard]] bool IsPolishDamageKind(PolishKind kind) noexcept;                                          // 배율에 넣는 종류인지 (무기 공격력 % · 기본 공격력 · 힘민지 · 특수 효과, 특수 효과는 역할도 맞아야 함)
    [[nodiscard]] bool IsPolishSpecialForRole(std::string_view name, bool isSupporter) noexcept;              // 특수 효과 이름이 역할에 맞는지 (다른 역할의 이름이 들어 있을 때만 거짓 → 목표로 고른 "특수 효과"는 늘 참)

    // 극대화 · 가호와 따로 곱하는 특수 효과(숙련도 · 성흔)인지
    [[nodiscard]] bool IsPolishSecondSpecial(std::string_view name) noexcept;
    [[nodiscard]] bool HasPolishLines(std::string_view gradeName) noexcept;                                    // 연마 효과 줄이 열리는 장비 등급인지 (고대 · 에스더, 연마 1단계마다 1줄)
    // 새로 열리는 연마 줄의 공식 확률 평균 (등장 확률 × 평균 수치, 계산에 들어가는 종류만)
    struct PolishAverage
    {
        double m_weaponPercent{};   // 무기 공격력 %
        double m_baseAttack{};      // 기본 공격력
        double m_mainStat{};        // 힘 · 민첩 · 지능
        double m_special{};         // 특수 효과 점수
    };
    [[nodiscard]] PolishAverage GetPolishAverage(PolishGroup group, bool isSpecialLine) noexcept;            // 묶음 · 줄 위치 → 공식 확률 평균
    [[nodiscard]] std::string_view GetPolishSpecialName(std::string_view type, bool isSupporter) noexcept;   // 장비 Type · 역할 → 특수 효과 이름 (극대화 · 숙련도 · 가호 · 성흔)
    [[nodiscard]] bool IsPolishSpecialLine(std::size_t lineIndex) noexcept;                                   // 0부터 센 줄 번호가 3 · 5번째(특수 효과) 줄인지
    // 번뜩임(최고 수치) 값 (그 줄 위치에 나올 수 없는 종류면 nullopt)
    [[nodiscard]] std::optional<double> GetPolishFlashValue(PolishGroup group, bool isSpecialLine, PolishKind kind) noexcept;

    // ===== 능력치 =====
    // 2부 능력치 선택지 (치명 · 특화 · 신속 · 기량, V11에서 제압 · 인내 · 숙련 삭제)
    [[nodiscard]] std::span<const std::string_view> GetStatTypes() noexcept;
}
