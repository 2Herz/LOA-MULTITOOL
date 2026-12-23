module LostArkMultiTool.Views.RefineSimulatorView;

import std;
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Core.Input;
import LostArkMultiTool.Core.Platform;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Views.PageLayout;
import LostArkMultiTool.Views.Theme;
import LostArkMultiTool.Views.UI.Button;
import LostArkMultiTool.Views.UI.CheckBox;
import LostArkMultiTool.Views.UI.Control;
import LostArkMultiTool.Views.UI.ControlHost;
import LostArkMultiTool.Views.UI.Grid;
import LostArkMultiTool.Views.UI.Label;
import LostArkMultiTool.Views.UI.TextBox;

namespace LostArkMultiTool::Views
{
    namespace
    {
        // ===== 슬롯 표 =====
        constexpr std::size_t SLOT_COLUMN_COUNT{ static_cast<std::size_t>(RefineSlotColumn::COLUMN_COUNT) };   // 열 수
        constexpr std::array<std::wstring_view, SLOT_COLUMN_COUNT> SLOT_HEADERS{
            L"슬롯", L"계산", L"현재", L"목표", L"선택 재료", L"기대 시도", L"장기백", L"중앙 · 불운 10%", L"기대 골드" };   // 머리글
        constexpr std::array<float, SLOT_COLUMN_COUNT> SLOT_WEIGHTS{ 0.8f, 0.7f, 0.6f, 0.6f, 0.9f, 0.9f, 0.8f, 1.2f, 1.3f };   // 열 너비 비율

        // ===== 재료 표 =====
        constexpr std::size_t MATERIAL_COLUMN_COUNT{ static_cast<std::size_t>(RefineMaterialColumn::COLUMN_COUNT) };   // 열 수
        constexpr std::array<std::wstring_view, MATERIAL_COLUMN_COUNT> MATERIAL_HEADERS{ L"재료", L"가격", L"거래", L"보유", L"기대 소모", L"기대 골드" };   // 머리글
        constexpr std::array<float, MATERIAL_COLUMN_COUNT> MATERIAL_WEIGHTS{ 1.7f, 0.8f, 0.8f, 0.9f, 0.9f, 1.0f };   // 열 너비 비율

        // ===== 1회 시도 비용 표 =====
        constexpr std::size_t COST_COLUMN_COUNT{ static_cast<std::size_t>(RefineCostColumn::COLUMN_COUNT) };   // 열 수
        constexpr std::array<std::wstring_view, COST_COLUMN_COUNT> COST_HEADERS{ L"종류", L"구간", L"확률", L"파괴석 · 수호석", L"루멘테르", L"골드" };   // 머리글
        constexpr std::array<float, COST_COLUMN_COUNT> COST_WEIGHTS{ 0.7f, 1.2f, 0.6f, 1.0f, 0.9f, 0.9f };   // 열 너비 비율

        // ===== 단계별 상세 표 =====
        constexpr std::size_t STAGE_COL_STAGE{ 0 };        // 단계
        constexpr std::size_t STAGE_COL_RATE{ 1 };         // 확률
        constexpr std::size_t STAGE_COL_EXPECTED{ 2 };     // 기대 시도
        constexpr std::size_t STAGE_COL_MAX{ 3 };          // 장기백
        constexpr std::size_t STAGE_COL_ATTEMPT{ 4 };      // 1회 골드
        constexpr std::size_t STAGE_COL_COST{ 5 };         // 기대 골드
        constexpr std::size_t STAGE_COL_CUMULATIVE{ 6 };   // 누적
        constexpr std::size_t STAGE_COLUMN_COUNT{ 7 };     // 열 수
        constexpr std::array<std::wstring_view, STAGE_COLUMN_COUNT> STAGE_HEADERS{ L"단계", L"확률", L"기대 시도", L"장기백", L"1회 골드", L"기대 골드", L"누적" };   // 머리글
        constexpr std::array<float, STAGE_COLUMN_COUNT> STAGE_WEIGHTS{ 0.9f, 1.1f, 0.9f, 0.7f, 0.9f, 0.9f, 0.9f };   // 열 너비 비율

