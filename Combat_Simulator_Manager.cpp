module LostArkMultiTool.Views.CombatSimulatorManager;  // 전투력 시뮬레이터 매니저 모듈 구현 파일

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.APPExceptions;  // 앱 예외 모듈 가져오기
import LostArkMultiTool.Core.BackgroundTask;  // 백그라운드 작업 모듈 가져오기
import LostArkMultiTool.Core.APPConstants;  // 보석 티어 · 광휘 최고 레벨 상수 가져오기
import LostArkMultiTool.Core.CombatEfficiency;  // 골드당 전투력 순위 계산 가져오기
import LostArkMultiTool.Core.CombatPhaseModel;  // 2부 전투력 상대 모델 가져오기
import LostArkMultiTool.Core.Input;  // 입력 모듈 가져오기
import LostArkMultiTool.Core.LocalTime;  // 현지 시간 모듈 가져오기
import LostArkMultiTool.Core.MarketAPI;  // 시장 API 모듈 가져오기
import LostArkMultiTool.Core.Notifier;  // 알림 모듈 가져오기
import LostArkMultiTool.Core.NumberFormat;  // 숫자 서식 모듈 가져오기
import LostArkMultiTool.Core.Platform;  // 플랫폼 모듈 가져오기
import LostArkMultiTool.Core.Renderer;  // 렌더러 모듈 가져오기
import LostArkMultiTool.Core.TextEncoding;  // 글자 인코딩 모듈 가져오기
import LostArkMultiTool.Core.ToolContext;  // 도구 문맥 모듈 가져오기
import LostArkMultiTool.Models.CharacterArmory;  // 캐릭터 무기고 모델 가져오기
import LostArkMultiTool.Models.CombatExtraState;  // 역할(딜러 · 서포터) 가져오기
import LostArkMultiTool.Models.CombatPhaseData;  // 2부 수치 데이터 가져오기 (위상 · 보석 범위)
import LostArkMultiTool.Models.GemCatalog;  // 거래소 보석 이름 가져오기
import LostArkMultiTool.Models.InfusionData;  // 마력핵 시세 키 가져오기
import LostArkMultiTool.Models.RateLimitState;  // 호출 한도 상태 모델 가져오기
import LostArkMultiTool.Services.CombatSimulatorStore;  // 전투력 시뮬레이터 저장소 가져오기
import LostArkMultiTool.Views.CombatPhaseEditor;  // 2부 목록형 카드 편집기 가져오기
import LostArkMultiTool.Views.CombatSimulatorView;  // 전투력 시뮬레이터 화면 가져오기
import LostArkMultiTool.Views.MaterialPriceProvider;  // 재료 시세 제공 인터페이스 가져오기

namespace LostArkMultiTool::Views  // 화면 네임스페이스 시작
{
    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        namespace Data = Models::CombatPhaseData;  // 2부 수치 데이터 네임스페이스 별칭

        constexpr std::wstring_view TAB_TITLE{ L"전투력 시뮬레이터" };  // 탭 제목

        // ===== 2부 카드 (CombatCard 이름은 1부 그대로, 쓰임새만 바뀜) =====
        constexpr CombatCard CARD_ENCHANT{ CombatCard::CARD_ACCESSORY };   // 마력 주입 효과 카드
        constexpr CombatCard CARD_POLISH{ CombatCard::CARD_ARK_GRID };     // 연마 효과 카드
        constexpr CombatCard CARD_EXCLUDED{ CombatCard::CARD_BRACELET };   // 계산 제외 카드
        constexpr CombatCard CARD_BREAKDOWN{ CombatCard::CARD_PASSIVE };   // 계산 내역 카드

        // ===== 장비 표 =====
        constexpr std::size_t REFINE_ROW_COUNT{ 8 };   // 슬롯 재련 부위 행 수 (무기 · 투구 · 견갑 · 상의 · 하의 · 장갑 · 완갑 · 허리띠, 그 뒤가 마력 주입 슬롯 행)
        constexpr std::array<std::wstring_view, REFINE_ROW_COUNT> REFINE_PART_NAMES{ L"무기", L"투구", L"견갑", L"상의", L"하의", L"장갑", L"완갑", L"허리띠" };   // 장비가 없을 때 부위 이름
        constexpr std::size_t VAMBRACE_ROW{ 6 };   // 완갑 행 번호
        constexpr std::size_t BELT_ROW{ 7 };       // 허리띠 행 번호
        static_assert(Models::GEAR_PART_COUNT == VAMBRACE_ROW && VAMBRACE_ROW + 1 == BELT_ROW && BELT_ROW + 1 == REFINE_ROW_COUNT, "장비 표 위 8행 = GearPart 6부위 + 완갑 + 허리띠");  // 행 번호 규칙 검사 (컴파일 시간)

        // ===== 입력 범위 =====
        constexpr std::size_t GEM_KEEP_INDEX{ 0 };          // 보석 목표 0번 = 현재 유지, 1번부터 = 1레벨 ..., 마지막 = 개별 설정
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
        constexpr std::wstring_view SEARCHING_FORMAT{ L"'{}' 무기고 조회 중..." };  // 조회 중 서식
        constexpr std::wstring_view NOT_SEARCHED_TEXT{ L"캐릭터 이름을 넣고 [조회]를 누르면 무기고를 불러와요." };  // 조회 전 안내 글자
        constexpr std::wstring_view SEARCH_ERROR_FORMAT{ L"조회하지 못했어요: {}" };  // 조회 실패 서식

        constexpr std::wstring_view PREDICTED_FACTOR_FORMAT{ L"×{:.4f}" };  // 예상 배율 서식
        constexpr std::wstring_view CHANGE_FORMAT{ L"{}{} ({}{:.2f}%)" };  // 증감 서식
        constexpr std::wstring_view PREDICTED_FACTOR_LABEL{ L"예상 배율 (추정)" };  // 전투력 정보가 없을 때 예상 값 이름표
        constexpr std::wstring_view SEARCH_DONE_FORMAT{ L"'{}' 조회를 마쳤어요." };  // 조회 완료 토스트 서식
        constexpr std::wstring_view NO_POWER_CHANGE_TEXT{ L"실제 전투력 정보가 없어서 배율만 보여 줘요." };  // 전투력 정보 없음 증감 안내
        constexpr std::wstring_view ESTIMATE_PREFIX{ L"추정 · 실제 전투력 기준 상대 계산   배율  " };  // 배율 내역 머리글 (추정 표시 + 기준)
        constexpr std::wstring_view FACTOR_ITEM_FORMAT{ L"{} ×{:.4f}" };  // 배율 항목 서식
        constexpr std::wstring_view FACTOR_SEPARATOR{ L" · " };  // 배율 항목 구분 글자
        constexpr std::wstring_view PLUS_TEXT{ L"+" };  // 양수 부호 글자
        constexpr std::wstring_view NO_SIGN_TEXT{ L"" };  // 부호 없음 글자
        constexpr std::wstring_view NO_FACTOR_CHANGE_TEXT{ L"변화 없음" };  // 배율 변화 없음 글자
        constexpr std::array<std::wstring_view, Core::PHASE_FACTOR_COUNT> FACTOR_NAMES{ L"공격력", L"공격 증폭력", L"스킬", L"보석 피해", L"보석 가속" };   // 배율 요소 화면 이름 (PhaseFactorKind 순서)
        constexpr std::wstring_view SUPPORTER_NOTE{ L"서포터는 '지원' 줄 합과 보석 레벨 합으로 계산해요 (40명으로 확인)." };   // 서포터 안내 (장비를 바꾼 서포터 40명 검증, 오차 중앙값 0.14% · 90% 지점 0.74%)
        constexpr std::wstring_view NO_ATTACK_BASIS_NOTE{ L"장비 주스탯 · 무기 공격력을 읽지 못해 공격력 요소는 계산에서 뺐어요." };   // 공격력 요소를 못 잰 안내

        constexpr std::wstring_view NOTICE_TITLE{ L"알림" };  // 알림 제목
        constexpr std::wstring_view ERROR_TITLE{ L"오류" };  // 오류 제목
        constexpr std::wstring_view RATE_LIMIT_TITLE{ L"호출 한도" };  // 호출 한도 제목
        constexpr std::wstring_view MAINTENANCE_TITLE{ L"API 서버 점검" };  // API 서버 점검 제목
        constexpr std::wstring_view RATE_SHORTAGE_FORMAT{ L"남은 호출이 부족해서 이번 조회는 건너뛰었어요.\n{} 이후 다시 시도해 주세요." };  // 호출 한도 부족 안내 서식
        constexpr std::wstring_view API_KEY_ERROR_TITLE{ L"API 키 오류" };  // API 키 오류 제목
        constexpr std::wstring_view API_KEY_RETRY_TEXT{ L"\n\nAPI 키를 다시 입력할까요?" };  // API 키 재입력 질문
        constexpr std::wstring_view EMPTY_NAME_TEXT{ L"캐릭터 이름을 입력해 주세요." };  // 이름 입력 요청 안내
        constexpr std::wstring_view LOAD_WARNING_TITLE{ L"저장 파일 안내" };  // 저장 파일 안내 제목
        constexpr std::wstring_view SAVE_ERROR_TITLE{ L"저장 오류" };  // 저장 오류 제목
        constexpr std::wstring_view SAVE_ERROR_TEXT{ L"전투력 시뮬레이터 설정을 저장하지 못했어요.\n" };  // 저장 오류 안내
        constexpr std::wstring_view UNKNOWN_ERROR_TEXT{ L"(알 수 없는 오류)" };  // 알 수 없는 오류 글자
        constexpr std::wstring_view TRIM_CHARACTERS{ L" 　" };   // 일반 공백 · 전각 공백

