module LostArkMultiTool.Vision.BossHealthDetector;  // 보스 체력바 인식기 모듈 구현

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Vision.FrameImage;  // 캡처 프레임 가져오기
import LostArkMultiTool.Vision.TextRecognizer;  // 글자 인식 가져오기

namespace LostArkMultiTool::Vision  // 화면 인식 네임스페이스 시작
{
    namespace  // 이 파일 전용 상수
    {
        constexpr double AREA_LEFT_RATIO{ 0.27 };       // 체력바 영역 왼쪽 (화면 가로 비율)
        constexpr double AREA_RIGHT_RATIO{ 0.69 };      // 체력바 영역 오른쪽
        constexpr double AREA_TOP_RATIO{ 0.03 };        // 체력바 영역 위쪽 (창 제목줄이 있어도 · 없어도 들어오게 넉넉히)
        constexpr double AREA_BOTTOM_RATIO{ 0.15 };     // 체력바 영역 아래쪽
        constexpr int MIN_TEXT_CHANNEL{ 150 };          // 세 채널이 모두 이 이상이면 흰 글자 (막대 색은 파랑 · 초록이 낮음)
        constexpr std::uint8_t TEXT_VALUE{ 0 };         // 글자 = 검정
        constexpr std::uint8_t BACK_VALUE{ 255 };       // 바탕 = 흰색
        constexpr int ALPHA_CHANNEL{ 3 };               // BGRA 알파 위치
        constexpr int COLOR_CHANNELS{ 3 };              // B · G · R
        constexpr int MAX_DIGITS{ 18 };                 // 체력 숫자 최대 자릿수 (넘으면 오인식)
        constexpr int DECIMAL_BASE{ 10 };               // 십진수
        constexpr int MIN_HEALTH_DIGITS{ 4 };           // 최대 체력 최소 자릿수 (짧으면 다른 숫자)
        constexpr int MAX_LINES{ 999 };                 // 줄 수 상한
        constexpr std::size_t MEDIAN_RADIUS{ 6 };       // 막대 색 열을 이웃 열 가운데 값으로 다듬을 반지름 (13열, 막대 무늬 · 글자 조각 줄무늬 없애기, 채운 경계는 그대로)
        constexpr std::size_t GROUP_SIZE{ 3 };          // 쉼표 사이 자릿수
        constexpr wchar_t COMMA_AS_ONE{ L'1' };         // OCR이 쉼표를 이 글자로 읽기도 함 (자릿수가 하나 늘어 10배)
        constexpr std::array<std::wstring_view, 5> LINE_MARKS{ L")(", L"X", L"x", L"×", L"Ⅸ" };   // 줄 수 앞 표시 (OCR이 X를 ")(" · 로마 숫자 9 "Ⅸ"(U+2168)로 읽기도 함, "Ⅸ"는 다른 표시가 없을 때만 봄)
        constexpr std::wstring_view ZERO_LOOKALIKES{ L"이OoD" };   // OCR이 이 숫자 글꼴의 0을 이렇게 읽기도 함
        constexpr double LINES_LEFT_RATIO{ 0.585 };     // 줄 수 영역 왼쪽 (화면 가로 비율, 체력바 오른쪽 끝)
        constexpr double LINES_RIGHT_RATIO{ 0.645 };    // 줄 수 영역 오른쪽
        constexpr double LINES_HEIGHT_FACTOR{ 1.0 };    // 체력 글자 줄 위아래로 더 볼 높이 (줄 높이 배수)
        constexpr std::array<int, 3> LINES_OCR_SCALES{ 2, 3, 4 };   // 줄 수는 작아서 키워 읽음 (작은 그림은 배율에 따라 읽히다 말다 해서 차례로 시도)

