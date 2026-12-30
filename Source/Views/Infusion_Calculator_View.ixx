export module LostArkMultiTool.Views.InfusionCalculatorView;  // 마력 주입 계산기 화면 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.Input;     // 입력 모듈 가져오기
import LostArkMultiTool.Core.Platform;  // 플랫폼 모듈 가져오기 (입력 칸 IME)
import LostArkMultiTool.Core.Renderer;  // 렌더러 모듈 가져오기
import LostArkMultiTool.Views.FinderViewBase;  // 부품 묶음 · 프레임 전달 · 세로 스크롤 공통 바탕 가져오기
import LostArkMultiTool.Views.UI.Button;       // 버튼 부품 가져오기
import LostArkMultiTool.Views.UI.CheckBox;     // 체크 상자 부품 가져오기
import LostArkMultiTool.Views.UI.ComboBox;     // 목록 고르기 부품 가져오기
import LostArkMultiTool.Views.UI.Grid;         // 표 부품 가져오기
import LostArkMultiTool.Views.UI.Label;        // 글자 부품 가져오기
import LostArkMultiTool.Views.UI.TextBox;      // 입력 칸 부품 가져오기

export namespace LostArkMultiTool::Views  // 화면 네임스페이스 내보내기 시작
{
    inline constexpr std::size_t INFUSION_KIND_BOX_COUNT{ 7 };   // 옵션 종류 체크 상자 수 (확률표 순서 = InfusionData::OPTION_KIND_COUNT)
    inline constexpr std::size_t INFUSION_SUPPORT_BOX_COUNT{ 2 };   // 서포터일 때 바꿔 보여 줄 상자 수 (스킬 위력 지원 · 스킬 피해 지원)

    // 결과 숫자 (골드 = 히어로, 나머지 넷 = 히어로 띠 오른쪽 KPI)
    enum class InfusionStat : std::size_t
    {
        STAT_PHASE,        // 목표 위상까지 평균 · 천장
        STAT_CHANCE,       // 옵션 주입 1회 성공 확률
        STAT_INFUSION,     // 옵션 평균 주입 · 50% · 90%
        STAT_GOLD,         // 총 골드 (히어로)
        STAT_CONTROLLER,   // 마력 제어기
        STAT_COUNT         // 숫자 개수 (끝 표식)
    };
    inline constexpr std::size_t INFUSION_STAT_COUNT{ static_cast<std::size_t>(InfusionStat::STAT_COUNT) };   // 결과 숫자 개수

    // 표 글자 모양
    enum class InfusionTone
    {
        TONE_NORMAL,    // 일반 글자
        TONE_STRONG,    // 굵은 흰 글자 (합계 · 핵심 값)
        TONE_GOLD,      // 골드 금액 (금색)
        TONE_CAUTION,   // 주의 (시세 없음 · 부족 · 비현실적)
        TONE_MUTED,     // 흐린 글자 (해당 없음 · 안내)
        TONE_HEADER     // 구분 제목 행
    };

    // 화면 입력 상태 (화면 ↔ 매니저, 글자 칸은 숫자 해석 전 글자 그대로)
    struct InfusionInputState
    {
        std::size_t m_groupIndex{};        // 부위 종류 (0 = 보구, 1 = 장신구)
        std::wstring m_partCount;          // 부위 수 칸
        std::wstring m_currentPhase;       // 현재 위상 칸
        std::wstring m_currentExp;         // 현재 경험치 칸 (비우면 0)
        std::wstring m_targetPhase;        // 목표 위상 칸
        std::array<bool, INFUSION_KIND_BOX_COUNT> m_kinds{};   // 노릴 옵션 종류 (확률표 순서)
        std::size_t m_gradeIndex{};        // 최소 등급 (0 = 최상급, 1 = 상급 이상 …)
        std::size_t m_lineIndex{};         // 줄 수 (0 = 1줄 이상, 1 = 2줄 이상, 2 = 3줄)
        bool m_useTransmute{};             // 변성 사용
        std::size_t m_phaseTransmuteIndex{};   // 위상만 올릴 때 주입마다 변성 (칸 번호 = 횟수 0 ~ 3)
        std::wstring m_ownedRelic;         // 보유 보구 제어기 칸 (비우면 0)
        std::wstring m_ownedAccessory;     // 보유 장신구 제어기 칸 (비우면 0)
        bool m_isSupporter{};              // 서포터 (지원 옵션 이름)
        bool m_useCharacter{};             // 조회한 캐릭터 부위 기준으로 계산 (끄면 수동 입력)
    };

