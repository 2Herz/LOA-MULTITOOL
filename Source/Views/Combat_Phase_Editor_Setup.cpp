module LostArkMultiTool.Views.CombatPhaseEditor;  // 2부 목록형 카드 편집기 모듈 구현 파일

// 2부 목록형 카드 편집기 중 각인 · 아크 그리드 카드: 행 만들기 · 선택지 반영

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.CombatPhaseModel;  // 2부 상대 모델 가져오기
import LostArkMultiTool.Models.CombatExtraState;  // 코어 등급 · 젬 효과 이름 가져오기
import LostArkMultiTool.Models.CombatPhaseData;  // 2부 수치 데이터 가져오기
import LostArkMultiTool.Views.CombatSimulatorView;  // 카드 행 형식 가져오기

namespace LostArkMultiTool::Views  // 화면 네임스페이스 시작
{
    using namespace CombatPhaseEditorParts;   // 두 구현 파일이 함께 쓰는 모듈 내부 상수 · 함수 (.ixx에 선언)

    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        namespace Data = Models::CombatPhaseData;  // 2부 수치 데이터 네임스페이스 별칭

        // ===== 각인 · 아크 그리드 카드 =====
        constexpr std::wstring_view ENGRAVING_HEADER{ L"각인" };                   // 각인 묶음 제목
        constexpr std::wstring_view ENGRAVING_SUMMARY_FORMAT{ L"각인서 합 {} · 슬롯 합 {}" };   // 각인 묶음 합계
        constexpr std::wstring_view ENGRAVING_FORMAT{ L"각인서 {}단계 · 슬롯 {}레벨" };   // 각인 값 · 선택지 "각인서 4단계 · 슬롯 7레벨"
        constexpr std::wstring_view ENGRAVING_EXCLUDED_TARGET{ L"계산 제외 (유물 각인서만 계산)" };   // 유물이 아닌 각인 목표 칸
        constexpr std::wstring_view CORE_HEADER{ L"아크 그리드 코어" };             // 코어 묶음 제목
        constexpr std::wstring_view CORE_SUMMARY_FORMAT{ L"고대 {}개 · 17P 초과 {}P" };   // 코어 묶음 합계 (계산에 들어가는 코어만)
        constexpr std::wstring_view CORE_FORMAT{ L"{} {}P" };                      // 코어 값 · 선택지 "고대 20P"
        constexpr std::wstring_view ARK_GEM_HEADER{ L"젬 효과" };                  // 젬 묶음 제목
        constexpr std::wstring_view ARK_GEM_SUMMARY{ L"레벨 합" };                 // 젬 묶음 제목 행 현재 · 목표 칸
        constexpr std::wstring_view NO_SETUP_LABEL{ L"각인 · 아크 그리드 정보 없음" };   // 정보가 하나도 없을 때 안내 행 이름
        constexpr std::wstring_view NO_SETUP_CURRENT{ L"조회한 무기고에 값이 없어요" };   // 안내 행 현재 칸
        constexpr std::array<std::wstring_view, 4> CORE_GRADE_NAMES{ L"영웅", L"전설", L"유물", L"고대" };   // 코어 등급 이름 (ArkCoreGrade 순서)
        constexpr std::array<Models::ArkCoreGrade, 2> CORE_CHOICE_GRADES{ Models::ArkCoreGrade::CORE_ANCIENT, Models::ArkCoreGrade::CORE_RELIC };   // 코어 선택지 등급 (높은 등급부터)

        // ===== 선택지 종류 =====

        // 각인 선택지 하나
        struct EngravingChoice  // 각인 선택지 구조체
        {
            int m_bookLevel{};      // 각인서 단계
            int m_slotLevel{};      // 슬롯 레벨
            std::wstring m_text;    // 선택지 글자
        };

        // 코어 선택지 하나
        struct CoreChoice  // 코어 선택지 구조체
        {
            Models::ArkCoreGrade m_grade{};   // 등급
            int m_points{};                   // 포인트
            std::wstring m_text;              // 선택지 글자
        };

