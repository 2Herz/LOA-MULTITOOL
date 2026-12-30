module LostArkMultiTool.Vision.CharacterDetector;  // 현재 접속 캐릭터 인식기 모듈 구현: 2부 캐릭터 정보 창 (제목 기준 이름 · 레벨 읽기, 닮은 이름 가리기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.TextEncoding;  // 이름 UTF-8 바꾸기 가져오기
import LostArkMultiTool.Vision.FrameImage;  // 캡처 프레임 가져오기
import LostArkMultiTool.Vision.NameplateMemory;  // 이름표 모양 기억 가져오기
import LostArkMultiTool.Vision.OCRTextParser;  // 띄어쓰기 지우기 · 편집 거리 가져오기
import LostArkMultiTool.Vision.TextRecognizer;  // 글자 인식 가져오기

namespace LostArkMultiTool::Vision  // 화면 인식 네임스페이스 시작
{
    using namespace CharacterDetail;   // 구현 파일들이 함께 쓰는 도우미

    namespace  // 이 파일 전용 상수 · 도우미
    {
        // ----- 2부 캐릭터 정보 창 ("Lv." 줄이 없고 위에서부터 직업 · 이름 · "장착 아이템 레벨" 제목 · 숫자 · "전투력") -----
        // 창을 옮길 수 있어 화면 좌표 대신 제목 글자를 기준으로, 거리는 모두 제목 글자 가로 폭의 배수로 적음 (게임 화면 크기가 달라도 같은 비율)
        constexpr std::wstring_view PART2_TITLE_TEXT{ L"장착아이템레벨" };   // 기준 제목 (띄어쓰기 없이)
        constexpr std::size_t PART2_TITLE_MAX_DISTANCE{ 6 };           // 제목 자모 오인식 허용 (자모 21개 중 · 다른 글자 줄은 14 이상)
        constexpr std::size_t PART2_TITLE_EXTRA_LENGTH{ 1 };           // 제목 글자 수가 달라도 되는 폭
        constexpr double PART2_NAME_CENTER_Y{ -0.97 };                 // 이름 줄 세로 가운데 (제목 가운데에서 위로)
        constexpr double PART2_NAME_Y_TOLERANCE{ 0.10 };               // 이름 줄 세로 오차 (직업 줄은 0.2 위라 걸러짐)
        constexpr double PART2_NAME_X_TOLERANCE{ 0.20 };               // 이름 줄 가로 가운데 오차
        constexpr double PART2_NAME_HALF_WIDTH{ 0.95 };                // 이름 영역 가로 절반 (왼쪽 원정대 레벨 숫자는 뺌)
        constexpr double PART2_NAME_WIDE_TOP{ -1.40 };                 // 넓은 이름 영역 위 (직업 줄 포함, 글자가 많을수록 OCR이 안정적)
        constexpr double PART2_NAME_WIDE_BOTTOM{ -0.70 };              // 넓은 이름 영역 아래
        constexpr double PART2_NAME_THIN_TOP{ -1.12 };                 // 좁은 이름 영역 위 (이름 줄만)
        constexpr double PART2_NAME_THIN_BOTTOM{ -0.80 };              // 좁은 이름 영역 아래
        constexpr double PART2_LEVEL_HALF_WIDTH{ 0.75 };               // 레벨 숫자 영역 가로 절반
        constexpr double PART2_LEVEL_TOP{ 0.12 };                      // 레벨 숫자 영역 위 (제목 바로 아래)
        constexpr double PART2_LEVEL_BOTTOM{ 0.70 };                   // 레벨 숫자 영역 아래 ("전투력" 제목은 0.9라 전투력 숫자와 안 섞임)
        constexpr std::size_t PART2_LEVEL_MIN_VOTES{ 2 };              // 같은 레벨이 이만큼 나와야 인정 (한 번 읽기는 소수를 틀릴 때가 있음)
        constexpr std::size_t PART2_NAME_MIN_VOTES{ 2 };               // 같은 이름으로 맞은 읽기가 이만큼 나와야 인정 (글자가 똑같으면 한 번으로 충분)
        constexpr std::size_t PART2_SIMILAR_MIN_LENGTH{ 3 };           // 닮은 자모 비교를 쓸 이름 길이 하한 (짧은 이름은 우연히 맞기 쉬움)
        constexpr int SIMILAR_JAMO_COST{ 1 };                          // 모양이 닮은 자모로 잘못 읽은 값
        constexpr int OTHER_JAMO_COST{ 2 };                            // 닮지 않은 자모로 잘못 읽은 값
        constexpr int MAX_NAME_COST{ 2 };                              // 이름으로 볼 값 상한 (닮은 자모 두 개 또는 다른 자모 하나)
        constexpr int PLATE_NAME_COST_MARGIN{ 2 };                     // 이름표: 둘째로 비슷한 이름이 이만큼은 더 멀어야 믿음 (비슷한 이름이 둘이면 정보 창을 기다림)
        constexpr int LEVEL_NAME_COST{ 4 };                            // 아이템 레벨로 가릴 때 후보로 볼 이름 값 상한
        constexpr std::size_t LEVEL_NAME_MIN_READS{ 2 };               // 그 후보로 읽힌 횟수 하한
        constexpr double LEVEL_MATCH_TOLERANCE{ 0.02 };                // 저장된 레벨과 화면 레벨이 같다고 볼 차이 (소수 셋째 자리 반올림)
        // 작은 글씨 OCR이 서로 바꿔 읽는 닮은 자모 묶음 (한글 자모 번호 순서표와 함께 씀)
        constexpr std::wstring_view CHO_ORDER{ L"ㄱㄲㄴㄷㄸㄹㅁㅂㅃㅅㅆㅇㅈㅉㅊㅋㅌㅍㅎ" };                      // 초성 번호 순서
        constexpr std::wstring_view JUNG_ORDER{ L"ㅏㅐㅑㅒㅓㅔㅕㅖㅗㅘㅙㅚㅛㅜㅝㅞㅟㅠㅡㅢㅣ" };                 // 중성 번호 순서
        constexpr std::wstring_view JONG_ORDER{ L" ㄱㄲㄳㄴㄵㄶㄷㄹㄺㄻㄼㄽㄾㄿㅀㅁㅂㅄㅅㅆㅇㅈㅊㅋㅌㅍㅎ" };   // 종성 번호 순서 (첫 칸은 받침 없음)
        constexpr std::array<std::wstring_view, 4> CHO_GROUPS{ L"ㄱㄲㅋ", L"ㄷㄸㅌ", L"ㅁㅂㅃㅇㅎ", L"ㅅㅆㅈㅉㅊ" };              // 닮은 초성
        constexpr std::array<std::wstring_view, 5> JUNG_GROUPS{ L"ㅏㅑㅣ", L"ㅓㅕㅣ", L"ㅐㅒㅔㅖ", L"ㅗㅛㅡ", L"ㅜㅠㅡ" };          // 닮은 중성 (짧은 획 하나 차이)
        constexpr std::array<std::wstring_view, 6> JONG_GROUPS{ L"ㄱㄲㄳㅋ", L"ㄴㄵㄶ", L"ㄷㅌ", L"ㄹㄺㄻㄼㄽㄾㄿㅀ", L"ㅁㅂㅄㅇㅎ", L"ㅅㅆㅈㅊ" };   // 닮은 종성 (겹받침끼리)

