module LostArkMultiTool.Core.SelfTest.Checks;  // 자체 검사 · 오버레이 · 화면 배치 · 탭 매니저

import std;  // 표준 라이브러리
import LostArkMultiTool.Core.SelfTest.Support;  // 검사 공통 도구
import LostArkMultiTool.Core.TextEncoding;
import LostArkMultiTool.Core.APPConstants;  // 재료 키 (귀속재료 총합 검사)
import LostArkMultiTool.Models.Character;  // 가짜 캐릭터 (귀속재료 총합 검사)
import LostArkMultiTool.Models.ItemData;  // 재료 수량
import LostArkMultiTool.Views.BossPanel;
import LostArkMultiTool.Views.OverlayPanel;  // 패널 위치 · 사용자 위치 검사
import LostArkMultiTool.Views.DamagePanel;  // 딜 지분 계산
import LostArkMultiTool.Views.BuffPanel;  // 버프 패널 크기 · 유지
import LostArkMultiTool.Vision.BuffDetector;  // 버프 읽기 값
import LostArkMultiTool.Vision.BuffTemplates;  // 버프 종류
import LostArkMultiTool.Vision.ScreenWatcher;  // 버프 읽기 기록
import LostArkMultiTool.Vision.NameplateMemory;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Views.DX11Renderer;
import LostArkMultiTool.Views.OverlayWindow;
import LostArkMultiTool.Views.MiniToolPanel;
import LostArkMultiTool.Views.CharacterPanel;
import LostArkMultiTool.Views.MainWindow;
import LostArkMultiTool.Views.UI.Slider;
import LostArkMultiTool.Views.UI.TextBox;  // 입력칸 붙여넣기 검사
import LostArkMultiTool.Views.OverlayPlaceholderTool;
import LostArkMultiTool.Core.Input;
import LostArkMultiTool.Core.ToolManager;
import LostArkMultiTool.Core.ToolContext;  // 헤드리스 검사용 도구 매니저의 초기화 인자
import LostArkMultiTool.Views.GemFinderManager;  // 탭 매니저 헤드리스 생성 검사
import LostArkMultiTool.Views.FrontierRewardManager;  // 탭 매니저 헤드리스 생성 검사
import LostArkMultiTool.Views.AccessoryFinderManager;  // 탭 매니저 헤드리스 생성 검사
import LostArkMultiTool.Views.ArkGemFinderManager;  // 탭 매니저 헤드리스 생성 검사
import LostArkMultiTool.Views.EngravingFinderManager;  // 탭 매니저 헤드리스 생성 검사
import LostArkMultiTool.Views.RefineBookFinderManager;  // 탭 매니저 헤드리스 생성 검사
import LostArkMultiTool.Views.CalculatorManager;  // 탭 매니저 헤드리스 생성 검사
import LostArkMultiTool.Views.TrackerManager;  // 탭 매니저 헤드리스 생성 검사
import LostArkMultiTool.Views.CombatSimulatorManager;  // 탭 매니저 헤드리스 생성 검사
import LostArkMultiTool.Views.RefineSimulatorManager;  // 탭 매니저 헤드리스 생성 검사
import LostArkMultiTool.Views.VisionManager;  // 주입 순서 검사
import LostArkMultiTool.Views.OverlayManager;  // 주입 순서 검사
import LostArkMultiTool.Views.OverlaySetupManager;  // 주입 순서 검사
import LostArkMultiTool.Views.InfusionCalculatorManager;  // 탭 매니저 헤드리스 생성 검사
import LostArkMultiTool.Views.InfusionCalculatorView;  // 마력 주입 계산기 배치 검사

namespace LostArkMultiTool::Core::SelfTest  // 자체 검사 네임스페이스
{
    namespace  // 이 파일에서만 쓰는 상수 · 도우미
    {
        constexpr Core::Color OVERLAY_TEST_CLEAR{ 0.0f, 0.0f, 0.0f, 0.0f };   // 투명 지우기 색
    }

    // 숨은 오버레이 창 + 투명 렌더러를 만들어 한 프레임 그려 봄 (DirectComposition · 미리 곱한 알파 스왑체인)
    void CheckOverlay(Reporter& reporter)
    {
        try
        {
            Views::OverlayWindow window;                                                   // 숨은 투명 창
            Views::DX11Renderer renderer{ window.GetNativeHandle(), window.GetDPI(), Views::SurfaceMode::SURFACE_TRANSPARENT };   // 투명 렌더러
            const bool isBegun = renderer.BeginFrame();                                    // 그리기 시작
            constexpr int TEST_IMAGE_SIZE{ 4 };                                            // 검사 그림 크기
            constexpr std::uint8_t TEST_CHANNEL{ 200 };                                    // 검사 그림 색
            Core::ImageData image;                                                         // 검사 그림 (설정 탭 미리 보기 · 로고와 같은 경로)
            image.m_width = TEST_IMAGE_SIZE;
            image.m_height = TEST_IMAGE_SIZE;
            image.m_version = 1;
            image.m_pixels.assign(static_cast<std::size_t>(TEST_IMAGE_SIZE) * TEST_IMAGE_SIZE * 4, TEST_CHANNEL);   // 불투명한 회색
            if (isBegun)
            {
                renderer.Clear(OVERLAY_TEST_CLEAR);                                        // 투명으로
                renderer.DrawImage(image, Core::RectF{ 0.0f, 0.0f, 32.0f, 32.0f }, 1.0f);  // 그림 그리기 (비트맵 만들기)
                renderer.DrawImage(image, Core::RectF{ 0.0f, 0.0f, 32.0f, 32.0f }, 0.5f);  // 같은 그림 다시 (캐시)
                renderer.EndFrame();                                                       // 내보내기
            }
            reporter.Check(isBegun, "인게임 오버레이 · 투명 창 · 렌더러 만들기 · 그림 그리기");   // 결과
        }
        catch (const std::exception& error)
        {
            reporter.Check(false, "인게임 오버레이 · 투명 창 · 렌더러 만들기", error.what());   // 실패 이유
        }
    }