    // 결과 숫자 하나의 글자
    struct InfusionStatText
    {
        std::wstring m_label;   // 이름 (비우면 기본 이름)
        std::wstring m_value;   // 큰 값
        std::wstring m_sub;     // 값 아래 작은 글자
        bool m_isCaution{};     // 주의 색으로 (KPI = 작은 글자, 히어로 = 값)
    };

    // 위상 구간 표 한 행
    struct InfusionPhaseRow
    {
        std::wstring m_step;          // "1 → 2"
        std::wstring m_requiredExp;   // 필요 경험치 (현재 경험치가 있으면 "10,000 (남은 9,000)")
        std::wstring m_infusionExp;   // 주입 경험치
        std::wstring m_chance;        // 즉시 상승 확률
        std::wstring m_mean;          // 평균 주입
        std::wstring m_ceiling;       // 천장
        std::wstring m_cumulative;    // 누적 평균
        bool m_isTotal{};             // 합계 행 (굵게)
    };

    // 비용 표 한 행
    struct InfusionCostRow
    {
        std::wstring m_name;                  // 항목
        std::vector<std::wstring> m_values;   // 값 칸 (머리글 순서: 수동 = 부위당 · 합계, 캐릭터 = 보구 · 장신구 · 합계)
        InfusionTone m_tone{ InfusionTone::TONE_NORMAL };   // 글자 모양
    };

    // 캐릭터 부위 표 한 행 (부위마다 · 맨 아래 합계 행)
    struct InfusionPartRow
    {
        std::wstring m_select;        // "포함" · "제외" (합계 행은 빈 칸)
        bool m_isSelected{};          // 계산에 넣었는지 (칩 색 · 흐린 행)
        std::wstring m_name;          // "성물 · 운명의 성물" · "선택 합계"
        std::string m_gradeName;      // 아이템 등급 (글자색, UTF-8 "유물" · "고대", 합계 행은 빈 글자)
        std::wstring m_phase;         // "4 → 11"
        std::wstring m_lines;         // 지금 3줄 ("스위 최상급 · 마나 하급 · 물방 중급")
        std::wstring m_goal;          // "달성" · "1/3줄" · "-"
        bool m_isReached{};           // 옵션 목표를 이미 만족 (초록 칩)
        std::wstring m_mean;          // 평균 주입
        std::wstring m_gold;          // 골드
        std::wstring m_cores;         // 마력핵
        std::wstring m_controllers;   // 제어기
        bool m_isTotal{};             // 합계 행 (굵게 · 강조 바탕)
        bool m_isPriceMissing{};      // 골드 칸이 마력핵 시세 없이 계산됨 (주의 색)
    };

    // 달성 시 수치 표 한 행
    struct InfusionValueRow
    {
        std::wstring m_name;       // 옵션 이름 (서포터면 지원 이름)
        std::wstring m_minGrade;   // 최소 등급 값
        std::wstring m_highest;    // 최상급 값
        std::wstring m_lines;      // 노린 줄 수만큼 최소 등급으로 맞췄을 때 합
        bool m_isBase{};           // 위상 기본 효과 행 (다른 색)
    };

    inline constexpr std::size_t INFUSION_LINE_COUNT{ 3 };                 // 줄별 기댓값에서 고르는 줄 수 (주입 1회 = 3줄)
    inline constexpr std::size_t INFUSION_COMBINATION_VALUE_COUNT{ 5 };   // 등급 조합 표 값 열 수 (확률 · 평균 · 골드 2 · 제어기)

    // 줄별 기댓값에서 고른 한 줄
    struct InfusionLineInput
    {
        std::optional<std::size_t> m_kindIndex;   // 옵션 종류 (확률표 순서, nullopt = 상관없음)
        std::size_t m_gradeIndex{};               // 최소 등급 (0 = 최하급 ~ 4 = 최상급)
    };
    using InfusionLineInputs = std::array<InfusionLineInput, INFUSION_LINE_COUNT>;   // 세 줄