        // ----- 이름 비교 (자모 단위) -----
        constexpr wchar_t HANGUL_FIRST{ 0xAC00 };                      // 한글 음절 첫 글자 (가)
        constexpr wchar_t HANGUL_LAST{ 0xD7A3 };                       // 한글 음절 끝 글자 (힣)
        constexpr int JUNG_JONG_COUNT{ 588 };                          // 초성 하나당 음절 수 (중성 21 × 종성 28)
        constexpr int JONG_COUNT{ 28 };                                // 종성 수 (받침 없음 포함)
        constexpr int CHO_TAG{ 0x10000 };                              // 초성 토큰 구분 값 (다른 글자와 겹치지 않게)
        constexpr int JUNG_TAG{ 0x20000 };                             // 중성 토큰 구분 값
        constexpr int JONG_TAG{ 0x30000 };                             // 종성 토큰 구분 값

        // OCR 앞에 이미지를 다듬는 방법
        enum class ReadFilter
        {
            FILTER_NEAREST,   // 가까운 픽셀 확대
            FILTER_SMOOTH,    // 흑백 부드러운 확대
            FILTER_BINARY,    // 부드러운 확대 + 흰 바탕 검은 글자
        };
        // 읽기 방법 하나 (방법마다 틀리는 자모가 달라 여러 번 읽어 비교)
        struct ReadMethod
        {
            ReadFilter m_filter;   // 다듬는 방법
            int m_scale;           // 확대 배율
            double m_top;          // 영역 위 (제목 폭 배수)
            double m_bottom;       // 영역 아래 (제목 폭 배수)
        };
        // 이름 읽기 방법들
        constexpr std::array<ReadMethod, 7> PART2_NAME_METHODS
        { {
            { ReadFilter::FILTER_NEAREST, 3, PART2_NAME_WIDE_TOP, PART2_NAME_WIDE_BOTTOM },   // 넓은 영역 그대로 3배
            { ReadFilter::FILTER_SMOOTH, 3, PART2_NAME_WIDE_TOP, PART2_NAME_WIDE_BOTTOM },    // 넓은 영역 부드럽게 3배
            { ReadFilter::FILTER_SMOOTH, 4, PART2_NAME_THIN_TOP, PART2_NAME_THIN_BOTTOM },    // 이름 줄만 부드럽게 4배
            { ReadFilter::FILTER_BINARY, 4, PART2_NAME_WIDE_TOP, PART2_NAME_WIDE_BOTTOM },    // 넓은 영역 이진화 4배
            { ReadFilter::FILTER_SMOOTH, 4, PART2_NAME_WIDE_TOP, PART2_NAME_WIDE_BOTTOM },    // 넓은 영역 부드럽게 4배
            { ReadFilter::FILTER_BINARY, 4, PART2_NAME_THIN_TOP, PART2_NAME_THIN_BOTTOM },    // 이름 줄만 이진화 4배
            { ReadFilter::FILTER_BINARY, 5, PART2_NAME_THIN_TOP, PART2_NAME_THIN_BOTTOM },    // 이름 줄만 이진화 5배
        } };
        // 레벨 숫자 읽기 방법들
        constexpr std::array<ReadMethod, 3> PART2_LEVEL_METHODS
        { {
            { ReadFilter::FILTER_NEAREST, 3, PART2_LEVEL_TOP, PART2_LEVEL_BOTTOM },           // 그대로 3배
            { ReadFilter::FILTER_SMOOTH, 3, PART2_LEVEL_TOP, PART2_LEVEL_BOTTOM },            // 부드럽게 3배
            { ReadFilter::FILTER_BINARY, 3, PART2_LEVEL_TOP, PART2_LEVEL_BOTTOM },            // 이진화 3배
        } };