    // 글자 배치 LRU 캐시 검사: 적중 · 정렬 무관 키 · 1024칸 밀어내기 · 글자 위치 · 너비 0 우회
    void CheckTextLayoutCache(Reporter& reporter)
    {
        constexpr float CACHE_TEST_SIZE{ 16.0f };                                  // 검사 글자 크기
        constexpr float CACHE_TEST_WIDTH{ 200.0f };                                // 검사 최대 너비
        constexpr std::size_t CACHE_CAPACITY{ 1024 };                              // 캐시 최대 칸 수
        constexpr std::size_t CACHE_OVERFLOW_COUNT{ CACHE_CAPACITY + 1 };          // 넘치게 넣을 글자 수
        constexpr std::uint64_t ONE_STEP{ 1 };                                     // 한 번 늘어남
        try
        {
            Views::OverlayWindow window;                                           // 숨은 투명 창
            Views::DX11Renderer renderer{ window.GetNativeHandle(), window.GetDPI(), Views::SurfaceMode::SURFACE_TRANSPARENT };   // 투명 렌더러
            Core::TextStyle style{ CACHE_TEST_SIZE };                              // 기본 스타일 (왼쪽 정렬)
            const std::wstring_view sample{ L"테스트" };                           // 검사 글자

            // 같은 글자를 두 번 재면 같은 크기 + 적중만 늘어남
            const Core::SizeF first = renderer.MeasureString(sample, style, CACHE_TEST_WIDTH);    // 첫 측정 (miss)
            const Views::TextLayoutCacheStats afterFirst = renderer.GetTextLayoutCacheStats();    // 첫 측정 뒤
            const Core::SizeF second = renderer.MeasureString(sample, style, CACHE_TEST_WIDTH);   // 두 번째 (hit)
            const Views::TextLayoutCacheStats afterSecond = renderer.GetTextLayoutCacheStats();   // 두 번째 뒤
            const bool isHit = first.m_width == second.m_width && first.m_height == second.m_height
                && afterSecond.m_hitCount == afterFirst.m_hitCount + ONE_STEP && afterSecond.m_missCount == afterFirst.m_missCount;
            reporter.Check(isHit, "글자 배치 캐시 · 같은 글자 두 번 측정 (크기 같음 · hit +1 · miss 그대로)",
                std::format("hit {}→{} miss {}→{}", afterFirst.m_hitCount, afterSecond.m_hitCount, afterFirst.m_missCount, afterSecond.m_missCount));

            // 정렬만 다른 스타일은 측정용 키가 같아 같은 칸에 적중
            Core::TextStyle leading = style;                                       // 왼쪽
            leading.m_align = Core::TextAlign::LEADING;
            Core::TextStyle centered = style;                                      // 가운데
            centered.m_align = Core::TextAlign::CENTER;
            const Core::SizeF leadingSize = renderer.MeasureString(sample, leading, CACHE_TEST_WIDTH);    // 왼쪽 측정
            const Views::TextLayoutCacheStats beforeAlign = renderer.GetTextLayoutCacheStats();           // 가운데 측정 전
            const Core::SizeF centeredSize = renderer.MeasureString(sample, centered, CACHE_TEST_WIDTH);  // 가운데 측정
            const Views::TextLayoutCacheStats afterAlign = renderer.GetTextLayoutCacheStats();            // 가운데 측정 뒤
            const bool isAlignShared = leadingSize.m_width == centeredSize.m_width && leadingSize.m_height == centeredSize.m_height
                && afterAlign.m_hitCount == beforeAlign.m_hitCount + ONE_STEP && afterAlign.m_missCount == beforeAlign.m_missCount;
            reporter.Check(isAlignShared, "글자 배치 캐시 · 정렬만 다른 스타일은 같은 칸 적중 (결과 같음)");

            // 서로 다른 글자 1025개 → 밀어내기 발생 · 칸 수는 1024 이하 · 첫 글자는 다시 miss
            std::wstring firstText;                                                // 가장 먼저 잰 글자
            for (std::size_t index = 0; index < CACHE_OVERFLOW_COUNT; ++index)
            {
                const std::wstring text = std::format(L"캐시검사{}", index);       // 서로 다른 글자
                if (index == 0) firstText = text;                                  // 첫 글자 기억
                (void)renderer.MeasureString(text, style, CACHE_TEST_WIDTH);       // 측정 (칸 채움)
            }
            const Views::TextLayoutCacheStats afterFill = renderer.GetTextLayoutCacheStats();   // 채운 뒤
            (void)renderer.MeasureString(firstText, style, CACHE_TEST_WIDTH);      // 밀려난 첫 글자 다시 측정
            const Views::TextLayoutCacheStats afterRetry = renderer.GetTextLayoutCacheStats();  // 다시 잰 뒤
            const bool isEvicted = afterFill.m_evictCount >= 1 && afterFill.m_entryCount <= CACHE_CAPACITY
                && afterRetry.m_missCount > afterFill.m_missCount && afterRetry.m_entryCount <= CACHE_CAPACITY;
            reporter.Check(isEvicted, "글자 배치 캐시 · 1025개 측정 시 LRU 밀어내기 (evict ≥ 1 · 칸 ≤ 1024 · 첫 글자 다시 miss)",
                std::format("evict {} entry {} miss {}→{}", afterFill.m_evictCount, afterFill.m_entryCount, afterFill.m_missCount, afterRetry.m_missCount));

            // 글자 위치: 글자 수 + 1개 · 값이 줄어들지 않음
            const std::wstring_view caretText{ L"가나다라마" };                    // 위치 검사 글자
            const std::vector<float> carets = renderer.MeasureCaretPositions(caretText, style);   // 글자 위치들
            bool isMonotonic = !carets.empty();                                    // 단조 증가 여부
            for (std::size_t index = 1; index < carets.size(); ++index)
                if (carets[index] < carets[index - 1]) isMonotonic = false;        // 줄어들면 실패
            if (carets.size() >= 2 && !(carets.back() > carets.front())) isMonotonic = false;     // 전체로는 늘어나야 함
            reporter.Check(carets.size() == caretText.size() + 1 && isMonotonic, "글자 배치 캐시 · 글자 위치 개수(글자 수+1) · 단조 증가",
                std::format("개수 {}", carets.size()));

            // 너비 0 사각형은 예전 DrawText 경로 → 예외 없이 캐시 수치 그대로
            if (renderer.BeginFrame())
            {
                renderer.Clear(OVERLAY_TEST_CLEAR);                                // 투명으로
                const Views::TextLayoutCacheStats beforeDraw = renderer.GetTextLayoutCacheStats();   // 그리기 전
                bool isNoThrow = true;                                             // 예외 없음
                try { renderer.DrawString(sample, Core::RectF{ 0.0f, 0.0f, 0.0f, CACHE_TEST_SIZE }, Core::Color{ 1.0f, 1.0f, 1.0f, 1.0f }, style); }
                catch (...) { isNoThrow = false; }                                 // 예외가 나면 실패
                const Views::TextLayoutCacheStats afterDraw = renderer.GetTextLayoutCacheStats();    // 그린 뒤
                renderer.EndFrame();                                               // 내보내기
                reporter.Check(isNoThrow && afterDraw.m_hitCount == beforeDraw.m_hitCount && afterDraw.m_missCount == beforeDraw.m_missCount,
                    "글자 배치 캐시 · 너비 0 사각형 DrawString은 DrawText 경로 (예외 없음 · hit/miss 그대로)");
            }
            else reporter.Note("글자 배치 캐시 너비 0 검사 건너뜀 (그릴 대상 없음)");   // 그릴 수 없는 환경
        }
        catch (const std::exception& error)
        {
            reporter.Note(std::format("글자 배치 캐시 검사 건너뜀 (렌더러를 만들 수 없음: {})", error.what()));   // 헤드리스 불가
        }
    }