        // 각인 · 아크 그리드 카드의 행 종류
        enum class SetupRowKind  // 행 종류 열거형
        {
            ROW_ENGRAVING,   // 각인
            ROW_CORE,        // 코어
            ROW_GEM          // 젬 효과
        };

        // 각인 · 아크 그리드 카드 행이 가리키는 대상
        struct SetupRow  // 행 대상 구조체
        {
            SetupRowKind m_kind{};                // 행 종류
            std::optional<std::size_t> m_index;   // 각인 · 코어 번호 또는 젬 효과 번호 (제목 행이면 nullopt)
        };

        // 각인 · 아크 그리드 카드 행 배치 (정보가 있는 묶음만, 묶음마다 제목 행 + 항목 행)
        [[nodiscard]] std::vector<SetupRow> MapSetupRows(const Core::PhaseCombatState& state)  // 행 배치 만들기
        {
            std::vector<SetupRow> rows;  // 행 배치
            if (!state.m_engravings.empty()) rows.push_back(SetupRow{ SetupRowKind::ROW_ENGRAVING, std::nullopt });  // 각인 제목 행
            for (std::size_t index{}; index < state.m_engravings.size(); ++index) rows.push_back(SetupRow{ SetupRowKind::ROW_ENGRAVING, index });  // 각인 행
            if (!state.m_arkCores.empty()) rows.push_back(SetupRow{ SetupRowKind::ROW_CORE, std::nullopt });  // 코어 제목 행
            for (std::size_t index{}; index < state.m_arkCores.size(); ++index) rows.push_back(SetupRow{ SetupRowKind::ROW_CORE, index });  // 코어 행
            if (!Core::HasArkGems(state)) return rows;  // 젬 정보가 없으면 젬 묶음을 만들지 않음
            rows.push_back(SetupRow{ SetupRowKind::ROW_GEM, std::nullopt });  // 젬 제목 행
            for (const std::size_t effect : Core::GetRoleArkGems(state.m_isSupporter)) rows.push_back(SetupRow{ SetupRowKind::ROW_GEM, effect });  // 역할에 맞는 젬 효과 행
            return rows;  // 행 배치 반환
        }

        // 두 상태의 각인 · 코어 수가 같은지 (목표는 현재를 복사해 만들므로 늘 같음)
        [[nodiscard]] bool HasSameSetupShape(const Core::PhaseCombatState& current, const Core::PhaseCombatState& target) noexcept  // 모양 비교
        {
            return current.m_engravings.size() == target.m_engravings.size() && current.m_arkCores.size() == target.m_arkCores.size();  // 개수 비교
        }

        // 각인 값 글자 "각인서 4단계 · 슬롯 7레벨"
        [[nodiscard]] std::wstring FormatEngraving(int bookLevel, int slotLevel)  // 각인 글자 만들기
        {
            return std::format(ENGRAVING_FORMAT, bookLevel, slotLevel);  // 각인서 단계 · 슬롯 레벨
        }

        // 코어 값 글자 "고대 20P"
        [[nodiscard]] std::wstring FormatCore(Models::ArkCoreGrade grade, int points)  // 코어 글자 만들기
        {
            const std::size_t gradeIndex{ std::min(static_cast<std::size_t>(grade), CORE_GRADE_NAMES.size() - 1) };  // 등급 이름 번호 (범위 안으로)
            return std::format(CORE_FORMAT, CORE_GRADE_NAMES[gradeIndex], points);  // 등급 · 포인트
        }

        // 각인 묶음 합계 글자 (계산에 들어가는 각인만)
        [[nodiscard]] std::wstring FormatEngravingSummary(const Core::PhaseCombatState& state)  // 각인 합계 글자 만들기
        {
            int bookSum{};  // 각인서 단계 합
            int slotSum{};  // 슬롯 레벨 합
            for (const Core::PhaseEngraving& engraving : state.m_engravings)  // 각인마다
            {
                if (!Core::IsEngravingCounted(engraving)) continue;  // 계산 제외 각인은 건너뜀
                bookSum += engraving.m_bookLevel;  // 각인서 단계 더함
                slotSum += engraving.m_slotLevel;  // 슬롯 레벨 더함
            }
            return std::format(ENGRAVING_SUMMARY_FORMAT, bookSum, slotSum);  // 합계 글자
        }

