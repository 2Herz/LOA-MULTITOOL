module LostArkMultiTool.Views.CombatSimulatorDisplay;  // 전투력 시뮬레이터 표시 모듈 구현 파일

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Services.CombatEfficiency;  // 골드당 전투력 순위 계산 가져오기
import LostArkMultiTool.Core.CombatPhaseModel;  // 2부 전투력 상대 모델 가져오기
import LostArkMultiTool.Core.LocalTime;  // 현지 시간 모듈 가져오기
import LostArkMultiTool.Core.NumberFormat;  // 숫자 서식 모듈 가져오기
import LostArkMultiTool.Core.TextEncoding;  // 글자 인코딩 모듈 가져오기
import LostArkMultiTool.Models.CharacterArmory;  // 캐릭터 무기고 모델 가져오기
import LostArkMultiTool.Models.CombatExtraState;  // 역할(딜러 · 서포터) 가져오기
import LostArkMultiTool.Models.RefineData;  // 재련 슬롯 종류 가져오기 (선택 재료 이름)
import LostArkMultiTool.Models.RefinePlan;  // 재련 슬롯 형식 가져오기
import LostArkMultiTool.Models.CombatPhaseData;  // 2부 수치 데이터 가져오기 (위상 · 보석 범위)
import LostArkMultiTool.Views.CombatSimulatorTargets;  // 목표 저장 · 복원 가져오기
import LostArkMultiTool.Views.CombatSimulatorView;  // 전투력 시뮬레이터 화면 가져오기

namespace LostArkMultiTool::Views  // 화면 네임스페이스 시작
{
    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        namespace Data = Models::CombatPhaseData;  // 2부 수치 데이터 네임스페이스 별칭

        // ===== 장비 표 =====
        constexpr std::array<std::wstring_view, REFINE_ROW_COUNT> REFINE_PART_NAMES{ L"무기", L"투구", L"견갑", L"상의", L"하의", L"장갑", L"완갑", L"허리띠" };   // 장비가 없을 때 부위 이름
        constexpr std::size_t VAMBRACE_ROW{ 6 };   // 완갑 행 번호
        constexpr std::size_t BELT_ROW{ 7 };       // 허리띠 행 번호
        static_assert(Models::GEAR_PART_COUNT == VAMBRACE_ROW && VAMBRACE_ROW + 1 == BELT_ROW && BELT_ROW + 1 == REFINE_ROW_COUNT, "장비 표 위 8행 = GearPart 6부위 + 완갑 + 허리띠");  // 행 번호 규칙 검사 (컴파일 시간)

        // ===== 입력 범위 =====
        constexpr std::size_t FIRST_GEM_LEVEL_INDEX{ 1 };   // 선택지 1번 = MIN_GEM_LEVEL
        constexpr int MIN_GEM_LEVEL{ Data::MIN_GEM_LEVEL };   // 보석 목표 최저 레벨 (광휘 1)
        constexpr int MAX_GEM_LEVEL{ Data::MAX_GEM_LEVEL };   // 보석 목표 최고 레벨 (성휘 12)

        // ===== 숫자 표시 =====
        constexpr int POWER_DECIMALS{ 2 };  // 전투력 표시 소수 자릿수
        constexpr int LEVEL_DECIMALS{ 2 };  // 아이템 레벨 표시 소수 자릿수
        constexpr double PERCENT_SCALE{ 100.0 };     // 비율 → 퍼센트
        constexpr double NO_CHANGE_FACTOR{ 1.0 };  // 변화 없음 배율
        constexpr double CHANGE_EPSILON{ 1e-9 };     // 이보다 작은 차이는 변화 없음
        constexpr double FACTOR_DISPLAY_EPSILON{ 5e-5 };   // 배율 내역에서 ×1.0000으로 보이는 요소는 숨김

