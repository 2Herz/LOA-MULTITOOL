export module LostArkMultiTool.Views.InfusionCalculatorView;  // 마력 주입 계산기 화면 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.Input;     // 입력 모듈 가져오기
import LostArkMultiTool.Core.Platform;  // 플랫폼 모듈 가져오기 (입력 칸 IME)
import LostArkMultiTool.Core.Renderer;  // 렌더러 모듈 가져오기
import LostArkMultiTool.Views.UI.Button;       // 버튼 부품 가져오기
import LostArkMultiTool.Views.UI.CheckBox;     // 체크 상자 부품 가져오기
import LostArkMultiTool.Views.UI.ComboBox;     // 목록 고르기 부품 가져오기
import LostArkMultiTool.Views.UI.ControlHost;  // 부품 호스트 가져오기
import LostArkMultiTool.Views.UI.Grid;         // 표 부품 가져오기
import LostArkMultiTool.Views.UI.Label;        // 글자 부품 가져오기
import LostArkMultiTool.Views.UI.TextBox;      // 입력 칸 부품 가져오기

export namespace LostArkMultiTool::Views  // 화면 네임스페이스 내보내기 시작
{
    inline constexpr std::size_t INFUSION_KIND_BOX_COUNT{ 7 };   // 옵션 종류 체크 상자 수 (확률표 순서 = InfusionData::OPTION_KIND_COUNT)
    inline constexpr std::size_t INFUSION_SUPPORT_BOX_COUNT{ 2 };   // 서포터일 때 바꿔 보여 줄 상자 수 (스킬 위력 지원 · 스킬 피해 지원)