    // 줄별 기댓값 결과 (화면에 놓는 순서)
    enum class InfusionLineStat : std::size_t
    {
        LINE_CHANCE,           // 1회 확률
        LINE_MEAN,             // 평균 주입
        LINE_MEDIAN,           // 50% 지점
        LINE_UNLUCKY,          // 90% 지점
        LINE_ACCESSORY_GOLD,   // 장신구 골드
        LINE_RELIC_GOLD,       // 보구 골드
        LINE_CONTROLLER,       // 제어기
        LINE_STAT_COUNT        // 결과 개수 (끝 표식)
    };
    inline constexpr std::size_t INFUSION_LINE_STAT_COUNT{ static_cast<std::size_t>(InfusionLineStat::LINE_STAT_COUNT) };   // 결과 개수

    // 줄별 기댓값 카드의 글자
    struct InfusionLineResult
    {
        std::array<std::wstring, INFUSION_LINE_STAT_COUNT> m_values{};   // 값 (칸 번호 = InfusionLineStat)
        std::array<bool, INFUSION_LINE_STAT_COUNT> m_isCaution{};        // 마력핵 시세 없이 계산한 골드 (주의 색)
        std::wstring m_guide;    // 제목 오른쪽 안내 (계산 기준)
        std::wstring m_notice;   // 아래 오른쪽 안내 (시세 없음, 비면 없음)
        bool m_hasGoal{};        // 옵션을 하나라도 골랐는지 (아니면 고르라는 안내)
    };

    // 등급 조합 표 한 행
    struct InfusionCombinationRow
    {
        std::wstring m_name;   // 줄별 최소 등급
        std::array<std::wstring, INFUSION_COMBINATION_VALUE_COUNT> m_values{};   // 값
        std::array<bool, INFUSION_COMBINATION_VALUE_COUNT> m_isCaution{};        // 마력핵 시세 없이 계산한 골드 (주의 색)
    };

    // 마력 주입 계산기 화면 구성 (상황판)
    // 위에서부터: 입력 줄 (캐릭터 · 조회 상태 / 부위 · 위상 목표 / 노릴 옵션 / 등급 · 줄 수 · 변성 · 보유 제어기) → 히어로 띠 (총 골드)
    //   → 줄별 기댓값 (Infusion_Calculator_View_Lines.cpp, 줄마다 옵션 | 수치) → 입력 요약 · 안내 줄
    //   → 넓은 창 = 왼쪽 비용 · 기간 | 오른쪽 (수동 위상 구간 · 캐릭터 부위 표) + 그 아래 달성 시 수치
    //     중간 창 = 비용 · 기간 | 달성 시 수치, 그 아래 첫 표 / 좁은 창 = 비용 → 첫 표 → 수치 순서로 쌓기 (창보다 길면 휠로 화면 전체를 스크롤)
    //   → 맨 아래 = 고른 옵션들의 등급 조합 전부 (Infusion_Calculator_View_Combination.cpp, 늘 전체 너비)
    // 부품 배치 · 표시 형식만 알고, 계산 · 저장 · 시세는 InfusionCalculatorManager가 맡음
    // 프레임 갱신 · 입력 · 포커스 · 스크롤은 FinderViewBase가 맡음
    class InfusionCalculatorView : public FinderViewBase
    {
    public:
        // kindNames · supportNames: 체크 상자 글자 (확률표 순서 7개 · 지원 옵션 2개, 매니저가 CombatPhaseData 이름으로 만들어 넘김)
        InfusionCalculatorView(Core::Platform& platform, const std::array<std::wstring, INFUSION_KIND_BOX_COUNT>& kindNames,
            const std::array<std::wstring, INFUSION_SUPPORT_BOX_COUNT>& supportNames);
        ~InfusionCalculatorView() override;  // 소멸자 (복사 금지는 바탕 클래스가 맡음)

        // ===== 사용자 동작 알림 (InfusionCalculatorManager가 연결) =====
        void SetOnInputChanged(std::function<void()> onInputChanged);   // 입력이 바뀜 (글자 · 체크 · 목록)
        void SetOnGroupChanged(std::function<void()> onGroupChanged);   // 부위 종류가 바뀜 (부위 수 기본값을 바꿀 때)
        void SetOnRefreshPrice(std::function<void()> onRefreshPrice);   // [시세 갱신] 버튼
        void SetOnLookup(std::function<void(const std::wstring& characterName)> onLookup);   // [조회] 버튼 · 이름 칸 Enter
        void SetOnPartClicked(std::function<void(std::size_t row)> onPartClicked);          // 부위 표의 선택 칸을 누름 (포함 ↔ 제외)

