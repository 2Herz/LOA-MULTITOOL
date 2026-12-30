export module LostArkMultiTool.Views.CombatSimulatorView;  // 전투력 시뮬레이터 화면 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.Input;  // 입력 모듈 가져오기
import LostArkMultiTool.Core.Platform;  // 플랫폼 모듈 가져오기
import LostArkMultiTool.Core.Renderer;  // 렌더러 모듈 가져오기
import LostArkMultiTool.Views.FinderViewBase;  // 부품 묶음 · 프레임 전달 · 세로 스크롤 공통 바탕 가져오기
import LostArkMultiTool.Views.UI.Button;  // 버튼 부품 가져오기
import LostArkMultiTool.Views.UI.ComboBox;  // 선택 상자 부품 가져오기
import LostArkMultiTool.Views.UI.Grid;  // 표 부품 가져오기
import LostArkMultiTool.Views.UI.Label;  // 글자 상자 부품 가져오기
import LostArkMultiTool.Views.UI.TextBox;  // 입력 상자 부품 가져오기

export namespace LostArkMultiTool::Views  // 화면 네임스페이스 내보내기 시작
{
    // 장비 표 열 (매니저가 고친 칸을 구분할 때 사용)
    // 2부 화면: 부위 | 아이템 | 슬롯 재련 | 현재 위상 | 목표 위상 | 목표 연마 (열 이름은 1부 그대로 두고 쓰임새만 바꿈)
    enum class CombatGearColumn : std::size_t
    {
        COLUMN_PART,  // 부위 열
        COLUMN_ITEM,  // 장비 이름 열
        COLUMN_CURRENT_ENHANCEMENT,  // 2부: 슬롯 재련 단계 (읽기 전용, 계산 제외)
        COLUMN_CURRENT_ADVANCED,  // 2부: 현재 위상 (읽기 전용)
        COLUMN_TARGET_ENHANCEMENT,    // 2부: 목표 위상 (마력 주입 부위만 직접 입력)
        COLUMN_TARGET_ADVANCED,       // 2부: 목표 연마 단계 (직접 입력, m_isTargetAdvancedEditable이 거짓이면 읽기 전용 모양)
        COLUMN_COUNT  // 열 개수 (끝 표식)
    };

    // 장비 표 한 행 (글자는 매니저가 만들어 넘김, 칸 쓰임새는 CombatGearColumn 주석과 같음)
    struct CombatGearRow
    {
        std::wstring m_partName;  // 부위 이름
        std::wstring m_itemName;                 // 장비 이름 (없으면 "-")
        std::string m_gradeName;                 // 등급 글자색 ("유물" · "고대" · "에스더", UTF-8)
        std::wstring m_currentEnhancement;  // 2부: 슬롯 재련 글자
        std::wstring m_currentAdvanced;  // 2부: 현재 위상 글자
        std::wstring m_targetEnhancement;  // 2부: 목표 위상 글자
        std::wstring m_targetAdvanced;  // 2부: 연마 단계 글자 ("3단계", 바뀌었으면 "3 → 5")
        bool m_isTargetEditable{};               // 목표 칸 입력 가능 (2부: 위상이 있는 마력 주입 부위만)
        bool m_isTargetAdvancedEditable{};       // 마지막 칸 입력 가능 (2부: 기본 효과를 읽은 부위)
        bool m_hasChange{};                      // 목표가 현재와 다름 (목표 칸 강조)
        std::wstring m_targetAdvancedEdit;       // 2부: 연마 칸 편집을 시작할 때 채울 숫자 (목표 단계)
        bool m_hasAdvancedChange{};              // 2부: 목표 연마가 현재와 다름 (연마 칸만 강조)
        std::vector<std::wstring> m_gradeChoices;       // 2부: 목표 등급 선택지 (GEAR_GRADE_OPTIONS 순서, 잠긴 부위면 빈 목록)
        std::optional<std::size_t> m_selectedGrade;     // 2부: 목표 등급이 선택지 중 몇 번째인지
        std::wstring m_gradeHint;                       // 2부: 이 행을 골랐을 때 등급 선택 상자 옆 안내 (비어 있으면 기본 안내)
        bool m_hasGradeChange{};                        // 2부: 목표 등급이 현재와 다름 (아이템 칸 강조)
    };

