module LostArkMultiTool.Views.FrontierRewardView;  // 가디언 프론티어 보상 화면 모듈 구현 파일

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.Platform;         // 플랫폼
import LostArkMultiTool.Core.Renderer;         // 렌더러
import LostArkMultiTool.Views.FinderViewBase;  // 공통 바탕
import LostArkMultiTool.Views.PageLayout;      // 카드 · 히어로 띠
import LostArkMultiTool.Views.Theme;           // 색 · 글꼴 크기
import LostArkMultiTool.Views.UI.Button;       // 버튼
import LostArkMultiTool.Views.UI.ComboBox;     // 선택 상자
import LostArkMultiTool.Views.UI.Grid;         // 표
import LostArkMultiTool.Views.UI.TextBox;      // 입력칸

namespace LostArkMultiTool::Views  // 화면 네임스페이스 시작
{
    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        // ===== 캐릭터 표 열 =====
        constexpr std::size_t COL_NAME{ 0 };       // 캐릭터
        constexpr std::size_t COL_DETAIL{ 1 };     // 직업 · 레벨 (두 줄)
        constexpr std::size_t COL_STAGE{ 2 };      // 최고 단계 (입력)
        constexpr std::size_t COL_MATERIAL{ 3 };   // 택1 재료 (눌러서 바꾸기)
        constexpr std::size_t COL_GEM{ 4 };        // 광휘의 보석
        constexpr std::size_t COL_EQUIPMENT{ 5 };  // 장비 · 장신구
        constexpr std::size_t COL_ITEMS{ 6 };      // 받는 재료 (두 줄)
        constexpr std::size_t COLUMN_COUNT{ 7 };   // 열 수

        // 열 하나의 머리글 · 너비 · 정렬
        struct ColumnInfo   // 표 열 하나의 정보
        {
            std::wstring_view m_header;  // 머리글
            float m_width{};             // 가장 긴 글자(맑은 고딕으로 잰 너비) + 칸 여백 20
            Core::TextAlign m_align{};   // 정렬
        };

        // 합 857 + 카드 여백 16 = 873 → 본문 최소 너비 884에서도 잘리지 않음 (남는 너비는 이 비율로 나눔)
        constexpr std::array<ColumnInfo, COLUMN_COUNT> COLUMNS{ {  // 열 순서대로
            { L"캐릭터", 188.0f, Core::TextAlign::LEADING },          // 이름 12자 168
            { L"직업 · 레벨", 104.0f, Core::TextAlign::LEADING },     // "디스트로이어" 84
            { L"최고 단계", 77.0f, Core::TextAlign::CENTER },         // 머리글 57
            { L"택1 재료", 72.0f, Core::TextAlign::CENTER },          // 칩 "장신구" 35 + 칩 여백 16
            { L"광휘의 보석", 90.0f, Core::TextAlign::TRAILING },     // 머리글 70
            { L"장비·장신구", 88.0f, Core::TextAlign::CENTER },       // 머리글 68 · "고대 1800" 굵게 66
            { L"받는 재료", 238.0f, Core::TextAlign::LEADING }        // "보구 마력핵 28 · 장신구 마력핵 84" 218
        } };

        constexpr float ROW_HEIGHT{ 44.0f };         // 두 줄 글자(37)가 들어가는 행 높이
        constexpr std::size_t MIN_TOTAL_ROWS{ 3 };   // 총합 카드가 비어 있을 때도 확보하는 줄 수 (안내 자리)
        constexpr std::size_t TOTAL_CARD_COUNT{ 2 }; // 총합 카드 수 (주간 · 최초 완료)

