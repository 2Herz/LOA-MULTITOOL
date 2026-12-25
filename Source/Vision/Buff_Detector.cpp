module LostArkMultiTool.Vision.BuffDetector;  // 버프 타이머 인식기 모듈 구현

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Vision.BuffTemplates;  // 버프 종류 · 템플릿 가져오기
import LostArkMultiTool.Vision.FrameImage;  // 캡처 프레임 가져오기

namespace LostArkMultiTool::Vision  // 화면 인식 네임스페이스 시작
{
    namespace  // 이 파일 전용 상수 · 도우미 (tools/Make-BuffTemplates.py와 같은 기준)
    {
        constexpr double DEBUFF_LEFT_RATIO{ 0.35 };      // 디버프 줄 영역 왼쪽 (프레임 가로 비율)
        constexpr double DEBUFF_TOP_RATIO{ 0.14 };       // 위쪽 (세로 비율)
        constexpr double DEBUFF_RIGHT_RATIO{ 0.65 };     // 오른쪽
        constexpr double DEBUFF_BOTTOM_RATIO{ 0.32 };    // 아래쪽
        constexpr double BUFF_LEFT_RATIO{ 0.25 };        // 내 버프 줄 영역 왼쪽
        constexpr double BUFF_TOP_RATIO{ 0.76 };         // 위쪽
        constexpr double BUFF_RIGHT_RATIO{ 0.75 };       // 오른쪽
        constexpr double BUFF_BOTTOM_RATIO{ 0.885 };     // 아래쪽 (스킬 바 아이콘은 빼려고)
        // 2부 버프 2줄 영역 (buff_layout_2bu.webp: 두 줄 모두 화면 가운데에서 왼쪽, 오른쪽 끝이 줄마다 같고 왼쪽으로 늘어남)
        // UI는 세로 크기에 맞춰 가운데 기준으로 놓이니까 가로는 "가운데 - 높이 × 비율"로 잡음 (21:9 등 넓은 화면에서도 같은 자리)
        constexpr double PART2_LEFT_HEIGHT_RATIO{ 0.45 };    // 왼쪽 = 가운데 - 높이 × 0.45 (1080p 약 486px, 1부 8칸 줄 왼쪽 끝 631도 들어감)
        constexpr double PART2_RIGHT_HEIGHT_RATIO{ 0.05 };   // 오른쪽 = 가운데 - 높이 × 0.05 (샘플 오른쪽 끝 약 가운데 - 88px, 여유 포함)
        constexpr double PART2_TOP_RATIO{ 0.76 };            // 위쪽 (윗줄 아이콘 위 = 0.80, 0.74로 넓히면 수련장 밝은 바닥 오탐이 늘어 1부와 같게 둠)
        constexpr double PART2_BOTTOM_RATIO{ 0.885 };        // 아래쪽 (아랫줄 아이콘 아래 = 0.876, 체력바 · 스킬 바는 뺌)
        constexpr double ROW_SAME_RATIO{ 0.5 };              // 가운데 높이 차가 아이콘 높이 × 0.5 안이면 같은 줄
        constexpr double ROW_PITCH_MIN_RATIO{ 1.6 };         // 윗줄 · 아랫줄 간격 하한 (아이콘 높이 배수, 샘플 59px / 27px ≈ 2.2)
        constexpr double ROW_PITCH_MAX_RATIO{ 3.0 };         // 간격 상한 (남은 시간 · 중첩 글자 줄 포함)
        constexpr double ROW_SPLIT_RATIO{ 0.835 };           // 한 줄만 보일 때: 아이콘 가운데가 프레임 높이 × 0.835 아래면 아랫줄 (샘플 윗줄 0.81 · 아랫줄 0.865)
        constexpr double MIN_RUN_RATIO{ 0.018 };         // 테두리 한 줄 길이 하한 (프레임 세로 비율, 1080p 약 20px)
        constexpr double MAX_RUN_RATIO{ 0.034 };         // 상한 (약 37px)
        constexpr int AREA_PADDING{ 2 };                 // 테두리 색을 보는 범위 여유 (영역 밖 왼쪽 · 오른쪽 · 위)
        constexpr int AREA_BOTTOM_PADDING{ 60 };         // 아래로 더 보는 범위 (아이콘이 영역 아래로 이어질 때)
        constexpr double SIDE_COVER_RATIO{ 0.75 };       // 양옆 세로 테두리가 이만큼 이어져야 아이콘
        constexpr int SIDE_SEARCH{ 2 };                  // 세로 테두리를 찾는 좌우 폭
        constexpr int EDGE_ROW_SKIP{ 2 };                // 모서리 줄은 빼고 셈 (둥근 모서리)
        constexpr double DUPLICATE_RATIO{ 0.6 };         // 이만큼 가까우면 같은 아이콘
        constexpr int RED_MIN{ 110 };                    // 빨간 테두리: R 하한
        constexpr int RED_OVER_GREEN{ 55 };              // R - G 하한
        constexpr int RED_OVER_BLUE{ 50 };               // R - B 하한
        constexpr int GREEN_MIN{ 120 };                  // 초록 테두리: G 하한
        constexpr int GREEN_OVER_RED{ 22 };              // G - R 하한 (옅은 테두리 24 안팎, support_fixed4_active 17초 칸을 25에서는 놓침)
        constexpr int GREEN_OVER_BLUE{ 40 };             // G - B 하한
        constexpr int GOLD_RED_MIN{ 140 };               // 금색 테두리: R 하한
        constexpr int GOLD_GREEN_MIN{ 60 };              // G 하한
        constexpr int GOLD_BLUE_MAX{ 80 };               // B 상한
        constexpr int GOLD_RED_OVER_BLUE{ 90 };          // R - B 하한
        constexpr int GOLD_GREEN_SLACK{ 10 };            // G가 R보다 이만큼까지는 커도 됨 (노란 윗변)
        constexpr int CREAM_MIN_LUMA{ 135 };             // 서폿 크림 테두리: 밝기 하한 (아래로 갈수록 어두운 금색이 됨)
        constexpr int CREAM_MIN_CHANNEL{ 90 };           // 가장 어두운 채널 하한
        constexpr int CREAM_MAX_RED_OVER_BLUE{ 110 };    // R - B 상한
        constexpr int CREAM_GREEN_SLACK{ 10 };           // G가 R보다 이만큼까지는 커도 됨
        constexpr int CREAM_DARK_LUMA{ 100 };            // 테두리 옆 짙은 선: 밝기 상한 (밝은 바닥과 구별)
        constexpr int CREAM_DARK_DISTANCE{ 2 };          // 짙은 선을 찾는 거리 (상하좌우 1 ~ 2칸)
        constexpr int RUN_MAX_GAP{ 6 };                  // 테두리 줄이 글자 · 빛에 가려 이만큼 끊겨도 이어 봄
        constexpr int NORM_SIZE{ 16 };                   // 종류 비교 크기
        constexpr int MIN_INSET{ 2 };                    // 테두리 빼는 폭 하한
        constexpr int INSET_DIVISOR{ 8 };                // 테두리 빼는 폭 = 아이콘 크기 / 8
        constexpr int RGB_CHANNELS{ 3 };                 // 템플릿 채널 수
        constexpr int CHANNEL_BLUE{ 0 };                 // BGRA 파랑
        constexpr int CHANNEL_GREEN{ 1 };                // BGRA 초록
        constexpr int CHANNEL_RED{ 2 };                  // BGRA 빨강
        constexpr double TINY{ 1e-6 };                   // 0으로 나누기 방지
        constexpr double BASE_ICON_SIZE{ 26.0 };         // 기준 아이콘 크기 (1080p, 글자 템플릿 크기 기준)
        constexpr double TEXT_BOTTOM_OFFSET{ 14.0 };     // 글자 줄 아래 = 아이콘 아래 + 14 (기준 크기)
        constexpr double TEXT_SIDE_MARGIN{ 8.0 };        // 글자 줄 좌우 여유 (기준 크기)
        constexpr double SCALE_TOLERANCE{ 0.08 };        // 기준 크기와 이만큼 다르면 글자 줄을 기준 크기로 맞춤
        constexpr double HALF{ 0.5 };                    // 절반 (가장 가까운 픽셀)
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
        // 2부 서포터 고정 4칸 (support_fixed4_*.webp: 26px 칸 · 간격 29px, 은백색 두 줄 테두리 · 깎인 모서리 · 바깥 짙은 선)
        constexpr double FIXED_MIN_SIZE_RATIO{ 0.021 };  // 칸 크기 하한 (프레임 세로 비율, 1080p 26px)
        constexpr double FIXED_MAX_SIZE_RATIO{ 0.034 };  // 칸 크기 상한
        constexpr int FIXED_CORNER_NUMERATOR{ 5 };       // 깎인 모서리로 빼는 길이 = 칸 크기 × 5 / 26
        constexpr int FIXED_CORNER_DENOMINATOR{ 26 };    // 위 비율의 분모 (기준 칸 크기)
        constexpr double FIXED_COVER_RATIO{ 0.85 };      // 네 변이 모두 이만큼 은백색이어야 함 (샘플 8칸 0.94 이상)
        constexpr int SILVER_MIN_LUMA{ 140 };            // 은백색 밝기 하한 (꺼진 회색 칸 테두리 160 ~ 189도 들어감)
        constexpr int SILVER_MAX_SPREAD{ 60 };           // 가장 밝은 채널 - 어두운 채널 상한 (무채색에 가까움)
        constexpr int SILVER_RED_OVER_BLUE{ 20 };        // R - B 상한 (크림 · 금색 테두리 거르기)
        constexpr int SILVER_OUTLINE_CONTRAST{ 50 };     // 바로 바깥 짙은 선과의 밝기 차 하한 (밝은 바닥 · 스킬 빛 거르기)
        constexpr double MIN_ICON_SATURATION{ 25.0 };    // 아이콘 평균 채도(최대 - 최소 채널) 하한 (꺼진 회색 칸 10, 켜진 칸 47 이상, 템플릿 36 이상)

