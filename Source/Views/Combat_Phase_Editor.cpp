module LostArkMultiTool.Views.CombatPhaseEditor;  // 2부 목록형 카드 편집기 모듈 구현 파일

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.CombatPhaseModel;  // 2부 상대 모델 가져오기
import LostArkMultiTool.Core.NumberFormat;  // 숫자 서식 모듈 가져오기
import LostArkMultiTool.Core.TextEncoding;  // 글자 인코딩 모듈 가져오기
import LostArkMultiTool.Models.CharacterArmory;  // 캐릭터 무기고 모델 가져오기
import LostArkMultiTool.Models.CombatExtraState;  // 코어 등급 · 젬 효과 이름 가져오기
import LostArkMultiTool.Models.CombatPhaseData;  // 2부 수치 데이터 가져오기
import LostArkMultiTool.Views.CombatSimulatorView;  // 카드 행 형식 가져오기

namespace LostArkMultiTool::Views  // 화면 네임스페이스 시작
{
    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        namespace Data = Models::CombatPhaseData;  // 2부 수치 데이터 네임스페이스 별칭

        // ===== 숫자 표시 =====
        constexpr int PERCENT_DECIMALS{ 2 };     // % 수치 소수 자릿수 (툴팁과 같은 둘째 자리)
        constexpr int INTEGER_DECIMALS{ 0 };     // 정수 수치 소수 자릿수
        constexpr double PERCENT_SCALE{ 100.0 };   // 비율 → %
        constexpr double NO_CHANGE_RATIO{ 1.0 };   // 변화 없음 배율
        constexpr double CHANGE_EPSILON{ 1e-9 };   // 이보다 작은 차이는 변화 없음
        constexpr std::size_t LINE_NUMBER_BASE{ 1 };   // 화면 줄 번호는 1부터
        constexpr std::size_t RESTORE_CHOICE_INDEX{ 0 };   // 선택지 0번 = 현재 줄로 되돌리기
        constexpr std::size_t FIRST_CHOICE_INDEX{ 1 };     // 종류 선택지는 되돌리기 다음 칸부터

        // ===== 선택지 · 행 글자 =====
        constexpr std::wstring_view RESTORE_CHOICE{ L"현재 줄로 되돌리기" };   // 첫 선택지 (현재 줄을 목표 위상 수치로 되돌림)
        constexpr std::wstring_view CHOICE_FORMAT{ L"{} · {}" };              // 마력 주입 선택지 "스킬 위력 · 최상급"
        constexpr std::wstring_view LINE_LABEL_FORMAT{ L"{}줄" };             // 줄 행 이름 "1줄"
        constexpr std::wstring_view SPECIAL_LINE_LABEL_FORMAT{ L"{}줄 (특수)" };   // 연마 3 · 5번째 줄 행 이름
        constexpr std::wstring_view ENCHANT_LINE_FORMAT{ L"{} {} +{}" };      // 등급을 아는 줄 "스킬 피해 상급 +0.37%"
        constexpr std::wstring_view PLAIN_LINE_FORMAT{ L"{} +{}" };           // 등급을 모르는 줄 · 연마 줄 "이름 +수치"
        constexpr std::wstring_view PLAIN_VALUE_FORMAT{ L"+{}" };             // 이름 없이 수치만 "+92,000"
        constexpr std::wstring_view EXCLUDED_SUFFIX{ L" (계산 제외)" };       // 계산에 넣지 않는 줄 뒤에 붙임
        constexpr std::wstring_view PERCENT_SUFFIX{ L"%" };                   // % 기호
        constexpr std::wstring_view SLOT_HEADER_FORMAT{ L"위상 {} · 기본 공격력 +{}%" };   // 마력 주입 슬롯 제목 행
        constexpr std::wstring_view SLOT_NO_PHASE_TEXT{ L"위상 정보 없음" };   // 위상이 없는 슬롯 (1부 응답)
        constexpr std::wstring_view POLISH_HEADER_FORMAT{ L"연마 {}단계 · {}줄" };   // 연마 부위 제목 행
        constexpr std::wstring_view POLISH_FLASH_FORMAT{ L"{} · 번뜩임 +{}" };     // 연마 선택지 "무기 공격력 · 번뜩임 +0.90%"
        constexpr std::wstring_view NO_POLISH_LABEL{ L"고른 장비 없음" };        // 장비를 고르지 않았을 때 안내 행 이름
        constexpr std::wstring_view NO_POLISH_CURRENT{ L"위 장비 표에서 장비를 누르면 나와요" };   // 안내 행 현재 칸
        constexpr std::wstring_view NO_LINE_LABEL{ L"효과 줄" };                  // 효과 줄이 없는 부위의 안내 행 이름
        constexpr std::wstring_view NO_LINE_GRADE_TEXT{ L"고대 장비부터 열려요" };   // 고대 · 에스더가 아닌 장비
        constexpr std::wstring_view NO_LINE_STAGE_TEXT{ L"연마 1단계부터 열려요" };   // 연마하지 않은 고대 · 에스더 장비
        constexpr std::wstring_view POLISH_STAGE_ONLY_FORMAT{ L"연마 {}단계" };   // 효과 줄이 없는 부위의 제목 행
        constexpr std::wstring_view WEAPON_EFFECT_LABEL{ L"무기 공격력" };        // 무기 묶음 기본 효과 행 이름
        constexpr std::wstring_view ARMOR_EFFECT_LABEL{ L"힘 · 민첩 · 지능" };    // 방어구 묶음 기본 효과 행 이름
        constexpr std::wstring_view AVERAGE_LINE_TEXT{ L"공식 확률 평균" };   // 새로 열리는 줄 글자 (고르기 전)
        constexpr std::wstring_view EMPTY_TEXT{ L"-" };                       // 빈 칸 글자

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

