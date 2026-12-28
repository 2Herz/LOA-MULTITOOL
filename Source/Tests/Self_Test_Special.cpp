module LostArkMultiTool.Core.SelfTest.Checks;  // 자체 검사 · 2부 연마 특수 · 보석 레벨 표 · 계산 제외 표시

import std;  // 표준 라이브러리
import LostArkMultiTool.Core.SelfTest.Support;  // 검사 공통 도구 · 기대 계수
import LostArkMultiTool.Core.CombatPhaseModel;  // 2부 상대 모델
import LostArkMultiTool.Core.Renderer;  // 글자 기록용 렌더러의 기반
import LostArkMultiTool.Models.CharacterArmory;  // 무기고 형식
import LostArkMultiTool.Models.CombatExtraState;  // 역할
import LostArkMultiTool.Models.CombatPhaseData;  // 2부 수치 데이터
import LostArkMultiTool.Services.ArmoryParser;  // 실제 앱 해석기 (기본 효과 % · 축소본)
import LostArkMultiTool.Services.CombatSimulatorStore;  // 목표 저장 글자 (파일은 만들지 않음)
import LostArkMultiTool.Services.JSONValue;  // 저장 글자 다시 읽기
import LostArkMultiTool.Views.CombatPhaseEditor;  // 카드 행
import LostArkMultiTool.Views.CombatSimulatorDisplay;  // 안내 글자
import LostArkMultiTool.Views.CombatSimulatorTargets;  // 목표 ↔ 저장 목표
import LostArkMultiTool.Views.CombatSimulatorView;  // 전투력 탭 화면
import LostArkMultiTool.Views.DX11Renderer;  // 실제 글꼴 너비 재기
import LostArkMultiTool.Views.OverlayWindow;  // 렌더러용 숨은 창

namespace LostArkMultiTool::Core::SelfTest  // 자체 검사 네임스페이스
{
    namespace  // 이 파일에서만 쓰는 상수 · 도우미
    {
        namespace SpecialData = Models::CombatPhaseData;      // 2부 수치 데이터
        constexpr double SPECIAL_TOLERANCE{ 1e-9 };           // 배율 비교 오차
        constexpr double SPECIAL_POINTS{ 45.0 };              // 시험 특수 점수
        constexpr std::size_t SPECIAL_LINE{ 2 };              // 3번째(특수) 줄
        constexpr std::wstring_view EXCLUDED_MARK{ L"(계산 제외)" };   // 계산 제외 표시

        // 상의 연마 줄 목록으로 만든 상태
        [[nodiscard]] Core::PhaseCombatState MakeLineState(bool isSupporter, std::vector<Core::PhasePolishLine> lines)   // 시험 상태
        {
            Core::PhaseCombatState state;                                 // 빈 상태
            state.m_isSupporter = isSupporter;                            // 역할
            Core::PhasePolishPart part;                                   // 연마 부위
            part.m_type = "상의";                                         // 방어구
            part.m_group = SpecialData::GetPolishGroup("상의");           // 방어구 묶음
            part.m_gradeName = SpecialData::ANCIENT_GRADE_NAME;           // 고대
            part.m_baseEffect = 1.0;                                      // 기본 효과 있음 (단계를 바꿀 수 있게)
            part.m_lines = std::move(lines);                              // 줄
            state.m_polishParts.push_back(std::move(part));               // 부위 추가
            return state;                                                 // 상태 반환
        }

        // 특수 줄 하나 (이름 · 점수)
        [[nodiscard]] Core::PhasePolishLine MakeSpecialLine(std::string name, double value)   // 시험 줄
        {
            return Core::PhasePolishLine{ SpecialData::PolishKind::KIND_SPECIAL, value, false, std::move(name) };   // 특수 효과 줄
        }

        // 보석 하나짜리 상태
        [[nodiscard]] Core::PhaseCombatState MakeGemState(bool isSupporter, Core::PhaseGemSlot slot, int level)   // 시험 상태
        {
            Core::PhaseCombatState state;            // 빈 상태
            state.m_isSupporter = isSupporter;       // 역할
            state.m_gemLevels = { level };           // 레벨
            state.m_gemSlots = { slot };             // 칸
            return state;                            // 상태 반환
        }

        // 글자와 보이는 영역만 기록하는 렌더러 (글자 크기는 실제 글꼴)
        class TextProbeRenderer final : public Core::Renderer   // 글자 기록용
        {
        public:
            struct Mark   // 글자 하나 기록
            {
                Core::RectF m_rect;          // 잘라 낸 뒤 보이는 영역
                std::wstring m_text;         // 글자
                Core::TextStyle m_style{};   // 글자 모양
            };
            explicit TextProbeRenderer(Core::Renderer& real) : m_real{ real } {}   // 실제 렌더러 빌림
            [[nodiscard]] float GetWidth() const noexcept override { return PROBE_SIZE; }    // 화면 너비
            [[nodiscard]] float GetHeight() const noexcept override { return PROBE_SIZE; }   // 화면 높이
            void Clear(const Core::Color&) override {}                                                   // 안 씀
            void FillRect(const Core::RectF&, const Core::Color&) override {}                            // 안 씀
            void DrawRect(const Core::RectF&, const Core::Color&, float) override {}                     // 안 씀
            void FillRoundedRect(const Core::RectF&, float, const Core::Color&) override {}              // 안 씀
            void DrawRoundedRect(const Core::RectF&, float, const Core::Color&, float) override {}       // 안 씀
            void DrawLine(float, float, float, float, const Core::Color&, float) override {}             // 안 씀
            void DrawDashedLine(float, float, float, float, const Core::Color&, float) override {}       // 안 씀
            void FillEllipse(const Core::PointF&, float, float, const Core::Color&) override {}          // 안 씀
            void DrawEllipse(const Core::PointF&, float, float, const Core::Color&, float) override {}   // 안 씀
            void DrawCurve(const Core::PointF&, std::span<const Core::BezierSegment>, const Core::Color&, float) override {}   // 안 씀
            void FillCurveArea(const Core::PointF&, std::span<const Core::BezierSegment>, float, float, const Core::Color&, const Core::Color&) override {}   // 안 씀
            void DrawString(std::wstring_view text, const Core::RectF& rect, const Core::Color&, const Core::TextStyle& style) override   // 글자 기록
            {
                Core::RectF visible{ rect };   // 보이는 영역
                if (!m_clips.empty()) visible = Intersect(rect, m_clips.back());   // 잘라 냄
                if (visible.m_left < visible.m_right && visible.m_top < visible.m_bottom) m_marks.push_back(Mark{ visible, std::wstring{ text }, style });   // 보이면 기록
            }
            [[nodiscard]] Core::SizeF MeasureString(std::wstring_view text, const Core::TextStyle& style, float maxWidth) override { return m_real.MeasureString(text, style, maxWidth); }   // 실제 글꼴
            [[nodiscard]] std::vector<float> MeasureCaretPositions(std::wstring_view text, const Core::TextStyle& style) override { return m_real.MeasureCaretPositions(text, style); }   // 실제 글꼴
            void DrawImage(const Core::ImageData&, const Core::RectF&, float) override {}   // 안 씀
            void PushClip(const Core::RectF& rect) override { m_clips.push_back(m_clips.empty() ? rect : Intersect(m_clips.back(), rect)); }   // 자르기 시작
            void PopClip() override { if (!m_clips.empty()) m_clips.pop_back(); }   // 자르기 끝
            void PushOpacity(float) override {}   // 안 씀
            void PopOpacity() override {}         // 안 씀

