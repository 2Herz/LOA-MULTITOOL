export module LostArkMultiTool.Services.FrontierRewardStore;  // 가디언 프론티어 입력 저장소 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.FrontierRewardCalculator;  // 캐릭터 입력 (저장 내용)
import LostArkMultiTool.Services.JSONFileStore;         // JSON 파일 저장소 (백업 · 원자적 저장)
import LostArkMultiTool.Services.JSONValue;             // JSON 값 (불러온 파일 전체 보관)

export namespace LostArkMultiTool::Services  // 서비스 네임스페이스 내보내기 시작
{
    // 가디언 프론티어 입력 저장소 (FrontierRewardData.json)
    // 형식: { "DataVersion": 1, "Characters": { "캐릭터 이름": { "Stage": 15, "Material": "EQUIPMENT" } } }
    //   원정대 목록은 저장하지 않음 (귀속재료 계산기의 목록을 함께 씀)
    //   원정대에서 빠진 캐릭터의 값도 지우지 않음 → 다시 들어오면 그대로 보임
    //   모르는 최상위 키는 저장할 때 읽은 그대로 다시 씀
    class FrontierRewardStore   // 프론티어 입력 저장소
    {
    public:
        FrontierRewardStore();  // 저장 파일을 읽어 준비 (없으면 빈 상태)
        explicit FrontierRewardStore(std::string_view fileName);  // 파일을 지정해서 준비 (전체 경로도 됨, 자체 검사가 임시 폴더에서 씀)

        [[nodiscard]] Core::FrontierRewardCalculator::CharacterInput GetInput(std::string_view characterName) const;             // 캐릭터 입력 (저장한 적이 없으면 0단계 · 장비 재료)
        void SetInput(const std::string& characterName, const Core::FrontierRewardCalculator::CharacterInput& input);            // 캐릭터 입력 바꾸기 (단계는 0 ~ 15로 맞춤, 저장은 Save)
        [[nodiscard]] const std::optional<std::string>& GetLoadWarning() const noexcept;                                          // 불러올 때 생긴 경고 (없으면 nullopt)

        void Save();  // 파일에 저장 (실패하면 예외 → 받는 쪽이 안내)

    private:
        using InputMap = std::map<std::string, Core::FrontierRewardCalculator::CharacterInput, std::less<>>;  // 캐릭터 이름(UTF-8) → 입력

        void Load();  // 저장 파일 → 입력

        JSONFileStore m_fileStore;                 // 파일 저장소 (백업 · 원자적 저장 담당)
        InputMap m_inputs;                         // 모든 캐릭터 입력 (원정대에서 빠진 캐릭터 포함)
        std::optional<std::string> m_loadWarning;  // 불러오기 경고
        JSONValue m_loadedRoot;                    // 불러온 파일 전체 (모르는 키를 다시 쓰려고 보관, 파일이 없으면 null)
    };
}
