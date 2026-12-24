module LostArkMultiTool.Views.InfusionCalculatorManager;  // 마력 주입 계산기 매니저 모듈 구현 파일

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.AppLogger;     // 종료 중 저장 실패 기록
import LostArkMultiTool.Core.Input;         // 입력 모듈
import LostArkMultiTool.Core.Notifier;      // 알림 (저장 오류 · 불러오기 경고)
import LostArkMultiTool.Core.NumberFormat;  // 천 단위 콤마 숫자
import LostArkMultiTool.Core.Platform;      // 플랫폼 (화면 생성)
import LostArkMultiTool.Core.Renderer;      // 렌더러
import LostArkMultiTool.Core.TextEncoding;  // UTF-8 ↔ 화면 글자
import LostArkMultiTool.Core.ToolContext;   // 공용 서비스 묶음
import LostArkMultiTool.Models.CombatPhaseData;   // 옵션 이름 · 수치 (GetEnchantValue) · 위상 기본 효과
import LostArkMultiTool.Models.InfusionData;      // 1회 비용 · 패키지 · 부위 수
import LostArkMultiTool.Services.InfusionCalculator;       // 계산
import LostArkMultiTool.Services.InfusionCalculatorStore;  // 저장
import LostArkMultiTool.Views.InfusionCalculatorView;      // 화면
import LostArkMultiTool.Views.MaterialPriceProvider;       // 마력핵 시세

namespace LostArkMultiTool::Views  // 화면 네임스페이스 시작
{
    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        namespace PhaseData = Models::CombatPhaseData;          // 옵션 종류 · 등급 · 수치 (짧게 쓰기)
        namespace Data = Models::InfusionData;                  // 확률 · 비용 표 (짧게 쓰기)
        namespace Calc = Services::InfusionCalculator;          // 계산 (짧게 쓰기)
        using Core::NumberFormat::FormatNumber;                 // 천 단위 콤마 숫자 (짧게 쓰기)

        constexpr std::wstring_view TAB_TITLE{ L"마력 주입 계산기" };   // 탭 제목 (왼쪽 메뉴 · 도구 검색 키워드)

        // ===== 저장 =====
        constexpr double SAVE_DELAY_SECONDS{ 1.0 };   // 마지막 입력 뒤 이만큼 입력이 없으면 저장 (글자마다 파일을 쓰지 않게)

        // ===== 목록 번호 ↔ 값 (화면 목록 순서) =====
        constexpr std::array<PhaseData::EnchantGroup, 2> GROUP_BY_INDEX{ PhaseData::EnchantGroup::GROUP_RELIC, PhaseData::EnchantGroup::GROUP_ACCESSORY };   // 0 = 보구, 1 = 장신구
        constexpr std::array<PhaseData::EnchantGrade, 5> GRADE_BY_INDEX{ PhaseData::EnchantGrade::GRADE_HIGHEST, PhaseData::EnchantGrade::GRADE_HIGH,
            PhaseData::EnchantGrade::GRADE_MIDDLE, PhaseData::EnchantGrade::GRADE_LOW, PhaseData::EnchantGrade::GRADE_LOWEST };   // 0 = 최상급, 1 = 상급 이상 …
        constexpr int LINE_INDEX_OFFSET{ 1 };   // 줄 수 목록 번호 + 1 = 줄 수

