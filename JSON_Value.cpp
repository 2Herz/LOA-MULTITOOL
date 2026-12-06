module;   // 전역 모듈 조각 시작 (외부 헤더는 import std보다 먼저 여기서만 include)

#include <nlohmann/json.hpp>   // nlohmann/json v3.12.0 단일 헤더 (ThirdParty/nlohmann, ordered_json으로 키 순서 유지)

module LostArkMultiTool.Services.JSONValue;   // 이 파일이 구현하는 모듈

import std;   // 표준 라이브러리 모듈

namespace LostArkMultiTool::Services   // 서비스 계층 네임스페이스
{
    namespace   // 이 파일 안에서만 쓰는 도우미
    {
        using OrderedJSON = nlohmann::ordered_json;   // 객체 키를 넣은 순서 그대로 지키는 nlohmann JSON 트리
        using NodeKind = OrderedJSON::value_t;        // nlohmann 값 종류 (null · 불리언 · 숫자 3종 · 문자열 · 배열 · 객체 …)

        constexpr std::string_view JSON_FORMAT_ERROR_MESSAGE{ "JSON 형식이 올바르지 않습니다." };   // API 응답 · 저장 파일 공용 오류 문구
        constexpr std::string_view UTF8_BOM{ "\xEF\xBB\xBF" };                                       // UTF-8 BOM (기존 파서는 형식 오류로 봤음 → 그대로 유지)
        constexpr bool ALLOW_PARSE_EXCEPTIONS{ true };                                               // 형식 오류를 예외로 받음 (잡아서 runtime_error로 바꿈)
        constexpr bool IGNORE_COMMENTS{ false };                                                     // 주석 허용 안 함 (기존 파서와 같음)

        // ===== 쓰기 형식 =====
        constexpr int PRETTY_INDENT_WIDTH{ 2 };                                    // 들여쓰기 2칸 (기존 출력과 같음)
        constexpr char PRETTY_INDENT_CHAR{ ' ' };                                  // 들여쓰기 글자 = 공백
        constexpr bool ENSURE_ASCII{ false };                                      // 한글 등 UTF-8 바이트는 \u 이스케이프 없이 그대로
        constexpr double MAX_EXACT_INTEGER{ 9'007'199'254'740'992.0 };             // 2^53 (double이 정수를 정확히 담는 한계, 기존 출력 규칙과 같음)
        constexpr char LINE_FEED{ '\n' };                                          // 문서 끝 줄바꿈 (기존 출력과 같음)

        // 형식 오류를 기존 계약대로 std::runtime_error로 던짐
        [[noreturn]] void ThrowFormatError()
        {
            throw std::runtime_error{ std::string{ JSON_FORMAT_ERROR_MESSAGE } };   // 문구는 기존과 같음
        }

        // nlohmann 트리 → JSONValue 트리 (문자열은 옮겨서 복사를 줄임)
        JSONValue ToJSONValue(OrderedJSON& node)
        {
            switch (node.type())   // 값 종류별로 나눔
            {
                case NodeKind::boolean:                                              // 불리언
                    return JSONValue::CreateBool(node.get<bool>());                  // true / false 그대로

                case NodeKind::number_integer:                                       // 음의 정수
                case NodeKind::number_unsigned:                                      // 양의 정수
                case NodeKind::number_float:                                         // 실수 (또는 정수 범위를 넘는 큰 수)
                    return JSONValue::CreateNumber(node.get<double>());              // 숫자는 모두 double 하나로 (기존과 같음)

                case NodeKind::string:                                               // 문자열
                    return JSONValue::CreateString(std::move(node.get_ref<std::string&>()));   // UTF-8 바이트 그대로 옮김

                case NodeKind::array:                                                // 배열
                {
                    std::vector<JSONValue> items;                                    // 변환한 원소들
                    items.reserve(node.size());                                      // 원소 수만큼 미리 확보
                    for (OrderedJSON& item : node) items.push_back(ToJSONValue(item));   // 순서대로 재귀 변환
                    return JSONValue::CreateArray(std::move(items));                 // 배열 값
                }

                case NodeKind::object:                                               // 객체
                {
                    std::vector<std::string> keys;                                   // 키들 (넣은 순서)
                    std::vector<JSONValue> values;                                   // 값들 (키와 같은 순서)
                    keys.reserve(node.size());                                       // 멤버 수만큼 미리 확보
                    values.reserve(node.size());                                     // 멤버 수만큼 미리 확보
                    for (auto member{ node.begin() }; member != node.end(); ++member)   // ordered_json은 넣은 순서대로 순회
                    {
                        keys.push_back(member.key());                                // 키 복사
                        values.push_back(ToJSONValue(member.value()));               // 값 재귀 변환
                    }
                    return JSONValue::CreateObject(std::move(keys), std::move(values));   // 객체 값
                }

                default:                                                             // null (해석 결과에 binary · discarded는 나오지 않음)
                    return JSONValue{};                                              // null 값
            }
        }

        // JSONValue 숫자 → nlohmann 숫자 (정수로 떨어지면 정수로 넣어 "3.0"이 아니라 "3"으로 찍히게)
        OrderedJSON ToOrderedNumber(double number)
        {
            const bool isExactInteger{ std::trunc(number) == number && std::abs(number) < MAX_EXACT_INTEGER };   // 기존 규칙: 2^53 미만 정수
            if (isExactInteger) return OrderedJSON(static_cast<std::int64_t>(number));                         // 지수 표기 없이 정수 그대로 (예: 100000000)
            return OrderedJSON(number);                                                                        // 나머지는 nlohmann 실수 형식 (NaN · 무한대는 null)
        }

        // JSONValue 트리 → nlohmann 트리 (주의: nlohmann은 중괄호 한 개짜리 초기화가 배열로 해석될 수 있어 괄호로 생성)
        OrderedJSON ToOrdered(const JSONValue& value)
        {
            switch (value.GetType())   // 값 종류별로 나눔
            {
                case JSONType::BOOL_VALUE:                                           // 불리언
                    return OrderedJSON(value.GetBool());                             // true / false

                case JSONType::NUMBER_VALUE:                                         // 숫자
                    return ToOrderedNumber(value.GetNumber());                       // 정수 · 실수 구분해서

                case JSONType::STRING_VALUE:                                         // 문자열
                    return OrderedJSON(value.GetString());                           // UTF-8 그대로

                case JSONType::ARRAY_VALUE:                                          // 배열
                {
                    OrderedJSON items(OrderedJSON::array());                         // 빈 배열 ("[]"로 찍힘)
                    for (const JSONValue& item : value.GetItems()) items.push_back(ToOrdered(item));   // 순서대로 재귀 변환
                    return items;                                                    // 배열 노드
                }

                case JSONType::OBJECT_VALUE:                                         // 객체
                {
                    OrderedJSON members(OrderedJSON::object());                      // 빈 객체 ("{}"로 찍힘)
                    for (const auto& [key, member] : std::views::zip(value.GetKeys(), value.GetValues()))   // 키 · 값을 같은 순서로
                    {
                        members[key] = ToOrdered(member);                            // 넣은 순서대로 추가 (같은 키가 또 오면 뒤 값으로 덮어씀)
                    }
                    return members;                                                  // 객체 노드
                }

                default:                                                             // null
                    return OrderedJSON(nullptr);                                     // null 노드
            }
        }
    }

