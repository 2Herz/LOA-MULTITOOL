module LostArkMultiTool.Vision.CharacterDetector;  // 현재 접속 캐릭터 인식기 모듈 구현

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.TextEncoding;  // 이름 UTF-8 바꾸기 가져오기
import LostArkMultiTool.Vision.FrameImage;  // 캡처 프레임 가져오기
import LostArkMultiTool.Vision.NameplateMemory;  // 이름표 모양 기억 가져오기
import LostArkMultiTool.Vision.OCRTextParser;  // 띄어쓰기 지우기 · 편집 거리 가져오기
import LostArkMultiTool.Vision.TextRecognizer;  // 글자 인식 가져오기

namespace LostArkMultiTool::Vision  // 화면 인식 네임스페이스 시작
{
    namespace  // 이 파일 전용 상수 · 도우미
    {
        // ----- 로딩 화면 (픽셀) -----
        constexpr double LOADING_UPPER_TOP_RATIO{ 0.935 };             // 진행 막대 위 검은 띠 시작 (화면 세로 비율)
        constexpr double LOADING_UPPER_BOTTOM_RATIO{ 0.947 };          // 진행 막대 위 검은 띠 끝
        constexpr double LOADING_TRACK_TOP_RATIO{ 0.950 };             // 진행 막대 줄 시작
        constexpr double LOADING_TRACK_BOTTOM_RATIO{ 0.970 };          // 진행 막대 줄 끝
        constexpr double LOADING_BOTTOM_TOP_RATIO{ 0.972 };            // 맨 아래 검은 띠 시작
        constexpr double LOADING_BOTTOM_BOTTOM_RATIO{ 0.992 };         // 맨 아래 검은 띠 끝
        constexpr int DARK_CHANNEL_MAX{ 60 };                          // 세 채널이 모두 이 미만이면 검은 픽셀
        constexpr double MIN_DARK_ROW_RATIO{ 0.95 };                   // 검은 띠 줄: 이 비율 이상이 검은 픽셀 (게임 화면은 아래 단축키 막대 때문에 0.6 근처)
        constexpr double MAX_TRACK_DARK_RATIO{ 0.70 };                 // 진행 막대 줄: 검은 픽셀이 이 비율 이하인 줄이 하나는 있어야 함
        constexpr int ROW_SAMPLE_STEP{ 2 };                            // 줄을 볼 때 가로로 건너뛰는 칸 (속도)
        // ----- 로딩 화면 (OCR 보조) -----
        constexpr std::wstring_view LOADING_TIP_TEXT{ L"팁" };          // 로딩 화면 아래쪽 제목
        constexpr std::array<std::wstring_view, 2> STORAGE_TITLES{ L"원정대창고", L"개인창고" };   // 창고 창 제목 (띄어쓰기 없이, 보이면 이름 인식을 건너뜀)
        constexpr std::size_t STORAGE_TITLE_DISTANCE{ 1 };             // 창고 창 제목 한 글자 오인식까지
        constexpr double LOADING_TIP_MIN_Y_RATIO{ 0.70 };              // "팁"은 화면 아래쪽 (위에서 이 비율보다 아래)
        constexpr double LOADING_TIP_MIN_X_RATIO{ 0.35 };              // "팁" 가로 가운데 범위 시작
        constexpr double LOADING_TIP_MAX_X_RATIO{ 0.65 };              // "팁" 가로 가운데 범위 끝
        // ----- 캐릭터 선택 화면 (OCR) -----
        constexpr std::array<std::wstring_view, 5> LOBBY_BUTTON_TEXTS{ L"게임시작", L"서버선택", L"외형변경", L"캐릭터명변경", L"캐릭터삭제" };   // 선택 화면 아래쪽 버튼 (띄어쓰기 없이, 게임 안 ESC 메뉴와 겹치는 "환경설정"은 뺌)
        constexpr double LOBBY_BUTTON_MIN_Y_RATIO{ 0.85 };             // 버튼은 화면 아래쪽 (위에서 이 비율보다 아래, ESC 메뉴는 가운데라 제외)
        constexpr std::size_t LOBBY_SHORT_TEXT_LENGTH{ 4 };            // 이 길이 이하 버튼 글자는 정확히 같아야 함 (짧은 말은 한 글자만 달라도 다른 말)
        constexpr std::size_t LOBBY_LONG_TEXT_DISTANCE{ 1 };           // 긴 버튼 글자는 한 글자 오인식까지
        constexpr std::size_t LOBBY_MIN_BUTTONS{ 2 };                  // 서로 다른 버튼이 이만큼 보여야 선택 화면 (채팅 · 오버레이 글자 한 줄로는 안 바뀜)
        // ----- 캐릭터 정보 창 -----
        constexpr std::wstring_view LEVEL_PREFIX_UPPER{ L"LV" };       // 전투 레벨 줄 머리 ("Lv.70.00", 대문자로 비교)
        constexpr wchar_t ROMAN_SIX{ 0x2165 };                         // Ⅵ (OCR이 "v."를 로마 숫자로 읽음)
        constexpr wchar_t ROMAN_FIVE{ 0x2164 };                        // Ⅴ
        constexpr double NAME_LINE_MAX_GAP_RATIO{ 3.0 };               // 이름 줄은 "Lv." 줄 바로 위 (줄 높이 배수 이내)
        constexpr std::wstring_view ITEM_LEVEL_TEXT{ L"아이템레벨" };   // 장착 아이템 레벨 줄 (띄어쓰기 없이)
        constexpr std::size_t ITEM_LEVEL_MAX_DISTANCE{ 1 };            // 한 글자 오인식 허용
        constexpr double ITEM_LEVEL_SEARCH_HEIGHT_RATIO{ 0.12 };       // 레벨 글자 아래로 숫자를 찾을 높이 (화면 세로 비율)
        constexpr double MIN_ITEM_LEVEL{ 1.0 };                        // 아이템 레벨 하한 (이보다 작으면 오인식)
        constexpr double MAX_ITEM_LEVEL{ 2500.0 };                     // 아이템 레벨 상한
        constexpr std::size_t ITEM_LEVEL_DECIMALS{ 2 };                // 소수 자리 (1775.00)
        constexpr std::size_t MAX_ITEM_LEVEL_DIGITS{ 4 };              // 정수 자리 최대
        constexpr int PLATE_TEXT_OCR_SCALE{ 3 };                       // 이름표만 잘라 OCR할 때 배율 (작은 글자)
        constexpr double PLATE_PADDING_RATIO{ 1.0 };                   // 이름표 OCR 여백 (글자 높이 배수)
        constexpr std::size_t MIN_NAME_LENGTH{ 2 };                    // 이름 글자 수 하한 (별칭 후보)
        constexpr std::size_t MAX_NAME_LENGTH{ 12 };                   // 이름 글자 수 상한 (별칭 후보)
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
        // ----- 머리 위 이름표 -----
        constexpr double PLATE_MIN_X_RATIO{ 0.30 };                    // 이름표 찾을 영역 가로 시작 (내 캐릭터는 화면 가운데 근처)
        constexpr double PLATE_MAX_X_RATIO{ 0.70 };                    // 이름표 찾을 영역 가로 끝
        constexpr double PLATE_MIN_Y_RATIO{ 0.12 };                    // 이름표 찾을 영역 세로 시작
        constexpr double PLATE_MAX_Y_RATIO{ 0.55 };                    // 이름표 찾을 영역 세로 끝 (캐릭터 머리 위)
        constexpr double PLATE_ANCHOR_Y_RATIO{ 0.36 };                 // 내 이름표가 보통 있는 높이 (가까운 이름 우선)
        constexpr std::size_t LIST_NAME_COUNT{ 2 };                    // 원정대 이름이 이만큼 넘게 보이면 목록 창 → 노란 이름만 인정
        // ----- 이름표 글자색 (내 이름 = 연한 노란색, 다른 사람 = 흰색, 칭호 = 주황) -----
        constexpr int MIN_TEXT_BRIGHTNESS{ 150 };                      // 이보다 밝은 픽셀만 글자로 봄 (바탕 제외)
        constexpr int MIN_YELLOW_CHANNEL{ 165 };                       // 빨강 · 초록이 이 이상 (연한 색)
        constexpr int MIN_BLUE_GAP{ 15 };                              // 파랑이 빨강 · 초록보다 이만큼 낮아야 노란 기운
        constexpr int MAX_RED_GREEN_GAP{ 25 };                         // 빨강 · 초록 차이가 이 이하 (주황 칭호 제외)
        constexpr int MIN_COLOR_PIXELS{ 8 };                           // 색을 판단할 최소 픽셀 수
        constexpr int CHANNEL_BLUE{ 0 };                               // BGRA 파랑 위치
        constexpr int CHANNEL_GREEN{ 1 };                              // BGRA 초록 위치
        constexpr int CHANNEL_RED{ 2 };                                // BGRA 빨강 위치
        constexpr int BRIGHTNESS_CHANNELS{ 3 };                        // 밝기 평균에 쓰는 채널 수
        // ----- 이름 비교 (자모 단위) -----
        constexpr wchar_t HANGUL_FIRST{ 0xAC00 };                      // 한글 음절 첫 글자 (가)
        constexpr wchar_t HANGUL_LAST{ 0xD7A3 };                       // 한글 음절 끝 글자 (힣)
        constexpr int JUNG_JONG_COUNT{ 588 };                          // 초성 하나당 음절 수 (중성 21 × 종성 28)
        constexpr int JONG_COUNT{ 28 };                                // 종성 수 (받침 없음 포함)
        constexpr int CHO_TAG{ 0x10000 };                              // 초성 토큰 구분 값 (다른 글자와 겹치지 않게)
        constexpr int JUNG_TAG{ 0x20000 };                             // 중성 토큰 구분 값
        constexpr int JONG_TAG{ 0x30000 };                             // 종성 토큰 구분 값
        constexpr std::size_t LONG_NAME_LENGTH{ 4 };                   // 이 길이 이상 이름은 자모 두 개까지 오인식 허용
        constexpr std::size_t SHORT_NAME_MAX_DISTANCE{ 1 };            // 짧은 이름 허용 자모 거리
        constexpr std::size_t LONG_NAME_MAX_DISTANCE{ 2 };             // 긴 이름 허용 자모 거리
        constexpr std::size_t MAX_EXTRA_CHARACTERS{ 1 };               // 단어에 더 붙어도 되는 글자 수 (괄호 등)
        constexpr double HALF{ 0.5 };                                  // 절반

