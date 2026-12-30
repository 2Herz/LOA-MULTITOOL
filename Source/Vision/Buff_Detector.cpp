module LostArkMultiTool.Vision.BuffDetector;  // 버프 타이머 인식기 모듈 구현

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Vision.BuffTemplates;  // 버프 종류 · 템플릿 가져오기
import LostArkMultiTool.Vision.FrameImage;  // 캡처 프레임 가져오기

namespace LostArkMultiTool::Vision  // 화면 인식 네임스페이스 시작
{
    using namespace BuffDetail;   // 두 구현 파일이 함께 쓰는 픽셀 도우미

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
        constexpr int CHANNEL_BLUE{ 0 };                 // BGRA 파랑
        constexpr int CHANNEL_GREEN{ 1 };                // BGRA 초록
        constexpr int CHANNEL_RED{ 2 };                  // BGRA 빨강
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

        // 이미 찾은 아이콘인지 (가로 · 세로 모두 아이콘 크기의 일정 비율 안이면 같은 아이콘)
        [[nodiscard]] bool IsFoundIcon(std::span<const PixelRect> found, const PixelRect& icon)   // 같은 아이콘 확인
        {
            return std::ranges::any_of(found, [&icon](const PixelRect& other)                      // 가까우면 같은 아이콘
                { return std::abs(other.m_x - icon.m_x) < icon.m_width * DUPLICATE_RATIO && std::abs(other.m_y - icon.m_y) < icon.m_height * DUPLICATE_RATIO; });   // 가로 · 세로 거리
        }

        // 2부 서포터 고정 칸 찾아 found에 넣기 (켜짐 · 꺼짐 모두, 꺼진 칸은 Identify가 거름)
        void FindFixedCells(const FrameImage& frame, const PixelRect& scan, std::vector<PixelRect>& found)   // 고정 칸 찾기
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
                        if (!IsFoundIcon(found, icon)) found.push_back(icon);                             // 추가
                        break;                                                                 // 이 자리는 끝
                    }
                }
            }
        }

        // 한 줄에서 아이콘 테두리 길이가 되는 후보들 (시작, 길이) (6칸 이하 끊김은 이어 봄)
        [[nodiscard]] std::vector<std::array<int, 2>> FindEdgeSpans(const FrameMask& mask, const PixelRect& scan, int y, double minRun, double maxRun)   // 테두리 줄 후보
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
            return spans;                                                                          // 후보 줄
        }

        // (start, top)에서 시작하는 length 정사각형의 양옆에 세로 테두리가 있는지
        [[nodiscard]] bool HasSideEdges(const FrameMask& mask, int start, int length, int top)     // 세로 테두리 확인
        {
            const int rowCount = length - EDGE_ROW_SKIP * 2;                                       // 셀 줄 수 (모서리 빼고)
            if (rowCount <= 0) return false;                                                       // 셀 줄이 없음
            int leftCover = 0;                                                                     // 왼쪽 세로 테두리 줄 수
            int rightCover = 0;                                                                    // 오른쪽
            for (int row = top + EDGE_ROW_SKIP; row < top + length - EDGE_ROW_SKIP; ++row)         // 줄마다
            {
                if (mask.AnyInRow(std::max(0, start - SIDE_SEARCH), start, row)) ++leftCover;      // 왼쪽 변
                if (mask.AnyInRow(start + length - 1, start + length - 1 + SIDE_SEARCH, row)) ++rightCover;   // 오른쪽 변
            }
            return leftCover >= rowCount * SIDE_COVER_RATIO && rightCover >= rowCount * SIDE_COVER_RATIO;   // 양옆 모두 충분히 이어짐
        }
    }

    BuffDetail::Rgb BuffDetail::PixelAt(const FrameImage& frame, int x, int y) noexcept   // 프레임 픽셀 (범위 밖이면 검정)
    {
        if (x < 0 || y < 0 || x >= frame.GetWidth() || y >= frame.GetHeight()) return {};      // 범위 밖
        const auto pixels = frame.GetPixels();                                                 // BGRA
        const std::size_t offset = (static_cast<std::size_t>(y) * frame.GetWidth() + x) * FrameImage::BYTES_PER_PIXEL;   // 위치
        return Rgb{ pixels[offset + CHANNEL_RED], pixels[offset + CHANNEL_GREEN], pixels[offset + CHANNEL_BLUE] };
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
        const std::vector<FrameColor> colors = isDebuff ? std::vector<FrameColor>{ FrameColor::FRAME_RED }
            : std::vector<FrameColor>{ FrameColor::FRAME_GREEN, FrameColor::FRAME_GOLD, FrameColor::FRAME_CREAM };   // 볼 테두리 색
        for (const FrameColor color : colors)
        {
            if (color == FrameColor::FRAME_CREAM) FindFixedCells(frame, scan, found);                                // 크림 테두리보다 먼저 (크림 기준이 은백색 칸을 3px 밀려 찾음)
            const FrameMask mask{ frame, region, color };                                          // 색 지도
            for (int y = scan.m_y; y < scan.GetBottom(); ++y)
            {
                for (const auto& [start, length] : FindEdgeSpans(mask, scan, y, minRun, maxRun))   // 후보마다
                {
                    for (const int top : { y, y - length + 1 })                                    // 이 줄이 윗변 · 아랫변이라고 보고 확인
                    {
                        if (top < 0 || top + length + 1 >= frame.GetHeight()) continue;            // 화면 밖
                        if (!HasSideEdges(mask, start, length, top)) continue;                     // 아이콘 아님
                        const PixelRect icon{ start - 1, top, length + 2, length + 2 };            // 테두리 포함 정사각형
                        if (!IsFoundIcon(found, icon)) found.push_back(icon);                      // 처음 찾은 아이콘만 추가
                        break;                                                                     // 이 후보는 끝
                    }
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