        // ===== 글자 =====
        constexpr std::wstring_view REFRESH_TEXT{ L"시세 갱신" };                    // 시세 갱신 버튼
        constexpr std::wstring_view AUTO_REFRESH_FORMAT{ L"{}분마다 자동 갱신" };    // 자동 갱신 체크
        constexpr std::wstring_view INITIAL_STATUS_TEXT{ L"아직 조회하지 않았어요." };   // 처음 상태 줄
        constexpr std::wstring_view NAME_PLACEHOLDER{ L"캐릭터 이름" };              // 이름 입력 칸 안내 글자
        constexpr std::wstring_view LOOKUP_TEXT{ L"조회" };                          // 조회 버튼 글자
        constexpr std::wstring_view LOOKUP_BUSY_TEXT{ L"조회 중..." };               // 조회 중 버튼 글자
        constexpr std::wstring_view BULK_TARGET_TEXT{ L"포함 슬롯 목표" };           // 일괄 목표 이름표
        constexpr std::wstring_view BULK_TARGET_PLACEHOLDER{ L"25" };                // 일괄 목표 칸 안내 글자
        constexpr std::wstring_view BULK_APPLY_TEXT{ L"적용" };                      // 일괄 목표 적용 버튼
        constexpr std::wstring_view CALCULATE_TEXT{ L"계산" };                       // 계산 버튼 글자
        constexpr std::wstring_view CALCULATE_BUSY_TEXT{ L"계산 중..." };            // 계산 중 버튼 글자
        constexpr std::wstring_view SETUP_EYEBROW{ L"SLOT HONING" };                 // 슬롯 카드 영문 소제목
        constexpr std::wstring_view SETUP_TITLE{ L"슬롯 재련" };                     // 슬롯 카드 제목
        constexpr std::wstring_view SETUP_FOOTER_TEXT{ L"슬롯 이름 = 단계별 상세 · 계산 · 선택 재료 칸 = 누르면 전환 · 현재 · 목표 = 직접 입력 (0~25)" };   // 슬롯 표 아래 안내
        constexpr std::wstring_view MATERIAL_EYEBROW{ L"MATERIAL COST" };            // 재료 카드 영문 소제목
        constexpr std::wstring_view MATERIAL_TITLE{ L"재료 가격 · 보유" };           // 재료 카드 제목
        constexpr std::wstring_view MATERIAL_FOOTER_TEXT{ L"거래 칸을 누르면 귀속 → 비용에서 빠짐" };   // 재료 표 아래 안내
        constexpr std::wstring_view COST_EYEBROW{ L"ATTEMPT COST" };                 // 1회 비용 카드 영문 소제목
        constexpr std::wstring_view COST_TITLE{ L"1회 시도 비용" };                  // 1회 비용 카드 제목
        constexpr std::wstring_view COST_FOOTER_TEXT{ L"공식 미공개 → 게임 재련 창의 1회 재료를 직접 입력 (비우면 비용 미입력)" };   // 1회 비용 표 아래 안내
        constexpr std::wstring_view STAGE_EYEBROW{ L"STAGE DETAIL" };                // 단계별 상세 카드 영문 소제목
        constexpr std::wstring_view STAGE_TITLE{ L"단계별 상세" };                   // 단계별 상세 카드 제목 (기본)
        constexpr std::size_t BULK_TARGET_MAX_LENGTH{ 2 };   // 일괄 목표 최대 글자 수 (0~25)
        constexpr std::size_t NAME_MAX_LENGTH{ 20 };         // 캐릭터 이름 최대 글자 수 (전투력 시뮬레이터와 같음)

        // ===== 배치 (DIP) =====
        constexpr float PAGE_PADDING{ 16.0f };              // 화면 가장자리 여백
        constexpr float SECTION_GAP{ 16.0f };               // 묶음 사이 간격
        constexpr float GROUP_GAP{ 12.0f };                 // 줄 사이 간격
        constexpr float LABEL_GAP{ 6.0f };                  // 이름표와 칸 사이 간격
        constexpr float REFRESH_BUTTON_WIDTH{ 110.0f };     // 시세 갱신 버튼 너비
        constexpr float AUTO_REFRESH_WIDTH{ 150.0f };       // 자동 갱신 체크 너비
        constexpr float NAME_BOX_WIDTH{ 150.0f };           // 캐릭터 이름 칸 너비
        constexpr float LOOKUP_BUTTON_WIDTH{ 84.0f };       // 조회 버튼 너비 ("조회 중..."이 들어가는 크기)
        constexpr float BULK_TARGET_LABEL_WIDTH{ 96.0f };   // 일괄 목표 이름표 너비
        constexpr float BULK_TARGET_BOX_WIDTH{ 52.0f };     // 일괄 목표 칸 너비
        constexpr float BULK_APPLY_WIDTH{ 64.0f };          // 적용 버튼 너비
        constexpr float CALCULATE_BUTTON_WIDTH{ 92.0f };    // 계산 버튼 너비 ("계산 중..."이 들어가는 크기)
        constexpr float HEADER_RIGHT_LEFT_OFFSET{ 190.0f }; // 카드 머리말 오른쪽 글자가 시작할 수 있는 가장 왼쪽 (제목 오른쪽)
        constexpr float SLOT_ROW_HEIGHT{ 32.0f };           // 슬롯 표 행 높이 (8행이라 세로 공간 절약)
        constexpr float MATERIAL_PANEL_RATIO{ 0.30f };      // 아래 영역에서 재료 카드 너비 비율
        constexpr float COST_PANEL_RATIO{ 0.32f };          // 아래 영역에서 1회 비용 카드 너비 비율
        constexpr float MIN_GRID_HEIGHT{ 120.0f };          // 아래 카드 최소 높이

        constexpr Core::TextStyle BAR_TEXT_STYLE{ Theme::FONT_SIZE_NORMAL, Core::FontWeight::NORMAL, Core::TextAlign::LEADING };          // 상태 줄
        constexpr Core::TextStyle SETTING_LABEL_STYLE{ Theme::FONT_SIZE_NORMAL, Core::FontWeight::BOLD, Core::TextAlign::LEADING };       // 이름표
        constexpr Core::TextStyle TOTAL_TEXT_STYLE{ Theme::FONT_SIZE_TAB, Core::FontWeight::BOLD, Core::TextAlign::TRAILING };            // 총 골드
        constexpr Core::TextStyle HEADER_RIGHT_STYLE{ Theme::FONT_SIZE_NORMAL, Core::FontWeight::BOLD, Core::TextAlign::TRAILING };       // 카드 머리말 오른쪽 글자

        // 단계 칸: 숫자만
        [[nodiscard]] bool IsDigitCharacter(wchar_t character) noexcept
        {
            return character >= L'0' && character <= L'9';   // 0 ~ 9
        }

        // 가격 · 수량 칸: 숫자 · 소수점 · 쉼표
        [[nodiscard]] bool IsPriceCharacter(wchar_t character) noexcept
        {
            return IsDigitCharacter(character) || character == L'.' || character == L',';   // 숫자 · . · ,
        }

