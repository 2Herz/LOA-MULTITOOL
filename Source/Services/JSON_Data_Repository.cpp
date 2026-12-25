module LostArkMultiTool.Services.JSONDataRepository;

import std;
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Core.LocalTime;
import LostArkMultiTool.Models.Character;
import LostArkMultiTool.Models.ItemData;
import LostArkMultiTool.Models.UserData;
import LostArkMultiTool.Services.JSONFileStore;
import LostArkMultiTool.Services.JSONValue;

namespace LostArkMultiTool::Services
{
    namespace
    {
        // ===== 저장 파일 키 이름 (원본 C# 저장 파일과 같아야 옛 기록을 그대로 읽음) =====
        constexpr std::string_view KEY_CHARACTERS{ "Characters" };
        constexpr std::string_view KEY_HISTORY{ "History" };
        constexpr std::string_view KEY_CLASS_NAME{ "ClassName" };
        constexpr std::string_view KEY_ITEM_LEVEL{ "ItemLevel" };
        constexpr std::string_view KEY_MATERIALS{ "Materials" };
        constexpr std::string_view KEY_TOP_QTY{ "TopQty" };
        constexpr std::string_view KEY_BOTTOM_QTY{ "BottomQty" };
        constexpr std::string_view KEY_PREVIOUS_TOP_QTY{ "PrevTopQty" };         // 멀티툴에서 추가 (원본 파일에는 없음 → 없으면 현재 수량)
        constexpr std::string_view KEY_PREVIOUS_BOTTOM_QTY{ "PrevBottomQty" };

        constexpr std::string_view STRUCTURE_ERROR_MESSAGE{ "저장 파일 구조가 올바르지 않습니다." };

        // ===== 읽기: JSONValue 트리 → 모델 (구조가 어긋나면 예외 → JSONFileStore가 손상으로 처리) =====
        [[noreturn]] void ThrowStructureError()
        {
            throw std::runtime_error{ std::string{ STRUCTURE_ERROR_MESSAGE } };
        }

        // 없는 키도 FindMember가 null을 돌려주므로 "없음"과 "null"은 같은 취급 (원본 C# 기본값과 같음)
        bool IsNullOrMissing(const JSONValue& value) noexcept
        {
            return value.GetType() == JSONType::NULL_VALUE;
        }

        void RequireType(const JSONValue& value, JSONType expected)
        {
            if (value.GetType() != expected) ThrowStructureError();
        }

        // 숫자 멤버 읽기 (없거나 null이면 기본값, 숫자가 아니면 구조 오류)
        double ReadNumberMember(const JSONValue& object, std::string_view key, double fallback)
        {
            const JSONValue& value{ object.FindMember(key) };
            if (IsNullOrMissing(value)) return fallback;

            RequireType(value, JSONType::NUMBER_VALUE);
            return value.GetNumber();
        }

        std::optional<std::string> ReadNullableString(const JSONValue& value)
        {
            if (IsNullOrMissing(value)) return std::nullopt;

            RequireType(value, JSONType::STRING_VALUE);
            return value.GetString();
        }

        Models::ItemData ReadItem(const JSONValue& itemValue)
        {
            Models::ItemData item;
            if (IsNullOrMissing(itemValue)) return item;   // null 재료는 빈 값 (원본 EnsureMaterials와 같은 결과)

            RequireType(itemValue, JSONType::OBJECT_VALUE);
            item.SetTopQty(ReadNumberMember(itemValue, KEY_TOP_QTY, item.GetTopQty()));
            item.SetBottomQty(ReadNumberMember(itemValue, KEY_BOTTOM_QTY, item.GetBottomQty()));

            // 직전 수량이 없는 옛 파일은 지금 수량 그대로 (증감 0으로 시작)
            item.SetPreviousTopQty(ReadNumberMember(itemValue, KEY_PREVIOUS_TOP_QTY, item.GetTopQty()));
            item.SetPreviousBottomQty(ReadNumberMember(itemValue, KEY_PREVIOUS_BOTTOM_QTY, item.GetBottomQty()));
            return item;
        }