        // ===== 숫자 표시 =====
        constexpr double TEN_THOUSAND{ 10'000.0 };          // "만" 단위
        constexpr double HUNDRED_MILLION{ 100'000'000.0 };  // "억" 단위
        constexpr double PERCENT_UNIT{ 100.0 };             // 확률 → %
        constexpr double PROBABILITY_UNIT{ static_cast<double>(Data::PROBABILITY_SCALE) };   // 만분율 → 확률
        constexpr double ODDS_DECIMAL_LIMIT{ 100.0 };       // "1 / n"에서 n이 이보다 작으면 소수 한 자리
        constexpr double SMALL_VALUE_LIMIT{ 0.1 };          // 이보다 작은 평균 변성 수는 유효 숫자 기준 자릿수
        constexpr int COUNT_DECIMALS{ 0 };       // 정수 개수
        constexpr int MEAN_DECIMALS{ 1 };        // 평균 횟수
        constexpr int COMPACT_DECIMALS{ 1 };     // "89.5만"
        constexpr int RATE_DECIMALS{ 2 };        // 즉시 상승 확률 · 평균 변성 기본
        constexpr int PERCENT_VALUE_DECIMALS{ 2 };   // % 옵션 수치 (n.nn%)
        constexpr int MIN_PERCENT_DECIMALS{ 2 };     // 확률 % 최소 소수 자리
        constexpr int MAX_PERCENT_DECIMALS{ 10 };    // 확률 % 최대 소수 자리
        constexpr int SIGNIFICANT_EXTRA{ 2 };        // 작은 확률에서 0 다음에 보여 줄 숫자 수
        constexpr double YEAR_MONTHS{ static_cast<double>(Data::MONTHS_PER_YEAR) };   // 개월 → 년

        // ===== 비현실적인 목표 기준 =====
        constexpr double UNREALISTIC_INFUSIONS{ 10'000.0 };   // 부위당 옵션 평균 주입이 이 이상이면 경고
        constexpr double UNREALISTIC_MONTHS{ 12.0 };          // 월 패키지로 모으는 데 1년 이상이면 경고

        // ===== 문구 =====
        constexpr std::wstring_view HUNDRED_MILLION_SUFFIX{ L"억" };   // 억 단위 글자
        constexpr std::wstring_view TEN_THOUSAND_SUFFIX{ L"만" };      // 만 단위 글자
        constexpr std::wstring_view COUNT_FORMAT{ L"{}회" };           // 횟수
        constexpr std::wstring_view PIECE_FORMAT{ L"{}개" };           // 개수
        constexpr std::wstring_view GOLD_FORMAT{ L"{} G" };            // 골드
        constexpr std::wstring_view ODDS_FORMAT{ L"1 / {}" };          // 확률 분수
        constexpr std::wstring_view PERCENT_FORMAT{ L"{}%" };          // 퍼센트
        constexpr std::wstring_view NO_VALUE_TEXT{ L"-" };             // 값 없음
        constexpr std::wstring_view INFINITE_TEXT{ L"계산 불가" };      // 무한대 (이룰 수 없는 목표)
        constexpr std::wstring_view PRICE_MISSING_TEXT{ L"시세 없음" }; // 마력핵 시세가 아직 없음
        constexpr std::wstring_view PRICE_FORMAT{ L"{} 마력핵 {} G · 귀속재료 계산기 시세" };   // 시세 줄 (시세 있음)
        constexpr std::wstring_view PRICE_EMPTY_FORMAT{ L"{} 마력핵 시세 없음 · [시세 갱신]을 누르면 귀속재료 계산기 시세를 받아요" };   // 시세 줄 (시세 없음)
        constexpr std::wstring_view PRICE_UNLINKED_TEXT{ L"시세 연결 없음 · 골드만 계산해요" };   // 시세 제공자가 없을 때
        constexpr std::wstring_view SUMMARY_FORMAT{ L"{} {}부위 · {} → {}위상 · {} · {}" };   // 입력 카드 머리말 요약
        constexpr std::wstring_view TRANSMUTE_ON_TEXT{ L"변성 3회" };   // 요약: 변성 사용
        constexpr std::wstring_view TRANSMUTE_OFF_TEXT{ L"변성 안 씀" }; // 요약: 변성 안 씀
        constexpr std::wstring_view NO_OPTION_TEXT{ L"옵션 목표 없음" }; // 요약: 옵션 없음
        constexpr std::wstring_view OPTION_SUMMARY_FORMAT{ L"{} {} {}" };   // 요약: 종류 · 등급 · 줄 수
        constexpr std::wstring_view MORE_KINDS_FORMAT{ L"{} 외 {}종" };     // 종류가 여러 개
        constexpr std::wstring_view GRADE_AT_LEAST_FORMAT{ L"{} 이상" };    // 최상급이 아닌 최소 등급
        constexpr std::wstring_view LINE_AT_LEAST_FORMAT{ L"{}줄 이상" };   // 3줄 미만
        constexpr std::wstring_view LINE_ALL_FORMAT{ L"{}줄 전부" };        // 3줄

        // 통계 카드
        constexpr std::wstring_view STAT_PHASE_SUB_FORMAT{ L"천장 {}회" };        // 위상 카드 작은 글자
        constexpr std::wstring_view STAT_PHASE_DONE_TEXT{ L"도달" };              // 이미 목표 위상
        constexpr std::wstring_view STAT_PHASE_DONE_SUB{ L"이미 목표 위상" };     // 이미 목표 위상 작은 글자
        constexpr std::wstring_view STAT_NO_OPTION_SUB{ L"옵션 목표 없음" };      // 옵션 목표가 없을 때
        constexpr std::wstring_view STAT_QUANTILE_FORMAT{ L"50% {} · 90% {}" };    // 주입 카드 작은 글자
        constexpr std::wstring_view STAT_GOLD_LABEL_FORMAT{ L"총 골드 · {}부위" };       // 골드 카드 이름
        constexpr std::wstring_view STAT_CONTROLLER_LABEL_FORMAT{ L"마력 제어기 · {}부위" };   // 제어기 카드 이름
        constexpr std::wstring_view STAT_GOLD_WITH_CORE{ L"마력핵 포함" };         // 골드 카드: 시세 반영
        constexpr std::wstring_view STAT_GOLD_WITHOUT_CORE{ L"마력핵 시세 없음 · 골드만" };   // 골드 카드: 시세 없음
        constexpr std::wstring_view STAT_PACKAGE_FORMAT{ L"월 패키지 {}" };        // 제어기 카드: 기간
        constexpr std::wstring_view STAT_OWNED_ENOUGH{ L"보유분으로 충분" };       // 제어기 카드: 부족 없음
        constexpr std::wstring_view STAT_NO_TRANSMUTE{ L"변성 안 씀" };            // 제어기 카드: 변성 끔

        // 안내 · 경고 한 줄
        constexpr std::wstring_view UNREALISTIC_FORMAT{ L"현실적으로 어려운 목표예요 · 부위당 평균 {} 번 · 제어기 {}개 · 월 패키지 기준 {}" };   // 비현실적 목표 경고
        constexpr std::wstring_view UNREALISTIC_NO_TRANSMUTE_FORMAT{ L"현실적으로 어려운 목표예요 · 부위당 평균 {} 번 (변성 없이) · 변성을 쓰면 평균 {} 번" };   // 변성 없이 비현실적
        constexpr std::wstring_view PHASE_DURING_OPTION_FORMAT{ L"옵션을 노리는 동안 평균 {}번째 주입에 {}위상 도달 (변성 경험치 미포함) · 옵션 달성 때 목표 위상일 확률 {}" };   // 위상 · 옵션 함께
        constexpr std::wstring_view PHASE_ALREADY_FORMAT{ L"이미 {}위상이에요 · 옵션 시도만 계산했어요" };   // 이미 목표 위상
        constexpr std::wstring_view PHASE_ONLY_TEXT{ L"노릴 옵션을 고르지 않아 위상만 계산했어요 · 변성 경험치 · 즉시 상승은 넣지 않았어요" };   // 옵션 없음

        // 위상 표
        constexpr std::wstring_view STEP_FORMAT{ L"{} → {}" };                  // 구간
        constexpr std::wstring_view REMAINING_EXP_FORMAT{ L"{} (남은 {})" };     // 현재 경험치가 있는 첫 구간
        constexpr std::wstring_view TOTAL_ROW_TEXT{ L"합계" };                   // 합계 행
        constexpr std::wstring_view PHASE_DONE_ROW_TEXT{ L"이미 목표 위상" };    // 구간이 없을 때
        constexpr std::wstring_view PHASE_FOOTER_TEXT{ L"평균 = (1 − (1 − p)ⁿ) ÷ p · 천장 n = ⌈남은 경험치 ÷ 주입 경험치⌉ · 변성 경험치 미포함" };   // 위상 표 아래 안내

        // 비용 표
        constexpr std::wstring_view COST_TOTAL_HEADER_FORMAT{ L"합계 · {}부위" };   // 합계 열 머리글
        constexpr std::wstring_view COST_FOOTER_TEXT{ L"마력 제어기는 거래 불가 → 골드 환산 안 함 · 월 3회 × 10개 = 30개" };   // 비용 표 아래 안내
        constexpr std::wstring_view ROW_INFUSION_HEADER{ L"주입 횟수" };          // 구분: 주입
        constexpr std::wstring_view ROW_PHASE_MEAN{ L"위상 목표 · 평균" };         // 위상 평균
        constexpr std::wstring_view ROW_PHASE_CEILING{ L"위상 목표 · 천장" };      // 위상 천장
        constexpr std::wstring_view ROW_OPTION_MEAN{ L"옵션 목표 · 평균" };        // 옵션 평균
        constexpr std::wstring_view ROW_OPTION_QUANTILE{ L"옵션 · 50% / 90% 지점" };   // 옵션 분위수
        constexpr std::wstring_view ROW_WITHOUT_TRANSMUTE{ L"변성 없이 옵션 평균" };   // 비교: 변성 없이
        constexpr std::wstring_view ROW_PHASE_DURING_OPTION{ L"옵션 시도 중 목표 위상" };   // 옵션 시도 중 위상 도달
        constexpr std::wstring_view ROW_BOTH_MEAN{ L"둘 다 달성 · 평균 (비용 기준)" };      // E[max]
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
        constexpr std::wstring_view ROW_PACKAGE_COUNT{ L"패키지 수 · 로열 크리스탈" };   // 패키지
        constexpr std::wstring_view QUANTILE_FORMAT{ L"{} / {}회" };               // 50% / 90%
        constexpr std::wstring_view NTH_INFUSION_FORMAT{ L"평균 {}번째 주입" };    // 위상 도달 시점
        constexpr std::wstring_view REACH_CHANCE_FORMAT{ L"옵션 달성 때 도달 {}" };   // P(X ≤ Y)
        constexpr std::wstring_view COVERAGE_FORMAT{ L"{}부위 분량" };              // 보유 제어기 분량
        constexpr std::wstring_view OWNED_FORMAT{ L"보유 {}개" };                   // 보유 개수
        constexpr std::wstring_view MONTHS_FORMAT{ L"{}개월" };                     // 개월
        constexpr std::wstring_view MONTHS_YEARS_FORMAT{ L"{}개월 (약 {}년)" };     // 개월 + 년
        constexpr std::wstring_view YEARS_FORMAT{ L"{}년" };                        // 년
        constexpr std::wstring_view NOW_TEXT{ L"바로 가능" };                        // 부족분 없음
        constexpr std::wstring_view PACKAGE_FORMAT{ L"{}개 · {} 크리스탈" };         // 패키지 수 · 크리스탈

        // 수치 표
        constexpr std::wstring_view VALUE_TITLE_FORMAT{ L"달성 시 수치 · {} {}위상" };   // 카드 제목
        constexpr std::wstring_view VALUE_LINES_HEADER_FORMAT{ L"{}줄 합" };            // 줄 합 열 머리글
        constexpr std::wstring_view VALUE_FOOTER_TEXT{ L"1위상 값 × (1 + 0.15 × (위상 − 1)) 버림 · 위상이 오르면 저장한 줄도 강화" };   // 수치 표 아래 안내
        constexpr std::wstring_view BASE_EFFECT_TEXT{ L"위상 기본 효과 (기본 공격력)" };   // 위상 기본 효과 행
        constexpr std::wstring_view PLUS_FORMAT{ L"+{}" };                              // + 붙은 수치
        constexpr std::wstring_view PLUS_PERCENT_FORMAT{ L"+{}%" };                     // + 붙은 % 수치

        // 알림
        constexpr std::wstring_view LOAD_WARNING_TITLE{ L"저장 파일 안내" };   // 불러오기 경고 제목
        constexpr std::wstring_view SAVE_ERROR_TITLE{ L"저장 오류" };          // 저장 오류 제목
        constexpr std::wstring_view SAVE_ERROR_TEXT{ L"마력 주입 계산기 입력을 저장하지 못했어요.\n" };   // 저장 오류 앞 문구
        constexpr std::wstring_view NO_PRICE_PROVIDER_TEXT{ L"시세를 받을 곳이 연결되지 않았어요." };     // 시세 제공자 없음
        constexpr std::string_view SHUTDOWN_SAVE_FAILED_FORMAT{ "마력 주입 계산기 종료 저장 실패: {}" };   // 종료 중 저장 실패 기록
        constexpr std::wstring_view UNKNOWN_ERROR_TEXT{ L"(알 수 없는 오류)" };   // 메시지를 바꿀 수 없을 때

        // 예외 메시지(UTF-8) → 화면 문구
        [[nodiscard]] std::wstring ToWideMessage(std::string_view message)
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

        // 큰 수: "107.4억" · "89.5만" · 그보다 작으면 decimals 자리
        [[nodiscard]] std::wstring FormatCompact(double value, int decimals)
        {
            if (!std::isfinite(value)) return std::wstring{ INFINITE_TEXT };   // 이룰 수 없음
            if (value >= HUNDRED_MILLION) return FormatNumber(value / HUNDRED_MILLION, COMPACT_DECIMALS) + std::wstring{ HUNDRED_MILLION_SUFFIX };   // 억
            if (value >= TEN_THOUSAND) return FormatNumber(value / TEN_THOUSAND, COMPACT_DECIMALS) + std::wstring{ TEN_THOUSAND_SUFFIX };            // 만
            return FormatNumber(value, decimals);   // 그대로
        }

        // 횟수 "516.1회" (decimals 자리, 무한대면 "계산 불가")
        [[nodiscard]] std::wstring FormatCount(double value, int decimals)
        {
            if (!std::isfinite(value)) return std::wstring{ INFINITE_TEXT };   // 이룰 수 없음
            return std::format(COUNT_FORMAT, FormatNumber(value, decimals));     // 콤마 + "회"
        }

        // 큰 횟수 "89.5만회"
        [[nodiscard]] std::wstring FormatCompactCount(double value, int decimals)
        {
            if (!std::isfinite(value)) return std::wstring{ INFINITE_TEXT };   // 이룰 수 없음
            return std::format(COUNT_FORMAT, FormatCompact(value, decimals));    // 단위 + "회"
        }

        // 개수 "12,968개"
        [[nodiscard]] std::wstring FormatPieces(double value)
        {
            if (!std::isfinite(value)) return std::wstring{ INFINITE_TEXT };   // 이룰 수 없음
            return std::format(PIECE_FORMAT, FormatNumber(value, COUNT_DECIMALS));   // 콤마 + "개"
        }

        // 골드 "2,686,134 G" (decimals 0)
        [[nodiscard]] std::wstring FormatGold(double value)
        {
            if (!std::isfinite(value)) return std::wstring{ INFINITE_TEXT };   // 이룰 수 없음
            return std::format(GOLD_FORMAT, FormatNumber(value, COUNT_DECIMALS));   // 콤마 + " G"
        }

        // 골드 짧게 "107.4억 G"
        [[nodiscard]] std::wstring FormatCompactGold(double value)
        {
            if (!std::isfinite(value)) return std::wstring{ INFINITE_TEXT };   // 이룰 수 없음
            return std::format(GOLD_FORMAT, FormatCompact(value, COUNT_DECIMALS));   // 단위 + " G"
        }

        // 확률 % (작은 확률은 0 다음 유효 숫자 두 자리까지: 0.000112%)
        [[nodiscard]] std::wstring FormatPercent(double probability)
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
        [[nodiscard]] std::wstring FormatSmall(double value)
        {
            int decimals{ RATE_DECIMALS };   // 기본 두 자리
            if (value > 0.0 && value < SMALL_VALUE_LIMIT)   // 0.1 미만이면 자릿수를 늘림
            {
                decimals = std::clamp(static_cast<int>(std::ceil(-std::log10(value))) + SIGNIFICANT_EXTRA, RATE_DECIMALS, MAX_PERCENT_DECIMALS);   // 0 다음 숫자 두세 개
            }
            return FormatNumber(value, decimals);   // 콤마 숫자
        }

        // 확률 분수 "1 / 895,378"
        [[nodiscard]] std::wstring FormatOdds(double probability)
        {
            if (!(probability > 0.0)) return std::wstring{ INFINITE_TEXT };   // 확률 0
            const double inverse{ 1.0 / probability };   // 평균 시도 수
            return std::format(ODDS_FORMAT, FormatNumber(inverse, inverse < ODDS_DECIMAL_LIMIT ? MEAN_DECIMALS : COUNT_DECIMALS));   // 작은 값은 소수 한 자리
        }

        // 개월 "145개월 (약 12.1년)" (0이면 "바로 가능")
        [[nodiscard]] std::wstring FormatMonths(double months)
        {
            if (!std::isfinite(months)) return std::wstring{ INFINITE_TEXT };   // 이룰 수 없음
            if (months <= 0.0) return std::wstring{ NOW_TEXT };                  // 부족분 없음
            const double wholeMonths{ std::ceil(months) };                       // 달은 올림 (한 달 단위로 삼)
            if (wholeMonths < YEAR_MONTHS) return std::format(MONTHS_FORMAT, FormatNumber(wholeMonths, COUNT_DECIMALS));   // 1년 미만
            return std::format(MONTHS_YEARS_FORMAT, FormatNumber(wholeMonths, COUNT_DECIMALS), FormatNumber(months / YEAR_MONTHS, MEAN_DECIMALS));   // 개월 + 년
        }

        // 년 "36.0년" (0이면 "바로 가능")
        [[nodiscard]] std::wstring FormatYears(double months)
        {
            if (!std::isfinite(months)) return std::wstring{ INFINITE_TEXT };   // 이룰 수 없음
            if (months <= 0.0) return std::wstring{ NOW_TEXT };                  // 부족분 없음
            return std::format(YEARS_FORMAT, FormatNumber(months / YEAR_MONTHS, MEAN_DECIMALS));   // 년
        }

        // 옵션 종류 → 화면 이름 (서포터면 지원 이름)
        [[nodiscard]] std::wstring GetKindName(PhaseData::EnchantKind kind, bool isSupporter)
        {
            const PhaseData::EnchantKind shown{ isSupporter ? Data::ToSupportKind(kind) : kind };   // 보여 줄 종류
            return Core::TextEncoding::UTF8ToWide(PhaseData::GetEnchantKindName(shown));           // UTF-8 이름 → 화면 글자
        }

        // 옵션 수치 → "+2.17%" · "+4,712"
        [[nodiscard]] std::wstring FormatEnchantValue(PhaseData::EnchantKind kind, double value)
        {
            if (PhaseData::IsEnchantPercentKind(kind)) return std::format(PLUS_PERCENT_FORMAT, FormatNumber(value, PERCENT_VALUE_DECIMALS));   // % 옵션
            return std::format(PLUS_FORMAT, FormatNumber(value, COUNT_DECIMALS));   // 정수 옵션
        }

        // 최소 등급 글자 ("최상급" · "상급 이상")
        [[nodiscard]] std::wstring FormatGrade(PhaseData::EnchantGrade grade)
        {
            const std::wstring name{ Core::TextEncoding::UTF8ToWide(PhaseData::GetEnchantGradeName(grade)) };   // 등급 이름
            return grade == PhaseData::EnchantGrade::GRADE_HIGHEST ? name : std::format(GRADE_AT_LEAST_FORMAT, name);   // 최상급이 아니면 "이상"
        }

        // 줄 수 글자 ("1줄 이상" · "3줄 전부")
        [[nodiscard]] std::wstring FormatLines(int lineCount)
        {
            return lineCount >= Data::LINE_COUNT ? std::format(LINE_ALL_FORMAT, lineCount) : std::format(LINE_AT_LEAST_FORMAT, lineCount);   // 3줄 = 전부
        }

        // 저장된 입력 → 화면 입력 상태
        [[nodiscard]] InfusionInputState ToInputState(const Calc::InfusionRequest& request)
        {
            InfusionInputState input;   // 결과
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
            input.m_ownedControllers = ToOptionalText(request.m_ownedControllers);  // 보유 제어기 (0이면 빈 칸)
            input.m_isSupporter = request.m_isSupporter;                            // 서포터
            return input;   // 화면 입력 상태
        }

        // 화면 입력 상태 → 계산 입력 (빈 칸은 기본값, 범위는 Normalize가 맞춤)
        [[nodiscard]] Calc::InfusionRequest ToRequest(const InfusionInputState& input)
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
            request.m_ownedControllers = ParseDigits(input.m_ownedControllers).value_or(0);                      // 보유 제어기 (비면 0)
            request.m_isSupporter = input.m_isSupporter;                                                         // 서포터
            return Calc::Normalize(request);   // 범위 안으로
        }

        // 체크 상자 글자 (확률표 순서 딜러 이름)
        [[nodiscard]] std::array<std::wstring, INFUSION_KIND_BOX_COUNT> MakeKindNames()
        {
            std::array<std::wstring, INFUSION_KIND_BOX_COUNT> names;   // 결과
            const std::span<const PhaseData::EnchantKind> kinds{ Data::GetOptionKinds() };   // 확률표 순서
            for (std::size_t index{}; index < names.size() && index < kinds.size(); ++index) names[index] = GetKindName(kinds[index], false);   // 딜러 이름
            return names;   // 이름 목록
        }

        // 서포터 체크 상자 글자 (스킬 위력 지원 · 스킬 피해 지원)
        [[nodiscard]] std::array<std::wstring, INFUSION_SUPPORT_BOX_COUNT> MakeSupportNames()
        {
            std::array<std::wstring, INFUSION_SUPPORT_BOX_COUNT> names;   // 결과
            const std::span<const PhaseData::EnchantKind> kinds{ Data::GetOptionKinds() };   // 확률표 순서 (앞 두 개 = 스킬 위력 · 스킬 피해)
            for (std::size_t index{}; index < names.size() && index < kinds.size(); ++index) names[index] = GetKindName(kinds[index], true);   // 지원 이름
            return names;   // 이름 목록
        }
    }