        // ===== 계산 제외 카드 =====
        constexpr std::wstring_view EXCLUDED_TARGET{ L"계산 제외 (전투력 영향 미확인)" };      // 계산 제외 행 목표 칸
        constexpr std::wstring_view FIXED_EXCLUDED_TARGET{ L"계산 제외 (여기서 못 바꿔서 배율에 영향 없음)" };   // 아크 행 목표 칸 (현재 = 목표라 비율에서 지워짐)
        constexpr std::wstring_view STAT_EXCLUDED_TARGET{ L"계산 제외 (특성끼리 옮겨도 그대로 · 1포인트를 비우면 약 -1.4%)" };   // 치명 · 특화 · 신속 행 목표 칸
        constexpr std::wstring_view HIDDEN_TARGET{ L"화면에서 숨김" };                  // 1부 요소 행 목표 칸
        constexpr std::wstring_view ENCHANT_OTHER_LABEL{ L"마력 주입 그 밖의 줄 (마나 · 방어력 · 지원)" };   // 계산 제외 마력 주입 줄 행 이름 (딜러)
        constexpr std::wstring_view ENCHANT_OTHER_SUPPORTER_LABEL{ L"마력 주입 그 밖의 줄 (마나 · 방어력 · 지원이 아닌 스킬)" };   // 계산 제외 마력 주입 줄 행 이름 (서포터)
        constexpr std::wstring_view POLISH_OTHER_LABEL{ L"연마 그 밖의 줄 (마나 · 생명력 · 무력화 · 가호 · 성흔)" };   // 계산 제외 연마 줄 행 이름 (딜러)
        constexpr std::wstring_view POLISH_OTHER_SUPPORTER_LABEL{ L"연마 그 밖의 줄 (마나 · 생명력 · 무력화 · 극대화 · 숙련도)" };   // 계산 제외 연마 줄 행 이름 (서포터)
        constexpr std::wstring_view ENGRAVING_REPLACE_LABEL{ L"각인 종류 교체" };   // 다른 각인으로 바꾸기 행 이름
        constexpr std::wstring_view ENGRAVING_REPLACE_TARGET{ L"전투력 그대로 (각인서 단계 · 슬롯 레벨만 영향)" };   // 서포터 각인 교체 행 목표 칸
        constexpr std::wstring_view DEALER_ENGRAVING_REPLACE_TARGET{ L"유효 각인끼리 그대로 (부러진 뼈 · 시선 집중 절반, 각성 0)" };   // 딜러 각인 교체 행 목표 칸
        constexpr std::wstring_view REPLACE_LABEL{ L"코어 종류 교체" };      // 다른 코어로 바꾸기 행 이름
        constexpr std::wstring_view REPLACE_EXCLUDED_TARGET{ L"목표에서 종류는 바꿀 수 없어요" };   // 종류 교체 행 목표 칸
        constexpr std::wstring_view ARK_LABEL{ L"아크 패시브" };             // 아크 행 이름
        constexpr std::wstring_view LEGACY_LABEL{ L"1부 요소 (품질 · 스톤 · 카드 · 진화/도약)" };   // 1부 요소 행 이름
        constexpr std::wstring_view LEGACY_CURRENT{ L"2부에서 없어짐" };             // 1부 요소 행 현재 칸
        constexpr std::wstring_view LINE_COUNT_FORMAT{ L"{}줄" };                   // 줄 수 서식

        // ===== 계산 내역 카드 =====
        constexpr std::wstring_view BREAKDOWN_HEADER{ L"반영한 효과" };            // 값 묶음 제목
        constexpr std::wstring_view RATIO_HEADER{ L"배율 (목표 ÷ 현재)" };          // 배율 묶음 제목
        constexpr std::wstring_view CURRENT_HEADER{ L"현재" };                     // 제목 행 현재 칸
        constexpr std::wstring_view TARGET_HEADER{ L"목표" };                      // 제목 행 목표 칸
        constexpr std::wstring_view MAIN_STAT_LABEL{ L"주스탯 (힘 · 민첩 · 지능)" };   // 주스탯 행
        constexpr std::wstring_view WEAPON_ATTACK_LABEL{ L"무기 공격력 (연마 % 반영)" };   // 무기 공격력 행
        constexpr std::wstring_view BASE_PERCENT_LABEL{ L"기본 공격력 % (보석 · 위상)" };   // 기본 공격력 % 행
        constexpr std::wstring_view BASE_FLAT_LABEL{ L"기본 공격력 + (주입 · 연마 · 보주)" };   // 기본 공격력 합 행
        constexpr std::wstring_view AMPLIFY_LABEL{ L"공격 증폭력 (슬롯 재련 합)" };   // 공격 증폭력 행
        constexpr std::wstring_view SKILL_POWER_LABEL{ L"스킬 위력" };              // 스킬 위력 % 행 (딜러)
        constexpr std::wstring_view SKILL_DAMAGE_LABEL{ L"스킬 피해" };             // 스킬 피해 % 행 (딜러)
        constexpr std::wstring_view SUPPORT_POWER_LABEL{ L"스킬 위력 지원" };        // 스킬 위력 지원 % 행 (서포터)
        constexpr std::wstring_view SUPPORT_DAMAGE_LABEL{ L"스킬 피해 지원" };       // 스킬 피해 지원 % 행 (서포터)
        constexpr std::wstring_view ORB_SCORE_LABEL{ L"보주 점수 (배율 없이 더함)" };   // 보주 점수 행 (점수가 있는 보주만)
        constexpr std::wstring_view GEM_DAMAGE_LABEL{ L"보석 피해 칸 (레벨 표 기준)" };   // 보석 피해 행 (딜러)
        constexpr std::wstring_view GEM_HASTE_LABEL{ L"보석 가속 칸 (레벨 표 기준)" };    // 보석 가속 행 (딜러)
        constexpr std::wstring_view SUPPORTER_GEM_DAMAGE_LABEL{ L"보석 피해 칸 (레벨 합 기준)" };   // 보석 피해 행 (서포터)
        constexpr std::wstring_view SUPPORTER_GEM_HASTE_LABEL{ L"보석 가속 칸 (레벨 합 기준)" };    // 보석 가속 행 (서포터)
        constexpr std::wstring_view ENGRAVING_FACTOR_LABEL{ L"각인 (추정 계수)" };          // 각인 요소 행
        constexpr std::wstring_view ARK_GEM_LABEL_FORMAT{ L"젬 {}" };                       // 젬 효과 % 행 "젬 공격력"
        constexpr std::wstring_view ARK_GRID_FACTOR_LABEL{ L"아크 그리드 코어 · 젬 (추정 계수)" };   // 아크 그리드 요소 행
        constexpr std::wstring_view POLISH_SPECIAL_LABEL{ L"연마 특수 합 (극대화 · 숙련도)" };          // 연마 특수 효과 점수 행 (딜러)
        constexpr std::wstring_view SUPPORTER_POLISH_SPECIAL_LABEL{ L"연마 특수 합 (가호 · 성흔)" };    // 연마 특수 효과 점수 행 (서포터)
        constexpr std::wstring_view PROWESS_EXCLUDED_TARGET{ L"계산 제외 (특성끼리 옮겨도 그대로 · 1포인트를 비우면 약 -1.4%)" };   // 기량 행 목표 칸
        constexpr std::wstring_view TOTAL_LABEL{ L"합계 (예상 ÷ 실제)" };           // 배율 합계 행
        constexpr int ORB_SCORE_DECIMALS{ 1 };                                      // 보주 점수 소수 자리
        constexpr std::wstring_view SIGNED_PERCENT_FORMAT{ L"+{}%" };              // "+9.50%"
        constexpr std::wstring_view SIGNED_NUMBER_FORMAT{ L"+{}" };                // "+1,600"
        constexpr std::wstring_view RATIO_FORMAT{ L"×{:.4f}" };                    // "×1.0123"
        constexpr std::wstring_view NO_BASIS_TEXT{ L"계산 못 함 (주스탯 · 무기 공격력 없음)" };   // 공격력 요소를 못 잴 때
        constexpr std::array<std::wstring_view, Core::PHASE_FACTOR_COUNT> FACTOR_LABELS{ L"공격력", L"공격 증폭력", L"스킬 위력 · 피해", L"보석 피해", L"보석 가속", L"각인 (추정 계수)", L"아크 그리드 (추정 계수)", L"연마 특수 (추정 계수)", L"엘라" };   // 요소 이름 (PhaseFactorKind 순서)