        // 2부 재료(MAT_KEYS)는 상위 · 하위 구분이 없음 → 옛 파일의 하위 수량을 상위 칸에 더해 수량 하나로 합침
        // (TopQty = 합계 · BottomQty = 0으로 다시 저장되므로 저장 형식은 그대로, 옛 버전으로 열어도 합계가 상위 칸에 보임)
        // 옛 재료(LEGACY_MAT_KEYS: 1부 결정 / 운명 재료 등)는 상위 · 하위가 서로 다른 아이템이라 합치지 않음 (읽은 그대로 보존만 함, v1.15.0부터 재련 시뮬레이터는 2부 키만 불러옴)
        void MergeTierQuantity(Models::ItemData& item) noexcept
        {
            constexpr double EMPTY_QUANTITY{ 0.0 };                                             // 비운 하위 칸
            item.SetTopQty(item.GetTopQty() + item.GetBottomQty());                             // 수량 = 상위 + 하위
            item.SetBottomQty(EMPTY_QUANTITY);                                                  // 하위 칸 비움
            item.SetPreviousTopQty(item.GetPreviousTopQty() + item.GetPreviousBottomQty());     // 직전 수량도 같은 방식
            item.SetPreviousBottomQty(EMPTY_QUANTITY);                                          // 하위 직전 칸 비움
        }

        std::unordered_map<std::string, Models::ItemData> ReadMaterials(const JSONValue& materialsValue)
        {
            std::unordered_map<std::string, Models::ItemData> materials;
            if (IsNullOrMissing(materialsValue)) return materials;

            RequireType(materialsValue, JSONType::OBJECT_VALUE);
            for (const auto& [key, value] : std::views::zip(materialsValue.GetKeys(), materialsValue.GetValues()))
            {
                Models::ItemData item{ ReadItem(value) };                                                     // 저장된 그대로 읽기
                const bool isCurrentMaterial{ !key.empty() && std::ranges::contains(Core::APPConstants::MAT_KEYS, std::string_view{ key }) };   // 2부 표 재료인지
                if (isCurrentMaterial) MergeTierQuantity(item);                                               // 2부 재료만 수량 하나로 합침
                materials.insert_or_assign(key, item);                                                        // 재료 저장
            }
            return materials;
        }

        Models::Character ReadCharacter(const JSONValue& characterValue)
        {
            Models::Character character;   // 생성자가 전체 재료 키를 채움
            if (IsNullOrMissing(characterValue)) return character;   // null 캐릭터는 새 캐릭터로 (원본과 같음)

            RequireType(characterValue, JSONType::OBJECT_VALUE);
            character.SetClassName(ReadNullableString(characterValue.FindMember(KEY_CLASS_NAME)));
            character.SetItemLevel(ReadNumberMember(characterValue, KEY_ITEM_LEVEL, character.GetItemLevel()));
            character.SetMaterials(ReadMaterials(characterValue.FindMember(KEY_MATERIALS)));   // 빠진 재료 키는 SetMaterials가 채움
            return character;
        }

        // 루트 → 모델 변환은 JSONDataRepository::ReadUserData (검사에서도 부를 수 있게 클래스 정적 함수로 내보냄, 아래 정의)

        // ===== 쓰기: 모델 → JSONValue 트리 (따옴표 · 이스케이프 · 들여쓰기는 WriteJSONText = nlohmann/json이 처리) =====
        JSONValue BuildItem(const Models::ItemData& item)
        {
            std::vector<std::string> keys{                     // 재료 한 개의 키 (기존 파일과 같은 순서)
                std::string{ KEY_TOP_QTY },                    // 상위 수량
                std::string{ KEY_BOTTOM_QTY },                 // 하위 수량
                std::string{ KEY_PREVIOUS_TOP_QTY },           // 직전 상위 수량
                std::string{ KEY_PREVIOUS_BOTTOM_QTY }         // 직전 하위 수량
            };
            std::vector<JSONValue> values{                     // 키와 같은 순서의 값
                JSONValue::CreateNumber(item.GetTopQty()),             // 상위 수량 (2부 재료는 수량 합계)
                JSONValue::CreateNumber(item.GetBottomQty()),          // 하위 수량 (2부 재료는 항상 0)
                JSONValue::CreateNumber(item.GetPreviousTopQty()),     // 직전 상위 수량
                JSONValue::CreateNumber(item.GetPreviousBottomQty())   // 직전 하위 수량
            };
            return JSONValue::CreateObject(std::move(keys), std::move(values));   // 재료 객체
        }