    // 설정 탭 부품 · 요소 투명도 · 프로그램 아이콘 (v1.9.3)
    void CheckOverlaySetup(Reporter& reporter)
    {
        // 값 막대: 10 ~ 100 · 5 단위, 가로 100 + 손잡이 여백
        constexpr double SLIDER_MIN{ 10.0 };                                           // 최솟값
        constexpr double SLIDER_MAX{ 100.0 };                                          // 최댓값
        constexpr double SLIDER_STEP{ 5.0 };                                           // 단위
        constexpr float SLIDER_LEFT{ 0.0f };                                           // 부품 왼쪽
        constexpr float SLIDER_RIGHT{ 114.0f };                                        // 부품 오른쪽 (손잡이 반지름 7 × 2 + 막대 100)
        double committed = 0.0;                                                        // 놓을 때 받은 값
        Views::UI::Slider slider{ SLIDER_MIN, SLIDER_MAX, SLIDER_STEP, nullptr, [&committed](double value) { committed = value; } };
        slider.SetBounds(Core::RectF{ SLIDER_LEFT, 0.0f, SLIDER_RIGHT, 32.0f });       // 위치
        const bool isEnds = slider.ValueFromX(-50.0f) == SLIDER_MIN && slider.ValueFromX(500.0f) == SLIDER_MAX;   // 범위 밖은 끝 값
        const bool isMiddle = slider.ValueFromX(7.0f + 50.0f) == 55.0;                 // 가운데 = 55
        const bool isStep = slider.ValueFromX(7.0f + 51.0f) == 55.0 && slider.ValueFromX(7.0f + 54.0f) == 60.0;   // 5 단위 반올림
        slider.SetValue(83.0);                                                         // 코드로 바꾸기 (85로 맞춤)
        const bool isNormalized = slider.GetValue() == 85.0;
        const bool isKey = slider.OnKeyDown(Core::KeyEvent{ Core::Key::KEY_RIGHT }) && slider.GetValue() == 90.0 && committed == 90.0;   // → 키 = 한 칸 + 저장
        reporter.Check(isEnds && isMiddle && isStep && isNormalized && isKey, "설정 탭 · 값 막대 (범위 · 5 단위 · 키 · 놓을 때 저장)");

        // 요소 투명도 (패널 전체, 10% ~ 100%)
        Views::CharacterPanel panel{ nullptr, nullptr, nullptr };                      // 아무 패널
        panel.SetAlpha(0.0f);                                                          // 너무 작음
        const bool isLow = std::abs(panel.GetAlpha() - 0.1f) < 0.001f;                 // 10%로
        panel.SetAlpha(2.0f);                                                          // 너무 큼
        const bool isHigh = std::abs(panel.GetAlpha() - 1.0f) < 0.001f;                // 100%로
        reporter.Check(isLow && isHigh, "설정 탭 · 요소 투명도 범위 (10% ~ 100%)");

        // 프로그램 아이콘 (exe 리소스 → 메뉴 로고 그림)
        constexpr int ICON_PIXELS{ 64 };                                               // 읽을 크기
        const auto icon = Views::MainWindow::LoadProgramIconImage(ICON_PIXELS);        // 아이콘 그림
        const bool hasOpaque = icon && std::ranges::any_of(std::views::iota(std::size_t{ 0 }, icon->m_pixels.size() / 4),
            [&icon](std::size_t index) { return icon->m_pixels[index * 4 + 3] != 0; }); // 보이는 픽셀이 있음
        reporter.Check(icon && icon->m_width == ICON_PIXELS && icon->m_height == ICON_PIXELS && hasOpaque, "프로그램 아이콘 (exe 리소스 64×64)");
    }

