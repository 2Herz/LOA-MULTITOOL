module LostArkMultiTool.Views.AccessoryFinderView;

import std;
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Core.Input;
import LostArkMultiTool.Core.NumberFormat;
import LostArkMultiTool.Core.Platform;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Core.TextEncoding;
import LostArkMultiTool.Models.MarketItem;   // 주문서 줄의 거래소 원본 (이름 · 가격 · 남은 거래 횟수)
import LostArkMultiTool.Services.EnchantScrollSearchService;   // 주문서 부위 · 등급 · 한 페이지 · 카테고리 코드
import LostArkMultiTool.Views.FinderViewBase;   // 프레임 전달 공통 바탕
import LostArkMultiTool.Views.PageLayout;
import LostArkMultiTool.Views.Theme;
import LostArkMultiTool.Views.UI.Button;
import LostArkMultiTool.Views.UI.ComboBox;
import LostArkMultiTool.Views.UI.ControlHost;
import LostArkMultiTool.Views.UI.Grid;
import LostArkMultiTool.Views.UI.Label;
import LostArkMultiTool.Views.UI.TextBox;

namespace LostArkMultiTool::Views
{
    namespace
    {
        // ===== 검색 조건 선택지 (2부: 마력 주입 주문서) =====
        // 부위 (콤보 상자 0번 = 전체, 1번부터 ScrollPart 순서)
        constexpr std::size_t SCROLL_PART_ITEM_COUNT{ 4 };   // 부위 항목 수 (전체 + 3부위)
        constexpr std::array<std::wstring_view, SCROLL_PART_ITEM_COUNT> SCROLL_PART_ITEMS{ L"전체", L"목걸이", L"귀걸이", L"반지" };   // 부위 콤보 항목
        constexpr std::array<Models::ScrollPart, SCROLL_PART_ITEM_COUNT - 1> SCROLL_PARTS{
            Models::ScrollPart::PART_NECKLACE, Models::ScrollPart::PART_EARRING, Models::ScrollPart::PART_RING };   // 1번부터의 부위
        constexpr std::size_t ALL_ITEM_INDEX{ 0 };   // 콤보 0번 = 조건 없음 (부위 · 등급 공통)

        // 등급 (콤보 상자 0번 = 전체 등급, 1번부터 1 ~ 6등급)
        constexpr std::wstring_view ALL_GRADE_TEXT{ L"전체 등급" };   // 등급 조건 없음
        constexpr std::wstring_view GRADE_ITEM_FORMAT{ L"{}등급" };   // "3등급"

        // 예전 악세 검색의 최소 품질 (부품은 숨겨 두고 선택지만 채워 둠, 값을 읽는 함수는 지움)
        constexpr std::size_t QUALITY_COUNT{ 6 };
        constexpr std::array<int, QUALITY_COUNT> QUALITY_OPTIONS{ 0, 50, 70, 80, 90, 100 };
        constexpr int ANY_QUALITY{ 0 };
        constexpr std::wstring_view ANY_QUALITY_TEXT{ L"전체" };
        constexpr std::wstring_view QUALITY_ITEM_FORMAT{ L"{} 이상" };

        // ===== 결과 표 열 (주문서) =====
        constexpr std::size_t COL_NAME{ 0 };             // 주문서 (등급색 첫 글자 배지 + 이름)
        constexpr std::size_t COL_GRADE{ 1 };            // 분류 칩 ("목걸이 · 1등급")
        constexpr std::size_t COL_TRADE_COUNT{ 2 };      // 남은 거래 횟수
        constexpr std::size_t COL_MIN_PRICE{ 3 };        // 현재 최저가
        constexpr std::size_t COL_YESTERDAY_PRICE{ 4 };  // 전일 평균
        constexpr std::size_t COL_RECENT_PRICE{ 5 };     // 최근 거래가
        constexpr std::size_t COLUMN_COUNT{ 6 };         // 열 수
        constexpr std::array<std::wstring_view, COLUMN_COUNT> COLUMN_HEADERS{ L"주문서", L"분류", L"남은 거래", L"현재 최저가", L"전일 평균", L"최근가" };   // 머리글
        // 열마다 가장 긴 글자 + 칸 여백 20이 들어가는 너비 (DIP, 합 780 → 본문 너비 884에서도 잘리지 않음, 남는 너비는 이 비율로 나눔)
        constexpr float NAME_COLUMN_WIDTH{ 252.0f };          // 배지 34 + "1등급 목걸이 마력 주입 주문서" 196
        constexpr float GRADE_COLUMN_WIDTH{ 122.0f };         // 칩 "목걸이 · 6등급" 84 + 16
        constexpr float TRADE_COUNT_COLUMN_WIDTH{ 118.0f };   // "0회 · 거래 불가" 96
        constexpr float PRICE_COLUMN_WIDTH{ 96.0f };          // 머리글 "현재 최저가" 70 · "9,999,999" 64
        constexpr std::array<float, COLUMN_COUNT> COLUMN_WEIGHTS{ NAME_COLUMN_WIDTH, GRADE_COLUMN_WIDTH, TRADE_COUNT_COLUMN_WIDTH, PRICE_COLUMN_WIDTH, PRICE_COLUMN_WIDTH, PRICE_COLUMN_WIDTH };   // 열 너비 비율
        constexpr std::wstring_view CHIP_FORMAT{ L"{} · {}등급" };   // 분류 칩 글자 "목걸이 · 1등급"
        constexpr std::array<std::wstring_view, SCROLL_PART_ITEM_COUNT - 1> SCROLL_PART_NAMES{ L"목걸이", L"귀걸이", L"반지" };   // ScrollPart 순서의 부위 이름