    // 보석 표 열
    enum class CombatGemColumn : std::size_t
    {
        COLUMN_SLOT,  // 보석 칸 번호 열
        COLUMN_KIND,  // 보석 종류 열
        COLUMN_CURRENT_LEVEL,  // 현재 레벨 열
        COLUMN_TARGET_LEVEL,          // 직접 입력 (1 ~ 10)
        COLUMN_COUNT  // 열 개수 (끝 표식)
    };

    // 보석 표 한 행
    struct CombatGemRow
    {
        std::wstring m_slot;                     // "1" ~ "11"
        std::wstring m_kind;                     // "겁화" · "작열" (모르면 "-")
        std::wstring m_currentLevel;  // 현재 레벨 글자
        std::wstring m_targetLevel;  // 목표 레벨 글자
        bool m_hasChange{};                      // 목표가 현재와 다름 (목표 칸 강조)
    };

    // 목록형 카드 (이름은 1부 그대로, 2부 화면에서는 쓰임새가 바뀜)
    enum class CombatCard : std::size_t
    {
        CARD_ACCESSORY,  // 2부: 마력 주입 효과 카드 (1부: 악세서리)
        CARD_ARK_GRID,  // 2부: 연마 효과 카드 (1부: 아크 그리드)
        CARD_BRACELET,  // 2부: 계산 제외 카드 (맨 아래, 1부: 팔찌 · 스톤 · 각인서)
        CARD_PASSIVE,  // 2부: 계산 내역 카드 (각인 · 아크 그리드 카드 아래, 1부: 아크 패시브 · 아바타)
        CARD_ENGRAVING,  // 2부: 각인 · 아크 그리드 카드 (연마 효과 카드 옆 · 아래)
        CARD_COUNT  // 카드 개수 (끝 표식)
    };

    // 목록 행의 편집 방식
    enum class CombatRowKind
    {
        ROW_HEADER,    // 구분 제목 (편집 없음)
        ROW_NUMBER,    // 목표 칸에 숫자를 직접 입력
        ROW_CHOICE,    // 행을 고르면 위 선택 상자에 선택지가 나옴
        ROW_INFO       // 읽기 전용 안내 행 (일반 글자 모양, 편집 없음 · 2부 계산 제외 · 계산 내역 카드)
    };

    // 목록형 카드의 한 행 (글자는 매니저가 만들어 넘김)
    struct CombatListRow
    {
        std::wstring m_label;  // 행 이름
        std::wstring m_current;  // 현재 값 글자
        std::wstring m_target;  // 목표 값 글자
        CombatRowKind m_kind{ CombatRowKind::ROW_HEADER };
        std::vector<std::wstring> m_choices;          // ROW_CHOICE의 선택지
        std::optional<std::size_t> m_selectedChoice;  // 목표가 선택지 중 몇 번째인지
        bool m_hasChange{};                           // 목표가 현재와 다름 (목표 칸 강조)
    };

    // 골드당 전투력 순위 표 열
    enum class CombatEfficiencyColumn : std::size_t
    {
        COLUMN_RANK,        // 순위
        COLUMN_NAME,        // 올릴 것
        COLUMN_GAIN,        // 전투력 (오르는 %)
        COLUMN_GOLD,        // 드는 골드
        COLUMN_PER_PERCENT, // 전투력 1%당 골드
        COLUMN_COUNT        // 열 개수 (끝 표식)
    };
    inline constexpr std::size_t EFFICIENCY_COLUMN_COUNT{ static_cast<std::size_t>(CombatEfficiencyColumn::COLUMN_COUNT) };  // 순위 표 열 개수