            std::vector<Mark> m_marks;   // 기록

        private:
            static constexpr float PROBE_SIZE{ 8000.0f };   // 가짜 화면 크기
            [[nodiscard]] static Core::RectF Intersect(const Core::RectF& first, const Core::RectF& second) noexcept   // 겹치는 영역
            {
                return Core::RectF{ std::max(first.m_left, second.m_left), std::max(first.m_top, second.m_top),   // 왼쪽 · 위
                    std::min(first.m_right, second.m_right), std::min(first.m_bottom, second.m_bottom) };   // 오른쪽 · 아래
            }
            Core::Renderer& m_real;            // 글자를 재는 실제 렌더러
            std::vector<Core::RectF> m_clips;  // 자르기 영역
        };
    }

    // 연마 특수: 역할별 이름 · "특수 효과" 목표 줄 · 저장 후 복원
    void CheckPolishSpecial(Reporter& reporter)   // 특수 효과 검사
    {
        const double expected{ 1.0 + ExpectedRates::POLISH_SPECIAL_RATE * SPECIAL_POINTS };   // 45점 배율 (1.009000)
        const auto ratioOf{ [](bool isSupporter, const std::string& name) {   // 0점 → 45점 배율
            const Core::PhaseCombatState before{ MakeLineState(isSupporter, { MakeSpecialLine(name, 0.0) }) };          // 0점
            const Core::PhaseCombatState after{ MakeLineState(isSupporter, { MakeSpecialLine(name, SPECIAL_POINTS) }) };   // 45점
            return Core::CalculatePhaseCombat(std::nullopt, before, after).m_totalRatio; } };   // 총 배율
        const auto isNear{ [](double actual, double target) { return std::abs(actual - target) < SPECIAL_TOLERANCE; } };   // 오차 안인지
        const double dealerOwn{ ratioOf(false, "극대화") };    // 딜러 · 딜러 효과
        const double dealerOther{ ratioOf(false, "가호") };    // 딜러 · 서포터 효과
        const double supportOwn{ ratioOf(true, "가호") };      // 서포터 · 서포터 효과
        const double supportOther{ ratioOf(true, "극대화") };  // 서포터 · 딜러 효과
        reporter.Check(isNear(dealerOwn, expected) && isNear(dealerOther, 1.0) && isNear(supportOwn, expected) && isNear(supportOther, 1.0),   // 역할별
            std::format("2부 연마 특수 · 역할에 맞는 효과만 (45점 = {:.6f}, 딜러 극대화 · 서포터 가호 / 반대는 1)", expected),   // 검사 이름
            std::format("{:.6f} · {:.6f} · {:.6f} · {:.6f}", dealerOwn, dealerOther, supportOwn, supportOther));   // 실제 값
        const Core::PhaseCombatState twoBefore{ MakeLineState(false, { MakeSpecialLine("극대화", 0.0), MakeSpecialLine("숙련도", 0.0) }) };                          // 두 종류 0점
        const Core::PhaseCombatState twoAfter{ MakeLineState(false, { MakeSpecialLine("극대화", SPECIAL_POINTS), MakeSpecialLine("숙련도", SPECIAL_POINTS) }) };   // 두 종류 45점
        const double twoKinds{ Core::CalculatePhaseCombat(std::nullopt, twoBefore, twoAfter).m_totalRatio };   // 두 종류 배율
        reporter.Check(isNear(twoKinds, expected * expected), "2부 연마 특수 · 극대화와 숙련도는 따로 곱함", std::format("{:.6f} · 기대 {:.6f}", twoKinds, expected * expected));   // 곱 확인
        const double namedDealer{ ratioOf(false, "특수 효과") };   // 목표로 고른 줄 · 딜러
        const double namedSupport{ ratioOf(true, "특수 효과") };   // 목표로 고른 줄 · 서포터
        reporter.Check(isNear(namedDealer, expected) && isNear(namedSupport, expected), "2부 연마 특수 · \"특수 효과\" 목표 줄 45점은 두 역할 모두 계산",   // 두 역할
            std::format("{:.6f} · {:.6f}", namedDealer, namedSupport));   // 실제 값

        for (const bool isSupporter : { false, true })   // 역할마다
        {
            const Core::PhaseCombatState current{ MakeLineState(isSupporter, { Core::PhasePolishLine{ SpecialData::PolishKind::KIND_MAX_MANA, 0.0, false, "최대 마나" },   // 첫 줄
                Core::PhasePolishLine{ SpecialData::PolishKind::KIND_MAX_MANA, 0.0, false, "최대 마나" }, Core::PhasePolishLine{ SpecialData::PolishKind::KIND_MAX_MANA, 0.0, false, "최대 마나" } }) };   // 둘째 · 셋째 줄
            Core::PhaseCombatState target{ current };   // 목표
            const bool isApplied{ Core::ApplyPolishFlash(target.m_polishParts[0], SPECIAL_LINE, SpecialData::PolishKind::KIND_SPECIAL, isSupporter) };   // 3번째 줄 → 특수
            Services::CombatSimulatorSettings settings;            // 빈 설정
            settings.m_phase.m_characterName = "테스트";           // 가짜 이름
            Views::StoreTargets(current, target, settings.m_phase);   // 목표 기록
            const std::string text{ Services::CombatSimulatorStore::BuildJSONText(settings, Services::JSONValue{}) };   // 저장 글자
            Core::PhaseCombatState restored{ current };            // 다시 조회한 상태
            Views::RestoreTargets(Services::CombatSimulatorStore::ReadSettings(Services::ParseJSONText(text)).m_phase, restored);   // 복원
            const double before{ Core::CalculatePhaseCombat(std::nullopt, current, target).m_totalRatio };    // 저장 전 배율
            const double after{ Core::CalculatePhaseCombat(std::nullopt, current, restored).m_totalRatio };   // 복원 뒤 배율
            const double flash{ 1.0 + ExpectedRates::POLISH_SPECIAL_RATE * target.m_polishParts[0].m_lines[SPECIAL_LINE].m_value };   // 번뜩임 점수의 배율
            reporter.Check(isApplied && text.contains("SPECIAL") && restored == target && before > 1.0 && isNear(before, flash) && isNear(after, before),   // 저장 · 복원
                std::format("저장 파일 · 2부 연마 특수 목표(SPECIAL) 복원 후 같은 배율 ({})", isSupporter ? "서포터" : "딜러"),   // 검사 이름
                std::format("바꿈 {} · 같음 {} · {:.6f} → {:.6f}", isApplied, restored == target, before, after));   // 실제 값
        }
    }