        // 머리글 · 비율 → 열 목록 (leadingColumn만 왼쪽 정렬)
        template <std::size_t Count>
        [[nodiscard]] std::vector<UI::GridColumn> MakeColumns(const std::array<std::wstring_view, Count>& headers, const std::array<float, Count>& weights, std::size_t leadingColumn)
        {
            std::vector<UI::GridColumn> columns;   // 열 목록
            columns.reserve(Count);
            for (std::size_t column{}; column < Count; ++column)   // 열마다
            {
                columns.push_back(UI::GridColumn{ std::wstring{ headers[column] }, weights[column], column == leadingColumn ? Core::TextAlign::LEADING : Core::TextAlign::CENTER });
            }
            return columns;
        }

        // 열 열거 → 번호
        template <typename Column>
        [[nodiscard]] constexpr std::size_t ToColumn(Column column) noexcept
        {
            return static_cast<std::size_t>(column);   // 열거 값 그대로
        }

        // 켬 · 끔 칩 색 (켬 = 성공 색, 끔 = 흐린 색)
        [[nodiscard]] const Core::Color& GetToggleColor(bool isOn) noexcept
        {
            return isOn ? Theme::NOTICE_SUCCESS_COLOR : Theme::MUTED_TEXT_COLOR;   // 칩 색
        }
    }

    RefineSimulatorView::RefineSimulatorView(Core::Platform& platform)
        : m_refreshButton{ m_host.Emplace<UI::Button>(std::wstring{ REFRESH_TEXT }, UI::ButtonStyle::BUTTON_PRIMARY, nullptr) }
        , m_autoRefreshBox{ m_host.Emplace<UI::CheckBox>(std::format(AUTO_REFRESH_FORMAT, Core::APPConstants::AUTO_REFRESH_MINUTES),
            [this](bool isChecked)
            {
                if (const auto onAutoRefreshChanged{ m_onAutoRefreshChanged }) onAutoRefreshChanged(isChecked);   // 매니저에 알림
            }) }
        , m_statusLabel{ m_host.Emplace<UI::Label>(std::wstring{ INITIAL_STATUS_TEXT }, BAR_TEXT_STYLE, Theme::TEXT_COLOR) }
        , m_nameBox{ m_host.Emplace<UI::TextBox>(platform, std::wstring{ NAME_PLACEHOLDER }) }   // 이름 입력 칸
        , m_lookupButton{ m_host.Emplace<UI::Button>(std::wstring{ LOOKUP_TEXT }, UI::ButtonStyle::BUTTON_PRIMARY, nullptr) }   // 조회 버튼
        , m_bulkTargetLabel{ m_host.Emplace<UI::Label>(std::wstring{ BULK_TARGET_TEXT }, SETTING_LABEL_STYLE, Theme::TEXT_COLOR) }   // 일괄 목표 이름표
        , m_bulkTargetBox{ m_host.Emplace<UI::TextBox>(platform, std::wstring{ BULK_TARGET_PLACEHOLDER }) }   // 일괄 목표 칸
        , m_bulkTargetButton{ m_host.Emplace<UI::Button>(std::wstring{ BULK_APPLY_TEXT }, UI::ButtonStyle::BUTTON_SECONDARY, nullptr) }   // 적용 버튼
        , m_calculateButton{ m_host.Emplace<UI::Button>(std::wstring{ CALCULATE_TEXT }, UI::ButtonStyle::BUTTON_PRIMARY, nullptr) }   // 계산 버튼
        , m_summaryLabel{ m_host.Emplace<UI::Label>(std::wstring{}, HEADER_RIGHT_STYLE, Theme::TEXT_COLOR) }
        , m_slotGrid{ m_host.Emplace<UI::Grid>(platform, MakeColumns(SLOT_HEADERS, SLOT_WEIGHTS, ToColumn(RefineSlotColumn::COLUMN_SLOT)), 0) }
        , m_materialGrid{ m_host.Emplace<UI::Grid>(platform, MakeColumns(MATERIAL_HEADERS, MATERIAL_WEIGHTS, ToColumn(RefineMaterialColumn::COLUMN_NAME)), 0) }
        , m_costGrid{ m_host.Emplace<UI::Grid>(platform, MakeColumns(COST_HEADERS, COST_WEIGHTS, ToColumn(RefineCostColumn::COLUMN_BAND)), 0) }
        , m_totalLabel{ m_host.Emplace<UI::Label>(std::wstring{}, TOTAL_TEXT_STYLE, Theme::HIGHLIGHT_TEXT_COLOR) }
        , m_stageGrid{ m_host.Emplace<UI::Grid>(platform, MakeColumns(STAGE_HEADERS, STAGE_WEIGHTS, STAGE_COL_STAGE), 0) }
        , m_setupPanel{ Core::RectF{}, std::wstring{ SETUP_EYEBROW }, std::wstring{ SETUP_TITLE } }
        , m_materialPanel{ Core::RectF{}, std::wstring{ MATERIAL_EYEBROW }, std::wstring{ MATERIAL_TITLE } }
        , m_costPanel{ Core::RectF{}, std::wstring{ COST_EYEBROW }, std::wstring{ COST_TITLE } }
        , m_stagePanel{ Core::RectF{}, std::wstring{ STAGE_EYEBROW }, std::wstring{ STAGE_TITLE } }
    {
        // 표 행 높이 (슬롯 표는 세로 공간 때문에 조금 낮게)
        m_slotGrid.SetRowHeight(SLOT_ROW_HEIGHT);
        m_materialGrid.SetRowHeight(PageLayout::GRID_ROW_HEIGHT);
        m_costGrid.SetRowHeight(PageLayout::GRID_ROW_HEIGHT);
        m_stageGrid.SetRowHeight(PageLayout::GRID_ROW_HEIGHT);

        m_refreshButton.SetOnClick([this]   // 시세 갱신
        {
            if (const auto onRefresh{ m_onRefresh }) onRefresh();
        });
        m_calculateButton.SetOnClick([this]   // 계산
        {
            if (const auto onCalculate{ m_onCalculate }) onCalculate();
        });

        // 캐릭터 조회: 이름 칸에서 Enter 또는 [조회] 버튼
        m_nameBox.SetMaxLength(NAME_MAX_LENGTH);                    // 이름 최대 글자 수 제한
        m_nameBox.SetOnSubmit([this] { RequestLookup(); });          // Enter
        m_lookupButton.SetOnClick([this] { RequestLookup(); });      // 버튼

        // 일괄 목표: 숫자만, Enter 또는 [적용] (범위 확인은 매니저가)
        m_bulkTargetBox.SetIMEAllowed(false);
        m_bulkTargetBox.SetMaxLength(BULK_TARGET_MAX_LENGTH);
        m_bulkTargetBox.SetInputFilter(IsDigitCharacter);
        m_bulkTargetBox.SetOnSubmit([this] { RequestBulkTarget(); });       // Enter
        m_bulkTargetButton.SetOnClick([this] { RequestBulkTarget(); });     // 버튼

        // 슬롯 표: 이름 · 계산 · 선택 재료 칸은 누르기, 단계 칸은 편집
        m_slotGrid.SetEditInput(false, IsDigitCharacter);
        m_slotGrid.SetOnCellClicked([this](std::size_t row, std::size_t column)
        {
            if (const auto onSlotCellClicked{ m_onSlotCellClicked }) onSlotCellClicked(row, static_cast<RefineSlotColumn>(column));
        });
        m_slotGrid.SetOnCellEdited([this](std::size_t row, std::size_t column, const std::wstring& text)
        {
            if (const auto onSlotCellEdited{ m_onSlotCellEdited }) onSlotCellEdited(row, static_cast<RefineSlotColumn>(column), text);
        });

        // 재료 표: 거래 칸은 누르기, 가격 · 보유 칸은 편집
        m_materialGrid.SetEditInput(false, IsPriceCharacter);
        m_materialGrid.SetOnCellClicked([this](std::size_t row, std::size_t column)
        {
            if (const auto onMaterialCellClicked{ m_onMaterialCellClicked }) onMaterialCellClicked(row, static_cast<RefineMaterialColumn>(column));
        });
        m_materialGrid.SetOnCellEdited([this](std::size_t row, std::size_t column, const std::wstring& text)
        {
            if (const auto onMaterialCellEdited{ m_onMaterialCellEdited }) onMaterialCellEdited(row, static_cast<RefineMaterialColumn>(column), text);
        });

        // 1회 비용 표: 수량 칸 편집
        m_costGrid.SetEditInput(false, IsPriceCharacter);
        m_costGrid.SetShowVerticalLines(true);   // 입력 표는 열 경계 표시
        m_costGrid.SetOnCellEdited([this](std::size_t row, std::size_t column, const std::wstring& text)
        {
            if (const auto onCostCellEdited{ m_onCostCellEdited }) onCostCellEdited(row, static_cast<RefineCostColumn>(column), text);
        });

        // 단계별 상세 표: 읽기 전용, 행 단위 선택
        m_stageGrid.SetSelectionMode(UI::GridSelectionMode::SELECT_ROW);
    }