        // 숫자 뒤 막대 색 (흰 글자 · 검은 테두리를 뺀 픽셀 평균, 막대 픽셀이 없으면 nullopt)
        [[nodiscard]] std::optional<std::array<std::uint8_t, 3>> ReadBarColor(const FrameImage& frame, const PixelRect& textBounds)   // 막대 색 평균
        {
            constexpr int TEXT_LEVEL{ 150 };                                    // 이 값 이상이면 흰 글자
            constexpr int OUTLINE_LEVEL{ 60 };                                  // 이 값 미만이면 글자 테두리 · 그림자
            constexpr int RGB_COUNT{ 3 };                                       // 채널 수
            constexpr int CHANNEL_RED{ 2 };                                     // BGRA 빨강
            constexpr int CHANNEL_GREEN{ 1 };                                   // BGRA 초록
            constexpr int CHANNEL_BLUE{ 0 };                                    // BGRA 파랑
            const PixelRect bounds = ClampRect(textBounds, frame.GetWidth(), frame.GetHeight());   // 숫자 줄
            std::array<std::int64_t, RGB_COUNT> sum{};                          // 합
            std::int64_t count = 0;                                             // 픽셀 수
            const auto pixels = frame.GetPixels();                              // BGRA
            for (int y = bounds.m_y; y < bounds.GetBottom(); ++y)
                for (int x = bounds.m_x; x < bounds.GetRight(); ++x)
                {
                    const std::size_t offset = (static_cast<std::size_t>(y) * frame.GetWidth() + x) * FrameImage::BYTES_PER_PIXEL;
                    const int red = pixels[offset + CHANNEL_RED];               // 빨강
                    const int green = pixels[offset + CHANNEL_GREEN];           // 초록
                    const int blue = pixels[offset + CHANNEL_BLUE];             // 파랑
                    if (std::min({ red, green, blue }) >= TEXT_LEVEL || std::max({ red, green, blue }) < OUTLINE_LEVEL) continue;   // 글자 · 테두리
                    sum[0] += red; sum[1] += green; sum[2] += blue;             // 막대 색
                    ++count;
                }
            if (count == 0) return std::nullopt;                                // 막대 픽셀 없음
            return std::array<std::uint8_t, RGB_COUNT>{ static_cast<std::uint8_t>(sum[0] / count),
                static_cast<std::uint8_t>(sum[1] / count), static_cast<std::uint8_t>(sum[2] / count) };   // 평균
        }

        // 막대 색 열을 이웃 열 가운데 값으로 다듬기 (한두 열 튄 색만 사라짐)
        void SmoothBarColumns(std::vector<BarColumn>& columns)   // 열 다듬기
        {
            const std::vector<BarColumn> raw = columns;           // 다듬기 전
            const auto median = [&raw](std::size_t center, bool isTop, std::size_t channel) -> std::uint8_t   // 이웃 열 가운데 값
                {
                    std::array<std::uint8_t, MEDIAN_RADIUS * 2 + 1> values{};    // 이웃 값
                    for (std::size_t offset = 0; offset < values.size(); ++offset)
                    {
                        const std::size_t index = std::clamp(center + offset, MEDIAN_RADIUS, raw.size() - 1 + MEDIAN_RADIUS) - MEDIAN_RADIUS;   // 끝은 끝 열로
                        values[offset] = isTop ? raw[index].m_top[channel] : raw[index].m_bottom[channel];
                    }
                    std::ranges::nth_element(values, values.begin() + MEDIAN_RADIUS);  // 가운데 값
                    return values[MEDIAN_RADIUS];
                };
            for (std::size_t column = 0; column < raw.size(); ++column)         // 열마다 (경계는 그대로 · 한두 열 튄 색만 사라짐)
                for (std::size_t channel = 0; channel < raw[column].m_top.size(); ++channel)
                {
                    columns[column].m_top[channel] = median(column, true, channel);
                    columns[column].m_bottom[channel] = median(column, false, channel);
                }
        }