    JSONValue::JSONValue() noexcept = default;   // null 값

    // 불리언 값 생성
    JSONValue JSONValue::CreateBool(bool value)
    {
        JSONValue result;                          // null에서 시작
        result.m_type = JSONType::BOOL_VALUE;      // 종류 = 불리언
        result.m_boolValue = value;                // 값 저장
        return result;                             // 완성된 값
    }

    // 숫자 값 생성
    JSONValue JSONValue::CreateNumber(double value)
    {
        JSONValue result;                          // null에서 시작
        result.m_type = JSONType::NUMBER_VALUE;    // 종류 = 숫자
        result.m_numberValue = value;              // 값 저장
        return result;                             // 완성된 값
    }

    // 문자열 값 생성
    JSONValue JSONValue::CreateString(std::string value)
    {
        JSONValue result;                          // null에서 시작
        result.m_type = JSONType::STRING_VALUE;    // 종류 = 문자열
        result.m_stringValue = std::move(value);   // 값 옮김
        return result;                             // 완성된 값
    }

    // 배열 값 생성
    JSONValue JSONValue::CreateArray(std::vector<JSONValue> items)
    {
        JSONValue result;                          // null에서 시작
        result.m_type = JSONType::ARRAY_VALUE;     // 종류 = 배열
        result.m_items = std::move(items);         // 원소 옮김
        return result;                             // 완성된 값
    }

    // 객체 값 생성 (키 · 값은 같은 순서)
    JSONValue JSONValue::CreateObject(std::vector<std::string> keys, std::vector<JSONValue> values)
    {
        JSONValue result;                          // null에서 시작
        result.m_type = JSONType::OBJECT_VALUE;    // 종류 = 객체
        result.m_keys = std::move(keys);           // 키 옮김
        result.m_items = std::move(values);        // 값 옮김
        return result;                             // 완성된 값
    }