    // 보석 레벨 0 ~ 13: 표 값 · 최고 레벨 넘으면 12와 같음 · 오를 때 안 내려감 (역할 · 칸)
    void CheckGemLevels(Reporter& reporter)   // 보석 경계 검사
    {
        constexpr int OVER_LEVEL{ SpecialData::MAX_GEM_LEVEL + 1 };   // 13레벨
        for (const bool isSupporter : { false, true })   // 역할마다
        {
            bool isTable{ true };    // 표 값과 같음
            bool isRising{ true };   // 안 내려감
            std::string detail;      // 어긋난 곳
            for (const Core::PhaseGemSlot slot : { Core::PhaseGemSlot::GEM_DAMAGE, Core::PhaseGemSlot::GEM_HASTE })   // 칸마다
            {
                double previous{ 1.0 };   // 앞 레벨 값
                for (int level{}; level <= OVER_LEVEL; ++level)   // 0 ~ 13
                {
                    const Core::PhaseMeasure measure{ Core::MeasurePhaseState(MakeGemState(isSupporter, slot, level)) };   // 잰 값
                    const double factor{ slot == Core::PhaseGemSlot::GEM_DAMAGE ? measure.m_gemDamageFactor : measure.m_gemHasteFactor };   // 그 칸 요소
                    const int counted{ std::min(level, SpecialData::MAX_GEM_LEVEL) };   // 최고 레벨로 맞춤
                    const double expected{ 1.0 + ExpectedRates::GEM_RATES[static_cast<std::size_t>(counted)] };   // 기대 배율
                    if (std::abs(factor - expected) >= SPECIAL_TOLERANCE) { isTable = false; detail += std::format("{}레벨 {:.6f} ", level, factor); }   // 표와 다름
                    isRising = isRising && factor >= previous;   // 앞보다 작지 않음
                    previous = factor;                           // 기록
                }
            }
            reporter.Check(isTable && isRising, std::format("2부 보석 · 0 ~ 13레벨 (0 = 1 · 13 = 12와 같음 · 오를 때 안 내려감, {})", isSupporter ? "서포터" : "딜러"), detail);   // 결과
        }
    }

    // "(계산 제외)"는 역할에 안 맞는 줄에만 · 배율 이름 8개
    void CheckExcludedText(Reporter& reporter)   // 카드 글자 검사
    {
        const Views::CombatPhaseEditor editor;   // 카드 편집기
        for (const bool isSupporter : { false, true })   // 역할마다
        {
            const Core::PhaseCombatState state{ MakeLineState(isSupporter, { Core::PhasePolishLine{ SpecialData::PolishKind::KIND_MAIN_STAT, 100.0, false, "힘" },   // 늘 계산
                Core::PhasePolishLine{ SpecialData::PolishKind::KIND_MAX_MANA, 1.0, false, "최대 마나" },   // 늘 제외
                MakeSpecialLine("가호", SPECIAL_POINTS), MakeSpecialLine("극대화", SPECIAL_POINTS) }) };      // 서포터용 · 딜러용
            const std::vector<Views::CombatListRow> rows{ editor.BuildPolishRows(state, state, 0) };   // 연마 카드 행
            const std::array<bool, 4> expected{ false, true, !isSupporter, isSupporter };   // 줄마다 제외 여부
            constexpr std::size_t FIRST_LINE_ROW{ 2 };   // 제목 행 · 기본 효과 행 다음이 첫 줄
            bool isMatched{ rows.size() == expected.size() + FIRST_LINE_ROW };   // 제목 · 기본 효과 행 + 줄
            std::string detail;   // 실제
            for (std::size_t line{}; isMatched && line < expected.size(); ++line)   // 줄마다
            {
                const bool isExcluded{ rows[line + FIRST_LINE_ROW].m_current.contains(EXCLUDED_MARK) };   // 표시 여부
                detail += std::format("{} ", isExcluded);   // 기록
                isMatched = isExcluded == expected[line];   // 비교
            }
            reporter.Check(isMatched, std::format("2부 연마 카드 · 역할에 안 맞는 줄에만 \"(계산 제외)\" ({})", isSupporter ? "서포터" : "딜러"), detail);   // 결과
        }

        const Core::PhaseCombatState empty;   // 빈 상태
        const std::vector<Views::CombatListRow> rows{ editor.BuildBreakdownRows(Core::CalculatePhaseCombat(std::nullopt, empty, empty)) };   // 계산 내역
        const auto header{ std::ranges::find(rows, std::wstring{ L"배율 (목표 ÷ 현재)" }, &Views::CombatListRow::m_label) };   // 배율 묶음 제목
        std::set<std::wstring> names;   // 배율 이름 (겹치지 않는지)
        if (header != rows.end() && static_cast<std::size_t>(std::distance(header, rows.end())) > Core::PHASE_FACTOR_COUNT)   // 요소 행이 다 있으면
            for (std::size_t index{ 1 }; index <= Core::PHASE_FACTOR_COUNT; ++index) if (!header[index].m_label.empty()) names.insert(header[index].m_label);   // 이름 모으기
        constexpr std::size_t FACTOR_NAME_COUNT{ 9 };   // 배율 이름 수
        reporter.Check(Core::PHASE_FACTOR_COUNT == FACTOR_NAME_COUNT && names.size() == FACTOR_NAME_COUNT, "2부 계산 내역 · 배율 이름 9개가 비어 있지 않고 서로 다름",   // 개수 · 이름
            std::format("{}개", names.size()));   // 결과
    }

