module LostArkMultiTool.Services.ArmoryParser;  // 무기고 해석기 모듈 구현: 툴팁 글자 도구 (태그 지우기 · 숫자 읽기 · 줄 나누기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Models.CharacterArmory;  // 장비 효과 줄 모델 가져오기
import LostArkMultiTool.Models.CombatExtraState;  // 공백 정리 도우미 가져오기

namespace LostArkMultiTool::Services::ArmoryText  // 모듈 안에서만 쓰는 툴팁 글자 도구 네임스페이스 시작
{
    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        constexpr char TAG_OPEN{ '<' };  // 태그 시작 글자
        constexpr char TAG_CLOSE{ '>' };  // 태그 끝 글자
        constexpr char DIGIT_SEPARATOR{ ',' };  // 숫자 천 단위 구분 글자
        constexpr int DECIMAL_BASE{ 10 };  // 숫자 변환 기준 (10진수)
        constexpr char DECIMAL_POINT{ '.' };                                       // 수치의 소수점 글자
        constexpr std::string_view EFFECT_VALUE_SEPARATOR{ " +" };                 // 효과 줄의 이름과 수치 사이 글자 ("스킬 피해 +0.37%")
        constexpr char BRACKET_OPEN{ '[' };  // 대괄호 시작 글자
        constexpr char BRACKET_CLOSE{ ']' };  // 대괄호 끝 글자
        constexpr char BREAK_TAG_FIRST{ 'b' };  // 줄바꿈 태그 첫 글자
        constexpr char BREAK_TAG_SECOND{ 'r' };  // 줄바꿈 태그 둘째 글자

        // ASCII 대소문자를 가리지 않고 같은 글자인지 (태그 이름 비교용)
        [[nodiscard]] bool EqualsIgnoreCase(char first, char second) noexcept
        {  // 대소문자 구분 없이 글자 비교
            return std::tolower(static_cast<unsigned char>(first)) == std::tolower(static_cast<unsigned char>(second));  // 소문자로 바꿔 비교
        }
    }

    // "1,764.17" · "1764.17" → 숫자 (쉼표는 무시, 읽을 수 없으면 nullopt)
    std::optional<double> ParseDecimal(std::string_view text)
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

    // <...> 태그를 지운 글자 (태그 자리는 공백 하나 → "+123<BR>힘" 같은 글자가 붙지 않게)
    std::string StripTags(std::string_view text)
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

    // 표시 위치 뒤의 첫 정수 (공백 · '+'는 건너뜀, 쉼표는 무시, 숫자가 없으면 nullopt)
    std::optional<long long> ReadNumberAt(std::string_view text, std::size_t position)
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
    std::optional<long long> ReadNumberBefore(std::string_view text, std::size_t end)
    {
        end = std::min(end, text.size());  // 글자 끝을 넘지 않게 맞춤 (경계 검사)
        while (end > 0 && text[end - 1] == ' ') --end;  // 숫자 뒤의 공백 건너뜀 (태그 자리)
        std::size_t begin{ end };  // 숫자 시작 위치
        while (begin > 0 && ((text[begin - 1] >= '0' && text[begin - 1] <= '9') || text[begin - 1] == DIGIT_SEPARATOR)) --begin;  // 숫자 · 쉼표가 이어지는 만큼 앞으로
        while (begin < end && text[begin] == DIGIT_SEPARATOR) ++begin;  // 문장의 쉼표가 숫자 앞에 붙었으면 뺌
        return ReadNumberAt(text.substr(0, end), begin);  // 그 자리의 정수 읽기
    }

    // 표시 글자 뒤의 숫자 (표시가 없으면 nullopt)
    std::optional<long long> ReadNumberAfter(std::string_view text, std::string_view marker, std::size_t from, std::size_t until)
    {
        const std::size_t found{ text.find(marker, from) };  // 표식 위치 찾기
        if (found == std::string_view::npos || found >= until) return std::nullopt;  // 표식이 없거나 범위 밖이면 값 없음
        return ReadNumberAt(text, found + marker.size());  // 표식 뒤의 숫자 읽기
    }

    // HTML 글자를 <br> 기준으로 줄 나누기 (대소문자 무시, 태그는 그대로 남김)
    std::vector<std::string> SplitBreaks(std::string_view html)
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

    // 한 줄 HTML → 태그를 지우고 공백을 정리한 글자
    std::string CleanLine(std::string_view htmlLine)
    {  // 태그를 지우고 공백을 정리한 줄 반환
        return Models::NormalizeSpaces(StripTags(htmlLine));
    }

    // V11 효과 상자 본문(HTML) → 효과 줄들 ("스킬 피해 +0.37%" · "힘 / 민첩 / 지능 +4250", 수치를 못 읽은 줄은 건너뜀, 상자가 없으면 빈 목록)
    std::vector<Models::GearEffectLine> ReadEffectLines(const std::string* body)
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
    std::vector<std::pair<std::string, int>> FindLevelTags(std::string_view text)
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
    std::vector<int> ExtractIntegers(std::string_view text)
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
}
