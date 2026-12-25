module LostArkMultiTool.Views.BuffPanel;  // 오버레이 버프 타이머 패널 모듈 구현

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.Renderer;  // 렌더러 가져오기
import LostArkMultiTool.Core.TextEncoding;  // 스킬 이름 UTF-8 → 화면 글자
import LostArkMultiTool.Views.OverlayPanel;  // 패널 기반 가져오기
import LostArkMultiTool.Views.Theme;  // 색 가져오기
import LostArkMultiTool.Vision.BuffTemplates;  // 버프 종류 · 아이콘 템플릿 가져오기
import LostArkMultiTool.Vision.ScreenWatcher;  // 버프 읽기 형식 가져오기

namespace LostArkMultiTool::Views  // 화면 네임스페이스 시작
{
    namespace  // 이 파일 전용 상수
    {
        // 칸 하나의 세로 배치 (위에서부터 여백 · 아이콘 · 남은 시간 · 이름 · 막대 · 여백, 그 아래 직업 스킬 줄)
        struct BuffLayout
        {
            float m_padding{};          // 칸 위 · 아래 여백
            float m_iconSize{};         // 아이콘 크기
            float m_timeHeight{};       // 남은 시간 줄 높이
            float m_timeFontSize{};     // 남은 시간 글자 크기
            float m_nameHeight{};       // 이름 줄 높이
            float m_nameFontSize{};     // 이름 글자 크기
            float m_barHeight{};        // 남은 비율 막대 두께
            float m_skillGap{};         // 칸과 직업 스킬 줄 사이
            float m_skillHeight{};      // 직업 스킬 줄 높이
            float m_skillFontSize{};    // 직업 스킬 글자 크기