        // 테두리 색 종류
        enum class FrameColor { FRAME_RED, FRAME_GREEN, FRAME_GOLD, FRAME_CREAM };

        // 픽셀 R · G · B
        struct Rgb { int m_red{}; int m_green{}; int m_blue{}; };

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

        // 프레임 픽셀 (범위 밖이면 검정)
        [[nodiscard]] Rgb PixelAt(const FrameImage& frame, int x, int y) noexcept
        {
            if (x < 0 || y < 0 || x >= frame.GetWidth() || y >= frame.GetHeight()) return {};      // 범위 밖
            const auto pixels = frame.GetPixels();                                                 // BGRA
            const std::size_t offset = (static_cast<std::size_t>(y) * frame.GetWidth() + x) * FrameImage::BYTES_PER_PIXEL;   // 위치
            return Rgb{ pixels[offset + CHANNEL_RED], pixels[offset + CHANNEL_GREEN], pixels[offset + CHANNEL_BLUE] };
        }

        // 테두리 색인지
        [[nodiscard]] bool IsFrameColor(const Rgb& pixel, FrameColor color) noexcept
        {
            switch (color)
            {
            case FrameColor::FRAME_RED:                                                            // 보스 디버프
                return pixel.m_red >= RED_MIN && pixel.m_red - pixel.m_green >= RED_OVER_GREEN && pixel.m_red - pixel.m_blue >= RED_OVER_BLUE;
            case FrameColor::FRAME_GREEN:                                                          // 내 버프
                return pixel.m_green >= GREEN_MIN && pixel.m_green - pixel.m_red >= GREEN_OVER_RED && pixel.m_green - pixel.m_blue >= GREEN_OVER_BLUE;
            case FrameColor::FRAME_GOLD:                                                           // 서폿 버프
                return pixel.m_red >= GOLD_RED_MIN && pixel.m_green >= GOLD_GREEN_MIN && pixel.m_blue <= GOLD_BLUE_MAX
                    && pixel.m_red - pixel.m_blue >= GOLD_RED_OVER_BLUE && pixel.m_red + GOLD_GREEN_SLACK >= pixel.m_green;
            case FrameColor::FRAME_CREAM:                                                          // 서폿 크림 테두리 (밝은 쪽만, 짙은 선 확인은 지도에서)
                return (pixel.m_red + pixel.m_green + pixel.m_blue) / static_cast<double>(RGB_CHANNELS) >= CREAM_MIN_LUMA
                    && std::min({ pixel.m_red, pixel.m_green, pixel.m_blue }) >= CREAM_MIN_CHANNEL
                    && pixel.m_red - pixel.m_blue <= CREAM_MAX_RED_OVER_BLUE && pixel.m_red >= pixel.m_green - CREAM_GREEN_SLACK;
            }
            return false;                                                                          // 모름
        }

