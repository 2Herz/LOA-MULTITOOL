module LostArkMultiTool.Models.CombatPhaseData;  // 2부 전투력 수치 데이터 모듈 구현 파일

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Models.CombatExtraState;  // 아크 그리드 젬 효과 개수 · 순서 가져오기

namespace LostArkMultiTool::Models::CombatPhaseData  // 2부 수치 데이터 네임스페이스 시작
{
    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        // ===== 크기 =====
        constexpr std::size_t GROUP_COUNT{ static_cast<std::size_t>(EnchantGroup::GROUP_COUNT) };        // 마력 주입 묶음 개수
        constexpr std::size_t VALUE_ROW_COUNT{ 7 };                                                      // 수치 표 줄 수 (스킬 위력 ~ 마법 방어력)
        constexpr std::size_t PHASE_TABLE_SIZE{ static_cast<std::size_t>(MAX_PHASE) + 1 };               // 위상 표 칸 수 (0번 칸 = 위상 없음)
        constexpr std::size_t GEM_TABLE_SIZE{ static_cast<std::size_t>(MAX_GEM_LEVEL) + 1 };             // 보석 표 칸 수 (0번 칸 = 보석 없음)
        constexpr std::size_t POLISH_GROUP_COUNT{ static_cast<std::size_t>(PolishGroup::GROUP_COUNT) };  // 연마 묶음 개수
        constexpr std::size_t REFINE_GROUP_COUNT{ static_cast<std::size_t>(RefineGroup::GROUP_COUNT) };  // 슬롯 재련 묶음 개수
        constexpr std::size_t REFINE_TABLE_SIZE{ static_cast<std::size_t>(MAX_REFINE_STAGE) + 1 };       // 공격 증폭력 표 칸 수 (0번 칸 = 재련 안 함)
        constexpr std::size_t POLISH_LINE_KIND_COUNT{ 2 };                                               // 연마 줄 위치 종류 (일반 줄 · 특수 줄)
        constexpr std::size_t POLISH_NORMAL_LINE{ 0 };                                                   // 1 · 2 · 4번째 줄 표 번호
        constexpr std::size_t POLISH_SPECIAL_LINE{ 1 };                                                  // 3 · 5번째 줄 표 번호
        constexpr std::size_t FIRST_SPECIAL_LINE_INDEX{ 2 };                                             // 0부터 센 3번째 줄
        constexpr std::size_t SECOND_SPECIAL_LINE_INDEX{ 4 };                                            // 0부터 센 5번째 줄

        // ===== 단위 =====
        constexpr int PHASE_RATE_BASE{ 100 };       // 마력 효과 배율 기준 (1위상 = 100%)
        constexpr int PHASE_RATE_STEP{ 15 };        // 위상 1단계당 더해지는 배율 (1위상 값의 +15%, 복리 아님)
        constexpr double PERCENT_UNIT{ 100.0 };     // % 옵션 표 단위 (0.01% → 1, 소수 셋째 자리부터 버림)
        constexpr double RATE_UNIT{ 100.0 };        // 배율 퍼센트 → 비율
        constexpr double PERCENT_TOLERANCE{ 0.001 };   // % 옵션 수치 비교 오차 (표시 소수 둘째 자리보다 작게)
        constexpr double INTEGER_TOLERANCE{ 0.5 };     // 정수 옵션 수치 비교 오차
        constexpr double NO_FLASH_VALUE{ -1.0 };       // 연마 번뜩임 표에서 그 줄에 나올 수 없는 칸

        // ===== 마력 주입 1위상 수치 (% 옵션은 0.01% 단위 정수: 1.50% → 150) =====
        // [묶음][종류 줄][등급] — 줄 순서 = 스킬 위력 · 스킬 피해 · 기본 공격력 · 힘민지 · 최대 마나 · 물리 방어력 · 마법 방어력, 등급 순서 = 최하급 ~ 최상급
        constexpr std::array<std::array<std::array<int, ENCHANT_GRADE_COUNT>, VALUE_ROW_COUNT>, GROUP_COUNT> FIRST_PHASE_UNITS{ {
            { {   // 보구 (인장 · 성물)
                { 33, 45, 56, 111, 150 },           // 스킬 위력 (%)
                { 24, 32, 40, 111, 150 },           // 스킬 피해 (%)
                { 520, 690, 860, 1730, 3250 },      // 기본 공격력
                { 2550, 3400, 4250, 8500, 17000 },  // 힘 / 민첩 / 지능
                { 12, 16, 20, 40, 60 },             // 최대 마나
                { 290, 380, 480, 960, 1450 },       // 물리 방어력
                { 290, 380, 480, 960, 1450 },       // 마법 방어력
            } },
            { {   // 장신구 (목걸이 · 귀걸이 · 반지 · 팔찌)
                { 11, 15, 18, 37, 50 },             // 스킬 위력 (%)
                { 8, 11, 14, 37, 50 },              // 스킬 피해 (%)
                { 170, 230, 280, 570, 1080 },       // 기본 공격력
                { 850, 1130, 1410, 2830, 5670 },    // 힘 / 민첩 / 지능
                { 4, 5, 6, 13, 20 },                // 최대 마나
                { 90, 120, 160, 320, 480 },         // 물리 방어력
                { 90, 120, 160, 320, 480 },         // 마법 방어력
            } },
        } };

