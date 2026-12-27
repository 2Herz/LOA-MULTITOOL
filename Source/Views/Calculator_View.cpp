module LostArkMultiTool.Views.CalculatorView;

import std;
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Core.NumberFormat;
import LostArkMultiTool.Core.Platform;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Views.FinderViewBase;   // 부품 묶음 · 입력 전달 · 세로 스크롤 공통 바탕
import LostArkMultiTool.Views.PageLayout;
import LostArkMultiTool.Views.Theme;
import LostArkMultiTool.Views.UI.Button;
import LostArkMultiTool.Views.UI.CheckBox;
import LostArkMultiTool.Views.UI.ComboBox;
import LostArkMultiTool.Views.UI.ControlHost;
import LostArkMultiTool.Views.UI.Grid;
import LostArkMultiTool.Views.UI.LineChart;
import LostArkMultiTool.Views.UI.TextBox;

namespace LostArkMultiTool::Views
{
    namespace
    {
        // ===== 표 행 · 열 (재료마다 한 행 → 행 번호 = 재료 번호 - 1, 아래 두 행은 합계) =====
        constexpr std::size_t FIRST_MATERIAL{ 1 };                                                // 첫 재료 번호 (MAT_KEYS 0번은 구분)
        constexpr std::size_t MATERIAL_COUNT{ Core::APPConstants::MAT_COLUMN_COUNT - FIRST_MATERIAL };   // 재료 수 (2부 7종)
        constexpr std::size_t ROW_CHAR_TOTAL{ MATERIAL_COUNT };                                   // ★ 캐릭터 자산 ★
        constexpr std::size_t ROW_ROSTER_TOTAL{ MATERIAL_COUNT + 1 };                             // 표 맨 아래: 원정대 전체 자산
        constexpr std::size_t ROW_COUNT{ MATERIAL_COUNT + 2 };                                    // 행 수

        constexpr std::size_t COL_NAME{ 0 };             // 재료 이름
        constexpr std::size_t COL_QTY{ 1 };              // 보유수량 (편집 칸)
        constexpr std::size_t COL_PRICE{ 2 };            // 단가
        constexpr std::size_t COL_VALUE{ 3 };            // 재료값 (보유수량 × 단가)
        constexpr std::size_t COL_ROSTER{ 4 };           // 원정대 전체 보유수량
        constexpr std::size_t COLUMN_COUNT{ 5 };         // 열 수

        // 열마다 가장 긴 글자(맑은 고딕으로 잰 너비) + 칸 여백 20이 들어가는 너비 (DIP, 남는 너비는 이 비율로 나눔)
        constexpr float NAME_COLUMN_WIDTH{ 136.0f };     // "★ 캐릭터 자산 ★" 굵게 113
        constexpr float QTY_COLUMN_WIDTH{ 170.0f };      // "1,234,567 (▲1,234,567)" 148
        constexpr float PRICE_COLUMN_WIDTH{ 178.0f };    // "123,456.78 (▲12,345.67)" 156
        constexpr float VALUE_COLUMN_WIDTH{ 104.0f };    // "999,999,999" 굵게 81
        constexpr float ROSTER_COLUMN_WIDTH{ 96.0f };    // 머리글 "원정대 보유" 71, "99,999,999" 68
        constexpr std::array<float, COLUMN_COUNT> COLUMN_WIDTHS{ NAME_COLUMN_WIDTH, QTY_COLUMN_WIDTH, PRICE_COLUMN_WIDTH, VALUE_COLUMN_WIDTH, ROSTER_COLUMN_WIDTH };   // 열 순서대로

        constexpr int PRICE_DECIMALS{ 2 };               // 원본 단가 "N2"
        constexpr int AMOUNT_DECIMALS{ 0 };              // 원본 수량 · 가치 "N0"

        // ===== 글자 =====
        constexpr std::array<std::wstring_view, ROW_COUNT> ROW_LABELS{
            L"생명 파괴석", L"생명 수호석", L"루멘테르 융화", L"위대한 불씨", L"위대한 바늘", L"장신구 마력핵", L"보구 마력핵",   // 2부 재료 (MAT_KEYS 순서, 12/23 공지 · 운파는 거래소에서 사라져 뺌 · 루멘테르 융화 = 루멘테르 융화 재료)
            L"★ 캐릭터 자산 ★", L"★ 원정대 자산 ★"                                                                              // 합계 행 (ROW_* 순서)
        };
        constexpr std::array<std::wstring_view, COLUMN_COUNT> COLUMN_HEADERS{ L"재료", L"보유수량 (입력)", L"단가", L"재료값 (골드)", L"원정대 보유" };   // 열 이름 (COL_* 순서)
        constexpr std::wstring_view ZERO_TEXT{ L"0" };
        constexpr std::wstring_view UP_MARK{ L"▲" };
        constexpr std::wstring_view DOWN_MARK{ L"▼" };

