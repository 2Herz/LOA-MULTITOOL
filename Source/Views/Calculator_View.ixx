export module LostArkMultiTool.Views.CalculatorView;

import std;
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Core.Platform;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Views.FinderViewBase;   // 부품 묶음 · 입력 전달 · 세로 스크롤 공통 바탕
import LostArkMultiTool.Views.PageLayout;       // 히어로 띠 · 표 카드 자리 형식
import LostArkMultiTool.Views.UI.Button;
import LostArkMultiTool.Views.UI.CheckBox;
import LostArkMultiTool.Views.UI.ComboBox;
import LostArkMultiTool.Views.UI.Grid;
import LostArkMultiTool.Views.UI.LineChart;
import LostArkMultiTool.Views.UI.TextBox;

export namespace LostArkMultiTool::Views
{
    // 캐릭터 한 명의 자산 (오른쪽 "캐릭터별 자산" 카드 한 줄)
    struct CharacterAsset
    {
        std::wstring m_name;   // 캐릭터 이름
        double m_total{};      // 재료값 합계 (골드)
    };

    // 히어로 · KPI에 보일 값 (매니저가 저장된 기록 · 계산값에서 뽑아 넘김, 화면은 글자 모양만 정함)
    struct CalculatorSummary
    {
        std::optional<double> m_recordedTotal;            // 가장 최근 기록의 원정대 총자산 (기록이 없으면 nullopt)
        std::wstring m_recordedDate;                      // 그 기록의 날짜 "12/25"
        std::optional<double> m_previousTotal;            // 바로 앞 기록의 총자산 (기록이 하나뿐이면 nullopt)
        std::wstring m_previousDate;                      // 바로 앞 기록의 날짜
        bool m_hasPrices{};                               // 시세를 한 번이라도 받았는지 (전이면 계산값은 모두 0)
        std::wstring m_characterName;                     // 고른 캐릭터 이름 (없거나 원정대 총합이면 빈 글자)
        double m_characterTotal{};                        // 고른 캐릭터(원정대 총합이면 모든 캐릭터)의 재료값 합계
        std::optional<std::size_t> m_topMaterialIndex;    // 고른 범위에서 값이 가장 큰 재료 번호 (모두 0이면 nullopt)
        double m_topMaterialValue{};                      // 그 재료의 재료값
        std::wstring m_refreshedText;                     // 이번 실행에서 마지막으로 시세를 갱신한 시각 (아직이면 빈 글자)
        std::vector<CharacterAsset> m_characters;         // 캐릭터별 자산 (큰 순)
    };

    // 귀속재료 계산기 화면 구성 (xmind: 화면구성 · 렌더링)
    // 부품 배치 · 표의 칸 위치 · 표시 형식만 알고, 계산 · 저장 · API 요청은 CalculatorManager가 맡음
    // 재료 번호(materialIndex)는 APPConstants::MAT_KEYS 번호와 같음 (1 ~ 7, 표에서는 재료마다 한 행)
    // 배치: 입력 줄 → 히어로 띠 → (왼쪽 재료 표 | 오른쪽 총자산 그래프 · 캐릭터별 자산), 좁으면 표 아래로 내리고 세로 스크롤
    class CalculatorView final : public FinderViewBase
    {
    public:
        explicit CalculatorView(Core::Platform& platform);
        ~CalculatorView() override;   // 정의는 .cpp에 (부품은 바탕 클래스가 정리)

        // ===== 사용자 동작 알림 (CalculatorManager가 연결) =====
        void SetOnSyncRoster(std::function<void(const std::wstring& mainCharacterName)> onSyncRoster);
        void SetOnRefresh(std::function<void()> onRefresh);
        void SetOnAutoRefreshChanged(std::function<void(bool isEnabled)> onAutoRefreshChanged);
        void SetOnCharacterSelected(std::function<void()> onCharacterSelected);
        void SetOnResetInput(std::function<void()> onResetInput);   // [입력 초기화] (확인은 CalculatorManager가 물음)
        void SetOnQuantityEdited(std::function<void(std::size_t materialIndex, double quantity)> onQuantityEdited);   // 보유수량 칸 수정 (재료 번호 · 새 수량)

        // ===== 캐릭터 목록 =====
        void SetCharacterItems(std::vector<std::wstring> items, std::optional<std::size_t> selectedIndex);   // 캐릭터가 없으면 nullopt
        [[nodiscard]] std::optional<std::size_t> GetSelectedCharacterIndex() const noexcept;

        void SetRosterMode(bool isRosterMode);   // 원정대 총합 보기 (수량 칸 · [입력 초기화] 잠금, 안내 문구 바꿈)