        // 자모 토큰 둘이 닮은 묶음에 같이 있는지 (초성끼리 · 중성끼리 · 종성끼리만)
        [[nodiscard]] bool IsSimilarJamo(int first, int second) noexcept
        {
            const auto isTogether = [first, second](int tag, std::wstring_view order, std::span<const std::wstring_view> groups)   // 한 종류 안에서 비교
                {
                    const std::size_t left = static_cast<std::size_t>(first - tag);                  // 첫 자모 번호
                    const std::size_t right = static_cast<std::size_t>(second - tag);                // 둘째 자모 번호
                    if (left >= order.size() || right >= order.size()) return false;                 // 이 종류가 아님
                    return std::ranges::any_of(groups, [&](std::wstring_view group) { return group.contains(order[left]) && group.contains(order[right]); });   // 같은 묶음
                };
            return isTogether(CHO_TAG, CHO_ORDER, CHO_GROUPS) || isTogether(JUNG_TAG, JUNG_ORDER, JUNG_GROUPS) || isTogether(JONG_TAG, JONG_ORDER, JONG_GROUPS);   // 종류마다
        }

        // 읽은 글자가 이름과 다른 정도 (글자 수가 같을 때만, 닮은 자모는 싸게 · 다른 자모는 비싸게, 비교할 수 없으면 nullopt)
        [[nodiscard]] std::optional<int> FindNameCost(std::wstring_view name, std::wstring_view read)
        {
            const std::vector<int> pattern = Tokenize(name);                                         // 이름 자모
            const std::vector<int> target = Tokenize(read);                                          // 읽은 자모
            if (name.size() != read.size() || pattern.size() != target.size()) return std::nullopt;  // 자리를 맞출 수 없음
            int cost = 0;                                                                            // 합계
            for (std::size_t index = 0; index < pattern.size(); ++index)                             // 자모마다
                if (pattern[index] != target[index]) cost += IsSimilarJamo(pattern[index], target[index]) ? SIMILAR_JAMO_COST : OTHER_JAMO_COST;   // 다른 자모
            return cost;   // 다른 정도
        }

