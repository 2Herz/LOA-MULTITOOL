module LostArkMultiTool.Views.BossPanel;  // 오버레이 보스 체력 패널 모듈 구현

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.NumberFormat;  // 쉼표 숫자 가져오기
import LostArkMultiTool.Core.Renderer;  // 렌더러 가져오기
import LostArkMultiTool.Views.OverlayPanel;  // 패널 기반 가져오기
import LostArkMultiTool.Views.Theme;  // 색 가져오기
import LostArkMultiTool.Vision.BossHealthDetector;  // 막대 색 열 · 여백 가져오기
import LostArkMultiTool.Vision.ScreenWatcher;  // 보스 체력 형식 가져오기

namespace LostArkMultiTool::Views  // 화면 네임스페이스 시작
{
    namespace  // 이 파일 전용 상수
    {
        constexpr float DEFAULT_WIDTH{ 380.0f };            // 기본 가로
        constexpr float HERO_ROW_HEIGHT{ 34.0f };           // 첫 줄 (현재 체력 · 남은 %)
        constexpr float HERO_FONT_SIZE{ 25.0f };            // 현재 체력 · 남은 % 글자 크기
        constexpr float BAR_TOP_GAP{ 2.0f };                // 막대 위 여백
        constexpr float BAR_HEIGHT{ 8.0f };                 // 남은 비율 막대 두께
        constexpr float BAR_BOTTOM_GAP{ 4.0f };             // 막대 아래 여백
        constexpr float EXACT_ROW_HEIGHT{ 17.0f };          // 현재 / 최대 체력 (1의 자리까지) 줄
        constexpr float EMPTY_HEIGHT{ 24.0f };              // 보스가 없을 때 내용 높이 (안내 한 줄)
        constexpr float EMPTY_FONT_SIZE{ 14.0f };           // 안내 글자 크기
        constexpr float DETAIL_FONT_SIZE{ 12.0f };          // 현재 / 최대 글자 크기
        constexpr float CARD_HEIGHT{ HERO_ROW_HEIGHT + BAR_TOP_GAP + BAR_HEIGHT + BAR_BOTTOM_GAP + EXACT_ROW_HEIGHT };   // 카드 내용 높이 (65)
        constexpr float DEFAULT_HEIGHT{ OverlayPanel::FRAME_HEIGHT + CARD_HEIGHT };   // 기본 세로 (103)
        constexpr double REFRESH_SECONDS{ 0.25 };           // 체력 다시 받는 간격
        constexpr double PERCENT_SCALE{ 100.0 };            // 비율 → %
        constexpr std::int64_t TEN_THOUSAND{ 10'000 };      // 만
        constexpr std::int64_t HUNDRED_MILLION{ 100'000'000 };          // 억
        constexpr std::int64_t TRILLION{ 1'000'000'000'000 };           // 조
        constexpr int WHOLE_DECIMALS{ 0 };                  // 정수
        constexpr std::wstring_view TITLE_TEXT{ L"보스 체력" };                          // 제목
        constexpr std::wstring_view LINES_TITLE_FORMAT{ L"보스 체력 · ×{}줄" };           // 줄 수가 있을 때 제목
        constexpr std::wstring_view HEALTH_FORMAT{ L"{} / {}" };                        // 현재 / 최대
        constexpr std::wstring_view PERCENT_FORMAT{ L"{:.2f}%" };                       // 남은 비율
        constexpr std::wstring_view EMPTY_TEXT{ L"보스 체력바가 보이면 여기에 표시돼요" };   // 조작 모드에서 보스가 없을 때
        constexpr std::wstring_view UNIT_FORMAT{ L"{}{}" };                              // "831억" (쉼표 없이 네 자리씩)
        constexpr std::wstring_view UNIT_SPACE{ L" " };                                  // 단위 사이
        constexpr float ANCHOR_PADDING_X{ 8.0f };            // 체력 숫자 자리 좌우 여백 (DIP)
        constexpr float ANCHOR_PADDING_Y{ 2.0f };            // 위아래 여백
        constexpr float ANCHOR_RADIUS{ 4.0f };               // 조작 모드 테두리 모서리
        constexpr float ANCHOR_FONT_RATIO{ 1.35f };          // 글자 크기 = 게임 숫자 높이 × 이 값 (숫자 높이는 글꼴 크기의 약 0.74 → 게임 체력 글자와 같은 크기)
        constexpr float COVER_RADIUS{ 3.0f };                // 바탕 모서리
        constexpr Core::Color COVER_COLOR{ 0.0f, 0.0f, 0.0f, 0.60f };   // 막대 색을 못 읽었을 때만 쓰는 바탕 (검정 반투명 60%)
        constexpr int RUN_TOLERANCE{ 6 };                    // 이웃 열과 색 차이가 이 안이면 한 덩어리로 칠함 (채운 부분 · 빈 부분 경계는 끊김)
        constexpr int VERTICAL_STEPS{ 8 };                   // 위 → 아래 색을 나눠 칠할 단계 (막대 위아래 그늘)
        constexpr float STEP_OVERLAP{ 0.5f };                // 칠한 조각 사이 틈이 보이지 않게 겹칠 폭 (DIP)
        constexpr float COLOR_SCALE{ 255.0f };               // 0 ~ 255 → 0 ~ 1
        constexpr float MIN_ANCHOR_FONT{ 11.0f };            // 글자 크기 하한
        constexpr float MEASURE_WIDTH{ 2000.0f };            // 글자 폭 잴 때 최대 폭
        constexpr float ANCHOR_HALF{ 0.5f };                 // 절반
        constexpr float ANCHOR_SIDES{ 2.0f };                // 양쪽
        constexpr float ANCHOR_BORDER_WIDTH{ 1.0f };         // 조작 모드 테두리
        constexpr float FULL_ALPHA{ 1.0f };                  // 불투명
        constexpr std::wstring_view ANCHOR_FORMAT{ L"{} / {}" };              // 체력바 위 글자 (현재 / 최대)
        constexpr std::wstring_view ANCHOR_PERCENT_FORMAT{ L"  ({:.2f}%)" };  // 체력바 위 남은 비율 (노란 글자)
        constexpr Core::Color PERCENT_TEXT_COLOR{ 1.0f, 0.86f, 0.28f, 1.0f }; // 남은 비율 (노랑)
        constexpr std::wstring_view SHORT_FORMAT{ L"{:.2f}" };                // 단위로 나눈 소수 두 자리
        constexpr std::wstring_view TRAILING_ZEROS{ L"0" };                   // 소수 끝 0
        constexpr wchar_t DECIMAL_POINT{ L'.' };                              // 소수점
        constexpr float SHADOW_OFFSET{ 1.0f };               // 글자 그림자 거리 (게임 글자처럼 검은 테두리 느낌)
        constexpr Core::Color GAME_TEXT_COLOR{ 1.0f, 1.0f, 1.0f, 1.0f };     // 게임 체력 글자 (흰색)
        constexpr Core::Color GAME_SHADOW_COLOR{ 0.0f, 0.0f, 0.0f, 0.85f };  // 게임 글자 그림자 (검정)
        constexpr std::array<std::array<float, 2>, 4> OUTLINE_OFFSETS{ { { -1.0f, -1.0f }, { 1.0f, -1.0f }, { -1.0f, 1.0f }, { 1.0f, 1.0f } } };   // 검은 테두리 방향 (게임 글자처럼)

        // 흰 글자 + 검은 테두리 (게임 체력바 글자 모양, 막대 무늬 위에서도 읽히게)
        void DrawGameText(Core::Renderer& renderer, std::wstring_view text, const Core::RectF& rect, const Core::TextStyle& style, const Core::Color& color = GAME_TEXT_COLOR)
        {
            for (const auto& [dx, dy] : OUTLINE_OFFSETS)                    // 네 방향
            {
                const Core::RectF outline{ rect.m_left + dx * SHADOW_OFFSET, rect.m_top + dy * SHADOW_OFFSET, rect.m_right + dx * SHADOW_OFFSET, rect.m_bottom + dy * SHADOW_OFFSET };   // 테두리 자리
                renderer.DrawString(text, outline, GAME_SHADOW_COLOR, style);   // 테두리
            }
            renderer.DrawString(text, rect, color, style);                  // 글자 (흰색 · 비율은 노랑)
        }
        constexpr Core::TextStyle HERO_STYLE{ HERO_FONT_SIZE, Core::FontWeight::BOLD };                                      // 현재 체력 (크게)
        constexpr Core::TextStyle HERO_RIGHT_STYLE{ HERO_FONT_SIZE, Core::FontWeight::BOLD, Core::TextAlign::TRAILING };     // 남은 % (크게, 오른쪽)
        constexpr Core::TextStyle DETAIL_STYLE{ DETAIL_FONT_SIZE };                                                          // 현재 / 최대
        constexpr Core::TextStyle EMPTY_STYLE{ EMPTY_FONT_SIZE };                                                            // 보스 없음 안내

    }