    // 미니 모드 패널: ◀ 처음 → 끝, ▶ 끝 → 처음 순환 + 안내 탭은 입력을 받지 않음 (창 없이 패널만)
    void CheckMiniToolPanel(Reporter& reporter)
    {
        constexpr float PANEL_WIDTH{ 1000.0f };          // 검사 패널 가로
        constexpr float PANEL_HEIGHT{ 640.0f };          // 검사 패널 세로
        constexpr float PREVIOUS_X{ 15.0f };             // ◀ 단추 안 X (안쪽 여백 10 + 5)
        constexpr float NEXT_X{ PANEL_WIDTH - 15.0f };   // ▶ 단추 안 X
        constexpr float SWITCHER_Y{ 40.0f };             // 탭 고르기 줄 안 Y (머리말 28 + 여백 5 + 7)
        constexpr std::size_t TOOL_COUNT{ 3 };           // 검사 탭 수
        constexpr std::size_t LAST_INDEX{ TOOL_COUNT - 1 };   // 마지막 탭

        std::array<Views::OverlayPlaceholderTool, TOOL_COUNT> tools;                   // 가짜 탭들 (안내 탭 재사용)
        const std::array<std::reference_wrapper<Core::ToolManager>, TOOL_COUNT> toolRefs{ tools[0], tools[1], tools[2] };   // 탭 목록
        std::vector<std::size_t> changes;                                              // 바뀐 탭 번호 기록
        Views::MiniToolPanel panel{ toolRefs, 0, [&changes](std::size_t index) { changes.push_back(index); } };   // 첫 탭부터
        panel.SetBounds(Core::RectF{ 0.0f, 0.0f, PANEL_WIDTH, PANEL_HEIGHT });         // 위치 · 크기

        const auto click = [&panel](float x, float y)                                  // 왼쪽 누르고 떼기
            {
                (void)panel.HandleInput(Core::MouseButtonEvent{ x, y, Core::MouseButton::MOUSE_BUTTON_LEFT, true, 1 }, true);
                (void)panel.HandleInput(Core::MouseButtonEvent{ x, y, Core::MouseButton::MOUSE_BUTTON_LEFT, false, 1 }, true);
            };
        click(PREVIOUS_X, SWITCHER_Y);                                                 // ◀ (처음 → 끝)
        const bool isWrappedBack = panel.GetToolIndex() == LAST_INDEX;                 // 끝으로 갔는지
        click(NEXT_X, SWITCHER_Y);                                                     // ▶ (끝 → 처음)
        const bool isWrappedForward = panel.GetToolIndex() == 0;                       // 처음으로 갔는지
        const bool isNotified = changes == std::vector<std::size_t>{ LAST_INDEX, 0 }; // 바꿀 때마다 알림
        const bool isPlaceholderPassive = !tools[0].HandleInput(Core::KeyEvent{ Core::Key::KEY_ENTER });   // 안내 탭은 입력을 안 받음
        reporter.Check(isWrappedBack && isWrappedForward && isNotified && isPlaceholderPassive, "인게임 오버레이 · 미니 모드 탭 순환",
            std::format("◀ {} · ▶ {} · 알림 {}개", isWrappedBack, isWrappedForward, changes.size()));
    }

    namespace  // 이 파일에서만 쓰는 상수 · 도우미
    {
        // 검사용 패널 (내용은 비움, 위치 계산만 확인)
        class DummyPanel final : public Views::OverlayPanel
        {
        public:
            DummyPanel() : OverlayPanel{ "dummy", L"검사", Core::SizeF{ DUMMY_PANEL_WIDTH, DUMMY_PANEL_HEIGHT }, true} {}   // 기본 크기 320 x 180

        protected:
            void RenderContent(Core::Renderer&, const Core::RectF&) override {}   // 그릴 내용 없음

        private:
            static constexpr float DUMMY_PANEL_WIDTH{ 320.0f };    // 검사 패널 가로
            static constexpr float DUMMY_PANEL_HEIGHT{ 180.0f };   // 검사 패널 세로
        };
    }