        // ===== 표시 형식 =====
        constexpr int AMOUNT_DECIMALS{ 0 };   // 골드는 정수
        constexpr std::wstring_view EMPTY_TEXT{ L"-" };   // 값 없음
        constexpr std::wstring_view TRADE_COUNT_FORMAT{ L"{}회" };   // "2회"
        constexpr std::wstring_view NO_TRADE_LEFT_TEXT{ L"0회 · 거래 불가" };   // 남은 거래 0회
        constexpr int NO_TRADE_LEFT{ 0 };     // 더 거래할 수 없는 횟수

        // ===== 글자 =====
        constexpr std::wstring_view CATEGORY_LABEL_TEXT{ L"부위" };   // 주문서 부위 칸 이름
        constexpr std::wstring_view GRADE_LABEL_TEXT{ L"등급" };      // 주문서 등급 칸 이름
        constexpr std::wstring_view ROLE_LABEL_TEXT{ L"역할" };   // 역할 칸 이름
        constexpr std::size_t ROLE_COUNT{ 2 };   // 역할 선택지 수
        constexpr std::array<std::wstring_view, ROLE_COUNT> ROLE_ITEMS{ L"딜러", L"서포터" };   // 역할 선택지 (첫 항목 = 기본)
        constexpr std::wstring_view QUALITY_LABEL_TEXT{ L"품질" };
        constexpr std::wstring_view SEARCH_TEXT{ L"검색" };
        constexpr std::wstring_view SEARCHING_BUTTON_TEXT{ L"검색 중…" };   // 조회 중 버튼 글자
        constexpr std::wstring_view OPTION_LABEL_TEXT{ L"연마 효과" };
        constexpr std::wstring_view MAIN_STAT_LABEL_TEXT{ L"주스탯" };            // 주스탯 최소 수치 칸 이름
        constexpr std::wstring_view MAIN_STAT_PLACEHOLDER{ L"최소 수치" };        // 비어 있을 때 안내 글자
        constexpr std::size_t MAIN_STAT_MAX_LENGTH{ 6 };                          // 주스탯 입력 최대 자릿수 (악세 주스탯은 5자리)
        constexpr int PREVIOUS_PAGE_STEP{ -1 };
        constexpr int NEXT_PAGE_STEP{ 1 };
        constexpr std::wstring_view PREVIOUS_TEXT{ L"◀ 이전" };
        constexpr std::wstring_view NEXT_TEXT{ L"다음 ▶" };
        constexpr std::wstring_view INITIAL_STATUS_TEXT{ L"부위를 고르고 [검색]을 눌러 주세요." };
        constexpr std::wstring_view PANEL_TITLE{ L"거래소 마력 주입 주문서 (고대 · 남은 거래 횟수별, 1등급이 가장 비쌈 · 인장 주문서는 거래소에 없음)" };   // 표 카드 아래 설명
        constexpr std::wstring_view CARD_TITLE{ L"마력 주입 주문서 시세" };   // 결과 카드 제목
        constexpr std::wstring_view EMPTY_BEFORE_TITLE{ L"아직 검색하지 않았어요" };
        constexpr std::wstring_view EMPTY_BEFORE_HINT{ L"부위 · 등급을 고르고 [검색]을 눌러 주세요. (2부부터 경매장 악세 검색 대신 주문서 시세를 보여 줘요)" };
        constexpr std::wstring_view EMPTY_NONE_TITLE{ L"조건에 맞는 주문서가 없어요" };
        constexpr std::wstring_view EMPTY_NONE_HINT{ L"등급을 '전체 등급'으로 바꾸거나, 부위를 바꿨다면 [검색]을 다시 눌러 주세요." };