    void BossPanel::DrawBarReplica(Core::Renderer& renderer, const Vision::BossHealthReading& reading) const
    {
        const auto& text = *reading.m_textBounds;                                            // 게임 숫자 자리 (픽셀)
        const float top = static_cast<float>(text.m_y - Vision::BossHealthDetector::SHADE_MARGIN) * m_dipPerPixel;   // 다시 그릴 막대 위 (DIP)
        const float bottom = static_cast<float>(text.GetBottom() + Vision::BossHealthDetector::SHADE_MARGIN) * m_dipPerPixel;   // 아래
        const float left = static_cast<float>(text.m_x - Vision::BossHealthDetector::COLUMN_EXTRA) * m_dipPerPixel;   // 왼쪽
        if (reading.m_barColumns.empty())                                                    // 막대 색을 못 읽음 → 반투명 검정
        {
            renderer.FillRoundedRect(Core::RectF{ left, top, static_cast<float>(text.GetRight() + Vision::BossHealthDetector::COLUMN_EXTRA) * m_dipPerPixel, bottom },
                COVER_RADIUS, COVER_COLOR);
            return;
        }
        const auto toColor = [](const std::array<std::uint8_t, 3>& rgb) { return Core::Color{ rgb[0] / COLOR_SCALE, rgb[1] / COLOR_SCALE, rgb[2] / COLOR_SCALE, FULL_ALPHA }; };   // 0 ~ 255 → 색
        const auto isClose = [](const Vision::BarColumn& a, const Vision::BarColumn& b)      // 같은 덩어리로 칠해도 되는지
            {
                for (std::size_t channel = 0; channel < a.m_top.size(); ++channel)
                    if (std::abs(a.m_top[channel] - b.m_top[channel]) > RUN_TOLERANCE || std::abs(a.m_bottom[channel] - b.m_bottom[channel]) > RUN_TOLERANCE) return false;
                return true;
            };
        const float stepHeight = (bottom - top) / static_cast<float>(VERTICAL_STEPS);         // 한 단계 높이
        std::size_t start = 0;                                                               // 덩어리 시작 열
        while (start < reading.m_barColumns.size())                                          // 덩어리마다
        {
            std::size_t end = start + 1;                                                     // 덩어리 끝 (다음 열)
            while (end < reading.m_barColumns.size() && isClose(reading.m_barColumns[start], reading.m_barColumns[end])) ++end;   // 비슷한 열까지
            const Vision::BarColumn& run = reading.m_barColumns[start];                      // 덩어리 색
            const float runLeft = left + static_cast<float>(start) * m_dipPerPixel;          // 왼쪽
            const float runRight = left + static_cast<float>(end) * m_dipPerPixel + STEP_OVERLAP;   // 오른쪽 (조금 겹침)
            for (int step = 0; step < VERTICAL_STEPS; ++step)                                // 위 → 아래
            {
                const float amount = (static_cast<float>(step) + ANCHOR_HALF) / static_cast<float>(VERTICAL_STEPS);   // 섞는 정도
                const Core::Color upper = toColor(run.m_top);                                // 위 색
                const Core::Color lower = toColor(run.m_bottom);                             // 아래 색
                const Core::Color mixed{ upper.m_red + (lower.m_red - upper.m_red) * amount, upper.m_green + (lower.m_green - upper.m_green) * amount, upper.m_blue + (lower.m_blue - upper.m_blue) * amount, FULL_ALPHA };   // 섞은 색
                const float stepTop = top + stepHeight * static_cast<float>(step);           // 단계 위
                renderer.FillRect(Core::RectF{ runLeft, stepTop, runRight, stepTop + stepHeight + STEP_OVERLAP }, mixed);   // 칠하기
            }
            start = end;                                                                     // 다음 덩어리
        }
    }

