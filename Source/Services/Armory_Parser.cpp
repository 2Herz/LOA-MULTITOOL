module;   // 전역 모듈 조각 시작 (외부 헤더는 import std보다 먼저 여기서만 include)

#include <nlohmann/json.hpp>   // nlohmann/json 단일 헤더 (무기고 응답을 JSONValue로 옮기지 않고 바로 읽음, .ixx에는 노출하지 않음)

module LostArkMultiTool.Services.ArmoryParser;  // 무기고 해석기 모듈 구현 파일

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.APIFormatMonitor;  // API 형식 변경 신고 가져오기
import LostArkMultiTool.Models.CombatPhaseData;  // 2부 수치 데이터 (보주 Type)
import LostArkMultiTool.Models.CharacterArmory;  // 캐릭터 무기고 모델 가져오기
import LostArkMultiTool.Models.CombatCoefficientData;  // 계수 데이터 모듈 가져오기
import LostArkMultiTool.Models.CombatExtraState;  // 추가 장착 상태 모델 가져오기
import LostArkMultiTool.Models.CombatSupporterData;  // 서포터 계수 (칭호 판별) 가져오기
import LostArkMultiTool.Services.JSONValue;  // JSON 값 모듈 가져오기

namespace LostArkMultiTool::Services  // 서비스 네임스페이스 시작
{
    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        // ===== 응답 JSON 키 =====
        constexpr std::string_view KEY_PROFILE{ "ArmoryProfile" };  // 응답의 프로필 키
        constexpr std::string_view KEY_EQUIPMENT{ "ArmoryEquipment" };  // 응답의 장비 목록 키
        constexpr std::string_view KEY_GEM{ "ArmoryGem" };  // 응답의 보석 키
        constexpr std::string_view KEY_GEMS{ "Gems" };  // 보석 목록 키
        constexpr std::string_view KEY_EFFECTS{ "Effects" };   // ArmoryGem.Effects (보석 효과 합계)
        constexpr std::string_view GEM_BASE_ATTACK_MARKER{ "기본 공격력 총합" };   // "기본 공격력 총합 : 6.60%"
        constexpr double PERCENT_DIVISOR{ 100.0 };  // 퍼센트를 비율로 바꾸는 나눔 값
        constexpr std::string_view KEY_SKILLS{ "Skills" };            // ArmoryGem.Effects.Skills[]
        constexpr std::string_view KEY_GEM_SLOT{ "GemSlot" };  // 보석 슬롯 번호 키
        constexpr std::string_view GEM_DAMAGE_TEXT{ "피해" };          // 설명에 "피해 N% 증가" → 겁화 계열
        constexpr std::string_view GEM_COOLDOWN_TEXT{ "재사용" };      // 설명에 "재사용 대기시간 N% 감소" → 작열 계열
        constexpr std::array<std::string_view, Models::ARK_CORE_COUNT> CORE_SLOT_NAMES{ "질서의 해", "질서의 달", "질서의 별", "혼돈의 해", "혼돈의 달", "혼돈의 별" };   // 코어 칸 번호 순서의 제목 글자
        constexpr std::string_view CORE_NAME_SEPARATOR{ " : " };          // 코어 제목 "질서의 해 코어 : 샷건 오버로드"
        constexpr std::string_view GEM_DAMAGE_KIND{ "겁화" };  // 겁화 보석 종류 이름
        constexpr std::string_view GEM_COOLDOWN_KIND{ "작열" };  // 작열 보석 종류 이름
        constexpr std::string_view KEY_LEVEL{ "Level" };  // 레벨 키
        constexpr std::string_view KEY_CHARACTER_NAME{ "CharacterName" };  // 캐릭터 이름 키
        constexpr std::string_view KEY_CHARACTER_CLASS_NAME{ "CharacterClassName" };  // 직업 이름 키
        constexpr std::string_view KEY_ITEM_AVG_LEVEL{ "ItemAvgLevel" };  // 평균 아이템 레벨 키
        constexpr std::string_view KEY_COMBAT_POWER{ "CombatPower" };  // 전투력 키
        constexpr std::string_view KEY_TYPE{ "Type" };  // 장비 종류 키
        constexpr std::string_view KEY_NAME{ "Name" };  // 장비 이름 키
        constexpr std::string_view KEY_GRADE{ "Grade" };  // 장비 등급 키
        constexpr std::string_view KEY_TOOLTIP{ "Tooltip" };  // 장비 툴팁 키
        constexpr std::string_view KEY_QUALITY_VALUE{ "qualityValue" };  // 툴팁 안 품질 키

        // ===== 2부(12/23, 오픈 API V11.0.0) 무기고 키 =====
        // 최상위 ArmoryGem · ArmoryCard 삭제 → 보석은 ArmorySkills[].DamageGem · HasteGem (없는 칸은 null)
        // 장비 이름 앞 "+N"이 없어지고 EnhanceLevel(= 슬롯 재련 단계) · EnchantLevel(= 마력 주입 위상) · EnhanceTier(의미 미확인)가 생김
        constexpr std::string_view KEY_ARMORY_SKILLS{ "ArmorySkills" };   // 응답의 스킬 목록 키 (V11 보석 위치)
        constexpr std::string_view KEY_DAMAGE_GEM{ "DamageGem" };         // 스킬의 피해 슬롯 보석 키
        constexpr std::string_view KEY_HASTE_GEM{ "HasteGem" };           // 스킬의 가속 슬롯 보석 키
        constexpr std::string_view KEY_ENHANCE_LEVEL{ "EnhanceLevel" };   // 장비 슬롯 재련 단계 키 (V11, 장신구 · 팔찌 · 인장 · 성물은 0)
        constexpr std::string_view KEY_ENCHANT_LEVEL{ "EnchantLevel" };   // 장비 마력 주입 위상 키 (V11, 장신구 · 팔찌 · 인장 · 성물)
        constexpr std::string_view POLISH_STAGE_MARKER{ "[연마]" };        // 툴팁 "[연마] 2단계" (연마 단계는 툴팁에서만 읽힘, EnhanceTier는 연마가 아님)
        constexpr std::string_view ENCHANT_MARKER{ "[마력 주입]" };        // 툴팁 "[마력 주입] 위상 1단계" (EnchantLevel 칸이 없을 때 대신 읽음)
        constexpr std::string_view ENCHANT_PHASE_TEXT{ "위상" };           // 마력 주입 줄의 위상 글자
        constexpr std::string_view GEM_SHARED_EFFECT_HEADER{ "슬롯 공용 효과" };   // 보석 툴팁의 공용 효과 상자 제목 ("기본 공격력 0.8% 증가")
        constexpr std::string_view GEM_BASE_ATTACK_TEXT{ "기본 공격력" };          // 보석 공용 효과 줄의 글자
        constexpr std::string_view GEM_BOUND_TEXT{ "거래 불가" };                  // 귀속 보석 툴팁의 거래 줄 글자 (거래 가능한 보석은 "거래가능")
        constexpr std::string_view ITEM_LEVEL_TIER_MARKER{ "(티어" };              // V11 장비 툴팁 "아이템 레벨 1785 (티어 4)"의 티어 표시 (예전 "아이템 티어 4"가 없을 때)
        constexpr std::string_view ENCHANT_EFFECT_HEADER{ "마력 주입 효과" };      // V11 툴팁의 마력 주입 효과 줄 상자 제목 (인장처럼 위상 기본 효과와 상자가 나뉘어도 같은 제목)
        constexpr std::string_view PHASE_BASE_HEADER{ "위상 기본 효과" };          // V11 툴팁의 위상 기본 효과 상자 제목 (위상 2 이상, 본문 "기본 공격력 +0.70%")
        constexpr std::string_view PHASE_BASE_ATTACK_TEXT{ "기본 공격력" };        // 위상 기본 효과 줄의 효과 이름
        constexpr std::string_view BASE_EFFECT_PERCENT_TEXT{ "장비 기본 효과" };   // V11 추가 효과 줄의 효과 이름 (기본 효과 숫자에 곱하는 %, 숫자 자체에는 안 들어 있음)
        constexpr std::string_view ATTACK_AMPLIFY_MARKER{ "공격 증폭력" };         // V11 슬롯 재련 효과 "공격 증폭력 +1830" (허리띠는 "+609 · 생명 활성력 +350")
        constexpr std::string_view EFFECT_VALUE_SEPARATOR{ " +" };                 // 효과 줄의 이름과 수치 사이 글자 ("스킬 피해 +0.37%")
        constexpr char DECIMAL_POINT{ '.' };                                       // 수치의 소수점 글자
        constexpr std::string_view KEY_STATS{ "Stats" };                           // 프로필 능력치 목록 키 (V11: 치명 · 특화 · 신속 · 기량 · 최대 생명력 · 공격력)
        constexpr std::string_view KEY_STAT_VALUE{ "Value" };                      // 능력치 값 키 (V11은 문자열 "1475")
        constexpr std::string_view FIXED_DAMAGE_MARKER{ "의 고정 피해" };          // 보주 효과의 고정 피해 표시 글자 (숫자가 바로 앞에 있음)
        constexpr std::string_view PARADISE_POWER_MARKER{ "달성 최대 낙원력" };   // 보주 효과의 낙원력 표시 글자 (앞 = 시즌, 콜론 뒤 = 값)
        constexpr char VALUE_COLON{ ':' };                                         // 낙원력 값 앞의 글자
        constexpr std::string_view BELT_TYPE{ "허리띠" };                          // V11 허리띠 장비 Type (Belt)
        constexpr std::string_view SIGIL_TYPE{ "인장" };                           // V11 인장 장비 Type (Sigil)
        constexpr std::string_view RELIC_TYPE{ "성물" };                           // V11 성물 장비 Type (Holy Relic, 보구 아님)

        // ===== 툴팁 글자 =====
        constexpr std::string_view ADVANCED_MARKER{ "[상급 재련]" };  // 상급 재련 표시 글자
        constexpr std::string_view ITEM_LEVEL_MARKER{ "아이템 레벨" };  // 장비 아이템 레벨 표시 글자 (툴팁 제목 줄)
        constexpr std::string_view ITEM_TIER_MARKER{ "아이템 티어" };   // 장신구 · 팔찌 · 스톤 티어 표시 글자
        constexpr std::string_view ELA_STAGE_MARKER{ "엘라 부여" };     // 에스더 무기 엘라 단계 표시 글자
        constexpr std::string_view BASIC_EFFECT_MARKER{ "기본 효과" };  // 기본 효과 구간 표시 글자
        constexpr std::string_view EFFECT_WORD{ "효과" };                        // 다음 묶음 제목 ("추가 효과" 등) = 기본 효과 구간 끝
        constexpr std::array<std::string_view, 3> MAIN_STAT_MARKERS{ "힘 +", "민첩 +", "지능 +" };  // 주스탯 표시 글자 (힘 · 민첩 · 지능)
        constexpr std::string_view WEAPON_ATTACK_MARKER{ "무기 공격력 +" };  // 무기 공격력 표시 글자
        constexpr std::string_view BRACELET_TYPE{ "팔찌" };  // 팔찌 장비 종류 이름
        constexpr std::array<std::string_view, 4> GEM_KINDS{ "겁화", "작열", "멸화", "홍염" };   // 보석 이름에서 찾는 종류 글자                      // 주스탯이 기본 효과 밖에 있는 장비 Type
        constexpr std::string_view QUALITY_TEXT_PATTERN{ R"("qualityValue"\s*:\s*(-?\d+))" };   // 툴팁을 JSON으로 읽지 못했을 때
        constexpr char TAG_OPEN{ '<' };  // 태그 시작 글자
        constexpr char TAG_CLOSE{ '>' };  // 태그 끝 글자
        constexpr char TEXT_SEPARATOR{ '\n' };  // 줄 구분 글자
        constexpr char PLUS_SIGN{ '+' };  // 덧셈 기호
        constexpr char DIGIT_SEPARATOR{ ',' };  // 숫자 천 단위 구분 글자
        constexpr std::string_view SKIPPED_BEFORE_NUMBER{ " \t+" };  // 숫자 앞에서 건너뛸 글자들
        constexpr int NO_QUALITY{ -1 };                                          // API: 품질이 없는 장비
        constexpr int DECIMAL_BASE{ 10 };  // 숫자 변환 기준 (10진수)
        constexpr std::size_t QUALITY_GROUP{ 1 };                                // 정규식의 품질 숫자 묶음

