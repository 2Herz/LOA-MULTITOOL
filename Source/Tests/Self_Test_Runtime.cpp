module LostArkMultiTool.Core.SelfTest.Checks;  // 자체 검사 · 실행 중 부담과 안정성 (중복 실행 막기 · 바뀔 때만 그리기 · 인식 다시 시작 · 게임 창 확인 · 부위 계산)

import std;  // 표준 라이브러리
import LostArkMultiTool.Core.FrameSignature;   // 화면 요약
import LostArkMultiTool.Core.Renderer;         // 렌더러 인터페이스
import LostArkMultiTool.Core.SelfTest.Support; // 검사 공통 도구
import LostArkMultiTool.Core.SingleInstance;   // 중복 실행 막기
import LostArkMultiTool.Views.OverlayManager;          // 그려야 하는지 판단
import LostArkMultiTool.Views.ParadisePanel;           // 낙원력 패널
import LostArkMultiTool.Views.ParadiseSummaryProvider;   // 낙원력 요약 형식
import LostArkMultiTool.Models.CombatPhaseData;       // 묶음
import LostArkMultiTool.Services.InfusionCalculator;  // 마력 주입 계산
import LostArkMultiTool.Vision.GameWindowFinder;      // 게임 창 확인
import LostArkMultiTool.Vision.ScreenWatcher;         // 인식 다시 시작

namespace LostArkMultiTool::Core::SelfTest  // 자체 검사 네임스페이스
{
    namespace  // 이 파일에서만 쓰는 도우미
    {
        // 크기만 알려 주는 렌더러 (FrameSignature가 크기 재기를 맡길 곳)
        class SizeOnlyRenderer final : public Core::Renderer
        {
        public:
            [[nodiscard]] float GetWidth() const noexcept override { return SCREEN_WIDTH; }     // 화면 너비
            [[nodiscard]] float GetHeight() const noexcept override { return SCREEN_HEIGHT; }   // 화면 높이
            void Clear(const Core::Color&) override {}                                          // 아래 그리기는 모두 불리지 않음
            void FillRect(const Core::RectF&, const Core::Color&) override {}                   // 사용 안 함
            void DrawRect(const Core::RectF&, const Core::Color&, float) override {}            // 사용 안 함
            void FillRoundedRect(const Core::RectF&, float, const Core::Color&) override {}     // 사용 안 함
            void DrawRoundedRect(const Core::RectF&, float, const Core::Color&, float) override {}   // 사용 안 함
            void DrawLine(float, float, float, float, const Core::Color&, float) override {}         // 사용 안 함
            void DrawDashedLine(float, float, float, float, const Core::Color&, float) override {}   // 사용 안 함
            void FillEllipse(const Core::PointF&, float, float, const Core::Color&) override {}      // 사용 안 함
            void DrawEllipse(const Core::PointF&, float, float, const Core::Color&, float) override {}   // 사용 안 함
            void DrawCurve(const Core::PointF&, std::span<const Core::BezierSegment>, const Core::Color&, float) override {}   // 사용 안 함
            void FillCurveArea(const Core::PointF&, std::span<const Core::BezierSegment>, float, float, const Core::Color&, const Core::Color&) override {}   // 사용 안 함
            void DrawString(std::wstring_view, const Core::RectF&, const Core::Color&, const Core::TextStyle&) override {}   // 사용 안 함
            [[nodiscard]] Core::SizeF MeasureString(std::wstring_view, const Core::TextStyle&, float) override { return Core::SizeF{ SCREEN_WIDTH, SCREEN_HEIGHT }; }   // 고정 크기
            [[nodiscard]] std::vector<float> MeasureCaretPositions(std::wstring_view text, const Core::TextStyle&) override { return std::vector<float>(text.size() + 1); }   // 글자 경계 수만큼
            void DrawImage(const Core::ImageData&, const Core::RectF&, float) override {}       // 사용 안 함
            void PushClip(const Core::RectF&) override {}   // 사용 안 함
            void PopClip() override {}                      // 사용 안 함
            void PushOpacity(float) override {}             // 사용 안 함
            void PopOpacity() override {}                   // 사용 안 함

            static constexpr float SCREEN_WIDTH{ 640.0f };    // 가짜 너비
            static constexpr float SCREEN_HEIGHT{ 480.0f };   // 가짜 높이
        };
    }