    // 골드당 전투력 순위 표 한 행 (글자는 매니저가 만들어 넘김)
    struct CombatEfficiencyRow
    {
        std::wstring m_rank;             // "1" (시세를 모르면 "-")
        std::wstring m_name;             // 한 줄 이름 "피해 보석 8 → 9 ×4"
        std::wstring m_shortName;        // 카드가 좁을 때 두 줄 이름 "피해 보석 ×4\n8 → 9"
        std::wstring m_kpiName;          // 히어로 띠의 짧은 이름 "피해 보석 8 → 9" (개수 · 귀속은 표에서)
        std::wstring m_gain;             // "+0.46%"
        std::wstring m_gold;             // "54.7만"
        std::wstring m_goldPerPercent;   // "118만" · "이득" · "시세 없음"
        bool m_isProfit{};               // 골드 차이가 0 이하 (강조색)
        bool m_isPriceMissing{};         // 시세를 모름 (흐린 색)
    };

    // 결과 글자 (2부: 현재 = 실제 전투력(API), 예상 = 실제 × 배율 추정, m_factors = 추정 기준 + 요소별 배율)
    struct CombatResultText
    {
        std::wstring m_currentPower;             // KPI 실제 전투력 "1,234.56"
        std::wstring m_predictedPower;           // 히어로 큰 값 "1,300.00" (전투력 정보가 없으면 "×1.0300", 조회 전이면 "아직 조회 전")
        std::wstring m_predictedLabel;           // 히어로 이름 (비어 있으면 "예상 전투력 (추정)", 배율만 보일 때 "예상 배율 (추정)")
        std::wstring m_heroSub;                  // 히어로 설명 "지금 1,234.56 → +5.30%" (조회 전이면 다음에 할 일)
        std::wstring m_change;                   // KPI 증감 "+65.44" (전투력 정보가 없으면 "+3.00%")
        std::wstring m_changeSub;                // KPI 증감 설명 "+5.30%" (전투력 정보가 없으면 그 안내)
        bool m_isUp{};  // 예상 전투력이 현재보다 높은지
        bool m_isDown{};  // 예상 전투력이 현재보다 낮은지
        std::wstring m_itemLevel;                // KPI 아이템 레벨 "1,764.17"
        std::wstring m_factors;                  // "추정 · … 배율  공격력 ×1.0300 · 보석 피해 ×1.0100" (조회 전이면 비움)
        std::wstring m_note;                     // 안내 문구 뒤에 덧붙일 추가 안내 (비어 있으면 없음)
        bool m_hasResult{};                      // 조회했는지 (거짓이면 히어로 값을 흐리게)
    };

    // 전투력 시뮬레이터 화면 구성 (상황판)
    // 위에서부터: 입력 줄 (캐릭터 · 조회 · 모든 보석 목표 · 상태) → 히어로 띠 → 배율 내역 한 줄
    //   → 골드당 전투력 순위(가장 크게) | 보석 · 기량 → 장비 | 연마 효과 → 마력 주입 효과 | 각인 · 아크 그리드 → 계산 내역 → 계산 제외 → 추정 안내
    //   두 칸이 안 들어가는 창이면 카드를 한 줄에 하나씩 쌓음, 창보다 길면 휠로 화면 전체를 스크롤
    // 부품 배치 · 표시 형식만 알고, 조회 · 계산 · 저장은 CombatSimulatorManager가 맡음
    // 프레임 갱신 · 입력 · 포커스 · 스크롤은 FinderViewBase가 맡음
    class CombatSimulatorView : public FinderViewBase
    {
    public:
        explicit CombatSimulatorView(Core::Platform& platform);  // 생성자: 플랫폼으로 부품을 만들어 배치
        ~CombatSimulatorView() override;  // 소멸자 (복사 금지는 바탕 클래스가 맡음)

