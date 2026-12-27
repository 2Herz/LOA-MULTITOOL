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
    inline constexpr int MIN_ENGRAVING_LEVEL{ 0 };        // 각인서 단계 · 각인 슬롯 레벨 최저 값
    inline constexpr int MAX_ENGRAVING_BOOK_LEVEL{ 4 };   // 유물 각인서 최고 단계
    inline constexpr int MAX_ENGRAVING_SLOT_LEVEL{ 7 };   // 각인 슬롯 최고 레벨
    inline constexpr int MIN_ARK_CORE_POINT{ 17 };        // 계산하는 코어 최저 포인트 (17P 미만은 자료 부족으로 제외)
    inline constexpr int MAX_ARK_CORE_POINT{ 20 };        // 코어 최고 포인트
    inline constexpr int MIN_ARK_GEM_LEVEL{ 0 };          // 젬 효과 레벨 합 최저 값
    inline constexpr int MAX_ARK_GEM_LEVEL{ 120 };        // 젬 효과 레벨 합 최고 값 (코어 6개 × 젬 4개 × 효과 5레벨)
    inline constexpr int MAX_PROWESS{ 9999 };  // 저장 파일 기량 목표(Phase2.Prowess)를 읽을 때 상한 (값은 보존만 하고 계산에 쓰지 않음)
    inline constexpr double PROWESS_DAMAGE_PERCENT_PER_100{ 2.86 };   // 기량 100당 적에게 주는 피해 +2.86% (공식 안내) — 계산에 쓰지 않음 (1,200명 회귀에서 전투력 영향 확인 안 됨)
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
        KIND_SPECIAL,                // 특수 효과 (극대화 · 숙련도 / 서포터 가호 · 성흔, 3 · 5번째 줄만)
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
    [[nodiscard]] bool IsPolishDamageKind(PolishKind kind) noexcept;                                          // 딜러 피해 배율에 넣는 종류인지 (무기 공격력 % · 기본 공격력 · 힘민지)
    [[nodiscard]] bool IsPolishSpecialLine(std::size_t lineIndex) noexcept;                                   // 0부터 센 줄 번호가 3 · 5번째(특수 효과) 줄인지
    // 번뜩임(최고 수치) 값 (그 줄 위치에 나올 수 없는 종류면 nullopt)
    [[nodiscard]] std::optional<double> GetPolishFlashValue(PolishGroup group, bool isSpecialLine, PolishKind kind) noexcept;

    // ===== 능력치 =====
    // 2부 능력치 선택지 (치명 · 특화 · 신속 · 기량, V11에서 제압 · 인내 · 숙련 삭제)
    [[nodiscard]] std::span<const std::string_view> GetStatTypes() noexcept;
}
