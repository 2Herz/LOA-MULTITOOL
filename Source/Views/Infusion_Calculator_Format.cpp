module LostArkMultiTool.Views.InfusionCalculatorFormat;  // 마력 주입 계산기 글자 형식 모듈 구현 파일

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.NumberFormat;        // 천 단위 콤마 · 큰 수 줄이기
import LostArkMultiTool.Core.TextEncoding;        // UTF-8 ↔ 화면 글자
import LostArkMultiTool.Models.CombatPhaseData;   // 옵션 이름 · 등급 이름
import LostArkMultiTool.Models.InfusionData;      // 부위 수 · 옵션 종류 순서
import LostArkMultiTool.Services.InfusionCalculator;   // 계산 입력
import LostArkMultiTool.Views.InfusionCalculatorView;  // 화면 입력 상태

namespace LostArkMultiTool::Views::InfusionCalculatorFormat  // 글자 형식 네임스페이스 시작
{
    using Core::NumberFormat::FormatNumber;    // 천 단위 콤마 숫자 (짧게 쓰기)

    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        namespace PhaseData = Models::CombatPhaseData;   // 옵션 종류 · 등급 · 수치 (짧게 쓰기)
        namespace Calc = Services::InfusionCalculator;   // 계산 (짧게 쓰기)
        namespace Data = Models::InfusionData;           // 확률 · 비용 표 (짧게 쓰기)

        // 옵션 종류 짧은 이름 (EnchantKind 순서, 부위 표의 지금 3줄)
        constexpr std::array<std::wstring_view, PhaseData::ENCHANT_KIND_COUNT> SHORT_KIND_NAMES{
            L"스위", L"스피", L"기공", L"힘민지", L"마나", L"물방", L"마방", L"스위 지원", L"스피 지원" };
        constexpr std::wstring_view UNKNOWN_TEXT{ L"?" };               // 종류 · 등급을 모를 때
        constexpr std::wstring_view LINE_FORMAT{ L"{} {}" };            // "스위 최상급"
        constexpr std::wstring_view NO_ENCHANT_TEXT{ L"주입 효과 없음" };   // 줄이 없을 때

        // ===== 목록 번호 ↔ 값 (화면 목록 순서) =====
        constexpr std::array<PhaseData::EnchantGrade, 5> GRADE_BY_INDEX{ PhaseData::EnchantGrade::GRADE_HIGHEST, PhaseData::EnchantGrade::GRADE_HIGH,
            PhaseData::EnchantGrade::GRADE_MIDDLE, PhaseData::EnchantGrade::GRADE_LOW, PhaseData::EnchantGrade::GRADE_LOWEST };   // 0 = 최상급, 1 = 상급 이상 …
        constexpr int LINE_INDEX_OFFSET{ 1 };   // 줄 수 목록 번호 + 1 = 줄 수

