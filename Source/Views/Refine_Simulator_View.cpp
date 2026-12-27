module LostArkMultiTool.Views.RefineSimulatorView;

import std;
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Core.Platform;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Views.FinderViewBase;   // 부품 묶음 · 세로 스크롤 공통 바탕
import LostArkMultiTool.Views.PageLayout;
import LostArkMultiTool.Views.Theme;
import LostArkMultiTool.Views.UI.Button;
import LostArkMultiTool.Views.UI.CheckBox;
import LostArkMultiTool.Views.UI.ComboBox;   // 1회 비용 묶음 목록
import LostArkMultiTool.Views.UI.ControlHost;
import LostArkMultiTool.Views.UI.Grid;
import LostArkMultiTool.Views.UI.Label;
import LostArkMultiTool.Views.UI.TextBox;

namespace LostArkMultiTool::Views
{
    namespace
    {
        // 열 너비 = 가장 긴 글자(맑은 고딕 실측, DIP) + 칸 좌우 여백 20 (칩은 안쪽 여백 16 더함) → 합계가 표 최소 너비
        // ===== 슬롯 표 =====
        constexpr std::size_t SLOT_COLUMN_COUNT{ static_cast<std::size_t>(RefineSlotColumn::COLUMN_COUNT) };   // 열 수
        constexpr std::array<std::wstring_view, SLOT_COLUMN_COUNT> SLOT_HEADERS{
            L"슬롯", L"계산", L"현재", L"목표", L"선택 재료", L"기대 시도", L"장기백", L"중앙 · 불운 10%", L"골드(보유 전)" };   // 머리글
        constexpr std::array<float, SLOT_COLUMN_COUNT> SLOT_WIDTHS{   // 열 너비
            64.0f,      // "허리띠" 굵게 42
            64.0f,      // 칩 "포함" 26
            56.0f,      // "현재" 26 (두 자리 숫자를 고치는 칸이라 여유)
            56.0f,      // "목표" 26
            86.0f,      // 칩 "바늘 씀" 47
            80.0f,      // "9,999.9회" 59
            78.0f,      // "99,999회" 56
            132.0f,     // "99,999 · 99,999회" 110
            104.0f };   // "10,000.0만 G" 81 · 머리글 "골드(보유 전)" 79 → 합계 720
        // 열 정렬
        constexpr std::array<Core::TextAlign, SLOT_COLUMN_COUNT> SLOT_ALIGNS{ Core::TextAlign::LEADING, Core::TextAlign::CENTER, Core::TextAlign::TRAILING, Core::TextAlign::TRAILING,
            Core::TextAlign::CENTER, Core::TextAlign::TRAILING, Core::TextAlign::TRAILING, Core::TextAlign::TRAILING, Core::TextAlign::TRAILING };   // 이름 왼쪽 · 칩 가운데 · 숫자 오른쪽

        // ===== 재료 표 =====
        constexpr std::size_t MATERIAL_COLUMN_COUNT{ static_cast<std::size_t>(RefineMaterialColumn::COLUMN_COUNT) };   // 열 수
        constexpr std::array<std::wstring_view, MATERIAL_COLUMN_COUNT> MATERIAL_HEADERS{ L"재료", L"가격", L"거래", L"보유", L"기대 소모", L"비용" };   // 머리글
        constexpr std::array<float, MATERIAL_COLUMN_COUNT> MATERIAL_WIDTHS{   // 열 너비
            144.0f,     // "루멘테르 융화 재료" 122
            82.0f,      // "9,999,999" 61
            118.0f,     // 칩 "귀속(보유량)" 80
            90.0f,      // "99,999,999" 68
            90.0f,      // "99,999,999" 68
            204.0f };   // "99,999,999 (부족 99,999,999)" 182 → 합계 728
        constexpr std::array<Core::TextAlign, MATERIAL_COLUMN_COUNT> MATERIAL_ALIGNS{ Core::TextAlign::LEADING, Core::TextAlign::TRAILING, Core::TextAlign::CENTER,   // 열 정렬
            Core::TextAlign::TRAILING, Core::TextAlign::TRAILING, Core::TextAlign::TRAILING };   // 이름 왼쪽 · 칩 가운데 · 숫자 오른쪽

