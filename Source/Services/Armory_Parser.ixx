export module LostArkMultiTool.Services.ArmoryParser;  // 무기고 해석기 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Models.CharacterArmory;  // 캐릭터 무기고 모델 모듈 가져오기
import LostArkMultiTool.Models.CombatExtraState;  // 추가 장착 상태 모델 모듈 가져오기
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

// 모듈 내부 선언 (내보내지 않음 → 이 모듈의 구현 파일끼리만 씀)
namespace LostArkMultiTool::Services::ArmoryText  // 툴팁 글자 도구 네임스페이스 시작
{
    // ===== 구현 파일들이 함께 쓰는 글자 =====
    inline constexpr char TEXT_SEPARATOR{ '\n' };  // 줄 구분 글자
    inline constexpr char SPACE_CHARACTER{ ' ' };  // 공백 글자
    inline constexpr char PERCENT_CHARACTER{ '%' };                               // 수치 뒤 퍼센트 기호
    inline constexpr std::string_view SKIPPED_BEFORE_NUMBER{ " \t+" };  // 숫자 앞에서 건너뛸 글자들
    inline constexpr std::string_view LEVEL_MARK{ "Lv." };  // 레벨 표시 글자
    inline constexpr std::string_view POLISH_STAGE_MARKER{ "[연마]" };        // 툴팁 "[연마] 2단계" (연마 단계는 툴팁에서만 읽힘, EnhanceTier는 연마가 아님)
    inline constexpr std::string_view BRACELET_TYPE{ "팔찌" };  // 팔찌 장비 종류 이름
    inline constexpr std::string_view BRACELET_HEADER{ "팔찌 효과" };            // 팔찌 스탯 · 옵션 상자 제목

    // "1,764.17" · "1764.17" → 숫자 (쉼표는 무시, 읽을 수 없으면 nullopt)
    [[nodiscard]] std::optional<double> ParseDecimal(std::string_view text);

    // <...> 태그를 지운 글자 (태그 자리는 공백 하나 → "+123<BR>힘" 같은 글자가 붙지 않게)
    [[nodiscard]] std::string StripTags(std::string_view text);

    // 표시 위치 뒤의 첫 정수 (공백 · '+'는 건너뜀, 쉼표는 무시, 숫자가 없으면 nullopt)
    [[nodiscard]] std::optional<long long> ReadNumberAt(std::string_view text, std::size_t position);

    // 위치 바로 앞에 붙은 정수 (공백은 건너뜀, 쉼표는 무시, 숫자가 없으면 nullopt)
    [[nodiscard]] std::optional<long long> ReadNumberBefore(std::string_view text, std::size_t end);

    // 표시 글자 뒤의 숫자 (표시가 없으면 nullopt)
    [[nodiscard]] std::optional<long long> ReadNumberAfter(std::string_view text, std::string_view marker, std::size_t from, std::size_t until);

    // HTML 글자를 <br> 기준으로 줄 나누기 (대소문자 무시, 태그는 그대로 남김)
    [[nodiscard]] std::vector<std::string> SplitBreaks(std::string_view html);

    // 한 줄 HTML → 태그를 지우고 공백을 정리한 글자
    [[nodiscard]] std::string CleanLine(std::string_view htmlLine);

    // V11 효과 상자 본문(HTML) → 효과 줄들 ("스킬 피해 +0.37%" · "힘 / 민첩 / 지능 +4250", 수치를 못 읽은 줄은 건너뜀, 상자가 없으면 빈 목록)
    [[nodiscard]] std::vector<Models::GearEffectLine> ReadEffectLines(const std::string* body);

    // 글자 속 "[이름] ... Lv.N" 모음 (스톤 각인 · 아크 그리드 젬 효과), Lv.이 따라오지 않는 대괄호는 건너뜀
    [[nodiscard]] std::vector<std::pair<std::string, int>> FindLevelTags(std::string_view text);

    // 글자 속 정수들을 순서대로 ("6랭크 27레벨" → 6, 27)
    [[nodiscard]] std::vector<int> ExtractIntegers(std::string_view text);

    // 악세서리: 연마 효과 상자의 줄들 → 옵션 문구
    void ParseAccessoryOptions(const std::string* body, Models::AccessoryState& accessory);

    // 팔찌: 고정 줄(스탯 · 고정 옵션)과 바꿀 수 있는 옵션 줄 → 스탯 4개 · 옵션 4개
    // 옵션 하나가 문장 여러 줄이면 아이콘이 없는 다음 줄들을 앞 옵션에 이어 붙임
    void ParseBracelet(const std::string* body, Models::ExtraState& extra);

    // 스톤: 툴팁 글자의 "[각인] Lv.N" 앞 두 줄 (세 번째는 감소 각인)
    void ParseStone(std::string_view strippedText, Models::ExtraState& extra);

    // 태그를 지운 장비 툴팁에서 재련 · 연마 · 위상 단계, 아이템 레벨 · 티어, 공격 증폭력, 보주 효과 읽기
    void ReadGearStages(std::string_view text, Models::GearItem& item);

    // 태그를 지운 장비 툴팁에서 주스탯 · 무기 공격력 읽기
    void ReadGearStats(std::string_view text, bool isWeapon, Models::GearItem& item);
}