    // ===== 오버레이 새 기본 크기 · 저장 크기 유지 · 딜 지분 다음 단계까지 =====
    void CheckOverlaySizes(Reporter& reporter)   // 패널 크기 · 지분 검사
    {
        constexpr double GAP_TOLERANCE{ 1e-9 };      // 지분 비교 허용 오차
        constexpr float SIZE_TOLERANCE{ 0.5f };      // 크기 비교 허용 오차
        constexpr float PANEL_LEFT{ 10.0f };         // 시험 패널 왼쪽 · 위
        constexpr double UPDATE_SECONDS{ 0.1 };      // 갱신 한 번의 시간

        const auto isGap{ [](double share, int raidSize, double expected)   // 모자란 지분 비교
        {
            const std::optional<double> gap{ Views::DamagePanel::GetNextStageGap(share, raidSize) };   // 실제 값
            return gap.has_value() && std::abs(*gap - expected) < GAP_TOLERANCE;   // 기대값과 같음
        } };   // 비교 끝
        reporter.Check(isGap(0.186, Views::DamagePanel::RAID_SIZE_EIGHT, 0.014) && isGap(0.10, Views::DamagePanel::RAID_SIZE_EIGHT, 0.05)   // 8인 기준
            && !Views::DamagePanel::GetNextStageGap(0.20, Views::DamagePanel::RAID_SIZE_EIGHT).has_value() && isGap(0.25, Views::DamagePanel::RAID_SIZE_FOUR, 0.05),   // 최고 단계 · 4인
            "오버레이 · 딜 지분 다음 단계까지 (8인 18.6% → 1.4%p · 10% → 5%p · 20% 없음 · 4인 25% → 5%p)");   // 검사 이름

        Views::BuffPanel buff{ nullptr };                               // 버프 패널
        Views::DamagePanel damage{ nullptr, nullptr, nullptr };         // 딜 지분 패널
        Views::CharacterPanel character{ nullptr, nullptr, nullptr };   // 캐릭터 패널
        // 크기를 넣고 한 번 갱신해도 그대로인지
        const auto isKept{ [](Views::OverlayPanel& panel, float width, float height)   // 저장 크기 유지 확인
        {
            panel.SetBounds(Core::RectF{ PANEL_LEFT, PANEL_LEFT, PANEL_LEFT + width, PANEL_LEFT + height });   // 저장 크기
            panel.Update(UPDATE_SECONDS);   // 높이 맞추기
            const Core::RectF& bounds{ panel.GetUserBounds() };   // 저장할 값
            return std::abs(bounds.GetWidth() - width) < SIZE_TOLERANCE && std::abs(bounds.GetHeight() - height) < SIZE_TOLERANCE;   // 그대로인지
        } };   // 유지 확인 끝
        const auto isDefault{ [&isKept](Views::OverlayPanel& panel, float width, float height)   // 기본 크기 비교
        {
            const Core::SizeF size{ panel.GetDefaultSize() };   // 기본 크기
            return std::abs(size.m_width - width) < SIZE_TOLERANCE && std::abs(size.m_height - height) < SIZE_TOLERANCE && isKept(panel, width, height);   // 값 · 유지
        } };   // 기본 크기 확인 끝
        const bool isBuffDefault{ isDefault(buff, 392.0f, 150.0f) };              // 버프 새 기본
        const bool isDamageDefault{ isDefault(damage, 300.0f, 142.0f) };          // 딜 지분 새 기본
        const bool isCharacterDefault{ isDefault(character, 320.0f, 106.0f) };    // 캐릭터 새 기본
        reporter.Check(isBuffDefault && isDamageDefault && isCharacterDefault, "오버레이 · 새 기본 크기 (버프 392x150 · 딜 지분 300x142 · 캐릭터 320x106)",   // 검사 이름
            std::format("버프 {} · 딜 지분 {} · 캐릭터 {}", isBuffDefault, isDamageDefault, isCharacterDefault));   // 실제 값

        const bool isBuffSaved{ isKept(buff, 332.0f, 123.0f) };               // 예전 버프 크기
        const bool isDamageSaved{ isKept(damage, 300.0f, 109.0f) };           // 예전 딜 지분 크기
        const bool isCharacterSaved{ isKept(character, 320.0f, 87.0f) };      // 예전 캐릭터 크기
        reporter.Check(isBuffSaved && isDamageSaved && isCharacterSaved, "오버레이 · 저장한 크기 유지 (버프 332x123 · 딜 지분 300x109 · 캐릭터 320x87)",   // 검사 이름
            std::format("버프 {} · 딜 지분 {} · 캐릭터 {}", isBuffSaved, isDamageSaved, isCharacterSaved));   // 실제 값
    }

