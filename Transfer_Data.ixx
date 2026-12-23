export module LostArkMultiTool.Models.TransferData;  // 2부 이관 표 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기

// 2부(겨울 업데이트) 기존 성장 이관 표 (2026-11-25 사전 안내 표 + 2026-12-23 2부 업데이트 공지 정정 반영)
// 표는 이 모듈에만 두고 계산 규칙(TransferCalculator)과 분리함
export namespace LostArkMultiTool::Models::TransferData  // 2부 이관 표 네임스페이스 내보내기 시작
{
    // ===== 공통 상수 =====
    inline constexpr int GEAR_MIN_EXCLUSIVE_LEVEL{ 1600 };     // 장비 이관 표의 시작 (이 레벨 "초과"부터 이관 장비를 받음)
    inline constexpr int ESTHER_FULL_LEVEL{ 1800 };            // 이 레벨 이상 에스더 무기 → 무기 기준 부위는 25강 무기(1800) 기준으로 받음
    inline constexpr int NEW_SLOT_REFINE{ 0 };                 // 새로 생기는 허리띠 슬롯 재련 시작 단계
    inline constexpr int ACCESSORY_MIN_TIER{ 4 };              // 장신구 · 팔찌 주문서 이관 대상 티어
    inline constexpr int ACCESSORY_MIN_QUALITY{ 67 };          // 장신구 주문서 이관 대상 최소 품질
    inline constexpr std::size_t SLOT_COUNT_PER_SIDE{ 8 };     // 2부 장비 8칸 + 장신구 8칸
    inline constexpr std::size_t TRANSFER_SLOT_TOTAL{ SLOT_COUNT_PER_SIDE * 2 };   // 아이템 레벨 평균에 들어가는 16부위
    inline constexpr int STAR_FIRST_COST{ 3 };                 // 10레벨 광휘 3개 → 11레벨 성휘 1개 (12/23 공지 표기: 성휘 11 · 12레벨)
    inline constexpr int STAR_NEXT_COST{ 2 };                  // 성휘 2개 → 1레벨 상승 (이번 겨울은 12레벨까지)
    inline constexpr int STAR_FIRST_LEVEL{ 11 };               // 성휘 첫 레벨 (광휘 10레벨 다음, 화면 라벨 "11Lv")
    inline constexpr int STAR_TOP_LEVEL{ 12 };                 // 이번 겨울 성휘 최고 레벨 (화면 라벨 "12Lv")
    inline constexpr int MAX_GEM_LEVEL{ 10 };                  // 광휘 최고 레벨 (성휘 재료)
    inline constexpr int OLD_GEM_LEVEL_DROP{ 2 };              // 티어 3 멸화 · 홍염 보석은 2레벨 낮은 광휘로 (1 · 2레벨은 제거)
    inline constexpr std::array<std::string_view, 2> OLD_GEM_KINDS{ "멸화", "홍염" };   // 티어 3 보석 종류 (레벨이 내려가는 보석)

    // ===== 장비 (부위별 아이템 레벨 → 이관 장비) =====
    struct GearTransferRow
    {
        int m_maxLevel{};                 // 기존 장비 레벨 상한 (이전 행 상한 "초과" ~ 이 값 "이하")
        std::string_view m_grade;         // 이관 장비 등급 ("고급" · "희귀" · "영웅" · "전설" · "유물" · "고대")
        int m_polish{};                   // 이관 장비 연마 단계 (0 ~ 5, 1회 +5레벨)
        int m_level{};                    // 이관 장비 아이템 레벨
    };
    [[nodiscard]] std::span<const GearTransferRow> GetGearTable() noexcept;   // 1600 초과 ~ 1800 이하, 레벨 오름차순

    // ===== 에스더 무기 (진화 · 엘라 단계 → 엘라 1 ~ 4단계 · 무기 슬롯 재련 · 재료 환급) =====
    struct EstherTransferRow
    {
        int m_evolution{};                // 기존 진화 단계 (0 ~ 10)
        int m_ela{};                      // 기존 엘라 부여 단계 (0 = 없음)
        int m_sourceLevel{};              // 기존 에스더 무기 아이템 레벨
        int m_elaStage{};                 // 이관 엘라 단계 (1 ~ 4)
        int m_polish{};                   // 이관 연마 단계 (4단계부터, 0 ~ 5)
        int m_level{};                    // 이관 아이템 레벨
        int m_slotRefine{};               // 이관 무기 슬롯 재련 단계
        int m_refundEnergy{};             // 환급 에스더의 기운 (캐릭터 귀속, 0 = 없음)
        int m_refundKit{};                // 환급 로맨틱 재료 키트 (캐릭터 귀속, 0 = 없음)
    };
    [[nodiscard]] std::span<const EstherTransferRow> GetEstherTable() noexcept;   // 진화 · 엘라 조합마다 한 줄 (공지 표 순서)