        // ===== 문구 =====
        constexpr std::wstring_view EMPTY_TEXT{ L"-" };  // 빈 칸 표시 글자
        constexpr std::wstring_view ENHANCEMENT_FORMAT{ L"+{}" };  // 슬롯 재련 표시 서식
        constexpr std::wstring_view POLISH_STAGE_FORMAT{ L"{}단계" };  // 연마 단계 표시 서식
        constexpr std::wstring_view POLISH_CHANGE_FORMAT{ L"{} → {}" };  // 목표 연마 단계가 바뀐 칸 서식 "3 → 5"
        constexpr std::wstring_view GRADE_CHOICE_FORMAT{ L"{} ({})" };  // 목표 등급 선택지 서식 "유물 (1775)"
        constexpr std::wstring_view GRADE_CURRENT_SUFFIX{ L" · 현재" };  // 현재 등급 선택지 뒤 표시
        constexpr std::wstring_view GRADE_CHANGE_FORMAT{ L"{} → {}" };  // 목표 등급이 바뀐 아이템 칸 서식 "이름 → 고대 +3%"
        constexpr std::wstring_view GRADE_HINT_FORMAT{ L"{} {} → {} · 재련 · 위상 · 마력 주입 · 연마 줄은 그대로 옮긴다고 봐요. 등급이 올라 새로 생기는 연마 줄은 넣지 않아요." };  // 고른 행 안내 서식
        constexpr std::wstring_view GRADE_LOCKED_TEXT{ L"이 부위는 목표 등급을 고를 수 없어요. (빈 부위 · 기본 효과를 못 읽은 장비)" };  // 잠긴 행 안내
        constexpr std::wstring_view ESTHER_HINT_FORMAT{ L"{} {} → {} · 엘라 효과(+{:.0f}%)와 그 무기의 기본 무기 공격력으로 계산했어요. 재련 · 연마 단계와 연마 줄은 그대로 옮긴다고 봐요." };  // 목표가 에스더일 때 고른 행 안내 서식
        constexpr std::wstring_view GEM_KEEP_TEXT{ L"현재 유지" };  // 보석 현재 유지 선택지 글자
        constexpr std::wstring_view GEM_INDIVIDUAL_TEXT{ L"개별 설정" };   // 보석 표에서 하나씩 바꾼 상태
        constexpr std::wstring_view GEM_SLOT_FORMAT{ L"{}" };  // 보석 칸 번호 서식
        constexpr std::wstring_view GEM_LEVEL_FORMAT{ L"{}레벨" };  // 보석 레벨 서식
        constexpr std::wstring_view GEM_SUMMARY_FORMAT{ L"보석 {}개" };  // 보석 요약 서식
        constexpr std::wstring_view GEM_COUNT_FORMAT{ L" · {}레벨 {}개" };  // 레벨별 보석 개수 서식
        constexpr std::wstring_view GEM_DAMAGE_SLOT_TEXT{ L"피해" };  // 피해 칸 보석 표시
        constexpr std::wstring_view GEM_HASTE_SLOT_TEXT{ L"가속" };   // 가속 칸 보석 표시
        constexpr std::wstring_view NO_GEM_TEXT{ L"장착한 보석이 없어요." };  // 보석 없음 안내 글자
        constexpr std::wstring_view GEM_NOT_LOADED_TEXT{ L"보석: 조회 후 표시돼요." };  // 조회 전 보석 안내 글자
        constexpr std::wstring_view PROWESS_FORMAT{ L"기량 (계산 제외)   현재" };  // 기량 안내 글자 (1부 무기 품질 칸 자리, 옆 칸에 현재 값만 표시 · 입력 잠금)
        constexpr std::wstring_view PROWESS_NOT_LOADED_TEXT{ L"기량 (계산 제외)   조회 후 표시" };   // 조회 전 기량 안내 (가장 좁은 창의 칸 너비 184에 들어가게 짧게)
        constexpr std::wstring_view STATUS_FORMAT{ L"{} · {} · 아이템 레벨 {} · 실제 전투력 {}" };  // 상태 줄 서식
        constexpr std::wstring_view NO_POWER_TEXT{ L"정보 없음" };  // 전투력 정보 없음 글자
        constexpr std::wstring_view NOT_SEARCHED_TEXT{ L"캐릭터 이름을 넣고 [조회]를 누르면 무기고를 불러와요." };  // 조회 전 안내 글자
        constexpr std::wstring_view SEARCH_ERROR_FORMAT{ L"조회하지 못했어요: {}" };  // 조회 실패 서식
        constexpr std::wstring_view PREDICTED_FACTOR_FORMAT{ L"×{:.4f}" };  // 예상 배율 서식
        constexpr std::wstring_view CHANGE_FORMAT{ L"{}{}" };  // 증감 서식 (부호 · 값)
        constexpr std::wstring_view CHANGE_RATE_FORMAT{ L"{}{:.2f}%" };  // 증감 비율 서식 (부호 · 비율)
        constexpr std::wstring_view HERO_SUB_FORMAT{ L"지금 {} → {}" };  // 히어로 설명 "지금 6,393.21 → +1.15%"
        constexpr std::wstring_view HERO_NOT_SEARCHED_VALUE{ L"아직 조회 전" };  // 조회 전 히어로 값
        constexpr std::wstring_view HERO_NOT_SEARCHED_SUB{ L"이름을 넣고 [조회]를 눌러 주세요" };  // 조회 전 히어로 설명 (다음에 할 일)
        constexpr std::wstring_view NO_POWER_CHANGE_SUB{ L"전투력 정보 없음" };  // 전투력 정보가 없을 때 KPI 증감 설명
        constexpr std::wstring_view PREDICTED_FACTOR_LABEL{ L"예상 배율 (추정)" };  // 전투력 정보가 없을 때 예상 값 이름표
        constexpr std::wstring_view NO_POWER_CHANGE_TEXT{ L"실제 전투력 정보가 없어서 배율만 보여 줘요." };  // 전투력 정보 없음 증감 안내
        constexpr std::wstring_view ESTIMATE_PREFIX{ L"추정 · 실제 전투력 기준 상대 계산   배율  " };  // 배율 내역 머리글 (추정 표시 + 기준)
        constexpr std::wstring_view FACTOR_ITEM_FORMAT{ L"{} ×{:.4f}" };  // 배율 항목 서식
        constexpr std::wstring_view FACTOR_SEPARATOR{ L" · " };  // 배율 항목 구분 글자
        constexpr std::wstring_view PLUS_TEXT{ L"+" };  // 양수 부호 글자
        constexpr std::wstring_view NO_SIGN_TEXT{ L"" };  // 부호 없음 글자
        constexpr std::wstring_view NO_FACTOR_CHANGE_TEXT{ L"변화 없음" };  // 배율 변화 없음 글자
        constexpr std::array<std::wstring_view, Core::PHASE_FACTOR_COUNT> FACTOR_NAMES{ L"공격력", L"공격 증폭력", L"스킬", L"보석 피해", L"보석 가속", L"각인", L"아크 그리드", L"연마 특수", L"엘라" };   // 배율 요소 화면 이름 (PhaseFactorKind 순서)
        constexpr std::wstring_view SUPPORTER_NOTE{ L"서포터는 스킬 위력 · 피해 지원 · 보석 레벨 합 · 연마 가호와 성흔으로 계산해요." };   // 서포터 안내 (딜러와 식이 다른 요소)
        constexpr std::wstring_view NO_ATTACK_BASIS_NOTE{ L"장비 주스탯 · 무기 공격력을 읽지 못해 공격력 요소는 계산에서 뺐어요." };   // 공격력 요소를 못 잰 안내
        constexpr std::wstring_view UNKNOWN_ERROR_TEXT{ L"(알 수 없는 오류)" };  // 알 수 없는 오류 글자