    // 화면 요약: 같은 그리기 = 같은 값, 하나라도 다르면 다른 값
    void CheckFrameSignature(Reporter& reporter)
    {
        SizeOnlyRenderer measurer;   // 크기 재기용
        const Core::RectF rect{ 1.0f, 2.0f, 30.0f, 40.0f };        // 기준 위치
        const Core::Color color{ 0.1f, 0.2f, 0.3f, 1.0f };         // 기준 색
        const Core::TextStyle style{};                             // 기준 글자 모양
        Core::ImageData image{ .m_width = 1, .m_height = 1, .m_version = 1 };   // 기준 그림
        const auto summarize{ [&measurer](const auto& paint) { Core::FrameSignature signature{ measurer }; paint(signature); return signature.GetValue(); } };   // 그리기 → 요약

        const auto paintBase{ [&](Core::Renderer& target)   // 기준 화면
        {
            target.Clear(color);                                  // 배경
            target.FillRect(rect, color);                         // 사각형
            target.DrawString(L"골드 100", rect, color, style);   // 글자
            target.DrawImage(image, rect, 1.0f);                  // 그림
        } };
        const std::uint64_t base{ summarize(paintBase) };   // 기준 값
        reporter.Check(base == summarize(paintBase), "화면 요약 · 같은 화면은 같은 값");   // 다시 그려도 같음

        const std::uint64_t firstImage{ summarize([&](Core::Renderer& target) { target.DrawImage(image, rect, 1.0f); }) };   // 그림 바꾸기 전
        ++image.m_version;   // 그림 내용이 바뀜
        const std::uint64_t secondImage{ summarize([&](Core::Renderer& target) { target.DrawImage(image, rect, 1.0f); }) };  // 그림 바꾼 뒤

        const Core::RectF movedRect{ 1.0f, 2.0f, 30.0f, 41.0f };      // 1만큼 다른 위치
        const Core::Color fadedColor{ 0.1f, 0.2f, 0.3f, 0.99f };      // 조금 투명한 색
        const std::vector<std::uint64_t> values   // 모두 달라야 하는 화면들
        {
            base, firstImage, secondImage,                                                                    // 기준 · 그림 두 가지
            summarize([](Core::Renderer&) {}),                                                                // 빈 화면
            summarize([&](Core::Renderer& target) { target.FillRect(rect, color); }),                         // 사각형
            summarize([&](Core::Renderer& target) { target.FillRect(movedRect, color); }),                    // 위치가 다름
            summarize([&](Core::Renderer& target) { target.FillRect(rect, fadedColor); }),                    // 색이 다름
            summarize([&](Core::Renderer& target) { target.DrawRect(rect, color, 1.0f); }),                   // 명령이 다름
            summarize([&](Core::Renderer& target) { target.FillRect(rect, color); target.FillRect(movedRect, color); }),   // 두 개
            summarize([&](Core::Renderer& target) { target.FillRect(movedRect, color); target.FillRect(rect, color); }),   // 순서가 다름
            summarize([&](Core::Renderer& target) { target.DrawString(L"골드 100", rect, color, style); }),   // 글자
            summarize([&](Core::Renderer& target) { target.DrawString(L"골드 101", rect, color, style); }),   // 글자가 다름
            summarize([&](Core::Renderer& target) { target.PushClip(rect); target.PopClip(); }),              // 자르기
            summarize([&](Core::Renderer& target) { target.PushOpacity(1.0f); target.PopOpacity(); }),        // 투명도
        };
        const std::set<std::uint64_t> uniqueValues(values.begin(), values.end());   // 겹치는 값 제거
        reporter.Check(uniqueValues.size() == values.size(), "화면 요약 · 하나라도 다르면 다른 값", std::format("{} / {}", uniqueValues.size(), values.size()));   // 모두 다름

        Core::FrameSignature signature{ measurer };   // 크기 확인용
        reporter.Check(signature.GetWidth() == SizeOnlyRenderer::SCREEN_WIDTH && signature.GetHeight() == SizeOnlyRenderer::SCREEN_HEIGHT
            && signature.MeasureString(L"글자", style, 1.0f).m_width == SizeOnlyRenderer::SCREEN_WIDTH, "화면 요약 · 크기는 실제 렌더러 값");   // 그대로 전달
    }