    // 값 종류
    JSONType JSONValue::GetType() const noexcept
    {
        return m_type;   // 저장된 종류
    }

    // 불리언 (불리언이 아니면 false)
    bool JSONValue::GetBool() const noexcept
    {
        return m_type == JSONType::BOOL_VALUE && m_boolValue;   // 불리언일 때만 값
    }

    // 숫자 (숫자가 아니면 0)
    double JSONValue::GetNumber() const noexcept
    {
        return m_type == JSONType::NUMBER_VALUE ? m_numberValue : 0.0;   // 숫자일 때만 값
    }

    // 문자열 (문자열이 아니면 빈 문자열)
    const std::string& JSONValue::GetString() const noexcept
    {
        static const std::string EMPTY_STRING{};                                  // 공용 빈 문자열
        return m_type == JSONType::STRING_VALUE ? m_stringValue : EMPTY_STRING;   // 문자열일 때만 값
    }

    // 배열 원소 (배열이 아니면 빈 목록)
    const std::vector<JSONValue>& JSONValue::GetItems() const noexcept
    {
        static const std::vector<JSONValue> EMPTY_ITEMS{};                    // 공용 빈 목록
        return m_type == JSONType::ARRAY_VALUE ? m_items : EMPTY_ITEMS;       // 배열일 때만 원소
    }

    // 객체 키 목록 (객체가 아니면 빈 목록)
    const std::vector<std::string>& JSONValue::GetKeys() const noexcept
    {
        static const std::vector<std::string> EMPTY_KEYS{};                   // 공용 빈 목록
        return m_type == JSONType::OBJECT_VALUE ? m_keys : EMPTY_KEYS;        // 객체일 때만 키
    }

    // 객체 값 목록 (객체가 아니면 빈 목록)
    const std::vector<JSONValue>& JSONValue::GetValues() const noexcept
    {
        static const std::vector<JSONValue> EMPTY_VALUES{};                   // 공용 빈 목록
        return m_type == JSONType::OBJECT_VALUE ? m_items : EMPTY_VALUES;     // 객체일 때만 값
    }

    // 객체에서 키로 값 찾기 (없거나 객체가 아니면 null)
    const JSONValue& JSONValue::FindMember(std::string_view key) const noexcept
    {
        static const JSONValue NULL_NODE{};                                   // 공용 null 값
        if (m_type != JSONType::OBJECT_VALUE) return NULL_NODE;               // 객체가 아니면 null

        for (std::size_t index{}; index < m_keys.size(); ++index)             // 앞에서부터 찾음
        {
            if (m_keys[index] == key) return m_items[index];                  // 처음 맞는 키의 값
        }
        return NULL_NODE;                                                     // 없으면 null
    }

    // JSON 문자열 → 트리 (nlohmann/json으로 해석, 형식이 잘못되면 std::runtime_error)
    JSONValue ParseJSONText(std::string_view text)
    {
        if (text.starts_with(UTF8_BOM)) ThrowFormatError();   // nlohmann은 BOM을 건너뛰지만 기존 파서는 오류였음 (호출하는 쪽이 BOM을 미리 뗌)

        OrderedJSON document;   // 해석 결과
        try
        {
            // 포인터 범위로 넘김 (string_view는 NUL로 끝나지 않을 수 있음) · 콜백 없음 · 예외 사용 · 주석 금지
            document = OrderedJSON::parse(text.data(), text.data() + text.size(), nullptr, ALLOW_PARSE_EXCEPTIONS, IGNORE_COMMENTS);
        }
        catch (const OrderedJSON::exception&)   // parse_error(문법) · out_of_range(숫자 넘침) 등
        {
            ThrowFormatError();   // 기존 계약대로 runtime_error로 바꿔 던짐
        }
        return ToJSONValue(document);   // JSONValue 트리로 옮김
    }

    // 트리 → 사람이 읽기 쉬운 JSON 문자열 (nlohmann dump: 2칸 들여쓰기, 키 순서 유지, 한글 그대로, 끝에 줄바꿈)
    std::string WriteJSONText(const JSONValue& value)
    {
        // 잘못된 UTF-8 바이트는 예외 대신 U+FFFD로 바꿔서 저장이 실패하지 않게 함
        std::string out{ ToOrdered(value).dump(PRETTY_INDENT_WIDTH, PRETTY_INDENT_CHAR, ENSURE_ASCII, OrderedJSON::error_handler_t::replace) };
        out.push_back(LINE_FEED);   // 문서 끝 줄바꿈 (기존과 같음)
        return out;                 // 완성된 문자열
    }
}
