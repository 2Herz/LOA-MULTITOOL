module LostArkMultiTool.Views.InfusionCalculatorView;  // 마력 주입 계산기 화면 모듈 구현 파일

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.Platform;  // 플랫폼 모듈 가져오기
import LostArkMultiTool.Core.Renderer;  // 렌더러 모듈 가져오기
import LostArkMultiTool.Views.FinderViewBase;   // 부품 묶음 · 프레임 전달 · 세로 스크롤 공통 바탕
import LostArkMultiTool.Views.PageLayout;   // 입력 줄 · 히어로 띠 · 카드 (공통 화면 틀)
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

        // ===== 입력칸 위 이름 =====
        enum class InfusionField : std::size_t   // 이름이 붙는 입력칸 (m_fieldLabelBounds 칸 번호)
        {
            FIELD_NAME,              // 캐릭터
            FIELD_GROUP,             // 부위 종류
            FIELD_PART,              // 부위 수
            FIELD_CURRENT,           // 현재 위상
            FIELD_EXP,               // 현재 경험치
            FIELD_TARGET,            // 목표 위상
            FIELD_KIND,              // 노릴 옵션
            FIELD_GRADE,             // 최소 등급
            FIELD_LINE,              // 줄 수
            FIELD_OWNED_RELIC,       // 보유 보구 제어기
            FIELD_OWNED_ACCESSORY,   // 보유 장신구 제어기
            FIELD_PHASE_TRANSMUTE,   // 위상만 올릴 때 변성
            FIELD_COUNT              // 이름 개수 (끝 표식)
        };
        constexpr std::array<std::wstring_view, static_cast<std::size_t>(InfusionField::FIELD_COUNT)> FIELD_TEXTS{   // 입력칸 위 이름 목록
            L"캐릭터", L"부위", L"부위 수", L"현재 위상", L"경험치", L"목표 위상", L"노릴 옵션", L"최소 등급", L"줄 수", L"보유 제어기 · 보구", L"보유 제어기 · 장신구", L"위상만 올릴 때 변성" };   // 이름 글자 (InfusionField 순서)

        // ===== 글자 =====
        constexpr std::wstring_view SUPPORTER_TEXT{ L"서포터 (지원 옵션)" };   // 서포터 체크
        constexpr std::array<std::wstring_view, 4> PHASE_TRANSMUTE_ITEMS{ L"안 씀", L"매번 1회", L"매번 2회", L"매번 3회" };   // 위상만 올릴 때 변성 (칸 번호 = 횟수)
        constexpr std::wstring_view TRANSMUTE_TEXT{ L"변성 사용 (최대 3회)" }; // 변성 체크
        constexpr std::wstring_view NAME_PLACEHOLDER{ L"캐릭터 이름" };        // 이름 칸 안내 글자
        constexpr std::wstring_view LOOKUP_TEXT{ L"조회" };                    // 조회 버튼
        constexpr std::wstring_view LOOKUP_BUSY_TEXT{ L"조회 중..." };         // 조회 중 버튼
        constexpr std::wstring_view CHARACTER_MODE_TEXT{ L"조회한 캐릭터 부위로 계산" };   // 캐릭터 기준 체크
        constexpr std::wstring_view LOOKUP_INITIAL_TEXT{ L"조회하면 성물 · 인장 · 장신구 6부위의 위상 · 지금 3줄을 불러와요. 조회 전에는 아래 수동 입력으로 계산해요." };   // 처음 상태 글자
        constexpr std::wstring_view PART_TITLE{ L"부위별 목표" };              // 부위 카드 기본 제목
        constexpr std::wstring_view REFRESH_TEXT{ L"시세 갱신" };              // 시세 갱신 버튼
        constexpr std::wstring_view REFRESH_BUSY_TEXT{ L"갱신 중..." };        // 시세 갱신 중 버튼
        constexpr std::wstring_view PART_PLACEHOLDER{ L"6" };                  // 부위 수 칸 안내 글자
        constexpr std::wstring_view PHASE_PLACEHOLDER{ L"1" };                 // 위상 칸 안내 글자
        constexpr std::wstring_view EXP_PLACEHOLDER{ L"0" };                   // 경험치 칸 안내 글자
        constexpr std::wstring_view TARGET_PLACEHOLDER{ L"11" };               // 목표 위상 칸 안내 글자
        constexpr std::wstring_view OWNED_PLACEHOLDER{ L"0" };                 // 보유 제어기 칸 안내 글자

        constexpr std::wstring_view PHASE_TITLE{ L"위상 구간" };                // 위상 카드 제목
        constexpr std::wstring_view COST_TITLE{ L"비용 · 기간" };               // 비용 카드 제목
        constexpr std::wstring_view VALUE_TITLE{ L"달성 시 수치" };             // 수치 카드 기본 제목

        // ===== 히어로 · KPI =====
        constexpr std::array<std::wstring_view, INFUSION_STAT_COUNT> STAT_LABELS{
            L"위상까지 (부위당)", L"옵션 성공 확률", L"옵션 평균 주입", L"총 골드", L"마력 제어기" };   // 기본 이름 (골드 · 제어기는 매니저가 부위 수를 붙여 바꿈)
        constexpr std::array<InfusionStat, INFUSION_STAT_COUNT - 1> KPI_ORDER{   // 히어로 띠 오른쪽 KPI 순서 (골드는 히어로)
            InfusionStat::STAT_PHASE, InfusionStat::STAT_CHANCE, InfusionStat::STAT_INFUSION, InfusionStat::STAT_CONTROLLER };   // 위상 · 확률 · 주입 · 제어기
        constexpr std::wstring_view NO_VALUE_TEXT{ L"-" };   // 값 없음

        // ===== 표 =====
        constexpr std::array<std::wstring_view, 7> PHASE_HEADERS{ L"구간", L"필요 경험치", L"주입 경험치", L"즉시 상승", L"평균", L"천장", L"누적 평균" };   // 위상 표 머리글
        // 열 너비 = 그 열에 나올 수 있는 가장 긴 글자(머리글 13 · 칸 14 DIP, 맑은 고딕) + 칸 여백 20 + 반올림 1 (카드가 더 넓으면 같은 비율로 늘어남)
        constexpr std::array<float, 7> PHASE_WEIGHTS{ 116.0f, 152.0f, 92.0f, 79.0f, 72.0f, 64.0f, 79.0f };   // 위상 표 ("이미 목표 위상" 94 · "20,000 (남은 19,000)" 130 · 머리글 70 · 57 · "4,009.0" 48 · "1,121" 40 · "누적 평균" 57)
        constexpr std::array<std::wstring_view, 3> COST_HEADERS{ L"항목", L"부위당", L"합계" };     // 비용 표 처음 머리글 (매니저가 값 열 머리글을 넘겨 다시 만듦)
        constexpr std::array<float, 3> COST_WEIGHTS{ 172.0f, 160.0f, 160.0f };                      // 비용 표 처음 열 너비 (수동과 같음)
        constexpr float COST_NAME_WEIGHT{ 172.0f };           // 비용 표 항목 열 ("마력 제어기 (거래 불가)" 굵게 151)
        constexpr float COST_VALUE_WEIGHT{ 160.0f };          // 비용 표 값 열: 수동 2열 ("평균 4,009.0번째 주입" 139)
        constexpr float COST_GROUP_VALUE_WEIGHT{ 116.0f };    // 비용 표 값 열: 캐릭터 3열 ("999,999,999 G" 굵게 95 · "659,590,497개" 94)
        constexpr std::size_t COST_MANUAL_VALUE_COUNT{ 2 };   // 수동 값 열 수 (부위당 · 합계)
        constexpr std::size_t COST_GROUP_VALUE_COUNT{ 3 };    // 캐릭터 값 열 수 (보구 · 장신구 · 합계)
        constexpr std::array<std::wstring_view, 9> PART_HEADERS{ L"선택", L"부위", L"위상", L"지금 마력 주입", L"목표", L"평균 주입", L"골드", L"마력핵", L"제어기" };   // 부위 표 머리글
        constexpr std::array<float, 9> PART_WEIGHTS{ 64.0f, 105.0f, 76.0f, 328.0f, 64.0f, 98.0f, 99.0f, 100.0f, 100.0f };   // 부위 표 (칩 "포함" 62 · "장신구 합 (6)" 84 · "10 → 11" 54 · 서포터 옵션 3줄 307 · 칩 "달성" 62 · "1,234.5만회" 76 · "1,234.5만 G" 77 · "9,999,999개" 78)
        constexpr float PART_WRAPPED_LINES_WEIGHT{ 124.0f };   // 지금 마력 주입 열: 한 칸에 세 줄로 나눌 때 ("스피지원 최하급" 103)
        constexpr std::wstring_view LINE_SEPARATOR_TEXT{ L" · " };   // 지금 3줄 글자의 구분 (세 줄로 나눌 때 줄바꿈으로 바꿈)
        constexpr std::wstring_view LINE_BREAK_TEXT{ L"\n" };        // 줄바꿈
        constexpr std::size_t PART_SELECT_COLUMN{ 0 };   // 부위 표 선택 열
        constexpr std::size_t PART_NAME_COLUMN{ 1 };     // 부위 표 이름 열
        constexpr std::size_t PART_LINES_COLUMN{ 3 };    // 부위 표 지금 3줄 열
        constexpr std::size_t PART_GOAL_COLUMN{ 4 };     // 부위 표 목표 열 (여기까지 왼쪽 정렬)
        constexpr std::size_t PART_GOLD_COLUMN{ 6 };     // 부위 표 골드 열
        constexpr std::array<std::wstring_view, 4> VALUE_HEADERS{ L"옵션", L"최소 등급", L"최상급", L"줄 합" };   // 수치 표 기본 머리글 (줄 합 열은 줄 수가 붙음)
        constexpr std::array<float, 4> VALUE_WEIGHTS{ 205.0f, 83.0f, 83.0f, 83.0f };                // 수치 표 ("위상 기본 효과 (기본 공격력)" 굵게 184 · "+10.70%" 굵게 59, 합 454 → 아래 안내 434도 카드 470에 들어감)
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
        constexpr float NAME_BOX_WIDTH{ 200.0f };           // 캐릭터 이름 칸 (12자 169 + 안쪽 여백 24)
        constexpr float LOOKUP_BUTTON_WIDTH{ 96.0f };       // 조회 버튼 ("조회 중..." 58)
        constexpr float CHARACTER_MODE_WIDTH{ 200.0f };     // 캐릭터 기준 체크 (상자 26 + 글자 169)
        constexpr float SUPPORTER_WIDTH{ 146.0f };          // 서포터 체크 (26 + 116)
        constexpr float GROUP_BOX_WIDTH{ 276.0f };          // 부위 종류 목록 ("장신구 (목걸이 · 귀걸이 · 반지 · 팔찌)" 234 + 여백 · 화살표 40)
        constexpr float PART_BOX_WIDTH{ 64.0f };            // 부위 수 칸
        constexpr float PHASE_BOX_WIDTH{ 72.0f };           // 위상 칸 (이름 "현재 위상" 57)
        constexpr float EXP_BOX_WIDTH{ 84.0f };             // 경험치 칸 ("18999" 39 + 24)
        constexpr float GRADE_BOX_WIDTH{ 192.0f };          // 최소 등급 목록 ("최하급 이상 (모든 등급)" 149 + 40)
        constexpr float LINE_BOX_WIDTH{ 100.0f };           // 줄 수 목록 ("2줄 이상" 55 + 40)
        constexpr float TRANSMUTE_WIDTH{ 160.0f };          // 변성 체크 (26 + 129)
        constexpr float PHASE_TRANSMUTE_WIDTH{ 126.0f };    // 위상용 변성 목록 (이름 "위상만 올릴 때 변성" 약 115)
        constexpr float OWNED_RELIC_WIDTH{ 112.0f };        // 보유 보구 제어기 칸 (이름 "보유 제어기 · 보구" 108)
        constexpr float OWNED_ACCESSORY_WIDTH{ 126.0f };    // 보유 장신구 제어기 칸 (이름 "보유 제어기 · 장신구" 121)
        constexpr std::array<float, INFUSION_KIND_BOX_COUNT> KIND_BOX_WIDTHS{ 88.0f, 88.0f, 102.0f, 128.0f, 88.0f, 102.0f, 102.0f };   // 옵션 체크 (26 + 글자, 확률표 순서: 스킬 위력 · 스킬 피해 · 기본 공격력 · 힘/민첩/지능 · 최대 마나 · 물리 · 마법 방어력)
        constexpr float SUPPORT_BOX_WIDTH{ 121.0f };        // 서포터 이름 체크 ("스킬 위력 지원" 26 + 94, 넷째 칸까지 넓어도 한 줄 합 838 ≤ 884)
        constexpr float REFRESH_BUTTON_WIDTH{ 96.0f };      // 시세 갱신 버튼 ("시세 갱신" 61)
        constexpr float MESSAGE_GAP{ 6.0f };                // 글자 줄 사이 간격 · 입력 줄과 바로 아래 글자 사이
        constexpr float MESSAGE_MIN_HEIGHT{ 20.0f };        // 글자 한 줄 최소 높이
        constexpr float INNER_GAP{ 8.0f };                  // 카드 안 줄 사이 간격
        constexpr float GRID_HEIGHT_ALLOWANCE{ 2.0f };      // 픽셀 맞춤 때문에 마지막 행이 빠지지 않게 두는 여유
        constexpr float WRAPPED_ROW_HEIGHT{ 64.0f };        // 지금 3줄을 세 줄로 나눴을 때 부위 표 행 높이 (한 줄 약 19 × 3 + 여백)
        constexpr float HALF{ 0.5f };                       // 절반
        constexpr std::size_t NAME_MAX_LENGTH{ 20 };        // 캐릭터 이름 최대 글자 수 (전투력 시뮬레이터와 같음)
        constexpr float TABLE_ROW_HEIGHT{ Theme::GRID_ROW_HEIGHT_COMPACT };   // 결과 표 행 높이 (행이 많아 낮은 행)

        constexpr Core::TextStyle MESSAGE_STYLE{ Theme::FONT_SIZE_SMALL, Core::FontWeight::NORMAL, Core::TextAlign::LEADING, Core::VerticalAlign::ALIGN_MIDDLE, Core::TextWrap::WORD_WRAP };   // 조회 상태 · 시세 · 입력 요약 (길면 줄바꿈)
        constexpr Core::TextStyle NOTICE_TEXT_STYLE{ Theme::FONT_SIZE_SMALL, Core::FontWeight::BOLD, Core::TextAlign::LEADING, Core::VerticalAlign::ALIGN_MIDDLE, Core::TextWrap::WORD_WRAP };   // 안내 · 경고 (길면 줄바꿈)

        // 숫자 칸: 0 ~ 9만
        [[nodiscard]] bool IsDigitCharacter(wchar_t character) noexcept
        {
            return character >= L'0' && character <= L'9';   // 숫자만 받음
        }

        // 머리글 · 비율 → 열 목록 (lastLeadingColumn까지 글자 열은 왼쪽, 그 뒤 숫자 열은 오른쪽)
        template <std::size_t Count>
        [[nodiscard]] std::vector<UI::GridColumn> MakeColumns(const std::array<std::wstring_view, Count>& headers, const std::array<float, Count>& weights, std::size_t lastLeadingColumn)   // 표를 만들 때 넘길 열
        {
            std::vector<UI::GridColumn> columns;   // 열 목록
            columns.reserve(Count);                // 열 수만큼 미리 확보
            for (std::size_t column{}; column < Count; ++column)   // 열마다
            {
                columns.push_back(UI::GridColumn{ std::wstring{ headers[column] }, weights[column], column <= lastLeadingColumn ? Core::TextAlign::LEADING : Core::TextAlign::TRAILING });   // 머리글 · 비율 · 정렬
            }
            return columns;   // 완성된 열 목록
        }

        // 열 너비 합 + 카드 테두리와 표 사이 = 글자가 잘리지 않는 카드 너비
        template <std::size_t Count>
        [[nodiscard]] constexpr float GetCardWidth(const std::array<float, Count>& weights) noexcept
        {
            float width{ PageLayout::GRID_CARD_INSET + PageLayout::GRID_CARD_INSET };   // 좌우 여백
            for (const float weight : weights) width += weight;                         // 열 너비
            return width;   // 필요한 카드 너비
        }

        // 지금 3줄 열을 세 줄로 나눈 부위 표 열 너비
        [[nodiscard]] constexpr std::array<float, 9> GetWrappedPartWeights() noexcept
        {
            std::array<float, 9> weights{ PART_WEIGHTS };                      // 원래 너비
            weights[PART_LINES_COLUMN] = PART_WRAPPED_LINES_WEIGHT;            // 3줄 열만 좁게
            return weights;   // 좁은 열 너비
        }

        constexpr std::array<float, 9> PART_WRAPPED_WEIGHTS{ GetWrappedPartWeights() };   // 부위 표 좁은 열 너비
        constexpr float PHASE_CARD_WIDTH{ GetCardWidth(PHASE_WEIGHTS) };                  // 위상 카드 (670)
        constexpr float PART_CARD_WIDTH{ GetCardWidth(PART_WEIGHTS) };                    // 부위 카드 (1050)
        constexpr float PART_WRAPPED_CARD_WIDTH{ GetCardWidth(PART_WRAPPED_WEIGHTS) };    // 부위 카드 최소 (846)
        constexpr float VALUE_CARD_WIDTH{ GetCardWidth(VALUE_WEIGHTS) };                  // 수치 카드 (470)
        constexpr float COST_CARD_WIDTH{ GetCardWidth(std::array{ COST_NAME_WEIGHT, COST_VALUE_WEIGHT * static_cast<float>(COST_MANUAL_VALUE_COUNT) }) };                // 비용 카드 (수동 508)
        constexpr float COST_GROUP_CARD_WIDTH{ GetCardWidth(std::array{ COST_NAME_WEIGHT, COST_GROUP_VALUE_WEIGHT * static_cast<float>(COST_GROUP_VALUE_COUNT) }) };   // 비용 카드 (캐릭터 536)

        // 표의 모든 행이 보이는 카드 높이 (제목 · 표 · 안내 줄)
        [[nodiscard]] float GetCardHeight(const UI::Grid& grid)
        {
            return PageLayout::CARD_HEADER_HEIGHT + grid.GetPreferredHeight() + GRID_HEIGHT_ALLOWANCE + PageLayout::TABLE_FOOTER_HEIGHT;   // 위에서부터 더하기
        }

        // 표 자리: 위쪽 top부터 아래 안내 줄 위까지
        [[nodiscard]] Core::RectF GetGridBounds(const Core::RectF& card, float top) noexcept
        {
            const float left{ card.m_left + PageLayout::GRID_CARD_INSET };   // 표 왼쪽
            return Core::RectF{ left, top, std::max(left, card.m_right - PageLayout::GRID_CARD_INSET), std::max(top, card.m_bottom - PageLayout::TABLE_FOOTER_HEIGHT) };   // 뒤집히지 않게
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
        : m_nameBox{ m_host.Emplace<UI::TextBox>(platform, std::wstring{ NAME_PLACEHOLDER }) }                                        // 캐릭터 이름 칸
        , m_lookupButton{ m_host.Emplace<UI::Button>(std::wstring{ LOOKUP_TEXT }, UI::ButtonStyle::BUTTON_PRIMARY, nullptr) }        // 조회
        , m_characterModeBox{ m_host.Emplace<UI::CheckBox>(std::wstring{ CHARACTER_MODE_TEXT }, [this](bool) { NotifyInputChanged(); }) }   // 캐릭터 기준 계산
        , m_supporterBox{ m_host.Emplace<UI::CheckBox>(std::wstring{ SUPPORTER_TEXT }, [this](bool)
            {
                SyncSupporterBoxes();   // 스킬 위력 · 스킬 피해 상자를 지원 이름으로 바꿔 보이기
                NotifyInputChanged();   // 매니저에 알림
            }) }
        , m_lookupStatusLabel{ m_host.Emplace<UI::Label>(std::wstring{ LOOKUP_INITIAL_TEXT }, MESSAGE_STYLE, Theme::MUTED_TEXT_COLOR) }   // 조회 상태
        , m_groupBox{ m_host.Emplace<UI::ComboBox>() }                                                                                // 부위 종류 목록
        , m_partBox{ m_host.Emplace<UI::TextBox>(platform, std::wstring{ PART_PLACEHOLDER }) }                                        // 부위 수 칸
        , m_currentBox{ m_host.Emplace<UI::TextBox>(platform, std::wstring{ PHASE_PLACEHOLDER }) }                                    // 현재 위상 칸
        , m_expBox{ m_host.Emplace<UI::TextBox>(platform, std::wstring{ EXP_PLACEHOLDER }) }                                          // 경험치 칸
        , m_targetBox{ m_host.Emplace<UI::TextBox>(platform, std::wstring{ TARGET_PLACEHOLDER }) }                                    // 목표 위상 칸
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
        , m_gradeBox{ m_host.Emplace<UI::ComboBox>() }                                                                                // 최소 등급 목록
        , m_lineBox{ m_host.Emplace<UI::ComboBox>() }                                                                                 // 줄 수 목록
        , m_transmuteBox{ m_host.Emplace<UI::CheckBox>(std::wstring{ TRANSMUTE_TEXT }, [this](bool) { NotifyInputChanged(); }) }     // 변성 사용
        , m_phaseTransmuteBox{ m_host.Emplace<UI::ComboBox>() }                                                                       // 위상만 올릴 때 변성
        , m_ownedBox{ m_host.Emplace<UI::TextBox>(platform, std::wstring{ OWNED_PLACEHOLDER }) }                                      // 보유 보구 제어기 칸
        , m_ownedAccessoryBox{ m_host.Emplace<UI::TextBox>(platform, std::wstring{ OWNED_PLACEHOLDER }) }                             // 보유 장신구 제어기 칸
        , m_lineBoxes{ EmplaceLineBoxes() }                                                                                          // 줄별 옵션 · 수치 목록
        , m_refreshButton{ m_host.Emplace<UI::Button>(std::wstring{ REFRESH_TEXT }, UI::ButtonStyle::BUTTON_SECONDARY, nullptr) }    // 시세 갱신
        , m_priceLabel{ m_host.Emplace<UI::Label>(std::wstring{}, MESSAGE_STYLE, Theme::MUTED_TEXT_COLOR) }                       // 마력핵 시세
        , m_summaryLabel{ m_host.Emplace<UI::Label>(std::wstring{}, MESSAGE_STYLE, Theme::MUTED_TEXT_COLOR) }                        // 입력 요약
        , m_noticeLabel{ m_host.Emplace<UI::Label>(std::wstring{}, NOTICE_TEXT_STYLE, Theme::MUTED_TEXT_COLOR) }                     // 안내 · 경고 한 줄
        , m_phaseGrid{ m_host.Emplace<UI::Grid>(platform, MakeColumns(PHASE_HEADERS, PHASE_WEIGHTS, PHASE_STEP_COLUMN), 0) }        // 위상 구간 표
        , m_costGrid{ m_host.Emplace<UI::Grid>(platform, MakeColumns(COST_HEADERS, COST_WEIGHTS, 0), 0) }                           // 비용 표 (항목 열 왼쪽 정렬)
        , m_valueGrid{ m_host.Emplace<UI::Grid>(platform, MakeColumns(VALUE_HEADERS, VALUE_WEIGHTS, 0), 0) }                        // 수치 표 (옵션 열 왼쪽 정렬)
        , m_partGrid{ m_host.Emplace<UI::Grid>(platform, MakeColumns(PART_HEADERS, PART_WEIGHTS, PART_GOAL_COLUMN), 0) }           // 부위 표 (선택 ~ 목표 열 왼쪽 정렬)
        , m_gradeGrid{ m_host.Emplace<UI::Grid>(platform, MakeGradeColumns(), 0) }                                                   // 등급 조합 표
        , m_phasePanel{ Core::RectF{}, std::wstring{ PHASE_TITLE }, std::wstring{} }                 // 위상 구간 카드
        , m_costPanel{ Core::RectF{}, std::wstring{ COST_TITLE }, std::wstring{} }                    // 비용 카드
        , m_valuePanel{ Core::RectF{}, std::wstring{ VALUE_TITLE }, std::wstring{} }                 // 수치 카드
        , m_partPanel{ Core::RectF{}, std::wstring{ PART_TITLE }, std::wstring{} }                    // 부위 카드
        , m_kindNames{ kindNames }         // 줄별 옵션 이름 (딜러)
        , m_supportNames{ supportNames }   // 줄별 옵션 이름 (서포터)
    {
        // 카드 밖 입력칸은 카드색 바탕
        for (UI::TextBox* box : { &m_nameBox, &m_partBox, &m_currentBox, &m_expBox, &m_targetBox, &m_ownedBox, &m_ownedAccessoryBox }) box->SetOnCard(false);   // 입력칸은 배경 위
        for (UI::ComboBox* box : { &m_groupBox, &m_gradeBox, &m_lineBox, &m_phaseTransmuteBox }) box->SetOnCard(false);   // 목록도 배경 위

        // 목록 항목 채우기
        m_groupBox.SetItems(MakeItems(GROUP_ITEMS));   // 보구 · 장신구
        m_gradeBox.SetItems(MakeItems(GRADE_ITEMS));   // 최상급 ~ 최하급 이상
        m_lineBox.SetItems(MakeItems(LINE_ITEMS));     // 1 · 2 · 3줄
        m_phaseTransmuteBox.SetItems(MakeItems(PHASE_TRANSMUTE_ITEMS));   // 안 씀 ~ 매번 3회
        m_groupBox.SetOnSelectionChanged([this]   // 부위 종류가 바뀌면
        {
            if (m_isApplyingInput) return;   // 코드에서 채우는 중이면 무시
            if (const auto onGroupChanged{ m_onGroupChanged }) onGroupChanged();   // 매니저가 부위 수 기본값을 바꿈
            NotifyInputChanged();   // 입력 변경 알림
        });
        m_gradeBox.SetOnSelectionChanged([this] { NotifyInputChanged(); });   // 최소 등급 변경 알림
        m_lineBox.SetOnSelectionChanged([this] { NotifyInputChanged(); });    // 줄 수 변경 알림
        m_phaseTransmuteBox.SetOnSelectionChanged([this] { NotifyInputChanged(); });   // 위상용 변성 변경 알림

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

        SetupLines();           // 줄별 기댓값 목록
        SetupCombination();     // 등급 조합 표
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
        InvalidateLayout();   // 줄 수에 맞춰 다시 배치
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
        InvalidateLayout();                      // 아래 카드 비율이 바뀌니 다시 배치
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
        input.m_phaseTransmuteIndex = m_phaseTransmuteBox.GetSelectedIndex().value_or(0);   // 위상만 올릴 때 변성 (선택 없으면 안 씀)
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
        m_phaseTransmuteBox.SetSelectedIndex(input.m_phaseTransmuteIndex);   // 위상만 올릴 때 변성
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
        m_priceLabel.SetColor(isMissing ? Theme::CAUTION_TEXT_COLOR : Theme::MUTED_TEXT_COLOR);   // 시세가 없으면 주의 색
        InvalidateLayout();   // 줄 수에 맞춰 다시 배치
    }

    void InfusionCalculatorView::SetRefreshBusy(bool isBusy)
    {
        m_refreshButton.SetEnabled(!isBusy);   // 갱신 중에는 잠금
        m_refreshButton.SetText(std::wstring{ isBusy ? REFRESH_BUSY_TEXT : REFRESH_TEXT });   // 갱신 중이면 "갱신 중..."
    }

    void InfusionCalculatorView::SetSetupSummary(std::wstring text)
    {
        m_summaryLabel.SetText(std::move(text));   // 입력 요약 줄
        InvalidateLayout();   // 줄 수에 맞춰 다시 배치
    }

    void InfusionCalculatorView::ShowStats(const std::array<InfusionStatText, INFUSION_STAT_COUNT>& stats)
    {
        m_stats = stats;   // 히어로 · KPI 글자 (그릴 때 사용, 이름이 비면 기본 이름)
    }

    void InfusionCalculatorView::SetNotice(std::wstring text, bool isWarning)
    {
        m_noticeLabel.SetText(std::move(text));                                                   // 안내 · 경고 글자
        m_noticeLabel.SetColor(isWarning ? Theme::CAUTION_TEXT_COLOR : Theme::MUTED_TEXT_COLOR);  // 경고면 주의 색
        InvalidateLayout();   // 줄 수에 맞춰 다시 배치
    }

    // 위상 구간 표 다시 채우기 (합계 행 = 굵게 · 강조 바탕)
    void InfusionCalculatorView::ShowPhaseRows(const std::vector<InfusionPhaseRow>& rows, std::wstring footer)
    {
        m_phasePanel.m_footer = std::move(footer);   // 아래 안내 줄
        m_phaseGrid.SetRowCount(rows.size());        // 행 수
        InvalidateLayout();   // 행 수에 맞춰 카드 높이 다시 계산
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
                m_phaseGrid.SetCellStyle(row, column, UI::GridCellStyle{ phase.m_isTotal ? Theme::HIGHLIGHT_BACK_COLOR : Theme::CELL_BACK_COLOR, textColor,   // 합계 행은 강조 바탕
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
        for (const std::wstring& header : valueHeaders) columns.push_back(UI::GridColumn{ header, valueWeight, Core::TextAlign::TRAILING });   // 값 열
        const std::size_t columnCount{ columns.size() };   // 열 수
        m_costGrid.SetColumns(std::move(columns));         // 열 다시 만들기 (칸은 아래에서 다시 채움)

        m_costGrid.SetRowCount(rows.size());   // 행 수
        InvalidateLayout();   // 행 수에 맞춰 카드 높이 다시 계산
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
        m_partRows = rows;                          // 행 보관 (너비에 따라 한 줄 · 세 줄로 채움)
        m_isPartDirty = true;                       // 다음 배치에서 다시 채움
        InvalidateLayout();   // 행 수에 맞춰 카드 높이 다시 계산
    }

    // 부위 표 채우기: 넓으면 지금 3줄을 한 줄로, 좁으면 한 칸에 세 줄로 (내용 · 모양이 바뀌었을 때만 → 스크롤로 다시 배치할 때는 그대로)
    void InfusionCalculatorView::FillPartGrid(bool isWrapped)
    {
        const bool isShapeChanged{ m_partWrapState != isWrapped };   // 열 모양이 바뀌는지 (처음 포함)
        if (!isShapeChanged && !m_isPartDirty) return;               // 바뀐 게 없음
        m_isPartDirty = false;                      // 채웠음
        const std::vector<InfusionPartRow>& rows{ m_partRows };   // 보관한 행
        if (isShapeChanged)   // 모양이 바뀔 때만 (열을 다시 만들면 고른 행이 풀림)
        {
            m_partWrapState = isWrapped;   // 채운 모양 기억
            m_partGrid.SetColumns(MakeColumns(PART_HEADERS, isWrapped ? PART_WRAPPED_WEIGHTS : PART_WEIGHTS, PART_GOAL_COLUMN));   // 열 너비
            m_partGrid.SetRowHeight(isWrapped ? WRAPPED_ROW_HEIGHT : TABLE_ROW_HEIGHT);   // 줄 수에 맞는 행 높이
        }
        m_partGrid.SetRowCount(rows.size());        // 행 수
        for (std::size_t row{}; row < rows.size(); ++row)   // 행마다
        {
            const InfusionPartRow& part{ rows[row] };   // 행 내용
            std::wstring lines{ part.m_lines };   // 지금 3줄 글자
            for (std::size_t at{ lines.find(LINE_SEPARATOR_TEXT) }; isWrapped && at != std::wstring::npos; at = lines.find(LINE_SEPARATOR_TEXT, at)) lines.replace(at, LINE_SEPARATOR_TEXT.size(), LINE_BREAK_TEXT);   // 구분 글자를 줄바꿈으로
            const std::array<const std::wstring*, PART_HEADERS.size()> texts{ &part.m_select, &part.m_name, &part.m_phase, &lines, &part.m_goal,   // 선택 · 부위 · 위상 · 지금 3줄 · 목표
                &part.m_mean, &part.m_gold, &part.m_cores, &part.m_controllers };   // 열 순서 글자
            const Core::Color& backColor{ part.m_isTotal ? Theme::HIGHLIGHT_BACK_COLOR : Theme::CELL_BACK_COLOR };   // 바탕 (합계 행은 강조)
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
        InvalidateLayout();   // 행 수에 맞춰 카드 높이 다시 계산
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

    void InfusionCalculatorView::Render(Core::Renderer& renderer, const Core::RectF& contentArea)
    {
        m_measureRenderer = &renderer;   // 배치하는 동안 글자 높이를 잴 렌더러
        LayoutPage(contentArea);         // 크기 · 내용이 바뀌었으면 다시 배치
        m_measureRenderer = nullptr;     // 배치가 끝나면 비움

        RenderFieldLabels(renderer);     // 입력칸 위 이름
        RenderHero(renderer);            // 히어로 띠
        RenderPanels(renderer);          // 카드 · 제목 · 안내 줄
        RenderLines(renderer);           // 줄별 기댓값 카드
        RenderCombination(renderer);     // 등급 조합 카드
        m_host.Render(renderer);         // 부품 (펼친 목록은 맨 위)
        RenderScrollThumb(renderer);     // 화면 스크롤 막대 (내용이 창보다 길 때만)
    }

    // 입력 줄 → 히어로 띠 → 줄별 기댓값 → 입력 요약 · 안내 줄 → 표 카드 → 등급 조합
    float InfusionCalculatorView::PlacePage(Core::RectF area, [[maybe_unused]] float viewHeight)
    {
        PlaceInputs(area);   // 입력 줄
        m_heroBounds = PageLayout::TakeTop(area, PageLayout::HERO_BAND_HEIGHT);   // 히어로 띠
        PlaceLines(area);         // 줄별 기댓값
        PlaceMessages(area);      // 입력 요약 · 안내
        const float bodyBottom{ PlaceBody(area) };   // 표 카드
        return PlaceCombination(Core::RectF{ area.m_left, bodyBottom + PageLayout::CARD_GAP, area.m_right, area.m_bottom });   // 그 아래 등급 조합
    }

    // 캐릭터 줄 · 조회 상태 → 목표 입력
    void InfusionCalculatorView::PlaceInputs(Core::RectF& area)
    {
        constexpr std::array<PageLayout::FieldSize, 4> CHARACTER_FIELDS{ { { NAME_BOX_WIDTH, 0.0f }, { LOOKUP_BUTTON_WIDTH, 0.0f }, { CHARACTER_MODE_WIDTH, 0.0f }, { SUPPORTER_WIDTH, 0.0f } } };   // 캐릭터 줄 (합 678)
        const std::vector<PageLayout::FieldLabel> slots{ PageLayout::LayoutFieldRow(area, CHARACTER_FIELDS) };   // 자리 계산
        const std::array<UI::Control*, CHARACTER_FIELDS.size()> controls{ &m_nameBox, &m_lookupButton, &m_characterModeBox, &m_supporterBox };   // 놓는 순서
        for (std::size_t index{}; index < controls.size() && index < slots.size(); ++index) controls[index]->SetBounds(slots[index].m_controlBounds);   // 부품 놓기
        m_fieldLabelBounds[static_cast<std::size_t>(InfusionField::FIELD_NAME)] = slots.front().m_labelBounds;   // "캐릭터"

        // 조회 상태: 캐릭터 줄 바로 아래 전체 너비 (가장 긴 상태 825 → 본문 884에 한 줄, 오류가 더 길면 줄바꿈)
        area.m_top -= PageLayout::CARD_GAP - MESSAGE_GAP;   // 줄 간격을 좁힘
        m_lookupStatusLabel.SetBounds(PageLayout::TakeTop(area, GetTextHeight(m_lookupStatusLabel, area.GetWidth())));   // 조회 상태
        PlaceGoalFields(area);   // 목표 입력
    }

    // 부위 · 위상 목표 / 노릴 옵션 / 등급 · 줄 수 · 변성 · 보유 제어기 (넓으면 첫 줄과 마지막 줄을 한 줄로)
    void InfusionCalculatorView::PlaceGoalFields(Core::RectF& area)
    {
        struct Item   // 놓을 입력칸 하나
        {
            UI::Control* m_control;                  // 부품
            float m_width;                           // 너비
            std::optional<InfusionField> m_field;    // 위에 붙일 이름 (체크 상자는 없음)
        };
        const std::array<Item, 5> goalItems{ { { &m_groupBox, GROUP_BOX_WIDTH, InfusionField::FIELD_GROUP }, { &m_partBox, PART_BOX_WIDTH, InfusionField::FIELD_PART },   // 부위 종류 · 부위 수
            { &m_currentBox, PHASE_BOX_WIDTH, InfusionField::FIELD_CURRENT }, { &m_expBox, EXP_BOX_WIDTH, InfusionField::FIELD_EXP }, { &m_targetBox, PHASE_BOX_WIDTH, InfusionField::FIELD_TARGET } } };   // 목표 줄 (합 616)
        const std::array<Item, 6> optionItems{ { { &m_gradeBox, GRADE_BOX_WIDTH, InfusionField::FIELD_GRADE }, { &m_lineBox, LINE_BOX_WIDTH, InfusionField::FIELD_LINE }, { &m_transmuteBox, TRANSMUTE_WIDTH, std::nullopt },   // 최소 등급 · 줄 수 · 변성
            { &m_phaseTransmuteBox, PHASE_TRANSMUTE_WIDTH, InfusionField::FIELD_PHASE_TRANSMUTE },   // 위상만 올릴 때 변성
            { &m_ownedBox, OWNED_RELIC_WIDTH, InfusionField::FIELD_OWNED_RELIC }, { &m_ownedAccessoryBox, OWNED_ACCESSORY_WIDTH, InfusionField::FIELD_OWNED_ACCESSORY } } };   // 옵션 · 보유 줄 (합 876 ≤ 884)

        const auto placeItems{ [this, &area](std::span<const Item> items)   // 입력칸 묶음을 한 줄로 놓는 람다
        {
            std::vector<PageLayout::FieldSize> sizes;   // 칸 너비
            sizes.reserve(items.size());                // 칸 수만큼
            for (const Item& item : items) sizes.push_back(PageLayout::FieldSize{ item.m_width, 0.0f });   // 고정 너비
            const std::vector<PageLayout::FieldLabel> slots{ PageLayout::LayoutFieldRow(area, sizes) };     // 자리 계산
            for (std::size_t index{}; index < items.size() && index < slots.size(); ++index)   // 칸마다
            {
                items[index].m_control->SetBounds(slots[index].m_controlBounds);   // 부품
                if (items[index].m_field.has_value()) m_fieldLabelBounds[static_cast<std::size_t>(*items[index].m_field)] = slots[index].m_labelBounds;   // 이름 자리
            }
        } };

        float singleRowWidth{ -PageLayout::FIELD_GAP };   // 두 묶음을 한 줄에 놓을 때 너비 (칸 사이 간격은 칸 수보다 하나 적음)
        for (const std::span<const Item> items : { std::span<const Item>{ goalItems }, std::span<const Item>{ optionItems } })   // 묶음마다
        {
            for (const Item& item : items) singleRowWidth += item.m_width + PageLayout::FIELD_GAP;   // 칸 + 간격
        }
        if (singleRowWidth <= area.GetWidth())   // 한 줄에 다 들어감
        {
            std::vector<Item> allItems(goalItems.begin(), goalItems.end());                 // 목표 묶음
            allItems.insert(allItems.end(), optionItems.begin(), optionItems.end());        // + 옵션 · 보유 묶음
            placeItems(allItems);   // 한 줄
            PlaceKindBoxes(area);   // 노릴 옵션
            return;                 // 끝
        }
        placeItems(goalItems);     // 목표 줄
        PlaceKindBoxes(area);      // 노릴 옵션 줄
        placeItems(optionItems);   // 옵션 · 보유 줄
    }

    // 노릴 옵션 체크: 이름 줄 아래 왼쪽부터, 넘치면 다음 줄 (지원 이름 상자는 같은 자리에 겹쳐 두고 하나만 보임)
    void InfusionCalculatorView::PlaceKindBoxes(Core::RectF& area)
    {
        const bool isSupporter{ m_supporterBox.IsChecked() };   // 서포터면 앞 두 상자가 넓음
        const float labelBottom{ area.m_top + PageLayout::FIELD_LABEL_HEIGHT };   // 이름 줄 아래
        m_fieldLabelBounds[static_cast<std::size_t>(InfusionField::FIELD_KIND)] = Core::RectF{ area.m_left, area.m_top, area.m_right, labelBottom };   // "노릴 옵션"
        float left{ area.m_left };     // 다음 상자 왼쪽
        float rowTop{ labelBottom };   // 지금 줄 위
        for (std::size_t index{}; index < INFUSION_KIND_BOX_COUNT; ++index)   // 상자마다
        {
            const float width{ isSupporter && index < INFUSION_SUPPORT_BOX_COUNT ? SUPPORT_BOX_WIDTH : KIND_BOX_WIDTHS[index] };   // 상자 너비
            if (left > area.m_left && left + width > area.m_right)   // 남은 자리에 안 들어가면
            {
                left = area.m_left;                    // 줄 처음
                rowTop += PageLayout::CONTROL_HEIGHT;  // 다음 줄
            }
            const Core::RectF bounds{ left, rowTop, std::min(left + width, area.m_right), rowTop + PageLayout::CONTROL_HEIGHT };   // 상자 자리
            m_kindBoxes[index]->SetBounds(bounds);   // 딜러 이름 상자
            if (index < INFUSION_SUPPORT_BOX_COUNT) m_supportBoxes[index]->SetBounds(bounds);   // 지원 이름 상자도 같은 자리
            left += width + PageLayout::FIELD_GAP;   // 다음 상자
        }
        area.m_top = rowTop + PageLayout::CONTROL_HEIGHT + MESSAGE_GAP;   // 다음 줄 위 (체크 상자는 위아래가 비어 있어 간격을 좁힘)
    }

    // 히어로 아래: 입력 요약 (회색) · 안내 · 경고 (굵게)
    void InfusionCalculatorView::PlaceMessages(Core::RectF& area)
    {
        const float width{ area.GetWidth() };   // 본문 너비
        m_summaryLabel.SetBounds(PageLayout::TakeTop(area, GetTextHeight(m_summaryLabel, width), MESSAGE_GAP));   // 입력 요약
        m_noticeLabel.SetBounds(PageLayout::TakeTop(area, GetTextHeight(m_noticeLabel, width)));                  // 안내 · 경고
    }

    // 여러 줄 글자가 다 들어가는 높이 (빈 글자도 한 줄 자리는 둠 → 글자가 생길 때 화면이 덜 움직임)
    float InfusionCalculatorView::GetTextHeight(const UI::Label& label, float width) const
    {
        if (label.GetText().empty()) return MESSAGE_MIN_HEIGHT;   // 빈 글자
        return std::max(MESSAGE_MIN_HEIGHT, std::ceil(label.MeasureHeight(*m_measureRenderer, width)));   // 줄 수에 맞는 높이
    }

    // 표 카드 (비용이 늘 먼저): 넓으면 비용 | 첫 표 + 수치, 중간이면 비용 | 수치 아래 첫 표, 좁으면 비용 → 첫 표 → 수치 → 아래 끝
    float InfusionCalculatorView::PlaceBody(const Core::RectF& area)
    {
        const float width{ area.GetWidth() };   // 본문 너비
        Panel& mainPanel{ m_isCharacterMode ? m_partPanel : m_phasePanel };   // 첫 표 카드
        UI::Grid& mainGrid{ m_isCharacterMode ? m_partGrid : m_phaseGrid };   // 첫 표
        const float mainWidth{ m_isCharacterMode ? PART_WRAPPED_CARD_WIDTH : PHASE_CARD_WIDTH };   // 첫 표 카드에 필요한 너비
        const float costWidth{ m_isCharacterMode ? COST_GROUP_CARD_WIDTH : COST_CARD_WIDTH };      // 비용 카드에 필요한 너비
        const bool isWide{ width >= costWidth + PageLayout::CARD_GAP + mainWidth };                // 비용 옆에 첫 표가 들어가는지
        const bool isMiddle{ !isWide && width >= costWidth + PageLayout::CARD_GAP + VALUE_CARD_WIDTH };   // 비용 옆에 수치가 들어가는지

        // 비용 | 오른쪽 열 (필요한 너비 비율로 나눔)
        const std::array<float, 2> weights{ costWidth, isWide ? mainWidth : VALUE_CARD_WIDTH };   // 두 열 비율
        const std::vector<Core::RectF> columns{ isWide || isMiddle ? PageLayout::SplitColumns(area, weights.size(), PageLayout::CARD_GAP, weights) : std::vector<Core::RectF>{ area, area } };   // 쌓을 때는 둘 다 전체 너비
        const Core::RectF& costColumn{ columns.front() };   // 비용 열
        const Core::RectF& sideColumn{ columns.back() };    // 오른쪽 열

        const float mainCardWidth{ isWide ? sideColumn.GetWidth() : width };             // 첫 표 카드 너비
        if (m_isCharacterMode) FillPartGrid(mainCardWidth < PART_CARD_WIDTH);            // 3줄이 한 줄에 안 들어가면 세 줄로 (행 높이가 바뀌니 먼저)
        const float mainHeight{ GetCardHeight(mainGrid) };       // 첫 표 카드 높이
        const float valueHeight{ GetCardHeight(m_valueGrid) };   // 수치 카드 높이
        const float costHeight{ GetCardHeight(m_costGrid) + GetTextHeight(m_priceLabel, costColumn.GetWidth() - PageLayout::CARD_PADDING - PageLayout::CARD_PADDING) + INNER_GAP };   // 비용 카드 높이 (시세 줄 포함)
        const float costBottom{ area.m_top + costHeight };       // 비용 카드 아래

        PlaceCostCard(Core::RectF{ costColumn.m_left, area.m_top, costColumn.m_right, costBottom });   // 비용은 늘 왼쪽 위
        if (isWide)   // 비용 | 첫 표 + 수치
        {
            const float mainBottom{ area.m_top + mainHeight };                  // 첫 표 아래
            const float valueTop{ mainBottom + PageLayout::CARD_GAP };          // 수치 위
            PlaceTableCard(mainPanel, mainGrid, Core::RectF{ sideColumn.m_left, area.m_top, sideColumn.m_right, mainBottom });          // 첫 표
            PlaceTableCard(m_valuePanel, m_valueGrid, Core::RectF{ sideColumn.m_left, valueTop, sideColumn.m_right, valueTop + valueHeight });   // 수치
            return std::max(costBottom, valueTop + valueHeight);   // 더 긴 쪽
        }
        if (isMiddle)   // 비용 | 수치, 그 아래 첫 표
        {
            PlaceTableCard(m_valuePanel, m_valueGrid, Core::RectF{ sideColumn.m_left, area.m_top, sideColumn.m_right, area.m_top + valueHeight });   // 수치
            const float mainTop{ std::max(costBottom, area.m_top + valueHeight) + PageLayout::CARD_GAP };   // 첫 표 위
            PlaceTableCard(mainPanel, mainGrid, Core::RectF{ area.m_left, mainTop, area.m_right, mainTop + mainHeight });   // 첫 표
            return mainTop + mainHeight;   // 첫 표 아래
        }
        const float mainTop{ costBottom + PageLayout::CARD_GAP };            // 첫 표 위
        const float valueTop{ mainTop + mainHeight + PageLayout::CARD_GAP };   // 수치 위
        PlaceTableCard(mainPanel, mainGrid, Core::RectF{ area.m_left, mainTop, area.m_right, mainTop + mainHeight });              // 첫 표
        PlaceTableCard(m_valuePanel, m_valueGrid, Core::RectF{ area.m_left, valueTop, area.m_right, valueTop + valueHeight });     // 수치
        return valueTop + valueHeight;   // 수치 아래
    }

    // 비용 카드: 제목 오른쪽 [시세 갱신] / 마력핵 시세 / 표
    void InfusionCalculatorView::PlaceCostCard(const Core::RectF& bounds)
    {
        m_costPanel.m_bounds = bounds;   // 카드 영역 기억
        const float left{ bounds.m_left + PageLayout::CARD_PADDING };                        // 안쪽 왼쪽
        const float right{ std::max(left, bounds.m_right - PageLayout::CARD_PADDING) };      // 안쪽 오른쪽
        const float buttonTop{ bounds.m_top + (PageLayout::CARD_HEADER_HEIGHT - PageLayout::CONTROL_HEIGHT) * HALF };   // 버튼 위 (제목 줄 세로 가운데)
        m_refreshButton.SetBounds(Core::RectF{ right - REFRESH_BUTTON_WIDTH, buttonTop, right, buttonTop + PageLayout::CONTROL_HEIGHT });   // [시세 갱신]
        const float priceTop{ bounds.m_top + PageLayout::CARD_HEADER_HEIGHT };               // 시세 줄 위
        const float priceBottom{ priceTop + GetTextHeight(m_priceLabel, right - left) };     // 시세 줄 아래
        m_priceLabel.SetBounds(Core::RectF{ left, priceTop, right, priceBottom });           // 마력핵 시세
        m_costGrid.SetBounds(GetGridBounds(bounds, priceBottom + INNER_GAP));                // 비용 표
    }

    // 표만 있는 카드
    void InfusionCalculatorView::PlaceTableCard(Panel& panel, UI::Grid& grid, const Core::RectF& bounds) const
    {
        panel.m_bounds = bounds;   // 카드 영역 기억
        grid.SetBounds(GetGridBounds(bounds, bounds.m_top + PageLayout::CARD_HEADER_HEIGHT));   // 제목 아래부터 안내 줄 위까지
    }

    // 입력칸 위 이름
    void InfusionCalculatorView::RenderFieldLabels(Core::Renderer& renderer) const
    {
        static_assert(FIELD_TEXTS.size() == FIELD_LABEL_COUNT, "이름 글자 수 = 이름 자리 수");   // 목록이 어긋나면 컴파일에서 막음
        for (std::size_t index{}; index < FIELD_TEXTS.size(); ++index) PageLayout::DrawFieldLabel(renderer, m_fieldLabelBounds[index], FIELD_TEXTS[index]);   // 이름마다
    }

    // 히어로 = 총 골드, KPI = 위상 · 확률 · 주입 · 제어기 (값이 비어 있으면 "-")
    void InfusionCalculatorView::RenderHero(Core::Renderer& renderer) const
    {
        const auto getLabel{ [this](std::size_t index) { return m_stats[index].m_label.empty() ? std::wstring{ STAT_LABELS[index] } : m_stats[index].m_label; } };   // 이름 (비면 기본 이름)
        const auto getValue{ [this](std::size_t index) { return m_stats[index].m_value.empty() ? std::wstring{ NO_VALUE_TEXT } : m_stats[index].m_value; } };         // 값 (비면 "-")
        constexpr std::size_t GOLD_INDEX{ static_cast<std::size_t>(InfusionStat::STAT_GOLD) };   // 골드 번호
        const PageLayout::HeroCard hero{ getLabel(GOLD_INDEX), getValue(GOLD_INDEX), m_stats[GOLD_INDEX].m_sub,   // 이름 · 값 · 설명
            m_stats[GOLD_INDEX].m_isCaution ? Theme::CAUTION_TEXT_COLOR : Theme::HIGHLIGHT_TEXT_COLOR };   // 총 골드 (시세가 없으면 주의 색)

        std::array<PageLayout::KpiItem, KPI_ORDER.size()> items{};   // KPI 네 칸
        for (std::size_t item{}; item < items.size(); ++item)        // 칸마다
        {
            const std::size_t index{ static_cast<std::size_t>(KPI_ORDER[item]) };   // 숫자 번호
            items[item] = PageLayout::KpiItem{ getLabel(index), getValue(index), m_stats[index].m_sub, m_stats[index].m_isCaution ? Theme::CAUTION_TEXT_COLOR : Theme::MUTED_TEXT_COLOR };   // 이름 · 값 · 설명
        }
        PageLayout::DrawHeroBand(renderer, m_heroBounds, hero, items);   // 띠 그리기
    }

    // 카드: 바탕 · 제목 · 표 아래 안내 줄
    void InfusionCalculatorView::RenderPanels(Core::Renderer& renderer) const
    {
        for (const Panel* panel : { &m_costPanel, m_isCharacterMode ? &m_partPanel : &m_phasePanel, &m_valuePanel })   // 카드마다 (둘째는 모드에 따라)
        {
            PageLayout::DrawCard(renderer, panel->m_bounds);   // 바탕
            static_cast<void>(PageLayout::DrawCardTitle(renderer, panel->m_bounds, panel->m_title, std::wstring_view{}, panel == &m_costPanel ? REFRESH_BUTTON_WIDTH + INNER_GAP : 0.0f));   // 제목 (비용 카드는 버튼 자리를 비움)
            if (panel->m_footer.empty()) continue;   // 안내 줄 없음
            PageLayout::DrawTableFooter(renderer, Core::RectF{ panel->m_bounds.m_left, panel->m_bounds.m_bottom - PageLayout::TABLE_FOOTER_HEIGHT,
                panel->m_bounds.m_right, panel->m_bounds.m_bottom }, panel->m_footer, std::wstring_view{});   // 카드 맨 아래 안내 줄
        }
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
        SyncLineKinds();      // 줄별 기댓값의 옵션 이름도 같은 역할로
        InvalidateLayout();   // 지원 이름이 길어 상자 너비가 달라짐
    }

    void InfusionCalculatorView::RequestLookup()
    {
        m_nameBox.CommitComposition();   // 조합 중인 한글 마지막 글자까지 포함
        if (const auto onLookup{ m_onLookup }) onLookup(m_nameBox.GetText());   // 매니저에 이름 알림
    }
}