    BossPanel::BossPanel(std::function<std::optional<Vision::BossHealthSample>()> provider)
        : OverlayPanel{ std::string{ PANEL_ID }, std::wstring{ TITLE_TEXT }, Core::SizeF{ DEFAULT_WIDTH, DEFAULT_HEIGHT }, false }   // 크기 고정 패널
        , m_provider{ std::move(provider) }   // 보스 체력 함수
    {
        SetHeight(EMPTY_HEIGHT);              // 내용 높이 (처음엔 보스 없음)
    }

    std::wstring BossPanel::FormatKoreanNumber(std::int64_t value)
    {
        struct KoreanUnit
        {
            std::int64_t m_size;          // 단위 크기
            std::wstring_view m_name;     // 단위 글자
        };
        constexpr std::array<KoreanUnit, 3> UNITS{ { { TRILLION, L"조" }, { HUNDRED_MILLION, L"억" }, { TEN_THOUSAND, L"만" } } };   // 큰 단위부터
        if (value <= 0) return std::to_wstring(std::max<std::int64_t>(value, 0));                // 0
        std::wstring text;                                                                       // 결과
        std::int64_t rest = value;                                                               // 남은 값
        for (const KoreanUnit& unit : UNITS)                                                     // 단위마다
        {
            const std::int64_t part = rest / unit.m_size;                                        // 이 단위 몫 (조는 네 자리를 넘을 수 있음)
            rest %= unit.m_size;                                                                 // 나머지
            if (part == 0) continue;                                                             // 0인 단위는 뺌
            if (!text.empty()) text += UNIT_SPACE;                                               // 단위 사이 띄어쓰기
            text += std::format(UNIT_FORMAT, part, unit.m_name);                                 // "831억"
        }
        if (rest > 0)                                                                            // 1의 자리까지
        {
            if (!text.empty()) text += UNIT_SPACE;
            text += std::to_wstring(rest);                                                       // "458"
        }
        return text;                                                                             // "831억 1912만 458"
    }