        // 사각형 가운데 X · Y
        [[nodiscard]] double CenterX(const PixelRect& rect) noexcept { return rect.m_x + rect.m_width * HALF; }
        [[nodiscard]] double CenterY(const PixelRect& rect) noexcept { return rect.m_y + rect.m_height * HALF; }

        // 글자 → 비교 토큰 (한글은 초성 · 중성 · 종성 세 개, 영문은 소문자, 나머지는 그대로)
        [[nodiscard]] std::vector<int> Tokenize(std::wstring_view text)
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

        // 화면 어딘가의 "장착 아이템 레벨" 아래 숫자 (정보 창이 열려 있을 때)
        [[nodiscard]] std::optional<double> FindItemLevel(const TextResult& text, int frameHeight)
        {
            for (const TextLine& label : text.m_lines)                                               // 줄마다
            {
                if (OCRTextParser::FindDistance(ITEM_LEVEL_TEXT, OCRTextParser::Compact(label.m_text)) > ITEM_LEVEL_MAX_DISTANCE) continue;   // 레벨 글자 아님
                if (const auto level = CharacterDetector::ParseItemLevel(label.m_text)) return level;   // 같은 줄에 숫자가 붙어 있음
                std::optional<double> best;                                                          // 가장 가까운 숫자
                double bestGap = std::numeric_limits<double>::max();                                 // 그 거리
                for (const TextLine& number : text.m_lines)                                          // 아래 줄들
                {
                    const double gap = number.m_bounds.m_y - label.m_bounds.GetBottom();             // 아래로 거리
                    if (gap < 0 || gap > frameHeight * ITEM_LEVEL_SEARCH_HEIGHT_RATIO || gap >= bestGap) continue;   // 범위 밖 · 더 멂
                    if (const auto parsed = CharacterDetector::ParseItemLevel(number.m_text)) { best = parsed; bestGap = gap; }   // 숫자 줄
                }
                if (best) return best;                                                               // 찾음
            }
            return std::nullopt;                                                                     // 못 읽음 (큰 장식 숫자는 OCR이 자주 틀림)
        }

