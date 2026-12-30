module LostArkMultiTool.Vision.BuffDetector;  // 버프 타이머 인식기 모듈 구현: 아이콘 아래 남은 시간 글자

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Vision.BuffTemplates;  // 버프 종류 · 템플릿 가져오기
import LostArkMultiTool.Vision.FrameImage;  // 캡처 프레임 가져오기

namespace LostArkMultiTool::Vision  // 화면 인식 네임스페이스 시작
{
    using namespace BuffDetail;   // 두 구현 파일이 함께 쓰는 픽셀 도우미

    namespace  // 이 파일 전용 상수 · 도우미 (tools/Make-BuffTemplates.py와 같은 기준)
    {
        constexpr double BASE_ICON_SIZE{ 26.0 };         // 기준 아이콘 크기 (1080p, 글자 템플릿 크기 기준)
        constexpr double TEXT_BOTTOM_OFFSET{ 14.0 };     // 글자 줄 아래 = 아이콘 아래 + 14 (기준 크기)
        constexpr double TEXT_SIDE_MARGIN{ 8.0 };        // 글자 줄 좌우 여유 (기준 크기)
        constexpr double SCALE_TOLERANCE{ 0.08 };        // 기준 크기와 이만큼 다르면 글자 줄을 기준 크기로 맞춤
        constexpr int TEXT_ROWS{ 8 };                    // 글자 높이 (가장 글자가 많은 8줄만 남김)
        constexpr float TEXT_MIN_LUMA{ 125.0f };         // 글자 밝기 하한
        constexpr int TEXT_MIN_CHANNEL{ 90 };            // 글자 가장 어두운 채널 하한 (회색 · 흰 글자)
        constexpr int GREEN_TEXT_SLACK{ 8 };             // 버프 글자: G가 R보다 이만큼까지 작아도 됨 (초록빛 흰 글자)
        constexpr int GREEN_TEXT_MIN_EXCESS{ 18 };       // 밝은 바탕 버프 글자: 2G - R - B 하한 (G가 R · B보다 도드라져야 함, 흰 · 하늘색 빛 바닥은 18 아래, serka_1에서 15 ~ 20이 모두 맞음)
        constexpr int DARK_TEXT_MAX_BLUE_EXCESS{ 12 };   // 어두운 바탕 버프 글자: B - G 상한 (파란 빛 잡음 B - G ≈ 25 거르기, 글자 가장자리는 7까지)
        constexpr int YELLOW_TEXT_RED_MIN{ 170 };        // 서폿 노란 글자: R 하한
        constexpr int YELLOW_TEXT_GREEN_MIN{ 140 };      // G 하한
        constexpr int YELLOW_BLUE_NUMERATOR{ 7 };        // B ≤ G × 7 / 10
        constexpr int YELLOW_BLUE_DENOMINATOR{ 10 };
        constexpr float DARK_BACKGROUND_LUMA{ 100.0f };  // 글자 줄 밝기 중간값이 이보다 낮으면 어두운 바탕 (색 기준 없이 밝기 · 그림자만)
        constexpr int DARK_BACKGROUND_MIN_CHANNEL{ 60 }; // 어두운 바탕 글자: 가장 어두운 채널 하한 (연한 노란 글자까지)
        constexpr float SHADOW_CONTRAST{ 60.0f };        // 둘레(5x5)에 이만큼 더 어두운 픽셀이 있어야 글자 (그림자 테두리, 밝은 배경 거르기)
        constexpr int SHADOW_RADIUS{ 2 };                // 둘레 반경
        constexpr int UNIT_MIN_WIDTH{ 7 };               // 단위 글자(초 · 분) 너비 하한
        constexpr int UNIT_MAX_WIDTH{ 10 };              // 상한
        constexpr int DIGIT_MAX_WIDTH{ 6 };              // 숫자 너비 상한 (넘으면 두 글자가 붙은 것)
        constexpr int DIGIT_MIN_INK{ 6 };                // 숫자 잉크 하한 (적으면 바탕 잡음)
        constexpr int DIGIT_SPLIT_MARGIN{ 3 };           // 붙은 숫자를 자를 때 양끝에서 떨어질 폭
        constexpr int GROUP_MAX_GAP{ 3 };                // 같은 글자 줄로 보는 빈 칸 상한
        constexpr double CENTER_MAX_DISTANCE{ 14.0 };    // 아이콘 가운데에서 이만큼 안에 글자가 있어야 함
        constexpr int DOT_ROWS{ 3 };                     // 소수점: 아래 3줄 안
        constexpr int DOT_MAX_WIDTH{ 2 };                // 소수점 너비 상한
        constexpr int MIN_RUN_INK{ 2 };                  // 글자 열 덩어리 잉크 하한 (소수점 자리는 1도 받음)
        constexpr int DICE_SHIFT{ 2 };                   // 다이스 비교 때 밀어 볼 칸 (0 ~ 2)
        constexpr double DICE_DOUBLE{ 2.0 };             // 다이스 계수 = 2 × 겹침 / 합
        constexpr double GLYPH_MIN_SCORE{ 0.70 };        // 글자 일치 점수 하한
        constexpr char UNIT_SECONDS{ 's' };              // 초
        constexpr char UNIT_MINUTES{ 'm' };              // 분
        constexpr char DECIMAL_POINT{ '.' };             // 소수점
        constexpr char INK_MARK{ '#' };                  // 템플릿 글자 칸
        constexpr double SECONDS_PER_MINUTE{ 60.0 };     // 분 → 초

        // 이진 모양 (줄 단위)
        struct BitImage
        {
            int m_width{};                 // 가로
            int m_height{};                // 세로
            std::vector<std::uint8_t> m_bits;   // 0 · 1

            [[nodiscard]] bool At(int x, int y) const noexcept { return m_bits[static_cast<std::size_t>(y) * m_width + x] != 0; }   // 칸
            [[nodiscard]] int ColumnInk(int x) const noexcept                                       // 열 잉크 수
            {
                int count = 0;
                for (int y = 0; y < m_height; ++y) count += At(x, y) ? 1 : 0;
                return count;
            }
            [[nodiscard]] int Ink(int left, int right) const noexcept                               // 열 범위 잉크 수
            {
                int count = 0;
                for (int x = left; x < right; ++x) count += ColumnInk(x);
                return count;
            }
        };

        // 나눈 글자 하나
        enum class GlyphKind { GLYPH_DIGIT, GLYPH_DOT, GLYPH_UNIT };
        struct GlyphPart { GlyphKind m_kind{}; BitImage m_shape; };

        // 글자 줄을 떠 올 자리 (프레임 위치 · 원래 크기 · 기준 크기로 맞춘 크기)
        struct TextArea
        {
            int m_left{};         // 프레임 왼쪽
            int m_top{};          // 프레임 위
            int m_width{};        // 원래 가로
            int m_height{};       // 원래 세로
            int m_outWidth{};     // 맞춘 가로
            int m_outHeight{};    // 맞춘 세로
            bool m_isScaled{};    // 크기 맞춤을 하는지
        };

