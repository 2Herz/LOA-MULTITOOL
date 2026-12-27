module LostArkMultiTool.Services.FrontierRewardStore;  // 가디언 프론티어 입력 저장소 모듈 구현 파일

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.APPConstants;              // 저장 파일 이름
import LostArkMultiTool.Core.FrontierRewardCalculator;  // 캐릭터 입력 · 단계 범위
import LostArkMultiTool.Models.FrontierRewardData;      // 택1 재료 저장 키
import LostArkMultiTool.Services.JSONFileStore;         // JSON 파일 저장소
import LostArkMultiTool.Services.JSONValue;             // JSON 값

namespace LostArkMultiTool::Services  // 서비스 네임스페이스 시작
{
    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        namespace Data = Models::FrontierRewardData;        // 보상표 (짧게 쓰기)
        namespace Calc = Core::FrontierRewardCalculator;    // 계산 (짧게 쓰기)

        constexpr std::string_view KEY_CHARACTERS{ "Characters" };  // 캐릭터 묶음 키
        constexpr std::string_view KEY_STAGE{ "Stage" };            // 가장 높은 단계 키
        constexpr std::string_view KEY_MATERIAL{ "Material" };      // 택1 재료 키

        constexpr std::string_view INVALID_FORMAT_TEXT{ "가디언 프론티어 저장 파일 형식이 올바르지 않습니다." };  // 구조가 다를 때 (백업으로 다시 시도)

        // 저장된 캐릭터 한 명 → 입력 (빠진 값 · 이상한 값은 기본값)
        [[nodiscard]] Calc::CharacterInput ReadInput(const JSONValue& value) noexcept  // 저장된 캐릭터 한 명 → 입력 (빠진 값 · 이상한 값은 기본값)
        {
            Calc::CharacterInput input;                                             // 0단계 · 장비 재료에서 시작
            const double stage{ value.FindMember(KEY_STAGE).GetNumber() };          // 단계 (숫자가 아니면 0)
            if (std::isfinite(stage)) input.m_stage = static_cast<int>(std::clamp(stage, static_cast<double>(Data::NO_STAGE), static_cast<double>(Data::MAX_STAGE)));  // 0 ~ 15로 자른 뒤 변환
            if (const std::optional<Data::MaterialKind> material{ Data::ParseMaterialKey(value.FindMember(KEY_MATERIAL).GetString()) }; material.has_value()) input.m_material = *material;  // 아는 키만
            return input;                                                           // 읽은 입력
        }