        // 닮은 자모까지 봐서 가장 가까운 이름 번호 (멀거나 두 이름이 비기면 nullopt)
        [[nodiscard]] std::optional<std::size_t> FindSimilarName(std::span<const std::wstring> names, std::wstring_view read)
        {
            std::optional<std::size_t> best;                                                         // 가장 가까운 이름
            int bestCost = MAX_NAME_COST + 1;                                                        // 그 값 (한도 밖에서 시작)
            for (std::size_t index = 0; index < names.size(); ++index)                               // 이름마다
            {
                if (names[index].size() < PART2_SIMILAR_MIN_LENGTH) continue;                        // 짧은 이름은 쓰지 않음
                const auto cost = FindNameCost(names[index], read);                                  // 다른 정도
                if (!cost || *cost > bestCost || *cost > MAX_NAME_COST) continue;                    // 더 멂
                best = *cost < bestCost ? std::optional{ index } : std::nullopt;                     // 더 가까우면 고르고, 같으면 애매
                bestCost = *cost;                                                                    // 값
            }
            return best;   // 이름 번호
        }

        // 두 사각형을 모두 감싸는 사각형
        [[nodiscard]] PixelRect UniteRects(const PixelRect& first, const PixelRect& second) noexcept
        {
            const int left = std::min(first.m_x, second.m_x);                                        // 왼쪽
            const int top = std::min(first.m_y, second.m_y);                                         // 위
            return PixelRect{ left, top, std::max(first.GetRight(), second.GetRight()) - left, std::max(first.GetBottom(), second.GetBottom()) - top };   // 합친 영역
        }

        // 흑백 이미지 → OCR에 넘길 컬러 프레임
        [[nodiscard]] FrameImage ToFrame(const GrayImage& gray)
        {
            constexpr std::uint8_t OPAQUE_ALPHA{ 255 };                                              // 불투명
            std::vector<std::uint8_t> pixels;                                                        // BGRA 픽셀
            pixels.reserve(gray.GetPixels().size() * FrameImage::BYTES_PER_PIXEL);                   // 자리 확보
            for (const std::uint8_t value : gray.GetPixels()) pixels.insert(pixels.end(), { value, value, value, OPAQUE_ALPHA });   // 세 채널 같은 밝기
            return FrameImage{ gray.GetWidth(), gray.GetHeight(), std::move(pixels) };               // 프레임
        }

        // 제목 기준 영역을 잘라 한 가지 방법으로 읽기 (결과 위치는 확대된 이미지 기준)
        [[nodiscard]] std::optional<TextResult> ReadPart2Area(const FrameImage& frame, const TextRecognizer& text, const PixelRect& title, double halfWidth, const ReadMethod& method)
        {
            const double unit = title.m_width;                                                       // 거리 단위 (제목 폭)
            const PixelRect area{ static_cast<int>(std::lround(CenterX(title) - unit * halfWidth)), static_cast<int>(std::lround(CenterY(title) + unit * method.m_top)),   // 가로 가운데와 위쪽 (제목 기준)
                static_cast<int>(unit * halfWidth / HALF), static_cast<int>(unit * (method.m_bottom - method.m_top)) };   // 읽을 영역
            if (area.IsEmpty() || ClampRect(area, frame.GetWidth(), frame.GetHeight()) != area) return std::nullopt;       // 화면 밖으로 잘린 창 (위치 계산이 어긋나니 읽지 않음)
            if (method.m_filter == ReadFilter::FILTER_NEAREST) return text.Recognize(frame.Crop(area), method.m_scale);    // 그대로 확대
            const GrayImage large = frame.ToGray(area).Resize(area.m_width * method.m_scale, area.m_height * method.m_scale);   // 부드러운 확대
            return text.Recognize(ToFrame(method.m_filter == ReadFilter::FILTER_BINARY ? large.Threshold(large.GetOtsuLevel()).Invert() : large));   // 읽기
        }

