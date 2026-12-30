module LostArkMultiTool.Services.JSONHelper;

import std;                                   // std::runtime_error · std::string
import LostArkMultiTool.Services.JSONValue;   // JSON 값 · 종류

namespace LostArkMultiTool::Services
{
    // 없거나 null인 값인지
    bool IsNullOrMissing(const JSONValue& value) noexcept
    {
        return value.GetType() == JSONType::NULL_VALUE;   // 없는 키도 null로 옴
    }

    // 정수 → JSON 숫자
    JSONValue MakeNumber(int value)
    {
        return JSONValue::CreateNumber(static_cast<double>(value));   // JSON 숫자는 실수로 보관
    }

    // 큰 정수 → JSON 숫자
    JSONValue MakeNumber(std::int64_t value)
    {
        return JSONValue::CreateNumber(static_cast<double>(value));   // JSON 숫자는 실수로 보관
    }

    // 실수 → JSON 숫자
    JSONValue MakeNumber(double value)
    {
        return JSONValue::CreateNumber(value);   // 그대로
    }

    // 구조가 어긋남 → 예외 (JSONFileStore가 손상으로 처리)
    void JSONStrictReader::ThrowStructureError() const
    {
        throw std::runtime_error{ std::string{ m_structureError } };   // 저장소마다 다른 문구
    }

    // 값 종류 확인
    void JSONStrictReader::RequireType(const JSONValue& value, JSONType expected) const
    {
        if (value.GetType() != expected) ThrowStructureError();   // 다르면 구조 오류
    }

    // 숫자 멤버 읽기
    double JSONStrictReader::ReadNumber(const JSONValue& object, std::string_view key, double fallback) const
    {
        const JSONValue& value{ object.FindMember(key) };   // 멤버 (없으면 null)
        if (IsNullOrMissing(value)) return fallback;        // 없으면 기본값

        RequireType(value, JSONType::NUMBER_VALUE);         // 숫자여야 함
        return value.GetNumber();                           // 저장된 숫자
    }
}