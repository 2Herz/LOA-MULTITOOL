export module LostArkMultiTool.Views.RosterProvider;  // 원정대 목록 제공 인터페이스 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Models.Character;  // 저장된 캐릭터 (직업 · 레벨) 가져오기

// 원정대 목록을 빌려주는 좁은 인터페이스 (귀속재료 계산기가 구현, 화면 인식이 현재 캐릭터 비교에 씀)
// 화면 인식은 계산기 구체 클래스를 모르고 이 함수들만 앎 → 계산기 탭 화면 · 시세 쪽 변경이 화면 인식으로 번지지 않음
export namespace LostArkMultiTool::Views  // 화면 네임스페이스 내보내기 시작
{
    // 원정대 목록 제공자
    class RosterProvider
    {
    public:
        virtual ~RosterProvider();  // 가상 소멸자 (정의는 .cpp)

        [[nodiscard]] virtual const std::vector<std::string>& GetRosterNames() const noexcept = 0;        // 캐릭터 선택 순서의 이름 (UTF-8)
        [[nodiscard]] virtual std::uint64_t GetRosterRevision() const noexcept = 0;                      // 목록을 다시 만들 때마다 바뀌는 번호
        [[nodiscard]] virtual const Models::Character* FindCharacter(const std::string& name) const = 0;  // 저장된 캐릭터 (없으면 nullptr)
        [[nodiscard]] virtual bool IsRosterSyncing() const noexcept = 0;                                 // 원정대 불러오는 중
        virtual void RefreshRoster(const std::wstring& mainCharacterName) = 0;                           // 이 캐릭터 기준으로 원정대 다시 받기 ([갱신])
    };
}
