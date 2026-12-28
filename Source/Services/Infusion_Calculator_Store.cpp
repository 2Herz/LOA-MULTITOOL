module LostArkMultiTool.Services.InfusionCalculatorStore;  // 마력 주입 계산기 저장소 모듈 구현 파일

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Models.CombatPhaseData;       // 옵션 종류 · 등급 이름 (저장 파일에 이름으로 기록)
import LostArkMultiTool.Models.InfusionData;          // 확률표 순서 · 묶음 저장 키
import LostArkMultiTool.Services.InfusionCalculator;  // 계산 입력 · 범위 맞추기
import LostArkMultiTool.Services.JSONFileStore;       // JSON 파일 저장소
import LostArkMultiTool.Services.JSONValue;           // JSON 값

namespace LostArkMultiTool::Services  // 서비스 네임스페이스 시작
{
    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        namespace PhaseData = Models::CombatPhaseData;   // 옵션 종류 · 등급 (짧게 쓰기)
        namespace Data = Models::InfusionData;           // 확률표 · 묶음 (짧게 쓰기)
        using InfusionCalculator::InfusionRequest;       // 계산 입력 (짧게 쓰기)

        // ===== JSON 키 =====
        constexpr std::string_view KEY_GROUP{ "Group" };                     // 부위 종류 ("RELIC" · "ACCESSORY")
        constexpr std::string_view KEY_PART_COUNT{ "PartCount" };            // 부위 수
        constexpr std::string_view KEY_CURRENT_PHASE{ "CurrentPhase" };      // 현재 위상
        constexpr std::string_view KEY_CURRENT_EXP{ "CurrentExp" };          // 현재 경험치
        constexpr std::string_view KEY_TARGET_PHASE{ "TargetPhase" };        // 목표 위상
        constexpr std::string_view KEY_KINDS{ "Kinds" };                     // 노릴 옵션 종류 이름 배열
        constexpr std::string_view KEY_MIN_GRADE{ "MinGrade" };              // 최소 등급 이름
        constexpr std::string_view KEY_LINE_COUNT{ "LineCount" };            // 줄 수
        constexpr std::string_view KEY_USE_TRANSMUTE{ "UseTransmute" };      // 변성 사용
        constexpr std::string_view KEY_PHASE_TRANSMUTES{ "PhaseTransmuteCount" };   // 위상만 올릴 때 주입마다 변성 수
        constexpr std::string_view KEY_OWNED_CONTROLLERS{ "OwnedControllers" };   // 보유 제어기
        constexpr std::string_view KEY_IS_SUPPORTER{ "IsSupporter" };        // 서포터
        constexpr std::string_view KEY_OWNED_RELIC{ "OwnedRelicControllers" };           // 보유 보구 제어기
        constexpr std::string_view KEY_OWNED_ACCESSORY{ "OwnedAccessoryControllers" };   // 보유 장신구 제어기
        constexpr std::string_view KEY_CHARACTER_NAME{ "CharacterName" };   // 마지막으로 조회한 캐릭터
        constexpr std::string_view KEY_SELECTED_PARTS{ "SelectedParts" };   // 고른 부위 키 배열
        constexpr std::string_view KEY_USE_CHARACTER{ "UseCharacter" };     // 캐릭터 기준 계산
        constexpr std::size_t RELIC_INDEX{ static_cast<std::size_t>(PhaseData::EnchantGroup::GROUP_RELIC) };          // 보구 칸
        constexpr std::size_t ACCESSORY_INDEX{ static_cast<std::size_t>(PhaseData::EnchantGroup::GROUP_ACCESSORY) };  // 장신구 칸

        // 이 저장소가 직접 읽고 쓰는 최상위 키 (이 밖의 키는 저장할 때 읽은 그대로 다시 씀)
        constexpr std::array<std::string_view, 17> MANAGED_KEYS{ KEY_GROUP, KEY_PART_COUNT, KEY_CURRENT_PHASE, KEY_CURRENT_EXP, KEY_TARGET_PHASE,
            KEY_KINDS, KEY_MIN_GRADE, KEY_LINE_COUNT, KEY_USE_TRANSMUTE, KEY_OWNED_CONTROLLERS, KEY_IS_SUPPORTER,
            KEY_OWNED_RELIC, KEY_OWNED_ACCESSORY, KEY_CHARACTER_NAME, KEY_SELECTED_PARTS, KEY_USE_CHARACTER, KEY_PHASE_TRANSMUTES };