        constexpr std::wstring_view NAME_PLACEHOLDER{ L"대표 캐릭터 이름" };
        constexpr std::wstring_view SYNC_TEXT{ L"원정대 동기화" };
        constexpr std::wstring_view SYNC_BUSY_TEXT{ L"동기화 중..." };
        constexpr std::wstring_view REFRESH_TEXT{ L"시세 갱신" };
        constexpr std::wstring_view REFRESH_BUSY_TEXT{ L"시세 동기화 중..." };
        constexpr std::wstring_view RESET_TEXT{ L"입력 초기화" };
        constexpr std::wstring_view CHART_VALUE_SUFFIX{ L" 골드" };
        constexpr std::wstring_view NAME_LABEL_TEXT{ L"대표 캐릭터 이름" };            // 입력칸 위 작은 글자
        constexpr std::wstring_view CHARACTER_LABEL_TEXT{ L"캐릭터" };                  // 선택칸 위 작은 글자
        constexpr std::wstring_view INVENTORY_TITLE{ L"재료 수량 입력" };                                  // 표 카드 제목
        constexpr std::wstring_view ROSTER_INVENTORY_TITLE{ L"원정대 총합" };                              // 원정대 총합을 볼 때 표 카드 제목
        constexpr std::wstring_view ROSTER_FOOTER_LEFT{ L"보기 전용 · 수량은 캐릭터를 골라 입력해 주세요" };   // 원정대 총합을 볼 때 안내
        constexpr std::wstring_view TABLE_FOOTER_LEFT{ L"보유수량 칸을 눌러 입력 · 자동 저장됨" };          // 입력은 바로 저장 파일에 기록됨
        constexpr std::wstring_view TABLE_FOOTER_RIGHT{ L"원정대 보유 = 모든 캐릭터의 수량 합계" };         // 마지막 열 뜻
        constexpr std::wstring_view HISTORY_TITLE{ L"총자산 변동" };                                       // 그래프 카드 제목
        constexpr std::wstring_view CHARACTERS_TITLE{ L"캐릭터별 자산" };                                  // 캐릭터별 자산 카드 제목
        constexpr std::wstring_view CHARACTERS_EMPTY_TEXT{ L"[시세 갱신]을 누르면 캐릭터마다 계산해 보여 줘요" };   // 아직 계산 전 안내
        constexpr std::wstring_view REST_FORMAT{ L"그 밖 {}명" };                                          // 줄 수를 넘긴 캐릭터 묶음

        // ===== 히어로 · KPI =====
        constexpr std::wstring_view GOLD_FORMAT{ L"{} G" };                                // 골드 금액
        constexpr std::wstring_view EMPTY_TEXT{ L"-" };                                    // 값 없음
        constexpr std::wstring_view HERO_LABEL{ L"원정대 총자산" };                         // 히어로 이름 (기록 전)
        constexpr std::wstring_view HERO_LABEL_FORMAT{ L"원정대 총자산 · {} 기록" };        // 히어로 이름 + 기록 날짜
        constexpr std::wstring_view HERO_EMPTY_VALUE{ L"아직 조회 전" };                   // 기록이 없을 때 값
        constexpr std::wstring_view HERO_EMPTY_SUB{ L"[시세 갱신]을 누르면 기록돼요" };     // 다음에 할 일
        constexpr std::wstring_view HERO_CHANGE_FORMAT{ L"직전 기록({})보다 {}{} G" };      // 날짜 · 부호 · 차이
        constexpr std::wstring_view HERO_SAME_FORMAT{ L"직전 기록({})과 같아요" };          // 차이 없음
        constexpr std::wstring_view HERO_FIRST_SUB{ L"첫 기록이에요" };                     // 비교할 기록이 없음
        constexpr std::wstring_view PLUS_SIGN{ L"+" };                                     // 늘어난 금액 앞 부호
        constexpr std::wstring_view KPI_CHARACTER_LABEL{ L"이 캐릭터 자산" };               // KPI 1
        constexpr std::wstring_view KPI_ROSTER_LABEL{ L"원정대 재료값" };                   // KPI 1 (원정대 총합을 볼 때)
        constexpr std::wstring_view ROSTER_COUNT_FORMAT{ L"캐릭터 {}명 합계" };             // KPI 1 설명 (원정대 총합을 볼 때)
        constexpr std::wstring_view KPI_MATERIAL_LABEL{ L"가장 큰 재료" };                  // KPI 2
        constexpr std::wstring_view KPI_TIME_LABEL{ L"마지막 시세 갱신" };                  // KPI 3
        constexpr std::wstring_view NO_CHARACTER_TEXT{ L"고른 캐릭터가 없어요" };           // 원정대를 아직 안 불러옴
        constexpr std::wstring_view NO_PRICE_TEXT{ L"시세 갱신 전이에요" };                 // 계산값이 아직 없음
        constexpr std::wstring_view NO_MATERIAL_TEXT{ L"입력한 재료가 없어요" };            // 재료값이 모두 0
        constexpr std::wstring_view AUTO_REFRESH_FORMAT{ L"{}분마다 자동 갱신" };           // 자동 갱신 체크 · KPI 설명
        constexpr std::wstring_view AUTO_OFF_TEXT{ L"자동 갱신 꺼짐" };                     // 자동 갱신을 안 켬

        // ===== 배치 (DIP) =====
        constexpr float HEADER_CONTROL_GAP{ 8.0f };          // 카드 제목 줄 부품 사이
        constexpr float AUTO_REFRESH_WIDTH{ 146.0f };        // 자동 갱신 체크 (상자 26 + "5분마다 자동 갱신" 116)
        constexpr float RESET_BUTTON_WIDTH{ 100.0f };        // [입력 초기화] (글자 75 + 여백)
        constexpr float HEADER_CONTROL_HEIGHT{ 32.0f };      // 카드 제목 줄(46) 안에 들어가는 부품 높이
        constexpr float HALF{ 0.5f };                        // 가운데 계산
        constexpr float TABLE_CARD_MIN_WIDTH{ NAME_COLUMN_WIDTH + QTY_COLUMN_WIDTH + PRICE_COLUMN_WIDTH + VALUE_COLUMN_WIDTH + ROSTER_COLUMN_WIDTH   // 재료 표 열 너비 합 + 카드와 표 사이 여백
            + PageLayout::GRID_CARD_INSET + PageLayout::GRID_CARD_INSET };   // 표 글자가 잘리지 않는 카드 너비 (700)
        constexpr std::size_t CHARACTER_ROW_LIMIT{ 6 };      // 캐릭터별 자산 최대 줄 수 (넘치면 마지막 줄에 묶음)
        constexpr std::size_t EMPTY_CHARACTER_ROWS{ 3 };     // 계산 전 안내가 들어갈 줄 수
        constexpr std::size_t STACKED_COLUMN_COUNT{ 2 };     // 좁을 때 표 아래 카드 수 (그래프 · 캐릭터별 자산)
        constexpr std::array<float, STACKED_COLUMN_COUNT> STACKED_WEIGHTS{ 1.7f, 1.0f };   // 그래프 : 캐릭터별 자산 너비 비율

