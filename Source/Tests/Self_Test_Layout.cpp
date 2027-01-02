module LostArkMultiTool.Core.SelfTest.Checks;  // 자체 검사 · v1.20.0 옮긴 탭 배치

import std;  // 표준 라이브러리
import LostArkMultiTool.Core.SelfTest.Support;  // 검사 공통 도구 (Reporter · 가짜 운영체제)
import LostArkMultiTool.Core.Input;  // 휠 이벤트
import LostArkMultiTool.Core.Platform;  // 화면 생성에 넘기는 운영체제
import LostArkMultiTool.Core.Renderer;  // 가짜 렌더러의 기반
import LostArkMultiTool.Models.BoundGemData;  // 귀속 젬 행 수
import LostArkMultiTool.Models.GemCatalog;  // 보석 목록
import LostArkMultiTool.Models.MarketItem;  // 주문서 원본 값
import LostArkMultiTool.Services.EnchantScrollSearchService;  // 주문서 한 페이지
import LostArkMultiTool.Views.AccessoryFinderView;  // 주문서 탭
import LostArkMultiTool.Views.ArkGemFinderView;  // 젬 탭
import LostArkMultiTool.Views.CombatSimulatorView;  // 전투력 탭
import LostArkMultiTool.Models.RefinePlan;  // 재련 슬롯
import LostArkMultiTool.Views.CombatPhaseEditor;  // 각인 · 아크 그리드 카드 행 (실제 글자)
import LostArkMultiTool.Core.CombatPhaseModel;  // 카드 행을 만드는 시험 상태
import LostArkMultiTool.Models.CombatExtraState;  // 코어 등급
import LostArkMultiTool.Views.DX11Renderer;  // 실제 글꼴 너비 재기
import LostArkMultiTool.Views.OverlayWindow;  // 숨은 창 (렌더러 생성용)
import LostArkMultiTool.Views.EngravingFinderView;  // 유각 탭
import LostArkMultiTool.Views.FinderViewBase;  // 그리기 · 입력 공통 바탕
import LostArkMultiTool.Views.FrontierRewardView;  // 가디언 프론티어 보상 탭
import LostArkMultiTool.Models.FrontierRewardData;  // 가장 긴 품목 이름
import LostArkMultiTool.Views.GemFinderView;  // 보석 탭
import LostArkMultiTool.Views.PageLayout;  // 카드 모서리 · 여백 · 그래프 자리
import LostArkMultiTool.Views.RefineBookFinderView;  // 강화책 탭
import LostArkMultiTool.Views.RefineSimulatorView;  // 재련 탭
import LostArkMultiTool.Services.CombatEfficiency;  // 재련 순위 항목
import LostArkMultiTool.Views.CombatSimulatorDisplay;  // 순위 화면 행
import LostArkMultiTool.Views.Theme;  // 카드 바탕색
import LostArkMultiTool.Views.UI.LineChart;  // 그래프 점

namespace LostArkMultiTool::Core::SelfTest  // 자체 검사 네임스페이스
{
    namespace  // 이 파일에서만 쓰는 상수 · 도우미
    {
        constexpr float TAB_CONTENT_LEFT{ 188.0f };      // 본문 왼쪽 (왼쪽 메뉴 뒤)
        constexpr float TAB_CONTENT_TOP{ 140.0f };       // 본문 위 (머리말 뒤)
        constexpr float TAB_EDGE_TOLERANCE{ 0.5f };      // 소수 계산 허용 오차
        constexpr float TAB_FAR_NOTCHES{ 1000.0f };      // 끝까지 굴리는 휠 칸 수
        constexpr float TAB_PROBE_INSET{ 2.0f };         // 부품이 없는 여백 안 좌표
        constexpr float TAB_THUMB_MAX_WIDTH{ 8.0f };     // 이보다 좁은 둥근 사각형은 스크롤 막대
        constexpr std::array<float, 4> TAB_WIDTHS{ 916.0f, 1100.0f, 1350.0f, 1440.0f };   // 본문 폭 (여백 포함, 916 = 최소 창)
        constexpr std::array<float, 2> TAB_HEIGHTS{ 600.0f, 900.0f };            // 본문 높이
        constexpr std::size_t TAB_TREND_COUNT{ 5 };      // 그래프 · 추이 선에 넣는 점 수

        // ===== 배치 검사용 가짜 렌더러 (그리지 않고 보이는 영역 · 글자 · 카드 바탕만 기록) =====
        class TabProbeRenderer final : public Core::Renderer   // 영역 기록용 렌더러
        {
        public:   // 공개 영역
            // 그리기 한 번의 기록
            struct Mark   // 기록 한 건
            {
                Core::RectF m_rect;       // 잘라 낸 뒤 보이는 영역
                std::wstring m_text;      // 글자 (도형이면 빈 글자)
                bool m_isRounded{};       // 둥근 사각형 채우기인지
                bool m_isCard{};          // 카드 모서리 · 카드 바탕색인지
                Core::TextStyle m_style{};   // 글자 모양 (글자일 때)
                [[nodiscard]] bool IsSame(const Mark& other) const noexcept   // 같은 그리기인지
                {
                    return m_rect == other.m_rect && m_text == other.m_text && m_isRounded == other.m_isRounded;   // 영역 · 글자 · 종류
                }
            };

            [[nodiscard]] float GetWidth() const noexcept override { return PROBE_SIZE; }    // 화면 너비 (넉넉히)
            [[nodiscard]] float GetHeight() const noexcept override { return PROBE_SIZE; }   // 화면 높이 (넉넉히)
            void Clear(const Core::Color&) override {}                                       // 사용 안 함
            void FillRect(const Core::RectF& rect, const Core::Color&) override { Add(rect); }          // 사각형 채우기
            void DrawRect(const Core::RectF& rect, const Core::Color&, float) override { Add(rect); }   // 사각형 테두리
            void FillRoundedRect(const Core::RectF& rect, float radius, const Core::Color& color) override   // 둥근 사각형 (카드 후보)
            {
                const Core::Color& card{ Views::Theme::CARD_BACK_COLOR };   // 카드 바탕색
                const bool isCard{ radius == Views::PageLayout::CARD_RADIUS && color.m_red == card.m_red && color.m_green == card.m_green   // 카드 모서리 · 바탕색 비교
                    && color.m_blue == card.m_blue && color.m_alpha == card.m_alpha };   // 카드 모양인지
                Add(rect, {}, true, isCard);   // 기록
            }
            void DrawRoundedRect(const Core::RectF& rect, float, const Core::Color&, float) override { Add(rect); }   // 둥근 테두리
            void DrawLine(float startX, float startY, float endX, float endY, const Core::Color&, float) override     // 선
            {
                Add(Core::RectF{ std::min(startX, endX), std::min(startY, endY), std::max(startX, endX), std::max(startY, endY) });   // 선을 감싸는 영역
            }
            void DrawDashedLine(float startX, float startY, float endX, float endY, const Core::Color& color, float strokeWidth) override   // 점선
            {
                DrawLine(startX, startY, endX, endY, color, strokeWidth);   // 선과 같게 기록
            }
            void FillEllipse(const Core::PointF& center, float radiusX, float radiusY, const Core::Color&) override { AddEllipse(center, radiusX, radiusY); }          // 원 채우기
            void DrawEllipse(const Core::PointF& center, float radiusX, float radiusY, const Core::Color&, float) override { AddEllipse(center, radiusX, radiusY); }   // 원 테두리
            void DrawCurve(const Core::PointF&, std::span<const Core::BezierSegment>, const Core::Color&, float) override {}   // 사용 안 함
            void FillCurveArea(const Core::PointF&, std::span<const Core::BezierSegment>, float, float, const Core::Color&, const Core::Color&) override {}   // 사용 안 함
            void DrawString(std::wstring_view text, const Core::RectF& rect, const Core::Color&, const Core::TextStyle& style) override   // 글자
            {
                const std::size_t before{ m_marks.size() };   // 기록 전 수
                Add(rect, text);                              // 보이는 영역 기록
                if (m_marks.size() > before) m_marks.back().m_style = style;   // 보였으면 글자 모양도
            }
            Core::Renderer* m_realRenderer{};   // 있으면 글자 크기를 실제 글꼴로 잼 (없으면 어림)
            [[nodiscard]] Core::SizeF MeasureString(std::wstring_view text, const Core::TextStyle& style, float maxWidth) override   // 글자 크기
            {
                if (m_realRenderer != nullptr) return m_realRenderer->MeasureString(text, style, maxWidth);   // 실제 글꼴
                return Core::SizeF{ PROBE_CHARACTER_WIDTH * static_cast<float>(text.size()), PROBE_LINE_HEIGHT };   // 글자 수 × 고정 폭
            }
            [[nodiscard]] std::vector<float> MeasureCaretPositions(std::wstring_view text, const Core::TextStyle& style) override   // 커서 위치
            {
                if (m_realRenderer != nullptr) return m_realRenderer->MeasureCaretPositions(text, style);   // 실제 글꼴 (입력칸 글자 영역이 이 값으로 정해짐)
                std::vector<float> positions(text.size() + 1);   // 글자 경계 수
                for (std::size_t index{}; index < positions.size(); ++index) positions[index] = PROBE_CHARACTER_WIDTH * static_cast<float>(index);   // 고정 폭
                return positions;   // 경계 목록
            }
            void DrawImage(const Core::ImageData&, const Core::RectF& rect, float) override { Add(rect); }   // 그림
            void PushClip(const Core::RectF& rect) override { m_clips.push_back(m_clips.empty() ? rect : Intersect(m_clips.back(), rect)); }   // 표 안 자르기
            void PopClip() override { if (!m_clips.empty()) m_clips.pop_back(); }   // 자르기 끝
            void PushOpacity(float) override {}             // 사용 안 함
            void PopOpacity() override {}                   // 사용 안 함

