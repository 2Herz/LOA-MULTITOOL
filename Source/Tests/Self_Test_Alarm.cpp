module LostArkMultiTool.Core.SelfTest.Checks;  // 자체 검사 · 거래소 목표가 알림 (규칙 · 알림장 · 저장 · 카드 배치 · 숫자 읽기)

import std;  // 표준 라이브러리
import LostArkMultiTool.Core.GemPriceService;          // 판정 결과 형식
import LostArkMultiTool.Core.MarketAlarmBook;          // 알림 추가 · 삭제 · 판정
import LostArkMultiTool.Core.MarketAlarmRepository;    // 저장소 인터페이스
import LostArkMultiTool.Core.Platform;                 // 창 없는 화면용 플랫폼
import LostArkMultiTool.Core.Renderer;                 // 렌더러 인터페이스
import LostArkMultiTool.Core.SelfTest.Support;         // 검사 공통 도구
import LostArkMultiTool.Models.MarketAlarm;            // 거래소 품목 알림
import LostArkMultiTool.Services.JSONMarketAlarmRepository;   // 알림 저장 파일 (GetShared는 사용자 파일을 읽으므로 부르지 않음)
import LostArkMultiTool.Services.JSONValue;            // 저장 글자 해석
import LostArkMultiTool.Views.ArkGemFinderView;        // 젬 탭 화면
import LostArkMultiTool.Views.DX11Renderer;            // 실제 글꼴 크기
import LostArkMultiTool.Views.EngravingFinderView;     // 유각 탭 화면
import LostArkMultiTool.Views.FinderAlarm;             // 알림 한 행 · 안내 글자
import LostArkMultiTool.Views.FinderViewBase;          // 화면 바탕
import LostArkMultiTool.Views.MarketAlarmCard;         // 알림 카드
import LostArkMultiTool.Views.MarketFinderViewBase;    // 카드를 가진 화면
import LostArkMultiTool.Views.OverlayWindow;           // 숨은 창
import LostArkMultiTool.Views.PageLayout;              // 카드 모양
import LostArkMultiTool.Views.RefineBookFinderView;    // 강화책 탭 화면
import LostArkMultiTool.Views.Theme;                   // 카드 바탕색
import LostArkMultiTool.Views.ViewCommon;              // 숫자 글자 읽기

namespace LostArkMultiTool::Core::SelfTest  // 자체 검사 네임스페이스
{
    namespace  // 이 파일에서만 쓰는 상수 · 도우미
    {
        using AlarmTab = Models::MarketAlarmTab;                                  // 탭
        using AlarmSnapshot = std::tuple<Models::MarketAlarmItem, std::int64_t, bool>;   // 품목 · 목표가 · 도달
        constexpr std::int64_t TARGET{ 1000 };         // 목표가
        constexpr std::int64_t CHEAP{ 900 };           // 목표보다 쌈
        constexpr std::int64_t OTHER_TARGET{ 500 };    // 바꾸기 전 목표가

        [[nodiscard]] Models::MarketAlarmItem MakeItem(AlarmTab tab, std::string name, std::string grade)   // 품목 만들기
        {
            return Models::MarketAlarmItem{ tab, std::move(name), std::move(grade) };   // 셋이 키
        }

        [[nodiscard]] std::vector<AlarmSnapshot> Snapshot(const std::vector<Models::MarketAlarm>& alarms)   // 비교용 사본
        {
            std::vector<AlarmSnapshot> states;   // 결과
            for (const Models::MarketAlarm& alarm : alarms) states.emplace_back(alarm.GetItem(), alarm.GetTargetPrice(), alarm.IsTriggered());   // 순서대로
            return states;   // 사본
        }

        // 파일 없이 저장 횟수만 세고, 고르면 저장이 실패하는 가짜 저장소
        class FakeAlarmRepository final : public MarketAlarmRepository   // 가짜 저장소
        {
        public:
            [[nodiscard]] std::vector<Models::MarketAlarm>& GetAlarms() override { return m_alarms; }               // 목록
            [[nodiscard]] const std::vector<Models::MarketAlarm>& GetAlarms() const override { return m_alarms; }   // 읽기 전용
            [[nodiscard]] std::optional<std::string> TakeLoadWarning() override { return std::nullopt; }            // 안내 없음
            void Save() override   // 저장 흉내
            {
                if (m_isFailing) throw std::runtime_error{ "시험 저장 실패" };   // 실패 흉내
                ++m_saveCount;   // 성공 수
            }