        // ===== 선택지 종류 =====
        constexpr std::array<Data::EnchantKind, 4> ENCHANT_CHOICE_KINDS{   // 딜러 마력 주입 선택지에 넣는 종류 (계산에 들어가는 것만)
            Data::EnchantKind::KIND_SKILL_POWER, Data::EnchantKind::KIND_SKILL_DAMAGE, Data::EnchantKind::KIND_BASE_ATTACK, Data::EnchantKind::KIND_MAIN_STAT };
        constexpr std::array<Data::EnchantKind, 4> SUPPORTER_ENCHANT_CHOICE_KINDS{   // 서포터 마력 주입 선택지에 넣는 종류 (스킬 줄은 '지원'만 계산에 들어감)
            Data::EnchantKind::KIND_SKILL_POWER_SUPPORT, Data::EnchantKind::KIND_SKILL_DAMAGE_SUPPORT, Data::EnchantKind::KIND_BASE_ATTACK, Data::EnchantKind::KIND_MAIN_STAT };
        constexpr std::array<Data::EnchantGrade, Data::ENCHANT_GRADE_COUNT> ENCHANT_CHOICE_GRADES{   // 마력 주입 선택지 등급 순서 (높은 등급부터)
            Data::EnchantGrade::GRADE_HIGHEST, Data::EnchantGrade::GRADE_HIGH, Data::EnchantGrade::GRADE_MIDDLE, Data::EnchantGrade::GRADE_LOW, Data::EnchantGrade::GRADE_LOWEST };
        constexpr std::array<Data::PolishKind, 3> NORMAL_LINE_KINDS{   // 연마 1 · 2 · 4번째 줄 선택지 (번뜩임)
            Data::PolishKind::KIND_WEAPON_ATTACK_PERCENT, Data::PolishKind::KIND_BASE_ATTACK, Data::PolishKind::KIND_MAIN_STAT };
        constexpr std::array<Data::PolishKind, 3> SPECIAL_LINE_KINDS{  // 연마 3 · 5번째 줄 선택지 (번뜩임, 힘민지 대신 특수 효과)
            Data::PolishKind::KIND_WEAPON_ATTACK_PERCENT, Data::PolishKind::KIND_BASE_ATTACK, Data::PolishKind::KIND_SPECIAL };

        // 마력 주입 선택지 하나
        struct EnchantChoice
        {
            Data::EnchantKind m_kind{};    // 종류
            Data::EnchantGrade m_grade{};  // 등급
            std::wstring m_text;           // 선택지 글자
        };

        // 연마 선택지 하나
        struct PolishChoice
        {
            Data::PolishKind m_kind{};   // 종류
            std::wstring m_text;         // 선택지 글자
        };

        // 카드 행 하나가 가리키는 대상 (슬롯 · 부위 번호 + 줄 번호, 제목 행은 줄 번호 없음)
        struct RowRef
        {
            std::size_t m_owner{};                // 슬롯 또는 연마 부위 번호
            std::optional<std::size_t> m_line;    // 줄 번호 (제목 행이면 nullopt)
            bool m_isBaseEffect{};                // 연마 카드의 기본 효과 행인지
        };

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

        // UTF-8 → 화면 글자
        [[nodiscard]] std::wstring ToWide(std::string_view text)
        {
            return Core::TextEncoding::UTF8ToWide(text);  // 화면 글자로 변환
        }

        // 수치 글자 (% 옵션은 소수 둘째 자리 + '%', 정수 옵션은 천 단위 쉼표)
        [[nodiscard]] std::wstring FormatValue(double value, bool isPercent)
        {
            if (isPercent) return Core::NumberFormat::FormatNumber(value, PERCENT_DECIMALS) + std::wstring{ PERCENT_SUFFIX };  // "0.37%"
            return Core::NumberFormat::FormatNumber(value, INTEGER_DECIMALS);  // "4,250"
        }

        // 배율 글자 "×1.0123"
        [[nodiscard]] std::wstring FormatRatio(double ratio)
        {
            return std::format(RATIO_FORMAT, ratio);  // 소수 넷째 자리까지
        }

        // 마력 주입 줄 글자 ("스킬 피해 상급 +0.37%", 역할에 맞지 않아 계산 제외인 줄은 뒤에 표시)
        [[nodiscard]] std::wstring FormatEnchantLine(const Core::PhaseEnchantLine& line, bool isSupporter)
        {
            std::wstring text{ line.m_kind.has_value() && line.m_grade.has_value()  // 종류 · 등급을 알면 표 이름, 모르면 툴팁 이름
                ? std::format(ENCHANT_LINE_FORMAT, ToWide(Data::GetEnchantKindName(*line.m_kind)), ToWide(Data::GetEnchantGradeName(*line.m_grade)), FormatValue(line.m_value, line.m_isPercent))
                : std::format(PLAIN_LINE_FORMAT, ToWide(line.m_name), FormatValue(line.m_value, line.m_isPercent)) };
            if (!Core::IsEnchantLineCounted(line, isSupporter)) text += EXCLUDED_SUFFIX;  // 계산 제외 표시
            return text;  // 줄 글자 반환
        }

        // 연마 줄 글자 ("무기 공격력 +0.30%", 계산 제외 줄(역할에 안 맞는 특수 효과 포함)은 뒤에 표시)
        [[nodiscard]] std::wstring FormatPolishLine(const Core::PhasePolishLine& line, bool isSupporter)
        {
            if (line.m_isAverage) return std::wstring{ AVERAGE_LINE_TEXT };  // 새로 열리는 줄
            std::wstring text{ std::format(PLAIN_LINE_FORMAT, ToWide(line.m_name), FormatValue(line.m_value, line.m_isPercent)) };  // 이름 +수치
            if (!Core::IsPolishLineCounted(line, isSupporter)) text += EXCLUDED_SUFFIX;  // 계산 제외 표시
            return text;  // 줄 글자 반환
        }

        // 마력 주입 슬롯 제목 글자 ("위상 4 · 기본 공격력 +0.70%")
        [[nodiscard]] std::wstring FormatSlotHeader(const Core::PhaseSlot& slot)
        {
            if (slot.m_phase < Data::MIN_PHASE) return std::wstring{ SLOT_NO_PHASE_TEXT };  // 위상 정보가 없으면 안내
            return std::format(SLOT_HEADER_FORMAT, slot.m_phase, Core::NumberFormat::FormatNumber(Data::GetPhaseBaseAttackPercent(slot.m_group, slot.m_phase), PERCENT_DECIMALS));  // 위상 · 기본 효과
        }