    RefineSimulatorView::~RefineSimulatorView() = default;

    void RefineSimulatorView::SetOnRefresh(std::function<void()> onRefresh)
    {
        m_onRefresh = std::move(onRefresh);
    }

    void RefineSimulatorView::SetOnAutoRefreshChanged(std::function<void(bool isEnabled)> onAutoRefreshChanged)
    {
        m_onAutoRefreshChanged = std::move(onAutoRefreshChanged);
    }

    void RefineSimulatorView::SetOnLookup(std::function<void(const std::wstring& characterName)> onLookup)
    {
        m_onLookup = std::move(onLookup);   // 조회 알림 연결
    }

    void RefineSimulatorView::SetOnCalculate(std::function<void()> onCalculate)
    {
        m_onCalculate = std::move(onCalculate);   // 계산 알림 연결
    }

    void RefineSimulatorView::SetOnBulkTarget(std::function<void(const std::wstring& text)> onBulkTarget)
    {
        m_onBulkTarget = std::move(onBulkTarget);   // 일괄 목표 알림 연결
    }

    void RefineSimulatorView::SetOnSlotCellClicked(std::function<void(std::size_t row, RefineSlotColumn column)> onSlotCellClicked)
    {
        m_onSlotCellClicked = std::move(onSlotCellClicked);
    }

    void RefineSimulatorView::SetOnSlotCellEdited(std::function<void(std::size_t row, RefineSlotColumn column, const std::wstring& text)> onSlotCellEdited)
    {
        m_onSlotCellEdited = std::move(onSlotCellEdited);
    }

    void RefineSimulatorView::SetOnMaterialCellClicked(std::function<void(std::size_t row, RefineMaterialColumn column)> onMaterialCellClicked)
    {
        m_onMaterialCellClicked = std::move(onMaterialCellClicked);
    }

    void RefineSimulatorView::SetOnMaterialCellEdited(std::function<void(std::size_t row, RefineMaterialColumn column, const std::wstring& text)> onMaterialCellEdited)
    {
        m_onMaterialCellEdited = std::move(onMaterialCellEdited);
    }

    void RefineSimulatorView::SetOnCostCellEdited(std::function<void(std::size_t row, RefineCostColumn column, const std::wstring& text)> onCostCellEdited)
    {
        m_onCostCellEdited = std::move(onCostCellEdited);   // 1회 비용 편집 알림 연결
    }