        // 떠 온 글자 줄 (기준 크기, 줄 단위)
        struct TextSamples
        {
            int m_width{};                             // 가로
            int m_height{};                            // 세로
            std::vector<float> m_luma;                 // 평균 밝기
            std::vector<std::uint8_t> m_isTextColor;   // 글자 색인지 (0 · 1)
        };

        // 글자 줄의 밝기 · 글자 색 떠 오기
        [[nodiscard]] TextSamples SampleText(const FrameImage& frame, const TextArea& area, bool isDebuff)   // 글자 줄 떠 오기
        {
            // 밝기 · 가장 어두운 채널 (가장 가까운 픽셀로 기준 크기 맞춤)
            TextSamples samples{ area.m_outWidth, area.m_outHeight, std::vector<float>(static_cast<std::size_t>(area.m_outWidth) * area.m_outHeight), {} };   // 결과 (밝기 · 글자 색)
            std::vector<int> lowest(samples.m_luma.size());
            samples.m_isTextColor.assign(samples.m_luma.size(), 0);                                // 글자 색 (버프 줄: 초록빛 흰색 · 서폿 노란색)
            std::vector<std::uint8_t> isDarkTextColor(samples.m_luma.size(), 0);                            // 어두운 바탕용 글자 색 (밝기 · 파랗지 않음만)
            for (int y = 0; y < area.m_outHeight; ++y)
            {
                const int sourceY = area.m_isScaled ? std::min(area.m_height - 1, static_cast<int>((y + HALF) * area.m_height / area.m_outHeight)) : y;   // 원래 줄
                for (int x = 0; x < area.m_outWidth; ++x)
                {
                    const int sourceX = area.m_isScaled ? std::min(area.m_width - 1, static_cast<int>((x + HALF) * area.m_width / area.m_outWidth)) : x;  // 원래 열
                    const Rgb pixel = PixelAt(frame, area.m_left + sourceX, area.m_top + sourceY);               // 픽셀
                    const std::size_t index = static_cast<std::size_t>(y) * area.m_outWidth + x;
                    samples.m_luma[index] = static_cast<float>(pixel.m_red + pixel.m_green + pixel.m_blue) / static_cast<float>(RGB_CHANNELS);   // 평균 밝기
                    lowest[index] = std::min({ pixel.m_red, pixel.m_green, pixel.m_blue });       // 가장 어두운 채널
                    if (isDebuff) samples.m_isTextColor[index] = lowest[index] >= TEXT_MIN_CHANNEL ? 1 : 0;   // 디버프: 흰 · 분홍 글자
                    else
                    {
                        const bool isGreenish = pixel.m_green >= pixel.m_red - GREEN_TEXT_SLACK && lowest[index] >= TEXT_MIN_CHANNEL
                            && pixel.m_green * 2 - pixel.m_red - pixel.m_blue >= GREEN_TEXT_MIN_EXCESS;   // 초록빛 흰 글자 (흰 · 하늘색 빛 바닥은 G가 도드라지지 않아 빠짐)
                        const bool isYellow = pixel.m_red >= YELLOW_TEXT_RED_MIN && pixel.m_green >= YELLOW_TEXT_GREEN_MIN
                            && pixel.m_blue * YELLOW_BLUE_DENOMINATOR <= pixel.m_green * YELLOW_BLUE_NUMERATOR;   // 서폿 노란 글자 (B ≤ G × 0.7)
                        samples.m_isTextColor[index] = isGreenish || isYellow ? 1 : 0;                      // 밝은 베이지 바닥(R > G)은 빠짐
                        isDarkTextColor[index] = lowest[index] >= DARK_BACKGROUND_MIN_CHANNEL
                            && pixel.m_blue - pixel.m_green <= DARK_TEXT_MAX_BLUE_EXCESS ? 1 : 0;   // 어두운 바탕: 연한 노란 글자까지 받되 파란 빛 잡음은 뺌
                    }
                }
            }

            // 버프 줄 바탕이 어두우면 밝기 · 그림자 + 파랗지 않음만 (서폿 연한 노란 글자), 밝으면 글자 색 기준 (밝은 베이지 · 흰 빛 바닥 거르기)
            if (!isDebuff)
            {
                std::vector<float> sorted = samples.m_luma;                                                  // 중간값 구하기
                const auto middle = sorted.begin() + static_cast<std::ptrdiff_t>(sorted.size() / 2);
                std::ranges::nth_element(sorted, middle);
                if (*middle < DARK_BACKGROUND_LUMA) samples.m_isTextColor = std::move(isDarkTextColor);      // 어두운 바탕 기준으로 바꿈
            }
            return samples;                                                                        // 밝기 · 글자 색
        }

        // 글자 픽셀 고르기: 밝음 + 글자 색 + 둘레에 그림자
        [[nodiscard]] BitImage MarkTextPixels(const TextSamples& samples)                          // 글자 픽셀 지도
        {
            BitImage mask{ samples.m_width, samples.m_height, std::vector<std::uint8_t>(samples.m_luma.size(), 0) };
            for (int y = 0; y < samples.m_height; ++y)
                for (int x = 0; x < samples.m_width; ++x)
                {
                    const std::size_t index = static_cast<std::size_t>(y) * samples.m_width + x;
                    const float value = samples.m_luma[index];                                               // 밝기
                    if (value < TEXT_MIN_LUMA || samples.m_isTextColor[index] == 0) continue;               // 어두움 · 글자 색 아님
                    float local = value;                                                           // 둘레 최솟값
                    for (int dy = -SHADOW_RADIUS; dy <= SHADOW_RADIUS; ++dy)
                        for (int dx = -SHADOW_RADIUS; dx <= SHADOW_RADIUS; ++dx)
                        {
                            const int nx = std::clamp(x + dx, 0, samples.m_width - 1);                    // 가장자리는 늘려 씀
                            const int ny = std::clamp(y + dy, 0, samples.m_height - 1);
                            local = std::min(local, samples.m_luma[static_cast<std::size_t>(ny) * samples.m_width + nx]);
                        }
                    if (local < value - SHADOW_CONTRAST) mask.m_bits[index] = 1;                   // 그림자 있음 → 글자
                }
            return mask;                                                                           // 글자 지도
        }

        // 글자가 가장 많은 8줄만 남기기
        void KeepTextRows(BitImage& mask)                                                          // 글자 줄만 남김
        {
            int bestCount = -1;                                                                    // 가장 많은 잉크
            int bestTop = 0;                                                                       // 그 위치
            for (int rowTop = 0; rowTop < std::max(1, mask.m_height - TEXT_ROWS + 1); ++rowTop)
            {
                int count = 0;
                for (int y = rowTop; y < std::min(mask.m_height, rowTop + TEXT_ROWS); ++y)
                    for (int x = 0; x < mask.m_width; ++x) count += mask.At(x, y) ? 1 : 0;
                if (count > bestCount) { bestCount = count; bestTop = rowTop; }
            }
            for (int y = 0; y < mask.m_height; ++y)
                if (y < bestTop || y >= bestTop + TEXT_ROWS)
                    for (int x = 0; x < mask.m_width; ++x) mask.m_bits[static_cast<std::size_t>(y) * mask.m_width + x] = 0;   // 창 밖 지움
        }