            std::vector<Mark> m_marks;   // 그리기 기록

        private:   // 내부 영역
            static constexpr float PROBE_SIZE{ 4000.0f };            // 가짜 화면 크기
            static constexpr float PROBE_CHARACTER_WIDTH{ 7.0f };    // 글자 하나 폭 (어림)
            static constexpr float PROBE_LINE_HEIGHT{ 16.0f };       // 글자 높이 (어림)
            [[nodiscard]] static Core::RectF Intersect(const Core::RectF& first, const Core::RectF& second) noexcept   // 겹치는 영역
            {
                return Core::RectF{ std::max(first.m_left, second.m_left), std::max(first.m_top, second.m_top),   // 겹치는 왼쪽 · 위
                    std::min(first.m_right, second.m_right), std::min(first.m_bottom, second.m_bottom) };   // 네 변
            }
            void Add(const Core::RectF& rect, std::wstring_view text = {}, bool isRounded = false, bool isCard = false)   // 보이는 부분만 기록
            {
                Core::RectF visible{ rect };   // 보이는 영역
                if (!m_clips.empty())   // 자르는 중
                {
                    visible = Intersect(rect, m_clips.back());   // 잘라 냄
                    if (visible.m_left > visible.m_right || visible.m_top > visible.m_bottom) return;   // 안 보임
                }
                m_marks.push_back(Mark{ visible, std::wstring{ text }, isRounded, isCard });   // 기록
            }
            void AddEllipse(const Core::PointF& center, float radiusX, float radiusY)          // 원을 감싸는 영역 기록
            {
                Add(Core::RectF{ center.m_x - radiusX, center.m_y - radiusY, center.m_x + radiusX, center.m_y + radiusY });   // 영역
            }
            std::vector<Core::RectF> m_clips;   // 자르기 영역 쌓임
        };

        using TabMarks = std::vector<TabProbeRenderer::Mark>;   // 한 화면의 기록
        using TabFactory = std::function<std::unique_ptr<Views::FinderViewBase>(Core::Platform&)>;   // 데이터를 채운 화면 만들기
        // 탭마다 더 보는 것: (폭, 처음 화면, 카드 목록) → 어긋난 내용 (정상이면 빈 글자)
        using TabExtra = std::function<std::string(float, const TabMarks&, const std::vector<Core::RectF>&)>;   // 탭 전용 확인 함수

        // 카드 목록 (그래프 바탕은 카드와 모양이 같아서, 다른 카드의 그래프 자리와 똑같은 것은 뺌)
        [[nodiscard]] std::vector<Core::RectF> GetTabCards(const TabMarks& marks)   // 카드 고르기
        {
            std::vector<Core::RectF> candidates;   // 카드 모양 전부
            for (const TabProbeRenderer::Mark& mark : marks) if (mark.m_isCard) candidates.push_back(mark.m_rect);   // 고르기
            std::vector<Core::RectF> cards;   // 결과
            for (const Core::RectF& rect : candidates)   // 하나씩
            {
                const bool isChartBack{ std::ranges::any_of(candidates, [&rect](const Core::RectF& owner) { return Views::PageLayout::GetChartBounds(owner) == rect; }) };   // 그래프 바탕인지
                if (!isChartBack) cards.push_back(rect);   // 카드만
            }
            return cards;   // 카드 목록
        }

        // 제목 글자가 든 카드 (없으면 nullopt)
        [[nodiscard]] std::optional<Core::RectF> FindTabCard(const TabMarks& marks, const std::vector<Core::RectF>& cards, std::wstring_view title)   // 제목으로 카드 찾기
        {
            const auto mark{ std::ranges::find(marks, title, &TabProbeRenderer::Mark::m_text) };   // 제목 글자
            if (mark == marks.end()) return std::nullopt;   // 제목 없음
            for (const Core::RectF& card : cards)   // 카드마다
            {
                if (card.m_left < mark->m_rect.m_left && mark->m_rect.m_left < card.m_right && card.m_top <= mark->m_rect.m_top && mark->m_rect.m_top < card.m_bottom) return card;   // 제목이 든 카드
            }
            return std::nullopt;   // 못 찾음
        }