    InfusionCalculatorManager::InfusionCalculatorManager() = default;   // 시세 연결 없이 생성 (헤드리스 검사)

    InfusionCalculatorManager::InfusionCalculatorManager(MaterialPriceProvider& priceProvider)
        : m_priceProvider{ &priceProvider }   // 시세 제공자 (Application이 소유, 이 매니저보다 늦게 해제)
    {}

    InfusionCalculatorManager::~InfusionCalculatorManager() = default;   // 소멸 (화면 · 저장소는 unique_ptr가 정리)

    std::wstring_view InfusionCalculatorManager::GetTabTitle() const noexcept
    {
        return TAB_TITLE;   // "마력 주입 계산기"
    }

    void InfusionCalculatorManager::Initialize(Core::ToolContext& context)
    {
        m_context = &context;   // 공용 서비스

        // 모델: 저장된 입력 (InfusionCalculatorData.json)
        m_store = std::make_unique<Services::InfusionCalculatorStore>();   // 저장 파일 읽기
        if (const std::optional<std::string>& warning{ m_store->GetLoadWarning() }; warning.has_value())   // 손상 복구 등 안내
        {
            context.m_notifier.ShowMessage(std::wstring{ LOAD_WARNING_TITLE }, ToWideMessage(*warning), Core::NoticeKind::NOTICE_WARNING, nullptr);   // 안내 대화상자
        }
        m_request = m_store->GetRequest();   // 저장된 입력

        // 화면: 사용자 동작을 매니저 함수로 연결
        m_view = std::make_unique<InfusionCalculatorView>(context.m_platform, MakeKindNames(), MakeSupportNames());   // 화면 생성
        m_view->SetOnInputChanged([this] { OnInputChanged(); });   // 입력 변경
        m_view->SetOnGroupChanged([this] { OnGroupChanged(); });   // 부위 종류 변경
        m_view->SetOnRefreshPrice([this] { OnRefreshPrice(); });   // 시세 갱신
        m_view->SetInput(ToInputState(m_request));                 // 저장된 입력 채우기

        if (m_priceProvider)   // 시세 제공자가 있으면 지금 상태부터
        {
            m_priceRevision = m_priceProvider->GetPriceRevision();       // 시세 번호
            m_isPriceRefreshing = m_priceProvider->IsPriceRefreshing();  // 갱신 중 여부
            m_view->SetRefreshBusy(m_isPriceRefreshing);                 // 버튼 상태
        }
        Recalculate();   // 첫 계산 · 화면 채우기
    }