        // 아이콘 아래 글자 줄 → 글자 지도 (기준 크기로 맞춤) + 아이콘 가운데 열
        [[nodiscard]] std::pair<BitImage, int> MakeTextMask(const FrameImage& frame, const PixelRect& icon, bool isDebuff)
        {
            const double scale = icon.m_height / BASE_ICON_SIZE;                                   // 기준 대비 크기
            const int top = icon.GetBottom() + 1;                                                  // 글자 줄 위
            const int bottom = icon.GetBottom() + static_cast<int>(std::lround(TEXT_BOTTOM_OFFSET * scale));   // 아래
            const int left = icon.m_x - static_cast<int>(std::lround(TEXT_SIDE_MARGIN * scale));   // 왼쪽
            const int right = icon.GetRight() + static_cast<int>(std::lround(TEXT_SIDE_MARGIN * scale));       // 오른쪽
            int width = right - left;                                                              // 원래 크기
            int height = bottom - top;
            int outWidth = width;                                                                  // 맞춘 크기
            int outHeight = height;
            const bool isScaled = std::abs(scale - 1.0) > SCALE_TOLERANCE;                         // 크기 맞춤 필요
            if (isScaled)
            {
                outWidth = static_cast<int>(std::lround(width / scale));
                outHeight = static_cast<int>(std::lround(height / scale));
            }
            const int center = static_cast<int>(std::lround(TEXT_SIDE_MARGIN)) + static_cast<int>(std::lround(icon.m_width / scale * HALF));   // 아이콘 가운데 열
            if (outWidth <= 0 || outHeight <= 0) return { BitImage{}, center };                   // 빈 줄

            const TextArea area{ left, top, width, height, outWidth, outHeight, isScaled };        // 떠 올 자리
            BitImage mask = MarkTextPixels(SampleText(frame, area, isDebuff));                     // 글자 픽셀
            KeepTextRows(mask);                                                                    // 글자 줄만
            return { std::move(mask), center };                                                    // 글자 지도 · 아이콘 가운데 열
        }

        // 열 범위 [left, right)를 위아래 빈 줄 없이 잘라낸 모양 + 위쪽 줄 번호
        [[nodiscard]] std::pair<BitImage, int> TrimColumns(const BitImage& bits, int left, int right)
        {
            int top = -1;                                                                          // 첫 잉크 줄
            int bottom = -1;                                                                       // 마지막 잉크 줄
            for (int y = 0; y < bits.m_height; ++y)
                for (int x = left; x < right; ++x)
                    if (bits.At(x, y)) { if (top < 0) top = y; bottom = y; break; }
            if (top < 0) return { BitImage{}, 0 };                                                 // 빈 범위
            BitImage shape{ right - left, bottom - top + 1, {} };                                  // 결과
            shape.m_bits.resize(static_cast<std::size_t>(shape.m_width) * shape.m_height);
            for (int y = 0; y < shape.m_height; ++y)
                for (int x = 0; x < shape.m_width; ++x)
                    shape.m_bits[static_cast<std::size_t>(y) * shape.m_width + x] = bits.At(left + x, top + y) ? 1 : 0;
            return { std::move(shape), top };
        }

        // lo ~ hi 열 중 잉크가 가장 적은 열 (같으면 want에 가까운 열, 그것도 같으면 왼쪽)
        [[nodiscard]] int FindCutColumn(const BitImage& bits, int lo, int hi, int want) noexcept
        {
            int bestX = lo;                                                                        // 결과
            std::pair<int, int> bestKey{ std::numeric_limits<int>::max(), std::numeric_limits<int>::max() };   // (잉크, 거리)
            for (int x = std::max(0, lo); x <= std::min(hi, bits.m_width - 1); ++x)
            {
                const std::pair<int, int> key{ bits.ColumnInk(x), std::abs(x - want) };          // 비교 값
                if (key < bestKey) { bestKey = key; bestX = x; }
            }
            return bestX;
        }

        // 아이콘 아래 글자의 잉크 열 덩어리들 [왼쪽, 오른쪽) (빈 칸 3 이하로 이어진 것만, 없으면 nullopt)
        [[nodiscard]] std::optional<std::vector<std::array<int, 2>>> FindTextRuns(const BitImage& bits, int center)   // 글자 덩어리 찾기
        {
            // 잉크가 있는 열 덩어리
            std::vector<std::array<int, 2>> runs;                                                  // [왼쪽, 오른쪽)
            for (int x = 0; x < bits.m_width;)
            {
                if (bits.ColumnInk(x) == 0) { ++x; continue; }
                const int start = x;
                while (x < bits.m_width && bits.ColumnInk(x) > 0) ++x;
                bool hasLowInk = false;                                                            // 아래 3줄(소수점 자리)에 잉크
                for (int y = TEXT_ROWS - DOT_ROWS; y < bits.m_height && !hasLowInk; ++y)
                    for (int cx = start; cx < x; ++cx) if (bits.At(cx, y)) { hasLowInk = true; break; }
                if (bits.Ink(start, x) >= MIN_RUN_INK || hasLowInk) runs.push_back({ start, x });  // 한 점은 소수점 자리일 때만
            }
            if (runs.empty()) return std::nullopt;                                                 // 글자 없음

            // 아이콘 가운데에 가장 가까운 덩어리에서 빈 칸 3 이하로 이어진 덩어리들
            const auto runCenter = [&runs](std::size_t index) { return (runs[index][0] + runs[index][1]) * HALF; };   // 덩어리 가운데
            std::size_t nearest = 0;                                                               // 가장 가까운 덩어리
            for (std::size_t index = 1; index < runs.size(); ++index)
                if (std::abs(runCenter(index) - center) < std::abs(runCenter(nearest) - center)) nearest = index;
            if (std::abs(runCenter(nearest) - center) > CENTER_MAX_DISTANCE) return std::nullopt;   // 아이콘 아래 글자 아님
            std::size_t low = nearest;                                                             // 왼쪽 끝
            std::size_t high = nearest;                                                            // 오른쪽 끝
            while (low > 0 && runs[low][0] - runs[low - 1][1] <= GROUP_MAX_GAP) --low;
            while (high + 1 < runs.size() && runs[high + 1][0] - runs[high][1] <= GROUP_MAX_GAP) ++high;
            return std::vector<std::array<int, 2>>(runs.begin() + static_cast<std::ptrdiff_t>(low), runs.begin() + static_cast<std::ptrdiff_t>(high) + 1);
        }

