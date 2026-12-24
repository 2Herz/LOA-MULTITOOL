module LostArkMultiTool.Models.InfusionData;  // 마력 주입 확률 · 경험치 · 비용 데이터 모듈 구현 파일

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Models.CombatPhaseData;  // 옵션 종류 · 등급 · 묶음 · 위상 범위

namespace LostArkMultiTool::Models::InfusionData  // 마력 주입 데이터 네임스페이스 시작
{
    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        using CombatPhaseData::EnchantGrade;  // 옵션 등급 (짧게 쓰기)
        using CombatPhaseData::EnchantGroup;  // 슬롯 묶음 (짧게 쓰기)
        using CombatPhaseData::EnchantKind;   // 옵션 종류 (짧게 쓰기)

        // ===== 크기 =====
        constexpr std::size_t GROUP_COUNT{ static_cast<std::size_t>(EnchantGroup::GROUP_COUNT) };   // 묶음 개수 (보구 · 장신구)
        constexpr std::size_t PHASE_STEP_COUNT{ static_cast<std::size_t>(CombatPhaseData::MAX_PHASE - CombatPhaseData::MIN_PHASE) };   // 위상 구간 수 (1→2 ~ 10→11 = 10개)

        // ===== 옵션 종류 등장 확률 (만분율, 확률 공개 페이지 12/23 08:00 · 합계 10,000) =====
        // 순서 = 스킬 위력 · 스킬 피해 · 기본 공격력 · 힘민지 · 최대 마나 · 물리 방어력 · 마법 방어력 (EnchantKind 앞 7개와 같음)
        constexpr std::array<int, OPTION_KIND_COUNT> KIND_CHANCES{ 450, 700, 1050, 1800, 2000, 2000, 2000 };

        // ===== 옵션 등급 등장 확률 (만분율, 합계 10,000) =====
        // 순서 = 최하급 · 하급 · 중급 · 상급 · 최상급 (EnchantGrade 순서와 같음)
        constexpr std::array<int, CombatPhaseData::ENCHANT_GRADE_COUNT> GRADE_CHANCES{ 3200, 2800, 2400, 1050, 550 };

