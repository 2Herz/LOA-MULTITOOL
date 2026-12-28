export module LostArkMultiTool.Models.CharacterArmory;  // 캐릭터 무기고 모델 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Models.CombatExtraState;  // 추가 장착 상태(ExtraState) 모듈 가져오기

export namespace LostArkMultiTool::Models  // 모델 네임스페이스 내보내기 시작
{
    // 전투력 시뮬레이터가 다루는 장비 부위 (표 행 순서 = 이 순서)
    enum class GearPart : std::size_t
    {
        PART_WEAPON,  // 무기 부위
        PART_HELMET,  // 투구 부위
        PART_SHOULDER,  // 어깨 부위
        PART_CHEST,  // 상의 부위
        PART_PANTS,  // 하의 부위
        PART_GLOVES,  // 장갑 부위
        PART_COUNT  // 부위 개수 (배열 크기 계산용 끝 표식)
    };

    inline constexpr std::size_t GEAR_PART_COUNT{ static_cast<std::size_t>(GearPart::PART_COUNT) };  // 부위 개수 상수 (열거형 끝 표식에서 계산)

    // 툴팁 효과 줄 하나 (2부 마력 주입 효과 · 연마 효과 줄: "스킬 피해 +0.37%" → 이름 "스킬 피해", 값 0.37, 퍼센트)
    struct GearEffectLine
    {
        std::string m_name;    // 효과 이름 (UTF-8, 태그 · 겹친 공백을 지운 글자)
        double m_value{};      // 수치 ("+0.37%" → 0.37, "+4250" → 4250)
        bool m_isPercent{};    // 수치 뒤에 '%'가 붙었는지

        [[nodiscard]] bool operator==(const GearEffectLine& other) const = default;  // 모든 멤버가 같으면 같은 줄 (기본 비교 연산)
    };

    // 프로필 능력치 하나 (API ArmoryProfile.Stats[]: "치명" · "특화" · "신속" · "기량" · "최대 생명력" · "공격력" …)
    struct CharacterStat
    {
        std::string m_type;    // 능력치 이름 (UTF-8, API Type 그대로 → 예전 응답의 "제압" · "인내" · "숙련"도 그대로 담기지만 2부 화면은 쓰지 않음)
        double m_value{};      // 능력치 값 (문자열 "1,475"도 숫자로 바꿔 담음)
    };

    // 장비 하나 (API ArmoryEquipment 한 항목 + 툴팁에서 뽑은 값)
    struct GearItem
    {
        std::string m_type;                 // "무기" · "투구" ... (UTF-8)
        std::string m_name;                 // "+18 운명의 업화 견갑"
        std::string m_grade;                // "유물" · "고대" · "에스더"
        int m_enhancement{};                // 일반 재련 단계 (이름 앞 +N)
        int m_advancedEnhancement{};        // 상급 재련 단계 ("[상급 재련] 31단계", 없으면 0)
        std::optional<int> m_quality;       // 품질 (툴팁 qualityValue, 없거나 -1이면 nullopt)
        double m_mainStat{};                // 기본 효과의 힘 · 민첩 · 지능 (없으면 0)
        double m_weaponAttack{};            // 기본 효과의 무기 공격력 (무기 · 2부 완갑 · 인장 · 성물, 없으면 0)
        int m_itemLevel{};                  // 툴팁 "아이템 레벨 1745" (없으면 0, 2부 이관 표의 기준)
        int m_tier{};                       // 툴팁 "아이템 티어 4" (장신구 · 팔찌 · 스톤, 없으면 0)
        int m_elaStage{};                   // 에스더 무기 "엘라 부여 3 단계" (없으면 0)
        int m_enchantLevel{};               // 마력 주입 위상 (2부 API EnchantLevel, 장신구 · 팔찌 · 인장 · 성물, 없으면 0)
        int m_polishStage{};                // 연마 단계 (툴팁 "[연마] N단계", 없으면 0)
        std::vector<GearEffectLine> m_enchantLines;   // 2부 마력 주입 효과 줄 (툴팁 "마력 주입 효과" 상자, 보통 3줄, 없으면 빈 목록)
        std::vector<GearEffectLine> m_polishLines;    // 2부 연마 효과 줄 (툴팁 "[연마] N단계" 상자 본문, T4 고대부터 열림, 없으면 빈 목록)
        double m_phaseBaseAttackPercent{};            // 2부 위상 기본 효과 "기본 공격력 +0.70%" → 0.70 (위상 1 · 없으면 0)
        double m_attackAmplify{};                     // 2부 슬롯 재련 효과 "공격 증폭력 +1830" → 1830 (없으면 0)
        double m_fixedDamage{};                       // 보주 효과 "각각 130,491,000의 고정 피해" → 130491000 (보주만, 없으면 0)
        int m_paradiseSeason{};                       // 보주 효과 "시즌5 달성 최대 낙원력" → 5 (보주만, 없으면 0)
        double m_paradisePower{};                     // 보주 효과 "시즌5 달성 최대 낙원력 : 218159" → 218159 (보주만, 없으면 0)
        double m_baseEffectPercent{};                 // 2부 추가 효과 "장비 기본 효과 +3.00%" → 3.00 (m_mainStat · m_weaponAttack은 이 %를 뺀 툴팁 숫자, 없으면 0)
    };