        // 마력 주입 선택지 만들기 (종류 4개 × 등급 5개)
        [[nodiscard]] std::vector<EnchantChoice> MakeEnchantChoices(std::span<const Data::EnchantKind> kinds)
        {
            std::vector<EnchantChoice> built;  // 만든 선택지
            built.reserve(kinds.size() * ENCHANT_CHOICE_GRADES.size());  // 개수만큼 메모리 미리 확보
            for (const Data::EnchantKind kind : kinds)  // 종류마다
            {
                for (const Data::EnchantGrade grade : ENCHANT_CHOICE_GRADES)  // 등급마다
                {
                    built.push_back(EnchantChoice{ kind, grade, std::format(CHOICE_FORMAT, ToWide(Data::GetEnchantKindName(kind)), ToWide(Data::GetEnchantGradeName(grade))) });  // "종류 · 등급"
                }
            }
            return built;  // 선택지 반환
        }

        // 역할에 맞는 마력 주입 선택지 목록 (계산에 들어가는 종류만, 역할마다 한 번만 만듦)
        [[nodiscard]] const std::vector<EnchantChoice>& GetEnchantChoices(bool isSupporter)
        {
            static const std::vector<EnchantChoice> dealerChoices{ MakeEnchantChoices(ENCHANT_CHOICE_KINDS) };               // 딜러 선택지 (처음 부를 때 한 번만 만듦, 스레드 안전한 정적 초기화)
            static const std::vector<EnchantChoice> supporterChoices{ MakeEnchantChoices(SUPPORTER_ENCHANT_CHOICE_KINDS) };  // 서포터 선택지
            return isSupporter ? supporterChoices : dealerChoices;  // 역할에 맞는 선택지 반환
        }

        // 마력 주입 행 선택지 글자 (첫 칸 = 되돌리기)
        [[nodiscard]] std::vector<std::wstring> BuildEnchantChoiceTexts(bool isSupporter)
        {
            std::vector<std::wstring> texts{ std::wstring{ RESTORE_CHOICE } };  // 되돌리기 먼저
            for (const EnchantChoice& choice : GetEnchantChoices(isSupporter)) texts.push_back(choice.m_text);  // 종류 · 등급 선택지
            return texts;  // 선택지 글자 반환
        }

        // 마력 주입 행의 선택 표시 (목표 줄의 종류 · 등급과 같은 선택지, 없으면 현재와 같을 때 되돌리기, 그 밖은 없음)
        [[nodiscard]] std::optional<std::size_t> FindEnchantSelection(const Core::PhaseEnchantLine& current, const Core::PhaseEnchantLine& target, bool isSupporter)
        {
            if (target.m_kind.has_value() && target.m_grade.has_value())  // 목표 줄의 종류 · 등급을 알면
            {
                const std::vector<EnchantChoice>& choices{ GetEnchantChoices(isSupporter) };  // 역할에 맞는 선택지 목록
                const auto found{ std::ranges::find_if(choices, [&target](const EnchantChoice& choice) { return choice.m_kind == *target.m_kind && choice.m_grade == *target.m_grade; }) };  // 같은 선택지 검색
                if (found != choices.end()) return FIRST_CHOICE_INDEX + static_cast<std::size_t>(std::distance(choices.begin(), found));  // 되돌리기 칸 다음부터
            }
            if (target == current) return RESTORE_CHOICE_INDEX;  // 현재와 같으면 되돌리기 칸
            return std::nullopt;  // 선택지에 없는 목표
        }

        // 연마 줄 위치의 선택지 (번뜩임 값이 있는 종류만)
        [[nodiscard]] std::vector<PolishChoice> BuildPolishChoices(const Core::PhasePolishPart& part, bool isSpecialLine, bool isSupporter)
        {
            std::vector<PolishChoice> choices;  // 선택지 목록
            for (const Data::PolishKind kind : isSpecialLine ? SPECIAL_LINE_KINDS : NORMAL_LINE_KINDS)  // 줄 위치에 맞는 종류마다
            {
                const std::optional<double> flash{ Data::GetPolishFlashValue(part.m_group, isSpecialLine, kind) };  // 번뜩임 값
                if (!flash.has_value()) continue;  // 그 줄에 나올 수 없으면 건너뜀
                choices.push_back(PolishChoice{ kind, std::format(POLISH_FLASH_FORMAT, ToWide(kind == Data::PolishKind::KIND_SPECIAL ? Data::GetPolishSpecialName(part.m_type, isSupporter) : Data::GetPolishKindName(kind)), FormatValue(*flash, Data::IsPolishPercentKind(kind))) });  // "종류 · 번뜩임 +값" (모두 계산에 들어가는 종류)
            }
            return choices;  // 선택지 반환
        }

        // 두 상태의 마력 주입 슬롯 · 줄 수가 같은지 (목표는 현재를 복사해 만들므로 늘 같음, 다르면 행을 만들지 않음)
        [[nodiscard]] bool HasSameEnchantShape(const Core::PhaseCombatState& current, const Core::PhaseCombatState& target) noexcept
        {
            if (current.m_slots.size() != target.m_slots.size()) return false;  // 슬롯 수가 다름
            for (std::size_t index{}; index < current.m_slots.size(); ++index)  // 슬롯마다
            {
                if (current.m_slots[index].m_lines.size() != target.m_slots[index].m_lines.size()) return false;  // 줄 수가 다름
            }
            return true;  // 모양이 같음
        }

        // 두 상태의 연마 부위가 같은지 (목표 등급 · 단계를 바꾸면 줄 수는 다를 수 있음)
        [[nodiscard]] bool HasSamePolishShape(const Core::PhaseCombatState& current, const Core::PhaseCombatState& target) noexcept
        {
            return std::ranges::equal(current.m_polishParts, target.m_polishParts, {}, &Core::PhasePolishPart::m_type, &Core::PhasePolishPart::m_type);  // 부위 수 · 순서가 같으면 같은 모양
        }

        // 마력 주입 카드 행 배치 (슬롯마다 제목 행 + 줄 행)
        [[nodiscard]] std::vector<RowRef> MapEnchantRows(const Core::PhaseCombatState& state)
        {
            std::vector<RowRef> rows;  // 행 배치
            for (std::size_t slot{}; slot < state.m_slots.size(); ++slot)  // 슬롯마다
            {
                rows.push_back(RowRef{ slot, std::nullopt });  // 제목 행
                for (std::size_t line{}; line < state.m_slots[slot].m_lines.size(); ++line) rows.push_back(RowRef{ slot, line });  // 줄 행
            }
            return rows;  // 행 배치 반환
        }

        // 연마 카드 행 배치 (장비 표에서 고른 부위 하나의 제목 행 + 기본 효과 행 + 줄 행, 목표 상태 기준)
        [[nodiscard]] std::vector<RowRef> MapPolishRows(const Core::PhaseCombatState& state, std::optional<std::size_t> partIndex)
        {
            if (!partIndex.has_value() || *partIndex >= state.m_polishParts.size()) return {};  // 고른 부위가 없으면 빈 배치
            const std::size_t part{ *partIndex };  // 부위 번호
            std::vector<RowRef> rows{ RowRef{ part, std::nullopt }, RowRef{ part, std::nullopt, true } };  // 제목 행 · 기본 효과 행
            for (std::size_t line{}; line < state.m_polishParts[part].m_lines.size(); ++line) rows.push_back(RowRef{ part, line });  // 줄 행
            return rows;  // 행 배치 반환
        }

