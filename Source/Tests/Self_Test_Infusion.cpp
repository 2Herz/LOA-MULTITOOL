module LostArkMultiTool.Core.SelfTest.Checks;  // 자체 검사 · 마력 주입

import std;  // 표준 라이브러리
import LostArkMultiTool.Core.SelfTest.Support;  // 검사 공통 도구
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Models.CharacterArmory;
import LostArkMultiTool.Models.CombatPhaseData;  // 2부 수치표 검사
import LostArkMultiTool.Services.ArmoryParser;
import LostArkMultiTool.Core.TextEncoding;
import LostArkMultiTool.Views.BossPanel;
import LostArkMultiTool.Views.OverlayPanel;  // 패널 위치 · 사용자 위치 검사
import LostArkMultiTool.Vision.NameplateMemory;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Views.DX11Renderer;
import LostArkMultiTool.Views.UI.Slider;
import LostArkMultiTool.Views.UI.TextBox;  // 입력칸 붙여넣기 검사
import LostArkMultiTool.Views.OverlayPlaceholderTool;
import LostArkMultiTool.Core.Input;
import LostArkMultiTool.Core.ToolManager;
import LostArkMultiTool.Views.CalculatorManager;  // 탭 매니저 헤드리스 생성 검사
import LostArkMultiTool.Views.TrackerManager;  // 탭 매니저 헤드리스 생성 검사
import LostArkMultiTool.Views.CombatSimulatorManager;  // 탭 매니저 헤드리스 생성 검사
import LostArkMultiTool.Views.RefineSimulatorManager;  // 탭 매니저 헤드리스 생성 검사
import LostArkMultiTool.Views.OverlayManager;  // 주입 순서 검사
import LostArkMultiTool.Views.OverlaySetupManager;  // 주입 순서 검사
import LostArkMultiTool.Models.InfusionData;  // 마력 주입 표 검사
import LostArkMultiTool.Services.InfusionCalculator;  // 마력 주입 계산 검사
import LostArkMultiTool.Views.InfusionCalculatorManager;  // 탭 매니저 헤드리스 생성 검사
import LostArkMultiTool.Views.InfusionCalculatorView;  // 마력 주입 계산기 배치 검사
import LostArkMultiTool.Views.InfusionCalculatorDisplay;  // 비용 표 만들기 검사
import LostArkMultiTool.Views.UI.Grid;  // 표 휠 검사
import LostArkMultiTool.Views.PageLayout;  // 카드 간격 · 통계 카드 높이
import LostArkMultiTool.Models.GemData;  // 보석 기록 보존 검사
import LostArkMultiTool.Services.RefineCalculator;  // 재련 계산