        // 창고 창이 열려 있는지 (창고 창 제목 줄이 보이는지)
        [[nodiscard]] bool IsStorageOpen(const TextResult& text)
        {
            return std::ranges::any_of(text.m_lines, [](const TextLine& line)   // 제목 줄이 하나라도 있으면 열린 것
                {
                    const std::wstring compact = OCRTextParser::Compact(line.m_text);                // 띄어쓰기 없이
                    return compact.size() <= STORAGE_TITLES[0].size() + STORAGE_TITLE_DISTANCE       // 제목만 있는 짧은 줄
                        && std::ranges::any_of(STORAGE_TITLES, [&compact](std::wstring_view title) { return OCRTextParser::FindDistance(title, compact) <= STORAGE_TITLE_DISTANCE; });   // 창고 제목 중 하나와 한 글자 안팎으로 같음
                });
        }

        // 두 사각형을 모두 감싸는 사각형
        [[nodiscard]] PixelRect UniteRects(const PixelRect& first, const PixelRect& second) noexcept
        {
            const int left = std::min(first.m_x, second.m_x);                                        // 왼쪽
            const int top = std::min(first.m_y, second.m_y);                                         // 위
            return PixelRect{ left, top, std::max(first.GetRight(), second.GetRight()) - left, std::max(first.GetBottom(), second.GetBottom()) - top };   // 합친 영역
        }

        // 2부 정보 창의 "장착 아이템 레벨" 제목 위치 (옆 글자가 한 줄로 합쳐져도 제목 단어들만 골라냄, 없으면 nullopt)
        [[nodiscard]] std::optional<PixelRect> FindPart2Title(const TextResult& text)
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

        // 이름표에서 읽은 글자가 맞춘 이름 하나에만 가까운지 (다른 원정대 이름도 비슷하게 가까우면 false → 이름표만으로 정하지 않음)
        [[nodiscard]] bool IsClearName(std::span<const std::wstring> names, std::wstring_view matched, std::wstring_view read)   // 이름이 뚜렷한지
        {
            const auto cost = FindNameCost(matched, read);                                           // 맞춘 이름과 다른 정도
            if (!cost) return true;                                                                  // 글자 수가 달라 견줄 수 없음 (자모 거리로 이미 하나만 고름)
            return std::ranges::none_of(names, [&](const std::wstring& name)                         // 다른 이름마다
                {
                    const auto other = name == matched ? std::nullopt : FindNameCost(name, read);    // 그 이름과 다른 정도
                    return other && *other < *cost + PLATE_NAME_COST_MARGIN;                         // 비슷하게 가까움
                });   // 다른 이름 비교 끝
        }

        // 두 사각형이 겹치는지
        [[nodiscard]] bool IsOverlapped(const PixelRect& first, const PixelRect& second) noexcept   // 겹침 확인
        {
            return first.m_x < second.GetRight() && second.m_x < first.GetRight() && first.m_y < second.GetBottom() && second.m_y < first.GetBottom();   // 가로 · 세로 모두 겹침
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

        // 원정대 이름 후보 하나 (이름표 영역에서 찾은 것)
        struct PlateCandidate
        {
            std::wstring m_name;        // 원정대 이름
            std::size_t m_distance{};   // 자모 거리
            bool m_isOwnColor{};        // 연한 노란색인지
            double m_anchorDistance{};  // 기준점까지 거리 (제곱)
            PixelRect m_bounds;         // 단어 위치
        };
    }

    CharacterDetector::CharacterDetector(std::vector<std::wstring> names, std::vector<CharacterAlias> aliases, std::shared_ptr<NameplateMemory> memory, std::vector<double> itemLevels)   // 생성자 (이름 · 별칭 · 모양 기억 · 레벨)
        : m_names{ std::move(names) }       // 원래 이름
        , m_itemLevels{ std::move(itemLevels) }   // 저장된 레벨
        , m_aliases{ std::move(aliases) }   // 별칭
        , m_memory{ std::move(memory) }     // 이름표 모양 기억
    {
        m_compactNames.reserve(m_names.size());                                   // 자리 확보
        for (const std::wstring& name : m_names) m_compactNames.push_back(OCRTextParser::Compact(name));   // 비교용 이름
        for (CharacterAlias& alias : m_aliases) alias.m_readText = OCRTextParser::Compact(alias.m_readText); // 별칭도 띄어쓰기 없이
    }

    bool CharacterDetector::HasNames() const noexcept
    {
        return !m_names.empty();   // 이름이 하나라도 있으면 비교 가능
    }