        // 영역 안 테두리 색 지도 (범위 밖은 false)
        class FrameMask
        {
        public:
            FrameMask(const FrameImage& frame, const PixelRect& region, FrameColor color)
                : m_region{ ClampRect(region, frame.GetWidth(), frame.GetHeight()) }               // 프레임 안으로
            {
                m_bits.assign(static_cast<std::size_t>(std::max(0, m_region.m_width)) * std::max(0, m_region.m_height), 0);
                for (int y = 0; y < m_region.m_height; ++y)
                    for (int x = 0; x < m_region.m_width; ++x)
                        m_bits[static_cast<std::size_t>(y) * m_region.m_width + x] = IsFrameColor(PixelAt(frame, m_region.m_x + x, m_region.m_y + y), color) ? 1 : 0;
                if (color != FrameColor::FRAME_CREAM) return;                                      // 크림 테두리만 짙은 선 확인
                std::vector<std::uint8_t> dark(m_bits.size(), 0);                                  // 짙은 픽셀
                for (int y = 0; y < m_region.m_height; ++y)
                    for (int x = 0; x < m_region.m_width; ++x)
                    {
                        const Rgb pixel = PixelAt(frame, m_region.m_x + x, m_region.m_y + y);      // 픽셀
                        dark[static_cast<std::size_t>(y) * m_region.m_width + x] = (pixel.m_red + pixel.m_green + pixel.m_blue) / static_cast<double>(RGB_CHANNELS) < CREAM_DARK_LUMA ? 1 : 0;
                    }
                const auto isDark = [&](int x, int y) { return x >= 0 && y >= 0 && x < m_region.m_width && y < m_region.m_height && dark[static_cast<std::size_t>(y) * m_region.m_width + x] != 0; };
                for (int y = 0; y < m_region.m_height; ++y)
                    for (int x = 0; x < m_region.m_width; ++x)
                    {
                        std::uint8_t& bit = m_bits[static_cast<std::size_t>(y) * m_region.m_width + x];   // 밝은 선
                        if (bit == 0) continue;
                        bool isNearDark = false;                                                   // 1 ~ 2칸 옆 짙은 선
                        for (int distance = 1; distance <= CREAM_DARK_DISTANCE && !isNearDark; ++distance)
                            isNearDark = isDark(x - distance, y) || isDark(x + distance, y) || isDark(x, y - distance) || isDark(x, y + distance);
                        if (!isNearDark) bit = 0;                                                  // 밝은 바닥 → 테두리 아님
                    }
            }

            [[nodiscard]] bool At(int x, int y) const noexcept                                     // 프레임 좌표
            {
                const int localX = x - m_region.m_x;                                               // 지도 안 위치
                const int localY = y - m_region.m_y;
                if (localX < 0 || localY < 0 || localX >= m_region.m_width || localY >= m_region.m_height) return false;   // 범위 밖
                return m_bits[static_cast<std::size_t>(localY) * m_region.m_width + localX] != 0;
            }

            [[nodiscard]] bool AnyInRow(int left, int right, int y) const noexcept                 // left ~ right(포함) 중 하나라도
            {
                for (int x = left; x <= right; ++x) if (At(x, y)) return true;
                return false;
            }

        private:
            PixelRect m_region;                    // 지도 범위 (프레임 좌표)
            std::vector<std::uint8_t> m_bits;      // 색 맞음 (0 · 1)
        };

        // 아이콘 안쪽 → 16x16 RGB (상자 평균)
        [[nodiscard]] std::array<int, NORM_SIZE * NORM_SIZE * RGB_CHANNELS> Normalize(const FrameImage& frame, const PixelRect& icon)
        {
            std::array<int, NORM_SIZE * NORM_SIZE * RGB_CHANNELS> values{};                        // 결과
            const int inset = std::max(MIN_INSET, icon.m_height / INSET_DIVISOR);                  // 테두리 폭
            const int left = icon.m_x + inset;                                                     // 안쪽 영역
            const int top = icon.m_y + inset;
            const int width = icon.m_width - inset * 2;
            const int height = icon.m_height - inset * 2;
            if (width <= 0 || height <= 0) return values;                                          // 너무 작음
            for (int outY = 0; outY < NORM_SIZE; ++outY)
            {
                const int y0 = outY * height / NORM_SIZE;                                          // 칸 위
                const int y1 = std::max(y0 + 1, (outY + 1) * height / NORM_SIZE);                 // 칸 아래
                for (int outX = 0; outX < NORM_SIZE; ++outX)
                {
                    const int x0 = outX * width / NORM_SIZE;                                       // 칸 왼쪽
                    const int x1 = std::max(x0 + 1, (outX + 1) * width / NORM_SIZE);              // 칸 오른쪽
                    std::array<int, RGB_CHANNELS> sum{};                                           // 채널 합
                    for (int y = y0; y < y1; ++y)
                        for (int x = x0; x < x1; ++x)
                        {
                            const Rgb pixel = PixelAt(frame, left + x, top + y);                   // 픽셀
                            sum[0] += pixel.m_red;
                            sum[1] += pixel.m_green;
                            sum[2] += pixel.m_blue;
                        }
                    const int count = (y1 - y0) * (x1 - x0);                                       // 픽셀 수
                    const std::size_t offset = (static_cast<std::size_t>(outY) * NORM_SIZE + outX) * RGB_CHANNELS;   // 결과 위치
                    for (int channel = 0; channel < RGB_CHANNELS; ++channel) values[offset + channel] = sum[channel] / count;   // 평균
                }
            }
            return values;
        }