        // 탭 하나의 공통 배치 검사: 폭 · 높이마다 카드 안 겹침 · 좌우 안 넘침 · 휠 끝까지 → 처음으로
        void CheckTabLayout(Reporter& reporter, std::string_view tabName, std::size_t cardCount, const TabFactory& makeView, const TabExtra& checkExtra = {})   // 공통 배치 검사 본체
        {
            bool isApart{ true };       // 카드 수 · 겹침
            bool isInside{ true };      // 좌우가 본문 안 · 뒤집힘 없음
            bool isScroll{ true };      // 휠 스크롤
            bool isExtra{ true };       // 탭 전용 확인
            std::string apartDetail, insideDetail, scrollDetail, extraDetail;   // 처음 어긋난 곳
            int scrolledCases{};        // 스크롤이 생긴 경우 수
            const auto fail{ [](bool& isPassed, std::string& detail, std::string text) { if (isPassed) detail = std::move(text); isPassed = false; } };   // 처음 실패만 기록
            FakeClipboardPlatform platform{ L"" };   // 가짜 운영체제

            for (const float width : TAB_WIDTHS)       // 본문 폭마다
            {
                for (const float height : TAB_HEIGHTS)   // 본문 높이마다
                {
                    const std::string where{ std::format("{} {:.0f}x{:.0f}", tabName, width, height) };   // 경우 이름
                    const std::unique_ptr<Views::FinderViewBase> view{ makeView(platform) };   // 화면
                    const Core::RectF area{ TAB_CONTENT_LEFT, TAB_CONTENT_TOP, TAB_CONTENT_LEFT + width, TAB_CONTENT_TOP + height };   // 본문
                    const auto draw{ [&view, &area] { TabProbeRenderer renderer; view->Render(renderer, area); return std::move(renderer.m_marks); } };   // 한 번 그리기
                    const auto wheel{ [&view, &area](float notches) { return view->HandleInput(Core::InputEvent{ Core::MouseWheelEvent{ area.m_left + TAB_PROBE_INSET, area.m_top + TAB_PROBE_INSET, notches } }); } };   // 여백에서 휠
                    const auto isSameDraw{ [](const TabMarks& first, const TabMarks& second) {   // 같은 화면인지
                        return std::ranges::equal(first, second, [](const TabProbeRenderer::Mark& left, const TabProbeRenderer::Mark& right) { return left.IsSame(right); }); } };   // 하나씩 비교
                    const auto getBottom{ [](const TabMarks& marks) {   // 내용의 아래 끝 (스크롤 막대 제외)
                        float bottom{};   // 가장 아래
                        for (const TabProbeRenderer::Mark& mark : marks) if (!(mark.m_isRounded && mark.m_rect.m_right - mark.m_rect.m_left < TAB_THUMB_MAX_WIDTH)) bottom = std::max(bottom, mark.m_rect.m_bottom);   // 갱신
                        return bottom; } };   // 아래 끝
                    const auto checkInside{ [&](const TabMarks& marks, std::string_view moment) {   // 좌우 · 뒤집힘
                        for (const TabProbeRenderer::Mark& mark : marks)   // 기록마다
                        {
                            const Core::RectF& rect{ mark.m_rect };   // 영역
                            if (rect.m_left >= area.m_left - TAB_EDGE_TOLERANCE && rect.m_right <= area.m_right + TAB_EDGE_TOLERANCE   // 본문 좌우 안인지
                                && rect.m_left <= rect.m_right + TAB_EDGE_TOLERANCE && rect.m_top <= rect.m_bottom + TAB_EDGE_TOLERANCE) continue;   // 정상
                            fail(isInside, insideDetail, std::format("{} {} · {:.1f},{:.1f},{:.1f},{:.1f} (본문 {:.0f} ~ {:.0f})", where, moment,   // 처음 벗어난 곳 기록
                                rect.m_left, rect.m_top, rect.m_right, rect.m_bottom, area.m_left, area.m_right));   // 처음 벗어난 것
                        }
                    } };   // 람다 끝

                    const TabMarks first{ draw() };   // 처음 화면
                    checkInside(first, "처음");   // 좌우 검사

                    const std::vector<Core::RectF> cards{ GetTabCards(first) };   // 카드
                    if (cards.size() != cardCount) fail(isApart, apartDetail, std::format("{} 카드 {}장 (기대 {})", where, cards.size(), cardCount));   // 카드 수
                    for (std::size_t one{}; one < cards.size(); ++one)   // 카드 하나씩
                    {
                        for (std::size_t two{ one + 1 }; two < cards.size(); ++two)   // 나머지와 비교
                        {
                            const Core::RectF& a{ cards[one] };   // 앞 카드
                            const Core::RectF& b{ cards[two] };   // 뒤 카드
                            if (a.m_left < b.m_right - TAB_EDGE_TOLERANCE && b.m_left < a.m_right - TAB_EDGE_TOLERANCE   // 두 카드가 겹치는지
                                && a.m_top < b.m_bottom - TAB_EDGE_TOLERANCE && b.m_top < a.m_bottom - TAB_EDGE_TOLERANCE)   // 겹침
                            {
                                fail(isApart, apartDetail, std::format("{} 카드 {}·{} 겹침 · {:.0f},{:.0f},{:.0f},{:.0f} / {:.0f},{:.0f},{:.0f},{:.0f}", where, one, two,   // 겹친 카드 기록
                                    a.m_left, a.m_top, a.m_right, a.m_bottom, b.m_left, b.m_top, b.m_right, b.m_bottom));   // 겹친 두 카드
                            }
                        }
                    }
                    if (checkExtra)   // 탭 전용 확인
                    {
                        const std::string problem{ checkExtra(width, first, cards) };   // 어긋난 내용
                        if (!problem.empty()) fail(isExtra, extraDetail, where + " " + problem);   // 기록
                    }

                    // 휠: 끝까지 → 더 → 처음으로
                    const float areaEnd{ area.m_bottom - Views::PageLayout::PAGE_PADDING };   // 본문 아래 여백 위
                    const bool isOverflow{ getBottom(first) > areaEnd + TAB_EDGE_TOLERANCE };   // 창보다 긴지
                    const bool isDownHandled{ wheel(-TAB_FAR_NOTCHES) };   // 끝까지 내리기
                    const TabMarks end{ draw() };   // 끝 화면
                    checkInside(end, "끝");   // 끝 화면도 좌우 검사
                    static_cast<void>(wheel(-TAB_FAR_NOTCHES));   // 더 내리기
                    const TabMarks more{ draw() };   // 더 내린 화면
                    const bool isUpHandled{ wheel(TAB_FAR_NOTCHES) };   // 다시 올리기
                    const TabMarks back{ draw() };   // 올린 화면
                    const float endBottom{ getBottom(end) };   // 끝 화면 아래 끝
                    const bool isWheelOk{ isDownHandled == isOverflow && isUpHandled == isOverflow && isSameDraw(end, more) && isSameDraw(first, back)   // 휠 동작이 기대와 같은지
                        && (isOverflow ? std::abs(endBottom - areaEnd) < TAB_EDGE_TOLERANCE : isSameDraw(first, end)) };   // 넘치면 끝이 여백 위, 아니면 변화 없음
                    if (!isWheelOk)   // 어긋남
                    {
                        fail(isScroll, scrollDetail, std::format("{} 넘침 {} · 내림 {} · 올림 {} · 끝 아래 {:.1f} (기대 {:.1f}) · 더 내려도 같음 {} · 처음 복귀 {}", where, isOverflow,   // 처음 실패 기록
                            isDownHandled, isUpHandled, endBottom, areaEnd, isSameDraw(end, more), isSameDraw(first, back)));   // 실제 값
                    }
                    if (isOverflow) ++scrolledCases;   // 넘친 경우
                }
            }
            reporter.Check(isApart, std::format("{} 배치 · 폭 916/1100/1440 · 카드 {}장 안 겹침", tabName, cardCount), apartDetail);   // 카드
            reporter.Check(isInside, std::format("{} 배치 · 폭 916/1100/1440 · 좌우 안 넘침 · 안 뒤집힘", tabName), insideDetail);   // 좌우
            reporter.Check(isScroll && scrolledCases > 0, std::format("{} 배치 · 휠 (끝에서 마지막 카드가 본문 안 · 더 내려도 멈춤 · 올리면 처음)", tabName),   // 검사 기록
                scrollDetail.empty() ? std::format("스크롤 생긴 경우 {}", scrolledCases) : scrollDetail);   // 휠
            if (checkExtra) reporter.Check(isExtra, std::format("{} 배치 · 순위 카드 524 이상 · 장비 카드 648 이상 · 1440에서 장비 | 연마 효과 나란함", tabName), extraDetail);   // 전용
        }

        // ===== 화면 채우기 (시험 값) =====
        [[nodiscard]] std::vector<Views::UI::ChartPoint> MakeTabPoints()   // 그래프 점
        {
            std::vector<Views::UI::ChartPoint> points;   // 결과
            for (std::size_t index{}; index < TAB_TREND_COUNT; ++index) points.push_back(Views::UI::ChartPoint{ std::format(L"12/{:02}", index + 1), 100.0 * static_cast<double>(index + 1) });   // 오르는 값
            return points;   // 점 목록
        }

        [[nodiscard]] std::unique_ptr<Views::FinderViewBase> MakeGemTab(Core::Platform& platform)   // 보석 탭
        {
            constexpr std::size_t ALARM_COUNT{ 3 };   // 알림 수
            auto view{ std::make_unique<Views::GemFinderView>(platform) };   // 화면
            for (const bool isEnabled : { false, true }) view->SetRefreshEnabled(isEnabled);   // 조회 시작 · 끝 버튼 글자 (Release 최적화 오류로 꺼지던 곳)
            std::vector<Views::GemRow> rows;   // 최저가 행
            for (const Models::GemSelection& gem : Models::GemCatalog::GetAllGems())   // 보석마다
            {
                Views::GemRow row;   // 한 행
                row.m_gem = gem;   // 종류 · 레벨
                row.m_name = std::format(L"{}레벨 시험 보석", gem.m_level);   // 이름
                row.m_price = 1'000 * gem.m_level;   // 시세
                row.m_isQueried = true;   // 조회함
                rows.push_back(std::move(row));   // 추가
            }
            view->ShowRows(rows, rows.size());   // 표
            view->ShowAlarms(std::vector<Views::AlarmRow>(ALARM_COUNT, Views::AlarmRow{ L"10레벨 시험", 1'000, 2'000, Views::AlarmState::ALARM_WAITING }));   // 알림
            view->SetChart(L"시험 기록", MakeTabPoints());   // 그래프
            return view;   // 화면
        }

        [[nodiscard]] std::unique_ptr<Views::FinderViewBase> MakeRefineTab(Core::Platform& platform)   // 재련 탭
        {
            constexpr std::size_t SLOT_ROWS{ 8 };        // 슬롯 수
            constexpr std::size_t MATERIAL_ROWS{ 6 };    // 재료 수
            constexpr std::size_t COST_ROWS{ 25 };       // 비용 표 단계 수
            constexpr std::size_t STAGE_ROWS{ 25 };      // 단계 수
            auto view{ std::make_unique<Views::RefineSimulatorView>(platform) };   // 화면
            view->ShowSlots(std::vector<Views::RefineSlotRow>(SLOT_ROWS));   // 슬롯 표
            view->ShowMaterials(std::vector<Views::RefineMaterialRow>(MATERIAL_ROWS));   // 재료 표
            view->ShowCosts(std::vector<Views::RefineCostRow>(COST_ROWS));   // 비용 표
            view->ShowStages(L"단계별 상세 · 시험", L"합계 0 G", std::vector<Views::RefineStageRow>(STAGE_ROWS));   // 상세 표
            view->SetStatusText(L"시험 상태");   // 상태 줄
            return view;   // 화면
        }