        // 연마 부위 제목 글자 "연마 3단계 · 3줄" (효과 줄이 없으면 단계만)
        [[nodiscard]] std::wstring FormatPolishHeader(const Core::PhasePolishPart& part)
        {
            return part.m_lines.empty() ? std::format(POLISH_STAGE_ONLY_FORMAT, part.m_stage) : std::format(POLISH_HEADER_FORMAT, part.m_stage, part.m_lines.size());  // 줄이 있으면 줄 수까지
        }

        // 장비 기본 효과 글자 "+92,000" ("장비 기본 효과 +N%"와 목표 단계 · 등급 증가분까지, 못 읽었으면 빈 칸 글자)
        [[nodiscard]] std::wstring FormatBaseEffect(const Core::PhasePolishPart& part, const Core::PhasePolishPart& now)
        {
            if (now.m_baseEffect <= 0.0) return std::wstring{ EMPTY_TEXT };  // 기본 효과를 못 읽음
            const double effect{ now.m_baseEffect * (NO_CHANGE_RATIO + now.m_basePercent / PERCENT_SCALE) + part.m_effectIncrease };  // 현재 기본 효과 + 증가분
            return std::format(PLAIN_VALUE_FORMAT, Core::NumberFormat::FormatNumber(effect, INTEGER_DECIMALS));  // 정수로
        }

        // 연마 줄의 기준 줄 (지금 있는 줄이면 현재 줄, 새로 열리는 줄이면 공식 확률 평균)
        [[nodiscard]] Core::PhasePolishLine GetPolishBaseLine(const Core::PhasePolishPart& now, std::size_t lineIndex)
        {
            return lineIndex < now.m_lines.size() ? now.m_lines[lineIndex] : Core::MakeOpenedPolishLine();  // 범위 안이면 현재 줄
        }

        // 기준 줄로 되돌리는 선택지 글자
        [[nodiscard]] std::wstring FormatPolishRestore(const Core::PhasePolishPart& now, std::size_t lineIndex, bool isSupporter)
        {
            return lineIndex < now.m_lines.size() ? std::wstring{ RESTORE_CHOICE } : FormatPolishLine(GetPolishBaseLine(now, lineIndex), isSupporter);  // 새 줄이면 공식 확률 평균
        }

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

        // 읽기 전용 안내 행 만들기
        [[nodiscard]] CombatListRow MakeInfoRow(std::wstring label, std::wstring current, std::wstring target, bool hasChange)
        {
            return CombatListRow{ std::move(label), std::move(current), std::move(target), CombatRowKind::ROW_INFO, {}, std::nullopt, hasChange };  // 이름 · 현재 · 목표 · 안내 행
        }

        // 구분 제목 행 만들기
        [[nodiscard]] CombatListRow MakeHeaderRow(std::wstring label, std::wstring current, std::wstring target)
        {
            return CombatListRow{ std::move(label), std::move(current), std::move(target), CombatRowKind::ROW_HEADER, {}, std::nullopt, false };  // 이름 · 현재 · 목표 · 제목 행
        }

        // "+9.50%" (부호 있는 %)
        [[nodiscard]] std::wstring FormatSignedPercent(double value)
        {
            return std::format(SIGNED_PERCENT_FORMAT, Core::NumberFormat::FormatNumber(value, PERCENT_DECIMALS));  // 소수 둘째 자리
        }