        // 두 값 묶음의 정규화 상관계수 (-1 ~ 1)
        template <typename Left, typename Right>
        [[nodiscard]] double Correlate(const Left& left, const Right& right) noexcept
        {
            const std::size_t count = std::min(left.size(), right.size());                         // 값 수
            if (count == 0) return 0.0;                                                            // 비교할 값 없음
            double leftMean = 0.0;                                                                 // 평균
            double rightMean = 0.0;
            for (std::size_t index = 0; index < count; ++index) { leftMean += left[index]; rightMean += right[index]; }
            leftMean /= static_cast<double>(count);
            rightMean /= static_cast<double>(count);
            double cross = 0.0;                                                                    // 곱 합
            double leftEnergy = 0.0;                                                               // 분산 합
            double rightEnergy = 0.0;
            for (std::size_t index = 0; index < count; ++index)
            {
                const double a = left[index] - leftMean;                                           // 편차
                const double b = right[index] - rightMean;
                cross += a * b;
                leftEnergy += a * a;
                rightEnergy += b * b;
            }
            return cross / (std::sqrt(leftEnergy * rightEnergy) + TINY);                           // 점수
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

            // 밝기 · 가장 어두운 채널 (가장 가까운 픽셀로 기준 크기 맞춤)
            std::vector<float> luma(static_cast<std::size_t>(outWidth) * outHeight);
            std::vector<int> lowest(luma.size());
            std::vector<std::uint8_t> isTextColor(luma.size(), 0);                                // 글자 색 (버프 줄: 초록빛 흰색 · 서폿 노란색)
            std::vector<std::uint8_t> isDarkTextColor(luma.size(), 0);                            // 어두운 바탕용 글자 색 (밝기 · 파랗지 않음만)
            for (int y = 0; y < outHeight; ++y)
            {
                const int sourceY = isScaled ? std::min(height - 1, static_cast<int>((y + HALF) * height / outHeight)) : y;   // 원래 줄
                for (int x = 0; x < outWidth; ++x)
                {
                    const int sourceX = isScaled ? std::min(width - 1, static_cast<int>((x + HALF) * width / outWidth)) : x;  // 원래 열
                    const Rgb pixel = PixelAt(frame, left + sourceX, top + sourceY);               // 픽셀
                    const std::size_t index = static_cast<std::size_t>(y) * outWidth + x;
                    luma[index] = static_cast<float>(pixel.m_red + pixel.m_green + pixel.m_blue) / static_cast<float>(RGB_CHANNELS);   // 평균 밝기
                    lowest[index] = std::min({ pixel.m_red, pixel.m_green, pixel.m_blue });       // 가장 어두운 채널
                    if (isDebuff) isTextColor[index] = lowest[index] >= TEXT_MIN_CHANNEL ? 1 : 0;   // 디버프: 흰 · 분홍 글자
                    else
                    {
                        const bool isGreenish = pixel.m_green >= pixel.m_red - GREEN_TEXT_SLACK && lowest[index] >= TEXT_MIN_CHANNEL
                            && pixel.m_green * 2 - pixel.m_red - pixel.m_blue >= GREEN_TEXT_MIN_EXCESS;   // 초록빛 흰 글자 (흰 · 하늘색 빛 바닥은 G가 도드라지지 않아 빠짐)
                        const bool isYellow = pixel.m_red >= YELLOW_TEXT_RED_MIN && pixel.m_green >= YELLOW_TEXT_GREEN_MIN
                            && pixel.m_blue * YELLOW_BLUE_DENOMINATOR <= pixel.m_green * YELLOW_BLUE_NUMERATOR;   // 서폿 노란 글자 (B ≤ G × 0.7)
                        isTextColor[index] = isGreenish || isYellow ? 1 : 0;                      // 밝은 베이지 바닥(R > G)은 빠짐
                        isDarkTextColor[index] = lowest[index] >= DARK_BACKGROUND_MIN_CHANNEL
                            && pixel.m_blue - pixel.m_green <= DARK_TEXT_MAX_BLUE_EXCESS ? 1 : 0;   // 어두운 바탕: 연한 노란 글자까지 받되 파란 빛 잡음은 뺌
                    }
                }
            }

            // 버프 줄 바탕이 어두우면 밝기 · 그림자 + 파랗지 않음만 (서폿 연한 노란 글자), 밝으면 글자 색 기준 (밝은 베이지 · 흰 빛 바닥 거르기)
            if (!isDebuff)
            {
                std::vector<float> sorted = luma;                                                  // 중간값 구하기
                const auto middle = sorted.begin() + static_cast<std::ptrdiff_t>(sorted.size() / 2);
                std::ranges::nth_element(sorted, middle);
                if (*middle < DARK_BACKGROUND_LUMA) isTextColor = std::move(isDarkTextColor);      // 어두운 바탕 기준으로 바꿈
            }

            // 글자 픽셀: 밝음 + 글자 색 + 둘레에 그림자
            BitImage mask{ outWidth, outHeight, std::vector<std::uint8_t>(luma.size(), 0) };
            for (int y = 0; y < outHeight; ++y)
                for (int x = 0; x < outWidth; ++x)
                {
                    const std::size_t index = static_cast<std::size_t>(y) * outWidth + x;
                    const float value = luma[index];                                               // 밝기
                    if (value < TEXT_MIN_LUMA || isTextColor[index] == 0) continue;               // 어두움 · 글자 색 아님
                    float local = value;                                                           // 둘레 최솟값
                    for (int dy = -SHADOW_RADIUS; dy <= SHADOW_RADIUS; ++dy)
                        for (int dx = -SHADOW_RADIUS; dx <= SHADOW_RADIUS; ++dx)
                        {
                            const int nx = std::clamp(x + dx, 0, outWidth - 1);                    // 가장자리는 늘려 씀
                            const int ny = std::clamp(y + dy, 0, outHeight - 1);
                            local = std::min(local, luma[static_cast<std::size_t>(ny) * outWidth + nx]);
                        }
                    if (local < value - SHADOW_CONTRAST) mask.m_bits[index] = 1;                   // 그림자 있음 → 글자
                }

            // 글자가 가장 많은 8줄만 남김
            int bestCount = -1;                                                                    // 가장 많은 잉크
            int bestTop = 0;                                                                       // 그 위치
            for (int rowTop = 0; rowTop < std::max(1, outHeight - TEXT_ROWS + 1); ++rowTop)
            {
                int count = 0;
                for (int y = rowTop; y < std::min(outHeight, rowTop + TEXT_ROWS); ++y)
                    for (int x = 0; x < outWidth; ++x) count += mask.At(x, y) ? 1 : 0;
                if (count > bestCount) { bestCount = count; bestTop = rowTop; }
            }
            for (int y = 0; y < outHeight; ++y)
                if (y < bestTop || y >= bestTop + TEXT_ROWS)
                    for (int x = 0; x < outWidth; ++x) mask.m_bits[static_cast<std::size_t>(y) * outWidth + x] = 0;   // 창 밖 지움
            return { std::move(mask), center };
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

        // 글자 줄 → 숫자 · 소수점 · 단위 글자 (못 나누면 nullopt)
        [[nodiscard]] std::optional<std::vector<GlyphPart>> SplitText(const BitImage& bits, int center)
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
            std::vector<std::array<int, 2>> group(runs.begin() + static_cast<std::ptrdiff_t>(low), runs.begin() + static_cast<std::ptrdiff_t>(high) + 1);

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

            // 소수점은 숫자 바닥선 위에 있어야 함 (숫자 바닥보다 아래 점은 글자 줄 아래 밝은 바닥 잡음, serka_1 디버프 "11초"가 "1.1초"로 읽힘)
            int digitBottom = -1;                                                                  // 숫자 가장 아래 줄 (없으면 -1)
            for (std::size_t index = 0; index < parts.size(); ++index)                             // 숫자마다
                if (parts[index].m_kind == GlyphKind::GLYPH_DIGIT) digitBottom = std::max(digitBottom, partTops[index] + parts[index].m_shape.m_height - 1);
            std::vector<GlyphPart> kept;                                                           // 잡음 점을 뺀 결과
            kept.reserve(parts.size() + 1);                                                        // 단위 글자 자리까지
            for (std::size_t index = 0; index < parts.size(); ++index)                             // 글자마다
                if (parts[index].m_kind != GlyphKind::GLYPH_DOT || partTops[index] <= digitBottom) kept.push_back(std::move(parts[index]));   // 바닥선 위 소수점 · 숫자만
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

        // ── 서포터 고정 칸 ──────────────────────────────────────────────
        // 은백색 테두리 픽셀인지 (바로 바깥은 짙은 선)
        [[nodiscard]] bool IsSilverEdge(const FrameImage& frame, int x, int y, int outsideX, int outsideY) noexcept
        {
            const Rgb pixel = PixelAt(frame, x, y);                                                // 테두리 픽셀
            const int sum = pixel.m_red + pixel.m_green + pixel.m_blue;                            // 밝기 합
            if (sum < SILVER_MIN_LUMA * RGB_CHANNELS || pixel.m_red - pixel.m_blue > SILVER_RED_OVER_BLUE) return false;   // 어두움 · 크림색
            if (std::max({ pixel.m_red, pixel.m_green, pixel.m_blue }) - std::min({ pixel.m_red, pixel.m_green, pixel.m_blue }) > SILVER_MAX_SPREAD) return false;   // 색이 진함
            const Rgb outside = PixelAt(frame, outsideX, outsideY);                                // 바로 바깥
            return sum - (outside.m_red + outside.m_green + outside.m_blue) >= SILVER_OUTLINE_CONTRAST * RGB_CHANNELS;   // 바깥이 짙음
        }

        // (left, top)에서 시작하는 size 칸이 은백색 고정 칸인지 (깎인 모서리를 뺀 네 변)
        [[nodiscard]] bool IsFixedCell(const FrameImage& frame, int left, int top, int size) noexcept
        {
            const int right = left + size - 1;                                                     // 오른쪽 변
            const int bottom = top + size - 1;                                                     // 아래쪽 변
            const int corner = size * FIXED_CORNER_NUMERATOR / FIXED_CORNER_DENOMINATOR;           // 깎인 모서리 길이
            const int length = size - corner * 2;                                                  // 셀 길이
            const int allowed = length - static_cast<int>(std::ceil(length * FIXED_COVER_RATIO));  // 변마다 빠져도 되는 수
            std::array<int, 4> misses{};                                                           // 위 · 아래 · 왼쪽 · 오른쪽 빠진 수
            for (int offset = corner; offset < corner + length; ++offset)                          // 변을 따라 (대부분 앞 몇 칸에서 끝남)
            {
                misses[0] += IsSilverEdge(frame, left + offset, top, left + offset, top - 1) ? 0 : 1;          // 위
                if (misses[0] > allowed) return false;                                             // 윗변 아님
                misses[1] += IsSilverEdge(frame, left + offset, bottom, left + offset, bottom + 1) ? 0 : 1;    // 아래
                misses[2] += IsSilverEdge(frame, left, top + offset, left - 1, top + offset) ? 0 : 1;          // 왼쪽
                misses[3] += IsSilverEdge(frame, right, top + offset, right + 1, top + offset) ? 0 : 1;        // 오른쪽
                if (std::ranges::max(misses) > allowed) return false;                              // 많이 빠짐
            }
            return true;                                                                           // 고정 칸
        }

        // 아이콘 평균 채도 (꺼진 고정 칸은 회색이라 낮음)
        [[nodiscard]] double GetSaturation(std::span<const int> values) noexcept
        {
            double sum = 0.0;                                                                      // 채도 합
            for (std::size_t index = 0; index + RGB_CHANNELS <= values.size(); index += RGB_CHANNELS)   // 칸마다
            {
                const auto [low, high] = std::ranges::minmax(values.subspan(index, RGB_CHANNELS)); // 가장 어두운 · 밝은 채널
                sum += high - low;                                                                 // 차이
            }
            return sum * RGB_CHANNELS / static_cast<double>(values.size());                        // 평균
        }
    }

