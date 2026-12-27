export module LostArkMultiTool.Models.RefineData;

import std;

// 재련 시뮬레이터의 게임 데이터 (2부 <신들의 전쟁> 슬롯 재련: 단계별 성공 확률 · 선택 재료 · 장인의 기운 · 재료 이름)
// 숫자 표는 Refine_Data.cpp에 있고, 여기에는 표를 읽는 형식과 함수만 둠
// 출처: 단계별 확률 · 재료 · 골드는 20 → 21단계 게임 화면 확인, 나머지는 공개 수치표(공식 발표 아님) (Verify/patch/2026-12-23/refine_cost/table.json)
//       재료 이름 · 묶음은 오픈 API 거래소 실측(Verify/patch/2026-12-23/API_정보_정리.md 8-2)
export namespace LostArkMultiTool::Models::RefineData
{
    // 슬롯 종류 (1회 재료 · 비용 · 확률표가 다른 묶음)
    enum class EquipmentKind : std::size_t
    {
        KIND_ARMOR,    // 방어구 슬롯 (투구 · 견갑 · 상의 · 장갑 · 하의 · 허리띠) = 생명의 수호석 · 위대한 바늘
        KIND_WEAPON,   // 무기 슬롯 = 생명의 파괴석 · 위대한 불씨
        KIND_VAMBRACE, // 완갑 슬롯 = 재료 종류는 무기와 같고 확률 · 수량 표가 따로 있음
        KIND_COUNT     // 종류 수 (배열 크기용 끝 표식)
    };

    inline constexpr std::size_t KIND_COUNT{ static_cast<std::size_t>(EquipmentKind::KIND_COUNT) };   // 슬롯 종류 수

    // 종류 → 배열 번호
    [[nodiscard]] constexpr std::size_t ToKindIndex(EquipmentKind kind) noexcept
    {
        return static_cast<std::size_t>(kind);   // 열거 값 그대로
    }

    // 재련 재료 (재료 가격 표 순서)
    enum class RefineMaterial : std::size_t
    {
        MATERIAL_GOLD,               // 골드 (1회 시도 비용의 골드)
        MATERIAL_LIFE_DESTRUCTION,   // 생명의 파괴석 (무기 · 완갑 슬롯)
        MATERIAL_LIFE_GUARDIAN,      // 생명의 수호석 (방어구 슬롯)
        MATERIAL_LUMENTER_FUSION,    // 루멘테르 융화 재료 (공통)
        MATERIAL_GREAT_EMBER,        // 위대한 불씨 (무기 · 완갑 선택 재료)
        MATERIAL_GREAT_NEEDLE,       // 위대한 바늘 (방어구 선택 재료)
        MATERIAL_COUNT               // 재료 수 (배열 크기용 끝 표식)
    };

    inline constexpr std::size_t MATERIAL_COUNT{ static_cast<std::size_t>(RefineMaterial::MATERIAL_COUNT) };   // 재료 수

    // 재료 → 배열 번호
    [[nodiscard]] constexpr std::size_t ToIndex(RefineMaterial material) noexcept
    {
        return static_cast<std::size_t>(material);   // 열거 값 그대로
    }

    // 재료 하나의 이름 · 거래소 조회 방법 · 귀속재료 계산기 키
    struct MaterialInfo
    {
        std::string_view m_name;         // 화면 · 저장 이름 (UTF-8)
        std::string_view m_marketName;   // 거래소 검색 이름 (빈 문자열 = 조회하지 않음, 골드)
        std::string_view m_rosterKey;    // 귀속재료 계산기 재료 키 (빈 문자열 = 불러오지 않음, 골드)
    };

    // ===== 단계 범위 =====
    inline constexpr int MIN_STAGE{ 0 };    // 슬롯 재련 최저 단계
    inline constexpr int MAX_STAGE{ 25 };   // 슬롯 재련 최고 단계 (슬롯별 0 → 25)
    inline constexpr std::size_t STAGE_COUNT{ static_cast<std::size_t>(MAX_STAGE - MIN_STAGE) };   // 시도할 수 있는 단계 수 (0 → 1 ~ 24 → 25)