    // ===== 오버레이 패널 사용자 위치 (작은 창에 끌려가도 원래 자리로 복귀) =====
    void CheckPanelUserBounds(Reporter& reporter)
    {
        const Core::RectF saved{ 855.0f, 677.0f, 1175.0f, 857.0f };        // 저장된 사용자 위치
        const Core::RectF smallArea{ 0.0f, 0.0f, 800.0f, 600.0f };         // 게임이 처음 띄우는 작은 창
        const Core::RectF bigArea{ 0.0f, 0.0f, 1920.0f, 1080.0f };         // 실제 게임 화면
        const Core::RectF pulled{ 480.0f, 420.0f, 800.0f, 600.0f };        // 작은 창 안으로 끌려온 자리

        DummyPanel panel;                                                   // 검사 패널
        panel.SetBounds(saved);                                             // 저장된 위치 불러오기
        panel.ClampInto(smallArea);                                         // 작은 창
        const bool isPulled = panel.GetBounds() == pulled && panel.GetUserBounds() == saved;   // 그리는 위치만 끌림
        panel.ClampInto(bigArea);                                           // 큰 창으로 복귀
        const bool isRestored = panel.GetBounds() == saved && panel.GetUserBounds() == saved;  // 원래 자리
        reporter.Check(isPulled && isRestored, "오버레이 패널 · 작은 창에 끌려도 사용자 위치 유지 (큰 창에서 원래 자리)",
            std::format("끌림 {} · 복귀 {}", isPulled, isRestored));

        const Core::RectF huge{ 0.0f, 0.0f, 900.0f, 700.0f };              // 영역보다 큰 패널
        DummyPanel big;                                                     // 큰 패널
        big.SetBounds(huge);                                                // 위치 지정
        big.ClampInto(smallArea);                                           // 영역에 맞춤
        reporter.Check(big.GetBounds() == smallArea && big.GetUserBounds() == huge, "오버레이 패널 · 영역보다 큰 패널은 줄여 그리고 사용자 크기 유지");

        DummyPanel empty;                                                   // 빈 영역 검사 패널
        empty.SetBounds(saved);                                             // 위치 지정
        empty.ClampInto(smallArea);                                         // 먼저 끌림
        empty.ClampInto(Core::RectF{});                                     // 빈 영역
        reporter.Check(empty.GetBounds() == empty.GetUserBounds() && empty.GetBounds() == saved, "오버레이 패널 · 빈 영역이면 사용자 위치 그대로");

        // 드래그: 누르기만 했다가 떼기 → 사용자 위치 유지
        constexpr float HEADER_X{ 150.0f };                                 // 머리말 위 가로
        constexpr float HEADER_Y{ 110.0f };                                 // 머리말 위 세로
        constexpr float OFFSCREEN_X{ 2050.0f };                             // 화면 밖 가로
        const Core::RectF start{ 100.0f, 100.0f, 420.0f, 280.0f };          // 시작 위치
        DummyPanel click;                                                   // 클릭 검사
        click.SetBounds(start);                                             // 위치 지정
        click.ClampInto(smallArea);                                         // 작은 창으로 끌림 (사용자 위치는 그대로여야 함)
        const Core::RectF visible{ click.GetBounds() };                     // 지금 보이는 위치
        (void)click.HandleInput(Core::MouseButtonEvent{ visible.m_left + HEADER_X, visible.m_top + HEADER_Y, Core::MouseButton::MOUSE_BUTTON_LEFT, true, 1 }, true);
        (void)click.HandleInput(Core::MouseButtonEvent{ visible.m_left + HEADER_X, visible.m_top + HEADER_Y, Core::MouseButton::MOUSE_BUTTON_LEFT, false, 1 }, true);
        reporter.Check(click.GetUserBounds() == start, "오버레이 패널 · 누르기만 하고 떼면 사용자 위치 유지");

        // 드래그: 화면 밖에 놓기 → 끌어온 자리가 새 사용자 위치
        DummyPanel drag;                                                    // 드래그 검사
        drag.SetBounds(start);                                              // 위치 지정
        drag.ClampInto(bigArea);                                            // 영역 기억
        (void)drag.HandleInput(Core::MouseButtonEvent{ HEADER_X, HEADER_Y, Core::MouseButton::MOUSE_BUTTON_LEFT, true, 1 }, true);
        (void)drag.HandleInput(Core::MouseMoveEvent{ OFFSCREEN_X, HEADER_Y }, true);
        (void)drag.HandleInput(Core::MouseButtonEvent{ OFFSCREEN_X, HEADER_Y, Core::MouseButton::MOUSE_BUTTON_LEFT, false, 1 }, true);
        reporter.Check(drag.GetUserBounds().m_right == bigArea.m_right && drag.GetUserBounds() == drag.GetBounds(), "오버레이 패널 · 화면 밖에 놓으면 끌어온 자리를 사용자 위치로",
            std::format("오른쪽 {}", drag.GetUserBounds().m_right));
    }

    // ===== 입력칸 붙여넣기 (칸 전체 바꾸기 옵션) =====
    void CheckTextBoxPaste(Reporter& reporter)
    {
        constexpr std::size_t PASTE_TEST_MAX_LENGTH{ 64 };   // 입력칸 길이 제한 (넉넉히)
        const std::wstring oldKey{ L"OLDKEY" };   // 칸에 있던 옛 글자
        const std::wstring newKey{ L"NEW" };      // 붙여 넣을 새 글자
        FakeClipboardPlatform platform{ newKey };   // 가짜 클립보드
        const auto PasteAfterHome = [&](bool isReplacingAll) -> std::wstring   // 커서를 맨 앞에 두고 Ctrl+V 한 결과
        {
            Views::UI::TextBox box{ platform, L"" };                                   // 입력칸
            box.SetMaxLength(PASTE_TEST_MAX_LENGTH);                                   // 길이 제한 넉넉히
            box.SetPasteReplacesAll(isReplacingAll);                                   // 옵션
            box.SetText(oldKey);                                                       // 옛 글자 (커서는 끝)
            (void)box.OnKeyDown(Core::KeyEvent{ Core::Key::KEY_HOME, false, false, false });   // 커서를 맨 앞으로 (선택 없음)
            (void)box.OnKeyDown(Core::KeyEvent{ Core::Key::KEY_V, true, false, false });       // Ctrl+V
            return box.GetText();                                                      // 결과
        };
        const std::wstring replaced{ PasteAfterHome(true) };    // 옵션 켬
        const std::wstring inserted{ PasteAfterHome(false) };   // 옵션 끔
        reporter.Check(replaced == newKey, "입력칸 붙여넣기 · 칸 전체 바꾸기 켜면 옛 글자가 사라짐", Core::TextEncoding::WideToUTF8(replaced));   // 통째로 교체
        reporter.Check(inserted == newKey + oldKey, "입력칸 붙여넣기 · 끄면 커서 위치에 끼워 넣음", Core::TextEncoding::WideToUTF8(inserted));   // 기존 동작 유지
    }