        // ===== 히어로 · KPI =====
        constexpr std::wstring_view PRICE_FORMAT{ L"{} G" };                      // 금액
        constexpr std::wstring_view HERO_LABEL{ L"가장 싼 주문서" };   // 히어로 이름
        constexpr std::wstring_view HERO_EMPTY_VALUE{ L"아직 조회 전" };   // 한 번도 검색하지 않았을 때 값
        constexpr std::wstring_view HERO_EMPTY_SUB{ L"[검색]을 누르면 채워져요" };   // 검색 전 히어로 설명: 다음에 할 일
        constexpr std::wstring_view HERO_NO_LISTING{ L"매물 없음" };   // 검색했지만 살 수 있는 주문서가 없을 때 값
        constexpr std::wstring_view HERO_NO_LISTING_SUB{ L"지금 조건에 맞는 매물이 없어요" };   // 매물이 없을 때 설명
        constexpr std::wstring_view KPI_COUNT_LABEL{ L"찾은 주문서" };   // KPI 1칸 이름
        constexpr std::wstring_view KPI_COUNT_FORMAT{ L"{}개" };   // 찾은 주문서 수 형식
        constexpr std::wstring_view KPI_COUNT_SUB{ L"조건 일치" };   // 찾은 수 아래 설명
        constexpr std::wstring_view KPI_AVERAGE_LABEL{ L"평균가" };   // KPI 2칸 이름
        constexpr std::wstring_view KPI_AVERAGE_SUB_FORMAT{ L"매물 있는 {}개 기준" };   // 평균에 넣은 주문서 수 설명
        constexpr std::wstring_view KPI_TIME_LABEL{ L"마지막 검색" };   // KPI 3칸: 검색을 마친 시각
        constexpr std::size_t BADGE_LENGTH{ 1 };   // 배지에 넣는 이름 앞 글자 수

        // ===== 배치 (DIP) =====
        constexpr float PAGE_BUTTON_WIDTH{ 80.0f };      // ◀ 이전 · 다음 ▶
        constexpr float PAGE_BUTTON_GAP{ 6.0f };         // 두 버튼 사이
        constexpr float PAGE_LABEL_RIGHT_GAP{ 8.0f };    // 페이지 글자와 이전 버튼 사이
        constexpr float FOOTER_HEIGHT{ 54.0f };          // 표 아래 줄 (페이지 이동 버튼 38 + 위아래 8)
        constexpr float NOTE_HEIGHT{ 24.0f };            // 카드 아래 설명 줄
        constexpr float HALF{ 0.5f };

        // 입력 줄 칸 (순서 = FieldIndex): 최소 너비 · 남는 너비를 나눠 가질 비율 (0 = 고정)
        enum FieldIndex : std::size_t { FIELD_PART, FIELD_GRADE, FIELD_SEARCH, FIELD_COUNT };
        constexpr std::array<PageLayout::FieldSize, FIELD_COUNT> FIELDS{ {   // 칸마다 { 최소 너비, 남는 너비 비율 }
            { 160.0f, 0.0f },   // 부위
            { 160.0f, 0.0f },   // 등급 ("전체 등급" 61 + 여백 · 화살표 52)
            { 104.0f, 0.0f }    // [검색] ("검색 중…" 59)
        } };

        constexpr Core::TextStyle BAR_TEXT_STYLE{ Theme::FONT_SIZE_NORMAL, Core::FontWeight::NORMAL, Core::TextAlign::LEADING };
        constexpr Core::TextStyle PAGE_TEXT_STYLE{ Theme::FONT_SIZE_NORMAL, Core::FontWeight::NORMAL, Core::TextAlign::TRAILING };   // 페이지 글자 (이전 버튼 쪽으로 붙임)

        [[nodiscard]] std::wstring FormatAmount(std::int64_t value)
        {
            return Core::NumberFormat::FormatNumber(static_cast<double>(value), AMOUNT_DECIMALS);
        }

        // 고정 선택지를 콤보 상자 항목으로
        template <std::size_t Count>
        [[nodiscard]] std::vector<std::wstring> ToItems(const std::array<std::wstring_view, Count>& texts)
        {
            return std::vector<std::wstring>(texts.begin(), texts.end());
        }

        [[nodiscard]] std::vector<std::wstring> MakeQualityItems()
        {
            std::vector<std::wstring> items;
            items.reserve(QUALITY_COUNT);
            for (const int quality : QUALITY_OPTIONS)
            {
                items.push_back(quality == ANY_QUALITY ? std::wstring{ ANY_QUALITY_TEXT } : std::format(QUALITY_ITEM_FORMAT, quality));
            }
            return items;
        }

        [[nodiscard]] std::vector<UI::GridColumn> MakeColumns()
        {
            std::vector<UI::GridColumn> columns;   // 열 정의
            columns.reserve(COLUMN_COUNT);         // 미리 확보
            for (std::size_t column{}; column < COLUMN_COUNT; ++column)   // 열마다
            {
                const bool isText{ column == COL_NAME || column == COL_GRADE };   // 글자 열은 왼쪽 정렬
                columns.push_back(UI::GridColumn{ std::wstring{ COLUMN_HEADERS[column] }, COLUMN_WEIGHTS[column],
                    isText ? Core::TextAlign::LEADING : Core::TextAlign::TRAILING });   // 숫자 열은 오른쪽 정렬
            }
            return columns;   // 열 정의
        }

        // 등급 콤보 항목 ("전체 등급" + 1 ~ 6등급)
        [[nodiscard]] std::vector<std::wstring> MakeGradeItems()
        {
            std::vector<std::wstring> items{ std::wstring{ ALL_GRADE_TEXT } };   // 0번 = 전체
            for (int grade{ Core::APPConstants::MIN_SCROLL_GRADE }; grade <= Core::APPConstants::MAX_SCROLL_GRADE; ++grade)   // 1 ~ 6등급
            {
                items.push_back(std::format(GRADE_ITEM_FORMAT, grade));   // "1등급"
            }
            return items;   // 항목
        }