    void InfusionCalculatorManager::Shutdown()
    {
        if (m_isDirty && m_store)   // 저장하지 않은 입력이 있으면
        {
            try
            {
                m_store->Save();   // 마지막 입력 저장
            }
            catch (const std::exception& error)
            {
                Core::AppLogger::GetInstance().Error(std::format(SHUTDOWN_SAVE_FAILED_FORMAT, error.what()));   // 종료 중이라 대화상자 대신 기록
            }
            m_isDirty = false;   // 저장 시도 끝
        }

        m_view.reset();       // 화면 해제
        m_store.reset();      // 저장소 해제
        m_context = nullptr;  // 공용 서비스 해제
    }

    void InfusionCalculatorManager::OnActivated()
    {
        if (m_view) m_view->RestoreFocus();   // 입력 포커스 복원
    }

    void InfusionCalculatorManager::OnDeactivated()
    {
        if (m_view) m_view->SuspendFocus();      // 포커스 내려놓기 (한글 조합 확정)
        if (m_isDirty && m_store) SaveData();    // 탭을 떠날 때 바로 저장
    }

    void InfusionCalculatorManager::Update(double deltaSeconds)
    {
        if (!m_view) return;   // 초기화 전 · 정리 뒤

        m_view->Update(deltaSeconds);     // 화면 갱신
        UpdateBackground(deltaSeconds);   // 시세 · 저장은 안 보는 탭과 같은 흐름
    }