        // 숫자 바로 위 · 아래 막대 색 (열마다, 오버레이가 숫자 자리에 막대를 그대로 다시 그리게)
        [[nodiscard]] std::vector<BarColumn> ReadBarColumns(const FrameImage& frame, const PixelRect& bounds)   // 열마다 막대 색 (bounds = 숫자 줄)
        {
            constexpr int CHANNEL_RED{ 2 };                                     // BGRA 빨강
            constexpr int CHANNEL_GREEN{ 1 };                                   // BGRA 초록
            constexpr int CHANNEL_BLUE{ 0 };                                    // BGRA 파랑
            constexpr int TEXT_LEVEL{ 150 };                                    // 세 채널이 모두 이 이상이면 흰 글자 (막대가 아님)
            constexpr int OUTLINE_LEVEL{ 60 };                                  // 세 채널이 모두 이 미만이면 글자 검은 테두리 · 그림자 (막대가 아님)
            std::vector<BarColumn> columns;                                     // 열마다 위 · 아래 막대 색
            const auto pixels = frame.GetPixels();                              // BGRA
            const int topY = std::clamp(bounds.m_y - BossHealthDetector::SHADE_MARGIN, 0, frame.GetHeight() - 1);          // 숫자 바로 위 줄
            const int bottomY = std::clamp(bounds.GetBottom() + BossHealthDetector::SHADE_MARGIN - 1, 0, frame.GetHeight() - 1);   // 숫자 바로 아래 줄
            const auto readPixel = [&](int x, int y, const std::array<std::uint8_t, 3>& fallback) -> std::array<std::uint8_t, 3>   // 한 칸 (흰 글자가 걸리면 옆 열 색)
                {
                    const std::size_t at = (static_cast<std::size_t>(y) * frame.GetWidth() + x) * FrameImage::BYTES_PER_PIXEL;   // 위치
                    const std::array<std::uint8_t, 3> color{ pixels[at + CHANNEL_RED], pixels[at + CHANNEL_GREEN], pixels[at + CHANNEL_BLUE] };   // R · G · B
                    return std::ranges::min(color) >= TEXT_LEVEL || std::ranges::max(color) < OUTLINE_LEVEL ? fallback : color;   // 글자 · 테두리 조각이면 옆 열
                };
            BarColumn previous{};                                               // 옆 열 (처음엔 검정)
            for (int x = bounds.m_x - BossHealthDetector::COLUMN_EXTRA; x < bounds.GetRight() + BossHealthDetector::COLUMN_EXTRA; ++x)   // 열마다
            {
                const int column = std::clamp(x, 0, frame.GetWidth() - 1);      // 프레임 안
                previous = BarColumn{ readPixel(column, topY, previous.m_top), readPixel(column, bottomY, previous.m_bottom) };   // 위 · 아래
                columns.push_back(previous);                      // 기록
            }
            SmoothBarColumns(columns);                                          // 다듬기
            return columns;                                                     // 열 색
        }

        // 줄 수 영역(체력바 오른쪽)만 키워서 다시 읽기 (못 읽으면 nullopt)
        [[nodiscard]] std::optional<int> ReadLinesAgain(const FrameImage& frame, const TextRecognizer& text, const PixelRect& textLine)   // 줄 수 다시 읽기 (textLine = 체력 글자 줄)
        {
            const int extra = static_cast<int>(textLine.m_height * LINES_HEIGHT_FACTOR);   // 위아래 여유
            const int left = static_cast<int>(frame.GetWidth() * LINES_LEFT_RATIO);       // 왼쪽
            const PixelRect linesArea = ClampRect(PixelRect{ left, textLine.m_y - extra,
                static_cast<int>(frame.GetWidth() * LINES_RIGHT_RATIO) - left, textLine.m_height + extra * 2 }, frame.GetWidth(), frame.GetHeight());   // 줄 수 영역
            const FrameImage linesMask = linesArea.m_width > 0 && linesArea.m_height > 0 ? BossHealthDetector::MakeTextMask(frame.Crop(linesArea)) : FrameImage{};   // 흰 글자만
            for (int scale : LINES_OCR_SCALES)                                  // 배율마다 (읽히면 멈춤)
            {
                if (linesMask.IsEmpty()) break;                                 // 영역 없음
                if (const auto linesText = text.Recognize(linesMask, scale))     // 키워서 OCR
                {
                    for (const TextLine& line : linesText->m_lines)             // 줄마다
                    {
                        for (std::wstring_view mark : LINE_MARKS)               // X 표시
                        {
                            const std::size_t markAt = line.m_text.find(mark);  // 표시 위치
                            if (markAt == std::wstring::npos) continue;          // 없음
                            const auto count = BossHealthDetector::ParseDigits(std::wstring_view{ line.m_text }.substr(markAt + mark.size()));   // 뒤 숫자
                            if (count && *count > 0 && *count <= MAX_LINES) return static_cast<int>(*count);    // 줄 수
                            break;                                              // 표시 하나만
                        }
                    }
                }
            }
            return std::nullopt;                                                // 못 읽음
        }
    }

    PixelRect BossHealthDetector::GetBarArea(int frameWidth, int frameHeight) noexcept
    {
        const int left = static_cast<int>(frameWidth * AREA_LEFT_RATIO);       // 왼쪽
        const int top = static_cast<int>(frameHeight * AREA_TOP_RATIO);        // 위쪽
        return ClampRect(PixelRect{ left, top, static_cast<int>(frameWidth * AREA_RIGHT_RATIO) - left, static_cast<int>(frameHeight * AREA_BOTTOM_RATIO) - top },
            frameWidth, frameHeight);                                          // 프레임 안으로
    }

