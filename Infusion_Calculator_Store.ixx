export module LostArkMultiTool.Services.InfusionCalculatorStore;  // 마력 주입 계산기 저장소 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Services.InfusionCalculator;  // 계산 입력 (저장 내용)
import LostArkMultiTool.Services.JSONFileStore;       // JSON 파일 저장소 (백업 · 원자적 저장)
import LostArkMultiTool.Services.JSONValue;           // JSON 값 (불러온 파일 전체 보관)

export namespace LostArkMultiTool::Services  // 서비스 네임스페이스 내보내기 시작
{
    inline constexpr std::string_view INFUSION_CALCULATOR_DATA_FILE_NAME{ "InfusionCalculatorData.json" };   // 저장 파일 이름 (사용자 데이터 폴더 기준, 멀티툴 전용 새 파일)

    // 마력 주입 계산기 저장소 (InfusionCalculatorData.json)
    // 형식: { "Group": "ACCESSORY", "PartCount": 6, "CurrentPhase": 1, "CurrentExp": 0, "TargetPhase": 11,
    //         "Kinds": [ "스킬 위력" ], "MinGrade": "상급", "LineCount": 1, "UseTransmute": true, "OwnedControllers": 0, "IsSupporter": false }
    //         (빠진 키는 기본값, 숫자는 범위 안으로 맞춤, 모르는 종류 · 등급 이름은 무시)
    //         (모르는 최상위 키는 예외 없이 무시하고, 저장할 때 읽은 그대로 다시 씀 → 다른 버전이 넣은 값 · 사용자 데이터를 지우지 않음)
    class InfusionCalculatorStore
    {
    public:
        InfusionCalculatorStore();  // 저장 파일을 읽어 입력을 준비 (없거나 손상이면 기본값)

        [[nodiscard]] const InfusionCalculator::InfusionRequest& GetRequest() const noexcept;   // 저장된 입력
        void SetRequest(const InfusionCalculator::InfusionRequest& request);                    // 입력 바꾸기 (저장은 Save)
        [[nodiscard]] const std::optional<std::string>& GetLoadWarning() const noexcept;        // 불러올 때 생긴 경고 (없으면 nullopt)

        void Save();   // 파일에 저장 (실패하면 예외 → 받는 쪽이 안내)

    private:
        void Load();   // 저장 파일 → 입력

        JSONFileStore m_fileStore;                       // 파일 저장소 (백업 · 원자적 저장 담당)
        InfusionCalculator::InfusionRequest m_request;   // 지금 입력
        std::optional<std::string> m_loadWarning;        // 불러오기 경고
        JSONValue m_loadedRoot;                          // 불러온 파일 전체 (모르는 키를 저장할 때 다시 쓰려고 보관, 파일이 없으면 null)
    };
}