        // ===== 1회 시도 비용 표 =====
        constexpr std::size_t COST_COLUMN_COUNT{ static_cast<std::size_t>(RefineCostColumn::COLUMN_COUNT) };   // 열 수
        constexpr std::array<std::wstring_view, COST_COLUMN_COUNT> COST_HEADERS{ L"단계", L"확률", L"파괴석 · 수호석", L"루멘테르", L"골드", L"불씨 · 바늘" };   // 머리글
        constexpr std::array<float, COST_COLUMN_COUNT> COST_WIDTHS{   // 열 너비
            80.0f,     // "24 → 25" 굵게 57
            56.0f,     // "30%" 27
            112.0f,    // 머리글 "파괴석 · 수호석" 91
            84.0f,     // "99,999.99" 61
            94.0f,     // "999,999.99" 굵게 72
            88.0f };   // 머리글 "불씨 · 바늘" 65 → 합계 514
        constexpr std::array<Core::TextAlign, COST_COLUMN_COUNT> COST_ALIGNS{ Core::TextAlign::LEADING, Core::TextAlign::TRAILING, Core::TextAlign::TRAILING,   // 열 정렬
            Core::TextAlign::TRAILING, Core::TextAlign::TRAILING, Core::TextAlign::TRAILING };   // 단계 왼쪽 · 숫자 오른쪽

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
        constexpr std::array<float, STAGE_COLUMN_COUNT> STAGE_WIDTHS{   // 열 너비
            80.0f,      // "24 → 25" 굵게 57
            86.0f,      // "60% (2배)" 63
            80.0f,      // "9,999.9회" 59
            78.0f,      // "99,999회" 56
            104.0f,     // "10,000.0만 G" 82
            104.0f,     // "10,000.0만 G" 82
            108.0f };   // "10,000.0만 G" 굵게 86 → 합계 640
        // 열 정렬
        constexpr std::array<Core::TextAlign, STAGE_COLUMN_COUNT> STAGE_ALIGNS{ Core::TextAlign::LEADING, Core::TextAlign::TRAILING, Core::TextAlign::TRAILING, Core::TextAlign::TRAILING,
            Core::TextAlign::TRAILING, Core::TextAlign::TRAILING, Core::TextAlign::TRAILING };   // 단계 왼쪽 · 숫자 오른쪽

        // ===== 글자 =====
        constexpr std::wstring_view REFRESH_TEXT{ L"시세 갱신" };                    // 시세 갱신 버튼
        constexpr std::wstring_view AUTO_REFRESH_FORMAT{ L"{}분마다 자동 갱신" };    // 자동 갱신 체크
        constexpr std::wstring_view INITIAL_STATUS_TEXT{ L"아직 조회하지 않았어요." };   // 처음 상태 줄
        constexpr std::wstring_view NAME_PLACEHOLDER{ L"캐릭터 이름" };              // 이름 입력 칸 안내 글자
        constexpr std::wstring_view LOOKUP_TEXT{ L"조회" };                          // 조회 버튼 글자
        constexpr std::wstring_view LOOKUP_BUSY_TEXT{ L"조회 중..." };               // 조회 중 버튼 글자
        constexpr std::wstring_view BULK_TARGET_PLACEHOLDER{ L"25" };                // 일괄 목표 칸 안내 글자
        constexpr std::wstring_view BULK_APPLY_TEXT{ L"적용" };                      // 일괄 목표 적용 버튼
        constexpr std::wstring_view CALCULATE_TEXT{ L"계산" };                       // 계산 버튼 글자
        constexpr std::wstring_view CALCULATE_BUSY_TEXT{ L"계산 중..." };            // 계산 중 버튼 글자
        constexpr std::wstring_view SETUP_TITLE{ L"슬롯 재련" };                     // 슬롯 카드 제목
        constexpr std::wstring_view SETUP_FOOTER_TEXT{ L"슬롯 이름 = 단계별 상세 · 계산 · 선택 재료 칸 = 누르면 전환 · 현재 · 목표 = 직접 입력 (0~25)" };   // 슬롯 표 아래 안내
        constexpr std::wstring_view MATERIAL_TITLE{ L"재료 가격 · 보유" };           // 재료 카드 제목
        constexpr std::wstring_view MATERIAL_FOOTER_TEXT{ L"거래 = 필요한 만큼 전부 비용 · 귀속(보유량) = 보유를 먼저 쓰고 부족분만 비용 (거래 칸을 누르면 전환)" };   // 재료 표 아래 안내
        constexpr std::wstring_view COST_TITLE{ L"1회 시도 비용" };                  // 1회 비용 카드 제목
        constexpr std::wstring_view COST_FOOTER_TEXT{ L"칸을 고치면 그 값으로 계산해요 · 비우면 원래 값으로 돌아가요" };   // 1회 비용 표 아래 안내
        constexpr std::wstring_view STAGE_TITLE{ L"단계별 상세" };                   // 단계별 상세 카드 제목 (기본)
        constexpr std::wstring_view STAGE_EMPTY_TITLE{ L"보여 줄 단계가 없어요" };    // 단계별 상세가 비었을 때
        constexpr std::wstring_view STAGE_EMPTY_HINT{ L"슬롯을 [포함]으로 두고 목표를 현재보다 높게 넣은 뒤 슬롯 이름을 누르세요." };   // 할 일
        constexpr std::size_t BULK_TARGET_MAX_LENGTH{ 2 };   // 일괄 목표 최대 글자 수 (0~25)
        constexpr std::size_t NAME_MAX_LENGTH{ 20 };         // 캐릭터 이름 최대 글자 수 (전투력 시뮬레이터와 같음)