            std::vector<Models::MarketAlarm> m_alarms;   // 메모리 목록
            int m_saveCount{};                           // 저장 횟수
            bool m_isFailing{};                          // 저장 실패 여부
        };

        // 검사용 임시 폴더 (전체 경로, 사라질 때 지움)
        class AlarmTempFolder   // 임시 폴더
        {
        public:
            AlarmTempFolder()   // 만들기
                : m_path{ std::filesystem::temp_directory_path() / std::format(L"LoaMultiTool_Alarm_{}", std::chrono::steady_clock::now().time_since_epoch().count()) }   // 겹치지 않는 이름
            {
                if (!m_path.is_absolute() || !std::filesystem::create_directory(m_path)) throw std::runtime_error{ "임시 폴더를 만들지 못했어요" };   // 상대 경로면 사용자 폴더에 써지므로 중단
            }
            ~AlarmTempFolder()   // 지우기
            {
                std::error_code errorCode;                        // 실패는 무시
                std::filesystem::remove_all(m_path, errorCode);   // 이 검사의 폴더만
            }
            AlarmTempFolder(const AlarmTempFolder&) = delete;              // 복사 금지
            AlarmTempFolder& operator=(const AlarmTempFolder&) = delete;   // 대입 금지
            [[nodiscard]] std::filesystem::path GetFile() const { return m_path / L"MarketAlarm.json"; }   // 저장 파일 전체 경로
        private:
            std::filesystem::path m_path;   // 폴더
        };

        [[nodiscard]] std::string ToStorePath(const std::filesystem::path& path)   // 저장소에 넘길 UTF-8 전체 경로
        {
            const std::u8string text{ path.u8string() };   // UTF-8
            return std::string{ reinterpret_cast<const char*>(text.data()), text.size() };   // 바이트 그대로
        }

        // ===== 카드 배치 검사용 렌더러 (카드 바탕과 글자만 기록, 크기는 실제 글꼴) =====
        class AlarmProbeRenderer final : public Core::Renderer   // 기록용
        {
        public:
            struct Text   // 글자 하나
            {
                Core::RectF m_rect;          // 글자 자리 (자르기 전)
                std::wstring m_text;         // 글자
                Core::TextStyle m_style{};   // 모양
            };
            explicit AlarmProbeRenderer(Core::Renderer& real) : m_real{ real } {}   // 실제 렌더러 빌림
            [[nodiscard]] float GetWidth() const noexcept override { return PROBE_SIZE; }    // 화면 너비
            [[nodiscard]] float GetHeight() const noexcept override { return PROBE_SIZE; }   // 화면 높이
            void Clear(const Core::Color&) override {}                                                   // 안 씀
            void FillRect(const Core::RectF&, const Core::Color&) override {}                            // 안 씀
            void DrawRect(const Core::RectF&, const Core::Color&, float) override {}                     // 안 씀
            void FillRoundedRect(const Core::RectF& rect, float radius, const Core::Color& color) override   // 카드 바탕 기록
            {
                const Core::Color& card{ Views::Theme::CARD_BACK_COLOR };   // 카드 색
                if (radius == Views::PageLayout::CARD_RADIUS && color.m_red == card.m_red && color.m_green == card.m_green && color.m_blue == card.m_blue && color.m_alpha == card.m_alpha) m_cards.push_back(rect);   // 카드만
            }
            void DrawRoundedRect(const Core::RectF&, float, const Core::Color&, float) override {}       // 안 씀
            void DrawLine(float, float, float, float, const Core::Color&, float) override {}             // 안 씀
            void DrawDashedLine(float, float, float, float, const Core::Color&, float) override {}       // 안 씀
            void FillEllipse(const Core::PointF&, float, float, const Core::Color&) override {}          // 안 씀
            void DrawEllipse(const Core::PointF&, float, float, const Core::Color&, float) override {}   // 안 씀
            void DrawCurve(const Core::PointF&, std::span<const Core::BezierSegment>, const Core::Color&, float) override {}   // 안 씀
            void FillCurveArea(const Core::PointF&, std::span<const Core::BezierSegment>, float, float, const Core::Color&, const Core::Color&) override {}   // 안 씀
            void DrawString(std::wstring_view text, const Core::RectF& rect, const Core::Color&, const Core::TextStyle& style) override   // 글자 기록
            {
                if (!m_clips.empty() && (rect.m_top >= m_clips.back().m_bottom || rect.m_bottom <= m_clips.back().m_top)) return;   // 표 밖으로 굴러간 행
                m_texts.push_back(Text{ rect, std::wstring{ text }, style });   // 기록
            }
            [[nodiscard]] Core::SizeF MeasureString(std::wstring_view text, const Core::TextStyle& style, float maxWidth) override { return m_real.MeasureString(text, style, maxWidth); }   // 실제 글꼴
            [[nodiscard]] std::vector<float> MeasureCaretPositions(std::wstring_view text, const Core::TextStyle& style) override { return m_real.MeasureCaretPositions(text, style); }   // 실제 글꼴
            void DrawImage(const Core::ImageData&, const Core::RectF&, float) override {}   // 안 씀
            void PushClip(const Core::RectF& rect) override { m_clips.push_back(rect); }    // 자르기 시작
            void PopClip() override { if (!m_clips.empty()) m_clips.pop_back(); }           // 자르기 끝
            void PushOpacity(float) override {}   // 안 씀
            void PopOpacity() override {}         // 안 씀