        [[nodiscard]] std::unique_ptr<Views::FinderViewBase> MakeEngravingTab(Core::Platform& platform)   // 유각 탭
        {
            constexpr std::size_t ROW_COUNT{ 40 };   // 각인서 수
            auto view{ std::make_unique<Views::EngravingFinderView>(platform) };   // 화면
            for (const bool isEnabled : { false, true }) view->SetRefreshEnabled(isEnabled);   // 조회 시작 · 끝 버튼 글자 (Release 최적화 오류로 꺼지던 곳)
            std::vector<Views::EngravingRow> rows(ROW_COUNT);   // 시세 행
            for (std::size_t index{}; index < rows.size(); ++index) rows[index].m_name = std::format(L"시험 각인서 {}", index);   // 이름
            view->ShowRows(rows, rows.size());   // 표
            view->SetChart(L"시험 기록", MakeTabPoints());   // 그래프
            return view;   // 화면
        }

        [[nodiscard]] std::unique_ptr<Views::FinderViewBase> MakeBookTab(Core::Platform& platform)   // 강화책 탭
        {
            constexpr std::size_t ROW_COUNT{ 12 };   // 분류마다 책 수
            auto view{ std::make_unique<Views::RefineBookFinderView>(platform) };   // 화면
            for (const bool isEnabled : { false, true }) view->SetRefreshEnabled(isEnabled);   // 조회 시작 · 끝 버튼 글자 (Release 최적화 오류로 꺼지던 곳)
            std::vector<Views::RefineBookRow> rows(ROW_COUNT);   // 시세 행
            for (std::size_t index{}; index < rows.size(); ++index) rows[index].m_name = std::format(L"시험 강화책 {}", index);   // 이름
            view->ShowMetallurgy(rows);   // 야금술
            view->ShowTailoring(rows);    // 재봉술
            return view;   // 화면
        }

        [[nodiscard]] std::unique_ptr<Views::FinderViewBase> MakeScrollTab(Core::Platform& platform)   // 주문서 탭
        {
            constexpr int ROW_COUNT{ 10 };   // 한 페이지 줄 수
            auto view{ std::make_unique<Views::AccessoryFinderView>(platform) };   // 화면
            Models::EnchantScrollPage page;   // 한 페이지
            page.m_quotes.resize(ROW_COUNT);   // 줄
            for (Models::EnchantScrollQuote& quote : page.m_quotes) { quote.m_item.m_name = "시험 주문서"; quote.m_item.m_gradeName = "고대"; quote.m_info.m_grade = 1; }   // 값
            page.m_page = 1;   // 첫 페이지
            page.m_pageCount = 1;   // 한 페이지
            page.m_totalCount = ROW_COUNT;   // 전체 줄 수
            view->ShowScrolls(page, L"00:00");   // 표
            return view;   // 화면
        }

        [[nodiscard]] std::unique_ptr<Views::FinderViewBase> MakeArkGemTab(Core::Platform& platform)   // 젬 탭
        {
            constexpr std::size_t KIND_ROWS{ 3 };   // 분류마다 젬 수
            auto view{ std::make_unique<Views::ArkGemFinderView>(platform) };   // 화면
            for (const bool isEnabled : { false, true }) view->SetRefreshEnabled(isEnabled);   // 조회 시작 · 끝 버튼 글자 (Release 최적화 오류로 꺼지던 곳)
            std::vector<Views::ArkGemRow> rows(KIND_ROWS);   // 시세 행
            for (std::size_t index{}; index < rows.size(); ++index) rows[index].m_name = std::format(L"시험 젬 {}", index);   // 이름
            view->ShowOrder(rows);   // 질서
            view->ShowChaos(rows);   // 혼돈
            view->ShowBoundGems(std::vector<Views::BoundGemRow>(Models::BoundGemData::GEM_COUNT));   // 계산기
            view->SetPriceChart(L"시험 시세", MakeTabPoints());   // 시세 그래프
            view->SetChart(L"시험 가치", MakeTabPoints());   // 가치 그래프
            return view;   // 화면
        }

        // 각인 · 아크 그리드 카드의 실제 행 (가장 긴 글자가 나오는 상태: 계산 제외 · 긴 코어 이름 · 가장 큰 합계)
        [[nodiscard]] std::vector<Views::CombatListRow> MakeSetupRows()   // 각인 · 그리드 행
        {
            Core::PhaseCombatState current;   // 현재 상태
            current.m_engravings.push_back(Core::PhaseEngraving{ "마나 효율 증가", 4, 7, true });    // 유물 (바꿈)
            current.m_engravings.push_back(Core::PhaseEngraving{ "안정된 상태", 4, 7, false });      // 계산 제외
            current.m_arkCores.push_back(Core::PhaseArkCore{ 0, "여명이 세상을 깨우는 순간", Models::ArkCoreGrade::CORE_ANCIENT, 20 });   // 긴 이름
            current.m_arkCores.push_back(Core::PhaseArkCore{ 1, "재빠른 공격", Models::ArkCoreGrade::CORE_LEGENDARY, 14 });               // 전설 14P
            current.m_arkGemLevels.fill(120);   // 가장 큰 레벨 합
            Core::PhaseCombatState target{ current };   // 목표
            static_cast<void>(Core::ApplyEngraving(target.m_engravings[0], 3, 6));   // 바뀐 각인 (강조)
            Core::ApplyArkCore(target.m_arkCores[0], Models::ArkCoreGrade::CORE_RELIC, 19);   // 바뀐 코어 (강조)
            return Views::CombatPhaseEditor{}.BuildSetupRows(current, target);   // 앱과 같은 행
        }

        [[nodiscard]] std::unique_ptr<Views::FinderViewBase> MakeCombatTab(Core::Platform& platform)   // 전투력 탭
        {
            constexpr std::size_t GEAR_ROWS{ 16 };    // 장비 수
            constexpr std::size_t GEM_ROWS{ 11 };     // 보석 수
            constexpr std::size_t LIST_ROWS{ 12 };    // 목록 카드 행 수
            constexpr std::size_t RANK_ROWS{ 10 };    // 순위 행 수
            auto view{ std::make_unique<Views::CombatSimulatorView>(platform) };   // 화면
            view->ShowGears(std::vector<Views::CombatGearRow>(GEAR_ROWS));   // 장비 표
            view->ShowGems(std::vector<Views::CombatGemRow>(GEM_ROWS));      // 보석 표
            const auto makeList{ [](Views::CombatRowKind kind) {   // 목록 행
                Views::CombatListRow row;   // 한 행
                row.m_label = L"시험 항목";   // 이름
                row.m_current = L"1";   // 현재
                row.m_target = L"2";    // 목표
                row.m_kind = kind;      // 종류
                return std::vector<Views::CombatListRow>(LIST_ROWS, row); } };   // 여러 행
            view->ShowCard(Views::CombatCard::CARD_ACCESSORY, makeList(Views::CombatRowKind::ROW_NUMBER));   // 마력 주입 효과
            view->ShowCard(Views::CombatCard::CARD_ARK_GRID, makeList(Views::CombatRowKind::ROW_NUMBER));    // 연마 효과
            view->ShowCard(Views::CombatCard::CARD_BRACELET, makeList(Views::CombatRowKind::ROW_INFO));      // 계산 제외
            view->ShowCard(Views::CombatCard::CARD_PASSIVE, makeList(Views::CombatRowKind::ROW_INFO));       // 계산 내역
            view->ShowCard(Views::CombatCard::CARD_ENGRAVING, MakeSetupRows());                              // 각인 · 아크 그리드
            Views::CombatEfficiencyRow rank;   // 순위 행
            rank.m_rank = L"1";   // 순위
            rank.m_name = L"귀걸이 2 옵션 다시 뽑기 (평균)";   // 가장 긴 이름
            rank.m_shortName = L"귀걸이 2 옵션\n다시 뽑기";   // 두 줄 이름
            rank.m_gain = L"+0.46%";   // 전투력
            rank.m_gold = L"54.7만";   // 골드
            rank.m_goldPerPercent = L"118만";   // 1%당
            view->ShowEfficiency(std::vector<Views::CombatEfficiencyRow>(RANK_ROWS, rank), L"", L"");   // 순위 표
            return view;   // 화면
        }

        // 가디언 프론티어 화면에 넣는 가장 긴 글자 (원정대 30명 모두 15단계)
        constexpr std::size_t FRONTIER_ROWS{ 30 };   // 원정대 캐릭터 수

