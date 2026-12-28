export module LostArkMultiTool.Views.InfusionCalculatorDisplay;  // 마력 주입 계산기 표시 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Models.CombatPhaseData;        // 묶음 (보구 · 장신구)
import LostArkMultiTool.Services.InfusionCalculator;   // 계산 입력 · 결과
import LostArkMultiTool.Services.InfusionCombination;  // 조합별 기댓값 결과
import LostArkMultiTool.Views.InfusionCalculatorView;  // 화면에 넘길 카드 · 행

// 마력 주입 계산기의 화면 글자 만들기 (계산 결과 → 카드 · 표 행 · 안내 문구)
// 상태가 없고 화면 · 저장소 · API를 모름 → 매니저가 InfusionDisplaySource를 넘기고 받은 글자를 화면에 그대로 전달
//   Infusion_Calculator_Display.cpp      : 시세 줄 · 요약 · 조회 상태 · 통계 카드 · 안내 한 줄
//   Infusion_Calculator_Display_Rows.cpp : 위상 · 부위 · 비용 · 수치 표
//   Infusion_Calculator_Display_Combination.cpp : 줄별 기댓값 · 등급 조합 표
export namespace LostArkMultiTool::Views  // 화면 네임스페이스 내보내기 시작
{
    // 조회한 캐릭터의 마력 주입 부위 하나 (성물 · 인장 · 목걸이 · 귀걸이 1 · 2 · 반지 1 · 2 · 팔찌 중 장착한 것)
    struct InfusionArmoryPart
    {
        std::string m_key;                                    // 저장 키 ("성물" · "귀걸이 1" …, UTF-8)
        std::string m_itemName;                               // 아이템 이름 (UTF-8)
        std::string m_gradeName;                              // 아이템 등급 ("유물" · "고대", 글자색)
        Models::CombatPhaseData::EnchantGroup m_group{};      // 보구 / 장신구
        int m_phase{};                                        // 무기고 위상 (0 = 정보 없음 → 1위상으로 계산)
        std::vector<Services::InfusionCalculator::CurrentLine> m_lines;   // 지금 3줄 (종류 · 등급)
        std::wstring m_linesText;                             // 지금 3줄 표시 글자 ("스위 최상급 · 마나 하급 · …")
    };

    // 글자를 만드는 데 필요한 지금 상태 (매니저 멤버를 빌려 봄, 글자를 만드는 동안만 유효)
    struct InfusionDisplaySource
    {
        const Services::InfusionCalculator::InfusionRequest& m_request;    // 지금 공통 입력
        const Services::InfusionCalculator::InfusionPlan& m_plan;          // 수동 입력 결과 (부위당, 캐릭터 기준이면 옵션 확률 카드에도 씀)
        const Services::InfusionCalculator::InfusionCost& m_cost;          // 수동 입력 비용
        const std::vector<InfusionArmoryPart>& m_parts;                    // 조회한 캐릭터의 부위
        const std::vector<Services::InfusionCalculator::PartPlan>& m_partPlans;   // 부위마다 계산 결과 (m_parts와 같은 순서)
        const std::vector<bool>& m_partSelected;                           // 부위마다 계산에 넣었는지
        const Services::InfusionCalculator::PartTotal& m_partTotal;        // 선택 부위 합계
        const std::string& m_characterName;                                // 조회한 캐릭터 이름 (UTF-8)
        const std::string& m_className;                                    // 조회한 캐릭터 직업 (UTF-8)
        const std::optional<std::wstring>& m_lookupError;                  // 마지막 조회 오류
        std::array<std::optional<double>, Services::InfusionCalculator::GROUP_COUNT> m_corePrices{};   // 묶음별 마력핵 시세 (칸 번호 = EnchantGroup, 없으면 nullopt)
        bool m_hasPriceProvider{};                                         // 시세 제공자가 연결됐는지
        bool m_hasArmory{};                                                // 이번 실행에서 조회에 성공했는지
        bool m_isAutoSupporter{};                                          // 조회 때 서포터로 판별됐는지
        bool m_isCharacterMode{};                                          // 조회한 캐릭터 기준으로 계산 중인지
    };

