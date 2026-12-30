export module LostArkMultiTool.Views.RefineSimulatorView;

import std;
import LostArkMultiTool.Core.Platform;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Views.FinderViewBase;   // 부품 묶음 · 프레임 전달 · 세로 스크롤 공통 바탕
import LostArkMultiTool.Views.PageLayout;
import LostArkMultiTool.Views.UI.Button;
import LostArkMultiTool.Views.UI.CheckBox;
import LostArkMultiTool.Views.UI.ComboBox;   // 1회 비용 묶음 목록
import LostArkMultiTool.Views.UI.Grid;
import LostArkMultiTool.Views.UI.Label;
import LostArkMultiTool.Views.UI.TextBox;

export namespace LostArkMultiTool::Views
{
    // 슬롯 표 열 (매니저가 누른 칸 · 고친 칸을 구분할 때 사용)
    enum class RefineSlotColumn : std::size_t
    {
        COLUMN_SLOT,             // 슬롯 이름 (누르면 단계별 상세에 이 슬롯)
        COLUMN_SELECTED,         // 누르면 포함 ↔ 제외
        COLUMN_START,            // 현재 단계 (직접 입력)
        COLUMN_TARGET,           // 목표 단계 (직접 입력)
        COLUMN_SUPPORT,          // 누르면 선택 재료 사용 ↔ 안 씀
        COLUMN_EXPECTED_TRIES,   // 기대 시도 합계
        COLUMN_MAX_TRIES,        // 장기백 합계
        COLUMN_DISTRIBUTION,     // 시뮬레이션 중앙값 · 운 나쁜 10%
        COLUMN_COST,             // 기대 골드 (보유 반영 전)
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
        COLUMN_COST,      // 비용 (귀속 = 보유로 모자란 만큼, 거래 = 전부)
        COLUMN_COUNT      // 열 수
    };

    // 1회 시도 비용 표 열 (행 = 시작 단계, 고른 묶음 하나만 보임)
    enum class RefineCostColumn : std::size_t
    {
        COLUMN_STAGE,     // 단계 ("20 → 21")
        COLUMN_RATE,      // 기본 확률
        COLUMN_STONE,     // 파괴석 · 수호석 (직접 입력, 비우면 기본값)
        COLUMN_FUSION,    // 루멘테르 융화 재료 (직접 입력, 비우면 기본값)
        COLUMN_GOLD,      // 골드 (직접 입력, 비우면 기본값)
        COLUMN_SUPPORT,   // 선택 재료 전량 (불씨 · 바늘 수)
        COLUMN_COUNT      // 열 수
    };

    // 슬롯 표 한 행 (글자는 매니저가 만들어 넘김)
    struct RefineSlotRow
    {
        std::wstring m_slotName;        // 슬롯 이름
        bool m_isFocused{};             // 단계별 상세에 보이는 슬롯 (강조)
        std::wstring m_selected;        // "포함" · "제외"
        bool m_isSelected{};            // 포함 여부 (칩 색)
        std::wstring m_start;           // 현재 단계
        std::wstring m_target;          // 목표 단계
        std::wstring m_support;         // "불씨 씀" · "바늘 씀" · "안 씀"
        bool m_useSupport{};            // 선택 재료 사용 (칩 색)
        std::wstring m_expectedTries;   // "12.4회"
        std::wstring m_maxTries;        // "35회"
        std::wstring m_distribution;    // "11 · 19회"
        std::wstring m_cost;            // "59.0만 G" (보유 반영 전)
        bool m_hasResult{};             // 결과가 있는 행 (글자색)
    };

    // 재료 표 한 행
    struct RefineMaterialRow
    {
        std::wstring m_name;             // 재료 이름
        std::wstring m_price;            // 가격
        bool m_isPriceEditable{};        // 골드는 1 고정
        std::wstring m_trade;            // "거래" · "귀속(보유량)" (골드: "일반 골드" · "귀속(보유량)")
        bool m_isBound{};                // 귀속 여부
        std::wstring m_owned;            // 보유 수량 (편집 칸)
        std::wstring m_amount;           // 기대 소모 (없으면 "-")
        bool m_isShort{};                // 귀속 재료의 보유가 기대 소모보다 적음 (기대 소모 칸 강조)
        std::wstring m_cost;             // 비용 ("0" · "1,234 (부족 56)" · "1,234" · 안 쓰면 "-")
    };