    // 인식 다시 시작: 예외가 나도 밖으로 나가지 않고 다시 실행, 멈춤 요청이면 쉬는 중에도 바로 끝
    void CheckWatcherRestart(Reporter& reporter)
    {
        constexpr std::chrono::milliseconds SHORT_DELAY{ 1 };         // 바로 다시
        constexpr std::chrono::seconds LONG_DELAY{ 30 };              // 멈춤 요청이 없으면 오래 걸림
        constexpr std::chrono::seconds STOP_LIMIT{ 5 };               // 이 안에 끝나야 함
        constexpr int SUCCESS_RUN{ 3 };                               // 세 번째에 정상으로 끝남
        int runCount{};                       // 실행한 수
        std::vector<std::string> details;     // 알려 준 오류
        Vision::ScreenWatcher::RunWithRestart(std::stop_token{}, SHORT_DELAY, [&runCount]   // 두 번 실패, 세 번째 성공
        {
            ++runCount;                                                       // 실행
            if (runCount == 1) throw std::runtime_error{ "first" };           // 일반 예외
            if (runCount < SUCCESS_RUN) throw runCount;                       // std::exception이 아닌 예외
        }, [&details](std::string_view detail) { details.emplace_back(detail); });   // 기록
        reporter.Check(runCount == SUCCESS_RUN && details.size() == 2 && details.front() == "first" && !details.back().empty(),
            "화면 인식 · 오류가 나도 다시 시작", std::format("실행 {} · 오류 {}", runCount, details.size()));   // 결과

        std::stop_source stopSource;          // 멈춤 요청
        int stoppedRuns{};                    // 실행한 수
        const auto start{ std::chrono::steady_clock::now() };   // 시작
        Vision::ScreenWatcher::RunWithRestart(stopSource.get_token(), LONG_DELAY, [&stoppedRuns] { ++stoppedRuns; throw std::runtime_error{ "stop" }; },
            [&stopSource](std::string_view) { stopSource.request_stop(); });   // 오류가 나자마자 멈춤 요청
        reporter.Check(stoppedRuns == 1 && std::chrono::steady_clock::now() - start < STOP_LIMIT, "화면 인식 · 멈춤 요청이면 다시 시작하지 않음");   // 바로 끝남
    }

    // 게임 창 확인: 없는 창 · 프로세스 번호가 다른 창은 게임 창으로 보지 않음
    void CheckGameWindowRefresh(Reporter& reporter)
    {
        reporter.Check(!Vision::GameWindowFinder::Refresh(Vision::GameWindowInfo{}).has_value(), "게임 창 확인 · 없는 창");   // 빈 핸들
        const auto found{ Vision::GameWindowFinder::Find() };   // 게임이 켜져 있으면 실제 창으로 확인
        if (!found.has_value())   // 게임이 꺼져 있음
        {
            reporter.Note("게임이 꺼져 있어 실제 창 확인은 건너뜀");   // 안내
            return;
        }
        Vision::GameWindowInfo changed{ *found };   // 프로세스 번호가 다른 창
        ++changed.m_processId;                      // 번호를 바꿈
        const auto refreshed{ Vision::GameWindowFinder::Refresh(*found) };   // 다시 확인
        reporter.Check(refreshed.has_value() && refreshed->m_handle == found->m_handle && refreshed->m_processId == found->m_processId
            && refreshed->m_isGameProcess == found->m_isGameProcess, "게임 창 확인 · 찾은 창은 그대로 이어짐");   // 같은 창
        reporter.Check(!Vision::GameWindowFinder::Refresh(changed).has_value(), "게임 창 확인 · 다른 프로그램이 쓰는 창은 버림");   // 다른 번호
    }