        constexpr std::string_view NOT_FOUND_MESSAGE{ "캐릭터를 찾을 수 없어요. 이름을 다시 확인해 주세요." };  // 캐릭터를 찾지 못했을 때 안내 문구

        // ===== nlohmann 트리 직접 읽기 (JSONValue의 GetNumber · GetString · GetItems · FindMember와 같은 의미) =====
        using OrderedJSON = nlohmann::ordered_json;   // 객체 키를 넣은 순서 그대로 지키는 nlohmann JSON 트리 (JSONValue와 같은 순서)

        constexpr std::string_view JSON_FORMAT_ERROR_MESSAGE{ "JSON 형식이 올바르지 않습니다." };   // ParseJSONText와 같은 오류 문구
        constexpr std::string_view UTF8_BOM{ "\xEF\xBB\xBF" };                                       // UTF-8 BOM (ParseJSONText처럼 형식 오류로 봄)
        constexpr bool ALLOW_PARSE_EXCEPTIONS{ true };                                               // 형식 오류를 예외로 받음 (ParseJSONText와 같음)
        constexpr bool IGNORE_COMMENTS{ false };                                                     // 주석 허용 안 함 (ParseJSONText와 같음)

        // JSON 글자 → nlohmann 트리 (ParseJSONText와 같은 규칙: BOM · 문법 오류 · 숫자 넘침은 ArmoryFormatError)
        [[nodiscard]] OrderedJSON ParseDocument(std::string_view text)
        {
            if (text.starts_with(UTF8_BOM)) throw ArmoryFormatError{ std::string{ JSON_FORMAT_ERROR_MESSAGE } };   // BOM은 형식 오류 (ParseJSONText와 같음)
            try  // 해석 시도
            {
                // 포인터 범위로 넘김 (string_view는 NUL로 끝나지 않을 수 있음) · 콜백 없음 · 예외 사용 · 주석 금지
                return OrderedJSON::parse(text.data(), text.data() + text.size(), nullptr, ALLOW_PARSE_EXCEPTIONS, IGNORE_COMMENTS);
            }
            catch (const OrderedJSON::exception&)   // parse_error(문법) · out_of_range(숫자 넘침) 등
            {
                throw ArmoryFormatError{ std::string{ JSON_FORMAT_ERROR_MESSAGE } };   // 같은 문구로 바꿔 던짐
            }
        }

        // 객체에서 키로 값 찾기 (없거나 객체가 아니면 null, 앞에서부터 처음 맞는 키 = JSONValue::FindMember)
        [[nodiscard]] const OrderedJSON& FindMember(const OrderedJSON& node, std::string_view key) noexcept
        {
            static const OrderedJSON NULL_NODE = nullptr;                          // 공용 null 값
            if (!node.is_object()) return NULL_NODE;                               // 객체가 아니면 null
            for (auto member{ node.cbegin() }; member != node.cend(); ++member)    // 넣은 순서대로 찾음
            {
                if (member.key() == key) return member.value();                    // 처음 맞는 키의 값
            }
            return NULL_NODE;                                                      // 없으면 null
        }

        // 숫자 (숫자가 아니면 0, 정수 · 실수 모두 double로 = JSONValue::GetNumber)
        [[nodiscard]] double GetNumber(const OrderedJSON& node) noexcept
        {
            return node.is_number() ? node.get<double>() : 0.0;   // 숫자일 때만 값 (ToJSONValue와 같은 변환)
        }

        // 문자열 (문자열이 아니면 빈 문자열 = JSONValue::GetString)
        [[nodiscard]] const std::string& GetString(const OrderedJSON& node) noexcept
        {
            static const std::string EMPTY_STRING{};                                                   // 공용 빈 문자열
            return node.is_string() ? node.get_ref<const std::string&>() : EMPTY_STRING;              // 문자열일 때만 값
        }

        // 배열 원소 (배열이 아니면 빈 배열 = JSONValue::GetItems, nlohmann은 단일 값도 한 번 순회하므로 반드시 이걸로 순회)
        [[nodiscard]] const OrderedJSON& GetItems(const OrderedJSON& node)
        {
            static const OrderedJSON EMPTY_ARRAY = OrderedJSON::array();   // 공용 빈 배열
            return node.is_array() ? node : EMPTY_ARRAY;                   // 배열일 때만 원소
        }

        // "1,764.17" · "1764.17" → 숫자 (쉼표는 무시, 읽을 수 없으면 nullopt)
        [[nodiscard]] std::optional<double> ParseDecimal(std::string_view text)
        {
            std::string cleaned;  // 쉼표 · 공백을 지운 글자
            cleaned.reserve(text.size());  // 입력 길이만큼 메모리 미리 확보
            for (const char character : text)  // 글자를 하나씩 순회
            {
                if (character != DIGIT_SEPARATOR && character != ' ') cleaned.push_back(character);  // 구분 글자가 아니면 보관
            }
            if (cleaned.empty()) return std::nullopt;  // 비었으면 값 없음

            double value{};  // 변환 결과
            const auto [end, error]{ std::from_chars(cleaned.data(), cleaned.data() + cleaned.size(), value) };  // 숫자로 변환 (끝 위치와 오류 코드 반환)
            if (error != std::errc{} || end != cleaned.data() + cleaned.size()) return std::nullopt;  // 오류가 있거나 끝까지 읽지 못했으면 값 없음
            return value;  // 변환한 값 반환
        }

        // 문자열 또는 숫자로 오는 값 → 숫자 (없거나 읽을 수 없으면 nullopt)
        [[nodiscard]] std::optional<double> ReadFlexibleNumber(const OrderedJSON& value)
        {
            if (value.is_number()) return GetNumber(value);  // 숫자 형식이면 숫자 그대로 반환
            if (value.is_string()) return ParseDecimal(GetString(value));  // 문자열 형식이면 숫자로 변환
            return std::nullopt;  // 그 밖의 형식은 값 없음
        }

        // <...> 태그를 지운 글자 (태그 자리는 공백 하나 → "+123<BR>힘" 같은 글자가 붙지 않게)
        [[nodiscard]] std::string StripTags(std::string_view text)
        {
            std::string stripped;  // 태그를 지운 글자
            stripped.reserve(text.size());  // 입력 길이만큼 메모리 미리 확보
            bool isInTag{};  // 태그 안에 있는지 표시
            for (const char character : text)  // 글자를 하나씩 순회
            {
                if (character == TAG_OPEN)  // 태그 시작이면
                {
                    isInTag = true;  // 태그 안으로 들어감
                    continue;  // 글자는 버리고 다음으로
                }
                if (character == TAG_CLOSE && isInTag)  // 태그 끝이고 태그 안이면
                {
                    isInTag = false;  // 태그 밖으로 나옴
                    stripped.push_back(' ');  // 태그 자리는 공백 하나로 대체
                    continue;  // 다음으로
                }
                if (!isInTag) stripped.push_back(character);  // 태그 밖의 글자만 보관
            }
            return stripped;  // 태그를 지운 글자 반환
        }

        // 툴팁 JSON 트리의 글자를 순서대로 이어 붙임 (키 순서 = 툴팁 표시 순서) + qualityValue 찾기
        void CollectTooltip(const OrderedJSON& node, std::string& text, std::optional<int>& quality)
        {
            if (node.is_string())  // 문자열 형식
            {
                text += GetString(node);  // 툴팁 글자에 이어 붙임
                text.push_back(TEXT_SEPARATOR);  // 줄 구분 글자 추가
            }
            else if (node.is_array())  // 배열 형식
            {
                for (const OrderedJSON& item : node) CollectTooltip(item, text, quality);  // 각 원소를 재귀로 수집
            }
            else if (node.is_object())  // 객체 형식
            {
                for (auto member{ node.cbegin() }; member != node.cend(); ++member)  // 키와 값 쌍을 넣은 순서대로 순회
                {
                    const OrderedJSON& value{ member.value() };  // 멤버 값
                    if (member.key() == KEY_QUALITY_VALUE && value.is_number() && !quality.has_value())  // 품질 키이면서 숫자이고 아직 품질을 못 찾았으면
                    {
                        quality = static_cast<int>(GetNumber(value));  // 품질 기록 (double을 거쳐 정수로, 예전과 같음)
                        continue;  // 이 항목은 글자 수집에서 제외
                    }
                    CollectTooltip(value, text, quality);  // 그 밖의 값은 재귀로 수집
                }
            }
            // 그 밖의 형식(숫자 · 불리언 · null)은 무시
        }

        // 표시 위치 뒤의 첫 정수 (공백 · '+'는 건너뜀, 쉼표는 무시, 숫자가 없으면 nullopt)
        [[nodiscard]] std::optional<long long> ReadNumberAt(std::string_view text, std::size_t position)
        {
            while (position < text.size() && SKIPPED_BEFORE_NUMBER.contains(text[position])) ++position;  // 숫자 앞의 공백 · 덧셈 기호 건너뜀

            long long value{};  // 읽은 값
            bool hasDigit{};  // 숫자를 하나라도 읽었는지
            for (; position < text.size(); ++position)  // 위치부터 끝까지 순회
            {
                const char character{ text[position] };  // 현재 글자
                if (character == DIGIT_SEPARATOR && hasDigit) continue;  // 천 단위 구분 글자는 건너뜀
                if (character < '0' || character > '9') break;  // 숫자가 아니면 읽기 끝
                value = value * DECIMAL_BASE + (character - '0');  // 자리 올림하며 값 누적
                hasDigit = true;  // 숫자 읽음 표시
            }
            if (!hasDigit) return std::nullopt;  // 숫자가 없으면 값 없음
            return value;  // 읽은 값 반환
        }

        // 위치 바로 앞에 붙은 정수 (공백은 건너뜀, 쉼표는 무시, 숫자가 없으면 nullopt)
        [[nodiscard]] std::optional<long long> ReadNumberBefore(std::string_view text, std::size_t end)
        {
            end = std::min(end, text.size());  // 글자 끝을 넘지 않게 맞춤 (경계 검사)
            while (end > 0 && text[end - 1] == ' ') --end;  // 숫자 뒤의 공백 건너뜀 (태그 자리)
            std::size_t begin{ end };  // 숫자 시작 위치
            while (begin > 0 && ((text[begin - 1] >= '0' && text[begin - 1] <= '9') || text[begin - 1] == DIGIT_SEPARATOR)) --begin;  // 숫자 · 쉼표가 이어지는 만큼 앞으로
            while (begin < end && text[begin] == DIGIT_SEPARATOR) ++begin;  // 문장의 쉼표가 숫자 앞에 붙었으면 뺌
            return ReadNumberAt(text.substr(0, end), begin);  // 그 자리의 정수 읽기
        }

