export module LostArkMultiTool.Services.ArmoryParser;  // 무기고 해석기 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Models.CharacterArmory;  // 캐릭터 무기고 모델 모듈 가져오기
import LostArkMultiTool.Services.JSONValue;  // JSON 값 모듈 가져오기

export namespace LostArkMultiTool::Services  // 서비스 네임스페이스 내보내기 시작
{
    // 무기고 응답 글자가 JSON 형식이 아닐 때 (BOM · 문법 오류 · 숫자 넘침, 문구는 ParseJSONText와 같음)
    class ArmoryFormatError : public std::runtime_error  // 형식 오류만 따로 잡을 수 있게 runtime_error를 이어받음
    {
    public:  // 공개 영역
        using std::runtime_error::runtime_error;  // runtime_error 생성자를 그대로 씀
    };

    // 무기고 응답 해석 (API /armories/characters/{이름}, 필터 없는 통합 응답)
    // ArmoryProfile · ArmoryEquipment · 보석(V10 ArmoryGem / V11 ArmorySkills[].DamageGem · HasteGem) · 각인 · 아바타 · 아크 패시브 · 아크 그리드를 읽음
    // 장비 툴팁(JSON 문자열)은 태그를 지운 글자에서 값을 찾음
    // 없는 캐릭터(응답이 null · 프로필 없음)면 std::runtime_error ("캐릭터를 찾을 수 없어요")
    // 응답 글자를 nlohmann 트리로 바로 읽음 (JSONValue 복사 없음), JSON 형식이 아니면 ArmoryFormatError (빈 글자도 형식 오류)
    [[nodiscard]] Models::CharacterArmory ParseArmory(std::string_view jsonText);

    // 예전 경로 호환 (이미 JSONValue로 읽은 응답, Self_Test가 사용) → 내부에서 글자로 바꿔 위 함수와 같은 해석기로 처리
    [[nodiscard]] Models::CharacterArmory ParseArmory(const JSONValue& root);

    // 장비 툴팁 하나에서 재련 · 품질 · 능력치 · 연마 · 마력 주입 위상 읽기
    // 기본 효과의 무기 공격력은 늘 읽음 (V11 완갑 · 인장 · 성물), isWeapon이면 기본 효과가 없을 때 툴팁 전체에서 한 번 더 찾음
    // item.m_type이 "팔찌"이고 1부 "팔찌 효과" 묶음이 있으면 툴팁 전체의 주스탯 합 (V11 팔찌는 기본 효과 값)
    // V11: 마력 주입 효과 줄 · 연마 효과 줄 · 위상 기본 효과 · 공격 증폭력도 읽음
    void ParseGearTooltip(std::string_view tooltip, bool isWeapon, Models::GearItem& item);
}