        // ===== 숫자 표시 =====
        constexpr double TEN_THOUSAND{ 10'000.0 };          // "만" 단위
        constexpr double HUNDRED_MILLION{ 100'000'000.0 };  // "억" 단위
        constexpr double TRILLION{ 1'000'000'000'000.0 };   // "조" 단위
        constexpr double STAT_GOLD_DETAIL_LIMIT{ 10.0 * TRILLION };   // 골드 카드에서 "n조 n억"으로 쓰는 끝 (이상은 카드에 안 들어가 "38.96조")
        constexpr double LARGE_COUNT_LIMIT{ 10'000'000.0 };   // 개수 · 확률 분수를 이 값부터 "만"으로 짧게 (표 · 카드 칸에 안 들어감)
        constexpr double TABLE_GOLD_LIMIT{ 1'000'000'000.0 };   // 비용 표에서 이 골드부터 짧게 표시
        constexpr double PERCENT_UNIT{ 100.0 };             // 확률 → %
        constexpr double ODDS_DECIMAL_LIMIT{ 100.0 };       // "1 / n"에서 n이 이보다 작으면 소수 한 자리
        constexpr double SMALL_VALUE_LIMIT{ 0.1 };          // 이보다 작은 평균 변성 수는 유효 숫자 기준 자릿수
        constexpr int MIN_PERCENT_DECIMALS{ 2 };     // 확률 % 최소 소수 자리
        constexpr int MAX_PERCENT_DECIMALS{ 10 };    // 확률 % 최대 소수 자리
        constexpr int SIGNIFICANT_EXTRA{ 2 };        // 작은 확률에서 0 다음에 보여 줄 숫자 수
        constexpr double YEAR_MONTHS{ static_cast<double>(Data::MONTHS_PER_YEAR) };   // 개월 → 년

        // ===== 문구 =====
        constexpr std::wstring_view TRILLION_SUFFIX{ L"조" };          // 조 단위 글자
        constexpr std::wstring_view HUNDRED_MILLION_SUFFIX{ L"억" };   // 억 단위 글자
        constexpr std::wstring_view TEN_THOUSAND_SUFFIX{ L"만" };      // 만 단위 글자
        constexpr std::wstring_view COUNT_FORMAT{ L"{}회" };           // 횟수
        constexpr std::wstring_view PIECE_FORMAT{ L"{}개" };           // 개수
        constexpr std::wstring_view GOLD_FORMAT{ L"{} G" };            // 골드
        constexpr std::wstring_view ODDS_FORMAT{ L"1 / {}" };          // 확률 분수
        constexpr std::wstring_view PERCENT_FORMAT{ L"{}%" };          // 퍼센트
        constexpr std::wstring_view GRADE_AT_LEAST_FORMAT{ L"{} 이상" };    // 최상급이 아닌 최소 등급
        constexpr std::wstring_view LINE_AT_LEAST_FORMAT{ L"{}줄 이상" };   // 3줄 미만
        constexpr std::wstring_view LINE_ALL_FORMAT{ L"{}줄 전부" };        // 3줄

        // 비용 표
        constexpr std::wstring_view MONTHS_FORMAT{ L"{}개월" };                     // 개월
        constexpr std::wstring_view MONTHS_YEARS_FORMAT{ L"{}개월 (약 {}년)" };     // 개월 + 년
        constexpr std::wstring_view YEARS_FORMAT{ L"{}년" };                        // 년
        constexpr std::wstring_view NOW_TEXT{ L"바로 가능" };                        // 부족분 없음

        // 수치 표
        constexpr std::wstring_view PLUS_FORMAT{ L"+{}" };                              // + 붙은 수치
        constexpr std::wstring_view PLUS_PERCENT_FORMAT{ L"+{}%" };                     // + 붙은 % 수치

        // 알림
        constexpr std::wstring_view UNKNOWN_ERROR_TEXT{ L"(알 수 없는 오류)" };   // 메시지를 바꿀 수 없을 때

        // 큰 수를 줄이는 단위 (조만 소수 두 자리, 공용 NumberFormat::FormatCompact에 넘김)
        constexpr int COMPACT_DECIMALS{ 1 };     // "89.5만" · "107.4억"
        constexpr int TRILLION_DECIMALS{ 2 };    // "3.90조" (100억 단위까지)
        constexpr std::array<Core::NumberFormat::CompactUnit, 3> COMPACT_UNITS{ {   // 큰 단위부터
            { TRILLION, TRILLION_SUFFIX, TRILLION_DECIMALS },                  // 조
            { HUNDRED_MILLION, HUNDRED_MILLION_SUFFIX, COMPACT_DECIMALS },     // 억
            { TEN_THOUSAND, TEN_THOUSAND_SUFFIX, COMPACT_DECIMALS } } };       // 만

        // 숫자만 있는 글자 → 정수 (비었거나 너무 크면 nullopt)
        [[nodiscard]] std::optional<int> ParseDigits(std::wstring_view text) noexcept
        {
            constexpr int DECIMAL_BASE{ 10 };   // 10진수
            constexpr int MAX_PARSED{ 99'999'999 };   // 이보다 크면 넘침 방지로 멈춤
            if (text.empty()) return std::nullopt;   // 빈 칸
            int value{};   // 읽은 값
            for (const wchar_t character : text)   // 글자마다
            {
                if (character < L'0' || character > L'9') return std::nullopt;   // 숫자가 아니면 읽지 않음
                if (value > MAX_PARSED) return std::nullopt;   // 넘침 방지
                value = value * DECIMAL_BASE + static_cast<int>(character - L'0');   // 한 자리 더하기
            }
            return value;   // 정수
        }

        // 정수 → 칸 글자 (0이면 빈 칸으로 두어 안내 글자 "0"이 보이게)
        [[nodiscard]] std::wstring ToOptionalText(int value)
        {
            return value == 0 ? std::wstring{} : std::to_wstring(value);   // 0 = 빈 칸
        }
    }

    // 예외 메시지(UTF-8) → 화면 문구
    std::wstring ToWideMessage(std::string_view message)
    {
        try
        {
            return Core::TextEncoding::UTF8ToWide(message);   // UTF-8 → 화면 글자
        }
        catch (const std::exception&)
        {
            return std::wstring{ UNKNOWN_ERROR_TEXT };   // 바꿀 수 없으면 기본 문구
        }
    }

    // 큰 수: "3.90조" · "107.4억" · "89.5만" · 그보다 작으면 decimals 자리
    std::wstring FormatCompact(double value, int decimals)
    {
        if (!std::isfinite(value)) return std::wstring{ INFINITE_TEXT };   // 이룰 수 없음
        return Core::NumberFormat::FormatCompact(value, Core::NumberFormat::CompactRule{ .m_units = COMPACT_UNITS }, decimals);   // 조 · 억 · 만 (공용 함수, 규칙만 여기 것)
    }

    // 횟수 "516.1회" (decimals 자리, 무한대면 "계산 불가")
    std::wstring FormatCount(double value, int decimals)
    {
        if (!std::isfinite(value)) return std::wstring{ INFINITE_TEXT };   // 이룰 수 없음
        return std::format(COUNT_FORMAT, FormatNumber(value, decimals));     // 콤마 + "회"
    }

    // 큰 횟수 "89.5만회"
    std::wstring FormatCompactCount(double value, int decimals)
    {
        if (!std::isfinite(value)) return std::wstring{ INFINITE_TEXT };   // 이룰 수 없음
        return std::format(COUNT_FORMAT, FormatCompact(value, decimals));    // 단위 + "회"
    }

    // 개수 "12,968개"
    std::wstring FormatPieces(double value)
    {
        if (!std::isfinite(value)) return std::wstring{ INFINITE_TEXT };   // 이룰 수 없음
        return std::format(PIECE_FORMAT, FormatNumber(value, COUNT_DECIMALS));   // 콤마 + "개"
    }

    // 표 칸용 개수: 칸에 안 들어가는 1천만부터 짧게 "6.6억개" · "5,372.3만개"
    std::wstring FormatTablePieces(double value)
    {
        if (!std::isfinite(value) || value < LARGE_COUNT_LIMIT) return FormatPieces(value);   // 그대로 "8,953,781개"
        return std::format(PIECE_FORMAT, FormatCompact(value, COUNT_DECIMALS));   // 단위 + "개"
    }

    // 골드 "2,686,134 G" (decimals 0)
    std::wstring FormatGold(double value)
    {
        if (!std::isfinite(value)) return std::wstring{ INFINITE_TEXT };   // 이룰 수 없음
        return std::format(GOLD_FORMAT, FormatNumber(value, COUNT_DECIMALS));   // 콤마 + " G"
    }

    // 골드 짧게 "107.4억 G"
    std::wstring FormatCompactGold(double value)
    {
        if (!std::isfinite(value)) return std::wstring{ INFINITE_TEXT };   // 이룰 수 없음
        return std::format(GOLD_FORMAT, FormatCompact(value, COUNT_DECIMALS));   // 단위 + " G"
    }

    // 총 골드 카드 "3조 8,961억 G" (1조 미만 · 10조 이상은 짧은 글자 하나로)
    std::wstring FormatStatGold(double value)
    {
        if (!std::isfinite(value) || value < TRILLION || value >= STAT_GOLD_DETAIL_LIMIT) return FormatCompactGold(value);   // "107.4억 G" · "38.96조 G"
        const double hundredMillions{ std::round(value / HUNDRED_MILLION) };          // 억 단위로 반올림
        const double unitsPerTrillion{ TRILLION / HUNDRED_MILLION };                  // 1조 = 10,000억
        const double trillions{ std::floor(hundredMillions / unitsPerTrillion) };     // 조
        const double rest{ hundredMillions - trillions * unitsPerTrillion };          // 나머지 억
        std::wstring text{ FormatNumber(trillions, COUNT_DECIMALS) + std::wstring{ TRILLION_SUFFIX } };   // "3조"
        if (rest > 0.0) text += L" " + FormatNumber(rest, COUNT_DECIMALS) + std::wstring{ HUNDRED_MILLION_SUFFIX };   // " 8,961억"
        return std::format(GOLD_FORMAT, text);   // + " G"
    }

    // 확률 % (작은 확률은 0 다음 유효 숫자 두 자리까지: 0.000112%)
    std::wstring FormatPercent(double probability)
    {
        const double percent{ probability * PERCENT_UNIT };   // % 값
        int decimals{ MIN_PERCENT_DECIMALS };                  // 기본 소수 자리
        if (percent > 0.0 && percent < 1.0)   // 1% 미만이면 자릿수를 늘림
        {
            decimals = std::clamp(static_cast<int>(std::ceil(-std::log10(percent))) + SIGNIFICANT_EXTRA, MIN_PERCENT_DECIMALS, MAX_PERCENT_DECIMALS);   // 0 다음 숫자 두 개
        }
        return std::format(PERCENT_FORMAT, FormatNumber(percent, decimals));   // "n.nn%"
    }

    // 작은 평균 (0.00241 · 2.37)
    std::wstring FormatSmall(double value)
    {
        int decimals{ RATE_DECIMALS };   // 기본 두 자리
        if (value > 0.0 && value < SMALL_VALUE_LIMIT)   // 0.1 미만이면 자릿수를 늘림
        {
            decimals = std::clamp(static_cast<int>(std::ceil(-std::log10(value))) + SIGNIFICANT_EXTRA, RATE_DECIMALS, MAX_PERCENT_DECIMALS);   // 0 다음 숫자 두세 개
        }
        return FormatNumber(value, decimals);   // 콤마 숫자
    }

    // 확률 분수 "1 / 895,378" (1천만부터 "1 / 6,596만")
    std::wstring FormatOdds(double probability)
    {
        if (!(probability > 0.0)) return std::wstring{ INFINITE_TEXT };   // 확률 0
        const double inverse{ 1.0 / probability };   // 평균 시도 수
        if (inverse >= LARGE_COUNT_LIMIT) return std::format(ODDS_FORMAT, FormatNumber(inverse / TEN_THOUSAND, COUNT_DECIMALS) + std::wstring{ TEN_THOUSAND_SUFFIX });   // 카드에 들어가게 만 단위
        return std::format(ODDS_FORMAT, FormatNumber(inverse, inverse < ODDS_DECIMAL_LIMIT ? MEAN_DECIMALS : COUNT_DECIMALS));   // 작은 값은 소수 한 자리
    }

    // 개월 "145개월 (약 12.1년)" (0이면 "바로 가능")
    std::wstring FormatMonths(double months)
    {
        if (!std::isfinite(months)) return std::wstring{ INFINITE_TEXT };   // 이룰 수 없음
        if (months <= 0.0) return std::wstring{ NOW_TEXT };                  // 부족분 없음
        const double wholeMonths{ std::ceil(months) };                       // 달은 올림 (한 달 단위로 삼)
        if (wholeMonths < YEAR_MONTHS) return std::format(MONTHS_FORMAT, FormatNumber(wholeMonths, COUNT_DECIMALS));   // 1년 미만
        return std::format(MONTHS_YEARS_FORMAT, FormatNumber(wholeMonths, COUNT_DECIMALS), FormatNumber(months / YEAR_MONTHS, MEAN_DECIMALS));   // 개월 + 년
    }

    // 년 "36.0년" (0이면 "바로 가능")
    std::wstring FormatYears(double months)
    {
        if (!std::isfinite(months)) return std::wstring{ INFINITE_TEXT };   // 이룰 수 없음
        if (months <= 0.0) return std::wstring{ NOW_TEXT };                  // 부족분 없음
        return std::format(YEARS_FORMAT, FormatNumber(months / YEAR_MONTHS, MEAN_DECIMALS));   // 년
    }

    // 좁은 칸용 기간: 1년 미만 "7개월", 이상 "10.3년"
    std::wstring FormatShortMonths(double months)
    {
        return std::isfinite(months) && std::ceil(months) >= YEAR_MONTHS ? FormatYears(months) : FormatMonths(months);   // 1년부터는 년만
    }

    // 비용 표 골드: 전체 숫자, 칸에 안 들어가는 10억부터는 짧게
    std::wstring FormatTableGold(double value)
    {
        return std::isfinite(value) && value >= TABLE_GOLD_LIMIT ? FormatCompactGold(value) : FormatGold(value);   // "129,136,693 G" · "12.9억 G"
    }

    // 옵션 종류 → 화면 이름 (서포터면 지원 이름)
    std::wstring GetKindName(PhaseData::EnchantKind kind, bool isSupporter)
    {
        const PhaseData::EnchantKind shown{ isSupporter ? Data::ToSupportKind(kind) : kind };   // 보여 줄 종류
        return Core::TextEncoding::UTF8ToWide(PhaseData::GetEnchantKindName(shown));           // UTF-8 이름 → 화면 글자
    }

    // 옵션 종류 → 짧은 이름 ("스위" · 서포터면 "스위 지원")
    std::wstring GetShortKindName(PhaseData::EnchantKind kind, bool isSupporter)
    {
        const std::size_t index{ static_cast<std::size_t>(isSupporter ? Data::ToSupportKind(kind) : kind) };   // 보여 줄 종류 번호
        return std::wstring{ index < SHORT_KIND_NAMES.size() ? SHORT_KIND_NAMES[index] : UNKNOWN_TEXT };        // 범위 밖이면 "?" (경계 검사)
    }

    // 옵션 수치 → "+2.17%" · "+4,712"
    std::wstring FormatEnchantValue(PhaseData::EnchantKind kind, double value)
    {
        if (PhaseData::IsEnchantPercentKind(kind)) return std::format(PLUS_PERCENT_FORMAT, FormatNumber(value, PERCENT_VALUE_DECIMALS));   // % 옵션
        return std::format(PLUS_FORMAT, FormatNumber(value, COUNT_DECIMALS));   // 정수 옵션
    }

    // 최소 등급 글자 ("최상급" · "상급 이상")
    std::wstring FormatGrade(PhaseData::EnchantGrade grade)
    {
        const std::wstring name{ Core::TextEncoding::UTF8ToWide(PhaseData::GetEnchantGradeName(grade)) };   // 등급 이름
        return grade == PhaseData::EnchantGrade::GRADE_HIGHEST ? name : std::format(GRADE_AT_LEAST_FORMAT, name);   // 최상급이 아니면 "이상"
    }

    // 줄 수 글자 ("1줄 이상" · "3줄 전부")
    std::wstring FormatLines(int lineCount)
    {
        return lineCount >= Data::LINE_COUNT ? std::format(LINE_ALL_FORMAT, lineCount) : std::format(LINE_AT_LEAST_FORMAT, lineCount);   // 3줄 = 전부
    }

    // 저장된 입력 → 화면 입력 상태
    InfusionInputState ToInputState(const Calc::InfusionRequest& request, bool useCharacter)
    {
        InfusionInputState input;   // 결과
        input.m_useCharacter = useCharacter;   // 캐릭터 기준 계산
        const auto groupFound{ std::ranges::find(GROUP_BY_INDEX, request.m_group) };   // 부위 종류 목록 번호
        input.m_groupIndex = groupFound == GROUP_BY_INDEX.end() ? 0 : static_cast<std::size_t>(groupFound - GROUP_BY_INDEX.begin());   // 없으면 0
        input.m_partCount = std::to_wstring(request.m_partCount);        // 부위 수
        input.m_currentPhase = std::to_wstring(request.m_currentPhase);  // 현재 위상
        input.m_currentExp = ToOptionalText(request.m_currentExp);       // 경험치 (0이면 빈 칸)
        input.m_targetPhase = std::to_wstring(request.m_targetPhase);    // 목표 위상
        for (std::size_t index{}; index < input.m_kinds.size() && index < request.m_kinds.size(); ++index) input.m_kinds[index] = request.m_kinds[index];   // 종류
        const auto gradeFound{ std::ranges::find(GRADE_BY_INDEX, request.m_minGrade) };   // 최소 등급 목록 번호
        input.m_gradeIndex = gradeFound == GRADE_BY_INDEX.end() ? 0 : static_cast<std::size_t>(gradeFound - GRADE_BY_INDEX.begin());   // 없으면 최상급
        input.m_lineIndex = static_cast<std::size_t>(std::max(0, request.m_lineCount - LINE_INDEX_OFFSET));   // 줄 수 − 1
        input.m_useTransmute = request.m_useTransmute;                          // 변성
        input.m_phaseTransmuteIndex = static_cast<std::size_t>(std::max(0, request.m_phaseTransmuteCount));   // 위상만 올릴 때 변성 (칸 번호 = 횟수)
        input.m_ownedRelic = ToOptionalText(request.m_ownedControllers[static_cast<std::size_t>(PhaseData::EnchantGroup::GROUP_RELIC)]);           // 보유 보구 제어기 (0이면 빈 칸)
        input.m_ownedAccessory = ToOptionalText(request.m_ownedControllers[static_cast<std::size_t>(PhaseData::EnchantGroup::GROUP_ACCESSORY)]);   // 보유 장신구 제어기
        input.m_isSupporter = request.m_isSupporter;                            // 서포터
        return input;   // 화면 입력 상태
    }

    // 화면 입력 상태 → 계산 입력 (빈 칸은 기본값, 범위는 Normalize가 맞춤)
    Calc::InfusionRequest ToRequest(const InfusionInputState& input)
    {
        Calc::InfusionRequest request;   // 결과
        request.m_group = GROUP_BY_INDEX[std::min(input.m_groupIndex, GROUP_BY_INDEX.size() - 1)];   // 부위 종류 (범위 밖이면 마지막)
        request.m_partCount = ParseDigits(input.m_partCount).value_or(Data::GetSlotCount(request.m_group));   // 부위 수 (비면 한 캐릭터 부위 수)
        request.m_currentPhase = ParseDigits(input.m_currentPhase).value_or(PhaseData::MIN_PHASE);           // 현재 위상 (비면 1)
        request.m_currentExp = ParseDigits(input.m_currentExp).value_or(0);                                  // 경험치 (비면 0)
        request.m_targetPhase = ParseDigits(input.m_targetPhase).value_or(PhaseData::MAX_PHASE);             // 목표 위상 (비면 11)
        for (std::size_t index{}; index < request.m_kinds.size() && index < input.m_kinds.size(); ++index) request.m_kinds[index] = input.m_kinds[index];   // 종류
        request.m_minGrade = GRADE_BY_INDEX[std::min(input.m_gradeIndex, GRADE_BY_INDEX.size() - 1)];        // 최소 등급
        request.m_lineCount = static_cast<int>(input.m_lineIndex) + LINE_INDEX_OFFSET;                       // 줄 수
        request.m_useTransmute = input.m_useTransmute;                                                       // 변성
        request.m_phaseTransmuteCount = static_cast<int>(input.m_phaseTransmuteIndex);                       // 위상만 올릴 때 변성 (칸 번호 = 횟수)
        request.m_ownedControllers[static_cast<std::size_t>(PhaseData::EnchantGroup::GROUP_RELIC)] = ParseDigits(input.m_ownedRelic).value_or(0);           // 보유 보구 제어기 (비면 0)
        request.m_ownedControllers[static_cast<std::size_t>(PhaseData::EnchantGroup::GROUP_ACCESSORY)] = ParseDigits(input.m_ownedAccessory).value_or(0);   // 보유 장신구 제어기 (비면 0)
        request.m_isSupporter = input.m_isSupporter;                                                         // 서포터
        return Calc::Normalize(request);   // 범위 안으로
    }

    // 체크 상자 글자 (확률표 순서 딜러 이름)
    std::array<std::wstring, INFUSION_KIND_BOX_COUNT> MakeKindNames()
    {
        std::array<std::wstring, INFUSION_KIND_BOX_COUNT> names;   // 결과
        const std::span<const PhaseData::EnchantKind> kinds{ Data::GetOptionKinds() };   // 확률표 순서
        for (std::size_t index{}; index < names.size() && index < kinds.size(); ++index) names[index] = GetKindName(kinds[index], false);   // 딜러 이름
        return names;   // 이름 목록
    }

    // 서포터 체크 상자 글자 (스킬 위력 지원 · 스킬 피해 지원)
    std::array<std::wstring, INFUSION_SUPPORT_BOX_COUNT> MakeSupportNames()
    {
        std::array<std::wstring, INFUSION_SUPPORT_BOX_COUNT> names;   // 결과
        const std::span<const PhaseData::EnchantKind> kinds{ Data::GetOptionKinds() };   // 확률표 순서 (앞 두 개 = 스킬 위력 · 스킬 피해)
        for (std::size_t index{}; index < names.size() && index < kinds.size(); ++index) names[index] = GetKindName(kinds[index], true);   // 지원 이름
        return names;   // 이름 목록
    }

    // 지금 3줄 → 표시 글자 ("스위 최상급 · 마나 하급 · 물방 중급")
    std::wstring FormatCurrentLines(std::span<const Calc::CurrentLine> lines)
    {
        if (lines.empty()) return std::wstring{ NO_ENCHANT_TEXT };   // 줄 없음
        std::wstring text;   // 결과
        for (const Calc::CurrentLine& line : lines)   // 줄마다
        {
            const std::size_t kindIndex{ line.m_kind.has_value() ? static_cast<std::size_t>(*line.m_kind) : SHORT_KIND_NAMES.size() };   // 종류 칸 (모르면 범위 밖)
            const std::wstring kindName{ kindIndex < SHORT_KIND_NAMES.size() ? SHORT_KIND_NAMES[kindIndex] : UNKNOWN_TEXT };   // 짧은 종류 이름
            const std::wstring gradeName{ line.m_grade.has_value() ? Core::TextEncoding::UTF8ToWide(PhaseData::GetEnchantGradeName(*line.m_grade)) : std::wstring{ UNKNOWN_TEXT } };   // 등급 이름
            if (!text.empty()) text += LINE_SEPARATOR;   // 줄 사이
            text += std::format(LINE_FORMAT, kindName, gradeName);   // "스위 최상급"
        }
        return text;   // 표시 글자
    }
}