    void InfusionCalculatorManager::UpdateBackground(double deltaSeconds)   // 안 보는 탭의 가벼운 갱신
    {
        if (!m_view) return;   // 초기화 전 · 정리 뒤 (헤드리스 검사에서도 안전)

        RefreshPriceState();   // 시세가 새로 들어왔으면 다시 계산
        if (!m_isDirty) return;   // 저장할 것 없음
        m_saveDelaySeconds += deltaSeconds;   // 마지막 입력 뒤 시간
        if (m_saveDelaySeconds >= SAVE_DELAY_SECONDS) SaveData();   // 입력이 멈췄으면 저장
    }

    void InfusionCalculatorManager::Render(Core::Renderer& renderer, const Core::RectF& contentArea)
    {
        if (m_view) m_view->Render(renderer, contentArea);   // 화면 그리기
    }

    bool InfusionCalculatorManager::HandleInput(const Core::InputEvent& event)
    {
        return m_view && m_view->HandleInput(event);   // 화면에 입력 전달
    }

    Core::CursorShape InfusionCalculatorManager::GetCursor() const noexcept
    {
        return m_view ? m_view->GetCursor() : Core::CursorShape::CURSOR_ARROW;   // 화면 커서 (없으면 화살표)
    }

    // ===================== 사용자 동작 =====================

    void InfusionCalculatorManager::OnInputChanged()
    {
        if (!m_view || !m_store) return;   // 초기화 전

        m_request = ToRequest(m_view->GetInput());   // 화면 입력 → 계산 입력 (범위 안으로)
        m_store->SetRequest(m_request);              // 저장소에 반영 (파일 저장은 잠시 뒤)
        m_isDirty = true;                            // 저장할 것 있음
        m_saveDelaySeconds = 0.0;                    // 입력이 이어지는 동안은 미룸
        Recalculate();                               // 다시 계산 · 화면 갱신
    }

    void InfusionCalculatorManager::OnGroupChanged()
    {
        if (!m_view) return;   // 초기화 전
        const InfusionInputState input{ m_view->GetInput() };   // 지금 입력
        const PhaseData::EnchantGroup group{ GROUP_BY_INDEX[std::min(input.m_groupIndex, GROUP_BY_INDEX.size() - 1)] };   // 새 부위 종류
        m_view->SetPartCountText(std::to_wstring(Data::GetSlotCount(group)));   // 부위 수 = 한 캐릭터 부위 수 (보구 2 · 장신구 6), 이어서 화면이 입력 변경을 알림
    }

    void InfusionCalculatorManager::OnRefreshPrice()
    {
        if (!m_priceProvider)   // 시세 제공자가 없으면 안내만
        {
            if (m_context) m_context->m_notifier.ShowToast(std::wstring{ NO_PRICE_PROVIDER_TEXT }, Core::NoticeKind::NOTICE_WARNING);   // 토스트
            return;
        }
        m_priceProvider->RefreshPrices();   // 귀속재료 계산기의 시세 갱신 (같은 호출 · 같은 캐시, 끝나면 그쪽이 알림)
        RefreshPriceState();                // 버튼을 "갱신 중..."으로
    }

    // ===================== 계산 · 화면 =====================

    std::optional<double> InfusionCalculatorManager::FindCorePrice() const
    {
        if (!m_priceProvider) return std::nullopt;   // 시세 연결 없음
        const std::optional<double> price{ m_priceProvider->FindMaterialPrice(Data::GetCoreMaterialKey(m_request.m_group)) };   // 지금 부위 종류의 마력핵
        if (!price.has_value() || !(*price > 0.0)) return std::nullopt;   // 0 · 음수는 시세 없음으로
        return price;   // 마력핵 1개 시세
    }

    void InfusionCalculatorManager::RefreshPriceState()
    {
        if (!m_priceProvider || !m_view) return;   // 시세 연결 없음

        const bool isRefreshing{ m_priceProvider->IsPriceRefreshing() };   // 갱신 중 여부
        if (isRefreshing != m_isPriceRefreshing)   // 바뀌었으면 버튼 상태
        {
            m_isPriceRefreshing = isRefreshing;      // 기억
            m_view->SetRefreshBusy(isRefreshing);    // "갱신 중..." ↔ "시세 갱신"
        }

        const std::uint64_t revision{ m_priceProvider->GetPriceRevision() };   // 시세 번호
        if (revision == m_priceRevision) return;   // 새 시세 없음
        m_priceRevision = revision;   // 기억
        Recalculate();                // 새 시세로 비용 다시 계산
    }