    // 여러 부위 계산: 따로 계산한 값과 같고, 순서가 그대로
    void CheckInfusionParts(Reporter& reporter)
    {
        namespace Calc = Services::InfusionCalculator;   // 계산 (짧게 쓰기)
        using Group = Models::CombatPhaseData::EnchantGroup;   // 묶음
        const std::array<std::optional<double>, Calc::GROUP_COUNT> prices{ std::nullopt, 100.0 };   // 보구 시세 없음 · 장신구 100골드
        const Calc::InfusionRequest request{ Calc::Normalize(Calc::InfusionRequest{}) };            // 기본 입력
        const std::vector<Calc::PartTarget> targets   // 조건이 겹치는 부위 포함
        {
            { Group::GROUP_ACCESSORY, 3, false }, { Group::GROUP_RELIC, 3, false }, { Group::GROUP_ACCESSORY, 3, false },   // 첫째 · 셋째가 같음
            { Group::GROUP_ACCESSORY, 5, false }, { Group::GROUP_ACCESSORY, 3, true },                                      // 위상 · 달성 여부가 다름
        };
        const std::vector<Calc::PartPlan> plans{ Calc::CalculateParts(request, targets, prices) };   // 한꺼번에
        bool isSame{ plans.size() == targets.size() };   // 수가 같은지
        for (std::size_t index{}; isSame && index < targets.size(); ++index)   // 부위마다
        {
            const Calc::PartTarget& target{ targets[index] };   // 부위
            const Calc::PartPlan expected{ Calc::CalculatePart(request, target.m_group, target.m_currentPhase, target.m_isOptionReached,
                prices[static_cast<std::size_t>(target.m_group)]) };   // 하나씩 계산
            const Calc::PartPlan& actual{ plans[index] };       // 한꺼번에 계산한 값
            isSame = actual.m_group == expected.m_group && actual.m_currentPhase == expected.m_currentPhase && actual.m_isOptionReached == expected.m_isOptionReached
                && actual.m_plan.m_bothMean == expected.m_plan.m_bothMean && actual.m_cost.m_gold == expected.m_cost.m_gold
                && actual.m_cost.m_coreGold == expected.m_cost.m_coreGold;   // 묶음 · 위상 · 주입 수 · 골드
        }
        reporter.Check(isSame, "마력 주입 · 여러 부위 계산이 하나씩 계산한 값과 같음", std::format("{}부위", plans.size()));   // 결과
    }

    // 중복 실행 막기: 검사 전용 이름만 씀 (사용자가 켜 둔 앱과 겹치지 않게), 뮤텍스는 스레드 소유라 두 번째는 다른 스레드에서
    void CheckSingleInstance(Reporter& reporter)   // 첫째 · 둘째 · 이어받기 · 다른 이름
    {
        constexpr std::chrono::milliseconds NO_WAIT{ 0 };          // 안 기다림
        constexpr std::chrono::milliseconds SHORT_WAIT{ 50 };      // 짧은 대기
        constexpr std::chrono::milliseconds TAKEOVER_WAIT{ 3000 }; // 이어받기 대기 (실제로는 아래 시간 뒤에 바로 끝남)
        constexpr std::chrono::milliseconds SETTLE_TIME{ 200 };    // 둘째가 대기에 들어갈 시간
        const auto tick{ std::chrono::steady_clock::now().time_since_epoch().count() };   // 실행마다 다른 값
        const std::wstring scope{ std::format(L"SelfTest.SingleInstance.{}", tick) };     // 검사 전용 이름
        const std::wstring upperScope{ std::format(L"SELFTEST.SINGLEINSTANCE.{}", tick) };   // 대소문자만 다름

        std::optional<SingleInstance> first{ std::in_place, scope };   // 첫 번째
        const bool isFirst{ first->Acquire(NO_WAIT) };                 // 자리 잡기
        const bool isQuiet{ !first->TakeShowRequest() };               // 아직 신호 없음
        reporter.Check(isFirst && isQuiet, "중복 실행 · 첫 번째는 실행, 보이기 신호 없음");   // 결과

        bool isSecond{ true };      // 둘째 결과
        bool isOtherOwner{};        // 다른 이름 결과
        std::jthread{ [&] {   // 다른 스레드
            SingleInstance second{ upperScope };        // 대소문자만 다른 같은 폴더
            isSecond = second.Acquire(SHORT_WAIT);      // 막혀야 함
            SingleInstance other{ scope + L".other" };  // 다른 저장 폴더
            isOtherOwner = other.Acquire(NO_WAIT);      // 막히지 않아야 함
        } }.join();   // 끝까지 기다림
        const bool isShown{ first->TakeShowRequest() };          // 신호 한 번
        const bool isShownAgain{ first->TakeShowRequest() };     // 두 번째는 없음
        reporter.Check(!isSecond && isShown && !isShownAgain, "중복 실행 · 두 번째는 막히고 (대소문자 무시) 첫 번째가 보이기 신호를 한 번만 받음",   // 둘째 결과
            std::format("둘째 {} · 신호 {} · {}", isSecond, isShown, isShownAgain));   // 결과
        reporter.Check(isOtherOwner, "중복 실행 · 저장 폴더가 다르면 서로 막지 않음");   // 결과

        bool isTakenOver{};      // 이어받음
        bool hasLeftover{ true };   // 남은 신호
        std::promise<void> started;   // 둘째 시작 알림
        std::jthread waiter{ [&] {   // 이어받는 스레드
            SingleInstance second{ scope };                  // 둘째
            started.set_value();                             // 곧 기다림
            isTakenOver = second.Acquire(TAKEOVER_WAIT);     // 첫째가 끝나면 이어받음
            hasLeftover = second.TakeShowRequest();          // 내가 보낸 신호는 지워져야 함
        } };   // 둘째 스레드
        started.get_future().wait();                  // 시작할 때까지
        std::this_thread::sleep_for(SETTLE_TIME);     // 대기에 들어가게
        first.reset();                                // 첫째 종료 (가진 스레드에서 놓음)
        waiter.join();                                // 둘째 끝
        reporter.Check(isTakenOver && !hasLeftover, "중복 실행 · 첫 번째가 끝나면 두 번째가 이어받고 남은 신호 없음",   // 이어받기 결과
            std::format("이어받음 {} · 남은 신호 {}", isTakenOver, hasLeftover));   // 결과
    }

