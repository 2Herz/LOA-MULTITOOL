export module LostArkMultiTool.Views.RefineSimulatorView;

import std;
import LostArkMultiTool.Core.Input;
import LostArkMultiTool.Core.Platform;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Views.UI.Button;
import LostArkMultiTool.Views.UI.CheckBox;
import LostArkMultiTool.Views.UI.ControlHost;
import LostArkMultiTool.Views.UI.Grid;
import LostArkMultiTool.Views.UI.Label;
import LostArkMultiTool.Views.UI.TextBox;

export namespace LostArkMultiTool::Views
{
    // 슬롯 표 열 (매니저가 누른 칸 · 고친 칸을 구분할 때 사용)
    enum class RefineSlotColumn : std::size_t
    {
        COLUMN_SLOT,             // 슬롯 이름 (누르면 아래 단계별 상세에 이 슬롯)
        COLUMN_SELECTED,         // 누르면 포함 ↔ 제외
        COLUMN_START,            // 현재 단계 (직접 입력)
        COLUMN_TARGET,           // 목표 단계 (직접 입력)
        COLUMN_SUPPORT,          // 누르면 선택 재료 사용 ↔ 안 씀
        COLUMN_EXPECTED_TRIES,   // 기대 시도 합계
        COLUMN_MAX_TRIES,        // 장기백 합계
        COLUMN_DISTRIBUTION,     // 시뮬레이션 중앙값 · 운 나쁜 10%
        COLUMN_COST,             // 기대 골드
        COLUMN_COUNT             // 열 수
    };

    // 재료 표 열
    enum class RefineMaterialColumn : std::size_t
    {
        COLUMN_NAME,      // 재료 이름
        COLUMN_PRICE,     // 직접 입력
        COLUMN_TRADE,     // 누르면 거래 ↔ 귀속
        COLUMN_OWNED,     // 보유 수량 (직접 입력 · 귀속재료 계산기에서 불러오기)
        COLUMN_AMOUNT,    // 기대 소모
        COLUMN_COST,      // 기대 골드 (보유분 제외)
        COLUMN_COUNT      // 열 수
    };

    // 1회 시도 비용 표 열 (공식 미공개 → 사용자 입력)
    enum class RefineCostColumn : std::size_t
    {
        COLUMN_KIND,      // 무기 · 방어구
        COLUMN_BAND,      // 구간 ("0→1 ~ 4→5")
        COLUMN_RATE,      // 기본 확률
        COLUMN_STONE,     // 파괴석 · 수호석 (직접 입력)
        COLUMN_FUSION,    // 루멘테르 융화 재료 (직접 입력)
        COLUMN_GOLD,      // 골드 (직접 입력)
        COLUMN_COUNT      // 열 수
    };

    // 슬롯 표 한 행 (글자는 매니저가 만들어 넘김)
    struct RefineSlotRow
    {
        std::wstring m_slotName;        // 슬롯 이름
        bool m_isFocused{};             // 아래 단계별 상세에 보이는 슬롯 (강조)
        std::wstring m_selected;        // "포함" · "제외"
        bool m_isSelected{};            // 포함 여부 (칩 색)
        std::wstring m_start;           // 현재 단계
        std::wstring m_target;          // 목표 단계
        std::wstring m_support;         // "불씨 25" · "바늘 20" · "안 씀"
        bool m_useSupport{};            // 선택 재료 사용 (칩 색)
        std::wstring m_expectedTries;   // "12.4회"
        std::wstring m_maxTries;        // "35회"
        std::wstring m_distribution;    // "11 · 19회"
        std::wstring m_cost;            // "59.0만 G" · "비용 미입력"
        bool m_hasResult{};             // 결과가 있는 행 (글자색)
        bool m_isCostMissing{};         // 비용 미입력 (주의 색)
    };

    // 재료 표 한 행
    struct RefineMaterialRow
    {
        std::wstring m_name;             // 재료 이름
        std::wstring m_price;            // 가격
        bool m_isPriceEditable{};        // 골드는 1 고정
        std::wstring m_trade;            // "거래" · "귀속" (골드: "일반 골드" · "귀속 골드")
        bool m_isBound{};                // 귀속 여부
        std::wstring m_owned;            // 보유 수량 (편집 칸)
        std::wstring m_amount;           // 기대 소모 (없으면 "-")
        bool m_isShort{};                // 보유가 기대 소모보다 적음 (기대 소모 칸 강조)
        std::wstring m_cost;             // 기대 골드 (귀속이면 "-")
    };