    // 1회 시도 비용 표의 고칠 수 있는 칸
    struct RefineCostCell   // 글자와 고친 여부를 함께 넘김
    {
        std::wstring m_text;   // 수량
        bool m_isChanged{};    // 사용자가 고친 값 (강조)
    };

    // 1회 시도 비용 표 한 행
    struct RefineCostRow
    {
        std::wstring m_stage;      // "20 → 21"
        std::wstring m_rate;       // "3%"
        RefineCostCell m_stone;    // 강화석 수량
        RefineCostCell m_fusion;   // 루멘테르 수량
        RefineCostCell m_gold;     // 골드
        std::wstring m_support;    // 선택 재료 전량
        bool m_isUsed{};           // 지금 계산에 쓰이는 단계 (강조)
    };

    // 단계별 상세 표 한 행
    struct RefineStageRow
    {
        std::wstring m_stage;          // "12 → 13"
        std::wstring m_rate;           // "10%" · "20% (선택 재료)"
        std::wstring m_expectedTries;  // 기대 시도
        std::wstring m_maxTries;       // 장기백
        std::wstring m_attemptCost;    // 1회 골드 환산
        std::wstring m_expectedCost;   // 기대 골드
        std::wstring m_cumulative;     // 누적 기대 골드
    };

    // 재련 시뮬레이터 화면 구성 (2부 슬롯 재련)
    // 위에서부터: 입력 줄 → 상태 줄 → 히어로 띠(기대 골드) → 카드 4장 (슬롯 재련 · 재료 · 1회 시도 비용 · 단계별 상세, 너비에 따라 두 열 또는 쌓기)
    // 부품 배치 · 표시 형식만 알고, 계산 · 저장 · 시세 조회는 RefineSimulatorManager가 맡음
    // 프레임 갱신 · 입력 · 포커스 전달과 세로 스크롤은 FinderViewBase가 맡음
    class RefineSimulatorView : public FinderViewBase
    {
    public:
        explicit RefineSimulatorView(Core::Platform& platform);
        ~RefineSimulatorView() override;   // 정의는 .cpp에 (부품은 바탕 클래스가 정리)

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
        void SetOnCostKindChanged(std::function<void(std::size_t kindIndex)> onCostKindChanged);   // 1회 비용 묶음을 고름 (SetCostKinds 순서)

        // ===== 입력 줄 · 상태 줄 =====
        void SetAutoRefreshChecked(bool isChecked) noexcept;   // 코드에서 바꿈 (알림 없음)
        [[nodiscard]] bool IsAutoRefreshChecked() const noexcept;
        void SetRefreshEnabled(bool isEnabled) noexcept;
        void SetStatusText(std::wstring text);   // 길면 여러 줄로 보임

        // ===== 히어로 띠 =====
        void SetHero(PageLayout::HeroCard hero, std::vector<PageLayout::KpiItem> items);   // 기대 골드 + 기대 시도 · 장기백 · 불운 10% · 골드 중앙값

        // ===== 조회 · 계산 =====
        void SetCharacterName(std::wstring name);              // 코드에서 바꿈 (저장된 마지막 조회 이름)
        void SetLookupBusy(bool isBusy);                       // 조회 중이면 버튼을 "조회 중..."으로 잠금
        void SetCalculateBusy(bool isBusy);                    // 계산 중이면 [계산] 버튼을 "계산 중..."으로 잠금
        void SetSummaryText(std::wstring text, bool isError);  // 입력 안내 · 오류 (슬롯 카드 제목 오른쪽, 결과가 있으면 빈 글자)

        // ===== 표 =====
        void ShowSlots(const std::vector<RefineSlotRow>& rows);
        void ShowMaterials(const std::vector<RefineMaterialRow>& rows);
        void SetCostKinds(std::vector<std::wstring> names, std::size_t selectedIndex);   // 1회 비용 묶음 목록 (알림 없음)
        void ShowCosts(const std::vector<RefineCostRow>& rows);
        void ShowStages(std::wstring title, std::wstring totalText, const std::vector<RefineStageRow>& rows);   // 제목 = "단계별 상세 · 무기"