        // ===== 사용자 동작 알림 (CombatSimulatorManager가 연결) =====
        void SetOnSearch(std::function<void(const std::wstring& characterName)> onSearch);  // 조회 요청 알림 연결
        void SetOnGearCellEdited(std::function<void(std::size_t row, CombatGearColumn column, const std::wstring& text)> onGearCellEdited);  // 장비 칸 편집 알림 연결
        void SetOnGearGradeSelected(std::function<void(std::size_t row, std::size_t gradeIndex)> onGearGradeSelected);  // 장비 목표 등급 선택 알림 연결
        void SetOnGearRowSelected(std::function<void(std::size_t row)> onGearRowSelected);  // 장비 표 행 선택 알림 연결
        void SetOnQualityChanged(std::function<void(const std::wstring& text)> onQualityChanged);  // 무기 품질 변경 알림 연결
        void SetOnGemTargetSelected(std::function<void(std::size_t index)> onGemTargetSelected);  // 보석 목표 선택 알림 연결
        void SetOnGemCellEdited(std::function<void(std::size_t row, const std::wstring& text)> onGemCellEdited);   // 목표 레벨 칸만
        void SetOnCardEdited(std::function<void(CombatCard card, std::size_t row, const std::wstring& text)> onCardEdited);   // 숫자 입력 또는 선택한 선택지 글자
        void SetOnPriceRefresh(std::function<void()> onPriceRefresh);  // 순위 카드의 [시세 갱신] 알림 연결

        // ===== 입력 줄 =====
        void SetCharacterName(std::wstring name);  // 캐릭터 이름 입력 칸 설정
        void SetSearchBusy(bool isBusy);  // 조회 중 표시 설정 (버튼 · 입력 잠금)
        void SetStatusText(std::wstring text, bool isError);  // 상태 글자 설정 (오류면 빨간색)

        // ===== 장비 · 품질 · 보석 =====
        void ShowGears(const std::vector<CombatGearRow>& rows);  // 장비 표 채우기
        void SetQualityText(std::wstring currentText);     // 2부: "기량 (계산 제외)  현재" (1부 무기 품질 칸 자리, 옆 칸은 현재 값 · 잠금)
        void SetQualityTarget(std::wstring text);          // 코드에서 바꿈 (알림 없음)
        void SetQualityEnabled(bool isEnabled) noexcept;   // 조회 전이면 비활성
        void SetGemText(std::wstring text);                // "보석 11개 · 10레벨 5개 · 9레벨 6개"
        void SetGemTargetItems(std::vector<std::wstring> items);  // 보석 전체 목표 선택지 설정
        void SetGemTargetIndex(std::size_t index);         // 코드에서 바꿈 (알림 없음)
        void SetGemTargetEnabled(bool isEnabled) noexcept;  // 보석 전체 목표 선택 상자 활성 여부 설정
        void ShowGems(const std::vector<CombatGemRow>& rows);   // 보석 하나씩 목표 레벨 (모든 보석 목표 뒤에 개별로 덮어씀)

        // ===== 목록형 카드 =====
        void ShowCard(CombatCard card, std::vector<CombatListRow> rows);  // 목록형 카드 채우기

        // ===== 골드당 전투력 순위 카드 =====
        void ShowEfficiency(std::vector<CombatEfficiencyRow> rows, std::wstring emptyTitle, std::wstring emptyHint);  // 순위 표 채우기 (행이 없으면 빈 상태 문구)
        void SetEfficiencyNote(std::wstring text, bool isError);  // 카드 안내 줄 (두 줄까지, 오류면 빨간색)
        void SetPriceRefresh(bool isBusy, bool isEnabled);  // [시세 갱신] 버튼 상태 (조회 중이면 "갱신 중..." · 잠금)

        // ===== 결과 =====
        void ShowResult(CombatResultText result);  // 히어로 · KPI · 배율 내역 · 안내 문구 채우기

        // ===== 프레임 =====
        void Render(Core::Renderer& renderer, const Core::RectF& contentArea) override;  // 화면 그리기

    private:  // 비공개 멤버 시작
        // 카드 하나 (바탕 + 제목 + 오른쪽 안내)
        struct Panel
        {
            Core::RectF m_bounds;  // 카드 영역
            std::wstring m_title;  // 카드 제목
            std::wstring m_hint;   // 제목 오른쪽 작은 안내
        };