    // 바뀔 때만 그리기: 판단 4가지 + 낙원력 패널의 화면 요약 값
    void CheckPaintNeeded(Reporter& reporter)   // 그려야 하는지 · 요약 값
    {
        constexpr std::uint64_t SHOWN{ 5 };       // 보이는 화면
        constexpr std::uint64_t CHANGED{ 6 };     // 바뀐 화면
        constexpr double JUST_PAINTED{ 0.0 };     // 방금 그림
        constexpr double LONG_AGO{ 1.0 };         // 강제 간격
        reporter.Check(Views::OverlayManager::IsPaintNeeded(std::nullopt, SHOWN, JUST_PAINTED) && Views::OverlayManager::IsPaintNeeded(SHOWN, CHANGED, JUST_PAINTED)   // 판단 4가지
            && !Views::OverlayManager::IsPaintNeeded(SHOWN, SHOWN, JUST_PAINTED) && Views::OverlayManager::IsPaintNeeded(SHOWN, SHOWN, LONG_AGO),   // 같음 · 강제 간격
            "오버레이 · 그려야 하는지 (아직 안 그림 · 바뀜 · 같으면 건너뜀 · 1초 지나면 다시)");   // 결과

        constexpr double REFRESH_DELTA{ 2.0 };    // 요약을 다시 받는 간격보다 김
        constexpr double SCORE{ 100.0 };          // 처음 점수
        constexpr double NEW_SCORE{ 200.0 };      // 바뀐 점수
        constexpr float OPACITY{ 0.8f };          // 바탕 진하기
        constexpr Core::RectF BOUNDS{ 0.0f, 0.0f, 260.0f, 200.0f };   // 패널 자리
        Views::TrackerOverlaySummary summary;                            // 요약
        summary.m_weekLabel = L"1주차";                                  // 주차
        summary.m_rows.push_back(Views::TrackerOverlayRow{ L"시험", SCORE });   // 한 줄
        Views::ParadisePanel panel{ [&summary] { return summary; } };    // 패널
        panel.SetBounds(BOUNDS);                                         // 위치
        panel.Update(REFRESH_DELTA);                                     // 요약 받기
        SizeOnlyRenderer measurer;                                       // 크기 재기
        const auto summarize{ [&panel, &measurer](bool isInteractive) {  // 화면 요약
            Core::FrameSignature signature{ measurer };                  // 요약기
            panel.Render(signature, OPACITY, isInteractive);             // 그리기 명령만 섞음
            return signature.GetValue(); } };                            // 값
        const std::uint64_t firstValue{ summarize(false) };              // 처음
        const std::uint64_t sameValue{ summarize(false) };               // 같은 화면
        const std::uint64_t interactiveValue{ summarize(true) };         // 조작 모드
        summary.m_rows.front().m_score = NEW_SCORE;                      // 점수 바뀜
        panel.Update(REFRESH_DELTA);                                     // 다시 받기
        const std::uint64_t changedValue{ summarize(false) };            // 바뀐 화면
        reporter.Check(firstValue == sameValue && changedValue != firstValue && interactiveValue != firstValue,   // 요약 값 비교
            "오버레이 · 낙원력 패널 요약 값 (같으면 같음 · 점수가 바뀌거나 조작 모드면 다름)",   // 검사 이름
            std::format("{} · {} · {} · {}", firstValue, sameValue, changedValue, interactiveValue));   // 결과
    }
}