        // ===== 캐릭터 조회 =====
        void SetCharacterName(std::wstring name);                 // 이름 칸 채우기 (저장된 마지막 조회 이름)
        void SetLookupBusy(bool isBusy);                          // 조회 중이면 버튼을 "조회 중..."으로 잠금
        void SetLookupStatus(std::wstring text, bool isError);    // 캐릭터 줄 아래 상태 글자 (오류면 빨간색)
        void SetCharacterMode(bool isAvailable, bool isOn);       // 캐릭터 기준 계산 (조회 성공 = 사용 가능, 켜면 수동 입력 칸 잠금 · 부위 표 표시)

        // ===== 입력 =====
        [[nodiscard]] InfusionInputState GetInput() const;   // 지금 입력 상태
        void SetInput(const InfusionInputState& input);      // 코드에서 입력 채우기 (알림 없음)
        void SetPartCountText(std::wstring text);            // 부위 수 칸만 바꿈 (알림 없음)

        // ===== 시세 · 요약 =====
        void SetPriceText(std::wstring text, bool isMissing);   // 시세 줄 (시세 없으면 주의 색)
        void SetRefreshBusy(bool isBusy);                       // 시세 갱신 중이면 버튼 잠금
        void SetSetupSummary(std::wstring text);                // 히어로 아래 입력 요약 줄

        // ===== 결과 =====
        void ShowStats(const std::array<InfusionStatText, INFUSION_STAT_COUNT>& stats);   // 히어로 · KPI (이름이 비면 기본 이름)
        void SetNotice(std::wstring text, bool isWarning);       // 안내 · 경고 한 줄 (경고면 주의 색)
        void ShowPhaseRows(const std::vector<InfusionPhaseRow>& rows, std::wstring footer);   // 위상 구간 표 + 아래 안내
        void ShowCostRows(const std::vector<InfusionCostRow>& rows, const std::vector<std::wstring>& valueHeaders, std::wstring footer);   // 비용 표 (값 열 머리글) + 아래 안내
        void ShowPartRows(const std::vector<InfusionPartRow>& rows, std::wstring title, std::wstring footer);   // 캐릭터 부위 표 (카드 제목에 캐릭터) + 아래 안내
        void ShowValueRows(const std::vector<InfusionValueRow>& rows, std::wstring title, std::wstring linesHeader, std::wstring footer);   // 달성 시 수치 표 (카드 제목에 위상) + 아래 안내

        // ===== 줄별 기댓값 =====
        void SetOnLineInputChanged(std::function<void()> onLineInputChanged);           // 줄의 옵션 · 수치를 바꿈
        void SetOnGradeRowSelected(std::function<void(std::size_t row)> onGradeRowSelected);   // 등급 조합 표에서 행을 고름
        [[nodiscard]] InfusionLineInputs GetLineInputs() const;                         // 지금 고른 세 줄
        void SetLineInputs(const InfusionLineInputs& lines);                            // 코드에서 세 줄 채우기 (알림 없음)
        void ShowLineResult(InfusionLineResult result);                                 // 고른 세 줄의 기댓값
        void ShowGradeRows(const std::vector<InfusionCombinationRow>& rows, std::wstring title, std::wstring footer, std::optional<std::size_t> selectedRow, bool isMoved);   // 등급 조합 표 (selectedRow = 지금 고른 조합, isMoved = 그 행이 보이게 스크롤)

        // ===== 프레임 =====
        void Render(Core::Renderer& renderer, const Core::RectF& contentArea) override;  // 화면 그리기

    private:
        // 카드 (제목 + 표 + 아래 안내 줄)
        struct Panel
        {
            Core::RectF m_bounds;     // 카드 영역
            std::wstring m_title;     // 제목
            std::wstring m_footer;    // 아래 안내 줄 (비면 없음)
        };

