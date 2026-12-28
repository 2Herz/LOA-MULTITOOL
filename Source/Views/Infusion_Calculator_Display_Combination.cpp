module LostArkMultiTool.Views.InfusionCalculatorDisplay;  // 마력 주입 계산기 표시 모듈 구현: 줄별 기댓값 · 등급 조합 표

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.TextEncoding;        // UTF-8 ↔ 화면 글자
import LostArkMultiTool.Models.CombatPhaseData;   // 등급 이름 · 묶음
import LostArkMultiTool.Models.InfusionData;      // 옵션 종류 순서 · 변성 최대 횟수
import LostArkMultiTool.Services.InfusionCombination;      // 조합 계산 결과
import LostArkMultiTool.Views.InfusionCalculatorFormat;    // 숫자 · 옵션 글자
import LostArkMultiTool.Views.InfusionCalculatorView;      // 화면에 넘길 글자

namespace LostArkMultiTool::Views  // 화면 네임스페이스 시작
{
    using namespace InfusionCalculatorFormat;   // 글자 형식 함수 · 함께 쓰는 상수

    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        namespace PhaseData = Models::CombatPhaseData;          // 등급 · 묶음 (짧게 쓰기)
        namespace Data = Models::InfusionData;                  // 옵션 종류 (짧게 쓰기)
        namespace Combination = Services::InfusionCombination;  // 조합 계산 (짧게 쓰기)

        // ===== 문구 =====
        constexpr std::wstring_view GUIDE_TRANSMUTE_FORMAT{ L"부위 1개 · 옵션만 (위상 제외) · 변성 최대 {}회" };   // 계산 기준 (변성 사용)
        constexpr std::wstring_view GUIDE_PLAIN_TEXT{ L"부위 1개 · 옵션만 (위상 제외) · 변성 없음" };              // 계산 기준 (변성 안 씀)
        constexpr std::wstring_view GRADE_TITLE_FORMAT{ L"등급 조합 · {}" };              // 등급 카드 제목
        constexpr std::wstring_view GRADE_EMPTY_TITLE{ L"등급 조합" };                    // 고른 옵션이 없을 때 제목
        constexpr std::wstring_view GRADE_FOOTER_TEXT{ L"행을 누르면 위 수치가 그 등급으로 바뀌어요." };   // 등급 표 안내
        constexpr std::wstring_view NO_KIND_TEXT{ L"줄별 기댓값에서 옵션을 고르면 모든 수치 조합이 나와요." };   // 고른 옵션이 없음
        constexpr std::wstring_view PRICE_MISSING_TEXT{ L"마력핵 시세가 없어 색이 다른 골드는 주입 골드만 넣은 값이에요." };   // 시세 없음
        constexpr std::wstring_view KIND_SEPARATOR{ L" + " };           // 종류 사이
        constexpr std::wstring_view REPEAT_FORMAT{ L"{} ×{}" };          // 같은 종류 여러 줄 ("스킬 위력 ×2")
        constexpr std::wstring_view LINE_GOAL_FORMAT{ L"{} {}" };        // "스위 최상급"

        // 값 하나 (글자 + 주의 색 여부)
        struct ValueText
        {
            std::wstring m_text;   // 글자
            bool m_isCaution{};    // 시세가 없는 골드
        };

        // 묶음 하나의 골드 글자 ("107.4억 G")
        [[nodiscard]] ValueText FormatGroupGold(const Combination::CombinationChance& chance, PhaseData::EnchantGroup group, const InfusionCombinationSource& source)
        {
            const Combination::CombinationCost cost{ Combination::CalculateCost(chance, group, source.m_corePrices[static_cast<std::size_t>(group)]) };   // 골드
            return ValueText{ FormatCompactGold(cost.m_gold), cost.m_isPriceMissing };   // 짧은 골드
        }

        // 50% · 90% 지점 글자 (이룰 수 없으면 "-")
        [[nodiscard]] std::wstring FormatPoint(const std::optional<std::int64_t>& point)
        {
            return point.has_value() ? FormatCompactCount(static_cast<double>(*point), COUNT_DECIMALS) : std::wstring{ NO_VALUE_TEXT };   // "62.1만회"
        }

        // 종류 조합 이름 ("스킬 위력 ×2 + 최대 마나", 종류 번호는 정렬돼 있음)
        [[nodiscard]] std::wstring FormatKinds(std::span<const std::size_t> kinds, bool isSupporter)
        {
            std::wstring text;   // 이름
            for (std::size_t index{}; index < kinds.size();)   // 같은 종류 묶음마다
            {
                std::size_t end{ index };   // 같은 종류가 끝나는 곳
                while (end < kinds.size() && kinds[end] == kinds[index]) ++end;   // 같은 종류 세기
                const std::wstring name{ GetKindName(Data::GetOptionKinds()[kinds[index]], isSupporter) };   // 종류 이름
                if (!text.empty()) text += KIND_SEPARATOR;   // 구분
                text += end - index > 1 ? std::format(REPEAT_FORMAT, name, end - index) : name;   // 여러 줄이면 ×N
                index = end;   // 다음 종류
            }
            return text;   // 조합 이름
        }