        // 숫자 바닥선 아래 점 빼기 (소수점은 숫자 바닥선 위에 있어야 함, 숫자 바닥보다 아래 점은 글자 줄 아래 밝은 바닥 잡음, serka_1 디버프 "11초"가 "1.1초"로 읽힘)
        [[nodiscard]] std::vector<GlyphPart> DropLowDots(std::vector<GlyphPart>& parts, std::span<const int> partTops)   // 잡음 점 빼기 (parts의 글자는 옮겨 감)
        {
            int digitBottom = -1;                                                                  // 숫자 가장 아래 줄 (없으면 -1)
            for (std::size_t index = 0; index < parts.size(); ++index)                             // 숫자마다
                if (parts[index].m_kind == GlyphKind::GLYPH_DIGIT) digitBottom = std::max(digitBottom, partTops[index] + parts[index].m_shape.m_height - 1);
            std::vector<GlyphPart> kept;                                                           // 잡음 점을 뺀 결과
            kept.reserve(parts.size() + 1);                                                        // 단위 글자 자리까지
            for (std::size_t index = 0; index < parts.size(); ++index)                             // 글자마다
                if (parts[index].m_kind != GlyphKind::GLYPH_DOT || partTops[index] <= digitBottom) kept.push_back(std::move(parts[index]));   // 바닥선 위 소수점 · 숫자만
            return kept;                                                                           // 남은 글자
        }

        // 글자 줄 → 숫자 · 소수점 · 단위 글자 (못 나누면 nullopt)
        [[nodiscard]] std::optional<std::vector<GlyphPart>> SplitText(const BitImage& bits, int center)
        {
            auto runs = FindTextRuns(bits, center);                                                // 아이콘 아래 글자 덩어리
            if (!runs) return std::nullopt;                                                        // 글자 없음
            std::vector<std::array<int, 2>>& group = *runs;                                        // 이어진 덩어리들

            // 단위 글자 (맨 오른쪽, 숫자와 붙었으면 오른쪽 10칸 근처에서 자름)
            const auto last = group.back();                                                        // 맨 오른쪽 덩어리
            const int lastWidth = last[1] - last[0];
            if (lastWidth < UNIT_MIN_WIDTH) return std::nullopt;                                   // 단위 글자 없음
            if (lastWidth > UNIT_MAX_WIDTH)
            {
                const int cut = FindCutColumn(bits, last[1] - UNIT_MAX_WIDTH - 1, last[1] - UNIT_MIN_WIDTH, last[1] - UNIT_MAX_WIDTH);   // 자를 열
                group.back() = { last[0], cut };                                                   // 숫자 쪽
                group.push_back({ cut + (bits.ColumnInk(cut) > 0 ? 0 : 1), last[1] });           // 단위 쪽
            }
            const auto unit = group.back();                                                        // 단위 글자 범위
            group.pop_back();

            // 숫자 · 소수점 (붙은 숫자는 가운데 근처 잉크가 가장 적은 열에서 자름)
            std::vector<GlyphPart> parts;                                                          // 결과
            std::vector<int> partTops;                                                             // 글자마다 위쪽 줄 (parts와 같은 순서, 소수점이 숫자 바닥선에 있는지 볼 때)
            std::deque<std::array<int, 2>> queue(group.begin(), group.end());                      // 처리할 범위
            while (!queue.empty())
            {
                const auto [left, right] = queue.front();                                          // 범위
                queue.pop_front();
                if (right - left > DIGIT_MAX_WIDTH)                                                // 숫자 두 개가 붙음
                {
                    const int cut = FindCutColumn(bits, left + DIGIT_SPLIT_MARGIN, right - DIGIT_SPLIT_MARGIN, (left + right) / 2);
                    if (bits.Ink(left, cut) >= DIGIT_MIN_INK && bits.Ink(cut, right) >= DIGIT_MIN_INK)   // 양쪽 다 글자일 때만
                    {
                        queue.push_front({ cut + 1, right });                                      // 오른쪽 숫자 (자른 열은 두 숫자를 잇는 다리라 뺌: 넣으면 "34"가 3 · 1 · 4로 또 잘림, serka_2)
                        queue.push_front({ left, cut });
                        continue;
                    }
                }
                if (right <= left || bits.Ink(left, right) == 0) continue;                         // 빈 범위
                auto [shape, top] = TrimColumns(bits, left, right);                                // 모양
                if (right - left <= DOT_MAX_WIDTH && top >= TEXT_ROWS - DOT_ROWS)                  // 소수점 크기
                {
                    if (!parts.empty())                                                            // 숫자 뒤에만 (맨 앞 점은 잡음)
                    {
                        parts.push_back({ GlyphKind::GLYPH_DOT, std::move(shape) });              // 소수점
                        partTops.push_back(top);                                                   // 위쪽 줄
                    }
                }
                else if (bits.Ink(left, right) >= DIGIT_MIN_INK)                                   // 숫자 (적으면 잡음)
                {
                    parts.push_back({ GlyphKind::GLYPH_DIGIT, std::move(shape) });                // 숫자
                    partTops.push_back(top);                                                       // 위쪽 줄
                }
            }

            std::vector<GlyphPart> kept = DropLowDots(parts, partTops);                            // 숫자 바닥선 아래 점은 잡음 → 뺌
            auto [unitShape, unitTop] = TrimColumns(bits, unit[0], unit[1]);                       // 단위 모양
            kept.push_back({ GlyphKind::GLYPH_UNIT, std::move(unitShape) });
            return kept;
        }

        // 템플릿 글자 → 이진 모양
        [[nodiscard]] BitImage ToBits(const BuffGlyphTemplate& glyph)
        {
            BitImage shape{ glyph.m_width, glyph.m_height, std::vector<std::uint8_t>(glyph.m_bits.size(), 0) };
            for (std::size_t index = 0; index < glyph.m_bits.size(); ++index) shape.m_bits[index] = glyph.m_bits[index] == INK_MARK ? 1 : 0;
            return shape;
        }

        // 다이스 계수 (b를 0 ~ 2칸 밀어 보며 가장 높은 값)
        [[nodiscard]] double Dice(const BitImage& a, const BitImage& b) noexcept
        {
            const int canvasHeight = std::max(a.m_height, b.m_height) + DICE_SHIFT;                // 판 크기
            const int canvasWidth = std::max(a.m_width, b.m_width) + DICE_SHIFT;
            int inkA = 0;                                                                          // a 잉크
            for (std::uint8_t bit : a.m_bits) inkA += bit;
            int inkB = 0;                                                                          // b 잉크
            for (std::uint8_t bit : b.m_bits) inkB += bit;
            if (inkA + inkB == 0) return 0.0;                                                      // 빈 모양
            double best = 0.0;                                                                     // 결과
            for (int shiftY = 0; shiftY <= DICE_SHIFT; ++shiftY)
                for (int shiftX = 0; shiftX <= DICE_SHIFT; ++shiftX)
                {
                    if (shiftY + b.m_height > canvasHeight || shiftX + b.m_width > canvasWidth) continue;   // 판 밖
                    int overlap = 0;                                                               // 겹친 잉크
                    for (int y = 0; y < b.m_height; ++y)
                        for (int x = 0; x < b.m_width; ++x)
                        {
                            if (!b.At(x, y)) continue;
                            const int ax = shiftX + x - 1;                                         // a는 (1, 1)에 놓임
                            const int ay = shiftY + y - 1;
                            if (ax >= 0 && ay >= 0 && ax < a.m_width && ay < a.m_height && a.At(ax, ay)) ++overlap;
                        }
                    best = std::max(best, DICE_DOUBLE * overlap / (inkA + inkB));                  // 다이스
                }
            return best;
        }

