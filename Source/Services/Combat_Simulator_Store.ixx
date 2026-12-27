export module LostArkMultiTool.Services.CombatSimulatorStore;  // 전투력 시뮬레이터 저장소 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Models.CharacterArmory;  // 캐릭터 무기고 모델 모듈 가져오기
import LostArkMultiTool.Models.CombatExtraState;  // 추가 장착 상태 모듈 가져오기
import LostArkMultiTool.Services.JSONFileStore;  // JSON 파일 저장소 모듈 가져오기
import LostArkMultiTool.Services.JSONValue;  // JSON 값 모듈 가져오기 (불러온 파일 전체 보관)

export namespace LostArkMultiTool::Services  // 서비스 네임스페이스 내보내기 시작
{
    // 저장된 부위 목표 하나
    struct CombatGearTarget
    {
        int m_enhancement{};  // 일반 재련 목표 단계
        int m_advancedEnhancement{};  // 상급 재련 목표 단계
    };

    // 2부: 마력 주입 줄 하나의 목표 (종류 · 등급 이름, 종류가 비어 있으면 현재 줄 유지)
    struct CombatPhaseLineTarget
    {
        std::string m_kind;    // 옵션 종류 이름 ("스킬 위력" …, UTF-8)
        std::string m_grade;   // 옵션 등급 이름 ("최상급" …, UTF-8)
    };

    // 2부: 마력 주입 슬롯 하나의 목표 (슬롯 순서 = 목걸이 · 귀걸이 · 귀걸이 · 반지 · 반지 · 팔찌 · 인장 · 성물 중 장착한 것)
    struct CombatPhaseSlotTarget
    {
        std::string m_type;                          // 장비 Type (복원할 때 같은 부위인지 확인)
        int m_phase{};                               // 목표 위상 (0 = 현재 유지)
        std::vector<CombatPhaseLineTarget> m_lines;  // 줄별 목표 (모자라는 줄 · 빈 종류 = 현재 유지)
        std::optional<int> m_startPhase;             // 목표를 정할 때의 현재 위상 (없으면 모름)
    };

    // 2부: 연마 부위 하나의 목표 (줄마다 번뜩임으로 바꿀 종류 키, 빈 글자 = 현재 유지 + 목표 연마 단계)
    struct CombatPolishPartTarget
    {
        std::string m_type;                 // 장비 Type (복원할 때 같은 부위인지 확인)
        std::vector<std::string> m_lines;   // 줄별 종류 키 ("WEAPON_ATTACK_PERCENT" · "BASE_ATTACK" · "MAIN_STAT" · "SPECIAL", 빈 글자 = 현재 유지)
        std::optional<int> m_stage;         // 목표 연마 단계 (0 ~ 5, 없으면 현재 유지)
        std::optional<int> m_startStage;    // 목표를 정할 때의 현재 연마 단계 (없으면 모름)
        std::optional<int> m_grade;         // 목표 등급 칸 번호 (CombatPhaseData::GEAR_GRADE_OPTIONS, 없으면 현재 유지)
        std::optional<int> m_startGrade;    // 목표를 정할 때의 현재 등급 칸 번호 (없으면 모름)
    };

    // 2부: 슬롯 재련 부위 하나의 목표 (단계를 바꾼 부위만 저장, 목록에 없는 부위 = 현재 유지)
    struct CombatRefineTarget
    {
        std::string m_type;   // 장비 Type (복원할 때 같은 부위 찾기)
        int m_stage{};        // 목표 재련 단계 (0 ~ 25)
        std::optional<int> m_startStage;   // 목표를 정할 때의 현재 재련 단계 (없으면 모름)
    };

    // 2부: 각인 하나의 목표 (바꾼 각인만 저장, 값이 없는 칸 = 현재 유지)
    struct CombatEngravingTarget  // 각인 목표 구조체
    {
        std::string m_name;                // 각인 이름 (복원할 때 같은 각인 찾기)
        std::optional<int> m_bookLevel;    // 목표 각인서 단계 (0 ~ 4)
        std::optional<int> m_slotLevel;    // 목표 슬롯 레벨 (0 ~ 7)
        std::optional<int> m_startBook;    // 목표를 정할 때의 현재 각인서 단계 (없으면 모름)
        std::optional<int> m_startSlot;    // 목표를 정할 때의 현재 슬롯 레벨 (없으면 모름)
    };

