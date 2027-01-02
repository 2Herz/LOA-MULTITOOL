module LostArkMultiTool.Vision.CharacterDetector;  // 현재 접속 캐릭터 인식기 모듈 구현: 화면 전체 OCR 앞의 가벼운 사전 확인 (정보 창 · 선택 화면)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Vision.FrameImage;  // 캡처 프레임 가져오기
import LostArkMultiTool.Vision.OCRTextParser;  // 띄어쓰기 지우기 · 편집 거리 가져오기
import LostArkMultiTool.Vision.TextRecognizer;  // 글자 인식 가져오기

namespace LostArkMultiTool::Vision  // 화면 인식 네임스페이스 시작
{
    namespace  // 이 파일 전용 상수 · 도우미
    {
        // ----- 2부 정보 창의 "전투력" 제목 띠 (불투명한 단색 갈색, 1103p에서 약 300 x 24px, 창을 옮겨도 · 배경이 바뀌어도 색이 그대로) -----
        // 길이는 모두 화면 세로 비율 (게임 화면 크기가 달라도 같은 기준), 잘못 통과해도 화면 전체 OCR을 한 번 할 뿐 결과는 안 바뀜
        constexpr int BAND_RED{ 75 };                       // 띠 빨강 (샘플 71 ~ 80)
        constexpr int BAND_RED_TOLERANCE{ 20 };             // 빨강 허용 차이
        constexpr int BAND_RED_GREEN_MIN{ 18 };             // 빨강 - 초록 하한 (샘플 28 ~ 32)
        constexpr int BAND_RED_GREEN_MAX{ 42 };             // 빨강 - 초록 상한
        constexpr int BAND_GREEN_BLUE_MIN{ 4 };             // 초록 - 파랑 하한 (샘플 9 ~ 18)
        constexpr int BAND_GREEN_BLUE_MAX{ 24 };            // 초록 - 파랑 상한
        constexpr double BAND_ROW_STEP_RATIO{ 0.0028 };     // 훑는 줄 간격 (1103p 3px, 띠 하나에 여러 줄이 걸림)
        constexpr double BAND_COLUMN_STEP_RATIO{ 0.0055 };  // 훑는 칸 간격 (1103p 6px)
        constexpr double BAND_MIN_RUN_RATIO{ 0.10 };        // 단색 구간 길이 하한 (1103p 110px, 샘플은 글자 · 장식을 뺀 반쪽만 114px 이상)
        constexpr double BAND_MIN_HEIGHT_RATIO{ 0.010 };    // 띠 두께 하한 (샘플 0.02 안팎)
        constexpr double BAND_MAX_HEIGHT_RATIO{ 0.042 };    // 띠 두께 상한 (넓은 갈색 바닥 거르기)
        constexpr std::array<double, 3> BAND_PROBE_RATIOS{ 0.25, 0.5, 0.75 };   // 두께를 재 볼 위치 (단색 구간 안 비율)
        constexpr double BAND_EDGE_TOLERANCE_RATIO{ 0.0019 };   // 위 · 아래 변이 같은 높이라고 볼 차이 (1103p 2px, 곧은 변 확인 → 바닥 무늬 거르기)
        constexpr int BAND_MIN_ROWS{ 3 };                   // 같은 띠가 이만큼의 줄에서 나와야 정보 창 (샘플 정보 창 5줄 이상, 다른 화면 2줄 이하)
        constexpr int CHANNEL_BLUE{ 0 };                    // BGRA 파랑
        constexpr int CHANNEL_GREEN{ 1 };                   // BGRA 초록
        constexpr int CHANNEL_RED{ 2 };                     // BGRA 빨강