        // 입력 줄 칸 (순서 = FieldIndex): 최소 너비 · 남는 너비를 나눠 가질 비율
        enum FieldIndex : std::size_t { FIELD_NAME, FIELD_SYNC, FIELD_CHARACTER, FIELD_REFRESH, FIELD_COUNT };
        constexpr std::array<PageLayout::FieldSize, FIELD_COUNT> FIELDS{ {   // 칸마다 최소 너비 · 비율
            { 136.0f, 1.0f },   // 대표 캐릭터 이름 (안내 글자 108 + 여백 24)
            { 140.0f, 0.0f },   // [원정대 동기화] (위에 "마지막 동기화 11:42:03" 136)
            { 380.0f, 1.0f },   // 캐릭터 ("이름 12자 (홀리나이트, Lv.1740.83)" 326 + 여백 · 화살표 52)
            { 136.0f, 0.0f }    // [시세 갱신] ("시세 동기화 중..." 105 + 여백)
        } };   // 최소 합 828 (간격 3개 포함) → 본문 너비 884에서도 한 줄

        constexpr Core::TextStyle STATUS_STYLE{ Theme::FONT_SIZE_SMALL, Core::FontWeight::NORMAL, Core::TextAlign::LEADING };   // 동기화 상태

        // 수량 칸에 받을 글자 (숫자 · 콤마 · 소수점)
        [[nodiscard]] bool IsQuantityCharacter(wchar_t character) noexcept
        {
            return (character >= L'0' && character <= L'9') || character == L',' || character == L'.';
        }

        // 재료 번호가 표에 있는 재료인지 (1 ~ 7)
        [[nodiscard]] bool IsMaterialIndex(std::size_t materialIndex) noexcept
        {
            return materialIndex >= FIRST_MATERIAL && materialIndex < FIRST_MATERIAL + MATERIAL_COUNT;   // 경계 검사
        }

        // 재료 번호 → 표의 행 (범위 밖이면 예외)
        [[nodiscard]] std::size_t GetMaterialRow(std::size_t materialIndex)
        {
            if (!IsMaterialIndex(materialIndex)) throw std::out_of_range{ "재료 번호가 범위를 벗어났어요!" };   // 경계 검사
            return materialIndex - FIRST_MATERIAL;                                                              // 첫 재료 = 0행
        }

        // 골드 금액 "1,234 G"
        [[nodiscard]] std::wstring FormatGold(double value)
        {
            return std::format(GOLD_FORMAT, Core::NumberFormat::FormatNumber(value, AMOUNT_DECIMALS));   // 소수 없이
        }

        [[nodiscard]] std::vector<UI::GridColumn> MakeColumns()
        {
            std::vector<UI::GridColumn> columns;                           // 결과
            columns.reserve(COLUMN_COUNT);                                 // 열 수만큼
            for (std::size_t column{}; column < COLUMN_COUNT; ++column)    // 열마다
            {
                columns.push_back(UI::GridColumn{ std::wstring{ COLUMN_HEADERS[column] }, COLUMN_WIDTHS[column],   // 열 하나 추가
                    column == COL_NAME ? Core::TextAlign::LEADING : Core::TextAlign::TRAILING });   // 이름은 왼쪽, 숫자는 오른쪽 정렬
            }
            return columns;
        }
    }

    CalculatorView::CalculatorView(Core::Platform& platform)
        : m_nameBox{ m_host.Emplace<UI::TextBox>(platform, std::wstring{ NAME_PLACEHOLDER }) }
        , m_syncButton{ m_host.Emplace<UI::Button>(std::wstring{ SYNC_TEXT }, UI::ButtonStyle::BUTTON_SECONDARY, nullptr) }
        , m_characterBox{ m_host.Emplace<UI::ComboBox>() }
        , m_autoRefreshBox{ m_host.Emplace<UI::CheckBox>(std::format(AUTO_REFRESH_FORMAT, Core::APPConstants::AUTO_REFRESH_MINUTES),
            [this](bool isChecked)
            {
                if (const auto onAutoRefreshChanged{ m_onAutoRefreshChanged }) onAutoRefreshChanged(isChecked);
            }) }
        , m_refreshButton{ m_host.Emplace<UI::Button>(std::wstring{ REFRESH_TEXT }, UI::ButtonStyle::BUTTON_PRIMARY, nullptr) }
        , m_resetButton{ m_host.Emplace<UI::Button>(std::wstring{ RESET_TEXT }, UI::ButtonStyle::BUTTON_SECONDARY, nullptr) }
        , m_grid{ m_host.Emplace<UI::Grid>(platform, MakeColumns(), ROW_COUNT) }
        , m_chart{ m_host.Emplace<UI::LineChart>() }
    {
        // 캐릭터 이름은 한글 → IME 켜 둠, Enter = 원정대 동기화
        m_nameBox.SetOnSubmit([this]
        {
            if (const auto onSyncRoster{ m_onSyncRoster }) onSyncRoster(m_nameBox.GetText());
        });
        m_syncButton.SetOnClick([this]
        {
            if (const auto onSyncRoster{ m_onSyncRoster }) onSyncRoster(m_nameBox.GetText());
        });
        m_characterBox.SetOnSelectionChanged([this]
        {
            if (const auto onCharacterSelected{ m_onCharacterSelected }) onCharacterSelected();
        });
        m_refreshButton.SetOnClick([this]
        {
            if (const auto onRefresh{ m_onRefresh }) onRefresh();
        });

        m_resetButton.SetOnClick([this]
        {
            if (const auto onResetInput{ m_onResetInput }) onResetInput();   // 확인 대화상자는 매니저가 띄움
        });

        m_chart.SetValueSuffix(std::wstring{ CHART_VALUE_SUFFIX });
        m_nameBox.SetOnCard(false);        // 카드 밖 입력 줄 색
        m_characterBox.SetOnCard(false);   // 카드 밖 입력 줄 색

        InitializeGrid();
    }