        // 캐릭터 이름에 쓸 수 있는 글자인지 (한글 음절 · 영문 · 숫자)
        [[nodiscard]] bool IsNameCharacter(wchar_t character) noexcept
        {
            return (character >= HANGUL_FIRST && character <= HANGUL_LAST) || (character >= L'0' && character <= L'9')   // 한글 · 숫자
                || (character >= L'a' && character <= L'z') || (character >= L'A' && character <= L'Z');   // 기호는 제외
        }

        // 2부 정보 창의 이름을 한 가지 방법으로 읽기 (직업 줄 · 기호가 섞인 줄은 뺌, 못 읽으면 빈 글자)
        [[nodiscard]] std::wstring ReadPart2Name(const FrameImage& frame, const TextRecognizer& text, const PixelRect& title, const ReadMethod& method)
        {
            const auto result = ReadPart2Area(frame, text, title, PART2_NAME_HALF_WIDTH, method);    // 읽기
            if (!result) return {};                                                                  // 못 읽음
            const double unit = static_cast<double>(title.m_width) * method.m_scale;                 // 확대된 이미지에서의 제목 폭
            for (const TextLine& line : result->m_lines)                                             // 줄마다
            {
                const double x = CenterX(line.m_bounds) / unit - PART2_NAME_HALF_WIDTH;              // 제목 가운데 기준 가로 위치
                const double y = CenterY(line.m_bounds) / unit + method.m_top;                       // 제목 가운데 기준 세로 위치
                if (std::abs(x) > PART2_NAME_X_TOLERANCE || std::abs(y - PART2_NAME_CENTER_Y) > PART2_NAME_Y_TOLERANCE) continue;   // 이름 자리가 아님 (직업 등)
                const std::wstring compact = OCRTextParser::Compact(line.m_text);                    // 띄어쓰기 없이
                if (compact.size() < MIN_NAME_LENGTH || compact.size() > MAX_NAME_LENGTH) continue;  // 이름 길이가 아님
                if (std::ranges::all_of(compact, IsNameCharacter)) return compact;                   // 이름으로 읽힘
            }
            return {};   // 이름 줄이 없음
        }

        // 2부 정보 창의 장착 아이템 레벨 (여러 방법 중 같은 값이 두 번 이상 나온 것만, 아니면 nullopt)
        [[nodiscard]] std::optional<double> ReadPart2Level(const FrameImage& frame, const TextRecognizer& text, const PixelRect& title)
        {
            std::vector<double> levels;                                                              // 읽은 값들
            for (const ReadMethod& method : PART2_LEVEL_METHODS)                                     // 방법마다
            {
                const auto result = ReadPart2Area(frame, text, title, PART2_LEVEL_HALF_WIDTH, method);   // 읽기
                if (!result) continue;                                                               // 못 읽음
                for (const TextLine& line : result->m_lines)                                         // 줄마다
                {
                    const auto level = CharacterDetector::ParseItemLevel(line.m_text);               // 레벨 모양인지
                    if (!level) continue;                                                            // 아님
                    levels.push_back(*level);                                                        // 값
                    if (std::ranges::count(levels, *level) >= static_cast<std::ptrdiff_t>(PART2_LEVEL_MIN_VOTES)) return level;   // 두 번 같음 (같은 글자는 같은 값)
                    break;                                                                           // 한 방법에 한 표
                }
            }
            return std::nullopt;   // 값이 갈림
        }
    }

    // 글자 → 비교 토큰 (한글은 초성 · 중성 · 종성 세 개, 영문은 소문자, 나머지는 그대로)
    std::vector<int> CharacterDetail::Tokenize(std::wstring_view text)
    {
        std::vector<int> tokens;                                              // 결과
        tokens.reserve(text.size() * BRIGHTNESS_CHANNELS);                    // 한글은 세 개씩
        for (wchar_t character : text)                                        // 글자마다
        {
            if (character >= HANGUL_FIRST && character <= HANGUL_LAST)       // 한글 음절
            {
                const int index = character - HANGUL_FIRST;                   // 음절 번호
                tokens.push_back(CHO_TAG + index / JUNG_JONG_COUNT);          // 초성
                tokens.push_back(JUNG_TAG + (index % JUNG_JONG_COUNT) / JONG_COUNT);   // 중성
                tokens.push_back(JONG_TAG + index % JONG_COUNT);              // 종성 (없음 포함)
            }
            else tokens.push_back(static_cast<int>(std::towlower(character)));   // 다른 글자 (영문 대소문자 무시)
        }
        return tokens;   // 토큰
    }