        JSONValue BuildMaterials(const Models::Character& character)
        {
            std::vector<std::string> keys;     // 재료 키들 (MAT_KEYS 순서)
            std::vector<JSONValue> values;     // 재료 값들
            for (const std::string_view key : Core::APPConstants::MAT_KEYS)   // 정해진 재료 순서대로
            {
                if (key.empty()) continue;                                    // 빈 칸은 건너뜀 (기존과 같음)

                keys.emplace_back(key);                                       // 재료 키
                values.push_back(BuildItem(character.GetMaterial(key)));      // 재료 값
            }

            // 옛 재료 (1부 재료 · 운파, 2부 표에는 없음): 옛 파일에서 읽은 수량이 남아 있으면 지우지 않고 그대로 다시 저장
            for (const std::string_view key : Core::APPConstants::LEGACY_MAT_KEYS)   // 옛 재료 키마다
            {
                const Models::ItemData& item{ character.GetMaterial(key) };   // EnsureMaterials가 항상 채워 둔 값
                const bool hasValue{ item.GetTopQty() != 0.0 || item.GetBottomQty() != 0.0
                    || item.GetPreviousTopQty() != 0.0 || item.GetPreviousBottomQty() != 0.0 };   // 기록된 수량이 있는지
                if (!hasValue) continue;                                      // 빈 값은 새로 쓰지 않음 (새 파일에 옛 키가 생기지 않게)

                keys.emplace_back(key);                                       // 재료 키
                values.push_back(BuildItem(item));                            // 재료 값 (읽은 그대로)
            }
            return JSONValue::CreateObject(std::move(keys), std::move(values));   // 재료 묶음 객체 (비면 "{}")
        }

        JSONValue BuildCharacter(const Models::Character& character)
        {
            const std::optional<std::string>& className{ character.GetClassName() };   // 직업 (없으면 null)
            std::vector<std::string> keys{                     // 캐릭터 키 (기존 파일과 같은 순서)
                std::string{ KEY_CLASS_NAME },                 // 직업
                std::string{ KEY_ITEM_LEVEL },                 // 아이템 레벨
                std::string{ KEY_MATERIALS }                   // 재료 묶음
            };
            std::vector<JSONValue> values;                     // 키와 같은 순서의 값
            values.push_back(className.has_value() ? JSONValue::CreateString(*className) : JSONValue{});   // 직업 문자열 또는 null
            values.push_back(JSONValue::CreateNumber(character.GetItemLevel()));                            // 아이템 레벨
            values.push_back(BuildMaterials(character));                                                    // 재료 묶음
            return JSONValue::CreateObject(std::move(keys), std::move(values));                             // 캐릭터 객체
        }

        JSONValue BuildCharacters(const Models::UserData& data)
        {
            const auto& characters{ data.GetCharacters() };   // 이름 → 캐릭터

            // 저장 순서를 고정하려고 이름순 정렬
            std::vector<std::string_view> names;                                   // 정렬할 이름들
            names.reserve(characters.size());                                      // 캐릭터 수만큼 확보
            for (const auto& entry : characters) names.push_back(entry.first);     // 이름 모음
            std::sort(names.begin(), names.end());                                 // 이름순

            std::vector<std::string> keys;     // 캐릭터 이름들
            std::vector<JSONValue> values;     // 캐릭터 값들
            keys.reserve(names.size());        // 캐릭터 수만큼 확보
            values.reserve(names.size());      // 캐릭터 수만큼 확보
            for (const std::string_view name : names)   // 이름순으로
            {
                keys.emplace_back(name);                                                  // 이름
                values.push_back(BuildCharacter(characters.at(std::string{ name })));      // 캐릭터
            }
            return JSONValue::CreateObject(std::move(keys), std::move(values));   // 캐릭터 묶음 객체 (비면 "{}")
        }

        JSONValue BuildHistory(const Models::UserData& data)
        {
            std::vector<std::string> keys;     // 날짜들
            std::vector<JSONValue> values;     // 그날 자산들
            for (const auto& entry : data.GetHistory())   // std::map이라 이미 날짜순
            {
                keys.push_back(entry.first);                             // 날짜
                values.push_back(JSONValue::CreateNumber(entry.second)); // 자산
            }
            return JSONValue::CreateObject(std::move(keys), std::move(values));   // 기록 객체 (비면 "{}")
        }

        // 모델 → 저장 글자 변환은 JSONDataRepository::BuildJSONText (검사에서도 부를 수 있게 클래스 정적 함수로 내보냄, 아래 정의)
    }