        // ===== 골드당 전투력 순위 카드 =====
        constexpr std::int64_t GEM_PRICE_KEEP_SECONDS{ 600 };   // 같은 레벨 보석 시세를 다시 부르지 않는 시간 (10분)
        constexpr std::string_view RADIANT_GEM_TYPE{ "광휘" };   // 1 ~ 10레벨 보석 종류 이름 (GemCatalog)
        constexpr std::string_view STELLAR_GEM_TYPE{ "성휘" };   // 11 · 12레벨 보석 종류 이름 (GemCatalog)
        constexpr std::wstring_view GEM_ITEM_FORMAT{ L"{} 보석 {} → {}{}{}" };   // 한 줄 이름 "피해 보석 8 → 9 ×4 귀속"
        constexpr std::wstring_view GEM_ITEM_SHORT_FORMAT{ L"{} 보석{}\n{} → {}{}" };   // 두 줄 이름 "피해 보석 ×4 / 8 → 9 귀속"
        constexpr std::wstring_view GEM_ITEM_COUNT_FORMAT{ L" ×{}" };   // 같은 보석이 둘 이상일 때 개수
        constexpr std::wstring_view GEM_BOUND_SUFFIX{ L" 귀속" };       // 귀속 보석 표시
        constexpr std::wstring_view PHASE_ITEM_FORMAT{ L"{} 위상 {} → {}" };        // 한 줄 이름 "목걸이 위상 7 → 8"
        constexpr std::wstring_view PHASE_ITEM_SHORT_FORMAT{ L"{} 위상\n{} → {}" };  // 두 줄 이름
        constexpr std::wstring_view REROLL_ITEM_FORMAT{ L"{} 옵션 다시 뽑기 (평균)" };      // 한 줄 이름 "반지 1 옵션 다시 뽑기 (평균)"
        constexpr std::wstring_view REROLL_ITEM_SHORT_FORMAT{ L"{} 옵션\n다시 뽑기 평균" };  // 두 줄 이름
        constexpr std::wstring_view GAIN_FORMAT{ L"+{}%" };             // 오르는 전투력 서식
        constexpr int GAIN_DECIMALS{ 2 };                               // 오르는 전투력 소수 자릿수
        constexpr double MIN_SHOWN_GAIN{ 0.005 };                       // 이보다 작으면 "+0.00%"로 보이는 경계
        constexpr std::wstring_view TINY_GAIN_TEXT{ L"<0.01%" };        // 아주 작은 오름 글자
        constexpr std::wstring_view PROFIT_TEXT{ L"이득" };             // 골드 차이가 0 이하
        constexpr std::wstring_view NO_PRICE_TEXT{ L"시세 없음" };      // 시세를 모르는 항목
        constexpr std::wstring_view MINUS_TEXT{ L"-" };                 // 음수 부호 글자
        constexpr std::wstring_view EFFICIENCY_NOTE{ L"추정치 · 현재 최저가 기준 · 수수료 제외" };   // 안내 첫 줄
        constexpr std::wstring_view PRICE_TIME_FORMAT{ L" · 시세 {}" };                                // 시세 시각 (순위에 쓴 보석 시세 중 가장 오래된 것)
        constexpr std::wstring_view PRICE_BUSY_NOTE{ L" · 시세 조회 중" };                             // 보석 시세를 받는 중
        constexpr std::wstring_view PRICE_ERROR_FORMAT{ L"\n보석 시세를 못 받았어요: {}" };            // 안내 둘째 줄: 보석 시세 오류
        constexpr std::wstring_view PRICE_LIMIT_FORMAT{ L"호출 한도 부족, {} 이후 다시" };             // 호출 한도 때문에 건너뜀
        constexpr std::wstring_view NO_CORE_PRICE_NOTE{ L"\n마력핵 시세 없음 · [시세 갱신]을 눌러 주세요" };   // 안내 둘째 줄: 마력핵 시세 없음
        constexpr std::wstring_view EFFICIENCY_NOT_SEARCHED_TITLE{ L"아직 순위가 없어요" };            // 빈 상태 제목 (조회 전)
        constexpr std::wstring_view EFFICIENCY_NOT_SEARCHED_HINT{ L"캐릭터를 조회하면 무엇부터 올릴지 보여 줘요." };   // 빈 상태 안내 (조회 전)
        constexpr std::wstring_view EFFICIENCY_EMPTY_TITLE{ L"올릴 항목이 없어요" };                   // 빈 상태 제목 (항목 없음)
        constexpr std::wstring_view EFFICIENCY_EMPTY_HINT{ L"보석 · 마력 주입 정보가 없거나 모두 최고 단계예요." };   // 빈 상태 안내 (항목 없음)

        // 골드 짧은 글자 단위 (큰 단위부터)
        struct GoldUnit
        {
            double m_value{};                // 단위 크기
            std::wstring_view m_suffix;      // 단위 글자
        };
        constexpr std::array<GoldUnit, 3> GOLD_UNITS{ { { 1e12, L"조" }, { 1e8, L"억" }, { 1e4, L"만" } } };   // 조 · 억 · 만
        constexpr double UNIT_ROUND_LIMIT{ 0.99995 };     // 반올림하면 윗단위가 되는 경계 (9,999.6만 → 1.0억)
        constexpr double DECIMAL_LIMIT{ 100.0 };          // 단위 값이 이보다 작으면 소수 한 자리 (28.3만 · 118만)
        constexpr int SHORT_DECIMALS{ 1 };                // 짧은 글자 소수 자릿수
        constexpr int NO_DECIMALS{ 0 };                   // 정수 표시

        // 연마 목표 저장 키 (PolishKind 순서, 저장 파일 "Phase2.Polish[].Lines")
        constexpr std::array<std::string_view, Data::POLISH_KIND_COUNT> POLISH_KIND_KEYS{
            "WEAPON_ATTACK_PERCENT", "BASE_ATTACK", "MAIN_STAT", "MAX_MANA", "MAX_HEALTH", "STAGGER", "SPECIAL" };

        // 예외 메시지(UTF-8) → 화면 문구 (변환할 수 없으면 기본 문구)
        [[nodiscard]] std::wstring ToWideMessage(std::string_view message)  // UTF-8 메시지를 화면 글자로 변환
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

        [[nodiscard]] std::wstring_view TrimSpaces(std::wstring_view text) noexcept  // 양 끝 공백 제거
        {
            const std::size_t first{ text.find_first_not_of(TRIM_CHARACTERS) };  // 첫 번째 공백 아닌 글자 위치
            if (first == std::wstring_view::npos) return {};  // 전부 공백이면 빈 글자 반환

            const std::size_t last{ text.find_last_not_of(TRIM_CHARACTERS) };  // 마지막 공백 아닌 글자 위치
            return text.substr(first, last - first + 1);  // 공백을 뺀 부분 반환
        }

        // 입력 글자 → 정수 (비었으면 nullopt, 쉼표 · 공백은 NumberFormat이 무시)
        [[nodiscard]] std::optional<int> ParseInteger(const std::wstring& text)  // 입력 글자를 정수로 변환
        {
            if (TrimSpaces(text).empty()) return std::nullopt;  // 비어 있으면 값 없음
            return static_cast<int>(Core::NumberFormat::ParseNumber(text));  // 숫자로 변환해 반환
        }

        // 목표 재련 입력 글자 → 단계 (0 ~ 25로 맞춤, 비었거나 숫자가 아닌 글자가 섞이면 nullopt = 현재 단계)
        [[nodiscard]] std::optional<int> ParseRefineStage(std::wstring_view text) noexcept
        {
            constexpr int DECIMAL_BASE{ 10 };  // 십진수 자리 올림
            const std::wstring_view trimmed{ TrimSpaces(text) };  // 양 끝 공백을 뺀 글자
            if (trimmed.empty()) return std::nullopt;  // 비어 있으면 값 없음

            int stage{};  // 읽은 단계
            for (const wchar_t character : trimmed)  // 글자마다
            {
                if (character < L'0' || character > L'9') return std::nullopt;  // 숫자가 아니면 값 없음
                stage = std::min(stage * DECIMAL_BASE + static_cast<int>(character - L'0'), Data::MAX_REFINE_STAGE);  // 최고 단계를 넘으면 최고 단계로 (긴 숫자도 넘치지 않음)
            }
            return std::max(stage, Data::MIN_REFINE_STAGE);  // 단계 반환
        }

        // 선택지 번호 ↔ 보석 레벨 (1번 = 1레벨 ... 12번 = 12레벨)
        [[nodiscard]] int ToGemLevel(std::size_t index) noexcept  // 선택지 번호 → 보석 레벨
        {
            return MIN_GEM_LEVEL + static_cast<int>(index - FIRST_GEM_LEVEL_INDEX);  // 최소 레벨에 번호 차이를 더함
        }

        [[nodiscard]] std::size_t ToGemIndex(int level) noexcept  // 보석 레벨 → 선택지 번호
        {
            return FIRST_GEM_LEVEL_INDEX + static_cast<std::size_t>(level - MIN_GEM_LEVEL);  // 첫 레벨 번호에 레벨 차이를 더함
        }

        [[nodiscard]] bool IsGemLevelInRange(int level) noexcept  // 보석 레벨이 허용 범위 안인지 검사
        {
            return level >= MIN_GEM_LEVEL && level <= MAX_GEM_LEVEL;  // 최소 ~ 최대 레벨 안이면 true
        }

        // 개별 설정 선택지 번호 (현재 유지 + 1 ~ 12레벨 다음)
        [[nodiscard]] std::size_t GetGemIndividualIndex() noexcept  // "개별 설정" 선택지 번호
        {
            return ToGemIndex(MAX_GEM_LEVEL) + 1;  // 최대 레벨 선택지 바로 다음
        }

        // 부호를 붙인 글자 앞부분 (양수 = "+", 그 밖 = 없음 → 음수는 숫자에 '-'가 붙어 있음)
        [[nodiscard]] std::wstring_view GetSignText(double value) noexcept  // 값의 부호 글자
        {
            return value > CHANGE_EPSILON ? PLUS_TEXT : NO_SIGN_TEXT;  // 양수이면 "+", 아니면 빈 글자
        }

        // 골드 짧게 "8,250" · "28.3만" · "118만" · "1.2억" · "3.4조" (음수는 앞에 '-')
        [[nodiscard]] std::wstring FormatShortGold(double gold)
        {
            const double size{ std::abs(gold) };  // 부호를 뺀 크기
            const std::wstring sign{ gold < 0.0 ? MINUS_TEXT : NO_SIGN_TEXT };  // 부호
            for (const GoldUnit& unit : GOLD_UNITS)  // 큰 단위부터
            {
                const double scaled{ size / unit.m_value };  // 단위로 나눈 값
                if (scaled < UNIT_ROUND_LIMIT) continue;  // 이 단위보다 작으면 다음 단위
                return sign + Core::NumberFormat::FormatNumber(scaled, scaled < DECIMAL_LIMIT ? SHORT_DECIMALS : NO_DECIMALS) + std::wstring{ unit.m_suffix };  // 숫자 + 단위
            }
            return sign + Core::NumberFormat::FormatNumber(size, NO_DECIMALS);  // 1만 미만은 그대로
        }