            [[nodiscard]] constexpr float GetCellHeight() const noexcept { return m_padding + m_iconSize + m_timeHeight + m_nameHeight + m_barHeight + m_padding; }   // 칸 높이
            [[nodiscard]] constexpr float GetContentHeight() const noexcept { return GetCellHeight() + m_skillGap + m_skillHeight; }                                   // 내용 높이
        };
        constexpr BuffLayout COMPACT_LAYOUT{ 2.0f, 22.0f, 24.0f, 18.0f, 15.0f, 11.0f, 3.0f, 1.0f, 16.0f, 12.0f };   // 예전에 저장한 크기 (332 × 123 그대로)
        constexpr BuffLayout ROOMY_LAYOUT{ 4.0f, 28.0f, 32.0f, 24.0f, 18.0f, 13.0f, 5.0f, 3.0f, 18.0f, 13.0f };     // 새 기본 크기 (392 × 150)
        constexpr float COMPACT_CELL_WIDTH{ 52.0f };      // 작은 칸 가로 (예전 기본)
        constexpr float ROOMY_CELL_WIDTH{ 62.0f };        // 큰 칸 가로 (새 기본, 이보다 넓히면 작은 해상도에서 딜 지분 기본 자리와 겹침)
        constexpr float COMPACT_WIDTH{ COMPACT_CELL_WIDTH * static_cast<float>(Vision::BUFF_KIND_COUNT) + OverlayPanel::SIDE_PADDING };   // 가장 좁은 가로 (332)
        constexpr float DEFAULT_WIDTH{ ROOMY_CELL_WIDTH * static_cast<float>(Vision::BUFF_KIND_COUNT) + OverlayPanel::SIDE_PADDING };     // 기본 가로 (392)
        constexpr float DEFAULT_HEIGHT{ OverlayPanel::FRAME_HEIGHT + ROOMY_LAYOUT.GetContentHeight() };                                  // 기본 세로 (150)
        constexpr float WIDTH_TOLERANCE{ 0.5f };          // 가로 비교 여유 (저장 · 계산 오차)
        constexpr float CELL_GAP{ 4.0f };                 // 칸 사이
        constexpr float CELL_RADIUS{ 6.0f };              // 칸 모서리
        constexpr float CELL_BACK_ALPHA{ 0.35f };         // 칸 바탕 불투명도
        constexpr float WARNING_BORDER{ 2.0f };           // 곧 끝나는 칸 테두리 두께
        constexpr float BAR_INSET{ 5.0f };                // 막대 좌우 여백
        constexpr float HALF{ 0.5f };                     // 절반
        constexpr float ACTIVE_OPACITY{ 1.0f };           // 걸려 있을 때 아이콘
        constexpr float INACTIVE_OPACITY{ 0.25f };        // 꺼졌을 때 아이콘 (흐리게)
        constexpr float ICON_BORDER{ 1.0f };              // 아이콘 테두리 두께
        constexpr double REFRESH_SECONDS{ 0.1 };          // 값 다시 받는 간격
        constexpr double MISSING_GRACE_SECONDS{ 0.6 };    // 새로 읽은 화면에서 이만큼 안 보이면 끝난 것으로 봄 (읽기가 늦어진 시간은 세지 않음)
        constexpr double WARNING_SECONDS{ 3.0 };          // 이 이하로 남으면 빨간 글자 · 테두리
        constexpr double TENTHS_LIMIT{ 10.0 };            // 10초 미만은 소수 한 자리
        constexpr int SECONDS_PER_MINUTE{ 60 };           // 분 → 초
        constexpr std::size_t TEMPLATE_CHANNELS{ 3 };     // 템플릿 RGB
        constexpr std::uint8_t OPAQUE_ALPHA{ 255 };       // 불투명
        constexpr std::size_t BGRA_BYTES{ 4 };            // 그림 픽셀 바이트 (B · G · R · A)
        constexpr std::size_t SOURCE_RED{ 0 };            // 템플릿 R 위치
        constexpr std::size_t SOURCE_GREEN{ 1 };          // 템플릿 G 위치
        constexpr std::size_t SOURCE_BLUE{ 2 };           // 템플릿 B 위치
        constexpr std::size_t TARGET_BLUE{ 0 };           // 그림 B 위치
        constexpr std::size_t TARGET_GREEN{ 1 };          // 그림 G 위치
        constexpr std::size_t TARGET_RED{ 2 };            // 그림 R 위치
        constexpr std::size_t TARGET_ALPHA{ 3 };          // 그림 A 위치
        constexpr std::uint64_t ICON_VERSION{ 1 };        // 아이콘 그림 버전 (바뀌지 않음)
        constexpr std::wstring_view TITLE_TEXT{ L"버프 타이머" };   // 제목
        constexpr std::wstring_view TITLE_JOB_FORMAT{ L"버프 타이머 · {}" };   // 제목 + 서폿 직업
        constexpr std::wstring_view JOB_SEPARATOR{ L" · " };       // 직업 · 스킬 구분
        constexpr std::wstring_view SKILL_ITEM_FORMAT{ L"{} {}" };  // "해그리기 6.0"
        constexpr std::wstring_view NO_SKILL_TEXT{ L"서폿 직업 스킬 버프 없음" };   // 직업 스킬 줄이 비었을 때
        constexpr std::wstring_view INACTIVE_TEXT{ L"-" };          // 꺼짐
        constexpr std::wstring_view ACTIVE_UNKNOWN_TEXT{ L"●" };    // 걸려 있는데 남은 시간을 못 읽음
        constexpr std::array<std::wstring_view, Vision::BUFF_KIND_COUNT> LABELS{ L"암수", L"아드로핀", L"초각성기", L"초각 스킬", L"공증", L"아덴" };   // 칸 이름 (BuffKind 순서)

        // 지금 가로에 맞는 배치 (저장된 크기가 작으면 작은 칸)
        [[nodiscard]] const BuffLayout& SelectLayout(float panelWidth) noexcept
        {
            return panelWidth >= DEFAULT_WIDTH - WIDTH_TOLERANCE ? ROOMY_LAYOUT : COMPACT_LAYOUT;   // 새 기본 가로면 큰 칸
        }