    // 루트 JSON → 모델 (예전 익명 네임스페이스 함수 그대로 옮김, 동작 같음 / 구조가 어긋나면 예외 → JSONFileStore가 손상으로 처리)
    Models::UserData JSONDataRepository::ReadUserData(const JSONValue& root)
    {
        RequireType(root, JSONType::OBJECT_VALUE);   // 루트는 객체여야 함

        std::unordered_map<std::string, Models::Character> characters;     // 이름 → 캐릭터
        const JSONValue& charactersValue{ root.FindMember(KEY_CHARACTERS) };   // "Characters" 묶음
        if (!IsNullOrMissing(charactersValue))                              // 있으면 읽음 (없거나 null이면 빈 목록)
        {
            RequireType(charactersValue, JSONType::OBJECT_VALUE);           // 캐릭터 묶음은 객체
            for (const auto& [name, value] : std::views::zip(charactersValue.GetKeys(), charactersValue.GetValues()))   // 캐릭터마다
            {
                characters.insert_or_assign(name, ReadCharacter(value));     // 캐릭터 읽기 (재료 키 포함)
            }
        }

        std::map<std::string, double> history;                              // 날짜 → 자산
        const JSONValue& historyValue{ root.FindMember(KEY_HISTORY) };      // "History" 묶음
        if (!IsNullOrMissing(historyValue))                                 // 있으면 읽음
        {
            RequireType(historyValue, JSONType::OBJECT_VALUE);              // 기록 묶음은 객체
            for (const auto& [date, value] : std::views::zip(historyValue.GetKeys(), historyValue.GetValues()))   // 날짜마다
            {
                RequireType(value, JSONType::NUMBER_VALUE);                 // 자산은 숫자
                history.insert_or_assign(date, value.GetNumber());          // 기록 저장
            }
        }

        Models::UserData data;                       // 결과 모델
        data.SetCharacters(std::move(characters));   // 캐릭터 반영
        data.SetHistory(std::move(history));         // 기록 반영
        return data;                                 // 모델 반환
    }

    // 모델 → 저장 파일 글자 (예전 익명 네임스페이스 함수 그대로 옮김, 동작 같음)
    std::string JSONDataRepository::BuildJSONText(const Models::UserData& data)
    {
        std::vector<std::string> keys{ std::string{ KEY_CHARACTERS }, std::string{ KEY_HISTORY } };   // 최상위 키 (기존 파일과 같은 순서)
        std::vector<JSONValue> values;              // 최상위 값
        values.push_back(BuildCharacters(data));    // 캐릭터 묶음
        values.push_back(BuildHistory(data));       // 자산 기록
        return WriteJSONText(JSONValue::CreateObject(std::move(keys), std::move(values)));   // 2칸 들여쓰기 + 끝 줄바꿈 (nlohmann/json 출력)
    }

    JSONDataRepository::JSONDataRepository()
        // 예전 버전은 실행 파일 폴더에 저장했음 → 사용자 데이터 폴더에 파일이 없으면 그 파일을 한 번 가져옴
        : m_fileStore{ Core::APPConstants::ROSTER_DATA_FILE_NAME, { Core::APPConstants::GetDataFilePath(Core::APPConstants::ROSTER_DATA_FILE_NAME) }, NO_FORMAT_VERSION }   // 원본 C# 프로그램과 같은 파일이라 형식 번호를 넣지 않음
    {
        // 변환이 끝까지 성공한 파일만 반영 (중간에 실패하면 loaded는 그대로 → 백업 파일로 다시 시도)
        std::optional<Models::UserData> loaded;
        JSONLoadResult result{ m_fileStore.Load([&loaded](const JSONValue& root) {
            Models::UserData data{ ReadUserData(root) };
            data.MigrateLegacyHistory(Core::LocalTime::GetLocalToday());
            loaded = std::move(data);
        }) };
        m_loadWarning = std::move(result.m_warning);

        m_data = loaded.has_value() ? std::move(*loaded) : Models::UserData{};

        // 캐릭터가 하나도 없으면 기본 캐릭터 추가 (원본과 같음)
        if (m_data.GetCharacters().empty())
        {
            auto characters{ m_data.GetCharacters() };
            characters.try_emplace(std::string{ Core::APPConstants::DEFAULT_CHARACTER_NAME }, Models::Character{});
            m_data.SetCharacters(std::move(characters));
        }

        // 가져온 기록은 바로 새 위치에 저장 (실패해도 메모리의 값은 유지 → 다음 저장 때 다시 시도, 다음 실행 때 다시 가져옴)
        if (!result.m_isImported) return;
        try
        {
            Save();
        }
        catch (const std::exception&)
        {
            // 안내는 손상 · 가져오기 문구로 이미 표시됨 (저장 실패는 다음 저장에서 사용자에게 알림)
        }
    }

    Models::UserData& JSONDataRepository::GetData()
    {
        return m_data;
    }

    const Models::UserData& JSONDataRepository::GetData() const
    {
        return m_data;
    }

    const std::optional<std::string>& JSONDataRepository::GetLoadWarning() const noexcept
    {
        return m_loadWarning;
    }

    void JSONDataRepository::Save()
    {
        m_fileStore.Save(BuildJSONText(m_data));
    }
}