            std::vector<Core::RectF> m_cards;   // 카드
            std::vector<Text> m_texts;          // 글자

        private:
            static constexpr float PROBE_SIZE{ 8000.0f };   // 가짜 화면 크기
            Core::Renderer& m_real;             // 글자를 재는 렌더러
            std::vector<Core::RectF> m_clips;   // 자르기 영역
        };

        // 탭 화면 하나 (시세 행을 조금 넣음)
        [[nodiscard]] std::unique_ptr<Views::MarketFinderViewBase> MakeAlarmView(AlarmTab tab, Core::Platform& platform)   // 화면 만들기
        {
            constexpr std::size_t ROW_COUNT{ 12 };   // 시세 행 수
            if (tab == AlarmTab::TAB_ENGRAVING)   // 유각
            {
                auto view{ std::make_unique<Views::EngravingFinderView>(platform) };   // 화면
                std::vector<Views::EngravingRow> rows(ROW_COUNT);   // 행
                view->ShowRows(rows, rows.size());                  // 표
                return view;   // 화면
            }
            if (tab == AlarmTab::TAB_ARK_GEM)   // 젬
            {
                auto view{ std::make_unique<Views::ArkGemFinderView>(platform) };   // 화면
                view->ShowOrder(std::vector<Views::ArkGemRow>(ROW_COUNT));          // 질서
                view->ShowChaos(std::vector<Views::ArkGemRow>(ROW_COUNT));          // 혼돈
                return view;   // 화면
            }
            auto view{ std::make_unique<Views::RefineBookFinderView>(platform) };   // 강화책
            view->ShowMetallurgy(std::vector<Views::RefineBookRow>(ROW_COUNT));     // 야금술
            view->ShowTailoring(std::vector<Views::RefineBookRow>(ROW_COUNT));      // 재봉술
            return view;   // 화면
        }