    CalculatorView::~CalculatorView() = default;

    void CalculatorView::SetOnSyncRoster(std::function<void(const std::wstring& mainCharacterName)> onSyncRoster)
    {
        m_onSyncRoster = std::move(onSyncRoster);
    }

    void CalculatorView::SetOnRefresh(std::function<void()> onRefresh)
    {
        m_onRefresh = std::move(onRefresh);
    }

    void CalculatorView::SetOnAutoRefreshChanged(std::function<void(bool isEnabled)> onAutoRefreshChanged)
    {
        m_onAutoRefreshChanged = std::move(onAutoRefreshChanged);
    }

    void CalculatorView::SetOnCharacterSelected(std::function<void()> onCharacterSelected)
    {
        m_onCharacterSelected = std::move(onCharacterSelected);
    }

    void CalculatorView::SetOnResetInput(std::function<void()> onResetInput)
    {
        m_onResetInput = std::move(onResetInput);
    }

    void CalculatorView::SetOnQuantityEdited(std::function<void(std::size_t materialIndex, double quantity)> onQuantityEdited)
    {
        m_onQuantityEdited = std::move(onQuantityEdited);
    }

    void CalculatorView::SetCharacterItems(std::vector<std::wstring> items, std::optional<std::size_t> selectedIndex)
    {
        m_characterBox.SetItems(std::move(items));
        m_characterBox.SetSelectedIndex(selectedIndex);
    }

    std::optional<std::size_t> CalculatorView::GetSelectedCharacterIndex() const noexcept
    {
        return m_characterBox.GetSelectedIndex();
    }

    // 원정대 총합 보기: 합계는 고칠 수 없으므로 수량 칸과 [입력 초기화]를 잠금 (수량은 이어서 매니저가 채움)
    void CalculatorView::SetRosterMode(bool isRosterMode)
    {
        m_isRosterMode = isRosterMode;               // 제목 · 안내 · KPI가 봄
        m_resetButton.SetEnabled(!isRosterMode);     // 지울 캐릭터가 없음
        for (std::size_t materialIndex{ FIRST_MATERIAL }; IsMaterialIndex(materialIndex); ++materialIndex)   // 재료마다
        {
            m_grid.SetCellEditable(GetMaterialRow(materialIndex), COL_QTY, !isRosterMode);   // 총합이면 편집 막음
            ApplyQuantityStyle(materialIndex);                                               // 칸 바탕 (입력 · 읽기 전용)
        }
    }

    // 단가: 상승 빨강 ▲ / 하락 파랑 ▼ / 변동 없음 기본색 (원본 FormatPriceCell)
    void CalculatorView::ShowPrice(std::size_t materialIndex, double current, double diff)
    {
        const std::size_t row{ GetMaterialRow(materialIndex) };   // 재료 행 (경계 검사 포함)

        const int decimals{ PRICE_DECIMALS };   // 단가 소수 자리 (운파 열이 빠져 넷째 자리 예외 없음)
        std::wstring text{ Core::NumberFormat::FormatNumber(current, decimals) };
        Core::Color textColor{ Theme::TEXT_COLOR };
        if (diff > 0.0)
        {
            text += std::format(L" ({}{})", UP_MARK, Core::NumberFormat::FormatNumber(diff, decimals));
            textColor = Theme::UP_TEXT_COLOR;
        }
        else if (diff < 0.0)
        {
            text += std::format(L" ({}{})", DOWN_MARK, Core::NumberFormat::FormatNumber(std::abs(diff), decimals));
            textColor = Theme::DOWN_TEXT_COLOR;
        }

        m_grid.SetCellText(row, COL_PRICE, std::move(text));                                             // 단가 칸 글자
        m_grid.SetCellStyle(row, COL_PRICE, UI::GridCellStyle{ Theme::READONLY_BACK_COLOR, textColor });   // 등락 색
    }

    // 수량 + 지난 입력 대비 증감 "1,120 (▲120)" — 편집을 시작하면 입력칸에는 수량 "1,120"만 채움
    void CalculatorView::ShowQuantity(std::size_t materialIndex, double quantity, double change)
    {
        const std::size_t row{ GetMaterialRow(materialIndex) };   // 재료 행 (경계 검사 포함)

        const std::wstring quantityText{ Core::NumberFormat::FormatNumber(quantity, AMOUNT_DECIMALS) };
        const double roundedChange{ std::round(change) };   // 표시 자릿수(N0) 기준으로 증감이 있는지 판단

        std::wstring text{ quantityText };
        if (roundedChange > 0.0) text += std::format(L" ({}{})", UP_MARK, Core::NumberFormat::FormatNumber(roundedChange, AMOUNT_DECIMALS));
        else if (roundedChange < 0.0) text += std::format(L" ({}{})", DOWN_MARK, Core::NumberFormat::FormatNumber(std::abs(roundedChange), AMOUNT_DECIMALS));

        m_grid.SetCellText(row, COL_QTY, std::move(text));                                   // 수량 + 증감
        if (roundedChange != 0.0) m_grid.SetCellEditText(row, COL_QTY, quantityText);         // 편집 입력칸에는 수량만

        m_quantityChanges.at(materialIndex) = roundedChange;   // 칸 색 계산용 증감
        ApplyQuantityStyle(materialIndex);                     // 증감 색 반영
    }