    void RefineSimulatorView::SetAutoRefreshChecked(bool isChecked) noexcept
    {
        m_autoRefreshBox.SetChecked(isChecked);
    }

    bool RefineSimulatorView::IsAutoRefreshChecked() const noexcept
    {
        return m_autoRefreshBox.IsChecked();
    }

    void RefineSimulatorView::SetRefreshEnabled(bool isEnabled) noexcept
    {
        m_refreshButton.SetEnabled(isEnabled);
    }

    void RefineSimulatorView::SetStatusText(std::wstring text)
    {
        m_statusLabel.SetText(std::move(text));
    }

    void RefineSimulatorView::SetCharacterName(std::wstring name)
    {
        m_nameBox.SetText(std::move(name));   // 이름 입력 칸에 글자 반영
    }

    void RefineSimulatorView::SetLookupBusy(bool isBusy)
    {
        m_lookupButton.SetEnabled(!isBusy);   // 조회 중에는 버튼 비활성
        m_lookupButton.SetText(std::wstring{ isBusy ? LOOKUP_BUSY_TEXT : LOOKUP_TEXT });   // 조회 중이면 "조회 중..."
    }

    void RefineSimulatorView::SetCalculateBusy(bool isBusy)
    {
        m_calculateButton.SetEnabled(!isBusy);   // 계산 중에는 버튼 비활성
        m_calculateButton.SetText(std::wstring{ isBusy ? CALCULATE_BUSY_TEXT : CALCULATE_TEXT });   // 계산 중이면 "계산 중..."
    }

    void RefineSimulatorView::SetSummaryText(std::wstring text, bool isError)
    {
        m_summaryLabel.SetText(std::move(text));
        m_summaryLabel.SetColor(isError ? Theme::ALERT_TEXT_COLOR : Theme::TEXT_COLOR);   // 오류면 경고 색
    }

    // 슬롯 표 다시 채우기 (편집 칸 = 일반 칸 색, 읽기 전용 = 어두운 칸, 전환 칸 = 칩)
    void RefineSimulatorView::ShowSlots(const std::vector<RefineSlotRow>& rows)
    {
        const UI::GridCellStyle editableStyle{ Theme::CELL_BACK_COLOR, Theme::TEXT_COLOR };   // 편집 칸

        m_slotGrid.SetRowCount(rows.size());
        for (std::size_t row{}; row < rows.size(); ++row)   // 행마다
        {
            const RefineSlotRow& slot{ rows[row] };   // 행 내용
            const auto setCell{ [this, row](RefineSlotColumn column, const std::wstring& text, const UI::GridCellStyle& style, bool isEditable)
            {
                m_slotGrid.SetCellText(row, ToColumn(column), text);
                m_slotGrid.SetCellStyle(row, ToColumn(column), style);
                m_slotGrid.SetCellEditable(row, ToColumn(column), isEditable);
            } };

            const Core::Color& nameColor{ slot.m_isFocused ? Theme::ACCENT_COLOR : Theme::HEADER_TEXT_COLOR };   // 상세에 보이는 슬롯은 강조 색
            setCell(RefineSlotColumn::COLUMN_SLOT, slot.m_slotName, UI::GridCellStyle{ Theme::LABEL_BACK_COLOR, nameColor, Core::FontWeight::BOLD }, false);
            setCell(RefineSlotColumn::COLUMN_SELECTED, slot.m_selected, UI::GridCellStyle{ Theme::CELL_BACK_COLOR, GetToggleColor(slot.m_isSelected), Core::FontWeight::BOLD,
                UI::GridDecoration::DECORATION_CHIP, std::wstring{}, GetToggleColor(slot.m_isSelected) }, false);   // 포함 · 제외 칩
            setCell(RefineSlotColumn::COLUMN_START, slot.m_start, editableStyle, true);     // 현재 단계 편집
            setCell(RefineSlotColumn::COLUMN_TARGET, slot.m_target, editableStyle, true);   // 목표 단계 편집
            setCell(RefineSlotColumn::COLUMN_SUPPORT, slot.m_support, UI::GridCellStyle{ Theme::CELL_BACK_COLOR, GetToggleColor(slot.m_useSupport), Core::FontWeight::BOLD,
                UI::GridDecoration::DECORATION_CHIP, std::wstring{}, GetToggleColor(slot.m_useSupport) }, false);   // 선택 재료 칩

            const UI::GridCellStyle resultStyle{ Theme::READONLY_BACK_COLOR, slot.m_hasResult ? Theme::TEXT_COLOR : Theme::MUTED_TEXT_COLOR };   // 결과 칸
            setCell(RefineSlotColumn::COLUMN_EXPECTED_TRIES, slot.m_expectedTries, resultStyle, false);
            setCell(RefineSlotColumn::COLUMN_MAX_TRIES, slot.m_maxTries, resultStyle, false);
            setCell(RefineSlotColumn::COLUMN_DISTRIBUTION, slot.m_distribution, resultStyle, false);
            setCell(RefineSlotColumn::COLUMN_COST, slot.m_cost, UI::GridCellStyle{ Theme::READONLY_BACK_COLOR,
                slot.m_isCostMissing ? Theme::CAUTION_TEXT_COLOR : (slot.m_hasResult ? Theme::HIGHLIGHT_TEXT_COLOR : Theme::MUTED_TEXT_COLOR) }, false);   // 미입력 = 주의 색
        }
    }

