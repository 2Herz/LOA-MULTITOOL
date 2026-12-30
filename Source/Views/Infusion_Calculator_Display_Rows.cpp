module LostArkMultiTool.Views.InfusionCalculatorDisplay;  // 마력 주입 계산기 표시 모듈 구현: 위상 · 부위 · 비용 · 수치 표의 행

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.NumberFormat;        // 천 단위 콤마 숫자
import LostArkMultiTool.Core.TextEncoding;        // UTF-8 ↔ 화면 글자
import LostArkMultiTool.Models.CombatPhaseData;   // 옵션 이름 · 수치 · 위상 기본 효과
import LostArkMultiTool.Models.InfusionData;      // 1회 비용 · 패키지 · 묶음 이름
import LostArkMultiTool.Services.InfusionCalculator;       // 계산 결과
import LostArkMultiTool.Views.InfusionCalculatorFormat;    // 숫자 · 옵션 글자
import LostArkMultiTool.Views.InfusionCalculatorView;      // 화면에 넘길 행

namespace LostArkMultiTool::Views  // 화면 네임스페이스 시작
{
    using namespace InfusionCalculatorFormat;   // 글자 형식 함수 · 함께 쓰는 상수

    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        namespace PhaseData = Models::CombatPhaseData;   // 옵션 종류 · 등급 · 수치 (짧게 쓰기)
        namespace Calc = Services::InfusionCalculator;   // 계산 (짧게 쓰기)
        namespace Data = Models::InfusionData;           // 확률 · 비용 표 (짧게 쓰기)
        using Core::NumberFormat::FormatNumber;  // 천 단위 콤마 숫자 (짧게 쓰기)

        // ===== 숫자 표시 =====
        constexpr double PROBABILITY_UNIT{ static_cast<double>(Data::PROBABILITY_SCALE) };   // 만분율 → 확률

        // ===== 문구 =====
        constexpr std::wstring_view COUNT_FORMAT{ L"{}회" };           // 횟수
        constexpr std::wstring_view PRICE_MISSING_TEXT{ L"시세 없음" }; // 마력핵 시세가 아직 없음

        // 위상 표
        constexpr std::wstring_view STEP_FORMAT{ L"{} → {}" };                  // 구간
        constexpr std::wstring_view REMAINING_EXP_FORMAT{ L"{} (남은 {})" };     // 현재 경험치가 있는 첫 구간
        constexpr std::wstring_view TOTAL_ROW_TEXT{ L"합계" };                   // 합계 행
        constexpr std::wstring_view PHASE_DONE_ROW_TEXT{ L"이미 목표 위상" };    // 구간이 없을 때
        constexpr std::wstring_view PHASE_FOOTER_TEXT{ L"평균 = 주입 · 변성의 경험치와 즉시 상승 모두 반영 · 천장 = 즉시 상승이 한 번도 없을 때" };   // 위상 표 아래 안내

        // 비용 표
        constexpr std::wstring_view COST_TOTAL_HEADER_FORMAT{ L"합계 · {}부위" };   // 합계 열 머리글
        constexpr std::wstring_view COST_FOOTER_TEXT{ L"비용 = 둘 다 달성 평균 기준 · 제어기는 골드 환산 안 함 · 월 30개" };   // 비용 표 아래 안내
        constexpr std::wstring_view ROW_INFUSION_HEADER{ L"주입 횟수" };          // 구분: 주입
        constexpr std::wstring_view ROW_PHASE_MEAN{ L"위상 목표 · 평균" };         // 위상 평균
        constexpr std::wstring_view ROW_PHASE_CEILING{ L"위상 목표 · 천장" };      // 위상 천장
        constexpr std::wstring_view ROW_OPTION_MEAN{ L"옵션 목표 · 평균" };        // 옵션 평균
        constexpr std::wstring_view ROW_OPTION_QUANTILE{ L"옵션 · 50% / 90% 지점" };   // 옵션 분위수
        constexpr std::wstring_view ROW_WITHOUT_TRANSMUTE{ L"변성 없이 옵션 평균" };   // 비교: 변성 없이
        constexpr std::wstring_view ROW_PHASE_DURING_OPTION{ L"옵션 시도 중 목표 위상" };   // 옵션 시도 중 위상 도달
        constexpr std::wstring_view ROW_BOTH_MEAN{ L"둘 다 달성 · 평균" };      // E[max]
        constexpr std::wstring_view ROW_COST_HEADER{ L"비용" };                   // 구분: 비용
        constexpr std::wstring_view ROW_GOLD_FORMAT{ L"골드 (1회 {} G)" };         // 골드
        constexpr std::wstring_view ROW_CORE_FORMAT{ L"마력핵 (1회 {}개)" };       // 마력핵
        constexpr std::wstring_view ROW_CORE_GOLD{ L"마력핵 골드 환산" };          // 마력핵 × 시세
        constexpr std::wstring_view ROW_TOTAL_GOLD{ L"총 골드" };                  // 골드 + 마력핵
        constexpr std::wstring_view ROW_CONTROLLER_HEADER{ L"마력 제어기 (거래 불가)" };   // 구분: 제어기
        constexpr std::wstring_view ROW_CONTROLLER_MEAN{ L"제어기 · 평균" };       // 평균 제어기
        constexpr std::wstring_view ROW_TRANSMUTE_PER_INFUSION{ L"주입당 평균 변성" };   // 주입당 변성
        constexpr std::wstring_view ROW_OWNED{ L"보유 제어기" };                   // 보유분
        constexpr std::wstring_view ROW_SHORTAGE{ L"부족분" };                     // 부족분
        constexpr std::wstring_view ROW_PACKAGE_MONTHS{ L"월 패키지로 모으기" };   // 기간
        constexpr std::wstring_view ROW_PACKAGE_COUNT{ L"패키지 수" };        // 패키지
        constexpr std::wstring_view ROW_PACKAGE_CRYSTAL{ L"로열 크리스탈" };  // 패키지 값
        constexpr std::wstring_view QUANTILE_FORMAT{ L"{} / {}회" };               // 50% / 90%
        constexpr std::wstring_view NTH_INFUSION_FORMAT{ L"평균 {}번째 주입" };    // 위상 도달 시점
        constexpr std::wstring_view REACH_CHANCE_FORMAT{ L"도달 확률 {}" };   // P(X ≤ Y)
        constexpr std::wstring_view COVERAGE_FORMAT{ L"{}부위 분량" };              // 보유 제어기 분량
        constexpr std::wstring_view OWNED_FORMAT{ L"보유 {}개" };                   // 보유 개수