        // ----- 캐릭터 선택 화면 -----
        // 아래쪽 띠 전체는 글자가 많아 화면 전체의 절반만큼 무거움 → 늘 가운데에 있는 "게임시작" 버튼 자리만 읽음
        constexpr std::wstring_view LOBBY_START_TEXT{ L"게임시작" };   // 가운데 아래 버튼 글자 (띄어쓰기 없이)
        constexpr std::size_t LOBBY_START_DISTANCE{ 1 };    // 한 글자 오인식까지 (통과해도 화면 전체로 다시 확인)
        constexpr double LOBBY_START_TOP_RATIO{ 0.90 };     // 버튼 자리 위 (세로 비율, 샘플 글자 0.94)
        constexpr double LOBBY_START_LEFT_RATIO{ 0.42 };    // 버튼 자리 왼쪽 (가로 비율, 샘플 버튼 0.45 ~ 0.55)
        constexpr double LOBBY_START_RIGHT_RATIO{ 0.58 };   // 버튼 자리 오른쪽

        // 프레임 픽셀을 바로 읽는 도구 (부르는 쪽이 범위 안만 넘김)
        struct BandView
        {
            std::span<const std::uint8_t> m_pixels;   // BGRA 픽셀
            int m_width{};                            // 가로
            int m_height{};                           // 세로

            [[nodiscard]] bool IsBand(int x, int y) const noexcept   // 띠 색인지
            {
                const std::size_t offset = (static_cast<std::size_t>(y) * m_width + x) * FrameImage::BYTES_PER_PIXEL;   // 위치
                const int red = m_pixels[offset + CHANNEL_RED];                                      // 빨강
                if (std::abs(red - BAND_RED) > BAND_RED_TOLERANCE) return false;                     // 밝기가 다름 (대부분 여기서 끝)
                const int green = m_pixels[offset + CHANNEL_GREEN];                                  // 초록
                const int blue = m_pixels[offset + CHANNEL_BLUE];                                    // 파랑
                return red - green >= BAND_RED_GREEN_MIN && red - green <= BAND_RED_GREEN_MAX        // 갈색 기운
                    && green - blue >= BAND_GREEN_BLUE_MIN && green - blue <= BAND_GREEN_BLUE_MAX;
            }
        };

        // 얇은 띠 하나 (위 · 아래 변 높이 + 찾은 줄 수)
        struct Band
        {
            int m_top{};      // 위 변
            int m_bottom{};   // 아래 변
            int m_rows{};     // 찾은 줄 수

            [[nodiscard]] bool IsNear(const Band& other, int tolerance) const noexcept   // 두 변 높이가 같은지
            {
                return std::abs(m_top - other.m_top) <= tolerance && std::abs(m_bottom - other.m_bottom) <= tolerance;   // 위 · 아래 모두
            }
        };

        // (x, y)를 지나는 띠 색의 위 · 아래 끝 (두께가 범위를 벗어나면 nullopt)
        [[nodiscard]] std::optional<Band> MeasureBand(const BandView& view, int x, int y) noexcept   // 띠 두께 재기
        {
            const int minimum = static_cast<int>(view.m_height * BAND_MIN_HEIGHT_RATIO);             // 두께 하한
            const int maximum = static_cast<int>(view.m_height * BAND_MAX_HEIGHT_RATIO);             // 두께 상한
            int top = y;                                                                             // 위 끝
            while (top > 0 && y - top <= maximum && view.IsBand(x, top - 1)) --top;                  // 위로
            int bottom = y;                                                                          // 아래 끝
            while (bottom + 1 < view.m_height && bottom - top <= maximum && view.IsBand(x, bottom + 1)) ++bottom;   // 아래로
            const int height = bottom - top + 1;                                                     // 두께
            if (height < minimum || height > maximum) return std::nullopt;                           // 띠가 아님 (넓은 바닥 · 가는 선)
            return Band{ top, bottom, 1 };                                                           // 위 · 아래 변
        }

        // [left, right] 단색 구간이 곧은 얇은 띠의 일부면 그 띠 (세 위치 중 두 곳의 위 · 아래 변이 같은 높이)
        [[nodiscard]] std::optional<Band> FindStraightBand(const BandView& view, int left, int right, int y, int tolerance) noexcept   // 곧은 띠 확인
        {
            std::array<std::optional<Band>, BAND_PROBE_RATIOS.size()> probes;                        // 위치마다 잰 띠
            for (std::size_t index = 0; index < probes.size(); ++index)                              // 위치마다
            {
                probes[index] = MeasureBand(view, left + static_cast<int>((right - left) * BAND_PROBE_RATIOS[index]), y);   // 두께 재기
                for (std::size_t other = 0; other < index; ++other)                                  // 앞에서 잰 위치와 비교
                    if (probes[index] && probes[other] && probes[index]->IsNear(*probes[other], tolerance)) return probes[index];   // 변이 곧음
            }
            return std::nullopt;                                                                     // 곧은 띠가 아님
        }