        // 가격 칸 글자 (0 이하 = 매물 · 거래 없음 → "-")
        [[nodiscard]] std::wstring FormatPrice(double price)
        {
            if (price <= 0.0) return std::wstring{ EMPTY_TEXT };                             // 없음
            return Core::NumberFormat::FormatNumber(price, AMOUNT_DECIMALS);                // "1,234"
        }

        // 남은 거래 횟수 글자 (2회 · 1회 · 0회 거래 불가, 정보 없음 = "-")
        [[nodiscard]] std::wstring FormatTradeCount(const std::optional<int>& count)
        {
            if (!count.has_value()) return std::wstring{ EMPTY_TEXT };             // 정보 없음
            if (*count <= NO_TRADE_LEFT) return std::wstring{ NO_TRADE_LEFT_TEXT };   // 더 거래할 수 없음
            return std::format(TRADE_COUNT_FORMAT, *count);                        // "2회"
        }
    }

    AccessoryFinderView::AccessoryFinderView(Core::Platform& platform)
        : m_roleLabel{ m_host.Emplace<UI::Label>(std::wstring{ ROLE_LABEL_TEXT }, BAR_TEXT_STYLE, Theme::TEXT_COLOR) }   // 역할 이름
        , m_roleBox{ m_host.Emplace<UI::ComboBox>() }   // 역할 선택 칸
        , m_categoryBox{ m_host.Emplace<UI::ComboBox>() }
        , m_gradeBox{ m_host.Emplace<UI::ComboBox>() }   // 등급 선택 칸
        , m_qualityLabel{ m_host.Emplace<UI::Label>(std::wstring{ QUALITY_LABEL_TEXT }, BAR_TEXT_STYLE, Theme::TEXT_COLOR) }
        , m_qualityBox{ m_host.Emplace<UI::ComboBox>() }
        , m_mainStatLabel{ m_host.Emplace<UI::Label>(std::wstring{ MAIN_STAT_LABEL_TEXT }, BAR_TEXT_STYLE, Theme::TEXT_COLOR) }
        , m_mainStatBox{ m_host.Emplace<UI::TextBox>(platform, std::wstring{ MAIN_STAT_PLACEHOLDER }) }
        , m_searchButton{ m_host.Emplace<UI::Button>(std::wstring{ SEARCH_TEXT }, UI::ButtonStyle::BUTTON_PRIMARY, nullptr) }
        , m_optionLabel{ m_host.Emplace<UI::Label>(std::wstring{ OPTION_LABEL_TEXT }, BAR_TEXT_STYLE, Theme::TEXT_COLOR) }
        , m_optionSlots{ MakeOptionSlots() }
        , m_listingGrid{ m_host.Emplace<UI::Grid>(platform, MakeColumns(), 0) }
        , m_previousButton{ m_host.Emplace<UI::Button>(std::wstring{ PREVIOUS_TEXT }, UI::ButtonStyle::BUTTON_SECONDARY, nullptr) }
        , m_pageLabel{ m_host.Emplace<UI::Label>(std::wstring{}, PAGE_TEXT_STYLE, Theme::TEXT_COLOR) }
        , m_nextButton{ m_host.Emplace<UI::Button>(std::wstring{ NEXT_TEXT }, UI::ButtonStyle::BUTTON_SECONDARY, nullptr) }
        , m_statusText{ INITIAL_STATUS_TEXT }
    {
        // 고정 선택지 (첫 항목이 기본: 부위 전체 · 등급 전체)
        m_categoryBox.SetOnCard(false);                        // 카드 밖 입력 줄 색
        m_categoryBox.SetItems(ToItems(SCROLL_PART_ITEMS));   // 전체 · 목걸이 · 귀걸이 · 반지
        m_categoryBox.SetSelectedIndex(ALL_ITEM_INDEX);        // 기본 전체
        m_categoryBox.SetOnSelectionChanged([this]             // 부위를 바꾸면 매니저가 목록을 다시 거름
        {
            if (const auto onCategoryChanged{ m_onCategoryChanged }) onCategoryChanged();
        });
        m_gradeBox.SetOnCard(false);                           // 카드 밖 입력 줄 색
        m_gradeBox.SetItems(MakeGradeItems());                 // 전체 등급 · 1 ~ 6등급
        m_gradeBox.SetSelectedIndex(ALL_ITEM_INDEX);           // 기본 전체 등급
        m_gradeBox.SetOnSelectionChanged([this]                // 등급을 바꿔도 같은 알림 (다시 거름)
        {
            if (const auto onCategoryChanged{ m_onCategoryChanged }) onCategoryChanged();
        });
        m_roleBox.SetItems(ToItems(ROLE_ITEMS));   // 딜러 · 서포터
        m_roleBox.SetSelectedIndex(0);   // 기본 딜러
        m_roleBox.SetOnSelectionChanged([this]   // 역할이 바뀌면 부위가 바뀐 것처럼 유효옵션을 다시 고름
        {
            if (const auto onCategoryChanged{ m_onCategoryChanged }) onCategoryChanged();   // 유효옵션 목록 갱신 알림
        });
        m_qualityBox.SetItems(MakeQualityItems());
        m_qualityBox.SetSelectedIndex(0);

        // 2부부터 쓰지 않는 예전 악세 검색 부품은 숨김 (그리지 않고 Tab 이동 · 마우스도 받지 않음)
        for (UI::Control* hidden : std::initializer_list<UI::Control*>{ &m_roleLabel, &m_roleBox, &m_qualityLabel, &m_qualityBox,
            &m_mainStatLabel, &m_mainStatBox, &m_optionLabel })   // 역할 · 품질 · 주스탯 · 연마 효과 이름
        {
            hidden->SetVisible(false);   // 숨김
        }
        for (const OptionSlot& slot : m_optionSlots)   // 연마 효과 칸
        {
            slot.m_optionBox->SetVisible(false);   // 옵션 상자 숨김
            slot.m_valueBox->SetVisible(false);    // 값 상자 숨김
        }

        // 주스탯 칸: 숫자만 (영문 · 숫자 입력), Enter로 바로 검색
        m_mainStatBox.SetMaxLength(MAIN_STAT_MAX_LENGTH);
        m_mainStatBox.SetIMEAllowed(false);
        m_mainStatBox.SetInputFilter([](wchar_t character) { return character >= L'0' && character <= L'9'; });   // 숫자만 받음
        m_mainStatBox.SetOnSubmit([this]
        {
            if (!m_isBusy) if (const auto onSearch{ m_onSearch }) onSearch();   // 조회 중이 아니면 검색
        });

        m_searchButton.SetOnClick([this]
        {
            if (const auto onSearch{ m_onSearch }) onSearch();
        });
        m_previousButton.SetOnClick([this]
        {
            if (const auto onPageMove{ m_onPageMove }) onPageMove(PREVIOUS_PAGE_STEP);
        });
        m_nextButton.SetOnClick([this]
        {
            if (const auto onPageMove{ m_onPageMove }) onPageMove(NEXT_PAGE_STEP);
        });

        // 결과 표: 읽기 전용, 행 단위 선택
        m_listingGrid.SetSelectionMode(UI::GridSelectionMode::SELECT_ROW);
        m_listingGrid.SetRowHeight(PageLayout::GRID_ROW_HEIGHT);   // 새 디자인 행 높이 (배지 · 칩이 들어감)
        UpdatePageButtons();
    }