    // 캐릭터 무기고 (API /armories/characters/{이름} → 프로필 · 장비 · 스킬 보석 · 각인 · 아크 패시브 · 아크 그리드 등 통합 응답)
    struct CharacterArmory
    {
        std::string m_characterName;  // 캐릭터 이름
        std::string m_className;  // 직업 이름
        double m_itemAvgLevel{};                                     // "1,764.17" → 1764.17
        std::optional<double> m_combatPower;                         // API 전투력 (없으면 nullopt)
        std::array<std::optional<GearItem>, GEAR_PART_COUNT> m_gears; // 부위별 장비 (안 낀 부위는 nullopt)
        double m_totalMainStat{};                                    // 모든 장비(방어구 · 악세 등) 기본 효과 주스탯 합 (S0)
        std::vector<int> m_gemLevels;                                // 장착한 보석 레벨들
        double m_gemBaseAttackRate{};                                // 보석 기본 공격력 총합 ("기본 공격력 총합 : 6.60%" → 0.066, 없으면 0)
        std::vector<std::string> m_gemKinds;                         // 보석 종류 ("겁화" · "작열" ..., 모르면 빈 문자열, m_gemLevels와 같은 순서)
        std::vector<bool> m_gemBounds;                               // 보석 귀속 여부 (툴팁 "거래 불가" = 되팔 수 없음, m_gemLevels와 같은 순서)
        ExtraState m_extra;                                          // 악세서리 · 팔찌 · 스톤 · 각인서 · 아바타 · 아크 그리드 · 아크 패시브 · 완갑 (API 현재 값)
        std::array<std::optional<GearItem>, ACCESSORY_SLOT_COUNT> m_accessoryItems;   // 장신구 장비 정보 (등급 · 품질 · 티어, 슬롯 순서 = m_extra.m_accessories)
        std::optional<GearItem> m_braceletItem;                      // 팔찌 장비 정보 (등급 · 티어, 없으면 nullopt)
        std::optional<GearItem> m_stoneItem;                         // 어빌리티 스톤 장비 정보 (등급 · 티어, 없으면 nullopt)
        std::optional<GearItem> m_vambraceItem;                      // 완갑 장비 정보 (2부: 슬롯 재련 · 연마 · 무기 공격력, 없으면 nullopt)
        std::optional<GearItem> m_beltItem;                          // 허리띠 장비 정보 (2부 V11 신규 부위, 없으면 nullopt)
        std::optional<GearItem> m_sigilItem;                         // 인장 장비 정보 (2부 V11 신규 부위 · 보구, 없으면 nullopt)
        std::optional<GearItem> m_orbItem;                           // 보주 장비 정보 (고정 피해 · 시즌 최대 낙원력, 없으면 nullopt)
        std::optional<GearItem> m_relicItem;                         // 성물 장비 정보 (2부 V11 신규 부위 · 보구 "Holy Relic", 없으면 nullopt)
        std::vector<CharacterStat> m_stats;                          // 프로필 능력치 (응답 순서 그대로, 없으면 빈 목록)
    };

    // API 장비 Type 글자("무기" · "투구" ...) → 부위 (전투력 시뮬레이터 대상이 아니면 nullopt)
    [[nodiscard]] std::optional<GearPart> FindGearPart(std::string_view type) noexcept;

    // 프로필 능력치 값 찾기 ("기량" → 71, 없으면 nullopt)
    [[nodiscard]] std::optional<double> FindCharacterStat(const CharacterArmory& armory, std::string_view type) noexcept;

    // 부위 → API Type 글자 (저장 파일 키로도 사용)
    [[nodiscard]] std::string_view GetGearPartType(GearPart part);

    // 부위 → 계수 표 분류 키의 부위 이름 ("투구" → "머리")
    [[nodiscard]] std::string_view GetGearTableSuffix(GearPart part);

    // 부위 ↔ 배열 번호 (범위를 벗어나면 std::out_of_range → 경계 검사)
    [[nodiscard]] std::size_t ToGearIndex(GearPart part);
    [[nodiscard]] GearPart ToGearPart(std::size_t index);
}