        // ===== 글자 =====
        constexpr std::wstring_view NAME_LABEL_TEXT{ L"대표 캐릭터" };                                    // 이름 칸 위 작은 글자
        constexpr std::wstring_view NAME_PLACEHOLDER{ L"캐릭터 닉네임" };                                 // 이름 칸 안내
        constexpr std::wstring_view SYNC_TEXT{ L"원정대 동기화" };                                        // 동기화 버튼
        constexpr std::wstring_view SYNC_BUSY_TEXT{ L"동기화 중..." };                                    // 동기화 중 버튼
        constexpr std::wstring_view MATERIAL_LABEL_TEXT{ L"모든 캐릭터 재료" };                           // 재료 선택 위 작은 글자
        constexpr std::wstring_view MATERIAL_MIXED_TEXT{ L"모든 캐릭터 재료 (지금은 캐릭터마다 달라요)" };  // 재료가 섞여 있을 때
        constexpr std::array<std::wstring_view, 2> MATERIAL_ITEMS{ L"장비 재료", L"장신구 재료" };        // 재료 선택 항목 (택1 재료 번호 순서)
        constexpr std::array<std::wstring_view, 2> MATERIAL_CHIPS{ L"장비", L"장신구" };                  // 표 칩 글자 (택1 재료 번호 순서)
        constexpr std::array<Core::Color, 2> MATERIAL_COLORS{ Theme::ACCENT_COLOR, Theme::HIGHLIGHT_TEXT_COLOR };  // 칩 색 (택1 재료 번호 순서)
        constexpr std::wstring_view TABLE_TITLE{ L"캐릭터별 최고 단계" };                                 // 표 카드 제목
        constexpr std::wstring_view TABLE_LEFT_TEXT{ L"단계 칸을 눌러 0 ~ 15 입력 · 0 = 안 함 · 자동 저장" };  // 표 아래 왼쪽
        constexpr std::wstring_view TABLE_RIGHT_TEXT{ L"택1 재료 칸을 누르면 장비 ↔ 장신구" };            // 표 아래 오른쪽
        constexpr std::wstring_view EMPTY_TITLE{ L"아직 원정대가 없어요" };                               // 원정대가 없을 때
        constexpr std::wstring_view EMPTY_HINT{ L"대표 캐릭터를 적고 [원정대 동기화]를 눌러 주세요." };   // 해결 방법
        constexpr std::wstring_view WEEKLY_TITLE{ L"주간 보상 원정대 총합" };                             // 주간 카드 제목
        constexpr std::wstring_view WEEKLY_RIGHT_TEXT{ L"매주" };                                        // 주간 카드 제목 오른쪽
        constexpr std::wstring_view WEEKLY_NOTE{ L"캐릭터마다 가장 높은 단계 하나의 보상만" };           // 주간 카드 아래
        constexpr std::wstring_view FIRST_TITLE{ L"최초 완료 보상 원정대 총합" };                         // 최초 완료 카드 제목
        constexpr std::wstring_view FIRST_RIGHT_TEXT{ L"가디언 1종 기준" };                              // 최초 완료 카드 제목 오른쪽
        constexpr std::wstring_view FIRST_NOTE{ L"한 번만 받음 · 1 ~ 최고 단계 누적" };                   // 최초 완료 카드 아래
        constexpr std::wstring_view EMPTY_TOTAL_TEXT{ L"최고 단계를 입력하면 여기에 합계가 보여요." };    // 총합이 비었을 때

        // 입력 줄 칸 (순서 = FieldIndex): 최소 너비 · 남는 너비를 나눠 가질 비율
        enum FieldIndex : std::size_t { FIELD_NAME, FIELD_SYNC, FIELD_MATERIAL, FIELD_COUNT };  // 입력 줄 칸 번호
        constexpr std::array<PageLayout::FieldSize, FIELD_COUNT> FIELDS{ {  // FieldIndex 순서
            { 180.0f, 1.0f },   // 닉네임 (이름 12자 168은 남는 너비로, 안내 글자 89 + 여백 24)
            { 120.0f, 0.0f },   // [원정대 동기화] 89 + 여백 26
            { 280.0f, 0.5f }    // 재료 선택 (섞였을 때 위 작은 글자 265)
        } };   // 최소 합 604 (간격 2개 포함)