    // 재료 표 다시 채우기 (가격 · 보유 = 편집 칸, 거래 칸 = 귀속이면 강조, 보유 부족 = 기대 소모 빨간 글자)
    void RefineSimulatorView::ShowMaterials(const std::vector<RefineMaterialRow>& rows)
    {
        const UI::GridCellStyle readonlyStyle{ Theme::READONLY_BACK_COLOR, Theme::TEXT_COLOR };   // 읽기 전용 칸

        m_materialGrid.SetRowCount(rows.size());
        for (std::size_t row{}; row < rows.size(); ++row)   // 행마다
        {
            const RefineMaterialRow& material{ rows[row] };   // 행 내용
            const auto setCell{ [this, row](RefineMaterialColumn column, const std::wstring& text, const UI::GridCellStyle& style, bool isEditable)
            {
                m_materialGrid.SetCellText(row, ToColumn(column), text);
                m_materialGrid.SetCellStyle(row, ToColumn(column), style);
                m_materialGrid.SetCellEditable(row, ToColumn(column), isEditable);
            } };

            setCell(RefineMaterialColumn::COLUMN_NAME, material.m_name, UI::GridCellStyle{ Theme::LABEL_BACK_COLOR, Theme::HEADER_TEXT_COLOR }, false);
            setCell(RefineMaterialColumn::COLUMN_PRICE, material.m_price,
                material.m_isPriceEditable ? UI::GridCellStyle{ Theme::CELL_BACK_COLOR, Theme::TEXT_COLOR } : readonlyStyle, material.m_isPriceEditable);
            setCell(RefineMaterialColumn::COLUMN_TRADE, material.m_trade,
                UI::GridCellStyle{ Theme::CELL_BACK_COLOR, material.m_isBound ? Theme::CAUTION_TEXT_COLOR : Theme::NOTICE_SUCCESS_COLOR, Core::FontWeight::BOLD,
                    UI::GridDecoration::DECORATION_CHIP, std::wstring{}, material.m_isBound ? Theme::CAUTION_TEXT_COLOR : Theme::NOTICE_SUCCESS_COLOR }, false);   // 거래 · 귀속 칩
            setCell(RefineMaterialColumn::COLUMN_OWNED, material.m_owned, UI::GridCellStyle{ Theme::CELL_BACK_COLOR, Theme::TEXT_COLOR }, true);   // 보유 수량 = 편집 칸
            setCell(RefineMaterialColumn::COLUMN_AMOUNT, material.m_amount,
                material.m_isShort ? UI::GridCellStyle{ Theme::READONLY_BACK_COLOR, Theme::UP_TEXT_COLOR } : readonlyStyle, false);   // 보유가 모자라면 빨간 글자
            setCell(RefineMaterialColumn::COLUMN_COST, material.m_cost, UI::GridCellStyle{ Theme::READONLY_BACK_COLOR, Theme::HIGHLIGHT_TEXT_COLOR }, false);
        }
    }

    // 1회 비용 표 다시 채우기 (계산에 쓰이는 구간 = 일반 칸, 안 쓰이는 구간 = 흐린 칸, 쓰이는데 비면 주의 색)
    void RefineSimulatorView::ShowCosts(const std::vector<RefineCostRow>& rows)
    {
        m_costGrid.SetRowCount(rows.size());
        for (std::size_t row{}; row < rows.size(); ++row)   // 행마다
        {
            const RefineCostRow& cost{ rows[row] };   // 행 내용
            const auto setCell{ [this, row](RefineCostColumn column, const std::wstring& text, const UI::GridCellStyle& style, bool isEditable)
            {
                m_costGrid.SetCellText(row, ToColumn(column), text);
                m_costGrid.SetCellStyle(row, ToColumn(column), style);
                m_costGrid.SetCellEditable(row, ToColumn(column), isEditable);
            } };

            const Core::Color& labelColor{ cost.m_isMissing ? Theme::CAUTION_TEXT_COLOR : (cost.m_isUsed ? Theme::HEADER_TEXT_COLOR : Theme::MUTED_TEXT_COLOR) };   // 구간 글자색
            const UI::GridCellStyle labelStyle{ Theme::LABEL_BACK_COLOR, labelColor, cost.m_isUsed ? Core::FontWeight::BOLD : Core::FontWeight::NORMAL };   // 이름 칸
            const UI::GridCellStyle inputStyle{ Theme::CELL_BACK_COLOR, cost.m_isUsed ? Theme::TEXT_COLOR : Theme::MUTED_TEXT_COLOR };   // 입력 칸
            setCell(RefineCostColumn::COLUMN_KIND, cost.m_kind, labelStyle, false);
            setCell(RefineCostColumn::COLUMN_BAND, cost.m_band, labelStyle, false);
            setCell(RefineCostColumn::COLUMN_RATE, cost.m_rate, UI::GridCellStyle{ Theme::READONLY_BACK_COLOR, Theme::TEXT_COLOR }, false);
            setCell(RefineCostColumn::COLUMN_STONE, cost.m_stone, inputStyle, true);
            setCell(RefineCostColumn::COLUMN_FUSION, cost.m_fusion, inputStyle, true);
            setCell(RefineCostColumn::COLUMN_GOLD, cost.m_gold, inputStyle, true);
        }
    }