        // 값 행 하나 (현재 · 목표 글자가 다르면 강조)
        [[nodiscard]] CombatListRow MakeValueRow(std::wstring_view label, std::wstring current, std::wstring target)
        {
            const bool hasChange{ current != target };  // 글자가 다르면 바뀐 행
            return MakeInfoRow(std::wstring{ label }, std::move(current), std::move(target), hasChange);  // 안내 행으로
        }
    }

    std::vector<CombatListRow> CombatPhaseEditor::BuildEnchantRows(const Core::PhaseCombatState& current, const Core::PhaseCombatState& target) const  // 마력 주입 카드 행
    {
        std::vector<CombatListRow> rows;  // 화면 행
        if (!HasSameEnchantShape(current, target)) return rows;  // 모양이 다르면 빈 목록 (있을 수 없는 상태)

        for (const RowRef& ref : MapEnchantRows(current))  // 행 배치마다
        {
            const Core::PhaseSlot& now{ current.m_slots[ref.m_owner] };   // 현재 슬롯
            const Core::PhaseSlot& goal{ target.m_slots[ref.m_owner] };   // 목표 슬롯
            if (!ref.m_line.has_value())  // 제목 행
            {
                rows.push_back(MakeHeaderRow(ToWide(now.m_type), FormatSlotHeader(now), FormatSlotHeader(goal)));  // 부위 · 위상 · 기본 효과
                continue;  // 다음 행
            }

            const std::size_t lineIndex{ *ref.m_line };  // 줄 번호
            const Core::PhaseEnchantLine& nowLine{ now.m_lines[lineIndex] };    // 현재 줄
            const Core::PhaseEnchantLine& goalLine{ goal.m_lines[lineIndex] };  // 목표 줄
            CombatListRow& row{ rows.emplace_back() };  // 줄 행 추가
            row.m_label = std::format(LINE_LABEL_FORMAT, lineIndex + LINE_NUMBER_BASE);  // "1줄"
            row.m_current = FormatEnchantLine(nowLine, current.m_isSupporter);  // 현재 줄 글자
            row.m_target = FormatEnchantLine(goalLine, current.m_isSupporter);  // 목표 줄 글자 (목표 위상 수치)
            row.m_kind = CombatRowKind::ROW_CHOICE;  // 선택 상자로 고름
            row.m_choices = BuildEnchantChoiceTexts(current.m_isSupporter);  // 되돌리기 + 종류 · 등급 (역할에 맞는 종류)
            row.m_selectedChoice = FindEnchantSelection(nowLine, goalLine, current.m_isSupporter);  // 지금 목표에 맞는 선택지
            row.m_hasChange = goalLine != nowLine;  // 바뀐 줄 강조 (위상만 바꿔도 수치가 달라져 강조)
        }
        return rows;  // 화면 행 반환
    }

    std::vector<CombatListRow> CombatPhaseEditor::BuildPolishRows(const Core::PhaseCombatState& current, const Core::PhaseCombatState& target, std::optional<std::size_t> partIndex) const  // 연마 효과 카드 행
    {
        std::vector<CombatListRow> rows;  // 화면 행
        if (!HasSamePolishShape(current, target)) return rows;  // 모양이 다르면 빈 목록 (있을 수 없는 상태)

        const std::vector<RowRef> refs{ MapPolishRows(target, partIndex) };  // 행 배치 (목표에서 새로 열리는 줄까지)
        if (refs.empty())  // 고른 장비가 없으면
        {
            rows.push_back(MakeInfoRow(std::wstring{ NO_POLISH_LABEL }, std::wstring{ NO_POLISH_CURRENT }, std::wstring{ EMPTY_TEXT }, false));  // 안내 행 하나
            return rows;  // 안내만 반환
        }

        for (const RowRef& ref : refs)  // 행 배치마다
        {
            const Core::PhasePolishPart& now{ current.m_polishParts[ref.m_owner] };   // 현재 부위
            const Core::PhasePolishPart& goal{ target.m_polishParts[ref.m_owner] };   // 목표 부위
            if (ref.m_isBaseEffect)  // 기본 효과 행
            {
                rows.push_back(MakeValueRow(now.m_group == Data::PolishGroup::GROUP_WEAPON ? WEAPON_EFFECT_LABEL : ARMOR_EFFECT_LABEL, FormatBaseEffect(now, now), FormatBaseEffect(goal, now)));  // 묶음에 맞는 이름 · 현재 → 목표
                if (goal.m_lines.empty()) rows.push_back(MakeInfoRow(std::wstring{ NO_LINE_LABEL }, std::wstring{ Data::HasPolishLines(goal.m_grade.has_value() ? Data::GEAR_GRADE_OPTIONS[*goal.m_grade].m_gradeName : std::string_view{ goal.m_gradeName }) ? NO_LINE_STAGE_TEXT : NO_LINE_GRADE_TEXT }, std::wstring{ EMPTY_TEXT }, false));  // 줄이 없는 이유
                continue;  // 다음 행
            }
            if (!ref.m_line.has_value())  // 제목 행
            {
                rows.push_back(MakeHeaderRow(ToWide(now.m_type), FormatPolishHeader(now), FormatPolishHeader(goal)));  // 부위 · 단계 · 줄 수
                continue;  // 다음 행
            }

            const std::size_t lineIndex{ *ref.m_line };  // 줄 번호
            const bool isSpecialLine{ Data::IsPolishSpecialLine(lineIndex) };  // 3 · 5번째 줄인지
            const bool isOpened{ lineIndex >= now.m_lines.size() };  // 목표에서 새로 열리는 줄인지
            const Core::PhasePolishLine nowLine{ GetPolishBaseLine(now, lineIndex) };   // 현재 줄 (새 줄이면 공식 확률 평균)
            const Core::PhasePolishLine& goalLine{ goal.m_lines[lineIndex] };  // 목표 줄
            const std::vector<PolishChoice> choices{ BuildPolishChoices(goal, isSpecialLine, current.m_isSupporter) };  // 이 줄의 번뜩임 선택지

            CombatListRow& row{ rows.emplace_back() };  // 줄 행 추가
            row.m_label = isSpecialLine ? std::format(SPECIAL_LINE_LABEL_FORMAT, lineIndex + LINE_NUMBER_BASE) : std::format(LINE_LABEL_FORMAT, lineIndex + LINE_NUMBER_BASE);  // "3줄 (특수)" · "1줄" (서식 글자는 컴파일 시간 상수여야 해서 서식마다 따로 부름)
            row.m_current = isOpened ? std::wstring{ EMPTY_TEXT } : FormatPolishLine(nowLine, current.m_isSupporter);  // 현재 줄 글자 (아직 안 열린 줄이면 빈 칸)
            row.m_target = FormatPolishLine(goalLine, current.m_isSupporter);  // 목표 줄 글자
            row.m_kind = CombatRowKind::ROW_CHOICE;  // 선택 상자로 고름
            row.m_choices.emplace_back(RESTORE_CHOICE);  // 되돌리기 먼저
            row.m_choices.front() = FormatPolishRestore(now, lineIndex, current.m_isSupporter);  // 새 줄이면 "공식 확률 평균"
            for (const PolishChoice& choice : choices) row.m_choices.push_back(choice.m_text);  // 번뜩임 선택지
            if (goalLine == nowLine) row.m_selectedChoice = RESTORE_CHOICE_INDEX;  // 현재와 같으면 되돌리기 칸
            else  // 바뀐 줄이면 같은 종류의 번뜩임 선택지
            {
                const auto found{ std::ranges::find_if(choices, [&goalLine](const PolishChoice& choice) { return goalLine.m_kind.has_value() && choice.m_kind == *goalLine.m_kind; }) };  // 같은 종류 검색
                if (found != choices.end()) row.m_selectedChoice = FIRST_CHOICE_INDEX + static_cast<std::size_t>(std::distance(choices.begin(), found));  // 되돌리기 칸 다음부터
            }
            row.m_hasChange = isOpened || goalLine != nowLine;  // 새 줄 · 바뀐 줄 강조
        }
        return rows;  // 화면 행 반환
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

    std::vector<CombatListRow> CombatPhaseEditor::BuildExcludedRows(const Models::CharacterArmory& armory, const Core::PhaseCombatState& current, const Core::PhaseCombatState& target) const  // 계산 제외 카드 행
    {
        std::vector<CombatListRow> rows;  // 화면 행

        // 2부 능력치 전부 (치명 · 특화 · 신속 · 기량 = 쓴 포인트 합만 전투력에 들어가고 이미 실제 전투력에 포함됨)
        for (const std::string_view type : Data::GetStatTypes())  // 2부 능력치마다
        {
            const std::optional<double> value{ Models::FindCharacterStat(armory, type) };  // 프로필 값
            const std::wstring_view reason{ type == Data::PROWESS_STAT_TYPE ? PROWESS_EXCLUDED_TARGET : STAT_EXCLUDED_TARGET };  // 제외 이유 (기량은 회귀 결과)
            rows.push_back(MakeInfoRow(ToWide(type), value.has_value() ? Core::NumberFormat::FormatNumber(*value, INTEGER_DECIMALS) : std::wstring{ EMPTY_TEXT }, std::wstring{ reason }, false));  // 능력치 행
        }

        // 계산에 넣지 않는 마력 주입 · 연마 줄 개수
        std::size_t enchantOther{};  // 계산 제외 마력 주입 줄 수
        for (const Core::PhaseSlot& slot : current.m_slots) enchantOther += static_cast<std::size_t>(std::ranges::count_if(slot.m_lines, [&current](const Core::PhaseEnchantLine& line) { return !Core::IsEnchantLineCounted(line, current.m_isSupporter); }));  // 슬롯마다 셈 (역할에 안 맞는 스킬 줄 포함)
        rows.push_back(MakeInfoRow(std::wstring{ current.m_isSupporter ? ENCHANT_OTHER_SUPPORTER_LABEL : ENCHANT_OTHER_LABEL }, std::format(LINE_COUNT_FORMAT, enchantOther), std::wstring{ EXCLUDED_TARGET }, false));  // 마력 주입 줄 행
        std::size_t polishOther{};  // 계산 제외 연마 줄 수
        for (const Core::PhasePolishPart& part : current.m_polishParts) polishOther += static_cast<std::size_t>(std::ranges::count_if(part.m_lines, [&current](const Core::PhasePolishLine& line) { return !Core::IsPolishLineCounted(line, current.m_isSupporter); }));  // 부위마다 셈 (역할에 안 맞는 특수 효과 포함)
        rows.push_back(MakeInfoRow(std::wstring{ current.m_isSupporter ? POLISH_OTHER_SUPPORTER_LABEL : POLISH_OTHER_LABEL }, std::format(LINE_COUNT_FORMAT, polishOther), std::wstring{ EXCLUDED_TARGET }, false));  // 연마 줄 행

        // 각인 종류 교체(영향 없음) · 코어 종류 교체(고르는 칸 없음) · 아크 패시브(화면에서 못 바꿔서 현재 = 목표 → 비율에서 지워짐) · 1부 요소
        rows.push_back(MakeInfoRow(std::wstring{ ENGRAVING_REPLACE_LABEL }, std::wstring{ EMPTY_TEXT }, std::wstring{ target.m_isSupporter ? ENGRAVING_REPLACE_TARGET : DEALER_ENGRAVING_REPLACE_TARGET }, false));  // 각인 교체 행
        rows.push_back(MakeInfoRow(std::wstring{ REPLACE_LABEL }, std::wstring{ EMPTY_TEXT }, std::wstring{ REPLACE_EXCLUDED_TARGET }, false));  // 종류 교체 행
        rows.push_back(MakeInfoRow(std::wstring{ ARK_LABEL }, std::wstring{ EMPTY_TEXT }, std::wstring{ FIXED_EXCLUDED_TARGET }, false));  // 아크 행
        rows.push_back(MakeInfoRow(std::wstring{ LEGACY_LABEL }, std::wstring{ LEGACY_CURRENT }, std::wstring{ HIDDEN_TARGET }, false));  // 1부 요소 행
        return rows;  // 화면 행 반환
    }

    std::vector<CombatListRow> CombatPhaseEditor::BuildBreakdownRows(const Core::PhaseCombatResult& result) const  // 계산 내역 카드 행
    {
        std::vector<CombatListRow> rows;  // 화면 행
        const Core::PhaseMeasure& now{ result.m_current };   // 현재 잰 값
        const Core::PhaseMeasure& goal{ result.m_target };   // 목표 잰 값

        // 반영한 효과 값
        rows.push_back(MakeHeaderRow(std::wstring{ BREAKDOWN_HEADER }, std::wstring{ CURRENT_HEADER }, std::wstring{ TARGET_HEADER }));  // 제목 행
        rows.push_back(MakeValueRow(MAIN_STAT_LABEL, Core::NumberFormat::FormatNumber(now.m_mainStat, INTEGER_DECIMALS), Core::NumberFormat::FormatNumber(goal.m_mainStat, INTEGER_DECIMALS)));  // 주스탯
        rows.push_back(MakeValueRow(WEAPON_ATTACK_LABEL, Core::NumberFormat::FormatNumber(now.m_weaponAttack, INTEGER_DECIMALS), Core::NumberFormat::FormatNumber(goal.m_weaponAttack, INTEGER_DECIMALS)));  // 무기 공격력
        rows.push_back(MakeValueRow(BASE_PERCENT_LABEL, FormatSignedPercent(now.m_baseAttackPercent), FormatSignedPercent(goal.m_baseAttackPercent)));  // 기본 공격력 %
        rows.push_back(MakeValueRow(BASE_FLAT_LABEL, std::format(SIGNED_NUMBER_FORMAT, Core::NumberFormat::FormatNumber(now.m_flatBaseAttack, INTEGER_DECIMALS)),  // 기본 공격력 합
            std::format(SIGNED_NUMBER_FORMAT, Core::NumberFormat::FormatNumber(goal.m_flatBaseAttack, INTEGER_DECIMALS))));
        rows.push_back(MakeValueRow(AMPLIFY_LABEL, Core::NumberFormat::FormatNumber(now.m_amplify, INTEGER_DECIMALS), Core::NumberFormat::FormatNumber(goal.m_amplify, INTEGER_DECIMALS)));  // 공격 증폭력 합
        if (now.m_orbScore > 0.0) rows.push_back(MakeValueRow(ORB_SCORE_LABEL, std::format(SIGNED_NUMBER_FORMAT, Core::NumberFormat::FormatNumber(now.m_orbScore, ORB_SCORE_DECIMALS)),  // 보주 점수 (시즌 3 · 4 보주)
            std::format(SIGNED_NUMBER_FORMAT, Core::NumberFormat::FormatNumber(goal.m_orbScore, ORB_SCORE_DECIMALS))));
        if (now.m_isSupporter)  // 서포터는 스킬 위력 지원 · 스킬 피해 지원을 따로 보여 줌 (가중치가 다름)
        {
            rows.push_back(MakeValueRow(SUPPORT_POWER_LABEL, FormatSignedPercent(now.m_supportPowerPercent), FormatSignedPercent(goal.m_supportPowerPercent)));      // 스킬 위력 지원
            rows.push_back(MakeValueRow(SUPPORT_DAMAGE_LABEL, FormatSignedPercent(now.m_supportDamagePercent), FormatSignedPercent(goal.m_supportDamagePercent)));   // 스킬 피해 지원
        }
        else  // 딜러는 스킬 위력 · 스킬 피해를 따로 보여 줌 (가중치가 다름)
        {
            rows.push_back(MakeValueRow(SKILL_POWER_LABEL, FormatSignedPercent(now.m_skillPowerPercent), FormatSignedPercent(goal.m_skillPowerPercent)));     // 스킬 위력
            rows.push_back(MakeValueRow(SKILL_DAMAGE_LABEL, FormatSignedPercent(now.m_skillDamagePercent), FormatSignedPercent(goal.m_skillDamagePercent)));  // 스킬 피해
        }
        rows.push_back(MakeValueRow(now.m_isSupporter ? SUPPORTER_GEM_DAMAGE_LABEL : GEM_DAMAGE_LABEL,  // 보석 피해 요소 (배율 − 1을 %로)
            FormatSignedPercent((now.m_gemDamageFactor - NO_CHANGE_RATIO) * PERCENT_SCALE), FormatSignedPercent((goal.m_gemDamageFactor - NO_CHANGE_RATIO) * PERCENT_SCALE)));
        rows.push_back(MakeValueRow(now.m_isSupporter ? SUPPORTER_GEM_HASTE_LABEL : GEM_HASTE_LABEL,  // 보석 가속 요소 (배율 − 1을 %로)
            FormatSignedPercent((now.m_gemHasteFactor - NO_CHANGE_RATIO) * PERCENT_SCALE), FormatSignedPercent((goal.m_gemHasteFactor - NO_CHANGE_RATIO) * PERCENT_SCALE)));
        rows.push_back(MakeValueRow(ENGRAVING_FACTOR_LABEL,  // 각인 요소 (배율 − 1을 %로)
            FormatSignedPercent((now.m_engravingFactor - NO_CHANGE_RATIO) * PERCENT_SCALE), FormatSignedPercent((goal.m_engravingFactor - NO_CHANGE_RATIO) * PERCENT_SCALE)));  // 현재 · 목표
        for (const std::size_t effect : Core::GetRoleArkGems(now.m_isSupporter))  // 역할에 맞는 젬 효과마다
        {
            rows.push_back(MakeValueRow(std::format(ARK_GEM_LABEL_FORMAT, ToWide(Models::ARK_GEM_EFFECT_NAMES[effect])), FormatSignedPercent(now.m_arkGemPercents[effect]), FormatSignedPercent(goal.m_arkGemPercents[effect])));  // 젬 % (툴팁 값)
        }
        rows.push_back(MakeValueRow(ARK_GRID_FACTOR_LABEL,  // 아크 그리드 요소 (배율 − 1을 %로)
            FormatSignedPercent((now.m_arkGridFactor - NO_CHANGE_RATIO) * PERCENT_SCALE), FormatSignedPercent((goal.m_arkGridFactor - NO_CHANGE_RATIO) * PERCENT_SCALE)));  // 현재 · 목표

        rows.push_back(MakeValueRow(now.m_isSupporter ? SUPPORTER_POLISH_SPECIAL_LABEL : POLISH_SPECIAL_LABEL,  // 연마 특수 효과 점수 합 (툴팁 값의 합)
            std::format(SIGNED_NUMBER_FORMAT, Core::NumberFormat::FormatNumber(now.m_polishSpecial, INTEGER_DECIMALS)),  // 현재
            std::format(SIGNED_NUMBER_FORMAT, Core::NumberFormat::FormatNumber(goal.m_polishSpecial, INTEGER_DECIMALS))));  // 목표

        // 요소별 배율 (현재 칸은 늘 ×1.0000)
        rows.push_back(MakeHeaderRow(std::wstring{ RATIO_HEADER }, std::wstring{ CURRENT_HEADER }, std::wstring{ TARGET_HEADER }));  // 제목 행
        for (std::size_t index{}; index < Core::PHASE_FACTOR_COUNT; ++index)  // 요소마다
        {
            const double ratio{ result.m_ratios[index] };  // 요소 배율
            const bool isAttack{ index == static_cast<std::size_t>(Core::PhaseFactorKind::FACTOR_ATTACK) };  // 공격력 요소인지
            const std::wstring target{ isAttack && !result.m_hasAttackBasis ? std::wstring{ NO_BASIS_TEXT } : FormatRatio(ratio) };  // 공격력을 못 재면 안내
            rows.push_back(MakeInfoRow(std::wstring{ FACTOR_LABELS[index] }, FormatRatio(NO_CHANGE_RATIO), target, std::abs(ratio - NO_CHANGE_RATIO) > CHANGE_EPSILON));  // 배율 행
        }
        rows.push_back(MakeInfoRow(std::wstring{ TOTAL_LABEL }, FormatRatio(NO_CHANGE_RATIO), FormatRatio(result.m_totalRatio), std::abs(result.m_totalRatio - NO_CHANGE_RATIO) > CHANGE_EPSILON));  // 합계 행
        return rows;  // 화면 행 반환
    }

    bool CombatPhaseEditor::ApplyEnchant(std::size_t row, const std::wstring& text, const Core::PhaseCombatState& current, Core::PhaseCombatState& target) const  // 마력 주입 선택 반영
    {
        if (!HasSameEnchantShape(current, target)) return false;  // 모양이 다르면 반영하지 않음
        const std::vector<RowRef> refs{ MapEnchantRows(current) };  // 행 배치 (BuildEnchantRows와 같음)
        if (row >= refs.size() || !refs[row].m_line.has_value()) return false;  // 범위 밖 · 제목 행이면 무시

        const std::size_t slotIndex{ refs[row].m_owner };  // 슬롯 번호
        const std::size_t lineIndex{ *refs[row].m_line };  // 줄 번호
        Core::PhaseSlot& slot{ target.m_slots[slotIndex] };  // 목표 슬롯
        if (text == RESTORE_CHOICE)  // 되돌리기
        {
            Core::PhaseSlot restored{ current.m_slots[slotIndex] };  // 현재 슬롯 복사
            Core::ApplySlotPhase(restored, slot.m_phase);  // 목표 위상 수치로 옮김
            slot.m_lines[lineIndex] = restored.m_lines[lineIndex];  // 그 줄만 되돌림
            return true;  // 반영함
        }

        const std::vector<EnchantChoice>& choices{ GetEnchantChoices(current.m_isSupporter) };  // 역할에 맞는 선택지 목록
        const auto found{ std::ranges::find(choices, text, &EnchantChoice::m_text) };  // 고른 글자와 같은 선택지
        if (found == choices.end()) return false;  // 모르는 글자면 무시
        Core::ApplyEnchantLine(slot, lineIndex, found->m_kind, found->m_grade);  // 종류 · 등급으로 바꿈 (수치 = 목표 위상 표 값)
        return true;  // 반영함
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

    bool CombatPhaseEditor::ApplyPolish(std::size_t row, const std::wstring& text, const Core::PhaseCombatState& current, Core::PhaseCombatState& target, std::optional<std::size_t> polishPart) const  // 연마 선택 반영
    {
        if (!HasSamePolishShape(current, target)) return false;  // 모양이 다르면 반영하지 않음
        const std::vector<RowRef> refs{ MapPolishRows(target, polishPart) };  // 행 배치 (BuildPolishRows와 같음)
        if (row >= refs.size() || !refs[row].m_line.has_value()) return false;  // 범위 밖 · 제목 행 · 안내 행이면 무시

        const std::size_t partIndex{ refs[row].m_owner };  // 부위 번호
        const std::size_t lineIndex{ *refs[row].m_line };  // 줄 번호
        Core::PhasePolishPart& part{ target.m_polishParts[partIndex] };  // 목표 부위
        const Core::PhasePolishPart& now{ current.m_polishParts[partIndex] };  // 현재 부위
        if (text == FormatPolishRestore(now, lineIndex, current.m_isSupporter))  // 되돌리기
        {
            part.m_lines[lineIndex] = GetPolishBaseLine(now, lineIndex);  // 현재 줄 또는 공식 확률 평균으로
            return true;  // 반영함
        }

        const std::vector<PolishChoice> choices{ BuildPolishChoices(part, Data::IsPolishSpecialLine(lineIndex), current.m_isSupporter) };  // 이 줄의 선택지
        const auto found{ std::ranges::find(choices, text, &PolishChoice::m_text) };  // 고른 글자와 같은 선택지
        if (found == choices.end()) return false;  // 모르는 글자면 무시
        return Core::ApplyPolishFlash(part, lineIndex, found->m_kind, current.m_isSupporter);  // 번뜩임 값으로 바꿈
    }
}