    AccessoryFinderView::~AccessoryFinderView() = default;

    std::array<AccessoryFinderView::OptionSlot, Core::APPConstants::MAX_ACCESSORY_OPTION_FILTERS> AccessoryFinderView::MakeOptionSlots()
    {
        std::array<OptionSlot, Core::APPConstants::MAX_ACCESSORY_OPTION_FILTERS> slots;
        for (std::size_t slotIndex{}; slotIndex < slots.size(); ++slotIndex)
        {
            OptionSlot& slot{ slots[slotIndex] };
            slot.m_optionBox = &m_host.Emplace<UI::ComboBox>();   // 옵션 상자 (숨김, 2부부터 쓰지 않음)
            slot.m_valueBox = &m_host.Emplace<UI::ComboBox>();    // 값 상자 (숨김, 2부부터 쓰지 않음)
        }
        return slots;
    }

    void AccessoryFinderView::SetOnSearch(std::function<void()> onSearch)
    {
        m_onSearch = std::move(onSearch);
    }

    void AccessoryFinderView::SetOnPageMove(std::function<void(int pageStep)> onPageMove)
    {
        m_onPageMove = std::move(onPageMove);
    }

    void AccessoryFinderView::SetOnCategoryChanged(std::function<void()> onCategoryChanged)
    {
        m_onCategoryChanged = std::move(onCategoryChanged);
    }

    std::optional<Models::ScrollPart> AccessoryFinderView::GetScrollPart() const noexcept
    {
        const std::size_t index{ m_categoryBox.GetSelectedIndex().value_or(ALL_ITEM_INDEX) };   // 콤보 번호
        if (index == ALL_ITEM_INDEX || index > SCROLL_PARTS.size()) return std::nullopt;        // 전체 (범위 밖도 전체)
        return SCROLL_PARTS[index - 1];                                                         // 1번부터 부위
    }

    std::optional<int> AccessoryFinderView::GetScrollGrade() const noexcept
    {
        const std::size_t index{ m_gradeBox.GetSelectedIndex().value_or(ALL_ITEM_INDEX) };   // 콤보 번호
        const int grade{ static_cast<int>(index) };                                          // 1번 = 1등급
        if (index == ALL_ITEM_INDEX || grade > Core::APPConstants::MAX_SCROLL_GRADE) return std::nullopt;   // 전체 (범위 밖도 전체)
        return grade;                                                                        // 등급
    }