    // ===== 장신구 · 무기 기준 부위 짝 =====
    struct SlotPair
    {
        std::string_view m_target;        // 2부 슬롯 이름 ("목걸이" · "허리띠" ...)
        std::string_view m_source;        // 기준이 되는 지금 장비 부위 이름 ("투구" · "무기")
        bool m_isNewSlot{};               // 2부에 새로 생기는 슬롯 (허리띠 · 성물 · 인장)
    };
    [[nodiscard]] std::span<const SlotPair> GetArmorSidePairs() noexcept;       // 장비 쪽 8칸 (무기 · 투구 · 견갑 · 상의 · 하의 · 장갑 · 완갑 · 허리띠)
    [[nodiscard]] std::span<const SlotPair> GetAccessorySidePairs() noexcept;   // 장신구 쪽 8칸 (목걸이 · 귀걸이 2 · 반지 2 · 성물 · 인장 · 팔찌)

    // ===== 장신구 연마 효과 상 · 중 · 하 =====
    inline constexpr std::size_t POLISH_RANK_COUNT{ 3 };       // 상 · 중 · 하
    enum class PolishRank
    {
        RANK_HIGH,                        // 상
        RANK_MIDDLE,                      // 중
        RANK_LOW,                         // 하
        RANK_NONE                         // 옵션 없음 · 표에 없는 옵션
    };
    struct PolishTier
    {
        std::string_view m_key;           // 띄어쓰기를 뺀 옵션 이름 (공격력 · 무기 공격력은 끝에 "+" · "%"로 구분)
        std::array<double, POLISH_RANK_COUNT> m_amounts{};   // 상 · 중 · 하 수치 (퍼센트 옵션은 % 단위)
    };
    [[nodiscard]] std::span<const PolishTier> GetPolishTiers() noexcept;       // 장신구 연마 효과 전체 (딜러 · 서포터 · 자잘한 옵션)
    [[nodiscard]] std::string_view GetPolishRankName(PolishRank rank) noexcept;   // "상" · "중" · "하" · "×" (옵션 없음)

    // 부위별 이관 판정에 쓰는 옵션 묶음 (유효 옵션 2개 + 세 번째 칸으로 인정하는 옵션)
    struct AccessoryRule
    {
        std::string_view m_partType;      // API 장비 종류 ("목걸이" · "귀걸이" · "반지")
        std::array<std::string_view, 2> m_valid;     // 유효 옵션 두 개 (상상의 앞 두 글자)
        std::span<const std::string_view> m_fillers; // 세 번째 칸으로 인정하는 옵션 (상상상의 마지막 글자)
    };
    [[nodiscard]] std::span<const AccessoryRule> GetDealerAccessoryRules() noexcept;      // 딜러 목걸이 · 귀걸이 · 반지
    [[nodiscard]] std::span<const AccessoryRule> GetSupporterAccessoryRules() noexcept;   // 서포터 목걸이 · 귀걸이 · 반지

    // 서포터 귀걸이 세 번째 칸 (최대 생명력 = 2등급, 보호막 · 회복 = 3등급)
    inline constexpr std::string_view SUPPORT_EARRING_HEALTH_KEY{ "최대생명력" };   // 최대 생명력 옵션 키
    inline constexpr std::string_view SUPPORTER_EARRING_TYPE{ "귀걸이" };            // 서포터 귀걸이 예외 표가 적용되는 부위

    // 등급 번호 (고대 기준, 숫자가 작을수록 좋음)
    inline constexpr int SCROLL_GRADE_BEST{ 1 };                // 상상상
    inline constexpr int SCROLL_GRADE_HIGH_HIGH_MIDDLE{ 2 };    // 상상중
    inline constexpr int SCROLL_GRADE_HIGH_HIGH{ 3 };           // 상상
    inline constexpr int SCROLL_GRADE_HIGH_MIDDLE{ 4 };         // 상중 · 중상
    inline constexpr int SCROLL_GRADE_HIGH_LOW{ 5 };            // 상하 · 하상
    inline constexpr int SCROLL_GRADE_WORST{ 6 };               // 중중 이하
    inline constexpr int SUPPORT_EARRING_HEALTH_GRADE{ 2 };     // 고대 서포터 귀걸이 상상상(최생)
    inline constexpr int SUPPORT_EARRING_SHIELD_GRADE{ 3 };     // 고대 서포터 귀걸이 상상상(보호막 · 회복)
    inline constexpr int SUPPORT_EARRING_HIGH_HIGH_MIDDLE{ 4 }; // 고대 서포터 귀걸이 상상중
    inline constexpr int SUPPORT_EARRING_HIGH_HIGH{ 5 };        // 고대 서포터 귀걸이 상상
    inline constexpr int RELIC_SUPPORTER_HIGH_HIGH{ 5 };        // 유물 서포터 목걸이 · 반지 상상
    inline constexpr std::string_view ANCIENT_GRADE{ "고대" };  // 고대 등급 이름
    inline constexpr std::string_view RELIC_GRADE{ "유물" };    // 유물 등급 이름
    inline constexpr std::string_view ESTHER_GRADE{ "에스더" }; // 에스더 등급 이름

    // ===== 팔찌 → 인장 주문서 (옵션 티어, 1 ~ 21등급 조합표는 공지에도 없음) =====
    [[nodiscard]] bool IsSupporterClass(std::string_view className) noexcept;   // 바드 · 도화가 · 홀리나이트 · 발키리 (나머지는 딜러 직업)