    std::size_t CharacterDetector::FindJamoDistance(std::wstring_view name, std::wstring_view text)
    {
        const std::vector<int> pattern = Tokenize(name);                          // 이름 토큰
        const std::vector<int> target = Tokenize(text);                           // 읽은 글자 토큰
        if (pattern.empty()) return 0;                                            // 빈 이름
        std::vector<std::size_t> previous(target.size() + 1, 0);                  // 이전 행 (시작은 어디서든 공짜 → 0)
        std::vector<std::size_t> current(target.size() + 1, 0);                   // 지금 행
        for (std::size_t row = 1; row <= pattern.size(); ++row)                   // 이름 토큰마다
        {
            current[0] = row;                                                     // 읽은 글자 없이 지운 수
            for (std::size_t column = 1; column <= target.size(); ++column)       // 읽은 토큰마다
            {
                const std::size_t replace = previous[column - 1] + (pattern[row - 1] == target[column - 1] ? 0 : 1);   // 바꾸기
                current[column] = std::min({ replace, previous[column] + 1, current[column - 1] + 1 });               // 바꾸기 · 지우기 · 넣기 중 최소
            }
            std::swap(previous, current);                                         // 다음 행
        }
        return *std::ranges::min_element(previous);                               // 끝은 어디서든 (가장 작은 거리)
    }

    std::optional<double> CharacterDetector::ParseItemLevel(std::wstring_view text)
    {
        std::wstring normalized;                                                  // 숫자 · 마침표만 남긴 글자
        for (wchar_t character : text)                                            // 글자마다
        {
            if (character >= L'0' && character <= L'9') normalized += character; // 숫자
            else if (character == L'I' || character == L'l' || character == L'|' || character == L'i') normalized += L'1';   // 1을 I · l로 읽은 경우
            else if (character == L'O' || character == L'o') normalized += L'0';  // 0을 O로 읽은 경우
            else if (character == L'.') normalized += L'.';                       // 소수점
            else if (character == L',' || character == L' ') continue;            // 쉼표 · 띄어쓰기는 무시
            else if (!normalized.empty()) break;                                  // 숫자가 끝남
        }
        const std::size_t dot = normalized.find(L'.');                            // 소수점 위치
        if (dot == std::wstring::npos || dot == 0 || dot > MAX_ITEM_LEVEL_DIGITS) return std::nullopt;   // "1775.00" 모양이 아님
        if (normalized.size() < dot + 1 + ITEM_LEVEL_DECIMALS) return std::nullopt;                       // 소수 두 자리가 없음
        const std::wstring_view digits{ normalized.data(), dot + 1 + ITEM_LEVEL_DECIMALS };               // "1775.00"
        if (digits.find(L'.', dot + 1) != std::wstring_view::npos) return std::nullopt;                   // 소수점이 둘
        double value = 0.0;                                                       // 결과
        const std::string ascii{ digits.begin(), digits.end() };                  // 숫자 · 마침표뿐이라 그대로 바꿈
        const auto [end, error] = std::from_chars(ascii.data(), ascii.data() + ascii.size(), value);   // 숫자로
        if (error != std::errc{} || end != ascii.data() + ascii.size()) return std::nullopt;            // 실패
        if (value < MIN_ITEM_LEVEL || value > MAX_ITEM_LEVEL) return std::nullopt;                      // 범위 밖
        return value;   // 아이템 레벨
    }

    bool CharacterDetector::IsOwnNameColor(const FrameImage& frame, const PixelRect& bounds) noexcept
    {
        const PixelRect area = ClampRect(bounds, frame.GetWidth(), frame.GetHeight());   // 프레임 안으로
        const auto pixels = frame.GetPixels();                                           // 픽셀
        long long red = 0;                                                               // 밝은 픽셀 빨강 합
        long long green = 0;                                                             // 초록 합
        long long blue = 0;                                                              // 파랑 합
        int count = 0;                                                                   // 센 픽셀 수
        for (int y = area.m_y; y < area.GetBottom(); ++y)                                // 줄마다
        {
            for (int x = area.m_x; x < area.GetRight(); ++x)                             // 칸마다
            {
                const std::size_t offset = (static_cast<std::size_t>(y) * frame.GetWidth() + x) * FrameImage::BYTES_PER_PIXEL;   // 픽셀 위치
                const int b = pixels[offset + CHANNEL_BLUE];                             // 파랑
                const int g = pixels[offset + CHANNEL_GREEN];                            // 초록
                const int r = pixels[offset + CHANNEL_RED];                              // 빨강
                if ((r + g + b) / BRIGHTNESS_CHANNELS < MIN_TEXT_BRIGHTNESS) continue;   // 어두운 바탕은 뺌
                red += r;                                                                // 합 누적
                green += g;
                blue += b;
                ++count;                                                                 // 수 증가
            }
        }
        if (count < MIN_COLOR_PIXELS) return false;                                      // 글자를 못 찾음
        const long long averageRed = red / count;                                        // 평균 빨강
        const long long averageGreen = green / count;                                    // 평균 초록
        const long long averageBlue = blue / count;                                      // 평균 파랑
        const long long lowerRedGreen = std::min(averageRed, averageGreen);              // 빨강 · 초록 중 작은 값
        return lowerRedGreen >= MIN_YELLOW_CHANNEL                                       // 연한 색
            && averageBlue + MIN_BLUE_GAP <= lowerRedGreen                               // 파랑이 낮음 (노란 기운)
            && std::abs(averageRed - averageGreen) <= MAX_RED_GREEN_GAP;                 // 주황 · 분홍이 아님
    }