    namespace  // 이 파일에서만 쓰는 상수 · 도우미
    {
        // ===== 매니저 헤드리스 생성 · 주입 · 안 보는 탭 갱신 =====
        // 갱신 횟수만 세는 테스트용 탭 (UpdateBackground 기본 구현이 Update를 부르는지 확인)
        class CountingTool final : public ToolManager
        {
        public:
            [[nodiscard]] std::wstring_view GetTabTitle() const noexcept override { return L"test"; }   // 탭 이름
            void Initialize(ToolContext&) override {}                                                    // 할 일 없음
            void Shutdown() override {}                                                                  // 할 일 없음
            void OnActivated() override {}                                                               // 할 일 없음
            void OnDeactivated() override {}                                                             // 할 일 없음
            void Update(double) override { ++m_updateCount; }                                            // 호출 횟수 세기
            void Render(Renderer&, const RectF&) override {}                                             // 그리지 않음
            [[nodiscard]] bool HandleInput(const InputEvent&) override { return false; }                 // 입력 안 먹음
            [[nodiscard]] CursorShape GetCursor() const noexcept override { return CursorShape{}; }     // 기본 커서
            int m_updateCount{};   // Update 호출 횟수
        };

        // 탭 매니저를 Initialize 없이 만들어 두 갱신을 불러도 예외가 없는지
        template <typename Manager>
        void CheckHeadlessTab(Reporter& reporter, std::string_view name)
        {
            constexpr double HEADLESS_DELTA_SECONDS{ 0.1 };   // 가짜 프레임 시간
            try
            {
                Manager manager;                                   // 창 · 렌더러 없이 생성
                manager.Update(HEADLESS_DELTA_SECONDS);            // 보는 탭 갱신
                manager.UpdateBackground(HEADLESS_DELTA_SECONDS);  // 안 보는 탭 갱신
                reporter.Check(true, std::format("헤드리스 탭 · {} (생성 · Update · UpdateBackground · 소멸)", name));   // 통과
            }
            catch (const std::exception& error)
            {
                reporter.Check(false, std::format("헤드리스 탭 · {}", name), error.what());   // 예외
            }
        }
    }

    void CheckManagerInjection(Reporter& reporter)
    {
        constexpr double INJECTION_DELTA_SECONDS{ 0.1 };   // 가짜 프레임 시간
        // UpdateBackground 기본 구현 = Update 호출
        CountingTool tool;                                       // 더미 탭
        ToolManager& base{ tool };                               // 인터페이스로 호출
        base.UpdateBackground(INJECTION_DELTA_SECONDS);                              // 기본 구현
        reporter.Check(tool.m_updateCount == 1, "ToolManager::UpdateBackground 기본 구현이 Update를 1번 부름", std::format("{}번", tool.m_updateCount));

        // 탭 매니저 11개 (설정 탭은 아래 주입 검사)
        CheckHeadlessTab<Views::GemFinderManager>(reporter, "보석 검색기");
        CheckHeadlessTab<Views::AccessoryFinderManager>(reporter, "장신구 검색기");
        CheckHeadlessTab<Views::ArkGemFinderManager>(reporter, "아크 그리드 젬 검색기");
        CheckHeadlessTab<Views::EngravingFinderManager>(reporter, "각인서 검색기");
        CheckHeadlessTab<Views::RefineBookFinderManager>(reporter, "재련책 검색기");
        CheckHeadlessTab<Views::CalculatorManager>(reporter, "귀속재료 계산기");
        CheckHeadlessTab<Views::TrackerManager>(reporter, "낙원력 트래커");
        CheckHeadlessTab<Views::CombatSimulatorManager>(reporter, "전투력 시뮬레이터");
        CheckHeadlessTab<Views::RefineSimulatorManager>(reporter, "재련 시뮬레이터");
        CheckHeadlessTab<Views::InfusionCalculatorManager>(reporter, "마력 주입 계산기");
        CheckHeadlessTab<Views::FrontierRewardManager>(reporter, "가디언 프론티어 보상");   // 원정대 연결 없이 (저장 파일을 읽지 않음)

        // 주입: 계산기 · 트래커 → 화면 인식 → 오버레이 → 오버레이 설정
        try
        {
            Views::CalculatorManager calculator;                                  // 원정대 목록 제공자
            Views::TrackerManager tracker;                                        // 낙원력 요약 제공자
            Views::VisionManager vision{ calculator };                            // 계산기를 빌림
            Views::OverlayManager overlay{ vision, tracker };                     // 인식기 · 트래커를 빌림
            Views::OverlaySetupManager setup{ vision, overlay };                  // 두 매니저를 빌림
            setup.Update(INJECTION_DELTA_SECONDS);                                                    // 갱신
            setup.UpdateBackground(INJECTION_DELTA_SECONDS);                                          // 안 보는 탭 갱신
            reporter.Check(true, "주입 · 계산기 · 트래커 → 화면 인식 → 오버레이 → 설정 (Initialize 없이 생성 · 소멸)");
        }
        catch (const std::exception& error)
        {
            reporter.Check(false, "주입 · 매니저 연결", error.what());   // 예외
        }
    }