        [[nodiscard]] std::vector<Views::FrontierCharacterRow> MakeFrontierRows()   // 캐릭터 표 행
        {
            std::vector<Views::FrontierCharacterRow> rows(FRONTIER_ROWS);   // 30명
            for (std::size_t index{}; index < rows.size(); ++index)   // 행마다
            {
                Views::FrontierCharacterRow& row{ rows[index] };   // 한 행
                const bool isAccessory{ index % 2 != 0 };          // 재료를 섞음 (안내 글자가 가장 긴 상태)
                row.m_name = L"가나다라마바사아자차카타";          // 이름 12자
                row.m_detail = L"디스트로이어\nLv.1,800.00";       // 긴 직업 이름
                row.m_stage = 15;                                  // 최고 단계
                row.m_materialIndex = isAccessory ? 1 : 0;         // 택1 재료
                row.m_gem = L"5레벨 2개";                                // 보석
                row.m_equipment = L"고대 1800";                    // 장비 · 장신구
                row.m_materials = isAccessory ? L"보구 마력핵 28 · 장신구 마력핵 84\n보구 조율석 7 · 장신구 조율석 21" : L"파괴석 211 · 수호석 633\n무기 조율석 7 · 방어구 조율석 21";   // 받는 재료
            }
            return rows;   // 행 목록
        }

        [[nodiscard]] Views::FrontierOverview MakeFrontierOverview()   // 히어로 · 총합 (30명 최초 완료까지 든 큰 값)
        {
            namespace Frontier = Models::FrontierRewardData;   // 보상표
            Views::FrontierOverview overview;                  // 결과
            overview.m_hero.m_label = L"합성하면 가장 높은 보석 · 원정대 총합";   // 히어로 이름
            overview.m_hero.m_value = L"10레벨 2개";                           // 값
            overview.m_hero.m_sub = L"이번 주 1레벨 6,240개를 합성했을 때";           // 설명
            overview.m_kpis = { { L"입력한 캐릭터", L"30 / 30명", L"0단계는 보상 없음" }, { L"가장 높은 단계", L"15단계", L"30명이 이 단계" },   // 보조 숫자 (이름 · 값 · 설명)
                { L"장비 · 장신구", L"30개", L"가장 높은 등급 고대 1800" } };   // 보조 숫자
            for (std::size_t index{}; index < Frontier::REWARD_ITEM_COUNT; ++index)   // 품목마다
            {
                const std::string_view name{ Frontier::GetItemName(static_cast<Frontier::RewardItem>(index)) };   // 전체 이름 (UTF-8)
                const std::u8string utf8{ name.begin(), name.end() };                                             // 글자 변환 준비
                const std::wstring wide{ std::filesystem::path{ utf8 }.wstring() };                               // 화면 글자
                overview.m_weeklyRows.push_back({ wide, L"195,000,000" });       // 가장 긴 수량
                overview.m_firstClearRows.push_back({ wide, L"195,000,000" });   // 가장 긴 수량
            }
            overview.m_weeklyRows.push_back({ L"고대 1800 장비 · 장신구", L"30개" });   // 장비 줄
            return overview;   // 내용
        }

        [[nodiscard]] std::unique_ptr<Views::FinderViewBase> MakeFrontierTab(Core::Platform& platform)   // 가디언 프론티어 탭
        {
            auto view{ std::make_unique<Views::FrontierRewardView>(platform) };   // 화면
            view->SetCharacterName(L"가나다라마바사아자차카타");   // 이름 칸
            view->SetRows(MakeFrontierRows());                     // 캐릭터 표
            view->SetOverview(MakeFrontierOverview());             // 히어로 · 총합
            return view;   // 화면
        }

        // 입력 전 (원정대 없음)
        [[nodiscard]] std::unique_ptr<Views::FinderViewBase> MakeEmptyFrontierTab(Core::Platform& platform)   // 빈 화면
        {
            auto view{ std::make_unique<Views::FrontierRewardView>(platform) };   // 화면
            Views::FrontierOverview overview;                                     // 빈 내용
            overview.m_hero.m_label = L"합성하면 가장 높은 보석 · 원정대 총합";         // 히어로 이름
            overview.m_hero.m_value = L"아직 입력 전";                            // 값
            overview.m_hero.m_sub = L"캐릭터마다 최고 단계를 적어 주세요";        // 설명
            overview.m_kpis = { { L"입력한 캐릭터", L"0 / 0명", L"0단계는 보상 없음" }, { L"가장 높은 단계", L"-", L"" }, { L"장비 · 장신구", L"-", L"" } };   // 보조 숫자
            view->SetRows({});                 // 원정대 없음
            view->SetOverview(overview);       // 안내
            return view;   // 화면
        }

        // 그려진 모든 글자가 제 칸 안에 들어가고, 다른 글자와 겹치지 않는지 (실제 글꼴) → 어긋난 내용 (정상이면 빈 글자)
        [[nodiscard]] std::string CheckDrawnText(const TabMarks& marks, Core::Renderer& real)   // 글자 검사
        {
            constexpr float MEASURE_WIDTH{ 3000.0f };   // 줄바꿈 없이 재는 너비
            struct Ink { Core::RectF m_rect; std::size_t m_index; };   // 실제 글자가 차지하는 영역
            std::vector<Ink> inks;   // 모든 글자
            for (std::size_t index{}; index < marks.size(); ++index)   // 기록마다
            {
                const TabProbeRenderer::Mark& mark{ marks[index] };   // 한 건
                if (mark.m_text.empty()) continue;                    // 도형
                if (mark.m_text.contains(L'…')) return std::format("{}번째 글자가 줄임표로 잘림", index);   // 잘린 글자
                if (mark.m_style.m_wrap == Core::TextWrap::WORD_WRAP) continue;   // 줄바꿈 글자는 높이가 늘어남
                const float room{ mark.m_rect.m_right - mark.m_rect.m_left };     // 칸 너비
                float need{};   // 가장 긴 줄 너비
                for (const auto line : mark.m_text | std::views::split(L'\n')) need = std::max(need, real.MeasureString(std::wstring_view{ line.begin(), line.end() }, mark.m_style, MEASURE_WIDTH).m_width);   // 줄마다
                if (need > room + TAB_EDGE_TOLERANCE) return std::format("{}번째 글자 ({}자) 필요 {:.1f} · 칸 {:.1f} · 왼쪽 {:.0f} · 위 {:.0f}", index, mark.m_text.size(), need, room, mark.m_rect.m_left, mark.m_rect.m_top);   // 넘침
                float left{ mark.m_rect.m_left };   // 잉크 왼쪽
                if (mark.m_style.m_align == Core::TextAlign::TRAILING) left = mark.m_rect.m_right - need;                                  // 오른쪽 정렬
                else if (mark.m_style.m_align == Core::TextAlign::CENTER) left = (mark.m_rect.m_left + mark.m_rect.m_right - need) / 2.0f;   // 가운데 정렬
                inks.push_back(Ink{ Core::RectF{ left, mark.m_rect.m_top, left + need, mark.m_rect.m_bottom }, index });   // 기록
            }
            for (std::size_t one{}; one < inks.size(); ++one)   // 글자 하나씩
            {
                for (std::size_t two{ one + 1 }; two < inks.size(); ++two)   // 나머지와 비교
                {
                    const Core::RectF& a{ inks[one].m_rect };   // 앞 글자
                    const Core::RectF& b{ inks[two].m_rect };   // 뒤 글자
                    if (a.m_left < b.m_right - TAB_EDGE_TOLERANCE && b.m_left < a.m_right - TAB_EDGE_TOLERANCE && a.m_top < b.m_bottom - TAB_EDGE_TOLERANCE && b.m_top < a.m_bottom - TAB_EDGE_TOLERANCE)   // 겹침
                        return std::format("{}번째와 {}번째 글자 겹침 · 왼쪽 {:.0f} · 위 {:.0f}", inks[one].m_index, inks[two].m_index, b.m_left, b.m_top);   // 겹친 곳
                }
            }
            return {};   // 정상
        }