        // 수치 표
        constexpr std::wstring_view VALUE_TITLE_FORMAT{ L"달성 시 수치 · {} {}위상" };   // 카드 제목
        constexpr std::wstring_view VALUE_LINES_HEADER_FORMAT{ L"{}줄 합" };            // 줄 합 열 머리글
        constexpr std::wstring_view VALUE_FOOTER_TEXT{ L"1위상 값 × (1 + 0.15 × (위상 − 1)) 버림 · 위상이 오르면 저장한 줄도 강화" };   // 수치 표 아래 안내
        constexpr std::wstring_view BASE_EFFECT_TEXT{ L"위상 기본 효과 (기본 공격력)" };   // 위상 기본 효과 행
        constexpr std::wstring_view PLUS_PERCENT_FORMAT{ L"+{}%" };                     // + 붙은 % 수치

        // 캐릭터 기준 계산에서만 쓰는 문구
        constexpr std::wstring_view PART_TITLE_FORMAT{ L"부위별 목표 · {}" };                       // 부위 카드 제목 (캐릭터 이름)
        constexpr std::wstring_view PART_FOOTER_TEXT{ L"선택 칸 = 누르면 포함 ↔ 제외 · 위상 경험치는 API에 없어서 0 기준 · 달성 = 지금 3줄이 목표를 만족 (위상만 계산)" };   // 부위 표 아래 안내
        constexpr std::wstring_view SELECT_ON_TEXT{ L"포함" };            // 계산에 넣음
        constexpr std::wstring_view SELECT_OFF_TEXT{ L"제외" };           // 계산에서 뺌
        constexpr std::wstring_view PHASE_RANGE_FORMAT{ L"{} → {}" };     // "4 → 11"
        constexpr std::wstring_view PHASE_UNKNOWN_FORMAT{ L"? → {}" };    // 위상 정보 없음 (1위상으로 계산)
        constexpr std::wstring_view PHASE_TOTAL_FORMAT{ L"→ {}" };        // 합계 행: 목표 위상만
        constexpr std::wstring_view GOAL_REACHED_TEXT{ L"달성" };         // 지금 3줄이 목표를 만족
        constexpr std::wstring_view GOAL_PROGRESS_FORMAT{ L"{}/{}줄" };   // 맞는 줄 / 필요한 줄
        constexpr std::wstring_view GROUP_TOTAL_FORMAT{ L"{} 합 ({})" };   // 묶음 합계 행
        constexpr std::wstring_view SELECTED_TOTAL_FORMAT{ L"선택 합계 ({})" };   // 전체 합계 행
        constexpr std::wstring_view COST_GROUP_HEADER_FORMAT{ L"{} · {}부위" };   // 비용 표 묶음 열 머리글
        constexpr std::wstring_view COST_SELECTED_HEADER{ L"선택 합계" };        // 비용 표 합계 열 머리글
        constexpr std::wstring_view CHARACTER_COST_FOOTER{ L"비용 = 둘 다 달성 평균 기준 · 마력핵 · 제어기는 종류별로 따로 · 기간은 긴 쪽" };   // 캐릭터 비용 표 아래 안내
        constexpr std::wstring_view ROW_SELECTED_PARTS{ L"선택 부위 (달성)" };    // 부위 수
        constexpr std::wstring_view PARTS_REACHED_FORMAT{ L"{} ({})" };           // "6 (1)"
        constexpr std::wstring_view ROW_PHASE_MEAN_SUM{ L"위상 목표 · 평균 합" };  // 위상 평균 합
        constexpr std::wstring_view ROW_PHASE_CEILING_SUM{ L"위상 목표 · 천장 합" };   // 위상 천장 합
        constexpr std::wstring_view ROW_OPTION_PER_PART{ L"옵션 목표 · 부위당 평균" };   // 옵션 평균 (미달성 부위)
        constexpr std::wstring_view ROW_BOTH_SUM{ L"둘 다 달성 · 평균 합" };  // E[max] 합
        constexpr std::wstring_view ROW_GOLD{ L"골드" };                         // 골드
        constexpr std::wstring_view ROW_CORES{ L"마력핵 (같은 종류)" };            // 마력핵
        constexpr std::wstring_view ROW_OWNED_COVERAGE{ L"보유 제어기 분량" };     // 보유 = 몇 부위 분량
        constexpr std::wstring_view PARTS_COVERAGE_FORMAT{ L"{}부위" };           // 보유 제어기로 되는 부위 수
        constexpr std::wstring_view VALUE_CHARACTER_TITLE_FORMAT{ L"달성 시 수치 · {}위상" };   // 캐릭터 기준 수치 카드 제목
        constexpr std::wstring_view VALUE_GROUP_NAME_FORMAT{ L"{} · {}" };       // "스킬 위력 · 보구"
        constexpr std::wstring_view BASE_EFFECT_GROUP_FORMAT{ L"위상 기본 효과 · {}" };   // "위상 기본 효과 · 보구"
        constexpr std::wstring_view COST_PER_PART_HEADER{ L"부위당" };   // 수동 비용 표 부위당 열 머리글
    }

    InfusionPhaseTable BuildPhaseTable(const InfusionDisplaySource& source)   // 위상 구간 표 만들기
    {
        std::vector<InfusionPhaseRow> rows;   // 표 행
        double cumulative{};      // 누적 평균
        int remainingTotal{};     // 남은 경험치 합계
        for (const Calc::PhaseStepResult& step : source.m_plan.m_phase.m_steps)   // 구간마다
        {
            cumulative += step.m_mean;                                   // 누적 평균
            const int remainingExp{ step.m_requiredExp - step.m_startExp };   // 이 구간에서 채울 경험치
            remainingTotal += remainingExp;                              // 합계에 더함
            const std::wstring required{ FormatNumber(step.m_requiredExp, COUNT_DECIMALS) };   // 필요 경험치 글자

            InfusionPhaseRow row;   // 행
            row.m_step = std::format(STEP_FORMAT, step.m_fromPhase, step.m_fromPhase + 1);   // "1 → 2"
            row.m_requiredExp = step.m_startExp > 0 ? std::format(REMAINING_EXP_FORMAT, required, FormatNumber(remainingExp, COUNT_DECIMALS)) : required;   // 현재 경험치가 있으면 남은 양도
            row.m_infusionExp = FormatNumber(step.m_infusionExp, COUNT_DECIMALS);                     // 주입 경험치
            row.m_chance = FormatPercent(static_cast<double>(step.m_infusionChance) / PROBABILITY_UNIT);   // 즉시 상승 "2.70%"
            row.m_mean = FormatNumber(step.m_mean, RATE_DECIMALS);                                    // 평균 "29.04"
            row.m_ceiling = FormatNumber(step.m_ceiling, COUNT_DECIMALS);                             // 천장 "56"
            row.m_cumulative = FormatNumber(cumulative, MEAN_DECIMALS);                               // 누적 "516.1"
            rows.push_back(std::move(row));   // 행 추가
        }

        if (rows.empty())   // 올릴 위상이 없음
        {
            const std::wstring none{ NO_VALUE_TEXT };   // 빈 칸 글자
            rows.push_back(InfusionPhaseRow{ std::wstring{ PHASE_DONE_ROW_TEXT }, none, none, none, none, none, none, false });   // 안내 행
        }
        else   // 합계 행
        {
            rows.push_back(InfusionPhaseRow{ std::wstring{ TOTAL_ROW_TEXT }, FormatNumber(remainingTotal, COUNT_DECIMALS), std::wstring{}, std::wstring{},
                FormatNumber(source.m_plan.m_phase.m_mean, MEAN_DECIMALS), FormatNumber(source.m_plan.m_phase.m_ceiling, COUNT_DECIMALS), FormatNumber(source.m_plan.m_phase.m_mean, MEAN_DECIMALS), true });   // 평균 · 천장 합계
        }
        return InfusionPhaseTable{ std::move(rows), std::wstring{ PHASE_FOOTER_TEXT } };   // 행 · 아래 안내
    }

    // 부위 표: 부위마다 선택 · 이름 · 위상 · 지금 3줄 · 달성 · 평균 주입 · 골드 · 마력핵 · 제어기, 맨 아래 묶음 합계 · 선택 합계
    InfusionPartTable BuildPartTable(const InfusionDisplaySource& source)
    {
        const Calc::InfusionRequest normalized{ Calc::Normalize(source.m_request) };   // 공통 입력
        const Calc::OptionGoal goal{ normalized.m_kinds, normalized.m_minGrade, normalized.m_lineCount };   // 옵션 목표
        const bool hasOption{ std::ranges::any_of(normalized.m_kinds, std::identity{}) };   // 옵션 목표가 있는지
        const std::wstring none{ NO_VALUE_TEXT };   // 빈 칸 글자
        std::vector<InfusionPartRow> rows;   // 표 행
        for (std::size_t index{}; index < source.m_parts.size() && index < source.m_partPlans.size(); ++index)   // 부위마다
        {
            const InfusionArmoryPart& part{ source.m_parts[index] };          // 부위
            const Calc::PartPlan& plan{ source.m_partPlans[index] };  // 계산 결과
            const bool isSelected{ index < source.m_partSelected.size() && source.m_partSelected[index] };   // 포함 여부
            const bool usesController{ Calc::UsesController(normalized, plan.m_plan.m_hasOptionGoal) };   // 이 부위가 제어기를 쓰는지

            InfusionPartRow row;   // 행
            row.m_select = std::wstring{ isSelected ? SELECT_ON_TEXT : SELECT_OFF_TEXT };   // "포함" · "제외"
            row.m_isSelected = isSelected;                                                   // 칩 색
            row.m_name = ToWideMessage(part.m_key);   // "성물" · "귀걸이 1" (아이템 이름은 부위와 겹쳐서 뺌, 등급은 글자색)
            row.m_gradeName = part.m_gradeName;                                              // 등급 색
            row.m_phase = part.m_phase >= PhaseData::MIN_PHASE ? std::format(PHASE_RANGE_FORMAT, plan.m_currentPhase, std::max(plan.m_currentPhase, normalized.m_targetPhase))
                : std::format(PHASE_UNKNOWN_FORMAT, normalized.m_targetPhase);              // "4 → 11" (위상 정보가 없으면 "? → 11")
            row.m_lines = part.m_linesText;                                                  // 지금 3줄
            row.m_isReached = plan.m_isOptionReached;                                        // 달성
            row.m_goal = !hasOption ? none : (plan.m_isOptionReached ? std::wstring{ GOAL_REACHED_TEXT }
                : std::format(GOAL_PROGRESS_FORMAT, Calc::CountGoalLines(goal, part.m_lines), normalized.m_lineCount));   // "달성" · "1/3줄"
            row.m_mean = FormatCompactCount(plan.m_plan.m_bothMean, MEAN_DECIMALS);          // 평균 주입 (둘 다)
            row.m_gold = FormatCompactGold(plan.m_cost.m_totalGold.value_or(plan.m_cost.m_gold));   // 골드 (시세 있으면 마력핵 포함)
            row.m_isPriceMissing = !plan.m_cost.m_totalGold.has_value();                     // 시세 없음
            row.m_cores = FormatTablePieces(plan.m_cost.m_cores);                                 // 마력핵
            row.m_controllers = usesController ? FormatTablePieces(plan.m_cost.m_controllers) : none;   // 제어기
            rows.push_back(std::move(row));   // 행 추가
        }

        // 합계 행 (선택한 부위가 있는 묶음 · 전체)
        const auto addTotal{ [&rows, &none, &normalized](std::wstring name, const auto& total, bool hasPrice, bool usesController)   // 합계 행 추가
        {
            InfusionPartRow row;   // 행
            row.m_isTotal = true;                            // 합계 행
            row.m_isSelected = true;                         // 흐리지 않음
            row.m_name = std::move(name);                    // 이름
            row.m_phase = std::format(PHASE_TOTAL_FORMAT, normalized.m_targetPhase);   // 목표 위상
            row.m_lines = none;                              // 지금 3줄 없음
            row.m_goal = none;                               // 달성 없음
            row.m_mean = FormatCompactCount(total.m_infusions, MEAN_DECIMALS);   // 주입 합
            row.m_isPriceMissing = !hasPrice;                // 시세 없음
            row.m_cores = FormatTablePieces(total.m_cores);       // 마력핵 합
            row.m_controllers = usesController ? FormatTablePieces(total.m_controllers) : none;   // 제어기 합
            rows.push_back(std::move(row));                  // 행 추가
            return rows.size() - 1;                          // 추가한 행 번호 (골드 칸을 채우려고)
        } };
        const bool usesController{ Calc::UsesController(normalized, hasOption) };   // 제어기를 쓰는지
        for (const PhaseData::EnchantGroup group : GROUP_BY_INDEX)   // 보구 · 장신구
        {
            const Calc::GroupTotal& total{ source.m_partTotal.m_groups[static_cast<std::size_t>(group)] };   // 묶음 합계
            if (total.m_partCount == 0) continue;   // 고른 부위가 없는 묶음
            const std::size_t row{ addTotal(std::format(GROUP_TOTAL_FORMAT, Core::TextEncoding::UTF8ToWide(Data::GetGroupName(group)), total.m_partCount), total,
                total.m_coreGold.has_value(), usesController && total.m_controllers > 0.0) };   // 묶음 합계 행
            rows[row].m_gold = FormatCompactGold(total.m_gold + total.m_coreGold.value_or(0.0));   // 골드 + 마력핵 환산 (시세 없으면 골드만)
            rows[row].m_cores = FormatTablePieces(total.m_cores);   // 마력핵 (같은 종류)
        }
        const std::size_t totalRow{ addTotal(std::format(SELECTED_TOTAL_FORMAT, source.m_partTotal.m_partCount), source.m_partTotal, source.m_partTotal.m_totalGold.has_value(), false) };   // 선택 합계 행
        rows[totalRow].m_gold = FormatCompactGold(source.m_partTotal.m_totalGold.value_or(source.m_partTotal.m_gold));   // 총 골드 (시세 없으면 골드만)
        rows[totalRow].m_cores = none;   // 보구 · 장신구 마력핵은 종류가 달라 합치지 않음
        return InfusionPartTable{ std::move(rows), std::format(PART_TITLE_FORMAT, ToWideMessage(source.m_characterName)), std::wstring{ PART_FOOTER_TEXT } };   // 행 · 제목 · 아래 안내
    }

    namespace  // 비용 표 보조 함수 (캐릭터 기준 · 수동 입력을 묶음마다 나눠 채움)
    {
        // 구분 제목 행 추가
        void AddHeader(std::vector<InfusionCostRow>& rows, std::wstring_view name)
        {
            rows.push_back(InfusionCostRow{ std::wstring{ name }, {}, InfusionTone::TONE_HEADER });   // 제목만
        }

        // 값 행 추가 (캐릭터 기준: 보구 · 장신구 · 선택 합계)
        void AddRow(std::vector<InfusionCostRow>& rows, std::wstring_view name, std::vector<std::wstring> values, InfusionTone tone)
        {
            rows.push_back(InfusionCostRow{ std::wstring{ name }, std::move(values), tone });   // 항목 · 값 · 모양
        }

        // 값 행 추가 (수동 입력: 부위당 · 합계)
        void AddPartRow(std::vector<InfusionCostRow>& rows, std::wstring_view name, std::wstring perPart, std::wstring total, InfusionTone tone)
        {
            rows.push_back(InfusionCostRow{ std::wstring{ name }, { std::move(perPart), std::move(total) }, tone });   // 항목 · 부위당 · 합계 · 모양
        }

        // 주입당 평균 변성 횟수
        [[nodiscard]] double GetTransmutesPerInfusion(const InfusionDisplaySource& source)
        {
            return source.m_plan.m_hasOptionGoal ? source.m_plan.m_option.m_transmutesPerInfusion   // 옵션을 노리는 주입
                : static_cast<double>(Calc::GetPhaseTransmuteCount(source.m_request));   // 위상만 올리는 주입
        }

        // 묶음마다 값을 만들고 합계 칸을 붙임 (부위가 없는 묶음은 "-", 열 순서 = 보구 · 장신구 · 합계)
        template <typename ValueFactory>
        [[nodiscard]] std::vector<std::wstring> MakeGroupValues(const Calc::PartTotal& total, const std::wstring& none, const ValueFactory& makeValue, std::wstring totalValue)   // 값 칸 만들기
        {
            std::vector<std::wstring> values;   // 칸 목록
            for (const PhaseData::EnchantGroup groupKind : { PhaseData::EnchantGroup::GROUP_RELIC, PhaseData::EnchantGroup::GROUP_ACCESSORY })   // 열 순서
            {
                const Calc::GroupTotal& group{ total.m_groups[static_cast<std::size_t>(groupKind)] };   // 묶음 합계
                values.push_back(group.m_partCount > 0 ? makeValue(group) : none);   // 묶음 칸
            }
            values.push_back(std::move(totalValue));   // 합계 칸
            return values;   // 칸 목록
        }

        // 캐릭터 기준: 골드 · 마력핵 묶음
        void AddGroupCost(std::vector<InfusionCostRow>& rows, const Calc::PartTotal& total)
        {
            const std::wstring none{ NO_VALUE_TEXT };   // 빈 칸 글자
            AddHeader(rows, ROW_COST_HEADER);   // 구분: 비용
            AddRow(rows, ROW_GOLD, MakeGroupValues(total, none, [](const Calc::GroupTotal& group) { return FormatTableGold(group.m_gold); }, FormatTableGold(total.m_gold)), InfusionTone::TONE_GOLD);   // 골드
            AddRow(rows, ROW_CORES, MakeGroupValues(total, none, [](const Calc::GroupTotal& group) { return FormatTablePieces(group.m_cores); }, none), InfusionTone::TONE_NORMAL);   // 마력핵 (종류가 달라 합계 비움)
            AddRow(rows, ROW_CORE_GOLD, MakeGroupValues(total, none, [](const Calc::GroupTotal& group) { return group.m_coreGold.has_value() ? FormatTableGold(*group.m_coreGold) : std::wstring{ PRICE_MISSING_TEXT }; },   // 마력핵 환산 (묶음별)
                total.m_totalGold.has_value() ? FormatTableGold(*total.m_totalGold - total.m_gold) : std::wstring{ PRICE_MISSING_TEXT }),
                total.m_totalGold.has_value() ? InfusionTone::TONE_GOLD : InfusionTone::TONE_CAUTION);   // 마력핵 환산
            AddRow(rows, ROW_TOTAL_GOLD, MakeGroupValues(total, none, [](const Calc::GroupTotal& group) { return group.m_coreGold.has_value() ? FormatTableGold(group.m_gold + *group.m_coreGold) : std::wstring{ PRICE_MISSING_TEXT }; },   // 총 골드 (묶음별)
                total.m_totalGold.has_value() ? FormatTableGold(*total.m_totalGold) : std::wstring{ PRICE_MISSING_TEXT }),
                total.m_totalGold.has_value() ? InfusionTone::TONE_GOLD : InfusionTone::TONE_CAUTION);   // 총 골드
        }

        // 캐릭터 기준: 패키지 수 · 로열 크리스탈 행
        void AddGroupPackages(std::vector<InfusionCostRow>& rows, const Calc::PartTotal& total)
        {
            const std::wstring none{ NO_VALUE_TEXT };   // 빈 칸 글자
            const Calc::GroupTotal& relic{ total.m_groups[static_cast<std::size_t>(PhaseData::EnchantGroup::GROUP_RELIC)] };          // 보구 합계
            const Calc::GroupTotal& accessory{ total.m_groups[static_cast<std::size_t>(PhaseData::EnchantGroup::GROUP_ACCESSORY)] };  // 장신구 합계
            const std::array<const Calc::GroupTotal*, Calc::GROUP_COUNT> groups{ &relic, &accessory };   // 열 순서
            double crystalSum{};   // 크리스탈 합
            std::array<std::wstring, Calc::GROUP_COUNT> packageTexts{ none, none };   // 묶음별 패키지 수
            std::array<std::wstring, Calc::GROUP_COUNT> crystalTexts{ none, none };   // 묶음별 크리스탈
            for (std::size_t index{}; index < Calc::GROUP_COUNT; ++index)   // 묶음마다
            {
                if (groups[index]->m_partCount <= 0) continue;   // 부위가 없는 묶음은 "-"
                const double packages{ std::ceil(groups[index]->m_controllerShortage / static_cast<double>(Data::PACKAGE_CONTROLLER_COUNT)) };   // 패키지 수 (올림)
                const double crystals{ packages * static_cast<double>(Data::GetPackageCrystal(GROUP_BY_INDEX[index])) };   // 크리스탈
                packageTexts[index] = FormatPieces(packages);   // 패키지 수
                crystalTexts[index] = std::isfinite(crystals) ? FormatNumber(crystals, COUNT_DECIMALS) : std::wstring{ INFINITE_TEXT };   // 크리스탈
                crystalSum += crystals;   // 합 (이룰 수 없으면 합도 계산 불가)
            }
            AddRow(rows, ROW_PACKAGE_COUNT, { packageTexts[0], packageTexts[1], none }, InfusionTone::TONE_NORMAL);   // 패키지 수 (종류가 달라 합계 비움)
            AddRow(rows, ROW_PACKAGE_CRYSTAL, { crystalTexts[0], crystalTexts[1], std::isfinite(crystalSum) ? FormatNumber(crystalSum, COUNT_DECIMALS) : std::wstring{ INFINITE_TEXT } },   // 묶음별 · 합계
                InfusionTone::TONE_NORMAL);   // 로열 크리스탈
        }

        // 캐릭터 기준: 마력 제어기 묶음
        void AddGroupController(std::vector<InfusionCostRow>& rows, const InfusionDisplaySource& source)
        {
            const std::wstring none{ NO_VALUE_TEXT };   // 빈 칸 글자
            const Calc::PartTotal& total{ source.m_partTotal };   // 선택 부위 합계
            const Calc::GroupTotal& relic{ total.m_groups[static_cast<std::size_t>(PhaseData::EnchantGroup::GROUP_RELIC)] };          // 보구 합계
            const Calc::GroupTotal& accessory{ total.m_groups[static_cast<std::size_t>(PhaseData::EnchantGroup::GROUP_ACCESSORY)] };  // 장신구 합계
            const double transmutesPerInfusion{ GetTransmutesPerInfusion(source) };   // 주입당 평균 변성
            AddHeader(rows, ROW_CONTROLLER_HEADER);   // 구분: 제어기
            AddRow(rows, ROW_CONTROLLER_MEAN, MakeGroupValues(total, none, [](const Calc::GroupTotal& group) { return FormatPieces(group.m_controllers); }, none), InfusionTone::TONE_STRONG);   // 제어기 (종류별)
            AddRow(rows, ROW_TRANSMUTE_PER_INFUSION, MakeGroupValues(total, none, [&](const Calc::GroupTotal&) { return std::format(COUNT_FORMAT, FormatSmall(transmutesPerInfusion)); }, none),   // 옵션 확률로 정해져 두 종류가 같은 값
                InfusionTone::TONE_NORMAL);   // 주입당 평균 변성
            AddRow(rows, ROW_OWNED, MakeGroupValues(total, none, [](const Calc::GroupTotal& group) { return FormatPieces(group.m_ownedControllers); }, none),   // 보유 (묶음별)
                InfusionTone::TONE_NORMAL);   // 보유
            AddRow(rows, ROW_OWNED_COVERAGE, MakeGroupValues(total, none, [&none](const Calc::GroupTotal& group) { return group.m_ownedCoverage.has_value() ? std::format(PARTS_COVERAGE_FORMAT, FormatSmall(*group.m_ownedCoverage)) : none; },   // 분량 (묶음별)
                none), InfusionTone::TONE_NORMAL);   // 보유 = 몇 부위 분량
            AddRow(rows, ROW_SHORTAGE, MakeGroupValues(total, none, [](const Calc::GroupTotal& group) { return FormatPieces(group.m_controllerShortage); }, none),   // 부족분 (묶음별)
                relic.m_controllerShortage + accessory.m_controllerShortage > 0.0 ? InfusionTone::TONE_CAUTION : InfusionTone::TONE_NORMAL);   // 부족분
            AddRow(rows, ROW_PACKAGE_MONTHS, MakeGroupValues(total, none, [](const Calc::GroupTotal& group) { return FormatShortMonths(group.m_packageMonths); },   // 기간 (묶음별)
                FormatShortMonths(total.m_packageMonths)),
                total.m_packageMonths >= UNREALISTIC_MONTHS ? InfusionTone::TONE_CAUTION : InfusionTone::TONE_NORMAL);   // 기간 (합계 = 긴 쪽)
            AddGroupPackages(rows, total);   // 패키지 수 · 로열 크리스탈
        }

        // 캐릭터 기준: 주입 횟수 묶음
        void AddGroupInfusion(std::vector<InfusionCostRow>& rows, const InfusionDisplaySource& source)
        {
            const std::wstring none{ NO_VALUE_TEXT };   // 빈 칸 글자
            const Calc::PartTotal& total{ source.m_partTotal };   // 선택 부위 합계
            AddHeader(rows, ROW_INFUSION_HEADER);   // 구분: 주입
            AddRow(rows, ROW_SELECTED_PARTS, MakeGroupValues(total, none, [](const Calc::GroupTotal& group) { return std::format(PARTS_REACHED_FORMAT, group.m_partCount, group.m_reachedCount); },   // 부위 수 (묶음별)
                std::format(PARTS_REACHED_FORMAT, total.m_partCount, total.m_reachedCount)), InfusionTone::TONE_NORMAL);   // 부위 수 (달성)
            AddRow(rows, ROW_PHASE_MEAN_SUM, MakeGroupValues(total, none, [](const Calc::GroupTotal& group) { return FormatCount(group.m_phaseMean, MEAN_DECIMALS); },   // 위상 평균 (묶음별)
                FormatCount(total.m_phaseMean, MEAN_DECIMALS)), InfusionTone::TONE_NORMAL);   // 위상 평균 합
            AddRow(rows, ROW_PHASE_CEILING_SUM, MakeGroupValues(total, none, [](const Calc::GroupTotal& group) { return FormatCount(group.m_phaseCeiling, COUNT_DECIMALS); },   // 위상 천장 (묶음별)
                FormatCount(total.m_phaseCeiling, COUNT_DECIMALS)), InfusionTone::TONE_NORMAL);   // 위상 천장 합
            if (source.m_plan.m_hasOptionGoal)   // 옵션 목표가 있으면
            {
                const std::wstring optionMean{ FormatCompactCount(source.m_plan.m_optionMean, MEAN_DECIMALS) };   // 부위당 평균 (묶음과 무관)
                AddRow(rows, ROW_OPTION_PER_PART, MakeGroupValues(total, none, [&optionMean, &none](const Calc::GroupTotal& group) { return group.m_partCount > group.m_reachedCount ? optionMean : none; },   // 옵션 평균 (묶음별)
                    total.m_partCount > total.m_reachedCount ? optionMean : none), InfusionTone::TONE_NORMAL);   // 미달성 부위가 있는 묶음만
            }
            AddRow(rows, ROW_BOTH_SUM, MakeGroupValues(total, none, [](const Calc::GroupTotal& group) { return FormatCompactCount(group.m_infusions, MEAN_DECIMALS); },   // 주입 합 (묶음별)
                FormatCompactCount(total.m_infusions, MEAN_DECIMALS)), InfusionTone::TONE_STRONG);   // 비용 기준 주입 합
        }

        // 캐릭터 기준 비용 표: 보구 · 장신구 · 선택 합계 열
        [[nodiscard]] InfusionCostTable BuildGroupCostTable(const InfusionDisplaySource& source)
        {
            const Calc::PartTotal& total{ source.m_partTotal };   // 선택 부위 합계
            const Calc::GroupTotal& relic{ total.m_groups[static_cast<std::size_t>(PhaseData::EnchantGroup::GROUP_RELIC)] };          // 보구 합계
            const Calc::GroupTotal& accessory{ total.m_groups[static_cast<std::size_t>(PhaseData::EnchantGroup::GROUP_ACCESSORY)] };  // 장신구 합계
            std::vector<InfusionCostRow> rows;   // 표 행
            AddGroupCost(rows, total);   // 비용
            if (Calc::UsesController(source.m_request, source.m_plan.m_hasOptionGoal)) AddGroupController(rows, source);   // 제어기 (쓸 때만)
            AddGroupInfusion(rows, source);   // 주입 횟수

            std::vector<std::wstring> headers{ std::format(COST_GROUP_HEADER_FORMAT, Core::TextEncoding::UTF8ToWide(Data::GetGroupName(PhaseData::EnchantGroup::GROUP_RELIC)), relic.m_partCount),   // 보구 열
                std::format(COST_GROUP_HEADER_FORMAT, Core::TextEncoding::UTF8ToWide(Data::GetGroupName(PhaseData::EnchantGroup::GROUP_ACCESSORY)), accessory.m_partCount),
                std::wstring{ COST_SELECTED_HEADER } };   // 값 열 머리글
            return InfusionCostTable{ std::move(rows), std::move(headers), std::wstring{ CHARACTER_COST_FOOTER } };   // 행 · 머리글 · 아래 안내
        }

        // 수동 입력: 골드 · 마력핵 묶음
        void AddPartCost(std::vector<InfusionCostRow>& rows, const InfusionDisplaySource& source)
        {
            const double partCount{ static_cast<double>(source.m_request.m_partCount) };   // 부위 수
            AddHeader(rows, ROW_COST_HEADER);   // 구분: 비용
            AddPartRow(rows, std::format(ROW_GOLD_FORMAT, FormatNumber(Data::GetInfusionGold(source.m_request.m_group), COUNT_DECIMALS)),   // 이름에 1회 골드를 붙임
                FormatTableGold(source.m_cost.m_gold / partCount), FormatTableGold(source.m_cost.m_gold), InfusionTone::TONE_GOLD);   // 골드
            AddPartRow(rows, std::format(ROW_CORE_FORMAT, Data::CORE_PER_INFUSION), FormatTablePieces(source.m_cost.m_cores / partCount), FormatTablePieces(source.m_cost.m_cores), InfusionTone::TONE_NORMAL);   // 마력핵 개수
            if (source.m_cost.m_coreGold.has_value()) AddPartRow(rows, ROW_CORE_GOLD, FormatTableGold(*source.m_cost.m_coreGold / partCount), FormatTableGold(*source.m_cost.m_coreGold), InfusionTone::TONE_GOLD);   // 마력핵 환산
            else AddPartRow(rows, ROW_CORE_GOLD, std::wstring{ PRICE_MISSING_TEXT }, std::wstring{ PRICE_MISSING_TEXT }, InfusionTone::TONE_CAUTION);   // 시세 없음
            if (source.m_cost.m_totalGold.has_value()) AddPartRow(rows, ROW_TOTAL_GOLD, FormatTableGold(*source.m_cost.m_totalGold / partCount), FormatTableGold(*source.m_cost.m_totalGold), InfusionTone::TONE_GOLD);   // 총 골드
            else AddPartRow(rows, ROW_TOTAL_GOLD, std::wstring{ PRICE_MISSING_TEXT }, std::wstring{ PRICE_MISSING_TEXT }, InfusionTone::TONE_CAUTION);   // 시세 없음
        }

        // 수동 입력: 마력 제어기 묶음 (변성을 쓸 때만)
        void AddPartController(std::vector<InfusionCostRow>& rows, const InfusionDisplaySource& source)
        {
            const std::wstring none{ NO_VALUE_TEXT };   // 빈 칸 글자
            const double transmutesPerInfusion{ GetTransmutesPerInfusion(source) };   // 주입당 평균 변성
            AddHeader(rows, ROW_CONTROLLER_HEADER);   // 구분: 제어기
            AddPartRow(rows, ROW_CONTROLLER_MEAN, FormatPieces(source.m_plan.m_controllersPerPart), FormatPieces(source.m_cost.m_controllers), InfusionTone::TONE_STRONG);   // 평균 제어기
            AddPartRow(rows, ROW_TRANSMUTE_PER_INFUSION, std::format(COUNT_FORMAT, FormatSmall(transmutesPerInfusion)), none, InfusionTone::TONE_NORMAL);   // 주입당 평균 변성
            AddPartRow(rows, ROW_OWNED, source.m_cost.m_ownedCoverage.has_value() ? std::format(COVERAGE_FORMAT, FormatSmall(*source.m_cost.m_ownedCoverage)) : none,   // 부위당 열에는 몇 부위 분량인지
                std::format(OWNED_FORMAT, FormatNumber(source.m_request.m_ownedControllers[static_cast<std::size_t>(source.m_request.m_group)], COUNT_DECIMALS)), InfusionTone::TONE_NORMAL);   // 보유분 = 몇 부위 분량
            AddPartRow(rows, ROW_SHORTAGE, none, FormatPieces(source.m_cost.m_controllerShortage), source.m_cost.m_controllerShortage > 0.0 ? InfusionTone::TONE_CAUTION : InfusionTone::TONE_NORMAL);   // 부족분
            AddPartRow(rows, ROW_PACKAGE_MONTHS, none, FormatMonths(source.m_cost.m_packageMonths), source.m_cost.m_packageMonths >= UNREALISTIC_MONTHS ? InfusionTone::TONE_CAUTION : InfusionTone::TONE_NORMAL);   // 기간
            const double packages{ std::ceil(source.m_cost.m_controllerShortage / static_cast<double>(Data::PACKAGE_CONTROLLER_COUNT)) };   // 필요한 패키지 수 (올림)
            const double crystals{ packages * static_cast<double>(Data::GetPackageCrystal(source.m_request.m_group)) };                       // 로열 크리스탈
            AddPartRow(rows, ROW_PACKAGE_COUNT, none, FormatPieces(packages), InfusionTone::TONE_NORMAL);   // 패키지 수
            AddPartRow(rows, ROW_PACKAGE_CRYSTAL, none, std::isfinite(crystals) ? FormatNumber(crystals, COUNT_DECIMALS) : std::wstring{ INFINITE_TEXT }, InfusionTone::TONE_NORMAL);   // 로열 크리스탈
        }

        // 수동 입력: 주입 횟수 묶음
        void AddPartInfusion(std::vector<InfusionCostRow>& rows, const InfusionDisplaySource& source)
        {
            const std::wstring none{ NO_VALUE_TEXT };   // 빈 칸 글자
            const double partCount{ static_cast<double>(source.m_request.m_partCount) };   // 부위 수
            AddHeader(rows, ROW_INFUSION_HEADER);   // 구분: 주입
            AddPartRow(rows, ROW_PHASE_MEAN, FormatCount(source.m_plan.m_phase.m_mean, MEAN_DECIMALS), FormatCount(source.m_plan.m_phase.m_mean * partCount, MEAN_DECIMALS), InfusionTone::TONE_NORMAL);   // 위상 평균
            AddPartRow(rows, ROW_PHASE_CEILING, FormatCount(source.m_plan.m_phase.m_ceiling, COUNT_DECIMALS), FormatCount(source.m_plan.m_phase.m_ceiling * partCount, COUNT_DECIMALS), InfusionTone::TONE_NORMAL);   // 위상 천장
            if (source.m_plan.m_hasOptionGoal)   // 옵션 목표가 있으면
            {
                AddPartRow(rows, ROW_OPTION_MEAN, FormatCompactCount(source.m_plan.m_optionMean, MEAN_DECIMALS), FormatCompactCount(source.m_plan.m_optionMean * partCount, MEAN_DECIMALS), InfusionTone::TONE_STRONG);   // 옵션 평균
                AddPartRow(rows, ROW_OPTION_QUANTILE, std::format(QUANTILE_FORMAT,   // 50% · 90% 지점
                    source.m_plan.m_optionMedian.has_value() ? FormatCompact(static_cast<double>(*source.m_plan.m_optionMedian), COUNT_DECIMALS) : none,   // 50% 지점
                    source.m_plan.m_optionUnlucky.has_value() ? FormatCompact(static_cast<double>(*source.m_plan.m_optionUnlucky), COUNT_DECIMALS) : none), none, InfusionTone::TONE_NORMAL);   // 50% · 90% (부위 하나 기준)
                if (source.m_request.m_useTransmute)   // 변성을 쓰면 비교 행
                {
                    AddPartRow(rows, ROW_WITHOUT_TRANSMUTE, FormatCompactCount(source.m_plan.m_withoutTransmuteMean, MEAN_DECIMALS), FormatCompactCount(source.m_plan.m_withoutTransmuteMean * partCount, MEAN_DECIMALS), InfusionTone::TONE_MUTED);   // 변성 없이
                }
                if (!source.m_plan.m_phase.m_steps.empty())   // 올릴 위상이 있으면
                {
                    AddPartRow(rows, ROW_PHASE_DURING_OPTION, std::format(NTH_INFUSION_FORMAT, FormatNumber(source.m_plan.m_phase.m_mean, MEAN_DECIMALS)),   // 평균 몇 번째 주입에 도달하는지
                        std::format(REACH_CHANCE_FORMAT, FormatPercent(source.m_plan.m_phaseFirstChance)), InfusionTone::TONE_NORMAL);   // 옵션 시도 중 위상 도달
                }
                AddPartRow(rows, ROW_BOTH_MEAN, FormatCompactCount(source.m_plan.m_bothMean, MEAN_DECIMALS), FormatCompactCount(source.m_cost.m_infusions, MEAN_DECIMALS), InfusionTone::TONE_STRONG);   // E[max] (비용 기준)
            }
        }
    }

    InfusionCostTable BuildCostTable(const InfusionDisplaySource& source)   // 비용 표 만들기 (캐릭터 기준 · 수동 입력)
    {
        if (source.m_isCharacterMode) return BuildGroupCostTable(source);   // 캐릭터 기준: 보구 · 장신구 · 선택 합계 열

        std::vector<InfusionCostRow> rows;   // 표 행
        AddPartCost(rows, source);   // 비용
        if (Calc::UsesController(source.m_request, source.m_plan.m_hasOptionGoal)) AddPartController(rows, source);   // 마력 제어기 (변성을 쓸 때만)
        AddPartInfusion(rows, source);   // 주입 횟수
        return InfusionCostTable{ std::move(rows), { std::wstring{ COST_PER_PART_HEADER }, std::format(COST_TOTAL_HEADER_FORMAT, source.m_request.m_partCount) }, std::wstring{ COST_FOOTER_TEXT } };   // 행 · 머리글(부위당 · 합계) · 아래 안내
    }

    InfusionValueTable BuildValueTable(const InfusionDisplaySource& source)   // 달성 시 수치 표 만들기
    {
        const int phase{ source.m_request.m_targetPhase };   // 목표 위상 기준
        const std::span<const PhaseData::EnchantKind> kinds{ Data::GetOptionKinds() };   // 확률표 순서
        const std::wstring none{ NO_VALUE_TEXT };   // 빈 칸 글자
        const bool isCharacter{ source.m_isCharacterMode };   // 캐릭터 기준

        // 보여 줄 묶음: 수동 = 고른 부위 종류, 캐릭터 = 선택 부위가 있는 묶음 (하나도 없으면 장착 부위의 묶음)
        std::vector<PhaseData::EnchantGroup> groups;   // 묶음 목록
        if (!isCharacter) groups.push_back(source.m_request.m_group);   // 수동
        else
        {
            for (const PhaseData::EnchantGroup group : GROUP_BY_INDEX)   // 보구 · 장신구
            {
                const bool isSelected{ source.m_partTotal.m_groups[static_cast<std::size_t>(group)].m_partCount > 0 };   // 선택한 부위가 있는 묶음
                const bool isEquipped{ std::ranges::any_of(source.m_parts, [group](const InfusionArmoryPart& part) { return part.m_group == group; }) };   // 장착한 부위가 있는 묶음
                if (isSelected || (source.m_partTotal.m_partCount == 0 && isEquipped)) groups.push_back(group);   // 보여 줌
            }
        }
        const bool showGroupName{ groups.size() > 1 };   // 묶음이 둘이면 이름에 묶음을 붙임

        std::vector<InfusionValueRow> rows;   // 표 행
        for (const PhaseData::EnchantGroup group : groups)   // 묶음마다
        {
            const std::wstring groupName{ Core::TextEncoding::UTF8ToWide(Data::GetGroupName(group)) };   // "보구" · "장신구"
            for (std::size_t index{}; index < kinds.size() && index < source.m_request.m_kinds.size(); ++index)   // 고른 종류마다
            {
                if (!source.m_request.m_kinds[index]) continue;   // 안 고른 종류
                const PhaseData::EnchantKind kind{ kinds[index] };   // 종류
                const std::optional<double> minValue{ PhaseData::GetEnchantValue(group, kind, source.m_request.m_minGrade, phase) };                     // 최소 등급 값
                const std::optional<double> highestValue{ PhaseData::GetEnchantValue(group, kind, PhaseData::EnchantGrade::GRADE_HIGHEST, phase) };   // 최상급 값
                const std::wstring kindName{ GetKindName(kind, source.m_request.m_isSupporter) };   // 옵션 이름 (서포터면 지원)
                rows.push_back(InfusionValueRow{ showGroupName ? std::format(VALUE_GROUP_NAME_FORMAT, kindName, groupName) : kindName,
                    minValue.has_value() ? FormatEnchantValue(kind, *minValue) : none,
                    highestValue.has_value() ? FormatEnchantValue(kind, *highestValue) : none,
                    minValue.has_value() ? FormatEnchantValue(kind, *minValue * source.m_request.m_lineCount) : none, false });   // 이름 · 최소 · 최상급 · 줄 합
            }
            rows.push_back(InfusionValueRow{ showGroupName ? std::format(BASE_EFFECT_GROUP_FORMAT, groupName) : std::wstring{ BASE_EFFECT_TEXT },
                std::format(PLUS_PERCENT_FORMAT, FormatNumber(PhaseData::GetPhaseBaseAttackPercent(group, phase), PERCENT_VALUE_DECIMALS)), none, none, true });   // 위상 기본 효과 (등급과 무관)
        }

        std::wstring title{ std::format(VALUE_CHARACTER_TITLE_FORMAT, phase) };   // 묶음이 둘이면 위상만
        if (groups.size() == 1) title = std::format(VALUE_TITLE_FORMAT, Core::TextEncoding::UTF8ToWide(Data::GetGroupName(groups.front())), phase);   // 묶음이 하나면 묶음 이름까지
        return InfusionValueTable{ std::move(rows), std::move(title), std::format(VALUE_LINES_HEADER_FORMAT, source.m_request.m_lineCount), std::wstring{ VALUE_FOOTER_TEXT } };   // 행 · 제목 · 머리글 · 아래 안내
    }
}