        // ===== 프레임 =====
        void Render(Core::Renderer& renderer, const Core::RectF& contentArea) override;

    protected:
        [[nodiscard]] float PlacePage(Core::RectF area, float viewHeight) override;   // 부품 · 카드 놓기 → 내용 아래쪽 y

    private:
        void SetupGrids();                                                // 슬롯 · 재료 · 1회 비용 표의 누르기 · 편집 준비 (생성자에서 한 번)
        void MeasureStatus(Core::Renderer& renderer, float width);        // 상태 글자가 몇 줄인지 재고 높이가 바뀌면 다시 배치
        void PlaceInputs(Core::RectF& area);                              // 입력 줄 · 상태 줄 (쓴 만큼 area가 줄어듦)
        void PlaceSlotCard(Core::RectF& column);                          // 슬롯 재련 카드 (열 맨 위에서 떼어 냄, 아래 셋도 같음)
        void PlaceMaterialCard(Core::RectF& column);                      // 재료 가격 · 보유 카드
        void PlaceCostCard(Core::RectF& column);                          // 1회 시도 비용 카드 (제목 오른쪽 묶음 목록 포함)
        void PlaceStageCard(Core::RectF& column, float availableHeight);  // 단계별 상세 카드 (availableHeight를 넘으면 표 안에서 스크롤)
        void RenderCards(Core::Renderer& renderer) const;                 // 부품 아래에 깔리는 것 (이름 · 히어로 · 카드 · 안내 줄)
        void RequestLookup();       // 이름 칸의 글자를 확정해서 조회 알림
        void RequestBulkTarget();   // 일괄 목표 칸의 글자를 확정해서 알림

        // 부품은 m_host(FinderViewBase)가 소유 (참조는 배치 · 값 설정용, 추가 순서 = Tab 이동 순서)
        UI::Button& m_refreshButton;
        UI::CheckBox& m_autoRefreshBox;
        UI::Label& m_statusLabel;
        UI::TextBox& m_nameBox;            // 캐릭터 이름 입력 칸
        UI::Button& m_lookupButton;        // [조회] 버튼
        UI::TextBox& m_bulkTargetBox;      // 일괄 목표 단계 칸
        UI::Button& m_bulkTargetButton;    // [적용] 버튼
        UI::Button& m_calculateButton;     // [계산] 버튼
        UI::Label& m_summaryLabel;         // 입력 안내 · 오류
        UI::Grid& m_slotGrid;
        UI::Grid& m_materialGrid;
        UI::ComboBox& m_costKindBox;       // 1회 시도 비용 묶음 (무기 · 완갑 · 방어구)
        UI::Grid& m_costGrid;              // 1회 시도 비용 표
        UI::Grid& m_stageGrid;             // 단계별 상세 표

        std::vector<PageLayout::FieldLabel> m_fieldLabels;   // 입력 줄 칸 자리 (FIELD_NAMES 순서)
        PageLayout::HeroCard m_hero;                         // 히어로 문구
        std::vector<PageLayout::KpiItem> m_kpiItems;         // 히어로 오른쪽 보조 숫자
        Core::RectF m_heroBounds;                            // 히어로 띠 자리
        PageLayout::TableCard m_slotCard;                    // 슬롯 재련 카드
        PageLayout::TableCard m_materialCard;                // 재료 카드
        PageLayout::TableCard m_costCard;                    // 1회 시도 비용 카드
        PageLayout::TableCard m_stageCard;                   // 단계별 상세 카드
        std::wstring m_stageTitle;                           // 단계별 상세 카드 제목 (슬롯 이름 포함)
        std::wstring m_totalText;                            // 그 제목 오른쪽 전체 슬롯 총 골드
        float m_statusHeight{};                              // 상태 줄 높이 (글자 줄 수에 맞춤)
        float m_statusWidth{};                               // 상태 줄을 잰 너비 (창 크기가 바뀌면 다시 잼)
        bool m_isStatusDirty{ true };                        // 상태 글자가 바뀌어 다시 재야 하는지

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
        std::function<void(std::size_t)> m_onCostKindChanged;      // 1회 비용 묶음 알림
    };
}