        // 보석 레벨 → 거래소 이름 ("8레벨 광휘의 보석" · "11레벨 성휘의 보석", 조회 범위 7 ~ 12와 상관없이 1레벨부터)
        [[nodiscard]] std::string MakeGemItemName(int level)
        {
            const Models::GemType* type{ Models::GemCatalog::FindType(level <= Core::APPConstants::RADIANT_GEM_MAX_LEVEL ? RADIANT_GEM_TYPE : STELLAR_GEM_TYPE) };  // 레벨에 맞는 종류
            return type != nullptr ? Models::GemCatalog::MakeItemName(*type, level) : std::string{};  // 이름 (종류 표가 바뀌어 못 찾으면 빈 글자)
        }

        // 순위 항목 → 화면 행 (순위 글자는 부르는 쪽이 채움)
        [[nodiscard]] CombatEfficiencyRow MakeEfficiencyRow(const Core::EfficiencyItem& item)
        {
            CombatEfficiencyRow row;  // 새 행
            const std::wstring slotName{ ToWideMessage(item.m_slotName) };  // 부위 이름 (보석이면 빈 글자)
            switch (item.m_kind)  // 항목 종류별 이름
            {
                case Core::EfficiencyKind::EFFICIENCY_GEM:  // 보석
                {
                    const std::wstring_view slot{ item.m_gemSlot == Core::PhaseGemSlot::GEM_DAMAGE ? GEM_DAMAGE_SLOT_TEXT : GEM_HASTE_SLOT_TEXT };  // 피해 · 가속
                    const std::wstring count{ item.m_count > 1 ? std::format(GEM_ITEM_COUNT_FORMAT, item.m_count) : std::wstring{} };  // " ×4" (하나면 없음)
                    const std::wstring_view bound{ item.m_isBound ? GEM_BOUND_SUFFIX : NO_SIGN_TEXT };  // " 귀속"
                    row.m_name = std::format(GEM_ITEM_FORMAT, slot, item.m_from, item.m_to, count, bound);  // 한 줄 이름
                    row.m_shortName = std::format(GEM_ITEM_SHORT_FORMAT, slot, count, item.m_from, item.m_to, bound);  // 두 줄 이름
                    break;  // 이름 끝
                }
                case Core::EfficiencyKind::EFFICIENCY_PHASE:  // 위상
                    row.m_name = std::format(PHASE_ITEM_FORMAT, slotName, item.m_from, item.m_to);  // 한 줄 이름
                    row.m_shortName = std::format(PHASE_ITEM_SHORT_FORMAT, slotName, item.m_from, item.m_to);  // 두 줄 이름
                    break;  // 이름 끝
                case Core::EfficiencyKind::EFFICIENCY_REROLL:  // 옵션 다시 뽑기
                    row.m_name = std::format(REROLL_ITEM_FORMAT, slotName);  // 한 줄 이름
                    row.m_shortName = std::format(REROLL_ITEM_SHORT_FORMAT, slotName);  // 두 줄 이름
                    break;  // 이름 끝
            }

            row.m_gain = item.m_gainPercent < MIN_SHOWN_GAIN ? std::wstring{ TINY_GAIN_TEXT }  // 아주 작으면 "<0.01%"
                : std::format(GAIN_FORMAT, Core::NumberFormat::FormatNumber(item.m_gainPercent, GAIN_DECIMALS));  // "+0.46%"
            row.m_gold = item.m_gold.has_value() ? FormatShortGold(*item.m_gold) : std::wstring{ EMPTY_TEXT };  // 골드 (모르면 "-")
            row.m_isProfit = item.m_priceState == Core::EfficiencyPriceState::PRICE_PROFIT;  // 이득
            row.m_isPriceMissing = item.m_priceState == Core::EfficiencyPriceState::PRICE_UNKNOWN;  // 시세 없음
            if (item.m_goldPerPercent.has_value()) row.m_goldPerPercent = FormatShortGold(*item.m_goldPerPercent);  // 1%당 골드
            else row.m_goldPerPercent = std::wstring{ row.m_isProfit ? PROFIT_TEXT : NO_PRICE_TEXT };  // "이득" · "시세 없음"
            return row;  // 행 반환
        }

        // 슬롯 재련 부위 8개의 무기고 장비 (장비 표 위쪽 8행 순서)
        [[nodiscard]] std::array<const std::optional<Models::GearItem>*, REFINE_ROW_COUNT> GetRefineItems(const Models::CharacterArmory& armory)
        {
            std::array<const std::optional<Models::GearItem>*, REFINE_ROW_COUNT> items{};  // 행별 장비 포인터
            for (std::size_t index{}; index < Models::GEAR_PART_COUNT; ++index) items[index] = &armory.m_gears[index];  // 무기 · 투구 · 견갑 · 상의 · 하의 · 장갑 (GearPart 순서)
            items[VAMBRACE_ROW] = &armory.m_vambraceItem;  // 완갑
            items[BELT_ROW] = &armory.m_beltItem;          // 허리띠
            return items;  // 장비 포인터 반환
        }

        // 장비 Type → 재련 부위 번호 (없으면 nullopt, 재련 부위 Type은 서로 겹치지 않음)
        [[nodiscard]] std::optional<std::size_t> FindRefineIndex(const Core::PhaseCombatState& state, std::string_view type)
        {
            const auto found{ std::ranges::find(state.m_refineParts, type, &Core::PhaseRefinePart::m_type) };  // Type이 같은 부위 검색
            if (found == state.m_refineParts.end()) return std::nullopt;  // 없으면 값 없음
            return static_cast<std::size_t>(std::distance(state.m_refineParts.begin(), found));  // 부위 번호 반환
        }

        // 연마 단계 글자 (0이면 "-")
        [[nodiscard]] std::wstring FormatPolishStage(int stage)
        {
            return stage > 0 ? std::format(POLISH_STAGE_FORMAT, stage) : std::wstring{ EMPTY_TEXT };  // "2단계" 또는 "-"
        }