        // 보주 효과: 고정 피해 · 시즌 최대 낙원력 (없는 값은 0 그대로)
        void ReadOrbEffect(std::string_view text, Models::GearItem& item)
        {
            if (const std::size_t damage{ text.find(FIXED_DAMAGE_MARKER) }; damage != std::string_view::npos)  // "…의 고정 피해"가 있으면 (시즌 3 · 4 보주)
            {
                item.m_fixedDamage = static_cast<double>(ReadNumberBefore(text, damage).value_or(0));  // 앞의 숫자 = 고정 피해
            }
            const std::size_t power{ text.find(PARADISE_POWER_MARKER) };  // "달성 최대 낙원력" 위치
            if (power == std::string_view::npos) return;  // 없으면 끝
            item.m_paradiseSeason = static_cast<int>(ReadNumberBefore(text, power).value_or(0));  // "시즌5 달성…" → 5
            const std::size_t colon{ text.find(VALUE_COLON, power) };  // 값 앞의 콜론
            if (colon != std::string_view::npos) item.m_paradisePower = static_cast<double>(ReadNumberAt(text, colon + 1).value_or(0));  // 콜론 뒤의 낙원력
        }

        // 표시 글자 뒤의 숫자 (표시가 없으면 nullopt)
        [[nodiscard]] std::optional<long long> ReadNumberAfter(std::string_view text, std::string_view marker, std::size_t from, std::size_t until)
        {
            const std::size_t found{ text.find(marker, from) };  // 표식 위치 찾기
            if (found == std::string_view::npos || found >= until) return std::nullopt;  // 표식이 없거나 범위 밖이면 값 없음
            return ReadNumberAt(text, found + marker.size());  // 표식 뒤의 숫자 읽기
        }

        // 기본 효과 구간 [시작, 끝) (없으면 nullopt)
        [[nodiscard]] std::optional<std::pair<std::size_t, std::size_t>> FindBasicEffect(std::string_view text)
        {
            const std::size_t begin{ text.find(BASIC_EFFECT_MARKER) };  // 기본 효과 시작 위치 찾기
            if (begin == std::string_view::npos) return std::nullopt;  // 없으면 값 없음

            const std::size_t contentBegin{ begin + BASIC_EFFECT_MARKER.size() };  // 내용 시작 위치
            const std::size_t end{ text.find(EFFECT_WORD, contentBegin) };  // 내용 끝 위치 (다음 "효과" 글자)
            return std::pair{ contentBegin, end == std::string_view::npos ? text.size() : end };  // 끝이 없으면 글자 끝까지로 범위 반환
        }

        // 이름 앞 "+N" → 일반 재련 단계 (없으면 0)
        [[nodiscard]] int ReadEnhancement(std::string_view name)
        {
            if (!name.starts_with(PLUS_SIGN)) return 0;  // 이름이 "+"로 시작하지 않으면 재련 0
            return static_cast<int>(ReadNumberAt(name, 0).value_or(0));   // 앞의 '+'는 ReadNumberAt이 건너뜀
        }

        // ===== 악세서리 슬롯 번호 (목걸이 1 · 귀걸이 2 · 반지 2 순서) =====
        constexpr std::size_t ACCESSORY_NECKLACE_SLOT{ 0 };  // 목걸이 슬롯 번호
        constexpr std::size_t ACCESSORY_FIRST_EARRING_SLOT{ 1 };  // 첫 번째 귀걸이 슬롯 번호
        constexpr std::size_t ACCESSORY_EARRING_COUNT{ 2 };  // 귀걸이 개수
        constexpr std::size_t ACCESSORY_FIRST_RING_SLOT{ 3 };  // 첫 번째 반지 슬롯 번호
        constexpr std::size_t ACCESSORY_RING_COUNT{ 2 };  // 반지 개수

        // ===== 악세서리 · 팔찌 · 스톤 · 각인서 · 아바타 · 아크 그리드 · 아크 패시브 =====
        constexpr std::string_view KEY_AVATARS{ "ArmoryAvatars" };  // 아바타 키
        constexpr std::string_view KEY_ENGRAVING{ "ArmoryEngraving" };  // 각인 키
        constexpr std::string_view KEY_ARK_PASSIVE_EFFECTS{ "ArkPassiveEffects" };  // 아크 패시브 효과 키
        constexpr std::string_view KEY_ARK_PASSIVE{ "ArkPassive" };  // 아크 패시브 키
        constexpr std::string_view KEY_ARK_GRID{ "ArkGrid" };  // 아크 그리드 키
        constexpr std::string_view KEY_SLOTS{ "Slots" };  // 슬롯 목록 키
        constexpr std::string_view KEY_POINT{ "Point" };  // 포인트 키
        constexpr std::string_view KEY_POINTS{ "Points" };  // 포인트 합 키
        constexpr std::string_view KEY_TITLE{ "Title" };  // 아크 패시브 칭호 키 (서포터 판별)
        constexpr std::string_view KEY_INDEX{ "Index" };  // 번호 키
        constexpr std::string_view KEY_DESCRIPTION{ "Description" };  // 설명 키
        constexpr std::string_view KEY_IS_INNER{ "IsInner" };  // 안쪽 슬롯 여부 키
        constexpr std::string_view KEY_ELEMENT_HEADER{ "Element_000" };      // 툴팁 상자의 제목
        constexpr std::string_view KEY_ELEMENT_BODY{ "Element_001" };        // 툴팁 상자의 본문

        constexpr std::string_view ACCESSORY_TYPE_NECKLACE{ "목걸이" };  // 목걸이 종류 이름
        constexpr std::string_view ACCESSORY_TYPE_EARRING{ "귀걸이" };  // 귀걸이 종류 이름
        constexpr std::string_view ACCESSORY_TYPE_RING{ "반지" };  // 반지 종류 이름
        constexpr std::string_view STONE_TYPE{ "어빌리티 스톤" };  // 어빌리티 스톤 종류 이름
        constexpr std::string_view VAMBRACE_TYPE{ "완갑" };  // 완갑 종류 이름
        constexpr std::string_view VAMBRACE_EXTRA_HEADER{ "추가 효과" };      // 완갑 한계 해방 추가 효과 상자 제목
        constexpr std::string_view VAMBRACE_BASE_ATTACK_TEXT{ "기본 공격력" };   // 추가 효과 줄 "기본 공격력 +2.00%"
        constexpr char PLUS_CHARACTER{ '+' };                                  // 수치 앞 덧셈 기호
        constexpr char PERCENT_CHARACTER{ '%' };                               // 수치 뒤 퍼센트 기호
        constexpr std::string_view POLISH_HEADER{ "연마 효과" };              // 악세서리 옵션 상자 제목
        constexpr std::string_view BRACELET_HEADER{ "팔찌 효과" };            // 팔찌 스탯 · 옵션 상자 제목
        constexpr std::string_view BRACELET_LOCKED_MARK{ "bracelet_locked" };       // 고정 줄 (스탯 · 고정 옵션)
        constexpr std::string_view BRACELET_CHANGEABLE_MARK{ "bracelet_changeable" };   // 바꿀 수 있는 옵션 줄의 시작
        constexpr std::string_view LEVEL_MARK{ "Lv." };  // 레벨 표시 글자
        constexpr char BRACKET_OPEN{ '[' };  // 대괄호 시작 글자
        constexpr char BRACKET_CLOSE{ ']' };  // 대괄호 끝 글자
        constexpr char BREAK_TAG_FIRST{ 'b' };  // 줄바꿈 태그 첫 글자
        constexpr char BREAK_TAG_SECOND{ 'r' };  // 줄바꿈 태그 둘째 글자
        constexpr char SPACE_CHARACTER{ ' ' };  // 공백 글자
        constexpr std::string_view STAT_NUMBER_PREFIX{ "+" };  // 스탯 수치 앞 기호

        constexpr std::array<std::string_view, Models::AVATAR_SLOT_COUNT> AVATAR_SLOT_NAMES{ "무기 아바타", "머리 아바타", "상의 아바타", "하의 아바타" };  // 아바타 부위 이름 표
        constexpr std::string_view AVATAR_LEGENDARY{ "전설" };  // 전설 아바타 등급 이름
        constexpr std::string_view AVATAR_EPIC{ "영웅" };  // 영웅 아바타 등급 이름
        constexpr std::string_view ARK_CORE_ANCIENT{ "고대" };  // 고대 코어 등급 이름
        constexpr std::string_view ARK_CORE_RELIC{ "유물" };  // 유물 코어 등급 이름
        constexpr std::string_view ARK_CORE_LEGENDARY{ "전설" };  // 전설 코어 등급 이름
        constexpr std::string_view ENGRAVING_RELIC{ "유물" };  // 유물 각인서 등급 이름
        constexpr std::array<std::string_view, Models::PASSIVE_TREE_COUNT> PASSIVE_TREE_NAMES{ "진화", "깨달음", "도약" };  // 아크 패시브 트리 이름 표
        constexpr std::size_t PASSIVE_RANK_INDEX{ 0 };      // "6랭크 27레벨"에서 첫 번째 숫자
        constexpr std::size_t PASSIVE_LEVEL_INDEX{ 1 };     // 두 번째 숫자
        constexpr int EMPTY_TREE_RANK{ 0 };                 // 설명이 빈 트리(랭크 미달성)의 랭크 (lopec 해석)
        constexpr int EMPTY_TREE_LEVEL{ 1 };                // 설명이 빈 트리의 레벨 (lopec 해석)

        // ASCII 대소문자를 가리지 않고 같은 글자인지 (태그 이름 비교용)
        [[nodiscard]] bool EqualsIgnoreCase(char first, char second) noexcept
        {  // 대소문자 구분 없이 글자 비교
            return std::tolower(static_cast<unsigned char>(first)) == std::tolower(static_cast<unsigned char>(second));  // 소문자로 바꿔 비교
        }

        // HTML 글자를 <br> 기준으로 줄 나누기 (대소문자 무시, 태그는 그대로 남김)
        [[nodiscard]] std::vector<std::string> SplitBreaks(std::string_view html)
        {  // 줄바꿈 태그로 나눈 줄 목록
            std::vector<std::string> lines;  // 나눈 줄 목록
            std::string current;  // 현재 줄
            for (std::size_t position{}; position < html.size();)  // 글자를 하나씩 순회 (위치는 안에서 증가)
            {
                const bool isBreak{ html[position] == TAG_OPEN && position + 2 < html.size()  // 줄바꿈 태그 시작인지 확인
                    && EqualsIgnoreCase(html[position + 1], BREAK_TAG_FIRST) && EqualsIgnoreCase(html[position + 2], BREAK_TAG_SECOND) };
                const std::size_t close{ isBreak ? html.find(TAG_CLOSE, position) : std::string_view::npos };  // 태그 끝 위치 (줄바꿈 태그일 때만)
                if (close != std::string_view::npos)  // 줄바꿈 태그이면
                {
                    lines.push_back(std::move(current));  // 현재 줄 확정
                    current.clear();  // 현재 줄 비움
                    position = close + 1;  // 태그 뒤로 위치 이동
                    continue;  // 다음으로
                }
                current.push_back(html[position++]);  // 일반 글자는 현재 줄에 추가
            }
            lines.push_back(std::move(current));  // 마지막 줄 확정
            return lines;  // 줄 목록 반환
        }

        // 툴팁 JSON 트리에서 제목에 header가 들어 있는 상자의 본문 글자 찾기 (없으면 nullptr)
        [[nodiscard]] const std::string* FindPartBody(const OrderedJSON& node, std::string_view header)
        {  // 객체 노드이면
            if (node.is_object())
            {
                const OrderedJSON& title{ FindMember(node, KEY_ELEMENT_HEADER) };  // 부위 제목 글자
                const OrderedJSON& body{ FindMember(node, KEY_ELEMENT_BODY) };  // 부위 내용 글자
                if (title.is_string() && body.is_string() && GetString(title).contains(header)) return &GetString(body);  // 제목이 맞으면 내용 반환
                for (const OrderedJSON& value : node)  // 하위 값을 넣은 순서대로 순회 (객체 순회 = 값 순회)
                {
                    if (const std::string* found{ FindPartBody(value, header) }; found != nullptr) return found;  // 하위에서 찾았으면 반환
                }
            }
            else if (node.is_array())  // 배열 노드이면
            {
                for (const OrderedJSON& item : node)  // 원소를 순회
                {
                    if (const std::string* found{ FindPartBody(item, header) }; found != nullptr) return found;  // 원소에서 찾았으면 반환
                }
            }
            return nullptr;  // 찾지 못함
        }

