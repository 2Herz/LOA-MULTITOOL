module LostArkMultiTool.Views.InfusionCalculatorView;  // 마력 주입 계산기 화면 모듈 구현 파일

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.Input;     // 입력 모듈 가져오기
import LostArkMultiTool.Core.Platform;  // 플랫폼 모듈 가져오기
import LostArkMultiTool.Core.Renderer;  // 렌더러 모듈 가져오기
import LostArkMultiTool.Views.PageLayout;   // 카드 · 머리말 · 통계 카드 · 표 아래 줄 (공통 화면 틀)
import LostArkMultiTool.Views.Theme;        // 색 · 글꼴 크기
import LostArkMultiTool.Views.UI.Button;       // 버튼 부품
import LostArkMultiTool.Views.UI.CheckBox;     // 체크 상자 부품
import LostArkMultiTool.Views.UI.ComboBox;     // 목록 고르기 부품
import LostArkMultiTool.Views.UI.Control;      // 부품 기반 (배치)
import LostArkMultiTool.Views.UI.ControlHost;  // 부품 호스트
import LostArkMultiTool.Views.UI.Grid;         // 표 부품
import LostArkMultiTool.Views.UI.Label;        // 글자 부품
import LostArkMultiTool.Views.UI.TextBox;      // 입력 칸 부품

namespace LostArkMultiTool::Views  // 화면 네임스페이스 시작
{
    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        // ===== 목록 항목 =====
        constexpr std::array<std::wstring_view, 2> GROUP_ITEMS{ L"보구 (성물 · 인장)", L"장신구 (목걸이 · 귀걸이 · 반지 · 팔찌)" };   // 부위 종류 (0 = 보구, 1 = 장신구)
        constexpr std::array<std::wstring_view, 5> GRADE_ITEMS{ L"최상급", L"상급 이상", L"중급 이상", L"하급 이상", L"최하급 이상 (모든 등급)" };   // 최소 등급 (0 = 최상급)
        constexpr std::array<std::wstring_view, 3> LINE_ITEMS{ L"1줄 이상", L"2줄 이상", L"3줄 전부" };   // 줄 수 (0 = 1줄 이상)

        // ===== 글자 =====
        constexpr std::wstring_view GROUP_LABEL_TEXT{ L"부위" };               // 부위 종류 이름표
        constexpr std::wstring_view PART_LABEL_TEXT{ L"부위 수" };             // 부위 수 이름표
        constexpr std::wstring_view CURRENT_LABEL_TEXT{ L"현재 위상" };        // 현재 위상 이름표
        constexpr std::wstring_view EXP_LABEL_TEXT{ L"경험치" };               // 현재 경험치 이름표
        constexpr std::wstring_view TARGET_LABEL_TEXT{ L"목표 위상" };         // 목표 위상 이름표
        constexpr std::wstring_view SUPPORTER_TEXT{ L"서포터 (지원 옵션)" };   // 서포터 체크
        constexpr std::wstring_view KIND_LABEL_TEXT{ L"노릴 옵션" };           // 옵션 종류 이름표
        constexpr std::wstring_view GRADE_LABEL_TEXT{ L"최소 등급" };          // 최소 등급 이름표
        constexpr std::wstring_view LINE_LABEL_TEXT{ L"줄 수" };               // 줄 수 이름표
        constexpr std::wstring_view TRANSMUTE_TEXT{ L"변성 사용 (최대 3회)" }; // 변성 체크
        constexpr std::wstring_view OWNED_LABEL_TEXT{ L"보유 제어기 보구" };   // 보유 보구 제어기 이름표
        constexpr std::wstring_view OWNED_ACCESSORY_LABEL_TEXT{ L"장신구" };   // 보유 장신구 제어기 이름표
        constexpr std::wstring_view NAME_LABEL_TEXT{ L"캐릭터" };              // 캐릭터 이름표
        constexpr std::wstring_view NAME_PLACEHOLDER{ L"캐릭터 이름" };        // 이름 칸 안내 글자
        constexpr std::wstring_view LOOKUP_TEXT{ L"조회" };                    // 조회 버튼
        constexpr std::wstring_view LOOKUP_BUSY_TEXT{ L"조회 중..." };         // 조회 중 버튼
        constexpr std::wstring_view CHARACTER_MODE_TEXT{ L"조회한 캐릭터 부위로 계산" };   // 캐릭터 기준 체크
        constexpr std::wstring_view LOOKUP_INITIAL_TEXT{ L"조회하면 성물 · 인장 · 장신구 6부위의 위상 · 지금 3줄을 불러와요. 조회 전에는 아래 수동 입력으로 계산해요." };   // 처음 상태 글자
        constexpr std::wstring_view PART_EYEBROW{ L"CHARACTER PARTS" };        // 부위 카드 영문 소제목
        constexpr std::wstring_view PART_TITLE{ L"부위별 목표" };              // 부위 카드 기본 제목
        constexpr std::wstring_view SELECT_EMPTY_TEXT{};                       // 합계 행 선택 칸
        constexpr std::wstring_view REFRESH_TEXT{ L"시세 갱신" };              // 시세 갱신 버튼
        constexpr std::wstring_view REFRESH_BUSY_TEXT{ L"갱신 중..." };        // 시세 갱신 중 버튼
        constexpr std::wstring_view PART_PLACEHOLDER{ L"6" };                  // 부위 수 칸 안내 글자
        constexpr std::wstring_view PHASE_PLACEHOLDER{ L"1" };                 // 위상 칸 안내 글자
        constexpr std::wstring_view EXP_PLACEHOLDER{ L"0" };                   // 경험치 칸 안내 글자
        constexpr std::wstring_view TARGET_PLACEHOLDER{ L"11" };               // 목표 위상 칸 안내 글자
        constexpr std::wstring_view OWNED_PLACEHOLDER{ L"0" };                 // 보유 제어기 칸 안내 글자

        constexpr std::wstring_view SETUP_EYEBROW{ L"INFUSION SETUP" };        // 입력 카드 영문 소제목
        constexpr std::wstring_view SETUP_TITLE{ L"목표 입력" };                // 입력 카드 제목
        constexpr std::wstring_view PHASE_EYEBROW{ L"PHASE" };                 // 위상 카드 영문 소제목
        constexpr std::wstring_view PHASE_TITLE{ L"위상 구간" };                // 위상 카드 제목
        constexpr std::wstring_view COST_EYEBROW{ L"COST" };                   // 비용 카드 영문 소제목
        constexpr std::wstring_view COST_TITLE{ L"비용 · 기간" };               // 비용 카드 제목
        constexpr std::wstring_view VALUE_EYEBROW{ L"VALUE" };                 // 수치 카드 영문 소제목
        constexpr std::wstring_view VALUE_TITLE{ L"달성 시 수치" };             // 수치 카드 기본 제목

        // ===== 통계 카드 =====
        constexpr std::array<std::wstring_view, INFUSION_STAT_COUNT> STAT_ICONS{ L"▲", L"◎", L"◷", L"◆", L"◈" };   // 아이콘 (위상 · 확률 · 주입 · 골드 · 제어기)
        constexpr std::array<std::wstring_view, INFUSION_STAT_COUNT> STAT_LABELS{
            L"목표 위상까지 (부위당)", L"옵션 성공 확률 (주입 1회)", L"옵션 평균 주입 (부위당)", L"총 골드", L"마력 제어기" };   // 기본 이름 (골드 · 제어기는 매니저가 부위 수를 붙여 바꿈)
        constexpr std::wstring_view NO_VALUE_TEXT{ L"-" };   // 값 없음

        // ===== 표 =====
        constexpr std::array<std::wstring_view, 7> PHASE_HEADERS{ L"구간", L"필요 경험치", L"주입 경험치", L"즉시 상승", L"평균", L"천장", L"누적 평균" };   // 위상 표 머리글
        // 열 너비는 그 열에 나올 수 있는 가장 긴 글자를 맑은 고딕 12로 재고 칸 여백(좌우 8)을 더한 값 (DIP, 카드가 더 넓으면 같은 비율로 늘어남)
        constexpr std::array<float, 7> PHASE_WEIGHTS{ 64.0f, 133.0f, 80.0f, 68.0f, 70.0f, 60.0f, 72.0f };   // 위상 표 열 너비
        constexpr std::array<std::wstring_view, 3> COST_HEADERS{ L"항목", L"부위당", L"합계" };     // 비용 표 처음 머리글 (매니저가 값 열 머리글을 넘겨 다시 만듦)
        constexpr std::array<float, 3> COST_WEIGHTS{ 145.0f, 126.0f, 126.0f };                      // 비용 표 처음 열 너비 (수동과 같음)
        constexpr float COST_NAME_WEIGHT{ 145.0f };           // 비용 표 항목 열 ("마력 제어기 (거래 불가)")
        constexpr float COST_VALUE_WEIGHT{ 126.0f };          // 비용 표 값 열: 수동 2열 ("평균 501.0번째 주입")
        constexpr float COST_GROUP_VALUE_WEIGHT{ 98.0f };     // 비용 표 값 열: 캐릭터 3열 ("129,136,693 G")
        constexpr std::size_t COST_MANUAL_VALUE_COUNT{ 2 };   // 수동 값 열 수 (부위당 · 합계)
        constexpr std::size_t COST_GROUP_VALUE_COUNT{ 3 };    // 캐릭터 값 열 수 (보구 · 장신구 · 합계)
        constexpr std::array<std::wstring_view, 9> PART_HEADERS{ L"선택", L"부위", L"위상", L"지금 마력 주입", L"목표", L"평균 주입", L"골드", L"마력핵", L"제어기" };   // 부위 표 머리글
        constexpr std::array<float, 9> PART_WEIGHTS{ 54.0f, 104.0f, 64.0f, 280.0f, 62.0f, 82.0f, 90.0f, 83.0f, 73.0f };   // 부위 표 열 너비 (지금 마력 주입 = 서포터 옵션 3줄 기준)
        constexpr std::size_t PART_SELECT_COLUMN{ 0 };   // 부위 표 선택 열
        constexpr std::size_t PART_NAME_COLUMN{ 1 };     // 부위 표 이름 열 (왼쪽 정렬)
        constexpr std::size_t PART_LINES_COLUMN{ 3 };    // 부위 표 지금 3줄 열
        constexpr std::size_t PART_GOAL_COLUMN{ 4 };     // 부위 표 목표 열
        constexpr std::size_t PART_GOLD_COLUMN{ 6 };     // 부위 표 골드 열
        constexpr std::array<std::wstring_view, 4> VALUE_HEADERS{ L"옵션", L"최소 등급", L"최상급", L"줄 합" };   // 수치 표 기본 머리글 (줄 합 열은 줄 수가 붙음)
        constexpr std::array<float, 4> VALUE_WEIGHTS{ 173.0f, 76.0f, 76.0f, 76.0f };                // 수치 표 열 너비 ("위상 기본 효과 (기본 공격력)")
        constexpr std::size_t VALUE_LINES_COLUMN{ 3 };   // 수치 표 줄 합 열 번호
        constexpr std::size_t PHASE_STEP_COLUMN{ 0 };    // 위상 표 구간 열 (왼쪽 정렬)
        constexpr std::size_t PHASE_MEAN_COLUMN{ 4 };    // 위상 표 평균 열 (강조)
        constexpr std::size_t PHASE_CUMULATIVE_COLUMN{ 6 };   // 위상 표 누적 열 (강조)