        // 한 경우의 어긋난 내용 (정상이면 빈 글자): 카드 수 · 겹침 · 알림 카드 안 글자 잘림
        [[nodiscard]] std::string FindLayoutProblem(const AlarmProbeRenderer& probe, Core::Renderer& real, const Core::RectF& alarmCard, std::size_t cardCount)   // 배치 문제
        {
            constexpr float TOLERANCE{ 0.5f };          // 소수 오차
            constexpr float MEASURE_WIDTH{ 4000.0f };   // 줄바꿈 없이 재는 너비
            std::vector<Core::RectF> cards;             // 그래프 바탕을 뺀 카드
            for (const Core::RectF& rect : probe.m_cards)   // 후보마다
            {
                if (!std::ranges::any_of(probe.m_cards, [&rect](const Core::RectF& owner) { return Views::PageLayout::GetChartBounds(owner) == rect; })) cards.push_back(rect);   // 카드만
            }
            if (cards.size() != cardCount) return std::format("카드 {}장 (기대 {})", cards.size(), cardCount);   // 카드 수
            for (std::size_t one{}; one < cards.size(); ++one)   // 앞 카드
            {
                for (std::size_t two{ one + 1 }; two < cards.size(); ++two)   // 뒤 카드
                {
                    const Core::RectF& a{ cards[one] };   // 앞
                    const Core::RectF& b{ cards[two] };   // 뒤
                    if (a.m_left < b.m_right - TOLERANCE && b.m_left < a.m_right - TOLERANCE && a.m_top < b.m_bottom - TOLERANCE && b.m_top < a.m_bottom - TOLERANCE) return std::format("카드 {}·{} 겹침", one, two);   // 겹침
                }
            }
            std::size_t checked{};   // 알림 카드 안 글자 수
            for (const AlarmProbeRenderer::Text& text : probe.m_texts)   // 글자마다
            {
                const float middleX{ (text.m_rect.m_left + text.m_rect.m_right) / 2.0f };   // 가운데 x
                const float middleY{ (text.m_rect.m_top + text.m_rect.m_bottom) / 2.0f };   // 가운데 y
                if (middleX < alarmCard.m_left || middleX > alarmCard.m_right || middleY < alarmCard.m_top || middleY > alarmCard.m_bottom) continue;   // 다른 카드
                ++checked;   // 확인한 글자
                const float room{ text.m_rect.m_right - text.m_rect.m_left };     // 자리 너비
                const float height{ text.m_rect.m_bottom - text.m_rect.m_top };   // 자리 높이
                const bool isWrapped{ text.m_style.m_wrap == Core::TextWrap::WORD_WRAP };   // 줄바꿈 글자
                const Core::SizeF size{ real.MeasureString(text.m_text, text.m_style, isWrapped ? room : MEASURE_WIDTH) };   // 필요한 크기
                if (isWrapped ? size.m_height > height + TOLERANCE : size.m_width > room + TOLERANCE) return std::format("글자 잘림 (길이 {} · 필요 {:.1f}x{:.1f} / 자리 {:.1f}x{:.1f})", text.m_text.size(), size.m_width, size.m_height, room, height);   // 잘림
            }
            return checked == 0 ? std::string{ "알림 카드에 글자 없음" } : std::string{};   // 결과
        }

        // 알림 목록 (상태를 돌아가며 넣고 가장 긴 글자를 씀)
        [[nodiscard]] std::vector<Views::AlarmRow> MakeAlarmRows(std::size_t count, const std::wstring& name)   // 알림 행
        {
            constexpr std::int64_t LONG_PRICE{ 99'999'999 };   // 가장 긴 금액
            constexpr std::array<Views::AlarmState, 4> STATES{ Views::AlarmState::ALARM_OUT_OF_RANGE, Views::AlarmState::ALARM_NOT_CHECKED, Views::AlarmState::ALARM_REACHED, Views::AlarmState::ALARM_WAITING };   // 상태 4가지
            std::vector<Views::AlarmRow> rows;   // 결과
            for (std::size_t index{}; index < count; ++index) rows.push_back(Views::AlarmRow{ name, LONG_PRICE, LONG_PRICE, STATES[index % STATES.size()] });   // 한 줄
            return rows;   // 목록
        }
    }

