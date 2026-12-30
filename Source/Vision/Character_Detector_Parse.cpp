module LostArkMultiTool.Vision.CharacterDetector;  // 현재 접속 캐릭터 인식기 모듈 구현: 화면 전체 글자 해석 (로딩 팁 · 1부 정보 창 · 이름표)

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
        // ----- 로딩 화면 (OCR 보조) -----
        constexpr std::wstring_view LOADING_TIP_TEXT{ L"팁" };          // 로딩 화면 아래쪽 제목
        constexpr std::array<std::wstring_view, 2> STORAGE_TITLES{ L"원정대창고", L"개인창고" };   // 창고 창 제목 (띄어쓰기 없이, 보이면 이름 인식을 건너뜀)
        constexpr std::size_t STORAGE_TITLE_DISTANCE{ 1 };             // 창고 창 제목 한 글자 오인식까지
        constexpr double LOADING_TIP_MIN_Y_RATIO{ 0.70 };              // "팁"은 화면 아래쪽 (위에서 이 비율보다 아래)
        constexpr double LOADING_TIP_MIN_X_RATIO{ 0.35 };              // "팁" 가로 가운데 범위 시작
        constexpr double LOADING_TIP_MAX_X_RATIO{ 0.65 };              // "팁" 가로 가운데 범위 끝

        // ----- 캐릭터 정보 창 -----
        constexpr std::wstring_view LEVEL_PREFIX_UPPER{ L"LV" };       // 전투 레벨 줄 머리 ("Lv.70.00", 대문자로 비교)
        constexpr wchar_t ROMAN_SIX{ 0x2165 };                         // Ⅵ (OCR이 "v."를 로마 숫자로 읽음)
        constexpr wchar_t ROMAN_FIVE{ 0x2164 };                        // Ⅴ
        constexpr double NAME_LINE_MAX_GAP_RATIO{ 3.0 };               // 이름 줄은 "Lv." 줄 바로 위 (줄 높이 배수 이내)
        constexpr std::wstring_view ITEM_LEVEL_TEXT{ L"아이템레벨" };   // 장착 아이템 레벨 줄 (띄어쓰기 없이)
        constexpr std::size_t ITEM_LEVEL_MAX_DISTANCE{ 1 };            // 한 글자 오인식 허용
        constexpr double ITEM_LEVEL_SEARCH_HEIGHT_RATIO{ 0.12 };       // 레벨 글자 아래로 숫자를 찾을 높이 (화면 세로 비율)

        // ----- 머리 위 이름표 -----
        constexpr double PLATE_MIN_X_RATIO{ 0.30 };                    // 이름표 찾을 영역 가로 시작 (내 캐릭터는 화면 가운데 근처)
        constexpr double PLATE_MAX_X_RATIO{ 0.70 };                    // 이름표 찾을 영역 가로 끝
        constexpr double PLATE_MIN_Y_RATIO{ 0.12 };                    // 이름표 찾을 영역 세로 시작
        constexpr double PLATE_MAX_Y_RATIO{ 0.55 };                    // 이름표 찾을 영역 세로 끝 (캐릭터 머리 위)
        constexpr double PLATE_ANCHOR_Y_RATIO{ 0.36 };                 // 내 이름표가 보통 있는 높이 (가까운 이름 우선)
        constexpr std::size_t LIST_NAME_COUNT{ 2 };                    // 원정대 이름이 이만큼 넘게 보이면 목록 창 → 노란 이름만 인정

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

        // 원정대 이름 후보 하나 (이름표 영역에서 찾은 것)
        struct PlateCandidate
        {
            std::wstring m_name;        // 원정대 이름
            std::size_t m_distance{};   // 자모 거리
            bool m_isOwnColor{};        // 연한 노란색인지
            double m_anchorDistance{};  // 기준점까지 거리 (제곱)
            PixelRect m_bounds;         // 단어 위치
        };

        // 로딩 화면인지 (아래쪽 가운데 "팁")
        [[nodiscard]] bool HasLoadingTip(const TextResult& text, int frameWidth, int frameHeight)   // "팁" 줄 찾기
        {
            for (const TextLine& line : text.m_lines)                                                    // 줄마다
            {
                if (OCRTextParser::Compact(line.m_text) != LOADING_TIP_TEXT) continue;                   // "팁"만 있는 줄
                const double x = CenterX(line.m_bounds);                                                 // 가운데 X
                const bool isCentered = x >= frameWidth * LOADING_TIP_MIN_X_RATIO && x <= frameWidth * LOADING_TIP_MAX_X_RATIO;   // 가로 가운데
                if (isCentered && line.m_bounds.m_y >= frameHeight * LOADING_TIP_MIN_Y_RATIO)            // 아래쪽 가운데
                    return true;                                                                         // 로딩 화면
            }
            return false;                                                                            // 없음
        }

        // 정보 창의 전투 레벨 줄인지 ("Lv.70.00")
        [[nodiscard]] bool IsCombatLevelLine(const TextLine& levelLine)   // 레벨 줄 확인
        {
            std::wstring upper;                                                                      // 대문자 · 로마 숫자 풀기 ("LⅥ70" → "LVI70")
            for (wchar_t c : OCRTextParser::Compact(levelLine.m_text))                               // 띄어쓰기 없이
            {
                if (c == ROMAN_SIX) upper += L"VI";                                                  // Ⅵ (OCR이 "v."를 이렇게 읽음)
                else if (c == ROMAN_FIVE) upper += L"V";                                             // Ⅴ
                else upper += static_cast<wchar_t>(std::towupper(c));                                // 대문자
            }
            if (!upper.starts_with(LEVEL_PREFIX_UPPER)) return false;                                    // "Lv." 줄이 아님
            const std::wstring_view rest = std::wstring_view{ upper }.substr(LEVEL_PREFIX_UPPER.size());   // "Lv" 뒤 ("I70.00" · "I38FAMILY")
            return rest.find(L'.') != std::wstring_view::npos
                && std::ranges::all_of(rest, [](wchar_t c) { return (c >= L'0' && c <= L'9') || c == L'.' || c == L'I'; });   // 전투 레벨 "70.00"만 (원정대 영지 "Lv.38" 줄 제외)
        }

        // 레벨 줄 바로 위에 있는 줄 (없으면 nullptr)
        [[nodiscard]] const TextLine* FindNameLine(const TextResult& text, const TextLine& levelLine)   // 이름 줄 찾기
        {
            const TextLine* nameLine = nullptr;                                                      // 바로 위 줄
            for (const TextLine& line : text.m_lines)                                                // 줄마다
            {
                if (&line == &levelLine) continue;                                                   // 자기 자신
                const double gap = levelLine.m_bounds.m_y - line.m_bounds.GetBottom();               // 위로 떨어진 거리
                if (gap < -levelLine.m_bounds.m_height * HALF || gap > levelLine.m_bounds.m_height * NAME_LINE_MAX_GAP_RATIO) continue;   // 바로 위가 아님
                if (std::abs(CenterX(line.m_bounds) - CenterX(levelLine.m_bounds)) > levelLine.m_bounds.m_width) continue;   // 가로로 떨어짐
                if (nameLine == nullptr || line.m_bounds.m_y > nameLine->m_bounds.m_y) nameLine = &line;   // 더 가까운(아래쪽) 줄
            }
            return nameLine;                                                                         // 이름 줄
        }

        // 이름표 후보 중 믿을 수 있고 머리 위에 가장 가까운 것 (없으면 nullptr)
        [[nodiscard]] const PlateCandidate* PickPlate(std::span<const PlateCandidate> candidates)   // 이름표 고르기
        {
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
            return best;                                                                             // 고른 후보
        }
    }

    // 창고 창이 열려 있는지 (창고 창 제목 줄이 보이는지)
    bool CharacterDetail::IsStorageOpen(const TextResult& text)
    {
        return std::ranges::any_of(text.m_lines, [](const TextLine& line)   // 제목 줄이 하나라도 있으면 열린 것
            {
                const std::wstring compact = OCRTextParser::Compact(line.m_text);                // 띄어쓰기 없이
                return compact.size() <= STORAGE_TITLES[0].size() + STORAGE_TITLE_DISTANCE       // 제목만 있는 짧은 줄
                    && std::ranges::any_of(STORAGE_TITLES, [&compact](std::wstring_view title) { return OCRTextParser::FindDistance(title, compact) <= STORAGE_TITLE_DISTANCE; });   // 창고 제목 중 하나와 한 글자 안팎으로 같음
            });
    }

    CharacterReading CharacterDetector::Parse(const TextResult& text, int frameWidth, int frameHeight, const FrameImage* frame) const
    {
        // 1) 로딩 화면: 아래쪽 가운데 "팁"
        if (HasLoadingTip(text, frameWidth, frameHeight))                                            // 로딩 화면
            return CharacterReading{ CharacterSignal::SIGNAL_LOADING, CharacterSource::SOURCE_NONE, {}, std::nullopt, {}, false };   // 캐릭터가 바뀌었을 수 있음

        // 캐릭터 선택 화면: 아래쪽 버튼 글자 (슬롯의 "Lv.70" 줄 위 이름을 정보 창으로 잘못 보던 문제 → 정보 창 · 이름표보다 먼저 봄)
        if (IsLobbyScreen(text, frameHeight))                                                        // 선택 화면
            return CharacterReading{ CharacterSignal::SIGNAL_LOBBY, CharacterSource::SOURCE_NONE, {}, std::nullopt, {}, false };   // 아직 접속 전

        CharacterReading reading;                                                                    // 결과 (기본: 못 찾음)
        // 창고 창이 열려 있으면 이름을 찾지 않음 (창고 · 소지품 글자를 원정대 이름으로 잘못 읽어 다른 캐릭터로 바뀌던 문제, 지금 캐릭터 유지)
        if (IsStorageOpen(text)) return reading;                                                     // 건너뜀

        if (ReadInfoWindow(text, frameHeight, reading)) return reading;                              // 2) 캐릭터 정보 창 (가장 확실)
        if (HasNames()) ReadPlateWords(text, frameWidth, frameHeight, frame, reading);               // 3) 머리 위 이름표 (비교할 이름이 있을 때만)
        return reading;   // 결과 (못 찾으면 SIGNAL_NONE + 정보 창 레벨 · 별칭 후보)
    }

    // 캐릭터 정보 창: "Lv." 줄 바로 위가 이름 (직업 · 이름 · 레벨 순서, 1배 OCR은 창 제목을 자주 틀려서 제목 대신 이 모양으로 찾음)
    bool CharacterDetector::ReadInfoWindow(const TextResult& text, int frameHeight, CharacterReading& reading) const   // 1부 정보 창 읽기
    {
        for (const TextLine& levelLine : text.m_lines)                                               // 줄마다
        {
            if (!IsCombatLevelLine(levelLine)) continue;                                             // 이름 아래 레벨 줄이 아님
            const TextLine* nameLine = FindNameLine(text, levelLine);                                // 바로 위 줄
            if (nameLine == nullptr || nameLine->m_words.size() != 1) continue;                      // 이름만 있는 한 단어 줄이 아님
            if (auto matched = MatchName(nameLine->m_text))                                          // 원정대 이름이면
            {
                reading.m_signal = CharacterSignal::SIGNAL_NAME;                                     // 이름 찾음
                reading.m_source = CharacterSource::SOURCE_INFO_WINDOW;                              // 정보 창
                reading.m_name = std::move(matched->first);                                          // 이름
                reading.m_itemLevel = FindItemLevel(text, frameHeight);                              // 장착 아이템 레벨 (못 읽으면 nullopt)
                return true;                                                                         // 가장 확실 → 끝
            }
            const std::wstring unknown = OCRTextParser::Compact(nameLine->m_text);                   // 안 맞은 글자
            if (reading.m_unknownName.empty() && unknown.size() >= MIN_NAME_LENGTH && unknown.size() <= MAX_NAME_LENGTH) reading.m_unknownName = unknown;   // 별칭 후보 (처음 것)
        }
        return false;                                                                                // 정보 창 이름 없음
    }

    // 머리 위 이름표: 화면 가운데 근처의 원정대 이름 (내 이름은 연한 노란색)
    void CharacterDetector::ReadPlateWords(const TextResult& text, int frameWidth, int frameHeight, const FrameImage* frame, CharacterReading& reading) const   // 이름표 글자 읽기
    {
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
        const PlateCandidate* best = PickPlate(candidates);                                          // 고른 후보
        if (best != nullptr)                                                                         // 찾음
        {
            reading.m_signal = CharacterSignal::SIGNAL_NAME;                                         // 이름 찾음
            reading.m_source = CharacterSource::SOURCE_NAMEPLATE;                                    // 이름표
            reading.m_name = best->m_name;                                                           // 이름
            reading.m_isExact = best->m_distance == 0;                                               // 글자가 똑같았는지
            reading.m_plateBounds = best->m_bounds;                                                  // 글자 위치
        }
    }
}