        // ===== 입력 줄 (왼쪽부터, 칸 너비 = 가장 긴 글자 + 부품 안쪽 여백) =====
        constexpr std::size_t FIELD_NAME{ 0 };          // 캐릭터 이름
        constexpr std::size_t FIELD_LOOKUP{ 1 };        // [조회]
        constexpr std::size_t FIELD_BULK{ 2 };          // 일괄 목표
        constexpr std::size_t FIELD_BULK_APPLY{ 3 };    // [적용]
        constexpr std::size_t FIELD_CALCULATE{ 4 };     // [계산]
        constexpr std::size_t FIELD_REFRESH{ 5 };       // [시세 갱신]
        constexpr std::size_t FIELD_AUTO{ 6 };          // 자동 갱신 체크
        constexpr std::size_t FIELD_COUNT{ 7 };         // 칸 수
        constexpr std::array<std::wstring_view, FIELD_COUNT> FIELD_NAMES{ L"캐릭터 이름", L"", L"포함 슬롯 목표", L"", L"", L"", L"" };   // 버튼 · 체크는 이름 없음
        constexpr std::array<PageLayout::FieldSize, FIELD_COUNT> FIELD_SIZES{ {   // 칸마다 최소 너비 · 남는 너비를 받는 비율
            { 192.0f, 0.0f },       // 한글 12자 이름 168 + 여백 24
            { 86.0f, 0.0f },        // "조회 중..." 굵게 58 + 여백
            { 92.0f, 0.0f },        // 위 이름 "포함 슬롯 목표" 88
            { 64.0f, 0.0f },        // "적용" 굵게 28 + 여백
            { 92.0f, 0.0f },        // "계산 중..." 굵게 58 + 여백
            { 104.0f, 0.0f },       // "시세 갱신" 굵게 61 + 여백
            { 148.0f, 0.0f } } };   // 체크 26 + "5분마다 자동 갱신" 116 → 합계 778 + 간격 72 = 850 (본문 884에서 한 줄)