    // 알림 규칙: 도달 · 다시 알림 · 시세 없음 · 목표가 변경 · 정수 골드 변환
    void CheckMarketAlarmRules(Reporter& reporter)   // 규칙 검사
    {
        const Models::MarketAlarmItem item{ MakeItem(AlarmTab::TAB_ENGRAVING, "시험 품목", "유물") };   // 품목
        Models::MarketAlarm alarm{ item, TARGET };   // 알림
        constexpr std::array<std::pair<std::int64_t, bool>, 5> STEPS{ { { 1200, false }, { 1000, true }, { 900, false }, { 1100, false }, { 950, true } } };   // 시세 · 기대
        std::string actual;     // 실제 결과
        bool isMatched{ true }; // 모두 일치
        for (const auto& [price, expected] : STEPS)   // 차례로
        {
            const bool isNotified{ alarm.Evaluate(price) };   // 판정
            isMatched = isMatched && isNotified == expected;  // 비교
            actual += isNotified ? "O " : "X ";               // 기록
        }
        reporter.Check(isMatched, "거래소 알림 · 1200 → 1000 → 900 → 1100 → 950 = 아니요 · 알림 · 아니요 · 아니요 · 알림", actual);   // 결과

        Models::MarketAlarm missing{ item, TARGET };   // 시세 없음 검사
        static_cast<void>(missing.Evaluate(TARGET));   // 도달
        const bool isFirst{ missing.Evaluate(std::nullopt) };   // 시세 없음
        const bool isOff{ !missing.IsTriggered() };             // 도달 아님
        const bool isSecond{ missing.Evaluate(CHEAP) };         // 다시 쌈
        reporter.Check(!isFirst && isOff && !isSecond && missing.IsTriggered(), "거래소 알림 · 도달 뒤 시세 없음 → 900은 알림 없이 도달 표시만",   // 시세 없음 결과
            std::format("{} · {} · {}", isFirst, isSecond, missing.IsTriggered()));   // 결과

        Models::MarketAlarm changed{ item, OTHER_TARGET };   // 목표가 변경
        static_cast<void>(changed.Evaluate(CHEAP));          // 아직 비쌈
        changed.ChangeTarget(TARGET, CHEAP);                 // 지금 시세로 다시 판정
        const bool isShown{ changed.IsTriggered() };         // 표시
        reporter.Check(isShown && !changed.Evaluate(CHEAP) && changed.GetTargetPrice() == TARGET, "거래소 알림 · 목표가 바꿀 때 이미 이하면 표시만 (다음 갱신도 알림 없음)");   // 결과

        constexpr double HALF_UP{ 1234.5 };   // 반올림 값
        constexpr double TINY{ 0.4 };         // 0이 되는 값
        const bool isEmpty{ !Models::ToAlarmPrice(0.0) && !Models::ToAlarmPrice(-1.0) && !Models::ToAlarmPrice(std::numeric_limits<double>::quiet_NaN()) && !Models::ToAlarmPrice(TINY) };   // 값 없음
        reporter.Check(isEmpty && Models::ToAlarmPrice(HALF_UP) == std::optional<std::int64_t>{ 1235 }, "거래소 알림 · 정수 골드 (0 · -1 · NaN · 0.4 = 없음, 1234.5 = 1235)");   // 결과
    }