        // ===== 골드당 전투력 순위 카드 =====
        constexpr std::wstring_view GEM_ITEM_FORMAT{ L"{} 보석 {} → {}{}{}" };   // 한 줄 이름 "피해 보석 8 → 9 ×4 귀속"
        constexpr std::wstring_view GEM_ITEM_SHORT_FORMAT{ L"{} 보석{}\n{} → {}{}" };   // 두 줄 이름 "피해 보석 ×4 / 8 → 9 귀속"
        constexpr std::wstring_view GEM_ITEM_COUNT_FORMAT{ L" ×{}" };   // 같은 보석이 둘 이상일 때 개수
        constexpr std::wstring_view GEM_BOUND_SUFFIX{ L" 귀속" };       // 귀속 보석 표시
        constexpr std::wstring_view GEM_KPI_FORMAT{ L"{} 보석 {} → {}" };          // 히어로 띠 이름 "피해 보석 8 → 9"
        constexpr std::wstring_view PHASE_KPI_FORMAT{ L"{} 위상 → {}" };           // 히어로 띠 이름 "귀걸이 1 위상 → 8"
        constexpr std::wstring_view REROLL_KPI_FORMAT{ L"{} 다시 뽑기" };          // 히어로 띠 이름 "반지 1 다시 뽑기"
        constexpr std::wstring_view PHASE_ITEM_FORMAT{ L"{} 위상 {} → {}" };        // 한 줄 이름 "목걸이 위상 7 → 8"
        constexpr std::wstring_view PHASE_ITEM_SHORT_FORMAT{ L"{} 위상\n{} → {}" };  // 두 줄 이름
        constexpr std::wstring_view REROLL_ITEM_FORMAT{ L"{} 옵션 다시 뽑기 (평균)" };      // 한 줄 이름 "반지 1 옵션 다시 뽑기 (평균)"
        constexpr std::wstring_view REROLL_ITEM_SHORT_FORMAT{ L"{} 옵션\n다시 뽑기 평균" };  // 두 줄 이름
        constexpr std::wstring_view REFINE_ITEM_FORMAT{ L"{} 재련 {} → {}{}{}" };          // 한 줄 이름 "방어구 재련 20 → 21 ×6 바늘" (189, 가장 긴 옵션 이름 195보다 짧음)
        constexpr std::wstring_view REFINE_ITEM_SHORT_FORMAT{ L"{} 재련{}\n{} → {}{}" };  // 두 줄 이름 "방어구 재련 ×6 / 20 → 21 바늘"
        constexpr std::wstring_view REFINE_KPI_FORMAT{ L"{} 재련 {} → {}" };               // 히어로 띠 이름 "무기 재련 20 → 21"
        constexpr std::wstring_view ARMOR_GROUP_TEXT{ L"방어구" };       // 묶은 방어구 이름
        constexpr std::wstring_view EMBER_SUFFIX{ L" 불씨" };            // 위대한 불씨를 넣는 쪽이 쌈 (무기 · 완갑)
        constexpr std::wstring_view NEEDLE_SUFFIX{ L" 바늘" };           // 위대한 바늘을 넣는 쪽이 쌈 (방어구)
        constexpr std::wstring_view GAIN_FORMAT{ L"+{}%" };             // 오르는 전투력 서식
        constexpr int GAIN_DECIMALS{ 2 };                               // 오르는 전투력 소수 자릿수
        constexpr double MIN_SHOWN_GAIN{ 0.005 };                       // 이보다 작으면 "+0.00%"로 보이는 경계
        constexpr std::wstring_view TINY_GAIN_TEXT{ L"<0.01%" };        // 아주 작은 오름 글자
        constexpr std::wstring_view PROFIT_TEXT{ L"이득" };             // 골드 차이가 0 이하
        constexpr std::wstring_view NO_PRICE_TEXT{ L"시세 없음" };      // 시세를 모르는 항목
        constexpr std::wstring_view EFFICIENCY_NOTE{ L"추정치 · 현재 시세 기준 · 수수료 제외 · 재련 · 위상 · 옵션은 평균값 · 보유 재료 미반영" };   // 안내 첫 줄
        constexpr std::wstring_view PRICE_TIME_FORMAT{ L" · 시세 {}" };                                // 시세 시각 (순위에 쓴 보석 시세 중 가장 오래된 것)
        constexpr std::wstring_view PRICE_BUSY_NOTE{ L" · 시세 조회 중" };                             // 보석 시세를 받는 중
        constexpr std::wstring_view PRICE_ERROR_FORMAT{ L"\n보석 시세를 못 받았어요: {}" };            // 안내 둘째 줄: 보석 시세 오류
        constexpr std::wstring_view NO_PRICE_NOTE_FORMAT{ L"\n{} 시세 없음 · [시세 갱신]을 눌러 주세요" };   // 안내 둘째 줄: 재료 시세 없음
        constexpr std::wstring_view CORE_NAME{ L"마력핵" };                        // 시세가 없는 재료: 마력핵
        constexpr std::wstring_view REFINE_NAME{ L"재련 재료" };                   // 시세가 없는 재료: 재련 재료
        constexpr std::wstring_view CORE_REFINE_NAME{ L"마력핵 · 재련 재료" };     // 시세가 없는 재료: 둘 다
        constexpr std::wstring_view EFFICIENCY_NOT_SEARCHED_TITLE{ L"아직 순위가 없어요" };            // 빈 상태 제목 (조회 전)
        constexpr std::wstring_view EFFICIENCY_NOT_SEARCHED_HINT{ L"캐릭터를 조회하면 무엇부터 올릴지 보여 줘요." };   // 빈 상태 안내 (조회 전)
        constexpr std::wstring_view EFFICIENCY_EMPTY_TITLE{ L"올릴 항목이 없어요" };                   // 빈 상태 제목 (항목 없음)
        constexpr std::wstring_view EFFICIENCY_EMPTY_HINT{ L"보석 · 마력 주입 · 재련 정보가 없거나 모두 최고 단계예요." };   // 빈 상태 안내 (항목 없음)
        constexpr int NO_DECIMALS{ 0 };                   // 정수 표시
        constexpr int SHORT_DECIMALS{ 1 };                // 짧은 글자 소수 자릿수
        // 골드 짧은 글자 단위 (큰 단위부터, 공용 NumberFormat::FormatCompact에 넘김)
        constexpr std::array<Core::NumberFormat::CompactUnit, 3> GOLD_UNITS{ { { 1e12, L"조", SHORT_DECIMALS }, { 1e8, L"억", SHORT_DECIMALS }, { 1e4, L"만", SHORT_DECIMALS } } };   // 조 · 억 · 만
        constexpr double UNIT_ROUND_LIMIT{ 0.99995 };     // 반올림하면 윗단위가 되는 경계 (9,999.6만 → 1.0억)
        constexpr double DECIMAL_LIMIT{ 100.0 };          // 단위 값이 이보다 작으면 소수 한 자리 (28.3만 · 118만)
        constexpr Core::NumberFormat::CompactRule SHORT_GOLD_RULE{ .m_units = GOLD_UNITS, .m_unitThreshold = UNIT_ROUND_LIMIT, .m_wholeLimit = DECIMAL_LIMIT, .m_isSignSeparate = true };   // 반올림 경계 · 100 이상은 정수 · 음수도 줄임

        [[nodiscard]] std::size_t ToGemIndex(int level) noexcept  // 보석 레벨 → 선택지 번호
        {
            return FIRST_GEM_LEVEL_INDEX + static_cast<std::size_t>(level - MIN_GEM_LEVEL);  // 첫 레벨 번호에 레벨 차이를 더함
        }

        // 부호를 붙인 글자 앞부분 (양수 = "+", 그 밖 = 없음 → 음수는 숫자에 '-'가 붙어 있음)
        [[nodiscard]] std::wstring_view GetSignText(double value) noexcept  // 값의 부호 글자
        {
            return value > CHANGE_EPSILON ? PLUS_TEXT : NO_SIGN_TEXT;  // 양수이면 "+", 아니면 빈 글자
        }

        // 연마 단계 글자 (0이면 "-")
        [[nodiscard]] std::wstring FormatPolishStage(int stage)
        {
            return stage > 0 ? std::format(POLISH_STAGE_FORMAT, stage) : std::wstring{ EMPTY_TEXT };  // "2단계" 또는 "-"
        }