        // 한 줄 HTML → 태그를 지우고 공백을 정리한 글자
        [[nodiscard]] std::string CleanLine(std::string_view htmlLine)
        {  // 태그를 지우고 공백을 정리한 줄 반환
            return Models::NormalizeSpaces(StripTags(htmlLine));
        }

        // V11 효과 상자 본문(HTML) → 효과 줄들 ("스킬 피해 +0.37%" · "힘 / 민첩 / 지능 +4250", 수치를 못 읽은 줄은 건너뜀, 상자가 없으면 빈 목록)
        [[nodiscard]] std::vector<Models::GearEffectLine> ReadEffectLines(const std::string* body)
        {
            std::vector<Models::GearEffectLine> lines;  // 읽은 효과 줄 목록
            if (body == nullptr) return lines;  // 상자가 없으면 빈 목록 반환
            for (const std::string& htmlLine : SplitBreaks(*body))  // <br> 기준으로 나눈 줄마다
            {
                const std::string text{ CleanLine(htmlLine) };  // 태그 · 겹친 공백을 지운 줄
                const std::size_t separator{ text.rfind(EFFECT_VALUE_SEPARATOR) };  // 이름과 수치 사이 " +" (마지막 것)
                if (separator == std::string::npos || separator == 0) continue;  // 수치가 없는 줄 · 이름이 없는 줄은 건너뜀
                const std::string_view rest{ std::string_view{ text }.substr(separator + EFFECT_VALUE_SEPARATOR.size()) };  // "+" 뒤 글자 (뒤에 "(번뜩임)" 같은 글자가 붙어도 앞의 수치만 읽음)
                std::size_t numberLength{};  // 수치 글자 길이 (숫자 · 소수점 · 쉼표)
                while (numberLength < rest.size() && ((rest[numberLength] >= '0' && rest[numberLength] <= '9') || rest[numberLength] == DECIMAL_POINT || rest[numberLength] == DIGIT_SEPARATOR)) ++numberLength;  // 수치 글자 끝까지
                if (numberLength == 0) continue;  // 수치가 없으면 건너뜀
                const bool isPercent{ numberLength < rest.size() && rest[numberLength] == PERCENT_CHARACTER };  // 수치 바로 뒤가 '%'면 퍼센트
                const std::optional<double> value{ ParseDecimal(rest.substr(0, numberLength)) };  // 쉼표를 무시하고 숫자로 변환
                if (!value.has_value()) continue;  // 숫자가 아니면 건너뜀
                lines.push_back(Models::GearEffectLine{ text.substr(0, separator), *value, isPercent });  // 이름 · 수치 · 퍼센트 여부로 줄 추가
            }
            return lines;  // 효과 줄 목록 반환
        }

        // 글자 속 "[이름] ... Lv.N" 모음 (스톤 각인 · 아크 그리드 젬 효과), Lv.이 따라오지 않는 대괄호는 건너뜀
        [[nodiscard]] std::vector<std::pair<std::string, int>> FindLevelTags(std::string_view text)
        {  // 태그 목록
            std::vector<std::pair<std::string, int>> tags;  // 대괄호 시작을 차례로 찾음
            for (std::size_t open{ text.find(BRACKET_OPEN) }; open != std::string_view::npos; open = text.find(BRACKET_OPEN, open + 1))
            {
                const std::size_t close{ text.find(BRACKET_CLOSE, open) };  // 짝이 되는 대괄호 끝
                if (close == std::string_view::npos) break;  // 짝이 없으면 끝

                std::size_t position{ close + 1 };  // 대괄호 뒤 위치
                while (position < text.size() && (text[position] == SPACE_CHARACTER || text[position] == TEXT_SEPARATOR)) ++position;  // 공백 · 줄 구분 글자 건너뜀
                if (!text.substr(position).starts_with(LEVEL_MARK)) continue;  // "Lv."이 이어지지 않으면 건너뜀

                const std::optional<long long> level{ ReadNumberAt(text, position + LEVEL_MARK.size()) };  // 레벨 숫자 읽기
                if (!level.has_value()) continue;  // 숫자가 없으면 건너뜀
                tags.emplace_back(Models::NormalizeSpaces(text.substr(open + 1, close - open - 1)), static_cast<int>(*level));  // 대괄호 안 이름과 레벨을 목록에 추가
            }
            return tags;  // 태그 목록 반환
        }

        // 글자 속 정수들을 순서대로 ("6랭크 27레벨" → 6, 27)
        [[nodiscard]] std::vector<int> ExtractIntegers(std::string_view text)
        {  // 숫자 목록
            std::vector<int> numbers;  // 글자를 순회
            for (std::size_t position{}; position < text.size();)
            {
                if (text[position] < '0' || text[position] > '9')  // 숫자가 아니면
                {
                    ++position;  // 다음 글자로
                    continue;
                }
                int value{};  // 현재 숫자
                for (; position < text.size() && text[position] >= '0' && text[position] <= '9'; ++position) value = value * DECIMAL_BASE + (text[position] - '0');  // 연속된 숫자를 읽어 값 누적
                numbers.push_back(value);  // 숫자 목록에 추가
            }
            return numbers;  // 숫자 목록 반환
        }

        // 팔찌 스탯 줄 읽기 ("신속 +119" → 신속, 119, 스탯 종류가 아니면 nullopt)
        [[nodiscard]] std::optional<Models::BraceletStat> ParseBraceletStat(std::string_view text)
        {
            const std::size_t space{ text.find(SPACE_CHARACTER) };  // 첫 공백 위치
            if (space == std::string_view::npos) return std::nullopt;  // 공백이 없으면 값 없음

            const std::string_view type{ text.substr(0, space) };  // 스탯 종류 글자
            const std::span<const std::string_view> types{ Models::CombatCoefficientData::GetBraceletStatTypes() };  // 허용되는 팔찌 스탯 종류 목록
            if (Models::IsNone(type) || std::ranges::find(types, type) == types.end()) return std::nullopt;  // 종류가 없음이거나 목록에 없으면 값 없음

            const std::string_view rest{ text.substr(space + 1) };  // 종류 뒤 나머지 글자
            if (!rest.starts_with(STAT_NUMBER_PREFIX)) return std::nullopt;  // "+" 기호가 없으면 값 없음
            const std::optional<long long> value{ ReadNumberAt(rest, 0) };  // 수치 읽기
            if (!value.has_value()) return std::nullopt;  // 수치가 없으면 값 없음
            return Models::BraceletStat{ std::string{ type }, static_cast<int>(*value) };  // 종류와 수치로 팔찌 스탯 반환
        }

        // 악세서리: 연마 효과 상자의 줄들 → 옵션 문구
        void ParseAccessoryOptions(const OrderedJSON& tooltip, Models::AccessoryState& accessory)
        {
            const std::string* body{ FindPartBody(tooltip, POLISH_HEADER) };  // 연마 효과 부위 내용 찾기
            if (body == nullptr) return;  // 없으면 중단

            std::size_t index{};  // 옵션 칸 번호
            for (const std::string& line : SplitBreaks(*body))  // 줄바꿈 태그로 나눈 줄을 순회
            {
                const std::string text{ CleanLine(line) };  // 태그를 지운 줄
                if (text.empty()) continue;  // 빈 줄이면 건너뜀
                if (index >= Models::ACCESSORY_OPTION_COUNT) break;  // 옵션 칸이 가득 차면 중단
                accessory.m_options[index++] = text;  // 줄 글자를 옵션으로 기록
            }
        }

        // 팔찌: 고정 줄(스탯 · 고정 옵션)과 바꿀 수 있는 옵션 줄 → 스탯 4개 · 옵션 4개
        // 옵션 하나가 문장 여러 줄이면 아이콘이 없는 다음 줄들을 앞 옵션에 이어 붙임
        void ParseBracelet(const OrderedJSON& tooltip, Models::ExtraState& extra)  // 팔찌 효과 해석
        {
            const std::string* body{ FindPartBody(tooltip, BRACELET_HEADER) };  // 팔찌 효과 부위 내용 찾기
            if (body == nullptr) return;  // 없으면 중단

            const bool hasMarks{ body->contains(BRACELET_LOCKED_MARK) || body->contains(BRACELET_CHANGEABLE_MARK) };  // 잠금 · 변경 가능 표식이 있는지
            std::size_t statIndex{};  // 스탯 줄 번호
            std::size_t optionIndex{};  // 옵션 줄 번호
            std::string option;  // 이어 붙이는 중인 옵션 글자
            bool isInOption{};  // 옵션을 쓰는 중인지

            const auto flushOption{ [&]  // 쌓인 옵션을 확정하는 람다
            {
                if (isInOption && optionIndex < Models::BRACELET_OPTION_COUNT) extra.m_braceletOptions[optionIndex++] = Models::RemoveSpaces(option);  // 옵션 중이고 칸이 남아 있으면 공백을 지워 기록
                option.clear();  // 옵션 글자 비움
                isInOption = false;  // 옵션 중 표시 해제
            } };

            for (const std::string& line : SplitBreaks(*body))  // 줄을 순회
            {
                const std::string text{ CleanLine(line) };  // 태그를 지운 줄
                if (text.empty()) continue;  // 빈 줄이면 건너뜀

                const bool isLocked{ line.contains(BRACELET_LOCKED_MARK) };  // 잠금 표식 줄인지
                const bool isChangeable{ line.contains(BRACELET_CHANGEABLE_MARK) };  // 변경 가능 표식 줄인지
                if (hasMarks && !isLocked && !isChangeable)  // 표식이 있는 팔찌에서 표식 없는 줄이면
                {
                    if (isInOption) option += SPACE_CHARACTER + text;   // 앞 옵션의 다음 문장
                    continue;  // 이어지는 줄이므로 다음으로
                }

                flushOption();  // 이전 옵션 확정
                if (!isChangeable)  // 변경 가능 줄이 아니면
                {
                    if (const std::optional<Models::BraceletStat> stat{ ParseBraceletStat(text) }; stat.has_value())  // 스탯 줄로 해석 시도
                    {
                        if (statIndex < Models::BRACELET_STAT_COUNT) extra.m_braceletStats[statIndex++] = *stat;  // 스탯 칸이 남아 있으면 기록
                        continue;  // 다음 줄로
                    }
                }
                option = text;  // 새 옵션 시작
                isInOption = true;  // 옵션 중 표시
            }
            flushOption();  // 마지막 옵션 확정
        }

        // 스톤: 툴팁 글자의 "[각인] Lv.N" 앞 두 줄 (세 번째는 감소 각인)
        void ParseStone(std::string_view strippedText, Models::ExtraState& extra)  // 어빌리티 스톤 해석
        {
            const std::vector<std::pair<std::string, int>> tags{ FindLevelTags(strippedText) };  // "[이름] Lv.N" 태그 목록
            for (std::size_t index{}; index < Models::STONE_LINE_COUNT && index < tags.size(); ++index)  // 스톤 줄 수만큼 순회
            {
                extra.m_stone[index] = Models::StoneLine{ tags[index].first, tags[index].second };  // 이름과 레벨로 스톤 줄 기록
            }
        }