    // 폭 1140: 계산 제외 카드 글자 · 아래 추정 안내가 안 잘림 (실제 글꼴)
    void CheckExcludedLayout(Reporter& reporter)   // 배치 검사
    {
        constexpr float CHECK_WIDTH{ 1140.0f };    // 본문 폭
        constexpr float TALL_HEIGHT{ 6000.0f };    // 모든 카드가 보이는 높이
        constexpr float FIT_TOLERANCE{ 0.5f };     // 글자 맞춤 오차
        constexpr std::wstring_view NOTE_HEAD{ L"※ 추정치" };   // 안내 시작 글자
        try   // 렌더러를 못 만들면 실패 기록
        {
            Views::OverlayWindow window;             // 숨은 창
            Views::DX11Renderer renderer{ window.GetNativeHandle(), window.GetDPI(), Views::SurfaceMode::SURFACE_TRANSPARENT };   // 실제 글자 재기
            FakeClipboardPlatform platform{ L"" };   // 가짜 운영체제
            const Views::CombatPhaseEditor editor;   // 카드 편집기
            struct NoteCase { std::string_view m_name; bool m_isSupporter; bool m_hasAttackBasis; };   // 아래 안내의 모양
            constexpr std::array<NoteCase, 3> NOTE_CASES{ { { "딜러", false, true }, { "딜러 · 공격력 요소를 못 잰 경우", false, false }, { "서포터", true, true } } };   // 추가 안내 없음 · 두 가지
            constexpr double MAIN_STAT{ 1000000.0 };     // 시험 주스탯
            constexpr double WEAPON_ATTACK{ 100000.0 };  // 시험 무기 공격력
            for (const NoteCase& noteCase : NOTE_CASES)   // 모양마다
            {
                const bool isSupporter{ noteCase.m_isSupporter };   // 역할
                TextProbeRenderer probe{ renderer };            // 기록 (화면이 크기를 잴 때 빌리므로 화면보다 먼저 만듦)
                Views::CombatSimulatorView view{ platform };    // 전투력 화면
                Core::PhaseCombatState current{ MakeLineState(isSupporter, {}) };   // 고대 부위
                current.m_baseMainStat = noteCase.m_hasAttackBasis ? MAIN_STAT : 0.0;             // 주스탯
                current.m_baseWeaponAttack = noteCase.m_hasAttackBasis ? WEAPON_ATTACK : 0.0;     // 무기 공격력
                Core::PhaseCombatState target{ current };   // 목표
                Core::ApplyPolishStage(target.m_polishParts[0], current.m_polishParts[0], SpecialData::MAX_POLISH_STAGE);   // 단계를 올려 안내 행까지 나오게
                Models::CharacterArmory armory;   // 빈 무기고
                armory.m_extra.m_role = isSupporter ? Models::CombatRole::ROLE_SUPPORTER : Models::CombatRole::ROLE_DEALER;   // 역할
                const std::vector<Views::CombatListRow> rows{ editor.BuildExcludedRows(armory, current, target) };   // 계산 제외 행
                view.ShowCard(Views::CombatCard::CARD_BRACELET, rows);   // 계산 제외 카드
                view.ShowResult(Views::BuildResultText(&armory, Core::CalculatePhaseCombat(std::nullopt, current, target)));   // 아래 안내 (역할 추가 안내 포함)
                view.Render(probe, Core::RectF{ 0.0f, 0.0f, CHECK_WIDTH, TALL_HEIGHT });   // 그리기
                const auto isFitted{ [&](const TextProbeRenderer::Mark& mark) {   // 영역 안에 다 들어가는지
                    const float width{ mark.m_rect.m_right - mark.m_rect.m_left };   // 영역 너비
                    const Core::SizeF needed{ renderer.MeasureString(mark.m_text, mark.m_style, width) };   // 필요한 크기
                    const bool isWidthFitted{ mark.m_style.m_wrap == Core::TextWrap::WORD_WRAP || needed.m_width <= width + FIT_TOLERANCE };   // 줄바꿈 글자는 높이만 (잰 너비에 줄 끝 공백이 들어감)
                    return isWidthFitted && needed.m_height <= mark.m_rect.m_bottom - mark.m_rect.m_top + FIT_TOLERANCE; } };   // 너비 · 높이
                std::size_t expectedCount{};   // 확인할 글자 수
                std::size_t fittedCount{};     // 다 들어간 글자 수
                std::wstring missed;           // 처음 잘린 글자
                for (const Views::CombatListRow& row : rows)   // 행마다
                {
                    for (const std::wstring* text : { &row.m_label, &row.m_target })   // 이름 · 안내 칸
                    {
                        if (text->empty()) continue;   // 빈 칸
                        ++expectedCount;   // 확인
                        if (std::ranges::any_of(probe.m_marks, [&](const TextProbeRenderer::Mark& mark) { return mark.m_text == *text && isFitted(mark); })) ++fittedCount;   // 온전함
                        else if (missed.empty()) missed = *text;   // 처음 잘린 것
                    }
                }
                const auto note{ std::ranges::find_if(probe.m_marks, [&](const TextProbeRenderer::Mark& mark) { return mark.m_text.starts_with(NOTE_HEAD); }) };   // 아래 안내
                const bool isNoteFitted{ note != probe.m_marks.end() && isFitted(*note) };   // 안내가 온전한지
                const float noteWidth{ note == probe.m_marks.end() ? 0.0f : note->m_rect.m_right - note->m_rect.m_left };    // 안내 영역 너비
                const float noteShown{ note == probe.m_marks.end() ? 0.0f : note->m_rect.m_bottom - note->m_rect.m_top };    // 안내 영역 높이
                const Core::SizeF noteNeeded{ note == probe.m_marks.end() ? Core::SizeF{} : renderer.MeasureString(note->m_text, note->m_style, noteWidth) };   // 필요한 크기
                reporter.Check(expectedCount > 0 && fittedCount == expectedCount && isNoteFitted,   // 카드 · 안내
                    std::format("2부 배치 · 폭 1140 · 계산 제외 카드 · 아래 안내 안 잘림 (실제 글꼴, {})", noteCase.m_name),   // 검사 이름
                    std::format("카드 글자 {}/{} · 안내 {} (필요 {:.1f}×{:.1f} · 영역 {:.1f}×{:.1f}) · 처음 잘린 글자 수 {}", fittedCount, expectedCount, isNoteFitted, noteNeeded.m_width, noteNeeded.m_height, noteWidth, noteShown, missed.size()));   // 실제 값
            }
        }
        catch (const std::exception& error) { reporter.Check(false, "2부 배치 · 계산 제외 카드 (폭 1140)", error.what()); }   // 렌더러 실패
    }

    // 해석: 추가 효과 "장비 기본 효과 +N%"만 m_baseEffectPercent에 (주스탯 · 무기 공격력 숫자는 그대로), 등급 칸 찾기
    void CheckGearGradeParse(Reporter& reporter, const std::filesystem::path& reportPath)   // 해석 검사
    {
        const std::array<std::tuple<std::string_view, double, int, std::optional<std::size_t>>, 10> cases{ {   // 등급 · % · 엘라 단계 · 기대 칸
            { "유물", 0.0, 0, 4 }, { "고대", 0.0, 0, 5 }, { "고대", 3.0, 0, 6 }, { "고대", 10.0, 0, 8 }, { "고대", 4.0, 0, 6 }, { "에스더", 10.0, 4, 9 },
            { "에스더", 0.0, 3, 10 }, { "에스더", 0.0, 2, 11 }, { "에스더", 0.0, 1, 12 }, { "에스더", 0.0, 0, std::nullopt } } };   // 경우 표
        std::string found;        // 실제 칸
        bool isFound{ true };     // 모두 일치
        for (const auto& [grade, percent, elaStage, expected] : cases)   // 경우마다
        {
            const std::optional<std::size_t> actual{ SpecialData::FindGearGrade(grade, percent, elaStage) };   // 칸 찾기
            isFound = isFound && actual == expected;                                  // 비교
            found += actual ? std::format("{} ", *actual) : std::string{ "- " };      // 기록
        }
        reporter.Check(isFound, "2부 장비 등급 · 칸 찾기 (유물 4 · 고대 5 · +3% 6 · +10% 8 · +4%는 6 · 에스더 엘라 4 ~ 1단계 9 ~ 12 · 엘라를 모르면 없음)", found);   // 결과

        const std::optional<std::filesystem::path> fixture{ SecondUpdateFixture::FindFixture(reportPath.parent_path(), SecondUpdateFixture::ARMORY_FILE) };   // 축소본
        if (!fixture.has_value()) { reporter.Check(true, "2부 장비 등급 · 해석 (건너뜀)", "축소본 없음"); return; }   // 데이터 없는 PC
        const std::string source{ SecondUpdateFixture::ReadText(*fixture) };   // 축소본 글자
        const Services::JSONValue root{ Services::ParseJSONText(source) };     // JSON
        std::string weapon;     // 무기 툴팁
        std::string vambrace;   // 완갑 툴팁
        for (const Services::JSONValue& equipment : root.FindMember("ArmoryEquipment").GetItems())   // 장비마다
        {
            const std::string type{ equipment.FindMember("Type").GetString() };   // 부위
            if (type == "무기") weapon = equipment.FindMember("Tooltip").GetString();     // 무기
            if (type == "완갑") vambrace = equipment.FindMember("Tooltip").GetString();   // 완갑
        }
        const auto parse{ [](const std::string& tooltip) {   // 툴팁 → 장비
            Models::GearItem item;                                  // 빈 장비
            Services::ParseGearTooltip(tooltip, true, item);        // 해석
            return item; } };                                       // 장비 반환
        const auto withExtra{ [](std::string tooltip, std::string_view lines) {   // 실제 툴팁 모양의 "추가 효과" 상자 끼우기
            tooltip.insert(tooltip.rfind('}'), std::format(R"(,"Element_999":{{"type":"ItemPartBox","value":{{"Element_000":"<FONT COLOR='#A9D0F5'>추가 효과</FONT>","Element_001":"{}"}}}})", lines));   // 마지막 상자
            return tooltip; } };   // 바뀐 툴팁
        const Models::GearItem plain{ parse(weapon) };                                                     // 줄 없음
        const Models::GearItem boosted{ parse(withExtra(weapon, "장비 기본 효과 +3.00%")) };               // 3%
        const Models::GearItem other{ parse(withExtra(weapon, "기본 공격력 +2.00%")) };                    // 다른 추가 효과만
        const Models::GearItem both{ parse(withExtra(weapon, "기본 공격력 +2.00%<BR>장비 기본 효과 +10.00%")) };   // 둘 다
        constexpr double BOOST_PERCENT{ 3.0 };   // 기대 %
        constexpr double TOP_PERCENT{ 10.0 };    // 기대 %
        reporter.Check(plain.m_weaponAttack > 0.0 && plain.m_baseEffectPercent == 0.0 && boosted.m_baseEffectPercent == BOOST_PERCENT && other.m_baseEffectPercent == 0.0   // 해석 결과
            && both.m_baseEffectPercent == TOP_PERCENT && boosted.m_weaponAttack == plain.m_weaponAttack && both.m_weaponAttack == plain.m_weaponAttack && boosted.m_mainStat == plain.m_mainStat,   // % · 숫자 유지
            "2부 장비 등급 · 해석 \"장비 기본 효과 +N%\" (없으면 0 · \"기본 공격력 +2%\"와 안 섞임 · 주스탯 · 무기 공격력 숫자 그대로)",   // 검사 이름
            std::format("{} · {} · {} · {} / 무기 {} · {}", plain.m_baseEffectPercent, boosted.m_baseEffectPercent, other.m_baseEffectPercent, both.m_baseEffectPercent, plain.m_weaponAttack, boosted.m_weaponAttack));   // 실제 값
        if (!vambrace.empty())   // 완갑이 있으면
        {
            const Models::GearItem arm{ parse(vambrace) };   // 완갑 ("기본 공격력 +N%" 추가 효과가 있는 부위)
            reporter.Check(arm.m_baseEffectPercent == 0.0, "2부 장비 등급 · 해석 · 축소본 완갑의 추가 효과는 기본 효과 %가 아님", std::format("{}", arm.m_baseEffectPercent));   // 결과
        }

        Models::CharacterArmory armory{ Services::ParseArmory(source) };   // 실제 앱 해석기
        const Core::PhaseCombatState before{ Core::BuildPhaseState(armory) };   // % 없는 상태
        auto& gear{ armory.m_gears[Models::ToGearIndex(Models::GearPart::PART_WEAPON)] };   // 무기
        if (!gear.has_value()) { reporter.Check(false, "2부 장비 등급 · 계산 입력", "무기 없음"); return; }   // 부위 없음
        gear->m_grade = "고대";                          // 고대
        gear->m_baseEffectPercent = BOOST_PERCENT;       // +3%
        const Core::PhaseCombatState after{ Core::BuildPhaseState(armory) };   // % 있는 상태
        const double added{ after.m_baseWeaponAttack - before.m_baseWeaponAttack };   // 늘어난 무기 공격력
        const auto part{ std::ranges::find(after.m_polishParts, std::string{ "무기" }, &Core::PhasePolishPart::m_type) };   // 무기 연마 부위
        constexpr std::size_t BOOSTED_GRADE{ 6 };        // "고대 +3%" 칸
        reporter.Check(part != after.m_polishParts.end() && part->m_grade == BOOSTED_GRADE && part->m_baseEffect == gear->m_weaponAttack && std::abs(added - gear->m_weaponAttack * BOOST_PERCENT / 100.0) < 1e-6,   // 칸 · 합
            "2부 장비 등급 · 계산 입력 (+3%는 무기 공격력 합에 더하고 부위 숫자는 툴팁 그대로 · 등급 칸 6)", std::format("더해진 {:.2f}", added));   // 결과
    }