        // 코어 묶음 합계 글자
        [[nodiscard]] std::wstring FormatCoreSummary(const Core::PhaseCombatState& state)  // 코어 합계 글자 만들기
        {
            int ancientCount{};  // 고대 코어 수
            int extraPoints{};   // 17P를 넘은 포인트 합
            for (const Core::PhaseArkCore& core : state.m_arkCores)  // 코어마다
            {
                if (core.m_grade == Models::ArkCoreGrade::CORE_ANCIENT) ++ancientCount;  // 고대 코어를 셈
                extraPoints += std::clamp(core.m_points, Data::MIN_ARK_CORE_POINT, Data::MAX_ARK_CORE_POINT) - Data::MIN_ARK_CORE_POINT;  // 넘은 포인트 더함 (17P 미만은 0)
            }
            return std::format(CORE_SUMMARY_FORMAT, ancientCount, extraPoints);  // 합계 글자
        }

        // 각인 선택지 목록 (각인서 · 슬롯 모두 높은 값부터, 한 번만 만듦)
        [[nodiscard]] const std::vector<EngravingChoice>& GetEngravingChoices()  // 각인 선택지 조회
        {
            static const std::vector<EngravingChoice> choices{ []  // 처음 부를 때 한 번만 만듦 (스레드 안전한 정적 초기화)
            {
                std::vector<EngravingChoice> built;  // 만든 선택지
                for (int book{ Data::MAX_ENGRAVING_BOOK_LEVEL }; book >= Data::MIN_ENGRAVING_LEVEL; --book)  // 각인서 단계마다
                {
                    for (int slot{ Data::MAX_ENGRAVING_SLOT_LEVEL }; slot >= Data::MIN_ENGRAVING_LEVEL; --slot) built.push_back(EngravingChoice{ book, slot, FormatEngraving(book, slot) });  // 슬롯 레벨마다
                }
                return built;  // 선택지 반환
            }() };  // 람다를 바로 불러 값을 정함
            return choices;  // 선택지 목록 반환
        }

        // 코어 선택지 만들기 (고대부터, 높은 포인트부터)
        [[nodiscard]] std::vector<CoreChoice> BuildCoreChoices(std::span<const int> points)  // 포인트 목록 → 선택지
        {
            std::vector<CoreChoice> built;  // 만든 선택지
            for (const Models::ArkCoreGrade grade : CORE_CHOICE_GRADES)  // 등급마다
            {
                for (const int point : points) built.push_back(CoreChoice{ grade, point, FormatCore(grade, point) });  // 포인트마다
            }
            return built;  // 선택지 반환
        }

        // 코어 선택지 (한 번만 만듦, 효과가 바뀌는 포인트만)
        [[nodiscard]] const std::vector<CoreChoice>& GetCoreChoices()  // 코어 선택지 조회
        {
            static constexpr std::array<int, 6> CORE_POINTS{ 20, 19, 18, 17, 14, 10 };  // 효과가 바뀌는 포인트
            static const std::vector<CoreChoice> choices{ BuildCoreChoices(CORE_POINTS) };  // 선택지
            return choices;  // 선택지 목록 반환
        }

        // 젬 효과 칸에 넣은 숫자 → 레벨 합 (최고 레벨로 맞춤, 비었거나 숫자가 아니면 nullopt)
        [[nodiscard]] std::optional<int> ParseGemLevel(std::wstring_view text) noexcept  // 젬 레벨 글자 해석
        {
            constexpr int DECIMAL_BASE{ 10 };  // 십진수 자리 올림
            if (text.empty()) return std::nullopt;  // 비어 있으면 값 없음
            int level{};  // 읽은 레벨
            for (const wchar_t character : text)  // 글자마다
            {
                if (character < L'0' || character > L'9') return std::nullopt;  // 숫자가 아니면 값 없음
                level = std::min(level * DECIMAL_BASE + static_cast<int>(character - L'0'), Data::MAX_ARK_GEM_LEVEL);  // 최고 레벨을 넘으면 최고 레벨로 (긴 숫자도 넘치지 않음)
            }
            return level;  // 레벨 반환
        }