    struct BraceletRule
    {
        std::array<std::string_view, 2> m_keywords;   // 띄어쓰기를 뺀 옵션 글자에 모두 들어 있어야 하는 낱말 (두 번째가 비면 하나만)
        std::string_view m_label;         // 표시 이름 ("치적 & 치명 시 피해" 등)
        std::string_view m_dealerTier;    // 딜러 기준 티어 ("1티어" · "2티어+" ..., 점수 없으면 빈 글자)
        std::string_view m_supporterTier; // 서포터 기준 티어 (점수 없으면 빈 글자)
    };
    [[nodiscard]] std::span<const BraceletRule> GetBraceletRules() noexcept;   // 앞에서부터 처음 맞는 규칙을 씀

    struct BraceletStatRule
    {
        std::string_view m_stat;          // 스탯 이름 ("치명" · "특화" · "신속" · "힘" · "민첩" · "지능")
        std::string_view m_dealerTier;    // 딜러 기준 티어
        std::string_view m_supporterTier; // 서포터 기준 티어 (점수 없으면 빈 글자)
    };
    [[nodiscard]] std::span<const BraceletStatRule> GetBraceletStatRules() noexcept;   // 팔찌 스탯 줄 티어

    // ===== 어빌리티 스톤 → 각인 업그레이드 =====
    struct StoneTransferRow
    {
        int m_high{};                     // 높은 쪽 활성화 포인트 (유효 각인)
        int m_low{};                      // 낮은 쪽 활성화 포인트 (유효 각인)
        std::string_view m_result;        // 이관 결과 ("슬롯 5개 7단계" 등)
    };
    [[nodiscard]] std::span<const StoneTransferRow> GetStoneTable() noexcept;   // 표에 없는 조합은 각인 반영 없음 (12/23 공지: 실링)

    // 반영 안 된 스톤 (합계 5 이상) → 장신구 마력핵 (12/23 공지: 합계 5 = 10개, 4+2 = 20개, 3+3 = 30개, 7 = 50개)
    struct StoneCoreRow
    {
        int m_high{};                     // 높은 쪽 활성화 포인트
        int m_low{};                      // 낮은 쪽 활성화 포인트
        int m_count{};                    // 받는 장신구 마력핵 수
    };
    [[nodiscard]] std::span<const StoneCoreRow> GetStoneCoreTable() noexcept;   // 마력핵 표 (공지에 나온 조합만)
    [[nodiscard]] int FindStoneCoreCount(int high, int low) noexcept;          // 활성화 포인트 → 마력핵 수 (표 밖이면 0 → 실링 또는 공지에 없음)

    // 유효 각인 (스톤 두 줄이 모두 같은 목록에 있어야 유효, 각성은 양쪽 목록에 다 있음)
    [[nodiscard]] bool IsDealerEngraving(std::string_view name) noexcept;      // 딜러 유효 각인 22종
    [[nodiscard]] bool IsSupporterEngraving(std::string_view name) noexcept;   // 서포터 유효 각인 11종

    // ===== 안내 =====
    [[nodiscard]] std::string_view GetSourceText() noexcept;   // 표 출처 ("12/23 2부 업데이트 공지 기준")

    // ===== 2부 업데이트 날짜 안내 (순수 함수 — 오늘 날짜를 인자로 받아 자체 검사로 확인 가능) =====
    inline constexpr std::chrono::year UPDATE_YEAR{ 2026 };                                  // 2부 <신들의 전쟁> 업데이트 연도 (공식 발표)
    inline constexpr std::chrono::month UPDATE_MONTH{ std::chrono::December };               // 2부 업데이트 월 (12월)
    inline constexpr std::chrono::day UPDATE_DAY{ 23 };                                      // 2부 업데이트 일 (23일, 수요일)
    inline constexpr std::chrono::year_month_day UPDATE_DATE{ UPDATE_YEAR, UPDATE_MONTH, UPDATE_DAY };   // 2부 업데이트 날짜 (2026-12-23)

    [[nodiscard]] std::chrono::year_month_day GetUpdateDate() noexcept;   // 2부 업데이트 날짜 (UPDATE_DATE)
    // 오늘부터 업데이트까지 남은 일수 (12/2 → 21, 12/22 → 1, 12/23 → 0, 지나면 음수, today가 올바른 날짜가 아니면 0)
    [[nodiscard]] int GetDaysUntilUpdate(const std::chrono::year_month_day& today) noexcept;
    // 업데이트가 적용됐는지 (당일 포함 → 남은 일수 0 이하면 true)
    [[nodiscard]] bool IsUpdateApplied(const std::chrono::year_month_day& today) noexcept;
    // 탭 위 안내 한 줄 (UTF-8) — 전: "12/23 2부 업데이트 적용 · D-21" / 당일: "12/23 2부 업데이트 D-DAY · 2부 업데이트가 적용됐어요 · …" / 후: "2부 업데이트가 적용됐어요 · …"
    [[nodiscard]] std::string MakeUpdateNotice(const std::chrono::year_month_day& today);
}