        // 글자 하나 알아보기 (모르면 nullopt)
        [[nodiscard]] std::optional<char> Classify(const GlyphPart& part)
        {
            if (part.m_kind == GlyphKind::GLYPH_DOT) return DECIMAL_POINT;                         // 소수점
            static const std::vector<std::pair<char, BitImage>> glyphs = []                        // 템플릿 모양 (한 번만)
                {
                    std::vector<std::pair<char, BitImage>> list;
                    for (const BuffGlyphTemplate& glyph : GetBuffGlyphs()) list.emplace_back(glyph.m_symbol, ToBits(glyph));
                    return list;
                }();
            const bool isUnit = part.m_kind == GlyphKind::GLYPH_UNIT;                              // 단위 글자인지
            char bestSymbol = 0;                                                                   // 가장 닮은 글자
            double bestScore = 0.0;                                                                // 그 점수
            for (const auto& [symbol, shape] : glyphs)
            {
                if ((symbol == UNIT_SECONDS || symbol == UNIT_MINUTES) != isUnit) continue;        // 숫자 · 단위 따로
                const double score = Dice(part.m_shape, shape);                                    // 점수
                if (score > bestScore) { bestScore = score; bestSymbol = symbol; }
            }
            if (bestScore < GLYPH_MIN_SCORE) return std::nullopt;                                  // 모름
            return bestSymbol;
        }
        // ── 글자 칸 맞추기 ──────────────────────────────────────────────
        // 남은 시간 글자는 아이콘 가운데에 맞춰 늘 같은 칸에 그려짐 → 칸마다 밝기 모양(글자 + 그림자)을 견줌
        // 열 덩어리를 자르는 방법과 달리 옆 아이콘 글자 · 밝은 바닥이 붙어도 읽힘 (표 = 정답을 아는 샘플 글자의 밝기 중간값)
        constexpr int CELL_BASE_ICON{ 28 };              // 기준 아이콘 크기 (FindIcons 결과, 테두리 26 + 여유 2)
        constexpr int CELL_SCALE_SLACK{ 3 };             // 이만큼까지의 크기 차이는 테두리 찾기 오차로 봄 (넘으면 화면 배율)
        constexpr int CELL_HEIGHT{ 10 };                 // 칸 높이 (글자 8줄 + 위아래 그림자)
        constexpr int CELL_DIGIT_WIDTH{ 8 };             // 숫자 칸 너비 (숫자 6 + 양옆 그림자)
        constexpr int CELL_UNIT_WIDTH{ 11 };             // 단위 칸 너비
        constexpr int CELL_LEFT_MARGIN{ 9 };             // 칸 좌표 0 = 아이콘 왼쪽 - 9
        constexpr int CELL_TOP_OFFSET{ 1 };              // 칸 위 = 아이콘 아래 + 1
        constexpr int CELL_AREA_WIDTH{ 52 };             // 밝기를 떠 오는 너비
        constexpr int CELL_AREA_HEIGHT{ 20 };            // 밝기를 떠 오는 높이
        constexpr int CELL_AREA_LEFT{ 3 };               // 떠 온 그림에서 칸 좌표 0의 열
        constexpr int CELL_AREA_TOP{ 2 };                // 떠 온 그림에서 칸 위 줄
        constexpr double CELL_LEVEL_ZERO{ 128.0 };       // 표 값의 평균 밝기 (표 0 = 견주지 않는 자리)
        constexpr double CELL_UNIT_MIN_SCORE{ 0.50 };    // 단위 글자 점수 하한
        constexpr double CELL_MIN_SCORE{ 0.50 };         // 전체 점수 하한 (맞은 샘플 0.59 이상, 글자 없는 자리는 단위에서 걸러짐)
        constexpr double CELL_WORST_SCORE{ 0.40 };       // 가장 낮은 글자 점수 하한
        constexpr double CELL_MIN_MARGIN{ 0.10 };        // 다른 값으로 읽은 2등과의 점수 차 하한
        constexpr double CELL_CLOSE_SECONDS{ 1.0 };      // 2등과 이보다 가까운 시간이면 점수 차를 안 봄 (0.3초 · 0.8초)
        constexpr std::size_t CELL_DIGIT_COUNT{ 10 };    // 숫자 수

        // 글자 배치 하나 (숫자 칸 왼쪽 열들 · 단위 칸 왼쪽 열, 칸 좌표)
        struct CellLayout
        {
            int m_digitCount{};                // 숫자 수
            std::array<int, 2> m_digits{};     // 숫자 칸 왼쪽
            int m_unit{};                      // 단위 칸 왼쪽
            bool m_hasDecimal{};               // "0.3초"처럼 소수점이 있는지 (1초 미만만, 앞 숫자는 늘 0)
        };
        constexpr std::array<CellLayout, 3> CELL_LAYOUTS{ {   // 배치 목록
            { 1, { 16, 0 }, 22, false },       // "6초"
            { 2, { 13, 19 }, 25, false },      // "12초"
            { 2, { 11, 21 }, 26, true } } };   // "0.3초"