        // 전투력 탭 전용: 순위 · 장비 카드 너비, 넓은 창에서 장비 | 연마 효과
        [[nodiscard]] std::string CheckCombatCards(float width, const TabMarks& marks, const std::vector<Core::RectF>& cards)   // 전투력 카드 확인
        {
            constexpr float RANK_MIN_WIDTH{ 524.0f };   // 순위 카드 최소 너비
            constexpr float GEAR_MIN_WIDTH{ 648.0f };   // 장비 카드 최소 너비
            const std::optional<Core::RectF> rank{ FindTabCard(marks, cards, L"골드당 전투력 순위") };   // 순위 카드
            const std::optional<Core::RectF> gear{ FindTabCard(marks, cards, L"장비 · 위상 · 연마 (16부위)") };   // 장비 카드
            const std::optional<Core::RectF> polish{ FindTabCard(marks, cards, L"연마 효과") };   // 연마 효과 카드
            if (!rank || !gear || !polish) return std::format("카드 못 찾음 (순위 {} · 장비 {} · 연마 {})", rank.has_value(), gear.has_value(), polish.has_value());   // 제목 없음
            const std::optional<Core::RectF> enchant{ FindTabCard(marks, cards, L"마력 주입 효과") };                // 마력 주입 효과 카드
            const std::optional<Core::RectF> setup{ FindTabCard(marks, cards, L"각인 · 아크 그리드") };        // 각인 · 아크 그리드 카드
            const std::optional<Core::RectF> breakdown{ FindTabCard(marks, cards, L"계산 내역") };             // 계산 내역 카드
            if (width >= TAB_WIDTHS.back())   // 넓은 창: 마력 주입 | 각인 · 그리드, 그 아래 계산 내역
            {
                if (!enchant || !setup || !breakdown) return std::format("카드 못 찾음 (마력 주입 {} · 각인 {} · 내역 {})", enchant.has_value(), setup.has_value(), breakdown.has_value());   // 제목 없음
                const bool isPair{ std::abs(enchant->m_top - setup->m_top) < TAB_EDGE_TOLERANCE && setup->m_left >= enchant->m_right - TAB_EDGE_TOLERANCE };   // 나란한지
                if (!isPair || breakdown->m_top < setup->m_bottom - TAB_EDGE_TOLERANCE) return std::format("마력 주입 | 각인 나란함 {} · 내역 위 {:.0f} · 각인 아래 {:.0f}", isPair, breakdown->m_top, setup->m_bottom);   // 어긋남
            }
            const float rankWidth{ rank->m_right - rank->m_left };   // 순위 너비
            const float gearWidth{ gear->m_right - gear->m_left };   // 장비 너비
            const bool isSideBySide{ std::abs(gear->m_top - polish->m_top) < TAB_EDGE_TOLERANCE && polish->m_left >= gear->m_right - TAB_EDGE_TOLERANCE };   // 나란한지
            if (rankWidth < RANK_MIN_WIDTH - TAB_EDGE_TOLERANCE || gearWidth < GEAR_MIN_WIDTH - TAB_EDGE_TOLERANCE || (width >= TAB_WIDTHS.back() && !isSideBySide))   // 어긋남
            {
                return std::format("순위 {:.0f} · 장비 {:.0f} · 나란함 {}", rankWidth, gearWidth, isSideBySide);   // 실제 값
            }
            return {};   // 정상
        }
    }

    // ===== 옮긴 탭 배치 (보석 · 재련 · 유각 · 강화책 · 주문서 · 젬 · 전투력, 마력 주입은 Self_Test_Infusion.cpp) =====
    void CheckMovedTabLayouts(Reporter& reporter)   // 탭 배치 검사 본체
    {
        CheckTabLayout(reporter, "보석", 4, MakeGemTab);              // 히어로 · 표 · 그래프 · 알림
        CheckTabLayout(reporter, "재련", 5, MakeRefineTab);           // 히어로 · 슬롯 · 재료 · 비용 · 상세
        CheckTabLayout(reporter, "유각", 5, MakeEngravingTab);        // 히어로 · 표 · 그래프 · 요약 · 목표가 알림
        CheckTabLayout(reporter, "강화책", 4, MakeBookTab);           // 히어로 · 표 · 요약 · 목표가 알림
        CheckTabLayout(reporter, "주문서", 2, MakeScrollTab);         // 히어로 · 표
        CheckTabLayout(reporter, "젬", 7, MakeArkGemTab);             // 히어로 · 표 · 계산기 · 그래프 둘 · 요약 · 목표가 알림
        CheckTabLayout(reporter, "전투력", 9, MakeCombatTab, CheckCombatCards);   // 히어로 · 순위 · 보석 · 장비 · 목록 5 (각인 · 아크 그리드 추가)
    }

    // ===== 각인 · 아크 그리드 카드 글자 (화면이 준 칸 너비 ≥ 실제 글꼴 너비) =====
    void CheckSetupCardText(Reporter& reporter)   // 글자 잘림 검사 본체
    {
        constexpr float TALL_HEIGHT{ 3600.0f };      // 모든 카드가 보이는 본문 높이 (가짜 화면 안)
        constexpr float MEASURE_WIDTH{ 2000.0f };    // 줄바꿈 없이 재는 너비
        const std::vector<Views::CombatListRow> rows{ MakeSetupRows() };   // 카드에 넣는 행
        std::vector<std::wstring> texts;             // 칸에 나와야 하는 글자
        for (const Views::CombatListRow& row : rows) texts.insert(texts.end(), { row.m_label, row.m_current, row.m_target });   // 세 칸
        try   // 렌더러를 못 만들면 실패 기록
        {
            Views::OverlayWindow window;             // 숨은 창
            Views::DX11Renderer renderer{ window.GetNativeHandle(), window.GetDPI(), Views::SurfaceMode::SURFACE_TRANSPARENT };   // 실제 글자 재기
            const Core::TextStyle style{ Views::Theme::FONT_SIZE_NORMAL, Core::FontWeight::BOLD };   // 표 칸 글자 (강조 행 = 굵게)
            FakeClipboardPlatform platform{ L"" };   // 가짜 운영체제
            bool isFit{ true };                      // 모두 들어감
            std::string detail;                      // 처음 어긋난 곳
            float tightest{ MEASURE_WIDTH };         // 가장 빠듯한 여유
            for (const float width : TAB_WIDTHS)     // 본문 폭마다
            {
                const std::unique_ptr<Views::FinderViewBase> view{ MakeCombatTab(platform) };   // 화면
                TabProbeRenderer probe;              // 칸 영역 기록
                view->Render(probe, Core::RectF{ TAB_CONTENT_LEFT, TAB_CONTENT_TOP, TAB_CONTENT_LEFT + width, TAB_CONTENT_TOP + TALL_HEIGHT });   // 그리기
                const std::vector<Core::RectF> cards{ GetTabCards(probe.m_marks) };   // 카드
                const std::optional<Core::RectF> setup{ FindTabCard(probe.m_marks, cards, L"각인 · 아크 그리드") };   // 각인 · 그리드 카드
                if (!setup) { isFit = false; detail = std::format("{:.0f} 카드 없음", width); break; }   // 카드 없음
                for (const std::wstring& text : texts)   // 글자마다
                {
                    const auto found{ std::ranges::find_if(probe.m_marks, [&](const TabProbeRenderer::Mark& mark) { return mark.m_text == text && mark.m_rect.m_left >= setup->m_left   // 이 카드 안의 같은 글자
                        && mark.m_rect.m_right <= setup->m_right && mark.m_rect.m_top >= setup->m_top && mark.m_rect.m_bottom <= setup->m_bottom + TAB_EDGE_TOLERANCE; }) };   // 카드 영역
                    const float need{ renderer.MeasureString(text, style, MEASURE_WIDTH).m_width };   // 실제 너비
                    const float room{ found == probe.m_marks.end() ? 0.0f : found->m_rect.m_right - found->m_rect.m_left };   // 칸 안 글자 너비
                    tightest = std::min(tightest, room - need);   // 여유
                    if (room + TAB_EDGE_TOLERANCE >= need) continue;   // 들어감
                    if (isFit) detail = std::format("폭 {:.0f} · 글자 {}개 중 {}번째 · 필요 {:.1f} · 칸 {:.1f}", width, texts.size(), &text - texts.data() + 1, need, room);   // 처음 실패
                    isFit = false;   // 실패
                }
            }
            reporter.Check(isFit, "각인 · 아크 그리드 카드 · 폭 916/1100/1440 · 이름 · 현재 · 목표 글자가 칸 안 (실제 글꼴, 굵게)",   // 결과 판정
                detail.empty() ? std::format("행 {} · 가장 빠듯한 여유 {:.1f}", rows.size(), tightest) : detail);   // 결과
        }
        catch (const std::exception& error) { reporter.Check(false, "각인 · 아크 그리드 카드 글자", error.what()); }   // 렌더러 실패
    }