    namespace  // 등급 검사 도우미
    {
        constexpr std::size_t GRADE_RELIC{ 4 };      // 유물 칸
        constexpr std::size_t GRADE_ANCIENT{ 5 };    // 고대 칸
        constexpr std::size_t GRADE_PLUS3{ 6 };      // 고대 +3% 칸
        constexpr std::size_t GRADE_PLUS10{ 8 };     // 고대 +10% 칸
        constexpr std::size_t GRADE_ESTHER{ 9 };     // 에스더 엘라 4단계 칸
        constexpr std::size_t GRADE_ELA_THREE{ 10 };   // 에스더 엘라 3단계 칸
        constexpr std::size_t GRADE_ELA_TWO{ 11 };     // 에스더 엘라 2단계 칸
        constexpr std::size_t GRADE_ELA_ONE{ 12 };     // 에스더 엘라 1단계 칸

        // 무기 하나짜리 상태 (칸 번호의 등급, 무기 공격력 합은 %까지 곱한 값)
        [[nodiscard]] Core::PhaseCombatState MakeGradeState(double effect, int stage, std::size_t grade)   // 시험 상태
        {
            const SpecialData::GearGradeOption& option{ SpecialData::GEAR_GRADE_OPTIONS[grade] };   // 등급
            Core::PhaseCombatState state;                                        // 빈 상태
            state.m_baseMainStat = 1000000.0;                                    // 주스탯
            state.m_baseWeaponAttack = effect * (1.0 + option.m_basePercent / 100.0);   // 무기 공격력
            Core::PhasePolishPart part;                                          // 무기
            part.m_type = "무기";                                                // 부위
            part.m_group = SpecialData::GetPolishGroup("무기");                  // 무기 묶음
            part.m_stage = stage;                                                // 연마 단계
            part.m_gradeName = option.m_gradeName;                               // 등급 이름
            part.m_grade = grade;                                                // 등급 칸
            part.m_basePercent = option.m_basePercent;                           // 기본 효과 %
            part.m_baseEffect = effect;                                          // 툴팁 숫자
            state.m_polishParts.push_back(std::move(part));                      // 부위 추가
            return state;                                                        // 상태 반환
        }

        // 저장 글자 (가짜 이름)
        [[nodiscard]] std::string SaveGradeText(const Core::PhaseCombatState& current, const Core::PhaseCombatState& target)   // 저장 글자
        {
            Services::CombatSimulatorSettings settings;                  // 빈 설정
            settings.m_phase.m_characterName = "테스트";                 // 가짜 이름
            Views::StoreTargets(current, target, settings.m_phase);      // 목표 기록
            return Services::CombatSimulatorStore::BuildJSONText(settings, Services::JSONValue{});   // 글자
        }
    }