        // ===== 표 =====
        void ShowPrice(std::size_t materialIndex, double current, double diff);   // 재료 단가 + 직전 대비 등락
        // 보유 수량 + 지난 입력 대비 증감 (증가 빨강 ▲ / 감소 파랑 ▼, 증감이 0이면 수량만)
        void ShowQuantity(std::size_t materialIndex, double quantity, double change);
        void ShowMaterialValue(std::size_t materialIndex, double value);   // 재료값 (수량 × 단가)
        void ShowValueTotals(double total);                                 // 고른 캐릭터의 재료값 합계 + ★ 캐릭터 자산 ★
        void ShowRosterTotal(double rosterTotal);                           // 표 맨 아래 ★ 원정대 자산 ★ (모든 캐릭터의 재료값 합계)
        // 원정대 보유 열 = 원정대 전체 보유수량 (숫자 하나)
        void ShowRosterQuantity(std::size_t materialIndex, double quantity);
        void CommitEdit();                         // 편집 중인 칸 확정 (시세 갱신 전, 원본 EndEdit)

        // ===== 그래프 · 버튼 상태 =====
        void SetChart(std::wstring title, std::vector<UI::ChartPoint> points);
        void SetRefreshBusy(bool isBusy);
        void SetSyncBusy(bool isBusy);
        void SetAutoRefreshChecked(bool isChecked) noexcept;
        void SetSyncStatus(std::wstring text);        // [원정대 동기화] 위 상태 글자 (예: "마지막 동기화 11:42:03", 비우면 숨김)
        void SetSummary(CalculatorSummary summary);   // 히어로 · KPI · 캐릭터별 자산

        // ===== 프레임 (갱신 · 입력 · 커서 · 포커스는 FinderViewBase가 맡음) =====
        void Render(Core::Renderer& renderer, const Core::RectF& contentArea) override;   // 카드 · 히어로 띠 · 부품 그리기

    private:
        void InitializeGrid();   // 표 첫 모양 (재료 이름 · 0 · 칸 색)
        void HandleCellEdited(std::size_t row, std::size_t column, const std::wstring& text);   // 보유수량 칸 편집 확정
        void ApplyQuantityStyle(std::size_t materialIndex);   // 증감에 맞는 수량 칸 색

        [[nodiscard]] float PlacePage(Core::RectF area, float viewHeight) override;   // 부품 · 카드 배치 (내용 아래쪽 y를 돌려줌)
        void PlaceFields(Core::RectF& area);                                          // 입력 줄 배치
        [[nodiscard]] PageLayout::HeroCard BuildHero() const;                         // 원정대 총자산 + 직전 기록 대비
        [[nodiscard]] std::vector<PageLayout::KpiItem> BuildKpis() const;             // 이 캐릭터 자산 · 가장 큰 재료 · 마지막 갱신
        [[nodiscard]] std::vector<PageLayout::KeyValueRow> BuildCharacterRows() const;   // 캐릭터별 자산 줄 (많으면 "그 밖 N명")

        // 수량 칸 증감 (칸 색을 정할 때 봄)
        std::array<double, Core::APPConstants::MAT_COLUMN_COUNT> m_quantityChanges{};

        // 부품은 m_host가 소유 (참조는 배치 · 값 설정용, 추가 순서 = Tab 이동 순서)
        UI::TextBox& m_nameBox;
        UI::Button& m_syncButton;
        UI::ComboBox& m_characterBox;
        UI::CheckBox& m_autoRefreshBox;
        UI::Button& m_refreshButton;
        UI::Button& m_resetButton;     // [입력 초기화]
        UI::Grid& m_grid;
        UI::LineChart& m_chart;

        // 카드 영역 (PlacePage에서 계산, Render에서 그림)
        Core::RectF m_heroBounds;                 // 히어로 띠
        PageLayout::TableCard m_tableCard;        // 재료 표 카드
        Core::RectF m_chartCardBounds;            // 총자산 변동 카드
        Core::RectF m_characterCardBounds;        // 캐릭터별 자산 카드
        Core::RectF m_nameLabelBounds;            // "대표 캐릭터 이름" 작은 글자 자리
        Core::RectF m_statusBounds;               // 동기화 상태 글자 자리 ([원정대 동기화] 위)
        Core::RectF m_characterLabelBounds;       // "캐릭터" 작은 글자 자리

        CalculatorSummary m_summary;              // 히어로 · KPI 값
        std::wstring m_syncStatus;                // 동기화 상태 글자
        std::wstring m_chartText;                 // 그래프 설명 (기록이 없으면 안내 문구)
        bool m_hasChartPoints{};                  // 그릴 기록이 있는지
        bool m_isRosterMode{};                    // 원정대 총합을 보고 있는지 (수량 칸이 보기 전용)

        std::function<void(const std::wstring&)> m_onSyncRoster;
        std::function<void()> m_onRefresh;
        std::function<void(bool)> m_onAutoRefreshChanged;
        std::function<void()> m_onCharacterSelected;
        std::function<void()> m_onResetInput;
        std::function<void(std::size_t, double)> m_onQuantityEdited;   // 보유수량 수정 알림
    };
}