    void CalculatorView::ShowMaterialValue(std::size_t materialIndex, double value)
    {
        m_grid.SetCellText(GetMaterialRow(materialIndex), COL_VALUE, Core::NumberFormat::FormatNumber(value, AMOUNT_DECIMALS));   // 재료값 (경계 검사 포함)
    }

    void CalculatorView::ShowValueTotals(double total)
    {
        m_grid.SetCellText(ROW_CHAR_TOTAL, COL_VALUE, m_isRosterMode ? std::wstring{ EMPTY_TEXT }   // 원정대 총합이면 아래 ★ 원정대 자산 ★과 같은 값이라 비움
            : Core::NumberFormat::FormatNumber(total, AMOUNT_DECIMALS));                            // ★ 캐릭터 자산 ★ = 재료값 열의 합계
    }

    // 수량 칸 색: 증가 빨강 · 감소 파랑 · 그대로면 기본 글자색 (단가 등락 색과 같은 규칙, 잠금 없음)
    void CalculatorView::ApplyQuantityStyle(std::size_t materialIndex)
    {
        const double change{ m_quantityChanges.at(materialIndex) };   // 지난 입력 대비 증감

        Core::Color textColor{ Theme::TEXT_COLOR };                   // 기본 글자색
        if (change > 0.0) textColor = Theme::UP_TEXT_COLOR;           // 증가
        else if (change < 0.0) textColor = Theme::DOWN_TEXT_COLOR;    // 감소

        m_grid.SetCellStyle(GetMaterialRow(materialIndex), COL_QTY,   // 바탕 + 증감 색
            UI::GridCellStyle{ m_isRosterMode ? Theme::READONLY_BACK_COLOR : Theme::INPUT_BACK_COLOR, textColor });   // 원정대 총합이면 읽기 전용 바탕
    }

    void CalculatorView::ShowRosterTotal(double rosterTotal)
    {
        m_grid.SetCellText(ROW_ROSTER_TOTAL, COL_VALUE, Core::NumberFormat::FormatNumber(rosterTotal, AMOUNT_DECIMALS));   // 모든 캐릭터의 재료값 합계
    }

    // 원정대 전체 보유수량 (재료마다 숫자 하나)
    void CalculatorView::ShowRosterQuantity(std::size_t materialIndex, double quantity)
    {
        m_grid.SetCellText(GetMaterialRow(materialIndex), COL_ROSTER, Core::NumberFormat::FormatNumber(quantity, AMOUNT_DECIMALS));   // 수량 (경계 검사 포함)
    }

    void CalculatorView::CommitEdit()
    {
        m_grid.CommitEdit();
    }

    void CalculatorView::SetChart(std::wstring title, std::vector<UI::ChartPoint> points)
    {
        m_chartText = std::move(title);             // 카드 제목 오른쪽 설명 (기록이 없으면 안내 문구)
        m_hasChartPoints = !points.empty();         // 그릴 기록이 있는지
        m_chart.SetPoints(std::move(points));       // 그래프 안 제목은 비워 둠 (카드 제목이 대신함)
        m_chart.SetVisible(m_hasChartPoints);       // 기록이 없으면 그래프 자리에 안내만
    }

    void CalculatorView::SetRefreshBusy(bool isBusy)
    {
        m_refreshButton.SetEnabled(!isBusy);
        m_refreshButton.SetText(std::wstring{ isBusy ? REFRESH_BUSY_TEXT : REFRESH_TEXT });
    }

    void CalculatorView::SetSyncBusy(bool isBusy)
    {
        m_syncButton.SetEnabled(!isBusy);
        m_syncButton.SetText(std::wstring{ isBusy ? SYNC_BUSY_TEXT : SYNC_TEXT });
    }

    void CalculatorView::SetAutoRefreshChecked(bool isChecked) noexcept
    {
        m_autoRefreshBox.SetChecked(isChecked);
    }

    // 동기화 상태 글자 (빈 글자 = 숨김)
    void CalculatorView::SetSyncStatus(std::wstring text)
    {
        m_syncStatus = std::move(text);
    }

    // 히어로 · KPI · 캐릭터별 자산 값
    void CalculatorView::SetSummary(CalculatorSummary summary)
    {
        if (summary.m_characters.size() != m_summary.m_characters.size() || summary.m_hasPrices != m_summary.m_hasPrices) InvalidateLayout();   // 줄 수가 바뀌면 카드 높이 다시 계산
        m_summary = std::move(summary);   // 다음 Render부터 보임
    }