        // ===== 배치 (DIP) =====
        constexpr float BOTH_INSETS{ PageLayout::GRID_CARD_INSET + PageLayout::GRID_CARD_INSET };   // 카드와 표 사이 양쪽
        constexpr float SLOT_CARD_MIN_WIDTH{ std::accumulate(SLOT_WIDTHS.begin(), SLOT_WIDTHS.end(), BOTH_INSETS) };               // 슬롯 카드 최소 너비 (736)
        constexpr float MATERIAL_CARD_MIN_WIDTH{ std::accumulate(MATERIAL_WIDTHS.begin(), MATERIAL_WIDTHS.end(), BOTH_INSETS) };   // 재료 카드 최소 너비 (744)
        constexpr float COST_CARD_MIN_WIDTH{ std::accumulate(COST_WIDTHS.begin(), COST_WIDTHS.end(), BOTH_INSETS) };               // 1회 비용 카드 최소 너비 (530)
        constexpr float STAGE_CARD_MIN_WIDTH{ std::accumulate(STAGE_WIDTHS.begin(), STAGE_WIDTHS.end(), BOTH_INSETS) };            // 단계별 상세 카드 최소 너비 (656)
        constexpr float RESULT_COLUMN_MIN_WIDTH{ std::max({ SLOT_CARD_MIN_WIDTH, MATERIAL_CARD_MIN_WIDTH, STAGE_CARD_MIN_WIDTH }) };   // 왼쪽 열(슬롯 · 재료 · 상세) 최소 너비 (744)
        constexpr float WIDE_BODY_WIDTH{ RESULT_COLUMN_MIN_WIDTH + PageLayout::CARD_GAP + COST_CARD_MIN_WIDTH };                       // 이 너비부터 (슬롯 · 재료 · 상세 | 1회 비용) 두 열 (1288)
        constexpr std::array WIDE_WEIGHTS{ RESULT_COLUMN_MIN_WIDTH, COST_CARD_MIN_WIDTH };       // 두 열 비율 (최소 너비 비율 → 양쪽 모두 최소 이상)
        constexpr float ALL_ROWS_HEIGHT{ 10'000.0f };       // 표 안에서 스크롤하지 않고 모든 행을 보임 (입력 표)
        constexpr float COST_KIND_BOX_WIDTH{ 104.0f };      // 1회 비용 묶음 목록 너비 ("방어구" 굵게 42 + 안쪽 여백 12 + 화살표 28 + 여유)
        constexpr float HALF{ 0.5f };                       // 가운데 맞춤
        constexpr float NO_FOOTER_HEIGHT{ 8.0f };           // 안내 줄이 없는 카드의 아래 여백
        constexpr float STATUS_LINE_HEIGHT{ 20.0f };        // 상태 줄 최소 높이 (한 줄)
        constexpr float SUMMARY_LEFT_OFFSET{ 110.0f };      // 슬롯 카드 제목 오른쪽 안내가 시작하는 자리 (여백 18 + "슬롯 재련" 74 + 간격)

        constexpr Core::TextStyle STATUS_TEXT_STYLE{ .m_size = Theme::FONT_SIZE_SMALL, .m_wrap = Core::TextWrap::WORD_WRAP };                                              // 상태 줄 (여러 줄)
        constexpr Core::TextStyle SUMMARY_TEXT_STYLE{ .m_size = Theme::FONT_SIZE_SMALL, .m_align = Core::TextAlign::TRAILING, .m_wrap = Core::TextWrap::WORD_WRAP };   // 슬롯 카드 제목 오른쪽 안내 (두 줄까지)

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

        // 머리글 · 너비 · 정렬 → 열 목록
        template <std::size_t Count>
        // 표 4개가 함께 씀
        [[nodiscard]] std::vector<UI::GridColumn> MakeColumns(const std::array<std::wstring_view, Count>& headers, const std::array<float, Count>& widths, const std::array<Core::TextAlign, Count>& aligns)
        {
            std::vector<UI::GridColumn> columns;   // 열 목록
            columns.reserve(Count);
            for (std::size_t column{}; column < Count; ++column)   // 열마다
            {
                columns.push_back(UI::GridColumn{ std::wstring{ headers[column] }, widths[column], aligns[column] });   // 머리글 · 너비 · 정렬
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
        , m_statusLabel{ m_host.Emplace<UI::Label>(std::wstring{ INITIAL_STATUS_TEXT }, STATUS_TEXT_STYLE, Theme::MUTED_TEXT_COLOR) }   // 상태 줄 (시세 · 조회 안내)
        , m_nameBox{ m_host.Emplace<UI::TextBox>(platform, std::wstring{ NAME_PLACEHOLDER }) }   // 이름 입력 칸
        , m_lookupButton{ m_host.Emplace<UI::Button>(std::wstring{ LOOKUP_TEXT }, UI::ButtonStyle::BUTTON_PRIMARY, nullptr) }   // 조회 버튼
        , m_bulkTargetBox{ m_host.Emplace<UI::TextBox>(platform, std::wstring{ BULK_TARGET_PLACEHOLDER }) }   // 일괄 목표 칸
        , m_bulkTargetButton{ m_host.Emplace<UI::Button>(std::wstring{ BULK_APPLY_TEXT }, UI::ButtonStyle::BUTTON_SECONDARY, nullptr) }   // 적용 버튼
        , m_calculateButton{ m_host.Emplace<UI::Button>(std::wstring{ CALCULATE_TEXT }, UI::ButtonStyle::BUTTON_PRIMARY, nullptr) }   // 계산 버튼
        , m_summaryLabel{ m_host.Emplace<UI::Label>(std::wstring{}, SUMMARY_TEXT_STYLE, Theme::TEXT_COLOR) }   // 슬롯 카드 제목 오른쪽 안내
        , m_slotGrid{ m_host.Emplace<UI::Grid>(platform, MakeColumns(SLOT_HEADERS, SLOT_WIDTHS, SLOT_ALIGNS), 0) }   // 슬롯 재련 표
        , m_materialGrid{ m_host.Emplace<UI::Grid>(platform, MakeColumns(MATERIAL_HEADERS, MATERIAL_WIDTHS, MATERIAL_ALIGNS), 0) }   // 재료 가격 · 보유 표
        , m_costKindBox{ m_host.Emplace<UI::ComboBox>() }   // 1회 비용 묶음 목록
        , m_costGrid{ m_host.Emplace<UI::Grid>(platform, MakeColumns(COST_HEADERS, COST_WIDTHS, COST_ALIGNS), 0) }   // 1회 시도 비용 표
        , m_stageGrid{ m_host.Emplace<UI::Grid>(platform, MakeColumns(STAGE_HEADERS, STAGE_WIDTHS, STAGE_ALIGNS), 0) }   // 단계별 상세 표
        , m_stageTitle{ STAGE_TITLE }   // 슬롯을 고르기 전 상세 카드 제목
    {
        // 표 행 높이 (칸이 많은 입력 표 3개는 낮게)
        m_slotGrid.SetRowHeight(Theme::GRID_ROW_HEIGHT_COMPACT);
        m_materialGrid.SetRowHeight(Theme::GRID_ROW_HEIGHT_COMPACT);   // 재료 표
        m_costGrid.SetRowHeight(Theme::GRID_ROW_HEIGHT_COMPACT);   // 1회 비용 표
        m_stageGrid.SetRowHeight(PageLayout::GRID_ROW_HEIGHT);

        // 입력 줄은 카드 밖이라 카드색 바탕으로
        m_nameBox.SetOnCard(false);
        m_bulkTargetBox.SetOnCard(false);   // 일괄 목표 칸도 같은 바탕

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

        // 1회 비용 묶음: 고르면 그 묶음의 표로 (내용은 매니저가 채움)
        m_costKindBox.SetOnSelectionChanged([this]   // 사용자가 다른 묶음을 골랐을 때
        {
            const std::optional<std::size_t> selected{ m_costKindBox.GetSelectedIndex() };   // 고른 번호
            if (const auto onCostKindChanged{ m_onCostKindChanged }; onCostKindChanged && selected.has_value()) onCostKindChanged(*selected);   // 매니저에 알림
        });   // 묶음 알림 연결 끝

        // 1회 비용 표: 수량 칸 편집
        m_costGrid.SetEditInput(false, IsPriceCharacter);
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

    void RefineSimulatorView::SetOnCostKindChanged(std::function<void(std::size_t kindIndex)> onCostKindChanged)   // 매니저가 연결
    {
        m_onCostKindChanged = std::move(onCostKindChanged);   // 1회 비용 묶음 알림 연결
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
        if (text == m_statusLabel.GetText()) return;   // 같은 글자면 다시 재지 않음
        m_statusLabel.SetText(std::move(text));
        m_isStatusDirty = true;                        // 줄 수가 달라질 수 있음
    }

    void RefineSimulatorView::SetHero(PageLayout::HeroCard hero, std::vector<PageLayout::KpiItem> items)   // 히어로 띠 내용 바꾸기 (다음 Render부터 보임)
    {
        m_hero = std::move(hero);         // 기대 골드
        m_kpiItems = std::move(items);    // 보조 숫자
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

    // 슬롯 표 다시 채우기 (편집 칸 = 어두운 입력 바탕, 읽기 전용 = 카드 바탕, 전환 칸 = 칩)
    void RefineSimulatorView::ShowSlots(const std::vector<RefineSlotRow>& rows)
    {
        const UI::GridCellStyle editableStyle{ Theme::INPUT_BACK_COLOR, Theme::TEXT_COLOR };   // 편집 칸

        if (m_slotGrid.GetRowCount() != rows.size()) InvalidateLayout();   // 행 수가 바뀌면 카드 높이도 바뀜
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
                slot.m_hasResult ? Theme::HIGHLIGHT_TEXT_COLOR : Theme::MUTED_TEXT_COLOR }, false);   // 보유 반영 전 골드
        }
    }

    // 재료 표 다시 채우기 (가격 · 보유 = 편집 칸, 거래 칸 = 귀속이면 강조, 귀속 재료의 보유 부족 = 기대 소모 빨간 글자)
    void RefineSimulatorView::ShowMaterials(const std::vector<RefineMaterialRow>& rows)
    {
        const UI::GridCellStyle readonlyStyle{ Theme::READONLY_BACK_COLOR, Theme::TEXT_COLOR };   // 읽기 전용 칸

        if (m_materialGrid.GetRowCount() != rows.size()) InvalidateLayout();   // 행 수가 바뀌면 카드 높이도 바뀜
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
                material.m_isPriceEditable ? UI::GridCellStyle{ Theme::INPUT_BACK_COLOR, Theme::TEXT_COLOR } : readonlyStyle, material.m_isPriceEditable);   // 골드 가격은 고칠 수 없음
            setCell(RefineMaterialColumn::COLUMN_TRADE, material.m_trade,
                UI::GridCellStyle{ Theme::CELL_BACK_COLOR, material.m_isBound ? Theme::CAUTION_TEXT_COLOR : Theme::NOTICE_SUCCESS_COLOR, Core::FontWeight::BOLD,
                    UI::GridDecoration::DECORATION_CHIP, std::wstring{}, material.m_isBound ? Theme::CAUTION_TEXT_COLOR : Theme::NOTICE_SUCCESS_COLOR }, false);   // 거래 · 귀속 칩
            setCell(RefineMaterialColumn::COLUMN_OWNED, material.m_owned, UI::GridCellStyle{ Theme::INPUT_BACK_COLOR, Theme::TEXT_COLOR }, true);   // 보유 수량 = 편집 칸
            setCell(RefineMaterialColumn::COLUMN_AMOUNT, material.m_amount,
                material.m_isShort ? UI::GridCellStyle{ Theme::READONLY_BACK_COLOR, Theme::UP_TEXT_COLOR } : readonlyStyle, false);   // 보유가 모자라면 빨간 글자
            setCell(RefineMaterialColumn::COLUMN_COST, material.m_cost, UI::GridCellStyle{ Theme::READONLY_BACK_COLOR, Theme::HIGHLIGHT_TEXT_COLOR }, false);
        }
    }