    PixelRect BuffDetector::GetDebuffArea(int frameWidth, int frameHeight) noexcept
    {
        const int left = static_cast<int>(frameWidth * DEBUFF_LEFT_RATIO);                         // 왼쪽
        const int top = static_cast<int>(frameHeight * DEBUFF_TOP_RATIO);                          // 위
        return PixelRect{ left, top, static_cast<int>(frameWidth * DEBUFF_RIGHT_RATIO) - left, static_cast<int>(frameHeight * DEBUFF_BOTTOM_RATIO) - top };
    }

    PixelRect BuffDetector::GetBuffArea(int frameWidth, int frameHeight) noexcept
    {
        if constexpr (ACTIVE_LAYOUT == BuffLayout::LAYOUT_PART1)                                   // 1부: 아래쪽 가운데 한 줄
        {
            const int left = static_cast<int>(frameWidth * BUFF_LEFT_RATIO);                       // 왼쪽
            const int top = static_cast<int>(frameHeight * BUFF_TOP_RATIO);                        // 위
            return PixelRect{ left, top, static_cast<int>(frameWidth * BUFF_RIGHT_RATIO) - left, static_cast<int>(frameHeight * BUFF_BOTTOM_RATIO) - top };
        }
        else                                                                                       // 2부: 스킬 바 위 왼쪽 두 줄
        {
            const double center = frameWidth * HALF;                                               // 화면 가운데 x
            const int left = std::max(0, static_cast<int>(center - frameHeight * PART2_LEFT_HEIGHT_RATIO));    // 왼쪽 (화면 밖이면 0)
            const int right = std::max(left, static_cast<int>(center - frameHeight * PART2_RIGHT_HEIGHT_RATIO));   // 오른쪽
            const int top = static_cast<int>(frameHeight * PART2_TOP_RATIO);                       // 위
            return PixelRect{ left, top, right - left, static_cast<int>(frameHeight * PART2_BOTTOM_RATIO) - top };
        }
    }