    // 카드 · 글자를 먼저 그리고 그 위에 부품(입력칸 · 표 · 그래프)을 그림 → 펼친 목록이 항상 맨 위
    void CalculatorView::Render(Core::Renderer& renderer, const Core::RectF& contentArea)
    {
        LayoutPage(contentArea);   // 크기 · 내용이 바뀌었으면 다시 배치

        // 입력칸 이름 · 동기화 상태 · 히어로 띠
        PageLayout::DrawFieldLabel(renderer, m_nameLabelBounds, NAME_LABEL_TEXT);             // 이름 입력칸 위 글자
        PageLayout::DrawFieldLabel(renderer, m_characterLabelBounds, CHARACTER_LABEL_TEXT);   // 캐릭터 선택 위 글자
        PageLayout::DrawFittedString(renderer, m_syncStatus, m_statusBounds, Theme::ACCENT_COLOR, STATUS_STYLE, Theme::FONT_SIZE_TINY);   // 마지막 동기화 상태 (없으면 그리지 않음)
        PageLayout::DrawHeroBand(renderer, m_heroBounds, BuildHero(), BuildKpis());           // 총자산 + 보조 숫자

        // 재료 표 카드 (제목 줄 오른쪽 = 자동 갱신 · 입력 초기화)
        PageLayout::DrawCard(renderer, m_tableCard.m_bounds);                                 // 카드 바탕
        static_cast<void>(PageLayout::DrawCardTitle(renderer, m_tableCard.m_bounds, m_isRosterMode ? ROSTER_INVENTORY_TITLE : INVENTORY_TITLE, {},   // 오른쪽 부품 자리를 비워 둠
            AUTO_REFRESH_WIDTH + HEADER_CONTROL_GAP + RESET_BUTTON_WIDTH));                   // 제목
        PageLayout::DrawTableFooter(renderer, m_tableCard.m_footerBounds, m_isRosterMode ? ROSTER_FOOTER_LEFT : TABLE_FOOTER_LEFT, TABLE_FOOTER_RIGHT);   // 입력 · 저장 안내

        // 총자산 변동 카드 (기록이 없으면 그래프 대신 안내)
        PageLayout::DrawCard(renderer, m_chartCardBounds);                                    // 카드 바탕
        static_cast<void>(PageLayout::DrawCardTitle(renderer, m_chartCardBounds, HISTORY_TITLE, m_hasChartPoints ? std::wstring_view{ m_chartText } : std::wstring_view{}));   // 제목 + 설명
        if (!m_hasChartPoints) PageLayout::DrawCardMessage(renderer, PageLayout::GetChartBounds(m_chartCardBounds), m_chartText);   // 기록 없음 안내

        // 캐릭터별 자산 카드 (시세 전이면 안내)
        PageLayout::DrawCard(renderer, m_characterCardBounds);                                // 카드 바탕
        const Core::RectF characterBody{ PageLayout::DrawCardTitle(renderer, m_characterCardBounds, CHARACTERS_TITLE) };   // 제목
        const std::vector<PageLayout::KeyValueRow> characterRows{ BuildCharacterRows() };     // 보여 줄 줄
        if (characterRows.empty()) PageLayout::DrawCardMessage(renderer, characterBody, CHARACTERS_EMPTY_TEXT);   // 계산 전 안내
        else PageLayout::DrawKeyValueRows(renderer, characterBody, characterRows);            // 이름 … 금액

        m_host.Render(renderer);       // 부품 + 펼친 목록
        RenderScrollThumb(renderer);   // 내용이 창보다 길 때만
    }

    // 표 첫 모양: 재료 이름 · 0 · 칸 색 (원본 InitializeGrid)
    void CalculatorView::InitializeGrid()
    {
        for (std::size_t row{}; row < ROW_COUNT; ++row)   // 행마다
        {
            const bool isAssetRow{ row >= ROW_CHAR_TOTAL };   // ★ 행 (캐릭터 자산 · 원정대 자산)
            const Core::Color backColor{ isAssetRow ? Theme::HIGHLIGHT_BACK_COLOR : Theme::READONLY_BACK_COLOR };   // ★ 행은 강조 바탕
            const Core::Color textColor{ isAssetRow ? Theme::HIGHLIGHT_TEXT_COLOR : Theme::TEXT_COLOR };           // ★ 행은 골드 글자

            m_grid.SetCellText(row, COL_NAME, std::wstring{ ROW_LABELS[row] });                                                   // 재료 · 합계 이름
            m_grid.SetCellStyle(row, COL_NAME, UI::GridCellStyle{ backColor, Theme::HEADER_TEXT_COLOR, Core::FontWeight::BOLD });   // 굵게
            for (std::size_t column{ COL_QTY }; column < COLUMN_COUNT; ++column)   // 숫자 칸마다
            {
                const bool isValueCell{ column == COL_VALUE };   // 재료값 열 (★ 행은 이 칸만 숫자)
                m_grid.SetCellText(row, column, isAssetRow && !isValueCell ? std::wstring{} : std::wstring{ ZERO_TEXT });   // 처음 값
                m_grid.SetCellStyle(row, column, UI::GridCellStyle{ backColor, textColor, isValueCell ? Core::FontWeight::BOLD : Core::FontWeight::NORMAL });   // 재료값은 굵게
            }
        }

        // 보유수량 칸: 언제나 편집 가능 (2부부터 레벨에 따른 상위 · 하위 잠금 없음)
        for (std::size_t materialIndex{ FIRST_MATERIAL }; IsMaterialIndex(materialIndex); ++materialIndex)   // 재료마다
        {
            m_grid.SetCellEditable(GetMaterialRow(materialIndex), COL_QTY, true);   // 편집 허용
            ApplyQuantityStyle(materialIndex);                                      // 편집 칸 색
        }

        m_grid.SetEditInput(false, IsQuantityCharacter);   // 숫자 칸: IME 끔 (한/영 상태와 상관없이 숫자 입력)
        m_grid.SetOnCellEdited([this](std::size_t row, std::size_t column, const std::wstring& text) { HandleCellEdited(row, column, text); });   // 편집 확정 알림
    }