        // ===== 입력 칸 길이 =====
        constexpr std::size_t PART_MAX_LENGTH{ 2 };     // 부위 수 (1 ~ 99)
        constexpr std::size_t PHASE_MAX_LENGTH{ 2 };    // 위상 (1 ~ 11)
        constexpr std::size_t EXP_MAX_LENGTH{ 5 };      // 경험치 (0 ~ 18,999)
        constexpr std::size_t OWNED_MAX_LENGTH{ 6 };    // 보유 제어기 (0 ~ 999,999)

        // ===== 배치 (DIP) =====
        constexpr float PAGE_PADDING{ 16.0f };          // 화면 가장자리 여백
        constexpr float GROUP_GAP{ 12.0f };             // 줄 · 묶음 사이 간격
        constexpr float LABEL_GAP{ 6.0f };              // 이름표와 칸 사이 간격
        constexpr float SECTION_GAP{ 18.0f };           // 한 줄 안 묶음 사이 간격
        constexpr float GROUP_LABEL_WIDTH{ 34.0f };     // "부위"
        constexpr float GROUP_BOX_WIDTH{ 270.0f };      // 부위 종류 목록
        constexpr float PART_LABEL_WIDTH{ 50.0f };      // "부위 수"
        constexpr float PART_BOX_WIDTH{ 48.0f };        // 부위 수 칸
        constexpr float PHASE_LABEL_WIDTH{ 62.0f };     // "현재 위상" · "목표 위상"
        constexpr float PHASE_BOX_WIDTH{ 48.0f };       // 위상 칸
        constexpr float EXP_LABEL_WIDTH{ 44.0f };       // "경험치"
        constexpr float EXP_BOX_WIDTH{ 76.0f };         // 경험치 칸
        constexpr float SUPPORTER_WIDTH{ 170.0f };      // 서포터 체크
        constexpr float KIND_LABEL_WIDTH{ 62.0f };      // "노릴 옵션"
        constexpr float KIND_BOX_WIDTH{ 132.0f };       // 옵션 종류 체크 하나
        constexpr float GRADE_LABEL_WIDTH{ 62.0f };     // "최소 등급"
        constexpr float GRADE_BOX_WIDTH{ 190.0f };      // 최소 등급 목록
        constexpr float LINE_LABEL_WIDTH{ 36.0f };      // "줄 수"
        constexpr float LINE_BOX_WIDTH{ 110.0f };       // 줄 수 목록
        constexpr float TRANSMUTE_WIDTH{ 170.0f };      // 변성 체크
        constexpr float OWNED_LABEL_WIDTH{ 100.0f };    // "보유 제어기 보구"
        constexpr float OWNED_BOX_WIDTH{ 70.0f };       // 보유 제어기 칸
        constexpr float REFRESH_BUTTON_WIDTH{ 100.0f }; // 시세 갱신 버튼 ("갱신 중..." 포함)
        constexpr float HEADER_RIGHT_LEFT_OFFSET{ 190.0f };   // 카드 머리말 오른쪽 글자가 시작할 수 있는 가장 왼쪽 (제목 오른쪽)
        constexpr float NOTICE_HEIGHT{ 24.0f };         // 안내 · 경고 한 줄 높이
        constexpr float LOOKUP_STATUS_MIN_WIDTH{ 540.0f };   // 조회 상태 글자에 필요한 너비 (모자라면 아래 줄로)
        constexpr float PRICE_MIN_WIDTH{ 290.0f };      // 시세 글자에 필요한 너비 (모자라면 [시세 갱신]과 함께 아래 줄로)
        constexpr float STAT_CARD_MIN_WIDTH{ 262.0f };  // 통계 카드 한 장에 필요한 너비 (큰 값 + 작은 글자)
        constexpr std::size_t STAT_WRAP_COLUMNS{ 3 };   // 창이 좁을 때 한 줄에 놓는 통계 카드 수
        constexpr float GRID_BORDER_ALLOWANCE{ 2.0f };  // 표 테두리 몫 (마지막 행까지 다 보이게)
        constexpr float SCROLL_PER_NOTCH{ 96.0f };      // 휠 한 칸에 움직이는 높이 (표 3행)
        constexpr float SCROLL_THUMB_WIDTH{ 4.0f };     // 화면 스크롤 막대 너비
        constexpr float SCROLL_THUMB_MARGIN{ 4.0f };    // 화면 스크롤 막대 여백
        constexpr float SCROLL_THUMB_MIN_HEIGHT{ 32.0f };   // 화면 스크롤 막대 최소 높이
        constexpr float HALF{ 0.5f };                   // 절반
        constexpr float NAME_LABEL_WIDTH{ 44.0f };      // "캐릭터"
        constexpr float NAME_BOX_WIDTH{ 170.0f };       // 캐릭터 이름 칸
        constexpr float LOOKUP_BUTTON_WIDTH{ 84.0f };   // 조회 버튼 ("조회 중..." 포함)
        constexpr float CHARACTER_MODE_WIDTH{ 210.0f }; // 캐릭터 기준 체크
        constexpr float OWNED_ACCESSORY_LABEL_WIDTH{ 40.0f };   // "장신구"
        constexpr std::size_t NAME_MAX_LENGTH{ 20 };    // 캐릭터 이름 최대 글자 수 (전투력 시뮬레이터와 같음)
        constexpr float TABLE_ROW_HEIGHT{ 32.0f };      // 결과 표 행 높이 (행이 많아 재련 시뮬레이터 슬롯 표처럼 조금 낮게)

        constexpr Core::TextStyle FIELD_LABEL_STYLE{ Theme::FONT_SIZE_NORMAL, Core::FontWeight::BOLD, Core::TextAlign::LEADING };     // 입력 이름표
        constexpr Core::TextStyle PRICE_TEXT_STYLE{ Theme::FONT_SIZE_NORMAL, Core::FontWeight::NORMAL, Core::TextAlign::LEADING };    // 시세 줄
        constexpr Core::TextStyle HEADER_RIGHT_STYLE{ Theme::FONT_SIZE_NORMAL, Core::FontWeight::BOLD, Core::TextAlign::TRAILING };   // 카드 머리말 오른쪽 요약
        constexpr Core::TextStyle NOTICE_TEXT_STYLE{ Theme::FONT_SIZE_NORMAL, Core::FontWeight::BOLD, Core::TextAlign::LEADING };     // 안내 · 경고 한 줄

        // 숫자 칸: 0 ~ 9만
        [[nodiscard]] bool IsDigitCharacter(wchar_t character) noexcept
        {
            return character >= L'0' && character <= L'9';   // 숫자만 받음
        }

        // 머리글 · 비율 → 열 목록 (leadingColumn만 왼쪽 정렬, 나머지는 가운데)
        template <std::size_t Count>
        [[nodiscard]] std::vector<UI::GridColumn> MakeColumns(const std::array<std::wstring_view, Count>& headers, const std::array<float, Count>& weights, std::size_t leadingColumn)
        {
            std::vector<UI::GridColumn> columns;   // 열 목록
            columns.reserve(Count);                // 열 수만큼 미리 확보
            for (std::size_t column{}; column < Count; ++column)   // 열마다
            {
                columns.push_back(UI::GridColumn{ std::wstring{ headers[column] }, weights[column], column == leadingColumn ? Core::TextAlign::LEADING : Core::TextAlign::CENTER });   // 머리글 · 비율 · 정렬
            }
            return columns;   // 완성된 열 목록
        }

        // 열 너비 합 + 카드 좌우 여백 = 글자가 잘리지 않는 카드 너비
        template <std::size_t Count>
        [[nodiscard]] constexpr float GetCardWidth(const std::array<float, Count>& weights) noexcept
        {
            float width{ PageLayout::CARD_PADDING + PageLayout::CARD_PADDING };   // 좌우 여백
            for (const float weight : weights) width += weight;                   // 열 너비
            return width;   // 필요한 카드 너비
        }