    bool CharacterDetector::IsLoadingScreen(const FrameImage& frame) noexcept
    {
        const int width = frame.GetWidth();                                                  // 프레임 가로
        const int height = frame.GetHeight();                                                // 프레임 세로
        if (width <= 0 || height <= 0) return false;                                         // 빈 프레임
        const auto pixels = frame.GetPixels();                                               // 픽셀
        const auto darkRatio = [&](int y)                                                    // 한 줄의 검은 픽셀 비율
            {
                int dark = 0;                                                                // 검은 픽셀 수
                int total = 0;                                                               // 본 픽셀 수
                for (int x = 0; x < width; x += ROW_SAMPLE_STEP)                             // 건너뛰며
                {
                    const std::size_t offset = (static_cast<std::size_t>(y) * width + x) * FrameImage::BYTES_PER_PIXEL;   // 픽셀 위치
                    const int brightest = std::max({ pixels[offset + CHANNEL_BLUE], pixels[offset + CHANNEL_GREEN], pixels[offset + CHANNEL_RED] });   // 가장 밝은 채널
                    if (brightest < DARK_CHANNEL_MAX) ++dark;                                // 검은 픽셀
                    ++total;                                                                 // 센 수
                }
                return total == 0 ? 0.0 : static_cast<double>(dark) / total;               // 비율
            };
        const auto isDarkBand = [&](double topRatio, double bottomRatio)                     // 띠 전체가 검은지
            {
                for (int y = static_cast<int>(height * topRatio); y <= static_cast<int>(height * bottomRatio) && y < height; ++y)
                    if (darkRatio(y) < MIN_DARK_ROW_RATIO) return false;                     // 밝은 줄이 있음
                return true;                                                                 // 모두 검음
            };
        if (!isDarkBand(LOADING_UPPER_TOP_RATIO, LOADING_UPPER_BOTTOM_RATIO)) return false;  // 진행 막대 위가 검지 않음 (게임 화면)
        if (!isDarkBand(LOADING_BOTTOM_TOP_RATIO, LOADING_BOTTOM_BOTTOM_RATIO)) return false;// 맨 아래가 검지 않음
        for (int y = static_cast<int>(height * LOADING_TRACK_TOP_RATIO); y <= static_cast<int>(height * LOADING_TRACK_BOTTOM_RATIO) && y < height; ++y)
            if (darkRatio(y) <= MAX_TRACK_DARK_RATIO) return true;                           // 진행 막대 줄이 있음 → 로딩 화면
        return false;                                                                        // 그냥 검은 화면 (암전 · 컷신)
    }

    bool CharacterDetector::IsLobbyScreen(const TextResult& text, int frameHeight)
    {
        std::size_t found = 0;                                                                       // 찾은 버튼 수
        for (const std::wstring_view button : LOBBY_BUTTON_TEXTS)                                    // 버튼마다 (같은 버튼은 한 번만 셈)
        {
            const std::size_t allowed = button.size() <= LOBBY_SHORT_TEXT_LENGTH ? 0 : LOBBY_LONG_TEXT_DISTANCE;   // 허용 오인식
            const bool isSeen = std::ranges::any_of(text.m_lines, [&](const TextLine& line)          // 아래쪽 줄 중 하나에 있으면
                {
                    if (line.m_bounds.m_y < frameHeight * LOBBY_BUTTON_MIN_Y_RATIO) return false;    // 아래쪽이 아님
                    return OCRTextParser::FindDistance(button, OCRTextParser::Compact(line.m_text)) <= allowed;   // 줄 안 어딘가에 버튼 글자 (여러 버튼이 한 줄로 읽혀도 찾음)
                });
            if (isSeen && ++found >= LOBBY_MIN_BUTTONS) return true;                                 // 충분히 보임 → 선택 화면
        }
        return false;                                                                                // 선택 화면 아님
    }

    std::optional<std::pair<std::wstring, std::size_t>> CharacterDetector::MatchName(std::wstring_view word) const
    {
        const std::wstring compact = OCRTextParser::Compact(word);               // 띄어쓰기 지운 단어
        if (compact.empty()) return std::nullopt;                                // 빈 단어
        for (const CharacterAlias& alias : m_aliases)                            // 별칭부터 (직접 고른 캐릭터)
            if (alias.m_readText == compact) return std::pair{ alias.m_name, std::size_t{ 0 } };   // 정확히 같으면 그 캐릭터
        std::optional<std::size_t> bestIndex;                                    // 가장 잘 맞는 이름 번호
        std::size_t bestDistance = std::numeric_limits<std::size_t>::max();      // 그 거리
        bool isAmbiguous = false;                                                // 같은 거리 다른 이름이 있는지
        for (std::size_t index = 0; index < m_compactNames.size(); ++index)      // 이름마다
        {
            const std::wstring& name = m_compactNames[index];                    // 비교용 이름
            if (name.empty()) continue;                                          // 빈 이름
            std::size_t distance = 0;                                            // 자모 거리
            if (compact != name)                                                 // 정확히 같지 않으면
            {
                if (compact.size() > name.size() + MAX_EXTRA_CHARACTERS) continue;   // 단어가 너무 긺 (다른 말에 이름이 들어 있는 경우)
                if (compact.size() + MAX_EXTRA_CHARACTERS < name.size()) continue;   // 단어가 너무 짧음
                const std::size_t maxDistance = name.size() >= LONG_NAME_LENGTH ? LONG_NAME_MAX_DISTANCE : SHORT_NAME_MAX_DISTANCE;   // 허용 거리
                distance = FindJamoDistance(name, compact);                      // 자모 거리
                if (distance > maxDistance) continue;                            // 안 맞음
            }
            if (distance < bestDistance) { bestDistance = distance; bestIndex = index; isAmbiguous = false; }   // 더 잘 맞음
            else if (distance == bestDistance) isAmbiguous = true;               // 같은 거리 다른 이름 → 애매
        }
        if (!bestIndex || isAmbiguous) return std::nullopt;                      // 못 찾았거나 애매함
        return std::pair{ m_names[*bestIndex], bestDistance };                   // (원래 이름, 거리)
    }