        // 아크 그리드 코어 등급 글자 → 열거형 (모르면 영웅)
        [[nodiscard]] Models::ArkCoreGrade ToCoreGrade(std::string_view grade) noexcept  // 코어 등급 글자를 열거형으로 변환
        {
            if (grade == ARK_CORE_ANCIENT) return Models::ArkCoreGrade::CORE_ANCIENT;  // 고대 등급
            if (grade == ARK_CORE_LEGENDARY) return Models::ArkCoreGrade::CORE_LEGENDARY;  // 전설 등급
            if (grade == ARK_CORE_RELIC) return Models::ArkCoreGrade::CORE_RELIC;  // 유물 등급
            return Models::ArkCoreGrade::CORE_EPIC;  // 그 밖에는 영웅 등급
        }

        // 한 번 해석한 툴팁 트리 (nullopt = JSON으로 읽지 못함, 장비 하나의 모든 해석이 이 결과를 함께 씀)
        using TooltipTree = std::optional<OrderedJSON>;  // 툴팁 해석 결과 (실패 상태 포함)

        // 툴팁 JSON 글자를 한 번만 해석 (읽지 못하면 nullopt → 실패 상태를 모든 사용처가 공유)
        [[nodiscard]] TooltipTree ParseTooltip(std::string_view tooltip)  // 툴팁 글자를 JSON 트리로 변환
        {
            try
            {
                return ParseDocument(tooltip);  // JSON으로 해석해 반환 (JSONValue로 옮기지 않음)
            }
            catch (const std::exception&)  // 해석 실패 시
            {
                return std::nullopt;  // 실패 상태
            }
        }

        // 해석한 툴팁 트리 (실패했으면 null 값 = 예전 ReadTooltipTree의 실패 결과와 같음)
        [[nodiscard]] const OrderedJSON& ReadTooltipTree(const TooltipTree& tooltip) noexcept  // 트리 또는 null 반환
        {
            static const OrderedJSON NULL_TREE = nullptr;  // 공용 null 값
            return tooltip.has_value() ? *tooltip : NULL_TREE;  // 성공했으면 트리, 실패했으면 null
        }

        // 툴팁 트리의 글자를 이어 붙이고 태그를 지움 (해석한 트리를 다시 씀)
        [[nodiscard]] std::string ReadTooltipText(const TooltipTree& tooltip)  // 툴팁 글자만 뽑아냄
        {
            std::string joined;  // 이어 붙인 글자
            std::optional<int> unusedQuality;  // 품질 (사용 안 함)
            CollectTooltip(ReadTooltipTree(tooltip), joined, unusedQuality);  // 툴팁 트리에서 글자 수집
            return StripTags(joined);  // 태그를 지워 반환
        }

        // 툴팁 글자 → 태그를 지운 글자 (장비가 아닌 아크 그리드 젬 툴팁용, 한 번 해석)
        [[nodiscard]] std::string ReadTooltipTextFrom(std::string_view tooltip)  // 글자를 해석해 글자만 뽑아냄 (트리 오버로드와 이름을 나눠 std::string 인자의 모호한 변환을 막음)
        {
            return ReadTooltipText(ParseTooltip(tooltip));  // 해석 후 위 함수로 처리
        }

        // 해석한 툴팁 트리에서 재련 · 품질 · 능력치 읽기 (ParseGearTooltip 본문, 실패 상태면 원문 + 정규식 품질)
        void ReadGearTooltip(const TooltipTree& tree, std::string_view tooltip, bool isWeapon, Models::GearItem& item)
        {
            // 툴팁은 JSON 문자열 → 트리의 글자를 이어 붙임 (읽지 못했으면 원문 그대로 + 정규식으로 품질)
            std::string joined;  // 툴팁 글자 수집용 변수
            std::optional<int> quality;  // 품질 변수
            bool isCollected{};  // 트리에서 글자를 다 모았는지
            if (tree.has_value())  // 해석에 성공한 툴팁이면
            {
                try  // 글자 수집 시도 (예전 try 범위와 같음)
                {
                    CollectTooltip(*tree, joined, quality);  // 글자와 품질 수집
                    isCollected = true;  // 수집 완료
                }
                catch (const std::exception&)  // 수집 중 실패 시 (메모리 부족 등) → 아래 대체 처리
                {
                }
            }
            if (!isCollected)  // 해석 · 수집에 실패했으면
            {
                joined = std::string{ tooltip };  // 원본 글자를 그대로 사용
                std::match_results<std::string_view::const_iterator> match;  // 정규식 결과
                if (std::regex_search(tooltip.begin(), tooltip.end(), match, std::regex{ QUALITY_TEXT_PATTERN.begin(), QUALITY_TEXT_PATTERN.end() }))  // 정규식으로 품질 찾기
                {
                    quality = ParseDecimal(match[QUALITY_GROUP].str()).transform([](double value) { return static_cast<int>(value); });  // 찾은 품질 기록
                }
            }
            if (quality.has_value() && *quality <= NO_QUALITY) quality.reset();  // 품질이 -1 이하면 없음 처리
            item.m_quality = quality;  // 품질 기록

            const std::string text{ StripTags(joined) };  // 태그를 지운 글자
            item.m_advancedEnhancement = static_cast<int>(ReadNumberAfter(text, ADVANCED_MARKER, 0, text.size()).value_or(0));  // 상급 재련 단계 읽기
            item.m_itemLevel = static_cast<int>(ReadNumberAfter(text, ITEM_LEVEL_MARKER, 0, text.size()).value_or(0));  // 아이템 레벨 읽기 (제목 줄이 먼저 나옴)
            item.m_tier = static_cast<int>(ReadNumberAfter(text, ITEM_TIER_MARKER, 0, text.size()).value_or(0));  // 아이템 티어 읽기 (장비 부위는 없음)
            if (item.m_tier <= 0) item.m_tier = static_cast<int>(ReadNumberAfter(text, ITEM_LEVEL_TIER_MARKER, 0, text.size()).value_or(0));  // V11: "아이템 레벨 1785 (티어 4)"에서 티어 읽기 (없으면 0)
            item.m_elaStage = static_cast<int>(ReadNumberAfter(text, ELA_STAGE_MARKER, 0, text.size()).value_or(0));  // 에스더 엘라 단계 읽기 (없으면 0)
            item.m_polishStage = static_cast<int>(ReadNumberAfter(text, POLISH_STAGE_MARKER, 0, text.size()).value_or(0));  // 연마 단계 "[연마] 2단계" (없으면 0)
            if (const std::size_t enchant{ text.find(ENCHANT_MARKER) }; enchant != std::string::npos)  // "[마력 주입]" 줄이 있으면 (API 칸이 없을 때 대신 쓸 값)
            {
                item.m_enchantLevel = static_cast<int>(ReadNumberAfter(text, ENCHANT_PHASE_TEXT, enchant, text.size()).value_or(0));  // "위상 1단계" → 1 (API EnchantLevel이 있으면 뒤에서 덮어씀)
            }
            item.m_attackAmplify = static_cast<double>(ReadNumberAfter(text, ATTACK_AMPLIFY_MARKER, 0, text.size()).value_or(0));  // V11 슬롯 재련 효과 "공격 증폭력 +1830" (없으면 0)

            if (item.m_type == Models::CombatPhaseData::ORB_TYPE) ReadOrbEffect(text, item);  // 보주면 고정 피해 · 낙원력 읽기

            // V11 효과 상자: 마력 주입 효과 줄 · 연마 효과 줄 · 위상 기본 효과 (트리로 읽은 툴팁만, 상자가 없으면 빈 목록 · 0)
            if (tree.has_value())  // 툴팁을 JSON 트리로 읽었으면
            {
                item.m_enchantLines = ReadEffectLines(FindPartBody(*tree, ENCHANT_EFFECT_HEADER));  // "마력 주입 효과" 상자의 줄들 (보통 3줄)
                item.m_polishLines = ReadEffectLines(FindPartBody(*tree, POLISH_STAGE_MARKER));     // "[연마] N단계" 상자 본문 줄들 (유물은 본문이 비어 빈 목록)
                for (const Models::GearEffectLine& line : ReadEffectLines(FindPartBody(*tree, PHASE_BASE_HEADER)))  // "위상 기본 효과" 상자의 줄들
                    if (line.m_isPercent && line.m_name == PHASE_BASE_ATTACK_TEXT) item.m_phaseBaseAttackPercent = line.m_value;  // "기본 공격력 +0.70%" → 0.70
                for (const Models::GearEffectLine& line : ReadEffectLines(FindPartBody(*tree, VAMBRACE_EXTRA_HEADER))) if (line.m_isPercent && line.m_name == BASE_EFFECT_PERCENT_TEXT) item.m_baseEffectPercent = line.m_value;  // "추가 효과" 상자(모든 부위가 같은 제목)의 "장비 기본 효과 +3.00%" → 3.00
            }

            // 주스탯: 기본 효과 구간에서 힘 · 민첩 · 지능 중 처음 나오는 것
            if (const auto basic{ FindBasicEffect(text) }; basic.has_value())  // 기본 효과 구간을 찾으면
            {
                std::size_t firstPosition{ std::string::npos };  // 가장 앞선 표식 위치
                for (const std::string_view marker : MAIN_STAT_MARKERS)  // 주스탯 표식(힘 · 민첩 · 지능)을 순회
                {
                    const std::size_t found{ text.find(marker, basic->first) };  // 구간 안에서 표식 찾기
                    if (found < basic->second && found < firstPosition)  // 더 앞선 표식이면
                    {
                        firstPosition = found;  // 위치 갱신
                        item.m_mainStat = static_cast<double>(ReadNumberAt(text, found + marker.size()).value_or(0));  // 주스탯 기록
                    }
                }
                // 무기 공격력: 기본 효과 구간 안에서만 읽음 (V11은 무기뿐 아니라 완갑 · 인장 · 성물 기본 효과에도 "무기 공격력 +N"이 있음, 다른 장비는 줄이 없어 0)
                item.m_weaponAttack = static_cast<double>(ReadNumberAfter(text, WEAPON_ATTACK_MARKER, basic->first, basic->second).value_or(0));  // 기본 효과의 무기 공격력 기록
            }

            // 팔찌(1부 형식): 주스탯이 기본 효과가 아니라 "팔찌 효과" 묶음에 "힘 +12345"처럼 나옴 → 툴팁 전체의 힘 · 민첩 · 지능 줄을 모두 더함
            // V11 팔찌는 "팔찌 효과" 묶음이 없고 기본 효과에 힘 · 민첩 · 지능 세 줄이 모두 나옴 → 전체를 더하면 3배(+ 마력 주입 줄)가 되므로 기본 효과 값을 그대로 씀
            if (item.m_type == BRACELET_TYPE && text.contains(BRACELET_HEADER))  // 1부 형식 팔찌이면
            {
                double braceletStat{};  // 팔찌 주스탯 합계
                for (const std::string_view marker : MAIN_STAT_MARKERS)  // 주스탯 표식을 순회
                {
                    for (std::size_t found{ text.find(marker) }; found != std::string::npos; found = text.find(marker, found + marker.size()))  // 툴팁 전체에서 표식이 나오는 곳마다
                    {
                        braceletStat += static_cast<double>(ReadNumberAt(text, found + marker.size()).value_or(0));  // 수치를 합산
                    }
                }
                item.m_mainStat = braceletStat;  // 합계 기록
            }

            // 기본 효과 구간을 못 찾은 무기는 툴팁 전체에서 무기 공격력 찾기
            if (isWeapon && item.m_weaponAttack <= 0.0)  // 무기 공격력을 못 읽었으면
            {
                item.m_weaponAttack = static_cast<double>(ReadNumberAfter(text, WEAPON_ATTACK_MARKER, 0, text.size()).value_or(0));  // 툴팁 전체에서 무기 공격력 다시 찾기
            }
        }