        // 장비 표 행의 목표 등급 선택지 · 안내 채우기 (잠긴 부위면 선택지 없이 안내만)
        void FillGradeChoices(CombatGearRow& row, const Core::PhasePolishPart& now, const Core::PhasePolishPart& goal)  // 목표 등급 채우기
        {
            if (!Core::IsGearGradeEditable(now) || !goal.m_grade.has_value()) return;  // 모르는 등급이면 잠금 안내 그대로
            row.m_gradeChoices.reserve(Data::GEAR_GRADE_OPTIONS.size());  // 개수만큼 메모리 미리 확보
            for (std::size_t index{}; index < Data::GEAR_GRADE_OPTIONS.size(); ++index)  // 등급마다
            {
                if (!Data::IsGearGradeAllowed(now.m_type, index)) continue;  // 무기가 아닌 부위의 에스더는 뺌 (맨 뒤 칸이라 앞 번호는 그대로)
                const Data::GearGradeOption& option{ Data::GEAR_GRADE_OPTIONS[index] };  // 이번 등급
                std::wstring text{ option.m_basePercent > 0.0 ? ToCombatText(option.m_name) : std::format(GRADE_CHOICE_FORMAT, ToCombatText(option.m_name), option.m_itemLevel) };  // "고대 +3%" 또는 "유물 (1775)"
                if (index == *now.m_grade) text += GRADE_CURRENT_SUFFIX;  // 현재 등급 표시 (고르면 되돌아감)
                row.m_gradeChoices.push_back(std::move(text));  // 선택지 추가
            }
            row.m_selectedGrade = goal.m_grade;  // 목표 등급 칸 번호
            const std::wstring goalName{ ToCombatText(Data::GEAR_GRADE_OPTIONS[*goal.m_grade].m_name) };  // 목표 등급 이름
            const std::wstring nowName{ ToCombatText(Data::GEAR_GRADE_OPTIONS[*now.m_grade].m_name) };  // 현재 등급 이름
            const std::size_t elaStage{ Data::GEAR_GRADE_OPTIONS[*goal.m_grade].m_elaStage };  // 목표 무기의 엘라 단계 (에스더가 아니면 0)
            const double elaPercent{ (Data::ELA_FACTORS[elaStage] - NO_CHANGE_FACTOR) * PERCENT_SCALE };  // 엘라 효과 %
            const bool isEstherGoal{ elaStage > 0 && now.m_grade != goal.m_grade };  // 에스더로 바꾸는 목표인지
            row.m_gradeHint = isEstherGoal ? std::format(ESTHER_HINT_FORMAT, row.m_partName, nowName, goalName, elaPercent)  // "무기 고대 → 에스더 · 엘라 …"
                : std::format(GRADE_HINT_FORMAT, row.m_partName, nowName, goalName);  // "견갑 유물 → 고대 · …"
            row.m_hasGradeChange = goal.m_grade != now.m_grade;  // 등급이 바뀌면 아이템 칸 강조
            if (row.m_hasGradeChange) row.m_itemName = std::format(GRADE_CHANGE_FORMAT, row.m_itemName, goalName);  // 이름 뒤에 목표 등급
        }

        // 장비 표 행의 연마 칸 채우기 (바꿀 수 있는 부위면 입력 칸, 잠긴 부위면 현재 단계만)
        void FillPolishCell(CombatGearRow& row, const Models::CharacterArmory& armory, const Core::PhaseCombatState& current, const Core::PhaseCombatState& target, std::size_t rowIndex)  // 연마 칸 채우기
        {
            const std::optional<std::size_t> index{ FindPolishIndex(armory, current, rowIndex) };  // 이 행의 연마 부위 번호
            if (!index.has_value() || *index >= target.m_polishParts.size()) return;  // 부위를 못 찾으면 빈 칸 그대로

            const Core::PhasePolishPart& now{ current.m_polishParts[*index] };  // 현재 부위
            const Core::PhasePolishPart& goal{ target.m_polishParts[*index] };  // 목표 부위
            FillGradeChoices(row, now, goal);  // 목표 등급 선택지 · 아이템 칸 글자
            row.m_targetAdvanced = FormatPolishStage(now.m_stage);  // 잠긴 부위의 글자 (현재 단계)
            row.m_isTargetAdvancedEditable = Core::IsPolishStageEditable(now);  // 기본 효과를 못 읽은 부위는 잠금
            if (!row.m_isTargetAdvancedEditable) return;  // 잠긴 부위면 여기까지

            row.m_hasAdvancedChange = goal.m_stage != now.m_stage;  // 단계가 바뀌면 연마 칸만 강조
            row.m_targetAdvanced = row.m_hasAdvancedChange ? std::format(POLISH_CHANGE_FORMAT, now.m_stage, goal.m_stage) : std::format(POLISH_STAGE_FORMAT, now.m_stage);  // "3 → 5" 또는 "3단계"
            row.m_targetAdvancedEdit = std::to_wstring(goal.m_stage);  // 편집을 시작하면 목표 숫자만
        }

        // 골드 짧게 "8,250" · "28.3만" · "118만" · "1.2억" · "3.4조" (음수는 앞에 '-')
        [[nodiscard]] std::wstring FormatShortGold(double gold)
        {
            return Core::NumberFormat::FormatCompact(gold, SHORT_GOLD_RULE, NO_DECIMALS);  // 공용 함수에 이 카드의 규칙만 넘김 (1만 미만은 그대로)
        }