        // 남은 시간 글자 ("4:32" · "17" · "2.4")
        [[nodiscard]] std::wstring FormatRemaining(double seconds)
        {
            if (seconds >= SECONDS_PER_MINUTE)                                        // 1분 이상
            {
                const int total = static_cast<int>(seconds);                          // 정수 초
                return std::format(L"{}:{:02}", total / SECONDS_PER_MINUTE, total % SECONDS_PER_MINUTE);
            }
            if (seconds >= TENTHS_LIMIT) return std::format(L"{}", static_cast<int>(seconds));   // 10초 이상
            return std::format(L"{:.1f}", seconds);                                   // 10초 미만
        }

        // 종류 → 칸 번호
        [[nodiscard]] std::size_t ToIndex(Vision::BuffKind kind) noexcept
        {
            return static_cast<std::size_t>(kind);                                    // 열거 순서 = 칸 순서
        }
    }

    BuffPanel::BuffPanel(std::function<std::optional<Vision::BuffSample>()> provider)
        : OverlayPanel{ std::string{ PANEL_ID }, std::wstring{ TITLE_TEXT }, Core::SizeF{ DEFAULT_WIDTH, DEFAULT_HEIGHT }, false }   // 크기 고정 패널
        , m_provider{ std::move(provider) }                                           // 값 함수
    {
        std::array<bool, Vision::BUFF_KIND_COUNT> isMade{};                           // 그림을 만든 종류
        for (const Vision::BuffIconTemplate& pattern : Vision::GetBuffIcons())        // 템플릿마다 (종류마다 첫 템플릿)
        {
            const std::size_t index = ToIndex(pattern.m_kind);                        // 칸
            if (index >= m_icons.size() || isMade[index]) continue;                   // 이미 만듦
            isMade[index] = true;
            Core::ImageData& image = m_icons[index];                                  // 그림
            image.m_width = pattern.m_width;
            image.m_height = pattern.m_height;
            image.m_version = ICON_VERSION;
            image.m_pixels.resize(static_cast<std::size_t>(pattern.m_width) * pattern.m_height * BGRA_BYTES);
            for (std::size_t pixel = 0; pixel < static_cast<std::size_t>(pattern.m_width) * pattern.m_height; ++pixel)
            {
                const std::size_t source = pixel * TEMPLATE_CHANNELS;                // RGB 위치
                const std::size_t target = pixel * BGRA_BYTES;       // BGRA 위치
                image.m_pixels[target + TARGET_BLUE] = pattern.m_rgb[source + SOURCE_BLUE];     // B
                image.m_pixels[target + TARGET_GREEN] = pattern.m_rgb[source + SOURCE_GREEN];   // G
                image.m_pixels[target + TARGET_RED] = pattern.m_rgb[source + SOURCE_RED];       // R
                image.m_pixels[target + TARGET_ALPHA] = OPAQUE_ALPHA;                           // A
            }
        }
    }