        // ===== 부품 준비 (생성자에서 한 번) =====
        void SetupLists();         // 부위 종류 · 등급 · 줄 수 · 변성 목록
        void SetupNumberBoxes();   // 부위 수 · 위상 · 경험치 · 제어기 칸
        void SetupTables();        // 결과 표 · 시세 갱신 버튼

        // ===== 배치 =====
        [[nodiscard]] float PlacePage(Core::RectF area, float viewHeight) override;   // 전체 놓기 → 마지막 내용의 아래쪽 y
        void PlaceInputs(Core::RectF& area);       // 입력 줄 (area는 쓴 만큼 줄어듦)
        void PlaceGoalFields(Core::RectF& area);   // 부위 · 위상 목표 / 노릴 옵션 / 등급 · 보유 줄
        void PlaceKindBoxes(Core::RectF& area);    // 노릴 옵션 체크 7개 (자리가 모자라면 다음 줄로)
        void PlaceMessages(Core::RectF& area);     // 히어로 아래 입력 요약 · 안내 줄
        [[nodiscard]] float PlaceBody(const Core::RectF& area);   // 표 카드 → 아래 끝
        void PlaceCostCard(const Core::RectF& bounds);            // 비용 카드 (제목 오른쪽 [시세 갱신] · 시세 줄 · 표)
        void PlaceTableCard(Panel& panel, UI::Grid& grid, const Core::RectF& bounds) const;   // 표만 있는 카드
        void FillPartGrid(bool isWrapped);         // 부위 표 채우기 (isWrapped = 지금 3줄을 한 칸에 세 줄로, 내용 · 모양이 바뀌었을 때만)
        [[nodiscard]] float GetTextHeight(const UI::Label& label, float width) const;   // 여러 줄 글자가 다 들어가는 높이

        [[nodiscard]] static std::vector<UI::GridColumn> MakeGradeColumns();         // 등급 조합 표 열
        void SetupCombination();                                                     // 등급 조합 표 준비 (생성자에서 한 번)
        [[nodiscard]] float PlaceCombination(const Core::RectF& area);               // 등급 조합 카드 → 아래 끝
        void SetupLines();                       // 줄별 목록 준비 (생성자에서 한 번)
        void SyncLineKinds();                    // 역할에 맞춰 줄별 옵션 이름 바꾸기 (고른 칸은 유지)
        void PlaceLines(Core::RectF& area);      // 줄별 기댓값 카드 (area는 쓴 만큼 줄어듦)

        // ===== 그리기 =====
        void RenderFieldLabels(Core::Renderer& renderer) const;   // 입력칸 위 이름
        void RenderHero(Core::Renderer& renderer) const;          // 히어로 띠
        void RenderPanels(Core::Renderer& renderer) const;        // 카드 · 제목 · 안내 줄
        void RenderCombination(Core::Renderer& renderer) const;   // 등급 조합 카드
        void RenderLines(Core::Renderer& renderer) const;         // 줄별 기댓값 카드
        void RenderLineResult(Core::Renderer& renderer, const Core::RectF& bounds) const;   // 줄별 기댓값 카드의 결과 칸
        void NotifyInputChanged();                           // 입력 변경 알림 (코드에서 채우는 중이면 무시)
        void SyncSupporterBoxes();                           // 서포터 체크에 맞춰 스킬 위력 · 스킬 피해 상자 바꿔 보이기
        void RequestLookup();                                // 이름 칸 글자를 확정해서 조회 알림

        // 입력칸 위 이름 자리 (InfusionField 순서)
        static constexpr std::size_t FIELD_LABEL_COUNT{ 12 };                  // 이름이 붙는 입력칸 수
        std::array<Core::RectF, FIELD_LABEL_COUNT> m_fieldLabelBounds{};       // 이름 자리