    void InfusionCalculatorManager::Recalculate()
    {
        if (!m_view) return;   // 초기화 전

        m_corePrice = FindCorePrice();                                       // 마력핵 시세
        m_plan = Calc::Calculate(m_request);                                 // 위상 · 옵션 (부위당)
        m_cost = Calc::CalculateCost(m_request, m_plan, m_corePrice);        // 비용 (부위 수 · 시세)
        RefreshSetup();   // 시세 줄 · 요약
        RefreshStats();   // 통계 카드 · 안내
        RefreshPhase();   // 위상 표
        RefreshCost();    // 비용 표
        RefreshValue();   // 수치 표
    }

    void InfusionCalculatorManager::RefreshSetup()
    {
        const std::wstring groupName{ Core::TextEncoding::UTF8ToWide(Data::GetGroupName(m_request.m_group)) };   // "보구" · "장신구"
        if (!m_priceProvider) m_view->SetPriceText(std::wstring{ PRICE_UNLINKED_TEXT }, true);   // 시세 연결 없음
        else if (m_corePrice.has_value()) m_view->SetPriceText(std::format(PRICE_FORMAT, groupName, FormatNumber(*m_corePrice, COUNT_DECIMALS)), false);   // 시세 있음
        else m_view->SetPriceText(std::format(PRICE_EMPTY_FORMAT, groupName), true);   // 시세 없음

        // 노릴 옵션 요약 ("스킬 위력 상급 이상 1줄 이상" · "스킬 위력 외 2종 …" · "옵션 목표 없음")
        std::wstring optionText{ NO_OPTION_TEXT };   // 기본: 옵션 없음
        const std::span<const PhaseData::EnchantKind> kinds{ Data::GetOptionKinds() };   // 확률표 순서
        std::vector<std::wstring> chosen;   // 고른 종류 이름
        for (std::size_t index{}; index < kinds.size() && index < m_request.m_kinds.size(); ++index)   // 칸마다
        {
            if (m_request.m_kinds[index]) chosen.push_back(GetKindName(kinds[index], m_request.m_isSupporter));   // 고른 종류
        }
        if (!chosen.empty())   // 하나라도 골랐으면
        {
            const std::wstring kindText{ chosen.size() == 1 ? chosen.front() : std::format(MORE_KINDS_FORMAT, chosen.front(), chosen.size() - 1) };   // 종류 글자
            optionText = std::format(OPTION_SUMMARY_FORMAT, kindText, FormatGrade(m_request.m_minGrade), FormatLines(m_request.m_lineCount));   // 종류 · 등급 · 줄 수
        }
        m_view->SetSetupSummary(std::format(SUMMARY_FORMAT, groupName, m_request.m_partCount, m_request.m_currentPhase, m_request.m_targetPhase, optionText,
            m_request.m_useTransmute ? TRANSMUTE_ON_TEXT : TRANSMUTE_OFF_TEXT));   // 머리말 오른쪽 요약
    }

    void InfusionCalculatorManager::RefreshStats()
    {
        std::array<InfusionStatText, INFUSION_STAT_COUNT> stats{};   // 카드 글자
        const bool hasPhaseSteps{ !m_plan.m_phase.m_steps.empty() };   // 올릴 위상이 있는지

        // 위상 카드
        InfusionStatText& phaseStat{ stats[static_cast<std::size_t>(InfusionStat::STAT_PHASE)] };   // 위상 카드
        phaseStat.m_value = hasPhaseSteps ? FormatCount(m_plan.m_phase.m_mean, MEAN_DECIMALS) : std::wstring{ STAT_PHASE_DONE_TEXT };   // 평균 또는 "도달"
        phaseStat.m_sub = hasPhaseSteps ? std::format(STAT_PHASE_SUB_FORMAT, FormatNumber(m_plan.m_phase.m_ceiling, COUNT_DECIMALS)) : std::wstring{ STAT_PHASE_DONE_SUB };   // 천장

        // 옵션 확률 · 주입 카드
        InfusionStatText& chanceStat{ stats[static_cast<std::size_t>(InfusionStat::STAT_CHANCE)] };       // 확률 카드
        InfusionStatText& infusionStat{ stats[static_cast<std::size_t>(InfusionStat::STAT_INFUSION)] };   // 주입 카드
        if (m_plan.m_hasOptionGoal)   // 옵션 목표가 있으면
        {
            chanceStat.m_value = FormatOdds(m_plan.m_option.m_successChance);       // "1 / 895,378"
            chanceStat.m_sub = FormatPercent(m_plan.m_option.m_successChance);      // "0.000112%"
            infusionStat.m_value = FormatCompactCount(m_plan.m_optionMean, MEAN_DECIMALS);   // "89.5만회"
            infusionStat.m_sub = std::format(STAT_QUANTILE_FORMAT,
                m_plan.m_optionMedian.has_value() ? FormatCompact(static_cast<double>(*m_plan.m_optionMedian), COUNT_DECIMALS) : std::wstring{ NO_VALUE_TEXT },
                m_plan.m_optionUnlucky.has_value() ? FormatCompact(static_cast<double>(*m_plan.m_optionUnlucky), COUNT_DECIMALS) : std::wstring{ NO_VALUE_TEXT });   // 50% · 90%
        }
        else   // 옵션 목표가 없으면
        {
            chanceStat.m_sub = std::wstring{ STAT_NO_OPTION_SUB };     // 안내 (값은 "-")
            infusionStat.m_sub = std::wstring{ STAT_NO_OPTION_SUB };   // 안내 (값은 "-")
        }

        // 골드 카드
        InfusionStatText& goldStat{ stats[static_cast<std::size_t>(InfusionStat::STAT_GOLD)] };   // 골드 카드
        goldStat.m_value = FormatCompactGold(m_cost.m_totalGold.value_or(m_cost.m_gold));       // 총 골드 (시세 없으면 골드만)
        goldStat.m_sub = std::wstring{ m_cost.m_totalGold.has_value() ? STAT_GOLD_WITH_CORE : STAT_GOLD_WITHOUT_CORE };   // 마력핵 포함 여부
        goldStat.m_isCaution = !m_cost.m_totalGold.has_value();   // 시세 없으면 주의 색

        // 제어기 카드
        InfusionStatText& controllerStat{ stats[static_cast<std::size_t>(InfusionStat::STAT_CONTROLLER)] };   // 제어기 카드
        const bool usesController{ m_plan.m_hasOptionGoal && m_request.m_useTransmute };   // 제어기를 쓰는지
        controllerStat.m_value = usesController ? FormatPieces(m_cost.m_controllers) : FormatPieces(0.0);   // 평균 제어기
        if (!usesController) controllerStat.m_sub = std::wstring{ m_plan.m_hasOptionGoal ? STAT_NO_TRANSMUTE : STAT_NO_OPTION_SUB };   // 안 씀
        else if (m_cost.m_packageMonths > 0.0) controllerStat.m_sub = std::format(STAT_PACKAGE_FORMAT, FormatMonths(m_cost.m_packageMonths));   // 부족분 기간
        else controllerStat.m_sub = std::wstring{ STAT_OWNED_ENOUGH };   // 보유분으로 충분
        controllerStat.m_isCaution = usesController && m_cost.m_packageMonths >= UNREALISTIC_MONTHS;   // 1년 이상이면 주의 색

        m_view->ShowStats(stats, std::format(STAT_GOLD_LABEL_FORMAT, m_request.m_partCount), std::format(STAT_CONTROLLER_LABEL_FORMAT, m_request.m_partCount));   // 카드 반영

        // 안내 · 경고 한 줄
        const bool isUnrealistic{ m_plan.m_hasOptionGoal && (m_plan.m_optionMean >= UNREALISTIC_INFUSIONS || (usesController && m_cost.m_packageMonths >= UNREALISTIC_MONTHS)) };   // 비현실적 목표
        if (isUnrealistic && usesController)   // 변성을 쓰는데도 어려움
        {
            m_view->SetNotice(std::format(UNREALISTIC_FORMAT, FormatCompact(m_plan.m_optionMean, COUNT_DECIMALS), FormatNumber(m_cost.m_controllers, COUNT_DECIMALS), FormatYears(m_cost.m_packageMonths)), true);   // 경고
        }
        else if (isUnrealistic)   // 변성 없이 어려움
        {
            m_view->SetNotice(std::format(UNREALISTIC_NO_TRANSMUTE_FORMAT, FormatCompact(m_plan.m_optionMean, COUNT_DECIMALS),
                FormatCompact(m_plan.m_withTransmuteMean, COUNT_DECIMALS)), true);   // 경고 (변성을 쓰면 몇 번인지 함께)
        }
        else if (m_plan.m_hasOptionGoal && hasPhaseSteps)   // 옵션 · 위상 함께
        {
            m_view->SetNotice(std::format(PHASE_DURING_OPTION_FORMAT, FormatNumber(m_plan.m_phase.m_mean, MEAN_DECIMALS), m_request.m_targetPhase, FormatPercent(m_plan.m_phaseFirstChance)), false);   // 안내
        }
        else if (m_plan.m_hasOptionGoal)   // 이미 목표 위상
        {
            m_view->SetNotice(std::format(PHASE_ALREADY_FORMAT, m_request.m_targetPhase), false);   // 안내
        }
        else m_view->SetNotice(std::wstring{ PHASE_ONLY_TEXT }, false);   // 위상만
    }