    void RefineSimulatorView::SetCostKinds(std::vector<std::wstring> names, std::size_t selectedIndex)   // 목록을 바꾸면 선택이 풀려 다시 고름
    {
        m_costKindBox.SetItems(std::move(names));         // 묶음 이름
        m_costKindBox.SetSelectedIndex(selectedIndex);    // 지금 보이는 묶음
    }

    // 1회 비용 표 다시 채우기 (계산에 쓰이는 단계 = 굵은 이름, 안 쓰이는 단계 = 흐린 글자, 고친 칸 = 굵은 강조 색)
    void RefineSimulatorView::ShowCosts(const std::vector<RefineCostRow>& rows)
    {
        if (m_costGrid.GetRowCount() != rows.size()) InvalidateLayout();   // 행 수가 바뀌면 카드 높이도 바뀜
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

            const Core::Color& textColor{ cost.m_isUsed ? Theme::TEXT_COLOR : Theme::MUTED_TEXT_COLOR };   // 쓰이지 않는 단계는 흐리게
            const auto setInput{ [&setCell, &textColor](RefineCostColumn column, const RefineCostCell& cell)   // 고칠 수 있는 칸
            {
                setCell(column, cell.m_text, UI::GridCellStyle{ Theme::INPUT_BACK_COLOR, cell.m_isChanged ? Theme::ACCENT_COLOR : textColor,   // 편집 칸 바탕 · 고친 칸이면 강조 색
                    cell.m_isChanged ? Core::FontWeight::BOLD : Core::FontWeight::NORMAL }, true);   // 고친 칸 = 굵은 강조 색
            } };
            const UI::GridCellStyle readonlyStyle{ Theme::READONLY_BACK_COLOR, textColor };   // 읽기 전용 칸
            setCell(RefineCostColumn::COLUMN_STAGE, cost.m_stage, UI::GridCellStyle{ Theme::LABEL_BACK_COLOR, cost.m_isUsed ? Theme::HEADER_TEXT_COLOR : Theme::MUTED_TEXT_COLOR,   // 쓰이는 단계면 밝은 글자
                cost.m_isUsed ? Core::FontWeight::BOLD : Core::FontWeight::NORMAL }, false);   // 단계 이름
            setCell(RefineCostColumn::COLUMN_RATE, cost.m_rate, readonlyStyle, false);         // 기본 확률
            setInput(RefineCostColumn::COLUMN_STONE, cost.m_stone);                            // 강화석
            setInput(RefineCostColumn::COLUMN_FUSION, cost.m_fusion);                          // 루멘테르
            setInput(RefineCostColumn::COLUMN_GOLD, cost.m_gold);                              // 골드
            setCell(RefineCostColumn::COLUMN_SUPPORT, cost.m_support, readonlyStyle, false);   // 선택 재료 전량
        }
    }