    // 2부: 아크 그리드 코어 하나의 목표 (바꾼 코어만 저장, 값이 없는 칸 = 현재 유지)
    struct CombatArkCoreTarget  // 코어 목표 구조체
    {
        int m_slotIndex{};                                // 코어 칸 번호 (0 ~ 5)
        std::string m_name;                               // 코어 이름 (복원할 때 같은 코어인지 확인)
        std::optional<Models::ArkCoreGrade> m_grade;      // 목표 등급 (유물 · 고대)
        std::optional<int> m_points;                      // 목표 포인트 (17 ~ 20)
        std::optional<Models::ArkCoreGrade> m_startGrade; // 목표를 정할 때의 현재 등급 (없으면 모름)
        std::optional<int> m_startPoints;                 // 목표를 정할 때의 현재 포인트 (없으면 모름)
    };

    // 2부: 젬 효과 하나의 목표 (바꾼 효과만 저장)
    struct CombatArkGemTarget  // 젬 효과 목표 구조체
    {
        std::string m_name;   // 효과 이름 ("공격력" …, UTF-8)
        int m_level{};        // 목표 레벨 합 (0 ~ 120)
        std::optional<int> m_startLevel;   // 목표를 정할 때의 현재 레벨 합 (없으면 모름)
    };

    // 2부 전투력 시뮬레이터 목표 (저장 파일 "Phase2" 묶음, 1부 목표와 따로 보관)
    struct CombatPhaseSettings
    {
        std::string m_characterName;                        // 목표를 만든 캐릭터 (UTF-8, 다른 캐릭터를 조회하면 목표 초기화)
        std::vector<int> m_gemTargets;                      // 보석별 목표 레벨 (장착 순서, 비어 있으면 현재 유지)
        std::optional<int> m_prowessTarget;                 // 예전 기량 목표 (기량은 계산 제외 → 읽은 값을 그대로 다시 저장만 함)
        std::vector<CombatPhaseSlotTarget> m_slotTargets;   // 마력 주입 슬롯 목표
        std::vector<CombatPolishPartTarget> m_polishTargets;   // 연마 부위 목표
        std::vector<CombatRefineTarget> m_refineTargets;       // 슬롯 재련 목표 (바꾼 부위만, 비어 있으면 현재 유지)
        std::vector<CombatEngravingTarget> m_engravingTargets;   // 각인 목표 (바꾼 각인만)
        std::vector<CombatArkCoreTarget> m_arkCoreTargets;       // 아크 그리드 코어 목표 (바꾼 코어만)
        std::vector<CombatArkGemTarget> m_arkGemTargets;         // 젬 효과 목표 (바꾼 효과만)
        std::vector<int> m_gemStarts;                            // 목표를 정할 때의 보석별 현재 레벨 (m_gemTargets와 같은 순서, 비어 있거나 0이면 모름)
    };

    // 전투력 시뮬레이터 설정 (마지막으로 조회한 캐릭터 + 그 캐릭터의 목표)
    // 1부 목표(Targets · WeaponQuality · ArmorQuality · GemTargets · Extra)는 2부 화면이 쓰지 않지만 지우지 않고 읽은 그대로 다시 저장
    struct CombatSimulatorSettings
    {
        std::string m_characterName;                                                    // UTF-8
        std::array<std::optional<CombatGearTarget>, Models::GEAR_PART_COUNT> m_gearTargets;   // 부위별 목표 (없으면 현재 유지)
        std::optional<int> m_weaponQualityTarget;                                       // 무기 품질 목표
        std::optional<int> m_armorQualityTarget;                                        // 서포터 방어구 품질 목표 (5부위 공통)
        std::vector<int> m_gemTargets;                                                  // 보석별 목표 레벨 (장착 순서, 비어 있으면 현재 유지)
        std::optional<Models::ExtraState> m_extraTarget;                                // 악세서리 · 팔찌 · 스톤 · 각인서 · 아바타 · 아크 그리드 · 아크 패시브 · 완갑 목표 (없으면 현재 유지)
        CombatPhaseSettings m_phase;                                                    // 2부 목표 ("Phase2" 묶음)
    };