    // 보주: 툴팁 → 점수 · 기본 공격력, 점수는 배율을 받지 않음 (툴팁 글자는 게임 형식 그대로, 값은 시험용)
    void CheckOrb(Reporter& reporter)   // 보주 검사
    {
        struct OrbCase { std::string_view m_name; std::string_view m_effect; double m_score; double m_flatAttack; };   // 한 보주
        constexpr std::array<OrbCase, 6> CASES{ {   // 보주 표
            { "확산하는 안개의 보주", "대상에게 구체를 불러냅니다. 잠시 후 3회 폭발하며, 각각 <FONT COLOR='#99ff99'>172,600,560</FONT>의 고정 피해를 줍니다. (재사용 대기시간 25초)<BR>시즌4 달성 최대 낙원력 : 37453832", 172.60056, 0.0 },   // 100만당 1점
            { "타오르는 태양의 보주", "마법진을 만들어 폭발합니다. 257,267,296의 고정 피해를 주고, 생명력을 10,000만큼 회복시킵니다.<BR>시즌4 달성 최대 낙원력 : 27276306", 128.633648, 0.0 },   // 200만당 1점
            { "운율의 파도 보주", "각각 130,491,000의 고정 피해를 줍니다. (재사용 대기시간 30초)<BR>시즌3 달성 최대 낙원력 : 27206248", 108.7425, 0.0 },   // 5/6만 받음
            { "생명의 대지 보주", "90,000,000의 고정 피해를 줍니다.<BR>시즌3 달성 최대 낙원력 : 27206248", 200.0, 0.0 },   // 20/9배를 받음
            { "뇌운의 보주", "시즌5에 달성한 최대 낙원력에 따라 특수 효과 수치가 변동됩니다.<BR>시즌5 달성 최대 낙원력 : 1000000", 0.0, 4620.0 },   // 4250 + 370
            { "모르는 보주", "아무 효과가 없습니다.", 0.0, 0.0 } } };   // 읽을 값 없음
        constexpr double ORB_TOLERANCE{ 1e-6 };      // 값 오차
        constexpr double POWER{ 6000.0 };            // 시험 전투력
        constexpr int GEM_FROM{ 8 };                 // 바꾸기 전 보석 레벨
        constexpr int GEM_TO{ 9 };                   // 바꾼 보석 레벨
        for (const OrbCase& testCase : CASES)   // 보주마다
        {
            const std::string tooltip{ std::format(R"({{\"Element_004\":{{\"type\":\"ItemPartBox\",\"value\":{{\"Element_000\":\"보주 효과\",\"Element_001\":\"{}\"}}}}}})", testCase.m_effect) };   // 툴팁 (JSON 문자열 안의 JSON)
            const std::string text{ std::format(R"({{"ArmoryProfile":{{"CombatPower":"6,000.00"}},"ArmoryEquipment":[{{"Type":"보주","Name":"{}","Grade":"고대","Tooltip":"{}"}}]}})", testCase.m_name, tooltip) };   // 무기고 응답
            Core::PhaseCombatState current{ Core::BuildPhaseState(Services::ParseArmory(std::string_view{ text })) };   // 실제 앱 해석기 → 현재 상태
            const double flatAttack{ Core::MeasurePhaseState(current).m_flatBaseAttack };   // 기본 공격력 합
            current.m_gemLevels = { GEM_FROM };                             // 보석 하나
            current.m_gemSlots = { Core::PhaseGemSlot::GEM_HASTE };         // 가속 칸
            Core::PhaseCombatState target{ current };                       // 목표
            target.m_gemLevels = { GEM_TO };                                // 보석만 올림
            const Core::PhaseCombatResult result{ Core::CalculatePhaseCombat(POWER, current, target) };   // 계산
            const double ratio{ (1.0 + ExpectedRates::GEM_RATES[GEM_TO]) / (1.0 + ExpectedRates::GEM_RATES[GEM_FROM]) };   // 보석 배율 (공격력 요소는 재료가 없어 1)
            const double expected{ (POWER - testCase.m_score) * ratio + testCase.m_score };   // 점수에는 배율을 곱하지 않음
            const double same{ Core::CalculatePhaseCombat(POWER, current, current).m_totalRatio };   // 안 바꾸면 1
            reporter.Check(std::abs(current.m_orbScore - testCase.m_score) < ORB_TOLERANCE && std::abs(flatAttack - testCase.m_flatAttack) < ORB_TOLERANCE   // 점수 · 기본 공격력
                && std::abs(result.m_predictedPower.value_or(0.0) - expected) < ORB_TOLERANCE && same == 1.0,   // 예상 전투력 · 그대로면 1
                std::format("2부 보주 · {} (점수 {:.3f} · 기본 공격력 {:.0f})", testCase.m_name, testCase.m_score, testCase.m_flatAttack),   // 검사 이름
                std::format("점수 {:.6f} · 기본 공격력 {:.2f} · 예상 {:.4f} / 기대 {:.4f}", current.m_orbScore, flatAttack, result.m_predictedPower.value_or(0.0), expected));   // 실제 값
        }
    }