    // 단계별 상세 + 총 기대 골드 (비용 미입력 행 = 주의 색)
    void RefineSimulatorView::ShowStages(std::wstring title, std::wstring totalText, const std::vector<RefineStageRow>& rows)
    {
        m_stagePanel.m_title = std::move(title);      // 카드 제목 (슬롯 이름 포함)
        m_totalLabel.SetText(std::move(totalText));   // 머리말 오른쪽 총액

        m_stageGrid.SetRowCount(rows.size());
        for (std::size_t row{}; row < rows.size(); ++row)   // 행마다
        {
            const RefineStageRow& stage{ rows[row] };   // 행 내용
            m_stageGrid.SetCellText(row, STAGE_COL_STAGE, stage.m_stage);
            m_stageGrid.SetCellText(row, STAGE_COL_RATE, stage.m_rate);
            m_stageGrid.SetCellText(row, STAGE_COL_EXPECTED, stage.m_expectedTries);
            m_stageGrid.SetCellText(row, STAGE_COL_MAX, stage.m_maxTries);
            m_stageGrid.SetCellText(row, STAGE_COL_ATTEMPT, stage.m_attemptCost);
            m_stageGrid.SetCellText(row, STAGE_COL_COST, stage.m_expectedCost);
            m_stageGrid.SetCellText(row, STAGE_COL_CUMULATIVE, stage.m_cumulative);
            for (std::size_t column{}; column < STAGE_COLUMN_COUNT; ++column)   // 열마다 모양
            {
                const bool isCostColumn{ column == STAGE_COL_ATTEMPT || column == STAGE_COL_COST || column == STAGE_COL_CUMULATIVE };   // 골드 열
                const Core::Color& textColor{ isCostColumn && stage.m_isCostMissing ? Theme::CAUTION_TEXT_COLOR
                    : (column == STAGE_COL_CUMULATIVE ? Theme::HIGHLIGHT_TEXT_COLOR : Theme::TEXT_COLOR) };   // 글자색
                const bool isStrong{ column == STAGE_COL_STAGE || column == STAGE_COL_CUMULATIVE };   // 굵게
                m_stageGrid.SetCellStyle(row, column, UI::GridCellStyle{ Theme::CELL_BACK_COLOR, textColor, isStrong ? Core::FontWeight::BOLD : Core::FontWeight::NORMAL });
            }
        }
    }

    void RefineSimulatorView::Update(double deltaSeconds)
    {
        m_host.Update(deltaSeconds);
    }

    void RefineSimulatorView::Render(Core::Renderer& renderer, const Core::RectF& contentArea)
    {
        Layout(contentArea);
        RenderPanels(renderer);
        m_host.Render(renderer);
    }

    bool RefineSimulatorView::HandleInput(const Core::InputEvent& event)
    {
        return m_host.HandleInput(event);
    }

    Core::CursorShape RefineSimulatorView::GetCursor() const noexcept
    {
        return m_host.GetCursor();
    }

    void RefineSimulatorView::SuspendFocus()
    {
        m_host.SuspendFocus();
    }

    void RefineSimulatorView::RestoreFocus()
    {
        m_host.RestoreFocus();
    }