    // 1회 시도 비용 표 한 행
    struct RefineCostRow
    {
        std::wstring m_kind;     // "무기" · "방어구"
        std::wstring m_band;     // "0→1 ~ 4→5"
        std::wstring m_rate;     // "30%"
        std::wstring m_stone;    // 강화석 수량 (비면 빈 칸)
        std::wstring m_fusion;   // 루멘테르 수량
        std::wstring m_gold;     // 골드
        bool m_isUsed{};         // 지금 계산에 쓰이는 구간 (강조)
        bool m_isMissing{};      // 쓰이는데 비어 있음 (주의 색)
    };

    // 단계별 상세 표 한 행
    struct RefineStageRow
    {
        std::wstring m_stage;          // "12 → 13"
        std::wstring m_rate;           // "10%" · "20% (선택 재료)"
        std::wstring m_expectedTries;  // 기대 시도
        std::wstring m_maxTries;       // 장기백
        std::wstring m_attemptCost;    // 1회 골드 환산 (미입력이면 "미입력")
        std::wstring m_expectedCost;   // 기대 골드
        std::wstring m_cumulative;     // 누적 기대 골드
        bool m_isCostMissing{};        // 비용 미입력 (주의 색)
    };

    // 재련 시뮬레이터 화면 구성 (2부 슬롯 재련)
    // 위: 상단 바 + 슬롯 카드(조회 · 일괄 목표 · 계산 + 8슬롯 표) / 아래: 재료 카드 | 1회 시도 비용 카드 | 단계별 상세 카드
    // 부품 배치 · 표시 형식만 알고, 계산 · 저장 · 시세 조회는 RefineSimulatorManager가 맡음
    class RefineSimulatorView
    {
    public:
        explicit RefineSimulatorView(Core::Platform& platform);
        ~RefineSimulatorView();

        RefineSimulatorView(const RefineSimulatorView&) = delete;
        RefineSimulatorView& operator=(const RefineSimulatorView&) = delete;

        // ===== 사용자 동작 알림 (RefineSimulatorManager가 연결) =====
        void SetOnRefresh(std::function<void()> onRefresh);
        void SetOnAutoRefreshChanged(std::function<void(bool isEnabled)> onAutoRefreshChanged);
        void SetOnLookup(std::function<void(const std::wstring& characterName)> onLookup);   // [조회] 버튼 · 이름 칸 Enter
        void SetOnCalculate(std::function<void()> onCalculate);   // [계산] 버튼 (지금 입력으로 다시 계산)
        void SetOnBulkTarget(std::function<void(const std::wstring& text)> onBulkTarget);   // 일괄 목표 칸 Enter · [적용] 버튼
        void SetOnSlotCellClicked(std::function<void(std::size_t row, RefineSlotColumn column)> onSlotCellClicked);
        void SetOnSlotCellEdited(std::function<void(std::size_t row, RefineSlotColumn column, const std::wstring& text)> onSlotCellEdited);
        void SetOnMaterialCellClicked(std::function<void(std::size_t row, RefineMaterialColumn column)> onMaterialCellClicked);
        void SetOnMaterialCellEdited(std::function<void(std::size_t row, RefineMaterialColumn column, const std::wstring& text)> onMaterialCellEdited);
        void SetOnCostCellEdited(std::function<void(std::size_t row, RefineCostColumn column, const std::wstring& text)> onCostCellEdited);

        // ===== 상단 바 =====
        void SetAutoRefreshChecked(bool isChecked) noexcept;   // 코드에서 바꿈 (알림 없음)
        [[nodiscard]] bool IsAutoRefreshChecked() const noexcept;
        void SetRefreshEnabled(bool isEnabled) noexcept;
        void SetStatusText(std::wstring text);