        constexpr std::array<std::uint8_t, 80> CELL_DIGIT_0{   // '0' 칸 밝기
            112, 100, 101,  99, 115,   0,   0,   0,   // 1줄
            118, 187, 213, 165, 115,   0, 108,  99,   // 2줄
            180, 130,  93, 179, 137, 109, 150, 196,   // 3줄
            175, 105,  75, 131, 162, 106,  91,  79,   // 4줄
            163, 102,   0, 109, 168, 108,  83,  87,   // 5줄
            161, 100,   0, 102, 170, 108, 127, 177,   // 6줄
            167, 101,  72, 120, 166, 107, 120, 106,   // 7줄
            186, 119,  72, 173, 142,  99,  90,  86,   // 8줄
            130, 197, 215, 183, 114, 135, 174, 192,   // 9줄
            106,  98,  96,  99, 106, 112, 133, 126,   // 10줄
        };
        constexpr std::array<std::uint8_t, 80> CELL_DIGIT_1{   // '1' 칸 밝기
            114, 110, 111, 111,   0,   0, 111, 106,   // 1줄
            106, 138, 202, 104,   0, 109, 130, 185,   // 2줄
            150, 208, 212,  92,   0, 109, 162, 106,   // 3줄
            113,  94, 211,  87,   0, 109, 118,  90,   // 4줄
              0, 100, 212,  88,   0,   0,   0,   0,   // 5줄
              0, 103, 210,  90,   0,   0,   0,   0,   // 6줄
              0, 105, 213,  94,   0,   0,   0,   0,   // 7줄
            118, 110, 215, 102,   0,   0, 113,  90,   // 8줄
            125, 122, 212, 112,   0,   0, 154, 198,   // 9줄
            131, 122, 117, 122,   0,   0, 128, 123,   // 10줄
        };
        constexpr std::array<std::uint8_t, 80> CELL_DIGIT_2{   // '2' 칸 밝기
            109, 108, 105, 104,   0,   0,   0, 106,   // 1줄
            161, 200, 205, 156, 104,   0, 142, 147,   // 2줄
            159,  99,  89, 197, 120,   0, 151, 187,   // 3줄
            101,   0,  81, 180, 133,   0, 103,  96,   // 4줄
              0,  93, 107, 197, 105,   0,   0,   0,   // 5줄
            100,  91, 196, 134,  99,   0,   0,   0,   // 6줄
             95, 183, 155,  90,   0,   0,   0, 120,   // 7줄
            174, 168,  79,  84,  99, 100, 102,  97,   // 8줄
            203, 204, 203, 203, 156, 128, 174, 191,   // 9줄
             99,  97,  97, 101, 110, 114, 123, 121,   // 10줄
        };
        constexpr std::array<std::uint8_t, 80> CELL_DIGIT_3{   // '3' 칸 밝기
            113, 107, 108, 109,   0,   0,   0, 108,   // 1줄
            171, 201, 202, 148, 108,   0, 120, 107,   // 2줄
            140,  91,  86, 195, 115,   0, 154, 191,   // 3줄
             99,  84,  80, 191, 111,   0,  95,  86,   // 4줄
            117, 167, 203, 153,  87,   0,  98,  94,   // 5줄
            114, 118, 139, 201, 105,   0, 133, 177,   // 6줄
            107,   0,  74, 147, 157,   0, 123, 102,   // 7줄
            127,  90,  80, 167, 147,  97,  89,  84,   // 8줄
            193, 208, 207, 183, 103, 136, 178, 188,   // 9줄
            115, 108, 104, 101, 108, 118, 121, 116,   // 10줄
        };
        constexpr std::array<std::uint8_t, 80> CELL_DIGIT_4{   // '4' 칸 밝기
              0,   0, 109, 106, 107,   0,   0,   0,   // 1줄
            109,  98, 130, 179, 107,   0, 105,  98,   // 2줄
            101,  98, 190, 204, 100,   0, 154, 194,   // 3줄
             91, 173, 154, 197,  98,   0,  98,  85,   // 4줄
            140, 165, 103, 188,  93,   0,  96,  91,   // 5줄
            189,  94,  90, 186,  94,  91, 134, 187,   // 6줄
            202, 198, 203, 204, 188, 103, 130, 115,   // 7줄
             93,  84, 103, 191,  96,  88,  88,  84,   // 8줄
            110,   0, 116, 194, 104, 145, 180, 183,   // 9줄
            121,   0, 110, 105, 103, 116, 120, 118,   // 10줄
        };
        constexpr std::array<std::uint8_t, 80> CELL_DIGIT_5{   // '5' 칸 밝기
            110, 101, 103, 114, 128,   0,   0, 117,   // 1줄
            165, 196, 200, 202, 139,   0, 114, 102,   // 2줄
            178, 118,  81,  88, 105,   0, 157, 195,   // 3줄
            186, 112,  76,  90,   0,   0, 100,  76,   // 4줄
            188, 203, 194, 138, 100,   0,  96,  83,   // 5줄
             96,  75,  92, 193, 133,   0, 131, 183,   // 6줄
             99,   0,  73, 140, 157,   0, 125, 107,   // 7줄
            119,  89,  80, 168, 140,  95,  84,  78,   // 8줄
            190, 205, 205, 175, 100, 141, 177, 182,   // 9줄
            118, 109, 102, 104, 105, 118, 122, 122,   // 10줄
        };
        constexpr std::array<std::uint8_t, 80> CELL_DIGIT_6{   // '6' 칸 밝기
              0, 105, 104, 103, 116,   0,   0,   0,   // 1줄
            101, 111, 169, 177, 111,   0, 104,  97,   // 2줄
            111, 196, 146, 102, 103,   0, 158, 199,   // 3줄
            184, 126,  84,  86,  98,   0,  99,  83,   // 4줄
            196, 198, 201, 181, 103,   0,  94,  87,   // 5줄
            188,  92,  74, 164, 159, 101, 136, 188,   // 6줄
            169,  82,  79, 119, 177,  93, 127, 109,   // 7줄
            197, 100,  82, 154, 161,  93,  87,  77,   // 8줄
            141, 200, 202, 194, 107, 146, 180, 183,   // 9줄
            107,  99, 101,  96,  96, 116, 121, 117,   // 10줄
        };
        constexpr std::array<std::uint8_t, 80> CELL_DIGIT_7{   // '7' 칸 밝기
            106, 103, 102, 102, 109,   0,   0, 106,   // 1줄
            201, 212, 213, 213, 160,   0, 103,  96,   // 2줄
            101,  84,  77, 185, 134,   0, 158, 208,   // 3줄
            104,  95, 104, 198, 103,   0,  93,  57,   // 4줄
            109,  93, 167, 154, 104,   0,  92,  73,   // 5줄
            114, 102, 199, 112,   0,   0, 140, 197,   // 6줄
            107, 152, 178, 108,   0,   0, 133, 112,   // 7줄
            107, 196, 138, 109,   0, 106,  93,  82,   // 8줄
            141, 201, 125,   0,   0, 155, 187, 189,   // 9줄
            132, 127, 130,   0,   0, 129, 126, 121,   // 10줄
        };
        constexpr std::array<std::uint8_t, 80> CELL_DIGIT_8{   // '8' 칸 밝기
            114, 105, 103, 105, 118,   0,   0,   0,   // 1줄
            143, 187, 193, 165, 110,   0, 108,  98,   // 2줄
            187,  90,  65, 166, 137,   0, 152, 190,   // 3줄
            185,  87,  51, 162, 132,   0,  93,  79,   // 4줄
            133, 192, 195, 175,  89,   0,  89,  82,   // 5줄
            184, 135, 106, 186, 127,  95, 130, 181,   // 6줄
            150,  73,  59, 102, 181,  99, 126, 109,   // 7줄
            168,  82,  72, 127, 172,  98,  85,  77,   // 8줄
            171, 196, 189, 192, 113, 141, 175, 178,   // 9줄
            104, 105, 109, 105, 107, 120, 126, 120,   // 10줄
        };
        constexpr std::array<std::uint8_t, 80> CELL_DIGIT_9{   // '9' 칸 밝기
            104, 111, 104, 111,   0,   0,   0,   0,   // 1줄
            145, 191, 202, 153, 106,   0, 113,  98,   // 2줄
            186,  94,  71, 181, 130,   0, 152, 195,   // 3줄
            148,  72,  48, 112, 153,  99,  87,  70,   // 4줄
            175,  73,  41, 118, 164,  97,  88,  82,   // 5줄
            161, 196, 189, 201, 153,  98, 130, 181,   // 6줄
             92,  78,  66, 179, 114,   0, 126, 108,   // 7줄
            105,  99, 170, 154,  95, 101,  89,  77,   // 8줄
            157, 195, 149, 107,   0, 148, 180, 185,   // 9줄
            147, 131, 124,   0,   0, 137, 131, 116,   // 10줄
        };
        constexpr std::array<std::uint8_t, 110> CELL_UNIT_SECONDS{   // '초' 칸 밝기
              0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   // 1줄
            105,  96,  82, 152, 152,  94,  92, 104, 117,   0,   0,   // 2줄
            153, 200, 210, 208, 209, 208, 210, 161, 126,   0,   0,   // 3줄
             92,  76,  61, 149, 168,  87,  72,  91, 110,   0,   0,   // 4줄
             91,  82, 144, 177, 196, 157,  93,  90,   0,   0,   0,   // 5줄
            132, 189, 172,  85,  66, 152, 198, 152,   0,   0,   0,   // 6줄
            126, 111,  72, 129,   0,  79,  99, 124,   0,   0,   0,   // 7줄
             87,  77,  67, 144, 145,  85,  77,  88, 102,   0, 128,   // 8줄
            180, 186, 187, 200, 204, 192, 188, 188, 154,   0, 131,   // 9줄
            122, 117, 112, 109, 109, 112, 116, 123, 123,   0, 129,   // 10줄
        };
        constexpr std::array<std::uint8_t, 110> CELL_UNIT_MINUTES{   // '분' 칸 밝기
            108, 113, 101,  96,  96,  96, 116, 110,   0,   0,   0,   // 1줄
            139, 160, 103,  79,  80,  81, 172, 132,   0,   0,   0,   // 2줄
            132, 192, 202, 206, 204, 205, 209, 126,   0,   0,   0,   // 3줄
            130, 150,  80,  53,  53,  56, 163, 123,   0,   0,   0,   // 4줄
            117, 181, 203, 201, 202, 201, 204, 120,   0,   0,   0,   // 5줄
            116, 109, 103, 101, 102, 103, 112, 124, 114,   0,   0,   // 6줄
              0,   0, 151, 189, 195, 166, 161, 166, 137,   0,   0,   // 7줄
              0,   0,  66, 127, 146,  85,  76,  84,  96,   0,   0,   // 8줄
            141, 155,  84,  80,  83,  77,  76,  88,   0,   0,   0,   // 9줄
            143, 195, 186, 179, 179, 180, 184, 155,   0,   0,   0,   // 10줄
        };
        constexpr std::array<std::span<const std::uint8_t>, CELL_DIGIT_COUNT> CELL_DIGITS{   // 숫자 칸 (0 ~ 9)
            CELL_DIGIT_0, CELL_DIGIT_1, CELL_DIGIT_2, CELL_DIGIT_3, CELL_DIGIT_4, CELL_DIGIT_5, CELL_DIGIT_6, CELL_DIGIT_7, CELL_DIGIT_8, CELL_DIGIT_9 };   // 순서 = 숫자