        // 표가 잘리지 않는 카드 너비
        [[nodiscard]] constexpr float GetTableCardMinWidth() noexcept  // 표가 잘리지 않는 카드 너비
        {
            float width{ PageLayout::GRID_CARD_INSET + PageLayout::GRID_CARD_INSET };  // 좌우 여백
            for (const ColumnInfo& column : COLUMNS) width += column.m_width;          // 열 너비
            return width;                                                              // 필요한 카드 너비
        }
        constexpr float TABLE_CARD_MIN_WIDTH{ GetTableCardMinWidth() };  // 873

        // 표 열 만들기
        [[nodiscard]] std::vector<UI::GridColumn> MakeColumns()  // 표 열 만들기
        {
            std::vector<UI::GridColumn> columns;   // 결과
            columns.reserve(COLUMNS.size());       // 한 번에 확보
            for (const ColumnInfo& column : COLUMNS) columns.push_back(UI::GridColumn{ std::wstring{ column.m_header }, column.m_width, column.m_align });  // 열마다
            return columns;                        // 표에 넘김
        }

        // 단계 칸에 받을 글자 (숫자만)
        [[nodiscard]] bool IsStageCharacter(wchar_t character) noexcept  // 단계 칸에 받을 글자 (숫자만)
        {
            return character >= L'0' && character <= L'9';  // 0 ~ 9
        }