    std::wstring BossPanel::FormatShortHealth(std::int64_t value)
    {
        struct ShortUnit
        {
            std::int64_t m_size;          // 단위 크기
            std::wstring_view m_name;     // 단위 글자
        };
        constexpr std::array<ShortUnit, 3> UNITS{ { { TRILLION, L"조" }, { HUNDRED_MILLION, L"억" }, { TEN_THOUSAND, L"만" } } };   // 큰 단위부터
        for (const ShortUnit& unit : UNITS)                                                      // 가장 큰 단위 하나로
        {
            if (value < unit.m_size) continue;                                                   // 이 단위보다 작음
            const std::int64_t hundredths = value / (unit.m_size / static_cast<std::int64_t>(PERCENT_SCALE));   // 소수 둘째 자리까지 (반올림하지 않음 → 1000억에 못 미치면 999.99억)
            std::wstring text = std::format(SHORT_FORMAT, static_cast<double>(hundredths) / PERCENT_SCALE);   // "987.46"
            while (text.ends_with(TRAILING_ZEROS) && text.contains(DECIMAL_POINT)) text.pop_back();   // "1000.00" → "1000."
            if (text.ends_with(DECIMAL_POINT)) text.pop_back();                                 // "1000." → "1000"
            return text + std::wstring{ unit.m_name };                                           // "987.46억"
        }
        return std::to_wstring(std::max<std::int64_t>(value, 0));                               // 만 미만은 그대로
    }

    void BossPanel::Update(double deltaSeconds)
    {
        SetHeight(m_sample ? CARD_HEIGHT : EMPTY_HEIGHT);                                    // 내용 높이 (옮길 수 없는 패널이라 예전에 저장된 낮은 높이에 줄이 잘리지 않게 매번 맞춤)
        m_refreshElapsed += deltaSeconds;                                                    // 시간 누적
        if (m_hasSample && m_refreshElapsed < REFRESH_SECONDS) return;                       // 아직
        m_refreshElapsed = 0.0;                                                              // 초기화
        m_hasSample = true;                                                                  // 받음
        const std::optional<Vision::BossHealthSample> sample = m_provider ? m_provider() : std::nullopt;   // 체력
        m_sample = sample;                                                                   // 기록
    }