    std::vector<BuffRow> BuffDetector::ClassifyRows(std::span<const PixelRect> icons, int frameHeight)
    {
        std::vector<BuffRow> rows(icons.size(), BuffRow::ROW_SINGLE);                              // 결과 (icons와 같은 순서, 1부는 모두 한 줄)
        if (ACTIVE_LAYOUT == BuffLayout::LAYOUT_PART1 || icons.empty()) return rows;               // 1부 · 아이콘 없음
        const auto centerOf = [](const PixelRect& icon) { return icon.m_y + icon.m_height * HALF; };   // 아이콘 가운데 y
        std::vector<std::size_t> order(icons.size());                                              // 위에서 아래 순서
        std::iota(order.begin(), order.end(), std::size_t{ 0 });                                   // 0, 1, 2 …
        std::ranges::sort(order, {}, [&](std::size_t index) { return centerOf(icons[index]); });   // 가운데 y 순
        struct RowGroup { double m_center{}; double m_height{}; std::vector<std::size_t> m_members; };   // 같은 줄 아이콘 묶음 (첫 아이콘 가운데 · 크기)
        std::vector<RowGroup> groups;                                                              // 줄 묶음 (위에서 아래)
        for (const std::size_t index : order)
        {
            const PixelRect& icon = icons[index];                                                  // 아이콘
            const double center = centerOf(icon);                                                  // 가운데 y
            if (!groups.empty() && std::abs(center - groups.back().m_center) <= icon.m_height * ROW_SAME_RATIO)
                groups.back().m_members.push_back(index);                                          // 같은 줄
            else
                groups.push_back(RowGroup{ center, static_cast<double>(icon.m_height), { index } });   // 새 줄
        }
        const double splitY = frameHeight * ROW_SPLIT_RATIO;                                       // 높이 비율 경계 (한 줄만 보일 때)
        for (const RowGroup& group : groups)                                                       // 기본: 높이 비율로 판정
            for (const std::size_t index : group.m_members) rows[index] = group.m_center >= splitY ? BuffRow::ROW_SELF : BuffRow::ROW_OTHERS;
        if (groups.size() >= 2)                                                                    // 두 줄 이상: 맨 아래 줄과 바로 위 줄 간격이 2줄 배치와 맞으면 상대 위치로 판정 (버프 크기 옵션에도 맞음)
        {
            const RowGroup& lower = groups.back();                                                 // 맨 아래 줄
            const RowGroup& upper = groups[groups.size() - 2];                                     // 바로 위 줄
            const double pitch = (lower.m_center - upper.m_center) / std::max(lower.m_height, TINY);   // 간격 (아이콘 높이 배수)
            if (pitch >= ROW_PITCH_MIN_RATIO && pitch <= ROW_PITCH_MAX_RATIO)
            {
                for (const std::size_t index : lower.m_members) rows[index] = BuffRow::ROW_SELF;   // 아랫줄 = 내 버프
                for (const std::size_t index : upper.m_members) rows[index] = BuffRow::ROW_OTHERS; // 윗줄 = 남 버프 (서폿 포함)
            }
        }
        return rows;
    }