namespace LostArkMultiTool::Core::SelfTest  // 자체 검사 네임스페이스
{
    // 마력 주입 계산기 (표 · 위상 · 옵션 확률 · 분위수 · 비용 · 헤드리스 탭)
    void CheckInfusionCalculator(Reporter& reporter)
    {
        namespace Calc = Services::InfusionCalculator;        // 계산 함수 묶음
        namespace Table = Models::InfusionData;               // 표
        namespace Data = Models::CombatPhaseData;             // 옵션 종류 · 등급
        constexpr double RELATIVE_TOLERANCE{ 1e-6 };          // 상대 허용 오차
        constexpr double TWO_DECIMAL_TOLERANCE{ 0.01 };       // 소수 둘째 자리까지 받은 값의 허용 오차
        constexpr double FOUR_DECIMAL_TOLERANCE{ 5e-4 };      // 소수 넷째 자리까지 받은 값의 허용 오차
        constexpr double SIX_DECIMAL_TOLERANCE{ 5e-6 };       // 소수 여섯째 자리까지 받은 값의 허용 오차
        constexpr double COST_TOLERANCE{ 0.1 };               // 비용 허용 오차 (소수 첫째 자리)
        constexpr double EXACT_TOLERANCE{ 1e-9 };             // 정확히 같아야 하는 값의 허용 오차
        constexpr int ALL_PHASE_STEPS{ 10 };                  // 1 → 11 구간 수
        constexpr int FIRST_STEP_CEILING{ 56 };               // 1 → 2 천장
        constexpr int LAST_STEP_CEILING{ 190 };               // 10 → 11 천장
        constexpr int NEAR_CAP_EXP{ 9900 };                   // 구간 필요 경험치를 넘는 현재 경험치
        constexpr int TOTAL_REQUIRED_EXP{ 145'000 };          // 필요 경험치 합
        constexpr std::int64_t MEDIAN_ATTEMPTS{ 620'629 };    // 최상급 3줄 50% 지점
        constexpr std::int64_t UNLUCKY_ATTEMPTS{ 2'061'684 }; // 최상급 3줄 90% 지점
        constexpr int SCALE{ Table::PROBABILITY_SCALE };      // 확률표 합
        const auto isClose = [](double actual, double expected, double tolerance) { return std::abs(actual - expected) <= tolerance; };   // 절대 오차 비교
        const auto isRelative = [](double actual, double expected, double tolerance) { return std::abs(actual - expected) <= std::abs(expected) * tolerance; };   // 상대 오차 비교
        const auto makeGoal = [](std::size_t kindCount, Data::EnchantGrade grade, int lines)   // 앞에서 kindCount종을 고른 목표
            {
                Calc::OptionGoal goal;                                            // 목표
                for (std::size_t index{}; index < kindCount && index < goal.m_kinds.size(); ++index) goal.m_kinds[index] = true;   // 앞 종류부터 켜기
                goal.m_minGrade = grade;                                          // 최소 등급
                goal.m_lineCount = lines;                                         // 줄 수
                return goal;                                                      // 목표
            };

        // 위상
        const Calc::PhasePlan all{ Calc::CalculatePhase(1, 0, 11) };   // 1 → 11
        const double distributionSum{ std::accumulate(all.m_distribution.begin(), all.m_distribution.end(), 0.0) };   // 분포 합
        const bool isPhase{ isRelative(all.m_mean, 516.0574, RELATIVE_TOLERANCE * 10) && all.m_ceiling == 1121 && all.m_steps.size() == ALL_PHASE_STEPS
            && isRelative(distributionSum, 1.0, RELATIVE_TOLERANCE) && isClose(all.m_steps.front().m_mean, 29.04, TWO_DECIMAL_TOLERANCE) && all.m_steps.front().m_ceiling == FIRST_STEP_CEILING
            && isClose(all.m_steps.back().m_mean, 85.19, TWO_DECIMAL_TOLERANCE) && all.m_steps.back().m_ceiling == LAST_STEP_CEILING };   // 전체 위상
        reporter.Check(isPhase, "마력 주입 · 위상 1→11 (평균 516.06 · 천장 1121 · 구간 10 · 분포 합 1)", std::format("평균 {:.4f} · 천장 {} · 구간 {} · 합 {:.9f}", all.m_mean, all.m_ceiling, all.m_steps.size(), distributionSum));   // 세부
        const Calc::PhasePlan capped{ Calc::CalculatePhase(1, NEAR_CAP_EXP, 2) };   // 경험치가 넘치는 구간
        const Calc::PhasePlan none{ Calc::CalculatePhase(Data::MAX_PHASE, 0, Data::MAX_PHASE) };   // 이미 최고 위상
        reporter.Check(capped.m_ceiling == 1 && isClose(capped.m_mean, 1.0, EXACT_TOLERANCE) && none.m_steps.empty() && isClose(none.m_mean, 0.0, EXACT_TOLERANCE),
            "마력 주입 · 위상 경계 (경험치 9900 → 천장 1 · 평균 1 / 11 → 11 구간 없음 · 평균 0)", std::format("천장 {} · 평균 {} · 구간 {} · {}", capped.m_ceiling, capped.m_mean, none.m_steps.size(), none.m_mean));   // 세부

        // 옵션 확률 (스킬 위력 최상급 3줄)
        const Calc::OptionGoal hardGoal{ makeGoal(1, Data::EnchantGrade::GRADE_HIGHEST, 3) };   // 스킬 위력 최상급 3줄
        const Calc::OptionChance hard{ Calc::CalculateOptionChance(hardGoal, Table::MAX_TRANSMUTE_COUNT) };   // 변성 3
        const Calc::OptionChance hardNoTransmute{ Calc::CalculateOptionChance(hardGoal, 0) };               // 변성 0
        const bool isHard{ isRelative(1.0 / hard.m_successChance, 895'378.056, RELATIVE_TOLERANCE) && isRelative(hard.m_transmutesPerInfusion, 0.0024138, 1e-3)
            && isRelative(hardNoTransmute.m_successChance, 1.5160921875e-8, RELATIVE_TOLERANCE) };   // 어려운 목표
        reporter.Check(isHard, "마력 주입 · 스킬 위력 최상급 3줄 (변성 3: 1/P 895,378 · 주입당 변성 0.0024138 / 변성 0: P 1.516e-8)",
            std::format("1/P {:.3f} · 변성 {:.7f} · P0 {:.10e}", 1.0 / hard.m_successChance, hard.m_transmutesPerInfusion, hardNoTransmute.m_successChance));   // 세부
        const auto median{ Calc::GetGeometricQuantile(hard.m_successChance, Calc::MEDIAN_PROBABILITY) };     // 50%
        const auto unlucky{ Calc::GetGeometricQuantile(hard.m_successChance, Calc::UNLUCKY_PROBABILITY) };   // 90%
        reporter.Check(median == MEDIAN_ATTEMPTS && unlucky == UNLUCKY_ATTEMPTS, "마력 주입 · 기하분포 분위수 (50% 620,629 · 90% 2,061,684)",
            std::format("{} · {}", median.value_or(-1), unlucky.value_or(-1)));   // 세부

        // 쉬운 경우
        const Calc::OptionChance highOne{ Calc::CalculateOptionChance(makeGoal(1, Data::EnchantGrade::GRADE_HIGH, 1), 0) };            // 위력 상급 1줄 변성 0
        const Calc::OptionChance highOneTransmute{ Calc::CalculateOptionChance(makeGoal(1, Data::EnchantGrade::GRADE_HIGH, 1), 3) };   // 변성 3
        const Calc::OptionChance highestOne{ Calc::CalculateOptionChance(makeGoal(1, Data::EnchantGrade::GRADE_HIGHEST, 1), 0) };     // 위력 최상급 1줄
        const Calc::OptionChance twoKinds{ Calc::CalculateOptionChance(makeGoal(2, Data::EnchantGrade::GRADE_HIGH, 2), 0) };          // 위력 + 피해 상급 2줄 변성 0
        const Calc::OptionChance twoKindsTransmute{ Calc::CalculateOptionChance(makeGoal(2, Data::EnchantGrade::GRADE_HIGH, 2), 3) };   // 변성 3
        const Calc::OptionChance everything{ Calc::CalculateOptionChance(makeGoal(Table::OPTION_KIND_COUNT, Data::EnchantGrade::GRADE_LOWEST, 3), 3) };   // 7종 최하급 3줄
        const auto everythingQuantile{ Calc::GetGeometricQuantile(everything.m_successChance, Calc::MEDIAN_PROBABILITY) };   // 분위수
        const bool isEasy{ isRelative(highOne.m_successChance, 0.021444853248, RELATIVE_TOLERANCE) && isRelative(highOneTransmute.m_successChance, 0.12141517205, RELATIVE_TOLERANCE)
            && isRelative(highOneTransmute.m_transmutesPerInfusion, 2.3650757, RELATIVE_TOLERANCE) && isRelative(highestOne.m_successChance, 0.00740663828592, RELATIVE_TOLERANCE)
            && isRelative(twoKinds.m_successChance, 0.001003220992, RELATIVE_TOLERANCE) && isRelative(twoKindsTransmute.m_successChance, 0.0183147889, RELATIVE_TOLERANCE)
            && isRelative(twoKindsTransmute.m_transmutesPerInfusion, 0.8826965, RELATIVE_TOLERANCE)
            && isClose(everything.m_successChance, 1.0, EXACT_TOLERANCE) && isClose(everything.m_transmutesPerInfusion, 0.0, EXACT_TOLERANCE) && everythingQuantile == 1 };   // 쉬운 경우들
        reporter.Check(isEasy, "마력 주입 · 옵션 확률 쉬운 경우 (1줄 · 2종 2줄 · 7종 전부 → P 1 · 분위수 1)",
            std::format("{:.12f} · {:.11f} · {:.7f} · {:.14f} · {:.12f} · {:.10f} · {:.7f} · {}", highOne.m_successChance, highOneTransmute.m_successChance, highOneTransmute.m_transmutesPerInfusion,
                highestOne.m_successChance, twoKinds.m_successChance, twoKindsTransmute.m_successChance, twoKindsTransmute.m_transmutesPerInfusion, everythingQuantile.value_or(-1)));   // 실제 값

        // 위상 + 옵션 함께
        const Calc::PhasePlan twoPhase{ Calc::CalculatePhase(1, 0, 2) };   // 1 → 2
        const double bothMean{ Calc::CalculateBothMean(twoPhase, 0.021444853248) };           // 둘 다 평균
        const double firstChance{ Calc::CalculatePhaseFirstChance(twoPhase, 0.021444853248) };   // 위상 먼저 확률
        reporter.Check(isClose(bothMean, 56.1189, FOUR_DECIMAL_TOLERANCE) && isClose(firstChance, 0.593440, SIX_DECIMAL_TOLERANCE), "마력 주입 · 위상과 옵션 함께 (평균 56.1189 · 위상 먼저 0.593440)",
            std::format("{:.4f} · {:.6f}", bothMean, firstChance));   // 세부
        Calc::InfusionRequest noKindRequest;                                  // 종류를 안 고른 입력
        noKindRequest.m_kinds.fill(false);                                    // 전부 끔
        const Calc::InfusionPlan noKindPlan{ Calc::Calculate(noKindRequest) };   // 계산
        reporter.Check(!noKindPlan.m_hasOptionGoal && isClose(noKindPlan.m_bothMean, noKindPlan.m_phase.m_mean, EXACT_TOLERANCE), "마력 주입 · 종류 없음 (옵션 목표 없음 · 평균 = 위상 평균)",
            std::format("{} · {:.4f} · {:.4f}", noKindPlan.m_hasOptionGoal, noKindPlan.m_bothMean, noKindPlan.m_phase.m_mean));   // 세부

        // 비용 (장신구 6부위 · 스킬 위력 최상급 3줄 · 변성 사용 · 시세 없음)
        Calc::InfusionRequest costRequest;                                    // 기본 = 장신구 6부위 · 스킬 위력만
        costRequest.m_minGrade = Data::EnchantGrade::GRADE_HIGHEST;           // 최상급
        costRequest.m_lineCount = Table::LINE_COUNT;                          // 3줄
        costRequest.m_useTransmute = true;                                    // 변성 사용
        const Calc::InfusionPlan costPlan{ Calc::Calculate(costRequest) };    // 계산
        const Calc::InfusionCost cost{ Calc::CalculateCost(costRequest, costPlan, std::nullopt) };   // 시세 없음
        reporter.Check(isClose(cost.m_controllers, 12'967.6, COST_TOLERANCE) && isClose(cost.m_packageMonths, 432.3, COST_TOLERANCE) && !cost.m_totalGold.has_value(),
            "마력 주입 · 비용 (장신구 6부위 최상급 3줄: 제어기 12,967.6 · 패키지 432.3개월 · 시세 없으면 총 골드 없음)",
            std::format("제어기 {:.1f} · 개월 {:.1f} · 총 골드 {}", cost.m_controllers, cost.m_packageMonths, cost.m_totalGold.has_value()));   // 세부

        // 표
        int kindSum{};                                                        // 종류 확률 합
        for (const Data::EnchantKind kind : Table::GetOptionKinds()) kindSum += Table::GetKindChance(kind);   // 합산
        int gradeSum{};                                                       // 등급 확률 합
        for (std::size_t grade{}; grade < Data::ENCHANT_GRADE_COUNT; ++grade) gradeSum += Table::GetGradeChance(static_cast<Data::EnchantGrade>(grade));   // 합산
        int expSum{};                                                         // 필요 경험치 합
        for (int phase{ Data::MIN_PHASE }; phase < Data::MAX_PHASE; ++phase) if (const auto step{ Table::GetPhaseStep(phase) }) expSum += step->m_requiredExp;   // 합산
        reporter.Check(kindSum == SCALE && gradeSum == SCALE && expSum == TOTAL_REQUIRED_EXP && !Table::GetPhaseStep(Data::MAX_PHASE).has_value()
            && Table::ACCESSORY_CORE_KEY == Core::APPConstants::MAT_KEYS[6] && Table::RELIC_CORE_KEY == Core::APPConstants::MAT_KEYS[7],
            "마력 주입 · 표 (종류 · 등급 확률 합 10,000 · 필요 경험치 합 145,000 · 11위상 구간 없음 · 마력핵 키 = MAT_KEYS)",
            std::format("종류 {} · 등급 {} · 경험치 {}", kindSum, gradeSum, expSum));   // 세부
    }

    namespace  // 이 파일에서만 쓰는 상수 · 도우미
    {
        // ===== 마력 주입 계산기 배치 검사용 가짜 렌더러 (그리지 않고 영역 · 글자만 기록) =====
        class LayoutProbeRenderer final : public Core::Renderer   // 영역 기록용 렌더러
        {
        public:   // 공개 영역
            // 그리기 한 번의 기록
            struct Mark   // 기록 한 건
            {
                Core::RectF m_rect;       // 그린 영역
                std::wstring m_text;      // 글자 (도형이면 빈 글자)
                bool m_isRounded{};       // 둥근 사각형 채우기인지 (카드 찾기용)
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
            void FillRoundedRect(const Core::RectF& rect, float, const Core::Color&) override { m_marks.push_back(Mark{ rect, {}, true }); }   // 둥근 사각형 (카드 후보)
            void DrawRoundedRect(const Core::RectF& rect, float, const Core::Color&, float) override { Add(rect); }   // 둥근 테두리
            void DrawLine(float startX, float startY, float endX, float endY, const Core::Color&, float) override     // 선 (방향은 뒤집힘으로 보지 않음)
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
            void DrawString(std::wstring_view text, const Core::RectF& rect, const Core::Color&, const Core::TextStyle&) override { m_marks.push_back(Mark{ rect, std::wstring{ text }, false }); }   // 글자
            [[nodiscard]] Core::SizeF MeasureString(std::wstring_view text, const Core::TextStyle&, float) override   // 글자 크기 (어림)
            {
                return Core::SizeF{ PROBE_CHARACTER_WIDTH * static_cast<float>(text.size()), PROBE_LINE_HEIGHT };   // 글자 수 × 고정 폭
            }
            [[nodiscard]] std::vector<float> MeasureCaretPositions(std::wstring_view text, const Core::TextStyle&) override   // 커서 위치 (어림)
            {
                std::vector<float> positions(text.size() + 1);   // 글자 경계 수
                for (std::size_t index{}; index < positions.size(); ++index) positions[index] = PROBE_CHARACTER_WIDTH * static_cast<float>(index);   // 고정 폭
                return positions;   // 경계 목록
            }
            void DrawImage(const Core::ImageData&, const Core::RectF& rect, float) override { Add(rect); }   // 그림
            void PushClip(const Core::RectF&) override {}   // 사용 안 함 (잘리기 전 영역을 검사)
            void PopClip() override {}                      // 사용 안 함
            void PushOpacity(float) override {}             // 사용 안 함
            void PopOpacity() override {}                   // 사용 안 함

            std::vector<Mark> m_marks;   // 그리기 기록

        private:   // 내부 영역
            static constexpr float PROBE_SIZE{ 4000.0f };            // 가짜 화면 크기
            static constexpr float PROBE_CHARACTER_WIDTH{ 7.0f };    // 글자 하나 폭 (어림)
            static constexpr float PROBE_LINE_HEIGHT{ 16.0f };       // 글자 높이 (어림)
            void Add(const Core::RectF& rect) { m_marks.push_back(Mark{ rect, {}, false }); }   // 도형 기록
            void AddEllipse(const Core::PointF& center, float radiusX, float radiusY)          // 원을 감싸는 영역 기록
            {
                Add(Core::RectF{ center.m_x - radiusX, center.m_y - radiusY, center.m_x + radiusX, center.m_y + radiusY });   // 영역
            }
        };
    }

    // ===== 마력 주입 계산기 배치 (본문 폭 · 높이별 넘침, 쌓기 · 중간 · 넓음, 휠 스크롤) =====
    void CheckInfusionLayout(Reporter& reporter)   // 배치 검사 본체
    {
        using Mark = LayoutProbeRenderer::Mark;                        // 그리기 기록
        constexpr float CONTENT_LEFT{ 188.0f };                        // 본문 왼쪽 (왼쪽 메뉴 뒤)
        constexpr float CONTENT_TOP{ 140.0f };                         // 본문 위 (머리말 뒤)
        constexpr float EDGE_TOLERANCE{ 0.5f };                        // 소수 계산 허용 오차
        constexpr float PAGE_EDGE{ 16.0f };                            // 화면 가장자리 여백
        constexpr float FAR_NOTCHES{ 1000.0f };                        // 끝까지 굴리는 휠 칸 수
        constexpr float PROBE_INSET{ 2.0f };                           // 부품이 없는 여백 안 좌표
        constexpr std::size_t PHASE_ROWS{ 11 };                        // 위상 표 행 수 (구간 10 + 합계)
        constexpr std::size_t COST_ROWS{ 22 };                         // 비용 표 행 수
        constexpr std::size_t VALUE_ROWS{ 9 };                         // 수치 표 행 수
        constexpr std::size_t PART_ROWS{ 11 };                         // 부위 표 행 수 (부위 8 + 합계 3)
        constexpr std::size_t CARD_COUNT{ 6 };                         // 히어로 띠 1 + 비용 · 첫 표 · 수치 + 줄별 기댓값 · 등급 조합
        constexpr float LINE_CARD_NEEDED{ 884.0f };                    // 줄별 기댓값 카드 최소 너비 (최소 창 본문 전체)
        constexpr float LINE_VALUE_NEEDED{ 108.0f };                   // 결과 칸 최소 너비 ("0.00000152%" 17 DIP 굵게)
        constexpr std::wstring_view LINE_CARD_TITLE{ L"줄별 기댓값" };    // 줄별 기댓값 카드 제목
        constexpr std::wstring_view LINE_GUIDE{ L"시험 줄별 안내" };       // 카드 제목 오른쪽 안내
        constexpr std::wstring_view CUT_TEXT{ L"…" };                  // 말줄임
        constexpr std::size_t GRADE_ROWS{ 125 };                       // 등급 표 가장 많은 행
        constexpr float PHASE_CARD_NEEDED{ 670.0f };                   // 위상 카드에 필요한 너비
        constexpr float PART_CARD_NEEDED{ 846.0f };                    // 부위 카드에 필요한 너비 (줄 바꿈 표)
        constexpr float COST_CARD_NEEDED{ 508.0f };                    // 비용 카드에 필요한 너비 (수동)
        constexpr float COST_GROUP_CARD_NEEDED{ 536.0f };              // 비용 카드에 필요한 너비 (캐릭터)
        constexpr float VALUE_CARD_NEEDED{ 470.0f };                   // 수치 카드에 필요한 너비
        constexpr std::array<float, 5> WIDTHS{ 916.0f, 976.0f, 1100.0f, 1324.0f, 1440.0f };   // 본문 폭 (여백 포함, 916 = 최소 창)
        constexpr float MIDDLE_WIDTH{ 1100.0f };                       // 이 폭부터 비용 | 수치를 나란히
        constexpr float MANUAL_WIDE_WIDTH{ 1324.0f };                  // 수동이 비용 | 첫 표로 나뉘는 검사 폭
        constexpr float ALL_WIDE_WIDTH{ 1440.0f };                     // 캐릭터도 나뉘는 검사 폭
        constexpr float PRICE_TO_ROWS{ 50.0f };                        // 시세 줄 아래에서 비용 표 행까지
        constexpr std::array<float, 3> HEIGHTS{ 500.0f, 900.0f, 1300.0f };            // 본문 높이
        constexpr std::wstring_view PHASE_CARD_TITLE{ L"위상 구간" };     // 첫 카드 제목 (수동)
        constexpr std::wstring_view PART_CARD_TITLE{ L"시험 부위" };      // 첫 카드 제목 (캐릭터)
        constexpr std::wstring_view COST_CARD_TITLE{ L"비용 · 기간" };    // 비용 카드 제목
        constexpr std::wstring_view VALUE_CARD_TITLE{ L"시험 수치" };     // 수치 카드 제목
        constexpr std::wstring_view PRICE_SAMPLE{ L"시험 시세" };         // 입력 카드 마지막 줄 글자
        constexpr std::wstring_view LAST_MAIN{ L"끝행-첫표" };            // 첫 표 마지막 행
        constexpr std::wstring_view LAST_COST{ L"끝행-비용" };            // 비용 표 마지막 행
        constexpr std::wstring_view LAST_VALUE{ L"끝행-수치" };           // 수치 표 마지막 행

        bool isInside{ true };      // 좌우가 본문 안 · 뒤집힘 없음
        bool isCards{ true };       // 카드 수 · 겹침 · 필요한 너비
        bool isColumns{ true };     // 쌓기 · 중간 · 넓음
        bool isScroll{ true };      // 휠 스크롤
        bool isRows{ true };        // 표 마지막 행까지 보임
        bool isLines{ true };       // 줄별 기댓값 카드 (전체 너비 · 첫 카드 · 안 잘림)
        std::string lineDetail;     // 줄별 기댓값에서 처음 어긋난 곳
        std::string insideDetail, cardDetail, columnDetail, scrollDetail, rowDetail;   // 처음 어긋난 곳
        int scrolledCases{};        // 스크롤이 생긴 경우 수
        const auto fail{ [](bool& isPassed, std::string& detail, std::string text) { if (isPassed) detail = std::move(text); isPassed = false; } };   // 처음 실패만 기록

        FakeClipboardPlatform platform{ L"" };   // 가짜 운영체제
        const std::array<std::wstring, Views::INFUSION_KIND_BOX_COUNT> kindNames{ L"스킬 위력", L"스킬 피해", L"기본 공격력", L"힘민지", L"최대 마나", L"물리 방어력", L"마법 방어력" };   // 종류 이름
        const std::array<std::wstring, Views::INFUSION_SUPPORT_BOX_COUNT> supportNames{ L"스킬 위력 지원", L"스킬 피해 지원" };   // 지원 이름

        for (const bool isCharacter : { false, true })   // 수동 · 캐릭터
        {
            for (const float width : WIDTHS)             // 본문 폭마다
            {
                for (const float height : HEIGHTS)       // 본문 높이마다
                {
                    const std::string where{ std::format("{} {:.0f}x{:.0f}", isCharacter ? "캐릭터" : "수동", width, height) };   // 경우 이름
                    Views::InfusionCalculatorView view{ platform, kindNames, supportNames };   // 화면
                    std::vector<Views::InfusionPhaseRow> phaseRows(PHASE_ROWS);   // 위상 행
                    std::vector<Views::InfusionCostRow> costRows(COST_ROWS);      // 비용 행
                    std::vector<Views::InfusionValueRow> valueRows(VALUE_ROWS);   // 수치 행
                    std::vector<Views::InfusionPartRow> partRows(PART_ROWS);      // 부위 행
                    phaseRows.back().m_step = LAST_MAIN;      // 마지막 행 표시
                    partRows.back().m_name = LAST_MAIN;       // 마지막 행 표시
                    costRows.back().m_name = LAST_COST;       // 마지막 행 표시
                    valueRows.back().m_name = LAST_VALUE;     // 마지막 행 표시
                    view.SetCharacterMode(isCharacter, isCharacter);   // 모드
                    view.ShowPhaseRows(phaseRows, L"위상 안내");       // 위상 표
                    view.ShowPartRows(partRows, std::wstring{ PART_CARD_TITLE }, L"부위 안내");   // 부위 표
                    view.ShowCostRows(costRows, isCharacter ? std::vector<std::wstring>{ L"보구", L"장신구", L"합계" } : std::vector<std::wstring>{ L"부위당", L"합계" }, L"비용 안내");   // 비용 표
                    view.ShowValueRows(valueRows, std::wstring{ VALUE_CARD_TITLE }, L"1줄 합", L"수치 안내");   // 수치 표
                    view.SetPriceText(std::wstring{ PRICE_SAMPLE }, false);   // 시세 줄
                    const std::array<std::wstring, Views::INFUSION_LINE_STAT_COUNT> lineValues{ L"0.00000152%", L"6,595.9만회", L"4,571.9만회", L"1.5억회", L"659.6억 G", L"1,978.8억 G", L"9,999,999개" };   // 가장 긴 값
                    view.ShowLineResult(Views::InfusionLineResult{ .m_values = lineValues, .m_guide = std::wstring{ LINE_GUIDE }, .m_notice = L"시험 시세 안내", .m_hasGoal = true });   // 줄별 기댓값
                    view.ShowGradeRows(std::vector<Views::InfusionCombinationRow>(GRADE_ROWS), L"시험 등급", L"등급 아래 안내", GRADE_ROWS - 1, true);   // 등급 표

                    const Core::RectF area{ CONTENT_LEFT, CONTENT_TOP, CONTENT_LEFT + width, CONTENT_TOP + height };   // 본문
                    const auto draw{ [&view, &area] { LayoutProbeRenderer renderer; view.Render(renderer, area); return std::move(renderer.m_marks); } };   // 한 번 그리기
                    const auto wheel{ [&view](float x, float y, float notches) { return view.HandleInput(Core::InputEvent{ Core::MouseWheelEvent{ x, y, notches } }); } };   // 휠
                    const auto isSameDraw{ [](const std::vector<Mark>& first, const std::vector<Mark>& second) {   // 같은 화면인지
                        return std::ranges::equal(first, second, [](const Mark& left, const Mark& right) { return left.IsSame(right); }); } };   // 기록을 하나씩 비교
                    // 화면 스크롤 막대(본문 여백 안의 아주 좁은 둥근 사각형)는 내용이 아니라서 아래 끝 · 카드에서 뺌
                    const auto isThumb{ [](const Mark& mark) { return mark.m_isRounded && mark.m_rect.m_right - mark.m_rect.m_left < PAGE_EDGE * 0.5f; } };   // 스크롤 막대인지
                    const auto getBottom{ [&isThumb](const std::vector<Mark>& marks) { float bottom{}; for (const Mark& mark : marks) if (!isThumb(mark)) bottom = std::max(bottom, mark.m_rect.m_bottom); return bottom; } };   // 내용의 아래 끝
                    const auto findText{ [](const std::vector<Mark>& marks, std::wstring_view text) -> const Mark* {   // 글자 찾기
                        const auto found{ std::ranges::find(marks, text, &Mark::m_text) };   // 같은 글자 검색
                        return found == marks.end() ? nullptr : &*found; } };   // 없으면 nullptr
                    // 카드 = 통계 카드 높이 이상인 둥근 사각형
                    const auto getCards{ [&isThumb](const std::vector<Mark>& marks) {   // 카드만 고르기
                        std::vector<Core::RectF> cards;   // 카드 목록
                        for (const Mark& mark : marks) if (mark.m_isRounded && !isThumb(mark) && mark.m_rect.m_bottom - mark.m_rect.m_top >= Views::PageLayout::STAT_CARD_HEIGHT) cards.push_back(mark.m_rect);   // 높은 것만
                        return cards; } };   // 카드 목록 반환
                    const auto checkInside{ [&](const std::vector<Mark>& marks, std::string_view moment) {   // 좌우 · 뒤집힘
                        for (const Mark& mark : marks)   // 기록마다
                        {
                            const Core::RectF& rect{ mark.m_rect };   // 영역
                            if (rect.m_left >= area.m_left - EDGE_TOLERANCE && rect.m_right <= area.m_right + EDGE_TOLERANCE && rect.m_left <= rect.m_right + EDGE_TOLERANCE   // 본문 좌우 안 · 뒤집힘 없음
                                && rect.m_top <= rect.m_bottom + EDGE_TOLERANCE) continue;   // 정상
                            fail(isInside, insideDetail, std::format("{} {} · {:.1f},{:.1f},{:.1f},{:.1f} '{}'", where, moment, rect.m_left, rect.m_top, rect.m_right, rect.m_bottom,   // 처음 벗어난 것 기록
                                Core::TextEncoding::WideToUTF8(mark.m_text)));   // 벗어난 것
                        }
                    } };

                    const std::vector<Mark> first{ draw() };   // 처음 화면
                    checkInside(first, "처음");   // 처음 화면 좌우 검사

                    // 카드 6장 · 서로 겹치지 않음 · 표 카드는 필요한 너비 이상
                    const std::vector<Core::RectF> cards{ getCards(first) };   // 카드
                    bool isApart{ cards.size() == CARD_COUNT };   // 카드 수
                    for (std::size_t one{}; one < cards.size(); ++one)   // 카드 하나씩
                    {
                        for (std::size_t two{ one + 1 }; two < cards.size(); ++two)   // 나머지 카드와 비교
                        {
                            const bool isOverlap{ cards[one].m_left < cards[two].m_right - EDGE_TOLERANCE && cards[two].m_left < cards[one].m_right - EDGE_TOLERANCE   // 두 카드 영역이 겹치는지
                                && cards[one].m_top < cards[two].m_bottom - EDGE_TOLERANCE && cards[two].m_top < cards[one].m_bottom - EDGE_TOLERANCE };   // 겹침
                            isApart = isApart && !isOverlap;   // 겹치면 실패
                        }
                    }
                    const auto findCard{ [&](std::wstring_view title) -> std::optional<Core::RectF> {   // 제목 글자가 든 카드
                        const Mark* mark{ findText(first, title) };   // 제목 글자 위치
                        if (mark == nullptr) return std::nullopt;   // 제목이 없으면 카드 없음
                        for (const Core::RectF& card : cards) if (card.m_left < mark->m_rect.m_left && mark->m_rect.m_left < card.m_right && card.m_top <= mark->m_rect.m_top && mark->m_rect.m_top < card.m_bottom) return card;   // 제목이 든 카드 검색
                        return std::nullopt; } };   // 못 찾음
                    const std::optional<Core::RectF> mainCard{ findCard(isCharacter ? PART_CARD_TITLE : PHASE_CARD_TITLE) };   // 첫 카드
                    const std::optional<Core::RectF> costCard{ findCard(COST_CARD_TITLE) };     // 비용 카드
                    const std::optional<Core::RectF> valueCard{ findCard(VALUE_CARD_TITLE) };   // 수치 카드
                    if (!mainCard || !costCard || !valueCard) { fail(isCards, cardDetail, where + " 표 카드 없음"); continue; }   // 카드 못 찾음
                    const float mainNeeded{ isCharacter ? PART_CARD_NEEDED : PHASE_CARD_NEEDED };          // 첫 카드 필요 너비
                    const float costNeeded{ isCharacter ? COST_GROUP_CARD_NEEDED : COST_CARD_NEEDED };     // 비용 카드 필요 너비
                    if (!isApart || mainCard->m_right - mainCard->m_left < mainNeeded - EDGE_TOLERANCE || costCard->m_right - costCard->m_left < costNeeded - EDGE_TOLERANCE   // 겹침 · 표 카드 너비
                        || valueCard->m_right - valueCard->m_left < VALUE_CARD_NEEDED - EDGE_TOLERANCE)   // 수치 카드 너비
                    {
                        fail(isCards, cardDetail, std::format("{} 카드 {}장 · 겹침 없음 {} · 너비 {:.0f}/{:.0f}/{:.0f}", where, cards.size(), isApart,   // 처음 실패 기록
                            mainCard->m_right - mainCard->m_left, costCard->m_right - costCard->m_left, valueCard->m_right - valueCard->m_left));   // 세 카드 너비
                    }

                    // 줄별 기댓값: 비용 카드 위 · 전체 너비 · 값마다 필요한 너비 · 카드 안
                    const std::optional<Core::RectF> lineCard{ findCard(LINE_CARD_TITLE) };   // 줄별 기댓값 카드
                    bool isLineOk{ lineCard.has_value() && lineCard->m_right - lineCard->m_left >= std::min(LINE_CARD_NEEDED, width - PAGE_EDGE - PAGE_EDGE) - EDGE_TOLERANCE && lineCard->m_bottom <= costCard->m_top + EDGE_TOLERANCE };   // 너비 · 순서
                    for (const std::wstring& value : lineValues)   // 결과마다
                    {
                        const Mark* mark{ findText(first, value) };   // 그려진 값
                        isLineOk = isLineOk && mark != nullptr && mark->m_rect.m_right - mark->m_rect.m_left >= LINE_VALUE_NEEDED && mark->m_rect.m_right <= lineCard->m_right + EDGE_TOLERANCE && mark->m_rect.m_bottom <= lineCard->m_bottom + EDGE_TOLERANCE;   // 줄이지 않고 카드 안
                    }
                    isLineOk = isLineOk && std::ranges::none_of(first, [&](const Mark& mark) { return mark.m_text.ends_with(CUT_TEXT) && mark.m_rect.m_top >= lineCard->m_top && mark.m_rect.m_bottom <= lineCard->m_bottom; });   // 카드 안 말줄임 없음
                    if (!isLineOk) fail(isLines, lineDetail, std::format("{} 카드 있음 {}", where, lineCard.has_value()));   // 처음 실패 기록

                    // 쌓기: 비용 → 첫 표 → 수치 전체 너비 / 중간: 비용 | 수치, 아래 첫 표 / 넓음: 비용 | 첫 표, 첫 표 아래 수치
                    const auto isNear{ [](float left, float right) { return std::abs(left - right) < EDGE_TOLERANCE; } };   // 같은 좌표인지
                    const bool isStacked{ mainCard->m_top >= costCard->m_bottom && valueCard->m_top >= mainCard->m_bottom   // 위에서 아래로 차례
                        && isNear(costCard->m_left, mainCard->m_left) && isNear(costCard->m_left, valueCard->m_left)   // 왼쪽 맞춤
                        && isNear(costCard->m_right, mainCard->m_right) && isNear(costCard->m_right, valueCard->m_right) };   // 모두 전체 너비
                    const bool isMiddle{ valueCard->m_left >= costCard->m_right && isNear(valueCard->m_top, costCard->m_top)   // 비용 | 수치
                        && mainCard->m_top >= std::max(costCard->m_bottom, valueCard->m_bottom)   // 첫 표는 둘 아래
                        && isNear(mainCard->m_left, costCard->m_left) && isNear(mainCard->m_right, valueCard->m_right) };   // 첫 표는 전체 너비
                    const bool isWide{ mainCard->m_left >= costCard->m_right && isNear(mainCard->m_top, costCard->m_top)   // 비용 | 첫 표
                        && valueCard->m_top >= mainCard->m_bottom && isNear(valueCard->m_left, mainCard->m_left) };   // 수치는 첫 표 아래
                    const bool isWideExpected{ width >= (isCharacter ? ALL_WIDE_WIDTH : MANUAL_WIDE_WIDTH) };   // 수동 = 1324부터, 캐릭터 = 1440
                    const bool isLayoutOk{ isWideExpected ? isWide : width >= MIDDLE_WIDTH ? isMiddle : isStacked };   // 폭에 맞는 배치인지
                    if (!isLayoutOk) fail(isColumns, columnDetail, std::format("{} 쌓기 {} · 중간 {} · 넓음 {}", where, isStacked, isMiddle, isWide));   // 기대한 배치가 아니면 기록

                    // 휠: 끝까지 → 더 → 처음으로
                    const float contentBottom{ getBottom(first) };   // 처음 화면의 아래 끝
                    const bool isOverflow{ contentBottom > area.m_bottom - PAGE_EDGE + EDGE_TOLERANCE };   // 창보다 긴지
                    const float probeX{ area.m_left + PROBE_INSET };   // 여백 좌표
                    const float probeY{ area.m_top + PROBE_INSET };   // 여백 세로 좌표
                    const bool isDownHandled{ wheel(probeX, probeY, -FAR_NOTCHES) };   // 끝까지 내리기
                    const std::vector<Mark> end{ draw() };   // 끝 화면
                    checkInside(end, "끝");   // 끝 화면도 좌우 검사
                    (void)wheel(probeX, probeY, -FAR_NOTCHES);   // 더 내리기
                    const std::vector<Mark> more{ draw() };   // 더 내린 화면
                    const bool isUpHandled{ wheel(probeX, probeY, FAR_NOTCHES) };   // 다시 올리기
                    const std::vector<Mark> back{ draw() };   // 올린 화면
                    const float endBottom{ getBottom(end) };   // 끝 화면 아래 끝
                    const bool isWheelOk{ isDownHandled == isOverflow && isUpHandled == isOverflow && isSameDraw(end, more) && isSameDraw(first, back)   // 휠 동작이 기대와 같은지
                        && (isOverflow ? std::abs(endBottom - (area.m_bottom - PAGE_EDGE)) < EDGE_TOLERANCE : isSameDraw(first, end)) };   // 넘치면 마지막 카드가 여백 위, 아니면 변화 없음
                    if (!isWheelOk)   // 휠 동작이 어긋남
                    {
                        fail(isScroll, scrollDetail, std::format("{} 넘침 {} · 내림 {} · 올림 {} · 끝 아래 {:.1f} (본문 {:.1f}) · 더 내려도 같음 {} · 처음 복귀 {}", where, isOverflow, isDownHandled, isUpHandled,   // 처음 실패 기록
                            endBottom, area.m_bottom, isSameDraw(end, more), isSameDraw(first, back)));   // 실제 값
                    }
                    if (isOverflow) ++scrolledCases;   // 넘친 경우만

                    // 표 위에서 굴려도 화면이 움직임 (비용 표는 행이 다 보여서 휠을 넘겨야 함)
                    const Mark* price{ findText(first, PRICE_SAMPLE) };   // 시세 글자 (비용 표 바로 위)
                    if (isOverflow && price != nullptr)   // 넘친 경우만
                    {
                        const float gridX{ (costCard->m_left + costCard->m_right) * 0.5f };   // 비용 표 가운데
                        const float gridY{ price->m_rect.m_bottom + PRICE_TO_ROWS };   // 비용 표 행 위
                        if (gridY < area.m_bottom)   // 표가 화면 안에 보일 때
                        {
                            const bool isGridHandled{ wheel(gridX, gridY, -1.0f) };   // 표 위에서 한 칸 내리기
                            const std::vector<Mark> moved{ draw() };   // 움직인 화면
                            if (!isGridHandled || isSameDraw(first, moved)) fail(isScroll, scrollDetail, where + " 비용 표 위 휠이 화면을 못 움직임");   // 안 움직이면 기록
                            (void)wheel(probeX, probeY, FAR_NOTCHES);   // 맨 위로 되돌리기
                            (void)draw();   // 다시 배치
                        }
                    }

                    // 표 마지막 행이 모두 그려짐 (카드 높이가 행 수에 맞음) · 시세 줄은 비용 카드 안
                    const bool isPriceInside{ price != nullptr && price->m_rect.m_left >= costCard->m_left && price->m_rect.m_right <= costCard->m_right + EDGE_TOLERANCE   // 비용 카드 좌우 안
                        && price->m_rect.m_top >= costCard->m_top && price->m_rect.m_bottom <= costCard->m_bottom + EDGE_TOLERANCE };   // 비용 카드 위아래 안
                    const auto isLastInside{ [&](std::wstring_view text, const Core::RectF& card) {   // 마지막 행이 카드 안인지
                        const Mark* mark{ findText(first, text) };   // 행 글자 위치
                        return mark != nullptr && mark->m_rect.m_bottom <= card.m_bottom + EDGE_TOLERANCE; } };   // 그려졌고 카드 안
                    if (!isPriceInside || !isLastInside(LAST_MAIN, *mainCard) || !isLastInside(LAST_COST, *costCard) || !isLastInside(LAST_VALUE, *valueCard))   // 하나라도 벗어나면
                    {
                        fail(isRows, rowDetail, std::format("{} 시세 {} · 첫 표 {} · 비용 {} · 수치 {}", where, isPriceInside, isLastInside(LAST_MAIN, *mainCard),   // 처음 실패 기록
                            isLastInside(LAST_COST, *costCard), isLastInside(LAST_VALUE, *valueCard)));   // 실제 값
                    }
                }
            }
        }
        // 줄별 옵션 목록: 화면을 한 칸 내린 뒤에도 누른 상자 바로 아래에 열림
        {
            constexpr float POPUP_VIEW_WIDTH{ 916.0f };    // 최소 창
            constexpr float POPUP_VIEW_HEIGHT{ 900.0f };   // 카드가 보이는 높이
            constexpr float BOX_INSET{ 30.0f };            // 줄 이름 오른쪽에서 옵션 상자 안까지
            constexpr float POPUP_NEAR{ 60.0f };           // 상자 가운데에서 첫 항목까지 최대 거리
            constexpr std::wstring_view FIRST_LINE{ L"1줄" };     // 첫 줄 이름
            constexpr std::wstring_view FIRST_ITEM{ L"상관없음" };   // 옵션 목록 첫 항목
            Views::InfusionCalculatorView view{ platform, kindNames, supportNames };   // 화면
            const Core::RectF area{ CONTENT_LEFT, CONTENT_TOP, CONTENT_LEFT + POPUP_VIEW_WIDTH, CONTENT_TOP + POPUP_VIEW_HEIGHT };   // 본문
            const auto draw{ [&view, &area] { LayoutProbeRenderer renderer; view.Render(renderer, area); return std::move(renderer.m_marks); } };   // 한 번 그리기
            const auto find{ [](const std::vector<Mark>& marks, std::wstring_view text) -> std::optional<Core::RectF> {   // 글자 자리
                const auto found{ std::ranges::find(marks, text, &Mark::m_text) };   // 검색
                return found == marks.end() ? std::nullopt : std::optional<Core::RectF>{ found->m_rect }; } };   // 없으면 nullopt
            const std::optional<Core::RectF> before{ find(draw(), FIRST_LINE) };   // 내리기 전
            (void)view.HandleInput(Core::InputEvent{ Core::MouseWheelEvent{ area.m_left + PROBE_INSET, area.m_top + PROBE_INSET, -1.0f } });   // 한 칸 내리기
            const std::vector<Mark> scrolled{ draw() };   // 내린 화면
            const std::optional<Core::RectF> line{ find(scrolled, FIRST_LINE) };   // 첫 줄 자리
            bool isPopupOk{ before.has_value() && line.has_value() && line->m_top < before->m_top && !find(scrolled, FIRST_ITEM).has_value() };   // 움직였고 아직 닫혀 있음
            if (line.has_value())   // 첫 줄이 있으면
            {
                const float x{ line->m_right + BOX_INSET };                       // 옵션 상자 안
                const float y{ (line->m_top + line->m_bottom) * 0.5f };          // 상자 가운데
                (void)view.HandleInput(Core::InputEvent{ Core::MouseButtonEvent{ x, y, Core::MouseButton::MOUSE_BUTTON_LEFT, true, 1 } });    // 누르기
                (void)view.HandleInput(Core::InputEvent{ Core::MouseButtonEvent{ x, y, Core::MouseButton::MOUSE_BUTTON_LEFT, false, 1 } });   // 떼기
                const std::optional<Core::RectF> item{ find(draw(), FIRST_ITEM) };   // 펼친 목록의 첫 항목
                isPopupOk = isPopupOk && item.has_value() && item->m_top > y && item->m_top - y < POPUP_NEAR && item->m_left >= line->m_right && item->m_left < x;   // 상자 바로 아래
            }
            reporter.Check(isPopupOk, "마력 주입 배치 · 스크롤한 뒤에도 줄별 옵션 목록이 상자 바로 아래에 열림");   // 결과 기록

            // 역할을 바꿔도 고른 칸 유지 · 처음 값 = 세 줄 모두 스킬 위력 최상급
            constexpr std::size_t TOP_GRADE{ 4 };   // 최상급 번호
            const auto isSame{ [](const Views::InfusionLineInput& input, std::optional<std::size_t> kind, std::size_t grade) { return input.m_kindIndex == kind && input.m_gradeIndex == grade; } };   // 한 줄 비교
            const bool isDefault{ std::ranges::all_of(view.GetLineInputs(), [&](const Views::InfusionLineInput& input) { return isSame(input, 0, TOP_GRADE); }) };   // 처음 값
            view.SetLineInputs(Views::InfusionLineInputs{ { { 1, 2 }, { std::nullopt, 3 }, { 6, 0 } } });   // 스킬 피해 중급 · 상관없음 · 마법 방어력 최하급
            Views::InfusionInputState supporter{ view.GetInput() };   // 지금 입력
            supporter.m_isSupporter = true;                            // 서포터로
            view.SetInput(supporter);                                  // 이름 바꾸기
            const Views::InfusionLineInputs kept{ view.GetLineInputs() };   // 바뀐 뒤 고른 칸
            const std::vector<Mark> supporterMarks{ draw() };               // 서포터 화면
            reporter.Check(isDefault && isSame(kept[0], 1, 2) && isSame(kept[1], std::nullopt, 3) && isSame(kept[2], 6, 0) && std::ranges::count(supporterMarks, supportNames[1], &Mark::m_text) == 2,   // 체크 상자 1 + 줄 1
                "마력 주입 줄별 기댓값 · 처음 값 스킬 위력 최상급 · 역할을 바꿔도 고른 칸 유지");   // 결과 기록
        }
        reporter.Check(isLines, "마력 주입 배치 · 줄별 기댓값 카드가 비용 위 전체 너비 · 가장 긴 값도 안 잘림 (폭 5가지)", lineDetail);   // 결과 기록
        reporter.Check(isInside, "마력 주입 배치 · 폭 916/976/1100/1324/1440 × 높이 500/900/1300 · 수동 · 캐릭터 (좌우 안 넘침 · 안 뒤집힘)", insideDetail);   // 결과 기록
        reporter.Check(isCards, "마력 주입 배치 · 카드 6장 안 겹침 · 표 카드는 필요한 너비 이상", cardDetail);   // 결과 기록
        reporter.Check(isColumns, "마력 주입 배치 · 쌓기(916 · 976) / 중간(1100, 캐릭터는 1324까지) / 넓음(1440, 수동은 1324부터)", columnDetail);   // 결과 기록
        reporter.Check(isScroll && scrolledCases > 0, "마력 주입 배치 · 휠 (끝에서 마지막 카드가 본문 안 · 더 내려도 멈춤 · 올리면 처음 · 표 위에서도 동작)",   // 결과 기록
            scrollDetail.empty() ? std::format("스크롤 생긴 경우 {}", scrolledCases) : scrollDetail);   // 실패 내용 또는 경우 수
        reporter.Check(isRows, "마력 주입 배치 · 표 마지막 행 · 시세 줄이 카드 안에 그려짐", rowDetail);   // 결과 기록
    }

    // ===== 표 휠 (10행 중 4행이 보이는 표: 한 칸 3행, 끝에서는 화면 스크롤에 넘김) =====
    void CheckGridWheel(Reporter& reporter)   // 휠 동작 검사
    {
        constexpr std::size_t ROW_COUNT{ 10 };            // 전체 행 수
        constexpr std::size_t VISIBLE_ROWS{ 4 };          // 보이는 행 수
        constexpr std::size_t EDIT_ROW{ 6 };              // 끝까지 내렸을 때 맨 위 행 (편집할 행)
        constexpr float ROW_HEIGHT{ 40.0f };              // 행 · 머리글 높이 (표의 행 높이 하한 30보다 크게)
        constexpr float GRID_WIDTH{ 200.0f };             // 표 너비
        constexpr float WHEEL_X{ 100.0f };                // 표 가운데 가로
        constexpr float WHEEL_Y{ 50.0f };                 // 표 안 세로
        constexpr std::wstring_view ROW_PREFIX{ L"행" };  // 행 글자 앞부분
        constexpr std::wstring_view TYPED_TEXT{ L"9" };   // 편집 중에 넣는 글자

        FakeClipboardPlatform platform{ L"" };   // 가짜 운영체제
        const auto setUp{ [&](Views::UI::Grid& grid, std::size_t rowCount)   // 행 글자 · 크기
        {
            grid.SetRowHeight(ROW_HEIGHT);      // 행 높이
            grid.SetHeaderHeight(ROW_HEIGHT);   // 머리글 높이
            grid.SetBounds(Core::RectF{ 0.0f, 0.0f, GRID_WIDTH, ROW_HEIGHT * static_cast<float>(VISIBLE_ROWS + 1) });   // 머리글 + 4행
            for (std::size_t row{}; row < rowCount; ++row) grid.SetCellText(row, 0, std::format(L"{}{}", ROW_PREFIX, row));   // 행 번호 글자
        } };   // 표 준비 끝
        // 처음 그려진 행 번호 (그리기 기록의 첫 행 글자)
        const auto getFirstRow{ [&](Views::UI::Grid& grid) -> int   // 처음 그려진 행 번호
        {
            LayoutProbeRenderer renderer;   // 기록용 렌더러
            grid.Render(renderer);          // 한 번 그리기
            for (const LayoutProbeRenderer::Mark& mark : renderer.m_marks)   // 그린 순서대로
            {
                if (mark.m_text.starts_with(ROW_PREFIX)) return std::stoi(mark.m_text.substr(ROW_PREFIX.size()));   // 첫 행 번호
            }
            return -1;   // 행을 못 찾음
        } };   // 첫 행 읽기 끝
        const auto wheel{ [](Views::UI::Grid& grid, float notches) { return grid.OnMouseWheel(Core::MouseWheelEvent{ WHEEL_X, WHEEL_Y, notches }); } };   // 휠

        Views::UI::Grid grid{ platform, { Views::UI::GridColumn{ L"열" } }, ROW_COUNT };   // 10행 표
        setUp(grid, ROW_COUNT);   // 4행 보이게
        const bool isTopUp{ wheel(grid, 1.0f) };          // 맨 위에서 위로
        const bool isFirstDown{ wheel(grid, -1.0f) };     // 아래로 한 칸
        const int firstAfterDown{ getFirstRow(grid) };    // 첫 행 3
        const bool isSecondDown{ wheel(grid, -1.0f) };    // 한 칸 더
        const int firstAfterSecond{ getFirstRow(grid) };  // 첫 행 6
        const bool isEndDown{ wheel(grid, -1.0f) };       // 끝에서 아래로
        const bool isBackUp{ wheel(grid, 1.0f) };         // 위로 한 칸
        const int firstAfterUp{ getFirstRow(grid) };      // 첫 행 3
        reporter.Check(!isTopUp && isFirstDown && firstAfterDown == 3 && isSecondDown && firstAfterSecond == 6 && !isEndDown && isBackUp && firstAfterUp == 3,   // 순서대로 맞아야 함
            "표 휠 · 10행 중 4행 (맨 위 위로 = 안 받음, 한 칸 3행, 끝에서 안 받음)",   // 검사 이름
            std::format("위 {} · 아래 {} 첫 행 {} · 아래 {} 첫 행 {} · 끝 {} · 위 {} 첫 행 {}", isTopUp, isFirstDown, firstAfterDown, isSecondDown, firstAfterSecond, isEndDown, isBackUp, firstAfterUp));   // 실제 값

        Views::UI::Grid fitted{ platform, { Views::UI::GridColumn{ L"열" } }, VISIBLE_ROWS };   // 다 보이는 표
        setUp(fitted, VISIBLE_ROWS);   // 같은 크기
        const bool isFittedDown{ wheel(fitted, -1.0f) };   // 아래로
        const bool isFittedUp{ wheel(fitted, 1.0f) };      // 위로
        reporter.Check(!isFittedDown && !isFittedUp, "표 휠 · 다 보이는 표는 둘 다 안 받음", std::format("아래 {} · 위 {}", isFittedDown, isFittedUp));   // 실제 값

        // 끝까지 내린 뒤 맨 위 행을 눌러 편집 → 끝에서 굴려도 편집이 남아 Enter로 확정됨
        std::size_t editedRow{ ROW_COUNT };   // 확정된 행 (없으면 ROW_COUNT)
        std::wstring editedText;              // 확정된 글자
        grid.SetCellEditable(EDIT_ROW, 0, true);   // 편집 가능
        grid.SetOnCellEdited([&](std::size_t row, std::size_t, const std::wstring& text) { editedRow = row; editedText = text; });   // 확정 기록
        static_cast<void>(wheel(grid, -1.0f));   // 첫 행 6
        static_cast<void>(getFirstRow(grid));    // 그려서 위치 반영
        grid.OnMouseDown(Core::MouseButtonEvent{ WHEEL_X, ROW_HEIGHT * 1.5f, Core::MouseButton::MOUSE_BUTTON_LEFT, true, 1 });   // 첫 보이는 행 누르기
        grid.OnTextInput(TYPED_TEXT);            // 글자 넣기
        const bool isEditEndDown{ wheel(grid, -1.0f) };   // 편집 중 끝에서 아래로
        const bool isStillEditing{ editedRow == ROW_COUNT };   // 휠로 확정 · 취소되지 않음
        static_cast<void>(grid.OnKeyDown(Core::KeyEvent{ Core::Key::KEY_ENTER }));   // 확정
        reporter.Check(!isEditEndDown && isStillEditing && editedRow == EDIT_ROW && editedText == TYPED_TEXT, "표 휠 · 편집 중 끝에서 굴려도 편집 유지",   // 유지 · 확정 결과
            std::format("휠 {} · 확정 전 유지 {} · 행 {}", isEditEndDown, isStillEditing, editedRow));   // 실제 값
    }

    // ===== 마력 주입 비용 표 첫 행 = "비용" 구분 행 (수동 · 캐릭터) =====
    void CheckInfusionCostHeader(Reporter& reporter)   // 수동 · 캐릭터 첫 행
    {
        namespace Calc = Services::InfusionCalculator;   // 계산 형식
        Calc::InfusionRequest request{};                 // 시험 입력
        request.m_partCount = 1;                         // 부위 1 (나누기 0 방지)
        const Calc::InfusionPlan plan{};                 // 빈 계산 결과
        const Calc::InfusionCost cost{};                 // 빈 비용
        const Calc::PartTotal total{};                   // 빈 합계
        const std::vector<Views::InfusionArmoryPart> parts;   // 부위 없음
        const std::vector<Calc::PartPlan> partPlans;     // 계산 없음
        const std::vector<bool> partSelected;            // 선택 없음
        const std::string name;                          // 이름 없음
        const std::optional<std::wstring> error;         // 오류 없음

        for (const bool isCharacter : { false, true })   // 수동 · 캐릭터
        {
            const Views::InfusionDisplaySource source{ request, plan, cost, parts, partPlans, partSelected, total, name, name, error, {}, false, false, false, isCharacter };   // 표시 입력
            const Views::InfusionCostTable table{ Views::BuildCostTable(source) };   // 비용 표
            const bool isHeader{ !table.m_rows.empty() && table.m_rows.front().m_name == L"비용" && table.m_rows.front().m_tone == Views::InfusionTone::TONE_HEADER };   // 첫 행
            reporter.Check(isHeader, isCharacter ? "마력 주입 비용 표 · 첫 행 '비용' 구분 (캐릭터)" : "마력 주입 비용 표 · 첫 행 '비용' 구분 (수동)",   // 검사 이름
                std::format("행 {}", table.m_rows.size()));   // 실제 값
        }
    }

    // 마력 주입 계산기 · 캐릭터 조회 기반 (축소본 무기고 → 부위 표 3줄 해석 → 부위별 계산 · 합계, 매니저와 같은 순수 함수)
    void CheckInfusionCharacter(Reporter& reporter, const std::filesystem::path& reportPath)
    {
        namespace Calc = Services::InfusionCalculator;        // 계산 함수 묶음
        namespace Table = Models::InfusionData;               // 표
        namespace Data = Models::CombatPhaseData;             // 옵션 종류 · 등급
        using Kind = Data::EnchantKind;                       // 종류 (짧게)
        using Grade = Data::EnchantGrade;                     // 등급 (짧게)
        constexpr double FOUR_DECIMAL_TOLERANCE{ 5e-5 };      // 소수 넷째 자리까지 받은 값의 허용 오차 (±0.00005)
        constexpr double ONE_DECIMAL_TOLERANCE{ 0.05 };       // 소수 첫째 자리까지 받은 값의 허용 오차
        constexpr double EXACT_TOLERANCE{ 1e-9 };             // 정확히 같아야 하는 값의 허용 오차
        constexpr double RELIC_CORE_PRICE{ 100.0 };           // 보구 마력핵 시세 (시험값)
        constexpr double ACCESSORY_CORE_PRICE{ 50.0 };        // 장신구 마력핵 시세 (시험값)
        constexpr int TARGET_ALL{ 11 };                       // 목표 위상 11
        constexpr int TARGET_FIVE{ 5 };                       // 목표 위상 5
        constexpr int OWNED_ACCESSORY_CONTROLLERS{ 30 };      // 보유 장신구 제어기 (시험값)
        constexpr std::size_t EXPECTED_PART_COUNT{ 8 };       // 성물 · 인장 · 장신구 5 · 팔찌
        constexpr std::size_t RELIC_INDEX{ static_cast<std::size_t>(Data::EnchantGroup::GROUP_RELIC) };          // 보구 칸
        constexpr std::size_t ACCESSORY_INDEX{ static_cast<std::size_t>(Data::EnchantGroup::GROUP_ACCESSORY) };  // 장신구 칸
        const std::optional<std::filesystem::path> fixture{ SecondUpdateFixture::FindFixture(reportPath.parent_path(), SecondUpdateFixture::ARMORY_FILE) };   // 축소본
        if (!fixture.has_value()) { reporter.Check(true, "마력 주입 · 캐릭터 기반 (건너뜀)", "축소본 없음"); return; }   // 데이터 없는 PC
        const Models::CharacterArmory armory{ Services::ParseArmory(SecondUpdateFixture::ReadText(*fixture)) };   // 실제 앱 해석기

        const auto isClose = [](double actual, double expected, double tolerance) { return std::abs(actual - expected) <= tolerance; };   // 절대 오차 비교
        const auto isMatch = [&](std::optional<double> actual, double expected, double tolerance) { return actual.has_value() && isClose(*actual, expected, tolerance); };   // 값이 있고 같은지

        // 부위 표 (성물 → 인장 → 목걸이 → 귀걸이 1 · 2 → 반지 1 · 2 → 팔찌, 매니저의 ApplyArmory와 같은 해석)
        struct Part { std::string m_name; Data::EnchantGroup m_group{}; int m_phase{}; std::vector<Calc::CurrentLine> m_lines; };   // 부위 하나
        std::vector<const std::optional<Models::GearItem>*> items{ &armory.m_relicItem, &armory.m_sigilItem };   // 보구 2
        for (const std::optional<Models::GearItem>& item : armory.m_accessoryItems) items.push_back(&item);       // 목걸이 · 귀걸이 2 · 반지 2
        items.push_back(&armory.m_braceletItem);                                                                  // 팔찌
        std::vector<Part> parts;   // 해석한 부위
        for (const std::optional<Models::GearItem>* slot : items)   // 칸마다
        {
            if (slot == nullptr || !slot->has_value()) continue;   // 안 낀 부위
            const Models::GearItem& item{ **slot };                // 장비
            const std::optional<Data::EnchantGroup> group{ Data::FindEnchantGroup(item.m_type) };   // 묶음
            if (!group.has_value()) continue;                      // 마력 주입 부위가 아님
            Part part{ item.m_type, *group, std::max(item.m_enchantLevel, Data::MIN_PHASE), {} };   // 부위 (위상 정보가 없으면 1)
            for (const Models::GearEffectLine& effect : item.m_enchantLines)   // 툴팁 줄마다
            {
                Calc::CurrentLine line;   // 줄
                line.m_kind = Data::ParseEnchantKind(effect.m_name);   // 이름 → 종류
                if (line.m_kind.has_value()) line.m_grade = Data::FindEnchantGrade(*group, *line.m_kind, part.m_phase, effect.m_value);   // 등급 찾기
                part.m_lines.push_back(line);   // 줄 추가
            }
            parts.push_back(std::move(part));   // 부위 추가
        }
        struct ExpectedLine { Kind m_kind; Grade m_grade; };   // 기대하는 줄
        struct ExpectedPart { Data::EnchantGroup m_group; int m_phase; std::array<ExpectedLine, 3> m_lines; };   // 기대하는 부위
        constexpr Data::EnchantGroup RELIC{ Data::EnchantGroup::GROUP_RELIC };           // 보구
        constexpr Data::EnchantGroup ACCESSORY{ Data::EnchantGroup::GROUP_ACCESSORY };   // 장신구
        const std::array<ExpectedPart, EXPECTED_PART_COUNT> expectedParts{ {
            { RELIC, 1, { { { Kind::KIND_MAX_MANA, Grade::GRADE_LOWEST }, { Kind::KIND_BASE_ATTACK, Grade::GRADE_MIDDLE }, { Kind::KIND_MAIN_STAT, Grade::GRADE_MIDDLE } } } },          // 성물
            { RELIC, 4, { { { Kind::KIND_SKILL_DAMAGE, Grade::GRADE_HIGH }, { Kind::KIND_SKILL_POWER, Grade::GRADE_MIDDLE }, { Kind::KIND_SKILL_POWER, Grade::GRADE_LOW } } } },       // 인장
            { ACCESSORY, 1, { { { Kind::KIND_SKILL_DAMAGE, Grade::GRADE_HIGH }, { Kind::KIND_SKILL_DAMAGE, Grade::GRADE_MIDDLE }, { Kind::KIND_SKILL_DAMAGE, Grade::GRADE_LOW } } } },  // 목걸이
            { ACCESSORY, 1, { { { Kind::KIND_SKILL_DAMAGE, Grade::GRADE_HIGH }, { Kind::KIND_SKILL_DAMAGE, Grade::GRADE_MIDDLE }, { Kind::KIND_SKILL_DAMAGE, Grade::GRADE_LOW } } } },  // 귀걸이 1
            { ACCESSORY, 1, { { { Kind::KIND_SKILL_DAMAGE, Grade::GRADE_HIGH }, { Kind::KIND_SKILL_DAMAGE, Grade::GRADE_MIDDLE }, { Kind::KIND_SKILL_DAMAGE, Grade::GRADE_LOW } } } },  // 귀걸이 2
            { ACCESSORY, 1, { { { Kind::KIND_SKILL_DAMAGE, Grade::GRADE_HIGH }, { Kind::KIND_SKILL_DAMAGE, Grade::GRADE_MIDDLE }, { Kind::KIND_SKILL_DAMAGE, Grade::GRADE_LOW } } } },  // 반지 1
            { ACCESSORY, 1, { { { Kind::KIND_SKILL_DAMAGE, Grade::GRADE_HIGH }, { Kind::KIND_SKILL_DAMAGE, Grade::GRADE_MIDDLE }, { Kind::KIND_SKILL_DAMAGE, Grade::GRADE_LOW } } } },  // 반지 2
            { ACCESSORY, 1, { { { Kind::KIND_BASE_ATTACK, Grade::GRADE_LOWEST }, { Kind::KIND_BASE_ATTACK, Grade::GRADE_HIGH }, { Kind::KIND_SKILL_DAMAGE, Grade::GRADE_MIDDLE } } } }   // 팔찌
        } };   // 기대 부위 표
        bool isTable{ parts.size() == EXPECTED_PART_COUNT };   // 부위 수
        std::string tableDetail{ std::format("부위 {}개", parts.size()) };   // 세부
        for (std::size_t index{}; isTable && index < parts.size(); ++index)   // 부위마다
        {
            const ExpectedPart& expected{ expectedParts[index] };   // 기대
            bool isPart{ parts[index].m_group == expected.m_group && parts[index].m_phase == expected.m_phase && parts[index].m_lines.size() == expected.m_lines.size() };   // 묶음 · 위상 · 줄 수
            for (std::size_t lineIndex{}; isPart && lineIndex < expected.m_lines.size(); ++lineIndex)   // 줄마다
            {
                const Calc::CurrentLine& line{ parts[index].m_lines[lineIndex] };   // 해석한 줄
                isPart = line.m_kind == expected.m_lines[lineIndex].m_kind && line.m_grade == expected.m_lines[lineIndex].m_grade;   // 종류 · 등급
            }
            if (!isPart) { isTable = false; tableDetail = std::format("{}번째 {} 어긋남 (위상 {})", index + 1, parts[index].m_name, parts[index].m_phase); }   // 어긋난 부위
        }
        reporter.Check(isTable, "마력 주입 · 캐릭터 부위 표 (성물 1위상 · 인장 4위상 · 장신구 5 · 팔찌 각 3줄 종류 · 등급 해석)", tableDetail);   // 결과

        // 부위별 계산 + 합계 (매니저의 Recalculate와 같은 순서)
        struct Outcome { std::vector<Calc::PartPlan> m_plans; Calc::PartTotal m_total; std::vector<int> m_matched; };   // 계산 결과
        const auto run = [&](const Calc::InfusionRequest& common, const std::array<std::optional<double>, Calc::GROUP_COUNT>& prices)   // 부위별 계산
            {
                Outcome outcome;   // 결과
                const Calc::InfusionRequest normalized{ Calc::Normalize(common) };   // 공통 입력
                const Calc::OptionGoal goal{ normalized.m_kinds, normalized.m_minGrade, normalized.m_lineCount };   // 옵션 목표
                for (const Part& part : parts)   // 부위마다
                {
                    const bool isReached{ Calc::IsOptionReached(goal, part.m_lines) };   // 이미 달성
                    outcome.m_matched.push_back(Calc::CountGoalLines(goal, part.m_lines));   // 맞는 줄 수
                    outcome.m_plans.push_back(Calc::CalculatePart(normalized, part.m_group, part.m_phase, isReached, prices[static_cast<std::size_t>(part.m_group)]));   // 부위 계산
                }
                outcome.m_total = Calc::SumParts(outcome.m_plans, normalized);   // 합계
                return outcome;   // 결과
            };
        const auto findKindIndex = [](Kind kind) -> std::size_t   // 확률표 칸 번호
            {
                const std::span<const Kind> kinds{ Table::GetOptionKinds() };   // 확률표 순서
                return static_cast<std::size_t>(std::ranges::find(kinds, kind) - kinds.begin());   // 칸
            };
        const std::array<std::optional<double>, Calc::GROUP_COUNT> noPrices{};   // 시세 없음
        std::array<std::optional<double>, Calc::GROUP_COUNT> prices{};           // 시세 있음
        prices[RELIC_INDEX] = RELIC_CORE_PRICE;                                  // 보구 100
        prices[ACCESSORY_INDEX] = ACCESSORY_CORE_PRICE;                          // 장신구 50
        const bool isSix{ parts.size() == EXPECTED_PART_COUNT };                 // 부위 수가 맞아야 아래 번호를 쓸 수 있음

        // 1) 스킬 피해 상급 이상 1줄 · 변성 · 목표 위상 11 · 시세 보구 100 / 장신구 50
        Calc::InfusionRequest damageRequest;   // 공통 입력
        damageRequest.m_kinds.fill(false);                                     // 종류 초기화
        damageRequest.m_kinds[findKindIndex(Kind::KIND_SKILL_DAMAGE)] = true;  // 스킬 피해
        damageRequest.m_minGrade = Grade::GRADE_HIGH;                          // 상급 이상
        damageRequest.m_lineCount = 1;                                         // 1줄
        damageRequest.m_useTransmute = true;                                   // 변성
        damageRequest.m_targetPhase = TARGET_ALL;                              // 목표 11
        const Outcome damage{ run(damageRequest, prices) };   // 계산
        if (isSix)
        {
            const Calc::GroupTotal& relic{ damage.m_total.m_groups[RELIC_INDEX] };   // 보구 합
            const Calc::GroupTotal& accessory{ damage.m_total.m_groups[ACCESSORY_INDEX] };   // 장신구 합
            const int reachedCount{ static_cast<int>(std::ranges::count_if(damage.m_plans, [](const Calc::PartPlan& plan) { return plan.m_isOptionReached; })) };   // 달성 부위 수
            const bool isReached{ reachedCount == 6 && damage.m_plans[0].m_isOptionReached == false && damage.m_plans[7].m_isOptionReached == false && damage.m_plans[1].m_isOptionReached
                && damage.m_matched[0] == 0 && damage.m_matched[7] == 0 };   // 인장 + 장신구 5 달성, 성물 · 팔찌 미달성
            const bool isPerPart{ isClose(damage.m_plans[0].m_cost.m_controllers, 13.1360, FOUR_DECIMAL_TOLERANCE) && isClose(damage.m_plans[7].m_cost.m_controllers, 13.1360, FOUR_DECIMAL_TOLERANCE) };   // 미달성 부위당 제어기
            reporter.Check(isReached && isPerPart, "마력 주입 · 캐릭터 목표 스킬 피해 상급 1줄 (달성 6 = 인장 + 장신구 5 · 성물 · 팔찌 미달성 · 부위당 제어기 13.1360)",
                std::format("달성 {} · 성물 {} · 인장 {} · 팔찌 {} · 제어기 {:.4f} · {:.4f}", reachedCount, damage.m_plans[0].m_isOptionReached, damage.m_plans[1].m_isOptionReached,
                    damage.m_plans[7].m_isOptionReached, damage.m_plans[0].m_cost.m_controllers, damage.m_plans[7].m_cost.m_controllers));   // 세부
            const bool isRelicSum{ isClose(relic.m_phaseMean, 941.7057, FOUR_DECIMAL_TOLERANCE) && relic.m_phaseCeiling == 2057 && isClose(relic.m_gold, 2'825'117.1, ONE_DECIMAL_TOLERANCE)
                && isClose(relic.m_cores, 9'417.1, ONE_DECIMAL_TOLERANCE) && isMatch(relic.m_coreGold, 941'705.7, ONE_DECIMAL_TOLERANCE) && isClose(relic.m_controllers, 13.136, FOUR_DECIMAL_TOLERANCE * 2) };   // 보구 합
            reporter.Check(isRelicSum, "마력 주입 · 캐릭터 보구 합 (위상 평균 941.7057 · 천장 2057 · 골드 2,825,117.1 · 마력핵 9,417.1 · 환산 941,705.7 · 제어기 13.136)",
                std::format("{:.4f} · {} · {:.1f} · {:.1f} · {:.1f} · {:.4f}", relic.m_phaseMean, relic.m_phaseCeiling, relic.m_gold, relic.m_cores, relic.m_coreGold.value_or(-1.0), relic.m_controllers));   // 세부
            const bool isAccessorySum{ isClose(accessory.m_phaseMean, 3'096.3442, FOUR_DECIMAL_TOLERANCE) && accessory.m_phaseCeiling == 6726 && isClose(accessory.m_gold, 3'096'344.2, ONE_DECIMAL_TOLERANCE)
                && isClose(accessory.m_cores, 30'963.4, ONE_DECIMAL_TOLERANCE) && isMatch(accessory.m_coreGold, 1'548'172.1, ONE_DECIMAL_TOLERANCE) };   // 장신구 합
            reporter.Check(isAccessorySum, "마력 주입 · 캐릭터 장신구 합 (위상 평균 3,096.3442 · 천장 6726 · 골드 3,096,344.2 · 마력핵 30,963.4 · 환산 1,548,172.1)",
                std::format("{:.4f} · {} · {:.1f} · {:.1f} · {:.1f}", accessory.m_phaseMean, accessory.m_phaseCeiling, accessory.m_gold, accessory.m_cores, accessory.m_coreGold.value_or(-1.0)));   // 세부
            const bool isTotal{ isMatch(damage.m_total.m_totalGold, 8'411'339.1, ONE_DECIMAL_TOLERANCE) && isClose(damage.m_total.m_packageMonths, 0.4379, FOUR_DECIMAL_TOLERANCE) && damage.m_total.m_reachedCount == 6 };   // 총합
            reporter.Check(isTotal, "마력 주입 · 캐릭터 총 골드 8,411,339.1 · 기간 0.4379개월",
                std::format("{:.1f} · {:.4f} · 달성 {}", damage.m_total.m_totalGold.value_or(-1.0), damage.m_total.m_packageMonths, damage.m_total.m_reachedCount));   // 세부
        }
        else reporter.Check(false, "마력 주입 · 캐릭터 목표 스킬 피해 상급 1줄", "부위 수가 8이 아님");   // 부위 표가 틀리면 계산 검사 불가

        // 2) 스킬 위력 + 스킬 피해 중급 이상 2줄 · 보유 장신구 제어기 30
        Calc::InfusionRequest twoKindRequest;   // 공통 입력
        twoKindRequest.m_kinds.fill(false);                                      // 종류 초기화
        twoKindRequest.m_kinds[findKindIndex(Kind::KIND_SKILL_POWER)] = true;    // 스킬 위력
        twoKindRequest.m_kinds[findKindIndex(Kind::KIND_SKILL_DAMAGE)] = true;   // 스킬 피해
        twoKindRequest.m_minGrade = Grade::GRADE_MIDDLE;                         // 중급 이상
        twoKindRequest.m_lineCount = 2;                                          // 2줄
        twoKindRequest.m_useTransmute = true;                                    // 변성
        twoKindRequest.m_targetPhase = TARGET_ALL;                               // 목표 11
        twoKindRequest.m_ownedControllers[ACCESSORY_INDEX] = OWNED_ACCESSORY_CONTROLLERS;   // 보유 장신구 제어기
        const Outcome twoKind{ run(twoKindRequest, noPrices) };   // 계산
        if (isSix)
        {
            const Calc::GroupTotal& relic{ twoKind.m_total.m_groups[RELIC_INDEX] };   // 보구 합
            const Calc::GroupTotal& accessory{ twoKind.m_total.m_groups[ACCESSORY_INDEX] };   // 장신구 합
            const bool isMatched{ twoKind.m_matched[1] == 2 && twoKind.m_plans[1].m_isOptionReached && twoKind.m_matched[0] == 0 && !twoKind.m_plans[0].m_isOptionReached
                && twoKind.m_matched[7] == 1 && !twoKind.m_plans[7].m_isOptionReached && accessory.m_reachedCount == 5 };   // 인장 2/2 · 장신구 5 달성 · 성물 0/2 · 팔찌 1/2
            const bool isPerPart{ isClose(twoKind.m_plans[0].m_cost.m_controllers, 20.4411, FOUR_DECIMAL_TOLERANCE) && isClose(twoKind.m_plans[7].m_cost.m_controllers, 20.4411, FOUR_DECIMAL_TOLERANCE) };   // 부위당 제어기
            const bool isOwned{ isClose(accessory.m_controllerShortage, 0.0, EXACT_TOLERANCE) && isMatch(accessory.m_ownedCoverage, 1.4676, FOUR_DECIMAL_TOLERANCE)
                && isClose(relic.m_controllerShortage, 20.4411, FOUR_DECIMAL_TOLERANCE) && isClose(relic.m_packageMonths, 0.6814, FOUR_DECIMAL_TOLERANCE) };   // 부족분 · 보유 분량 · 기간
            reporter.Check(isMatched && isPerPart && isOwned, "마력 주입 · 캐릭터 스킬 위력 + 피해 중급 2줄 · 보유 장신구 30 (인장 2/2 · 성물 0/2 · 팔찌 1/2 · 부위당 20.4411 · 장신구 부족 0 · 1.4676부위 · 보구 부족 20.4411 · 0.6814개월)",
                std::format("줄 {}·{}·{} · 제어기 {:.4f}·{:.4f} · 장신구 부족 {:.4f} · 분량 {:.4f} · 보구 부족 {:.4f} · {:.4f}개월", twoKind.m_matched[0], twoKind.m_matched[1], twoKind.m_matched[7],
                    twoKind.m_plans[0].m_cost.m_controllers, twoKind.m_plans[7].m_cost.m_controllers, accessory.m_controllerShortage, accessory.m_ownedCoverage.value_or(-1.0),
                    relic.m_controllerShortage, relic.m_packageMonths));   // 세부
        }
        else reporter.Check(false, "마력 주입 · 캐릭터 스킬 위력 + 피해 중급 2줄", "부위 수가 8이 아님");   // 부위 표가 틀리면 계산 검사 불가

        // 3) 옵션 없음 · 목표 위상 5 · 시세 없음
        Calc::InfusionRequest phaseOnlyRequest;   // 공통 입력
        phaseOnlyRequest.m_kinds.fill(false);          // 옵션 없음
        phaseOnlyRequest.m_targetPhase = TARGET_FIVE;  // 목표 5
        const Outcome phaseOnly{ run(phaseOnlyRequest, noPrices) };   // 계산
        if (isSix)
        {
            const Calc::GroupTotal& relic{ phaseOnly.m_total.m_groups[RELIC_INDEX] };   // 보구 합
            const bool isPartValue{ isClose(phaseOnly.m_plans[0].m_plan.m_phase.m_mean, 122.4241, FOUR_DECIMAL_TOLERANCE) && phaseOnly.m_plans[0].m_plan.m_phase.m_ceiling == 258
                && isClose(phaseOnly.m_plans[2].m_plan.m_phase.m_mean, 122.4241, FOUR_DECIMAL_TOLERANCE) && phaseOnly.m_plans[2].m_plan.m_phase.m_ceiling == 258
                && isClose(phaseOnly.m_plans[1].m_plan.m_phase.m_mean, 32.0151, FOUR_DECIMAL_TOLERANCE) && phaseOnly.m_plans[1].m_plan.m_phase.m_ceiling == 73 };   // 성물 · 장신구 · 인장
            const bool isSum{ isClose(phaseOnly.m_total.m_infusions, 888.9837, FOUR_DECIMAL_TOLERANCE * 2) && isClose(phaseOnly.m_total.m_gold, 1'197'862.0, ONE_DECIMAL_TOLERANCE)
                && !phaseOnly.m_total.m_totalGold.has_value() && relic.m_partCount == 2 };   // 합계 (시세 없으면 총 골드 없음)
            reporter.Check(isPartValue && isSum, "마력 주입 · 캐릭터 옵션 없음 위상 5 (성물 · 장신구 122.4241 / 천장 258 · 인장 32.0151 / 73 · 주입 합 888.9837 · 골드 1,197,862.0 · 총 골드 없음)",
                std::format("성물 {:.4f}/{} · 장신구 {:.4f}/{} · 인장 {:.4f}/{} · 주입 {:.4f} · 골드 {:.1f} · 총 골드 {}", phaseOnly.m_plans[0].m_plan.m_phase.m_mean, phaseOnly.m_plans[0].m_plan.m_phase.m_ceiling,
                    phaseOnly.m_plans[2].m_plan.m_phase.m_mean, phaseOnly.m_plans[2].m_plan.m_phase.m_ceiling, phaseOnly.m_plans[1].m_plan.m_phase.m_mean, phaseOnly.m_plans[1].m_plan.m_phase.m_ceiling,
                    phaseOnly.m_total.m_infusions, phaseOnly.m_total.m_gold, phaseOnly.m_total.m_totalGold.has_value()));   // 세부
        }
        else reporter.Check(false, "마력 주입 · 캐릭터 옵션 없음 위상 5", "부위 수가 8이 아님");   // 부위 표가 틀리면 계산 검사 불가

        // 4) 7종 최하급 이상 3줄 → 전부 달성 · 제어기 0
        Calc::InfusionRequest allRequest;   // 공통 입력
        allRequest.m_kinds.fill(true);                    // 7종 전부
        allRequest.m_minGrade = Grade::GRADE_LOWEST;      // 최하급 이상
        allRequest.m_lineCount = Table::LINE_COUNT;       // 3줄
        allRequest.m_useTransmute = true;                 // 변성
        allRequest.m_targetPhase = TARGET_ALL;            // 목표 11
        const Outcome everything{ run(allRequest, noPrices) };   // 계산
        reporter.Check(isSix && everything.m_total.m_reachedCount == static_cast<int>(EXPECTED_PART_COUNT) && isClose(everything.m_total.m_controllers, 0.0, EXACT_TOLERANCE),
            "마력 주입 · 캐릭터 7종 최하급 3줄 (8부위 전부 달성 · 제어기 0)",
            std::format("달성 {} · 제어기 {:.6f}", everything.m_total.m_reachedCount, everything.m_total.m_controllers));   // 세부
    }
}