    // 등급 계산 · 잠금 · 저장 (무기 하나, 기대값 = 1.15 · 1.0283467 · %로 따로 계산)
    void CheckGearGrade(Reporter& reporter)   // 계산 검사
    {
        struct GradeCase { std::string_view m_name; double m_effect; int m_stage; std::size_t m_grade; std::size_t m_toGrade; int m_toStage; double m_increase; double m_ratio; };   // 한 경우
        constexpr std::array<GradeCase, 14> CASES{ {   // 경우 표
            { "엘라 3 90751 → 엘라 4", 90751.0, 0, GRADE_ELA_THREE, GRADE_ESTHER, 0, 88794.30, 1.433109 },   // 티어별 무기 공격력 · 엘라 배율
            { "엘라 2 49646 → 엘라 3", 49646.0, 0, GRADE_ELA_TWO, GRADE_ELA_THREE, 0, 41105.00, 1.378022 },   // 티어별 무기 공격력 · 엘라 배율
            { "엘라 1 3900 → 고대", 3900.0, 0, GRADE_ELA_ONE, GRADE_ANCIENT, 0, 126616.00, 5.784950 },   // 티어별 무기 공격력 · 엘라 배율
            { "유물 113493 → 엘라 3", 113493.0, 0, GRADE_RELIC, GRADE_ELA_THREE, 0, -22741.00, 0.947871 },   // 티어별 무기 공격력 · 엘라 배율
            { "유물 113493 → 고대", 113493.0, 0, GRADE_RELIC, GRADE_ANCIENT, 0, 17024.0, 1.072381 },                        // 1.15배
            { "유물 113493 → 고대 +10%", 113493.0, 0, GRADE_RELIC, GRADE_PLUS10, 0, 30075.7, 1.124722 },                    // 1.15 × 1.10
            { "유물 120018 연마 2 → 고대 +3% · 연마 5", 120018.0, 2, GRADE_RELIC, GRADE_PLUS3, 5, 34578.82, 1.134951 },     // 등급 · 연마 함께
            { "고대 +3% 130516 → 고대 +10%", 130516.0, 0, GRADE_PLUS3, GRADE_PLUS10, 0, 9136.12, 1.033422 },                // %만
            { "고대 +3% 130516 → 유물", 130516.0, 0, GRADE_PLUS3, GRADE_RELIC, 0, -20939.48, 0.918824 },                    // 낮춤
            { "고대 +3% 130516 연마 0 → 5", 130516.0, 0, GRADE_PLUS3, GRADE_PLUS3, 5, 20164.31, 1.072379 },                // 연마만
            { "유물 113493 → 에스더", 113493.0, 0, GRADE_RELIC, GRADE_ESTHER, 0, 66053.40, 1.358400 },                      // 1.15 × 1.2506 × 1.10 · 엘라 1.08
            { "고대 +3% 130516 → 에스더 · 연마 5", 130516.0, 0, GRADE_PLUS3, GRADE_ESTHER, 5, 72046.22, 1.338474 },         // 에스더 · 연마 함께
            { "에스더 187707 연마 5 → 고대 +10%", 187707.0, 5, GRADE_ESTHER, GRADE_PLUS10, 5, -41374.30, 0.827976 },         // 낮추면 엘라가 빠짐
            { "에스더 163223 연마 0 → 5", 163223.0, 0, GRADE_ESTHER, GRADE_ESTHER, 5, 26931.30, 1.072379 } } };             // 툴팁 187,707과 같아야 함
        constexpr double INCREASE_TOLERANCE{ 0.05 };   // 증가분 오차 (기대값 소수 첫째 · 둘째 자리)
        constexpr double RATIO_TOLERANCE{ 1e-6 };      // 배율 오차
        for (const GradeCase& testCase : CASES)   // 경우마다
        {
            const Core::PhaseCombatState current{ MakeGradeState(testCase.m_effect, testCase.m_stage, testCase.m_grade) };   // 현재
            Core::PhaseCombatState gradeFirst{ current };   // 등급 → 연마
            Core::ApplyGearGrade(gradeFirst.m_polishParts[0], current.m_polishParts[0], testCase.m_toGrade);   // 등급
            Core::ApplyPolishStage(gradeFirst.m_polishParts[0], current.m_polishParts[0], testCase.m_toStage);   // 연마
            Core::PhaseCombatState stageFirst{ current };   // 연마 → 등급
            Core::ApplyPolishStage(stageFirst.m_polishParts[0], current.m_polishParts[0], testCase.m_toStage);   // 연마
            Core::ApplyGearGrade(stageFirst.m_polishParts[0], current.m_polishParts[0], testCase.m_toGrade);   // 등급
            const double increase{ gradeFirst.m_polishParts[0].m_effectIncrease };   // 증가분
            Core::PhaseCombatState effectOnly{ gradeFirst };   // 기본 효과만 비교할 목표
            effectOnly.m_polishParts[0].m_lines.clear();       // 새로 열리는 연마 줄은 따로 검사하므로 뺌
            const double ratio{ Core::CalculatePhaseCombat(std::nullopt, current, effectOnly).m_totalRatio };   // 배율
            Core::PhaseCombatState back{ gradeFirst };   // 되돌리기
            Core::ApplyGearGrade(back.m_polishParts[0], current.m_polishParts[0], testCase.m_grade);   // 현재 등급
            Core::ApplyPolishStage(back.m_polishParts[0], current.m_polishParts[0], testCase.m_stage);   // 현재 단계
            reporter.Check(std::abs(increase - testCase.m_increase) < INCREASE_TOLERANCE && std::abs(ratio - testCase.m_ratio) < RATIO_TOLERANCE && stageFirst == gradeFirst && back == current,   // 값 · 순서 · 되돌리기
                std::format("2부 장비 등급 · {} (+{:.2f} · 배율 {:.6f})", testCase.m_name, testCase.m_increase, testCase.m_ratio),   // 검사 이름
                std::format("증가 {:.2f} · 배율 {:.6f} · 순서 같음 {} · 되돌림 {}", increase, ratio, stageFirst == gradeFirst, back == current));   // 실제 값
        }

        // 잠금: 모르는 등급 · 기본 효과 0 · 범위 밖 칸 번호
        Core::PhaseCombatState unknown{ MakeGradeState(130516.0, 0, GRADE_ANCIENT) };   // 모르는 등급
        Core::PhaseCombatState armor{ MakeGradeState(113493.0, 0, GRADE_RELIC) };      // 무기가 아닌 부위
        armor.m_polishParts[0].m_type = "상의";                                        // 방어구 이름
        unknown.m_polishParts[0].m_grade.reset();                                       // 칸 없음
        const Core::PhaseCombatState empty{ MakeGradeState(0.0, 0, GRADE_RELIC) };     // 기본 효과 0
        const Core::PhaseCombatState normal{ MakeGradeState(113493.0, 0, GRADE_RELIC) };   // 정상
        const auto isKept{ [](const Core::PhaseCombatState& current, std::size_t grade) {   // 바꿔 봐도 그대로인지
            Core::PhaseCombatState target{ current };                                            // 목표
            Core::ApplyGearGrade(target.m_polishParts[0], current.m_polishParts[0], grade);      // 시도
            return target == current; } };                                                       // 그대로
        reporter.Check(isKept(armor, GRADE_ESTHER) && isKept(armor, GRADE_ELA_THREE) && !isKept(armor, GRADE_ANCIENT) && isKept(unknown, GRADE_PLUS10) && isKept(empty, GRADE_ANCIENT) && isKept(normal, SpecialData::GEAR_GRADE_OPTIONS.size())   // 잠금 결과
            && !Core::IsGearGradeEditable(unknown.m_polishParts[0]) && !Core::IsGearGradeEditable(empty.m_polishParts[0]) && Core::IsGearGradeEditable(normal.m_polishParts[0]),   // 잠금
            "2부 장비 등급 · 잠금 (방어구의 에스더 · 모르는 등급 · 기본 효과 0 · 범위 밖 칸은 그대로)");   // 결과

        // 저장 · 복원
        const Core::PhaseCombatState relic{ MakeGradeState(113493.0, 0, GRADE_RELIC) };   // 유물
        Core::PhaseCombatState goal{ relic };   // 목표 고대
        Core::ApplyGearGrade(goal.m_polishParts[0], relic.m_polishParts[0], GRADE_ANCIENT);   // 고대로
        const std::string raised{ SaveGradeText(relic, goal) };          // 올린 목표
        const std::string unchanged{ SaveGradeText(relic, relic) };      // 안 바꿈
        const auto restore{ [](const std::string& text, const Core::PhaseCombatState& current) {   // 복원
            Core::PhaseCombatState restored{ current };   // 다시 조회한 상태
            Views::RestoreTargets(Services::CombatSimulatorStore::ReadSettings(Services::ParseJSONText(text)).m_phase, restored);   // 복원
            return restored; } };   // 결과
        const auto countGrade{ [](const std::string& text) {   // "Grade" 키 수 (안 바꾼 저장 글자보다 정확히 1개 많아야 함, 저장 글자는 콜론 뒤에 빈칸)
            constexpr std::string_view KEY{ "\"Grade\":" };   // 키 글자
            std::size_t count{};                              // 개수
            for (std::size_t at{ text.find(KEY) }; at != std::string::npos; at = text.find(KEY, at + KEY.size())) ++count;   // 모두 세기
            return count; } };   // 개수 반환
        reporter.Check(raised.contains("\"Grade\": 5") && raised.contains("\"GradeFrom\": 4") && countGrade(raised) == countGrade(unchanged) + 1 && !unchanged.contains("\"GradeFrom\""), "저장 파일 · 2부 장비 등급 (유물 → 고대 = Grade 5 · GradeFrom 4, 안 바꾸면 키 없음)",   // 저장 결과
            std::format("Grade 키 {} · 안 바꾸면 {} · GradeFrom {}", countGrade(raised), countGrade(unchanged), raised.contains("\"GradeFrom\"")));   // 결과
        const Core::PhaseCombatState kept{ restore(raised, relic) };   // 아직 유물
        const Core::PhaseCombatState already{ MakeGradeState(130517.0, 0, GRADE_ANCIENT) };   // 이미 고대
        const Core::PhaseCombatState beyond{ MakeGradeState(130517.0, 0, GRADE_PLUS3) };      // 더 높음
        reporter.Check(kept.m_polishParts[0].m_grade == GRADE_ANCIENT && restore(raised, already) == already && restore(raised, beyond) == beyond,   // 유지 · 버림
            "저장 파일 · 2부 장비 등급 · 지금 유물이면 목표 유지, 이미 고대(이상)면 버림", std::format("{}", kept.m_polishParts[0].m_grade.value_or(0)));   // 결과
        const Core::PhaseCombatState high{ MakeGradeState(130517.0, 0, GRADE_ANCIENT) };   // 고대
        Core::PhaseCombatState down{ high };   // 낮춘 목표
        Core::ApplyGearGrade(down.m_polishParts[0], high.m_polishParts[0], GRADE_RELIC);   // 유물로
        const Core::PhaseCombatState lowered{ restore(SaveGradeText(high, down), high) };   // 복원
        reporter.Check(lowered.m_polishParts[0].m_grade == GRADE_RELIC, "저장 파일 · 2부 장비 등급 · 고대 → 유물로 낮춘 목표는 유지", std::format("{}", lowered.m_polishParts[0].m_grade.value_or(0)));   // 결과
    }