    void AccessoryFinderView::SetBusy(bool isBusy) noexcept
    {
        m_isBusy = isBusy;
        m_searchButton.SetEnabled(!isBusy);
        m_searchButton.SetText(std::wstring{ isBusy ? SEARCHING_BUTTON_TEXT : SEARCH_TEXT });   // 조회 중에는 "검색 중…"
        UpdatePageButtons();
    }

    void AccessoryFinderView::SetStatusText(std::wstring text)
    {
        m_statusText = std::move(text);   // 표 카드 제목 오른쪽에 그림
    }

    void AccessoryFinderView::SetPageInfo(std::wstring text, bool hasPrevious, bool hasNext)
    {
        m_pageLabel.SetText(std::move(text));
        m_hasPrevious = hasPrevious;
        m_hasNext = hasNext;
        UpdatePageButtons();
    }

    // 주문서 표 다시 채우기 (행 수가 바뀌면 표가 맞춰 줄고 늘어남)
    void AccessoryFinderView::ShowScrolls(const Models::EnchantScrollPage& page, std::wstring searchedAtText)
    {
        const UI::GridCellStyle normalStyle{ Theme::CELL_BACK_COLOR, Theme::TEXT_COLOR };        // 기본 칸
        const UI::GridCellStyle mutedStyle{ Theme::CELL_BACK_COLOR, Theme::MUTED_TEXT_COLOR };   // 흐린 칸

        m_hasSearched = true;                            // 결과를 받음
        m_totalCount = page.m_totalCount;                // 조건에 맞는 전체 줄 수
        m_searchedAtText = std::move(searchedAtText);    // 검색 시각
        if (m_rowCount != page.m_quotes.size()) InvalidateLayout();   // 줄 수에 맞춰 표 카드 높이 다시 계산
        m_rowCount = page.m_quotes.size();               // 이 페이지 줄 수

        m_listingGrid.SetRowCount(page.m_quotes.size());   // 이 페이지 줄 수
        for (std::size_t row{}; row < page.m_quotes.size(); ++row)   // 줄마다
        {
            const Models::EnchantScrollQuote& quote{ page.m_quotes[row] };                    // 주문서 한 줄
            const Models::MarketItem& item{ quote.m_item };                                   // 거래소 원본
            const std::wstring name{ Core::TextEncoding::UTF8ToWide(item.m_name) };          // 이름
            const Core::Color& gradeColor{ Theme::GetGradeColor(item.m_gradeName) };         // 등급색 (고대)

            // 주문서: 등급색 첫 글자 배지 + 이름
            m_listingGrid.SetCellText(row, COL_NAME, name);
            m_listingGrid.SetCellStyle(row, COL_NAME, UI::GridCellStyle{ Theme::CELL_BACK_COLOR, Theme::TEXT_COLOR, Core::FontWeight::BOLD,
                UI::GridDecoration::DECORATION_BADGE, name.substr(0, BADGE_LENGTH), gradeColor });

            // 분류 칩: "목걸이 · 1등급"
            const auto partIndex{ static_cast<std::size_t>(quote.m_info.m_part) };                                   // 부위 번호
            const std::wstring_view partName{ partIndex < SCROLL_PART_NAMES.size() ? SCROLL_PART_NAMES[partIndex] : EMPTY_TEXT };   // 부위 이름
            m_listingGrid.SetCellText(row, COL_GRADE, std::format(CHIP_FORMAT, partName, quote.m_info.m_grade));
            m_listingGrid.SetCellStyle(row, COL_GRADE, UI::GridCellStyle{ Theme::CELL_BACK_COLOR, gradeColor, Core::FontWeight::NORMAL,
                UI::GridDecoration::DECORATION_CHIP, {}, gradeColor });

            // 남은 거래 횟수 (0회는 흐리게)
            const bool hasTradeLeft{ item.m_tradeRemainCount.has_value() && *item.m_tradeRemainCount > NO_TRADE_LEFT };   // 더 거래 가능
            m_listingGrid.SetCellText(row, COL_TRADE_COUNT, FormatTradeCount(item.m_tradeRemainCount));
            m_listingGrid.SetCellStyle(row, COL_TRADE_COUNT, hasTradeLeft ? normalStyle : mutedStyle);

            // 현재 최저가는 굵게 (매물이 없으면 "-")
            const bool hasMinPrice{ item.m_currentMinPrice > 0.0 };   // 매물 있음
            m_listingGrid.SetCellText(row, COL_MIN_PRICE, FormatPrice(item.m_currentMinPrice));
            m_listingGrid.SetCellStyle(row, COL_MIN_PRICE, hasMinPrice
                ? UI::GridCellStyle{ Theme::CELL_BACK_COLOR, Theme::HIGHLIGHT_TEXT_COLOR, Core::FontWeight::BOLD } : mutedStyle);

            m_listingGrid.SetCellText(row, COL_YESTERDAY_PRICE, FormatPrice(item.m_yesterdayAvgPrice));   // 전일 평균
            m_listingGrid.SetCellStyle(row, COL_YESTERDAY_PRICE, normalStyle);
            m_listingGrid.SetCellText(row, COL_RECENT_PRICE, FormatPrice(item.m_recentPrice));             // 최근가
            m_listingGrid.SetCellStyle(row, COL_RECENT_PRICE, normalStyle);
        }
    }