        // 선택 행 채우기 (되돌리기 + 선택지, 목표 글자와 같은 선택지를 표시)
        template <typename Choice>  // 각인 · 코어 선택지 공용
        void FillChoices(CombatListRow& row, const std::vector<Choice>& choices)  // 선택 행 채우기
        {
            row.m_kind = CombatRowKind::ROW_CHOICE;  // 선택 상자로 고름
            row.m_choices.emplace_back(RESTORE_CHOICE);  // 되돌리기 먼저
            for (const Choice& choice : choices) row.m_choices.push_back(choice.m_text);  // 선택지 글자
            const auto found{ std::ranges::find(choices, row.m_target, &Choice::m_text) };  // 목표와 같은 선택지
            if (found != choices.end()) row.m_selectedChoice = FIRST_CHOICE_INDEX + static_cast<std::size_t>(std::distance(choices.begin(), found));  // 되돌리기 칸 다음부터
        }
    }

    std::vector<CombatListRow> CombatPhaseEditor::BuildSetupRows(const Core::PhaseCombatState& current, const Core::PhaseCombatState& target) const  // 각인 · 아크 그리드 카드 행
    {
        std::vector<CombatListRow> rows;  // 화면 행
        if (!HasSameSetupShape(current, target)) return rows;  // 모양이 다르면 빈 목록 (있을 수 없는 상태)

        const std::vector<SetupRow> refs{ MapSetupRows(current) };  // 행 배치
        if (refs.empty())  // 정보가 하나도 없으면
        {
            rows.push_back(MakeInfoRow(std::wstring{ NO_SETUP_LABEL }, std::wstring{ NO_SETUP_CURRENT }, std::wstring{ EMPTY_TEXT }, false));  // 안내 행 하나
            return rows;  // 안내만 반환
        }

        for (const SetupRow& ref : refs)  // 행 배치마다
        {
            if (!ref.m_index.has_value())  // 제목 행
            {
                if (ref.m_kind == SetupRowKind::ROW_ENGRAVING) rows.push_back(MakeHeaderRow(std::wstring{ ENGRAVING_HEADER }, FormatEngravingSummary(current), FormatEngravingSummary(target)));  // 각인 합계
                else if (ref.m_kind == SetupRowKind::ROW_CORE) rows.push_back(MakeHeaderRow(std::wstring{ CORE_HEADER }, FormatCoreSummary(current), FormatCoreSummary(target)));  // 코어 합계
                else rows.push_back(MakeHeaderRow(std::wstring{ ARK_GEM_HEADER }, std::wstring{ ARK_GEM_SUMMARY }, std::wstring{ ARK_GEM_SUMMARY }));  // 젬 제목
                continue;  // 다음 행
            }

            const std::size_t index{ *ref.m_index };  // 각인 · 코어 · 젬 효과 번호
            CombatListRow& row{ rows.emplace_back() };  // 항목 행 추가
            row.m_kind = CombatRowKind::ROW_INFO;  // 계산 제외면 그대로 읽기 전용
            if (ref.m_kind == SetupRowKind::ROW_ENGRAVING)  // 각인
            {
                const Core::PhaseEngraving& now{ current.m_engravings[index] };   // 현재 각인
                const Core::PhaseEngraving& goal{ target.m_engravings[index] };   // 목표 각인
                const bool isCounted{ Core::IsEngravingCounted(now) };  // 계산에 넣는 각인인지
                row.m_label = ToWide(now.m_name);  // 각인 이름
                row.m_current = FormatEngraving(now.m_bookLevel, now.m_slotLevel);  // 현재 단계 · 레벨
                row.m_target = isCounted ? FormatEngraving(goal.m_bookLevel, goal.m_slotLevel) : std::wstring{ ENGRAVING_EXCLUDED_TARGET };  // 목표 단계 · 레벨 (제외면 이유)
                if (isCounted) FillChoices(row, GetEngravingChoices());  // 고칠 수 있는 각인이면 선택지
                row.m_hasChange = goal != now;  // 바뀐 각인 강조
            }
            else if (ref.m_kind == SetupRowKind::ROW_CORE)  // 코어
            {
                const Core::PhaseArkCore& now{ current.m_arkCores[index] };   // 현재 코어
                const Core::PhaseArkCore& goal{ target.m_arkCores[index] };   // 목표 코어
                row.m_label = ToWide(now.m_name);  // 코어 이름
                row.m_current = FormatCore(now.m_grade, now.m_points);  // 현재 등급 · 포인트
                row.m_target = FormatCore(goal.m_grade, goal.m_points);  // 목표 등급 · 포인트
                FillChoices(row, GetCoreChoices());  // 코어 선택지
                row.m_hasChange = goal != now;  // 바뀐 코어 강조
            }
            else  // 젬 효과
            {
                row.m_kind = CombatRowKind::ROW_NUMBER;  // 목표 칸에 숫자 입력
                row.m_label = ToWide(Models::ARK_GEM_EFFECT_NAMES[index]);  // 효과 이름
                row.m_current = std::to_wstring(current.m_arkGemLevels[index]);  // 현재 레벨 합
                row.m_target = std::to_wstring(target.m_arkGemLevels[index]);  // 목표 레벨 합
                row.m_hasChange = target.m_arkGemLevels[index] != current.m_arkGemLevels[index];  // 바뀐 효과 강조
            }
        }
        return rows;  // 화면 행 반환
    }

    bool CombatPhaseEditor::ApplySetup(std::size_t row, const std::wstring& text, const Core::PhaseCombatState& current, Core::PhaseCombatState& target) const  // 각인 · 아크 그리드 입력 반영
    {
        if (!HasSameSetupShape(current, target)) return false;  // 모양이 다르면 반영하지 않음
        const std::vector<SetupRow> refs{ MapSetupRows(current) };  // 행 배치 (BuildSetupRows와 같음)
        if (row >= refs.size() || !refs[row].m_index.has_value()) return false;  // 범위 밖 · 제목 행 · 안내 행이면 무시

        const std::size_t index{ *refs[row].m_index };  // 각인 · 코어 · 젬 효과 번호
        if (refs[row].m_kind == SetupRowKind::ROW_GEM)  // 젬 효과
        {
            return Core::ApplyArkGemLevel(target, index, ParseGemLevel(text).value_or(current.m_arkGemLevels[index]));  // 넣은 레벨 합 (못 읽으면 현재 값으로 되돌림)
        }
        if (refs[row].m_kind == SetupRowKind::ROW_ENGRAVING)  // 각인
        {
            const Core::PhaseEngraving& now{ current.m_engravings[index] };  // 현재 각인
            if (text == RESTORE_CHOICE) return Core::ApplyEngraving(target.m_engravings[index], now.m_bookLevel, now.m_slotLevel);  // 되돌리기
            const std::vector<EngravingChoice>& choices{ GetEngravingChoices() };  // 선택지 목록
            const auto found{ std::ranges::find(choices, text, &EngravingChoice::m_text) };  // 고른 글자와 같은 선택지
            return found != choices.end() && Core::ApplyEngraving(target.m_engravings[index], found->m_bookLevel, found->m_slotLevel);  // 모르는 글자 · 계산 제외 각인이면 거짓
        }

        const Core::PhaseArkCore& now{ current.m_arkCores[index] };  // 현재 코어
        if (text == RESTORE_CHOICE) { Core::ApplyArkCore(target.m_arkCores[index], now.m_grade, now.m_points); return true; }  // 되돌리기
        const std::vector<CoreChoice>& choices{ GetCoreChoices() };  // 선택지 목록
        const auto found{ std::ranges::find(choices, text, &CoreChoice::m_text) };  // 고른 글자와 같은 선택지
        if (found == choices.end()) return false;  // 모르는 글자면 거짓
        Core::ApplyArkCore(target.m_arkCores[index], found->m_grade, found->m_points);  // 고른 등급 · 포인트로
        return true;  // 바꿈
    }
}