    // 단계별 상세 + 총 기대 골드
    void RefineSimulatorView::ShowStages(std::wstring title, std::wstring totalText, const std::vector<RefineStageRow>& rows)
    {
        m_stageTitle = std::move(title);      // 카드 제목 (슬롯 이름 포함)
        m_totalText = std::move(totalText);   // 제목 오른쪽 총액

        if (m_stageGrid.GetRowCount() != rows.size()) InvalidateLayout();   // 행 수가 바뀌면 카드 높이도 바뀜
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
                const Core::Color& textColor{ column == STAGE_COL_CUMULATIVE ? Theme::HIGHLIGHT_TEXT_COLOR : Theme::TEXT_COLOR };   // 누적만 골드색
                const bool isStrong{ column == STAGE_COL_STAGE || column == STAGE_COL_CUMULATIVE };   // 굵게
                m_stageGrid.SetCellStyle(row, column, UI::GridCellStyle{ Theme::CELL_BACK_COLOR, textColor, isStrong ? Core::FontWeight::BOLD : Core::FontWeight::NORMAL });
            }
        }
    }

    void RefineSimulatorView::Render(Core::Renderer& renderer, const Core::RectF& contentArea)
    {
        MeasureStatus(renderer, PageLayout::GetPageArea(contentArea).GetWidth());   // 상태 글자 높이 (여러 줄이면 아래 내용이 내려감)
        LayoutPage(contentArea);        // 크기 · 행 수 · 상태 줄 높이가 바뀌었으면 다시 배치
        RenderCards(renderer);          // 이름 · 히어로 · 카드 · 안내 줄
        m_host.Render(renderer);        // 부품
        RenderScrollThumb(renderer);    // 내용이 창보다 길 때만
    }

    // 상태 글자가 바뀌었거나 너비가 달라졌을 때만 다시 잼
    void RefineSimulatorView::MeasureStatus(Core::Renderer& renderer, float width)
    {
        if (!m_isStatusDirty && m_statusWidth == width) return;   // 그대로
        m_isStatusDirty = false;                                  // 잼
        m_statusWidth = width;                                    // 잰 너비 기억
        const float height{ std::max(STATUS_LINE_HEIGHT, std::ceil(m_statusLabel.MeasureHeight(renderer, width))) };   // 적어도 한 줄
        if (height == m_statusHeight) return;                     // 줄 수가 같음
        m_statusHeight = height;                                  // 새 높이
        InvalidateLayout();                                       // 아래 내용을 옮김
    }

    // 위에서부터: 입력 줄 → 상태 줄 → 히어로 띠 → 카드 4장 (넓으면 두 열, 좁으면 쌓기)
    float RefineSimulatorView::PlacePage(Core::RectF area, float viewHeight)
    {
        PlaceInputs(area);                                                          // 입력 줄 · 상태 줄
        m_heroBounds = PageLayout::TakeTop(area, PageLayout::HERO_BAND_HEIGHT);      // 히어로 띠

        const float width{ area.GetWidth() };                                       // 본문 너비
        if (width >= WIDE_BODY_WIDTH)                                               // 왼쪽 = 슬롯 · 재료 · 상세 | 오른쪽 = 1회 비용 (25단계라 가장 긴 표)
        {
            const std::vector<Core::RectF> columns{ PageLayout::SplitColumns(area, WIDE_WEIGHTS.size(), PageLayout::CARD_GAP, WIDE_WEIGHTS) };   // 두 열로 나눔
            Core::RectF left{ columns.front() };                                    // 왼쪽 열
            Core::RectF right{ columns.back() };                                    // 오른쪽 열
            PlaceCostCard(right);                                                   // 1회 비용
            PlaceSlotCard(left);                                                    // 슬롯 표
            PlaceMaterialCard(left);                                                // 재료
            PlaceStageCard(left, viewHeight);                                       // 한 화면을 넘으면 표 안에서 스크롤
        }
        else                                                                        // 좁은 창: 전체 너비로 쌓음
        {
            PlaceSlotCard(area);                // 결과가 있는 표를 맨 위에
            PlaceMaterialCard(area);            // 재료
            PlaceStageCard(area, viewHeight);   // 상세가 한 화면을 넘으면 표 안에서 스크롤
            PlaceCostCard(area);                // 1회 비용 (기본값이 들어 있어 볼 일이 적고 가장 길어서 맨 아래)
        }
        return std::max(m_costCard.m_bounds.m_bottom, m_stageCard.m_bounds.m_bottom);   // 가장 아래 카드
    }

    // 입력 줄: 캐릭터 이름 [조회] · 포함 슬롯 목표 [적용] · [계산] · [시세 갱신] · 자동 갱신 → 그 아래 상태 글자
    void RefineSimulatorView::PlaceInputs(Core::RectF& area)
    {
        m_fieldLabels = PageLayout::LayoutFieldRow(area, FIELD_SIZES);               // 좁으면 다음 줄로 넘어감
        m_nameBox.SetBounds(m_fieldLabels[FIELD_NAME].m_controlBounds);   // 캐릭터 이름
        m_lookupButton.SetBounds(m_fieldLabels[FIELD_LOOKUP].m_controlBounds);   // [조회]
        m_bulkTargetBox.SetBounds(m_fieldLabels[FIELD_BULK].m_controlBounds);   // 일괄 목표
        m_bulkTargetButton.SetBounds(m_fieldLabels[FIELD_BULK_APPLY].m_controlBounds);   // [적용]
        m_calculateButton.SetBounds(m_fieldLabels[FIELD_CALCULATE].m_controlBounds);   // [계산]
        m_refreshButton.SetBounds(m_fieldLabels[FIELD_REFRESH].m_controlBounds);   // [시세 갱신]
        m_autoRefreshBox.SetBounds(m_fieldLabels[FIELD_AUTO].m_controlBounds);   // 자동 갱신
        m_statusLabel.SetBounds(PageLayout::TakeTop(area, m_statusHeight));          // 상태 글자 (줄 수만큼 높음)
    }

    void RefineSimulatorView::PlaceSlotCard(Core::RectF& column)   // 슬롯 재련 카드 (제목 오른쪽 안내 포함)
    {
        const std::size_t rowCount{ m_slotGrid.GetRowCount() };                      // 8슬롯
        // 모든 행이 보이는 높이
        m_slotCard = PageLayout::LayoutTableCard(PageLayout::TakeTop(column, PageLayout::FitTableCardHeight(rowCount, ALL_ROWS_HEIGHT, Theme::GRID_ROW_HEIGHT_COMPACT)), rowCount == 0);
        m_slotGrid.SetBounds(m_slotCard.m_gridBounds);   // 표 부품 자리
        const Core::RectF& card{ m_slotCard.m_bounds };                              // 카드 전체
        const float summaryRight{ card.m_right - PageLayout::CARD_PADDING };         // 안내 오른쪽
        m_summaryLabel.SetBounds(Core::RectF{ std::min(summaryRight, card.m_left + SUMMARY_LEFT_OFFSET), card.m_top, summaryRight, card.m_top + PageLayout::CARD_HEADER_HEIGHT });   // 제목 오른쪽
    }

    void RefineSimulatorView::PlaceMaterialCard(Core::RectF& column)   // 재료 가격 · 보유 카드
    {
        const std::size_t rowCount{ m_materialGrid.GetRowCount() };                  // 재료 6종
        // 모든 행이 보이는 높이
        m_materialCard = PageLayout::LayoutTableCard(PageLayout::TakeTop(column, PageLayout::FitTableCardHeight(rowCount, ALL_ROWS_HEIGHT, Theme::GRID_ROW_HEIGHT_COMPACT)), rowCount == 0);
        m_materialGrid.SetBounds(m_materialCard.m_gridBounds);   // 표 부품 자리
    }

    void RefineSimulatorView::PlaceCostCard(Core::RectF& column)   // 1회 시도 비용 카드
    {
        const std::size_t rowCount{ m_costGrid.GetRowCount() };                      // 고른 묶음의 25단계
        // 모든 행이 보이는 높이
        m_costCard = PageLayout::LayoutTableCard(PageLayout::TakeTop(column, PageLayout::FitTableCardHeight(rowCount, ALL_ROWS_HEIGHT, Theme::GRID_ROW_HEIGHT_COMPACT)), rowCount == 0);
        m_costGrid.SetBounds(m_costCard.m_gridBounds);   // 표 부품 자리
        const Core::RectF& card{ m_costCard.m_bounds };                              // 카드 전체
        const float boxTop{ card.m_top + (PageLayout::CARD_HEADER_HEIGHT - PageLayout::CONTROL_HEIGHT) * HALF };   // 제목 줄 세로 가운데
        const float boxRight{ card.m_right - PageLayout::CARD_PADDING };             // 목록 오른쪽
        m_costKindBox.SetBounds(Core::RectF{ boxRight - COST_KIND_BOX_WIDTH, boxTop, boxRight, boxTop + PageLayout::CONTROL_HEIGHT });   // 제목 오른쪽 묶음 목록
    }

    void RefineSimulatorView::PlaceStageCard(Core::RectF& column, float availableHeight)   // 단계별 상세 카드 (남은 높이를 넘으면 표 안에서 스크롤)
    {
        const std::size_t rowCount{ m_stageGrid.GetRowCount() };                     // 단계 수 (최대 25)
        const float height{ PageLayout::FitTableCardHeight(rowCount, availableHeight, PageLayout::GRID_ROW_HEIGHT, NO_FOOTER_HEIGHT) };   // 안내 줄 없음
        m_stageCard = PageLayout::LayoutTableCard(PageLayout::TakeTop(column, height), rowCount == 0, NO_FOOTER_HEIGHT);   // 단계가 없으면 빈 안내 자리
        m_stageGrid.SetBounds(m_stageCard.m_gridBounds);   // 표 부품 자리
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

    // 부품 아래에 깔리는 것: 입력칸 이름 · 히어로 띠 · 카드 4장 (제목 + 표 아래 안내 줄)
    void RefineSimulatorView::RenderCards(Core::Renderer& renderer) const
    {
        for (std::size_t index{}; index < m_fieldLabels.size() && index < FIELD_NAMES.size(); ++index)   // 칸마다
        {
            PageLayout::DrawFieldLabel(renderer, m_fieldLabels[index].m_labelBounds, FIELD_NAMES[index]);   // 빈 이름은 그리지 않음
        }
        PageLayout::DrawHeroBand(renderer, m_heroBounds, m_hero, m_kpiItems);   // 기대 골드 + 보조 숫자

        const auto drawCard{ [&renderer](const PageLayout::TableCard& card, std::wstring_view title, std::wstring_view rightText, std::wstring_view footerText)   // 카드 한 장: 바탕 · 제목 · 아래 안내
        {
            PageLayout::DrawCard(renderer, card.m_bounds);                                             // 바탕
            PageLayout::DrawCardTitle(renderer, card.m_bounds, title, rightText);                       // 제목 · 오른쪽 글자
            PageLayout::DrawTableFooter(renderer, card.m_footerBounds, footerText, std::wstring_view{});   // 표 아래 안내
        } };
        drawCard(m_slotCard, SETUP_TITLE, {}, SETUP_FOOTER_TEXT);               // 슬롯 표 사용법 (제목 오른쪽 안내는 m_summaryLabel)
        drawCard(m_materialCard, MATERIAL_TITLE, {}, MATERIAL_FOOTER_TEXT);     // 재료 표 사용법
        drawCard(m_costCard, COST_TITLE, {}, COST_FOOTER_TEXT);                 // 1회 비용 표 사용법
        drawCard(m_stageCard, m_stageTitle, m_totalText, {});                   // 제목 오른쪽 = 전체 슬롯 총 골드
        if (m_stageGrid.GetRowCount() == 0) PageLayout::DrawEmptyState(renderer, m_stageCard.m_emptyBounds, STAGE_EMPTY_TITLE, STAGE_EMPTY_HINT);   // 빈 표 안내
    }
}