        // 줄별 등급 이름 ("스위 최상급 · 스피 중급")
        [[nodiscard]] std::wstring FormatGoals(std::span<const Combination::LineGoal> goals, bool isSupporter)
        {
            std::wstring text;   // 이름
            for (const Combination::LineGoal& goal : goals)   // 줄마다
            {
                if (!text.empty()) text += LINE_SEPARATOR;   // 구분
                text += std::format(LINE_GOAL_FORMAT, GetShortKindName(Data::GetOptionKinds()[goal.m_kindIndex], isSupporter),   // 짧은 종류 이름
                    Core::TextEncoding::UTF8ToWide(PhaseData::GetEnchantGradeName(goal.m_minGrade)));   // 등급
            }
            return text;   // 줄별 등급
        }
    }

    // 고른 세 줄의 기댓값 (모두 상관없음이면 값 없이 안내만)
    InfusionLineResult BuildLineResult(const InfusionCombinationSource& source, const Combination::CombinationChance* chance)
    {
        InfusionLineResult result;   // 결과
        result.m_guide = source.m_useTransmute ? std::format(GUIDE_TRANSMUTE_FORMAT, Data::MAX_TRANSMUTE_COUNT) : std::wstring{ GUIDE_PLAIN_TEXT };   // 계산 기준
        if (chance == nullptr) return result;   // 고른 옵션 없음
        result.m_hasGoal = true;   // 값 표시
        const auto setValue{ [&result](InfusionLineStat stat, ValueText value)   // 칸 하나 채우기
        {
            const std::size_t index{ static_cast<std::size_t>(stat) };   // 칸 번호
            result.m_values[index] = std::move(value.m_text);            // 글자
            result.m_isCaution[index] = value.m_isCaution;               // 주의 색
            if (value.m_isCaution) result.m_notice = PRICE_MISSING_TEXT; // 시세 안내
        } };
        setValue(InfusionLineStat::LINE_CHANCE, ValueText{ FormatPercent(chance->m_successChance) });             // 1회 확률
        setValue(InfusionLineStat::LINE_MEAN, ValueText{ FormatCompactCount(chance->m_mean, MEAN_DECIMALS) });    // 평균 주입
        setValue(InfusionLineStat::LINE_MEDIAN, ValueText{ FormatPoint(chance->m_median) });                      // 50% 지점
        setValue(InfusionLineStat::LINE_UNLUCKY, ValueText{ FormatPoint(chance->m_unlucky) });                    // 90% 지점
        setValue(InfusionLineStat::LINE_ACCESSORY_GOLD, FormatGroupGold(*chance, PhaseData::EnchantGroup::GROUP_ACCESSORY, source));   // 장신구 골드
        setValue(InfusionLineStat::LINE_RELIC_GOLD, FormatGroupGold(*chance, PhaseData::EnchantGroup::GROUP_RELIC, source));           // 보구 골드
        setValue(InfusionLineStat::LINE_CONTROLLER, ValueText{ FormatTablePieces(chance->m_controllers) });       // 제어기
        return result;   // 카드 글자
    }

    // 등급 조합 표: 고른 옵션들의 모든 수치 조합
    InfusionCombinationTable BuildGradeTable(const InfusionCombinationSource& source, std::span<const std::size_t> kinds,
        std::span<const std::vector<Combination::LineGoal>> goals, std::span<const Combination::CombinationChance> chances)
    {
        InfusionCombinationTable table;   // 결과
        table.m_title = kinds.empty() ? std::wstring{ GRADE_EMPTY_TITLE } : std::format(GRADE_TITLE_FORMAT, FormatKinds(kinds, source.m_isSupporter));   // 제목
        table.m_footer = kinds.empty() ? NO_KIND_TEXT : GRADE_FOOTER_TEXT;   // 안내
        table.m_rows.reserve(goals.size());   // 조합 수만큼
        for (std::size_t index{}; index < goals.size() && index < chances.size(); ++index)   // 등급 조합마다
        {
            const Combination::CombinationChance& chance{ chances[index] };   // 기댓값
            std::array<ValueText, INFUSION_COMBINATION_VALUE_COUNT> values{ { { FormatPercent(chance.m_successChance) }, { FormatCompactCount(chance.m_mean, MEAN_DECIMALS) },   // 확률 · 평균
                FormatGroupGold(chance, PhaseData::EnchantGroup::GROUP_ACCESSORY, source), FormatGroupGold(chance, PhaseData::EnchantGroup::GROUP_RELIC, source),               // 장신구 · 보구 골드
                { FormatTablePieces(chance.m_controllers) } } };   // 제어기
            InfusionCombinationRow row;   // 행
            row.m_name = FormatGoals(goals[index], source.m_isSupporter);   // 줄별 등급
            for (std::size_t column{}; column < values.size(); ++column)    // 값마다
            {
                row.m_values[column] = std::move(values[column].m_text);     // 글자
                row.m_isCaution[column] = values[column].m_isCaution;        // 주의 색
                if (values[column].m_isCaution) table.m_footer = PRICE_MISSING_TEXT;   // 시세 안내
            }
            table.m_rows.push_back(std::move(row));   // 추가
        }
        return table;   // 등급 표
    }
}