    CharacterReading CharacterDetector::Parse(const TextResult& text, int frameWidth, int frameHeight, const FrameImage* frame) const
    {
        // 1) 로딩 화면: 아래쪽 가운데 "팁"
        for (const TextLine& line : text.m_lines)                                                    // 줄마다
        {
            if (OCRTextParser::Compact(line.m_text) != LOADING_TIP_TEXT) continue;                   // "팁"만 있는 줄
            const double x = CenterX(line.m_bounds);                                                 // 가운데 X
            const bool isCentered = x >= frameWidth * LOADING_TIP_MIN_X_RATIO && x <= frameWidth * LOADING_TIP_MAX_X_RATIO;   // 가로 가운데
            if (isCentered && line.m_bounds.m_y >= frameHeight * LOADING_TIP_MIN_Y_RATIO)            // 아래쪽 가운데
                return CharacterReading{ CharacterSignal::SIGNAL_LOADING, CharacterSource::SOURCE_NONE, {}, std::nullopt, {}, false };   // 로딩 화면
        }

        // 캐릭터 선택 화면: 아래쪽 버튼 글자 (슬롯의 "Lv.70" 줄 위 이름을 정보 창으로 잘못 보던 문제 → 정보 창 · 이름표보다 먼저 봄)
        if (IsLobbyScreen(text, frameHeight))                                                        // 선택 화면
            return CharacterReading{ CharacterSignal::SIGNAL_LOBBY, CharacterSource::SOURCE_NONE, {}, std::nullopt, {}, false };   // 아직 접속 전

        CharacterReading reading;                                                                    // 결과 (기본: 못 찾음)
        // 창고 창이 열려 있으면 이름을 찾지 않음 (창고 · 소지품 글자를 원정대 이름으로 잘못 읽어 다른 캐릭터로 바뀌던 문제, 지금 캐릭터 유지)
        if (IsStorageOpen(text)) return reading;                                                     // 건너뜀

        // 2) 캐릭터 정보 창: "Lv." 줄 바로 위가 이름 (직업 · 이름 · 레벨 순서, 1배 OCR은 창 제목을 자주 틀려서 제목 대신 이 모양으로 찾음)
        for (const TextLine& levelLine : text.m_lines)                                               // 줄마다
        {
            std::wstring upper;                                                                      // 대문자 · 로마 숫자 풀기 ("LⅥ70" → "LVI70")
            for (wchar_t c : OCRTextParser::Compact(levelLine.m_text))                               // 띄어쓰기 없이
            {
                if (c == ROMAN_SIX) upper += L"VI";                                                  // Ⅵ (OCR이 "v."를 이렇게 읽음)
                else if (c == ROMAN_FIVE) upper += L"V";                                             // Ⅴ
                else upper += static_cast<wchar_t>(std::towupper(c));                                // 대문자
            }
            if (!upper.starts_with(LEVEL_PREFIX_UPPER)) continue;                                    // "Lv." 줄이 아님
            const std::wstring_view rest = std::wstring_view{ upper }.substr(LEVEL_PREFIX_UPPER.size());   // "Lv" 뒤 ("I70.00" · "I38FAMILY")
            const bool isCombatLevel = rest.find(L'.') != std::wstring_view::npos
                && std::ranges::all_of(rest, [](wchar_t c) { return (c >= L'0' && c <= L'9') || c == L'.' || c == L'I'; });   // 전투 레벨 "70.00"만 (원정대 영지 "Lv.38" 줄 제외)
            if (!isCombatLevel) continue;                                                            // 이름 아래 레벨 줄이 아님
            const TextLine* nameLine = nullptr;                                                      // 바로 위 줄
            for (const TextLine& line : text.m_lines)                                                // 줄마다
            {
                if (&line == &levelLine) continue;                                                   // 자기 자신
                const double gap = levelLine.m_bounds.m_y - line.m_bounds.GetBottom();               // 위로 떨어진 거리
                if (gap < -levelLine.m_bounds.m_height * HALF || gap > levelLine.m_bounds.m_height * NAME_LINE_MAX_GAP_RATIO) continue;   // 바로 위가 아님
                if (std::abs(CenterX(line.m_bounds) - CenterX(levelLine.m_bounds)) > levelLine.m_bounds.m_width) continue;   // 가로로 떨어짐
                if (nameLine == nullptr || line.m_bounds.m_y > nameLine->m_bounds.m_y) nameLine = &line;   // 더 가까운(아래쪽) 줄
            }
            if (nameLine == nullptr || nameLine->m_words.size() != 1) continue;                      // 이름만 있는 한 단어 줄이 아님
            if (auto matched = MatchName(nameLine->m_text))                                          // 원정대 이름이면
            {
                reading.m_signal = CharacterSignal::SIGNAL_NAME;                                     // 이름 찾음
                reading.m_source = CharacterSource::SOURCE_INFO_WINDOW;                              // 정보 창
                reading.m_name = std::move(matched->first);                                          // 이름
                reading.m_itemLevel = FindItemLevel(text, frameHeight);                              // 장착 아이템 레벨 (못 읽으면 nullopt)
                return reading;                                                                      // 가장 확실 → 끝
            }
            const std::wstring unknown = OCRTextParser::Compact(nameLine->m_text);                   // 안 맞은 글자
            if (reading.m_unknownName.empty() && unknown.size() >= MIN_NAME_LENGTH && unknown.size() <= MAX_NAME_LENGTH) reading.m_unknownName = unknown;   // 별칭 후보 (처음 것)
        }
        if (!HasNames()) return reading;                                                             // 비교할 이름이 없음

        // 3) 머리 위 이름표: 화면 가운데 근처의 원정대 이름 (내 이름은 연한 노란색)
        const double anchorX = frameWidth * HALF;                                                    // 기준 X (화면 가운데)
        const double anchorY = frameHeight * PLATE_ANCHOR_Y_RATIO;                                   // 기준 Y (머리 위)
        std::vector<PlateCandidate> candidates;                                                      // 후보들
        for (const TextLine& line : text.m_lines)                                                    // 줄마다
        {
            for (const TextWord& word : line.m_words)                                                // 단어마다
            {
                const double x = CenterX(word.m_bounds);                                             // 단어 가운데
                const double y = CenterY(word.m_bounds);
                const bool isInside = x >= frameWidth * PLATE_MIN_X_RATIO && x <= frameWidth * PLATE_MAX_X_RATIO
                    && y >= frameHeight * PLATE_MIN_Y_RATIO && y <= frameHeight * PLATE_MAX_Y_RATIO; // 가운데 영역
                if (!isInside) continue;                                                             // 영역 밖
                auto matched = MatchName(word.m_text);                                               // 원정대 이름인지
                if (!matched) continue;                                                              // 아님 (칭호 · 다른 사람)
                if (matched->second > 0 && !IsClearName(m_compactNames, OCRTextParser::Compact(matched->first), OCRTextParser::Compact(word.m_text))) continue;   // 비슷한 이름이 또 있음 → 이름표만으로 못 정함
                const bool isOwnColor = frame != nullptr && IsOwnNameColor(*frame, word.m_bounds);   // 노란 이름인지
                const double distance = (x - anchorX) * (x - anchorX) + (y - anchorY) * (y - anchorY);   // 기준점과의 거리
                candidates.push_back(PlateCandidate{ std::move(matched->first), matched->second, isOwnColor, distance, word.m_bounds });   // 후보
            }
        }
        std::vector<std::wstring> distinctNames;                                                     // 서로 다른 이름들
        for (const PlateCandidate& candidate : candidates)                                           // 후보마다
            if (std::ranges::find(distinctNames, candidate.m_name) == distinctNames.end()) distinctNames.push_back(candidate.m_name);
        const bool isList = distinctNames.size() >= LIST_NAME_COUNT;                                 // 원정대 목록 같은 창
        const PlateCandidate* best = nullptr;                                                        // 고른 후보
        for (const PlateCandidate& candidate : candidates)                                           // 후보마다
        {
            const bool isTrusted = candidate.m_isOwnColor || (!isList && candidate.m_distance == 0); // 노란 이름이거나, 목록이 아니고 정확히 같음
            if (!isTrusted) continue;                                                                // 믿을 수 없음 (흰 글자 오인식 등)
            if (best == nullptr || candidate.m_anchorDistance < best->m_anchorDistance) best = &candidate;   // 더 가까움
        }
        if (best != nullptr)                                                                         // 찾음
        {
            reading.m_signal = CharacterSignal::SIGNAL_NAME;                                         // 이름 찾음
            reading.m_source = CharacterSource::SOURCE_NAMEPLATE;                                    // 이름표
            reading.m_name = best->m_name;                                                           // 이름
            reading.m_isExact = best->m_distance == 0;                                               // 글자가 똑같았는지
            reading.m_plateBounds = best->m_bounds;                                                  // 글자 위치
        }
        return reading;   // 결과 (못 찾으면 SIGNAL_NONE + 정보 창 레벨 · 별칭 후보)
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

    CharacterReading CharacterDetector::Detect(const FrameImage& frame, const TextRecognizer& text, bool isFullScanAllowed, [[maybe_unused]] bool isVerifyRequired) const   // 프레임에서 캐릭터 찾기
    {
        const int width = frame.GetWidth();                                                          // 프레임 가로
        const int height = frame.GetHeight();                                                        // 프레임 세로
        if (IsLoadingScreen(frame))                                                                  // 1) 로딩 화면 (픽셀, OCR 없음)
            return CharacterReading{ CharacterSignal::SIGNAL_LOADING, CharacterSource::SOURCE_NONE, {}, std::nullopt, {}, false };

        CharacterReading reading;                                                                    // 결과
        std::optional<CharacterReading> plateReading;                                                // 이름표로 찾은 이름 (선택 화면 확인을 기다림)
        const auto blob = HasNames() ? NameplateMemory::FindOwnNameplate(frame) : std::nullopt;      // 내 이름표 (연한 노란 글자)
        const auto toResult = [](std::wstring name, CharacterSource source)                          // 이름 결과 만들기
            {
                return CharacterReading{ CharacterSignal::SIGNAL_NAME, source, std::move(name), std::nullopt, {}, false };
            };
        if (blob)
        {
            // 2) 이름표만 잘라 3배 OCR로 확인 (겹받침 이름은 자모 단위로 맞춤, 맞으면 그 모양을 기억)
            //    v1.12.9~ 기억한 모양만으로는 정하지 않음: 창고의 노란 아이템 아이콘이 기억한 이름표 모양과 닮아 엉뚱한 캐릭터로 바뀌던 문제
            const int padding = std::max(1, static_cast<int>(blob->m_bounds.m_height * PLATE_PADDING_RATIO));   // 여백
            const PixelRect area = ClampRect(PixelRect{ blob->m_bounds.m_x - padding, blob->m_bounds.m_y - padding,
                blob->m_bounds.m_width + padding * 2, blob->m_bounds.m_height + padding * 2 }, width, height);   // OCR 영역
            if (const auto plateText = text.Recognize(frame.Crop(area), PLATE_TEXT_OCR_SCALE))       // 이름표 OCR
            {
                std::wstring longest;                                                                // 가장 긴 단어 (별칭 후보)
                for (const TextLine& line : plateText->m_lines)                                      // 줄마다
                {
                    for (const TextWord& word : line.m_words)                                        // 단어마다
                    {
                        auto matched = MatchName(word.m_text);                                       // 원정대 이름인지
                        if (matched && matched->second > 0 && !IsClearName(m_compactNames, OCRTextParser::Compact(matched->first), OCRTextParser::Compact(word.m_text)))   // 비슷하게만 읽었고 다른 이름과도 가까우면
                            matched.reset();                                                         // 비슷한 이름이 또 있음 → 이름표만으로 정하지 않음
                        if (matched)                                                                 // 원정대 이름
                        {
                            CharacterReading read_reading = toResult(std::move(matched->first), CharacterSource::SOURCE_NAMEPLATE);   // 결과
                            read_reading.m_plateBounds = blob->m_bounds;                             // 이름표 위치
                            read_reading.m_isExact = matched->second == 0;                           // 글자가 똑같았는지
                            if (isFullScanAllowed) { plateReading = std::move(read_reading); break; }   // 선택 화면 · 정보 창을 화면 전체로 본 뒤에 정함
                            if (m_memory) m_memory->Learn(Core::TextEncoding::WideToUTF8(read_reading.m_name), blob->m_shape);   // 모양 기억
                            return read_reading;
                        }
                        const std::wstring compact = OCRTextParser::Compact(word.m_text);            // 띄어쓰기 없이
                        if (compact.size() > longest.size()) longest = compact;                      // 가장 긴 단어
                    }
                    if (plateReading) break;                                                         // 이름을 찾았으면 그만 봄
                }
                if (!plateReading && longest.size() >= MIN_NAME_LENGTH && longest.size() <= MAX_NAME_LENGTH) reading.m_unknownName = longest;   // 별칭 후보
            }
            if (!plateReading)                                                                       // 이름표 글자가 원정대 이름이 아님
            {
                if (m_memory) m_memory->SetPending(blob->m_shape);                                   // 직접 고르면 기억하도록 대기
                reading.m_hasUnknownPlate = true;                                                    // 누군지 모르는 내 이름표
                reading.m_plateBounds = blob->m_bounds;                                              // 이름표 위치
            }
        }

        // 4) 화면 전체 OCR: 캐릭터 정보 창 · 글자 이름표 · "팁" (1초 안팎으로 무거워서 감시기가 허락할 때만 = 몇 초에 한 번)
        if (!isFullScanAllowed) return reading;                                                      // 건너뜀
        reading.m_isFullScanned = true;                                                              // 화면 전체를 봄 (못 읽어도 감시기는 한동안 쉼)
        if (const auto whole = text.Recognize(frame))                                                // 원래 크기
        {
            CharacterReading parsed = Parse(*whole, width, height, &frame);                          // 해석
            parsed.m_isFullScanned = true;                                                           // 화면 전체를 봄
            if (parsed.m_signal == CharacterSignal::SIGNAL_LOBBY || parsed.m_signal == CharacterSignal::SIGNAL_LOADING) return parsed;   // 선택 화면 · "팁" 로딩 화면 (이름표 이름보다 먼저)
            // 2부 정보 창: "Lv." 줄이 없어 Parse가 못 찾음 → "장착 아이템 레벨" 제목 위의 이름을 확대해서 읽음 (이름표 글자보다 확실해서 먼저 봄)
            const bool isInfoFound = parsed.m_signal == CharacterSignal::SIGNAL_NAME && parsed.m_source == CharacterSource::SOURCE_INFO_WINDOW;   // 1부 방식으로 이미 찾음
            const auto title = HasNames() && !isInfoFound && !IsStorageOpen(*whole) ? FindPart2Title(*whole) : std::nullopt;   // 제목 (창고 창이 열려 있으면 안 봄)
            if (title)                                                                               // 2부 정보 창이 열려 있음
            {
                if (auto info = ReadPart2Window(frame, text, *title, parsed.m_unknownName))          // 정보 창 읽기
                {
                    info->m_isFullScanned = true;                                                    // 화면 전체를 봄
                    return *info;                                                                    // 가장 확실 → 끝
                }
            }
            if (isInfoFound) return parsed;                                                          // 1부 정보 창 (이름표보다 먼저)
            if (plateReading)                                                                        // 선택 화면이 아님 → 이름표로 찾은 이름 확정
            {
                if (m_memory) m_memory->Learn(Core::TextEncoding::WideToUTF8(plateReading->m_name), blob->m_shape);   // 모양 기억
                plateReading->m_isFullScanned = true;                                                // 화면 전체로 확인함
                return *plateReading;                                                                // 이름표 이름
            }
            if (parsed.m_signal == CharacterSignal::SIGNAL_NAME)                                     // 찾음
            {
                if (blob && m_memory && parsed.m_plateBounds && IsOverlapped(blob->m_bounds, *parsed.m_plateBounds))   // 이름표 글자로 찾았으면 모양도 기억 (글자와 떨어진 노란 이펙트를 기억하던 문제 → 겹칠 때만)
                    m_memory->Learn(Core::TextEncoding::WideToUTF8(parsed.m_name), blob->m_shape);
                return parsed;                                                                       // 결과
            }
            if (!parsed.m_unknownName.empty()) reading.m_unknownName = parsed.m_unknownName;          // 정보 창 이름이 더 믿을 만함
        }
        if (plateReading)                                                                            // 화면 전체 OCR을 못 함 → 선택 화면인지 모르니 이름표 이름은 확인 안 된 채로 돌려줌
        {
            plateReading->m_isFullScanned = false;                                                   // 확인 못 함 (감시기가 선택 화면 확인 전이면 무시)
            return *plateReading;                                                                    // 이름표 이름 (모양은 기억하지 않음)
        }
        return reading;   // 못 찾음 (별칭 후보 · 대기 모양만)
    }
}