    // 이름표에서 읽은 글자가 맞춘 이름 하나에만 가까운지 (다른 원정대 이름도 비슷하게 가까우면 false → 이름표만으로 정하지 않음)
    bool CharacterDetail::IsClearName(std::span<const std::wstring> names, std::wstring_view matched, std::wstring_view read)   // 이름이 뚜렷한지
    {
        const auto cost = FindNameCost(matched, read);                                           // 맞춘 이름과 다른 정도
        if (!cost) return true;                                                                  // 글자 수가 달라 견줄 수 없음 (자모 거리로 이미 하나만 고름)
        return std::ranges::none_of(names, [&](const std::wstring& name)                         // 다른 이름마다
            {
                const auto other = name == matched ? std::nullopt : FindNameCost(name, read);    // 그 이름과 다른 정도
                return other && *other < *cost + PLATE_NAME_COST_MARGIN;                         // 비슷하게 가까움
            });   // 다른 이름 비교 끝
    }

    // 2부 정보 창의 "장착 아이템 레벨" 제목 위치 (옆 글자가 한 줄로 합쳐져도 제목 단어들만 골라냄, 없으면 nullopt)
    std::optional<PixelRect> CharacterDetail::FindPart2Title(const TextResult& text)
    {
        std::optional<PixelRect> best;                                                           // 가장 잘 맞는 제목
        std::size_t bestDistance = PART2_TITLE_MAX_DISTANCE + 1;                                 // 그 자모 거리 (허용 한도 밖에서 시작)
        for (const TextLine& line : text.m_lines)                                                // 줄마다
        {
            for (std::size_t first = 0; first < line.m_words.size(); ++first)                    // 시작 단어마다
            {
                std::wstring joined;                                                             // 이어 붙인 글자
                PixelRect bounds = line.m_words[first].m_bounds;                                 // 이어 붙인 위치
                for (std::size_t last = first; last < line.m_words.size(); ++last)               // 끝 단어를 늘려 가며
                {
                    joined += OCRTextParser::Compact(line.m_words[last].m_text);                 // 글자 잇기
                    bounds = UniteRects(bounds, line.m_words[last].m_bounds);                    // 위치 잇기
                    if (joined.size() > PART2_TITLE_TEXT.size() + PART2_TITLE_EXTRA_LENGTH) break;      // 너무 긺
                    if (joined.size() + PART2_TITLE_EXTRA_LENGTH < PART2_TITLE_TEXT.size()) continue;   // 아직 짧음
                    const std::size_t distance = CharacterDetector::FindJamoDistance(PART2_TITLE_TEXT, joined);   // 자모 거리
                    if (distance < bestDistance) { bestDistance = distance; best = bounds; }     // 더 잘 맞음
                }
            }
        }
        return best;   // 제목 위치
    }

    std::optional<std::size_t> CharacterDetector::FindByLevel(std::span<const std::wstring> reads, double itemLevel) const   // 레벨로 캐릭터 가리기
    {
        std::optional<std::size_t> found;                                                            // 레벨이 맞는 캐릭터
        for (std::size_t index = 0; index < std::min(m_itemLevels.size(), m_compactNames.size()); ++index)   // 원정대마다
        {
            if (std::abs(m_itemLevels[index] - itemLevel) > LEVEL_MATCH_TOLERANCE) continue;         // 레벨이 다름
            if (found) return std::nullopt;                                                          // 같은 레벨이 둘 → 가릴 수 없음
            found = index;                                                                           // 후보
        }
        if (!found) return std::nullopt;                                                             // 저장된 레벨이 옛날 것이거나 남의 창
        const auto near = std::ranges::count_if(reads, [&](const std::wstring& read)                 // 이름도 비슷하게 읽힌 횟수
            {
                const auto cost = FindNameCost(m_compactNames[*found], read);                        // 다른 정도
                return cost && *cost <= LEVEL_NAME_COST;                                             // 비슷함
            });   // 비슷한 읽기 세기 끝
        return near >= static_cast<std::ptrdiff_t>(LEVEL_NAME_MIN_READS) ? found : std::nullopt;     // 이름까지 비슷해야 인정 (레벨만 같은 남의 창 제외)
    }