    std::vector<PixelRect> BuffDetector::FindIcons(const FrameImage& frame, const PixelRect& area, bool isDebuff)
    {
        std::vector<PixelRect> found;                                                              // 결과
        const PixelRect scan = ClampRect(area, frame.GetWidth(), frame.GetHeight());               // 훑을 영역
        if (scan.IsEmpty()) return found;                                                          // 빈 영역
        const double minRun = frame.GetHeight() * MIN_RUN_RATIO;                                   // 테두리 길이 하한
        const double maxRun = frame.GetHeight() * MAX_RUN_RATIO;                                   // 상한
        const PixelRect region{ scan.m_x - AREA_PADDING, scan.m_y - AREA_PADDING,
            scan.m_width + AREA_PADDING * 2, scan.m_height + AREA_PADDING + AREA_BOTTOM_PADDING }; // 색 지도 범위
        const auto isFound = [&found](const PixelRect& icon)                                       // 이미 찾은 아이콘인지
            {
                return std::ranges::any_of(found, [&icon](const PixelRect& other)                  // 가까우면 같은 아이콘
                    { return std::abs(other.m_x - icon.m_x) < icon.m_width * DUPLICATE_RATIO && std::abs(other.m_y - icon.m_y) < icon.m_height * DUPLICATE_RATIO; });   // 가로 · 세로 모두 아이콘 크기의 일정 비율 안
            };
        const auto findFixedCells = [&]                                                            // 2부 서포터 고정 칸 (켜짐 · 꺼짐 모두, 꺼진 칸은 Identify가 거름)
            {
                const int minSize = static_cast<int>(frame.GetHeight() * FIXED_MIN_SIZE_RATIO);    // 칸 크기 하한
                const int maxSize = static_cast<int>(frame.GetHeight() * FIXED_MAX_SIZE_RATIO);    // 상한
                const int inset = maxSize * FIXED_CORNER_NUMERATOR / FIXED_CORNER_DENOMINATOR;     // 어느 크기든 윗변에 드는 구간의 시작 (가장 큰 모서리)
                const int probe = minSize - minSize * FIXED_CORNER_NUMERATOR / FIXED_CORNER_DENOMINATOR - inset;   // 그 구간 길이 (가장 작은 칸의 오른쪽 모서리까지)
                const int allowed = maxSize - static_cast<int>(std::ceil(maxSize * FIXED_COVER_RATIO));   // 구간에서 빠져도 되는 수 (가장 큰 칸 기준으로 넉넉히)
                if (minSize <= 0 || probe <= allowed) return;                                      // 너무 작은 프레임
                std::vector<int> counts(static_cast<std::size_t>(scan.m_width) + maxSize + 1);     // 줄 앞에서부터 센 윗변 픽셀 수 (구간 합을 바로 구함)
                for (int y = scan.m_y; y < scan.GetBottom(); ++y)                                  // 줄마다
                {
                    for (int offset = 0; offset < scan.m_width + maxSize; ++offset)                // 윗변이 될 수 있는 픽셀 세기 (한 번만 봄)
                        counts[static_cast<std::size_t>(offset) + 1] = counts[offset] + (IsSilverEdge(frame, scan.m_x + offset, y, scan.m_x + offset, y - 1) ? 1 : 0);   // 누적
                    if (counts.back() < probe - allowed) continue;                                 // 은백색이 거의 없는 줄
                    for (int offset = 0; offset < scan.m_width; ++offset)                          // 열마다
                    {
                        if (counts[static_cast<std::size_t>(offset) + inset + probe] - counts[static_cast<std::size_t>(offset) + inset] < probe - allowed) continue;   // 윗변 아님 (대부분 여기서 끝)
                        const int x = scan.m_x + offset;                                           // 프레임 열
                        for (int size = minSize; size <= maxSize; ++size)                          // 크기마다
                        {
                            if (!IsFixedCell(frame, x, y, size)) continue;                         // 고정 칸 아님
                            const PixelRect icon{ x - 1, y, size + 2, size + 2 };                  // 다른 테두리와 같은 기준 (여유 포함)
                            if (!isFound(icon)) found.push_back(icon);                             // 추가
                            break;                                                                 // 이 자리는 끝
                        }
                    }
                }
            };
        const std::vector<FrameColor> colors = isDebuff ? std::vector<FrameColor>{ FrameColor::FRAME_RED }
            : std::vector<FrameColor>{ FrameColor::FRAME_GREEN, FrameColor::FRAME_GOLD, FrameColor::FRAME_CREAM };   // 볼 테두리 색
        for (const FrameColor color : colors)
        {
            if (color == FrameColor::FRAME_CREAM) findFixedCells();                                // 크림 테두리보다 먼저 (크림 기준이 은백색 칸을 3px 밀려 찾음)
            const FrameMask mask{ frame, region, color };                                          // 색 지도
            for (int y = scan.m_y; y < scan.GetBottom(); ++y)
            {
                std::vector<std::array<int, 2>> segments;                                          // 테두리 색 조각 [시작, 끝)
                for (int x = scan.m_x; x < scan.GetRight();)
                {
                    if (!mask.At(x, y)) { ++x; continue; }                                         // 테두리 색 아님
                    const int segmentStart = x;
                    while (x < scan.GetRight() && mask.At(x, y)) ++x;
                    segments.push_back({ segmentStart, x });
                }
                std::vector<std::array<int, 2>> spans;                                             // 조각을 이은 후보 줄 (시작, 길이)
                for (std::size_t first = 0; first < segments.size(); ++first)
                    for (std::size_t last = first; last < segments.size(); ++last)
                    {
                        if (last > first && segments[last][0] - segments[last - 1][1] > RUN_MAX_GAP) break;   // 많이 끊김 → 다른 줄
                        const int spanLength = segments[last][1] - segments[first][0];             // 이은 길이
                        if (spanLength > maxRun) break;                                            // 아이콘보다 김
                        if (spanLength >= minRun) spans.push_back({ segments[first][0], spanLength });   // 아이콘 크기
                    }
                for (const auto& [start, length] : spans)                                          // 후보마다
                {
                    std::optional<PixelRect> icon;                                                 // 찾은 아이콘
                    for (const int top : { y, y - length + 1 })                                    // 이 줄이 윗변 · 아랫변이라고 보고 확인
                    {
                        if (top < 0 || top + length + 1 >= frame.GetHeight()) continue;           // 화면 밖
                        const int rowCount = length - EDGE_ROW_SKIP * 2;                           // 셀 줄 수 (모서리 빼고)
                        if (rowCount <= 0) continue;
                        int leftCover = 0;                                                         // 왼쪽 세로 테두리 줄 수
                        int rightCover = 0;                                                        // 오른쪽
                        for (int row = top + EDGE_ROW_SKIP; row < top + length - EDGE_ROW_SKIP; ++row)
                        {
                            if (mask.AnyInRow(std::max(0, start - SIDE_SEARCH), start, row)) ++leftCover;
                            if (mask.AnyInRow(start + length - 1, start + length - 1 + SIDE_SEARCH, row)) ++rightCover;
                        }
                        if (leftCover >= rowCount * SIDE_COVER_RATIO && rightCover >= rowCount * SIDE_COVER_RATIO)
                        {
                            icon = PixelRect{ start - 1, top, length + 2, length + 2 };            // 테두리 포함 정사각형
                            break;
                        }
                    }
                    if (!icon) continue;                                                           // 아이콘 아님
                    if (!isFound(*icon)) found.push_back(*icon);                                   // 처음 찾은 아이콘만 추가
                }
            }
        }
        std::ranges::sort(found, [](const PixelRect& a, const PixelRect& b) { return std::pair{ a.m_x, a.m_y } < std::pair{ b.m_x, b.m_y }; });   // 왼쪽부터
        return found;
    }

