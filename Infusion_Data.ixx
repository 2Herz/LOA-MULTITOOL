export module LostArkMultiTool.Models.InfusionData;  // 마력 주입 확률 · 경험치 · 비용 데이터 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Models.CombatPhaseData;  // 옵션 종류 · 등급 · 묶음 · 위상 범위 (전투력 시뮬레이터와 같은 표를 다시 씀)

// 마력 주입 계산기가 쓰는 확정 수치 (12/23 확률 공개 페이지 · 정재 캡처)
// 출처: Verify/patch/2026-12-23/2부_가이드_정리.md 4-2 (확률표 · 1회 비용 · 위상 경험치 · 즉시 상승 · 월간 패키지),
//       스킬위력_최상급3줄_기댓값.md (주입 3줄 독립 · 변성 최대 3회 · 같은 결과 가능 규칙)
// 옵션 수치 · 위상 기본 효과는 CombatPhaseData(GetEnchantValue · GetPhaseBaseAttackPercent)에 있으니 여기에는 두지 않음
export namespace LostArkMultiTool::Models::InfusionData  // 마력 주입 데이터 네임스페이스 내보내기 시작
{
    // ===== 규칙 =====
    inline constexpr int LINE_COUNT{ 3 };                 // 주입 1회에 새로 정해지는 줄 수 (저장하면 이전 3줄은 사라짐)
    inline constexpr int MAX_TRANSMUTE_COUNT{ 3 };        // 주입 1회 뒤 쓸 수 있는 변성 최대 횟수 (종류 또는 등급 하나 재굴림)
    inline constexpr int PROBABILITY_SCALE{ 10'000 };     // 확률 표 단위 (만분율: 4.5% → 450)
    inline constexpr std::size_t OPTION_KIND_COUNT{ 7 };  // 주입 확률표 종류 수 (스킬 위력 ~ 마법 방어력, 지원 옵션은 같은 칸)

    // ===== 1회 비용 =====
    inline constexpr int CORE_PER_INFUSION{ 10 };         // 주입 1회 마력핵 개수 (보구 · 장신구 같음, 같은 종류 마력핵)
    inline constexpr int CONTROLLER_PER_TRANSMUTE{ 1 };   // 변성 1회 마력 제어기 개수 (같은 종류 제어기, 골드 없음)

    // ===== 월간 패키지 (마력 제어기는 거래 불가 → 패키지로만 구함) =====
    inline constexpr int PACKAGE_CONTROLLER_COUNT{ 10 };  // 패키지 1개에 든 마력 제어기
    inline constexpr int PACKAGE_CORE_COUNT{ 300 };       // 패키지 1개에 든 마력핵
    inline constexpr int PACKAGE_MONTHLY_LIMIT{ 3 };      // 원정대당 월 구매 한도 (매월 1일 00시 초기화)
    inline constexpr int MONTHLY_CONTROLLER_LIMIT{ PACKAGE_CONTROLLER_COUNT * PACKAGE_MONTHLY_LIMIT };  // 종류별 월 최대 제어기 (30개)
    inline constexpr int MONTHS_PER_YEAR{ 12 };           // 개월 → 년 환산

    // ===== 거래소 (귀속재료 계산기가 이미 받는 시세를 빌려 씀) =====
    inline constexpr int ACCESSORY_CORE_ITEM_ID{ 66420001 };              // 장신구 마력핵 아이템 번호 (희귀 · 묶음 1)
    inline constexpr int RELIC_CORE_ITEM_ID{ 66420003 };                  // 보구 마력핵 아이템 번호 (희귀 · 묶음 1)
    inline constexpr std::string_view ACCESSORY_CORE_KEY{ "AccCore" };    // 장신구 마력핵 시세 키 (APPConstants::MAT_KEYS와 같은 저장 키)
    inline constexpr std::string_view RELIC_CORE_KEY{ "RelicCore" };      // 보구 마력핵 시세 키 (APPConstants::MAT_KEYS와 같은 저장 키)

    // 위상 구간 하나 (지금 위상 → 다음 위상)
    struct PhaseStep
    {
        int m_requiredExp{};       // 다음 위상까지 필요한 경험치
        int m_infusionChance{};    // 주입 1회 즉시 상승 확률 (만분율)
        int m_infusionExp{};       // 주입 1회 경험치
        int m_transmuteChance{};   // 변성 1회 즉시 상승 확률 (만분율, 계산에는 넣지 않고 표시만)
        int m_transmuteExp{};      // 변성 1회 경험치 (계산에는 넣지 않고 표시만)
    };

    // ===== 확률 =====
    [[nodiscard]] std::span<const CombatPhaseData::EnchantKind> GetOptionKinds() noexcept;   // 확률표 순서 7종 (딜러 종류: 스킬 위력 ~ 마법 방어력)
    [[nodiscard]] int GetKindChance(CombatPhaseData::EnchantKind kind) noexcept;             // 종류 등장 확률 (만분율, 지원 옵션 = 원래 옵션과 같음, 범위 밖 0)
    [[nodiscard]] int GetGradeChance(CombatPhaseData::EnchantGrade grade) noexcept;          // 등급 등장 확률 (만분율, 범위 밖 0)
    [[nodiscard]] CombatPhaseData::EnchantKind ToSupportKind(CombatPhaseData::EnchantKind kind) noexcept;   // 서포터 화면 종류 (스킬 위력 → 스킬 위력 지원, 나머지 그대로)

    // ===== 위상 경험치 =====
    [[nodiscard]] std::optional<PhaseStep> GetPhaseStep(int fromPhase) noexcept;   // fromPhase → fromPhase + 1 구간 (MIN_PHASE ~ MAX_PHASE − 1, 범위 밖이면 nullopt)

    // ===== 묶음별 비용 · 부위 =====
    [[nodiscard]] int GetInfusionGold(CombatPhaseData::EnchantGroup group) noexcept;          // 주입 1회 골드 (보구 3,000 · 장신구 1,000, 범위 밖 0)
    [[nodiscard]] int GetPackageCrystal(CombatPhaseData::EnchantGroup group) noexcept;        // 월간 패키지 1개 로열 크리스탈 (보구 33,000 · 장신구 11,000, 범위 밖 0)
    [[nodiscard]] int GetSlotCount(CombatPhaseData::EnchantGroup group) noexcept;             // 한 캐릭터의 부위 수 (보구 2 · 장신구 6, 범위 밖 0)
    [[nodiscard]] std::string_view GetCoreMaterialKey(CombatPhaseData::EnchantGroup group) noexcept;   // 마력핵 시세 키 (범위 밖 빈 글자)
    [[nodiscard]] std::string_view GetGroupName(CombatPhaseData::EnchantGroup group) noexcept;          // 화면 이름 ("보구" · "장신구", UTF-8)
    [[nodiscard]] std::string_view GetGroupKey(CombatPhaseData::EnchantGroup group) noexcept;           // 저장 키 ("RELIC" · "ACCESSORY")
    [[nodiscard]] std::optional<CombatPhaseData::EnchantGroup> ParseGroupKey(std::string_view key) noexcept;   // 저장 키 → 묶음 (모르면 nullopt)
}
