export module LostArkMultiTool.Services.JSONHelper;

import std;                                   // std::string_view · std::int64_t
import LostArkMultiTool.Services.JSONValue;   // JSON 값 · 종류

// 저장 파일을 읽고 쓰는 저장소들이 똑같이 갖고 있던 JSON 도우미
export namespace LostArkMultiTool::Services
{
    // 없거나 null인 값인지 (없는 키도 FindMember가 null을 돌려주므로 "없음"과 "null"은 같은 취급)
    [[nodiscard]] bool IsNullOrMissing(const JSONValue& value) noexcept;

    // 숫자 → JSON 숫자
    [[nodiscard]] JSONValue MakeNumber(int value);            // 정수
    [[nodiscard]] JSONValue MakeNumber(std::int64_t value);   // 큰 정수 (골드 · 시세)
    [[nodiscard]] JSONValue MakeNumber(double value);         // 실수

    // 구조가 어긋나면 예외를 던지는 읽기 도우미 (저장소마다 하나 → 예외 문구만 다름, JSONFileStore가 손상으로 보고 백업으로 복구)
    class JSONStrictReader
    {
    public:
        // structureError = 구조가 어긋났을 때의 예외 문구 (상수 문자열을 가리킴)
        explicit constexpr JSONStrictReader(std::string_view structureError) noexcept : m_structureError{ structureError } {}

        [[noreturn]] void ThrowStructureError() const;                          // 구조 오류 예외
        void RequireType(const JSONValue& value, JSONType expected) const;      // 종류가 기대와 다르면 구조 오류

        // 숫자 멤버 (없거나 null이면 기본값, 숫자가 아니면 구조 오류)
        [[nodiscard]] double ReadNumber(const JSONValue& object, std::string_view key, double fallback) const;

    private:
        std::string_view m_structureError;   // 예외 문구 (UTF-8)
    };
}