    // 글자 한 줄 + 강조 여부 (시세 없음 · 경고 · 오류면 true)
    struct InfusionNoticeText
    {
        std::wstring m_text;   // 글자
        bool m_isWarning{};    // 주의 색 · 오류 색으로
    };

    // 입력 카드의 글자
    struct InfusionSetupText
    {
        InfusionNoticeText m_price;                   // 시세 줄
        std::optional<InfusionNoticeText> m_lookup;   // 조회 상태 (조회한 적이 없으면 nullopt → 화면 글자 그대로)
        std::wstring m_summary;                       // 머리말 요약
    };

    // 통계 카드 5장 + 안내 · 경고 한 줄
    struct InfusionStatsText
    {
        std::array<InfusionStatText, INFUSION_STAT_COUNT> m_stats{};   // 카드
        InfusionNoticeText m_notice;                                   // 안내 · 경고
    };

    // 위상 구간 표
    struct InfusionPhaseTable
    {
        std::vector<InfusionPhaseRow> m_rows;   // 행
        std::wstring m_footer;                  // 아래 안내
    };

    // 캐릭터 부위 표
    struct InfusionPartTable
    {
        std::vector<InfusionPartRow> m_rows;   // 행
        std::wstring m_title;                  // 카드 제목
        std::wstring m_footer;                 // 아래 안내
    };

    // 비용 표
    struct InfusionCostTable
    {
        std::vector<InfusionCostRow> m_rows;    // 행
        std::vector<std::wstring> m_headers;    // 값 열 머리글
        std::wstring m_footer;                  // 아래 안내
    };

    // 달성 시 수치 표
    struct InfusionValueTable
    {
        std::vector<InfusionValueRow> m_rows;   // 행
        std::wstring m_title;                   // 카드 제목
        std::wstring m_linesHeader;             // 줄 합 열 머리글
        std::wstring m_footer;                  // 아래 안내
    };

    // 줄별 기댓값 글자를 만드는 데 필요한 지금 상태
    struct InfusionCombinationSource
    {
        std::array<std::optional<double>, Services::InfusionCalculator::GROUP_COUNT> m_corePrices{};   // 묶음별 마력핵 시세 (칸 번호 = EnchantGroup)
        bool m_useTransmute{};   // 변성 사용
        bool m_isSupporter{};    // 지원 옵션 이름
    };

    // 등급 조합 표
    struct InfusionCombinationTable
    {
        std::vector<InfusionCombinationRow> m_rows;   // 행
        std::wstring m_title;                         // 카드 제목
        std::wstring m_footer;                        // 아래 안내
    };

    [[nodiscard]] InfusionLineResult BuildLineResult(const InfusionCombinationSource& source, const Services::InfusionCombination::CombinationChance* chance);   // 고른 세 줄의 기댓값 (nullptr = 고른 옵션 없음)
    [[nodiscard]] InfusionCombinationTable BuildGradeTable(const InfusionCombinationSource& source, std::span<const std::size_t> kinds,
        std::span<const std::vector<Services::InfusionCombination::LineGoal>> goals, std::span<const Services::InfusionCombination::CombinationChance> chances);   // 고른 옵션들의 등급 조합 표 (kinds = 정렬한 종류 번호)
    [[nodiscard]] InfusionSetupText BuildSetup(const InfusionDisplaySource& source);        // 시세 줄 · 입력 요약 · 조회 상태
    [[nodiscard]] InfusionStatsText BuildStats(const InfusionDisplaySource& source);        // 히어로 · KPI · 안내 한 줄
    [[nodiscard]] InfusionPhaseTable BuildPhaseTable(const InfusionDisplaySource& source);  // 위상 구간 표 (수동)
    [[nodiscard]] InfusionPartTable BuildPartTable(const InfusionDisplaySource& source);    // 부위 표 (캐릭터)
    [[nodiscard]] InfusionCostTable BuildCostTable(const InfusionDisplaySource& source);    // 비용 표 (비용 → 제어기 → 주입 횟수 순서)
    [[nodiscard]] InfusionValueTable BuildValueTable(const InfusionDisplaySource& source);  // 달성 시 수치 표
}