        constexpr float PHASE_CARD_WIDTH{ GetCardWidth(PHASE_WEIGHTS) };   // 위상 카드
        constexpr float PART_CARD_WIDTH{ GetCardWidth(PART_WEIGHTS) };     // 부위 카드
        constexpr float VALUE_CARD_WIDTH{ GetCardWidth(VALUE_WEIGHTS) };   // 수치 카드
        constexpr float COST_CARD_WIDTH{ GetCardWidth(std::array{ COST_NAME_WEIGHT, COST_VALUE_WEIGHT * static_cast<float>(COST_MANUAL_VALUE_COUNT) }) };                // 비용 카드 (수동)
        constexpr float COST_GROUP_CARD_WIDTH{ GetCardWidth(std::array{ COST_NAME_WEIGHT, COST_GROUP_VALUE_WEIGHT * static_cast<float>(COST_GROUP_VALUE_COUNT) }) };   // 비용 카드 (캐릭터)

        // 표의 모든 행이 보이는 카드 높이 (머리말 · 여백 · 머리글 행 · 내용 행 · 안내 줄)
        [[nodiscard]] float GetCardHeight(const UI::Grid& grid)
        {
            return PageLayout::CARD_HEADER_HEIGHT + GROUP_GAP + Theme::GRID_HEADER_HEIGHT + TABLE_ROW_HEIGHT * static_cast<float>(grid.GetRowCount())
                + GRID_BORDER_ALLOWANCE + PageLayout::TABLE_FOOTER_HEIGHT;   // 위에서부터 더하기
        }

        // 글자 목록 → 목록 항목
        template <std::size_t Count>
        [[nodiscard]] std::vector<std::wstring> MakeItems(const std::array<std::wstring_view, Count>& texts)
        {
            return std::vector<std::wstring>(texts.begin(), texts.end());   // 글자 그대로 복사
        }

        // 체크 상자 여러 개를 호스트에 차례로 만듦 (makeCallback(번호) = 그 상자의 변경 알림)
        template <std::size_t Count, typename CallbackFactory>
        [[nodiscard]] std::array<UI::CheckBox*, Count> EmplaceCheckBoxes(UI::ControlHost& host, const std::array<std::wstring, Count>& names, CallbackFactory makeCallback)
        {
            std::array<UI::CheckBox*, Count> boxes{};   // 만든 상자 (호스트 소유)
            for (std::size_t index{}; index < Count; ++index) boxes[index] = &host.Emplace<UI::CheckBox>(names[index], makeCallback(index));   // 이름 · 알림으로 만들기
            return boxes;   // 상자 목록
        }