        // ===== 슬롯 카드 =====
        void SetCharacterName(std::wstring name);              // 코드에서 바꿈 (저장된 마지막 조회 이름)
        void SetLookupBusy(bool isBusy);                       // 조회 중이면 버튼을 "조회 중..."으로 잠금
        void SetCalculateBusy(bool isBusy);                    // 계산 중이면 [계산] 버튼을 "계산 중..."으로 잠금
        void SetSummaryText(std::wstring text, bool isError);  // 요약 · 오류 안내 (카드 머리말 오른쪽)

        // ===== 표 =====
        void ShowSlots(const std::vector<RefineSlotRow>& rows);
        void ShowMaterials(const std::vector<RefineMaterialRow>& rows);
        void ShowCosts(const std::vector<RefineCostRow>& rows);
        void ShowStages(std::wstring title, std::wstring totalText, const std::vector<RefineStageRow>& rows);   // 제목 = "단계별 상세 · 무기"

        // ===== 프레임 =====
        void Update(double deltaSeconds);
        void Render(Core::Renderer& renderer, const Core::RectF& contentArea);
        [[nodiscard]] bool HandleInput(const Core::InputEvent& event);
        [[nodiscard]] Core::CursorShape GetCursor() const noexcept;
        void SuspendFocus();   // 다른 탭 · 대화상자로 입력을 넘길 때
        void RestoreFocus();

    private:
        // 카드 (피그마 머리말: 영문 소제목 + 제목)
        struct Panel
        {
            Core::RectF m_bounds;     // 카드 영역
            std::wstring m_eyebrow;   // 영문 소제목
            std::wstring m_title;     // 제목
        };

        void Layout(const Core::RectF& contentArea);
        [[nodiscard]] Core::RectF LayoutPanel(Panel& panel, const Core::RectF& bounds) const;   // 테두리 · 제목 자리를 뺀 안쪽 영역
        void RenderPanels(Core::Renderer& renderer) const;
        void RequestLookup();       // 이름 칸의 글자를 확정해서 조회 알림
        void RequestBulkTarget();   // 일괄 목표 칸의 글자를 확정해서 알림

        UI::ControlHost m_host;

        // 부품은 m_host가 소유 (참조는 배치 · 값 설정용, 추가 순서 = Tab 이동 순서)
        UI::Button& m_refreshButton;
        UI::CheckBox& m_autoRefreshBox;
        UI::Label& m_statusLabel;
        UI::TextBox& m_nameBox;            // 캐릭터 이름 입력 칸
        UI::Button& m_lookupButton;        // [조회] 버튼
        UI::Label& m_bulkTargetLabel;      // "포함 슬롯 목표"
        UI::TextBox& m_bulkTargetBox;      // 일괄 목표 단계 칸
        UI::Button& m_bulkTargetButton;    // [적용] 버튼
        UI::Button& m_calculateButton;     // [계산] 버튼
        UI::Label& m_summaryLabel;
        UI::Grid& m_slotGrid;
        UI::Grid& m_materialGrid;
        UI::Grid& m_costGrid;              // 1회 시도 비용 표
        UI::Label& m_totalLabel;
        UI::Grid& m_stageGrid;             // 단계별 상세 표

        Panel m_setupPanel;                // 슬롯 카드
        Panel m_materialPanel;             // 재료 카드
        Panel m_costPanel;                 // 1회 시도 비용 카드
        Panel m_stagePanel;                // 단계별 상세 카드
        Core::RectF m_layoutArea;
        bool m_hasLayout{};

        std::function<void()> m_onRefresh;
        std::function<void(bool)> m_onAutoRefreshChanged;
        std::function<void(const std::wstring&)> m_onLookup;       // 캐릭터 조회 알림
        std::function<void()> m_onCalculate;                       // 계산 알림
        std::function<void(const std::wstring&)> m_onBulkTarget;   // 일괄 목표 알림
        std::function<void(std::size_t, RefineSlotColumn)> m_onSlotCellClicked;
        std::function<void(std::size_t, RefineSlotColumn, const std::wstring&)> m_onSlotCellEdited;
        std::function<void(std::size_t, RefineMaterialColumn)> m_onMaterialCellClicked;
        std::function<void(std::size_t, RefineMaterialColumn, const std::wstring&)> m_onMaterialCellEdited;
        std::function<void(std::size_t, RefineCostColumn, const std::wstring&)> m_onCostCellEdited;
    };
}