    FrameImage BossHealthDetector::MakeTextMask(const FrameImage& image)
    {
        const int width = image.GetWidth() + MASK_PADDING * 2;                  // 여백 포함 가로
        const int height = image.GetHeight() + MASK_PADDING * 2;                // 여백 포함 세로
        std::vector<std::uint8_t> pixels(static_cast<std::size_t>(width) * height * FrameImage::BYTES_PER_PIXEL, BACK_VALUE);   // 흰 바탕 (알파도 255)
        const auto source = image.GetPixels();                                  // 원본 픽셀
        for (int y = 0; y < image.GetHeight(); ++y)                             // 줄마다
        {
            for (int x = 0; x < image.GetWidth(); ++x)                          // 칸마다
            {
                const std::size_t from = (static_cast<std::size_t>(y) * image.GetWidth() + x) * FrameImage::BYTES_PER_PIXEL;   // 원본 위치
                bool isText = true;                                             // 세 채널이 모두 밝은지
                for (int channel = 0; channel < COLOR_CHANNELS; ++channel) isText = isText && source[from + channel] >= MIN_TEXT_CHANNEL;
                if (!isText) continue;                                          // 바탕
                const std::size_t to = (static_cast<std::size_t>(y + MASK_PADDING) * width + x + MASK_PADDING) * FrameImage::BYTES_PER_PIXEL;   // 새 위치
                for (int channel = 0; channel < COLOR_CHANNELS; ++channel) pixels[to + channel] = TEXT_VALUE;   // 검은 글자
                pixels[to + ALPHA_CHANNEL] = BACK_VALUE;                        // 불투명
            }
        }
        return FrameImage{ width, height, std::move(pixels) };                  // 흑백 그림
    }

    std::optional<std::int64_t> BossHealthDetector::ParseDigits(std::wstring_view text) noexcept
    {
        std::int64_t value = 0;                                                 // 결과
        int digits = 0;                                                         // 자릿수
        for (wchar_t character : text)                                          // 글자마다
        {
            int digit = -1;                                                     // 이 글자의 숫자 (아니면 -1)
            if (character >= L'0' && character <= L'9') digit = character - L'0';   // 숫자
            else if (ZERO_LOOKALIKES.find(character) != std::wstring_view::npos) digit = 0;   // 0을 잘못 읽은 글자
            if (digit < 0) continue;                                            // 숫자만 (쉼표 · 마침표 · 띄어쓰기 무시)
            if (++digits > MAX_DIGITS) return std::nullopt;                     // 너무 긺
            value = value * DECIMAL_BASE + digit;                               // 자릿수 추가
        }
        if (digits == 0) return std::nullopt;                                   // 숫자 없음
        return value;                                                           // 숫자
    }

    std::optional<std::int64_t> BossHealthDetector::RepairCommaDigits(std::wstring_view text)
    {
        std::vector<std::wstring> groups(1);                                    // 구분자로 나눈 숫자 묶음
        for (wchar_t character : text)                                          // 글자마다
        {
            if (character >= L'0' && character <= L'9') groups.back() += character;                     // 숫자
            else if (ZERO_LOOKALIKES.find(character) != std::wstring_view::npos) groups.back() += L'0';  // 0을 잘못 읽은 글자
            else if (!groups.back().empty()) groups.emplace_back();             // 구분자 → 다음 묶음
        }
        bool isRepaired = false;                                                // 고친 곳이 있는지
        std::wstring digits;                                                    // 고친 숫자
        for (const std::wstring& group : groups)                                // 묶음마다
        {
            std::wstring rest = group;                                          // 남은 글자
            std::wstring fixed;                                                 // 고친 묶음
            bool isValid = rest.size() > GROUP_SIZE;                            // 세 자리보다 길어야 고칠 대상
            while (isValid && rest.size() > GROUP_SIZE)                         // 오른쪽부터 세 자리씩
            {
                fixed.insert(0, rest.substr(rest.size() - GROUP_SIZE));        // 세 자리
                rest.resize(rest.size() - GROUP_SIZE);                          // 떼어냄
                isValid = rest.size() > 1 && rest.back() == COMMA_AS_ONE;      // 쉼표 자리 글자가 "1"이고 앞에 숫자가 남아야 함
                if (isValid) rest.pop_back();                                   // 쉼표로 보고 뺌
            }
            if (isValid && !rest.empty()) { digits += rest + fixed; isRepaired = true; }   // 고침
            else digits += group;                                               // 그대로
        }
        if (!isRepaired || digits.empty() || digits.size() > static_cast<std::size_t>(MAX_DIGITS)) return std::nullopt;   // 고칠 곳 없음 · 너무 긺
        return ParseDigits(digits);                                             // 숫자
    }