        // ===== 위상 기본 효과 기본 공격력 % (0.01% 단위, 칸 번호 = 위상, 0번 칸 = 위상 없음) =====
        constexpr std::array<std::array<int, PHASE_TABLE_SIZE>, GROUP_COUNT> PHASE_BASE_ATTACK_UNITS{ {
            { 0, 0, 23, 47, 70, 93, 116, 140, 163, 186, 209, 233 },  // 보구 (위상당 약 0.2326%)
            { 0, 0, 8, 16, 23, 31, 39, 47, 54, 62, 70, 78 },         // 장신구 (보구 ÷ 3)
        } };

        // ===== 보석 (칸 번호 = 레벨, 0번 칸 = 보석 없음) =====
        constexpr std::array<double, GEM_TABLE_SIZE> GEM_DAMAGE_PERCENTS{ 0.0, 8.0, 12.0, 16.0, 20.0, 24.0, 28.0, 32.0, 36.0, 40.0, 44.0, 48.0, 50.0 };   // 피해량 % (레벨당 +4%p, 12레벨만 +2%p)
        constexpr std::array<double, GEM_TABLE_SIZE> GEM_BASE_ATTACK_PERCENTS{ 0.0, 0.0, 0.05, 0.1, 0.2, 0.3, 0.45, 0.6, 0.8, 1.0, 1.2, 1.4, 1.6 };     // 슬롯 공용 기본 공격력 % (1레벨은 줄 없음)
        // 아크 그리드 젬 효과 12레벨당 % (0.01% 단위 정수: 공격력 0.65% → 65, 툴팁 5,663건과 버림 값이 모두 같음)
        // 레벨당으로 나누면 공격력 0.05417 · 추가 피해 0.08083 · 보스 피해 0.10833 · 낙인력 0.16667 · 아군 공격 강화 0.13 · 아군 피해 강화 0.0525
        constexpr std::array<int, ARK_GEM_EFFECT_COUNT> ARK_GEM_UNITS{ 65, 97, 130, 200, 156, 63 };   // ARK_GEM_EFFECT_NAMES 순서
        constexpr int ARK_GEM_UNIT_LEVELS{ 12 };   // 위 수치가 오르는 레벨 수 (정수 나눗셈이라 소수 오차 없이 버림)
        constexpr std::array<double, GEM_TABLE_SIZE> GEM_HASTE_PERCENTS{ 0.0, 6.0, 8.0, 10.0, 12.0, 14.0, 16.0, 18.0, 20.0, 22.0, 24.0, 26.0, 27.0 };     // 재사용 대기시간 감소 % (레벨당 +2%p, 12레벨만 +1%p)

        // ===== 슬롯 재련 공격 증폭력 [묶음][단계] (장비 등급과 무관, 1,200명 무기고 툴팁, 0번 칸 = 재련 안 함) =====
        constexpr std::array<std::array<double, REFINE_TABLE_SIZE>, REFINE_GROUP_COUNT> ATTACK_AMPLIFIES{ {
            { 0.0,   // 무기 · 완갑 0단계
              70.0, 141.0, 214.0, 288.0, 364.0, 442.0, 521.0, 601.0, 683.0, 767.0,                 // 1 ~ 10단계
              852.0, 939.0, 1028.0, 1118.0, 1211.0, 1328.0, 1449.0, 1573.0, 1700.0, 1830.0,        // 11 ~ 20단계
              1990.0, 2155.0, 2324.0, 2499.0, 2679.0 },                                            // 21 ~ 25단계
            { 0.0,   // 투구 · 견갑 · 상의 · 하의 · 장갑 · 허리띠 0단계
              22.0, 45.0, 69.0, 94.0, 120.0, 146.0, 173.0, 200.0, 227.0, 255.0,                    // 1 ~ 10단계
              283.0, 312.0, 342.0, 373.0, 405.0, 443.0, 483.0, 524.0, 566.0, 609.0,                // 11 ~ 20단계
              662.0, 717.0, 774.0, 832.0, 892.0 },                                                 // 21 ~ 25단계
        } };

        // ===== 연마 번뜩임 값 [묶음][줄 위치][종류] (그 줄에 나올 수 없는 종류는 NO_FLASH_VALUE) =====
        // 종류 순서 = 무기 공격력 % · 기본 공격력 · 힘민지 · 최대 마나 · 최대 생명력 · 무력화 피해 % · 특수 효과
        constexpr std::array<std::array<std::array<double, POLISH_KIND_COUNT>, POLISH_LINE_KIND_COUNT>, POLISH_GROUP_COUNT> POLISH_FLASH_VALUES{ {
            { {   // 무기 · 완갑 · 성물 · 인장
                { 0.90, 1800.0, 11700.0, 36.0, 1500.0, 0.50, NO_FLASH_VALUE },   // 1 · 2 · 4번째 줄 (특수 효과 없음)
                { 1.20, 1800.0, NO_FLASH_VALUE, 72.0, 3000.0, 1.00, 45.0 },     // 3 · 5번째 줄 (힘민지 없음)
            } },
            { {   // 방어구 · 장신구 · 팔찌
                { 0.30, 600.0, 3900.0, 12.0, 500.0, 0.17, NO_FLASH_VALUE },     // 1 · 2 · 4번째 줄
                { 0.40, 600.0, NO_FLASH_VALUE, 24.0, 1000.0, 0.33, 15.0 },      // 3 · 5번째 줄
            } },
        } };