        // 표 글자 모양 → 칸 모양
        [[nodiscard]] UI::GridCellStyle MakeToneStyle(InfusionTone tone)
        {
            switch (tone)   // 모양마다
            {
                case InfusionTone::TONE_STRONG:  return UI::GridCellStyle{ Theme::CELL_BACK_COLOR, Theme::HEADER_TEXT_COLOR, Core::FontWeight::BOLD };       // 굵은 흰 글자
                case InfusionTone::TONE_GOLD:    return UI::GridCellStyle{ Theme::CELL_BACK_COLOR, Theme::HIGHLIGHT_TEXT_COLOR, Core::FontWeight::BOLD };    // 금색 골드
                case InfusionTone::TONE_CAUTION: return UI::GridCellStyle{ Theme::CELL_BACK_COLOR, Theme::CAUTION_TEXT_COLOR, Core::FontWeight::BOLD };      // 주의 색
                case InfusionTone::TONE_MUTED:   return UI::GridCellStyle{ Theme::CELL_BACK_COLOR, Theme::MUTED_TEXT_COLOR };                                // 흐린 글자
                case InfusionTone::TONE_HEADER:  return UI::GridCellStyle{ Theme::HEADER_BACK_COLOR, Theme::ACCENT_COLOR, Core::FontWeight::BOLD };          // 구분 제목 행
                default:                         return UI::GridCellStyle{ Theme::CELL_BACK_COLOR, Theme::TEXT_COLOR };                                      // 일반 글자
            }
        }
    }

    InfusionCalculatorView::InfusionCalculatorView(Core::Platform& platform, const std::array<std::wstring, INFUSION_KIND_BOX_COUNT>& kindNames,
        const std::array<std::wstring, INFUSION_SUPPORT_BOX_COUNT>& supportNames)
        : m_nameLabel{ m_host.Emplace<UI::Label>(std::wstring{ NAME_LABEL_TEXT }, FIELD_LABEL_STYLE, Theme::TEXT_COLOR) }           // "캐릭터"
        , m_nameBox{ m_host.Emplace<UI::TextBox>(platform, std::wstring{ NAME_PLACEHOLDER }) }                                        // 캐릭터 이름 칸
        , m_lookupButton{ m_host.Emplace<UI::Button>(std::wstring{ LOOKUP_TEXT }, UI::ButtonStyle::BUTTON_PRIMARY, nullptr) }        // 조회
        , m_characterModeBox{ m_host.Emplace<UI::CheckBox>(std::wstring{ CHARACTER_MODE_TEXT }, [this](bool) { NotifyInputChanged(); }) }   // 캐릭터 기준 계산
        , m_lookupStatusLabel{ m_host.Emplace<UI::Label>(std::wstring{ LOOKUP_INITIAL_TEXT }, PRICE_TEXT_STYLE, Theme::MUTED_TEXT_COLOR) }   // 조회 상태
        , m_groupLabel{ m_host.Emplace<UI::Label>(std::wstring{ GROUP_LABEL_TEXT }, FIELD_LABEL_STYLE, Theme::TEXT_COLOR) }         // "부위"
        , m_groupBox{ m_host.Emplace<UI::ComboBox>() }                                                                                // 부위 종류 목록
        , m_partLabel{ m_host.Emplace<UI::Label>(std::wstring{ PART_LABEL_TEXT }, FIELD_LABEL_STYLE, Theme::TEXT_COLOR) }           // "부위 수"
        , m_partBox{ m_host.Emplace<UI::TextBox>(platform, std::wstring{ PART_PLACEHOLDER }) }                                        // 부위 수 칸
        , m_currentLabel{ m_host.Emplace<UI::Label>(std::wstring{ CURRENT_LABEL_TEXT }, FIELD_LABEL_STYLE, Theme::TEXT_COLOR) }     // "현재 위상"
        , m_currentBox{ m_host.Emplace<UI::TextBox>(platform, std::wstring{ PHASE_PLACEHOLDER }) }                                    // 현재 위상 칸
        , m_expLabel{ m_host.Emplace<UI::Label>(std::wstring{ EXP_LABEL_TEXT }, FIELD_LABEL_STYLE, Theme::TEXT_COLOR) }             // "경험치"
        , m_expBox{ m_host.Emplace<UI::TextBox>(platform, std::wstring{ EXP_PLACEHOLDER }) }                                          // 경험치 칸
        , m_targetLabel{ m_host.Emplace<UI::Label>(std::wstring{ TARGET_LABEL_TEXT }, FIELD_LABEL_STYLE, Theme::TEXT_COLOR) }       // "목표 위상"
        , m_targetBox{ m_host.Emplace<UI::TextBox>(platform, std::wstring{ TARGET_PLACEHOLDER }) }                                    // 목표 위상 칸
        , m_supporterBox{ m_host.Emplace<UI::CheckBox>(std::wstring{ SUPPORTER_TEXT }, [this](bool)
            {
                SyncSupporterBoxes();   // 스킬 위력 · 스킬 피해 상자를 지원 이름으로 바꿔 보이기
                NotifyInputChanged();   // 매니저에 알림
            }) }
        , m_kindLabel{ m_host.Emplace<UI::Label>(std::wstring{ KIND_LABEL_TEXT }, FIELD_LABEL_STYLE, Theme::TEXT_COLOR) }           // "노릴 옵션"
        , m_kindBoxes{ EmplaceCheckBoxes(m_host, kindNames, [this](std::size_t)
            {
                return [this](bool) { NotifyInputChanged(); };   // 종류 상자: 바뀌면 알림
            }) }
        , m_supportBoxes{ EmplaceCheckBoxes(m_host, supportNames, [this](std::size_t index)
            {
                return [this, index](bool isChecked)   // 지원 이름 상자: 같은 번호의 종류 상자와 함께 바뀜
                {
                    m_kindBoxes[index]->SetChecked(isChecked);   // 화면 입력은 종류 상자에서 읽음
                    NotifyInputChanged();                        // 매니저에 알림
                };
            }) }
        , m_gradeLabel{ m_host.Emplace<UI::Label>(std::wstring{ GRADE_LABEL_TEXT }, FIELD_LABEL_STYLE, Theme::TEXT_COLOR) }         // "최소 등급"
        , m_gradeBox{ m_host.Emplace<UI::ComboBox>() }                                                                                // 최소 등급 목록
        , m_lineLabel{ m_host.Emplace<UI::Label>(std::wstring{ LINE_LABEL_TEXT }, FIELD_LABEL_STYLE, Theme::TEXT_COLOR) }           // "줄 수"
        , m_lineBox{ m_host.Emplace<UI::ComboBox>() }                                                                                 // 줄 수 목록
        , m_transmuteBox{ m_host.Emplace<UI::CheckBox>(std::wstring{ TRANSMUTE_TEXT }, [this](bool) { NotifyInputChanged(); }) }     // 변성 사용
        , m_ownedLabel{ m_host.Emplace<UI::Label>(std::wstring{ OWNED_LABEL_TEXT }, FIELD_LABEL_STYLE, Theme::TEXT_COLOR) }         // "보유 제어기"
        , m_ownedBox{ m_host.Emplace<UI::TextBox>(platform, std::wstring{ OWNED_PLACEHOLDER }) }                                      // 보유 보구 제어기 칸
        , m_ownedAccessoryLabel{ m_host.Emplace<UI::Label>(std::wstring{ OWNED_ACCESSORY_LABEL_TEXT }, FIELD_LABEL_STYLE, Theme::TEXT_COLOR) }   // "장신구"
        , m_ownedAccessoryBox{ m_host.Emplace<UI::TextBox>(platform, std::wstring{ OWNED_PLACEHOLDER }) }                             // 보유 장신구 제어기 칸
        , m_refreshButton{ m_host.Emplace<UI::Button>(std::wstring{ REFRESH_TEXT }, UI::ButtonStyle::BUTTON_SECONDARY, nullptr) }    // 시세 갱신
        , m_priceLabel{ m_host.Emplace<UI::Label>(std::wstring{}, PRICE_TEXT_STYLE, Theme::MUTED_TEXT_COLOR) }                       // 마력핵 시세
        , m_summaryLabel{ m_host.Emplace<UI::Label>(std::wstring{}, HEADER_RIGHT_STYLE, Theme::TEXT_COLOR) }                         // 머리말 오른쪽 요약
        , m_noticeLabel{ m_host.Emplace<UI::Label>(std::wstring{}, NOTICE_TEXT_STYLE, Theme::MUTED_TEXT_COLOR) }                     // 안내 · 경고 한 줄
        , m_phaseGrid{ m_host.Emplace<UI::Grid>(platform, MakeColumns(PHASE_HEADERS, PHASE_WEIGHTS, PHASE_STEP_COLUMN), 0) }        // 위상 구간 표
        , m_costGrid{ m_host.Emplace<UI::Grid>(platform, MakeColumns(COST_HEADERS, COST_WEIGHTS, 0), 0) }                           // 비용 표 (항목 열 왼쪽 정렬)
        , m_valueGrid{ m_host.Emplace<UI::Grid>(platform, MakeColumns(VALUE_HEADERS, VALUE_WEIGHTS, 0), 0) }                        // 수치 표 (옵션 열 왼쪽 정렬)
        , m_partGrid{ m_host.Emplace<UI::Grid>(platform, MakeColumns(PART_HEADERS, PART_WEIGHTS, PART_NAME_COLUMN), 0) }           // 부위 표 (이름 열 왼쪽 정렬)
        , m_setupPanel{ Core::RectF{}, std::wstring{ SETUP_EYEBROW }, std::wstring{ SETUP_TITLE }, std::wstring{} }                 // 입력 카드 (안내 줄 없음)
        , m_phasePanel{ Core::RectF{}, std::wstring{ PHASE_EYEBROW }, std::wstring{ PHASE_TITLE }, std::wstring{} }                 // 위상 구간 카드
        , m_costPanel{ Core::RectF{}, std::wstring{ COST_EYEBROW }, std::wstring{ COST_TITLE }, std::wstring{} }                    // 비용 카드
        , m_valuePanel{ Core::RectF{}, std::wstring{ VALUE_EYEBROW }, std::wstring{ VALUE_TITLE }, std::wstring{} }                 // 수치 카드
        , m_partPanel{ Core::RectF{}, std::wstring{ PART_EYEBROW }, std::wstring{ PART_TITLE }, std::wstring{} }                    // 부위 카드
    {
        // 목록 항목 채우기
        m_groupBox.SetItems(MakeItems(GROUP_ITEMS));   // 보구 · 장신구
        m_gradeBox.SetItems(MakeItems(GRADE_ITEMS));   // 최상급 ~ 최하급 이상
        m_lineBox.SetItems(MakeItems(LINE_ITEMS));     // 1 · 2 · 3줄
        m_groupBox.SetOnSelectionChanged([this]   // 부위 종류가 바뀌면
        {
            if (m_isApplyingInput) return;   // 코드에서 채우는 중이면 무시
            if (const auto onGroupChanged{ m_onGroupChanged }) onGroupChanged();   // 매니저가 부위 수 기본값을 바꿈
            NotifyInputChanged();   // 입력 변경 알림
        });
        m_gradeBox.SetOnSelectionChanged([this] { NotifyInputChanged(); });   // 최소 등급 변경 알림
        m_lineBox.SetOnSelectionChanged([this] { NotifyInputChanged(); });    // 줄 수 변경 알림

        // 숫자 칸: 영문 입력 · 숫자만 · 길이 제한 · 바뀌면 알림
        const auto setupNumberBox{ [this](UI::TextBox& box, std::size_t maxLength)
        {
            box.SetIMEAllowed(false);                          // 한글 조합 없이
            box.SetMaxLength(maxLength);                       // 길이 제한
            box.SetInputFilter(IsDigitCharacter);              // 숫자만
            box.SetOnTextChanged([this] { NotifyInputChanged(); });   // 글자가 바뀌면 알림
        } };
        setupNumberBox(m_partBox, PART_MAX_LENGTH);      // 부위 수
        setupNumberBox(m_currentBox, PHASE_MAX_LENGTH);  // 현재 위상
        setupNumberBox(m_expBox, EXP_MAX_LENGTH);        // 경험치
        setupNumberBox(m_targetBox, PHASE_MAX_LENGTH);   // 목표 위상
        setupNumberBox(m_ownedBox, OWNED_MAX_LENGTH);    // 보유 보구 제어기
        setupNumberBox(m_ownedAccessoryBox, OWNED_MAX_LENGTH);   // 보유 장신구 제어기

        // 캐릭터 조회: 이름 칸에서 Enter 또는 [조회]
        m_nameBox.SetMaxLength(NAME_MAX_LENGTH);                 // 이름 최대 글자 수
        m_nameBox.SetOnSubmit([this] { RequestLookup(); });       // Enter
        m_lookupButton.SetOnClick([this] { RequestLookup(); });   // 버튼
        m_characterModeBox.SetEnabled(false);                    // 조회에 성공하기 전에는 수동 입력만

        // 부위 표: 선택 칸을 누르면 포함 ↔ 제외
        m_partGrid.SetOnCellClicked([this](std::size_t row, std::size_t column)
        {
            if (column != PART_SELECT_COLUMN) return;   // 선택 칸만
            if (const auto onPartClicked{ m_onPartClicked }) onPartClicked(row);   // 매니저에 알림
        });
        m_partGrid.SetVisible(false);   // 처음엔 수동 입력 (위상 표)

        m_refreshButton.SetOnClick([this]   // 시세 갱신
        {
            if (const auto onRefreshPrice{ m_onRefreshPrice }) onRefreshPrice();   // 매니저에 알림
        });

        // 결과 표: 읽기 전용, 행 단위 선택
        for (UI::Grid* grid : { &m_phaseGrid, &m_costGrid, &m_valueGrid, &m_partGrid })   // 네 표
        {
            grid->SetRowHeight(TABLE_ROW_HEIGHT);                            // 결과 표 행 높이
            grid->SetSelectionMode(UI::GridSelectionMode::SELECT_ROW);       // 행 단위 선택
        }

        SyncSupporterBoxes();   // 처음엔 딜러 이름 상자만 보임
    }

    InfusionCalculatorView::~InfusionCalculatorView() = default;  // 소멸자 (부품은 m_host가 정리)

    void InfusionCalculatorView::SetOnInputChanged(std::function<void()> onInputChanged)
    {
        m_onInputChanged = std::move(onInputChanged);   // 입력 변경 알림 연결
    }

    void InfusionCalculatorView::SetOnGroupChanged(std::function<void()> onGroupChanged)
    {
        m_onGroupChanged = std::move(onGroupChanged);   // 부위 종류 변경 알림 연결
    }

    void InfusionCalculatorView::SetOnRefreshPrice(std::function<void()> onRefreshPrice)
    {
        m_onRefreshPrice = std::move(onRefreshPrice);   // 시세 갱신 알림 연결
    }

    void InfusionCalculatorView::SetOnLookup(std::function<void(const std::wstring& characterName)> onLookup)
    {
        m_onLookup = std::move(onLookup);   // 조회 알림 연결
    }

    void InfusionCalculatorView::SetOnPartClicked(std::function<void(std::size_t row)> onPartClicked)
    {
        m_onPartClicked = std::move(onPartClicked);   // 부위 선택 칸 알림 연결
    }

    void InfusionCalculatorView::SetCharacterName(std::wstring name)
    {
        m_nameBox.SetText(std::move(name));   // 이름 칸 (알림 없음)
    }

    void InfusionCalculatorView::SetLookupBusy(bool isBusy)
    {
        m_lookupButton.SetEnabled(!isBusy);   // 조회 중에는 잠금
        m_lookupButton.SetText(std::wstring{ isBusy ? LOOKUP_BUSY_TEXT : LOOKUP_TEXT });   // "조회 중..."
    }

    void InfusionCalculatorView::SetLookupStatus(std::wstring text, bool isError)
    {
        m_lookupStatusLabel.SetText(std::move(text));                                              // 상태 글자
        m_lookupStatusLabel.SetColor(isError ? Theme::ALERT_TEXT_COLOR : Theme::MUTED_TEXT_COLOR); // 오류면 빨간색
    }

    // 캐릭터 기준 ↔ 수동 입력: 수동 칸 잠금 · 위상 표 ↔ 부위 표 바꾸기 (배치도 다시)
    void InfusionCalculatorView::SetCharacterMode(bool isAvailable, bool isOn)
    {
        const bool isCharacter{ isAvailable && isOn };   // 실제로 캐릭터 기준인지
        m_characterModeBox.SetEnabled(isAvailable);     // 조회 성공 뒤에만 켤 수 있음
        m_characterModeBox.SetChecked(isOn);            // 체크 상태 (알림 없음)
        for (UI::Control* control : { static_cast<UI::Control*>(&m_groupBox), static_cast<UI::Control*>(&m_partBox),
            static_cast<UI::Control*>(&m_currentBox), static_cast<UI::Control*>(&m_expBox) })   // 수동 입력 칸
        {
            control->SetEnabled(!isCharacter);   // 캐릭터 기준이면 부위 값을 쓰니 잠금
        }
        if (isCharacter == m_isCharacterMode) return;   // 표 바꿀 필요 없음
        m_isCharacterMode = isCharacter;          // 기억
        m_partGrid.SetVisible(isCharacter);       // 부위 표
        m_phaseGrid.SetVisible(!isCharacter);     // 위상 표
        m_hasLayout = false;                      // 아래 카드 비율이 바뀌니 다시 배치
    }

    InfusionInputState InfusionCalculatorView::GetInput() const  // 지금 입력 상태
    {
        InfusionInputState input;   // 결과
        input.m_groupIndex = m_groupBox.GetSelectedIndex().value_or(0);       // 부위 종류 (선택 없으면 보구)
        input.m_partCount = m_partBox.GetText();                              // 부위 수 글자
        input.m_currentPhase = m_currentBox.GetText();                        // 현재 위상 글자
        input.m_currentExp = m_expBox.GetText();                              // 경험치 글자
        input.m_targetPhase = m_targetBox.GetText();                          // 목표 위상 글자
        for (std::size_t index{}; index < INFUSION_KIND_BOX_COUNT; ++index) input.m_kinds[index] = m_kindBoxes[index]->IsChecked();   // 종류 체크 (지원 상자는 종류 상자와 같이 바뀜)
        input.m_gradeIndex = m_gradeBox.GetSelectedIndex().value_or(0);       // 최소 등급 (선택 없으면 최상급)
        input.m_lineIndex = m_lineBox.GetSelectedIndex().value_or(0);         // 줄 수 (선택 없으면 1줄 이상)
        input.m_useTransmute = m_transmuteBox.IsChecked();                    // 변성 사용
        input.m_ownedRelic = m_ownedBox.GetText();                            // 보유 보구 제어기 글자
        input.m_ownedAccessory = m_ownedAccessoryBox.GetText();               // 보유 장신구 제어기 글자
        input.m_isSupporter = m_supporterBox.IsChecked();                     // 서포터
        input.m_useCharacter = m_characterModeBox.IsChecked();                // 캐릭터 기준 계산
        return input;   // 입력 상태
    }

    void InfusionCalculatorView::SetInput(const InfusionInputState& input)  // 코드에서 입력 채우기
    {
        m_isApplyingInput = true;   // 채우는 동안 알림 막기
        m_groupBox.SetSelectedIndex(input.m_groupIndex);          // 부위 종류
        m_partBox.SetText(input.m_partCount);                     // 부위 수
        m_currentBox.SetText(input.m_currentPhase);               // 현재 위상
        m_expBox.SetText(input.m_currentExp);                     // 경험치
        m_targetBox.SetText(input.m_targetPhase);                 // 목표 위상
        for (std::size_t index{}; index < INFUSION_KIND_BOX_COUNT; ++index) m_kindBoxes[index]->SetChecked(input.m_kinds[index]);   // 종류 체크
        m_gradeBox.SetSelectedIndex(input.m_gradeIndex);          // 최소 등급
        m_lineBox.SetSelectedIndex(input.m_lineIndex);            // 줄 수
        m_transmuteBox.SetChecked(input.m_useTransmute);          // 변성 사용
        m_ownedBox.SetText(input.m_ownedRelic);                   // 보유 보구 제어기
        m_ownedAccessoryBox.SetText(input.m_ownedAccessory);      // 보유 장신구 제어기
        m_characterModeBox.SetChecked(input.m_useCharacter);      // 캐릭터 기준 계산
        m_supporterBox.SetChecked(input.m_isSupporter);           // 서포터
        SyncSupporterBoxes();                                     // 지원 이름 상자 맞추기
        m_isApplyingInput = false;  // 알림 다시 받기
    }

    void InfusionCalculatorView::SetPartCountText(std::wstring text)
    {
        m_partBox.SetText(std::move(text));   // 부위 수 칸만 바꿈 (SetText는 알림을 보내지 않음)
    }

    void InfusionCalculatorView::SetPriceText(std::wstring text, bool isMissing)
    {
        m_priceLabel.SetText(std::move(text));                                              // 시세 글자
        m_priceLabel.SetColor(isMissing ? Theme::CAUTION_TEXT_COLOR : Theme::TEXT_COLOR);   // 시세가 없으면 주의 색
    }

    void InfusionCalculatorView::SetRefreshBusy(bool isBusy)
    {
        m_refreshButton.SetEnabled(!isBusy);   // 갱신 중에는 잠금
        m_refreshButton.SetText(std::wstring{ isBusy ? REFRESH_BUSY_TEXT : REFRESH_TEXT });   // 갱신 중이면 "갱신 중..."
    }

    void InfusionCalculatorView::SetSetupSummary(std::wstring text)
    {
        m_summaryLabel.SetText(std::move(text));   // 머리말 오른쪽 요약
    }

    void InfusionCalculatorView::ShowStats(const std::array<InfusionStatText, INFUSION_STAT_COUNT>& stats)
    {
        m_stats = stats;   // 카드 글자 (그릴 때 사용, 이름이 비면 기본 이름)
    }

    void InfusionCalculatorView::SetNotice(std::wstring text, bool isWarning)
    {
        m_noticeLabel.SetText(std::move(text));                                                   // 안내 · 경고 글자
        m_noticeLabel.SetColor(isWarning ? Theme::CAUTION_TEXT_COLOR : Theme::MUTED_TEXT_COLOR);  // 경고면 주의 색
    }

    // 위상 구간 표 다시 채우기 (합계 행 = 굵게 · 머리글 바탕)
    void InfusionCalculatorView::ShowPhaseRows(const std::vector<InfusionPhaseRow>& rows, std::wstring footer)
    {
        m_phasePanel.m_footer = std::move(footer);   // 아래 안내 줄
        m_phaseGrid.SetRowCount(rows.size());        // 행 수
        m_hasLayout = false;   // 행 수에 맞춰 카드 높이 다시 계산
        for (std::size_t row{}; row < rows.size(); ++row)   // 행마다
        {
            const InfusionPhaseRow& phase{ rows[row] };   // 행 내용
            const std::array<const std::wstring*, PHASE_HEADERS.size()> texts{ &phase.m_step, &phase.m_requiredExp, &phase.m_infusionExp, &phase.m_chance,
                &phase.m_mean, &phase.m_ceiling, &phase.m_cumulative };   // 열 순서 글자
            for (std::size_t column{}; column < texts.size(); ++column)   // 열마다
            {
                m_phaseGrid.SetCellText(row, column, *texts[column]);   // 글자
                const bool isStrong{ phase.m_isTotal || column == PHASE_STEP_COLUMN };   // 합계 행 · 구간 열은 굵게
                const bool isHighlight{ column == PHASE_MEAN_COLUMN || column == PHASE_CUMULATIVE_COLUMN };   // 평균 · 누적 열 강조
                const Core::Color& textColor{ isHighlight ? Theme::ACCENT_COLOR : (phase.m_isTotal ? Theme::HEADER_TEXT_COLOR : Theme::TEXT_COLOR) };   // 글자색
                m_phaseGrid.SetCellStyle(row, column, UI::GridCellStyle{ phase.m_isTotal ? Theme::HEADER_BACK_COLOR : Theme::CELL_BACK_COLOR, textColor,
                    isStrong ? Core::FontWeight::BOLD : Core::FontWeight::NORMAL });   // 칸 모양
            }
        }
    }

    // 비용 표 다시 채우기 (값 열 머리글 수만큼 열을 다시 만듦: 수동 = 부위당 · 합계, 캐릭터 = 보구 · 장신구 · 합계)
    void InfusionCalculatorView::ShowCostRows(const std::vector<InfusionCostRow>& rows, const std::vector<std::wstring>& valueHeaders, std::wstring footer)
    {
        m_costPanel.m_footer = std::move(footer);   // 아래 안내 줄
        const float valueWeight{ valueHeaders.size() >= COST_GROUP_VALUE_COUNT ? COST_GROUP_VALUE_WEIGHT : COST_VALUE_WEIGHT };   // 값 열 너비 (3열이면 좁게)
        std::vector<UI::GridColumn> columns;        // 열 목록
        columns.push_back(UI::GridColumn{ std::wstring{ COST_HEADERS.front() }, COST_NAME_WEIGHT, Core::TextAlign::LEADING });   // 항목 열
        for (const std::wstring& header : valueHeaders) columns.push_back(UI::GridColumn{ header, valueWeight, Core::TextAlign::CENTER });   // 값 열
        const std::size_t columnCount{ columns.size() };   // 열 수
        m_costGrid.SetColumns(std::move(columns));         // 열 다시 만들기 (칸은 아래에서 다시 채움)

        m_costGrid.SetRowCount(rows.size());   // 행 수
        m_hasLayout = false;   // 행 수에 맞춰 카드 높이 다시 계산
        for (std::size_t row{}; row < rows.size(); ++row)   // 행마다
        {
            const InfusionCostRow& cost{ rows[row] };   // 행 내용
            const UI::GridCellStyle valueStyle{ MakeToneStyle(cost.m_tone) };   // 값 칸 모양
            const bool isHeader{ cost.m_tone == InfusionTone::TONE_HEADER };    // 구분 제목 행
            m_costGrid.SetCellText(row, 0, cost.m_name);   // 항목
            m_costGrid.SetCellStyle(row, 0, isHeader ? valueStyle : UI::GridCellStyle{ Theme::LABEL_BACK_COLOR, Theme::HEADER_TEXT_COLOR });   // 항목 칸 (구분 열)
            for (std::size_t column{ 1 }; column < columnCount; ++column)   // 값 칸마다
            {
                const std::size_t valueIndex{ column - 1 };   // 값 번호
                m_costGrid.SetCellText(row, column, valueIndex < cost.m_values.size() ? cost.m_values[valueIndex] : std::wstring{});   // 값 (모자라면 빈 칸)
                m_costGrid.SetCellStyle(row, column, valueStyle);   // 값 칸 모양
            }
        }
    }

    // 부위 표 다시 채우기 (선택 칸 = 칩, 제외한 부위 = 흐린 글자, 달성 = 초록 칩, 합계 행 = 굵게)
    void InfusionCalculatorView::ShowPartRows(const std::vector<InfusionPartRow>& rows, std::wstring title, std::wstring footer)
    {
        m_partPanel.m_title = std::move(title);     // 카드 제목 ("부위별 목표 · 캐릭터")
        m_partPanel.m_footer = std::move(footer);   // 아래 안내 줄
        m_partGrid.SetRowCount(rows.size());        // 행 수
        m_hasLayout = false;   // 행 수에 맞춰 카드 높이 다시 계산
        for (std::size_t row{}; row < rows.size(); ++row)   // 행마다
        {
            const InfusionPartRow& part{ rows[row] };   // 행 내용
            const std::array<const std::wstring*, PART_HEADERS.size()> texts{ &part.m_select, &part.m_name, &part.m_phase, &part.m_lines, &part.m_goal,
                &part.m_mean, &part.m_gold, &part.m_cores, &part.m_controllers };   // 열 순서 글자
            const Core::Color& backColor{ part.m_isTotal ? Theme::HEADER_BACK_COLOR : Theme::CELL_BACK_COLOR };   // 바탕
            const bool isMuted{ !part.m_isTotal && !part.m_isSelected };   // 제외한 부위
            for (std::size_t column{}; column < texts.size(); ++column)   // 열마다
            {
                m_partGrid.SetCellText(row, column, *texts[column]);   // 글자
                const Core::Color& baseColor{ isMuted ? Theme::MUTED_TEXT_COLOR : (part.m_isTotal ? Theme::HEADER_TEXT_COLOR : Theme::TEXT_COLOR) };   // 기본 글자색
                UI::GridCellStyle style{ backColor, baseColor, part.m_isTotal ? Core::FontWeight::BOLD : Core::FontWeight::NORMAL };   // 기본 칸 모양
                if (column == PART_SELECT_COLUMN && !part.m_isTotal)   // 선택 칩
                {
                    const Core::Color& chipColor{ part.m_isSelected ? Theme::NOTICE_SUCCESS_COLOR : Theme::MUTED_TEXT_COLOR };   // 포함 = 초록
                    style = UI::GridCellStyle{ Theme::CELL_BACK_COLOR, chipColor, Core::FontWeight::BOLD, UI::GridDecoration::DECORATION_CHIP, std::wstring{}, chipColor };   // 칩
                }
                else if (column == PART_NAME_COLUMN && !part.m_isTotal && !isMuted && !part.m_gradeName.empty())   // 아이템 등급 색
                {
                    style.m_textColor = Theme::GetGradeColor(part.m_gradeName);   // 유물 · 고대 색
                    style.m_weight = Core::FontWeight::BOLD;                      // 굵게
                }
                else if (column == PART_GOAL_COLUMN && part.m_isReached && !isMuted)   // 달성 칩
                {
                    style = UI::GridCellStyle{ backColor, Theme::NOTICE_SUCCESS_COLOR, Core::FontWeight::BOLD, UI::GridDecoration::DECORATION_CHIP, std::wstring{}, Theme::NOTICE_SUCCESS_COLOR };   // 초록 칩
                }
                else if (column == PART_GOLD_COLUMN && !isMuted)   // 골드 열
                {
                    style.m_textColor = part.m_isPriceMissing ? Theme::CAUTION_TEXT_COLOR : Theme::HIGHLIGHT_TEXT_COLOR;   // 시세 없으면 주의 색
                }
                else if (column == PART_LINES_COLUMN && !isMuted && !part.m_isTotal)   // 지금 3줄
                {
                    style.m_textColor = Theme::TEXT_COLOR;   // 일반 글자
                }
                m_partGrid.SetCellStyle(row, column, style);   // 칸 모양
            }
        }
    }

    // 달성 시 수치 표 다시 채우기 (위상 기본 효과 행 = 청록 글자)
    void InfusionCalculatorView::ShowValueRows(const std::vector<InfusionValueRow>& rows, std::wstring title, std::wstring linesHeader, std::wstring footer)
    {
        m_valuePanel.m_title = std::move(title);     // 카드 제목 ("달성 시 수치 · 11위상")
        m_valuePanel.m_footer = std::move(footer);   // 아래 안내 줄
        std::vector<UI::GridColumn> columns{ MakeColumns(VALUE_HEADERS, VALUE_WEIGHTS, 0) };   // 기본 열
        columns[VALUE_LINES_COLUMN].m_header = std::move(linesHeader);                         // 줄 합 열 머리글 ("1줄 합")
        m_valueGrid.SetColumns(std::move(columns));                                            // 열 다시 만들기

        m_valueGrid.SetRowCount(rows.size());   // 행 수
        m_hasLayout = false;   // 행 수에 맞춰 카드 높이 다시 계산
        for (std::size_t row{}; row < rows.size(); ++row)   // 행마다
        {
            const InfusionValueRow& value{ rows[row] };   // 행 내용
            const Core::Color& textColor{ value.m_isBase ? Theme::ACCENT_COLOR : Theme::TEXT_COLOR };   // 기본 효과 행은 청록
            m_valueGrid.SetCellText(row, 0, value.m_name);       // 옵션 이름
            m_valueGrid.SetCellText(row, 1, value.m_minGrade);   // 최소 등급 값
            m_valueGrid.SetCellText(row, 2, value.m_highest);    // 최상급 값
            m_valueGrid.SetCellText(row, VALUE_LINES_COLUMN, value.m_lines);   // 줄 합
            m_valueGrid.SetCellStyle(row, 0, UI::GridCellStyle{ Theme::LABEL_BACK_COLOR, value.m_isBase ? Theme::ACCENT_COLOR : Theme::HEADER_TEXT_COLOR, Core::FontWeight::BOLD });   // 이름 칸
            for (std::size_t column{ 1 }; column <= VALUE_LINES_COLUMN; ++column)   // 값 칸마다
            {
                const bool isLines{ column == VALUE_LINES_COLUMN };   // 줄 합 열은 굵게
                m_valueGrid.SetCellStyle(row, column, UI::GridCellStyle{ Theme::CELL_BACK_COLOR, isLines && !value.m_isBase ? Theme::HIGHLIGHT_TEXT_COLOR : textColor,
                    isLines ? Core::FontWeight::BOLD : Core::FontWeight::NORMAL });   // 값 칸 모양
            }
        }
    }

    void InfusionCalculatorView::Update(double deltaSeconds)
    {
        m_host.Update(deltaSeconds);   // 부품 갱신 (커서 깜박임 등)
    }

    void InfusionCalculatorView::Render(Core::Renderer& renderer, const Core::RectF& contentArea)
    {
        Layout(contentArea);      // 크기가 바뀌었으면 다시 배치
        RenderPanels(renderer);   // 카드 · 머리말 · 안내 줄
        RenderStats(renderer);    // 통계 카드
        m_host.Render(renderer);  // 부품
        RenderScrollThumb(renderer);   // 화면 스크롤 막대 (내용이 창보다 길 때만)
    }

    bool InfusionCalculatorView::HandleInput(const Core::InputEvent& event)
    {
        if (m_host.HandleInput(event)) return true;   // 부품이 먼저 처리 (펼친 목록의 휠 포함)
        const auto* wheel{ std::get_if<Core::MouseWheelEvent>(&event) };   // 휠이면 화면 스크롤
        if (wheel == nullptr || m_maxScroll <= 0.0f) return false;         // 휠이 아니거나 다 보임
        m_scrollOffset = std::clamp(m_scrollOffset - wheel->m_notches * SCROLL_PER_NOTCH, 0.0f, m_maxScroll);   // 위로 굴리면 위쪽
        m_hasLayout = false;   // 새 위치로 다시 배치
        return true;   // 휠을 처리함
    }

    Core::CursorShape InfusionCalculatorView::GetCursor() const noexcept
    {
        return m_host.GetCursor();   // 마우스를 올린 부품의 커서
    }

    void InfusionCalculatorView::SuspendFocus()
    {
        m_host.SuspendFocus();   // 포커스 내려놓기 (한글 조합 확정)
    }

    void InfusionCalculatorView::RestoreFocus()
    {
        m_host.RestoreFocus();   // 포커스 되돌리기
    }

    // 배치 계산 + 스크롤 범위 맞추기 (내용이 짧아져 스크롤이 끝을 넘었으면 끝으로 당겨 한 번 더)
    void InfusionCalculatorView::Layout(const Core::RectF& contentArea)
    {
        if (m_hasLayout && m_layoutArea == contentArea) return;   // 크기 · 내용이 같으면 그대로
        m_layoutArea = contentArea;   // 배치 영역 기억
        m_hasLayout = true;           // 배치함

        const float contentHeight{ PlaceContent(contentArea) };   // 배치하고 전체 높이 받기
        m_maxScroll = std::max(0.0f, contentHeight - (contentArea.m_bottom - contentArea.m_top));   // 스크롤할 수 있는 높이
        if (m_scrollOffset <= m_maxScroll) return;   // 범위 안
        m_scrollOffset = m_maxScroll;                // 끝으로 당김
        static_cast<void>(PlaceContent(contentArea));   // 당긴 위치로 다시 배치 (높이는 같음)
    }

    // 입력 카드 / 통계 카드 / 안내 한 줄 / 표 카드 → 내용 전체 높이
    float InfusionCalculatorView::PlaceContent(const Core::RectF& contentArea)
    {
        const float left{ contentArea.m_left + PAGE_PADDING };     // 왼쪽 끝
        const float right{ std::max(left, contentArea.m_right - PAGE_PADDING) };   // 오른쪽 끝 (좁은 미니 창에서도 뒤집히지 않게)
        const float top{ contentArea.m_top + PAGE_PADDING - m_scrollOffset };      // 위 끝 (스크롤한 만큼 위로)

        PlaceSetup(left, top, right);   // 입력 카드
        const float statBottom{ PlaceStats(left, m_setupPanel.m_bounds.m_bottom + PageLayout::CARD_GAP, right) };   // 통계 카드
        const float noticeTop{ statBottom + LABEL_GAP };   // 안내 줄 위
        m_noticeLabel.SetBounds(Core::RectF{ left + LABEL_GAP, noticeTop, right, noticeTop + NOTICE_HEIGHT });   // 안내 · 경고 한 줄
        const float bodyBottom{ PlaceBody(left, noticeTop + NOTICE_HEIGHT + LABEL_GAP, right) };   // 표 카드
        return bodyBottom + PAGE_PADDING + m_scrollOffset - contentArea.m_top;   // 스크롤과 무관한 전체 높이
    }

    // 입력 카드: 이름표 · 칸 묶음을 왼쪽부터 놓고, 오른쪽을 넘으면 다음 줄로
    void InfusionCalculatorView::PlaceSetup(float left, float top, float right)
    {
        struct Item   // 놓을 부품 하나
        {
            UI::Control& m_control;   // 부품
            float m_width;            // 너비
        };

        const float innerLeft{ left + PageLayout::CARD_PADDING };                          // 카드 안쪽 왼쪽
        const float innerRight{ std::max(innerLeft, right - PageLayout::CARD_PADDING) };   // 카드 안쪽 오른쪽
        float rowLeft{ innerLeft };   // 줄을 바꿨을 때 시작할 왼쪽
        float x{ innerLeft };         // 다음 부품 왼쪽
        float rowTop{ top + PageLayout::CARD_HEADER_HEIGHT + GROUP_GAP };   // 지금 줄 위

        const auto startRow{ [&]   // 다음 줄로
        {
            x = rowLeft;                                  // 줄 처음
            rowTop += Theme::CONTROL_HEIGHT + GROUP_GAP;  // 아래 줄
        } };
        const auto placeGroup{ [&](std::initializer_list<Item> items, float gapAfter = SECTION_GAP)   // 떨어지면 안 되는 묶음 놓기
        {
            float groupWidth{ LABEL_GAP * static_cast<float>(items.size() - 1) };   // 사이 간격
            for (const Item& item : items) groupWidth += item.m_width;              // 묶음 너비
            if (x > rowLeft && x + groupWidth > innerRight) startRow();             // 남은 자리에 안 들어가면 다음 줄
            for (const Item& item : items)   // 부품마다
            {
                item.m_control.SetBounds(Core::RectF{ x, rowTop, x + item.m_width, rowTop + Theme::CONTROL_HEIGHT });   // 부품 영역
                x += item.m_width + LABEL_GAP;   // 다음 부품
            }
            x += gapAfter - LABEL_GAP;   // 묶음 사이 간격
        } };
        const auto extendToRight{ [&](UI::Control& control)   // 줄 마지막 글자를 카드 끝까지 늘리기
        {
            const Core::RectF bounds{ control.GetBounds() };   // 놓은 자리
            control.SetBounds(Core::RectF{ bounds.m_left, bounds.m_top, std::max(bounds.m_left, innerRight), bounds.m_bottom });   // 오른쪽 끝까지
        } };

        // 조회 줄: 캐릭터 이름 · [조회] · 캐릭터 기준 체크 · 상태
        placeGroup({ { m_nameLabel, NAME_LABEL_WIDTH }, { m_nameBox, NAME_BOX_WIDTH }, { m_lookupButton, LOOKUP_BUTTON_WIDTH } });   // 캐릭터 이름 · [조회]
        placeGroup({ { m_characterModeBox, CHARACTER_MODE_WIDTH } });   // 캐릭터 기준 체크
        placeGroup({ { m_lookupStatusLabel, LOOKUP_STATUS_MIN_WIDTH } });   // 조회 상태
        extendToRight(m_lookupStatusLabel);   // 상태 글자는 남은 너비

        // 부위 줄: 부위 · 부위 수 · 현재 위상 · 경험치 · 목표 위상 · 서포터
        startRow();   // 다음 줄
        placeGroup({ { m_groupLabel, GROUP_LABEL_WIDTH }, { m_groupBox, GROUP_BOX_WIDTH } });   // 부위 종류
        placeGroup({ { m_partLabel, PART_LABEL_WIDTH }, { m_partBox, PART_BOX_WIDTH } });   // 부위 수
        placeGroup({ { m_currentLabel, PHASE_LABEL_WIDTH }, { m_currentBox, PHASE_BOX_WIDTH } });   // 현재 위상
        placeGroup({ { m_expLabel, EXP_LABEL_WIDTH }, { m_expBox, EXP_BOX_WIDTH } });   // 경험치
        placeGroup({ { m_targetLabel, PHASE_LABEL_WIDTH }, { m_targetBox, PHASE_BOX_WIDTH } });   // 목표 위상
        placeGroup({ { m_supporterBox, SUPPORTER_WIDTH } });   // 서포터 체크

        // 옵션 줄: 노릴 옵션 7종 (지원 이름 상자는 같은 자리에 겹쳐 두고 하나만 보임)
        startRow();   // 다음 줄
        placeGroup({ { m_kindLabel, KIND_LABEL_WIDTH } }, LABEL_GAP);   // "노릴 옵션" 이름표
        rowLeft = x;   // 줄이 바뀌면 첫 상자 아래에 맞춤
        for (std::size_t index{}; index < INFUSION_KIND_BOX_COUNT; ++index)   // 종류 상자마다
        {
            placeGroup({ { *m_kindBoxes[index], KIND_BOX_WIDTH } }, LABEL_GAP);   // 딜러 이름 상자
            if (index < INFUSION_SUPPORT_BOX_COUNT) m_supportBoxes[index]->SetBounds(m_kindBoxes[index]->GetBounds());   // 스킬 위력 · 스킬 피해 자리
        }
        rowLeft = innerLeft;   // 왼쪽 되돌리기

        // 등급 줄: 최소 등급 · 줄 수 · 변성 · 보유 제어기 · [시세 갱신] · 시세 글자
        startRow();   // 다음 줄
        placeGroup({ { m_gradeLabel, GRADE_LABEL_WIDTH }, { m_gradeBox, GRADE_BOX_WIDTH } });   // 최소 등급
        placeGroup({ { m_lineLabel, LINE_LABEL_WIDTH }, { m_lineBox, LINE_BOX_WIDTH } });   // 줄 수
        placeGroup({ { m_transmuteBox, TRANSMUTE_WIDTH } });   // 변성 사용 체크
        placeGroup({ { m_ownedLabel, OWNED_LABEL_WIDTH }, { m_ownedBox, OWNED_BOX_WIDTH }, { m_ownedAccessoryLabel, OWNED_ACCESSORY_LABEL_WIDTH }, { m_ownedAccessoryBox, OWNED_BOX_WIDTH } });   // 보유 제어기 (보구 · 장신구)
        placeGroup({ { m_refreshButton, REFRESH_BUTTON_WIDTH }, { m_priceLabel, PRICE_MIN_WIDTH } });   // [시세 갱신] · 시세 글자
        extendToRight(m_priceLabel);   // 시세 글자는 남은 너비

        m_setupPanel.m_bounds = Core::RectF{ left, top, right, rowTop + Theme::CONTROL_HEIGHT + PageLayout::CARD_PADDING };   // 카드 영역 (줄 수만큼)
        m_summaryLabel.SetBounds(Core::RectF{ std::min(innerRight, left + HEADER_RIGHT_LEFT_OFFSET), top, innerRight, top + PageLayout::CARD_HEADER_HEIGHT });   // 머리말 오른쪽 요약
    }

    // 통계 카드 5장: 한 줄에 다 놓으면 글자가 잘리는 너비면 3장 + 2장으로 → 아래 끝
    float InfusionCalculatorView::PlaceStats(float left, float top, float right)
    {
        const float singleRowWidth{ STAT_CARD_MIN_WIDTH * static_cast<float>(INFUSION_STAT_COUNT) + PageLayout::CARD_GAP * static_cast<float>(INFUSION_STAT_COUNT - 1) };   // 5장에 필요한 너비
        const std::size_t columns{ right - left >= singleRowWidth ? INFUSION_STAT_COUNT : STAT_WRAP_COLUMNS };   // 한 줄 카드 수
        float rowTop{ top };   // 지금 줄 위
        for (std::size_t first{}; first < INFUSION_STAT_COUNT; first += columns)   // 줄마다
        {
            if (first > 0) rowTop += PageLayout::STAT_CARD_HEIGHT + PageLayout::CARD_GAP;   // 다음 줄
            const std::size_t count{ std::min(columns, INFUSION_STAT_COUNT - first) };      // 이 줄 카드 수
            const std::vector<Core::RectF> bounds{ PageLayout::SplitColumns(Core::RectF{ left, rowTop, right, rowTop + PageLayout::STAT_CARD_HEIGHT }, count, PageLayout::CARD_GAP) };   // 같은 너비로
            for (std::size_t index{}; index < count && index < bounds.size(); ++index) m_statBounds[first + index] = bounds[index];   // 카드 영역 기억
        }
        return rowTop + PageLayout::STAT_CARD_HEIGHT;   // 마지막 줄 아래
    }

    // 표 카드: 넓으면 왼쪽 (부위 · 위상 표 위 / 수치 표 아래) | 오른쪽 비용 표, 좁으면 첫 표를 한 줄로 쓰고 그 아래 비용 | 수치 → 아래 끝
    float InfusionCalculatorView::PlaceBody(float left, float top, float right)
    {
        Panel& mainPanel{ m_isCharacterMode ? m_partPanel : m_phasePanel };   // 첫 카드
        UI::Grid& mainGrid{ m_isCharacterMode ? m_partGrid : m_phaseGrid };   // 첫 표
        const float mainWidth{ m_isCharacterMode ? PART_CARD_WIDTH : PHASE_CARD_WIDTH };        // 첫 카드에 필요한 너비
        const float costWidth{ m_isCharacterMode ? COST_GROUP_CARD_WIDTH : COST_CARD_WIDTH };   // 비용 카드에 필요한 너비
        const float mainHeight{ GetCardHeight(mainGrid) };     // 첫 카드 높이
        const float costHeight{ GetCardHeight(m_costGrid) };   // 비용 카드 높이
        const float valueHeight{ GetCardHeight(m_valueGrid) }; // 수치 카드 높이

        const auto place{ [this](Panel& panel, UI::Grid& grid, const Core::RectF& bounds) { grid.SetBounds(LayoutPanel(panel, bounds)); } };   // 카드 · 표 놓기
        if (right - left >= mainWidth + costWidth + PageLayout::CARD_GAP)   // 두 단으로 놓아도 글자가 다 들어감
        {
            const std::array<float, 2> weights{ mainWidth, costWidth };   // 필요한 너비 비율
            const float bottom{ top + std::max(mainHeight + PageLayout::CARD_GAP + valueHeight, costHeight) };   // 두 단 아래를 맞춤
            const std::vector<Core::RectF> columns{ PageLayout::SplitColumns(Core::RectF{ left, top, right, bottom }, weights.size(), PageLayout::CARD_GAP, weights) };   // 두 단
            const Core::RectF& main{ columns.front() };   // 왼쪽 단
            place(mainPanel, mainGrid, Core::RectF{ main.m_left, main.m_top, main.m_right, main.m_top + mainHeight });   // 왼쪽 위
            place(m_valuePanel, m_valueGrid, Core::RectF{ main.m_left, main.m_top + mainHeight + PageLayout::CARD_GAP, main.m_right, bottom });   // 왼쪽 아래
            place(m_costPanel, m_costGrid, columns.back());   // 오른쪽
            return bottom;   // 아래 끝
        }

        place(mainPanel, mainGrid, Core::RectF{ left, top, right, top + mainHeight });   // 첫 카드는 한 줄 전체
        const std::array<float, 2> weights{ costWidth, VALUE_CARD_WIDTH };   // 필요한 너비 비율
        const float lowerTop{ top + mainHeight + PageLayout::CARD_GAP };     // 둘째 줄 위
        const float bottom{ lowerTop + std::max(costHeight, valueHeight) };  // 두 카드 아래를 맞춤
        const std::vector<Core::RectF> columns{ PageLayout::SplitColumns(Core::RectF{ left, lowerTop, right, bottom }, weights.size(), PageLayout::CARD_GAP, weights) };   // 두 칸
        place(m_costPanel, m_costGrid, columns.front());    // 비용
        place(m_valuePanel, m_valueGrid, columns.back());   // 수치
        return bottom;   // 아래 끝
    }

    // 카드 본문 영역: 머리말 · 위 여백 · 아래 안내 줄 자리를 뺀 안쪽
    Core::RectF InfusionCalculatorView::LayoutPanel(Panel& panel, const Core::RectF& bounds) const
    {
        panel.m_bounds = bounds;   // 카드 영역 기억
        const float innerTop{ bounds.m_top + PageLayout::CARD_HEADER_HEIGHT + GROUP_GAP };   // 머리말 + 위 여백 아래
        return Core::RectF{ bounds.m_left + PageLayout::CARD_PADDING, innerTop,
            std::max(bounds.m_left + PageLayout::CARD_PADDING, bounds.m_right - PageLayout::CARD_PADDING), std::max(innerTop, bounds.m_bottom - PageLayout::TABLE_FOOTER_HEIGHT) };   // 안쪽 영역 (뒤집히지 않게)
    }

    // 카드: 머리말(영문 소제목 + 제목) + 표 아래 안내 줄
    void InfusionCalculatorView::RenderPanels(Core::Renderer& renderer) const
    {
        PageLayout::DrawCardWithHeader(renderer, m_setupPanel.m_bounds, m_setupPanel.m_eyebrow, m_setupPanel.m_title);   // 입력 카드
        for (const Panel* panel : { m_isCharacterMode ? &m_partPanel : &m_phasePanel, &m_costPanel, &m_valuePanel })   // 아래 카드마다 (첫 칸은 모드에 따라)
        {
            PageLayout::DrawCardWithHeader(renderer, panel->m_bounds, panel->m_eyebrow, panel->m_title);   // 카드 + 머리말
            if (panel->m_footer.empty()) continue;   // 안내 줄 없음
            PageLayout::DrawTableFooter(renderer, Core::RectF{ panel->m_bounds.m_left, panel->m_bounds.m_bottom - PageLayout::TABLE_FOOTER_HEIGHT,
                panel->m_bounds.m_right, panel->m_bounds.m_bottom }, panel->m_footer, std::wstring_view{});   // 카드 맨 아래 안내 줄
        }
    }

    // 통계 카드 5장 (값이 비어 있으면 "-")
    void InfusionCalculatorView::RenderStats(Core::Renderer& renderer) const
    {
        const std::array<Core::Color, INFUSION_STAT_COUNT> iconColors{ Theme::ACCENT_COLOR, Theme::SPARKLINE_UP_COLOR, Theme::TOTAL_TEXT_COLOR,
            Theme::HIGHLIGHT_TEXT_COLOR, Theme::CAUTION_TEXT_COLOR };   // 아이콘 색 (위상 · 확률 · 주입 · 골드 · 제어기)
        for (std::size_t index{}; index < INFUSION_STAT_COUNT; ++index)   // 카드마다
        {
            const InfusionStatText& stat{ m_stats[index] };   // 카드 글자
            std::wstring label{ stat.m_label.empty() ? std::wstring{ STAT_LABELS[index] } : stat.m_label };   // 이름 (비면 기본 이름)
            PageLayout::DrawStatCard(renderer, m_statBounds[index], PageLayout::StatCard{ std::wstring{ STAT_ICONS[index] }, iconColors[index], std::move(label),
                stat.m_value.empty() ? std::wstring{ NO_VALUE_TEXT } : stat.m_value, stat.m_sub, stat.m_isCaution ? Theme::CAUTION_TEXT_COLOR : Theme::MUTED_TEXT_COLOR });   // 카드 그리기
        }
    }

    // 화면 오른쪽 스크롤 막대 (내용이 창보다 길 때만)
    void InfusionCalculatorView::RenderScrollThumb(Core::Renderer& renderer) const
    {
        if (m_maxScroll <= 0.0f) return;   // 다 보임
        const float trackHeight{ std::max(0.0f, m_layoutArea.m_bottom - m_layoutArea.m_top - SCROLL_THUMB_MARGIN - SCROLL_THUMB_MARGIN) };   // 막대가 움직이는 높이
        const float viewRatio{ (m_layoutArea.m_bottom - m_layoutArea.m_top) / (m_layoutArea.m_bottom - m_layoutArea.m_top + m_maxScroll) };   // 보이는 비율
        const float thumbHeight{ std::min(trackHeight, std::max(SCROLL_THUMB_MIN_HEIGHT, trackHeight * viewRatio)) };   // 막대 높이
        const float thumbTop{ m_layoutArea.m_top + SCROLL_THUMB_MARGIN + (trackHeight - thumbHeight) * m_scrollOffset / m_maxScroll };   // 막대 위
        const float thumbRight{ m_layoutArea.m_right - SCROLL_THUMB_MARGIN };   // 막대 오른쪽
        renderer.FillRoundedRect(Core::RectF{ thumbRight - SCROLL_THUMB_WIDTH, thumbTop, thumbRight, thumbTop + thumbHeight }, SCROLL_THUMB_WIDTH * HALF, Theme::MUTED_TEXT_COLOR);   // 표 스크롤 막대와 같은 색
    }

    void InfusionCalculatorView::NotifyInputChanged()
    {
        if (m_isApplyingInput) return;   // 코드에서 채우는 중이면 알리지 않음
        if (const auto onInputChanged{ m_onInputChanged }) onInputChanged();   // 매니저에 알림 (콜백 안에서 다시 연결해도 안전하게 복사)
    }

    // 서포터면 스킬 위력 · 스킬 피해 자리에 지원 이름 상자를 보이고, 체크 상태는 종류 상자와 같게
    void InfusionCalculatorView::SyncSupporterBoxes()
    {
        const bool isSupporter{ m_supporterBox.IsChecked() };   // 서포터 여부
        for (std::size_t index{}; index < INFUSION_SUPPORT_BOX_COUNT; ++index)   // 지원 상자마다
        {
            m_supportBoxes[index]->SetChecked(m_kindBoxes[index]->IsChecked());   // 같은 체크 상태
            m_supportBoxes[index]->SetVisible(isSupporter);                        // 서포터면 지원 이름
            m_kindBoxes[index]->SetVisible(!isSupporter);                          // 아니면 딜러 이름
        }
    }

    void InfusionCalculatorView::RequestLookup()
    {
        m_nameBox.CommitComposition();   // 조합 중인 한글 마지막 글자까지 포함
        if (const auto onLookup{ m_onLookup }) onLookup(m_nameBox.GetText());   // 매니저에 이름 알림
    }
}