        // ===== 위상 경험치 · 즉시 상승 확률 (칸 번호 = 출발 위상 − 1) =====
        // 필요 경험치 · 주입 즉시 상승(만분율) · 주입 경험치 · 변성 즉시 상승(만분율) · 변성 경험치
        constexpr std::array<PhaseStep, PHASE_STEP_COUNT> PHASE_STEPS{ {
            { 10'000, 270, 180, 65, 45 },   // 1 → 2
            { 11'000, 270, 180, 65, 45 },   // 2 → 3
            { 12'000, 270, 180, 65, 45 },   // 3 → 4
            { 13'000, 270, 180, 65, 45 },   // 4 → 5
            { 14'000, 180, 140, 45, 35 },   // 5 → 6
            { 15'000, 180, 140, 45, 35 },   // 6 → 7
            { 16'000, 180, 140, 45, 35 },   // 7 → 8
            { 17'000, 100, 100, 25, 25 },   // 8 → 9
            { 18'000, 100, 100, 25, 25 },   // 9 → 10
            { 19'000, 100, 100, 25, 25 },   // 10 → 11
        } };

        // ===== 묶음별 값 (칸 번호 = EnchantGroup) =====
        constexpr std::array<int, GROUP_COUNT> INFUSION_GOLDS{ 3'000, 1'000 };          // 주입 1회 골드 (보구 · 장신구)
        constexpr std::array<int, GROUP_COUNT> PACKAGE_CRYSTALS{ 33'000, 11'000 };      // 월간 패키지 1개 로열 크리스탈 (보구 · 장신구)
        constexpr std::array<int, GROUP_COUNT> SLOT_COUNTS{ 2, 6 };                     // 한 캐릭터 부위 수 (보구 = 성물 · 인장, 장신구 = 목걸이 · 귀걸이 2 · 반지 2 · 팔찌)
        constexpr std::array<std::string_view, GROUP_COUNT> CORE_KEYS{ RELIC_CORE_KEY, ACCESSORY_CORE_KEY };   // 마력핵 시세 키
        constexpr std::array<std::string_view, GROUP_COUNT> GROUP_NAMES{ "보구", "장신구" };                  // 화면 이름
        constexpr std::array<std::string_view, GROUP_COUNT> GROUP_KEYS{ "RELIC", "ACCESSORY" };               // 저장 키

        // 확률표 순서 7종 (딜러 종류)
        constexpr std::array<EnchantKind, OPTION_KIND_COUNT> OPTION_KINDS{
            EnchantKind::KIND_SKILL_POWER, EnchantKind::KIND_SKILL_DAMAGE, EnchantKind::KIND_BASE_ATTACK, EnchantKind::KIND_MAIN_STAT,
            EnchantKind::KIND_MAX_MANA, EnchantKind::KIND_PHYSICAL_DEFENSE, EnchantKind::KIND_MAGIC_DEFENSE };

        // 지원 옵션 → 원래 옵션 (확률표 칸 찾기용)
        [[nodiscard]] EnchantKind ToDealerKind(EnchantKind kind) noexcept
        {
            if (kind == EnchantKind::KIND_SKILL_POWER_SUPPORT) return EnchantKind::KIND_SKILL_POWER;    // 스킬 위력 지원 = 스킬 위력 확률
            if (kind == EnchantKind::KIND_SKILL_DAMAGE_SUPPORT) return EnchantKind::KIND_SKILL_DAMAGE;  // 스킬 피해 지원 = 스킬 피해 확률
            return kind;  // 나머지는 그대로
        }

        // 묶음 → 칸 번호 (범위 밖이면 nullopt)
        [[nodiscard]] std::optional<std::size_t> ToGroupIndex(EnchantGroup group) noexcept
        {
            const std::size_t index{ static_cast<std::size_t>(group) };  // 묶음 번호
            if (index >= GROUP_COUNT) return std::nullopt;  // 끝 표식 · 잘못된 값은 칸 없음
            return index;  // 묶음 번호 = 칸 번호
        }
    }

    std::span<const CombatPhaseData::EnchantKind> GetOptionKinds() noexcept  // 확률표 순서 7종
    {
        return OPTION_KINDS;  // 표 전체
    }

    int GetKindChance(CombatPhaseData::EnchantKind kind) noexcept  // 종류 등장 확률 (만분율)
    {
        const std::size_t index{ static_cast<std::size_t>(ToDealerKind(kind)) };  // 확률표 칸 번호 (지원 옵션은 원래 칸)
        return index < KIND_CHANCES.size() ? KIND_CHANCES[index] : 0;  // 범위 안이면 표 값, 아니면 0 (경계 검사)
    }

    int GetGradeChance(CombatPhaseData::EnchantGrade grade) noexcept  // 등급 등장 확률 (만분율)
    {
        const std::size_t index{ static_cast<std::size_t>(grade) };  // 등급 번호
        return index < GRADE_CHANCES.size() ? GRADE_CHANCES[index] : 0;  // 범위 안이면 표 값, 아니면 0 (경계 검사)
    }

    CombatPhaseData::EnchantKind ToSupportKind(CombatPhaseData::EnchantKind kind) noexcept  // 서포터 화면 종류
    {
        if (kind == EnchantKind::KIND_SKILL_POWER) return EnchantKind::KIND_SKILL_POWER_SUPPORT;    // 스킬 위력 → 스킬 위력 지원
        if (kind == EnchantKind::KIND_SKILL_DAMAGE) return EnchantKind::KIND_SKILL_DAMAGE_SUPPORT;  // 스킬 피해 → 스킬 피해 지원
        return kind;  // 나머지는 서포터도 같은 이름
    }

    std::optional<PhaseStep> GetPhaseStep(int fromPhase) noexcept  // 위상 구간 하나
    {
        if (fromPhase < CombatPhaseData::MIN_PHASE || fromPhase >= CombatPhaseData::MAX_PHASE) return std::nullopt;  // 최고 위상 이후 · 범위 밖은 구간 없음
        return PHASE_STEPS[static_cast<std::size_t>(fromPhase - CombatPhaseData::MIN_PHASE)];  // 출발 위상 − 1 = 칸 번호
    }

    int GetInfusionGold(CombatPhaseData::EnchantGroup group) noexcept  // 주입 1회 골드
    {
        const std::optional<std::size_t> index{ ToGroupIndex(group) };  // 묶음 칸 번호
        return index.has_value() ? INFUSION_GOLDS[*index] : 0;  // 범위 안이면 표 값, 아니면 0
    }

    int GetPackageCrystal(CombatPhaseData::EnchantGroup group) noexcept  // 월간 패키지 1개 로열 크리스탈
    {
        const std::optional<std::size_t> index{ ToGroupIndex(group) };  // 묶음 칸 번호
        return index.has_value() ? PACKAGE_CRYSTALS[*index] : 0;  // 범위 안이면 표 값, 아니면 0
    }

    int GetSlotCount(CombatPhaseData::EnchantGroup group) noexcept  // 한 캐릭터 부위 수
    {
        const std::optional<std::size_t> index{ ToGroupIndex(group) };  // 묶음 칸 번호
        return index.has_value() ? SLOT_COUNTS[*index] : 0;  // 범위 안이면 표 값, 아니면 0
    }

    std::string_view GetCoreMaterialKey(CombatPhaseData::EnchantGroup group) noexcept  // 마력핵 시세 키
    {
        const std::optional<std::size_t> index{ ToGroupIndex(group) };  // 묶음 칸 번호
        return index.has_value() ? CORE_KEYS[*index] : std::string_view{};  // 범위 안이면 키, 아니면 빈 글자
    }

    std::string_view GetGroupName(CombatPhaseData::EnchantGroup group) noexcept  // 화면 이름
    {
        const std::optional<std::size_t> index{ ToGroupIndex(group) };  // 묶음 칸 번호
        return index.has_value() ? GROUP_NAMES[*index] : std::string_view{};  // 범위 안이면 이름, 아니면 빈 글자
    }

    std::string_view GetGroupKey(CombatPhaseData::EnchantGroup group) noexcept  // 저장 키
    {
        const std::optional<std::size_t> index{ ToGroupIndex(group) };  // 묶음 칸 번호
        return index.has_value() ? GROUP_KEYS[*index] : std::string_view{};  // 범위 안이면 키, 아니면 빈 글자
    }

    std::optional<CombatPhaseData::EnchantGroup> ParseGroupKey(std::string_view key) noexcept  // 저장 키 → 묶음
    {
        const auto found{ std::ranges::find(GROUP_KEYS, key) };  // 같은 키 검색
        if (found == GROUP_KEYS.end()) return std::nullopt;  // 모르는 키
        return static_cast<EnchantGroup>(std::distance(GROUP_KEYS.begin(), found));  // 찾은 위치 = 묶음 번호
    }
}