    // 위에서부터: 입력 줄 → 히어로 띠 → (왼쪽 재료 표 | 오른쪽 그래프 · 캐릭터별 자산), 좁으면 표 아래에 그래프 | 캐릭터별 자산
    float CalculatorView::PlacePage(Core::RectF area, float viewHeight)
    {
        const float viewBottom{ area.m_top + viewHeight };                        // 스크롤하지 않았을 때 화면 아래
        PlaceFields(area);                                                        // 입력 줄
        m_heroBounds = PageLayout::TakeTop(area, PageLayout::HERO_BAND_HEIGHT);   // 히어로 띠

        const float bodyTop{ area.m_top };                                        // 본문 위
        const float tableHeight{ PageLayout::FitTableCardHeight(ROW_COUNT, std::numeric_limits<float>::max()) };   // 합계 행까지 모두 보이는 높이 (표 안 스크롤 없음)
        const std::size_t rowCount{ m_summary.m_hasPrices && !m_summary.m_characters.empty()   // 시세 · 캐릭터가 없으면 빈 안내 높이
            ? std::min(m_summary.m_characters.size(), CHARACTER_ROW_LIMIT) : EMPTY_CHARACTER_ROWS };                // 캐릭터별 자산 줄 수
        const float characterHeight{ PageLayout::GetKeyValueCardHeight(rowCount) };                                 // 캐릭터별 자산 카드 높이

        if (PageLayout::CanSplitBody(area, TABLE_CARD_MIN_WIDTH))   // 나란히 놓아도 표 글자가 다 들어감
        {
            const PageLayout::BodyColumns body{ PageLayout::SplitBody(area) };   // 왼쪽 표 | 오른쪽 카드
            const float chartHeight{ std::clamp(viewBottom - bodyTop - characterHeight - PageLayout::CARD_GAP,   // 화면 아래까지 남는 높이
                PageLayout::CHART_CARD_MIN_HEIGHT, PageLayout::CHART_CARD_MAX_HEIGHT) };   // 그래프 높이 (남은 자리에 맞춤)
            Core::RectF main{ body.m_main };                                               // 왼쪽 열
            Core::RectF side{ body.m_side };                                               // 오른쪽 열
            m_tableCard = PageLayout::LayoutTableCard(PageLayout::TakeTop(main, tableHeight), false);   // 표
            m_chartCardBounds = PageLayout::TakeTop(side, chartHeight);                    // 오른쪽 위
            m_characterCardBounds = PageLayout::TakeTop(side, characterHeight);            // 오른쪽 아래
        }
        else   // 좁으면 표를 한 줄로 쓰고 그 아래 두 카드
        {
            m_tableCard = PageLayout::LayoutTableCard(PageLayout::TakeTop(area, tableHeight), false);   // 표
            const float rowHeight{ std::max(PageLayout::CHART_CARD_MIN_HEIGHT, characterHeight) };      // 둘 중 높은 쪽
            const std::vector<Core::RectF> columns{ PageLayout::SplitColumns(PageLayout::TakeTop(area, rowHeight), STACKED_COLUMN_COUNT, PageLayout::CARD_GAP, STACKED_WEIGHTS) };   // 그래프 | 캐릭터별 자산
            m_chartCardBounds = columns.front();                                                         // 왼쪽
            m_characterCardBounds = columns.back();                                                      // 오른쪽
            m_characterCardBounds.m_bottom = m_characterCardBounds.m_top + characterHeight;              // 줄 수만큼만
        }

        // 표 카드 제목 줄 오른쪽: [5분마다 자동 갱신] [입력 초기화]
        const Core::RectF& card{ m_tableCard.m_bounds };                                                  // 표 카드
        const float controlTop{ card.m_top + (PageLayout::CARD_HEADER_HEIGHT - HEADER_CONTROL_HEIGHT) * HALF };   // 제목 줄 세로 가운데
        const float resetLeft{ card.m_right - PageLayout::CARD_PADDING - RESET_BUTTON_WIDTH };            // [입력 초기화] 왼쪽
        m_resetButton.SetBounds(Core::RectF{ resetLeft, controlTop, resetLeft + RESET_BUTTON_WIDTH, controlTop + HEADER_CONTROL_HEIGHT });   // 맨 오른쪽
        const float autoLeft{ resetLeft - HEADER_CONTROL_GAP - AUTO_REFRESH_WIDTH };                      // 자동 갱신 왼쪽
        m_autoRefreshBox.SetBounds(Core::RectF{ autoLeft, controlTop, autoLeft + AUTO_REFRESH_WIDTH, controlTop + HEADER_CONTROL_HEIGHT });  // 그 왼쪽

        m_grid.SetBounds(m_tableCard.m_gridBounds);                                                       // 표
        m_chart.SetBounds(PageLayout::GetChartBounds(m_chartCardBounds));                                 // 그래프
        return std::max({ m_tableCard.m_bounds.m_bottom, m_chartCardBounds.m_bottom, m_characterCardBounds.m_bottom });   // 마지막 내용의 아래
    }

    // 입력 줄: [대표 캐릭터 이름] [원정대 동기화] [캐릭터] [시세 갱신]
    void CalculatorView::PlaceFields(Core::RectF& area)
    {
        const std::vector<PageLayout::FieldLabel> slots{ PageLayout::LayoutFieldRow(area, FIELDS) };   // 칸 자리 (좁으면 다음 줄로)
        m_nameBox.SetBounds(slots[FIELD_NAME].m_controlBounds);             // 이름 입력칸
        m_syncButton.SetBounds(slots[FIELD_SYNC].m_controlBounds);          // 원정대 동기화
        m_characterBox.SetBounds(slots[FIELD_CHARACTER].m_controlBounds);   // 캐릭터 선택
        m_refreshButton.SetBounds(slots[FIELD_REFRESH].m_controlBounds);    // 시세 갱신
        m_nameLabelBounds = slots[FIELD_NAME].m_labelBounds;                // 이름 자리
        m_statusBounds = slots[FIELD_SYNC].m_labelBounds;                   // 버튼 위 = 동기화 상태
        m_characterLabelBounds = slots[FIELD_CHARACTER].m_labelBounds;      // 이름 자리
    }

    // 히어로: 가장 최근 기록의 원정대 총자산 + 바로 앞 기록과의 차이
    PageLayout::HeroCard CalculatorView::BuildHero() const
    {
        if (!m_summary.m_recordedTotal.has_value())   // 기록 없음 → 다음에 할 일
        {
            return PageLayout::HeroCard{ std::wstring{ HERO_LABEL }, std::wstring{ HERO_EMPTY_VALUE }, std::wstring{ HERO_EMPTY_SUB }, Theme::MUTED_TEXT_COLOR };   // 회색 값
        }

        std::wstring change{ HERO_FIRST_SUB };   // 비교할 기록이 없을 때
        if (m_summary.m_previousTotal.has_value())   // 바로 앞 기록이 있음
        {
            const double difference{ std::round(*m_summary.m_recordedTotal - *m_summary.m_previousTotal) };   // 골드 단위 차이
            change = difference == 0.0 ? std::format(HERO_SAME_FORMAT, m_summary.m_previousDate)   // 차이가 없을 때
                : std::format(HERO_CHANGE_FORMAT, m_summary.m_previousDate, difference > 0.0 ? PLUS_SIGN : std::wstring_view{},   // 늘었으면 "+"를 붙임
                    Core::NumberFormat::FormatNumber(difference, AMOUNT_DECIMALS));                           // 줄었으면 숫자에 "-"가 붙음
        }
        return PageLayout::HeroCard{ std::format(HERO_LABEL_FORMAT, m_summary.m_recordedDate), FormatGold(*m_summary.m_recordedTotal), std::move(change) };   // 골드색 큰 값
    }