    std::optional<BossHealthReading> BossHealthDetector::Parse(const TextResult& text)
    {
        std::optional<BossHealthReading> best;                                  // 결과
        std::optional<int> lines;                                               // 줄 수 (다른 줄에 있을 수 있음)
        for (const TextLine& line : text.m_lines)                               // 줄마다
        {
            std::wstring_view content = line.m_text;                            // 줄 글자
            for (std::wstring_view mark : LINE_MARKS)                           // "X 100"
            {
                const std::size_t markAt = content.rfind(mark);                 // 마지막 X
                if (markAt == std::wstring_view::npos) continue;                // 없음
                const auto count = ParseDigits(content.substr(markAt + mark.size()));   // 뒤 숫자
                if (count && *count > 0 && *count <= MAX_LINES) { lines = static_cast<int>(*count); content = content.substr(0, markAt); }   // 줄 수 · 앞부분만 남김
                break;                                                          // 표시 하나만
            }
            const std::size_t slash = content.find(L'/');                       // 현재 / 최대
            if (slash == std::wstring_view::npos) continue;                     // 체력 줄이 아님
            // 현재 · 최대를 그대로 읽은 값과 "쉼표를 1로 읽은 것"을 고친 값 중, 현재 ≤ 최대이고 자릿수가 가장 가까운 짝 (같으면 더 많이 고친 짝)
            const std::array<std::optional<std::int64_t>, 2> currents{ ParseDigits(content.substr(0, slash)), RepairCommaDigits(content.substr(0, slash)) };   // 현재 (그대로 · 고침)
            const std::array<std::optional<std::int64_t>, 2> maxima{ ParseDigits(content.substr(slash + 1)), RepairCommaDigits(content.substr(slash + 1)) };   // 최대 (그대로 · 고침)
            const auto countDigits = [](std::int64_t value) { return static_cast<int>(std::to_string(value).size()); };   // 자릿수
            std::optional<std::int64_t> current;                                // 고른 현재
            std::optional<std::int64_t> maximum;                                // 고른 최대
            int bestGap = std::numeric_limits<int>::max();                      // 자릿수 차이
            int bestFixes = -1;                                                 // 고친 수
            for (std::size_t currentKind = 0; currentKind < currents.size(); ++currentKind)
                for (std::size_t maximumKind = 0; maximumKind < maxima.size(); ++maximumKind)
                {
                    const auto& candidateCurrent = currents[currentKind];       // 현재 후보
                    const auto& candidateMaximum = maxima[maximumKind];         // 최대 후보
                    if (!candidateCurrent || !candidateMaximum || *candidateMaximum <= 0 || *candidateCurrent > *candidateMaximum) continue;   // 앞뒤가 안 맞음
                    const int gap = countDigits(*candidateMaximum) - countDigits(*candidateCurrent);   // 자릿수 차이
                    const int fixes = static_cast<int>(currentKind + maximumKind);   // 고친 수
                    if (gap < bestGap || (gap == bestGap && fixes > bestFixes)) { bestGap = gap; bestFixes = fixes; current = candidateCurrent; maximum = candidateMaximum; }
                }
            if (!current || !maximum) continue;                                 // 앞뒤가 안 맞음 (오인식)
            if (std::to_string(*maximum).size() < static_cast<std::size_t>(MIN_HEALTH_DIGITS)) continue;   // 너무 작은 숫자 (다른 글자)
            best = BossHealthReading{ *current, *maximum, std::nullopt, line.m_bounds };   // 체력 (글자 줄 위치는 OCR 그림 기준)
        }
        if (best) best->m_lines = lines;                                        // 줄 수 붙이기
        return best;                                                            // 결과 (없으면 nullopt)
    }