    // 전투력 시뮬레이터 저장소 (CombatSimulatorData.json, 사용자 데이터 폴더)
    // 형식: { "CharacterName": "이름", "Targets": [ { "Part": "무기", "Enhancement": 20, "Advanced": 40 }, ... ],
    //         "WeaponQuality": 100, "GemTargets": [ 10, 10, 9, ... ], "Extra": { "Accessories": [...], "BraceletStats": [...], ... },
    //         "Phase2": { "CharacterName": "이름", "GemTargets": [ 10, ... ], "Prowess": 120,
    //                     "Slots": [ { "Type": "목걸이", "Phase": 5, "Lines": [ { "Kind": "스킬 위력", "Grade": "최상급" }, ... ] }, ... ],
    //                     "Polish": [ { "Type": "무기", "Lines": [ "WEAPON_ATTACK_PERCENT", "", ... ], "Stage": 5 }, ... ],
    //                     "Refine": [ { "Type": "무기", "Stage": 25 }, ... ],
    //                     "Engravings": [ { "Name": "원한", "Book": 4, "Slot": 7 }, ... ],
    //                     "ArkCores": [ { "Index": 0, "Name": "코어 이름", "Grade": 3, "Points": 20 }, ... ],
    //                     "ArkGems": [ { "Name": "공격력", "Level": 60 }, ... ] } }
    //         (Engravings · ArkCores · ArkGems는 바꾼 것이 있을 때만 쓰고, 없는 예전 파일은 현재 유지 · Grade는 2 = 유물, 3 = 고대)
    //         (시작 값: 목표를 정할 때의 현재 값, 바꾼 칸에만 씀 → 게임에서 목표까지 올린 뒤 다시 조회하면 지나간 목표를 버리는 데 사용, 없는 예전 파일은 모름)
    //           Slots · Polish · Refine · ArkGems = "From", Engravings = "BookFrom" · "SlotFrom", ArkCores = "GradeFrom" · "PointsFrom", 보석 = "GemStarts": [ 8, 8, ... ]
    //         (Polish의 Stage는 연마 단계를 바꾼 부위만 쓰고, 없는 예전 파일은 현재 유지)
    //         (WeaponQuality · GemTargets · Extra는 없으면 현재 유지, Extra의 빠진 칸은 현재 값 그대로, Phase2.Refine이 없는 예전 파일은 재련 현재 유지)
    //         (모르는 키 · 예전 키(팔찌 스탯 "제압" · "인내" · "숙련" 등)는 예외 없이 무시하고, 저장할 때 읽은 그대로 다시 씀)
    class CombatSimulatorStore
    {
    public:
        CombatSimulatorStore();  // 저장 파일을 읽어 설정을 준비하는 생성자

        [[nodiscard]] const CombatSimulatorSettings& GetSettings() const noexcept;  // 설정 읽기 (const)
        [[nodiscard]] CombatSimulatorSettings& GetSettings() noexcept;  // 설정 읽기 · 수정용
        [[nodiscard]] const std::optional<std::string>& GetLoadWarning() const noexcept;  // 불러올 때 생긴 경고 (없으면 값 없음)

        void Save();   // 실패하면 예외 (받는 쪽이 안내)

        // ===== 순수 변환 (파일을 읽거나 쓰지 않음 → 단위 검사에서 직접 부를 수 있음, Load · Save도 같은 함수를 씀) =====
        // 루트 JSON → 설정 (루트가 객체가 아니면 std::runtime_error → 저장 파일이면 백업으로 다시 시도, 모르는 키 · 타입이 다른 칸은 건너뜀)
        [[nodiscard]] static CombatSimulatorSettings ReadSettings(const JSONValue& root);
        // 설정 + 불러온 루트 → 저장 파일 글자 (loadedRoot의 모르는 최상위 키는 읽은 그대로 뒤에 붙임, 파일이 없었으면 null 루트를 넘김)
        [[nodiscard]] static std::string BuildJSONText(const CombatSimulatorSettings& settings, const JSONValue& loadedRoot);

    private:
        void Load();   // 저장 파일 → 설정 (없거나 손상이면 기본값)

        JSONFileStore m_fileStore;  // JSON 파일 저장소 (백업 · 원자적 저장 담당)
        CombatSimulatorSettings m_settings;  // 현재 설정
        std::optional<std::string> m_loadWarning;  // 불러오기 경고 메시지
        JSONValue m_loadedRoot;  // 불러온 파일 전체 (모르는 키를 저장할 때 그대로 다시 쓰려고 보관, 파일이 없으면 null)
    };
}