        // ===== 연마 줄 공식 확률 (2026-12-23 확률 정보, 계산에 들어가는 종류만) =====
        constexpr double FLASH_CHANCE{ 0.05 };        // 번뜩임(최고 수치)이 될 확률
        constexpr int POLISH_VALUE_STEPS{ 5 };        // 하급 ~ 상급 구간을 나누는 수 (경계값 6개가 같은 확률)
        constexpr double PERCENT_VALUE_UNIT{ 100.0 };   // % 수치는 소수 셋째 자리에서 버림 (0.01 단위)
        constexpr double PLAIN_VALUE_UNIT{ 1.0 };     // 그 밖의 수치는 소수 첫째 자리에서 버림 (1 단위)
        constexpr double TRUNCATE_MARGIN{ 1e-6 };     // 버릴 때 실수 오차를 막는 여유

        struct PolishRoll   // 연마 종류 하나의 등장 확률과 수치 범위
        {
            double m_chance{};   // 등장 확률 (0이면 그 줄에 안 나옴)
            double m_low{};      // 하급 수치
            double m_high{};     // 상급 수치
        };

        struct PolishRollLine   // 줄 위치 하나의 계산되는 종류들
        {
            PolishRoll m_weaponPercent;   // 무기 공격력 %
            PolishRoll m_baseAttack;      // 기본 공격력
            PolishRoll m_mainStat;        // 힘 · 민첩 · 지능
            PolishRoll m_special;         // 특수 효과
        };

        constexpr std::array<std::array<PolishRollLine, POLISH_LINE_KIND_COUNT>, POLISH_GROUP_COUNT> POLISH_ROLLS{ {   // [묶음][줄 위치]
            { {   // 무기 · 완갑 · 성물 · 인장
                { { 0.05, 0.30, 0.60 }, { 0.08, 600.0, 1200.0 }, { 0.12, 3900.0, 7800.0 }, {} },   // 1 · 2 · 4번째 줄
                { { 0.08, 0.40, 0.80 }, { 0.12, 600.0, 1200.0 }, {}, { 0.05, 15.0, 30.0 } },       // 3 · 5번째 줄
            } },
            { {   // 방어구 · 장신구 · 팔찌
                { { 0.05, 0.10, 0.20 }, { 0.08, 200.0, 400.0 }, { 0.12, 1300.0, 2600.0 }, {} },    // 1 · 2 · 4번째 줄
                { { 0.08, 0.13, 0.26 }, { 0.12, 200.0, 400.0 }, {}, { 0.05, 5.0, 10.0 } },         // 3 · 5번째 줄
            } },
        } };

        // ===== 이름 =====
        constexpr std::array<std::string_view, ENCHANT_KIND_COUNT> ENCHANT_KIND_NAMES{   // 마력 주입 종류 화면 이름 (EnchantKind 순서)
            "스킬 위력", "스킬 피해", "기본 공격력", "힘 / 민첩 / 지능", "최대 마나", "물리 방어력", "마법 방어력", "스킬 위력 지원", "스킬 피해 지원" };
        constexpr std::array<std::string_view, ENCHANT_GRADE_COUNT> ENCHANT_GRADE_NAMES{ "최하급", "하급", "중급", "상급", "최상급" };   // 등급 화면 이름 (EnchantGrade 순서)
        constexpr std::array<std::string_view, POLISH_KIND_COUNT> POLISH_KIND_NAMES{      // 연마 종류 화면 이름 (PolishKind 순서)
            "무기 공격력", "기본 공격력", "힘 · 민첩 · 지능", "최대 마나", "최대 생명력", "무력화 피해", "특수 효과" };
        constexpr std::array<std::string_view, 4> STAT_TYPES{ "치명", "특화", "신속", "기량" };   // 2부 능력치 선택지 (V11 Stats: 제압 · 인내 · 숙련 삭제, 기량 추가)

        // 부위 Type 글자
        constexpr std::array<std::string_view, 2> RELIC_TYPES{ "인장", "성물" };                        // 보구 부위
        constexpr std::array<std::string_view, 4> ACCESSORY_TYPES{ "목걸이", "귀걸이", "반지", "팔찌" };   // 장신구 부위
        constexpr std::array<std::string_view, 4> POLISH_WEAPON_TYPES{ "무기", "완갑", "성물", "인장" };   // 연마 무기 묶음 부위
        constexpr std::array<std::string_view, 2> REFINE_WEAPON_TYPES{ "무기", "완갑" };               // 슬롯 재련 무기 묶음 부위
        constexpr std::array<std::string_view, 7> REFINE_ARMOR_TYPES{ "투구", "견갑", "어깨", "상의", "하의", "장갑", "허리띠" };   // 슬롯 재련 방어구 묶음 부위 ("어깨" = 예전 API의 견갑 이름)