    // ===== 장비 표 연마 칸 (바뀐 단계 "3 → 5" 굵은 글자가 연마 열 안) =====
    void CheckPolishCellText(Reporter& reporter)   // 연마 칸 글자 검사 본체
    {
        constexpr float TALL_HEIGHT{ 3600.0f };      // 모든 카드가 보이는 본문 높이 (가짜 화면 안)
        constexpr float MEASURE_WIDTH{ 2000.0f };    // 줄바꿈 없이 재는 너비
        constexpr std::size_t GEAR_ROWS{ 16 };       // 장비 수
        constexpr std::wstring_view CHANGE_TEXT{ L"3 → 5" };   // 바뀐 연마 칸 글자
        try   // 렌더러를 못 만들면 실패 기록
        {
            Views::OverlayWindow window;             // 숨은 창
            Views::DX11Renderer renderer{ window.GetNativeHandle(), window.GetDPI(), Views::SurfaceMode::SURFACE_TRANSPARENT };   // 실제 글자 재기
            FakeClipboardPlatform platform{ L"" };   // 가짜 운영체제
            Views::CombatGearRow row;                // 연마를 바꾼 행
            row.m_partName = L"귀걸이";              // 부위
            row.m_targetAdvanced = CHANGE_TEXT;      // 바뀐 단계
            row.m_isTargetAdvancedEditable = true;   // 입력 가능
            row.m_hasAdvancedChange = true;          // 강조 (굵게)
            std::string detail;                      // 처음 어긋난 곳
            for (const float width : TAB_WIDTHS)     // 본문 폭마다
            {
                auto view{ std::make_unique<Views::CombatSimulatorView>(platform) };   // 화면
                view->ShowGears(std::vector<Views::CombatGearRow>(GEAR_ROWS, row));    // 장비 표
                TabProbeRenderer probe;              // 칸 영역 기록
                probe.m_realRenderer = &renderer;    // 줄임표도 실제 글꼴로
                view->Render(probe, Core::RectF{ TAB_CONTENT_LEFT, TAB_CONTENT_TOP, TAB_CONTENT_LEFT + width, TAB_CONTENT_TOP + TALL_HEIGHT });   // 그리기
                const std::optional<Core::RectF> gear{ FindTabCard(probe.m_marks, GetTabCards(probe.m_marks), L"장비 · 위상 · 연마 (16부위)") };   // 장비 카드
                if (!gear) { detail = std::format("폭 {:.0f} 장비 카드 없음", width); break; }   // 카드 없음
                TabMarks inside;                     // 장비 카드 안 글자
                std::size_t fitted{};                // 온전히 들어간 연마 칸 수
                for (const TabProbeRenderer::Mark& mark : probe.m_marks)   // 기록마다
                {
                    if (mark.m_rect.m_left < gear->m_left || mark.m_rect.m_right > gear->m_right || mark.m_rect.m_top < gear->m_top || mark.m_rect.m_bottom > gear->m_bottom + TAB_EDGE_TOLERANCE) continue;   // 카드 밖
                    inside.push_back(mark);          // 카드 안 기록
                    if (mark.m_text == CHANGE_TEXT && mark.m_style.m_weight == Core::FontWeight::BOLD   // 굵게 그린 바뀐 단계
                        && mark.m_rect.m_right - mark.m_rect.m_left + TAB_EDGE_TOLERANCE >= renderer.MeasureString(mark.m_text, mark.m_style, MEASURE_WIDTH).m_width) ++fitted;   // 굵은 글자가 칸 안
                }
                const std::string problem{ CheckDrawnText(inside, renderer) };   // 카드 안 모든 글자 (머리말 안내 포함)
                if (detail.empty() && (fitted != GEAR_ROWS || !problem.empty())) detail = std::format("폭 {:.0f} · 들어간 칸 {} · {}", width, fitted, problem);   // 처음 실패
            }
            reporter.Check(detail.empty(), "장비 표 · 폭 916/1100/1440 · 연마 칸 굵은 \"3 → 5\"가 열 안 · 머리말 안내 안 잘림 (실제 글꼴)", detail);   // 결과
        }
        catch (const std::exception& error) { reporter.Check(false, "장비 표 · 연마 칸 글자", error.what()); }   // 렌더러 실패
    }

    // ===== 재련 글자 (폭 1140: 순위의 "방어구 재련 20 → 21 ×6 바늘", 재료 표의 귀속 칩 · 부족분) =====
    void CheckRefineText(Reporter& reporter)   // 재련 글자 검사 본체
    {
        constexpr float CHECK_WIDTH{ 1140.0f };       // 본문 폭
        constexpr float TALL_HEIGHT{ 3600.0f };       // 모든 카드가 보이는 본문 높이
        constexpr float MEASURE_WIDTH{ 2000.0f };     // 줄바꿈 없이 재는 너비
        constexpr std::size_t MATERIAL_ROWS{ 6 };     // 재료 수
        constexpr std::size_t RANK_ROWS{ 10 };        // 순위 행 수
        constexpr std::size_t ARMOR_COUNT{ 6 };       // 묶은 방어구 수
        constexpr std::wstring_view BOUND_CHIP{ L"귀속(보유량)" };                       // 귀속 칩 글자
        constexpr std::wstring_view SHORT_COST{ L"99,999,999 (부족 99,999,999)" };       // 가장 긴 비용 글자
        try   // 렌더러를 못 만들면 실패 기록
        {
            Views::OverlayWindow window;             // 숨은 창
            Views::DX11Renderer renderer{ window.GetNativeHandle(), window.GetDPI(), Views::SurfaceMode::SURFACE_TRANSPARENT };   // 실제 글자 재기
            FakeClipboardPlatform platform{ L"" };   // 가짜 운영체제
            const auto countFitted{ [&renderer](const TabMarks& marks, std::wstring_view text) {   // 온전히 들어간 글자 수
                return std::ranges::count_if(marks, [&](const TabProbeRenderer::Mark& mark) { return mark.m_text == text   // 칸 너비 ≥ 글자 너비
                    && mark.m_rect.m_right - mark.m_rect.m_left + TAB_EDGE_TOLERANCE >= renderer.MeasureString(mark.m_text, mark.m_style, MEASURE_WIDTH).m_width; }); } };   // 칸 ≥ 글자
            const auto draw{ [&renderer](Views::FinderViewBase& view) {   // 그려서 기록
                TabProbeRenderer probe;             // 기록
                probe.m_realRenderer = &renderer;   // 실제 글꼴
                view.Render(probe, Core::RectF{ TAB_CONTENT_LEFT, TAB_CONTENT_TOP, TAB_CONTENT_LEFT + CHECK_WIDTH, TAB_CONTENT_TOP + TALL_HEIGHT });   // 그리기
                return probe.m_marks; } };          // 기록 목록

            // 재료 표
            Views::RefineMaterialRow material;       // 귀속 · 부족 행
            material.m_name = L"루멘테르 융화 재료";  // 가장 긴 이름
            material.m_price = L"99,999,999";        // 가격
            material.m_trade = BOUND_CHIP;           // 귀속 칩
            material.m_isBound = true;               // 귀속
            material.m_owned = L"99,999,999";        // 보유
            material.m_amount = L"99,999,999";       // 기대 소모
            material.m_isShort = true;               // 부족
            material.m_cost = SHORT_COST;            // 비용 (부족 N)
            Views::RefineSimulatorView refine{ platform };   // 재련 화면
            refine.ShowMaterials(std::vector<Views::RefineMaterialRow>(MATERIAL_ROWS, material));   // 재료 표
            const TabMarks refineMarks{ draw(refine) };   // 그리기
            const auto chips{ countFitted(refineMarks, BOUND_CHIP) };   // 온전한 칩
            const auto costs{ countFitted(refineMarks, SHORT_COST) };   // 온전한 비용
            reporter.Check(chips == static_cast<std::ptrdiff_t>(MATERIAL_ROWS) && costs == static_cast<std::ptrdiff_t>(MATERIAL_ROWS),   // 칩 · 비용 6줄 모두
                "재련 재료 표 · 폭 1140 · \"귀속(보유량)\" 칩 · \"(부족 N)\" 안 잘림 (실제 글꼴)", std::format("칩 {} · 비용 {}", chips, costs));   // 결과

            // 순위 표
            Services::EfficiencyItem item;           // 묶은 방어구 재련 항목
            item.m_kind = Services::EfficiencyKind::EFFICIENCY_REFINE;   // 재련
            item.m_refineSlot = Models::RefineSlot::SLOT_HELMET;         // 방어구
            item.m_slotName = "투구";                // 부위
            item.m_from = 20;                        // 지금 단계
            item.m_to = 21;                          // 다음 단계
            item.m_count = ARMOR_COUNT;              // ×6
            item.m_isSupportUsed = true;             // 바늘
            item.m_gainPercent = 0.46;               // 오르는 %
            item.m_gold = 54'700'000.0;              // 큰 골드
            item.m_goldPerPercent = 118'000'000.0;   // 1%당
            item.m_priceState = Services::EfficiencyPriceState::PRICE_KNOWN;   // 시세 있음
            std::vector<Views::CombatEfficiencyRow> rows{ Views::BuildEfficiencyRows(std::vector<Services::EfficiencyItem>(RANK_ROWS, item)) };   // 앱과 같은 행
            Views::CombatSimulatorView combat{ platform };   // 전투력 화면
            combat.ShowEfficiency(rows, L"", L"");   // 순위 표
            const TabMarks combatMarks{ draw(combat) };   // 그리기
            const std::wstring longName{ L"방어구 재련 20 → 21 ×6 바늘" };   // 한 줄 이름
            const auto whole{ countFitted(combatMarks, longName) };          // 온전한 한 줄 이름
            const auto wrapped{ rows.empty() ? 0 : countFitted(combatMarks, rows.front().m_shortName) };   // 온전한 두 줄 이름
            reporter.Check(!rows.empty() && rows.front().m_name == longName && whole + wrapped == static_cast<std::ptrdiff_t>(RANK_ROWS),   // 모든 행의 이름
                "골드당 순위 표 · 폭 1140 · \"방어구 재련 20 → 21 ×6 바늘\" 안 잘림 (실제 글꼴)", std::format("한 줄 {} · 두 줄 {}", whole, wrapped));   // 결과

            // 순위 안내 줄: 가장 긴 모양 (시세 시각 + 둘째 줄 재료 시세 안내)
            constexpr std::wstring_view NOTE_WORD{ L"보유 재료 미반영" };   // 안내에 꼭 있어야 하는 말
            Views::CombatEfficiencyNote noteState;   // 안내 상태
            noteState.m_isSearched = true;           // 조회함
            noteState.m_oldestPriceAt = 0;           // 시세 시각 있음
            noteState.m_isCoreMissing = true;        // 마력핵 시세 없음
            noteState.m_isRefineMissing = true;      // 재련 재료 시세 없음
            const std::wstring note{ Views::BuildEfficiencyNote(noteState) };   // 앱과 같은 글자
            combat.SetEfficiencyNote(note, false);   // 안내 넣기
            const TabMarks noteMarks{ draw(combat) };   // 그리기
            const auto found{ std::ranges::find(noteMarks, note, &TabProbeRenderer::Mark::m_text) };   // 안내 글자 기록
            Core::SizeF needed{};   // 필요한 크기
            float shown{};          // 보이는 높이
            if (found != noteMarks.end())   // 그려졌으면
            {
                needed = renderer.MeasureString(note, found->m_style, found->m_rect.m_right - found->m_rect.m_left);   // 그 폭에서 필요한 크기
                shown = found->m_rect.m_bottom - found->m_rect.m_top;   // 보이는 높이
            }
            reporter.Check(note.contains(NOTE_WORD) && found != noteMarks.end() && needed.m_height <= shown + TAB_EDGE_TOLERANCE   // 말 · 높이
                && needed.m_width <= found->m_rect.m_right - found->m_rect.m_left + TAB_EDGE_TOLERANCE,   // 너비
                "골드당 순위 안내 · 폭 1140 · \"보유 재료 미반영\" 포함 · 안 잘림 (실제 글꼴)", std::format("필요 {:.1f} · 보임 {:.1f}", needed.m_height, shown));   // 결과
        }
        catch (const std::exception& error) { reporter.Check(false, "재련 글자 (폭 1140)", error.what()); }   // 렌더러 실패
    }