    std::optional<std::pair<BuffKind, double>> BuffDetector::Identify(const FrameImage& frame, const PixelRect& icon)
    {
        const auto values = Normalize(frame, icon);                                                // 16x16 RGB
        if (GetSaturation(values) < MIN_ICON_SATURATION) return std::nullopt;                      // 꺼진 고정 칸 (회색 그림이라 모양만 보면 0.78까지 닮음)
        std::optional<std::pair<BuffKind, double>> best;                                           // 가장 닮은 종류
        for (const BuffIconTemplate& pattern : GetBuffIcons())                                     // 템플릿마다
        {
            const double score = Correlate(values, pattern.m_rgb);                                 // 점수
            if (!best || score > best->second) best = std::pair{ pattern.m_kind, score };          // 더 닮음
        }
        if (!best || best->second < MIN_ICON_SCORE) return std::nullopt;                           // 모르는 아이콘
        return best;
    }

    std::optional<std::pair<std::size_t, double>> BuffDetector::IdentifySkill(const FrameImage& frame, const PixelRect& icon)
    {
        const auto values = Normalize(frame, icon);                                                // 16x16 RGB
        if (GetSaturation(values) < MIN_ICON_SATURATION) return std::nullopt;                      // 꺼진 고정 칸 (회색 그림이라 모양만 보면 0.78까지 닮음)
        std::optional<std::pair<std::size_t, double>> best;                                        // 가장 닮은 스킬
        const auto skills = GetBuffSkills();                                                       // 스킬 목록
        for (std::size_t index = 0; index < skills.size(); ++index)
        {
            const double score = Correlate(values, skills[index].m_rgb);                           // 점수
            if (!best || score > best->second) best = std::pair{ index, score };
        }
        if (!best || best->second < MIN_SKILL_SCORE) return std::nullopt;                          // 모르는 아이콘
        return best;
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

    BuffReading BuffDetector::Detect(const FrameImage& frame)
    {
        BuffReading reading;                                                                       // 결과
        for (const bool isDebuff : { true, false })                                                // 디버프 줄 · 버프 줄 (2부: 두 줄)
        {
            const PixelRect area = isDebuff ? GetDebuffArea(frame.GetWidth(), frame.GetHeight()) : GetBuffArea(frame.GetWidth(), frame.GetHeight());
            const std::vector<PixelRect> icons = FindIcons(frame, area, isDebuff);                 // 찾은 아이콘 (모르는 아이콘 포함, 줄 나누기에 씀)
            const std::vector<BuffRow> rows = isDebuff ? std::vector<BuffRow>(icons.size(), BuffRow::ROW_DEBUFF)
                : ClassifyRows(icons, frame.GetHeight());                                          // 아이콘마다 줄
            for (std::size_t iconIndex = 0; iconIndex < icons.size(); ++iconIndex)                 // 아이콘마다
            {
                const PixelRect& icon = icons[iconIndex];                                          // 아이콘 위치
                const auto kind = Identify(frame, icon);                                           // 종류 (통합 아이콘)
                const auto skill = kind || isDebuff ? std::nullopt : IdentifySkill(frame, icon);   // 아니면 서폿 직업 스킬 버프
                if (!kind && !skill) continue;                                                     // 모르는 아이콘
                const auto text = ReadText(frame, icon, isDebuff);                                 // 남은 시간 글자
                BuffIcon found{ kind ? kind->first : BuffKind::BUFF_SUPPORT_SKILL, icon, isDebuff, kind ? kind->second : skill->second, text ? ParseSeconds(*text) : std::nullopt };
                if (skill) found.m_skillIndex = skill->first;                                      // 어떤 스킬인지
                found.m_row = rows[iconIndex];                                                     // 있던 줄 (남 버프 · 내 버프 · 디버프)
                reading.m_icons.push_back(found);
            }
        }
        return reading;
    }
}