    // 귀속재료 계산기 캐릭터 선택: 0번 = 원정대 총합, 1번부터 캐릭터 + 총합 수량이 모든 캐릭터의 합인지
    void CheckCalculatorSelection(Reporter& reporter)
    {
        constexpr std::size_t CHARACTER_COUNT{ 3 };                                       // 가짜 캐릭터 수
        const Views::CalculatorSelection none{};                                          // 선택 없음
        const Views::CalculatorSelection roster{ true, std::nullopt };                    // 원정대 총합
        reporter.Check(Views::ResolveCalculatorSelection(0, CHARACTER_COUNT) == roster, "귀속재료 선택 · 맨 위 = 원정대 총합");   // 총합
        reporter.Check(Views::ResolveCalculatorSelection(1, CHARACTER_COUNT) == Views::CalculatorSelection{ false, 0 }
            && Views::ResolveCalculatorSelection(CHARACTER_COUNT, CHARACTER_COUNT) == Views::CalculatorSelection{ false, CHARACTER_COUNT - 1 },
            "귀속재료 선택 · 그 아래 = 첫 캐릭터 ~ 마지막 캐릭터");                          // 한 칸 밀림 확인
        reporter.Check(Views::ResolveCalculatorSelection(CHARACTER_COUNT + 1, CHARACTER_COUNT) == none
            && Views::ResolveCalculatorSelection(0, 0) == none && Views::ResolveCalculatorSelection(std::nullopt, CHARACTER_COUNT) == none,
            "귀속재료 선택 · 범위 밖 · 캐릭터 없음 = 선택 없음");                             // 경계 검사

        constexpr double FIRST_QUANTITY{ 1200.0 };                                        // 첫 캐릭터 수량
        constexpr double SECOND_QUANTITY{ 300.0 };                                        // 둘째 캐릭터 상위 칸
        constexpr double SECOND_OLD_QUANTITY{ 45.0 };                                     // 둘째 캐릭터에 남은 옛 하위 칸
        const std::string_view key{ Core::APPConstants::MAT_KEYS[1] };                    // 첫 재료
        Models::Character first;                                                          // 첫 캐릭터
        Models::Character second;                                                         // 둘째 캐릭터
        first.GetMaterial(key).SetTopQty(FIRST_QUANTITY);                                 // 수량 입력
        second.GetMaterial(key).SetTopQty(SECOND_QUANTITY);                               // 상위 칸
        second.GetMaterial(key).SetBottomQty(SECOND_OLD_QUANTITY);                        // 하위 칸도 빠지지 않아야 함
        const std::array<const Models::Character*, 2> characters{ &first, &second };      // 원정대
        const double total{ Views::SumMaterialQuantity(characters, key) };                // 합계
        reporter.Check(total == FIRST_QUANTITY + SECOND_QUANTITY + SECOND_OLD_QUANTITY, "귀속재료 총합 · 모든 캐릭터 수량의 합", std::format("{}", total));   // 1545
    }

    // 다른 인식이 길어져 버프 읽기가 늦어도 패널이 꺼지지 않고, 새로 읽은 화면에 없으면 꺼지는지
    void CheckBuffPanelKeep(Reporter& reporter)
    {
        constexpr double UPDATE_SECONDS{ 0.2 };                        // 갱신 한 번 (값 받는 간격 0.1초보다 김)
        constexpr double ICON_SECONDS{ 12.0 };                         // 아이콘 남은 시간
        constexpr std::chrono::milliseconds LATE_AGE{ 1000 };          // 늦어진 읽기 나이 (유예 0.6초보다 김)
        const auto now{ std::chrono::steady_clock::now() };            // 기준 시각
        Vision::BuffIcon icon;                                         // 걸린 버프
        icon.m_kind = Vision::BuffKind::BUFF_GRENADE;                  // 암흑 수류탄
        icon.m_seconds = ICON_SECONDS;                                 // 남은 시간
        std::optional<Vision::BuffSample> sample{ Vision::BuffSample{ Vision::BuffReading{ { icon } }, now - LATE_AGE } };   // 1초 전에 읽은 값
        Views::BuffPanel panel{ [&sample] { return sample; } };        // 그 값을 받는 패널

        panel.Update(UPDATE_SECONDS);                                  // 늦은 값 반영
        reporter.Check(panel.IsContentAvailable(), "버프 패널 · 읽기가 1초 늦어도 유지");   // 켜져 있어야 함

        sample = Vision::BuffSample{ Vision::BuffReading{}, now };     // 새로 읽은 화면에 버프 없음
        panel.Update(UPDATE_SECONDS);                                  // 반영
        reporter.Check(!panel.IsContentAvailable(), "버프 패널 · 새 화면에 없으면 끝");   // 꺼져야 함
    }
}