        // 효과 이름 속 글자
        constexpr std::string_view SUPPORT_TEXT{ "지원" };            // 서포터 옵션 표시 ("스킬 위력 지원")
        constexpr std::string_view SKILL_POWER_TEXT{ "스킬 위력" };    // 스킬 위력
        constexpr std::string_view SKILL_DAMAGE_TEXT{ "스킬 피해" };   // 스킬 피해
        constexpr std::string_view BASE_ATTACK_TEXT{ "기본 공격력" };  // 기본 공격력
        constexpr std::string_view WEAPON_ATTACK_TEXT{ "무기 공격력" };   // 무기 공격력
        constexpr std::array<std::string_view, 3> MAIN_STAT_TEXTS{ "힘", "민첩", "지능" };   // 주스탯 글자
        constexpr std::string_view MAX_MANA_TEXT{ "최대 마나" };       // 최대 마나
        constexpr std::string_view MAX_HEALTH_TEXT{ "최대 생명력" };   // 최대 생명력
        constexpr std::string_view STAGGER_TEXT{ "무력화" };           // 무력화 피해
        constexpr std::string_view PHYSICAL_DEFENSE_TEXT{ "물리 방어력" };   // 물리 방어력
        constexpr std::string_view MAGIC_DEFENSE_TEXT{ "마법 방어력" };      // 마법 방어력
        constexpr std::array<std::string_view, 2> SECOND_SPECIAL_TEXTS{ "숙련도", "성흔" };   // 극대화 · 가호와 따로 곱하는 특수 효과 이름
        constexpr std::array<std::string_view, 2> DEALER_SPECIAL_TEXTS{ "극대화", "숙련도" };   // 딜러 연마 특수 효과
        constexpr std::array<std::string_view, 2> SUPPORTER_SPECIAL_TEXTS{ "가호", "성흔" };    // 서포터 연마 특수 효과

        // 글자에 후보 중 하나라도 들어 있는지
        template <std::size_t Count>
        [[nodiscard]] bool ContainsAny(std::string_view text, const std::array<std::string_view, Count>& candidates) noexcept
        {
            return std::ranges::any_of(candidates, [text](std::string_view candidate) { return text.contains(candidate); });  // 하나라도 들어 있으면 참
        }

        // 위상 → 표 칸 번호 (범위 밖이면 nullopt)
        [[nodiscard]] std::optional<std::size_t> ToPhaseIndex(int phase) noexcept
        {
            if (phase < MIN_PHASE || phase > MAX_PHASE) return std::nullopt;  // 범위 밖 위상은 값 없음
            return static_cast<std::size_t>(phase);  // 위상 = 칸 번호
        }

        // 보석 레벨 → 표 칸 번호 (범위 밖이면 nullopt)
        [[nodiscard]] std::optional<std::size_t> ToGemIndex(int level) noexcept
        {
            if (level < MIN_GEM_LEVEL || level > MAX_GEM_LEVEL) return std::nullopt;  // 범위 밖 레벨은 값 없음
            return static_cast<std::size_t>(level);  // 레벨 = 칸 번호
        }