    void InfusionCalculatorManager::RefreshPhase()
    {
        std::vector<InfusionPhaseRow> rows;   // 표 행
        double cumulative{};      // 누적 평균
        int remainingTotal{};     // 남은 경험치 합계
        for (const Calc::PhaseStepResult& step : m_plan.m_phase.m_steps)   // 구간마다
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
                FormatNumber(m_plan.m_phase.m_mean, MEAN_DECIMALS), FormatNumber(m_plan.m_phase.m_ceiling, COUNT_DECIMALS), FormatNumber(m_plan.m_phase.m_mean, MEAN_DECIMALS), true });   // 평균 · 천장 합계
        }
        m_view->ShowPhaseRows(rows, std::wstring{ PHASE_FOOTER_TEXT });   // 표 반영
    }

    void InfusionCalculatorManager::RefreshCost()
    {
        const double partCount{ static_cast<double>(m_request.m_partCount) };   // 부위 수
        const bool usesController{ m_plan.m_hasOptionGoal && m_request.m_useTransmute };   // 제어기를 쓰는지
        const std::wstring none{ NO_VALUE_TEXT };   // 빈 칸 글자
        std::vector<InfusionCostRow> rows;   // 표 행
        const auto add{ [&rows](std::wstring_view name, std::wstring perPart, std::wstring total, InfusionTone tone)   // 행 추가
        {
            rows.push_back(InfusionCostRow{ std::wstring{ name }, std::move(perPart), std::move(total), tone });   // 항목 · 부위당 · 합계 · 모양
        } };
        const auto addHeader{ [&rows](std::wstring_view name)   // 구분 제목 행 추가
        {
            rows.push_back(InfusionCostRow{ std::wstring{ name }, std::wstring{}, std::wstring{}, InfusionTone::TONE_HEADER });   // 제목만
        } };

        // 주입 횟수
        addHeader(ROW_INFUSION_HEADER);
        add(ROW_PHASE_MEAN, FormatCount(m_plan.m_phase.m_mean, MEAN_DECIMALS), FormatCount(m_plan.m_phase.m_mean * partCount, MEAN_DECIMALS), InfusionTone::TONE_NORMAL);   // 위상 평균
        add(ROW_PHASE_CEILING, FormatCount(m_plan.m_phase.m_ceiling, COUNT_DECIMALS), FormatCount(m_plan.m_phase.m_ceiling * partCount, COUNT_DECIMALS), InfusionTone::TONE_NORMAL);   // 위상 천장
        if (m_plan.m_hasOptionGoal)   // 옵션 목표가 있으면
        {
            add(ROW_OPTION_MEAN, FormatCompactCount(m_plan.m_optionMean, MEAN_DECIMALS), FormatCompactCount(m_plan.m_optionMean * partCount, MEAN_DECIMALS), InfusionTone::TONE_STRONG);   // 옵션 평균
            add(ROW_OPTION_QUANTILE, std::format(QUANTILE_FORMAT,
                m_plan.m_optionMedian.has_value() ? FormatCompact(static_cast<double>(*m_plan.m_optionMedian), COUNT_DECIMALS) : none,
                m_plan.m_optionUnlucky.has_value() ? FormatCompact(static_cast<double>(*m_plan.m_optionUnlucky), COUNT_DECIMALS) : none), none, InfusionTone::TONE_NORMAL);   // 50% · 90% (부위 하나 기준)
            if (m_request.m_useTransmute)   // 변성을 쓰면 비교 행
            {
                add(ROW_WITHOUT_TRANSMUTE, FormatCompactCount(m_plan.m_withoutTransmuteMean, MEAN_DECIMALS), FormatCompactCount(m_plan.m_withoutTransmuteMean * partCount, MEAN_DECIMALS), InfusionTone::TONE_MUTED);   // 변성 없이
            }
            if (!m_plan.m_phase.m_steps.empty())   // 올릴 위상이 있으면
            {
                add(ROW_PHASE_DURING_OPTION, std::format(NTH_INFUSION_FORMAT, FormatNumber(m_plan.m_phase.m_mean, MEAN_DECIMALS)),
                    std::format(REACH_CHANCE_FORMAT, FormatPercent(m_plan.m_phaseFirstChance)), InfusionTone::TONE_NORMAL);   // 옵션 시도 중 위상 도달
            }
            add(ROW_BOTH_MEAN, FormatCompactCount(m_plan.m_bothMean, MEAN_DECIMALS), FormatCompactCount(m_cost.m_infusions, MEAN_DECIMALS), InfusionTone::TONE_STRONG);   // E[max] (비용 기준)
        }

        // 비용
        addHeader(ROW_COST_HEADER);
        add(std::format(ROW_GOLD_FORMAT, FormatNumber(Data::GetInfusionGold(m_request.m_group), COUNT_DECIMALS)),
            FormatGold(m_cost.m_gold / partCount), FormatGold(m_cost.m_gold), InfusionTone::TONE_GOLD);   // 골드
        add(std::format(ROW_CORE_FORMAT, Data::CORE_PER_INFUSION), FormatPieces(m_cost.m_cores / partCount), FormatPieces(m_cost.m_cores), InfusionTone::TONE_NORMAL);   // 마력핵 개수
        if (m_cost.m_coreGold.has_value()) add(ROW_CORE_GOLD, FormatGold(*m_cost.m_coreGold / partCount), FormatGold(*m_cost.m_coreGold), InfusionTone::TONE_GOLD);   // 마력핵 환산
        else add(ROW_CORE_GOLD, std::wstring{ PRICE_MISSING_TEXT }, std::wstring{ PRICE_MISSING_TEXT }, InfusionTone::TONE_CAUTION);   // 시세 없음
        if (m_cost.m_totalGold.has_value()) add(ROW_TOTAL_GOLD, FormatGold(*m_cost.m_totalGold / partCount), FormatGold(*m_cost.m_totalGold), InfusionTone::TONE_GOLD);   // 총 골드
        else add(ROW_TOTAL_GOLD, std::wstring{ PRICE_MISSING_TEXT }, std::wstring{ PRICE_MISSING_TEXT }, InfusionTone::TONE_CAUTION);   // 시세 없음

        // 마력 제어기 (변성을 쓸 때만)
        if (usesController)
        {
            addHeader(ROW_CONTROLLER_HEADER);
            add(ROW_CONTROLLER_MEAN, FormatPieces(m_plan.m_controllersPerPart), FormatPieces(m_cost.m_controllers), InfusionTone::TONE_STRONG);   // 평균 제어기
            add(ROW_TRANSMUTE_PER_INFUSION, std::format(COUNT_FORMAT, FormatSmall(m_plan.m_option.m_transmutesPerInfusion)), none, InfusionTone::TONE_NORMAL);   // 주입당 평균 변성
            add(ROW_OWNED, m_cost.m_ownedCoverage.has_value() ? std::format(COVERAGE_FORMAT, FormatSmall(*m_cost.m_ownedCoverage)) : none,
                std::format(OWNED_FORMAT, FormatNumber(m_request.m_ownedControllers, COUNT_DECIMALS)), InfusionTone::TONE_NORMAL);   // 보유분 = 몇 부위 분량
            add(ROW_SHORTAGE, none, FormatPieces(m_cost.m_controllerShortage), m_cost.m_controllerShortage > 0.0 ? InfusionTone::TONE_CAUTION : InfusionTone::TONE_NORMAL);   // 부족분
            add(ROW_PACKAGE_MONTHS, none, FormatMonths(m_cost.m_packageMonths), m_cost.m_packageMonths >= UNREALISTIC_MONTHS ? InfusionTone::TONE_CAUTION : InfusionTone::TONE_NORMAL);   // 기간
            const double packages{ std::ceil(m_cost.m_controllerShortage / static_cast<double>(Data::PACKAGE_CONTROLLER_COUNT)) };   // 필요한 패키지 수 (올림)
            const double crystals{ packages * static_cast<double>(Data::GetPackageCrystal(m_request.m_group)) };                       // 로열 크리스탈
            add(ROW_PACKAGE_COUNT, none, std::isfinite(packages) ? std::format(PACKAGE_FORMAT, FormatNumber(packages, COUNT_DECIMALS), FormatNumber(crystals, COUNT_DECIMALS)) : std::wstring{ INFINITE_TEXT },
                InfusionTone::TONE_NORMAL);   // 패키지 수 · 크리스탈
        }

        m_view->ShowCostRows(rows, std::format(COST_TOTAL_HEADER_FORMAT, m_request.m_partCount), std::wstring{ COST_FOOTER_TEXT });   // 표 반영
    }

    void InfusionCalculatorManager::RefreshValue()
    {
        const int phase{ m_request.m_targetPhase };   // 목표 위상 기준
        const std::span<const PhaseData::EnchantKind> kinds{ Data::GetOptionKinds() };   // 확률표 순서
        const std::wstring none{ NO_VALUE_TEXT };   // 빈 칸 글자
        std::vector<InfusionValueRow> rows;   // 표 행
        for (std::size_t index{}; index < kinds.size() && index < m_request.m_kinds.size(); ++index)   // 고른 종류마다
        {
            if (!m_request.m_kinds[index]) continue;   // 안 고른 종류
            const PhaseData::EnchantKind kind{ kinds[index] };   // 종류
            const std::optional<double> minValue{ PhaseData::GetEnchantValue(m_request.m_group, kind, m_request.m_minGrade, phase) };                     // 최소 등급 값
            const std::optional<double> highestValue{ PhaseData::GetEnchantValue(m_request.m_group, kind, PhaseData::EnchantGrade::GRADE_HIGHEST, phase) };   // 최상급 값
            rows.push_back(InfusionValueRow{ GetKindName(kind, m_request.m_isSupporter),
                minValue.has_value() ? FormatEnchantValue(kind, *minValue) : none,
                highestValue.has_value() ? FormatEnchantValue(kind, *highestValue) : none,
                minValue.has_value() ? FormatEnchantValue(kind, *minValue * m_request.m_lineCount) : none, false });   // 이름 · 최소 · 최상급 · 줄 합
        }
        rows.push_back(InfusionValueRow{ std::wstring{ BASE_EFFECT_TEXT },
            std::format(PLUS_PERCENT_FORMAT, FormatNumber(PhaseData::GetPhaseBaseAttackPercent(m_request.m_group, phase), PERCENT_VALUE_DECIMALS)), none, none, true });   // 위상 기본 효과 (등급과 무관)

        const std::wstring groupName{ Core::TextEncoding::UTF8ToWide(Data::GetGroupName(m_request.m_group)) };   // "보구" · "장신구"
        m_view->ShowValueRows(rows, std::format(VALUE_TITLE_FORMAT, groupName, phase), std::format(VALUE_LINES_HEADER_FORMAT, m_request.m_lineCount), std::wstring{ VALUE_FOOTER_TEXT });   // 표 반영
    }

    void InfusionCalculatorManager::SaveData()
    {
        if (!m_store) return;   // 정리 뒤
        try
        {
            m_store->Save();   // 파일에 저장
        }
        catch (const std::exception& error)   // 저장 실패
        {
            if (m_context) m_context->m_notifier.ShowMessage(std::wstring{ SAVE_ERROR_TITLE }, std::wstring{ SAVE_ERROR_TEXT } + ToWideMessage(error.what()),
                Core::NoticeKind::NOTICE_ERROR, nullptr);   // 저장 오류 안내
        }
        m_isDirty = false;          // 실패해도 같은 오류를 반복해서 띄우지 않음 (다음 입력 때 다시 시도)
        m_saveDelaySeconds = 0.0;   // 지연 초기화
    }
}