    // ===== 가디언 프론티어 보상 탭 (카드 겹침 · 휠 · 글자) =====
    void CheckFrontierLayout(Reporter& reporter)   // 프론티어 탭 검사 본체
    {
        constexpr float TALL_HEIGHT{ 3600.0f };   // 모든 카드가 보이는 본문 높이 (가짜 화면 안)
        CheckTabLayout(reporter, "가디언 프론티어 보상", 4, MakeFrontierTab);   // 히어로 · 캐릭터 표 · 주간 총합 · 최초 완료 총합
        try   // 렌더러를 못 만들면 실패 기록
        {
            Views::OverlayWindow window;   // 숨은 창
            Views::DX11Renderer renderer{ window.GetNativeHandle(), window.GetDPI(), Views::SurfaceMode::SURFACE_TRANSPARENT };   // 실제 글자 재기
            FakeClipboardPlatform platform{ L"" };   // 가짜 운영체제
            std::string detail;                      // 처음 어긋난 곳
            for (const float width : TAB_WIDTHS)     // 본문 폭마다
            {
                for (const bool isEmpty : { false, true })   // 채운 화면 · 입력 전
                {
                    const std::unique_ptr<Views::FinderViewBase> view{ isEmpty ? MakeEmptyFrontierTab(platform) : MakeFrontierTab(platform) };   // 화면
                    TabProbeRenderer probe;                 // 글자 기록
                    probe.m_realRenderer = &renderer;       // 글자 줄임 · 칩 크기도 실제 글꼴로
                    view->Render(probe, Core::RectF{ TAB_CONTENT_LEFT, TAB_CONTENT_TOP, TAB_CONTENT_LEFT + width, TAB_CONTENT_TOP + TALL_HEIGHT });   // 그리기
                    const std::string problem{ CheckDrawnText(probe.m_marks, renderer) };   // 글자 확인
                    if (detail.empty() && !problem.empty()) detail = std::format("폭 {:.0f} {} · {}", width, isEmpty ? "입력 전" : "30명", problem);   // 처음 실패
                }
            }
            reporter.Check(detail.empty(), "가디언 프론티어 보상 · 폭 916/1100/1440 · 모든 글자가 칸 안 · 안 겹침 (실제 글꼴, 30명 · 입력 전)", detail);   // 결과
        }
        catch (const std::exception& error) { reporter.Check(false, "가디언 프론티어 보상 · 글자", error.what()); }   // 렌더러 실패
    }

    // ===== 보석 "다음 레벨까지" 차액 표시 (계산은 매니저의 비공개 함수라 화면에 넘긴 값이 어떻게 그려지는지만 확인) =====
    void CheckGemNextLevelText(Reporter& reporter)   // 차액 표시 검사 본체
    {
        constexpr float VIEW_WIDTH{ 1440.0f };     // 본문 폭 (글자가 잘리지 않게)
        constexpr float VIEW_HEIGHT{ 900.0f };     // 본문 높이
        constexpr std::int64_t PRICE{ 100 };       // 이 보석 시세
        constexpr std::int64_t DIFF{ 250 };        // 다음 레벨(350)까지 차액
        constexpr int MIDDLE_LEVEL{ 10 };          // 다음 레벨이 있는 레벨
        constexpr int TOP_LEVEL{ 12 };             // 최고 레벨
        FakeClipboardPlatform platform{ L"" };     // 가짜 운영체제
        const auto draw{ [&platform](int level, bool hasNextLevel, std::optional<std::int64_t> diff)   // 고른 보석 하나를 그린 글자
        {
            Views::GemFinderView view{ platform };   // 화면
            Views::GemFocus focus;                   // 히어로 값
            focus.m_name = L"시험 보석";             // 이름
            focus.m_price = std::int64_t{ PRICE };   // 시세 (값으로 넘겨 람다 캡처 없이)
            focus.m_isQueried = true;                // 조회함
            focus.m_level = level;                   // 레벨
            focus.m_hasNextLevel = hasNextLevel;     // 다음 레벨 유무
            focus.m_isPairQueried = hasNextLevel;    // 둘 다 조회함
            focus.m_nextLevelDiff = diff;            // 차액
            view.SetFocusGem(focus);                 // 반영
            TabProbeRenderer renderer;               // 기록용
            view.Render(renderer, Core::RectF{ TAB_CONTENT_LEFT, TAB_CONTENT_TOP, TAB_CONTENT_LEFT + VIEW_WIDTH, TAB_CONTENT_TOP + VIEW_HEIGHT });   // 그리기
            return std::move(renderer.m_marks);      // 기록
        } };   // 람다 끝
        const auto has{ [](const TabMarks& marks, std::wstring_view text) { return std::ranges::find(marks, text, &TabProbeRenderer::Mark::m_text) != marks.end(); } };   // 글자 유무
        const TabMarks normal{ draw(MIDDLE_LEVEL, true, DIFF) };          // 차액 있음
        const TabMarks top{ draw(TOP_LEVEL, false, std::nullopt) };       // 최고 레벨
        const TabMarks missing{ draw(MIDDLE_LEVEL, true, std::nullopt) };  // 한쪽 시세 없음
        const bool isNormal{ has(normal, L"250 G") && has(normal, L"10 → 11레벨 차액") };   // 차액 표시
        const bool isTop{ has(top, L"최고 레벨") && !has(top, L"250 G") };                    // 최고 레벨 표시
        const bool isMissing{ has(missing, L"비교할 매물이 없어요") && !has(missing, L"250 G") };   // 없음 표시
        reporter.Check(isNormal && isTop && isMissing, "보석 · 다음 레벨까지 차액 표시 (250 → '250 G' / 12레벨 → '최고 레벨' / 한쪽 시세 없음 → 안내)",   // 검사 기록
            std::format("차액 {} · 최고 {} · 없음 {}", isNormal, isTop, isMissing));   // 결과
    }
}