    // 알림장: 자기 탭 · 같은 등급만 판정, 바뀔 때만 저장, 저장이 실패하면 되돌림
    void CheckMarketAlarmBook(Reporter& reporter)   // 알림장 검사
    {
        const Models::MarketAlarmItem relic{ MakeItem(AlarmTab::TAB_ENGRAVING, "시험 품목", "유물") };    // 대상
        const Models::MarketAlarmItem gem{ MakeItem(AlarmTab::TAB_ARK_GEM, "시험 품목", "유물") };        // 탭만 다름
        const Models::MarketAlarmItem legend{ MakeItem(AlarmTab::TAB_ENGRAVING, "시험 품목", "전설") };   // 등급만 다름
        FakeAlarmRepository repository;   // 가짜 저장소
        for (const Models::MarketAlarmItem& item : { relic, gem, legend }) repository.m_alarms.emplace_back(item, TARGET);   // 세 알림
        MarketAlarmBook book{ AlarmTab::TAB_ENGRAVING, repository };   // 유각 알림장
        const std::array<MarketAlarmQuote, 2> quotes{ MarketAlarmQuote{ relic, CHEAP }, MarketAlarmQuote{ gem, CHEAP } };   // 두 품목 시세

        const RefreshResult first{ book.Apply(quotes) };   // 처음 판정
        reporter.Check(first.m_reachedAlarms.size() == 1 && !first.m_saveError && repository.m_alarms[0].IsTriggered() && !repository.m_alarms[1].IsTriggered() && !repository.m_alarms[2].IsTriggered()   // 탭 · 등급 구분
            && repository.m_saveCount == 1 && book.GetAlarms().size() == 2, "거래소 알림장 · 이름이 같아도 탭 · 등급이 맞는 알림만 도달",   // 저장 · 목록 수
            std::format("도달 {} · 저장 {} · 이 탭 {}", first.m_reachedAlarms.size(), repository.m_saveCount, book.GetAlarms().size()));   // 결과
        const RefreshResult same{ book.Apply(quotes) };   // 같은 시세
        const int afterSame{ repository.m_saveCount };    // 저장 수
        const RefreshResult empty{ book.Apply({}) };      // 빈 목록 (도달 해제)
        const int afterEmpty{ repository.m_saveCount };   // 저장 수
        static_cast<void>(book.Apply({}));                // 그대로
        reporter.Check(same.m_reachedAlarms.empty() && afterSame == 1 && empty.m_reachedAlarms.empty() && afterEmpty == 2 && repository.m_saveCount == 2,   // 저장 횟수
            "거래소 알림장 · 빈 목록은 도달 0건, 상태가 그대로면 저장 안 함", std::format("{} · {} · {}", afterSame, afterEmpty, repository.m_saveCount));   // 결과

        static_cast<void>(book.Apply(quotes));                  // 도달 상태 만들기
        const std::vector<AlarmSnapshot> before{ Snapshot(repository.m_alarms) };   // 원래 목록
        repository.m_isFailing = true;                          // 저장 실패
        const auto isRestored{ [&repository, &before](const auto& action) {   // 예외 + 원래대로
            try { action(); }                                                   // 시도
            catch (const std::runtime_error&) { return Snapshot(repository.m_alarms) == before; }   // 되돌림 확인
            return false; } };   // 예외가 없으면 실패
        const Models::MarketAlarmItem added{ MakeItem(AlarmTab::TAB_ENGRAVING, "새 품목", "유물") };   // 새 품목
        const bool isAddRestored{ isRestored([&] { book.SetAlarm(added, TARGET, CHEAP); }) };           // 추가
        const bool isChangeRestored{ isRestored([&] { book.SetAlarm(relic, OTHER_TARGET, CHEAP); }) };  // 변경
        const bool isRemoveRestored{ isRestored([&] { book.RemoveAlarm(gem); }) };                      // 가운데 삭제
        reporter.Check(isAddRestored && isChangeRestored && isRemoveRestored, "거래소 알림장 · 저장 실패면 추가 · 변경 · 삭제가 예외 + 목록 · 순서 원래대로",   // 되돌림 결과
            std::format("{} · {} · {}", isAddRestored, isChangeRestored, isRemoveRestored));   // 결과

        for (Models::MarketAlarm& alarm : repository.m_alarms) alarm.ChangeTarget(TARGET, std::nullopt);   // 대기 상태로
        const RefreshResult failed{ book.Apply(quotes) };   // 저장 실패 중 도달
        reporter.Check(failed.m_saveError.has_value() && failed.m_reachedAlarms.size() == 1, "거래소 알림장 · 저장이 실패해도 도달 알림과 오류 문구를 함께 돌려줌");   // 결과
    }