    // 시작 단계 → 배열 번호 (MIN_STAGE ~ MAX_STAGE − 1일 때만 사용)
    [[nodiscard]] constexpr std::size_t ToStageIndex(int fromStage) noexcept   // 0 → 1단계가 0번
    {
        return static_cast<std::size_t>(fromStage - MIN_STAGE);   // 첫 단계 = 0번
    }

    // ===== 확률 단위 =====
    inline constexpr int RATE_SCALE{ 10'000 };   // 확률을 만분율 정수로 다룸 (30% = 3000, 1% = 100)

    // ===== 선택 재료 =====
    inline constexpr int SUPPORT_RATE_MULTIPLIER{ 2 }; // 선택 재료 전량 사용 시 성공 확률 배수 (덜 넣을 때 비례 여부는 미확인 → 넣음 · 안 넣음만 지원)

    // ===== 장인의 기운 =====
    // 실패 1회 누적 = 그 시도 성공 확률 × 0.465 (게임 화면: 3% 시도 → +1.39%, 표시는 소수 둘째 자리 아래 버림)
    // 만분율 그대로면 300 × 0.465 = 139.5가 잘리므로 "만분율 × 1000"을 한 단위로 써서 정수로 정확히 누적
    inline constexpr int ARTISAN_ENERGY_GAIN_NUMERATOR{ 465 };      // 누적 비율의 분자
    inline constexpr int ARTISAN_ENERGY_GAIN_DENOMINATOR{ 1'000 };  // 누적 비율의 분모 (누적 단위를 이만큼 잘게 나눔)
    inline constexpr int ARTISAN_ENERGY_FULL{ RATE_SCALE * ARTISAN_ENERGY_GAIN_DENOMINATOR };   // 장인의 기운 100% (가득 차면 다음 시도 100% 성공)

    // 단계 하나(fromStage → fromStage + 1)의 1회 시도 정보
    struct StageInfo   // 표의 한 줄
    {
        int m_baseRate{};       // 기본 성공 확률 (만분율)
        int m_gold{};           // 골드
        int m_stone{};          // 생명의 파괴석(무기 · 완갑) · 생명의 수호석(방어구) 수
        int m_fusion{};         // 루멘테르 융화 재료 수
        int m_supportCount{};   // 선택 재료 전량 (위대한 불씨 · 위대한 바늘, 넣으면 확률 2배)
    };

    // 재료 정보 (범위를 벗어나면 std::out_of_range)
    [[nodiscard]] const MaterialInfo& GetMaterialInfo(RefineMaterial material);

    // 종류 · 시작 단계 → 1회 시도 정보 (0 ~ 24 밖이면 nullopt)
    [[nodiscard]] std::optional<StageInfo> FindStageInfo(EquipmentKind kind, int fromStage) noexcept;   // 값으로 돌려줌 (표는 .cpp에)

    // fromStage → fromStage + 1 의 성공 확률 (만분율, 선택 재료면 2배 · 최대 100%, 범위 밖이면 0)
    [[nodiscard]] int GetSuccessRate(EquipmentKind kind, int fromStage, bool useSupport) noexcept;   // 종류마다 확률표가 다름

    // 실패 1회에 쌓이는 장인의 기운 (ARTISAN_ENERGY_FULL이 100%인 단위, 성공 확률은 만분율)
    [[nodiscard]] int GetArtisanGain(int successRate) noexcept;

    // 종류별 재료 (무기 · 완갑 = 파괴석 · 불씨, 방어구 = 수호석 · 바늘)
    [[nodiscard]] RefineMaterial GetStoneMaterial(EquipmentKind kind) noexcept;
    [[nodiscard]] RefineMaterial GetSupportMaterial(EquipmentKind kind) noexcept;
    [[nodiscard]] int GetSupportCount(EquipmentKind kind, int fromStage) noexcept;   // 1회 시도에 넣는 선택 재료 전량 (단계마다 다름, 범위 밖이면 0)

    // 단계가 범위(0 ~ 25) 안인지
    [[nodiscard]] bool IsValidStage(int stage) noexcept;
}