        constexpr std::string_view INVALID_FORMAT_TEXT{ "마력 주입 계산기 저장 파일 형식이 올바르지 않습니다." };   // 루트가 객체가 아닐 때 (백업으로 다시 시도)

        // 숫자 칸이면 정수로 덮어씀 (아니면 그대로 → 기본값 유지, 범위는 Normalize가 맞춤)
        void ReadInt(const JSONValue& value, int& target) noexcept
        {
            if (value.GetType() != JSONType::NUMBER_VALUE) return;   // 숫자가 아니면 그대로
            const double number{ value.GetNumber() };                  // 저장된 숫자
            if (!std::isfinite(number)) return;                        // 이상한 값은 무시
            target = static_cast<int>(std::clamp(number, static_cast<double>(std::numeric_limits<int>::min()), static_cast<double>(std::numeric_limits<int>::max())));   // int 범위로 자른 뒤 변환
        }

        // 불리언 칸이면 덮어씀 (아니면 그대로)
        void ReadBool(const JSONValue& value, bool& target) noexcept
        {
            if (value.GetType() == JSONType::BOOL_VALUE) target = value.GetBool();   // 불리언일 때만
        }

        // 종류 이름 → 확률표 칸 번호 (지원 이름도 같은 칸, 모르면 nullopt)
        [[nodiscard]] std::optional<std::size_t> FindKindIndex(std::string_view name) noexcept
        {
            const std::optional<PhaseData::EnchantKind> kind{ PhaseData::ParseEnchantKind(name) };   // 이름 → 종류
            if (!kind.has_value()) return std::nullopt;   // 모르는 이름
            const std::span<const PhaseData::EnchantKind> kinds{ Data::GetOptionKinds() };   // 확률표 순서
            for (std::size_t index{}; index < kinds.size(); ++index)   // 칸마다
            {
                if (*kind == kinds[index] || *kind == Data::ToSupportKind(kinds[index])) return index;   // 딜러 · 지원 이름 모두 같은 칸
            }
            return std::nullopt;   // 표에 없는 종류
        }

        [[nodiscard]] JSONValue MakeNumber(int value)  // 정수 → JSON 숫자
        {
            return JSONValue::CreateNumber(static_cast<double>(value));   // 숫자 값
        }