        // 장비 한 개의 악세서리 · 팔찌 · 스톤 · 완갑 정보를 extra에 반영 (earringCount · ringCount = 지금까지 읽은 귀걸이 · 반지 수)
        void ParseEquipmentExtra(const Models::GearItem& item, const TooltipTree& tooltip, Models::ExtraState& extra, std::size_t& earringCount, std::size_t& ringCount)  // 장비 하나에서 추가 장착 정보 읽기 (이미 해석한 툴팁 트리를 받음)
        {
            if (item.m_type == VAMBRACE_TYPE)  // 완갑이면
            {
                extra.m_vambraceLevel = item.m_enhancement;  // 완갑 재련 단계 기록
                extra.m_vambraceGrade = Models::CombatExtra::ParseVambraceGrade(item.m_grade);  // 완갑 등급 기록 (영웅 · 전설 · 유물 · 고대, 모르면 없음)

                // 한계 해방 추가 효과 "추가 효과 … 기본 공격력 +2.00%" (없으면 등급 표로 추정하도록 비워 둠)
                const std::string text{ ReadTooltipText(tooltip) };  // 태그를 지운 툴팁 글자
                const std::size_t header{ text.find(VAMBRACE_EXTRA_HEADER) };  // 추가 효과 상자 위치
                if (header == std::string::npos) return;  // 추가 효과가 없으면 처리 끝
                const std::size_t label{ text.find(VAMBRACE_BASE_ATTACK_TEXT, header) };  // 추가 효과 안의 기본 공격력 줄 위치
                if (label == std::string::npos) return;  // 기본 공격력 줄이 없으면 처리 끝
                const std::size_t plus{ text.find(PLUS_CHARACTER, label) };  // 수치 앞 덧셈 기호 위치
                const std::size_t percent{ plus == std::string::npos ? std::string::npos : text.find(PERCENT_CHARACTER, plus) };  // 수치 뒤 퍼센트 기호 위치
                if (percent == std::string::npos) return;  // 퍼센트 수치가 아니면 처리 끝
                const std::optional<double> rate{ ParseDecimal(std::string_view{ text }.substr(plus + 1, percent - plus - 1)) };  // 퍼센트 수치 읽기
                if (rate.has_value()) extra.m_vambraceGradeRate = *rate / PERCENT_DIVISOR;  // 퍼센트를 비율로 바꿔 기록
                return;  // 처리 끝
            }

            std::optional<std::size_t> accessorySlot;  // 악세서리 슬롯 번호 (악세서리가 아니면 없음)
            if (item.m_type == ACCESSORY_TYPE_NECKLACE) accessorySlot = ACCESSORY_NECKLACE_SLOT;  // 목걸이는 고정 슬롯
            else if (item.m_type == ACCESSORY_TYPE_EARRING && earringCount < ACCESSORY_EARRING_COUNT) accessorySlot = ACCESSORY_FIRST_EARRING_SLOT + earringCount++;  // 귀걸이는 순서대로 슬롯 배정
            else if (item.m_type == ACCESSORY_TYPE_RING && ringCount < ACCESSORY_RING_COUNT) accessorySlot = ACCESSORY_FIRST_RING_SLOT + ringCount++;  // 반지는 순서대로 슬롯 배정

            if (accessorySlot.has_value())  // 악세서리이면
            {
                Models::AccessoryState& accessory{ extra.m_accessories[*accessorySlot] };  // 해당 슬롯 참조
                accessory.m_mainStat = item.m_mainStat;  // 주스탯 기록
                ParseAccessoryOptions(ReadTooltipTree(tooltip), accessory);  // 연마 효과 옵션 해석
            }
            else if (item.m_type == BRACELET_TYPE)  // 팔찌이면
            {
                ParseBracelet(ReadTooltipTree(tooltip), extra);  // 팔찌 효과 해석
            }
            else if (item.m_type == STONE_TYPE)  // 어빌리티 스톤이면
            {
                ParseStone(ReadTooltipText(tooltip), extra);  // 스톤 각인 해석
            }
        }

        // 아바타: 장착 중인 아바타(IsInner) 중 부위별 가장 높은 등급 (덧입기 이벤트 아바타는 능력치가 없어서 제외)
        void ParseAvatars(const OrderedJSON& avatars, Models::ExtraState& extra)
        {  // 아바타 목록을 순회
            for (const OrderedJSON& avatar : GetItems(avatars))
            {
                const OrderedJSON& inner{ FindMember(avatar, KEY_IS_INNER) };  // 안쪽 슬롯 여부
                if (inner.is_boolean() && !inner.get<bool>()) continue;  // 겉모습 아바타면 건너뜀 (불리언 false일 때만)

                const auto slot{ std::ranges::find(AVATAR_SLOT_NAMES, std::string_view{ GetString(FindMember(avatar, KEY_TYPE)) }) };  // 아바타 부위 찾기
                if (slot == AVATAR_SLOT_NAMES.end()) continue;  // 모르는 부위면 건너뜀

                const std::string_view grade{ GetString(FindMember(avatar, KEY_GRADE)) };  // 아바타 등급 글자
                Models::AvatarGrade parsed{ Models::AvatarGrade::AVATAR_NONE };  // 등급 기본값은 없음
                if (grade == AVATAR_LEGENDARY) parsed = Models::AvatarGrade::AVATAR_LEGENDARY;  // 전설 등급
                else if (grade == AVATAR_EPIC) parsed = Models::AvatarGrade::AVATAR_EPIC;  // 영웅 등급

                Models::AvatarGrade& saved{ extra.m_avatars[static_cast<std::size_t>(std::distance(AVATAR_SLOT_NAMES.begin(), slot))] };  // 해당 부위 저장 칸
                saved = std::max(saved, parsed);  // 더 높은 등급을 유지
            }
        }

        // 각인서 5개: 이름 · 등급 · 레벨(각인서 레벨)
        // V10: ArmoryEngraving.ArkPassiveEffects / V11(12/23): ArkPassiveEffects 삭제 → ArmoryEngraving.Effects (Name · Grade · Level 0~3 · EnhanceLevel 0~7)
        // V11 EnhanceLevel = 각인 슬롯 레벨 (없으면 0), 등급이 유물인지는 2부 전투력 계산 대상을 고를 때 씀
        void ParseBooks(const OrderedJSON& engraving, Models::ExtraState& extra)
        {
            const OrderedJSON& arkPassiveEffects{ FindMember(engraving, KEY_ARK_PASSIVE_EFFECTS) };  // V10 각인 목록
            const bool isV11{ !arkPassiveEffects.is_array() };                                          // V10 목록이 없으면 V11 Effects를 읽음
            const OrderedJSON& effects{ isV11 ? FindMember(engraving, KEY_EFFECTS) : arkPassiveEffects };   // 읽을 각인 목록
            std::size_t index{};  // 각인서 번호
            for (const OrderedJSON& effect : GetItems(effects))  // 각인 효과를 순회
            {
                if (index >= Models::BOOK_COUNT) break;  // 칸이 가득 차면 중단
                if (isV11 && !FindMember(effect, KEY_LEVEL).is_number()) continue;  // 숫자 레벨이 없는 항목(1부 각인 효과 "원한 Lv. 3" 형식)은 건너뜀
                const std::string grade{ GetString(FindMember(effect, KEY_GRADE)) };  // 각인서 등급 이름
                extra.m_books[index++] = Models::BookState{ GetString(FindMember(effect, KEY_NAME)), grade == AVATAR_LEGENDARY,  // 이름 · 전설 여부로 각인서 기록
                    static_cast<int>(GetNumber(FindMember(effect, KEY_LEVEL))), static_cast<int>(GetNumber(FindMember(effect, KEY_ENHANCE_LEVEL))), grade == ENGRAVING_RELIC };  // 각인서 단계 · 슬롯 레벨 · 유물 여부
            }
        }

        // 아크 패시브: 진화 · 깨달음 · 도약의 "N랭크 M레벨" → 트리별 랭크 · 레벨 (설명이 비면 랭크 0 · 레벨 1, 표시 랭크는 세 트리 중 가장 낮은 값)
        // V11(12/23): Points · Effects · IsArkPassive 삭제 (Title · Icon · Styles[] · Stats[]만) → 트리 랭크 · 레벨은 기본값 그대로 두고 칭호(서포터 판별)만 읽음
        void ParseArkPassive(const OrderedJSON& arkPassive, Models::ExtraState& extra)
        {
            std::optional<int> lowestRank;  // 가장 낮은 랭크
            for (const OrderedJSON& point : GetItems(FindMember(arkPassive, KEY_POINTS)))  // 패시브 포인트를 순회
            {
                const auto tree{ std::ranges::find(PASSIVE_TREE_NAMES, std::string_view{ GetString(FindMember(point, KEY_NAME)) }) };  // 트리 이름 찾기
                if (tree == PASSIVE_TREE_NAMES.end()) continue;  // 모르는 트리면 건너뜀

                const auto treeIndex{ static_cast<std::size_t>(std::distance(PASSIVE_TREE_NAMES.begin(), tree)) };  // 트리 번호
                const std::vector<int> numbers{ ExtractIntegers(GetString(FindMember(point, KEY_DESCRIPTION))) };  // 설명에서 숫자 추출
                const bool hasRank{ numbers.size() > PASSIVE_LEVEL_INDEX };  // "N랭크 M레벨"이 모두 있는지
                const int rank{ hasRank ? numbers[PASSIVE_RANK_INDEX] : EMPTY_TREE_RANK };  // 트리 랭크 (없으면 랭크 미달성)
                extra.m_passive.m_levels[treeIndex] = hasRank ? numbers[PASSIVE_LEVEL_INDEX] : EMPTY_TREE_LEVEL;  // 트리 레벨 기록 (없으면 최소 레벨)
                extra.m_passive.m_treeRanks[treeIndex] = rank;  // 트리 랭크 기록
                lowestRank = std::min(lowestRank.value_or(rank), rank);  // 가장 낮은 랭크 갱신
            }
            if (lowestRank.has_value()) extra.m_passive.m_rank = *lowestRank;  // 랭크가 있으면 기록
            const bool isSupporter{ Models::CombatSupporterData::IsSupporterTitle(GetString(FindMember(arkPassive, KEY_TITLE))) };  // 칭호가 서포터 칭호인지
            extra.m_role = isSupporter ? Models::CombatRole::ROLE_SUPPORTER : Models::CombatRole::ROLE_DEALER;  // 역할 기록
        }

        // 아크 그리드 젬 효과 레벨 합 (ArkGrid.Effects[].Level → 효과 번호 순서, 아는 효과가 하나도 없으면 nullopt)
        [[nodiscard]] std::optional<std::array<int, Models::ARK_GEM_EFFECT_COUNT>> ReadArkGemLevels(const OrderedJSON& effects)  // 젬 효과 레벨 읽기
        {
            std::array<int, Models::ARK_GEM_EFFECT_COUNT> levels{};  // 효과별 레벨 합
            bool isFound{};  // 아는 효과를 하나라도 읽었는지
            for (const OrderedJSON& effect : GetItems(effects))  // 효과마다
            {
                const OrderedJSON& level{ FindMember(effect, KEY_LEVEL) };  // 레벨 칸
                const std::string name{ GetString(FindMember(effect, KEY_NAME)) };  // 효과 이름
                const auto kind{ std::ranges::find(Models::ARK_GEM_EFFECT_NAMES, std::string_view{ name }) };  // 효과 종류 찾기
                if (kind == Models::ARK_GEM_EFFECT_NAMES.end() || !level.is_number()) continue;  // 모르는 효과 · 숫자가 아닌 레벨은 건너뜀
                levels[static_cast<std::size_t>(std::distance(Models::ARK_GEM_EFFECT_NAMES.begin(), kind))] = static_cast<int>(GetNumber(level));  // 레벨 기록
                isFound = true;  // 읽음 표시
            }
            return isFound ? std::optional{ levels } : std::nullopt;  // 읽은 레벨 반환
        }

