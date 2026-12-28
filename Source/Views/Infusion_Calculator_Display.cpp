module LostArkMultiTool.Views.InfusionCalculatorDisplay;  // 마력 주입 계산기 표시 모듈 구현: 시세 줄 · 요약 · 조회 상태 · 통계 카드 · 안내 한 줄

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

        // ===== 캐릭터 조회 (문구는 전투력 시뮬레이터와 같게) =====
        constexpr std::wstring_view LOOKUP_DONE_FORMAT{ L"{} · {} · 마력 주입 부위 {}개{}{}" };   // 조회 상태 (이름 · 직업 · 부위 수 · 서포터 · 위상 정보 없음)
        constexpr std::wstring_view LOOKUP_SUPPORTER_TEXT{ L" · 서포터 자동 판별 (지원 옵션 이름)" };   // 서포터로 판별됨
        constexpr std::wstring_view LOOKUP_NO_PHASE_FORMAT{ L" · 위상 정보 없는 부위 {}개 (1위상으로 계산)" };   // 위상 정보가 없는 부위
        constexpr std::wstring_view LOOKUP_ERROR_FORMAT{ L"조회 실패 · {} ({})" };   // 조회 오류 (지금 무엇으로 계산 중인지)
        constexpr std::wstring_view LOOKUP_ERROR_PREVIOUS_TEXT{ L"이전 조회 결과로 계산 중" };   // 앞서 조회한 캐릭터가 있을 때
        constexpr std::wstring_view LOOKUP_ERROR_MANUAL_TEXT{ L"수동 입력으로 계산 중" };       // 조회한 캐릭터가 없을 때
        constexpr std::wstring_view LOOKUP_NO_PART_TEXT{ L"마력 주입 부위(성물 · 인장 · 장신구 · 팔찌)를 찾지 못했어요 · 수동 입력으로 계산 중" };   // 부위 없음
        constexpr std::wstring_view LOOKUP_MANUAL_FORMAT{ L"{} · 조회됨 · 지금은 수동 입력으로 계산 중" };   // 캐릭터 기준을 끔

        // ===== 비현실적인 목표 기준 =====
        constexpr double UNREALISTIC_INFUSIONS{ 10'000.0 };   // 부위당 옵션 평균 주입이 이 이상이면 경고

        // ===== 문구 =====
        constexpr std::wstring_view PRICE_FORMAT{ L"{} {} G" };   // 시세 줄 (시세 있음)
        constexpr std::wstring_view PRICE_EMPTY_FORMAT{ L"{} 없음" };   // 시세 줄 (시세 없음)
        constexpr std::wstring_view PRICE_TITLE_TEXT{ L"마력핵 시세 · " };   // 시세 줄 앞 이름
        constexpr std::wstring_view PRICE_GUIDE_TEXT{ L" → [시세 갱신]" };   // 시세가 하나라도 없을 때 안내
        constexpr std::wstring_view PRICE_UNLINKED_TEXT{ L"시세 연결 없음 · 골드만 계산해요" };   // 시세 제공자가 없을 때
        constexpr std::wstring_view SUMMARY_FORMAT{ L"{} {}부위 · {} → {}위상 · {} · {}" };   // 입력 카드 머리말 요약
        constexpr std::wstring_view TRANSMUTE_ON_TEXT{ L"변성 최대 3회" };   // 요약: 옵션을 노릴 때 변성
        constexpr std::wstring_view TRANSMUTE_PHASE_FORMAT{ L"주입마다 변성 {}회" };   // 요약: 위상만 올릴 때 변성
        constexpr std::wstring_view TRANSMUTE_OFF_TEXT{ L"변성 안 씀" }; // 요약: 변성 안 씀
        constexpr std::wstring_view NO_OPTION_TEXT{ L"옵션 목표 없음" }; // 요약: 옵션 없음
        constexpr std::wstring_view OPTION_SUMMARY_FORMAT{ L"{} {} {}" };   // 요약: 종류 · 등급 · 줄 수
        constexpr std::wstring_view MORE_KINDS_FORMAT{ L"{} 외 {}종" };     // 종류가 여러 개

        // 히어로 · KPI (KPI 글자는 가장 좁은 창의 칸 안쪽 너비 약 120에 맞춰 짧게)
        constexpr std::wstring_view STAT_PHASE_SUB_FORMAT{ L"천장 {}회" };        // 위상 카드 작은 글자
        constexpr std::wstring_view STAT_PHASE_DONE_TEXT{ L"도달" };              // 이미 목표 위상
        constexpr std::wstring_view STAT_PHASE_DONE_SUB{ L"이미 목표 위상" };     // 이미 목표 위상 작은 글자
        constexpr std::wstring_view STAT_NO_OPTION_SUB{ L"옵션 목표 없음" };      // 옵션 목표가 없을 때
        constexpr std::wstring_view STAT_INFUSION_LABEL{ L"옵션 평균 (50% · 90%)" };        // 주입 KPI 이름 (아래 설명이 50% · 90% 지점)
        constexpr std::wstring_view STAT_QUANTILE_FORMAT{ L"{} · {}회" };    // 주입 KPI 설명 (50% 지점 · 90% 지점)
        constexpr std::wstring_view STAT_GOLD_LABEL_FORMAT{ L"총 골드 · {}부위" };       // 골드 카드 이름
        constexpr std::wstring_view STAT_CONTROLLER_LABEL_FORMAT{ L"마력 제어기 · {}부위" };   // 제어기 카드 이름
        constexpr std::wstring_view STAT_GOLD_CORE_LABEL_FORMAT{ L"총 골드 (마력핵 포함) · {}부위" };   // 골드 카드 이름 (시세가 있어 마력핵 값까지 더했을 때)
        constexpr std::wstring_view STAT_GOLD_WITHOUT_CORE{ L"마력핵 시세 없음 · 골드만 계산" };   // 히어로 설명: 시세 없음
        constexpr std::wstring_view STAT_GOLD_SUB{ L"위상 · 옵션 둘 다 달성 평균 기준" };   // 히어로 설명: 무엇을 더한 값인지
        constexpr std::wstring_view STAT_PACKAGE_FORMAT{ L"월 패키지 {}" };        // 제어기 카드: 기간
        constexpr std::wstring_view STAT_OWNED_ENOUGH{ L"보유분으로 충분" };       // 제어기 카드: 부족 없음
        constexpr std::wstring_view STAT_NO_TRANSMUTE{ L"변성 안 씀" };            // 제어기 카드: 변성 끔

        // 안내 · 경고 한 줄
        constexpr std::wstring_view UNREALISTIC_FORMAT{ L"현실적으로 어려운 목표예요 · 부위당 평균 {} 번 · 제어기 {}개 · 월 패키지 기준 {}" };   // 비현실적 목표 경고
        constexpr std::wstring_view UNREALISTIC_NO_TRANSMUTE_FORMAT{ L"현실적으로 어려운 목표예요 · 부위당 평균 {} 번 (변성 없이) · 변성을 쓰면 평균 {} 번" };   // 변성 없이 비현실적
        constexpr std::wstring_view PHASE_DURING_OPTION_FORMAT{ L"옵션을 노리는 동안 평균 {}번째 주입에 {}위상 도달 · 옵션 달성 때 목표 위상일 확률 {}" };   // 위상 · 옵션 함께
        constexpr std::wstring_view PHASE_ALREADY_FORMAT{ L"이미 {}위상이에요 · 옵션 시도만 계산했어요" };   // 이미 목표 위상
        constexpr std::wstring_view PHASE_ONLY_FORMAT{ L"노릴 옵션을 고르지 않아 위상만 계산했어요 · 주입마다 변성 {}회" };   // 옵션 없음

        // 캐릭터 기준 계산에서만 쓰는 문구
        constexpr std::wstring_view STAT_PHASE_CHARACTER_LABEL{ L"위상까지 · 선택 합" };   // 캐릭터 기준 위상 KPI 이름
        constexpr std::wstring_view STAT_PHASE_CHARACTER_SUB{ L"천장 합 {}회" };                   // 캐릭터 기준 위상 카드 작은 글자
        constexpr std::wstring_view STAT_ALL_REACHED_SUB{ L"선택 부위 모두 달성" };                // 미달성 부위 없음
        constexpr std::wstring_view STAT_UNREACHED_FORMAT{ L"미달성 {}부위 확률" };                // 캐릭터 기준 확률 KPI 이름 (아래 설명은 퍼센트)
        constexpr std::wstring_view STAT_SELECTED_GOLD_FORMAT{ L"총 골드 · 선택 {}부위" };         // 캐릭터 기준 골드 카드 이름
        constexpr std::wstring_view STAT_SELECTED_GOLD_CORE_FORMAT{ L"총 골드 (마력핵 포함) · 선택 {}부위" };   // 캐릭터 기준 (시세가 있을 때)
        constexpr std::wstring_view CHARACTER_UNREALISTIC_FORMAT{ L"현실적으로 어려운 목표예요 · 부위당 평균 {} 번 · 미달성 {}부위 제어기 {}개 · 월 패키지 기준 {}" };   // 캐릭터 기준 경고
        constexpr std::wstring_view CHARACTER_UNREALISTIC_NO_TRANSMUTE_FORMAT{ L"현실적으로 어려운 목표예요 · 부위당 평균 {} 번 (변성 없이) · 미달성 {}부위 · 변성을 쓰면 평균 {} 번" };   // 변성 없이
        constexpr std::wstring_view CHARACTER_NOTICE_FORMAT{ L"{} · 선택 {}부위 (보구 {} · 장신구 {}) · 이미 달성 {}부위 · 목표 {}위상 · 위상 경험치 0 기준 (API에 없음)" };   // 캐릭터 기준 안내
        constexpr std::wstring_view NOTHING_SELECTED_TEXT{ L"계산할 부위를 하나도 고르지 않았어요 · 부위 표의 선택 칸을 눌러 넣어 주세요" };   // 선택 없음
        constexpr std::wstring_view EACH_PART_TEXT{ L"각 부위" };         // 요약: 현재 위상 자리 (부위마다 다름)

        // 캐릭터 기준: 선택 부위 합계로 카드 5장 · 안내 한 줄
        [[nodiscard]] InfusionStatsText BuildCharacterStats(const InfusionDisplaySource& source)
        {
            InfusionStatsText display;   // 결과
            std::array<InfusionStatText, INFUSION_STAT_COUNT> stats{};   // 카드 글자
            const Calc::PartTotal& total{ source.m_partTotal };   // 선택 부위 합계
            const int unreached{ total.m_partCount - total.m_reachedCount };   // 옵션을 노리는 부위 수
            const bool hasOption{ source.m_plan.m_hasOptionGoal };   // 옵션 목표가 있는지 (확률은 부위와 무관)
            const bool usesController{ total.m_partCount > 0 && Calc::UsesController(source.m_request, hasOption && unreached > 0) };   // 제어기를 쓰는지

            InfusionStatText& phaseStat{ stats[static_cast<std::size_t>(InfusionStat::STAT_PHASE)] };   // 위상 카드
            phaseStat.m_label = std::wstring{ STAT_PHASE_CHARACTER_LABEL };                            // 이름
            phaseStat.m_value = FormatCount(total.m_phaseMean, MEAN_DECIMALS);                         // 평균 합
            phaseStat.m_sub = std::format(STAT_PHASE_CHARACTER_SUB, FormatNumber(total.m_phaseCeiling, COUNT_DECIMALS));   // 천장 합

            InfusionStatText& chanceStat{ stats[static_cast<std::size_t>(InfusionStat::STAT_CHANCE)] };       // 확률 카드
            InfusionStatText& infusionStat{ stats[static_cast<std::size_t>(InfusionStat::STAT_INFUSION)] };   // 주입 카드
            if (hasOption && unreached > 0)   // 노릴 부위가 있으면
            {
                chanceStat.m_value = FormatOdds(source.m_plan.m_option.m_successChance);   // "1 / 8.2"
                chanceStat.m_label = std::format(STAT_UNREACHED_FORMAT, unreached);   // 이름에 미달성 부위 수
                chanceStat.m_sub = FormatPercent(source.m_plan.m_option.m_successChance);   // 퍼센트
                infusionStat.m_value = FormatCompactCount(source.m_plan.m_optionMean, MEAN_DECIMALS);   // 부위당 평균
                infusionStat.m_label = std::wstring{ STAT_INFUSION_LABEL };   // 이름
                infusionStat.m_sub = std::format(STAT_QUANTILE_FORMAT,
                    source.m_plan.m_optionMedian.has_value() ? FormatCompact(static_cast<double>(*source.m_plan.m_optionMedian), COUNT_DECIMALS) : std::wstring{ NO_VALUE_TEXT },   // 50% 지점
                    source.m_plan.m_optionUnlucky.has_value() ? FormatCompact(static_cast<double>(*source.m_plan.m_optionUnlucky), COUNT_DECIMALS) : std::wstring{ NO_VALUE_TEXT });   // 90% 지점
            }
            else   // 옵션 목표가 없거나 모두 달성
            {
                chanceStat.m_sub = std::wstring{ hasOption ? STAT_ALL_REACHED_SUB : STAT_NO_OPTION_SUB };     // 안내
                infusionStat.m_sub = std::wstring{ hasOption ? STAT_ALL_REACHED_SUB : STAT_NO_OPTION_SUB };   // 안내
            }

            InfusionStatText& goldStat{ stats[static_cast<std::size_t>(InfusionStat::STAT_GOLD)] };   // 골드 카드
            goldStat.m_label = total.m_totalGold.has_value() ? std::format(STAT_SELECTED_GOLD_CORE_FORMAT, total.m_partCount) : std::format(STAT_SELECTED_GOLD_FORMAT, total.m_partCount);              // 이름
            goldStat.m_value = FormatStatGold(total.m_totalGold.value_or(total.m_gold));            // 총 골드 (시세 없으면 골드만)
            goldStat.m_sub = std::wstring{ total.m_totalGold.has_value() ? STAT_GOLD_SUB : STAT_GOLD_WITHOUT_CORE };   // 기준 설명 (시세가 없으면 마력핵 값이 빠졌다고 안내)
            goldStat.m_isCaution = !total.m_totalGold.has_value();   // 시세 없으면 주의 색

            InfusionStatText& controllerStat{ stats[static_cast<std::size_t>(InfusionStat::STAT_CONTROLLER)] };   // 제어기 카드
            controllerStat.m_label = std::format(STAT_CONTROLLER_LABEL_FORMAT, total.m_partCount);           // 이름
            controllerStat.m_value = FormatPieces(usesController ? total.m_controllers : 0.0);                   // 제어기 합
            if (!usesController) controllerStat.m_sub = std::wstring{ !hasOption ? STAT_NO_OPTION_SUB : (unreached == 0 ? STAT_ALL_REACHED_SUB : STAT_NO_TRANSMUTE) };   // 안 씀
            else if (total.m_packageMonths > 0.0) controllerStat.m_sub = std::format(STAT_PACKAGE_FORMAT, FormatShortMonths(total.m_packageMonths));   // 기간 (긴 쪽)
            else controllerStat.m_sub = std::wstring{ STAT_OWNED_ENOUGH };   // 보유분으로 충분
            controllerStat.m_isCaution = usesController && total.m_packageMonths >= UNREALISTIC_MONTHS;   // 1년 이상
            display.m_stats = std::move(stats);   // 카드 반영

            // 안내 · 경고 한 줄 (합계 기준)
            const bool isUnrealistic{ hasOption && unreached > 0 && (source.m_plan.m_optionMean >= UNREALISTIC_INFUSIONS || (usesController && total.m_packageMonths >= UNREALISTIC_MONTHS)) };   // 비현실적 목표
            const int relicCount{ total.m_groups[static_cast<std::size_t>(PhaseData::EnchantGroup::GROUP_RELIC)].m_partCount };           // 선택 보구 수
            const int accessoryCount{ total.m_groups[static_cast<std::size_t>(PhaseData::EnchantGroup::GROUP_ACCESSORY)].m_partCount };   // 선택 장신구 수
            if (total.m_partCount == 0) display.m_notice = InfusionNoticeText{ std::wstring{ NOTHING_SELECTED_TEXT }, true };   // 선택 없음
            else if (isUnrealistic && usesController)   // 변성을 써도 어려움
            {
                display.m_notice = InfusionNoticeText{ std::format(CHARACTER_UNREALISTIC_FORMAT, FormatCompact(source.m_plan.m_optionMean, COUNT_DECIMALS), unreached,   // 평균 주입 · 미달성 부위 수
                    FormatNumber(total.m_controllers, COUNT_DECIMALS), FormatYears(total.m_packageMonths)), true };   // 경고
            }
            else if (isUnrealistic)   // 변성 없이 어려움
            {
                display.m_notice = InfusionNoticeText{ std::format(CHARACTER_UNREALISTIC_NO_TRANSMUTE_FORMAT, FormatCompact(source.m_plan.m_optionMean, COUNT_DECIMALS), unreached,   // 변성 없는 평균 · 미달성 부위 수
                    FormatCompact(source.m_plan.m_withTransmuteMean, COUNT_DECIMALS)), true };   // 경고
            }
            else
            {
                display.m_notice = InfusionNoticeText{ std::format(CHARACTER_NOTICE_FORMAT, ToWideMessage(source.m_characterName), total.m_partCount, relicCount, accessoryCount,   // 이름 · 선택 부위 수 (보구 · 장신구)
                    total.m_reachedCount, source.m_request.m_targetPhase), false };   // 안내
            }
            return display;   // 카드 · 안내
        }

        // 수동 입력: 부위당 결과 × 부위 수로 카드 5장 · 안내 한 줄
        [[nodiscard]] InfusionStatsText BuildManualStats(const InfusionDisplaySource& source)
        {
            InfusionStatsText display;   // 결과
            std::array<InfusionStatText, INFUSION_STAT_COUNT> stats{};   // 카드 글자
            const bool hasPhaseSteps{ !source.m_plan.m_phase.m_steps.empty() };   // 올릴 위상이 있는지

            // 위상 카드
            InfusionStatText& phaseStat{ stats[static_cast<std::size_t>(InfusionStat::STAT_PHASE)] };   // 위상 카드
            phaseStat.m_value = hasPhaseSteps ? FormatCount(source.m_plan.m_phase.m_mean, MEAN_DECIMALS) : std::wstring{ STAT_PHASE_DONE_TEXT };   // 평균 또는 "도달"
            phaseStat.m_sub = hasPhaseSteps ? std::format(STAT_PHASE_SUB_FORMAT, FormatNumber(source.m_plan.m_phase.m_ceiling, COUNT_DECIMALS)) : std::wstring{ STAT_PHASE_DONE_SUB };   // 천장

            // 옵션 확률 · 주입 카드
            InfusionStatText& chanceStat{ stats[static_cast<std::size_t>(InfusionStat::STAT_CHANCE)] };       // 확률 카드
            InfusionStatText& infusionStat{ stats[static_cast<std::size_t>(InfusionStat::STAT_INFUSION)] };   // 주입 카드
            if (source.m_plan.m_hasOptionGoal)   // 옵션 목표가 있으면
            {
                chanceStat.m_value = FormatOdds(source.m_plan.m_option.m_successChance);       // "1 / 895,378"
                chanceStat.m_sub = FormatPercent(source.m_plan.m_option.m_successChance);      // "0.000112%"
                infusionStat.m_value = FormatCompactCount(source.m_plan.m_optionMean, MEAN_DECIMALS);   // "89.5만회"
                infusionStat.m_label = std::wstring{ STAT_INFUSION_LABEL };   // 이름
                infusionStat.m_sub = std::format(STAT_QUANTILE_FORMAT,
                    source.m_plan.m_optionMedian.has_value() ? FormatCompact(static_cast<double>(*source.m_plan.m_optionMedian), COUNT_DECIMALS) : std::wstring{ NO_VALUE_TEXT },   // 50% 지점
                    source.m_plan.m_optionUnlucky.has_value() ? FormatCompact(static_cast<double>(*source.m_plan.m_optionUnlucky), COUNT_DECIMALS) : std::wstring{ NO_VALUE_TEXT });   // 90% 지점
            }
            else   // 옵션 목표가 없으면
            {
                chanceStat.m_sub = std::wstring{ STAT_NO_OPTION_SUB };     // 안내 (값은 "-")
                infusionStat.m_sub = std::wstring{ STAT_NO_OPTION_SUB };   // 안내 (값은 "-")
            }

            // 골드 카드
            InfusionStatText& goldStat{ stats[static_cast<std::size_t>(InfusionStat::STAT_GOLD)] };   // 골드 카드
            goldStat.m_value = FormatStatGold(source.m_cost.m_totalGold.value_or(source.m_cost.m_gold));       // 총 골드 (시세 없으면 골드만)
            goldStat.m_sub = std::wstring{ source.m_cost.m_totalGold.has_value() ? STAT_GOLD_SUB : STAT_GOLD_WITHOUT_CORE };   // 기준 설명 (시세가 없으면 마력핵 값이 빠졌다고 안내)
            goldStat.m_isCaution = !source.m_cost.m_totalGold.has_value();   // 시세 없으면 주의 색

            // 제어기 카드
            InfusionStatText& controllerStat{ stats[static_cast<std::size_t>(InfusionStat::STAT_CONTROLLER)] };   // 제어기 카드
            const bool usesController{ Calc::UsesController(source.m_request, source.m_plan.m_hasOptionGoal) };   // 제어기를 쓰는지
            controllerStat.m_value = usesController ? FormatPieces(source.m_cost.m_controllers) : FormatPieces(0.0);   // 평균 제어기
            if (!usesController) controllerStat.m_sub = std::wstring{ source.m_plan.m_hasOptionGoal ? STAT_NO_TRANSMUTE : STAT_NO_OPTION_SUB };   // 안 씀
            else if (source.m_cost.m_packageMonths > 0.0) controllerStat.m_sub = std::format(STAT_PACKAGE_FORMAT, FormatShortMonths(source.m_cost.m_packageMonths));   // 부족분 기간
            else controllerStat.m_sub = std::wstring{ STAT_OWNED_ENOUGH };   // 보유분으로 충분
            controllerStat.m_isCaution = usesController && source.m_cost.m_packageMonths >= UNREALISTIC_MONTHS;   // 1년 이상이면 주의 색

            goldStat.m_label = source.m_cost.m_totalGold.has_value() ? std::format(STAT_GOLD_CORE_LABEL_FORMAT, source.m_request.m_partCount) : std::format(STAT_GOLD_LABEL_FORMAT, source.m_request.m_partCount);              // 골드 카드 이름 (부위 수)
            controllerStat.m_label = std::format(STAT_CONTROLLER_LABEL_FORMAT, source.m_request.m_partCount);  // 제어기 카드 이름 (부위 수)
            display.m_stats = std::move(stats);   // 카드 반영

            // 안내 · 경고 한 줄
            const bool isUnrealistic{ source.m_plan.m_hasOptionGoal && (source.m_plan.m_optionMean >= UNREALISTIC_INFUSIONS || (usesController && source.m_cost.m_packageMonths >= UNREALISTIC_MONTHS)) };   // 비현실적 목표
            if (isUnrealistic && usesController)   // 변성을 쓰는데도 어려움
            {
                display.m_notice = InfusionNoticeText{ std::format(UNREALISTIC_FORMAT, FormatCompact(source.m_plan.m_optionMean, COUNT_DECIMALS), FormatNumber(source.m_cost.m_controllers, COUNT_DECIMALS), FormatYears(source.m_cost.m_packageMonths)), true };   // 경고
            }
            else if (isUnrealistic)   // 변성 없이 어려움
            {
                display.m_notice = InfusionNoticeText{ std::format(UNREALISTIC_NO_TRANSMUTE_FORMAT, FormatCompact(source.m_plan.m_optionMean, COUNT_DECIMALS),   // 변성 없는 평균
                    FormatCompact(source.m_plan.m_withTransmuteMean, COUNT_DECIMALS)), true };   // 경고 (변성을 쓰면 몇 번인지 함께)
            }
            else if (source.m_plan.m_hasOptionGoal && hasPhaseSteps)   // 옵션 · 위상 함께
            {
                display.m_notice = InfusionNoticeText{ std::format(PHASE_DURING_OPTION_FORMAT, FormatNumber(source.m_plan.m_phase.m_mean, MEAN_DECIMALS), source.m_request.m_targetPhase, FormatPercent(source.m_plan.m_phaseFirstChance)), false };   // 안내
            }
            else if (source.m_plan.m_hasOptionGoal)   // 이미 목표 위상
            {
                display.m_notice = InfusionNoticeText{ std::format(PHASE_ALREADY_FORMAT, source.m_request.m_targetPhase), false };   // 안내
            }
            else display.m_notice = InfusionNoticeText{ std::format(PHASE_ONLY_FORMAT, Calc::GetPhaseTransmuteCount(source.m_request)), false };   // 위상만
            return display;   // 카드 · 안내
        }
    }

    // 시세 줄 · 머리말 요약 · 조회 상태
    InfusionSetupText BuildSetup(const InfusionDisplaySource& source)
    {
        InfusionSetupText text;   // 결과
        const bool isCharacter{ source.m_isCharacterMode };   // 캐릭터 기준
        const std::wstring groupName{ Core::TextEncoding::UTF8ToWide(Data::GetGroupName(source.m_request.m_group)) };   // "보구" · "장신구"

        // 시세 줄 (캐릭터 기준이면 두 묶음 모두)
        if (!source.m_hasPriceProvider) text.m_price = InfusionNoticeText{ std::wstring{ PRICE_UNLINKED_TEXT }, true };   // 시세 연결 없음
        else
        {
            std::wstring priceText;   // 시세 글자
            bool isMissing{};         // 하나라도 없으면 주의 색
            for (const PhaseData::EnchantGroup group : GROUP_BY_INDEX)   // 보구 · 장신구
            {
                if (!isCharacter && group != source.m_request.m_group) continue;   // 수동이면 고른 종류만
                const std::wstring name{ Core::TextEncoding::UTF8ToWide(Data::GetGroupName(group)) };   // 묶음 이름
                const std::optional<double> price{ source.m_corePrices[static_cast<std::size_t>(group)] };   // 시세
                if (!priceText.empty()) priceText += LINE_SEPARATOR;          // 사이
                priceText += price.has_value() ? std::format(PRICE_FORMAT, name, FormatNumber(*price, COUNT_DECIMALS)) : std::format(PRICE_EMPTY_FORMAT, name);   // 묶음 시세
                isMissing = isMissing || !price.has_value();   // 시세 없음
            }
            text.m_price = InfusionNoticeText{ std::format(L"{}{}{}", PRICE_TITLE_TEXT, priceText, isMissing ? PRICE_GUIDE_TEXT : std::wstring_view{}), isMissing };   // 반영
        }

        // 조회 줄 상태 (조회 전이면 비워 둠 → 화면 글자 그대로)
        if (source.m_lookupError.has_value()) text.m_lookup = InfusionNoticeText{ std::format(LOOKUP_ERROR_FORMAT, *source.m_lookupError,
            isCharacter ? LOOKUP_ERROR_PREVIOUS_TEXT : LOOKUP_ERROR_MANUAL_TEXT), true };   // 조회 오류
        else if (source.m_hasArmory && source.m_parts.empty()) text.m_lookup = InfusionNoticeText{ std::wstring{ LOOKUP_NO_PART_TEXT }, true };   // 부위 없음
        else if (source.m_hasArmory && !isCharacter) text.m_lookup = InfusionNoticeText{ std::format(LOOKUP_MANUAL_FORMAT, ToWideMessage(source.m_characterName)), false };   // 수동 입력으로 계산 중
        else if (source.m_hasArmory)   // 캐릭터 기준
        {
            const auto noPhaseCount{ std::ranges::count_if(source.m_parts, [](const InfusionArmoryPart& part) { return part.m_phase < PhaseData::MIN_PHASE; }) };   // 위상 정보 없는 부위
            text.m_lookup = InfusionNoticeText{ std::format(LOOKUP_DONE_FORMAT, ToWideMessage(source.m_characterName), ToWideMessage(source.m_className), source.m_parts.size(),   // 이름 · 직업 · 부위 수
                source.m_isAutoSupporter ? std::wstring{ LOOKUP_SUPPORTER_TEXT } : std::wstring{},   // 서포터로 알아봤으면 표시
                noPhaseCount > 0 ? std::format(LOOKUP_NO_PHASE_FORMAT, noPhaseCount) : std::wstring{}), false };   // 이름 · 직업 · 부위 수
        }

        // 노릴 옵션 요약 ("스킬 위력 상급 이상 1줄 이상" · "스킬 위력 외 2종 …" · "옵션 목표 없음")
        std::wstring optionText{ NO_OPTION_TEXT };   // 기본: 옵션 없음
        const std::span<const PhaseData::EnchantKind> kinds{ Data::GetOptionKinds() };   // 확률표 순서
        std::vector<std::wstring> chosen;   // 고른 종류 이름
        for (std::size_t index{}; index < kinds.size() && index < source.m_request.m_kinds.size(); ++index)   // 칸마다
        {
            if (source.m_request.m_kinds[index]) chosen.push_back(GetKindName(kinds[index], source.m_request.m_isSupporter));   // 고른 종류
        }
        if (!chosen.empty())   // 하나라도 골랐으면
        {
            const std::wstring kindText{ chosen.size() == 1 ? chosen.front() : std::format(MORE_KINDS_FORMAT, chosen.front(), chosen.size() - 1) };   // 종류 글자
            optionText = std::format(OPTION_SUMMARY_FORMAT, kindText, FormatGrade(source.m_request.m_minGrade), FormatLines(source.m_request.m_lineCount));   // 종류 · 등급 · 줄 수
        }
        const int phaseTransmutes{ Calc::GetPhaseTransmuteCount(source.m_request) };   // 위상만 올릴 때 변성
        const std::wstring transmuteText{ !chosen.empty() && source.m_request.m_useTransmute ? std::wstring{ TRANSMUTE_ON_TEXT }
            : phaseTransmutes > 0 ? std::format(TRANSMUTE_PHASE_FORMAT, phaseTransmutes) : std::wstring{ TRANSMUTE_OFF_TEXT } };   // 변성
        if (isCharacter)   // 캐릭터 기준: 이름 · 선택 부위 수 · 목표 위상
        {
            text.m_summary = std::format(SUMMARY_FORMAT, ToWideMessage(source.m_characterName), source.m_partTotal.m_partCount, EACH_PART_TEXT, source.m_request.m_targetPhase, optionText, transmuteText);   // 머리말 요약
        }
        else
        {
            text.m_summary = std::format(SUMMARY_FORMAT, groupName, source.m_request.m_partCount, std::to_wstring(source.m_request.m_currentPhase), source.m_request.m_targetPhase, optionText, transmuteText);   // 머리말 요약
        }
        return text;   // 시세 줄 · 조회 상태 · 요약
    }

    // 히어로 · KPI + 안내 · 경고 한 줄
    InfusionStatsText BuildStats(const InfusionDisplaySource& source)
    {
        return source.m_isCharacterMode ? BuildCharacterStats(source) : BuildManualStats(source);   // 캐릭터 기준은 선택 부위 합계로
    }
}
