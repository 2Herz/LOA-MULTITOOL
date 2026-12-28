export module LostArkMultiTool.Views.InfusionCalculatorFormat;  // 마력 주입 계산기 글자 형식 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Models.CombatPhaseData;   // 옵션 종류 · 등급 · 묶음
import LostArkMultiTool.Services.InfusionCalculator;   // 계산 입력 · 지금 줄
import LostArkMultiTool.Views.InfusionCalculatorView;  // 화면 입력 상태

// 마력 주입 계산기의 글자 만들기: 숫자(횟수 · 개수 · 골드 · 확률 · 기간) 형식, 옵션 이름, 화면 입력 ↔ 계산 입력 변환
// 상태가 없는 함수만 있음 → 매니저(흐름)와 InfusionCalculatorDisplay(카드 · 표 행)가 함께 씀
export namespace LostArkMultiTool::Views::InfusionCalculatorFormat  // 글자 형식 네임스페이스 내보내기 시작
{
    // ===== 여러 구현 파일이 함께 쓰는 상수 =====
    inline constexpr std::wstring_view LINE_SEPARATOR{ L" · " };           // 줄 사이

    inline constexpr std::array<Models::CombatPhaseData::EnchantGroup, 2> GROUP_BY_INDEX{ Models::CombatPhaseData::EnchantGroup::GROUP_RELIC, Models::CombatPhaseData::EnchantGroup::GROUP_ACCESSORY };   // 0 = 보구, 1 = 장신구

    inline constexpr int COUNT_DECIMALS{ 0 };       // 정수 개수
    inline constexpr int MEAN_DECIMALS{ 1 };        // 평균 횟수
    inline constexpr int RATE_DECIMALS{ 2 };        // 즉시 상승 확률 · 평균 변성 기본
    inline constexpr int PERCENT_VALUE_DECIMALS{ 2 };   // % 옵션 수치 (n.nn%)

    inline constexpr double UNREALISTIC_MONTHS{ 12.0 };          // 월 패키지로 모으는 데 1년 이상이면 경고

    inline constexpr std::wstring_view NO_VALUE_TEXT{ L"-" };             // 값 없음
    inline constexpr std::wstring_view INFINITE_TEXT{ L"계산 불가" };      // 무한대 (이룰 수 없는 목표)

    // 예외 메시지(UTF-8) → 화면 문구
    [[nodiscard]] std::wstring ToWideMessage(std::string_view message);

    // 큰 수: "3.90조" · "107.4억" · "89.5만" · 그보다 작으면 decimals 자리
    [[nodiscard]] std::wstring FormatCompact(double value, int decimals);

    // 횟수 "516.1회" (decimals 자리, 무한대면 "계산 불가")
    [[nodiscard]] std::wstring FormatCount(double value, int decimals);

    // 큰 횟수 "89.5만회"
    [[nodiscard]] std::wstring FormatCompactCount(double value, int decimals);

    // 개수 "12,968개"
    [[nodiscard]] std::wstring FormatPieces(double value);

    // 표 칸용 개수: 칸에 안 들어가는 1천만부터 짧게 "6.6억개" · "5,372.3만개"
    [[nodiscard]] std::wstring FormatTablePieces(double value);

    // 골드 "2,686,134 G" (decimals 0)
    [[nodiscard]] std::wstring FormatGold(double value);

    // 골드 짧게 "107.4억 G"
    [[nodiscard]] std::wstring FormatCompactGold(double value);

    // 총 골드 카드 "3조 8,961억 G" (1조 미만 · 10조 이상은 짧은 글자 하나로)
    [[nodiscard]] std::wstring FormatStatGold(double value);

    // 확률 % (작은 확률은 0 다음 유효 숫자 두 자리까지: 0.000112%)
    [[nodiscard]] std::wstring FormatPercent(double probability);

    // 작은 평균 (0.00241 · 2.37)
    [[nodiscard]] std::wstring FormatSmall(double value);

    // 확률 분수 "1 / 895,378" (1천만부터 "1 / 6,596만")
    [[nodiscard]] std::wstring FormatOdds(double probability);

    // 개월 "145개월 (약 12.1년)" (0이면 "바로 가능")
    [[nodiscard]] std::wstring FormatMonths(double months);

    // 년 "36.0년" (0이면 "바로 가능")
    [[nodiscard]] std::wstring FormatYears(double months);

    // 좁은 칸용 기간: 1년 미만 "7개월", 이상 "10.3년"
    [[nodiscard]] std::wstring FormatShortMonths(double months);

    // 비용 표 골드: 전체 숫자, 칸에 안 들어가는 10억부터는 짧게
    [[nodiscard]] std::wstring FormatTableGold(double value);

    // 옵션 종류 → 화면 이름 (서포터면 지원 이름)
    [[nodiscard]] std::wstring GetKindName(Models::CombatPhaseData::EnchantKind kind, bool isSupporter);

    // 옵션 종류 → 짧은 이름 ("스위" · 서포터면 "스위 지원")
    [[nodiscard]] std::wstring GetShortKindName(Models::CombatPhaseData::EnchantKind kind, bool isSupporter);

    // 옵션 수치 → "+2.17%" · "+4,712"
    [[nodiscard]] std::wstring FormatEnchantValue(Models::CombatPhaseData::EnchantKind kind, double value);

    // 최소 등급 글자 ("최상급" · "상급 이상")
    [[nodiscard]] std::wstring FormatGrade(Models::CombatPhaseData::EnchantGrade grade);

    // 줄 수 글자 ("1줄 이상" · "3줄 전부")
    [[nodiscard]] std::wstring FormatLines(int lineCount);

    // 저장된 입력 → 화면 입력 상태
    [[nodiscard]] InfusionInputState ToInputState(const Services::InfusionCalculator::InfusionRequest& request, bool useCharacter);

    // 화면 입력 상태 → 계산 입력 (빈 칸은 기본값, 범위는 Normalize가 맞춤)
    [[nodiscard]] Services::InfusionCalculator::InfusionRequest ToRequest(const InfusionInputState& input);

    // 체크 상자 글자 (확률표 순서 딜러 이름)
    [[nodiscard]] std::array<std::wstring, INFUSION_KIND_BOX_COUNT> MakeKindNames();

    // 서포터 체크 상자 글자 (스킬 위력 지원 · 스킬 피해 지원)
    [[nodiscard]] std::array<std::wstring, INFUSION_SUPPORT_BOX_COUNT> MakeSupportNames();

    // 지금 3줄 → 표시 글자 ("스위 최상급 · 마나 하급 · 물방 중급")
    [[nodiscard]] std::wstring FormatCurrentLines(std::span<const Services::InfusionCalculator::CurrentLine> lines);
}