        // 총합 카드 높이 (비어 있어도 안내 자리 확보 + 아래 설명 줄)
        [[nodiscard]] float GetTotalCardHeight(std::size_t rowCount) noexcept  // 총합 카드 높이 (비어 있어도 안내 자리 확보 + 아래 설명 줄)
        {
            return PageLayout::GetKeyValueCardHeight(std::max(rowCount, MIN_TOTAL_ROWS)) + PageLayout::TABLE_FOOTER_HEIGHT;  // 제목 + 줄 + 설명
        }
    }

    FrontierRewardView::FrontierRewardView(Core::Platform& platform)  // 부품 생성 · 동작 연결
        : m_nameBox{ m_host.Emplace<UI::TextBox>(platform, std::wstring{ NAME_PLACEHOLDER }) }                                        // 이름 칸
        , m_syncButton{ m_host.Emplace<UI::Button>(std::wstring{ SYNC_TEXT }, UI::ButtonStyle::BUTTON_PRIMARY, nullptr) }             // 동기화 버튼 (동작은 아래에서 연결)
        , m_materialBox{ m_host.Emplace<UI::ComboBox>() }                                                                             // 재료 선택
        , m_grid{ m_host.Emplace<UI::Grid>(platform, MakeColumns(), std::size_t{}) }                                                  // 캐릭터 표
    {
        m_nameBox.SetOnCard(false);      // 카드 밖 입력 줄 색
        m_materialBox.SetOnCard(false);  // 카드 밖 입력 줄 색

        const auto requestSync{ [this]   // 버튼 · Enter 공통 동작
        {
            if (const auto onSyncRoster{ m_onSyncRoster }) onSyncRoster(m_nameBox.GetText());  // 이름을 넘김
        } };
        m_nameBox.SetOnSubmit(requestSync);     // Enter = 동기화
        m_syncButton.SetOnClick(requestSync);   // 버튼 = 동기화

        std::vector<std::wstring> materialItems;                                               // 재료 선택 항목
        for (const std::wstring_view item : MATERIAL_ITEMS) materialItems.emplace_back(item);  // 항목마다
        m_materialBox.SetItems(std::move(materialItems));                                      // 목록 채우기
        m_materialBox.SetSelectedIndex(std::size_t{});                                         // 처음엔 장비 재료
        m_materialBox.SetOnSelectionChanged([this]  // 모든 캐릭터 재료를 골랐을 때
        {
            const std::optional<std::size_t> selected{ m_materialBox.GetSelectedIndex() };     // 고른 항목
            if (const auto onSelected{ m_onAllMaterialSelected }; onSelected && selected.has_value()) onSelected(*selected);  // 모든 캐릭터에 적용
        });  // 동작 연결 끝

        m_grid.SetRowHeight(ROW_HEIGHT);                 // 두 줄 칸
        m_grid.SetEditInput(false, IsStageCharacter);    // 숫자만 (IME 끔)
        m_grid.SetOnCellEdited([this](std::size_t row, std::size_t column, const std::wstring& text)  // 칸 편집을 확정했을 때
        {
            if (column != COL_STAGE) return;                                               // 단계 칸만 편집됨
            if (const auto onEdited{ m_onStageEdited }) onEdited(row, text);               // 해석 · 저장은 매니저
        });  // 동작 연결 끝
        m_grid.SetOnCellClicked([this](std::size_t row, std::size_t column)  // 칸을 눌렀을 때
        {
            if (column != COL_MATERIAL) return;                                            // 재료 칸만
            if (const auto onClicked{ m_onMaterialClicked }) onClicked(row);               // 장비 ↔ 장신구
        });  // 동작 연결 끝
    }

    FrontierRewardView::~FrontierRewardView() = default;  // 부품은 m_host가 정리

    void FrontierRewardView::SetOnSyncRoster(std::function<void(const std::wstring& characterName)> onSyncRoster)  // [원정대 동기화] · 이름 칸 Enter
    {
        m_onSyncRoster = std::move(onSyncRoster);  // 동기화 알림 연결
    }

    void FrontierRewardView::SetOnAllMaterialSelected(std::function<void(std::size_t materialIndex)> onSelected)  // 모든 캐릭터 재료를 고름
    {
        m_onAllMaterialSelected = std::move(onSelected);  // 모든 캐릭터 재료 알림 연결
    }

    void FrontierRewardView::SetOnStageEdited(std::function<void(std::size_t row, const std::wstring& text)> onEdited)  // 최고 단계 칸 편집 확정
    {
        m_onStageEdited = std::move(onEdited);  // 단계 편집 알림 연결
    }

    void FrontierRewardView::SetOnMaterialClicked(std::function<void(std::size_t row)> onClicked)  // 택1 재료 칸을 누름
    {
        m_onMaterialClicked = std::move(onClicked);  // 재료 칸 알림 연결
    }

    void FrontierRewardView::SetCharacterName(std::wstring name)  // 대표 캐릭터 이름 채우기
    {
        m_nameBox.SetText(std::move(name));  // 이름 채우기
    }

    const std::wstring& FrontierRewardView::GetCharacterName() const noexcept  // 이름 칸에 적힌 글자
    {
        return m_nameBox.GetText();  // 적힌 이름
    }

    void FrontierRewardView::SetSyncBusy(bool isBusy)  // 동기화 중이면 버튼을 잠금
    {
        m_syncButton.SetText(std::wstring{ isBusy ? SYNC_BUSY_TEXT : SYNC_TEXT });  // 진행 상태 글자
        m_syncButton.SetEnabled(!isBusy);                                          // 겹쳐 누르지 않게
    }

    void FrontierRewardView::SetRows(const std::vector<FrontierCharacterRow>& rows)  // 캐릭터 표 채우기 (모든 캐릭터 재료 선택 상자도 맞춤)
    {
        if (rows.size() != m_rowCount) InvalidateLayout();                                  // 카드 높이가 달라짐
        m_rowCount = rows.size();                                                           // 캐릭터 수
        m_grid.SetRowCount(m_rowCount);                                                     // 행 수
        for (std::size_t row{}; row < rows.size(); ++row) ShowRow(row, rows[row]);          // 줄마다

        // 모두 같으면 그 재료, 섞였으면 선택 없음 (어느 쪽을 골라도 다시 모두에 적용할 수 있게)
        m_isMaterialMixed = std::ranges::any_of(rows, [&rows](const FrontierCharacterRow& row) { return row.m_materialIndex != rows.front().m_materialIndex; });  // 첫 줄과 다른 줄이 있는지
        if (m_isMaterialMixed) m_materialBox.SetSelectedIndex(std::nullopt);                // 섞임
        else if (!rows.empty()) m_materialBox.SetSelectedIndex(rows.front().m_materialIndex);  // 모두 같음
    }

    void FrontierRewardView::ShowRow(std::size_t row, const FrontierCharacterRow& content)  // 표 한 줄 글자 · 색
    {
        const std::size_t material{ std::min(content.m_materialIndex, MATERIAL_CHIPS.size() - 1) };  // 경계 검사한 재료 번호
        const bool hasReward{ content.m_stage > 0 };                                                // 보상이 있는지
        const Core::Color& valueColor{ hasReward ? Theme::TEXT_COLOR : Theme::MUTED_TEXT_COLOR };    // 안 함이면 흐리게

        m_grid.SetCellText(row, COL_NAME, content.m_name);                                          // 이름
        m_grid.SetCellStyle(row, COL_NAME, UI::GridCellStyle{ Theme::CELL_BACK_COLOR, Theme::TEXT_COLOR, Core::FontWeight::BOLD });  // 굵게
        m_grid.SetCellText(row, COL_DETAIL, content.m_detail);                                      // 직업 · 레벨
        m_grid.SetCellStyle(row, COL_DETAIL, UI::GridCellStyle{ Theme::CELL_BACK_COLOR, Theme::MUTED_TEXT_COLOR });  // 보조 글자
        m_grid.SetCellText(row, COL_STAGE, std::to_wstring(content.m_stage));                       // 단계
        m_grid.SetCellStyle(row, COL_STAGE, UI::GridCellStyle{ Theme::INPUT_BACK_COLOR, valueColor, Core::FontWeight::BOLD });  // 입력칸 바탕
        m_grid.SetCellEditable(row, COL_STAGE, true);                                               // 고칠 수 있는 칸
        m_grid.SetCellText(row, COL_MATERIAL, std::wstring{ MATERIAL_CHIPS[material] });            // 택1 재료
        UI::GridCellStyle chipStyle{ Theme::CELL_BACK_COLOR, MATERIAL_COLORS[material], Core::FontWeight::BOLD, UI::GridDecoration::DECORATION_CHIP };  // 누를 수 있는 칩
        chipStyle.m_accentColor = MATERIAL_COLORS[material];                                        // 칩 테두리 색
        m_grid.SetCellStyle(row, COL_MATERIAL, chipStyle);                                          // 칩 모양
        m_grid.SetCellText(row, COL_GEM, content.m_gem);                                            // 광휘의 보석
        m_grid.SetCellStyle(row, COL_GEM, UI::GridCellStyle{ Theme::CELL_BACK_COLOR, hasReward ? Theme::HIGHLIGHT_TEXT_COLOR : Theme::MUTED_TEXT_COLOR, Core::FontWeight::BOLD });  // 골드 숫자
        m_grid.SetCellText(row, COL_EQUIPMENT, content.m_equipment);                                // 장비 · 장신구
        m_grid.SetCellStyle(row, COL_EQUIPMENT, UI::GridCellStyle{ Theme::CELL_BACK_COLOR, content.m_equipmentColor, Core::FontWeight::BOLD });  // 등급 색
        m_grid.SetCellText(row, COL_ITEMS, content.m_materials);                                    // 받는 재료
        m_grid.SetCellStyle(row, COL_ITEMS, UI::GridCellStyle{ Theme::CELL_BACK_COLOR, valueColor });  // 일반 글자
    }

    void FrontierRewardView::SetOverview(FrontierOverview overview)  // 히어로 띠 · 총합 카드
    {
        if (overview.m_weeklyRows.size() != m_overview.m_weeklyRows.size() || overview.m_firstClearRows.size() != m_overview.m_firstClearRows.size()) InvalidateLayout();  // 카드 높이가 달라짐
        m_overview = std::move(overview);  // 내용 보관 (Render에서 그림)
    }

    void FrontierRewardView::CommitEdit()  // 편집 중인 단계 칸 확정 (목록이 바뀌기 전)
    {
        m_grid.CommitEdit();  // 편집 중이면 확정
    }

    float FrontierRewardView::PlacePage(Core::RectF area, float viewHeight)  // 부품 · 카드 배치 (내용 아래쪽 y를 돌려줌)
    {
        const float viewBottom{ area.m_top + viewHeight };                                           // 스크롤하지 않았을 때 화면 아래
        const std::vector<PageLayout::FieldLabel> slots{ PageLayout::LayoutFieldRow(area, FIELDS) }; // 입력 줄 (좁으면 다음 줄로)
        m_nameBox.SetBounds(slots[FIELD_NAME].m_controlBounds);                                      // 이름 칸
        m_syncButton.SetBounds(slots[FIELD_SYNC].m_controlBounds);                                   // 동기화 버튼
        m_materialBox.SetBounds(slots[FIELD_MATERIAL].m_controlBounds);                              // 재료 선택
        m_nameLabelBounds = slots[FIELD_NAME].m_labelBounds;                                         // 이름 칸 글자
        m_materialLabelBounds = slots[FIELD_MATERIAL].m_labelBounds;                                 // 재료 선택 글자
        m_heroBounds = PageLayout::TakeTop(area, PageLayout::HERO_BAND_HEIGHT);                      // 히어로 띠

        const float tableHeight{ PageLayout::FitTableCardHeight(m_rowCount, viewBottom - area.m_top, ROW_HEIGHT) };  // 표 카드 높이 (넘치면 표 안에서 스크롤)
        const float weeklyHeight{ GetTotalCardHeight(m_overview.m_weeklyRows.size()) };              // 주간 카드 높이
        const float firstHeight{ GetTotalCardHeight(m_overview.m_firstClearRows.size()) };           // 최초 완료 카드 높이

        if (PageLayout::CanSplitBody(area, TABLE_CARD_MIN_WIDTH))  // 넓은 창: 왼쪽 표 | 오른쪽 총합 두 장
        {
            PageLayout::BodyColumns columns{ PageLayout::SplitBody(area) };                          // 두 열
            PlaceTable(PageLayout::TakeTop(columns.m_main, tableHeight));                            // 표
            m_weeklyBounds = PageLayout::TakeTop(columns.m_side, weeklyHeight);                      // 주간 총합 (위 = 가장 눈에 띄게)
            m_firstClearBounds = PageLayout::TakeTop(columns.m_side, firstHeight);                   // 최초 완료 총합
        }
        else  // 좁은 창: 표 아래에 총합
        {
            PlaceTable(PageLayout::TakeTop(area, tableHeight));                                      // 전체 너비 표
            if (area.m_right - area.m_left >= PageLayout::SIDE_COLUMN_MIN_WIDTH * static_cast<float>(TOTAL_CARD_COUNT) + PageLayout::CARD_GAP)  // 두 장이 나란히 들어감
            {
                const std::vector<Core::RectF> cards{ PageLayout::SplitColumns(PageLayout::TakeTop(area, std::max(weeklyHeight, firstHeight)), TOTAL_CARD_COUNT, PageLayout::CARD_GAP) };  // 같은 높이로
                m_weeklyBounds = cards.front();                                                      // 왼쪽 = 주간
                m_firstClearBounds = cards.back();                                                   // 오른쪽 = 최초 완료
            }
            else  // 아주 좁으면(미니 모드) 한 장씩
            {
                m_weeklyBounds = PageLayout::TakeTop(area, weeklyHeight);                            // 주간
                m_firstClearBounds = PageLayout::TakeTop(area, firstHeight);                         // 최초 완료
            }
        }
        return std::max({ m_tableCard.m_bounds.m_bottom, m_weeklyBounds.m_bottom, m_firstClearBounds.m_bottom });  // 마지막 내용의 아래
    }

    void FrontierRewardView::PlaceTable(const Core::RectF& card)  // 캐릭터 표 카드 안쪽
    {
        m_tableCard = PageLayout::LayoutTableCard(card, m_rowCount == 0);  // 표 · 안내 · 아래 줄
        m_grid.SetBounds(m_tableCard.m_gridBounds);                        // 표 자리
    }

    void FrontierRewardView::Render(Core::Renderer& renderer, const Core::RectF& contentArea)  // 카드 · 히어로 띠 · 부품 그리기
    {
        LayoutPage(contentArea);  // 크기 · 줄 수가 바뀌었으면 다시 배치

        PageLayout::DrawFieldLabel(renderer, m_nameLabelBounds, NAME_LABEL_TEXT);                                                        // 이름 칸 글자
        PageLayout::DrawFieldLabel(renderer, m_materialLabelBounds, m_isMaterialMixed ? MATERIAL_MIXED_TEXT : MATERIAL_LABEL_TEXT);      // 재료 선택 글자
        PageLayout::DrawHeroBand(renderer, m_heroBounds, m_overview.m_hero, m_overview.m_kpis);                                          // 히어로 띠

        PageLayout::DrawCard(renderer, m_tableCard.m_bounds);                                                                            // 표 카드 바탕
        static_cast<void>(PageLayout::DrawCardTitle(renderer, m_tableCard.m_bounds, TABLE_TITLE));                                       // 표 카드 제목
        if (m_rowCount == 0) PageLayout::DrawEmptyState(renderer, m_tableCard.m_emptyBounds, EMPTY_TITLE, EMPTY_HINT);                   // 원정대 없음 안내
        else PageLayout::DrawTableFooter(renderer, m_tableCard.m_footerBounds, TABLE_LEFT_TEXT, TABLE_RIGHT_TEXT);                       // 입력 방법

        RenderTotalCard(renderer, m_weeklyBounds, WEEKLY_TITLE, WEEKLY_RIGHT_TEXT, WEEKLY_NOTE, m_overview.m_weeklyRows);                // 주간 총합
        RenderTotalCard(renderer, m_firstClearBounds, FIRST_TITLE, FIRST_RIGHT_TEXT, FIRST_NOTE, m_overview.m_firstClearRows);           // 최초 완료 총합

        m_host.Render(renderer);      // 부품 + 펼친 목록
        RenderScrollThumb(renderer);  // 내용이 창보다 길 때만
    }

    void FrontierRewardView::RenderTotalCard(Core::Renderer& renderer, const Core::RectF& card, std::wstring_view title, std::wstring_view rightText, std::wstring_view note, std::span<const PageLayout::KeyValueRow> rows) const  // 총합 카드 한 장
    {
        PageLayout::DrawCard(renderer, card);                                                        // 카드 바탕
        Core::RectF body{ PageLayout::DrawCardTitle(renderer, card, title, rightText) };             // 제목 → 본문 자리
        body.m_bottom = std::max(body.m_top, card.m_bottom - PageLayout::TABLE_FOOTER_HEIGHT);       // 아래 설명 줄을 뺌
        if (rows.empty()) PageLayout::DrawCardMessage(renderer, body, EMPTY_TOTAL_TEXT);             // 아직 입력 전
        else PageLayout::DrawKeyValueRows(renderer, body, rows);                                     // 품목 … 수량
        PageLayout::DrawTableFooter(renderer, Core::RectF{ card.m_left, body.m_bottom, card.m_right, card.m_bottom }, note, {});  // 받는 규칙
    }
}