    // 저장: 왕복 · 버리는 항목 · 상한 · 깨진 구조 (임시 폴더만)
    void CheckMarketAlarmStore(Reporter& reporter)   // 저장 검사
    {
        using Repository = Services::JSONMarketAlarmRepository;   // 저장소
        const std::vector<Models::MarketAlarm> read{ Repository::ReadAlarms(Services::ParseJSONText(R"({"Alarms":[null,{"Tab":"Nope","ItemName":"가","TargetPrice":5},{"Tab":"Engraving","ItemName":"","TargetPrice":5},{"Tab":"Engraving","ItemName":"나","TargetPrice":0},{"Tab":"ArkGem","ItemName":"다","GradeName":"영웅","TargetPrice":200000000},{"Tab":"ArkGem","ItemName":"다","GradeName":"영웅","TargetPrice":7}]})")) };   // 이상한 값 섞기
        constexpr std::int64_t MAX_TARGET{ 100'000'000 };   // 목표가 상한
        reporter.Check(read.size() == 1 && read[0].GetItem().m_tab == AlarmTab::TAB_ARK_GEM && read[0].GetTargetPrice() == MAX_TARGET,   // 버림 · 상한
            "거래소 알림 저장 · 모르는 탭 · 빈 이름 · 0 · 중복은 버리고 2억은 1억", std::format("{}건 · {}", read.size(), read.empty() ? 0 : read[0].GetTargetPrice()));   // 결과

        int thrown{};   // 구조 오류 수
        constexpr std::array<std::string_view, 3> BROKEN{ "[]", R"({"Alarms":{}})", R"({"Alarms":[{"Tab":"Engraving","ItemName":"가","TargetPrice":"1"}]})" };   // 어긋난 구조
        for (const std::string_view text : BROKEN)   // 하나씩
        {
            try { static_cast<void>(Repository::ReadAlarms(Services::ParseJSONText(text))); }   // 읽기
            catch (const std::exception&) { ++thrown; }                                          // 예외
        }
        reporter.Check(thrown == static_cast<int>(BROKEN.size()), "거래소 알림 저장 · 구조가 어긋나면 예외", std::format("{}/{}", thrown, BROKEN.size()));   // 결과

        try   // 파일 검사
        {
            const AlarmTempFolder folder;                        // 임시 폴더
            const std::string path{ ToStorePath(folder.GetFile()) };   // 전체 경로
            std::vector<AlarmSnapshot> saved;                       // 저장한 내용
            {
                Repository repository{ path };                   // 파일 없음
                const bool isNew{ repository.GetAlarms().empty() && !repository.TakeLoadWarning() && !std::filesystem::exists(folder.GetFile()) };   // 새로 안 만듦
                reporter.Check(isNew, "거래소 알림 저장 · 파일이 없으면 빈 목록 (만들지 않음)");   // 결과
                repository.GetAlarms().emplace_back(MakeItem(AlarmTab::TAB_ENGRAVING, "시험 각인서", "유물"), TARGET).SetTriggered(true);   // 유각
                repository.GetAlarms().emplace_back(MakeItem(AlarmTab::TAB_ARK_GEM, "시험 젬", "영웅"), CHEAP);          // 젬
                repository.GetAlarms().emplace_back(MakeItem(AlarmTab::TAB_REFINE_BOOK, "시험 책", "전설"), MAX_TARGET);   // 강화책
                saved = Snapshot(repository.GetAlarms());   // 비교용
                repository.Save();                          // 저장
                repository.Save();                          // 두 번째 저장 → 백업 생성
            }
            {
                Repository reloaded{ path };   // 다시 읽기
                reporter.Check(Snapshot(reloaded.GetAlarms()) == saved && !reloaded.TakeLoadWarning(), "거래소 알림 저장 · 저장 후 다시 읽으면 같음", std::format("{}건", reloaded.GetAlarms().size()));   // 결과
            }
            std::ofstream{ folder.GetFile(), std::ios::binary | std::ios::trunc } << "{";   // 본 파일 깨기
            Repository recovered{ path };   // 백업으로
            const bool isWarned{ recovered.TakeLoadWarning().has_value() };   // 안내
            reporter.Check(Snapshot(recovered.GetAlarms()) == saved && isWarned && !recovered.TakeLoadWarning(), "거래소 알림 저장 · 깨진 파일은 백업으로 복구하고 안내는 한 번",   // 복구 결과
                std::format("{}건 · 안내 {}", recovered.GetAlarms().size(), isWarned));   // 결과
        }
        catch (const std::exception& error) { reporter.Check(false, "거래소 알림 저장 파일", error.what()); }   // 예외
    }