        // 입력 → 저장할 캐릭터 한 명
        [[nodiscard]] JSONValue WriteInput(const Calc::CharacterInput& input)  // 입력 → 저장할 캐릭터 한 명
        {
            std::vector<std::string> keys{ std::string{ KEY_STAGE }, std::string{ KEY_MATERIAL } };         // 키
            std::vector<JSONValue> values;                                                                  // 값 (키와 같은 순서)
            values.push_back(JSONValue::CreateNumber(static_cast<double>(input.m_stage)));                  // 단계
            values.push_back(JSONValue::CreateString(std::string{ Data::GetMaterialKey(input.m_material) }));  // 택1 재료
            return JSONValue::CreateObject(std::move(keys), std::move(values));                             // 객체로
        }
    }

    FrontierRewardStore::FrontierRewardStore()  // 저장 파일을 읽어 준비
        : FrontierRewardStore{ Core::APPConstants::FRONTIER_REWARD_DATA_FILE_NAME }  // 사용자 데이터 폴더의 저장 파일
    {
    }

    FrontierRewardStore::FrontierRewardStore(std::string_view fileName)  // 파일을 지정해서 준비
        : m_fileStore{ fileName }  // 상대 이름이면 사용자 데이터 폴더, 전체 경로면 그 파일
    {
        Load();  // 저장 파일 읽기
    }

    Calc::CharacterInput FrontierRewardStore::GetInput(std::string_view characterName) const  // 캐릭터 입력 (저장한 적이 없으면 0단계 · 장비 재료)
    {
        const auto found{ m_inputs.find(characterName) };                             // 이름으로 찾기
        return found != m_inputs.end() ? found->second : Calc::CharacterInput{};      // 없으면 기본값
    }

    void FrontierRewardStore::SetInput(const std::string& characterName, const Calc::CharacterInput& input)  // 캐릭터 입력 바꾸기 (단계는 0 ~ 15로 맞춤, 저장은 Save)
    {
        Calc::CharacterInput stored{ input };                    // 보관할 값
        stored.m_stage = Calc::ClampStage(input.m_stage);        // 범위 안으로
        m_inputs.insert_or_assign(characterName, stored);        // 넣거나 바꾸기
    }

    const std::optional<std::string>& FrontierRewardStore::GetLoadWarning() const noexcept  // 불러올 때 생긴 경고 (없으면 nullopt)
    {
        return m_loadWarning;  // 불러오기 경고
    }

    void FrontierRewardStore::Load()  // 저장 파일 → 입력
    {
        // 변환이 끝까지 성공한 파일만 반영 (실패하면 백업으로 다시 시도, 둘 다 없으면 빈 상태)
        InputMap loadedInputs;  // 변환에 성공한 입력
        JSONValue loadedRoot;   // 변환에 성공한 파일 전체
        JSONLoadResult result{ m_fileStore.Load([&loadedInputs, &loadedRoot](const JSONValue& root)  // 파일 저장소가 읽어 준 루트를 변환
        {
            const JSONValue& characters{ root.FindMember(KEY_CHARACTERS) };  // 캐릭터 묶음
            if (root.GetType() != JSONType::OBJECT_VALUE || characters.GetType() != JSONType::OBJECT_VALUE) throw std::runtime_error{ std::string{ INVALID_FORMAT_TEXT } };  // 구조가 다르면 손상으로 처리

            InputMap inputs;                                                  // 새로 읽은 입력
            const std::vector<std::string>& names{ characters.GetKeys() };    // 캐릭터 이름
            const std::vector<JSONValue>& values{ characters.GetValues() };   // 캐릭터 값
            for (std::size_t index{}; index < names.size() && index < values.size(); ++index) inputs.insert_or_assign(names[index], ReadInput(values[index]));  // 캐릭터마다
            loadedInputs = std::move(inputs);                                 // 변환 성공
            loadedRoot = root;                                                // 모르는 키를 다시 쓰려고 보관
        }) };  // 불러오기 끝

        m_loadWarning = std::move(result.m_warning);  // 경고 보관
        m_inputs = std::move(loadedInputs);           // 입력 반영
        m_loadedRoot = std::move(loadedRoot);         // 파일 전체 반영
    }

    void FrontierRewardStore::Save()  // 파일에 저장 (실패하면 예외 → 받는 쪽이 안내)
    {
        std::vector<std::string> names;          // 캐릭터 이름
        std::vector<JSONValue> characters;       // 캐릭터 값 (이름과 같은 순서)
        for (const auto& [name, input] : m_inputs)  // 원정대에서 빠진 캐릭터도 모두
        {
            names.push_back(name);                      // 이름
            characters.push_back(WriteInput(input));    // 값
        }

        std::vector<std::string> keys{ std::string{ KEY_CHARACTERS } };                              // 최상위 키
        std::vector<JSONValue> values;                                                               // 최상위 값
        values.push_back(JSONValue::CreateObject(std::move(names), std::move(characters)));          // 캐릭터 묶음

        // 모르는 최상위 키는 읽은 그대로 다시 씀 (다른 버전이 넣은 값을 지우지 않음)
        const std::vector<std::string>& loadedKeys{ m_loadedRoot.GetKeys() };                        // 불러온 키
        const std::vector<JSONValue>& loadedValues{ m_loadedRoot.GetValues() };                      // 불러온 값
        for (std::size_t index{}; index < loadedKeys.size() && index < loadedValues.size(); ++index)  // 키마다
        {
            if (loadedKeys[index] == KEY_CHARACTERS) continue;  // 직접 쓰는 키는 건너뜀
            keys.push_back(loadedKeys[index]);                  // 모르는 키
            values.push_back(loadedValues[index]);              // 모르는 값
        }

        m_fileStore.Save(WriteJSONText(JSONValue::CreateObject(std::move(keys), std::move(values))));  // 원자적으로 저장
    }
}