    void BuffPanel::Update(double deltaSeconds)
    {
        const Core::RectF bounds = GetUserBounds();                                   // 사용자 위치 (화면 안으로 끌어온 값이 아닌 저장 값)
        const float width = std::clamp(bounds.GetWidth(), COMPACT_WIDTH, DEFAULT_WIDTH);   // 가로는 저장 값 그대로 (칸 6개가 안 들어가는 예전의 더 좁은 크기만 넓힘)
        if (bounds.GetWidth() != width) SetBounds(Core::RectF{ bounds.m_left, bounds.m_top, bounds.m_left + width, bounds.m_bottom });   // 왼쪽 위는 그대로 두고 가로만 맞춤
        SetHeight(SelectLayout(width).GetContentHeight());                            // 내용 높이 (그 가로의 배치에 맞춤, 잘리지 않게 매번)
        m_refreshElapsed += deltaSeconds;                                             // 시간 누적
        if (m_refreshElapsed < REFRESH_SECONDS) return;                               // 아직
        m_refreshElapsed = 0.0;                                                       // 초기화
        const auto sample = m_provider ? m_provider() : std::nullopt;                 // 마지막 읽기
        if (sample && sample->m_capturedAt != m_lastSampleAt)                         // 새로 읽은 값
        {
            m_lastSampleAt = sample->m_capturedAt;                                    // 반영 기록
            std::array<std::optional<double>, Vision::BUFF_KIND_COUNT> seconds{};     // 이번 읽기의 종류별 남은 시간 (같은 종류가 둘이면 긴 쪽)
            std::array<bool, Vision::BUFF_KIND_COUNT> isSeen{};                       // 이번에 본 종류
            for (const Vision::BuffIcon& icon : sample->m_reading.m_icons)           // 직업 스킬 버프
            {
                if (!icon.m_skillIndex) continue;
                BuffTrack& track = m_skillTracks[*icon.m_skillIndex];                 // 그 스킬 상태
                if (!track.m_isActive) { track.m_seconds.reset(); track.m_fullSeconds = 0.0; }   // 새로 걸림
                track.m_isActive = true;
                track.m_seenAt = sample->m_capturedAt;
                if (icon.m_seconds) { track.m_seconds = icon.m_seconds; track.m_fullSeconds = std::max(track.m_fullSeconds, *icon.m_seconds); track.m_readAt = sample->m_capturedAt; }   // 읽은 시간 · 막대 기준(가장 길게 읽은 시간) · 읽은 시각 기록
            }
            for (const Vision::BuffIcon& icon : sample->m_reading.m_icons)
            {
                const std::size_t index = ToIndex(icon.m_kind);                       // 칸
                if (index >= m_tracks.size()) continue;
                isSeen[index] = true;                                                 // 봄
                if (icon.m_seconds && (!seconds[index] || *icon.m_seconds > *seconds[index])) seconds[index] = icon.m_seconds;   // 긴 쪽
            }
            for (std::size_t index = 0; index < m_tracks.size(); ++index)
            {
                BuffTrack& track = m_tracks[index];                                   // 상태
                if (!isSeen[index]) continue;                                         // 안 보임 (아래에서 끝 처리)
                if (!track.m_isActive) { track.m_seconds.reset(); track.m_fullSeconds = 0.0; }   // 새로 걸림 → 지난 시간 버림
                track.m_isActive = true;                                              // 걸려 있음
                track.m_seenAt = sample->m_capturedAt;                                // 본 시각
                if (seconds[index]) { track.m_seconds = seconds[index]; track.m_fullSeconds = std::max(track.m_fullSeconds, *seconds[index]); track.m_readAt = sample->m_capturedAt; }   // 읽은 시간 (못 읽었으면 지난 값으로 계속 줄임)
            }
        }
        if (!sample)                                                                  // 감시가 멈춤 · 오래됨 → 모두 끝
        {
            for (BuffTrack& track : m_tracks) track.m_isActive = false;
            m_skillTracks.clear();
        }
        // 지금 시각이 아니라 마지막으로 읽은 화면 시각과 견줌 (다른 인식이 길어져 읽기가 늦어도 걸려 있는 버프를 끄지 않게)
        const auto isMissing = [this](const BuffTrack& track)                         // 새로 읽은 화면에 없는지
            { return std::chrono::duration<double>(m_lastSampleAt - track.m_seenAt).count() > MISSING_GRACE_SECONDS; };   // 마지막 화면보다 0.6초 넘게 전에 본 버프면 없음
        for (BuffTrack& track : m_tracks)                                             // 안 보이면 끝
            if (track.m_isActive && isMissing(track)) track.m_isActive = false;   // 걸려 있던 칸을 끔
        std::erase_if(m_skillTracks, [&isMissing](const auto& entry) { return isMissing(entry.second); });   // 직업 스킬도 안 보이면 지움
    }

    bool BuffPanel::IsContentAvailable() const noexcept
    {
        return !m_skillTracks.empty() || std::ranges::any_of(m_tracks, [](const BuffTrack& track) { return track.m_isActive; });   // 하나라도 걸려 있음
    }