    // 장비 표: 등급만 바꾸면 등급 강조 1행 · 선택지 9개 · 현재 표시 · 등급 안내가 선택 상자 옆 두 줄 자리에 들어감
    void CheckGearGradeTable(Reporter& reporter, const std::filesystem::path& reportPath)   // 장비 표 검사
    {
        const std::optional<std::filesystem::path> fixture{ SecondUpdateFixture::FindFixture(reportPath.parent_path(), SecondUpdateFixture::ARMORY_FILE) };   // 축소본
        if (!fixture.has_value()) { reporter.Check(true, "2부 장비 등급 · 장비 표 (건너뜀)", "축소본 없음"); return; }   // 데이터 없는 PC
        const Models::CharacterArmory armory{ Services::ParseArmory(SecondUpdateFixture::ReadText(*fixture)) };   // 실제 앱 해석기
        const Core::PhaseCombatState current{ Core::BuildPhaseState(armory) };   // 현재 (유물 장비)
        const auto weapon{ std::ranges::find(current.m_polishParts, std::string{ "무기" }, &Core::PhasePolishPart::m_type) };   // 무기
        if (weapon == current.m_polishParts.end()) { reporter.Check(false, "2부 장비 등급 · 장비 표", "무기 없음"); return; }   // 부위 없음
        const std::size_t weaponIndex{ static_cast<std::size_t>(std::distance(current.m_polishParts.begin(), weapon)) };   // 번호
        Core::PhaseCombatState target{ current };   // 목표
        Core::ApplyGearGrade(target.m_polishParts[weaponIndex], *weapon, GRADE_ANCIENT);   // 무기 등급만
        const std::vector<Views::CombatGearRow> rows{ Views::BuildGearRows(&armory, current, target) };   // 장비 표
        const auto countRows{ [&rows](bool Views::CombatGearRow::* flag) { return std::ranges::count_if(rows, [flag](const Views::CombatGearRow& row) { return row.*flag; }); } };   // 강조 행 수
        const auto gradeCount{ countRows(&Views::CombatGearRow::m_hasGradeChange) };       // 등급 강조
        const auto refineCount{ countRows(&Views::CombatGearRow::m_hasChange) };           // 재련 · 위상 강조
        const auto polishCount{ countRows(&Views::CombatGearRow::m_hasAdvancedChange) };   // 연마 강조
        reporter.Check(gradeCount == 1 && refineCount == 0 && polishCount == 0, "2부 장비 표 · 등급만 바꾸면 등급 강조 1행 (재련 · 연마 강조 0행)",   // 강조 결과
            std::format("{} · {} · {}", gradeCount, refineCount, polishCount));   // 결과
        const auto row{ std::ranges::find_if(rows, [](const Views::CombatGearRow& item) { return item.m_hasGradeChange; }) };   // 무기 행
        constexpr std::wstring_view CURRENT_SUFFIX{ L" · 현재" };   // 현재 표시
        const bool isChoices{ row != rows.end() && row->m_gradeChoices.size() == SpecialData::GEAR_GRADE_OPTIONS.size() && row->m_selectedGrade == GRADE_ANCIENT && weapon->m_grade.has_value()   // 선택지 조건
            && row->m_gradeChoices[*weapon->m_grade].ends_with(CURRENT_SUFFIX)   // 현재 표시 위치
            && std::ranges::count_if(row->m_gradeChoices, [CURRENT_SUFFIX](const std::wstring& text) { return text.ends_with(CURRENT_SUFFIX); }) == 1 };   // 9개 · 현재 하나
        reporter.Check(isChoices, "2부 장비 표 · 무기 등급 선택지 13개 · 현재 등급 뒤에만 \" · 현재\"", std::format("{}개", row != rows.end() ? row->m_gradeChoices.size() : 0));   // 결과

        // 모든 부위를 가장 긴 목표로 → 안내 글자들이 선택 상자 옆 자리(두 줄)에 들어가는지 (폭마다)
        for (std::size_t index{}; index < target.m_polishParts.size(); ++index) Core::ApplyGearGrade(target.m_polishParts[index], current.m_polishParts[index], GRADE_PLUS10);   // 모두 +10%
        const std::vector<Views::CombatGearRow> longRows{ Views::BuildGearRows(&armory, current, target) };   // 긴 안내
        constexpr std::array<float, 5> CHECK_WIDTHS{ 916.0f, 1100.0f, 1350.0f, 1382.0f, 1440.0f };   // 본문 폭 (1382 = 여백 뺀 폭 1350, 두 칸 중 가장 좁음)
        constexpr float TALL_HEIGHT{ 6000.0f };       // 모든 카드가 보이는 높이
        constexpr float FIT_TOLERANCE{ 0.5f };        // 맞춤 오차
        constexpr std::wstring_view HINT_HEAD{ L"표에서 장비 행" };   // 기본 안내 시작 글자
        try   // 렌더러를 못 만들면 실패 기록
        {
            Views::OverlayWindow window;   // 숨은 창
            Views::DX11Renderer renderer{ window.GetNativeHandle(), window.GetDPI(), Views::SurfaceMode::SURFACE_TRANSPARENT };   // 실제 글자 재기
            FakeClipboardPlatform platform{ L"" };   // 가짜 운영체제
            bool isFitted{ true };     // 모두 들어감
            std::string detail;        // 폭 · 높이
            for (const float width : CHECK_WIDTHS)   // 폭마다
            {
                TextProbeRenderer probe{ renderer };            // 기록 (화면보다 먼저)
                Views::CombatSimulatorView view{ platform };    // 화면
                view.ShowGears(longRows);                       // 장비 표
                view.Render(probe, Core::RectF{ 0.0f, 0.0f, width, TALL_HEIGHT });   // 그리기
                const auto hint{ std::ranges::find_if(probe.m_marks, [HINT_HEAD](const TextProbeRenderer::Mark& mark) { return mark.m_text.starts_with(HINT_HEAD); }) };   // 안내 자리
                if (hint == probe.m_marks.end()) { isFitted = false; detail += std::format("{:.0f}: 안내 없음 / ", width); continue; }   // 없음
                const float room{ hint->m_rect.m_right - hint->m_rect.m_left };     // 자리 너비
                const float height{ hint->m_rect.m_bottom - hint->m_rect.m_top };   // 자리 높이
                float tallest{ renderer.MeasureString(hint->m_text, hint->m_style, room).m_height };   // 기본 안내
                for (const Views::CombatGearRow& item : longRows) if (!item.m_gradeHint.empty()) tallest = std::max(tallest, renderer.MeasureString(item.m_gradeHint, hint->m_style, room).m_height);   // 행 안내
                isFitted = isFitted && tallest <= height + FIT_TOLERANCE;   // 두 줄 안
                detail += std::format("{:.0f}: 폭 {:.0f} · 필요 {:.1f} / 자리 {:.1f} · ", width, room, tallest, height);   // 기록
            }
            reporter.Check(isFitted, "2부 배치 · 장비 등급 안내가 선택 상자 옆 두 줄 안 (916 · 1100 · 1350 · 1382 · 1440, 실제 글꼴)", detail);   // 결과
        }
        catch (const std::exception& error) { reporter.Check(false, "2부 배치 · 장비 등급 안내", error.what()); }   // 렌더러 실패
    }
}