        // 부품은 m_host(FinderViewBase)가 소유 (선언 순서 = 생성 순서 = Tab 이동 순서)
        UI::TextBox& m_nameBox;           // 캐릭터 이름 칸
        UI::Button& m_lookupButton;       // [조회]
        UI::CheckBox& m_characterModeBox; // 조회한 캐릭터 기준 계산
        UI::CheckBox& m_supporterBox;     // 서포터 (지원 옵션 이름)
        UI::Label& m_lookupStatusLabel;   // 조회 상태 글자
        UI::ComboBox& m_groupBox;         // 보구 · 장신구
        UI::TextBox& m_partBox;           // 부위 수 칸
        UI::TextBox& m_currentBox;        // 현재 위상 칸
        UI::TextBox& m_expBox;            // 현재 경험치 칸
        UI::TextBox& m_targetBox;         // 목표 위상 칸
        std::array<UI::CheckBox*, INFUSION_KIND_BOX_COUNT> m_kindBoxes;          // 옵션 종류 상자 (딜러 이름, m_host 소유)
        std::array<UI::CheckBox*, INFUSION_SUPPORT_BOX_COUNT> m_supportBoxes;    // 서포터 이름 상자 (스킬 위력 지원 · 스킬 피해 지원, m_host 소유)
        UI::ComboBox& m_gradeBox;         // 최상급 · 상급 이상 …
        UI::ComboBox& m_lineBox;          // 1줄 이상 · 2줄 이상 · 3줄
        UI::CheckBox& m_transmuteBox;     // 변성 사용
        UI::ComboBox& m_phaseTransmuteBox;   // 위상만 올릴 때 변성 0 ~ 3회
        UI::TextBox& m_ownedBox;          // 보유 보구 제어기 칸
        UI::TextBox& m_ownedAccessoryBox; // 보유 장신구 제어기 칸
        struct LineBox   // 줄 하나의 목록 두 개 (m_host 소유)
        {
            UI::ComboBox* m_kind;    // 옵션
            UI::ComboBox* m_grade;   // 수치 (최소 등급)
        };
        [[nodiscard]] std::array<LineBox, INFUSION_LINE_COUNT> EmplaceLineBoxes();   // 줄별 목록 만들기 (옵션 → 수치 순서로 Tab 이동)
        std::array<LineBox, INFUSION_LINE_COUNT> m_lineBoxes;                         // 줄별 목록
        UI::Button& m_refreshButton;      // [시세 갱신]
        UI::Label& m_priceLabel;          // 마력핵 시세 글자
        UI::Label& m_summaryLabel;        // 히어로 아래 입력 요약 줄
        UI::Label& m_noticeLabel;         // 히어로 아래 안내 · 경고 줄
        UI::Grid& m_phaseGrid;            // 위상 구간 표
        UI::Grid& m_costGrid;             // 비용 · 기간 표
        UI::Grid& m_valueGrid;            // 달성 시 수치 표
        UI::Grid& m_partGrid;             // 캐릭터 부위 표 (캐릭터 기준일 때 위상 표 자리에)
        UI::Grid& m_gradeGrid;            // 등급 조합 표

        Panel m_phasePanel;               // 위상 구간 카드
        Panel m_costPanel;                // 비용 · 기간 카드
        Panel m_valuePanel;               // 달성 시 수치 카드
        Panel m_partPanel;                // 캐릭터 부위 카드
        Panel m_gradePanel;               // 등급 조합 카드
        bool m_isGradeScrollPending{};    // 다음 배치에서 등급 조합 표의 고른 행이 보이게 스크롤
        Core::RectF m_lineBounds;         // 줄별 기댓값 카드 영역
        InfusionLineResult m_lineResult;  // 줄별 기댓값 글자
        std::array<std::wstring, INFUSION_KIND_BOX_COUNT> m_kindNames;         // 옵션 이름 (딜러)
        std::array<std::wstring, INFUSION_SUPPORT_BOX_COUNT> m_supportNames;   // 서포터일 때 바꿔 보여 줄 앞 두 이름
        std::optional<bool> m_isLineSupporter;   // 줄별 옵션 이름을 채운 역할 (nullopt = 아직 안 채움)
        Core::RectF m_heroBounds;         // 히어로 띠 영역
        std::array<InfusionStatText, INFUSION_STAT_COUNT> m_stats{};           // 히어로 · KPI 글자
        std::vector<InfusionPartRow> m_partRows;   // 부위 표 행 (너비에 따라 다시 채움)
        std::optional<bool> m_partWrapState;       // 부위 표를 마지막으로 채운 모양 (nullopt = 아직 안 채움)
        bool m_isPartDirty{};                      // 부위 표 행이 바뀌어 다시 채워야 함
        Core::Renderer* m_measureRenderer{};       // 글자 높이를 잴 렌더러 (Render가 배치하는 동안만 유효, 소유하지 않음)
        bool m_isCharacterMode{};         // 캐릭터 기준 계산 중 (부위 표 · 수동 입력 칸 잠금)
        bool m_isApplyingInput{};         // 코드에서 입력을 채우는 중 (알림 막기)