    // 상단 바 / 슬롯 카드(설정 줄 + 슬롯 표) / (재료 카드 | 1회 비용 카드 | 단계별 상세 카드)
    void RefineSimulatorView::Layout(const Core::RectF& contentArea)
    {
        if (m_hasLayout && m_layoutArea == contentArea) return;   // 크기가 같으면 그대로
        m_layoutArea = contentArea;
        m_hasLayout = true;

        const float left{ contentArea.m_left + PAGE_PADDING };      // 왼쪽 끝
        const float right{ contentArea.m_right - PAGE_PADDING };    // 오른쪽 끝
        const float barTop{ contentArea.m_top + PAGE_PADDING };     // 상단 바 위
        const float barBottom{ barTop + Theme::CONTROL_HEIGHT };    // 상단 바 아래

        // 줄 하나에 왼쪽부터 차례로 배치
        const auto placeRow{ [](float& x, float top, UI::Control& control, float width, float gapAfter)
        {
            control.SetBounds(Core::RectF{ x, top, x + width, top + Theme::CONTROL_HEIGHT });
            x += width + gapAfter;
        } };

        // 상단 바: [시세 갱신] [5분마다 자동 갱신] 상태
        float x{ left };
        placeRow(x, barTop, m_refreshButton, REFRESH_BUTTON_WIDTH, GROUP_GAP);
        placeRow(x, barTop, m_autoRefreshBox, AUTO_REFRESH_WIDTH, SECTION_GAP);
        m_statusLabel.SetBounds(Core::RectF{ x, barTop, std::max(x, right), barBottom });

        // 슬롯 카드: 머리말 + 설정 줄 + 슬롯 표 + 안내 줄 (8행이 모두 보이는 높이)
        const float setupTop{ barBottom + PageLayout::CARD_GAP };
        const float setupHeight{ PageLayout::CARD_HEADER_HEIGHT + GROUP_GAP + Theme::CONTROL_HEIGHT + GROUP_GAP + m_slotGrid.GetPreferredHeight() + PageLayout::TABLE_FOOTER_HEIGHT };
        const Core::RectF setupInner{ LayoutPanel(m_setupPanel, Core::RectF{ left, setupTop, right, setupTop + setupHeight }) };

        x = setupInner.m_left;
        const float settingTop{ setupInner.m_top };
        placeRow(x, settingTop, m_nameBox, NAME_BOX_WIDTH, LABEL_GAP);                       // 캐릭터 이름 칸
        placeRow(x, settingTop, m_lookupButton, LOOKUP_BUTTON_WIDTH, SECTION_GAP);           // 조회 버튼
        placeRow(x, settingTop, m_bulkTargetLabel, BULK_TARGET_LABEL_WIDTH, LABEL_GAP);      // 일괄 목표 이름표
        placeRow(x, settingTop, m_bulkTargetBox, BULK_TARGET_BOX_WIDTH, LABEL_GAP);          // 일괄 목표 칸
        placeRow(x, settingTop, m_bulkTargetButton, BULK_APPLY_WIDTH, SECTION_GAP);          // 적용 버튼
        placeRow(x, settingTop, m_calculateButton, CALCULATE_BUTTON_WIDTH, SECTION_GAP);     // 계산 버튼
        m_summaryLabel.SetBounds(Core::RectF{ m_setupPanel.m_bounds.m_left + HEADER_RIGHT_LEFT_OFFSET, m_setupPanel.m_bounds.m_top,
            m_setupPanel.m_bounds.m_right - PageLayout::CARD_PADDING, m_setupPanel.m_bounds.m_top + PageLayout::CARD_HEADER_HEIGHT });   // 요약은 카드 머리말 오른쪽에

        const float slotTop{ settingTop + Theme::CONTROL_HEIGHT + GROUP_GAP };
        m_slotGrid.SetBounds(Core::RectF{ setupInner.m_left, slotTop, setupInner.m_right, std::max(slotTop, setupInner.m_bottom) });

        // 아래: 재료 카드 | 1회 비용 카드 | 단계별 상세 카드
        const float bodyTop{ m_setupPanel.m_bounds.m_bottom + PageLayout::CARD_GAP };
        const float bodyBottom{ std::max(bodyTop + MIN_GRID_HEIGHT, contentArea.m_bottom - PAGE_PADDING) };
        const float usableWidth{ right - left - PageLayout::CARD_GAP * 2.0f };   // 카드 사이 간격 두 개를 뺀 너비
        const float materialRight{ left + usableWidth * MATERIAL_PANEL_RATIO };  // 재료 카드 오른쪽
        const float costLeft{ materialRight + PageLayout::CARD_GAP };            // 1회 비용 카드 왼쪽
        const float costRight{ costLeft + usableWidth * COST_PANEL_RATIO };      // 1회 비용 카드 오른쪽
        m_materialGrid.SetBounds(LayoutPanel(m_materialPanel, Core::RectF{ left, bodyTop, materialRight, bodyBottom }));
        m_costGrid.SetBounds(LayoutPanel(m_costPanel, Core::RectF{ costLeft, bodyTop, costRight, bodyBottom }));

        const Core::RectF stageInner{ LayoutPanel(m_stagePanel, Core::RectF{ costRight + PageLayout::CARD_GAP, bodyTop, right, bodyBottom }) };
        m_totalLabel.SetBounds(Core::RectF{ m_stagePanel.m_bounds.m_left + HEADER_RIGHT_LEFT_OFFSET, m_stagePanel.m_bounds.m_top,
            m_stagePanel.m_bounds.m_right - PageLayout::CARD_PADDING, m_stagePanel.m_bounds.m_top + PageLayout::CARD_HEADER_HEIGHT });   // 총 골드는 카드 머리말 오른쪽에
        m_stageGrid.SetBounds(Core::RectF{ stageInner.m_left, stageInner.m_top, stageInner.m_right, std::max(stageInner.m_top, stageInner.m_bottom + PageLayout::TABLE_FOOTER_HEIGHT - GROUP_GAP) });   // 상세 표는 안내 줄 없이 카드 끝까지
    }

    void RefineSimulatorView::RequestLookup()
    {
        m_nameBox.CommitComposition();   // 조합 중인 한글 마지막 글자까지 포함
        if (const auto onLookup{ m_onLookup }) onLookup(m_nameBox.GetText());   // 등록된 콜백에 이름 알림
    }

    void RefineSimulatorView::RequestBulkTarget()
    {
        if (const auto onBulkTarget{ m_onBulkTarget }) onBulkTarget(m_bulkTargetBox.GetText());   // 등록된 콜백에 글자 알림
    }

    // 카드 본문 영역: 머리말 · 위 여백 · 아래 안내 줄 자리를 뺀 안쪽
    Core::RectF RefineSimulatorView::LayoutPanel(Panel& panel, const Core::RectF& bounds) const
    {
        panel.m_bounds = bounds;
        const float top{ bounds.m_top + PageLayout::CARD_HEADER_HEIGHT + GROUP_GAP };   // 머리말 + 위 여백 아래
        return Core::RectF{ bounds.m_left + PageLayout::CARD_PADDING, top,
            bounds.m_right - PageLayout::CARD_PADDING, std::max(top, bounds.m_bottom - PageLayout::TABLE_FOOTER_HEIGHT) };
    }

    // 카드: 피그마 머리말(영문 소제목 + 제목) + 표 아래 안내 줄 (단계별 상세 카드는 안내 줄 없음)
    void RefineSimulatorView::RenderPanels(Core::Renderer& renderer) const
    {
        for (const Panel* panel : { &m_setupPanel, &m_materialPanel, &m_costPanel, &m_stagePanel })
        {
            PageLayout::DrawCardWithHeader(renderer, panel->m_bounds, panel->m_eyebrow, panel->m_title);   // 카드 + 머리말
        }

        const auto drawFooter{ [&renderer](const Panel& panel, std::wstring_view text)
        {
            PageLayout::DrawTableFooter(renderer, Core::RectF{ panel.m_bounds.m_left, panel.m_bounds.m_bottom - PageLayout::TABLE_FOOTER_HEIGHT,
                panel.m_bounds.m_right, panel.m_bounds.m_bottom }, text, std::wstring_view{});   // 카드 맨 아래 안내 줄
        } };
        drawFooter(m_setupPanel, SETUP_FOOTER_TEXT);         // 슬롯 표 사용법
        drawFooter(m_materialPanel, MATERIAL_FOOTER_TEXT);   // 재료 표 사용법
        drawFooter(m_costPanel, COST_FOOTER_TEXT);           // 1회 비용 표 사용법
    }
}