    // KPI 3칸: 이 캐릭터 자산 · 가장 큰 재료 · 마지막 시세 갱신 (값이 없으면 "-"와 이유)
    std::vector<PageLayout::KpiItem> CalculatorView::BuildKpis() const
    {
        const bool hasCharacter{ m_isRosterMode || !m_summary.m_characterName.empty() };   // 고른 캐릭터(원정대 총합 포함)가 있는지
        const std::wstring scopeText{ m_isRosterMode ? std::format(ROSTER_COUNT_FORMAT, m_summary.m_characters.size()) : m_summary.m_characterName };   // KPI 1 설명
        const bool hasValues{ hasCharacter && m_summary.m_hasPrices };           // 계산값을 믿을 수 있는지
        const bool hasMaterial{ hasValues && m_summary.m_topMaterialIndex.has_value() };   // 값이 있는 재료가 있는지
        const std::wstring_view missingText{ hasCharacter ? NO_PRICE_TEXT : NO_CHARACTER_TEXT };   // 값이 없는 이유

        std::vector<PageLayout::KpiItem> items;   // 결과
        items.push_back(PageLayout::KpiItem{ std::wstring{ m_isRosterMode ? KPI_ROSTER_LABEL : KPI_CHARACTER_LABEL }, hasValues ? FormatGold(m_summary.m_characterTotal) : std::wstring{ EMPTY_TEXT },   // 캐릭터 합계 칸
            hasValues ? scopeText : std::wstring{ missingText } });                                        // 고른 범위의 합계
        items.push_back(PageLayout::KpiItem{ std::wstring{ KPI_MATERIAL_LABEL },   // 가장 비싼 재료 칸
            hasMaterial ? std::wstring{ ROW_LABELS[GetMaterialRow(*m_summary.m_topMaterialIndex)] } : std::wstring{ EMPTY_TEXT },   // 재료 이름
            hasMaterial ? FormatGold(m_summary.m_topMaterialValue) : std::wstring{ hasValues ? NO_MATERIAL_TEXT : missingText } });   // 값이 가장 큰 재료
        items.push_back(PageLayout::KpiItem{ std::wstring{ KPI_TIME_LABEL }, m_summary.m_refreshedText.empty() ? std::wstring{ EMPTY_TEXT } : m_summary.m_refreshedText,   // 마지막 시세 갱신 칸
            m_autoRefreshBox.IsChecked() ? std::format(AUTO_REFRESH_FORMAT, Core::APPConstants::AUTO_REFRESH_MINUTES) : std::wstring{ AUTO_OFF_TEXT } });             // 시각 + 자동 갱신 상태
        return items;   // 세 칸
    }

    // 캐릭터별 자산 줄 (시세 전이면 빈 목록 → 안내, 많으면 마지막 줄에 "그 밖 N명" 합계)
    std::vector<PageLayout::KeyValueRow> CalculatorView::BuildCharacterRows() const
    {
        std::vector<PageLayout::KeyValueRow> rows;                                 // 결과
        const std::vector<CharacterAsset>& characters{ m_summary.m_characters };   // 큰 순 목록
        if (!m_summary.m_hasPrices || characters.empty()) return rows;             // 아직 계산 전

        const bool isOverflow{ characters.size() > CHARACTER_ROW_LIMIT };          // 줄 수를 넘는지
        const std::size_t shownCount{ isOverflow ? CHARACTER_ROW_LIMIT - 1 : characters.size() };   // 이름을 보여 줄 수
        for (std::size_t index{}; index < shownCount; ++index)                     // 위에서부터
        {
            rows.push_back(PageLayout::KeyValueRow{ characters[index].m_name, FormatGold(characters[index].m_total) });   // 이름 … 금액
        }
        if (!isOverflow) return rows;                                              // 모두 보였음

        double restTotal{};                                                        // 나머지 합계
        for (std::size_t index{ shownCount }; index < characters.size(); ++index) restTotal += characters[index].m_total;   // 더하기
        rows.push_back(PageLayout::KeyValueRow{ std::format(REST_FORMAT, characters.size() - shownCount), FormatGold(restTotal), Theme::MUTED_TEXT_COLOR });   // "그 밖 N명"
        return rows;   // 이름 줄 + 묶음 줄
    }

    // 수량 칸 편집 확정 → 숫자로 바꿔 보기 좋게 다시 쓰고 알림 (원본 CellValueChanged)
    void CalculatorView::HandleCellEdited(std::size_t row, std::size_t column, const std::wstring& text)
    {
        if (column != COL_QTY || row >= MATERIAL_COUNT) return;   // 보유수량 칸만

        const double quantity{ Core::NumberFormat::ParseNumber(text) };                                  // 입력한 글자 → 숫자
        m_grid.SetCellText(row, column, Core::NumberFormat::FormatNumber(quantity, AMOUNT_DECIMALS));    // 천 단위 콤마로 다시 표시

        if (const auto onQuantityEdited{ m_onQuantityEdited }) onQuantityEdited(row + FIRST_MATERIAL, quantity);   // 매니저에 알림 (행 → 재료 번호)
    }
}
