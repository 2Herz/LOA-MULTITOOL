module LostArkMultiTool.Vision.OCRTextParser;  // OCR 글자 해석 모듈 구현

import std;  // 표준 라이브러리 모듈 가져오기

namespace LostArkMultiTool::Vision::OCRTextParser  // OCR 해석 네임스페이스 시작
{
    namespace  // 이 파일 전용 도우미
    {
        // 띄어쓰기 · 탭인지
        [[nodiscard]] bool IsBlank(wchar_t value) noexcept
        {
            return value == L' ' || value == L'\t';   // 지울 글자
        }

        // pattern과 가장 비슷한 text 안 구간: (거리, 구간 끝 위치) — 앞뒤 글자는 공짜로 건너뜀 (반전역 정렬)
        [[nodiscard]] std::pair<std::size_t, std::size_t> FindBestMatch(std::wstring_view pattern, std::wstring_view text)
        {
            const std::size_t columns = text.size() + 1;                    // 열 수 (text 위치 0 ~ n)
            std::vector<std::size_t> previous(columns, 0);                  // pattern 0글자: 어디서 시작해도 거리 0
            std::vector<std::size_t> current(columns, 0);                   // 이번 줄
            for (std::size_t row = 1; row <= pattern.size(); ++row)         // pattern 글자마다
            {
                current[0] = row;                                           // text를 하나도 안 쓰면 pattern 글자 수만큼 지움
                for (std::size_t column = 1; column < columns; ++column)    // text 글자마다
                {
                    const std::size_t substitute = previous[column - 1] + (pattern[row - 1] == text[column - 1] ? 0 : 1);   // 바꾸기
                    current[column] = std::min({ substitute, previous[column] + 1, current[column - 1] + 1 });             // 바꾸기 · 지우기 · 넣기 중 최소
                }
                std::swap(previous, current);                               // 다음 줄로
            }
            const auto best = std::ranges::min_element(previous);           // 마지막 줄의 최소 (끝 위치 자유)
            return { *best, static_cast<std::size_t>(best - previous.begin()) };   // 거리 · 끝 위치
        }

        // 띄어쓰기를 지운 글자 + 지운 글자의 각 위치가 원래 몇 번째였는지
        [[nodiscard]] std::pair<std::wstring, std::vector<std::size_t>> CompactWithMap(std::wstring_view text)
        {
            std::wstring compact;                    // 지운 글자
            std::vector<std::size_t> positions;      // 원래 위치
            for (std::size_t index = 0; index < text.size(); ++index)   // 글자마다
            {
                if (IsBlank(text[index])) continue;  // 띄어쓰기는 건너뜀
                compact += text[index];              // 글자 추가
                positions.push_back(index);          // 원래 위치 기록
            }
            return { std::move(compact), std::move(positions) };   // 결과
        }
    }

    std::wstring Compact(std::wstring_view text)
    {
        return CompactWithMap(text).first;   // 띄어쓰기 지운 글자
    }

    std::size_t FindDistance(std::wstring_view pattern, std::wstring_view text)
    {
        return FindBestMatch(pattern, text).first;   // 가장 작은 거리
    }
}