    // 알림 카드 배치: 세 탭 × 알림 0 · 1 · 8 · 20개 × 폭 3가지
    void CheckAlarmCardLayout(Reporter& reporter)   // 배치 검사
    {
        struct TabCase { AlarmTab m_tab; std::size_t m_cardCount; std::wstring m_choice; std::wstring m_rowName; std::string_view m_label; };   // 탭 하나
        const std::array<TabCase, 3> cases{ {   // 세 탭
            { AlarmTab::TAB_ENGRAVING, 5, L"유물 저주받은 인형 각인서", L"저주받은 인형", "유각" },           // 유각
            { AlarmTab::TAB_ARK_GEM, 7, L"혼돈의 젬 : 왜곡", L"혼돈의 젬 : 왜곡", "젬" },                   // 젬
            { AlarmTab::TAB_REFINE_BOOK, 4, L"위대한 불씨 (귀속)", L"위대한 불씨 (귀속)", "강화책" } } };   // 강화책
        constexpr std::array<std::size_t, 4> COUNTS{ 0, 1, 8, 20 };            // 알림 수
        constexpr std::array<float, 3> WIDTHS{ 916.0f, 1100.0f, 1440.0f };     // 본문 폭
        constexpr float LEFT{ 188.0f };            // 본문 왼쪽
        constexpr float TOP{ 140.0f };             // 본문 위
        constexpr float TALL_HEIGHT{ 6000.0f };    // 모든 카드가 보이는 높이
        constexpr std::int64_t LONG_PRICE{ 99'999'999 };   // 가장 긴 금액
        try   // 렌더러를 못 만들면 실패
        {
            Views::OverlayWindow window;   // 숨은 창
            Views::DX11Renderer renderer{ window.GetNativeHandle(), window.GetDPI(), Views::SurfaceMode::SURFACE_TRANSPARENT };   // 실제 글꼴
            FakeClipboardPlatform platform{ L"" };   // 가짜 운영체제
            for (const TabCase& testCase : cases)   // 탭마다
            {
                std::string problem;   // 처음 문제
                for (const std::size_t count : COUNTS)   // 알림 수마다
                {
                    for (const float width : WIDTHS)   // 폭마다
                    {
                        AlarmProbeRenderer probe{ renderer };   // 기록 (화면보다 먼저)
                        const std::unique_ptr<Views::MarketFinderViewBase> view{ MakeAlarmView(testCase.m_tab, platform) };   // 화면
                        Views::MarketAlarmCard* card{ view->GetAlarmCard() };   // 알림 카드
                        if (card == nullptr) { problem = "알림 카드 없음"; break; }   // 카드 없음
                        view->ShowMarketAlarms(MakeAlarmRows(count, testCase.m_rowName));   // 목록
                        card->SetChoices({ testCase.m_choice }, std::size_t{ 0 });                          // 품목
                        card->SetTargetPrice(LONG_PRICE);                                    // 목표가
                        view->Render(probe, Core::RectF{ LEFT, TOP, LEFT + width, TOP + TALL_HEIGHT });   // 그리기
                        const std::string found{ FindLayoutProblem(probe, renderer, card->GetBounds(), testCase.m_cardCount) };   // 확인
                        if (problem.empty() && !found.empty()) problem = std::format("알림 {} · 폭 {:.0f} · {}", count, width, found);   // 처음 것
                    }
                }
                reporter.Check(problem.empty(), std::format("{} 배치 · 알림 0/1/8/20 × 폭 916/1100/1440 · 카드 {}장 안 겹침 · 알림 카드 글자 안 잘림", testCase.m_label, testCase.m_cardCount), problem);   // 결과
            }
        }
        catch (const std::exception& error) { reporter.Check(false, "알림 카드 배치", error.what()); }   // 예외
    }

    // 숫자만 있는 글자 읽기
    void CheckCappedDigits(Reporter& reporter)   // 숫자 읽기 검사
    {
        namespace Common = Views::ViewCommon;   // 짧게 쓰기
        constexpr int MAX_VALUE{ 120 };         // 최댓값
        reporter.Check(!Common::ParseCappedDigits(L"", MAX_VALUE) && !Common::ParseCappedDigits(L"1a", MAX_VALUE) && !Common::ParseCappedDigits(L" 1", MAX_VALUE)   // 없음 · 0
            && Common::ParseCappedDigits(L"0", MAX_VALUE) == 0 && Common::ParseCappedDigits(L"999", MAX_VALUE) == MAX_VALUE   // 최댓값
            && Common::ParseCappedDigits(L"99999999999999999999", MAX_VALUE) == MAX_VALUE, "화면 도우미 · 숫자 읽기 (빈칸 · \"1a\" = 없음, 큰 값은 최댓값)");   // 결과
    }
}