    void BossPanel::SetPixelScale(float dipPerPixel) noexcept
    {
        if (dipPerPixel > 0.0f) m_dipPerPixel = dipPerPixel;   // 배율
    }

    bool BossPanel::HandleInput(const Core::InputEvent&, bool)
    {
        return false;   // 게임 체력바에 고정 → 옮기거나 닫지 않음 (켜고 끄기는 도구 막대 · 설정 탭)
    }

    void BossPanel::Render(Core::Renderer& renderer, float backOpacity, bool isInteractive)
    {
        if (!m_sample || !m_sample->m_reading.m_textBounds)                                  // 체력바 위치를 모름
        {
            if (isInteractive) OverlayPanel::Render(renderer, backOpacity, isInteractive);   // 조작 모드에서는 안내 카드
            return;
        }
        const Vision::BossHealthReading& reading = m_sample->m_reading;                      // 체력
        const auto& text = *reading.m_textBounds;                                            // 게임 숫자 자리 (픽셀)
        const Core::RectF native{ text.m_x * m_dipPerPixel, text.m_y * m_dipPerPixel,
            (text.m_x + text.m_width) * m_dipPerPixel, (text.m_y + text.m_height) * m_dipPerPixel };   // DIP
        const float height = native.GetHeight();                                             // 숫자 높이
        const float centerX = (native.m_left + native.m_right) * ANCHOR_HALF;                       // 가운데
        const std::wstring label = std::format(ANCHOR_FORMAT, FormatShortHealth(reading.m_current), FormatShortHealth(reading.m_maximum));   // "1456.26억 / 1471.23억" (조 · 억 · 만 단위만)
        const Core::TextStyle style{ std::max(MIN_ANCHOR_FONT, height * ANCHOR_FONT_RATIO), Core::FontWeight::BOLD, Core::TextAlign::CENTER };   // 글자 모양
        const double ratio = reading.m_maximum > 0 ? static_cast<double>(reading.m_current) / static_cast<double>(reading.m_maximum) : 0.0;   // 남은 비율
        const std::wstring percent = std::format(ANCHOR_PERCENT_FORMAT, ratio * PERCENT_SCALE);   // "  (98.75%)"
        const Core::TextStyle leftStyle{ style.m_size, Core::FontWeight::BOLD, Core::TextAlign::LEADING };   // 두 조각을 이어 쓸 때 (왼쪽 맞춤)
        const float mainWidth = renderer.MeasureString(label, leftStyle, MEASURE_WIDTH).m_width;      // 체력 글자 폭
        const float percentWidth = renderer.MeasureString(percent, leftStyle, MEASURE_WIDTH).m_width; // 비율 글자 폭
        const float labelWidth = std::max(native.GetWidth(), mainWidth + percentWidth) + ANCHOR_PADDING_X * ANCHOR_SIDES;   // 글자 폭 (게임 숫자보다 좁지 않게)
        const Core::RectF labelRect{ centerX - labelWidth * ANCHOR_HALF, native.m_top - ANCHOR_PADDING_Y, centerX + labelWidth * ANCHOR_HALF, native.m_bottom + ANCHOR_PADDING_Y };   // 글자 · 바탕 자리 (게임 숫자를 모두 덮음)

        std::optional<Core::OpacityScope> fade;                                              // 요소 투명도
        if (GetAlpha() < FULL_ALPHA) fade.emplace(renderer, GetAlpha());
        DrawBarReplica(renderer, reading);                                                   // 숫자 자리에 체력바를 그대로 다시 그림 (게임 흰 숫자만 가림)
        if (isInteractive) renderer.DrawRoundedRect(labelRect, ANCHOR_RADIUS, Theme::ACCENT_COLOR, ANCHOR_BORDER_WIDTH);   // 조작 모드 표시
        const float textLeft = centerX - (mainWidth + percentWidth) * ANCHOR_HALF;           // 두 조각을 합쳐 가운데
        DrawGameText(renderer, label, Core::RectF{ textLeft, labelRect.m_top, textLeft + mainWidth + ANCHOR_PADDING_X, labelRect.m_bottom }, leftStyle);   // 현재 / 최대 (흰 글자 + 검은 테두리)
        DrawGameText(renderer, percent, Core::RectF{ textLeft + mainWidth, labelRect.m_top, textLeft + mainWidth + percentWidth + ANCHOR_PADDING_X, labelRect.m_bottom }, leftStyle, PERCENT_TEXT_COLOR);   // 남은 % (노란 글자)
    }