    void AccessoryFinderView::SetStats(ScrollStats stats)   // 매니저가 계산한 최저가 · 평균가를 받음
    {
        m_stats = std::move(stats);   // 다음 Render부터 보임
    }

    void AccessoryFinderView::Render(Core::Renderer& renderer, const Core::RectF& contentArea)
    {
        LayoutPage(contentArea);   // 크기 · 줄 수가 바뀌었으면 다시 배치

        // 입력칸 이름 · 히어로 띠
        PageLayout::DrawFieldLabel(renderer, m_categoryLabelBounds, CATEGORY_LABEL_TEXT);
        PageLayout::DrawFieldLabel(renderer, m_gradeLabelBounds, GRADE_LABEL_TEXT);   // 등급 목록 상자 위 이름
        PageLayout::DrawHeroBand(renderer, m_heroBounds, BuildHero(), BuildKpis());   // 가장 싼 주문서 + 보조 숫자 3칸

        // 시세 표 카드 + 아래 설명
        PageLayout::DrawCard(renderer, m_tableCard.m_bounds);
        static_cast<void>(PageLayout::DrawCardTitle(renderer, m_tableCard.m_bounds, CARD_TITLE, m_statusText));   // 카드 제목 + 오른쪽 상태 글자 (검색 안내 · 결과)
        RenderEmptyState(renderer);   // 결과가 없으면 표 자리에 안내
        PageLayout::DrawTableFooter(renderer, m_noteBounds, PANEL_TITLE, {});   // 카드 아래 한 줄: 어떤 주문서 시세인지 설명

        m_host.Render(renderer);       // 부품 (펼친 목록이 맨 위)
        RenderScrollThumb(renderer);   // 내용이 창보다 길 때만
    }

    // 위에서부터: 입력 줄 → 히어로 띠 → 시세 표 카드 → 설명 (예전 역할 · 품질 · 주스탯 · 연마 효과 부품은 숨겨서 배치하지 않음)
    float AccessoryFinderView::PlacePage(Core::RectF area, float viewHeight)
    {
        const float viewBottom{ area.m_top + viewHeight };   // 스크롤하지 않았을 때 화면 아래

        // 입력 줄: [부위] [등급] [검색]
        const std::vector<PageLayout::FieldLabel> slots{ PageLayout::LayoutFieldRow(area, FIELDS) };
        m_categoryBox.SetBounds(slots[FIELD_PART].m_controlBounds);   // 부위 목록 상자
        m_gradeBox.SetBounds(slots[FIELD_GRADE].m_controlBounds);   // 등급 목록 상자
        m_searchButton.SetBounds(slots[FIELD_SEARCH].m_controlBounds);   // [검색] 버튼
        m_categoryLabelBounds = slots[FIELD_PART].m_labelBounds;   // 이름 자리
        m_gradeLabelBounds = slots[FIELD_GRADE].m_labelBounds;   // 등급 이름 자리

        m_heroBounds = PageLayout::TakeTop(area, PageLayout::HERO_BAND_HEIGHT);   // 히어로 띠

        // 표 카드: 줄 수에 맞춘 높이 (모자라면 표가 안에서 스크롤)
        const float availableHeight{ viewBottom - area.m_top - PageLayout::CARD_GAP - NOTE_HEIGHT };   // 설명 줄을 뺀 남은 높이
        const float tableHeight{ PageLayout::FitTableCardHeight(m_rowCount, availableHeight, PageLayout::GRID_ROW_HEIGHT, FOOTER_HEIGHT) };   // 줄 수에 맞춘 카드 높이
        m_tableCard = PageLayout::LayoutTableCard(PageLayout::TakeTop(area, tableHeight), m_rowCount == 0, FOOTER_HEIGHT);   // 시세 표 카드 (줄이 없으면 안내 자리)
        m_listingGrid.SetBounds(m_tableCard.m_gridBounds);   // 시세 표를 카드 안에 맞춤
        PlaceFooter();   // 표 아래 페이지 이동 줄

        m_noteBounds = PageLayout::TakeTop(area, NOTE_HEIGHT);   // 설명 줄
        return m_noteBounds.m_bottom;   // 마지막 내용의 아래 (스크롤 범위 계산에 쓰임)
    }