    std::optional<CharacterReading> CharacterDetector::ReadPart2Window(const FrameImage& frame, const TextRecognizer& text, const PixelRect& title, std::wstring& unknownName) const   // 2부 정보 창 읽기
    {
        std::map<std::wstring, std::size_t> votes;                                                   // 이름마다 맞은 읽기 수
        std::vector<std::wstring> reads;                                                             // 읽은 글자들
        std::optional<std::wstring> chosen;                                                          // 정한 이름
        bool isExact = false;                                                                        // 정한 이름과 글자가 똑같이 읽혔는지 (별칭 포함)
        for (const ReadMethod& method : PART2_NAME_METHODS)                                          // 방법마다 (정해지면 바로 끝)
        {
            const std::wstring read = ReadPart2Name(frame, text, title, method);                     // 이름 읽기
            if (read.empty()) continue;                                                              // 못 읽음
            reads.push_back(read);                                                                   // 모으기
            auto matched = MatchName(read);                                                          // 원정대 이름 · 별칭
            if (!matched)                                                                            // 안 맞음 → 닮은 자모까지 비교
                if (const auto index = FindSimilarName(m_compactNames, read)) matched = std::pair{ m_names[*index], SHORT_NAME_MAX_DISTANCE };   // 가까운 이름
            if (!matched) continue;                                                                  // 원정대에 없는 이름
            if (++votes[matched->first] < PART2_NAME_MIN_VOTES && matched->second > 0) continue;     // 아직 표가 모자람
            isExact = matched->second == 0;                                                          // 똑같이 읽음
            chosen = std::move(matched->first);                                                      // 정함
            break;                                                                                   // 끝
        }

        const auto level = reads.empty() || (!chosen && m_itemLevels.empty()) ? std::nullopt : ReadPart2Level(frame, text, title);   // 레벨 (이름을 정했거나 레벨로 가릴 수 있을 때만)
        const auto sumCost = [&reads](const std::wstring& name)                                      // 읽은 글자 전체와 다른 정도의 합 (작을수록 가까움)
            {
                return std::ranges::fold_left(reads, 0, [&name](int sum, const std::wstring& read) { return sum + FindNameCost(name, read).value_or(static_cast<int>(FindJamoDistance(name, read)) * OTHER_JAMO_COST); });   // 자리를 못 맞추면 자모 거리로 셈
            };   // 합 구하기 끝
        const int allowance = static_cast<int>(reads.size()) * SIMILAR_JAMO_COST;                    // 읽기마다 닮은 자모 하나까지는 OCR 실수로 봐줌 (늘 같은 자모를 틀리게 읽으면 정답이 조금 더 멀게 나옴)
        if (const auto index = level ? FindByLevel(reads, *level) : std::nullopt)                    // 레벨 · 이름이 모두 맞는 단 하나의 캐릭터
            if (!chosen || (!isExact && sumCost(m_compactNames[*index]) <= sumCost(OCRTextParser::Compact(*chosen)) + allowance)) chosen = m_names[*index];   // 정한 이름보다 뚜렷이 멀면 안 바꿈 (저장된 레벨이 옛것이면 우연히 같을 수 있음)
        if (chosen)                                                                                  // 한 캐릭터로 정해짐
            return CharacterReading{ CharacterSignal::SIGNAL_NAME, CharacterSource::SOURCE_INFO_WINDOW, std::move(*chosen), level, {}, false };   // 정보 창 결과
        const auto count = [&reads](const std::wstring& read) { return std::ranges::count(reads, read); };   // 같은 글자가 나온 수
        const auto frequent = std::ranges::max_element(reads, {}, count);                            // 가장 자주 나온 글자
        if (unknownName.empty() && frequent != reads.end()) unknownName = *frequent;                 // 별칭 후보 (남의 정보 창이거나 못 읽음 → 확정하지 않음)
        return std::nullopt;                                                                         // 못 정함
    }
}