        // 저장된 2부 목표를 목표 상태에 다시 넣음 (보석 개수 · 슬롯 부위가 지금과 같을 때만, 범위 밖 값은 맞추거나 건너뜀)
        void RestoreTargets(const Services::CombatPhaseSettings& phase, Core::PhaseCombatState& target)
        {
            // 보석: 저장된 개수가 지금 장착 개수와 같을 때만 (범위 밖 값 = 현재 그대로 둔 보석)
            if (phase.m_gemTargets.size() == target.m_gemLevels.size())  // 개수가 같으면
            {
                for (std::size_t index{}; index < target.m_gemLevels.size(); ++index)  // 보석마다
                {
                    if (IsGemLevelInRange(phase.m_gemTargets[index])) target.m_gemLevels[index] = phase.m_gemTargets[index];  // 범위 안 값만 반영
                }
            }

            // 기량: 계산 제외라 저장된 목표(Phase2.Prowess)는 읽기만 하고 반영하지 않음 (저장소가 값을 그대로 보존)

            // 마력 주입 슬롯: 같은 순서 · 같은 부위일 때만 위상 → 줄 순서로 반영
            for (std::size_t index{}; index < phase.m_slotTargets.size() && index < target.m_slots.size(); ++index)  // 슬롯마다
            {
                const Services::CombatPhaseSlotTarget& saved{ phase.m_slotTargets[index] };  // 저장된 슬롯 목표
                Core::PhaseSlot& slot{ target.m_slots[index] };  // 목표 슬롯
                if (saved.m_type != slot.m_type) continue;  // 부위가 바뀌었으면 건너뜀
                if (saved.m_phase >= Data::MIN_PHASE) Core::ApplySlotPhase(slot, saved.m_phase);  // 목표 위상 (0 = 현재 유지)
                for (std::size_t line{}; line < saved.m_lines.size() && line < slot.m_lines.size(); ++line)  // 줄마다
                {
                    const std::optional<Data::EnchantKind> kind{ Data::ParseEnchantKind(saved.m_lines[line].m_kind) };     // 저장된 종류
                    const std::optional<Data::EnchantGrade> grade{ Data::ParseEnchantGrade(saved.m_lines[line].m_grade) };  // 저장된 등급
                    if (kind.has_value() && grade.has_value()) Core::ApplyEnchantLine(slot, line, *kind, *grade);  // 둘 다 읽혔을 때만 반영 (빈 종류 = 현재 유지)
                }
            }

            // 연마 부위: 같은 순서 · 같은 부위일 때만 줄마다 번뜩임 종류 반영
            for (std::size_t index{}; index < phase.m_polishTargets.size() && index < target.m_polishParts.size(); ++index)  // 부위마다
            {
                const Services::CombatPolishPartTarget& saved{ phase.m_polishTargets[index] };  // 저장된 부위 목표
                Core::PhasePolishPart& part{ target.m_polishParts[index] };  // 목표 부위
                if (saved.m_type != part.m_type) continue;  // 부위가 바뀌었으면 건너뜀
                for (std::size_t line{}; line < saved.m_lines.size() && line < part.m_lines.size(); ++line)  // 줄마다
                {
                    const auto found{ std::ranges::find(POLISH_KIND_KEYS, std::string_view{ saved.m_lines[line] }) };  // 종류 키 찾기
                    if (found == POLISH_KIND_KEYS.end()) continue;  // 빈 키 · 모르는 키 = 현재 유지
                    (void)Core::ApplyPolishFlash(part, line, static_cast<Data::PolishKind>(std::distance(POLISH_KIND_KEYS.begin(), found)));  // 번뜩임 값으로 (그 줄에 나올 수 없으면 그대로)
                }
            }

            // 슬롯 재련: 같은 Type의 부위에 목표 단계 반영 (안 낀 부위는 건너뜀)
            for (const Services::CombatRefineTarget& saved : phase.m_refineTargets)  // 저장된 부위마다
            {
                const std::optional<std::size_t> index{ FindRefineIndex(target, saved.m_type) };  // 같은 부위 찾기
                if (!index.has_value()) continue;  // 없으면 건너뜀
                Core::PhaseRefinePart& part{ target.m_refineParts[*index] };  // 목표 부위 (아직 현재 값 그대로)
                const Core::PhaseRefinePart now{ part };  // 현재 부위 복사
                Core::ApplyRefineStage(part, now, saved.m_stage);  // 목표 단계로
            }
        }
    }

    CombatSimulatorManager::CombatSimulatorManager() = default;  // 시세 연결 없이 생성 (헤드리스 검사)

    CombatSimulatorManager::CombatSimulatorManager(MaterialPriceProvider& priceProvider)  // 생성자: 마력핵 시세 제공자 연결
        : m_priceProvider{ &priceProvider }  // 시세 제공자 (Application이 소유, 이 매니저보다 늦게 해제)
    {}

    CombatSimulatorManager::~CombatSimulatorManager() = default;  // 소멸자 기본 구현

    std::wstring_view CombatSimulatorManager::GetTabTitle() const noexcept  // 탭 제목 조회
    {
        return TAB_TITLE;  // 탭 제목 반환
    }

    void CombatSimulatorManager::Initialize(Core::ToolContext& context)  // 초기화
    {
        m_context = &context;  // 도구 문맥 보관

        // 모델: 마지막 캐릭터 이름 · 목표 (CombatSimulatorData.json)
        m_store = std::make_unique<Services::CombatSimulatorStore>();  // 저장소 생성 (저장 파일 불러오기)
        if (const std::optional<std::string>& warning{ m_store->GetLoadWarning() }; warning.has_value())  // 불러올 때 경고가 있으면
        {
            context.m_notifier.ShowMessage(std::wstring{ LOAD_WARNING_TITLE }, ToWideMessage(*warning), Core::NoticeKind::NOTICE_WARNING, nullptr);  // 경고 알림 표시
        }

        // 화면: 사용자 동작을 매니저 함수로 연결
        m_view = std::make_unique<CombatSimulatorView>(context.m_platform);  // 화면 생성
        m_view->SetOnSearch([this](const std::wstring& name) { RequestSearch(name); });  // 조회 알림 연결
        m_view->SetOnGearCellEdited([this](std::size_t row, CombatGearColumn column, const std::wstring& text) { OnGearCellEdited(row, column, text); });  // 장비 칸 편집 알림 연결
        m_view->SetOnQualityChanged([this](const std::wstring& text) { OnQualityChanged(text); });  // 기량 입력 알림 연결 (1부 무기 품질 칸 자리)
        m_view->SetOnGemTargetSelected([this](std::size_t index) { OnGemTargetSelected(index); });  // 보석 목표 선택 알림 연결
        m_view->SetOnGemCellEdited([this](std::size_t row, const std::wstring& text) { OnGemCellEdited(row, text); });  // 보석 칸 편집 알림 연결
        m_view->SetOnCardEdited([this](CombatCard card, std::size_t row, const std::wstring& text) { OnCardEdited(card, row, text); });  // 카드 편집 알림 연결
        m_view->SetOnPriceRefresh([this]  // 시세 갱신 버튼 연결
        {
            RequestGemPrices(true);  // 보석: 10분이 안 지났어도 다시 조회
            if (m_priceProvider != nullptr && !m_priceProvider->IsPriceRefreshing()) m_priceProvider->RefreshPrices();  // 마력핵: 귀속재료 계산기의 시세 갱신을 빌려 씀 (끝나면 번호가 바뀌어 순위를 다시 계산)
        });
        m_gemPriceStop = std::stop_source{};  // 새 중단 신호 (정리 뒤 다시 초기화해도 조회할 수 있게)

        // 보석 목표 선택지: 현재 유지 + 1 ~ 12레벨 + 개별 설정 (보석 표에서 하나씩 바꾸면 이 항목이 표시됨)
        std::vector<std::wstring> gemItems;  // 보석 전체 목표 선택지 목록
        gemItems.emplace_back(GEM_KEEP_TEXT);  // "현재 유지" 선택지
        for (int level{ MIN_GEM_LEVEL }; level <= MAX_GEM_LEVEL; ++level) gemItems.push_back(std::format(GEM_LEVEL_FORMAT, level));  // 최소 ~ 최대 레벨 선택지 추가
        gemItems.emplace_back(GEM_INDIVIDUAL_TEXT);  // "개별 설정" 선택지
        m_view->SetGemTargetItems(std::move(gemItems));  // 화면에 선택지 전달

        // 마지막으로 조회한 이름을 넣어 둠 (2부 목표 이름이 있으면 그것, 없으면 예전 이름 · 조회는 사용자가 누를 때만 → 호출 한도 절약)
        const Services::CombatSimulatorSettings& settings{ m_store->GetSettings() };  // 저장 설정
        const std::string& lastName{ settings.m_phase.m_characterName.empty() ? settings.m_characterName : settings.m_phase.m_characterName };  // 보여 줄 이름
        m_view->SetCharacterName(ToWideMessage(lastName));  // 저장된 캐릭터 이름 표시
        RefreshAll();  // 전체 화면 갱신
    }

    void CombatSimulatorManager::Shutdown()  // 종료
    {
        // 진행 중인 요청이 끝날 때까지 기다린 뒤 정리 (Application이 공용 API를 지우기 전에)
        m_gemPriceStop.request_stop();  // 남은 보석 시세 요청 중단
        m_armoryTask.Wait();  // 진행 중인 백그라운드 조회가 끝날 때까지 대기
        m_gemPriceTask.Wait();  // 진행 중인 보석 시세 조회가 끝날 때까지 대기

        m_view.reset();  // 화면 해제
        m_store.reset();  // 저장소 해제
        m_context = nullptr;  // 도구 문맥 해제
    }

    void CombatSimulatorManager::OnActivated()  // 탭이 선택되었을 때
    {
        if (m_view) m_view->RestoreFocus();  // 입력 포커스 복원
    }

    void CombatSimulatorManager::OnDeactivated()  // 탭이 선택 해제되었을 때
    {
        if (m_view) m_view->SuspendFocus();  // 입력 포커스 일시 해제
    }

    void CombatSimulatorManager::Update(double deltaSeconds)  // 프레임 갱신
    {
        if (!m_view) return;  // 화면이 없으면 중단

        m_view->Update(deltaSeconds);  // 화면 갱신
        UpdateBackground(deltaSeconds);  // 백그라운드 작업은 안 보는 탭과 같은 흐름
        if (m_isEfficiencyDirty) RefreshEfficiency();  // 조회 · 시세가 바뀌었으면 순위 다시 계산 (이 탭을 볼 때만 → 다른 탭이 멈칫하지 않게)
    }

    void CombatSimulatorManager::UpdateBackground([[maybe_unused]] double deltaSeconds)  // 안 보는 탭의 가벼운 갱신 (화면 갱신 없음)
    {
        if (!m_view) return;  // 화면이 없으면 중단 (초기화 전 · 정리 뒤)

        if (m_armoryTask.IsReady()) FinishSearch();  // 백그라운드 조회가 끝났으면 결과 처리 (결과는 화면 부품에 바로 채워 둠)
        if (m_gemPriceTask.IsReady()) FinishGemPrices();  // 보석 시세 조회가 끝났으면 반영
        if (m_priceProvider != nullptr && m_priceProvider->GetPriceRevision() != m_corePriceRevision)  // 마력핵 시세가 새로 들어왔으면
        {
            m_corePriceRevision = m_priceProvider->GetPriceRevision();  // 시세 번호 기억
            m_isEfficiencyDirty = true;  // 순위 다시 계산
        }
    }

    void CombatSimulatorManager::Render(Core::Renderer& renderer, const Core::RectF& contentArea)  // 화면 그리기
    {
        if (m_view) m_view->Render(renderer, contentArea);  // 화면이 있으면 그리기
    }

    bool CombatSimulatorManager::HandleInput(const Core::InputEvent& event)  // 입력 처리
    {
        return m_view && m_view->HandleInput(event);  // 화면이 있으면 입력 전달
    }

    Core::CursorShape CombatSimulatorManager::GetCursor() const noexcept
    {
        return m_view ? m_view->GetCursor() : Core::CursorShape::CURSOR_ARROW;  // 화면이 있으면 커서 모양 반환, 없으면 화살표
    }

    // ===================== 조회 =====================

    void CombatSimulatorManager::RequestSearch(const std::wstring& characterName)
    {
        const std::wstring_view trimmedName{ TrimSpaces(characterName) };  // 양 끝 공백을 뺀 이름
        if (trimmedName.empty())  // 이름이 비어 있으면
        {
            m_context->m_notifier.ShowMessage(std::wstring{ NOTICE_TITLE }, std::wstring{ EMPTY_NAME_TEXT }, Core::NoticeKind::NOTICE_INFO, nullptr);  // 이름 입력 안내 알림 표시
            return;  // 조회하지 않고 종료
        }
        if (m_armoryTask.IsRunning()) return;   // 이미 조회 중이면 겹치지 않게 건너뜀

        // 남은 호출이 안전 여유분 이하면 건너뜀 (다른 툴과 키를 함께 쓰므로)
        const std::int64_t now{ Core::LocalTime::GetUnixSeconds() };  // 현재 시각(초)
        const Models::RateLimitState rate{ m_context->m_marketAPI.GetRateLimit() };  // API 호출 한도 상태
        if (rate.IsExhausted(now))  // 남은 호출이 부족하면
        {
            m_context->m_notifier.ShowMessage(std::wstring{ NOTICE_TITLE },  // 부족 안내 알림 (초기화 시각 포함)
                std::format(RATE_SHORTAGE_FORMAT, Core::LocalTime::FormatClock(rate.GetResetAtLocal().value_or(now))), Core::NoticeKind::NOTICE_INFO, nullptr);
            return;  // 조회하지 않고 종료
        }

        m_searchError.reset();  // 이전 조회 오류 지움
        m_view->SetSearchBusy(true);  // 조회 중 표시
        m_view->SetStatusText(std::format(SEARCHING_FORMAT, trimmedName), false);  // 조회 중 상태 글자 표시

        Core::MarketAPI* marketAPI{ &m_context->m_marketAPI };  // 시장 API 포인터 (백그라운드에서 사용)
        m_armoryTask.Start([marketAPI, name = Core::TextEncoding::WideToUTF8(trimmedName)] { return marketAPI->GetArmory(name); });  // 백그라운드로 무기고 조회 시작 (이름은 UTF-8로 변환)
    }

    // 조회가 끝남 → 무기고 반영 · 오류 처리
    void CombatSimulatorManager::FinishSearch()
    {
        m_view->SetSearchBusy(false);  // 조회 중 표시 해제
        std::optional<std::string> keyError;  // API 키 오류 메시지 보관

        try  // 조회 결과 적용 시도
        {
            ApplyArmory(m_armoryTask.TakeResult());   // 백그라운드에서 난 예외는 여기서 다시 던져짐
            RequestGemPrices(false);  // 순위에 필요한 보석 시세 (10분 안에 받은 레벨은 다시 부르지 않음)
            if (m_armory.has_value()) m_context->m_notifier.ShowToast(std::format(SEARCH_DONE_FORMAT, ToWideMessage(m_armory->m_characterName)), Core::NoticeKind::NOTICE_SUCCESS);  // 조회 완료 토스트
        }
        catch (const Core::APIKeyInvalidException& error)  // API 키 오류
        {
            keyError = error.what();  // 키 오류 메시지 보관
            m_searchError = ToWideMessage(error.what());  // 상태 줄에 표시할 오류 보관
        }
        catch (const Core::APIRateLimitException& error)  // 호출 한도 초과 오류
        {
            m_searchError = ToWideMessage(error.what());  // 상태 줄에 표시할 오류 보관
            m_context->m_notifier.ShowMessage(std::wstring{ RATE_LIMIT_TITLE }, *m_searchError, Core::NoticeKind::NOTICE_WARNING, nullptr);  // 경고 알림 표시
        }
        catch (const Core::APIMaintenanceException& error)  // 서버 점검 오류
        {
            m_searchError = ToWideMessage(error.what());  // 상태 줄에 표시할 오류 보관
            m_context->m_notifier.ShowMessage(std::wstring{ MAINTENANCE_TITLE }, *m_searchError, Core::NoticeKind::NOTICE_INFO, nullptr);  // 안내 알림 표시
        }
        catch (const std::exception& error)  // 그 밖의 오류
        {
            m_searchError = ToWideMessage(error.what());   // 없는 캐릭터 · 통신 오류 등
            m_context->m_notifier.ShowMessage(std::wstring{ ERROR_TITLE }, *m_searchError, Core::NoticeKind::NOTICE_ERROR, nullptr);  // 오류 알림 표시
        }

        RefreshAll();  // 화면 전체 갱신

        // 조회가 끝난 뒤에 키 재입력 안내
        if (keyError.has_value()) HandleAPIKeyError(*keyError);  // 키 오류였으면 화면 갱신 뒤에 재입력 질문
    }

    // API 키 오류(401): 창이 보이면 다시 입력할지 묻고, 숨어 있으면 풍선 알림 (다른 탭과 같음)
    void CombatSimulatorManager::HandleAPIKeyError(const std::string& message)
    {
        const std::wstring reason{ ToWideMessage(message) };  // 오류 이유 글자
        if (!m_context->m_platform.IsWindowShown())  // 창이 숨겨져 있으면
        {
            m_context->m_notifier.ShowToast(reason, Core::NoticeKind::NOTICE_ERROR);  // 토스트 알림으로 오류 표시
            return;  // 질문하지 않고 종료
        }

        m_context->m_notifier.AskYesNo(std::wstring{ API_KEY_ERROR_TITLE }, reason + std::wstring{ API_KEY_RETRY_TEXT },  // API 키를 다시 입력할지 질문
            [openAPIKeyDialog = m_context->m_openAPIKeyDialog](bool isYes)  // 예를 선택하면 API 키 입력창을 열 함수
        {
            if (isYes && openAPIKeyDialog) openAPIKeyDialog();  // 예 선택 시 입력창 열기
        });
    }

    // 무기고 → 2부 현재 상태, 목표 = 현재 (같은 캐릭터를 다시 조회했으면 저장된 2부 목표를 범위 안으로 맞춰서 복원)
    void CombatSimulatorManager::ApplyArmory(Models::CharacterArmory armory)
    {
        Core::PhaseCombatState current{ Core::BuildPhaseState(armory) };  // 현재 상태 (장비 기본 효과 · 보석 · 마력 주입 · 연마 · 슬롯 재련 · 역할, 기량은 표시용)
        Core::PhaseCombatState target{ current };  // 목표 상태는 현재 상태에서 시작

        Services::CombatPhaseSettings& phase{ m_store->GetSettings().m_phase };  // 2부 저장 목표 (1부 목표는 건드리지 않음)
        if (phase.m_characterName == armory.m_characterName) RestoreTargets(phase, target);  // 같은 캐릭터이면 저장한 목표 복원
        else  // 다른 캐릭터이면 2부 목표만 초기화
        {
            const std::optional<int> keptProwess{ phase.m_prowessTarget };  // 예전 기량 목표 (계산에 안 쓰지만 지우지 않음)
            phase = Services::CombatPhaseSettings{};  // 2부 목표 초기화
            phase.m_characterName = armory.m_characterName;  // 새 캐릭터 이름 기록
            phase.m_prowessTarget = keptProwess;  // 예전 기량 목표 보존
        }

        m_current = std::move(current);  // 현재 상태 확정
        m_target = std::move(target);  // 목표 상태 확정
        m_armory = std::move(armory);  // 무기고 보관
        StoreTargets();  // 목표를 저장 설정에 기록
        SaveData();  // 파일에 저장
    }

    // ===================== 골드당 전투력 순위 =====================

    // 지금 보석 레벨 · 한 단계 위 레벨의 최저가만 백그라운드로 조회 (오류는 카드 안내 줄에만)
    void CombatSimulatorManager::RequestGemPrices(bool isForced)
    {
        if (!m_view || !m_armory.has_value()) return;  // 화면이 없거나 조회 전이면 무시
        if (m_gemPriceTask.IsRunning())  // 이미 조회 중이면
        {
            m_isGemPricePending = true;  // 끝난 뒤 모자란 레벨만 한 번 더
            return;  // 겹치지 않게 종료
        }

        const std::int64_t now{ Core::LocalTime::GetUnixSeconds() };  // 현재 시각(초)
        std::vector<int> levels{ Core::GetNeededGemLevels(m_current, m_armory->m_gemBounds) };  // 필요한 레벨 (중복 없음, 최대 12개)
        if (!isForced)  // 자동 조회면 최근에 받은 레벨은 뺌
        {
            std::erase_if(levels, [this, now](int level)  // 레벨마다
            {
                const auto found{ m_gemPrices.find(level) };  // 받아 둔 시세
                return found != m_gemPrices.end() && now - found->second.m_fetchedAt < GEM_PRICE_KEEP_SECONDS;  // 10분이 안 지났으면 뺌
            });
        }

        m_gemPriceError.reset();  // 이전 오류 지움
        if (!levels.empty())  // 부를 레벨이 있으면
        {
            const Models::RateLimitState rate{ m_context->m_marketAPI.GetRateLimit() };  // API 호출 한도 상태
            if (rate.CanAfford(static_cast<int>(levels.size()), now))  // 남은 호출이 충분하면
            {
                Core::MarketAPI* marketAPI{ &m_context->m_marketAPI };  // 시장 API 포인터 (백그라운드에서 사용)
                m_gemPriceTask.Start([marketAPI, levels = std::move(levels), stopToken = m_gemPriceStop.get_token()]  // 백그라운드로 하나씩 조회
                {
                    GemPriceFetch fetch;  // 조회 결과
                    try  // 조회 시도
                    {
                        for (const int level : levels)  // 레벨마다
                        {
                            const std::optional<std::int64_t> price{ marketAPI->GetLowestBuyPrice(MakeGemItemName(level), Core::APPConstants::GEM_TIER_4, stopToken) };  // 거래소 최저가
                            fetch.m_entries.insert_or_assign(level, GemPriceEntry{ price, Core::LocalTime::GetUnixSeconds() });  // 받은 값 · 시각
                        }
                    }
                    catch (const std::exception& error)  // 통신 · 키 · 한도 · 중단 오류
                    {
                        fetch.m_error = error.what();  // 이유만 넘김 (그전까지 받은 값은 그대로 씀)
                    }
                    return fetch;  // 결과 반환
                });
            }
            else m_gemPriceError = std::format(PRICE_LIMIT_FORMAT, Core::LocalTime::FormatClock(rate.GetResetAtLocal().value_or(now)));  // 한도가 모자라면 안내만
        }
        RefreshEfficiencyNote();  // 안내 줄 · 버튼 상태 갱신
    }

    // 보석 시세 조회가 끝남 → 받은 값만 덮어씀 (못 받은 레벨은 이전 값 유지)
    void CombatSimulatorManager::FinishGemPrices()
    {
        GemPriceFetch fetch{ m_gemPriceTask.TakeResult() };  // 조회 결과 (예외는 안에서 글자로 바꿔 둠)
        for (const auto& [level, entry] : fetch.m_entries) m_gemPrices.insert_or_assign(level, entry);  // 받은 레벨 반영
        if (fetch.m_error.has_value()) m_gemPriceError = ToWideMessage(*fetch.m_error);  // 오류는 카드 안내 줄에
        m_isEfficiencyDirty = true;  // 순위 다시 계산

        if (m_isGemPricePending && !fetch.m_error.has_value())  // 조회 중에 다른 캐릭터를 조회했으면 (오류였으면 이어서 부르지 않음)
        {
            RequestGemPrices(false);  // 모자란 레벨만 더 조회
        }
        m_isGemPricePending = false;  // 처리 표시
    }

    // 순위 다시 계산: 현재 상태(목표 아님) + 보석 최저가 + 마력핵 시세 → 카드 행
    void CombatSimulatorManager::RefreshEfficiency()
    {
        m_isEfficiencyDirty = false;  // 처리 표시
        if (!m_view) return;  // 화면이 없으면 중단

        RefreshEfficiencyNote();  // 안내 줄 · 버튼 상태
        if (!m_armory.has_value())  // 조회 전이면
        {
            m_view->ShowEfficiency({}, std::wstring{ EFFICIENCY_NOT_SEARCHED_TITLE }, std::wstring{ EFFICIENCY_NOT_SEARCHED_HINT });  // 조회 안내
            return;  // 처리 끝
        }

        Core::EfficiencyPrices prices;  // 계산에 쓸 시세
        for (const auto& [level, entry] : m_gemPrices)  // 받아 둔 보석 시세마다
        {
            if (entry.m_price.has_value()) prices.m_gemPrices.emplace(level, *entry.m_price);  // 매물이 있던 레벨만
        }
        for (std::size_t group{}; m_priceProvider != nullptr && group < prices.m_corePrices.size(); ++group)  // 보구 · 장신구 마력핵 (읽기만)
        {
            prices.m_corePrices[group] = m_priceProvider->FindMaterialPrice(Models::InfusionData::GetCoreMaterialKey(static_cast<Data::EnchantGroup>(group)));  // 묶음 마력핵 시세
        }

        std::vector<CombatEfficiencyRow> rows;  // 화면 행
        for (const Core::EfficiencyItem& item : Core::BuildEfficiencyItems(m_current, m_armory->m_gemBounds, prices))  // 순위대로
        {
            CombatEfficiencyRow row{ MakeEfficiencyRow(item) };  // 항목 → 행
            row.m_rank = row.m_isPriceMissing ? std::wstring{ EMPTY_TEXT } : std::to_wstring(rows.size() + 1);  // 순위 (시세 없음은 늘 맨 아래라 번호가 끊기지 않음)
            rows.push_back(std::move(row));  // 행 추가
        }
        m_view->ShowEfficiency(std::move(rows), std::wstring{ EFFICIENCY_EMPTY_TITLE }, std::wstring{ EFFICIENCY_EMPTY_HINT });  // 카드 채우기 (행이 없으면 빈 상태 문구)
    }

    // 안내 줄: "추정치 · 현재 최저가 기준 · 수수료 제외 · 시세 14:20:31" + 둘째 줄에 오류 또는 마력핵 시세 안내
    void CombatSimulatorManager::RefreshEfficiencyNote()
    {
        if (!m_view) return;  // 화면이 없으면 중단

        const bool isBusy{ m_gemPriceTask.IsRunning() };  // 보석 시세를 받는 중인지
        m_view->SetPriceRefresh(isBusy, m_armory.has_value());  // 버튼 상태 (조회 전이면 잠금)

        std::wstring text{ EFFICIENCY_NOTE };  // 기준 안내
        if (!m_armory.has_value())  // 조회 전이면
        {
            m_view->SetEfficiencyNote(std::move(text), false);  // 기준만 표시
            return;  // 처리 끝
        }

        std::optional<std::int64_t> oldest;  // 순위에 쓰는 보석 시세 중 가장 오래된 시각
        for (const int level : Core::GetNeededGemLevels(m_current, m_armory->m_gemBounds))  // 필요한 레벨마다
        {
            const auto found{ m_gemPrices.find(level) };  // 받아 둔 시세
            if (found != m_gemPrices.end()) oldest = std::min(oldest.value_or(found->second.m_fetchedAt), found->second.m_fetchedAt);  // 더 오래된 시각
        }
        if (isBusy) text += PRICE_BUSY_NOTE;  // 조회 중 표시
        else if (oldest.has_value()) text += std::format(PRICE_TIME_FORMAT, Core::LocalTime::FormatClock(*oldest));  // 시세 시각

        const bool isCoreMissing{ m_priceProvider == nullptr || std::ranges::any_of(m_current.m_slots, [this](const Core::PhaseSlot& slot)  // 낀 부위의 마력핵 시세가 하나라도 없는지
        {
            return !m_priceProvider->FindMaterialPrice(Models::InfusionData::GetCoreMaterialKey(slot.m_group)).has_value();  // 묶음 시세 확인
        }) };
        if (m_gemPriceError.has_value()) text += std::format(PRICE_ERROR_FORMAT, *m_gemPriceError);  // 오류를 먼저 알림
        else if (isCoreMissing) text += NO_CORE_PRICE_NOTE;  // 마력핵 시세를 받는 방법
        m_view->SetEfficiencyNote(std::move(text), m_gemPriceError.has_value());  // 안내 줄 반영
    }

    // ===================== 사용자 입력 =====================

    // 장비 표: 위 8행 = 목표 재련, 마력 주입 슬롯 행 = 목표 위상 입력 → 1 ~ 11로 맞춰서 반영 (다른 칸 · 숫자가 아니면 원래 값으로)
    void CombatSimulatorManager::OnGearCellEdited(std::size_t row, CombatGearColumn column, const std::wstring& text)
    {
        if (column == CombatGearColumn::COLUMN_TARGET_ENHANCEMENT && row < REFINE_ROW_COUNT)  // 슬롯 재련 행의 목표 칸이면
        {
            OnRefineCellEdited(row, text);  // 목표 재련 처리
            return;  // 처리 끝
        }

        const std::optional<int> value{ ParseInteger(text) };  // 입력 글자를 정수로 변환
        const bool isPhaseCell{ column == CombatGearColumn::COLUMN_TARGET_ENHANCEMENT && row >= REFINE_ROW_COUNT };  // 마력 주입 슬롯 행의 목표 위상 칸인지
        const std::size_t slotIndex{ isPhaseCell ? row - REFINE_ROW_COUNT : 0 };  // 슬롯 번호
        if (!isPhaseCell || !value.has_value() || slotIndex >= m_target.m_slots.size() || slotIndex >= m_current.m_slots.size()  // 위상 칸이 아니거나 숫자가 아니거나 범위 밖이면
            || m_current.m_slots[slotIndex].m_phase < Data::MIN_PHASE)  // 위상 정보가 없는 슬롯이면
        {
            RefreshGears();  // 장비 표를 원래 값으로 되돌림
            return;  // 처리 끝
        }

        Core::ApplySlotPhase(m_target.m_slots[slotIndex], *value);  // 목표 위상 반영 (범위 맞춤 · 줄 수치 이동)
        StoreTargets();  // 목표 기록
        SaveData();  // 파일에 저장
        RefreshGears();  // 장비 표 갱신
        RefreshCards();  // 마력 주입 카드(위상 · 줄 수치) 갱신
        RefreshResult();  // 결과 갱신
    }

    // 슬롯 재련 행: 목표 단계 입력 → 0 ~ 25로 맞춰서 반영 (빈 값 · 문자면 현재 단계로 되돌림, 안 낀 부위는 무시)
    void CombatSimulatorManager::OnRefineCellEdited(std::size_t row, const std::wstring& text)
    {
        if (!m_armory.has_value() || row >= REFINE_ROW_COUNT) return;  // 조회 전 · 범위 밖 행이면 무시
        const std::optional<Models::GearItem>& item{ *GetRefineItems(*m_armory)[row] };  // 이 행의 장비
        const std::optional<std::size_t> index{ item.has_value() ? FindRefineIndex(m_current, item->m_type) : std::nullopt };  // 재련 부위 번호
        if (!index.has_value() || *index >= m_target.m_refineParts.size())  // 안 낀 부위 · 모르는 부위면
        {
            RefreshGears();  // 장비 표를 원래 값으로 되돌림
            return;  // 처리 끝
        }

        const Core::PhaseRefinePart& now{ m_current.m_refineParts[*index] };  // 현재 부위
        Core::ApplyRefineStage(m_target.m_refineParts[*index], now, ParseRefineStage(text).value_or(now.m_stage));  // 목표 단계 반영 (못 읽으면 현재 단계)
        StoreTargets();  // 목표 기록
        SaveData();  // 파일에 저장
        RefreshGears();  // 장비 표 갱신
        RefreshResult();  // 결과 갱신
    }

    // 기량 칸: 계산 제외라 입력을 잠가 둠 (혹시 알림이 와도 현재 값으로 되돌리기만 함, 목표 · 저장은 바꾸지 않음)
    void CombatSimulatorManager::OnQualityChanged([[maybe_unused]] const std::wstring& text)
    {
        if (!m_view || !m_armory.has_value()) return;  // 화면이 없거나 조회 전이면 무시
        m_view->SetQualityTarget(std::to_wstring(std::lround(m_current.m_prowess)));  // 칸을 현재 기량으로 되돌림 (알림 없음)
    }

    // 모든 보석 목표: 현재 유지 = 현재 레벨로 되돌림, N레벨 = 모두 N, 개별 설정 = 그대로 (표에서 고친 값 유지)
    void CombatSimulatorManager::OnGemTargetSelected(std::size_t index)
    {
        if (index >= GetGemIndividualIndex())  // "개별 설정" 선택이면
        {
            RefreshGems();  // 보석 표만 되돌림
            return;  // 처리 끝
        }

        m_target.m_gemLevels = m_current.m_gemLevels;  // 목표 보석을 현재 레벨로 되돌림
        if (index != GEM_KEEP_INDEX) std::ranges::fill(m_target.m_gemLevels, ToGemLevel(index));   // 고른 레벨로 모두 바꿈
        StoreTargets();  // 목표를 저장 설정에 기록
        SaveData();  // 파일에 저장
        RefreshGems();  // 보석 표 갱신
        RefreshResult();  // 결과 갱신
    }

    // 보석 하나 목표 레벨 입력 → 1 ~ 12로 맞춰서 그 보석만 덮어씀
    void CombatSimulatorManager::OnGemCellEdited(std::size_t row, const std::wstring& text)
    {
        const std::optional<int> value{ ParseInteger(text) };  // 입력 글자를 정수로 변환
        if (row >= m_target.m_gemLevels.size() || !value.has_value())  // 행 번호가 범위 밖이거나 숫자가 아니면
        {
            RefreshGems();   // 숫자가 아니면 원래 값으로 되돌림
            return;  // 처리 끝
        }

        m_target.m_gemLevels[row] = std::clamp(*value, MIN_GEM_LEVEL, MAX_GEM_LEVEL);   // 1 ~ 12
        StoreTargets();  // 목표를 저장 설정에 기록
        SaveData();  // 파일에 저장
        RefreshGems();  // 보석 표 갱신
        RefreshResult();  // 결과 갱신
    }

    // 목록형 카드 선택 (마력 주입 줄 · 연마 줄만 고칠 수 있음, 편집기가 목표 상태에 반영 → 저장 · 화면 갱신)
    void CombatSimulatorManager::OnCardEdited(CombatCard card, std::size_t row, const std::wstring& text)
    {
        bool isChanged{};  // 목표가 바뀌었는지
        if (card == CARD_ENCHANT) isChanged = m_phaseEditor.ApplyEnchant(row, text, m_current, m_target);  // 마력 주입 줄
        else if (card == CARD_POLISH) isChanged = m_phaseEditor.ApplyPolish(row, text, m_current, m_target);  // 연마 줄
        if (isChanged)  // 바뀌었으면 저장
        {
            StoreTargets();  // 목표를 저장 설정에 기록
            SaveData();  // 파일에 저장
        }
        RefreshCards();  // 카드 갱신 (안 바뀌었어도 선택 표시를 되돌림)
        RefreshResult();  // 결과 갱신
    }

    // ===================== 화면 갱신 · 저장 =====================

    void CombatSimulatorManager::RefreshAll()
    {
        RefreshStatus();  // 상태 줄 갱신
        RefreshGears();  // 장비 표 갱신
        RefreshOptions();  // 보석 · 기량 갱신
        RefreshCards();  // 목록형 카드 갱신
        RefreshResult();  // 결과 · 계산 내역 갱신
        m_isEfficiencyDirty = true;  // 순위는 다음 Update에서 한 번만 계산 (현재 상태는 조회할 때만 바뀜)
    }

    // 상태 줄: 조회 중이면 그대로, 오류 · 조회 전 · 캐릭터 요약
    void CombatSimulatorManager::RefreshStatus()
    {
        if (!m_view || m_armoryTask.IsRunning()) return;  // 화면이 없거나 조회 중이면 건너뜀

        if (m_searchError.has_value())  // 조회 오류가 있으면
        {
            m_view->SetStatusText(std::format(SEARCH_ERROR_FORMAT, *m_searchError), true);  // 오류 상태 글자 표시
            return;  // 처리 끝
        }
        if (!m_armory.has_value())  // 조회한 무기고가 없으면
        {
            m_view->SetStatusText(std::wstring{ NOT_SEARCHED_TEXT }, false);  // 조회 안내 글자 표시
            return;  // 처리 끝
        }

        const std::wstring power{ m_armory->m_combatPower.has_value()  // 실제 전투력 글자 (없으면 정보 없음)
            ? Core::NumberFormat::FormatNumber(*m_armory->m_combatPower, POWER_DECIMALS) : std::wstring{ NO_POWER_TEXT } };
        m_view->SetStatusText(std::format(STATUS_FORMAT, ToWideMessage(m_armory->m_characterName), ToWideMessage(m_armory->m_className),  // 캐릭터 · 직업 · 아이템 레벨 · 실제 전투력 상태 글자 표시
            Core::NumberFormat::FormatNumber(m_armory->m_itemAvgLevel, LEVEL_DECIMALS), power), false);
    }

    // 장비 표: 위 8행 = 슬롯 재련 부위(현재 · 목표 재련 · 연마), 아래 = 마력 주입 슬롯(현재 · 목표 위상 · 연마)
    void CombatSimulatorManager::RefreshGears()
    {
        if (!m_view) return;  // 화면이 없으면 중단

        std::vector<CombatGearRow> rows;  // 장비 표 행 목록
        rows.reserve(REFINE_ROW_COUNT + m_current.m_slots.size());  // 행 개수만큼 메모리 미리 확보

        // 슬롯 재련 부위 8행 (조회 전 · 안 낀 부위는 "-")
        std::array<const std::optional<Models::GearItem>*, REFINE_ROW_COUNT> refineItems{};  // 행별 장비 (조회 전이면 모두 빈 포인터)
        if (m_armory.has_value()) refineItems = GetRefineItems(*m_armory);  // 조회했으면 무기고 장비
        for (std::size_t index{}; index < REFINE_ROW_COUNT; ++index)  // 부위마다
        {
            CombatGearRow& row{ rows.emplace_back() };  // 새 행 추가
            row.m_partName = std::wstring{ REFINE_PART_NAMES[index] };  // 부위 이름 (장비가 없을 때)
            row.m_itemName = row.m_currentEnhancement = row.m_currentAdvanced = row.m_targetEnhancement = row.m_targetAdvanced = std::wstring{ EMPTY_TEXT };  // 기본값은 빈 칸 글자

            const std::optional<Models::GearItem>* item{ refineItems[index] };  // 이 부위의 장비
            if (item == nullptr || !item->has_value()) continue;  // 장비가 없으면 다음 부위로

            row.m_partName = ToWideMessage((*item)->m_type);  // API Type 그대로 (견갑 · 허리띠 …)
            row.m_itemName = ToWideMessage((*item)->m_name);  // 아이템 이름 글자
            row.m_gradeName = (*item)->m_grade;  // 등급 이름 (글자색용)
            row.m_currentEnhancement = std::format(ENHANCEMENT_FORMAT, (*item)->m_enhancement);  // 현재 슬롯 재련 단계
            row.m_targetAdvanced = FormatPolishStage((*item)->m_polishStage);  // 연마 단계

            const std::optional<std::size_t> refineIndex{ FindRefineIndex(m_current, (*item)->m_type) };  // 재련 부위 번호
            if (!refineIndex.has_value() || *refineIndex >= m_target.m_refineParts.size()) continue;  // 모르는 부위면 목표 칸은 잠금 그대로
            const Core::PhaseRefinePart& goal{ m_target.m_refineParts[*refineIndex] };  // 목표 부위
            row.m_targetEnhancement = std::to_wstring(goal.m_stage);  // 목표 재련 단계 (편집 칸이라 숫자만)
            row.m_isTargetEditable = true;  // 목표 재련 입력 가능
            row.m_hasChange = goal.m_stage != m_current.m_refineParts[*refineIndex].m_stage;  // 단계가 바뀌면 강조
        }

        // 마력 주입 슬롯 행 (목표 위상만 입력)
        for (std::size_t index{}; index < m_current.m_slots.size() && index < m_target.m_slots.size(); ++index)  // 슬롯마다
        {
            const Core::PhaseSlot& now{ m_current.m_slots[index] };   // 현재 슬롯
            const Core::PhaseSlot& goal{ m_target.m_slots[index] };   // 목표 슬롯
            const bool hasPhase{ now.m_phase >= Data::MIN_PHASE };    // 위상 정보가 있는지

            CombatGearRow& row{ rows.emplace_back() };  // 새 행 추가
            row.m_partName = ToWideMessage(now.m_type);  // 부위 이름
            row.m_itemName = ToWideMessage(now.m_itemName);  // 아이템 이름
            row.m_gradeName = now.m_gradeName;  // 등급 이름 (글자색용)
            row.m_currentEnhancement = std::wstring{ EMPTY_TEXT };  // 슬롯 재련 없음
            row.m_currentAdvanced = hasPhase ? std::to_wstring(now.m_phase) : std::wstring{ EMPTY_TEXT };  // 현재 위상
            row.m_targetEnhancement = hasPhase ? std::to_wstring(goal.m_phase) : std::wstring{ EMPTY_TEXT };  // 목표 위상
            row.m_targetAdvanced = FormatPolishStage(now.m_polishStage);  // 연마 단계
            row.m_isTargetEditable = hasPhase;  // 위상이 있으면 목표 위상 입력 가능
            row.m_hasChange = goal.m_phase != now.m_phase;  // 위상이 바뀌면 강조
        }
        m_view->ShowGears(rows);  // 장비 표 갱신
    }

    // 마력 주입 · 연마 · 계산 제외 카드 (계산 내역 카드는 RefreshResult가 결과와 함께 갱신)
    void CombatSimulatorManager::RefreshCards()
    {
        if (!m_view) return;  // 화면이 없으면 중단

        if (!m_armory.has_value())  // 조회 전이면 빈 카드
        {
            m_view->ShowCard(CARD_ENCHANT, {});   // 마력 주입 카드 비움
            m_view->ShowCard(CARD_POLISH, {});    // 연마 카드 비움
            m_view->ShowCard(CARD_EXCLUDED, {});  // 계산 제외 카드 비움
            return;  // 처리 끝
        }
        m_view->ShowCard(CARD_ENCHANT, m_phaseEditor.BuildEnchantRows(m_current, m_target));  // 마력 주입 효과 카드
        m_view->ShowCard(CARD_POLISH, m_phaseEditor.BuildPolishRows(m_current, m_target));    // 연마 효과 카드
        m_view->ShowCard(CARD_EXCLUDED, m_phaseEditor.BuildExcludedRows(*m_armory, m_current));   // 계산 제외 카드
    }

    // 기량 · 보석 상자
    void CombatSimulatorManager::RefreshOptions()
    {
        if (!m_view) return;  // 화면이 없으면 중단

        // 기량: 계산 제외 → 현재 값만 보여 주고 입력은 늘 잠금 (1부 무기 품질 칸 자리)
        if (m_armory.has_value())  // 조회했으면
        {
            m_view->SetQualityText(std::wstring{ PROWESS_FORMAT });  // "기량 (계산 제외)   현재"
            m_view->SetQualityTarget(std::to_wstring(std::lround(m_current.m_prowess)));  // 옆 칸에 현재 기량
            m_view->SetQualityEnabled(false);  // 입력 잠금
        }
        else  // 조회 전이면
        {
            m_view->SetQualityText(std::wstring{ PROWESS_NOT_LOADED_TEXT });  // 조회 안내
            m_view->SetQualityTarget(std::wstring{});  // 목표 칸 비움
            m_view->SetQualityEnabled(false);  // 입력 잠금
        }

        // 보석: "보석 11개 · 8레벨 11개" (높은 레벨부터)
        if (!m_armory.has_value()) m_view->SetGemText(std::wstring{ GEM_NOT_LOADED_TEXT });  // 조회 전이면 안내 글자
        else if (m_current.m_gemLevels.empty()) m_view->SetGemText(std::wstring{ NO_GEM_TEXT });  // 보석이 없으면 안내 글자
        else
        {
            std::map<int, std::size_t, std::greater<>> counts;  // 레벨별 보석 개수 (높은 레벨부터)
            for (const int level : m_current.m_gemLevels) ++counts[level];  // 보석 레벨별 개수 집계

            std::wstring text{ std::format(GEM_SUMMARY_FORMAT, m_current.m_gemLevels.size()) };  // "보석 N개" 요약 글자
            for (const auto& [level, count] : counts) text += std::format(GEM_COUNT_FORMAT, level, count);  // 레벨별 개수 글자 이어 붙임
            m_view->SetGemText(std::move(text));  // 요약 글자 반영
        }
        m_view->SetGemTargetEnabled(m_armory.has_value() && !m_current.m_gemLevels.empty());  // 보석이 있을 때만 전체 목표 선택 상자 활성
        RefreshGems();  // 보석 표 갱신
    }

    // 보석 표: 장착 순서대로 슬롯 · 칸(피해 / 가속) · 현재 · 목표 (조회 전 · 보석 없음이면 빈 표)
    void CombatSimulatorManager::RefreshGems()
    {
        if (!m_view) return;  // 화면이 없으면 중단

        std::vector<CombatGemRow> rows;  // 보석 표 행 목록
        const std::size_t count{ m_armory.has_value() ? std::min(m_current.m_gemLevels.size(), m_target.m_gemLevels.size()) : 0 };  // 현재와 목표 중 짧은 쪽 개수 (조회 전이면 0)
        rows.reserve(count);  // 개수만큼 메모리 미리 확보
        for (std::size_t index{}; index < count; ++index)  // 보석마다
        {
            const bool isDamage{ index < m_current.m_gemSlots.size() && m_current.m_gemSlots[index] == Core::PhaseGemSlot::GEM_DAMAGE };  // 피해 칸인지
            rows.push_back(CombatGemRow{ std::format(GEM_SLOT_FORMAT, index + 1), std::wstring{ isDamage ? GEM_DAMAGE_SLOT_TEXT : GEM_HASTE_SLOT_TEXT },  // 슬롯 · 칸 · 현재 레벨 · 목표 레벨 · 변경 여부로 행 추가
                std::to_wstring(m_current.m_gemLevels[index]), std::to_wstring(m_target.m_gemLevels[index]),
                m_target.m_gemLevels[index] != m_current.m_gemLevels[index] });
        }
        m_view->ShowGems(rows);  // 보석 표 갱신
        m_view->SetGemTargetIndex(GetGemTargetIndex());  // 전체 목표 선택 표시 갱신
    }

    // 목표가 현재와 같으면 현재 유지, 모두 같은 레벨이면 그 레벨, 그 밖은 개별 설정
    std::size_t CombatSimulatorManager::GetGemTargetIndex() const
    {
        const std::vector<int>& targets{ m_target.m_gemLevels };  // 목표 보석 레벨 목록
        if (targets.empty() || targets == m_current.m_gemLevels) return GEM_KEEP_INDEX;  // 목표가 없거나 현재와 같으면 "현재 유지"
        if (IsGemLevelInRange(targets.front()) && std::ranges::all_of(targets, [first = targets.front()](int level) { return level == first; }))  // 모든 목표가 같은 허용 레벨이면
        {
            return ToGemIndex(targets.front());  // 해당 레벨 선택지 번호 반환
        }
        return GetGemIndividualIndex();  // 그 밖에는 "개별 설정"
    }

    // 현재 → 목표 상대 계산 (실제 전투력 = 조회한 무기고의 CombatPower)
    Core::PhaseCombatResult CombatSimulatorManager::Calculate() const
    {
        std::optional<double> actualPower;  // 실제 전투력 (조회 전 · 정보 없음이면 nullopt)
        if (m_armory.has_value()) actualPower = m_armory->m_combatPower;  // 조회한 무기고의 전투력
        return Core::CalculatePhaseCombat(actualPower, m_current, m_target);  // 상대 계산
    }

    // 결과 상자: 실제 · 예상 전투력(추정), 증감, 아이템 레벨, 추정 기준 + 요소별 배율 / 계산 내역 카드
    void CombatSimulatorManager::RefreshResult()
    {
        if (!m_view) return;  // 화면이 없으면 중단

        CombatResultText text;  // 결과 글자 모음
        if (!m_armory.has_value())  // 조회 전이면
        {
            text.m_currentPower = std::wstring{ EMPTY_TEXT };  // 실제 전투력 빈 칸 표시
            text.m_predictedPower = std::wstring{ EMPTY_TEXT };  // 예상 전투력 빈 칸 표시
            m_view->ShowResult(text);  // 결과 반영
            m_view->ShowCard(CARD_BREAKDOWN, {});  // 계산 내역 카드 비움
            return;  // 처리 끝
        }

        const Core::PhaseCombatResult result{ Calculate() };  // 상대 계산
        if (result.m_actualPower.has_value() && result.m_predictedPower.has_value())  // 실제 전투력이 있으면
        {
            const double delta{ *result.m_predictedPower - *result.m_actualPower };  // 증감
            const double rate{ (result.m_totalRatio - NO_CHANGE_FACTOR) * PERCENT_SCALE };  // 증감 비율 (%)
            text.m_currentPower = Core::NumberFormat::FormatNumber(*result.m_actualPower, POWER_DECIMALS);  // 실제 전투력 글자
            text.m_predictedPower = Core::NumberFormat::FormatNumber(*result.m_predictedPower, POWER_DECIMALS);  // 예상 전투력 글자
            text.m_change = std::format(CHANGE_FORMAT, GetSignText(delta), Core::NumberFormat::FormatNumber(delta, POWER_DECIMALS), GetSignText(rate), rate);  // 증감 글자 (부호 · 값 · 비율)
        }
        else  // 실제 전투력이 없으면
        {
            text.m_currentPower = std::wstring{ NO_POWER_TEXT };  // 실제 전투력 "정보 없음" 글자
            text.m_predictedPower = std::format(PREDICTED_FACTOR_FORMAT, result.m_totalRatio);  // 예상 배율만 표시
            text.m_predictedLabel = std::wstring{ PREDICTED_FACTOR_LABEL };  // 이름표도 "예상 배율 (추정)"으로
            text.m_change = std::wstring{ NO_POWER_CHANGE_TEXT };  // 배율만 보여 준다는 안내
        }
        text.m_isUp = result.m_totalRatio > NO_CHANGE_FACTOR + CHANGE_EPSILON;  // 전체 배율이 올랐는지
        text.m_isDown = result.m_totalRatio < NO_CHANGE_FACTOR - CHANGE_EPSILON;  // 전체 배율이 내렸는지
        text.m_itemLevel = Core::NumberFormat::FormatNumber(m_armory->m_itemAvgLevel, LEVEL_DECIMALS);  // 아이템 레벨 (2부 화면은 연마 단계를 바꾸지 않음)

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
        if (m_armory->m_extra.m_role == Models::CombatRole::ROLE_SUPPORTER) text.m_note = std::wstring{ SUPPORTER_NOTE };  // 서포터 안내
        else if (!result.m_hasAttackBasis) text.m_note = std::wstring{ NO_ATTACK_BASIS_NOTE };  // 공격력 요소 제외 안내
        m_view->ShowResult(text);  // 결과 반영
        m_view->ShowCard(CARD_BREAKDOWN, m_phaseEditor.BuildBreakdownRows(result));  // 계산 내역 카드
    }

    // 목표 → 2부 저장 설정 (현재와 다른 값만 → 게임에서 올린 뒤 다시 조회해도 낮은 옛 목표로 덮지 않음)
    void CombatSimulatorManager::StoreTargets()
    {
        Services::CombatPhaseSettings& phase{ m_store->GetSettings().m_phase };  // 2부 저장 목표 (이름은 ApplyArmory가 기록)
        phase.m_gemTargets = m_target.m_gemLevels != m_current.m_gemLevels ? m_target.m_gemLevels : std::vector<int>{};   // 현재와 같으면 저장 안 함
        // phase.m_prowessTarget은 건드리지 않음 (기량은 계산 제외, 저장 파일에 있던 값을 그대로 다시 씀)

        // 마력 주입 슬롯: 바뀐 위상 · 바뀐 줄만 (위상만 바꿔서 수치가 달라진 줄은 저장하지 않음)
        phase.m_slotTargets.clear();  // 다시 만듦
        for (std::size_t index{}; index < m_target.m_slots.size() && index < m_current.m_slots.size(); ++index)  // 슬롯마다
        {
            const Core::PhaseSlot& now{ m_current.m_slots[index] };   // 현재 슬롯
            const Core::PhaseSlot& goal{ m_target.m_slots[index] };   // 목표 슬롯
            Core::PhaseSlot moved{ now };  // 현재 줄을 목표 위상으로 옮긴 비교용 슬롯
            Core::ApplySlotPhase(moved, goal.m_phase);  // 목표 위상 수치로 옮김

            Services::CombatPhaseSlotTarget saved{ goal.m_type, goal.m_phase != now.m_phase ? goal.m_phase : 0, {} };  // Type · 바뀐 위상 (0 = 현재 유지)
            for (std::size_t line{}; line < goal.m_lines.size() && line < moved.m_lines.size(); ++line)  // 줄마다
            {
                const Core::PhaseEnchantLine& goalLine{ goal.m_lines[line] };  // 목표 줄
                const bool isChanged{ goalLine != moved.m_lines[line] && goalLine.m_kind.has_value() && goalLine.m_grade.has_value() };  // 종류 · 등급을 바꾼 줄인지
                saved.m_lines.push_back(isChanged  // 바뀐 줄은 종류 · 등급 이름, 아니면 빈 목표(현재 유지)
                    ? Services::CombatPhaseLineTarget{ std::string{ Data::GetEnchantKindName(*goalLine.m_kind) }, std::string{ Data::GetEnchantGradeName(*goalLine.m_grade) } }
                    : Services::CombatPhaseLineTarget{});
            }
            phase.m_slotTargets.push_back(std::move(saved));  // 슬롯 목표 추가
        }

        // 연마 부위: 바뀐 줄의 종류 키만
        phase.m_polishTargets.clear();  // 다시 만듦
        for (std::size_t index{}; index < m_target.m_polishParts.size() && index < m_current.m_polishParts.size(); ++index)  // 부위마다
        {
            const Core::PhasePolishPart& now{ m_current.m_polishParts[index] };   // 현재 부위
            const Core::PhasePolishPart& goal{ m_target.m_polishParts[index] };   // 목표 부위
            Services::CombatPolishPartTarget saved{ goal.m_type, {} };  // Type
            for (std::size_t line{}; line < goal.m_lines.size() && line < now.m_lines.size(); ++line)  // 줄마다
            {
                const Core::PhasePolishLine& goalLine{ goal.m_lines[line] };  // 목표 줄
                const bool isChanged{ goalLine != now.m_lines[line] && goalLine.m_kind.has_value() };  // 바뀐 줄인지
                const std::size_t kindIndex{ isChanged ? static_cast<std::size_t>(*goalLine.m_kind) : POLISH_KIND_KEYS.size() };  // 종류 번호 (안 바뀌면 범위 밖)
                saved.m_lines.emplace_back(kindIndex < POLISH_KIND_KEYS.size() ? POLISH_KIND_KEYS[kindIndex] : std::string_view{});  // 종류 키 또는 빈 글자
            }
            phase.m_polishTargets.push_back(std::move(saved));  // 부위 목표 추가
        }

        // 슬롯 재련: 단계를 바꾼 부위만
        phase.m_refineTargets.clear();  // 다시 만듦
        for (std::size_t index{}; index < m_target.m_refineParts.size() && index < m_current.m_refineParts.size(); ++index)  // 부위마다
        {
            const Core::PhaseRefinePart& goal{ m_target.m_refineParts[index] };  // 목표 부위
            if (goal.m_stage != m_current.m_refineParts[index].m_stage) phase.m_refineTargets.push_back(Services::CombatRefineTarget{ goal.m_type, goal.m_stage });  // 바뀐 단계 저장
        }
    }

    // 전투력 시뮬레이터 설정(마지막 캐릭터 · 목표값)을 사용자 데이터 폴더에 저장
    void CombatSimulatorManager::SaveData()
    {
        try  // 저장 시도
        {
            m_store->Save();  // 파일에 저장
        }
        catch (const std::exception& error)  // 저장 실패 시
        {
            m_context->m_notifier.ShowMessage(std::wstring{ SAVE_ERROR_TITLE }, std::wstring{ SAVE_ERROR_TEXT } + ToWideMessage(error.what()),  // 저장 오류 알림 표시
                Core::NoticeKind::NOTICE_ERROR, nullptr);
        }
    }
}
