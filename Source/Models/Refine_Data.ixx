export module LostArkMultiTool.Models.RefineData;

import std;

// 재련 시뮬레이터의 게임 데이터 (2부 <신들의 전쟁> 슬롯 재련: 단계별 성공 확률 · 선택 재료 · 장인의 기운 · 재료 이름)
// 숫자 표는 Refine_Data.cpp에 있고, 여기에는 표를 읽는 형식과 함수만 둠
// 출처: 확률표는 정재 제보(2026-12-23, 공식 미공개), 재료 이름 · 묶음은 오픈 API 거래소 실측(Verify/patch/2026-12-23/API_정보_정리.md 8-2)
// 단계별 재료 수량 · 골드는 공식 미공개 → 표에 넣지 않고 사용자가 구간별 1회 비용을 입력함
export namespace LostArkMultiTool::Models::RefineData
{
    // 슬롯 종류 (재료 · 선택 재료가 다름)
    enum class EquipmentKind : std::size_t
    {
        KIND_ARMOR,    // 방어구 슬롯 (투구 · 견갑 · 상의 · 장갑 · 하의 · 허리띠) = 생명의 수호석 · 위대한 바늘
        KIND_WEAPON,   // 무기 슬롯 (무기 · 완갑) = 생명의 파괴석 · 위대한 불씨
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
        MATERIAL_LIFE_DESTRUCTION,   // 생명의 파괴석 (무기 슬롯)
        MATERIAL_LIFE_GUARDIAN,      // 생명의 수호석 (방어구 슬롯)
        MATERIAL_LUMENTER_FUSION,    // 루멘테르 융화 재료 (공통)
        MATERIAL_GREAT_EMBER,        // 위대한 불씨 (무기 선택 재료)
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

    // ===== 확률 단위 =====
    inline constexpr int RATE_SCALE{ 10'000 };   // 확률을 만분율 정수로 다룸 (30% = 3000, 1.5% = 150 → 장인의 기운 누적을 오차 없이 계산)

    // ===== 선택 재료 (정재 제보) =====
    inline constexpr int SUPPORT_EMBER_COUNT{ 25 };    // 무기 슬롯 1회 시도에 넣는 위대한 불씨 수 (전량 = 확률 2배)
    inline constexpr int SUPPORT_NEEDLE_COUNT{ 20 };   // 방어구 슬롯 1회 시도에 넣는 위대한 바늘 수 (전량 = 확률 2배)
    inline constexpr int SUPPORT_RATE_MULTIPLIER{ 2 }; // 선택 재료 전량 사용 시 성공 확률 배수 (덜 넣을 때 비례 여부는 미확인 → 넣음 · 안 넣음만 지원)

    // ===== 장인의 기운 =====
    inline constexpr int ARTISAN_ENERGY_FULL{ RATE_SCALE };   // 장인의 기운 최대치 100% (가정: 공식 미공개, 최대가 되면 다음 시도 100% 성공)
    inline constexpr int ARTISAN_ENERGY_GAIN_NUMERATOR{ 1 };     // 실패 1회당 그 시도 성공 확률 × 1/1 만큼 누적 (제보: "실패 시 그 단계 확률만큼")
    inline constexpr int ARTISAN_ENERGY_GAIN_DENOMINATOR{ 1 };   // 위 누적 비율의 분모 (1부처럼 비율이 다르게 확인되면 여기만 고침)

    // 확률 구간 하나 (m_firstFrom → m_firstFrom + 1 ~ m_lastFrom → m_lastFrom + 1 이 같은 기본 확률)
    struct ProbabilityBand
    {
        int m_firstFrom{};   // 구간 첫 시작 단계
        int m_lastFrom{};    // 구간 마지막 시작 단계
        int m_baseRate{};    // 기본 성공 확률 (만분율)
    };

    inline constexpr std::size_t BAND_COUNT{ 7 };   // 확률 구간 수 (30 · 20 · 10 · 8 · 6 · 3 · 1.5%, 1회 비용도 이 구간별로 입력)

    // 재료 정보 (범위를 벗어나면 std::out_of_range)
    [[nodiscard]] const MaterialInfo& GetMaterialInfo(RefineMaterial material);

    // 확률 구간 수 · 구간 하나 (범위를 벗어나면 std::out_of_range)
    [[nodiscard]] std::size_t GetBandCount() noexcept;
    [[nodiscard]] const ProbabilityBand& GetBand(std::size_t bandIndex);

    // 시작 단계 → 그 단계가 속한 구간 번호 (0 ~ 24 밖이면 nullopt)
    [[nodiscard]] std::optional<std::size_t> FindBandIndex(int fromStage) noexcept;

    // fromStage → fromStage + 1 의 성공 확률 (만분율, 선택 재료면 2배 · 최대 100%, 범위 밖이면 0)
    [[nodiscard]] int GetSuccessRate(int fromStage, bool useSupport) noexcept;

    // 실패 1회에 쌓이는 장인의 기운 (만분율, 성공 확률 기준)
    [[nodiscard]] int GetArtisanGain(int successRate) noexcept;

    // 종류별 재료 (무기 = 파괴석 · 불씨, 방어구 = 수호석 · 바늘)
    [[nodiscard]] RefineMaterial GetStoneMaterial(EquipmentKind kind) noexcept;
    [[nodiscard]] RefineMaterial GetSupportMaterial(EquipmentKind kind) noexcept;
    [[nodiscard]] int GetSupportCount(EquipmentKind kind) noexcept;   // 1회 시도에 넣는 선택 재료 수 (불씨 25 · 바늘 20)

    // 단계가 범위(0 ~ 25) 안인지
    [[nodiscard]] bool IsValidStage(int stage) noexcept;
}