        // 아크 그리드: 코어 6개(등급 · 포인트) + 젬 효과 레벨 합 (Effects 요약, 없으면 젬 툴팁 합)
        void ParseArkGrid(const OrderedJSON& arkGrid, Models::ExtraState& extra)
        {
            for (const OrderedJSON& slot : GetItems(FindMember(arkGrid, KEY_SLOTS)))  // 코어 슬롯을 순회
            {
                // 코어 이름: "혼돈의 해 코어 : 재빠른 공격" → ":" 뒤 글자 (없으면 빈 글자)
                const std::string coreTitle{ GetString(FindMember(slot, KEY_NAME)) };  // 코어 제목 글자
                const auto titled{ std::ranges::find_if(CORE_SLOT_NAMES, [&coreTitle](std::string_view name) { return coreTitle.contains(name); }) };  // 제목에 적힌 칸 찾기
                const auto index{ titled != CORE_SLOT_NAMES.end() ? static_cast<std::size_t>(std::distance(CORE_SLOT_NAMES.begin(), titled))   // 제목의 칸 번호
                    : static_cast<std::size_t>(GetNumber(FindMember(slot, KEY_INDEX))) };  // 제목에 칸이 없으면 API 번호 (API 번호는 장착 순서라 칸과 다를 수 있음)
                if (index >= Models::ARK_CORE_COUNT) continue;  // 범위 밖이면 건너뜀
                const std::size_t nameBegin{ coreTitle.find(CORE_NAME_SEPARATOR) };  // 이름 구분 글자 위치
                const std::string coreName{ nameBegin == std::string::npos ? std::string{} : Models::NormalizeSpaces(std::string_view{ coreTitle }.substr(nameBegin + CORE_NAME_SEPARATOR.size())) };  // 구분 글자 뒤 이름 (없으면 빈 글자)
                extra.m_cores[index] = Models::ArkCoreState{ ToCoreGrade(GetString(FindMember(slot, KEY_GRADE))), static_cast<int>(GetNumber(FindMember(slot, KEY_POINT))), coreName };  // 등급 · 포인트 · 이름으로 코어 기록

                for (const OrderedJSON& gem : GetItems(FindMember(slot, KEY_GEMS)))  // 코어에 장착된 젬을 순회
                {
                    for (const auto& [name, level] : FindLevelTags(ReadTooltipTextFrom(GetString(FindMember(gem, KEY_TOOLTIP)))))  // 젬 툴팁의 효과 이름과 레벨 태그를 순회
                    {
                        const auto effect{ std::ranges::find(Models::ARK_GEM_EFFECT_NAMES, std::string_view{ name }) };  // 효과 종류 찾기
                        if (effect != Models::ARK_GEM_EFFECT_NAMES.end()) extra.m_arkGemLevels[static_cast<std::size_t>(std::distance(Models::ARK_GEM_EFFECT_NAMES.begin(), effect))] += level;  // 알려진 효과면 레벨 합산
                    }
                }
            }
            extra.m_arkGemLevels = ReadArkGemLevels(FindMember(arkGrid, KEY_EFFECTS)).value_or(extra.m_arkGemLevels);  // API가 요약한 레벨 합을 우선 사용 (없으면 툴팁 합 그대로)
        }
    }

    void ParseGearTooltip(std::string_view tooltip, bool isWeapon, Models::GearItem& item)  // 공개 시그니처 유지 (툴팁 글자 하나만 받는 호출용)
    {
        ReadGearTooltip(ParseTooltip(tooltip), tooltip, isWeapon, item);  // 한 번 해석해 내부 도우미로 처리
    }

    namespace  // 파일 내부 전용: nlohmann 트리 → 무기고 모델
    {
        // ===== V11 스킬 보석 (ArmorySkills[].DamageGem · HasteGem) =====
        // 2부 보석(광휘 · 성휘)은 피해 · 가속 구분이 없는 한 종류 → 어느 칸에 꼈는지로 예전 종류 이름을 붙임
        // (V10 해석도 광휘를 효과 설명으로 겁화(피해) · 작열(재사용)로 나눴으므로 전투력 시뮬레이터 · 이관 계산이 같은 뜻으로 받음)
        struct SkillGemSlot
        {
            std::string_view m_key;    // 스킬 안의 보석 키
            std::string_view m_kind;   // 보석 종류 이름 (m_gemKinds에 넣는 값)
        };
        constexpr std::size_t SKILL_GEM_SLOT_COUNT{ 2 };   // 스킬 하나의 보석 칸 수 (피해 · 가속)
        constexpr std::array<SkillGemSlot, SKILL_GEM_SLOT_COUNT> SKILL_GEM_SLOTS{ {
            { KEY_DAMAGE_GEM, GEM_DAMAGE_KIND },     // 피해 슬롯 = 겁화 계열
            { KEY_HASTE_GEM, GEM_COOLDOWN_KIND },    // 가속 슬롯 = 작열 계열
        } };
        constexpr int MIN_READ_GEM_LEVEL{ 1 };   // 읽은 보석 레벨이 이보다 낮으면 버림 (빈 칸 · 읽기 실패)

        // 보석 레벨: Level이 숫자면 그대로, "Lv.8" 문자열이면 숫자만, 그래도 없으면 이름 앞 "8레벨" (읽지 못하면 nullopt)
        [[nodiscard]] std::optional<int> ReadGemLevel(const OrderedJSON& gem)
        {
            const OrderedJSON& level{ FindMember(gem, KEY_LEVEL) };   // 레벨 칸
            std::optional<long long> value;                           // 읽은 레벨
            if (level.is_number()) value = static_cast<long long>(GetNumber(level));   // 숫자 형식 (V10)
            else if (level.is_string())                                                 // 문자열 형식 (V11 "Lv.8")
            {
                std::string_view text{ GetString(level) };                              // 레벨 글자
                if (text.starts_with(LEVEL_MARK)) text.remove_prefix(LEVEL_MARK.size());   // "Lv." 떼기
                value = ReadNumberAt(text, 0);                                          // 숫자 읽기
            }
            if (!value.has_value()) value = ReadNumberAt(StripTags(GetString(FindMember(gem, KEY_NAME))), 0);   // 이름 "8레벨 광휘의 보석 (귀속)" 앞 숫자
            if (!value.has_value() || *value < MIN_READ_GEM_LEVEL) return std::nullopt;   // 못 읽었거나 0 이하
            return static_cast<int>(*value);   // 보석 레벨
        }

        // 보석 툴팁의 "슬롯 공용 효과 … 기본 공격력 0.8% 증가" → 0.8 (없으면 0, V10의 "기본 공격력 총합"이 없어져서 보석마다 더함)
        [[nodiscard]] double ReadGemBaseAttackPercent(std::string_view tooltip)
        {
            const std::string text{ ReadTooltipTextFrom(tooltip) };                       // 태그를 지운 툴팁 글자
            const std::size_t header{ text.find(GEM_SHARED_EFFECT_HEADER) };              // 공용 효과 상자 위치
            const std::size_t label{ text.find(GEM_BASE_ATTACK_TEXT, header == std::string::npos ? 0 : header) };   // 기본 공격력 줄 위치 (상자를 못 찾으면 처음부터)
            if (label == std::string::npos) return 0.0;                                    // 줄이 없으면 0
            std::size_t begin{ label + GEM_BASE_ATTACK_TEXT.size() };                     // 수치 시작 후보
            while (begin < text.size() && SKIPPED_BEFORE_NUMBER.contains(text[begin])) ++begin;   // 공백 · '+' 건너뜀
            const std::size_t percent{ text.find(PERCENT_CHARACTER, begin) };             // 수치 뒤 퍼센트 기호
            if (percent == std::string::npos) return 0.0;                                  // 퍼센트 수치가 아니면 0
            return ParseDecimal(std::string_view{ text }.substr(begin, percent - begin)).value_or(0.0);   // "0.8" → 0.8 (읽지 못하면 0)
        }

        // 귀속 보석인지 (툴팁에 "거래 불가"가 있으면 되팔 수 없음, 툴팁이 없으면 귀속 아님)
        [[nodiscard]] bool IsGemBound(const OrderedJSON& gem)
        {
            return GetString(FindMember(gem, KEY_TOOLTIP)).contains(GEM_BOUND_TEXT);   // 글자 사이에 태그가 끼지 않아서 원문에서 바로 찾음
        }

        // V11 보석: 스킬마다 피해 · 가속 칸의 보석 레벨 · 종류 · 귀속 + 기본 공격력 합 (스킬 순서 → 피해 → 가속 순)
        void ParseSkillGems(const OrderedJSON& root, Models::CharacterArmory& armory)
        {
            double baseAttackPercent{};   // 보석 기본 공격력 합 (퍼센트)
            for (const OrderedJSON& skill : GetItems(FindMember(root, KEY_ARMORY_SKILLS)))   // 스킬마다
            {
                for (const SkillGemSlot& slot : SKILL_GEM_SLOTS)   // 피해 · 가속 칸마다
                {
                    const OrderedJSON& gem{ FindMember(skill, slot.m_key) };   // 칸의 보석
                    if (!gem.is_object()) continue;                            // null = 빈 칸 (키가 없어도 같음)
                    const std::optional<int> level{ ReadGemLevel(gem) };       // 보석 레벨
                    if (!level.has_value()) continue;                          // 레벨을 못 읽은 보석은 건너뜀
                    armory.m_gemLevels.push_back(*level);                      // 레벨 기록
                    armory.m_gemKinds.emplace_back(slot.m_kind);               // 종류 기록 (같은 순서)
                    armory.m_gemBounds.push_back(IsGemBound(gem));             // 귀속 기록 (같은 순서)
                    baseAttackPercent += ReadGemBaseAttackPercent(GetString(FindMember(gem, KEY_TOOLTIP)));   // 기본 공격력 더함
                }
            }
            armory.m_gemBaseAttackRate = baseAttackPercent / PERCENT_DIVISOR;   // 퍼센트 → 비율 (8.8% → 0.088)
        }

        // 무기고 응답 트리 해석 (없는 캐릭터면 runtime_error, 두 공개 ParseArmory가 함께 씀)
        [[nodiscard]] Models::CharacterArmory ParseArmoryDocument(const OrderedJSON& root)  // 무기고 응답 해석
        {
            // 없는 이름은 200 + null (또는 프로필 null)
            const OrderedJSON& profile{ FindMember(root, KEY_PROFILE) };  // 프로필 노드
            if (!root.is_object() || !profile.is_object())  // 응답이나 프로필이 객체가 아니면
            {
                throw std::runtime_error{ std::string{ NOT_FOUND_MESSAGE } };  // 캐릭터를 찾을 수 없다는 오류
            }
            // 캐릭터를 찾은 응답인데 꼭 있어야 할 묶음이 없으면 형식 변경으로 신고 (값이 조용히 0이 되지 않게)
            if (FindMember(profile, KEY_COMBAT_POWER).is_null())  // 전투력 필드가 사라짐 (없거나 null)
                Core::APIFormatMonitor::Report("무기고", "ArmoryProfile.CombatPower 없음");  // 신고 (실행 중 한 번)
            if (!FindMember(root, KEY_EQUIPMENT).is_array())  // 장비 목록이 배열이 아님
                Core::APIFormatMonitor::Report("무기고", "ArmoryEquipment 배열 없음");  // 신고

            Models::CharacterArmory armory;  // 해석 결과
            armory.m_characterName = GetString(FindMember(profile, KEY_CHARACTER_NAME));  // 캐릭터 이름
            armory.m_className = GetString(FindMember(profile, KEY_CHARACTER_CLASS_NAME));  // 직업 이름
            armory.m_itemAvgLevel = ReadFlexibleNumber(FindMember(profile, KEY_ITEM_AVG_LEVEL)).value_or(0.0);  // 평균 아이템 레벨
            armory.m_combatPower = ReadFlexibleNumber(FindMember(profile, KEY_COMBAT_POWER));  // API 전투력
            if (armory.m_combatPower.has_value() && *armory.m_combatPower <= 0.0) armory.m_combatPower.reset();  // 0 이하면 없음 처리

            // 프로필 능력치 (V11: 치명 · 특화 · 신속 · 기량 · 최대 생명력 · 공격력, 값은 문자열 → 숫자, 이름이 없거나 값을 못 읽으면 건너뜀)
            for (const OrderedJSON& stat : GetItems(FindMember(profile, KEY_STATS)))  // 능력치마다
            {
                const std::string& statType{ GetString(FindMember(stat, KEY_TYPE)) };  // 능력치 이름
                const std::optional<double> statValue{ ReadFlexibleNumber(FindMember(stat, KEY_STAT_VALUE)) };  // 능력치 값 ("1,475" · 1475 모두)
                if (statType.empty() || !statValue.has_value()) continue;  // 이름이 없거나 값을 못 읽으면 건너뜀
                armory.m_stats.push_back(Models::CharacterStat{ statType, *statValue });  // 응답 순서대로 기록
            }

            // 장비: 모든 항목의 주스탯을 더하고(S0), 시뮬레이터 부위만 따로 보관
            std::size_t earringCount{};  // 귀걸이 개수
            std::size_t ringCount{};  // 반지 개수
            for (const OrderedJSON& entry : GetItems(FindMember(root, KEY_EQUIPMENT)))  // 장비 목록을 순회
            {
                Models::GearItem item;  // 장비 하나
                item.m_type = GetString(FindMember(entry, KEY_TYPE));  // 종류
                item.m_name = GetString(FindMember(entry, KEY_NAME));  // 이름
                item.m_grade = GetString(FindMember(entry, KEY_GRADE));  // 등급
                item.m_enhancement = ReadEnhancement(item.m_name);  // 재련 단계 (V10: 이름 앞 +N)
                // V11(12/23): 이름 앞 "+N"이 없어짐 → EnhanceLevel(슬롯 재련 단계)로 채움 (이름에 +N이 있으면 예전 뜻(에스더 진화 단계 등) 그대로)
                if (const OrderedJSON& enhanceLevel{ FindMember(entry, KEY_ENHANCE_LEVEL) }; !item.m_name.starts_with(PLUS_SIGN) && enhanceLevel.is_number())  // +N 없음 + 숫자 칸 있음
                {
                    item.m_enhancement = std::max(0, static_cast<int>(GetNumber(enhanceLevel)));   // 슬롯 재련 단계 (음수는 0)
                }

                const std::optional<Models::GearPart> part{ Models::FindGearPart(item.m_type) };  // 전투력 시뮬레이터 대상 부위
                const std::string& tooltipText{ GetString(FindMember(entry, KEY_TOOLTIP)) };  // 장비 툴팁 글자 (JSON 문자열)
                const TooltipTree tooltipTree{ ParseTooltip(tooltipText) };  // 툴팁은 장비마다 한 번만 해석 (실패 상태도 아래에서 함께 씀)
                ReadGearTooltip(tooltipTree, tooltipText, part == Models::GearPart::PART_WEAPON, item);  // 툴팁에서 재련 · 품질 · 능력치 · 연마 읽기
                if (const OrderedJSON& enchantLevel{ FindMember(entry, KEY_ENCHANT_LEVEL) }; enchantLevel.is_number())  // V11 마력 주입 위상 칸
                {
                    item.m_enchantLevel = std::max(0, static_cast<int>(GetNumber(enchantLevel)));   // API 값이 툴팁보다 우선 (음수는 0)
                }
                armory.m_totalMainStat += item.m_mainStat;  // 주스탯 합계에 더함

                // 악세서리 · 팔찌 · 스톤 · 완갑은 따로 정리
                const std::size_t earringsBefore{ earringCount };  // 이 장비를 읽기 전 귀걸이 수 (슬롯 번호 계산용)
                const std::size_t ringsBefore{ ringCount };        // 이 장비를 읽기 전 반지 수
                ParseEquipmentExtra(item, tooltipTree, armory.m_extra, earringCount, ringCount);  // 악세서리 · 팔찌 · 스톤 · 완갑 정보 읽기 (같은 트리 재사용)

                // 장신구 · 팔찌 · 스톤 장비 정보 (2부 이관 계산용 등급 · 품질 · 티어, 슬롯 번호는 ParseEquipmentExtra와 같은 규칙)
                if (item.m_type == ACCESSORY_TYPE_NECKLACE) armory.m_accessoryItems[ACCESSORY_NECKLACE_SLOT] = item;  // 목걸이
                else if (item.m_type == ACCESSORY_TYPE_EARRING && earringCount > earringsBefore) armory.m_accessoryItems[ACCESSORY_FIRST_EARRING_SLOT + earringsBefore] = item;  // 귀걸이 (순서대로)
                else if (item.m_type == ACCESSORY_TYPE_RING && ringCount > ringsBefore) armory.m_accessoryItems[ACCESSORY_FIRST_RING_SLOT + ringsBefore] = item;  // 반지 (순서대로)
                else if (item.m_type == BRACELET_TYPE && !armory.m_braceletItem.has_value()) armory.m_braceletItem = item;  // 팔찌
                else if (item.m_type == STONE_TYPE && !armory.m_stoneItem.has_value()) armory.m_stoneItem = item;  // 어빌리티 스톤
                else if (item.m_type == VAMBRACE_TYPE && !armory.m_vambraceItem.has_value()) armory.m_vambraceItem = item;  // 완갑 (2부 무기 공격력 · 연마)
                else if (item.m_type == BELT_TYPE && !armory.m_beltItem.has_value()) armory.m_beltItem = item;  // 허리띠 (V11 신규)
                else if (item.m_type == SIGIL_TYPE && !armory.m_sigilItem.has_value()) armory.m_sigilItem = item;  // 인장 (V11 신규)
                else if (item.m_type == Models::CombatPhaseData::ORB_TYPE && !armory.m_orbItem.has_value()) armory.m_orbItem = item;  // 보주 (전투력 점수 · 기본 공격력)
                else if (item.m_type == RELIC_TYPE && !armory.m_relicItem.has_value()) armory.m_relicItem = item;  // 성물 (V11 신규)

                if (!part.has_value()) continue;  // 대상 부위가 아니면 다음으로
                std::optional<Models::GearItem>& slot{ armory.m_gears[Models::ToGearIndex(*part)] };  // 부위 칸 참조
                if (!slot.has_value()) slot = std::move(item);   // 같은 부위가 두 번 오면 첫 항목
            }

            // 보석 (없으면 빈 목록)
            for (const OrderedJSON& gem : GetItems(FindMember(FindMember(root, KEY_GEM), KEY_GEMS)))  // 보석 목록을 순회
            {
                armory.m_gemLevels.push_back(static_cast<int>(GetNumber(FindMember(gem, KEY_LEVEL))));  // 보석 레벨 기록
                armory.m_gemBounds.push_back(IsGemBound(gem));  // 귀속 기록 (같은 순서)

                // 종류: 이름("10레벨 겁화의 보석", 태그 포함 가능)에 들어 있는 종류 글자 (없으면 빈 문자열)
                const std::string gemName{ StripTags(GetString(FindMember(gem, KEY_NAME))) };  // 보석 이름 (태그 제거)
                const auto kind{ std::ranges::find_if(GEM_KINDS, [&gemName](std::string_view candidate) { return gemName.contains(candidate); }) };  // 이름에 포함된 보석 종류 찾기
                armory.m_gemKinds.emplace_back(kind != GEM_KINDS.end() ? *kind : std::string_view{});  // 종류 기록 (모르면 빈 글자)
            }

            // 보석 이름에 종류가 없으면(예: "광휘의 보석") 스킬 효과 설명으로 구분 (피해 증가 = 겁화, 재사용 대기시간 감소 = 작열)
            for (const OrderedJSON& skill : GetItems(FindMember(FindMember(FindMember(root, KEY_GEM), KEY_EFFECTS), KEY_SKILLS)))  // 보석 효과의 스킬 목록을 순회
            {
                const auto slot{ static_cast<std::size_t>(GetNumber(FindMember(skill, KEY_GEM_SLOT))) };  // 보석 칸 번호
                if (slot >= armory.m_gemKinds.size() || !armory.m_gemKinds[slot].empty()) continue;  // 범위 밖이거나 종류를 이미 알면 건너뜀

                for (const OrderedJSON& description : GetItems(FindMember(skill, KEY_DESCRIPTION)))  // 스킬 설명을 순회
                {
                    const std::string& text{ GetString(description) };  // 설명 글자
                    if (text.contains(GEM_COOLDOWN_TEXT)) armory.m_gemKinds[slot] = GEM_COOLDOWN_KIND;  // 재사용 효과 설명이면 작열
                    else if (text.contains(GEM_DAMAGE_TEXT)) armory.m_gemKinds[slot] = GEM_DAMAGE_KIND;  // 피해 효과 설명이면 겁화
                }
            }

            // 보석 기본 공격력 총합 (퍼센트 → 비율, 없으면 0)
            const std::string gemEffectText{ StripTags(GetString(FindMember(FindMember(FindMember(root, KEY_GEM), KEY_EFFECTS), KEY_DESCRIPTION))) };  // 보석 효과 설명 글자
            if (const std::size_t marker{ gemEffectText.find(GEM_BASE_ATTACK_MARKER) }; marker != std::string::npos)  // "기본 공격력 총합" 표식을 찾으면
            {
                const std::size_t colon{ gemEffectText.find(':', marker) };  // 콜론 위치
                if (colon != std::string::npos) armory.m_gemBaseAttackRate = ParseDecimal(std::string_view{ gemEffectText }.substr(colon + 1, gemEffectText.find('%', colon) - colon - 1)).value_or(0.0) / PERCENT_DIVISOR;  // 퍼센트 값을 비율로 변환해 기록
            }

            // V11(12/23): 최상위 ArmoryGem이 없어짐 → 스킬별 DamageGem · HasteGem에서 보석 · 기본 공격력 합을 읽음 (V10 응답은 위 경로 그대로)
            if (!FindMember(root, KEY_GEM).is_object()) ParseSkillGems(root, armory);  // V11 보석 해석

            // 아바타 · 각인서 · 아크 패시브 · 아크 그리드 (응답에 없으면 기본값 그대로)
            ParseAvatars(FindMember(root, KEY_AVATARS), armory.m_extra);  // 아바타 해석
            ParseBooks(FindMember(root, KEY_ENGRAVING), armory.m_extra);  // 각인서 해석
            ParseArkPassive(FindMember(root, KEY_ARK_PASSIVE), armory.m_extra);  // 아크 패시브 해석
            ParseArkGrid(FindMember(root, KEY_ARK_GRID), armory.m_extra);  // 아크 그리드 해석
            return armory;  // 해석 결과 반환
        }
    }  // 파일 내부 전용 영역 끝

    Models::CharacterArmory ParseArmory(std::string_view jsonText)  // 무기고 응답 글자 해석 (새 경로)
    {
        return ParseArmoryDocument(ParseDocument(jsonText));  // nlohmann 트리를 JSONValue로 옮기지 않고 바로 해석 (형식 오류는 ArmoryFormatError)
    }

    Models::CharacterArmory ParseArmory(const JSONValue& root)  // 무기고 응답 트리 해석 (예전 경로 호환, Self_Test가 사용)
    {
        // JSONValue → JSON 글자 → nlohmann 트리 (WriteJSONText는 정수 · 실수를 되읽으면 같은 double이 되게 쓰고, 키 순서도 그대로)
        return ParseArmoryDocument(ParseDocument(WriteJSONText(root)));  // 새 경로와 같은 해석기로 처리
    }
}
