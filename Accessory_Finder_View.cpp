module LostArkMultiTool.Views.AccessoryFinderView;

import std;
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Core.Input;
import LostArkMultiTool.Core.NumberFormat;
import LostArkMultiTool.Core.Platform;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Core.TextEncoding;
import LostArkMultiTool.Models.AccessoryListing;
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

        // 예전 악세 검색의 최소 품질 (부품은 숨겨 두지만 GetMinQuality가 남아 있어 선택지도 둠)
        constexpr std::size_t QUALITY_COUNT{ 6 };
        constexpr std::array<int, QUALITY_COUNT> QUALITY_OPTIONS{ 0, 50, 70, 80, 90, 100 };
        constexpr int ANY_QUALITY{ 0 };
        constexpr std::wstring_view ANY_QUALITY_TEXT{ L"전체" };
        constexpr std::wstring_view QUALITY_ITEM_FORMAT{ L"{} 이상" };

        // 연마 효과 칸의 첫 항목 (선택 없음)
        constexpr std::wstring_view NO_OPTION_TEXT{ L"선택 안 함" };
        constexpr std::wstring_view ANY_VALUE_TEXT{ L"값 전체" };
        constexpr std::size_t NONE_ITEM_COUNT{ 1 };   // 목록 앞에 붙는 "선택 안 함" · "값 전체" 항목 수

        // ===== 결과 표 열 (주문서) =====
        constexpr std::size_t COL_NAME{ 0 };             // 주문서 (등급색 첫 글자 배지 + 이름)
        constexpr std::size_t COL_GRADE{ 1 };            // 분류 칩 ("목걸이 · 1등급")
        constexpr std::size_t COL_TRADE_COUNT{ 2 };      // 남은 거래 횟수
        constexpr std::size_t COL_MIN_PRICE{ 3 };        // 현재 최저가
        constexpr std::size_t COL_YESTERDAY_PRICE{ 4 };  // 전일 평균
        constexpr std::size_t COL_RECENT_PRICE{ 5 };     // 최근 거래가
        constexpr std::size_t COLUMN_COUNT{ 6 };         // 열 수
        constexpr std::array<std::wstring_view, COLUMN_COUNT> COLUMN_HEADERS{ L"주문서", L"분류", L"남은 거래", L"현재 최저가", L"전일 평균", L"최근가" };   // 머리글
        constexpr std::array<float, COLUMN_COUNT> COLUMN_WEIGHTS{ 2.2f, 1.2f, 1.0f, 1.0f, 1.0f, 1.0f };   // 열 너비 비율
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
        constexpr std::size_t SUPPORTER_ROLE_INDEX{ 1 };   // 서포터 선택지 번호
        constexpr std::wstring_view QUALITY_LABEL_TEXT{ L"품질" };
        constexpr std::wstring_view SEARCH_TEXT{ L"검색" };
        constexpr std::wstring_view SEARCHING_BUTTON_TEXT{ L"검색 중…" };   // 조회 중 버튼 글자
        constexpr std::wstring_view OPTION_LABEL_TEXT{ L"연마 효과" };
        constexpr std::wstring_view MAIN_STAT_LABEL_TEXT{ L"주스탯" };            // 주스탯 최소 수치 칸 이름
        constexpr std::wstring_view MAIN_STAT_PLACEHOLDER{ L"최소 수치" };        // 비어 있을 때 안내 글자
        constexpr std::size_t MAIN_STAT_MAX_LENGTH{ 6 };                          // 주스탯 입력 최대 자릿수 (악세 주스탯은 5자리)
        constexpr int DECIMAL_BASE{ 10 };                                         // 십진수 자릿수 올림
        constexpr int PREVIOUS_PAGE_STEP{ -1 };
        constexpr int NEXT_PAGE_STEP{ 1 };
        constexpr std::wstring_view PREVIOUS_TEXT{ L"◀ 이전" };
        constexpr std::wstring_view NEXT_TEXT{ L"다음 ▶" };
        constexpr std::wstring_view INITIAL_STATUS_TEXT{ L"부위를 고르고 [검색]을 눌러 주세요." };
        constexpr std::wstring_view PANEL_TITLE{ L"거래소 마력 주입 주문서 (고대 · 남은 거래 횟수별, 1등급이 가장 비쌈 · 인장 주문서는 거래소에 없음)" };   // 표 아래 설명
        constexpr std::wstring_view CARD_EYEBROW{ L"LIVE MARKET" };       // 결과 카드 영문 소제목
        constexpr std::wstring_view CARD_TITLE{ L"마력 주입 주문서 시세" };   // 결과 카드 제목
        constexpr std::wstring_view EMPTY_BEFORE_TITLE{ L"아직 검색하지 않았어요" };
        constexpr std::wstring_view EMPTY_BEFORE_HINT{ L"부위 · 등급을 고르고 [검색]을 눌러 주세요. (2부부터 경매장 악세 검색 대신 주문서 시세를 보여 줘요)" };
        constexpr std::wstring_view EMPTY_NONE_TITLE{ L"조건에 맞는 주문서가 없어요" };
        constexpr std::wstring_view EMPTY_NONE_HINT{ L"등급을 '전체 등급'으로 바꾸거나, 부위를 바꿨다면 [검색]을 다시 눌러 주세요." };

        // ===== 통계 카드 글자 =====
        constexpr std::wstring_view STAT_COUNT_LABEL{ L"검색 결과 수" };
        constexpr std::wstring_view STAT_COUNT_FORMAT{ L"{}개" };
        constexpr std::wstring_view STAT_COUNT_SUB{ L"조건 일치" };
        constexpr std::wstring_view STAT_LOWEST_LABEL{ L"최저가 (이 페이지)" };
        constexpr std::wstring_view STAT_AVERAGE_LABEL{ L"평균가 (이 페이지)" };
        constexpr std::wstring_view STAT_PRICE_SUB{ L"골드" };
        constexpr std::wstring_view STAT_TIME_LABEL{ L"마지막 검색 시각" };
        constexpr std::wstring_view ICON_COUNT{ L"▤" };
        constexpr std::wstring_view ICON_LOWEST{ L"↘" };
        constexpr std::wstring_view ICON_AVERAGE{ L"◎" };
        constexpr std::wstring_view ICON_TIME{ L"◷" };
        constexpr std::size_t BADGE_LENGTH{ 1 };   // 배지에 넣는 이름 앞 글자 수

        // ===== 배치 (DIP) =====
        constexpr float PAGE_PADDING{ 16.0f };
        constexpr float SECTION_GAP{ 16.0f };
        constexpr float GROUP_GAP{ 12.0f };
        constexpr float LABEL_GAP{ 4.0f };
        constexpr float SHORT_LABEL_WIDTH{ 30.0f };    // "부위" · "품질"
        constexpr float CATEGORY_BOX_WIDTH{ 90.0f };
        constexpr float SEARCH_BUTTON_WIDTH{ 90.0f };
        constexpr float PAGE_BUTTON_WIDTH{ 80.0f };
        constexpr float PAGE_LABEL_WIDTH{ 260.0f };
        constexpr float GRADE_BOX_WIDTH{ 100.0f };      // 등급 칸 너비
        constexpr float FILTER_CARD_HEIGHT{ PageLayout::CARD_PADDING * 2.0f + Theme::CONTROL_HEIGHT };   // 검색 조건 카드 (한 줄: 부위 · 등급 · 검색)
        constexpr float FOOTER_HEIGHT{ 44.0f };         // 표 아래 줄 (페이지 이동 버튼이 들어감)
        constexpr float EMPTY_STATE_TOP_OFFSET{ 48.0f };   // 빈 상태 안내가 표 머리글 아래에서 시작하는 위치
        constexpr float HALF{ 0.5f };
        constexpr float PAGE_LABEL_RIGHT_GAP{ 8.0f };   // 페이지 글자와 이전 버튼 사이

        constexpr Core::TextStyle BAR_TEXT_STYLE{ Theme::FONT_SIZE_NORMAL, Core::FontWeight::NORMAL, Core::TextAlign::LEADING };
        constexpr Core::TextStyle PAGE_TEXT_STYLE{ Theme::FONT_SIZE_NORMAL, Core::FontWeight::NORMAL, Core::TextAlign::CENTER };
        constexpr Core::TextStyle PANEL_TITLE_STYLE{ Theme::FONT_SIZE_NORMAL, Core::FontWeight::BOLD, Core::TextAlign::LEADING };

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

        // 앞에 "선택 안 함" 같은 항목을 붙인 목록
        [[nodiscard]] std::vector<std::wstring> WithNoneItem(std::wstring_view noneText, const std::vector<std::wstring>& items)
        {
            std::vector<std::wstring> result;
            result.reserve(items.size() + NONE_ITEM_COUNT);
            result.emplace_back(noneText);
            result.insert(result.end(), items.begin(), items.end());
            return result;
        }

        // 콤보 상자 번호 → 목록 번호 (첫 항목 "선택 안 함"이면 nullopt)
        [[nodiscard]] std::optional<std::size_t> ToListIndex(const std::optional<std::size_t>& comboIndex) noexcept
        {
            if (!comboIndex.has_value() || *comboIndex < NONE_ITEM_COUNT) return std::nullopt;
            return *comboIndex - NONE_ITEM_COUNT;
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
        , m_categoryLabel{ m_host.Emplace<UI::Label>(std::wstring{ CATEGORY_LABEL_TEXT }, BAR_TEXT_STYLE, Theme::TEXT_COLOR) }
        , m_categoryBox{ m_host.Emplace<UI::ComboBox>() }
        , m_gradeLabel{ m_host.Emplace<UI::Label>(std::wstring{ GRADE_LABEL_TEXT }, BAR_TEXT_STYLE, Theme::TEXT_COLOR) }   // 등급 이름
        , m_gradeBox{ m_host.Emplace<UI::ComboBox>() }   // 등급 선택 칸
        , m_qualityLabel{ m_host.Emplace<UI::Label>(std::wstring{ QUALITY_LABEL_TEXT }, BAR_TEXT_STYLE, Theme::TEXT_COLOR) }
        , m_qualityBox{ m_host.Emplace<UI::ComboBox>() }
        , m_mainStatLabel{ m_host.Emplace<UI::Label>(std::wstring{ MAIN_STAT_LABEL_TEXT }, BAR_TEXT_STYLE, Theme::TEXT_COLOR) }
        , m_mainStatBox{ m_host.Emplace<UI::TextBox>(platform, std::wstring{ MAIN_STAT_PLACEHOLDER }) }
        , m_searchButton{ m_host.Emplace<UI::Button>(std::wstring{ SEARCH_TEXT }, UI::ButtonStyle::BUTTON_PRIMARY, nullptr) }
        , m_statusLabel{ m_host.Emplace<UI::Label>(std::wstring{ INITIAL_STATUS_TEXT }, BAR_TEXT_STYLE, Theme::TEXT_COLOR) }
        , m_optionLabel{ m_host.Emplace<UI::Label>(std::wstring{ OPTION_LABEL_TEXT }, BAR_TEXT_STYLE, Theme::TEXT_COLOR) }
        , m_optionSlots{ MakeOptionSlots() }
        , m_listingGrid{ m_host.Emplace<UI::Grid>(platform, MakeColumns(), 0) }
        , m_previousButton{ m_host.Emplace<UI::Button>(std::wstring{ PREVIOUS_TEXT }, UI::ButtonStyle::BUTTON_SECONDARY, nullptr) }
        , m_pageLabel{ m_host.Emplace<UI::Label>(std::wstring{}, PAGE_TEXT_STYLE, Theme::TEXT_COLOR) }
        , m_nextButton{ m_host.Emplace<UI::Button>(std::wstring{ NEXT_TEXT }, UI::ButtonStyle::BUTTON_SECONDARY, nullptr) }
    {
        // 고정 선택지 (첫 항목이 기본: 부위 전체 · 등급 전체)
        m_categoryBox.SetItems(ToItems(SCROLL_PART_ITEMS));   // 전체 · 목걸이 · 귀걸이 · 반지
        m_categoryBox.SetSelectedIndex(ALL_ITEM_INDEX);        // 기본 전체
        m_categoryBox.SetOnSelectionChanged([this]             // 부위를 바꾸면 매니저가 목록을 다시 거름
        {
            if (const auto onCategoryChanged{ m_onCategoryChanged }) onCategoryChanged();
        });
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
        SetOptionNames({});   // 옵션을 불러오기 전에는 "선택 안 함"만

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
            slot.m_optionBox = &m_host.Emplace<UI::ComboBox>();
            slot.m_valueBox = &m_host.Emplace<UI::ComboBox>();

            // 옵션을 바꾸면 매니저가 그 옵션의 값 목록으로 값 칸을 다시 채움
            slot.m_optionBox->SetOnSelectionChanged([this, slotIndex]
            {
                if (const auto onOptionChanged{ m_onOptionChanged }) onOptionChanged(slotIndex);
            });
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

    void AccessoryFinderView::SetOnOptionChanged(std::function<void(std::size_t slotIndex)> onOptionChanged)
    {
        m_onOptionChanged = std::move(onOptionChanged);
    }

    void AccessoryFinderView::SetOnCategoryChanged(std::function<void()> onCategoryChanged)
    {
        m_onCategoryChanged = std::move(onCategoryChanged);
    }

    // 역할 칸이 서포터인지
    bool AccessoryFinderView::IsSupporter() const noexcept
    {
        return m_roleBox.GetSelectedIndex().value_or(0) == SUPPORTER_ROLE_INDEX;   // 서포터 선택지이면 참
    }

    // 고른 부위의 거래소 주문서 카테고리 코드 (전체 = 250000)
    int AccessoryFinderView::GetCategoryCode() const noexcept
    {
        return Services::EnchantScrollSearchService::GetCategoryCode(GetScrollPart());   // 부위 → 코드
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

    std::optional<int> AccessoryFinderView::GetMinQuality() const noexcept
    {
        const std::size_t index{ m_qualityBox.GetSelectedIndex().value_or(0) };
        const int quality{ QUALITY_OPTIONS[index < QUALITY_COUNT ? index : 0] };
        if (quality == ANY_QUALITY) return std::nullopt;
        return quality;
    }

    std::optional<int> AccessoryFinderView::GetMinMainStat() const
    {
        const std::wstring& text{ m_mainStatBox.GetText() };                                 // 입력한 글자 (숫자만 받음)
        int value{};                                                                         // 읽은 수치
        const wchar_t* const first{ text.data() };                                           // 글자 시작
        const wchar_t* const last{ first + text.size() };                                    // 글자 끝
        for (const wchar_t* cursor{ first }; cursor != last; ++cursor)                       // 자릿수가 작아서(최대 6) 넘침 없음
        {
            if (*cursor < L'0' || *cursor > L'9') return std::nullopt;                       // 숫자가 아니면 조건 없음
            value = value * DECIMAL_BASE + static_cast<int>(*cursor - L'0');                // 다음 자리
        }
        if (value <= 0) return std::nullopt;                                                 // 비었거나 0이면 조건 없음
        return value;
    }

    void AccessoryFinderView::SetOptionNames(const std::vector<std::wstring>& optionNames)
    {
        const std::vector<std::wstring> items{ WithNoneItem(NO_OPTION_TEXT, optionNames) };
        for (std::size_t slotIndex{}; slotIndex < m_optionSlots.size(); ++slotIndex)
        {
            m_optionSlots[slotIndex].m_optionBox->SetItems(items);
            m_optionSlots[slotIndex].m_optionBox->SetSelectedIndex(0);
            SetOptionValues(slotIndex, {});
        }
    }

    void AccessoryFinderView::SetOptionValues(std::size_t slotIndex, const std::vector<std::wstring>& valueTexts,
        const std::vector<std::optional<Core::Color>>& valueColors)
    {
        if (slotIndex >= m_optionSlots.size()) return;

        UI::ComboBox& valueBox{ *m_optionSlots[slotIndex].m_valueBox };
        valueBox.SetItems(WithNoneItem(ANY_VALUE_TEXT, valueTexts));

        // 첫 항목("값 전체")은 기본색 → 나머지는 받은 색 (상 노랑 · 중 보라 · 하 파랑)
        std::vector<std::optional<Core::Color>> itemColors;
        itemColors.reserve(valueColors.size() + 1);
        itemColors.emplace_back(std::nullopt);
        itemColors.insert(itemColors.end(), valueColors.begin(), valueColors.end());
        valueBox.SetItemColors(std::move(itemColors));
        valueBox.SetSelectedIndex(0);
    }

    std::optional<std::size_t> AccessoryFinderView::GetSelectedOption(std::size_t slotIndex) const noexcept
    {
        if (slotIndex >= m_optionSlots.size()) return std::nullopt;
        return ToListIndex(m_optionSlots[slotIndex].m_optionBox->GetSelectedIndex());
    }

    std::optional<std::size_t> AccessoryFinderView::GetSelectedValue(std::size_t slotIndex) const noexcept
    {
        if (slotIndex >= m_optionSlots.size()) return std::nullopt;
        return ToListIndex(m_optionSlots[slotIndex].m_valueBox->GetSelectedIndex());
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
        m_statusLabel.SetText(std::move(text));
    }

    void AccessoryFinderView::SetPageInfo(std::wstring text, bool hasPrevious, bool hasNext)
    {
        m_pageLabel.SetText(std::move(text));
        m_hasPrevious = hasPrevious;
        m_hasNext = hasNext;
        UpdatePageButtons();
    }

    // 예전 경매장 매물 표 (2부부터 경매장 API가 없어서 부르지 않음, 표 열이 주문서용이라 표만 비움)
    void AccessoryFinderView::ShowListings([[maybe_unused]] const std::vector<Models::AccessoryListing>& listings, [[maybe_unused]] int categoryCode,
        int totalCount, std::wstring searchedAtText)
    {
        m_hasSearched = true;                            // 결과를 받은 것으로 표시
        m_totalCount = totalCount;                       // 전체 수
        m_searchedAtText = std::move(searchedAtText);    // 검색 시각
        m_lowestPrice.reset();                           // 최저가 없음
        m_averagePrice.reset();                          // 평균가 없음
        m_listingGrid.SetRowCount(0);                    // 표 비움
    }

    // 주문서 표 다시 채우기 (행 수가 바뀌면 표가 맞춰 줄고 늘어남) + 통계 카드 값 계산
    void AccessoryFinderView::ShowScrolls(const Models::EnchantScrollPage& page, std::wstring searchedAtText)
    {
        const UI::GridCellStyle normalStyle{ Theme::CELL_BACK_COLOR, Theme::TEXT_COLOR };        // 기본 칸
        const UI::GridCellStyle mutedStyle{ Theme::CELL_BACK_COLOR, Theme::MUTED_TEXT_COLOR };   // 흐린 칸

        m_hasSearched = true;                            // 결과를 받음
        m_totalCount = page.m_totalCount;                // 조건에 맞는 전체 줄 수
        m_searchedAtText = std::move(searchedAtText);    // 검색 시각
        std::int64_t priceSum{};                         // 현재 최저가 합
        std::int64_t priceCount{};                       // 현재 최저가가 있는 줄 수
        m_lowestPrice.reset();                           // 최저가 초기화
        m_averagePrice.reset();                          // 평균가 초기화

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

            // 통계: 현재 최저가가 있는 줄만
            if (hasMinPrice)
            {
                const std::int64_t price{ std::llround(item.m_currentMinPrice) };   // 골드 정수
                priceSum += price;                                                  // 합
                ++priceCount;                                                       // 개수
                m_lowestPrice = m_lowestPrice.has_value() ? std::min(*m_lowestPrice, price) : price;   // 최저
            }
        }
        if (priceCount > 0) m_averagePrice = priceSum / priceCount;   // 평균 (정수 골드)
    }

    void AccessoryFinderView::Render(Core::Renderer& renderer, const Core::RectF& contentArea)
    {
        Layout(contentArea);
        RenderCards(renderer);
        m_host.Render(renderer);
        RenderEmptyState(renderer);   // 부품 위에 빈 상태 안내
    }

    // 통계 카드 4장 + 검색 조건 카드 + 결과 카드 (머리말 · 표 · 아래 줄)
    void AccessoryFinderView::Layout(const Core::RectF& contentArea)
    {
        if (m_hasLayout && m_layoutArea == contentArea) return;
        m_layoutArea = contentArea;
        m_hasLayout = true;

        // 가운데 정렬 열 (바깥 여백 안쪽)
        Core::RectF area{ PageLayout::GetPageColumn(Core::RectF{ contentArea.m_left + PAGE_PADDING, contentArea.m_top + PAGE_PADDING,
            contentArea.m_right - PAGE_PADDING, contentArea.m_bottom - PAGE_PADDING }) };

        // 위쪽: 통계 카드 4장
        const Core::RectF statRow{ PageLayout::TakeTop(area, PageLayout::STAT_CARD_HEIGHT) };
        const std::vector<Core::RectF> statColumns{ PageLayout::SplitColumns(statRow, STAT_CARD_COUNT, PageLayout::CARD_GAP) };
        for (std::size_t index{}; index < STAT_CARD_COUNT; ++index) m_statBounds[index] = statColumns[index];

        // 검색 조건 카드
        m_filterBounds = PageLayout::TakeTop(area, FILTER_CARD_HEIGHT);
        m_resultBounds = area;   // 나머지는 모두 결과 카드

        // 한 줄에 왼쪽부터 차례로 놓기
        const float left{ m_filterBounds.m_left + PageLayout::CARD_PADDING };
        const float right{ m_filterBounds.m_right - PageLayout::CARD_PADDING };
        float x{ left };
        const float rowTop{ m_filterBounds.m_top + PageLayout::CARD_PADDING };   // 조건 줄 위쪽
        const auto place{ [&x, &rowTop](UI::Control& control, float width, float gapAfter)
        {
            control.SetBounds(Core::RectF{ x, rowTop, x + width, rowTop + Theme::CONTROL_HEIGHT });
            x += width + gapAfter;
        } };

        // 한 줄: 부위 [전체] 등급 [전체 등급] [검색] 상태 (예전 역할 · 품질 · 주스탯 · 연마 효과 부품은 숨겨서 배치하지 않음)
        place(m_categoryLabel, SHORT_LABEL_WIDTH, LABEL_GAP);   // 부위
        place(m_categoryBox, CATEGORY_BOX_WIDTH, GROUP_GAP);    // [전체]
        place(m_gradeLabel, SHORT_LABEL_WIDTH, LABEL_GAP);      // 등급
        place(m_gradeBox, GRADE_BOX_WIDTH, SECTION_GAP);        // [전체 등급]
        place(m_searchButton, SEARCH_BUTTON_WIDTH, SECTION_GAP);   // [검색]
        m_statusLabel.SetBounds(Core::RectF{ x, rowTop, std::max(x, right), rowTop + Theme::CONTROL_HEIGHT });   // 상태 글자

        // 결과 카드: 머리말 아래 표, 맨 아래 줄에 페이지 이동
        const float bodyTop{ m_resultBounds.m_top + PageLayout::CARD_HEADER_HEIGHT };
        const float footerTop{ std::max(bodyTop, m_resultBounds.m_bottom - FOOTER_HEIGHT) };
        m_footerBounds = Core::RectF{ m_resultBounds.m_left, footerTop, m_resultBounds.m_right, m_resultBounds.m_bottom };
        m_gridBounds = Core::RectF{ m_resultBounds.m_left, bodyTop, m_resultBounds.m_right, footerTop };
        m_listingGrid.SetBounds(m_gridBounds);

        // 아래 줄 오른쪽 끝에서부터: [다음 ▶] [◀ 이전] 페이지 글자
        const float buttonTop{ footerTop + (FOOTER_HEIGHT - Theme::CONTROL_HEIGHT) * HALF };
        float buttonRight{ m_footerBounds.m_right - PageLayout::CARD_PADDING };
        m_nextButton.SetBounds(Core::RectF{ buttonRight - PAGE_BUTTON_WIDTH, buttonTop, buttonRight, buttonTop + Theme::CONTROL_HEIGHT });
        buttonRight -= PAGE_BUTTON_WIDTH + LABEL_GAP;
        m_previousButton.SetBounds(Core::RectF{ buttonRight - PAGE_BUTTON_WIDTH, buttonTop, buttonRight, buttonTop + Theme::CONTROL_HEIGHT });
        buttonRight -= PAGE_BUTTON_WIDTH + PAGE_LABEL_RIGHT_GAP;
        m_pageLabel.SetBounds(Core::RectF{ buttonRight - PAGE_LABEL_WIDTH, buttonTop, buttonRight, buttonTop + Theme::CONTROL_HEIGHT });
    }

    // 카드 바탕 · 머리말 · 통계 값 · 표 아래 설명 (부품은 m_host가 그림)
    void AccessoryFinderView::RenderCards(Core::Renderer& renderer) const
    {
        // 통계 카드 (실제 검색 결과 값만, 검색 전이면 "-")
        const std::wstring noValue{ EMPTY_TEXT };
        const std::array<PageLayout::StatCard, STAT_CARD_COUNT> cards{
            PageLayout::StatCard{ std::wstring{ ICON_COUNT }, Theme::ACCENT_COLOR, std::wstring{ STAT_COUNT_LABEL },
                m_hasSearched ? std::format(STAT_COUNT_FORMAT, Core::NumberFormat::FormatNumber(static_cast<double>(m_totalCount), AMOUNT_DECIMALS)) : noValue,
                m_hasSearched ? std::wstring{ STAT_COUNT_SUB } : std::wstring{}, Theme::MUTED_TEXT_COLOR },
            PageLayout::StatCard{ std::wstring{ ICON_LOWEST }, Theme::SPARKLINE_UP_COLOR, std::wstring{ STAT_LOWEST_LABEL },
                m_lowestPrice.has_value() ? FormatAmount(*m_lowestPrice) : noValue,
                m_lowestPrice.has_value() ? std::wstring{ STAT_PRICE_SUB } : std::wstring{}, Theme::HIGHLIGHT_TEXT_COLOR },
            PageLayout::StatCard{ std::wstring{ ICON_AVERAGE }, Theme::HIGHLIGHT_TEXT_COLOR, std::wstring{ STAT_AVERAGE_LABEL },
                m_averagePrice.has_value() ? FormatAmount(*m_averagePrice) : noValue,
                m_averagePrice.has_value() ? std::wstring{ STAT_PRICE_SUB } : std::wstring{}, Theme::HIGHLIGHT_TEXT_COLOR },
            PageLayout::StatCard{ std::wstring{ ICON_TIME }, Theme::TOTAL_TEXT_COLOR, std::wstring{ STAT_TIME_LABEL },
                m_searchedAtText.empty() ? noValue : m_searchedAtText, std::wstring{}, Theme::MUTED_TEXT_COLOR } };
        for (std::size_t index{}; index < STAT_CARD_COUNT; ++index) PageLayout::DrawStatCard(renderer, m_statBounds[index], cards[index]);

        PageLayout::DrawCard(renderer, m_filterBounds);   // 검색 조건 카드
        PageLayout::DrawCardWithHeader(renderer, m_resultBounds, CARD_EYEBROW, CARD_TITLE, {}, true);   // 결과 카드 (LIVE)
        renderer.DrawLine(m_footerBounds.m_left, m_footerBounds.m_top, m_footerBounds.m_right, m_footerBounds.m_top,
            Theme::CARD_BORDER_COLOR, Theme::BORDER_WIDTH);   // 표와 아래 줄 사이 선
        PageLayout::DrawTableFooter(renderer, m_footerBounds, PANEL_TITLE, {});   // 아래 줄 왼쪽 설명 (오른쪽은 페이지 이동 버튼)
    }

    // 표 위에 덧그리는 빈 상태 안내 (매물이 없을 때)
    void AccessoryFinderView::RenderEmptyState(Core::Renderer& renderer) const
    {
        if (m_listingGrid.GetRowCount() > 0) return;   // 매물이 있으면 안내 없음
        const Core::RectF emptyRect{ m_gridBounds.m_left, m_gridBounds.m_top + EMPTY_STATE_TOP_OFFSET, m_gridBounds.m_right, m_gridBounds.m_bottom };
        if (m_hasSearched) PageLayout::DrawEmptyState(renderer, emptyRect, EMPTY_NONE_TITLE, EMPTY_NONE_HINT);   // 검색했지만 0건
        else PageLayout::DrawEmptyState(renderer, emptyRect, EMPTY_BEFORE_TITLE, EMPTY_BEFORE_HINT);   // 아직 검색 전
    }

    // 조회 중이 아니고 넘길 페이지가 있을 때만 이전 · 다음 버튼 사용
    void AccessoryFinderView::UpdatePageButtons() noexcept
    {
        m_previousButton.SetEnabled(!m_isBusy && m_hasPrevious);
        m_nextButton.SetEnabled(!m_isBusy && m_hasNext);
    }
}
