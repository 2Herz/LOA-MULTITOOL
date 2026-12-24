module LostArkMultiTool.Views.InfusionCalculatorManager;  // 마력 주입 계산기 매니저 모듈 구현 파일

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.APPExceptions;   // API 예외 종류 (키 오류 · 호출 한도 · 점검)
import LostArkMultiTool.Core.AppLogger;     // 종료 중 저장 실패 기록
import LostArkMultiTool.Core.BackgroundTask;   // 무기고 조회 (백그라운드)
import LostArkMultiTool.Core.LocalTime;     // 호출 한도 초기화 시각
import LostArkMultiTool.Core.MarketAPI;     // 무기고 조회 API (전투력 시뮬레이터와 같은 경로)
import LostArkMultiTool.Core.Input;         // 입력 모듈
import LostArkMultiTool.Core.Notifier;      // 알림 (저장 오류 · 불러오기 경고)
import LostArkMultiTool.Core.NumberFormat;  // 천 단위 콤마 숫자
import LostArkMultiTool.Core.Platform;      // 플랫폼 (화면 생성)
import LostArkMultiTool.Core.Renderer;      // 렌더러
import LostArkMultiTool.Core.TextEncoding;  // UTF-8 ↔ 화면 글자
import LostArkMultiTool.Core.ToolContext;   // 공용 서비스 묶음
import LostArkMultiTool.Models.CharacterArmory;   // 캐릭터 무기고 (장신구 · 팔찌 · 인장 · 성물 위상 · 마력 주입 줄)
import LostArkMultiTool.Models.CombatExtraState;  // 역할 (딜러 · 서포터, 아크 패시브 칭호로 판별된 값)
import LostArkMultiTool.Models.CombatPhaseData;   // 옵션 이름 · 수치 (GetEnchantValue · FindEnchantGrade) · 위상 기본 효과
import LostArkMultiTool.Models.RateLimitState;    // API 호출 한도 상태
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

        // ===== 캐릭터 조회 (문구는 전투력 시뮬레이터와 같게) =====
        constexpr std::wstring_view NOTICE_TITLE{ L"알림" };                 // 알림 제목
        constexpr std::wstring_view ERROR_TITLE{ L"오류" };                  // 오류 제목
        constexpr std::wstring_view RATE_LIMIT_TITLE{ L"호출 한도" };        // 호출 한도 제목
        constexpr std::wstring_view MAINTENANCE_TITLE{ L"API 서버 점검" };   // API 서버 점검 제목
        constexpr std::wstring_view API_KEY_ERROR_TITLE{ L"API 키 오류" };   // API 키 오류 제목
        constexpr std::wstring_view API_KEY_RETRY_TEXT{ L"\n\nAPI 키를 다시 입력할까요?" };   // API 키 재입력 질문
        constexpr std::wstring_view EMPTY_NAME_TEXT{ L"캐릭터 이름을 입력해 주세요." };   // 이름 입력 요청
        constexpr std::wstring_view RATE_SHORTAGE_FORMAT{ L"남은 호출이 부족해서 이번 조회는 건너뛰었어요.\n{} 이후 다시 시도해 주세요." };   // 호출 한도 부족
        constexpr std::wstring_view SEARCHING_FORMAT{ L"'{}' 무기고 조회 중..." };   // 조회 중 상태
        constexpr std::wstring_view SEARCH_DONE_FORMAT{ L"'{}' 조회를 마쳤어요." };   // 조회 완료 토스트
        constexpr std::wstring_view LOOKUP_DONE_FORMAT{ L"{} · {} · 마력 주입 부위 {}개{}{}" };   // 조회 상태 (이름 · 직업 · 부위 수 · 서포터 · 위상 정보 없음)
        constexpr std::wstring_view LOOKUP_SUPPORTER_TEXT{ L" · 서포터 자동 판별 (지원 옵션 이름)" };   // 서포터로 판별됨
        constexpr std::wstring_view LOOKUP_NO_PHASE_FORMAT{ L" · 위상 정보 없는 부위 {}개 (1위상으로 계산)" };   // 위상 정보가 없는 부위
        constexpr std::wstring_view LOOKUP_ERROR_FORMAT{ L"조회 실패 · {} ({})" };   // 조회 오류 (지금 무엇으로 계산 중인지)
        constexpr std::wstring_view LOOKUP_ERROR_PREVIOUS_TEXT{ L"이전 조회 결과로 계산 중" };   // 앞서 조회한 캐릭터가 있을 때
        constexpr std::wstring_view LOOKUP_ERROR_MANUAL_TEXT{ L"수동 입력으로 계산 중" };       // 조회한 캐릭터가 없을 때
        constexpr std::wstring_view LOOKUP_NO_PART_TEXT{ L"마력 주입 부위(성물 · 인장 · 장신구 · 팔찌)를 찾지 못했어요 · 수동 입력으로 계산 중" };   // 부위 없음
        constexpr std::wstring_view LOOKUP_MANUAL_FORMAT{ L"{} · 조회됨 · 지금은 수동 입력으로 계산 중" };   // 캐릭터 기준을 끔
        constexpr std::wstring_view TRIM_CHARACTERS{ L" 　" };   // 이름 양 끝에서 지울 글자 (일반 · 전각 공백)

        // 부위 표 순서 = 보구 2 → 장신구 6 (저장 키 · 무기고 칸)
        enum class ArmorySlot
        {
            SLOT_RELIC,       // 성물
            SLOT_SIGIL,       // 인장
            SLOT_NECKLACE,    // 목걸이 (m_accessoryItems[0])
            SLOT_EARRING_1,   // 귀걸이 1 ([1])
            SLOT_EARRING_2,   // 귀걸이 2 ([2])
            SLOT_RING_1,      // 반지 1 ([3])
            SLOT_RING_2,      // 반지 2 ([4])
            SLOT_BRACELET,    // 팔찌
            SLOT_COUNT        // 부위 수 (끝 표식)
        };
        constexpr std::size_t ARMORY_SLOT_COUNT{ static_cast<std::size_t>(ArmorySlot::SLOT_COUNT) };   // 부위 수 (8)
        constexpr std::array<std::string_view, ARMORY_SLOT_COUNT> SLOT_KEYS{ "성물", "인장", "목걸이", "귀걸이 1", "귀걸이 2", "반지 1", "반지 2", "팔찌" };   // 저장 키 · 화면 이름 (UTF-8)
        constexpr std::size_t FIRST_ACCESSORY_SLOT{ static_cast<std::size_t>(ArmorySlot::SLOT_NECKLACE) };   // 장신구 5칸이 시작하는 표 번호

        // 옵션 종류 짧은 이름 (EnchantKind 순서, 부위 표의 지금 3줄)
        constexpr std::array<std::wstring_view, PhaseData::ENCHANT_KIND_COUNT> SHORT_KIND_NAMES{
            L"스위", L"스피", L"기공", L"힘민지", L"마나", L"물방", L"마방", L"스위 지원", L"스피 지원" };
        constexpr std::wstring_view UNKNOWN_TEXT{ L"?" };               // 종류 · 등급을 모를 때
        constexpr std::wstring_view LINE_FORMAT{ L"{} {}" };            // "스위 최상급"
        constexpr std::wstring_view LINE_SEPARATOR{ L" · " };           // 줄 사이
        constexpr std::wstring_view NO_ENCHANT_TEXT{ L"주입 효과 없음" };   // 줄이 없을 때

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
        constexpr double TRILLION{ 1'000'000'000'000.0 };   // "조" 단위
        constexpr double STAT_GOLD_DETAIL_LIMIT{ 10.0 * TRILLION };   // 골드 카드에서 "n조 n억"으로 쓰는 끝 (이상은 카드에 안 들어가 "38.96조")
        constexpr double LARGE_COUNT_LIMIT{ 10'000'000.0 };   // 개수 · 확률 분수를 이 값부터 "만"으로 짧게 (표 · 카드 칸에 안 들어감)
        constexpr double TABLE_GOLD_LIMIT{ 1'000'000'000.0 };   // 비용 표에서 이 골드부터 짧게 표시
        constexpr double PERCENT_UNIT{ 100.0 };             // 확률 → %
        constexpr double PROBABILITY_UNIT{ static_cast<double>(Data::PROBABILITY_SCALE) };   // 만분율 → 확률
        constexpr double ODDS_DECIMAL_LIMIT{ 100.0 };       // "1 / n"에서 n이 이보다 작으면 소수 한 자리
        constexpr double SMALL_VALUE_LIMIT{ 0.1 };          // 이보다 작은 평균 변성 수는 유효 숫자 기준 자릿수
        constexpr int COUNT_DECIMALS{ 0 };       // 정수 개수
        constexpr int MEAN_DECIMALS{ 1 };        // 평균 횟수
        constexpr int COMPACT_DECIMALS{ 1 };     // "89.5만"
        constexpr int TRILLION_DECIMALS{ 2 };    // "3.90조" (100억 단위까지)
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
        constexpr std::wstring_view TRILLION_SUFFIX{ L"조" };          // 조 단위 글자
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
        constexpr std::wstring_view PRICE_FORMAT{ L"{} {} G" };   // 시세 줄 (시세 있음)
        constexpr std::wstring_view PRICE_EMPTY_FORMAT{ L"{} 없음" };   // 시세 줄 (시세 없음)
        constexpr std::wstring_view PRICE_TITLE_TEXT{ L"마력핵 시세 · " };   // 시세 줄 앞 이름
        constexpr std::wstring_view PRICE_GUIDE_TEXT{ L" → [시세 갱신]" };   // 시세가 하나라도 없을 때 안내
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
        constexpr std::wstring_view STAT_CHANCE_LABEL_FORMAT{ L"옵션 확률 (주입 1회) · {}" };      // 확률 카드 이름 (퍼센트까지)
        constexpr std::wstring_view STAT_INFUSION_LABEL_FORMAT{ L"옵션 평균 주입 · 50% {}회" };    // 주입 카드 이름 (중앙값까지)
        constexpr std::wstring_view STAT_QUANTILE_FORMAT{ L"90% {}회" };    // 주입 카드 작은 글자
        constexpr std::wstring_view STAT_GOLD_LABEL_FORMAT{ L"총 골드 · {}부위" };       // 골드 카드 이름
        constexpr std::wstring_view STAT_CONTROLLER_LABEL_FORMAT{ L"마력 제어기 · {}부위" };   // 제어기 카드 이름
        constexpr std::wstring_view STAT_GOLD_CORE_LABEL_FORMAT{ L"총 골드 (마력핵 포함) · {}부위" };   // 골드 카드 이름 (시세가 있어 마력핵 값까지 더했을 때)
        constexpr std::wstring_view STAT_GOLD_WITHOUT_CORE{ L"시세 없음" };   // 골드 카드: 시세 없음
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
        constexpr std::wstring_view MONTHS_FORMAT{ L"{}개월" };                     // 개월
        constexpr std::wstring_view MONTHS_YEARS_FORMAT{ L"{}개월 (약 {}년)" };     // 개월 + 년
        constexpr std::wstring_view YEARS_FORMAT{ L"{}년" };                        // 년
        constexpr std::wstring_view NOW_TEXT{ L"바로 가능" };                        // 부족분 없음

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

        // 큰 수: "3.90조" · "107.4억" · "89.5만" · 그보다 작으면 decimals 자리
        [[nodiscard]] std::wstring FormatCompact(double value, int decimals)
        {
            if (!std::isfinite(value)) return std::wstring{ INFINITE_TEXT };   // 이룰 수 없음
            if (value >= TRILLION) return FormatNumber(value / TRILLION, TRILLION_DECIMALS) + std::wstring{ TRILLION_SUFFIX };   // 조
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

        // 표 칸용 개수: 칸에 안 들어가는 1천만부터 짧게 "6.6억개" · "5,372.3만개"
        [[nodiscard]] std::wstring FormatTablePieces(double value)
        {
            if (!std::isfinite(value) || value < LARGE_COUNT_LIMIT) return FormatPieces(value);   // 그대로 "8,953,781개"
            return std::format(PIECE_FORMAT, FormatCompact(value, COUNT_DECIMALS));   // 단위 + "개"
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

        // 총 골드 카드 "3조 8,961억 G" (1조 미만 · 10조 이상은 짧은 글자 하나로)
        [[nodiscard]] std::wstring FormatStatGold(double value)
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

        // 확률 분수 "1 / 895,378" (1천만부터 "1 / 6,596만")
        [[nodiscard]] std::wstring FormatOdds(double probability)
        {
            if (!(probability > 0.0)) return std::wstring{ INFINITE_TEXT };   // 확률 0
            const double inverse{ 1.0 / probability };   // 평균 시도 수
            if (inverse >= LARGE_COUNT_LIMIT) return std::format(ODDS_FORMAT, FormatNumber(inverse / TEN_THOUSAND, COUNT_DECIMALS) + std::wstring{ TEN_THOUSAND_SUFFIX });   // 카드에 들어가게 만 단위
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

        // 좁은 칸용 기간: 1년 미만 "7개월", 이상 "10.3년"
        [[nodiscard]] std::wstring FormatShortMonths(double months)
        {
            return std::isfinite(months) && std::ceil(months) >= YEAR_MONTHS ? FormatYears(months) : FormatMonths(months);   // 1년부터는 년만
        }

        // 비용 표 골드: 전체 숫자, 칸에 안 들어가는 10억부터는 짧게
        [[nodiscard]] std::wstring FormatTableGold(double value)
        {
            return std::isfinite(value) && value >= TABLE_GOLD_LIMIT ? FormatCompactGold(value) : FormatGold(value);   // "129,136,693 G" · "12.9억 G"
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
        [[nodiscard]] InfusionInputState ToInputState(const Calc::InfusionRequest& request, bool useCharacter)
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
            input.m_ownedRelic = ToOptionalText(request.m_ownedControllers[static_cast<std::size_t>(PhaseData::EnchantGroup::GROUP_RELIC)]);           // 보유 보구 제어기 (0이면 빈 칸)
            input.m_ownedAccessory = ToOptionalText(request.m_ownedControllers[static_cast<std::size_t>(PhaseData::EnchantGroup::GROUP_ACCESSORY)]);   // 보유 장신구 제어기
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
            request.m_ownedControllers[static_cast<std::size_t>(PhaseData::EnchantGroup::GROUP_RELIC)] = ParseDigits(input.m_ownedRelic).value_or(0);           // 보유 보구 제어기 (비면 0)
            request.m_ownedControllers[static_cast<std::size_t>(PhaseData::EnchantGroup::GROUP_ACCESSORY)] = ParseDigits(input.m_ownedAccessory).value_or(0);   // 보유 장신구 제어기 (비면 0)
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

        // 이름 양 끝 공백 제거
        [[nodiscard]] std::wstring_view TrimSpaces(std::wstring_view text) noexcept
        {
            const std::size_t first{ text.find_first_not_of(TRIM_CHARACTERS) };   // 첫 글자
            if (first == std::wstring_view::npos) return {};                        // 전부 공백
            const std::size_t last{ text.find_last_not_of(TRIM_CHARACTERS) };     // 마지막 글자
            return text.substr(first, last - first + 1);                            // 공백을 뺀 부분
        }

        // 지금 3줄 → 표시 글자 ("스위 최상급 · 마나 하급 · 물방 중급")
        [[nodiscard]] std::wstring FormatCurrentLines(std::span<const Calc::CurrentLine> lines)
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
        m_view->SetOnLookup([this](const std::wstring& name) { RequestLookup(name); });   // 캐릭터 조회
        m_view->SetOnPartClicked([this](std::size_t row) { OnPartClicked(row); });       // 부위 포함 ↔ 제외
        m_view->SetInput(ToInputState(m_request, m_store->GetCharacter().m_useCharacter));   // 저장된 입력 채우기
        m_view->SetCharacterName(Core::TextEncoding::UTF8ToWide(m_store->GetCharacter().m_characterName));   // 마지막으로 조회한 이름 (조회는 버튼을 눌러야 함)
        m_view->SetCharacterMode(false, m_store->GetCharacter().m_useCharacter);   // 조회 전에는 수동 입력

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

        m_armoryTask.Wait();  // 진행 중인 무기고 조회가 끝날 때까지 (Application이 공용 API를 지우기 전에)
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

        if (m_armoryTask.IsReady()) FinishLookup();   // 무기고 조회가 끝났으면 반영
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

    namespace  // 캐릭터 기준 계산에서만 쓰는 문구 (파일 내부 전용 영역을 다시 엶)
    {
        constexpr std::wstring_view PART_TITLE_FORMAT{ L"부위별 목표 · {}" };                       // 부위 카드 제목 (캐릭터 이름)
        constexpr std::wstring_view PART_FOOTER_TEXT{ L"선택 칸 = 누르면 포함 ↔ 제외 · 위상 경험치는 API에 없어서 0 기준 · 달성 = 지금 3줄이 목표를 만족 (위상만 계산)" };   // 부위 표 아래 안내
        constexpr std::wstring_view SELECT_ON_TEXT{ L"포함" };            // 계산에 넣음
        constexpr std::wstring_view SELECT_OFF_TEXT{ L"제외" };           // 계산에서 뺌
        constexpr std::wstring_view PHASE_RANGE_FORMAT{ L"{} → {}" };     // "4 → 11"
        constexpr std::wstring_view PHASE_UNKNOWN_FORMAT{ L"? → {}" };    // 위상 정보 없음 (1위상으로 계산)
        constexpr std::wstring_view PHASE_TOTAL_FORMAT{ L"→ {}" };        // 합계 행: 목표 위상만
        constexpr std::wstring_view GOAL_REACHED_TEXT{ L"달성" };         // 지금 3줄이 목표를 만족
        constexpr std::wstring_view GOAL_PROGRESS_FORMAT{ L"{}/{}줄" };   // 맞는 줄 / 필요한 줄
        constexpr std::wstring_view GROUP_TOTAL_FORMAT{ L"{} 합계 ({})" };   // 묶음 합계 행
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
        constexpr std::wstring_view STAT_PHASE_CHARACTER_LABEL{ L"목표 위상까지 · 선택 부위 합" };   // 캐릭터 기준 위상 카드 이름
        constexpr std::wstring_view STAT_PHASE_CHARACTER_SUB{ L"천장 합 {}회" };                   // 캐릭터 기준 위상 카드 작은 글자
        constexpr std::wstring_view STAT_ALL_REACHED_SUB{ L"선택 부위 모두 달성" };                // 미달성 부위 없음
        constexpr std::wstring_view STAT_UNREACHED_FORMAT{ L"미달성 {}부위" };                // 확률 카드 작은 글자
        constexpr std::wstring_view STAT_SELECTED_GOLD_FORMAT{ L"총 골드 · 선택 {}부위" };         // 캐릭터 기준 골드 카드 이름
        constexpr std::wstring_view STAT_SELECTED_GOLD_CORE_FORMAT{ L"총 골드 (마력핵 포함) · 선택 {}부위" };   // 캐릭터 기준 (시세가 있을 때)
        constexpr std::wstring_view STAT_SELECTED_CONTROLLER_FORMAT{ L"마력 제어기 · 선택 {}부위" };   // 캐릭터 기준 제어기 카드 이름
        constexpr std::wstring_view CHARACTER_UNREALISTIC_FORMAT{ L"현실적으로 어려운 목표예요 · 부위당 평균 {} 번 · 미달성 {}부위 제어기 {}개 · 월 패키지 기준 {}" };   // 캐릭터 기준 경고
        constexpr std::wstring_view CHARACTER_UNREALISTIC_NO_TRANSMUTE_FORMAT{ L"현실적으로 어려운 목표예요 · 부위당 평균 {} 번 (변성 없이) · 미달성 {}부위 · 변성을 쓰면 평균 {} 번" };   // 변성 없이
        constexpr std::wstring_view CHARACTER_NOTICE_FORMAT{ L"{} · 선택 {}부위 (보구 {} · 장신구 {}) · 이미 달성 {}부위 · 목표 {}위상 · 위상 경험치 0 기준 (API에 없음) · 변성 경험치 미포함" };   // 캐릭터 기준 안내
        constexpr std::wstring_view NOTHING_SELECTED_TEXT{ L"계산할 부위를 하나도 고르지 않았어요 · 부위 표의 선택 칸을 눌러 넣어 주세요" };   // 선택 없음
        constexpr std::wstring_view VALUE_CHARACTER_TITLE_FORMAT{ L"달성 시 수치 · {}위상" };   // 캐릭터 기준 수치 카드 제목
        constexpr std::wstring_view VALUE_GROUP_NAME_FORMAT{ L"{} · {}" };       // "스킬 위력 · 보구"
        constexpr std::wstring_view BASE_EFFECT_GROUP_FORMAT{ L"위상 기본 효과 · {}" };   // "위상 기본 효과 · 보구"
        constexpr std::wstring_view COST_PER_PART_HEADER{ L"부위당" };   // 수동 비용 표 부위당 열 머리글
        constexpr std::wstring_view EACH_PART_TEXT{ L"각 부위" };         // 요약: 현재 위상 자리 (부위마다 다름)
    }

    // ===================== 사용자 동작 =====================

    void InfusionCalculatorManager::OnInputChanged()
    {
        if (!m_view || !m_store) return;   // 초기화 전

        const InfusionInputState input{ m_view->GetInput() };   // 화면 입력
        m_request = ToRequest(input);                            // 계산 입력 (범위 안으로)
        m_store->SetRequest(m_request);                          // 저장소에 반영 (파일 저장은 잠시 뒤)
        if (input.m_useCharacter != m_store->GetCharacter().m_useCharacter)   // 캐릭터 기준 체크가 바뀌었으면
        {
            Services::InfusionCharacterSettings settings{ m_store->GetCharacter() };   // 지금 설정
            settings.m_useCharacter = input.m_useCharacter;   // 새 값
            m_store->SetCharacter(std::move(settings));       // 저장소에 반영
            m_view->SetCharacterMode(m_hasArmory && !m_parts.empty(), input.m_useCharacter);   // 수동 칸 잠금 · 표 바꾸기 (부위가 있을 때만 캐릭터 기준)
        }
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

    void InfusionCalculatorManager::OnPartClicked(std::size_t row)
    {
        if (row >= m_parts.size() || row >= m_partSelected.size()) return;   // 합계 행 · 범위 밖은 무시 (경계 검사)
        m_partSelected[row] = !m_partSelected[row];   // 포함 ↔ 제외
        StoreSelection();                             // 저장소에 기록
        m_isDirty = true;                             // 저장할 것 있음
        m_saveDelaySeconds = 0.0;                     // 지연 초기화
        Recalculate();                                // 다시 계산
    }

    // ===================== 캐릭터 조회 =====================

    void InfusionCalculatorManager::RequestLookup(const std::wstring& characterName)
    {
        if (!m_context || !m_view) return;   // 초기화 전
        const std::wstring_view trimmedName{ TrimSpaces(characterName) };   // 양 끝 공백을 뺀 이름
        if (trimmedName.empty())   // 이름이 비었으면
        {
            m_context->m_notifier.ShowMessage(std::wstring{ NOTICE_TITLE }, std::wstring{ EMPTY_NAME_TEXT }, Core::NoticeKind::NOTICE_INFO, nullptr);   // 이름 입력 안내
            return;
        }
        if (m_armoryTask.IsRunning()) return;   // 이미 조회 중이면 겹치지 않게

        // 남은 호출이 안전 여유분 이하면 건너뜀 (다른 툴과 키를 함께 쓰므로, 전투력 시뮬레이터와 같은 확인)
        const std::int64_t now{ Core::LocalTime::GetUnixSeconds() };   // 지금 시각 (초)
        const Models::RateLimitState rate{ m_context->m_marketAPI.GetRateLimit() };   // 호출 한도 상태
        if (rate.IsExhausted(now))   // 남은 호출이 부족하면
        {
            m_context->m_notifier.ShowMessage(std::wstring{ NOTICE_TITLE },
                std::format(RATE_SHORTAGE_FORMAT, Core::LocalTime::FormatClock(rate.GetResetAtLocal().value_or(now))), Core::NoticeKind::NOTICE_INFO, nullptr);   // 부족 안내
            return;
        }

        m_lookupError.reset();                // 이전 오류 지움
        m_view->SetLookupBusy(true);          // 조회 중 표시
        m_view->SetLookupStatus(std::format(SEARCHING_FORMAT, trimmedName), false);   // 조회 중 상태
        Core::MarketAPI* marketAPI{ &m_context->m_marketAPI };   // API (백그라운드에서 사용, Shutdown이 끝날 때까지 기다림)
        m_armoryTask.Start([marketAPI, name = Core::TextEncoding::WideToUTF8(trimmedName)] { return marketAPI->GetArmory(name); });   // 무기고 조회 1회
    }

    // 조회가 끝남 → 반영 · 오류 안내 (전투력 시뮬레이터와 같은 방식)
    void InfusionCalculatorManager::FinishLookup()
    {
        m_view->SetLookupBusy(false);   // 조회 중 표시 해제
        std::optional<std::string> keyError;   // API 키 오류 메시지
        try
        {
            const Models::CharacterArmory armory{ m_armoryTask.TakeResult() };   // 백그라운드 예외는 여기서 다시 던져짐
            ApplyArmory(armory);   // 부위 목록 · 서포터 · 선택 복원
            m_context->m_notifier.ShowToast(std::format(SEARCH_DONE_FORMAT, ToWideMessage(armory.m_characterName)), Core::NoticeKind::NOTICE_SUCCESS);   // 조회 완료 토스트
        }
        catch (const Core::APIKeyInvalidException& error)   // API 키 오류
        {
            keyError = error.what();                    // 화면 갱신 뒤에 재입력 질문
            m_lookupError = ToWideMessage(error.what());   // 조회 줄에 표시
        }
        catch (const Core::APIRateLimitException& error)   // 호출 한도 초과
        {
            m_lookupError = ToWideMessage(error.what());   // 조회 줄에 표시
            m_context->m_notifier.ShowMessage(std::wstring{ RATE_LIMIT_TITLE }, *m_lookupError, Core::NoticeKind::NOTICE_WARNING, nullptr);   // 경고
        }
        catch (const Core::APIMaintenanceException& error)   // 서버 점검
        {
            m_lookupError = ToWideMessage(error.what());   // 조회 줄에 표시
            m_context->m_notifier.ShowMessage(std::wstring{ MAINTENANCE_TITLE }, *m_lookupError, Core::NoticeKind::NOTICE_INFO, nullptr);   // 안내
        }
        catch (const std::exception& error)   // 없는 캐릭터 · 통신 오류 등
        {
            m_lookupError = ToWideMessage(error.what());   // 조회 줄에 표시
            m_context->m_notifier.ShowMessage(std::wstring{ ERROR_TITLE }, *m_lookupError, Core::NoticeKind::NOTICE_ERROR, nullptr);   // 오류
        }

        Recalculate();   // 화면 전체 갱신 (실패하면 이전 조회 결과 · 수동 입력 그대로)
        if (keyError.has_value()) HandleAPIKeyError(*keyError);   // 키 오류면 다시 입력할지 질문
    }

    // API 키 오류(401): 창이 보이면 다시 입력할지 묻고, 숨어 있으면 토스트 (다른 탭과 같음)
    void InfusionCalculatorManager::HandleAPIKeyError(const std::string& message)
    {
        const std::wstring reason{ ToWideMessage(message) };   // 오류 이유
        if (!m_context->m_platform.IsWindowShown())   // 창이 숨어 있으면
        {
            m_context->m_notifier.ShowToast(reason, Core::NoticeKind::NOTICE_ERROR);   // 토스트만
            return;
        }
        m_context->m_notifier.AskYesNo(std::wstring{ API_KEY_ERROR_TITLE }, reason + std::wstring{ API_KEY_RETRY_TEXT },
            [openAPIKeyDialog = m_context->m_openAPIKeyDialog](bool isYes)   // 예 → API 키 입력창
        {
            if (isYes && openAPIKeyDialog) openAPIKeyDialog();   // 입력창 열기
        });
    }

    // 무기고 → 부위 목록 (보구 2 → 장신구 6 순서, 장착한 부위만) · 서포터 자동 판별 · 같은 캐릭터면 저장한 선택 복원
    void InfusionCalculatorManager::ApplyArmory(const Models::CharacterArmory& armory)
    {
        // 표 순서대로 무기고 칸 (성물 · 인장 · 장신구 5칸 · 팔찌)
        std::array<const std::optional<Models::GearItem>*, ARMORY_SLOT_COUNT> items{};   // 부위별 장비 (없으면 nullopt를 가리킴)
        items[static_cast<std::size_t>(ArmorySlot::SLOT_RELIC)] = &armory.m_relicItem;        // 성물
        items[static_cast<std::size_t>(ArmorySlot::SLOT_SIGIL)] = &armory.m_sigilItem;        // 인장
        for (std::size_t index{}; index < armory.m_accessoryItems.size() && FIRST_ACCESSORY_SLOT + index < static_cast<std::size_t>(ArmorySlot::SLOT_BRACELET); ++index)   // 장신구 5칸 (목걸이 · 귀걸이 2 · 반지 2)
        {
            items[FIRST_ACCESSORY_SLOT + index] = &armory.m_accessoryItems[index];   // 목걸이 · 귀걸이 1 · 2 · 반지 1 · 2
        }
        items[static_cast<std::size_t>(ArmorySlot::SLOT_BRACELET)] = &armory.m_braceletItem;  // 팔찌

        std::vector<ArmoryPart> parts;   // 새 부위 목록
        for (std::size_t slot{}; slot < ARMORY_SLOT_COUNT; ++slot)   // 표 순서대로
        {
            if (items[slot] == nullptr || !items[slot]->has_value()) continue;   // 안 낀 부위는 뺌
            const Models::GearItem& item{ **items[slot] };   // 장비
            const std::optional<PhaseData::EnchantGroup> group{ PhaseData::FindEnchantGroup(item.m_type) };   // 보구 / 장신구 (Type으로 판별)
            if (!group.has_value()) continue;   // 마력 주입 부위가 아니면 뺌

            ArmoryPart part;   // 부위 하나
            part.m_key = std::string{ SLOT_KEYS[slot] };   // 저장 키
            part.m_itemName = item.m_name;                 // 아이템 이름
            part.m_gradeName = item.m_grade;               // 아이템 등급
            part.m_group = *group;                         // 묶음
            part.m_phase = item.m_enchantLevel;            // 위상 (0 = 정보 없음)
            for (const Models::GearEffectLine& effect : item.m_enchantLines)   // 툴팁 마력 주입 줄마다 (전투력 시뮬레이터와 같은 해석)
            {
                Calc::CurrentLine line;   // 줄 하나
                line.m_kind = PhaseData::ParseEnchantKind(effect.m_name);   // 이름 → 종류
                if (line.m_kind.has_value()) line.m_grade = PhaseData::FindEnchantGrade(*group, *line.m_kind, part.m_phase, effect.m_value);   // 그 위상 표에서 등급 찾기
                part.m_lines.push_back(line);   // 줄 추가
            }
            part.m_linesText = FormatCurrentLines(part.m_lines);   // 표시 글자
            parts.push_back(std::move(part));   // 목록에 추가
        }

        // 선택 복원: 같은 캐릭터를 다시 조회했고 저장한 선택이 있으면 그대로, 아니면 장착 부위 전부
        Services::InfusionCharacterSettings settings{ m_store->GetCharacter() };   // 저장된 설정
        const bool isSameCharacter{ settings.m_characterName == armory.m_characterName && settings.m_hasSelection };   // 같은 캐릭터 · 선택 기록 있음
        m_partSelected.assign(parts.size(), true);   // 기본 = 전부 포함
        if (isSameCharacter)   // 저장한 선택 복원
        {
            for (std::size_t index{}; index < parts.size(); ++index) m_partSelected[index] = std::ranges::contains(settings.m_selectedParts, parts[index].m_key);   // 저장 목록에 있는 부위만
        }
        settings.m_characterName = armory.m_characterName;   // 마지막 조회 이름
        settings.m_useCharacter = true;                      // 조회에 성공하면 캐릭터 기준으로
        m_store->SetCharacter(std::move(settings));          // 저장소에 반영

        m_parts = std::move(parts);                          // 부위 목록 확정
        m_partPlans.clear();                                 // 계산 결과는 다시
        m_characterName = armory.m_characterName;            // 조회한 이름
        m_className = armory.m_className;                    // 직업
        m_hasArmory = true;                                  // 조회 성공
        StoreSelection();                                    // 지금 선택 기록 (처음 조회면 전부)

        // 서포터 자동 판별 (아크 패시브 칭호 → 역할, 전투력 시뮬레이터와 같은 값) → 지원 옵션 이름 (수동 체크로 다시 바꿀 수 있음)
        m_isAutoSupporter = armory.m_extra.m_role == Models::CombatRole::ROLE_SUPPORTER;   // 서포터인지
        m_request.m_isSupporter = m_isAutoSupporter;   // 공통 입력에 반영
        m_store->SetRequest(m_request);                // 저장소에 반영
        m_view->SetInput(ToInputState(m_request, true));   // 화면 입력 (서포터 체크 · 캐릭터 기준 체크)
        m_view->SetCharacterName(Core::TextEncoding::UTF8ToWide(armory.m_characterName));   // 이름 칸 = 실제 캐릭터 이름
        m_view->SetCharacterMode(!m_parts.empty(), true);   // 부위가 있으면 캐릭터 기준
        m_isDirty = true;          // 저장할 것 있음
        m_saveDelaySeconds = 0.0;  // 지연 초기화
    }

    void InfusionCalculatorManager::StoreSelection()
    {
        if (!m_store) return;   // 정리 뒤
        Services::InfusionCharacterSettings settings{ m_store->GetCharacter() };   // 지금 설정
        settings.m_selectedParts.clear();   // 다시 채움
        for (std::size_t index{}; index < m_parts.size() && index < m_partSelected.size(); ++index)   // 부위마다
        {
            if (m_partSelected[index]) settings.m_selectedParts.push_back(m_parts[index].m_key);   // 포함한 부위 키
        }
        settings.m_hasSelection = true;            // 선택 기록 있음
        m_store->SetCharacter(std::move(settings)); // 저장소에 반영
    }

    bool InfusionCalculatorManager::IsCharacterMode() const noexcept
    {
        return m_hasArmory && !m_parts.empty() && m_store && m_store->GetCharacter().m_useCharacter;   // 조회 성공 · 부위 있음 · 캐릭터 기준 켬
    }

    // ===================== 계산 · 화면 =====================

    std::optional<double> InfusionCalculatorManager::FindCorePrice(PhaseData::EnchantGroup group) const
    {
        if (!m_priceProvider) return std::nullopt;   // 시세 연결 없음
        const std::optional<double> price{ m_priceProvider->FindMaterialPrice(Data::GetCoreMaterialKey(group)) };   // 그 묶음 마력핵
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

        // 수동 입력 (조회 전 · 캐릭터 기준을 껐을 때, 캐릭터 기준에서도 옵션 확률 카드에 씀)
        m_corePrice = FindCorePrice(m_request.m_group);                      // 수동 부위 종류의 마력핵 시세
        m_plan = Calc::Calculate(m_request);                                 // 위상 · 옵션 (부위당)
        m_cost = Calc::CalculateCost(m_request, m_plan, m_corePrice);        // 비용 (부위 수 · 시세)

        // 캐릭터 부위: 부위마다 현재 위상 → 목표 위상, 지금 3줄이 목표를 만족하면 옵션 시도에서 뺌
        const Calc::InfusionRequest normalized{ Calc::Normalize(m_request) };   // 공통 입력
        const Calc::OptionGoal goal{ normalized.m_kinds, normalized.m_minGrade, normalized.m_lineCount };   // 옵션 목표
        const std::array<std::optional<double>, Calc::GROUP_COUNT> prices{ FindCorePrice(PhaseData::EnchantGroup::GROUP_RELIC), FindCorePrice(PhaseData::EnchantGroup::GROUP_ACCESSORY) };   // 묶음별 시세
        m_partPlans.clear();   // 다시 계산
        std::vector<Calc::PartPlan> selectedPlans;   // 선택한 부위 결과 (합계용)
        for (std::size_t index{}; index < m_parts.size(); ++index)   // 부위마다
        {
            const ArmoryPart& part{ m_parts[index] };   // 부위
            const int phase{ std::max(part.m_phase, PhaseData::MIN_PHASE) };   // 위상 정보가 없으면 1위상으로
            const bool isReached{ Calc::IsOptionReached(goal, part.m_lines) };   // 이미 달성
            m_partPlans.push_back(Calc::CalculatePart(normalized, part.m_group, phase, isReached, prices[static_cast<std::size_t>(part.m_group)]));   // 부위 계산
            if (index < m_partSelected.size() && m_partSelected[index]) selectedPlans.push_back(m_partPlans.back());   // 선택한 부위만 합계
        }
        m_partTotal = Calc::SumParts(selectedPlans, normalized);   // 선택 부위 합계

        RefreshSetup();   // 시세 줄 · 요약 · 조회 상태
        RefreshStats();   // 통계 카드 · 안내
        if (IsCharacterMode()) RefreshParts();   // 부위 표
        else RefreshPhase();                     // 위상 표
        RefreshCost();    // 비용 표
        RefreshValue();   // 수치 표
    }

    void InfusionCalculatorManager::RefreshSetup()
    {
        const bool isCharacter{ IsCharacterMode() };   // 캐릭터 기준
        const std::wstring groupName{ Core::TextEncoding::UTF8ToWide(Data::GetGroupName(m_request.m_group)) };   // "보구" · "장신구"

        // 시세 줄 (캐릭터 기준이면 두 묶음 모두)
        if (!m_priceProvider) m_view->SetPriceText(std::wstring{ PRICE_UNLINKED_TEXT }, true);   // 시세 연결 없음
        else
        {
            std::wstring priceText;   // 시세 글자
            bool isMissing{};         // 하나라도 없으면 주의 색
            for (const PhaseData::EnchantGroup group : GROUP_BY_INDEX)   // 보구 · 장신구
            {
                if (!isCharacter && group != m_request.m_group) continue;   // 수동이면 고른 종류만
                const std::wstring name{ Core::TextEncoding::UTF8ToWide(Data::GetGroupName(group)) };   // 묶음 이름
                const std::optional<double> price{ FindCorePrice(group) };   // 시세
                if (!priceText.empty()) priceText += LINE_SEPARATOR;          // 사이
                priceText += price.has_value() ? std::format(PRICE_FORMAT, name, FormatNumber(*price, COUNT_DECIMALS)) : std::format(PRICE_EMPTY_FORMAT, name);   // 묶음 시세
                isMissing = isMissing || !price.has_value();   // 시세 없음
            }
            m_view->SetPriceText(std::format(L"{}{}{}", PRICE_TITLE_TEXT, priceText, isMissing ? PRICE_GUIDE_TEXT : std::wstring_view{}), isMissing);   // 반영
        }

        // 조회 줄 상태
        const bool isLookupRunning{ m_armoryTask.IsRunning() };   // 조회 중이면 RequestLookup이 띄운 글자 그대로
        if (isLookupRunning) m_view->SetLookupBusy(true);          // 조회 중 버튼 상태 유지
        else if (m_lookupError.has_value()) m_view->SetLookupStatus(std::format(LOOKUP_ERROR_FORMAT, *m_lookupError,
            isCharacter ? LOOKUP_ERROR_PREVIOUS_TEXT : LOOKUP_ERROR_MANUAL_TEXT), true);   // 조회 오류
        else if (m_hasArmory && m_parts.empty()) m_view->SetLookupStatus(std::wstring{ LOOKUP_NO_PART_TEXT }, true);         // 부위 없음
        else if (m_hasArmory && !isCharacter) m_view->SetLookupStatus(std::format(LOOKUP_MANUAL_FORMAT, ToWideMessage(m_characterName)), false);   // 수동 입력으로 계산 중
        else if (m_hasArmory)   // 캐릭터 기준
        {
            const auto noPhaseCount{ std::ranges::count_if(m_parts, [](const ArmoryPart& part) { return part.m_phase < PhaseData::MIN_PHASE; }) };   // 위상 정보 없는 부위
            m_view->SetLookupStatus(std::format(LOOKUP_DONE_FORMAT, ToWideMessage(m_characterName), ToWideMessage(m_className), m_parts.size(),
                m_isAutoSupporter ? std::wstring{ LOOKUP_SUPPORTER_TEXT } : std::wstring{},
                noPhaseCount > 0 ? std::format(LOOKUP_NO_PHASE_FORMAT, noPhaseCount) : std::wstring{}), false);   // 이름 · 직업 · 부위 수
        }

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
        const std::wstring_view transmuteText{ m_request.m_useTransmute ? TRANSMUTE_ON_TEXT : TRANSMUTE_OFF_TEXT };   // 변성
        if (isCharacter)   // 캐릭터 기준: 이름 · 선택 부위 수 · 목표 위상
        {
            m_view->SetSetupSummary(std::format(SUMMARY_FORMAT, ToWideMessage(m_characterName), m_partTotal.m_partCount, EACH_PART_TEXT, m_request.m_targetPhase, optionText, transmuteText));   // 머리말 요약
        }
        else
        {
            m_view->SetSetupSummary(std::format(SUMMARY_FORMAT, groupName, m_request.m_partCount, std::to_wstring(m_request.m_currentPhase), m_request.m_targetPhase, optionText, transmuteText));   // 머리말 요약
        }
    }

    void InfusionCalculatorManager::RefreshStats()
    {
        if (IsCharacterMode())   // 캐릭터 기준은 선택 부위 합계로
        {
            std::array<InfusionStatText, INFUSION_STAT_COUNT> stats{};   // 카드 글자
            const Calc::PartTotal& total{ m_partTotal };   // 선택 부위 합계
            const int unreached{ total.m_partCount - total.m_reachedCount };   // 옵션을 노리는 부위 수
            const bool hasOption{ m_plan.m_hasOptionGoal };   // 옵션 목표가 있는지 (확률은 부위와 무관)
            const bool usesController{ hasOption && m_request.m_useTransmute && unreached > 0 };   // 제어기를 쓰는지

            InfusionStatText& phaseStat{ stats[static_cast<std::size_t>(InfusionStat::STAT_PHASE)] };   // 위상 카드
            phaseStat.m_label = std::wstring{ STAT_PHASE_CHARACTER_LABEL };                            // 이름
            phaseStat.m_value = FormatCount(total.m_phaseMean, MEAN_DECIMALS);                         // 평균 합
            phaseStat.m_sub = std::format(STAT_PHASE_CHARACTER_SUB, FormatNumber(total.m_phaseCeiling, COUNT_DECIMALS));   // 천장 합

            InfusionStatText& chanceStat{ stats[static_cast<std::size_t>(InfusionStat::STAT_CHANCE)] };       // 확률 카드
            InfusionStatText& infusionStat{ stats[static_cast<std::size_t>(InfusionStat::STAT_INFUSION)] };   // 주입 카드
            if (hasOption && unreached > 0)   // 노릴 부위가 있으면
            {
                chanceStat.m_value = FormatOdds(m_plan.m_option.m_successChance);   // "1 / 8.2"
                chanceStat.m_label = std::format(STAT_CHANCE_LABEL_FORMAT, FormatPercent(m_plan.m_option.m_successChance));   // 이름 옆 퍼센트
                chanceStat.m_sub = std::format(STAT_UNREACHED_FORMAT, unreached);   // 미달성 부위
                infusionStat.m_value = FormatCompactCount(m_plan.m_optionMean, MEAN_DECIMALS);   // 부위당 평균
                infusionStat.m_label = std::format(STAT_INFUSION_LABEL_FORMAT,
                    m_plan.m_optionMedian.has_value() ? FormatCompact(static_cast<double>(*m_plan.m_optionMedian), COUNT_DECIMALS) : std::wstring{ NO_VALUE_TEXT });   // 이름 옆 중앙값 (50%)
                infusionStat.m_sub = std::format(STAT_QUANTILE_FORMAT,
                    m_plan.m_optionUnlucky.has_value() ? FormatCompact(static_cast<double>(*m_plan.m_optionUnlucky), COUNT_DECIMALS) : std::wstring{ NO_VALUE_TEXT });   // 90% 지점
            }
            else   // 옵션 목표가 없거나 모두 달성
            {
                chanceStat.m_sub = std::wstring{ hasOption ? STAT_ALL_REACHED_SUB : STAT_NO_OPTION_SUB };     // 안내
                infusionStat.m_sub = std::wstring{ hasOption ? STAT_ALL_REACHED_SUB : STAT_NO_OPTION_SUB };   // 안내
            }

            InfusionStatText& goldStat{ stats[static_cast<std::size_t>(InfusionStat::STAT_GOLD)] };   // 골드 카드
            goldStat.m_label = total.m_totalGold.has_value() ? std::format(STAT_SELECTED_GOLD_CORE_FORMAT, total.m_partCount) : std::format(STAT_SELECTED_GOLD_FORMAT, total.m_partCount);              // 이름
            goldStat.m_value = FormatStatGold(total.m_totalGold.value_or(total.m_gold));            // 총 골드 (시세 없으면 골드만)
            if (!total.m_totalGold.has_value()) goldStat.m_sub = std::wstring{ STAT_GOLD_WITHOUT_CORE };   // 시세가 없으면 마력핵 값이 빠졌다고 안내
            goldStat.m_isCaution = !total.m_totalGold.has_value();   // 시세 없으면 주의 색

            InfusionStatText& controllerStat{ stats[static_cast<std::size_t>(InfusionStat::STAT_CONTROLLER)] };   // 제어기 카드
            controllerStat.m_label = std::format(STAT_SELECTED_CONTROLLER_FORMAT, total.m_partCount);           // 이름
            controllerStat.m_value = FormatPieces(usesController ? total.m_controllers : 0.0);                   // 제어기 합
            if (!usesController) controllerStat.m_sub = std::wstring{ !hasOption ? STAT_NO_OPTION_SUB : (unreached == 0 ? STAT_ALL_REACHED_SUB : STAT_NO_TRANSMUTE) };   // 안 씀
            else if (total.m_packageMonths > 0.0) controllerStat.m_sub = std::format(STAT_PACKAGE_FORMAT, FormatShortMonths(total.m_packageMonths));   // 기간 (긴 쪽)
            else controllerStat.m_sub = std::wstring{ STAT_OWNED_ENOUGH };   // 보유분으로 충분
            controllerStat.m_isCaution = usesController && total.m_packageMonths >= UNREALISTIC_MONTHS;   // 1년 이상
            m_view->ShowStats(stats);   // 카드 반영

            // 안내 · 경고 한 줄 (합계 기준)
            const bool isUnrealistic{ hasOption && unreached > 0 && (m_plan.m_optionMean >= UNREALISTIC_INFUSIONS || (usesController && total.m_packageMonths >= UNREALISTIC_MONTHS)) };   // 비현실적 목표
            const int relicCount{ total.m_groups[static_cast<std::size_t>(PhaseData::EnchantGroup::GROUP_RELIC)].m_partCount };           // 선택 보구 수
            const int accessoryCount{ total.m_groups[static_cast<std::size_t>(PhaseData::EnchantGroup::GROUP_ACCESSORY)].m_partCount };   // 선택 장신구 수
            if (total.m_partCount == 0) m_view->SetNotice(std::wstring{ NOTHING_SELECTED_TEXT }, true);   // 선택 없음
            else if (isUnrealistic && usesController)   // 변성을 써도 어려움
            {
                m_view->SetNotice(std::format(CHARACTER_UNREALISTIC_FORMAT, FormatCompact(m_plan.m_optionMean, COUNT_DECIMALS), unreached,
                    FormatNumber(total.m_controllers, COUNT_DECIMALS), FormatYears(total.m_packageMonths)), true);   // 경고
            }
            else if (isUnrealistic)   // 변성 없이 어려움
            {
                m_view->SetNotice(std::format(CHARACTER_UNREALISTIC_NO_TRANSMUTE_FORMAT, FormatCompact(m_plan.m_optionMean, COUNT_DECIMALS), unreached,
                    FormatCompact(m_plan.m_withTransmuteMean, COUNT_DECIMALS)), true);   // 경고
            }
            else
            {
                m_view->SetNotice(std::format(CHARACTER_NOTICE_FORMAT, ToWideMessage(m_characterName), total.m_partCount, relicCount, accessoryCount,
                    total.m_reachedCount, m_request.m_targetPhase), false);   // 안내
            }
            return;
        }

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
            infusionStat.m_label = std::format(STAT_INFUSION_LABEL_FORMAT,
                m_plan.m_optionMedian.has_value() ? FormatCompact(static_cast<double>(*m_plan.m_optionMedian), COUNT_DECIMALS) : std::wstring{ NO_VALUE_TEXT });   // 이름 옆 중앙값 (50%)
            infusionStat.m_sub = std::format(STAT_QUANTILE_FORMAT,
                m_plan.m_optionUnlucky.has_value() ? FormatCompact(static_cast<double>(*m_plan.m_optionUnlucky), COUNT_DECIMALS) : std::wstring{ NO_VALUE_TEXT });   // 90% 지점
        }
        else   // 옵션 목표가 없으면
        {
            chanceStat.m_sub = std::wstring{ STAT_NO_OPTION_SUB };     // 안내 (값은 "-")
            infusionStat.m_sub = std::wstring{ STAT_NO_OPTION_SUB };   // 안내 (값은 "-")
        }

        // 골드 카드
        InfusionStatText& goldStat{ stats[static_cast<std::size_t>(InfusionStat::STAT_GOLD)] };   // 골드 카드
        goldStat.m_value = FormatStatGold(m_cost.m_totalGold.value_or(m_cost.m_gold));       // 총 골드 (시세 없으면 골드만)
        if (!m_cost.m_totalGold.has_value()) goldStat.m_sub = std::wstring{ STAT_GOLD_WITHOUT_CORE };   // 시세가 없으면 마력핵 값이 빠졌다고 안내
        goldStat.m_isCaution = !m_cost.m_totalGold.has_value();   // 시세 없으면 주의 색

        // 제어기 카드
        InfusionStatText& controllerStat{ stats[static_cast<std::size_t>(InfusionStat::STAT_CONTROLLER)] };   // 제어기 카드
        const bool usesController{ m_plan.m_hasOptionGoal && m_request.m_useTransmute };   // 제어기를 쓰는지
        controllerStat.m_value = usesController ? FormatPieces(m_cost.m_controllers) : FormatPieces(0.0);   // 평균 제어기
        if (!usesController) controllerStat.m_sub = std::wstring{ m_plan.m_hasOptionGoal ? STAT_NO_TRANSMUTE : STAT_NO_OPTION_SUB };   // 안 씀
        else if (m_cost.m_packageMonths > 0.0) controllerStat.m_sub = std::format(STAT_PACKAGE_FORMAT, FormatShortMonths(m_cost.m_packageMonths));   // 부족분 기간
        else controllerStat.m_sub = std::wstring{ STAT_OWNED_ENOUGH };   // 보유분으로 충분
        controllerStat.m_isCaution = usesController && m_cost.m_packageMonths >= UNREALISTIC_MONTHS;   // 1년 이상이면 주의 색

        goldStat.m_label = m_cost.m_totalGold.has_value() ? std::format(STAT_GOLD_CORE_LABEL_FORMAT, m_request.m_partCount) : std::format(STAT_GOLD_LABEL_FORMAT, m_request.m_partCount);              // 골드 카드 이름 (부위 수)
        controllerStat.m_label = std::format(STAT_CONTROLLER_LABEL_FORMAT, m_request.m_partCount);  // 제어기 카드 이름 (부위 수)
        m_view->ShowStats(stats);   // 카드 반영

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


    // 부위 표: 부위마다 선택 · 이름 · 위상 · 지금 3줄 · 달성 · 평균 주입 · 골드 · 마력핵 · 제어기, 맨 아래 묶음 합계 · 선택 합계
    void InfusionCalculatorManager::RefreshParts()
    {
        const Calc::InfusionRequest normalized{ Calc::Normalize(m_request) };   // 공통 입력
        const Calc::OptionGoal goal{ normalized.m_kinds, normalized.m_minGrade, normalized.m_lineCount };   // 옵션 목표
        const bool hasOption{ std::ranges::any_of(normalized.m_kinds, std::identity{}) };   // 옵션 목표가 있는지
        const std::wstring none{ NO_VALUE_TEXT };   // 빈 칸 글자
        std::vector<InfusionPartRow> rows;   // 표 행
        for (std::size_t index{}; index < m_parts.size() && index < m_partPlans.size(); ++index)   // 부위마다
        {
            const ArmoryPart& part{ m_parts[index] };          // 부위
            const Calc::PartPlan& plan{ m_partPlans[index] };  // 계산 결과
            const bool isSelected{ index < m_partSelected.size() && m_partSelected[index] };   // 포함 여부
            const bool usesController{ plan.m_plan.m_hasOptionGoal && normalized.m_useTransmute };   // 이 부위가 제어기를 쓰는지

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
            row.m_controllers = usesController ? FormatPieces(plan.m_cost.m_controllers) : none;   // 제어기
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
            row.m_controllers = usesController ? FormatPieces(total.m_controllers) : none;   // 제어기 합
            rows.push_back(std::move(row));                  // 행 추가
            return rows.size() - 1;                          // 추가한 행 번호 (골드 칸을 채우려고)
        } };
        const bool usesController{ hasOption && normalized.m_useTransmute };   // 제어기를 쓰는지
        for (const PhaseData::EnchantGroup group : GROUP_BY_INDEX)   // 보구 · 장신구
        {
            const Calc::GroupTotal& total{ m_partTotal.m_groups[static_cast<std::size_t>(group)] };   // 묶음 합계
            if (total.m_partCount == 0) continue;   // 고른 부위가 없는 묶음
            const std::size_t row{ addTotal(std::format(GROUP_TOTAL_FORMAT, Core::TextEncoding::UTF8ToWide(Data::GetGroupName(group)), total.m_partCount), total,
                total.m_coreGold.has_value(), usesController && total.m_controllers > 0.0) };   // 묶음 합계 행
            rows[row].m_gold = FormatCompactGold(total.m_gold + total.m_coreGold.value_or(0.0));   // 골드 + 마력핵 환산 (시세 없으면 골드만)
            rows[row].m_cores = FormatTablePieces(total.m_cores);   // 마력핵 (같은 종류)
        }
        const std::size_t totalRow{ addTotal(std::format(SELECTED_TOTAL_FORMAT, m_partTotal.m_partCount), m_partTotal, m_partTotal.m_totalGold.has_value(), false) };   // 선택 합계 행
        rows[totalRow].m_gold = FormatCompactGold(m_partTotal.m_totalGold.value_or(m_partTotal.m_gold));   // 총 골드 (시세 없으면 골드만)
        rows[totalRow].m_cores = none;   // 보구 · 장신구 마력핵은 종류가 달라 합치지 않음
        m_view->ShowPartRows(rows, std::format(PART_TITLE_FORMAT, ToWideMessage(m_characterName)), std::wstring{ PART_FOOTER_TEXT });   // 표 반영
    }

    void InfusionCalculatorManager::RefreshCost()
    {
        const std::wstring none{ NO_VALUE_TEXT };   // 빈 칸 글자
        std::vector<InfusionCostRow> rows;   // 표 행
        const auto addHeader{ [&rows](std::wstring_view name)   // 구분 제목 행 추가
        {
            rows.push_back(InfusionCostRow{ std::wstring{ name }, {}, InfusionTone::TONE_HEADER });   // 제목만
        } };

        if (IsCharacterMode())   // 캐릭터 기준: 보구 · 장신구 · 선택 합계 열
        {
            const Calc::PartTotal& total{ m_partTotal };   // 선택 부위 합계
            const Calc::GroupTotal& relic{ total.m_groups[static_cast<std::size_t>(PhaseData::EnchantGroup::GROUP_RELIC)] };          // 보구 합계
            const Calc::GroupTotal& accessory{ total.m_groups[static_cast<std::size_t>(PhaseData::EnchantGroup::GROUP_ACCESSORY)] };  // 장신구 합계
            const std::array<const Calc::GroupTotal*, Calc::GROUP_COUNT> groups{ &relic, &accessory };   // 열 순서
            const bool usesController{ m_plan.m_hasOptionGoal && m_request.m_useTransmute };   // 제어기를 쓰는지
            const auto add{ [&rows](std::wstring_view name, std::vector<std::wstring> values, InfusionTone tone)   // 행 추가
            {
                rows.push_back(InfusionCostRow{ std::wstring{ name }, std::move(values), tone });   // 항목 · 값 · 모양
            } };
            // 묶음마다 값을 만들고 합계 칸을 붙임 (부위가 없는 묶음은 "-")
            const auto perGroup{ [&groups, &none](const auto& makeValue, std::wstring totalValue)
            {
                std::vector<std::wstring> values;   // 칸 목록
                for (const Calc::GroupTotal* group : groups) values.push_back(group->m_partCount > 0 ? makeValue(*group) : none);   // 묶음 칸
                values.push_back(std::move(totalValue));   // 합계 칸
                return values;   // 칸 목록
            } };

            addHeader(ROW_INFUSION_HEADER);   // 구분: 주입
            add(ROW_SELECTED_PARTS, perGroup([](const Calc::GroupTotal& group) { return std::format(PARTS_REACHED_FORMAT, group.m_partCount, group.m_reachedCount); },
                std::format(PARTS_REACHED_FORMAT, total.m_partCount, total.m_reachedCount)), InfusionTone::TONE_NORMAL);   // 부위 수 (달성)
            add(ROW_PHASE_MEAN_SUM, perGroup([](const Calc::GroupTotal& group) { return FormatCount(group.m_phaseMean, MEAN_DECIMALS); },
                FormatCount(total.m_phaseMean, MEAN_DECIMALS)), InfusionTone::TONE_NORMAL);   // 위상 평균 합
            add(ROW_PHASE_CEILING_SUM, perGroup([](const Calc::GroupTotal& group) { return FormatCount(group.m_phaseCeiling, COUNT_DECIMALS); },
                FormatCount(total.m_phaseCeiling, COUNT_DECIMALS)), InfusionTone::TONE_NORMAL);   // 위상 천장 합
            if (m_plan.m_hasOptionGoal)   // 옵션 목표가 있으면
            {
                const std::wstring optionMean{ FormatCompactCount(m_plan.m_optionMean, MEAN_DECIMALS) };   // 부위당 평균 (묶음과 무관)
                add(ROW_OPTION_PER_PART, perGroup([&optionMean, &none](const Calc::GroupTotal& group) { return group.m_partCount > group.m_reachedCount ? optionMean : none; },
                    total.m_partCount > total.m_reachedCount ? optionMean : none), InfusionTone::TONE_NORMAL);   // 미달성 부위가 있는 묶음만
            }
            add(ROW_BOTH_SUM, perGroup([](const Calc::GroupTotal& group) { return FormatCompactCount(group.m_infusions, MEAN_DECIMALS); },
                FormatCompactCount(total.m_infusions, MEAN_DECIMALS)), InfusionTone::TONE_STRONG);   // 비용 기준 주입 합

            addHeader(ROW_COST_HEADER);   // 구분: 비용
            add(ROW_GOLD, perGroup([](const Calc::GroupTotal& group) { return FormatTableGold(group.m_gold); }, FormatTableGold(total.m_gold)), InfusionTone::TONE_GOLD);   // 골드
            add(ROW_CORES, perGroup([](const Calc::GroupTotal& group) { return FormatTablePieces(group.m_cores); }, none), InfusionTone::TONE_NORMAL);   // 마력핵 (종류가 달라 합계 비움)
            add(ROW_CORE_GOLD, perGroup([](const Calc::GroupTotal& group) { return group.m_coreGold.has_value() ? FormatTableGold(*group.m_coreGold) : std::wstring{ PRICE_MISSING_TEXT }; },
                total.m_totalGold.has_value() ? FormatTableGold(*total.m_totalGold - total.m_gold) : std::wstring{ PRICE_MISSING_TEXT }),
                total.m_totalGold.has_value() ? InfusionTone::TONE_GOLD : InfusionTone::TONE_CAUTION);   // 마력핵 환산
            add(ROW_TOTAL_GOLD, perGroup([](const Calc::GroupTotal& group) { return group.m_coreGold.has_value() ? FormatTableGold(group.m_gold + *group.m_coreGold) : std::wstring{ PRICE_MISSING_TEXT }; },
                total.m_totalGold.has_value() ? FormatTableGold(*total.m_totalGold) : std::wstring{ PRICE_MISSING_TEXT }),
                total.m_totalGold.has_value() ? InfusionTone::TONE_GOLD : InfusionTone::TONE_CAUTION);   // 총 골드

            if (usesController)   // 제어기
            {
                addHeader(ROW_CONTROLLER_HEADER);   // 구분: 제어기
                add(ROW_CONTROLLER_MEAN, perGroup([](const Calc::GroupTotal& group) { return FormatPieces(group.m_controllers); }, none), InfusionTone::TONE_STRONG);   // 제어기 (종류별)
                add(ROW_TRANSMUTE_PER_INFUSION, perGroup([&](const Calc::GroupTotal&) { return std::format(COUNT_FORMAT, FormatSmall(m_plan.m_option.m_transmutesPerInfusion)); }, none),
                    InfusionTone::TONE_NORMAL);   // 주입당 평균 변성
                add(ROW_OWNED, perGroup([](const Calc::GroupTotal& group) { return FormatPieces(group.m_ownedControllers); }, none),
                    InfusionTone::TONE_NORMAL);   // 보유
                add(ROW_OWNED_COVERAGE, perGroup([&none](const Calc::GroupTotal& group) { return group.m_ownedCoverage.has_value() ? std::format(PARTS_COVERAGE_FORMAT, FormatSmall(*group.m_ownedCoverage)) : none; },
                    none), InfusionTone::TONE_NORMAL);   // 보유 = 몇 부위 분량
                add(ROW_SHORTAGE, perGroup([](const Calc::GroupTotal& group) { return FormatPieces(group.m_controllerShortage); }, none),
                    relic.m_controllerShortage + accessory.m_controllerShortage > 0.0 ? InfusionTone::TONE_CAUTION : InfusionTone::TONE_NORMAL);   // 부족분
                add(ROW_PACKAGE_MONTHS, perGroup([](const Calc::GroupTotal& group) { return FormatShortMonths(group.m_packageMonths); },
                    FormatShortMonths(total.m_packageMonths)),
                    total.m_packageMonths >= UNREALISTIC_MONTHS ? InfusionTone::TONE_CAUTION : InfusionTone::TONE_NORMAL);   // 기간 (합계 = 긴 쪽)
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
                add(ROW_PACKAGE_COUNT, { packageTexts[0], packageTexts[1], none }, InfusionTone::TONE_NORMAL);   // 패키지 수 (종류가 달라 합계 비움)
                add(ROW_PACKAGE_CRYSTAL, { crystalTexts[0], crystalTexts[1], std::isfinite(crystalSum) ? FormatNumber(crystalSum, COUNT_DECIMALS) : std::wstring{ INFINITE_TEXT } },
                    InfusionTone::TONE_NORMAL);   // 로열 크리스탈
            }

            const std::vector<std::wstring> headers{ std::format(COST_GROUP_HEADER_FORMAT, Core::TextEncoding::UTF8ToWide(Data::GetGroupName(PhaseData::EnchantGroup::GROUP_RELIC)), relic.m_partCount),
                std::format(COST_GROUP_HEADER_FORMAT, Core::TextEncoding::UTF8ToWide(Data::GetGroupName(PhaseData::EnchantGroup::GROUP_ACCESSORY)), accessory.m_partCount),
                std::wstring{ COST_SELECTED_HEADER } };   // 값 열 머리글
            m_view->ShowCostRows(rows, headers, std::wstring{ CHARACTER_COST_FOOTER });   // 표 반영
            return;
        }

        const double partCount{ static_cast<double>(m_request.m_partCount) };   // 부위 수
        const bool usesController{ m_plan.m_hasOptionGoal && m_request.m_useTransmute };   // 제어기를 쓰는지
        const auto add{ [&rows](std::wstring_view name, std::wstring perPart, std::wstring total, InfusionTone tone)   // 행 추가
        {
            rows.push_back(InfusionCostRow{ std::wstring{ name }, { std::move(perPart), std::move(total) }, tone });   // 항목 · 부위당 · 합계 · 모양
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
            FormatTableGold(m_cost.m_gold / partCount), FormatTableGold(m_cost.m_gold), InfusionTone::TONE_GOLD);   // 골드
        add(std::format(ROW_CORE_FORMAT, Data::CORE_PER_INFUSION), FormatTablePieces(m_cost.m_cores / partCount), FormatTablePieces(m_cost.m_cores), InfusionTone::TONE_NORMAL);   // 마력핵 개수
        if (m_cost.m_coreGold.has_value()) add(ROW_CORE_GOLD, FormatTableGold(*m_cost.m_coreGold / partCount), FormatTableGold(*m_cost.m_coreGold), InfusionTone::TONE_GOLD);   // 마력핵 환산
        else add(ROW_CORE_GOLD, std::wstring{ PRICE_MISSING_TEXT }, std::wstring{ PRICE_MISSING_TEXT }, InfusionTone::TONE_CAUTION);   // 시세 없음
        if (m_cost.m_totalGold.has_value()) add(ROW_TOTAL_GOLD, FormatTableGold(*m_cost.m_totalGold / partCount), FormatTableGold(*m_cost.m_totalGold), InfusionTone::TONE_GOLD);   // 총 골드
        else add(ROW_TOTAL_GOLD, std::wstring{ PRICE_MISSING_TEXT }, std::wstring{ PRICE_MISSING_TEXT }, InfusionTone::TONE_CAUTION);   // 시세 없음

        // 마력 제어기 (변성을 쓸 때만)
        if (usesController)
        {
            addHeader(ROW_CONTROLLER_HEADER);
            add(ROW_CONTROLLER_MEAN, FormatPieces(m_plan.m_controllersPerPart), FormatPieces(m_cost.m_controllers), InfusionTone::TONE_STRONG);   // 평균 제어기
            add(ROW_TRANSMUTE_PER_INFUSION, std::format(COUNT_FORMAT, FormatSmall(m_plan.m_option.m_transmutesPerInfusion)), none, InfusionTone::TONE_NORMAL);   // 주입당 평균 변성
            add(ROW_OWNED, m_cost.m_ownedCoverage.has_value() ? std::format(COVERAGE_FORMAT, FormatSmall(*m_cost.m_ownedCoverage)) : none,
                std::format(OWNED_FORMAT, FormatNumber(m_request.m_ownedControllers[static_cast<std::size_t>(m_request.m_group)], COUNT_DECIMALS)), InfusionTone::TONE_NORMAL);   // 보유분 = 몇 부위 분량
            add(ROW_SHORTAGE, none, FormatPieces(m_cost.m_controllerShortage), m_cost.m_controllerShortage > 0.0 ? InfusionTone::TONE_CAUTION : InfusionTone::TONE_NORMAL);   // 부족분
            add(ROW_PACKAGE_MONTHS, none, FormatMonths(m_cost.m_packageMonths), m_cost.m_packageMonths >= UNREALISTIC_MONTHS ? InfusionTone::TONE_CAUTION : InfusionTone::TONE_NORMAL);   // 기간
            const double packages{ std::ceil(m_cost.m_controllerShortage / static_cast<double>(Data::PACKAGE_CONTROLLER_COUNT)) };   // 필요한 패키지 수 (올림)
            const double crystals{ packages * static_cast<double>(Data::GetPackageCrystal(m_request.m_group)) };                       // 로열 크리스탈
            add(ROW_PACKAGE_COUNT, none, FormatPieces(packages), InfusionTone::TONE_NORMAL);   // 패키지 수
            add(ROW_PACKAGE_CRYSTAL, none, std::isfinite(crystals) ? FormatNumber(crystals, COUNT_DECIMALS) : std::wstring{ INFINITE_TEXT }, InfusionTone::TONE_NORMAL);   // 로열 크리스탈
        }

        m_view->ShowCostRows(rows, { std::wstring{ COST_PER_PART_HEADER }, std::format(COST_TOTAL_HEADER_FORMAT, m_request.m_partCount) }, std::wstring{ COST_FOOTER_TEXT });   // 표 반영 (부위당 · 합계)
    }


    void InfusionCalculatorManager::RefreshValue()
    {
        const int phase{ m_request.m_targetPhase };   // 목표 위상 기준
        const std::span<const PhaseData::EnchantKind> kinds{ Data::GetOptionKinds() };   // 확률표 순서
        const std::wstring none{ NO_VALUE_TEXT };   // 빈 칸 글자
        const bool isCharacter{ IsCharacterMode() };   // 캐릭터 기준

        // 보여 줄 묶음: 수동 = 고른 부위 종류, 캐릭터 = 선택 부위가 있는 묶음 (하나도 없으면 장착 부위의 묶음)
        std::vector<PhaseData::EnchantGroup> groups;   // 묶음 목록
        if (!isCharacter) groups.push_back(m_request.m_group);   // 수동
        else
        {
            for (const PhaseData::EnchantGroup group : GROUP_BY_INDEX)   // 보구 · 장신구
            {
                const bool isSelected{ m_partTotal.m_groups[static_cast<std::size_t>(group)].m_partCount > 0 };   // 선택한 부위가 있는 묶음
                const bool isEquipped{ std::ranges::any_of(m_parts, [group](const ArmoryPart& part) { return part.m_group == group; }) };   // 장착한 부위가 있는 묶음
                if (isSelected || (m_partTotal.m_partCount == 0 && isEquipped)) groups.push_back(group);   // 보여 줌
            }
        }
        const bool showGroupName{ groups.size() > 1 };   // 묶음이 둘이면 이름에 묶음을 붙임

        std::vector<InfusionValueRow> rows;   // 표 행
        for (const PhaseData::EnchantGroup group : groups)   // 묶음마다
        {
            const std::wstring groupName{ Core::TextEncoding::UTF8ToWide(Data::GetGroupName(group)) };   // "보구" · "장신구"
            for (std::size_t index{}; index < kinds.size() && index < m_request.m_kinds.size(); ++index)   // 고른 종류마다
            {
                if (!m_request.m_kinds[index]) continue;   // 안 고른 종류
                const PhaseData::EnchantKind kind{ kinds[index] };   // 종류
                const std::optional<double> minValue{ PhaseData::GetEnchantValue(group, kind, m_request.m_minGrade, phase) };                     // 최소 등급 값
                const std::optional<double> highestValue{ PhaseData::GetEnchantValue(group, kind, PhaseData::EnchantGrade::GRADE_HIGHEST, phase) };   // 최상급 값
                const std::wstring kindName{ GetKindName(kind, m_request.m_isSupporter) };   // 옵션 이름 (서포터면 지원)
                rows.push_back(InfusionValueRow{ showGroupName ? std::format(VALUE_GROUP_NAME_FORMAT, kindName, groupName) : kindName,
                    minValue.has_value() ? FormatEnchantValue(kind, *minValue) : none,
                    highestValue.has_value() ? FormatEnchantValue(kind, *highestValue) : none,
                    minValue.has_value() ? FormatEnchantValue(kind, *minValue * m_request.m_lineCount) : none, false });   // 이름 · 최소 · 최상급 · 줄 합
            }
            rows.push_back(InfusionValueRow{ showGroupName ? std::format(BASE_EFFECT_GROUP_FORMAT, groupName) : std::wstring{ BASE_EFFECT_TEXT },
                std::format(PLUS_PERCENT_FORMAT, FormatNumber(PhaseData::GetPhaseBaseAttackPercent(group, phase), PERCENT_VALUE_DECIMALS)), none, none, true });   // 위상 기본 효과 (등급과 무관)
        }

        std::wstring title{ std::format(VALUE_CHARACTER_TITLE_FORMAT, phase) };   // 묶음이 둘이면 위상만
        if (groups.size() == 1) title = std::format(VALUE_TITLE_FORMAT, Core::TextEncoding::UTF8ToWide(Data::GetGroupName(groups.front())), phase);   // 묶음이 하나면 묶음 이름까지
        m_view->ShowValueRows(rows, std::move(title), std::format(VALUE_LINES_HEADER_FORMAT, m_request.m_lineCount), std::wstring{ VALUE_FOOTER_TEXT });   // 표 반영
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