        // 순위 항목 → 화면 행 (순위 글자는 부르는 쪽이 채움)
        [[nodiscard]] CombatEfficiencyRow MakeEfficiencyRow(const Services::EfficiencyItem& item)
        {
            CombatEfficiencyRow row;  // 새 행
            const std::wstring slotName{ ToCombatText(item.m_slotName) };  // 부위 이름 (보석이면 빈 글자)
            switch (item.m_kind)  // 항목 종류별 이름
            {
                case Services::EfficiencyKind::EFFICIENCY_GEM:  // 보석
                {
                    const std::wstring_view slot{ item.m_gemSlot == Core::PhaseGemSlot::GEM_DAMAGE ? GEM_DAMAGE_SLOT_TEXT : GEM_HASTE_SLOT_TEXT };  // 피해 · 가속
                    const std::wstring count{ item.m_count > 1 ? std::format(GEM_ITEM_COUNT_FORMAT, item.m_count) : std::wstring{} };  // " ×4" (하나면 없음)
                    const std::wstring_view bound{ item.m_isBound ? GEM_BOUND_SUFFIX : NO_SIGN_TEXT };  // " 귀속"
                    row.m_name = std::format(GEM_ITEM_FORMAT, slot, item.m_from, item.m_to, count, bound);  // 한 줄 이름
                    row.m_shortName = std::format(GEM_ITEM_SHORT_FORMAT, slot, count, item.m_from, item.m_to, bound);  // 두 줄 이름
                    row.m_kpiName = std::format(GEM_KPI_FORMAT, slot, item.m_from, item.m_to);  // 히어로 띠 이름
                    break;  // 이름 끝
                }
                case Services::EfficiencyKind::EFFICIENCY_PHASE:  // 위상
                    row.m_name = std::format(PHASE_ITEM_FORMAT, slotName, item.m_from, item.m_to);  // 한 줄 이름
                    row.m_shortName = std::format(PHASE_ITEM_SHORT_FORMAT, slotName, item.m_from, item.m_to);  // 두 줄 이름
                    row.m_kpiName = std::format(PHASE_KPI_FORMAT, slotName, item.m_to);  // 히어로 띠 이름
                    break;  // 이름 끝
                case Services::EfficiencyKind::EFFICIENCY_REROLL:  // 옵션 다시 뽑기
                    row.m_name = std::format(REROLL_ITEM_FORMAT, slotName);  // 한 줄 이름
                    row.m_shortName = std::format(REROLL_ITEM_SHORT_FORMAT, slotName);  // 두 줄 이름
                    row.m_kpiName = std::format(REROLL_KPI_FORMAT, slotName);  // 히어로 띠 이름
                    break;  // 이름 끝
                case Services::EfficiencyKind::EFFICIENCY_REFINE:  // 재련 한 단계
                {
                    const bool isArmor{ Models::GetSlotKind(item.m_refineSlot) == Models::RefineData::EquipmentKind::KIND_ARMOR };  // 방어구인지 (선택 재료 이름이 다름)
                    const std::wstring name{ item.m_count > 1 ? std::wstring{ ARMOR_GROUP_TEXT } : slotName };  // 묶었으면 "방어구"
                    const std::wstring count{ item.m_count > 1 ? std::format(GEM_ITEM_COUNT_FORMAT, item.m_count) : std::wstring{} };  // " ×6" (하나면 없음)
                    const std::wstring_view support{ !item.m_isSupportUsed ? NO_SIGN_TEXT : isArmor ? NEEDLE_SUFFIX : EMBER_SUFFIX };  // " 불씨" · " 바늘" (넣는 쪽이 쌀 때만)
                    row.m_name = std::format(REFINE_ITEM_FORMAT, name, item.m_from, item.m_to, count, support);  // 한 줄 이름
                    row.m_shortName = std::format(REFINE_ITEM_SHORT_FORMAT, name, count, item.m_from, item.m_to, support);  // 두 줄 이름
                    row.m_kpiName = std::format(REFINE_KPI_FORMAT, name, item.m_from, item.m_to);  // 히어로 띠 이름
                    break;  // 이름 끝
                }
            }

            row.m_gain = item.m_gainPercent < MIN_SHOWN_GAIN ? std::wstring{ TINY_GAIN_TEXT }  // 아주 작으면 "<0.01%"
                : std::format(GAIN_FORMAT, Core::NumberFormat::FormatNumber(item.m_gainPercent, GAIN_DECIMALS));  // "+0.46%"
            row.m_gold = item.m_gold.has_value() ? FormatShortGold(*item.m_gold) : std::wstring{ EMPTY_TEXT };  // 골드 (모르면 "-")
            row.m_isProfit = item.m_priceState == Services::EfficiencyPriceState::PRICE_PROFIT;  // 이득
            row.m_isPriceMissing = item.m_priceState == Services::EfficiencyPriceState::PRICE_UNKNOWN;  // 시세 없음
            if (item.m_goldPerPercent.has_value()) row.m_goldPerPercent = FormatShortGold(*item.m_goldPerPercent);  // 1%당 골드
            else row.m_goldPerPercent = std::wstring{ row.m_isProfit ? PROFIT_TEXT : NO_PRICE_TEXT };  // "이득" · "시세 없음"
            return row;  // 행 반환
        }
    }

    // 예외 메시지(UTF-8) → 화면 문구 (변환할 수 없으면 기본 문구)
    std::wstring ToCombatText(std::string_view message)  // UTF-8 메시지를 화면 글자로 변환
    {
        try  // 변환 시도
        {
            return Core::TextEncoding::UTF8ToWide(message);  // 화면 글자로 변환해 반환
        }
        catch (const std::exception&)  // 변환 실패 시
        {
            return std::wstring{ UNKNOWN_ERROR_TEXT };  // 알 수 없는 오류 글자 반환
        }
    }

    // 선택지 번호 ↔ 보석 레벨 (1번 = 1레벨 ... 12번 = 12레벨)
    int ToGemLevel(std::size_t index) noexcept  // 선택지 번호 → 보석 레벨
    {
        return MIN_GEM_LEVEL + static_cast<int>(index - FIRST_GEM_LEVEL_INDEX);  // 최소 레벨에 번호 차이를 더함
    }

    // 개별 설정 선택지 번호 (현재 유지 + 1 ~ 12레벨 다음)
    std::size_t GetGemIndividualIndex() noexcept  // "개별 설정" 선택지 번호
    {
        return ToGemIndex(MAX_GEM_LEVEL) + 1;  // 최대 레벨 선택지 바로 다음
    }

    // 슬롯 재련 부위 8개의 무기고 장비 (장비 표 위쪽 8행 순서)
    std::array<const std::optional<Models::GearItem>*, REFINE_ROW_COUNT> GetRefineItems(const Models::CharacterArmory& armory)
    {
        std::array<const std::optional<Models::GearItem>*, REFINE_ROW_COUNT> items{};  // 행별 장비 포인터
        for (std::size_t index{}; index < Models::GEAR_PART_COUNT; ++index) items[index] = &armory.m_gears[index];  // 무기 · 투구 · 견갑 · 상의 · 하의 · 장갑 (GearPart 순서)
        items[VAMBRACE_ROW] = &armory.m_vambraceItem;  // 완갑
        items[BELT_ROW] = &armory.m_beltItem;          // 허리띠
        return items;  // 장비 포인터 반환
    }

    // 장비 표 행 → 연마 부위 번호: 위 8행은 Type이 서로 달라 Type으로, 아래 행은 귀걸이 · 반지가 2개씩이라 슬롯 순서로 맞춤
    std::optional<std::size_t> FindPolishIndex(const Models::CharacterArmory& armory, const Core::PhaseCombatState& state, std::size_t row)  // 연마 부위 번호 찾기
    {
        if (row < REFINE_ROW_COUNT)  // 재련 부위 행이면
        {
            const std::optional<Models::GearItem>& item{ *GetRefineItems(armory)[row] };  // 이 행의 장비
            if (!item.has_value()) return std::nullopt;  // 안 낀 부위면 값 없음
            const auto found{ std::ranges::find(state.m_polishParts, item->m_type, &Core::PhasePolishPart::m_type) };  // Type이 같은 부위 검색
            if (found == state.m_polishParts.end()) return std::nullopt;  // 없으면 값 없음
            return static_cast<std::size_t>(std::distance(state.m_polishParts.begin(), found));  // 부위 번호 반환
        }

        const std::size_t slotIndex{ row - REFINE_ROW_COUNT };  // 마력 주입 슬롯 번호
        if (slotIndex >= state.m_slots.size() || state.m_polishParts.size() < state.m_slots.size()) return std::nullopt;  // 범위 밖이면 값 없음
        const std::size_t index{ state.m_polishParts.size() - state.m_slots.size() + slotIndex };  // 연마 부위 목록의 끝쪽이 슬롯과 같은 순서 (장신구 5 · 팔찌 · 인장 · 성물)
        if (state.m_polishParts[index].m_type != state.m_slots[slotIndex].m_type) return std::nullopt;  // 부위가 어긋나면 값 없음 (엉뚱한 부위를 고치지 않게)
        return index;  // 부위 번호 반환
    }

    // 보석 목표 선택지: 현재 유지 + 1 ~ 12레벨 + 개별 설정 (보석 표에서 하나씩 바꾸면 이 항목이 표시됨)
    std::vector<std::wstring> MakeGemTargetItems()
    {
        std::vector<std::wstring> gemItems;  // 보석 전체 목표 선택지 목록
        gemItems.emplace_back(GEM_KEEP_TEXT);  // "현재 유지" 선택지
        for (int level{ MIN_GEM_LEVEL }; level <= MAX_GEM_LEVEL; ++level) gemItems.push_back(std::format(GEM_LEVEL_FORMAT, level));  // 최소 ~ 최대 레벨 선택지 추가
        gemItems.emplace_back(GEM_INDIVIDUAL_TEXT);  // "개별 설정" 선택지
        return gemItems;  // 선택지 반환
    }

    // 기량 칸 이름표 (계산 제외라 현재 값만 보여 줌)
    std::wstring_view GetProwessLabel(bool isSearched) noexcept
    {
        return isSearched ? PROWESS_FORMAT : PROWESS_NOT_LOADED_TEXT;  // "기량 (계산 제외)   현재" 또는 조회 안내
    }

    // 상태 줄: 조회 오류 · 조회 전 · 캐릭터 요약
    std::wstring BuildStatusText(const Models::CharacterArmory* armory, const std::optional<std::wstring>& error)
    {
        if (error.has_value()) return std::format(SEARCH_ERROR_FORMAT, *error);  // 조회 오류
        if (armory == nullptr) return std::wstring{ NOT_SEARCHED_TEXT };  // 조회 전이면 안내 글자

        const std::wstring power{ armory->m_combatPower.has_value()  // 실제 전투력 글자 (없으면 정보 없음)
            ? Core::NumberFormat::FormatNumber(*armory->m_combatPower, POWER_DECIMALS) : std::wstring{ NO_POWER_TEXT } };   // 있으면 숫자, 없으면 안내
        return std::format(STATUS_FORMAT, ToCombatText(armory->m_characterName), ToCombatText(armory->m_className),  // 캐릭터 · 직업 · 아이템 레벨 · 실제 전투력
            Core::NumberFormat::FormatNumber(armory->m_itemAvgLevel, LEVEL_DECIMALS), power);   // 아이템 레벨 · 전투력
    }

    // 장비 표: 위 8행 = 슬롯 재련 부위(현재 · 목표 재련 · 목표 연마), 아래 = 마력 주입 슬롯(현재 · 목표 위상 · 목표 연마)
    std::vector<CombatGearRow> BuildGearRows(const Models::CharacterArmory* armory, const Core::PhaseCombatState& current, const Core::PhaseCombatState& target)
    {
        std::vector<CombatGearRow> rows;  // 장비 표 행 목록
        rows.reserve(REFINE_ROW_COUNT + current.m_slots.size());  // 행 개수만큼 메모리 미리 확보

        // 슬롯 재련 부위 8행 (조회 전 · 안 낀 부위는 "-")
        std::array<const std::optional<Models::GearItem>*, REFINE_ROW_COUNT> refineItems{};  // 행별 장비 (조회 전이면 모두 빈 포인터)
        if (armory != nullptr) refineItems = GetRefineItems(*armory);  // 조회했으면 무기고 장비
        for (std::size_t index{}; index < REFINE_ROW_COUNT; ++index)  // 부위마다
        {
            CombatGearRow& row{ rows.emplace_back() };  // 새 행 추가
            row.m_partName = std::wstring{ REFINE_PART_NAMES[index] };  // 부위 이름 (장비가 없을 때)
            row.m_itemName = row.m_currentEnhancement = row.m_currentAdvanced = row.m_targetEnhancement = row.m_targetAdvanced = std::wstring{ EMPTY_TEXT };  // 기본값은 빈 칸 글자
            if (armory != nullptr) row.m_gradeHint = GRADE_LOCKED_TEXT;  // 등급을 고를 수 없는 부위의 안내 (고를 수 있으면 아래에서 바뀜, 조회 전이면 기본 안내)

            const std::optional<Models::GearItem>* item{ refineItems[index] };  // 이 부위의 장비
            if (item == nullptr || !item->has_value()) continue;  // 장비가 없으면 다음 부위로

            row.m_partName = ToCombatText((*item)->m_type);  // API Type 그대로 (견갑 · 허리띠 …)
            row.m_itemName = ToCombatText((*item)->m_name);  // 아이템 이름 글자
            row.m_gradeName = (*item)->m_grade;  // 등급 이름 (글자색용)
            row.m_currentEnhancement = std::format(ENHANCEMENT_FORMAT, (*item)->m_enhancement);  // 현재 슬롯 재련 단계
            FillPolishCell(row, *armory, current, target, index);  // 연마 칸 (현재 → 목표 단계)

            const std::optional<std::size_t> refineIndex{ FindRefineIndex(current, (*item)->m_type) };  // 재련 부위 번호
            if (!refineIndex.has_value() || *refineIndex >= target.m_refineParts.size()) continue;  // 모르는 부위면 목표 칸은 잠금 그대로
            const Core::PhaseRefinePart& goal{ target.m_refineParts[*refineIndex] };  // 목표 부위
            row.m_targetEnhancement = std::to_wstring(goal.m_stage);  // 목표 재련 단계 (편집 칸이라 숫자만)
            row.m_isTargetEditable = true;  // 목표 재련 입력 가능
            row.m_hasChange = goal.m_stage != current.m_refineParts[*refineIndex].m_stage;  // 단계가 바뀌면 강조
        }

        // 마력 주입 슬롯 행 (목표 위상 · 목표 연마 입력)
        for (std::size_t index{}; index < current.m_slots.size() && index < target.m_slots.size(); ++index)  // 슬롯마다
        {
            const Core::PhaseSlot& now{ current.m_slots[index] };   // 현재 슬롯
            const Core::PhaseSlot& goal{ target.m_slots[index] };   // 목표 슬롯
            const bool hasPhase{ now.m_phase >= Data::MIN_PHASE };    // 위상 정보가 있는지

            CombatGearRow& row{ rows.emplace_back() };  // 새 행 추가
            row.m_gradeHint = GRADE_LOCKED_TEXT;  // 등급을 고를 수 없는 부위의 안내 (고를 수 있으면 아래에서 바뀜)
            row.m_partName = ToCombatText(now.m_type);  // 부위 이름
            row.m_itemName = ToCombatText(now.m_itemName);  // 아이템 이름
            row.m_gradeName = now.m_gradeName;  // 등급 이름 (글자색용)
            row.m_currentEnhancement = std::wstring{ EMPTY_TEXT };  // 슬롯 재련 없음
            row.m_currentAdvanced = hasPhase ? std::to_wstring(now.m_phase) : std::wstring{ EMPTY_TEXT };  // 현재 위상
            row.m_targetEnhancement = hasPhase ? std::to_wstring(goal.m_phase) : std::wstring{ EMPTY_TEXT };  // 목표 위상
            row.m_targetAdvanced = FormatPolishStage(now.m_polishStage);  // 연마 단계 (부위를 못 찾을 때)
            if (armory != nullptr) FillPolishCell(row, *armory, current, target, REFINE_ROW_COUNT + index);  // 연마 칸 (현재 → 목표 단계)
            row.m_isTargetEditable = hasPhase;  // 위상이 있으면 목표 위상 입력 가능
            row.m_hasChange = goal.m_phase != now.m_phase;  // 위상이 바뀌면 강조
        }
        return rows;  // 행 목록 반환
    }

    // 보석 요약: "보석 11개 · 8레벨 11개" (높은 레벨부터)
    std::wstring BuildGemSummary(bool isSearched, const std::vector<int>& gemLevels)
    {
        if (!isSearched) return std::wstring{ GEM_NOT_LOADED_TEXT };  // 조회 전이면 안내 글자
        if (gemLevels.empty()) return std::wstring{ NO_GEM_TEXT };  // 보석이 없으면 안내 글자

        std::map<int, std::size_t, std::greater<>> counts;  // 레벨별 보석 개수 (높은 레벨부터)
        for (const int level : gemLevels) ++counts[level];  // 보석 레벨별 개수 집계

        std::wstring text{ std::format(GEM_SUMMARY_FORMAT, gemLevels.size()) };  // "보석 N개" 요약 글자
        for (const auto& [level, count] : counts) text += std::format(GEM_COUNT_FORMAT, level, count);  // 레벨별 개수 글자 이어 붙임
        return text;  // 요약 글자 반환
    }

    // 보석 표: 장착 순서대로 슬롯 · 칸(피해 / 가속) · 현재 · 목표
    std::vector<CombatGemRow> BuildGemRows(const Core::PhaseCombatState& current, const Core::PhaseCombatState& target)
    {
        std::vector<CombatGemRow> rows;  // 보석 표 행 목록
        const std::size_t count{ std::min(current.m_gemLevels.size(), target.m_gemLevels.size()) };  // 현재와 목표 중 짧은 쪽 개수
        rows.reserve(count);  // 개수만큼 메모리 미리 확보
        for (std::size_t index{}; index < count; ++index)  // 보석마다
        {
            const bool isDamage{ index < current.m_gemSlots.size() && current.m_gemSlots[index] == Core::PhaseGemSlot::GEM_DAMAGE };  // 피해 칸인지
            rows.push_back(CombatGemRow{ std::format(GEM_SLOT_FORMAT, index + 1), std::wstring{ isDamage ? GEM_DAMAGE_SLOT_TEXT : GEM_HASTE_SLOT_TEXT },  // 슬롯 · 칸 · 현재 레벨 · 목표 레벨 · 변경 여부로 행 추가
                std::to_wstring(current.m_gemLevels[index]), std::to_wstring(target.m_gemLevels[index]),   // 현재 · 목표 레벨
                target.m_gemLevels[index] != current.m_gemLevels[index] });   // 목표가 현재와 다른지
        }
        return rows;  // 행 목록 반환
    }

    // 목표가 현재와 같으면 현재 유지, 모두 같은 레벨이면 그 레벨, 그 밖은 개별 설정
    std::size_t GetGemTargetIndex(const Core::PhaseCombatState& current, const Core::PhaseCombatState& target)
    {
        const std::vector<int>& targets{ target.m_gemLevels };  // 목표 보석 레벨 목록
        if (targets.empty() || targets == current.m_gemLevels) return GEM_KEEP_INDEX;  // 목표가 없거나 현재와 같으면 "현재 유지"
        if (IsGemLevelInRange(targets.front()) && std::ranges::all_of(targets, [first = targets.front()](int level) { return level == first; }))  // 모든 목표가 같은 허용 레벨이면
        {
            return ToGemIndex(targets.front());  // 해당 레벨 선택지 번호 반환
        }
        return GetGemIndividualIndex();  // 그 밖에는 "개별 설정"
    }

    // 결과 상자: 실제 · 예상 전투력(추정), 증감, 아이템 레벨, 추정 기준 + 요소별 배율
    CombatResultText BuildResultText(const Models::CharacterArmory* armory, const Core::PhaseCombatResult& result)
    {
        CombatResultText text;  // 결과 글자 모음
        if (armory == nullptr)  // 조회 전이면
        {
            text.m_currentPower = std::wstring{ EMPTY_TEXT };  // 실제 전투력 빈 칸 표시
            text.m_predictedPower = std::wstring{ HERO_NOT_SEARCHED_VALUE };  // 히어로 값 "아직 조회 전"
            text.m_heroSub = std::wstring{ HERO_NOT_SEARCHED_SUB };  // 다음에 할 일
            text.m_change = text.m_itemLevel = std::wstring{ EMPTY_TEXT };  // 증감 · 아이템 레벨 빈 칸 표시
            return text;  // 처리 끝
        }

        text.m_hasResult = true;  // 보여 줄 결과 있음
        const double rate{ (result.m_totalRatio - NO_CHANGE_FACTOR) * PERCENT_SCALE };  // 증감 비율 (%)
        const std::wstring rateText{ std::format(CHANGE_RATE_FORMAT, GetSignText(rate), rate) };  // 증감 비율 글자 "+1.15%"
        if (result.m_actualPower.has_value() && result.m_predictedPower.has_value())  // 실제 전투력이 있으면
        {
            const double delta{ *result.m_predictedPower - *result.m_actualPower };  // 증감
            text.m_currentPower = Core::NumberFormat::FormatNumber(*result.m_actualPower, POWER_DECIMALS);  // 실제 전투력 글자
            text.m_predictedPower = Core::NumberFormat::FormatNumber(*result.m_predictedPower, POWER_DECIMALS);  // 예상 전투력 글자
            text.m_heroSub = std::format(HERO_SUB_FORMAT, text.m_currentPower, rateText);  // 히어로 설명 (지금 → 증감 비율)
            text.m_change = std::format(CHANGE_FORMAT, GetSignText(delta), Core::NumberFormat::FormatNumber(delta, POWER_DECIMALS));  // 증감 글자 (부호 · 값)
            text.m_changeSub = rateText;  // 증감 비율
        }
        else  // 실제 전투력이 없으면
        {
            text.m_currentPower = std::wstring{ NO_POWER_TEXT };  // 실제 전투력 "정보 없음" 글자
            text.m_predictedPower = std::format(PREDICTED_FACTOR_FORMAT, result.m_totalRatio);  // 예상 배율만 표시
            text.m_predictedLabel = std::wstring{ PREDICTED_FACTOR_LABEL };  // 이름표도 "예상 배율 (추정)"으로
            text.m_heroSub = std::wstring{ NO_POWER_CHANGE_TEXT };  // 배율만 보여 준다는 안내
            text.m_change = rateText;  // 값 대신 비율
            text.m_changeSub = std::wstring{ NO_POWER_CHANGE_SUB };  // 전투력 정보가 없다는 안내
        }
        text.m_isUp = result.m_totalRatio > NO_CHANGE_FACTOR + CHANGE_EPSILON;  // 전체 배율이 올랐는지
        text.m_isDown = result.m_totalRatio < NO_CHANGE_FACTOR - CHANGE_EPSILON;  // 전체 배율이 내렸는지
        text.m_itemLevel = Core::NumberFormat::FormatNumber(armory->m_itemAvgLevel, LEVEL_DECIMALS);  // 아이템 레벨 (현재 값, 목표 연마로 오르는 레벨은 표시하지 않음)

        // 배율 내역: "추정 · 실제 전투력 기준 상대 계산  배율  공격력 ×1.0210 · …" (1이 아닌 요소만, 모두 1이면 변화 없음)
        text.m_factors = std::wstring{ ESTIMATE_PREFIX };  // 추정 표시 + 기준
        bool hasFactor{};  // 배율 항목이 하나라도 있는지
        for (std::size_t index{}; index < Core::PHASE_FACTOR_COUNT; ++index)  // 요소마다
        {
            const double ratio{ result.m_ratios[index] };  // 요소 배율
            if (std::abs(ratio - NO_CHANGE_FACTOR) <= FACTOR_DISPLAY_EPSILON) continue;  // 변화가 거의 없는 요소는 건너뜀
            if (hasFactor) text.m_factors += FACTOR_SEPARATOR;  // 이미 항목이 있으면 구분 글자 추가
            text.m_factors += std::format(FACTOR_ITEM_FORMAT, FACTOR_NAMES[index], ratio);  // "이름 ×배율" 항목 추가
            hasFactor = true;  // 항목 있음 표시
        }
        if (!hasFactor) text.m_factors += NO_FACTOR_CHANGE_TEXT;  // 항목이 없으면 "변화 없음" 표시

        // 추가 안내: 서포터 · 공격력 요소를 못 잰 경우
        if (armory->m_extra.m_role == Models::CombatRole::ROLE_SUPPORTER) text.m_note = std::wstring{ SUPPORTER_NOTE };  // 서포터 안내
        else if (!result.m_hasAttackBasis) text.m_note = std::wstring{ NO_ATTACK_BASIS_NOTE };  // 공격력 요소 제외 안내
        return text;  // 결과 글자 반환
    }

    // 순위 항목 → 카드 행 (순서대로 1부터, 시세를 모르는 항목은 "-")
    std::vector<CombatEfficiencyRow> BuildEfficiencyRows(std::span<const Services::EfficiencyItem> items)
    {
        std::vector<CombatEfficiencyRow> rows;  // 화면 행
        rows.reserve(items.size());  // 행 개수만큼 메모리 미리 확보
        for (const Services::EfficiencyItem& item : items)  // 순위대로
        {
            CombatEfficiencyRow row{ MakeEfficiencyRow(item) };  // 항목 → 행
            row.m_rank = row.m_isPriceMissing ? std::wstring{ EMPTY_TEXT } : std::to_wstring(rows.size() + 1);  // 순위 (시세 없음은 늘 맨 아래라 번호가 끊기지 않음)
            rows.push_back(std::move(row));  // 행 추가
        }
        return rows;  // 행 목록 반환
    }

    // 안내 줄: "추정치 · 현재 시세 기준 · 수수료 제외 · 재련 · 위상 · 옵션은 평균값 · 보유 재료 미반영 · 시세 14:20:31" + 둘째 줄에 오류 또는 마력핵 · 재련 재료 시세 안내
    std::wstring BuildEfficiencyNote(const CombatEfficiencyNote& note)
    {
        std::wstring text{ EFFICIENCY_NOTE };  // 기준 안내
        if (!note.m_isSearched) return text;  // 조회 전이면 기준만

        if (note.m_isBusy) text += PRICE_BUSY_NOTE;  // 조회 중 표시
        else if (note.m_oldestPriceAt.has_value()) text += std::format(PRICE_TIME_FORMAT, Core::LocalTime::FormatClock(*note.m_oldestPriceAt));  // 시세 시각
        if (note.m_priceError.has_value()) text += std::format(PRICE_ERROR_FORMAT, *note.m_priceError);  // 오류를 먼저 알림
        else if (note.m_isCoreMissing || note.m_isRefineMissing)  // 재료 시세가 하나라도 없으면
        {
            const std::wstring_view name{ !note.m_isRefineMissing ? CORE_NAME : note.m_isCoreMissing ? CORE_REFINE_NAME : REFINE_NAME };  // 없는 재료 이름
            text += std::format(NO_PRICE_NOTE_FORMAT, name);  // 시세를 받는 방법
        }
        return text;  // 안내 글자 반환
    }

    // 순위 카드가 비었을 때 문구
    CombatEmptyText GetEfficiencyEmptyText(bool isSearched)
    {
        if (!isSearched) return CombatEmptyText{ std::wstring{ EFFICIENCY_NOT_SEARCHED_TITLE }, std::wstring{ EFFICIENCY_NOT_SEARCHED_HINT } };  // 조회 안내
        return CombatEmptyText{ std::wstring{ EFFICIENCY_EMPTY_TITLE }, std::wstring{ EFFICIENCY_EMPTY_HINT } };  // 올릴 항목 없음
    }
}