    bool BossPanel::IsContentAvailable() const noexcept
    {
        return m_sample.has_value();   // 보스 체력바가 보일 때만
    }

    std::wstring BossPanel::GetTitleText() const
    {
        if (m_sample && m_sample->m_reading.m_lines) return std::format(LINES_TITLE_FORMAT, *m_sample->m_reading.m_lines);   // 줄 수 포함
        return std::wstring{ TITLE_TEXT };                                                   // 기본
    }

    void BossPanel::RenderContent(Core::Renderer& renderer, const Core::RectF& content)
    {
        if (!m_sample)                                                                       // 보스 없음 (조작 모드에서만 그려짐)
        {
            const Core::RectF guide{ content.m_left, content.m_top, content.m_right, content.m_top + EMPTY_HEIGHT };   // 안내 줄
            renderer.DrawString(EMPTY_TEXT, guide, Theme::MUTED_TEXT_COLOR, FitStyle(renderer, EMPTY_TEXT, EMPTY_STYLE, guide.GetWidth()));   // 안내
            return;
        }
        const Vision::BossHealthReading& reading = m_sample->m_reading;                      // 체력
        const double ratio = reading.m_maximum > 0 ? static_cast<double>(reading.m_current) / static_cast<double>(reading.m_maximum) : 0.0;   // 남은 비율

        // 첫 줄: 현재 체력 (크게) · 남은 % (골드, 크게)
        const Core::RectF hero{ content.m_left, content.m_top, content.m_right, content.m_top + HERO_ROW_HEIGHT };   // 첫 줄
        const float heroHalf = hero.GetWidth() * ANCHOR_HALF;                                // 반씩 나눠 씀 (두 숫자가 겹치지 않게)
        const std::wstring health = FormatShortHealth(reading.m_current);                    // "987.46억"
        const std::wstring percent = std::format(PERCENT_FORMAT, ratio * PERCENT_SCALE);     // "62.41%"
        renderer.DrawString(health, Core::RectF{ hero.m_left, hero.m_top, hero.m_left + heroHalf, hero.m_bottom }, Theme::HEADER_TEXT_COLOR,   // 첫 줄 왼쪽 절반
            FitStyle(renderer, health, HERO_STYLE, heroHalf));                               // 현재 체력
        renderer.DrawString(percent, Core::RectF{ hero.m_right - heroHalf, hero.m_top, hero.m_right, hero.m_bottom }, Theme::HIGHLIGHT_TEXT_COLOR,   // 첫 줄 오른쪽 절반
            FitStyle(renderer, percent, HERO_RIGHT_STYLE, heroHalf));                        // 남은 %

        // 막대: 남은 체력
        const float barTop = hero.m_bottom + BAR_TOP_GAP;                                    // 막대 위치
        DrawMeter(renderer, Core::RectF{ content.m_left, barTop, content.m_right, barTop + BAR_HEIGHT }, ratio, Theme::HIGHLIGHT_TEXT_COLOR);   // 남은 체력

        // 현재 / 최대 체력 (1의 자리까지)
        const float exactTop = barTop + BAR_HEIGHT + BAR_BOTTOM_GAP;                         // 줄 위치
        const Core::RectF exact{ content.m_left, exactTop, content.m_right, exactTop + EXACT_ROW_HEIGHT };   // 줄
        const std::wstring exactText = std::format(HEALTH_FORMAT, FormatKoreanNumber(reading.m_current), FormatKoreanNumber(reading.m_maximum));   // "831억 1912만 458 / 1662억 ..."
        renderer.DrawString(exactText, exact, Theme::MUTED_TEXT_COLOR, FitStyle(renderer, exactText, DETAIL_STYLE, exact.GetWidth()));   // 현재 / 최대
    }
}