    // 표 아래 줄 오른쪽 끝에서부터: [다음 ▶] [◀ 이전] 페이지 글자
    void AccessoryFinderView::PlaceFooter()
    {
        const Core::RectF& footer{ m_tableCard.m_footerBounds };                                             // 표 아래 줄
        const float buttonTop{ footer.m_top + (FOOTER_HEIGHT - PageLayout::CONTROL_HEIGHT) * HALF };          // 버튼 위 (세로 가운데)
        const float buttonBottom{ buttonTop + PageLayout::CONTROL_HEIGHT };                                  // 버튼 아래
        const float nextRight{ footer.m_right - PageLayout::CARD_PADDING };                                  // 다음 버튼 오른쪽
        const float previousRight{ nextRight - PAGE_BUTTON_WIDTH - PAGE_BUTTON_GAP };                        // 이전 버튼 오른쪽
        const float labelLeft{ footer.m_left + PageLayout::CARD_PADDING };                                   // 페이지 글자 왼쪽
        const float labelRight{ std::max(labelLeft, previousRight - PAGE_BUTTON_WIDTH - PAGE_LABEL_RIGHT_GAP) };   // 페이지 글자 오른쪽
        m_nextButton.SetBounds(Core::RectF{ nextRight - PAGE_BUTTON_WIDTH, buttonTop, nextRight, buttonBottom });   // 맨 오른쪽 [다음 ▶]
        m_previousButton.SetBounds(Core::RectF{ previousRight - PAGE_BUTTON_WIDTH, buttonTop, previousRight, buttonBottom });   // 그 왼쪽 [◀ 이전]
        m_pageLabel.SetBounds(Core::RectF{ labelLeft, buttonTop, labelRight, buttonBottom });   // 남은 왼쪽 자리에 페이지 글자
    }

    // 히어로: 지금 조건에 맞는 주문서 중 가장 싼 값 + 이름
    PageLayout::HeroCard AccessoryFinderView::BuildHero() const
    {
        if (m_stats.m_lowestPrice.has_value())   // 살 수 있는 주문서가 하나라도 있음
        {
            return PageLayout::HeroCard{ std::wstring{ HERO_LABEL }, std::format(PRICE_FORMAT, FormatAmount(*m_stats.m_lowestPrice)), m_stats.m_lowestName };   // 최저가 + 그 주문서 이름
        }
        const bool isSearched{ m_hasSearched && !m_stats.m_needsSearch };   // 고른 부위를 조회했는지
        return PageLayout::HeroCard{ std::wstring{ HERO_LABEL }, std::wstring{ isSearched ? HERO_NO_LISTING : HERO_EMPTY_VALUE },   // 매물 없음 또는 아직 조회 전
            std::wstring{ isSearched ? HERO_NO_LISTING_SUB : HERO_EMPTY_SUB }, Theme::MUTED_TEXT_COLOR };   // 검색 전 · 매물 없음
    }

    // KPI 3칸: 찾은 주문서 · 평균가 · 마지막 검색 (검색 전이면 "-")
    std::vector<PageLayout::KpiItem> AccessoryFinderView::BuildKpis() const
    {
        const std::wstring emptyText{ EMPTY_TEXT };                       // 값 없음
        const bool hasAverage{ m_stats.m_averagePrice.has_value() };      // 매물이 있는지
        const bool hasCount{ m_hasSearched && (m_totalCount > 0 || !m_stats.m_needsSearch) };   // 받지 않은 부위를 "0개"로 보이지 않게

        std::vector<PageLayout::KpiItem> items;                           // 결과
        items.push_back(PageLayout::KpiItem{ std::wstring{ KPI_COUNT_LABEL }, hasCount ? std::format(KPI_COUNT_FORMAT, FormatAmount(m_totalCount)) : emptyText,   // 조건에 맞는 주문서 수
            hasCount ? std::wstring{ KPI_COUNT_SUB } : std::wstring{} });   // 아래 설명 (찾은 수가 "-"면 비움)
        items.push_back(PageLayout::KpiItem{ std::wstring{ KPI_AVERAGE_LABEL }, hasAverage ? std::format(PRICE_FORMAT, FormatAmount(*m_stats.m_averagePrice)) : emptyText,   // 살 수 있는 주문서의 평균 최저가
            hasAverage ? std::format(KPI_AVERAGE_SUB_FORMAT, m_stats.m_listedCount) : std::wstring{} });   // 아래에 평균에 넣은 주문서 수
        items.push_back(PageLayout::KpiItem{ std::wstring{ KPI_TIME_LABEL }, m_searchedAtText.empty() ? emptyText : m_searchedAtText, std::wstring{} });   // 검색을 마친 시각
        return items;
    }

    // 표 머리글 아래 빈 상태 안내 (매물이 없을 때)
    void AccessoryFinderView::RenderEmptyState(Core::Renderer& renderer) const
    {
        if (m_rowCount > 0) return;   // 매물이 있으면 안내 없음
        if (m_hasSearched && !m_stats.m_needsSearch) PageLayout::DrawEmptyState(renderer, m_tableCard.m_emptyBounds, EMPTY_NONE_TITLE, EMPTY_NONE_HINT);   // 검색했지만 0건
        else PageLayout::DrawEmptyState(renderer, m_tableCard.m_emptyBounds, EMPTY_BEFORE_TITLE, EMPTY_BEFORE_HINT);   // 아직 검색 전
    }

    // 조회 중이 아니고 넘길 페이지가 있을 때만 이전 · 다음 버튼 사용
    void AccessoryFinderView::UpdatePageButtons() noexcept
    {
        m_previousButton.SetEnabled(!m_isBusy && m_hasPrevious);
        m_nextButton.SetEnabled(!m_isBusy && m_hasNext);
    }
}