        [[nodiscard]] JSONValue MakeString(std::string_view value)  // 글자 → JSON 문자열
        {
            return JSONValue::CreateString(std::string{ value });   // 문자열 값
        }
    }

    InfusionCalculatorStore::InfusionCalculatorStore()  // 생성자: 파일 저장소 준비 후 불러오기
        : m_fileStore{ INFUSION_CALCULATOR_DATA_FILE_NAME }   // 사용자 데이터 폴더의 저장 파일
    {
        Load();   // 저장 파일 읽기
    }

    const InfusionCalculator::InfusionRequest& InfusionCalculatorStore::GetRequest() const noexcept
    {
        return m_request;   // 저장된 입력
    }

    void InfusionCalculatorStore::SetRequest(const InfusionCalculator::InfusionRequest& request)
    {
        m_request = InfusionCalculator::Normalize(request);   // 범위 안으로 맞춰 보관
    }

    const std::optional<std::string>& InfusionCalculatorStore::GetLoadWarning() const noexcept
    {
        return m_loadWarning;   // 불러오기 경고
    }

    const InfusionCharacterSettings& InfusionCalculatorStore::GetCharacter() const noexcept
    {
        return m_character;   // 캐릭터 조회 설정
    }

    void InfusionCalculatorStore::SetCharacter(InfusionCharacterSettings settings)
    {
        m_character = std::move(settings);   // 캐릭터 조회 설정 보관
    }

    void InfusionCalculatorStore::Load()  // 저장 파일 → 입력
    {
        // 변환이 끝까지 성공한 파일만 반영 (실패하면 백업으로 다시 시도, 둘 다 없으면 기본값)
        std::optional<InfusionRequest> loaded;   // 변환에 성공한 입력
        InfusionCharacterSettings loadedCharacter;   // 변환에 성공한 캐릭터 설정
        JSONValue loadedRoot;                     // 변환에 성공한 파일 전체 (모르는 키 보관용)
        JSONLoadResult result{ m_fileStore.Load([&loaded, &loadedCharacter, &loadedRoot](const JSONValue& root)   // 파일 저장소가 읽어 준 루트를 변환
        {
            if (root.GetType() != JSONType::OBJECT_VALUE) throw std::runtime_error{ std::string{ INVALID_FORMAT_TEXT } };   // 루트가 객체가 아니면 손상으로 처리

            InfusionRequest request;   // 기본값에서 시작
            if (const std::optional<PhaseData::EnchantGroup> group{ Data::ParseGroupKey(root.FindMember(KEY_GROUP).GetString()) }; group.has_value()) request.m_group = *group;   // 부위 종류
            ReadInt(root.FindMember(KEY_PART_COUNT), request.m_partCount);          // 부위 수
            ReadInt(root.FindMember(KEY_CURRENT_PHASE), request.m_currentPhase);    // 현재 위상
            ReadInt(root.FindMember(KEY_CURRENT_EXP), request.m_currentExp);        // 현재 경험치
            ReadInt(root.FindMember(KEY_TARGET_PHASE), request.m_targetPhase);      // 목표 위상
            if (const JSONValue& kinds{ root.FindMember(KEY_KINDS) }; kinds.GetType() == JSONType::ARRAY_VALUE)   // 종류 배열이 있으면 그것만 고름
            {
                request.m_kinds.fill(false);   // 저장된 목록으로 다시 채움 (빈 배열 = 위상만 계산)
                for (const JSONValue& kind : kinds.GetItems())   // 이름마다
                {
                    if (const std::optional<std::size_t> index{ FindKindIndex(kind.GetString()) }; index.has_value() && *index < request.m_kinds.size()) request.m_kinds[*index] = true;   // 아는 이름만
                }
            }
            if (const std::optional<PhaseData::EnchantGrade> grade{ PhaseData::ParseEnchantGrade(root.FindMember(KEY_MIN_GRADE).GetString()) }; grade.has_value()) request.m_minGrade = *grade;   // 최소 등급
            ReadInt(root.FindMember(KEY_LINE_COUNT), request.m_lineCount);              // 줄 수
            ReadBool(root.FindMember(KEY_USE_TRANSMUTE), request.m_useTransmute);       // 변성 사용
            ReadInt(root.FindMember(KEY_PHASE_TRANSMUTES), request.m_phaseTransmuteCount);   // 위상만 올릴 때 변성 수 (없으면 0)
            ReadInt(root.FindMember(KEY_OWNED_CONTROLLERS), request.m_ownedControllers[static_cast<std::size_t>(request.m_group)]);   // v1.17.0: 수동 부위 종류의 보유 제어기
            ReadInt(root.FindMember(KEY_OWNED_RELIC), request.m_ownedControllers[RELIC_INDEX]);           // 보유 보구 제어기 (있으면 이 값)
            ReadInt(root.FindMember(KEY_OWNED_ACCESSORY), request.m_ownedControllers[ACCESSORY_INDEX]);   // 보유 장신구 제어기 (있으면 이 값)
            ReadBool(root.FindMember(KEY_IS_SUPPORTER), request.m_isSupporter);         // 서포터

            InfusionCharacterSettings character;   // 캐릭터 조회 설정 (기본값에서 시작)
            if (const JSONValue& name{ root.FindMember(KEY_CHARACTER_NAME) }; name.GetType() == JSONType::STRING_VALUE) character.m_characterName = name.GetString();   // 캐릭터 이름
            if (const JSONValue& parts{ root.FindMember(KEY_SELECTED_PARTS) }; parts.GetType() == JSONType::ARRAY_VALUE)   // 고른 부위가 있으면
            {
                character.m_hasSelection = true;   // 저장한 적 있음 (빈 배열 = 아무것도 안 고름)
                for (const JSONValue& part : parts.GetItems()) if (part.GetType() == JSONType::STRING_VALUE) character.m_selectedParts.push_back(part.GetString());   // 글자 키만
            }
            ReadBool(root.FindMember(KEY_USE_CHARACTER), character.m_useCharacter);   // 캐릭터 기준 계산
            loadedCharacter = std::move(character);   // 변환 성공

            loadedRoot = root;                                       // 파일 전체 보관 (모르는 키를 저장할 때 다시 씀)
            loaded = InfusionCalculator::Normalize(request);         // 범위 안으로 맞춘 입력
        }) };

        m_loadWarning = std::move(result.m_warning);   // 경고 메시지 보관
        if (loaded.has_value())   // 성공했으면 반영
        {
            m_request = std::move(*loaded);            // 입력
            m_character = std::move(loadedCharacter);  // 캐릭터 조회 설정
            m_loadedRoot = std::move(loadedRoot);      // 파일 전체
        }
    }

    void InfusionCalculatorStore::Save()  // 입력 → 저장 파일
    {
        std::vector<JSONValue> kinds;   // 고른 종류 이름 (딜러 이름으로 기록, 서포터 여부는 따로 저장)
        const std::span<const PhaseData::EnchantKind> optionKinds{ Data::GetOptionKinds() };   // 확률표 순서
        for (std::size_t index{}; index < optionKinds.size() && index < m_request.m_kinds.size(); ++index)   // 칸마다
        {
            if (m_request.m_kinds[index]) kinds.push_back(MakeString(PhaseData::GetEnchantKindName(optionKinds[index])));   // 고른 종류만
        }

        std::vector<std::string> keys{   // 이 저장소가 쓰는 키 (값과 같은 순서)
            std::string{ KEY_GROUP }, std::string{ KEY_PART_COUNT }, std::string{ KEY_CURRENT_PHASE }, std::string{ KEY_CURRENT_EXP }, std::string{ KEY_TARGET_PHASE },
            std::string{ KEY_KINDS }, std::string{ KEY_MIN_GRADE }, std::string{ KEY_LINE_COUNT }, std::string{ KEY_USE_TRANSMUTE }, std::string{ KEY_OWNED_CONTROLLERS },
            std::string{ KEY_IS_SUPPORTER } };
        std::vector<JSONValue> values{   // 값 (키와 같은 순서)
            MakeString(Data::GetGroupKey(m_request.m_group)), MakeNumber(m_request.m_partCount), MakeNumber(m_request.m_currentPhase),
            MakeNumber(m_request.m_currentExp), MakeNumber(m_request.m_targetPhase), JSONValue::CreateArray(std::move(kinds)),
            MakeString(PhaseData::GetEnchantGradeName(m_request.m_minGrade)), MakeNumber(m_request.m_lineCount), JSONValue::CreateBool(m_request.m_useTransmute),
            MakeNumber(m_request.m_ownedControllers[static_cast<std::size_t>(m_request.m_group)]), JSONValue::CreateBool(m_request.m_isSupporter) };

        std::vector<JSONValue> selectedParts;   // 고른 부위 키
        for (const std::string& part : m_character.m_selectedParts) selectedParts.push_back(MakeString(part));   // 키마다
        keys.insert(keys.end(), { std::string{ KEY_OWNED_RELIC }, std::string{ KEY_OWNED_ACCESSORY }, std::string{ KEY_CHARACTER_NAME } });   // 새 키 (값과 같은 순서)
        values.push_back(MakeNumber(m_request.m_ownedControllers[RELIC_INDEX]));       // 보유 보구 제어기
        values.push_back(MakeNumber(m_request.m_ownedControllers[ACCESSORY_INDEX]));   // 보유 장신구 제어기
        values.push_back(MakeString(m_character.m_characterName));                     // 캐릭터 이름
        if (m_character.m_hasSelection)   // 부위를 고른 적이 있으면
        {
            keys.emplace_back(KEY_SELECTED_PARTS);                               // 키
            values.push_back(JSONValue::CreateArray(std::move(selectedParts)));  // 고른 부위
        }
        keys.emplace_back(KEY_PHASE_TRANSMUTES);                             // 키
        values.push_back(MakeNumber(m_request.m_phaseTransmuteCount));       // 위상만 올릴 때 변성 수
        keys.emplace_back(KEY_USE_CHARACTER);                                // 키
        values.push_back(JSONValue::CreateBool(m_character.m_useCharacter)); // 캐릭터 기준 계산

        // 이 저장소가 모르는 최상위 키는 읽은 그대로 다시 씀 (다른 버전이 넣은 값 · 사용자 데이터를 지우지 않음)
        const std::vector<std::string>& loadedKeys{ m_loadedRoot.GetKeys() };      // 불러온 파일의 키 목록
        const std::vector<JSONValue>& loadedValues{ m_loadedRoot.GetValues() };    // 불러온 파일의 값 목록
        for (std::size_t index{}; index < loadedKeys.size() && index < loadedValues.size(); ++index)   // 키마다
        {
            if (std::ranges::find(MANAGED_KEYS, std::string_view{ loadedKeys[index] }) != MANAGED_KEYS.end()) continue;   // 직접 쓰는 키는 건너뜀
            keys.push_back(loadedKeys[index]);       // 모르는 키 그대로
            values.push_back(loadedValues[index]);   // 모르는 값 그대로
        }

        m_fileStore.Save(WriteJSONText(JSONValue::CreateObject(std::move(keys), std::move(values))));   // JSON 텍스트로 만들어 원자적으로 저장
    }
}