        using CellArea = std::array<double, static_cast<std::size_t>(CELL_AREA_WIDTH) * CELL_AREA_HEIGHT>;   // 떠 온 밝기

        // 아이콘 아래 밝기 떠 오기 (화면 배율이 다르면 기준 크기로 맞춤)
        [[nodiscard]] CellArea MakeCellArea(const FrameImage& frame, const PixelRect& icon, double scale)
        {
            CellArea area{};                                                                       // 결과
            const auto lumaAt = [&frame](int x, int y)                                             // 한 픽셀 밝기
                {
                    const Rgb pixel = PixelAt(frame, x, y);                                        // 픽셀
                    return (pixel.m_red + pixel.m_green + pixel.m_blue) / static_cast<double>(RGB_CHANNELS);   // 평균
                };
            for (int y = 0; y < CELL_AREA_HEIGHT; ++y)                                             // 줄마다
                for (int x = 0; x < CELL_AREA_WIDTH; ++x)                                          // 열마다
                {
                    const double sourceX = icon.m_x + (x - CELL_LEFT_MARGIN - CELL_AREA_LEFT + HALF) * scale - HALF;   // 원래 열
                    const double sourceY = icon.GetBottom() + (y + CELL_TOP_OFFSET - CELL_AREA_TOP + HALF) * scale - HALF;   // 원래 줄
                    const int left = static_cast<int>(std::floor(sourceX));                        // 왼쪽 픽셀
                    const int top = static_cast<int>(std::floor(sourceY));                         // 위쪽 픽셀
                    const double ratioX = sourceX - left;                                          // 오른쪽 비중 (배율 1이면 0)
                    const double ratioY = sourceY - top;                                           // 아래쪽 비중
                    area[static_cast<std::size_t>(y) * CELL_AREA_WIDTH + x] =   // 원본의 소수 위치 밝기
                        (lumaAt(left, top) * (1.0 - ratioX) + lumaAt(left + 1, top) * ratioX) * (1.0 - ratioY)   // 위쪽 두 픽셀
                        + (lumaAt(left, top + 1) * (1.0 - ratioX) + lumaAt(left + 1, top + 1) * ratioX) * ratioY;   // 네 픽셀 섞기
                }
            return area;                                                                           // 밝기
        }

        // 칸 하나와 글자 표의 정규화 상관계수 (표 0인 자리는 뺌, 칸이 그림 밖이면 -1)
        [[nodiscard]] double MatchCell(const CellArea& area, int left, int top, std::span<const std::uint8_t> glyph, int width) noexcept
        {
            if (left < 0 || top < 0 || left + width > CELL_AREA_WIDTH || top + CELL_HEIGHT > CELL_AREA_HEIGHT) return -1.0;   // 그림 밖
            double count = 0.0;                                                                    // 견준 자리 수
            double sumGlyph = 0.0;                                                                 // 표 합
            double sumLuma = 0.0;                                                                  // 밝기 합
            double sumGlyphSquare = 0.0;                                                           // 표 제곱 합
            double sumLumaSquare = 0.0;                                                            // 밝기 제곱 합
            double sumCross = 0.0;                                                                 // 곱 합
            for (int y = 0; y < CELL_HEIGHT; ++y)                                                  // 줄마다
                for (int x = 0; x < width; ++x)                                                    // 열마다
                {
                    const std::uint8_t level = glyph[static_cast<std::size_t>(y) * width + x];     // 표 값
                    if (level == 0) continue;                                                      // 견주지 않는 자리
                    const double value = level - CELL_LEVEL_ZERO;                                  // 평균을 뺀 표 값
                    const double luma = area[static_cast<std::size_t>(top + y) * CELL_AREA_WIDTH + left + x];   // 화면 밝기
                    count += 1.0;                                                                  // 자리 수
                    sumGlyph += value;                                                             // 표 합
                    sumLuma += luma;                                                               // 밝기 합
                    sumGlyphSquare += value * value;                                               // 표 제곱 합
                    sumLumaSquare += luma * luma;                                                  // 밝기 제곱 합
                    sumCross += value * luma;                                                      // 곱 합
                }
            if (count == 0.0) return -1.0;                                                         // 빈 표
            const double cross = sumCross - sumGlyph * sumLuma / count;                            // 공분산
            const double glyphEnergy = sumGlyphSquare - sumGlyph * sumGlyph / count;               // 표 분산
            const double lumaEnergy = std::max(0.0, sumLumaSquare - sumLuma * sumLuma / count);    // 밝기 분산 (계산 오차로 음수가 되지 않게)
            return cross / std::sqrt(glyphEnergy * lumaEnergy + TINY);                             // 점수
        }