        // 목록형 카드 하나 (고치는 카드 = 선택 상자 + 선택한 행 안내 + 표, 읽기 전용 카드 = 표만)
        struct ListCard
        {
            Panel m_panel;  // 카드 제목 상자
            UI::ComboBox* m_combo{};  // 선택 상자
            UI::Label* m_hint{};  // 선택한 행 안내
            UI::Grid* m_grid{};  // 행 표
            std::vector<CombatListRow> m_rows;  // 행 목록
            std::wstring m_emptyText;  // 표 대신 가운데에 보여 줄 안내 (비어 있으면 표를 보임)
            bool m_isReadOnly{};  // 읽기 전용 카드 (계산 내역 · 계산 제외: 긴 글자를 줄바꿈해서 전부 보여 줌)
            float m_filledWidth{};  // 읽기 전용 표를 마지막으로 채운 너비 (0 = 다시 채워야 함)
        };

        using EfficiencyWidths = std::array<float, EFFICIENCY_COLUMN_COUNT>;  // 순위 표 열 너비 (DIP)

        // ===== 부품 준비 (생성자에서 한 번) =====
        void SetupGear();  // 장비 표 · 목표 등급
        void SetupGems();  // 무기 품질 · 보석 표 · 보석 목표
        void SetupCards(Core::Platform& platform);  // 목록형 카드 부품 만들기 (추가 순서 = Tab 순서)

        // ===== 배치 =====
        [[nodiscard]] float PlacePage(Core::RectF area, float viewHeight) override;  // 전체 놓기 → 마지막 내용의 아래쪽 y
        void PlaceInputs(Core::RectF& area);  // 입력 줄 놓기 (area는 쓴 만큼 줄어듦)
        [[nodiscard]] float GetTextHeight(const UI::Label& label, float width, float minHeight) const;  // 여러 줄 글자가 다 들어가는 높이
        [[nodiscard]] float GetRankHeight(float width);  // 순위 카드 높이 (그 너비로 표를 채운 뒤)
        [[nodiscard]] float GetGemHeight(float width) const;  // 보석 카드 높이
        [[nodiscard]] float GetGearHeight() const;  // 장비 카드 높이 (모든 부위가 보임)
        [[nodiscard]] float GetListHeight(ListCard& card, float width);  // 목록형 카드 높이
        void PlaceRankCard(const Core::RectF& bounds);  // 순위 카드 놓기
        void PlaceGemCard(const Core::RectF& bounds);  // 보석 카드 놓기
        void PlaceGearCard(const Core::RectF& bounds);  // 장비 카드 놓기
        void PlaceListCard(ListCard& card, const Core::RectF& bounds);  // 목록형 카드 놓기

        // ===== 표 채우기 =====
        void FillEfficiencyGrid(float gridWidth);  // 순위 표 열 너비 맞춤 + 칸 채우기 (내용 · 너비가 바뀌었을 때만)
        [[nodiscard]] EfficiencyWidths MeasureEfficiency(bool isShort) const;  // 글자가 잘리지 않는 열 너비 (실제 글자 폭)
        void FillReadOnlyGrid(ListCard& card, float gridWidth);  // 읽기 전용 표: 열 너비 맞춤 + 긴 글자 줄바꿈 (내용 · 너비가 바뀌었을 때만)
        void SyncGearGrade();                         // 장비 표에서 고른 행에 맞춰 등급 선택 상자 · 안내 갱신
        void OnGearGradeChoice();                     // 등급 선택 상자에서 고름
        void OnGearRowChanged();  // 장비 표에서 다른 행을 고름 → 등급 선택 상자 갱신 · 알림
        void SyncCardEditor(std::size_t cardIndex);   // 선택한 행에 맞춰 선택 상자 · 안내 갱신
        void OnCardChoice(std::size_t cardIndex);     // 선택 상자에서 고름

        // ===== 그리기 =====
        void RenderHero(Core::Renderer& renderer) const;   // 히어로 띠
        void RenderCards(Core::Renderer& renderer) const;  // 카드 바탕 · 제목 · 빈 안내
        void RequestSearch();  // 조회 요청 보내기