    std::optional<double> BuffPanel::GetRemaining(const BuffTrack& track) const
    {
        if (!track.m_seconds) return std::nullopt;                                    // 못 읽음
        const double elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - track.m_readAt).count();   // 읽은 뒤 지난 시간
        return std::max(0.0, *track.m_seconds - elapsed);                             // 지금 남은 시간
    }

    void BuffPanel::RenderContent(Core::Renderer& renderer, const Core::RectF& content)
    {
        const BuffLayout& layout = SelectLayout(content.GetWidth() + SIDE_PADDING);   // 가로에 맞는 배치
        const float cellWidth = content.GetWidth() / static_cast<float>(m_tracks.size());   // 칸 가로
        for (std::size_t index = 0; index < m_tracks.size(); ++index)                 // 칸마다
        {
            const BuffTrack& track = m_tracks[index];                                 // 상태
            const float left = content.m_left + cellWidth * static_cast<float>(index);   // 칸 왼쪽
            const float right = left + cellWidth;                                     // 칸 오른쪽
            const auto remaining = track.m_isActive ? GetRemaining(track) : std::nullopt;   // 남은 시간
            const bool isWarning = remaining && *remaining <= WARNING_SECONDS;        // 곧 끝남
            const Core::RectF cell{ left + CELL_GAP * HALF, content.m_top, right - CELL_GAP * HALF, content.m_top + layout.GetCellHeight() };   // 칸 바탕
            renderer.FillRoundedRect(cell, CELL_RADIUS, Core::WithAlpha(Theme::PANEL_BORDER_COLOR, CELL_BACK_ALPHA));   // 옅은 바탕
            if (isWarning)                                                            // 곧 끝남 → 칸 전체 빨강 테두리 (선이 칸 밖으로 안 나가게 반 두께 안쪽)
                renderer.DrawRoundedRect(Core::RectF{ cell.m_left + WARNING_BORDER * HALF, cell.m_top + WARNING_BORDER * HALF, cell.m_right - WARNING_BORDER * HALF, cell.m_bottom - WARNING_BORDER * HALF },   // 테두리 두께의 절반만큼 안쪽
                    CELL_RADIUS, Theme::ALERT_TEXT_COLOR, WARNING_BORDER);   // 빨간 테두리

            const float iconLeft = left + (cellWidth - layout.m_iconSize) * HALF;     // 아이콘 왼쪽 (가운데)
            const float iconTop = content.m_top + layout.m_padding;                   // 아이콘 위
            const Core::RectF iconRect{ iconLeft, iconTop, iconLeft + layout.m_iconSize, iconTop + layout.m_iconSize };   // 아이콘 칸
            if (!m_icons[index].m_pixels.empty())                                     // 그림
                renderer.DrawImage(m_icons[index], iconRect, track.m_isActive ? ACTIVE_OPACITY : INACTIVE_OPACITY);
            renderer.DrawRect(iconRect, track.m_isActive ? (isWarning ? Theme::ALERT_TEXT_COLOR : Theme::TOTAL_TEXT_COLOR) : Theme::GRID_LINE_COLOR, ICON_BORDER);   // 테두리

            const Core::RectF timeRect{ left, iconRect.m_bottom, right, iconRect.m_bottom + layout.m_timeHeight };   // 남은 시간 줄
            std::wstring timeText{ INACTIVE_TEXT };                                   // 꺼짐
            if (track.m_isActive) timeText = remaining ? FormatRemaining(*remaining) : std::wstring{ ACTIVE_UNKNOWN_TEXT };   // 남은 시간 · 걸려 있음
            const Core::Color timeColor = !track.m_isActive ? Theme::MUTED_TEXT_COLOR : (isWarning ? Theme::ALERT_TEXT_COLOR : Theme::HEADER_TEXT_COLOR);
            const Core::TextStyle timeStyle{ layout.m_timeFontSize, Core::FontWeight::BOLD, Core::TextAlign::CENTER };   // 가장 큰 글자
            renderer.DrawString(timeText, timeRect, timeColor, FitStyle(renderer, timeText, timeStyle, cellWidth - CELL_GAP));   // 남은 시간

            const Core::RectF labelRect{ left, timeRect.m_bottom, right, timeRect.m_bottom + layout.m_nameHeight };   // 이름 줄
            const Core::TextStyle nameStyle{ layout.m_nameFontSize, Core::FontWeight::NORMAL, Core::TextAlign::CENTER };   // 이름
            renderer.DrawString(LABELS[index], labelRect, track.m_isActive ? Theme::TEXT_COLOR : Theme::MUTED_TEXT_COLOR, nameStyle);   // 이름

            const Core::RectF bar{ cell.m_left + BAR_INSET, labelRect.m_bottom, cell.m_right - BAR_INSET, labelRect.m_bottom + layout.m_barHeight };   // 남은 비율 막대
            const double ratio = remaining && track.m_fullSeconds > 0.0 ? *remaining / track.m_fullSeconds : 0.0;   // 남은 비율 (모르면 빈 막대)
            DrawMeter(renderer, bar, ratio, isWarning ? Theme::ALERT_TEXT_COLOR : Theme::ACCENT_COLOR);   // 막대
        }

        // 서폿 직업 스킬 버프 줄 ("해그리기 6.0 · 몽중백화원 9.0")
        const float skillTop = content.m_top + layout.GetCellHeight() + layout.m_skillGap;   // 줄 위치
        const Core::RectF skillRect{ content.m_left, skillTop, content.m_right, skillTop + layout.m_skillHeight };   // 칸 아래 전체 너비 한 줄
        const auto skills = Vision::GetBuffSkills();                                  // 스킬 목록
        std::wstring line;                                                            // 줄 글자
        for (const auto& [skillIndex, track] : m_skillTracks)
        {
            if (skillIndex >= skills.size()) continue;
            const auto remaining = GetRemaining(track);                               // 남은 시간
            if (!line.empty()) line += JOB_SEPARATOR;
            line += std::format(SKILL_ITEM_FORMAT, Core::TextEncoding::UTF8ToWide(skills[skillIndex].m_skill),
                remaining ? FormatRemaining(*remaining) : std::wstring{ ACTIVE_UNKNOWN_TEXT });
        }
        const std::wstring_view skillText = line.empty() ? NO_SKILL_TEXT : std::wstring_view{ line };   // 보일 글자
        const Core::TextStyle skillStyle{ layout.m_skillFontSize, Core::FontWeight::BOLD, Core::TextAlign::CENTER };   // 직업 스킬 줄 글꼴
        renderer.DrawString(skillText, skillRect, line.empty() ? Theme::MUTED_TEXT_COLOR : Theme::HIGHLIGHT_TEXT_COLOR,   // 스킬이 없으면 흐리게, 있으면 골드
            FitStyle(renderer, skillText, skillStyle, skillRect.GetWidth()));         // 여러 스킬이 겹쳐 길면 줄여서 다 보이게
    }

    std::wstring BuffPanel::GetTitleText() const
    {
        const auto skills = Vision::GetBuffSkills();                                  // 스킬 목록
        std::vector<std::string_view> jobs;                                           // 보인 서폿 직업 (겹치지 않게)
        for (const auto& [skillIndex, track] : m_skillTracks)
            if (skillIndex < skills.size() && std::ranges::find(jobs, skills[skillIndex].m_job) == jobs.end()) jobs.push_back(skills[skillIndex].m_job);
        if (jobs.empty()) return std::wstring{ TITLE_TEXT };                          // 직업 모름
        std::wstring names;                                                           // "도화가 · 바드"
        for (const std::string_view job : jobs)
        {
            if (!names.empty()) names += JOB_SEPARATOR;
            names += Core::TextEncoding::UTF8ToWide(job);
        }
        return std::format(TITLE_JOB_FORMAT, names);
    }
}