        // 마력 주입 종류 → 수치 표 줄 번호 (지원 옵션은 원래 옵션 줄)
        [[nodiscard]] std::size_t GetValueRow(EnchantKind kind) noexcept
        {
            if (kind == EnchantKind::KIND_SKILL_POWER_SUPPORT) return static_cast<std::size_t>(EnchantKind::KIND_SKILL_POWER);    // 스킬 위력 지원 = 스킬 위력 수치
            if (kind == EnchantKind::KIND_SKILL_DAMAGE_SUPPORT) return static_cast<std::size_t>(EnchantKind::KIND_SKILL_DAMAGE);  // 스킬 피해 지원 = 스킬 피해 수치
            return static_cast<std::size_t>(kind);  // 나머지는 종류 번호 = 줄 번호
        }
    }

    std::optional<EnchantGroup> FindEnchantGroup(std::string_view type) noexcept  // 장비 Type → 마력 주입 묶음
    {
        if (std::ranges::find(RELIC_TYPES, type) != RELIC_TYPES.end()) return EnchantGroup::GROUP_RELIC;              // 인장 · 성물 = 보구
        if (std::ranges::find(ACCESSORY_TYPES, type) != ACCESSORY_TYPES.end()) return EnchantGroup::GROUP_ACCESSORY;  // 목걸이 · 귀걸이 · 반지 · 팔찌 = 장신구
        return std::nullopt;  // 마력 주입 부위가 아님
    }

    PolishGroup GetPolishGroup(std::string_view type) noexcept  // 장비 Type → 연마 수치 묶음
    {
        return std::ranges::find(POLISH_WEAPON_TYPES, type) != POLISH_WEAPON_TYPES.end() ? PolishGroup::GROUP_WEAPON : PolishGroup::GROUP_ARMOR;  // 무기류면 무기 묶음, 아니면 방어구 묶음
    }

    std::optional<std::size_t> FindGearGrade(std::string_view gradeName, double basePercent, int elaStage) noexcept  // 등급 이름 · % → 목표 등급 칸 번호
    {
        std::optional<std::size_t> found;  // 찾은 칸 번호
        for (std::size_t index{}; index < GEAR_GRADE_OPTIONS.size(); ++index)  // 낮은 칸부터
        {
            const GearGradeOption& option{ GEAR_GRADE_OPTIONS[index] };  // 이번 칸
            const bool isSameEla{ static_cast<int>(option.m_elaStage) == elaStage };  // 엘라 단계가 같은지 (에스더가 아니면 둘 다 0)
            if (option.m_gradeName == gradeName && isSameEla && option.m_basePercent <= basePercent) found = index;  // 같은 등급에서 %를 넘지 않는 가장 높은 칸
        }
        return found;  // 칸 번호 (모르는 등급이면 없음)
    }

    bool IsGearGradeAllowed(std::string_view type, std::size_t gradeIndex) noexcept  // 부위가 고를 수 있는 등급 칸인지
    {
        if (gradeIndex >= GEAR_GRADE_OPTIONS.size()) return false;  // 범위 밖 번호 (경계 검사)
        return GEAR_GRADE_OPTIONS[gradeIndex].m_elaStage == 0 || type == WEAPON_TYPE;  // 에스더는 무기만, 나머지 등급은 모든 부위
    }

    std::optional<RefineGroup> FindRefineGroup(std::string_view type) noexcept  // 장비 Type → 슬롯 재련 묶음
    {
        if (std::ranges::find(REFINE_WEAPON_TYPES, type) != REFINE_WEAPON_TYPES.end()) return RefineGroup::GROUP_WEAPON;  // 무기 · 완갑
        if (std::ranges::find(REFINE_ARMOR_TYPES, type) != REFINE_ARMOR_TYPES.end()) return RefineGroup::GROUP_ARMOR;     // 방어구 5부위 · 허리띠
        return std::nullopt;  // 재련 부위가 아님
    }

    double GetAttackAmplify(RefineGroup group, int stage) noexcept  // 재련 단계의 공격 증폭력
    {
        const std::size_t groupIndex{ static_cast<std::size_t>(group) };  // 묶음 번호
        if (groupIndex >= REFINE_GROUP_COUNT || stage < MIN_REFINE_STAGE || stage > MAX_REFINE_STAGE) return 0.0;  // 범위 밖이면 0 (경계 검사)
        return ATTACK_AMPLIFIES[groupIndex][static_cast<std::size_t>(stage)];  // 단계 = 칸 번호
    }

    std::optional<EnchantKind> ParseEnchantKind(std::string_view name) noexcept  // 툴팁 효과 이름 → 마력 주입 종류
    {
        const bool isSupport{ name.contains(SUPPORT_TEXT) };  // 서포터 지원 옵션인지
        if (name.contains(SKILL_POWER_TEXT)) return isSupport ? EnchantKind::KIND_SKILL_POWER_SUPPORT : EnchantKind::KIND_SKILL_POWER;     // 스킬 위력 (지원)
        if (name.contains(SKILL_DAMAGE_TEXT)) return isSupport ? EnchantKind::KIND_SKILL_DAMAGE_SUPPORT : EnchantKind::KIND_SKILL_DAMAGE;  // 스킬 피해 (지원)
        if (name.contains(BASE_ATTACK_TEXT)) return EnchantKind::KIND_BASE_ATTACK;          // 기본 공격력
        if (name.contains(MAX_MANA_TEXT)) return EnchantKind::KIND_MAX_MANA;                // 최대 마나
        if (name.contains(PHYSICAL_DEFENSE_TEXT)) return EnchantKind::KIND_PHYSICAL_DEFENSE;   // 물리 방어력
        if (name.contains(MAGIC_DEFENSE_TEXT)) return EnchantKind::KIND_MAGIC_DEFENSE;      // 마법 방어력
        if (ContainsAny(name, MAIN_STAT_TEXTS)) return EnchantKind::KIND_MAIN_STAT;         // "힘 / 민첩 / 지능"
        return std::nullopt;  // 모르는 옵션
    }

    std::string_view GetEnchantKindName(EnchantKind kind) noexcept  // 마력 주입 종류 → 화면 이름
    {
        const std::size_t index{ static_cast<std::size_t>(kind) };  // 종류 번호
        return index < ENCHANT_KIND_NAMES.size() ? ENCHANT_KIND_NAMES[index] : std::string_view{};  // 범위 안이면 이름, 아니면 빈 글자
    }

    std::optional<EnchantGrade> ParseEnchantGrade(std::string_view name) noexcept  // 등급 이름 → 등급
    {
        const auto found{ std::ranges::find(ENCHANT_GRADE_NAMES, name) };  // 이름이 같은 등급 검색
        if (found == ENCHANT_GRADE_NAMES.end()) return std::nullopt;  // 없으면 값 없음
        return static_cast<EnchantGrade>(std::distance(ENCHANT_GRADE_NAMES.begin(), found));  // 찾은 위치 = 등급 번호
    }

    std::string_view GetEnchantGradeName(EnchantGrade grade) noexcept  // 등급 → 화면 이름
    {
        const std::size_t index{ static_cast<std::size_t>(grade) };  // 등급 번호
        return index < ENCHANT_GRADE_NAMES.size() ? ENCHANT_GRADE_NAMES[index] : std::string_view{};  // 범위 안이면 이름, 아니면 빈 글자
    }

    bool IsEnchantPercentKind(EnchantKind kind) noexcept  // 퍼센트 옵션인지
    {
        const std::size_t row{ GetValueRow(kind) };  // 수치 표 줄 번호
        return row == static_cast<std::size_t>(EnchantKind::KIND_SKILL_POWER) || row == static_cast<std::size_t>(EnchantKind::KIND_SKILL_DAMAGE);  // 스킬 위력 · 스킬 피해 줄이면 %
    }

    bool IsEnchantDamageKind(EnchantKind kind) noexcept  // 딜러 피해 배율에 넣는 종류인지
    {
        return kind == EnchantKind::KIND_SKILL_POWER || kind == EnchantKind::KIND_SKILL_DAMAGE  // 스킬 위력 · 스킬 피해
            || kind == EnchantKind::KIND_BASE_ATTACK || kind == EnchantKind::KIND_MAIN_STAT;     // 기본 공격력 · 힘민지
    }

    bool IsEnchantSupporterKind(EnchantKind kind) noexcept  // 서포터 배율에 넣는 종류인지
    {
        return kind == EnchantKind::KIND_SKILL_POWER_SUPPORT || kind == EnchantKind::KIND_SKILL_DAMAGE_SUPPORT  // 스킬 위력 지원 · 스킬 피해 지원
            || kind == EnchantKind::KIND_BASE_ATTACK || kind == EnchantKind::KIND_MAIN_STAT;                     // 기본 공격력 · 힘민지
    }

    std::optional<double> GetEnchantValue(EnchantGroup group, EnchantKind kind, EnchantGrade grade, int phase) noexcept  // 옵션 수치
    {
        const std::size_t groupIndex{ static_cast<std::size_t>(group) };  // 묶음 번호
        const std::size_t gradeIndex{ static_cast<std::size_t>(grade) };  // 등급 번호
        const std::size_t row{ GetValueRow(kind) };  // 수치 표 줄 번호
        if (groupIndex >= GROUP_COUNT || gradeIndex >= ENCHANT_GRADE_COUNT || row >= VALUE_ROW_COUNT || !ToPhaseIndex(phase).has_value()) return std::nullopt;  // 범위 밖이면 값 없음 (경계 검사)

        const int firstUnits{ FIRST_PHASE_UNITS[groupIndex][row][gradeIndex] };  // 1위상 값 (표 단위)
        const int scaledUnits{ firstUnits * (PHASE_RATE_BASE + PHASE_RATE_STEP * (phase - MIN_PHASE)) / PHASE_RATE_BASE };  // 위상 배율을 곱하고 정수 나눗셈으로 버림 (양수라 버림 = 내림)
        return IsEnchantPercentKind(kind) ? static_cast<double>(scaledUnits) / PERCENT_UNIT : static_cast<double>(scaledUnits);  // % 옵션은 0.01% 단위를 %로, 정수 옵션은 그대로
    }

    std::optional<EnchantGrade> FindEnchantGrade(EnchantGroup group, EnchantKind kind, int phase, double value) noexcept  // 툴팁 수치로 등급 찾기
    {
        const double tolerance{ IsEnchantPercentKind(kind) ? PERCENT_TOLERANCE : INTEGER_TOLERANCE };  // 비교 오차
        for (std::size_t index{}; index < ENCHANT_GRADE_COUNT; ++index)  // 등급마다
        {
            const EnchantGrade grade{ static_cast<EnchantGrade>(index) };  // 등급
            const std::optional<double> expected{ GetEnchantValue(group, kind, grade, phase) };  // 그 위상의 표 값
            if (expected.has_value() && std::abs(*expected - value) < tolerance) return grade;  // 같으면 이 등급
        }
        return std::nullopt;  // 맞는 등급이 없음 (표에 없는 수치)
    }

    double GetPhaseEffectRate(int phase) noexcept  // 마력 효과 배율 (1위상 대비)
    {
        const int clamped{ std::clamp(phase, MIN_PHASE, MAX_PHASE) };  // 위상 범위로 맞춤
        return static_cast<double>(PHASE_RATE_BASE + PHASE_RATE_STEP * (clamped - MIN_PHASE)) / RATE_UNIT;  // 1 + 0.15 × (위상 − 1)
    }

    double GetPhaseBaseAttackPercent(EnchantGroup group, int phase) noexcept  // 위상 기본 효과 기본 공격력 %
    {
        const std::size_t groupIndex{ static_cast<std::size_t>(group) };  // 묶음 번호
        const std::optional<std::size_t> phaseIndex{ ToPhaseIndex(phase) };  // 위상 칸 번호
        if (groupIndex >= GROUP_COUNT || !phaseIndex.has_value()) return 0.0;  // 범위 밖이면 0 (경계 검사)
        return static_cast<double>(PHASE_BASE_ATTACK_UNITS[groupIndex][*phaseIndex]) / PERCENT_UNIT;  // 0.01% 단위를 %로
    }

    double GetGemDamagePercent(int level) noexcept  // 보석 피해량 %
    {
        const std::optional<std::size_t> index{ ToGemIndex(level) };  // 레벨 칸 번호
        return index.has_value() ? GEM_DAMAGE_PERCENTS[*index] : 0.0;  // 범위 안이면 표 값, 아니면 0
    }

    double GetGemHastePercent(int level) noexcept  // 보석 재사용 대기시간 감소 %
    {
        const std::optional<std::size_t> index{ ToGemIndex(level) };  // 레벨 칸 번호
        return index.has_value() ? GEM_HASTE_PERCENTS[*index] : 0.0;  // 범위 안이면 표 값, 아니면 0
    }

    double GetGemBaseAttackPercent(int level) noexcept  // 보석 기본 공격력 %
    {
        const std::optional<std::size_t> index{ ToGemIndex(level) };  // 레벨 칸 번호
        return index.has_value() ? GEM_BASE_ATTACK_PERCENTS[*index] : 0.0;  // 범위 안이면 표 값, 아니면 0
    }

    double GetArkGemPercent(std::size_t effectIndex, int level) noexcept  // 젬 효과 레벨 합 → 툴팁 %
    {
        if (effectIndex >= ARK_GEM_UNITS.size() || level <= MIN_ARK_GEM_LEVEL) return 0.0;  // 모르는 효과 · 레벨 없음은 0
        const int units{ std::min(level, MAX_ARK_GEM_LEVEL) * ARK_GEM_UNITS[effectIndex] / ARK_GEM_UNIT_LEVELS };  // 0.01% 단위 (정수 나눗셈 = 버림)
        return static_cast<double>(units) / PERCENT_UNIT;  // % 값
    }

    std::optional<PolishKind> ParsePolishKind(std::string_view name, bool isPercent) noexcept  // 툴팁 효과 이름 → 연마 종류
    {
        if (name.contains(WEAPON_ATTACK_TEXT)) return isPercent ? std::optional<PolishKind>{ PolishKind::KIND_WEAPON_ATTACK_PERCENT } : std::nullopt;  // 무기 공격력은 %만 (정수면 모르는 효과)
        if (name.contains(BASE_ATTACK_TEXT)) return isPercent ? std::nullopt : std::optional<PolishKind>{ PolishKind::KIND_BASE_ATTACK };            // 기본 공격력은 정수만 (%면 모르는 효과)
        if (name.contains(MAX_MANA_TEXT)) return PolishKind::KIND_MAX_MANA;        // 최대 마나
        if (name.contains(MAX_HEALTH_TEXT)) return PolishKind::KIND_MAX_HEALTH;    // 최대 생명력
        if (name.contains(STAGGER_TEXT)) return PolishKind::KIND_STAGGER;          // 무력화 피해
        if (ContainsAny(name, DEALER_SPECIAL_TEXTS) || ContainsAny(name, SUPPORTER_SPECIAL_TEXTS)) return PolishKind::KIND_SPECIAL;   // 극대화 · 숙련도 · 가호 · 성흔
        if (ContainsAny(name, MAIN_STAT_TEXTS)) return PolishKind::KIND_MAIN_STAT; // 힘 · 민첩 · 지능
        return std::nullopt;  // 모르는 효과
    }

    std::string_view GetPolishKindName(PolishKind kind) noexcept  // 연마 종류 → 화면 이름
    {
        const std::size_t index{ static_cast<std::size_t>(kind) };  // 종류 번호
        return index < POLISH_KIND_NAMES.size() ? POLISH_KIND_NAMES[index] : std::string_view{};  // 범위 안이면 이름, 아니면 빈 글자
    }

    bool IsPolishPercentKind(PolishKind kind) noexcept  // 퍼센트 효과인지
    {
        return kind == PolishKind::KIND_WEAPON_ATTACK_PERCENT || kind == PolishKind::KIND_STAGGER;  // 무기 공격력 · 무력화 피해
    }

    bool IsPolishDamageKind(PolishKind kind) noexcept  // 배율에 넣는 종류인지
    {
        return kind == PolishKind::KIND_WEAPON_ATTACK_PERCENT || kind == PolishKind::KIND_BASE_ATTACK  // 무기 공격력 % · 기본 공격력
            || kind == PolishKind::KIND_MAIN_STAT || kind == PolishKind::KIND_SPECIAL;                 // 힘민지 · 특수 효과
    }

    bool IsPolishSpecialForRole(std::string_view name, bool isSupporter) noexcept  // 특수 효과 이름이 역할에 맞는지
    {
        return !ContainsAny(name, isSupporter ? DEALER_SPECIAL_TEXTS : SUPPORTER_SPECIAL_TEXTS);  // 다른 역할의 이름이 없으면 맞음 ("특수 효과"도 맞음)
    }

    bool IsPolishSecondSpecial(std::string_view name) noexcept  // 숙련도 · 성흔인지
    {
        return ContainsAny(name, SECOND_SPECIAL_TEXTS);  // 따로 곱하는 특수 효과 이름
    }

    bool HasPolishLines(std::string_view gradeName) noexcept  // 연마 효과 줄이 열리는 등급인지
    {
        return gradeName == ANCIENT_GRADE_NAME || gradeName == ESTHER_GRADE_NAME;  // 고대 · 에스더만
    }

    PolishAverage GetPolishAverage(PolishGroup group, bool isSpecialLine) noexcept  // 새 줄의 공식 확률 평균
    {
        const std::size_t groupIndex{ static_cast<std::size_t>(group) };  // 묶음 번호
        if (groupIndex >= POLISH_GROUP_COUNT) return {};  // 범위 밖이면 0 (경계 검사)
        const std::size_t lineIndex{ isSpecialLine ? POLISH_SPECIAL_LINE : POLISH_NORMAL_LINE };  // 줄 위치 번호
        const PolishRollLine& rolls{ POLISH_ROLLS[groupIndex][lineIndex] };  // 등장 확률 · 수치 범위
        const auto average{ [groupIndex, lineIndex](const PolishRoll& roll, PolishKind kind) noexcept  // 종류 하나의 평균
        {
            if (roll.m_chance <= 0.0) return 0.0;  // 그 줄에 안 나오는 종류
            const double unit{ IsPolishPercentKind(kind) ? PERCENT_VALUE_UNIT : PLAIN_VALUE_UNIT };  // 버림 단위
            double sum{};  // 경계값 합
            for (int step{}; step <= POLISH_VALUE_STEPS; ++step)  // 하급부터 상급까지 경계값마다
            {
                sum += std::floor((roll.m_low + (roll.m_high - roll.m_low) * step / POLISH_VALUE_STEPS) * unit + TRUNCATE_MARGIN) / unit;  // 버림한 수치
            }
            const double flash{ POLISH_FLASH_VALUES[groupIndex][lineIndex][static_cast<std::size_t>(kind)] };  // 번뜩임 수치
            return roll.m_chance * ((1.0 - FLASH_CHANCE) * sum / (POLISH_VALUE_STEPS + 1) + FLASH_CHANCE * flash);  // 등장 확률 × 평균 수치
        } };
        return PolishAverage{ average(rolls.m_weaponPercent, PolishKind::KIND_WEAPON_ATTACK_PERCENT), average(rolls.m_baseAttack, PolishKind::KIND_BASE_ATTACK),  // 무기 공격력 % · 기본 공격력
            average(rolls.m_mainStat, PolishKind::KIND_MAIN_STAT), average(rolls.m_special, PolishKind::KIND_SPECIAL) };  // 힘민지 · 특수 효과
    }

    std::string_view GetPolishSpecialName(std::string_view type, bool isSupporter) noexcept  // 부위 · 역할에 맞는 특수 효과 이름
    {
        const bool isSecond{ std::ranges::contains(ACCESSORY_TYPES, type) || std::ranges::contains(RELIC_TYPES, type) };  // 장신구 · 팔찌 · 보구인지
        return (isSupporter ? SUPPORTER_SPECIAL_TEXTS : DEALER_SPECIAL_TEXTS)[isSecond ? 1 : 0];  // 무기 · 방어구는 극대화/가호, 나머지는 숙련도/성흔
    }

    bool IsPolishSpecialLine(std::size_t lineIndex) noexcept  // 3 · 5번째 줄인지
    {
        return lineIndex == FIRST_SPECIAL_LINE_INDEX || lineIndex == SECOND_SPECIAL_LINE_INDEX;  // 0부터 센 2 · 4번
    }

    std::optional<double> GetPolishFlashValue(PolishGroup group, bool isSpecialLine, PolishKind kind) noexcept  // 연마 번뜩임 값
    {
        const std::size_t groupIndex{ static_cast<std::size_t>(group) };  // 묶음 번호
        const std::size_t kindIndex{ static_cast<std::size_t>(kind) };    // 종류 번호
        if (groupIndex >= POLISH_GROUP_COUNT || kindIndex >= POLISH_KIND_COUNT) return std::nullopt;  // 범위 밖이면 값 없음 (경계 검사)
        const double value{ POLISH_FLASH_VALUES[groupIndex][isSpecialLine ? POLISH_SPECIAL_LINE : POLISH_NORMAL_LINE][kindIndex] };  // 표 값
        if (value < 0.0) return std::nullopt;  // 그 줄에 나올 수 없는 종류
        return value;  // 번뜩임 값 반환
    }

    std::span<const std::string_view> GetStatTypes() noexcept  // 2부 능력치 선택지
    {
        return STAT_TYPES;  // 치명 · 특화 · 신속 · 기량
    }
}