        // 찾은 띠를 목록에 더함 (같은 높이면 줄 수만 올림) → 그 띠가 충분한 줄에서 나왔으면 true
        [[nodiscard]] bool AddBand(std::vector<Band>& bands, const Band& found, int tolerance)       // 띠 세기
        {
            const auto same = std::ranges::find_if(bands, [&](const Band& band) { return band.IsNear(found, tolerance); });   // 이미 찾은 띠
            if (same == bands.end()) { bands.push_back(found); return false; }                       // 처음 보는 띠
            return ++same->m_rows >= BAND_MIN_ROWS;                                                  // 줄 수
        }
    }

    bool CharacterDetector::HasInfoPanel(const FrameImage& frame)   // 정보 창 모양 찾기
    {
        const BandView view{ frame.GetPixels(), frame.GetWidth(), frame.GetHeight() };               // 픽셀
        const int rowStep = std::max(1, static_cast<int>(view.m_height * BAND_ROW_STEP_RATIO));      // 줄 간격
        const int columnStep = std::max(1, static_cast<int>(view.m_height * BAND_COLUMN_STEP_RATIO));   // 칸 간격
        const int minRun = static_cast<int>(view.m_height * BAND_MIN_RUN_RATIO);                     // 단색 구간 하한
        const int tolerance = static_cast<int>(view.m_height * BAND_EDGE_TOLERANCE_RATIO);           // 변 높이 허용 차이
        std::vector<Band> bands;                                                                     // 찾은 띠들 (대부분 비어 있음)
        for (int y = 0; y < view.m_height; y += rowStep)                                             // 줄마다
        {
            int start = -1;                                                                          // 단색 구간 시작 (-1이면 구간 밖)
            int last = 0;                                                                            // 구간 마지막 칸
            for (int x = 0; x < view.m_width; x += columnStep)                                       // 칸마다
            {
                const bool isBand = view.IsBand(x, y);                                               // 띠 색
                if (isBand && start < 0) start = x;                                                  // 구간 시작
                if (isBand) last = x;                                                                // 구간 이어짐
                const bool isEnd = start >= 0 && (!isBand || x + columnStep >= view.m_width);        // 구간 끝
                if (!isEnd) continue;                                                                // 더 봄
                const auto found = last - start >= minRun ? FindStraightBand(view, start, last, y, tolerance) : std::nullopt;   // 충분히 길면 모양 확인
                if (found && AddBand(bands, *found, tolerance)) return true;                         // "전투력" 띠를 찾음
                start = -1;                                                                          // 다음 구간
            }
        }
        return false;                                                                                // 없음
    }

    bool CharacterDetector::IsLobbyShown(const FrameImage& frame, const TextRecognizer& text)   // 선택 화면 "게임시작" 버튼 확인
    {
        const int left = static_cast<int>(frame.GetWidth() * LOBBY_START_LEFT_RATIO);                // 자리 왼쪽
        const int right = static_cast<int>(frame.GetWidth() * LOBBY_START_RIGHT_RATIO);              // 자리 오른쪽
        const int top = static_cast<int>(frame.GetHeight() * LOBBY_START_TOP_RATIO);                 // 자리 위
        const auto button = text.Recognize(frame.Crop(PixelRect{ left, top, right - left, frame.GetHeight() - top }));   // 버튼 자리만 OCR
        if (!button) return true;                                                                    // 못 읽음 → 화면 전체로 확인하게 함
        return std::ranges::any_of(button->m_lines, [](const TextLine& line)                         // 버튼 글자가 있는지
            { return OCRTextParser::FindDistance(LOBBY_START_TEXT, OCRTextParser::Compact(line.m_text)) <= LOBBY_START_DISTANCE; });   // 한 글자 안팎으로 같음
    }
}