        std::function<void()> m_onInputChanged;   // 입력 변경 알림
        std::function<void()> m_onGroupChanged;   // 부위 종류 변경 알림
        std::function<void()> m_onRefreshPrice;   // 시세 갱신 알림
        std::function<void(const std::wstring&)> m_onLookup;   // 조회 알림
        std::function<void(std::size_t)> m_onPartClicked;      // 부위 선택 칸 알림
        std::function<void()> m_onLineInputChanged;            // 줄별 옵션 · 수치 변경 알림
        std::function<void(std::size_t)> m_onGradeRowSelected; // 등급 조합 행 선택 알림
    };
}

// 모듈 내부에서만 쓰는 상수 · 함수 (내보내지 않음: 화면 구현 파일들이 함께 씀)
namespace LostArkMultiTool::Views::InfusionCalculatorViewParts
{
    // ===== 표 =====
    // 열 너비 = 그 열에 나올 수 있는 가장 긴 글자(머리글 13 · 칸 14 DIP, 맑은 고딕) + 칸 여백 20 + 반올림 1 (카드가 더 넓으면 같은 비율로 늘어남)
    inline constexpr std::array<float, 7> PHASE_WEIGHTS{ 116.0f, 152.0f, 92.0f, 79.0f, 72.0f, 64.0f, 79.0f };   // 위상 표 ("이미 목표 위상" 94 · "20,000 (남은 19,000)" 130 · 머리글 70 · 57 · "4,009.0" 48 · "1,121" 40 · "누적 평균" 57)
    inline constexpr float COST_NAME_WEIGHT{ 172.0f };           // 비용 표 항목 열 ("마력 제어기 (거래 불가)" 굵게 151)
    inline constexpr float COST_VALUE_WEIGHT{ 160.0f };          // 비용 표 값 열: 수동 2열 ("평균 4,009.0번째 주입" 139)
    inline constexpr float COST_GROUP_VALUE_WEIGHT{ 116.0f };    // 비용 표 값 열: 캐릭터 3열 ("999,999,999 G" 굵게 95 · "659,590,497개" 94)
    inline constexpr std::size_t COST_GROUP_VALUE_COUNT{ 3 };    // 캐릭터 값 열 수 (보구 · 장신구 · 합계)
    inline constexpr std::array<float, 9> PART_WEIGHTS{ 64.0f, 105.0f, 76.0f, 328.0f, 64.0f, 98.0f, 99.0f, 100.0f, 100.0f };   // 부위 표 (칩 "포함" 62 · "장신구 합 (6)" 84 · "10 → 11" 54 · 서포터 옵션 3줄 307 · 칩 "달성" 62 · "1,234.5만회" 76 · "1,234.5만 G" 77 · "9,999,999개" 78)
    inline constexpr float PART_WRAPPED_LINES_WEIGHT{ 124.0f };   // 지금 마력 주입 열: 한 칸에 세 줄로 나눌 때 ("스피지원 최하급" 103)
    inline constexpr std::size_t PART_LINES_COLUMN{ 3 };    // 부위 표 지금 3줄 열
    inline constexpr std::array<float, 4> VALUE_WEIGHTS{ 205.0f, 83.0f, 83.0f, 83.0f };                // 수치 표 ("위상 기본 효과 (기본 공격력)" 굵게 184 · "+10.70%" 굵게 59, 합 454 → 아래 안내 434도 카드 470에 들어감)

    // 지금 3줄 열을 세 줄로 나눈 부위 표 열 너비
    [[nodiscard]] constexpr std::array<float, 9> GetWrappedPartWeights() noexcept
    {
        std::array<float, 9> weights{ PART_WEIGHTS };                      // 원래 너비
        weights[PART_LINES_COLUMN] = PART_WRAPPED_LINES_WEIGHT;            // 3줄 열만 좁게
        return weights;   // 좁은 열 너비
    }

    inline constexpr std::array<float, 9> PART_WRAPPED_WEIGHTS{ GetWrappedPartWeights() };   // 부위 표 좁은 열 너비
}
