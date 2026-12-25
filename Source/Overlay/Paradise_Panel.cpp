module LostArkMultiTool.Views.ParadisePanel;  // 오버레이 낙원력 패널 모듈 구현

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.NumberFormat;  // 숫자 글자 가져오기
import LostArkMultiTool.Core.Renderer;  // 렌더러 가져오기
import LostArkMultiTool.Views.OverlayPanel;  // 패널 기반 가져오기
import LostArkMultiTool.Views.Theme;  // 색 가져오기
import LostArkMultiTool.Views.ParadiseSummaryProvider;  // 트래커 요약 형식 가져오기 (트래커 매니저 전체 대신 요약 인터페이스만)

namespace LostArkMultiTool::Views  // 화면 네임스페이스 시작
{
    namespace  // 이 파일 전용 상수
    {
        constexpr float DEFAULT_WIDTH{ 280.0f };          // 기본 가로
        constexpr float DEFAULT_HEIGHT{ 200.0f };         // 기본 세로 (내용에 맞춰 다시 정함)
        constexpr float ROW_HEIGHT{ 20.0f };              // 줄 높이 (글자 14 → 줄 18.6이 들어감, 원정대가 많아도 길어지지 않게 예전과 같게)
        constexpr float FONT_SIZE{ 14.0f };               // 글자 크기
        constexpr float MIN_FONT_SIZE{ 9.0f };            // 화면보다 길어 줄을 좁힐 때 글자 크기 하한
        constexpr float LINE_HEIGHT_RATIO{ 1.34f };       // 글자 한 줄 높이 ÷ 글자 크기 (맑은 고딕 1.331)
        constexpr float SCORE_WIDTH{ 84.0f };             // 점수 자리 ("12,345,678" 72 + 여유, 이름은 그 왼쪽까지만)
        constexpr double REFRESH_SECONDS{ 1.0 };          // 요약 다시 받는 간격
        constexpr int WHOLE_DECIMALS{ 0 };                // 정수
        constexpr std::size_t MIN_ROW_COUNT{ 1 };         // 최소 줄 수 (안내 한 줄)
        constexpr std::wstring_view TITLE_TEXT{ L"낙원력 주간 현황" };                    // 기본 제목
        constexpr std::wstring_view TITLE_FORMAT{ L"낙원력 · {} (기록 {}/{})" };          // 주차 · 기록 수
        constexpr std::wstring_view NO_WEEK_TEXT{ L"낙원력 트래커에 이번 주차가 없어요" };
        constexpr std::wstring_view UNRECORDED_TEXT{ L"미기록" };                         // 아직 안 적은 캐릭터
        constexpr Core::TextStyle NOTE_STYLE{ FONT_SIZE };                                // 안내
    }

    ParadisePanel::ParadisePanel(std::function<TrackerOverlaySummary()> provider)
        : OverlayPanel{ std::string{ PANEL_ID }, std::wstring{ TITLE_TEXT }, Core::SizeF{ DEFAULT_WIDTH, DEFAULT_HEIGHT }, false }   // 크기 고정 패널
        , m_provider{ std::move(provider) }   // 요약 함수
    {
    }

    void ParadisePanel::Update(double deltaSeconds)
    {
        m_refreshElapsed += deltaSeconds;                                      // 시간 누적
        if (m_hasSummary && m_refreshElapsed < REFRESH_SECONDS) return;        // 아직 이름
        m_refreshElapsed = 0.0;                                                // 초기화
        if (m_provider) m_summary = m_provider();                              // 요약 받기
        m_hasSummary = true;                                                   // 받음
        SetHeight(static_cast<float>(std::max(m_summary.m_rows.size(), MIN_ROW_COUNT)) * ROW_HEIGHT);   // 내용에 맞춘 높이
    }

    std::wstring ParadisePanel::GetTitleText() const
    {
        if (m_summary.m_weekLabel.empty()) return std::wstring{ TITLE_TEXT };   // 주차 없음
        return std::format(TITLE_FORMAT, m_summary.m_weekLabel, m_summary.m_recordedCount, m_summary.m_rows.size());   // "낙원력 · 3주차 (기록 5/13)"
    }

    void ParadisePanel::RenderContent(Core::Renderer& renderer, const Core::RectF& content)
    {
        float y = content.m_top;                                               // 지금 줄 위쪽
        if (m_summary.m_weekLabel.empty())                                     // 주차 없음
        {
            renderer.DrawString(NO_WEEK_TEXT, Core::RectF{ content.m_left, y, content.m_right, y + ROW_HEIGHT }, Theme::CAUTION_TEXT_COLOR,   // 첫 줄 자리에 안내
                FitStyle(renderer, NO_WEEK_TEXT, NOTE_STYLE, content.GetWidth()));   // 패널 너비에 맞춰 줄임
            return;                                                            // 끝
        }
        const float fitHeight = content.GetHeight() / static_cast<float>(std::max(m_summary.m_rows.size(), MIN_ROW_COUNT));   // 모두 넣을 때 줄 높이
        const float rowHeight = std::min(ROW_HEIGHT, fitHeight);               // 작은 화면에 끌려 들어가 낮아졌으면 줄을 좁힘 (아래 캐릭터가 잘리지 않게)
        const float fontSize = std::clamp(rowHeight / LINE_HEIGHT_RATIO, MIN_FONT_SIZE, FONT_SIZE);   // 줄에 맞는 글자 크기
        const Core::TextStyle nameStyle{ fontSize };                           // 이름
        const Core::TextStyle scoreStyle{ fontSize, Core::FontWeight::BOLD, Core::TextAlign::TRAILING };   // 점수
        for (const TrackerOverlayRow& row : m_summary.m_rows)                  // 캐릭터마다
        {
            const Core::RectF line{ content.m_left, y, content.m_right, y + rowHeight };   // 줄 영역
            const bool isRecorded = row.m_score.has_value();                   // 기록했는지
            const Core::RectF nameRect{ line.m_left, line.m_top, line.m_right - SCORE_WIDTH, line.m_bottom };   // 이름 자리 (점수와 안 겹치게)
            renderer.DrawString(row.m_name, nameRect, isRecorded ? Theme::TEXT_COLOR : Theme::CAUTION_TEXT_COLOR, FitStyle(renderer, row.m_name, nameStyle, nameRect.GetWidth()));   // 이름 (미기록은 강조)
            renderer.DrawString(isRecorded ? Core::NumberFormat::FormatNumber(*row.m_score, WHOLE_DECIMALS) : std::wstring{ UNRECORDED_TEXT },
                line, isRecorded ? Theme::HIGHLIGHT_TEXT_COLOR : Theme::CAUTION_TEXT_COLOR, scoreStyle);   // 점수
            y += rowHeight;                                                    // 다음 줄
        }
    }
}