    std::optional<BossHealthReading> BossHealthDetector::Detect(const FrameImage& frame, const TextRecognizer& text)
    {
        const PixelRect area = GetBarArea(frame.GetWidth(), frame.GetHeight()); // 위쪽 가운데
        if (area.m_width <= 0 || area.m_height <= 0) return std::nullopt;       // 너무 작은 프레임
        const auto result = text.Recognize(MakeTextMask(frame.Crop(area)));     // 흰 글자만 OCR (원래 크기가 가장 잘 읽힘)
        if (!result) return std::nullopt;                                       // OCR 실패
        auto reading = Parse(*result);                                          // 해석
        if (!reading) return std::nullopt;                                      // 체력 줄 없음
        if (reading->m_textBounds)                                              // 글자 줄 위치 → 프레임 기준으로
        {
            reading->m_textBounds->m_x += area.m_x - MASK_PADDING;
            reading->m_textBounds->m_y += area.m_y - MASK_PADDING;
        }
        if (reading->m_textBounds)                                              // 숫자 자리의 막대 색
        {
            reading->m_barColor = ReadBarColor(frame, *reading->m_textBounds);  // 평균 색
            reading->m_barColumns = ReadBarColumns(frame, *reading->m_textBounds);   // 열마다 위 · 아래 색
        }
        if (!reading->m_lines && reading->m_textBounds) reading->m_lines = ReadLinesAgain(frame, text, *reading->m_textBounds);   // 줄 수를 못 읽음 → 오른쪽만 키워서 다시
        return reading;                                                         // 체력 (+ 줄 수)
    }

    std::optional<BossHealthReading> BossHealthTracker::Feed(BossHealthReading reading)
    {
        m_maxima.push_back(reading.m_maximum);                                  // 최대 체력 기록
        while (m_maxima.size() > VOTE_WINDOW) m_maxima.pop_front();             // 최근 것만
        std::optional<std::int64_t> best;                                       // 표를 가장 많이 받은 값
        int bestVotes = 0;                                                      // 그 표 수
        for (auto candidate = m_maxima.rbegin(); candidate != m_maxima.rend(); ++candidate)   // 최근 값부터
        {
            const int votes = static_cast<int>(std::ranges::count(m_maxima, *candidate));      // 표 수
            if (votes > bestVotes) { bestVotes = votes; best = *candidate; }                    // 더 많음
        }
        const int confirmedVotes = m_confirmed ? static_cast<int>(std::ranges::count(m_maxima, *m_confirmed)) : 0;   // 지금 정한 값의 표 수
        if (best && bestVotes >= MIN_VOTES && bestVotes > confirmedVotes) m_confirmed = best;   // 더 많이 받은 값이 있을 때만 바꿈 (같으면 그대로 → 오인식이 두 번 나와도 안 흔들림)
        if (!m_confirmed) return std::nullopt;                                  // 아직 정한 값 없음 (두 번 같게 읽어야 함)
        reading.m_maximum = *m_confirmed;                                       // 최대 체력 고치기 (한 장 오인식)
        const bool hasLast = m_lastAccepted && m_lastAccepted->m_maximum == reading.m_maximum;   // 같은 보스의 지난 값
        if (reading.m_current > reading.m_maximum) return hasLast ? m_lastAccepted : std::nullopt;   // 현재 체력 자릿수 오인식 → 지난 값
        const double maximum = static_cast<double>(reading.m_maximum);          // 최대 체력
        if (hasLast && std::abs(static_cast<double>(reading.m_current - m_lastAccepted->m_current)) > maximum * JUMP_RATIO)   // 크게 튐
        {
            const bool isAgreed = m_pendingCurrent && std::abs(static_cast<double>(reading.m_current - *m_pendingCurrent)) <= maximum * AGREE_RATIO;   // 지난번에도 비슷하게 읽음
            if (!isAgreed)
            {
                m_pendingCurrent = reading.m_current;                           // 한 번 더 보기
                return m_lastAccepted;                                          // 그동안 지난 값
            }
        }
        m_pendingCurrent.reset();                                               // 받음
        if (reading.m_lines) m_lastLines = reading.m_lines;                     // 줄 수 기록
        else reading.m_lines = m_lastLines;                                     // 못 읽었으면 지난 줄 수
        m_lastAccepted = reading;                                               // 기록
        return reading;                                                         // 믿을 만한 값
    }

    void BossHealthTracker::Reset() noexcept
    {
        m_maxima.clear();        // 투표 초기화
        m_confirmed.reset();     // 정한 값 초기화
        m_lastLines.reset();     // 줄 수 초기화
        m_lastAccepted.reset();  // 지난 값 초기화
        m_pendingCurrent.reset();   // 튄 값 초기화
    }
}