        // 부품은 m_host(FinderViewBase)가 소유 (참조는 배치 · 값 설정용, 추가 순서 = Tab 이동 순서)
        UI::TextBox& m_nameBox;  // 이름 입력 칸
        UI::Button& m_searchButton;  // 조회 버튼
        UI::ComboBox& m_gemTargetBox;  // 보석 전체 목표 선택 상자
        UI::Label& m_statusLabel;  // 상태 글자
        UI::Label& m_factorLabel;  // 배율 내역 글자
        UI::Button& m_priceButton;  // 순위 카드의 시세 갱신 버튼
        UI::Label& m_efficiencyNote;  // 순위 카드 안내 줄
        UI::Grid& m_efficiencyGrid;  // 순위 표
        UI::Label& m_gemLabel;  // 보석 요약 글자
        UI::Label& m_qualityLabel;  // 기량 안내 글자 (1부 무기 품질 칸 자리)
        UI::TextBox& m_qualityBox;  // 기량 칸 (잠금)
        UI::Grid& m_gemGrid;  // 보석 표
        UI::ComboBox& m_gearGradeBox;  // 고른 장비 행의 목표 등급 선택 상자
        UI::Label& m_gearGradeHint;  // 등급 선택 상자 옆 안내
        UI::Grid& m_gearGrid;  // 장비 표
        std::array<ListCard, static_cast<std::size_t>(CombatCard::CARD_COUNT)> m_cards;  // 목록형 카드 배열
        UI::Label& m_noteLabel;  // 추정 안내 글자

        // 마지막 배치 (Render에서 이름 · 띠 · 카드를 그림)
        Core::RectF m_nameLabelBounds;  // "캐릭터 이름" 이름 자리
        Core::RectF m_gemTargetLabelBounds;  // "모든 보석 목표 레벨" 이름 자리
        Core::RectF m_heroBounds;  // 히어로 띠
        Core::RectF m_rankEmptyBounds;  // 순위가 없을 때 안내 자리
        Panel m_rankPanel;  // 골드당 전투력 순위 카드
        Panel m_gemPanel;   // 보석 · 기량 카드
        Panel m_gearPanel;  // 장비 카드

        std::vector<CombatGearRow> m_gearRows;  // 장비 표 행 목록 (고른 행의 등급 선택지를 찾을 때 사용)
        CombatResultText m_result;  // 히어로 · KPI 글자
        std::vector<CombatEfficiencyRow> m_efficiencyRows;  // 순위 행 목록
        std::wstring m_efficiencyEmptyTitle;  // 순위가 없을 때 제목
        std::wstring m_efficiencyEmptyHint;   // 순위가 없을 때 안내
        float m_efficiencyFilledWidth{};      // 순위 표를 마지막으로 채운 너비 (0 = 다시 채워야 함)
        float m_efficiencyRowHeight{};        // 순위 표 행 높이 (이름이 한 줄 · 두 줄)
        Core::Renderer* m_measureRenderer{};  // 글자 폭을 잴 렌더러 (Render가 배치하는 동안만 유효, 소유하지 않음)
        bool m_isUpdatingQualityText{};   // 코드에서 품질 칸을 바꾸는 중 (알림 막기)

        std::function<void(const std::wstring&)> m_onSearch;  // 조회 알림 콜백
        std::function<void(std::size_t, CombatGearColumn, const std::wstring&)> m_onGearCellEdited;  // 장비 칸 편집 알림 콜백
        std::function<void(std::size_t, std::size_t)> m_onGearGradeSelected;  // 장비 목표 등급 선택 알림 콜백 (행 · 등급 칸 번호)
        std::function<void(std::size_t)> m_onGearRowSelected;  // 장비 표 행 선택 알림 콜백
        std::function<void(const std::wstring&)> m_onQualityChanged;  // 무기 품질 변경 알림 콜백
        std::function<void(std::size_t)> m_onGemTargetSelected;  // 보석 목표 선택 알림 콜백
        std::function<void(std::size_t, const std::wstring&)> m_onGemCellEdited;  // 보석 칸 편집 알림 콜백
        std::function<void(CombatCard, std::size_t, const std::wstring&)> m_onCardEdited;  // 목록형 카드 편집 알림 콜백
        std::function<void()> m_onPriceRefresh;  // 시세 갱신 알림 콜백
    };
}