        // 아이콘 아래 글자를 정해진 칸에서 읽기 ("18s" · "0.3s" · "5m", 확실하지 않으면 nullopt)
        [[nodiscard]] std::optional<std::string> ReadCells(const FrameImage& frame, const PixelRect& icon)
        {
            const bool isScaled = std::abs(icon.m_height - CELL_BASE_ICON) > CELL_SCALE_SLACK;     // 화면 배율이 다름
            const double scale = isScaled ? icon.m_height / static_cast<double>(CELL_BASE_ICON) : 1.0;   // 배율
            const int shrink = isScaled ? 0 : CELL_BASE_ICON - icon.m_height;                      // 테두리를 안쪽 줄로 찾아 작아진 만큼
            const int shiftX = -static_cast<int>(std::floor((shrink + 1) * HALF));                 // 그만큼 글자 칸이 왼쪽
            const CellArea area = MakeCellArea(frame, icon, scale);                                // 밝기
            struct Candidate { double m_score{}; double m_worst{}; std::string m_text; };          // 읽은 후보 (점수 · 가장 낮은 글자 점수 · 글자)
            std::vector<Candidate> candidates;                                                     // 후보들
            for (const CellLayout& layout : CELL_LAYOUTS)                                          // 배치마다
                for (int dx = shiftX - 1; dx <= shiftX + 1; ++dx)                                  // 좌우 한 칸 오차
                    for (int dy = std::min(0, shrink) - 1; dy <= std::max(0, shrink) + 1; ++dy)    // 위아래 오차
                    {
                        const int top = CELL_AREA_TOP + dy;                                        // 칸 위
                        const int unitLeft = CELL_AREA_LEFT + layout.m_unit + dx;                  // 단위 칸 왼쪽
                        const double secondsScore = MatchCell(area, unitLeft, top, CELL_UNIT_SECONDS, CELL_UNIT_WIDTH);   // "초"
                        const double minutesScore = layout.m_hasDecimal ? -1.0 : MatchCell(area, unitLeft, top, CELL_UNIT_MINUTES, CELL_UNIT_WIDTH);   // "분" (소수 분은 없음)
                        const double unitScore = std::max(secondsScore, minutesScore);             // 단위 점수
                        if (unitScore < CELL_UNIT_MIN_SCORE) continue;                             // 단위 글자 없음
                        Candidate candidate{ unitScore, unitScore, {} };                           // 후보 (점수는 합부터)
                        for (int index = 0; index < layout.m_digitCount; ++index)                  // 숫자 칸마다
                        {
                            const bool isLeadingZero = layout.m_hasDecimal && index == 0;          // 소수점 앞은 늘 0
                            const std::size_t digitEnd = isLeadingZero ? 1 : CELL_DIGIT_COUNT;     // 견줄 숫자 끝
                            double bestScore = -1.0;                                               // 가장 닮은 점수
                            std::size_t bestDigit = 0;                                             // 가장 닮은 숫자
                            for (std::size_t digit = 0; digit < digitEnd; ++digit)                 // 숫자마다
                            {
                                const double score = MatchCell(area, CELL_AREA_LEFT + layout.m_digits[index] + dx, top, CELL_DIGITS[digit], CELL_DIGIT_WIDTH);   // 점수
                                if (score > bestScore) { bestScore = score; bestDigit = digit; }   // 더 닮음
                            }
                            candidate.m_score += bestScore;                                        // 점수 합
                            candidate.m_worst = std::min(candidate.m_worst, bestScore);            // 가장 낮은 점수
                            candidate.m_text += static_cast<char>('0' + bestDigit);                // 숫자
                            if (isLeadingZero) candidate.m_text += DECIMAL_POINT;                  // 소수점
                        }
                        candidate.m_text += secondsScore >= minutesScore ? UNIT_SECONDS : UNIT_MINUTES;   // 단위
                        candidate.m_score = (candidate.m_score / (layout.m_digitCount + 1) + candidate.m_worst) * HALF;   // 평균과 최저의 가운데
                        candidates.push_back(std::move(candidate));                                // 추가
                    }
            if (candidates.empty()) return std::nullopt;                                           // 글자 없음
            const Candidate& best = *std::ranges::max_element(candidates, {}, &Candidate::m_score);   // 1등
            if (best.m_score < CELL_MIN_SCORE || best.m_worst < CELL_WORST_SCORE) return std::nullopt;   // 확실하지 않음
            const double bestSeconds = BuffDetector::ParseSeconds(best.m_text).value_or(0.0);      // 1등 시간
            const bool isAmbiguous = std::ranges::any_of(candidates, [&](const Candidate& other)   // 점수가 비슷한데 시간이 다른 후보가 있는지
                { return other.m_text != best.m_text && best.m_score - other.m_score < CELL_MIN_MARGIN   // 글자는 다른데 점수 차이가 작음
                    && std::abs(BuffDetector::ParseSeconds(other.m_text).value_or(0.0) - bestSeconds) >= CELL_CLOSE_SECONDS; });   // 비슷한 점수 + 다른 시간
            if (isAmbiguous) return std::nullopt;                                                  // 헷갈림
            return best.m_text;                                                                    // "18s"
        }
    }

    std::optional<std::string> BuffDetector::ReadText(const FrameImage& frame, const PixelRect& icon, bool isDebuff)
    {
        if (auto cells = ReadCells(frame, icon)) return cells;                                     // 정해진 칸에서 읽기 (밝은 바닥 · 옆 글자에도 읽힘)
        const auto [mask, center] = MakeTextMask(frame, icon, isDebuff);                                     // 글자 지도
        if (mask.m_width == 0) return std::nullopt;                                                // 빈 줄
        const auto parts = SplitText(mask, center);                                                // 글자 나누기
        if (!parts) return std::nullopt;                                                           // 못 나눔
        std::string text;                                                                          // 결과
        for (const GlyphPart& part : *parts)
        {
            const auto symbol = Classify(part);                                                    // 글자
            if (!symbol) return std::nullopt;                                                      // 모르는 글자 (6 · 9 등)
            text += *symbol;
        }
        return text;                                                                               // "18s"
    }

    std::optional<double> BuffDetector::ParseSeconds(std::string_view text) noexcept
    {
        if (text.size() < 2) return std::nullopt;                                                  // 숫자 + 단위가 없음
        const char unit = text.back();                                                             // 단위
        if (unit != UNIT_SECONDS && unit != UNIT_MINUTES) return std::nullopt;                     // 단위 아님
        const std::string_view number = text.substr(0, text.size() - 1);                           // 숫자 부분
        if (number.front() == DECIMAL_POINT || number.back() == DECIMAL_POINT || std::ranges::count(number, DECIMAL_POINT) > 1) return std::nullopt;   // 소수점 위치 틀림
        double value = 0.0;                                                                        // 값
        const auto [end, error] = std::from_chars(number.data(), number.data() + number.size(), value);   // 숫자 읽기
        if (error != std::errc{} || end != number.data() + number.size()) return std::nullopt;     // 숫자 아님
        return unit == UNIT_MINUTES ? value * SECONDS_PER_MINUTE : value;                          // 초
    }
}