    // 결과 통계 카드 (맨 위 결과 막대)
    enum class InfusionStat : std::size_t
    {
        STAT_PHASE,        // 목표 위상까지 평균 · 천장
        STAT_CHANCE,       // 옵션 주입 1회 성공 확률
        STAT_INFUSION,     // 옵션 평균 주입 · 50% · 90%
        STAT_GOLD,         // 총 골드
        STAT_CONTROLLER,   // 마력 제어기
        STAT_COUNT         // 카드 수 (끝 표식)
    };
    inline constexpr std::size_t INFUSION_STAT_COUNT{ static_cast<std::size_t>(InfusionStat::STAT_COUNT) };   // 통계 카드 수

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
        std::wstring m_ownedRelic;         // 보유 보구 제어기 칸 (비우면 0)
        std::wstring m_ownedAccessory;     // 보유 장신구 제어기 칸 (비우면 0)
        bool m_isSupporter{};              // 서포터 (지원 옵션 이름)
        bool m_useCharacter{};             // 조회한 캐릭터 부위 기준으로 계산 (끄면 수동 입력)
    };

    // 통계 카드 하나의 글자
    struct InfusionStatText
    {
        std::wstring m_label;   // 카드 이름 (비우면 기본 이름)
        std::wstring m_value;   // 큰 값
        std::wstring m_sub;     // 오른쪽 작은 글자
        bool m_isCaution{};     // 작은 글자를 주의 색으로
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
        bool m_isTotal{};             // 합계 행 (굵게 · 머리글 바탕)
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

    // 마력 주입 계산기 화면 구성
    // 위: 입력 카드 (캐릭터 조회 줄 / 부위 · 위상 줄 / 옵션 종류 줄 / 등급 · 줄 수 · 변성 · 제어기 · 시세 줄)
    // 가운데: 결과 통계 카드 5장 + 안내 · 경고 한 줄
    // 아래: 넓은 창 = 왼쪽 (수동 위상 구간 · 캐릭터 부위 표) + 그 아래 달성 시 수치 | 오른쪽 비용 · 기간
    //       좁은 창 = 첫 표가 한 줄 전체, 그 아래 비용 · 기간 | 달성 시 수치 (창보다 길면 휠로 화면 전체를 스크롤)
    // 부품 배치 · 표시 형식만 알고, 계산 · 저장 · 시세는 InfusionCalculatorManager가 맡음
    class InfusionCalculatorView
    {
    public:
        // kindNames · supportNames: 체크 상자 글자 (확률표 순서 7개 · 지원 옵션 2개, 매니저가 CombatPhaseData 이름으로 만들어 넘김)
        InfusionCalculatorView(Core::Platform& platform, const std::array<std::wstring, INFUSION_KIND_BOX_COUNT>& kindNames,
            const std::array<std::wstring, INFUSION_SUPPORT_BOX_COUNT>& supportNames);
        ~InfusionCalculatorView();  // 소멸자

        InfusionCalculatorView(const InfusionCalculatorView&) = delete;             // 복사 생성 금지 (부품 참조 보유)
        InfusionCalculatorView& operator=(const InfusionCalculatorView&) = delete;  // 복사 대입 금지

        // ===== 사용자 동작 알림 (InfusionCalculatorManager가 연결) =====
        void SetOnInputChanged(std::function<void()> onInputChanged);   // 입력이 바뀜 (글자 · 체크 · 목록)
        void SetOnGroupChanged(std::function<void()> onGroupChanged);   // 부위 종류가 바뀜 (부위 수 기본값을 바꿀 때)
        void SetOnRefreshPrice(std::function<void()> onRefreshPrice);   // [시세 갱신] 버튼
        void SetOnLookup(std::function<void(const std::wstring& characterName)> onLookup);   // [조회] 버튼 · 이름 칸 Enter
        void SetOnPartClicked(std::function<void(std::size_t row)> onPartClicked);          // 부위 표의 선택 칸을 누름 (포함 ↔ 제외)

        // ===== 캐릭터 조회 =====
        void SetCharacterName(std::wstring name);                 // 이름 칸 채우기 (저장된 마지막 조회 이름)
        void SetLookupBusy(bool isBusy);                          // 조회 중이면 버튼을 "조회 중..."으로 잠금
        void SetLookupStatus(std::wstring text, bool isError);    // 조회 줄 오른쪽 상태 글자 (오류면 빨간색)
        void SetCharacterMode(bool isAvailable, bool isOn);       // 캐릭터 기준 계산 (조회 성공 = 사용 가능, 켜면 수동 입력 칸 잠금 · 부위 표 표시)

        // ===== 입력 =====
        [[nodiscard]] InfusionInputState GetInput() const;   // 지금 입력 상태
        void SetInput(const InfusionInputState& input);      // 코드에서 입력 채우기 (알림 없음)
        void SetPartCountText(std::wstring text);            // 부위 수 칸만 바꿈 (알림 없음)

        // ===== 시세 · 머리말 =====
        void SetPriceText(std::wstring text, bool isMissing);   // 시세 줄 (시세 없으면 주의 색)
        void SetRefreshBusy(bool isBusy);                       // 시세 갱신 중이면 버튼 잠금
        void SetSetupSummary(std::wstring text);                // 입력 카드 머리말 오른쪽 요약

        // ===== 결과 =====
        void ShowStats(const std::array<InfusionStatText, INFUSION_STAT_COUNT>& stats);   // 통계 카드 (이름이 비면 기본 이름)
        void SetNotice(std::wstring text, bool isWarning);       // 안내 · 경고 한 줄 (경고면 주의 색)
        void ShowPhaseRows(const std::vector<InfusionPhaseRow>& rows, std::wstring footer);   // 위상 구간 표 + 아래 안내
        void ShowCostRows(const std::vector<InfusionCostRow>& rows, const std::vector<std::wstring>& valueHeaders, std::wstring footer);   // 비용 표 (값 열 머리글) + 아래 안내
        void ShowPartRows(const std::vector<InfusionPartRow>& rows, std::wstring title, std::wstring footer);   // 캐릭터 부위 표 (카드 제목에 캐릭터) + 아래 안내
        void ShowValueRows(const std::vector<InfusionValueRow>& rows, std::wstring title, std::wstring linesHeader, std::wstring footer);   // 달성 시 수치 표 (카드 제목에 위상) + 아래 안내

        // ===== 프레임 =====
        void Update(double deltaSeconds);  // 프레임 갱신
        void Render(Core::Renderer& renderer, const Core::RectF& contentArea);  // 화면 그리기
        [[nodiscard]] bool HandleInput(const Core::InputEvent& event);  // 입력 처리 (처리했으면 true)
        [[nodiscard]] Core::CursorShape GetCursor() const noexcept;     // 마우스 커서 모양
        void SuspendFocus();   // 다른 탭 · 대화상자로 입력을 넘길 때
        void RestoreFocus();   // 입력 포커스 복원

    private:
        // 카드 (피그마 머리말: 영문 소제목 + 제목, 아래 안내 줄)
        struct Panel
        {
            Core::RectF m_bounds;     // 카드 영역
            std::wstring m_eyebrow;   // 영문 소제목
            std::wstring m_title;     // 제목
            std::wstring m_footer;    // 아래 안내 줄 (비면 없음)
        };

        void Layout(const Core::RectF& contentArea);                       // 전체 배치 계산 + 스크롤 범위 맞추기
        [[nodiscard]] float PlaceContent(const Core::RectF& contentArea);  // 지금 스크롤 위치로 모두 놓기 → 내용 전체 높이
        void PlaceSetup(float left, float top, float right);               // 입력 카드 (자리가 모자라면 다음 줄로)
        [[nodiscard]] float PlaceStats(float left, float top, float right);   // 통계 카드 (5장 또는 3장 + 2장) → 아래 끝
        [[nodiscard]] float PlaceBody(float left, float top, float right);    // 표 카드 (두 단 또는 쌓기) → 아래 끝
        [[nodiscard]] Core::RectF LayoutPanel(Panel& panel, const Core::RectF& bounds) const;   // 머리말 · 안내 줄 자리를 뺀 안쪽 영역
        void RenderPanels(Core::Renderer& renderer) const;   // 카드 · 머리말 · 안내 줄 그리기
        void RenderStats(Core::Renderer& renderer) const;    // 통계 카드 그리기
        void RenderScrollThumb(Core::Renderer& renderer) const;   // 화면 스크롤 막대 그리기
        void NotifyInputChanged();                           // 입력 변경 알림 (코드에서 채우는 중이면 무시)
        void SyncSupporterBoxes();                           // 서포터 체크에 맞춰 스킬 위력 · 스킬 피해 상자 바꿔 보이기
        void RequestLookup();                                // 이름 칸 글자를 확정해서 조회 알림

        UI::ControlHost m_host;   // 부품 호스트 (부품 소유 · 포커스 관리)

        // 부품은 m_host가 소유 (선언 순서 = 생성 순서 = Tab 이동 순서)
        UI::Label& m_nameLabel;           // "캐릭터" 이름표
        UI::TextBox& m_nameBox;           // 캐릭터 이름 칸
        UI::Button& m_lookupButton;       // [조회]
        UI::CheckBox& m_characterModeBox; // 조회한 캐릭터 기준 계산
        UI::Label& m_lookupStatusLabel;   // 조회 상태 글자
        UI::Label& m_groupLabel;          // "부위" 이름표
        UI::ComboBox& m_groupBox;         // 보구 · 장신구
        UI::Label& m_partLabel;           // "부위 수" 이름표
        UI::TextBox& m_partBox;           // 부위 수 칸
        UI::Label& m_currentLabel;        // "현재 위상" 이름표
        UI::TextBox& m_currentBox;        // 현재 위상 칸
        UI::Label& m_expLabel;            // "경험치" 이름표
        UI::TextBox& m_expBox;            // 현재 경험치 칸
        UI::Label& m_targetLabel;         // "목표 위상" 이름표
        UI::TextBox& m_targetBox;         // 목표 위상 칸
        UI::CheckBox& m_supporterBox;     // 서포터 (지원 옵션 이름)
        UI::Label& m_kindLabel;           // "노릴 옵션" 이름표
        std::array<UI::CheckBox*, INFUSION_KIND_BOX_COUNT> m_kindBoxes;          // 옵션 종류 상자 (딜러 이름, m_host 소유)
        std::array<UI::CheckBox*, INFUSION_SUPPORT_BOX_COUNT> m_supportBoxes;    // 서포터 이름 상자 (스킬 위력 지원 · 스킬 피해 지원, m_host 소유)
        UI::Label& m_gradeLabel;          // "최소 등급" 이름표
        UI::ComboBox& m_gradeBox;         // 최상급 · 상급 이상 …
        UI::Label& m_lineLabel;           // "줄 수" 이름표
        UI::ComboBox& m_lineBox;          // 1줄 이상 · 2줄 이상 · 3줄
        UI::CheckBox& m_transmuteBox;     // 변성 사용
        UI::Label& m_ownedLabel;          // "보유 제어기 보구" 이름표
        UI::TextBox& m_ownedBox;          // 보유 보구 제어기 칸
        UI::Label& m_ownedAccessoryLabel; // "장신구" 이름표
        UI::TextBox& m_ownedAccessoryBox; // 보유 장신구 제어기 칸
        UI::Button& m_refreshButton;      // [시세 갱신]
        UI::Label& m_priceLabel;          // 마력핵 시세 글자
        UI::Label& m_summaryLabel;        // 입력 카드 머리말 오른쪽 요약
        UI::Label& m_noticeLabel;         // 통계 카드 아래 안내 · 경고 한 줄
        UI::Grid& m_phaseGrid;            // 위상 구간 표
        UI::Grid& m_costGrid;             // 비용 · 기간 표
        UI::Grid& m_valueGrid;            // 달성 시 수치 표
        UI::Grid& m_partGrid;             // 캐릭터 부위 표 (캐릭터 기준일 때 위상 표 자리에)

        Panel m_setupPanel;               // 입력 카드
        Panel m_phasePanel;               // 위상 구간 카드
        Panel m_costPanel;                // 비용 · 기간 카드
        Panel m_valuePanel;               // 달성 시 수치 카드
        Panel m_partPanel;                // 캐릭터 부위 카드
        std::array<Core::RectF, INFUSION_STAT_COUNT> m_statBounds{};          // 통계 카드 영역
        std::array<InfusionStatText, INFUSION_STAT_COUNT> m_stats{};           // 통계 카드 글자
        bool m_isCharacterMode{};         // 캐릭터 기준 계산 중 (부위 표 · 수동 입력 칸 잠금)
        Core::RectF m_layoutArea;         // 배치 영역
        bool m_hasLayout{};               // 배치를 계산했는지
        float m_scrollOffset{};           // 화면을 내린 높이 (DIP)
        float m_maxScroll{};              // 내릴 수 있는 최대 높이 (0 = 다 보임)
        bool m_isApplyingInput{};         // 코드에서 입력을 채우는 중 (알림 막기)

        std::function<void()> m_onInputChanged;   // 입력 변경 알림
        std::function<void()> m_onGroupChanged;   // 부위 종류 변경 알림
        std::function<void()> m_onRefreshPrice;   // 시세 갱신 알림
        std::function<void(const std::wstring&)> m_onLookup;   // 조회 알림
        std::function<void(std::size_t)> m_onPartClicked;      // 부위 선택 칸 알림
    };
}
