module LostArkMultiTool.Views.CombatSimulatorView;  // 전투력 시뮬레이터 화면 모듈 구현 파일

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.Platform;  // 플랫폼 모듈 가져오기
import LostArkMultiTool.Core.Renderer;  // 렌더러 모듈 가져오기
import LostArkMultiTool.Views.FinderViewBase;  // 부품 묶음 · 프레임 전달 · 세로 스크롤 공통 바탕 가져오기
import LostArkMultiTool.Views.PageLayout;  // 공통 화면 틀 (입력 줄 · 히어로 띠 · 카드) 가져오기
import LostArkMultiTool.Views.Theme;  // 테마(색 · 글꼴 크기) 모듈 가져오기
import LostArkMultiTool.Views.UI.Button;  // 버튼 부품 가져오기
import LostArkMultiTool.Views.UI.ComboBox;  // 선택 상자 부품 가져오기
import LostArkMultiTool.Views.UI.ControlHost;  // 부품 호스트 가져오기
import LostArkMultiTool.Views.UI.Grid;  // 표 부품 가져오기
import LostArkMultiTool.Views.UI.Label;  // 글자 상자 부품 가져오기
import LostArkMultiTool.Views.UI.TextBox;  // 입력 상자 부품 가져오기

namespace LostArkMultiTool::Views  // 화면 네임스페이스 시작
{
    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        // ===== 장비 표 =====
        constexpr std::size_t GEAR_COLUMN_COUNT{ static_cast<std::size_t>(CombatGearColumn::COLUMN_COUNT) };  // 장비 표 열 개수
        constexpr std::array<std::wstring_view, GEAR_COLUMN_COUNT> GEAR_HEADERS{  // 장비 표 머리글
            L"부위", L"아이템", L"슬롯 재련", L"현재 위상", L"목표", L"연마" };   // 2부 열 이름 (CombatGearColumn 쓰임새와 같은 순서, 목표 = 위 8행은 재련 · 나머지는 위상)
        // 열 너비 = 맑은 고딕으로 잰 가장 긴 글자(머리글 13 · 칸 14) + 칸 여백 20 (DIP, 카드가 더 넓으면 같은 비율로 늘어남)
        constexpr std::array<float, GEAR_COLUMN_COUNT> GEAR_WEIGHTS{ 64.0f, 284.0f, 78.0f, 78.0f, 64.0f, 64.0f };  // 부위 "목걸이" 42 · 아이템 "운명의 전율 계승된 잔혹한 파괴의 할버드" 263 · 머리글 "슬롯 재련" 57 · "10단계" 43

        // ===== 보석 표 =====
        constexpr std::size_t GEM_COLUMN_COUNT{ static_cast<std::size_t>(CombatGemColumn::COLUMN_COUNT) };  // 보석 표 열 개수
        constexpr std::array<std::wstring_view, GEM_COLUMN_COUNT> GEM_HEADERS{ L"슬롯", L"보석", L"현재 레벨", L"목표 레벨" };  // 보석 표 머리글
        constexpr std::array<float, GEM_COLUMN_COUNT> GEM_WEIGHTS{ 48.0f, 50.0f, 78.0f, 78.0f };  // 보석 표 열 너비 (머리글 "슬롯" 26 · "현재 레벨" 57 + 여백 20, 합 254 ≤ 오른쪽 열 최소 300의 표 284)

        // ===== 목록형 카드 표 (항목 / 현재 / 목표) =====
        constexpr std::size_t CARD_COUNT{ static_cast<std::size_t>(CombatCard::CARD_COUNT) };  // 목록형 카드 개수
        constexpr std::size_t LIST_COLUMN_COUNT{ 3 };  // 목록형 표 열 개수
        constexpr std::size_t LIST_LABEL_COLUMN{ 0 };  // 항목 열 번호
        constexpr std::size_t LIST_CURRENT_COLUMN{ 1 };  // 현재 열 번호
        constexpr std::size_t LIST_TARGET_COLUMN{ 2 };  // 목표 열 번호
        constexpr std::array<std::wstring_view, LIST_COLUMN_COUNT> LIST_HEADERS{ L"항목", L"현재", L"목표" };  // 목록형 표 머리글
        using ListWeights = std::array<float, LIST_COLUMN_COUNT>;  // 목록형 표 열 너비 묶음
        constexpr ListWeights LIST_WEIGHTS{ 84.0f, 276.0f, 292.0f };  // 마력 주입 · 연마 카드 열 너비 ("3줄 (특수)" 63 · "스킬 피해 지원 최하급 +0.37% (계산 제외)" 보통 255 · 굵게 272 + 여백 20)
        constexpr ListWeights SETUP_WEIGHTS{ 192.0f, 212.0f, 248.0f };  // 각인 · 아크 그리드 카드 열 너비 (코어 이름 "여명이 세상을 깨우는 순간" 169 · 굵은 합계 "고대 6개 · 17P 초과 18P" · "각인서 4단계 · 슬롯 7레벨" 166 · "계산 제외 (유물 · 고대 17P 이상만)" 222 + 여백 21, 합 652)
        constexpr std::array<std::wstring_view, CARD_COUNT> CARD_TITLES{  // 카드 제목 목록 (2부: 마력 주입 · 연마 · 계산 제외 · 계산 내역 · 각인과 아크 그리드)
            L"마력 주입 효과", L"연마 효과", L"계산 제외", L"계산 내역", L"각인 · 아크 그리드" };  // CombatCard 순서
        constexpr std::array<std::wstring_view, CARD_COUNT> CARD_EMPTY_TEXTS{  // 조회 전에 표 대신 보여 줄 안내
            L"캐릭터를 조회하면 부위마다 마력 주입 3줄이 나와요.", L"캐릭터를 조회하면 부위마다 연마 줄이 나와요.", L"캐릭터를 조회하면 계산에 넣지 않은 효과가 나와요.", L"캐릭터를 조회하면 반영한 효과와 배율이 나와요.", L"캐릭터를 조회하면 각인 · 코어 · 젬 효과가 나와요." };   // 카드 제목과 같은 순서
        constexpr std::array<std::wstring_view, CARD_COUNT> CARD_HINTS{ L"줄을 고르면 위에서 변경", L"번뜩임 값으로 바꿔 보기", L"전투력 계산에 넣지 않음", L"현재 → 목표", L"추정 계수로 계산" };  // 카드 머리말 오른쪽 안내

        constexpr std::array<bool, CARD_COUNT> IS_READ_ONLY_CARD{ false, false, true, true, false };  // 고칠 것이 없는 카드인지 (계산 제외 · 계산 내역)
        constexpr std::wstring_view LIST_EMPTY_FORMAT{ L"{} · {}" };  // 줄이 없다는 안내 행 하나뿐일 때 "연마 효과 줄 없음 · T4 고대 장비부터 줄이 열려요"

        // ===== 골드당 전투력 순위 표 =====
        constexpr std::size_t EFFICIENCY_NAME_COLUMN{ static_cast<std::size_t>(CombatEfficiencyColumn::COLUMN_NAME) };  // 올릴 것 열 번호 (남는 너비를 가져감)
        constexpr std::array<std::wstring_view, EFFICIENCY_COLUMN_COUNT> EFFICIENCY_HEADERS{ L"순위", L"올릴 것", L"전투력", L"골드", L"1%당 골드" };  // 머리글 (넓을 때)
        constexpr std::array<std::wstring_view, EFFICIENCY_COLUMN_COUNT> EFFICIENCY_SHORT_HEADERS{ L"순위", L"올릴 것", L"전투력", L"골드", L"1%당\n골드" };  // 머리글 (좁을 때 두 줄)
        constexpr std::array<Core::TextAlign, EFFICIENCY_COLUMN_COUNT> EFFICIENCY_ALIGNS{  // 열 정렬 (순위 · 이름 왼쪽, 숫자 오른쪽)
            Core::TextAlign::LEADING, Core::TextAlign::LEADING, Core::TextAlign::TRAILING, Core::TextAlign::TRAILING, Core::TextAlign::TRAILING };   // 순위 · 올릴 것 · 전투력 · 골드 · 1%당 골드
        constexpr std::array<Core::FontWeight, EFFICIENCY_COLUMN_COUNT> EFFICIENCY_WEIGHTS{  // 열 글자 굵기 (순위 · 정렬 기준인 1%당 골드를 굵게)
            Core::FontWeight::BOLD, Core::FontWeight::NORMAL, Core::FontWeight::NORMAL, Core::FontWeight::NORMAL, Core::FontWeight::BOLD };   // 순위 · 올릴 것 · 전투력 · 골드 · 1%당 골드
        constexpr float GRID_CELL_MARGIN{ 21.0f };         // 칸 글자 양옆 여백 (Grid 칸 안쪽 여백 10 × 2 + 열 경계 반올림 1, 머리글도 같음)
        constexpr float EFFICIENCY_SHORT_ROW_HEIGHT{ 46.0f };  // 두 줄 이름일 때 행 높이
        constexpr float RANK_CARD_MIN_WIDTH{ 524.0f };     // 순위 카드 옆에 보석 카드를 놓을 수 있는 너비 (순위 47 · "귀걸이 2 옵션 다시 뽑기 (평균)" 195 + 21 · 76 · 80 · 83 + 카드 여백 16, 모자라면 아래로)
        constexpr float MEASURE_WIDTH{ 1000.0f };              // 글자 폭을 잴 때 넘기는 너비 (한 줄 글자라 제한 없음)
        constexpr wchar_t LINE_BREAK{ L'\n' };                 // 줄바꿈 글자
        constexpr wchar_t WORD_SEPARATOR{ L' ' };              // 줄을 바꿀 수 있는 자리 (띄어쓰기)
        constexpr std::wstring_view EFFICIENCY_TITLE{ L"골드당 전투력 순위" };  // 순위 카드 제목
        constexpr std::wstring_view PRICE_REFRESH_TEXT{ L"시세 갱신" };         // 시세 갱신 버튼 글자
        constexpr std::wstring_view PRICE_BUSY_TEXT{ L"갱신 중..." };           // 갱신 중 버튼 글자

        // ===== 글자 =====
        constexpr std::wstring_view NAME_TEXT{ L"캐릭터" };  // 이름 칸 위 이름
        constexpr std::wstring_view NAME_PLACEHOLDER{ L"캐릭터 이름" };  // 이름 입력 칸 안내 글자
        constexpr std::wstring_view SEARCH_TEXT{ L"조회" };  // 조회 버튼 글자
        constexpr std::wstring_view SEARCH_BUSY_TEXT{ L"조회 중..." };  // 조회 중 버튼 글자
        constexpr std::wstring_view INITIAL_STATUS_TEXT{ L"캐릭터 이름을 넣고 [조회]를 누르면 무기고를 불러와요." };  // 처음 상태 글자
        constexpr std::wstring_view QUALITY_PLACEHOLDER{ L"0" };  // 2부 기량 칸 안내 글자 (1부 무기 품질 칸 자리, 계산 제외라 현재 값만 표시)
        constexpr std::wstring_view GEM_TARGET_TEXT{ L"모든 보석 목표 레벨" };  // 보석 전체 목표 칸 위 이름
        constexpr std::wstring_view GEAR_PANEL_TITLE{ L"장비 · 위상 · 연마 (16부위)" };  // 2부 장비 상자 제목
        constexpr std::wstring_view GEAR_PANEL_HINT{ L"목표: 재련 0 ~ 25 · 위상 1 ~ 11" };  // 장비 머리말 오른쪽 안내
        constexpr std::wstring_view OPTION_PANEL_TITLE{ L"보석 · 기량" };  // 2부 보석 · 기량 상자 제목 (무기 품질은 2부에 없어서 숨김)
        constexpr std::wstring_view OPTION_PANEL_HINT{ L"현재 → 목표" };  // 보석 머리말 오른쪽 안내
        constexpr std::wstring_view HERO_LABEL{ L"예상 전투력 (추정)" };  // 히어로 이름 (실제 전투력 기준 상대 계산)
        constexpr std::wstring_view KPI_CURRENT_LABEL{ L"실제 전투력 (API)" };  // KPI 실제 전투력 (프로필 CombatPower)
        constexpr std::wstring_view KPI_CHANGE_LABEL{ L"증감" };  // KPI 증감
        constexpr std::wstring_view KPI_ITEM_LEVEL_LABEL{ L"아이템 레벨" };  // KPI 아이템 레벨 (2부 화면은 연마 단계를 바꾸지 않아서 현재 값)
        constexpr std::wstring_view KPI_TOP_LABEL{ L"1위 1%당 골드" };  // KPI 순위 1위 항목의 1%당 골드
        constexpr std::wstring_view NO_VALUE_TEXT{ L"-" };  // KPI 값 없음
        constexpr std::wstring_view NOTE_TEXT{ L"※ 추정치예요. 2부 전투력 공식은 비공개라 실제 전투력(API)에 '바꾼 뒤 배율 ÷ 지금 배율'을 곱해요. 장비를 실제로 바꾼 캐릭터로 맞춰 본 오차는 보통 0.2%, 크면 1% 안팎이에요. 아이템 레벨 1740 미만은 확인하지 못했어요. 각인 · 아크 그리드는 추정 계수로 계산해요. 넣지 않은 효과는 '계산 제외' 카드에 있어요." };  // 2부 추정치 안내 문구 (오차 = 딜러 358명 · 서포터 40명 검증, 추가 안내까지 두 줄 안에 들어가게 짧게)
        constexpr std::wstring_view NOTE_EXTRA_SEPARATOR{ L" " };  // 안내 문구와 추가 안내 사이 구분 글자

        // 안내 문구 전체 글자 (추정치 안내 + 필요할 때 추가 안내)
        [[nodiscard]] std::wstring BuildNoteText(std::wstring_view extra)  // 안내 문구 만들기
        {
            std::wstring text{ NOTE_TEXT };  // 기본 추정치 안내
            if (!extra.empty())  // 추가 안내가 있으면
            {
                text += NOTE_EXTRA_SEPARATOR;  // 구분 글자
                text += extra;  // 추가 안내 덧붙임
            }
            return text;  // 완성된 안내 문구 반환
        }

        constexpr std::wstring_view HINT_DEFAULT_TEXT{ L"항목을 고르면 여기서 선택지를 고를 수 있어요. 숫자 항목은 목표 칸을 눌러 바로 입력해요." };  // 카드 기본 안내 문구
        constexpr std::wstring_view HINT_NUMBER_FORMAT{ L"{}   현재 {}  →  목표 {}   (목표 칸을 눌러 숫자를 입력)" };  // 숫자 항목 안내 서식
        constexpr std::wstring_view HINT_CHOICE_FORMAT{ L"{}   현재 {}  →  목표 {}" };  // 선택 항목 안내 서식
        constexpr std::size_t NAME_MAX_LENGTH{ 20 };  // 캐릭터 이름 최대 글자 수
        constexpr std::size_t QUALITY_MAX_LENGTH{ 4 };  // 2부 기량 최대 글자 수 (0 ~ 9999)

        // ===== 배치 (DIP) =====
        constexpr float NAME_BOX_WIDTH{ 200.0f };  // 이름 입력 칸 최소 너비 (이름 12자 "가나다…" 169 + 안쪽 여백 24)
        constexpr float SEARCH_BUTTON_WIDTH{ 96.0f };  // 조회 버튼 너비 ("조회 중..." 58)
        constexpr float GEM_TARGET_BOX_WIDTH{ 160.0f };  // 보석 전체 목표 선택 상자 너비 ("개별 설정" 61 + 여백 · 화살표 40, 위 이름 118)
        constexpr float STATUS_MIN_WIDTH{ 340.0f };  // 상태 글자 최소 너비 (가장 긴 상태 549가 두 줄에 들어감, 모자라면 다음 줄로)
        constexpr float STATUS_WEIGHT{ 1.0f };  // 남는 너비는 상태 글자가 모두 가져감
        constexpr float FACTOR_LINE_HEIGHT{ 20.0f };  // 배율 내역 한 줄 높이 (요소 7개가 모두 바뀌면 1030 → 본문 852에서는 두 줄로 늘어남)
        constexpr float NOTE_MIN_HEIGHT{ 36.0f };  // 추정 안내 · 순위 안내 최소 높이 (두 줄)
        constexpr float SUMMARY_MIN_HEIGHT{ 20.0f };  // 보석 요약 최소 높이 (한 줄)
        constexpr float HINT_HEIGHT{ 36.0f };  // 선택한 행 안내 높이 (두 줄: 가장 긴 안내 661 → 카드 안쪽 632 두 줄)
        constexpr float INNER_GAP{ 8.0f };  // 카드 안 줄 사이 간격 · 표 아래 여백
        constexpr float LABEL_GAP{ 6.0f };  // 안내 글자와 부품 사이 간격
        constexpr float QUALITY_BOX_WIDTH{ 64.0f };  // 기량 칸 너비 ("9999" 32 + 여백 24)
        constexpr float CHOICE_BOX_MAX_WIDTH{ 360.0f };  // 선택 상자 최대 너비 ("특수 효과 · 번뜩임 +1,234 (계산 제외)" 239 + 여백 · 화살표 40)
        constexpr float PRICE_BUTTON_WIDTH{ 96.0f };  // 시세 갱신 버튼 너비 ("시세 갱신" 61)
        constexpr float GRID_HEIGHT_ALLOWANCE{ 2.0f };  // 픽셀 맞춤 때문에 마지막 행이 빠지지 않게 두는 여유
        constexpr float EMPTY_CARD_HEIGHT{ 118.0f };  // 표가 없는 카드 높이 (제목 46 + 안내)
        constexpr float TWO_COLUMN_MIN_WIDTH{ 1350.0f };  // 카드를 두 칸으로 놓는 본문 너비 (고치는 카드 표 652 + 카드 여백 16 = 668 두 장 + 간격 14)
        constexpr std::size_t TWO_COLUMNS{ 2 };  // 두 칸 배치 칸 수
        constexpr std::size_t MIN_RANK_ROWS{ 5 };  // 순위가 적어도 확보하는 행 수 (빈 안내 자리)
        constexpr std::size_t MAX_RANK_ROWS{ 12 };  // 한 번에 보여 주는 순위 행 수 (더 있으면 표 안에서 스크롤)
        constexpr std::size_t MAX_LIST_ROWS{ 12 };  // 고치는 카드가 한 번에 보여 주는 행 수 (더 있으면 표 안에서 스크롤)
        constexpr float READ_ONLY_LINE_HEIGHT{ 19.0f };  // 읽기 전용 표 글자 한 줄 높이
        constexpr float READ_ONLY_ROW_PADDING{ 11.0f };  // 읽기 전용 표 행 위아래 여백 합 (한 줄이면 30 = 표 최소 행 높이)
        constexpr float WRAP_LABEL_RATIO{ 0.4f };  // 줄바꿈할 때 항목 열이 가져가는 몫 (나머지는 이유 열)
        constexpr float HALF{ 0.5f };  // 가운데 계산

        constexpr Core::TextStyle STATUS_TEXT_STYLE{ Theme::FONT_SIZE_NORMAL, Core::FontWeight::NORMAL, Core::TextAlign::LEADING, Core::VerticalAlign::ALIGN_MIDDLE, Core::TextWrap::WORD_WRAP };  // 상태 글자 모양 (두 줄까지)
        constexpr Core::TextStyle SMALL_LABEL_STYLE{ Theme::FONT_SIZE_SMALL, Core::FontWeight::NORMAL, Core::TextAlign::LEADING };  // 기량 안내 글자 모양
        constexpr Core::TextStyle NOTE_TEXT_STYLE{ Theme::FONT_SIZE_SMALL, Core::FontWeight::NORMAL, Core::TextAlign::LEADING, Core::VerticalAlign::ALIGN_MIDDLE, Core::TextWrap::WORD_WRAP };  // 안내 문구 글자 모양 (작게, 자리 너비에 맞춰 줄바꿈)

        // 재련 · 품질 · 목록 숫자 칸: 숫자만
        [[nodiscard]] bool IsDigitCharacter(wchar_t character) noexcept  // 숫자 글자 판별
        {
            return character >= L'0' && character <= L'9';  // 0 ~ 9 사이이면 true
        }

        [[nodiscard]] constexpr std::size_t ToColumn(CombatGearColumn column) noexcept  // 장비 열 → 열 번호 변환
        {
            return static_cast<std::size_t>(column);  // 열거형 값을 번호로 변환
        }

        [[nodiscard]] constexpr std::size_t ToColumn(CombatGemColumn column) noexcept  // 보석 열 → 열 번호 변환
        {
            return static_cast<std::size_t>(column);  // 열거형 값을 번호로 변환
        }

        // 보석 표 열 (슬롯 · 보석은 왼쪽, 레벨은 오른쪽 정렬)
        [[nodiscard]] std::vector<UI::GridColumn> MakeGemColumns()  // 보석 표 열 만들기
        {
            std::vector<UI::GridColumn> columns;  // 열 목록
            columns.reserve(GEM_COLUMN_COUNT);  // 열 개수만큼 메모리 미리 확보
            for (std::size_t column{}; column < GEM_COLUMN_COUNT; ++column)  // 열마다
            {
                const bool isLeading{ column == ToColumn(CombatGemColumn::COLUMN_SLOT) || column == ToColumn(CombatGemColumn::COLUMN_KIND) };  // 슬롯 · 보석 열이면 왼쪽 정렬
                columns.push_back(UI::GridColumn{ std::wstring{ GEM_HEADERS[column] }, GEM_WEIGHTS[column], isLeading ? Core::TextAlign::LEADING : Core::TextAlign::TRAILING });  // 머리글 · 너비 비율 · 정렬로 열 추가
            }
            return columns;  // 열 목록 반환
        }

        // 부위 · 아이템 열은 왼쪽 정렬, 숫자 열은 오른쪽
        [[nodiscard]] std::vector<UI::GridColumn> MakeGearColumns()  // 장비 표 열 만들기
        {
            std::vector<UI::GridColumn> columns;  // 열 목록
            columns.reserve(GEAR_COLUMN_COUNT);  // 열 개수만큼 메모리 미리 확보
            for (std::size_t column{}; column < GEAR_COLUMN_COUNT; ++column)  // 열마다
            {
                const bool isLeading{ column == ToColumn(CombatGearColumn::COLUMN_PART) || column == ToColumn(CombatGearColumn::COLUMN_ITEM) };  // 부위 · 아이템 열이면 왼쪽 정렬
                columns.push_back(UI::GridColumn{ std::wstring{ GEAR_HEADERS[column] }, GEAR_WEIGHTS[column], isLeading ? Core::TextAlign::LEADING : Core::TextAlign::TRAILING });  // 머리글 · 너비 비율 · 정렬로 열 추가
            }
            return columns;  // 열 목록 반환
        }

        // 목록형 카드 표 열 (모두 왼쪽 정렬: 문구가 길어서)
        [[nodiscard]] std::vector<UI::GridColumn> MakeListColumns(const ListWeights& weights)  // 목록형 카드 표 열 만들기
        {
            std::vector<UI::GridColumn> columns;  // 열 목록
            columns.reserve(LIST_COLUMN_COUNT);  // 열 개수만큼 메모리 미리 확보
            for (std::size_t column{}; column < LIST_COLUMN_COUNT; ++column)  // 열마다
            {
                columns.push_back(UI::GridColumn{ std::wstring{ LIST_HEADERS[column] }, weights[column], Core::TextAlign::LEADING });  // 머리글 · 너비 비율 · 왼쪽 정렬로 열 추가
            }
            return columns;  // 열 목록 반환
        }

        // 순위 표 열 (비율 = 잰 글자 폭 그대로라 표 너비가 합과 같으면 칸마다 잰 만큼 나옴)
        [[nodiscard]] std::vector<UI::GridColumn> MakeEfficiencyColumns(std::span<const float> widths, bool isShort)  // 순위 표 열 만들기
        {
            const auto& headers{ isShort ? EFFICIENCY_SHORT_HEADERS : EFFICIENCY_HEADERS };  // 너비에 맞는 머리글
            std::vector<UI::GridColumn> columns;  // 열 목록
            columns.reserve(EFFICIENCY_COLUMN_COUNT);  // 열 개수만큼 메모리 미리 확보
            for (std::size_t column{}; column < EFFICIENCY_COLUMN_COUNT; ++column)  // 열마다
            {
                columns.push_back(UI::GridColumn{ std::wstring{ headers[column] }, widths[column], EFFICIENCY_ALIGNS[column] });  // 머리글 · 너비 · 정렬로 열 추가
            }
            return columns;  // 열 목록 반환
        }

        // 순위 행의 열 글자 (좁으면 두 줄 이름, "시세 없음"도 두 줄로)
        [[nodiscard]] std::array<std::wstring, EFFICIENCY_COLUMN_COUNT> GetEfficiencyTexts(const CombatEfficiencyRow& row, bool isShort)  // 행 → 열 글자
        {
            std::wstring perPercent{ row.m_goldPerPercent };  // 1%당 골드 글자
            if (isShort) std::ranges::replace(perPercent, L' ', LINE_BREAK);  // 좁으면 띄어쓰기에서 줄바꿈 ("시세 없음"만 띄어쓰기가 있음)
            return { row.m_rank, isShort ? row.m_shortName : row.m_name, row.m_gain, row.m_gold, std::move(perPercent) };  // 열 순서대로
        }

        // 줄바꿈한 글자와 줄 수
        struct WrappedText
        {
            std::wstring m_text;            // 줄바꿈을 넣은 글자
            std::size_t m_lineCount{ 1 };   // 줄 수
        };

        // 글자가 width보다 길면 띄어쓰기에서 줄을 바꿈 (표 칸은 한 줄 그리기라 줄바꿈 글자를 미리 넣어야 함)
        [[nodiscard]] WrappedText WrapText(Core::Renderer& renderer, const std::wstring& text, const Core::TextStyle& style, float width)
        {
            WrappedText wrapped;  // 결과
            if (renderer.MeasureString(text, style, MEASURE_WIDTH).m_width <= width)  // 한 줄에 들어가면
            {
                wrapped.m_text = text;  // 그대로
                return wrapped;  // 한 줄
            }

            std::wstring line;  // 지금 줄
            for (const auto part : std::views::split(text, WORD_SEPARATOR))  // 낱말마다
            {
                const std::wstring word(part.begin(), part.end());  // 낱말
                std::wstring candidate{ line.empty() ? word : line + WORD_SEPARATOR + word };  // 이어 붙여 본 줄
                if (!line.empty() && renderer.MeasureString(candidate, style, MEASURE_WIDTH).m_width > width)  // 넘치면
                {
                    wrapped.m_text += line + LINE_BREAK;  // 지금 줄까지 확정
                    ++wrapped.m_lineCount;  // 줄 추가
                    candidate = word;  // 새 줄은 이 낱말부터
                }
                line = std::move(candidate);  // 이어서
            }
            wrapped.m_text += line;  // 마지막 줄
            return wrapped;  // 줄바꿈한 글자
        }

        // 표 카드 높이 = 제목 + 머리글 + 행 + 여유 + 아래 여백
        [[nodiscard]] float GetGridCardHeight(std::size_t rowCount, float rowHeight) noexcept
        {
            return PageLayout::CARD_HEADER_HEIGHT + Theme::GRID_HEADER_HEIGHT + rowHeight * static_cast<float>(rowCount) + GRID_HEIGHT_ALLOWANCE + INNER_GAP;  // 위에서부터 더하기
        }

        // 카드 안 표 자리 (좌우는 카드 테두리에서 GRID_CARD_INSET, 아래는 여백)
        [[nodiscard]] Core::RectF GetGridBounds(const Core::RectF& card, float top) noexcept
        {
            const float left{ card.m_left + PageLayout::GRID_CARD_INSET };  // 표 왼쪽
            return Core::RectF{ left, top, std::max(left, card.m_right - PageLayout::GRID_CARD_INSET), std::max(top, card.m_bottom - INNER_GAP) };  // 뒤집히지 않게
        }

        // 카드 너비 → 안쪽 글자 너비
        [[nodiscard]] constexpr float GetInnerWidth(float cardWidth) noexcept
        {
            return std::max(cardWidth - PageLayout::CARD_PADDING - PageLayout::CARD_PADDING, 0.0f);  // 좌우 여백을 뺌
        }
    }

    CombatSimulatorView::CombatSimulatorView(Core::Platform& platform)  // 생성자: 부품을 호스트에 추가하고 참조 보관 (추가 순서 = Tab 순서)
        : m_nameBox{ m_host.Emplace<UI::TextBox>(platform, std::wstring{ NAME_PLACEHOLDER }) }  // 이름 입력 칸 생성
        , m_searchButton{ m_host.Emplace<UI::Button>(std::wstring{ SEARCH_TEXT }, UI::ButtonStyle::BUTTON_PRIMARY, nullptr) }  // 조회 버튼 생성
        , m_gemTargetBox{ m_host.Emplace<UI::ComboBox>() }  // 보석 전체 목표 선택 상자 생성
        , m_statusLabel{ m_host.Emplace<UI::Label>(std::wstring{ INITIAL_STATUS_TEXT }, STATUS_TEXT_STYLE, Theme::TEXT_COLOR) }  // 상태 글자 생성
        , m_factorLabel{ m_host.Emplace<UI::Label>(std::wstring{}, NOTE_TEXT_STYLE, Theme::MUTED_TEXT_COLOR) }  // 배율 내역 글자 생성 (흐린 색)
        , m_priceButton{ m_host.Emplace<UI::Button>(std::wstring{ PRICE_REFRESH_TEXT }, UI::ButtonStyle::BUTTON_SECONDARY, nullptr) }  // 시세 갱신 버튼 생성
        , m_efficiencyNote{ m_host.Emplace<UI::Label>(std::wstring{}, NOTE_TEXT_STYLE, Theme::MUTED_TEXT_COLOR) }  // 순위 카드 안내 글자 생성
        , m_efficiencyGrid{ m_host.Emplace<UI::Grid>(platform, MakeEfficiencyColumns(EfficiencyWidths{ 1.0f, 1.0f, 1.0f, 1.0f, 1.0f }, false), 0) }  // 순위 표 생성 (너비는 배치할 때 글자 폭으로 맞춤)
        , m_gemLabel{ m_host.Emplace<UI::Label>(std::wstring{}, NOTE_TEXT_STYLE, Theme::TEXT_COLOR) }  // 보석 요약 글자 생성
        , m_qualityLabel{ m_host.Emplace<UI::Label>(std::wstring{}, SMALL_LABEL_STYLE, Theme::MUTED_TEXT_COLOR) }  // 기량 안내 글자 생성
        , m_qualityBox{ m_host.Emplace<UI::TextBox>(platform, std::wstring{ QUALITY_PLACEHOLDER }) }  // 기량 칸 생성
        , m_gemGrid{ m_host.Emplace<UI::Grid>(platform, MakeGemColumns(), 0) }  // 보석 표 생성
        , m_gearGrid{ m_host.Emplace<UI::Grid>(platform, MakeGearColumns(), 0) }  // 장비 표 생성
        , m_noteLabel{ m_host.Emplace<UI::Label>(BuildNoteText({}), NOTE_TEXT_STYLE, Theme::MUTED_TEXT_COLOR) }  // 추정치 안내 글자 생성
        , m_rankPanel{ Core::RectF{}, std::wstring{ EFFICIENCY_TITLE }, std::wstring{} }  // 순위 카드 초기화 (오른쪽 안내 자리는 버튼)
        , m_gemPanel{ Core::RectF{}, std::wstring{ OPTION_PANEL_TITLE }, std::wstring{ OPTION_PANEL_HINT } }  // 보석 · 기량 카드 초기화
        , m_gearPanel{ Core::RectF{}, std::wstring{ GEAR_PANEL_TITLE }, std::wstring{ GEAR_PANEL_HINT } }  // 장비 카드 초기화
        , m_efficiencyRowHeight{ Theme::GRID_ROW_HEIGHT }  // 순위 행 높이 초기화
    {
        // 조회: 버튼 · 이름 칸 Enter (이름 정리 · 요청은 매니저가)
        m_nameBox.SetMaxLength(NAME_MAX_LENGTH);  // 이름 입력 칸 최대 글자 수 설정
        m_nameBox.SetOnSubmit([this] { RequestSearch(); });  // 이름 칸에서 Enter를 누르면 조회 요청
        m_searchButton.SetOnClick([this] { RequestSearch(); });  // 조회 버튼을 누르면 조회 요청

        // 카드 밖 입력칸은 카드색 바탕, 고치는 칸이 많은 표는 낮은 행
        m_nameBox.SetOnCard(false);  // 이름 칸은 배경 위
        m_gemTargetBox.SetOnCard(false);  // 보석 목표 상자도 배경 위
        m_gearGrid.SetRowHeight(Theme::GRID_ROW_HEIGHT_COMPACT);  // 장비 표 행 높이
        m_gemGrid.SetRowHeight(Theme::GRID_ROW_HEIGHT_COMPACT);  // 보석 표 행 높이

        // 장비 표: 목표 숫자 칸만 편집
        m_gearGrid.SetEditInput(false, IsDigitCharacter);  // 장비 표는 숫자만 입력 받음
        m_gearGrid.SetOnCellEdited([this](std::size_t row, std::size_t column, const std::wstring& text)  // 장비 칸 편집이 끝나면
        {
            if (const auto onGearCellEdited{ m_onGearCellEdited }) onGearCellEdited(row, static_cast<CombatGearColumn>(column), text);  // 등록된 콜백이 있으면 행 · 열 · 글자를 알림
        });

        // 무기 품질: 숫자만, 입력할 때마다 알림 (범위 확인은 매니저가)
        m_qualityBox.SetIMEAllowed(false);  // 품질 입력 칸은 한글 입력기 사용 안 함
        m_qualityBox.SetMaxLength(QUALITY_MAX_LENGTH);  // 품질 입력 칸 최대 글자 수 설정
        m_qualityBox.SetInputFilter(IsDigitCharacter);  // 품질 입력 칸은 숫자만 허용
        m_qualityBox.SetOnTextChanged([this]  // 품질 입력 글자가 바뀌면
        {
            if (m_isUpdatingQualityText) return;  // 코드에서 바꾸는 중이면 알림 막기
            if (const auto onQualityChanged{ m_onQualityChanged }) onQualityChanged(m_qualityBox.GetText());  // 등록된 콜백이 있으면 입력 글자를 알림
        });

        // 보석 표: 목표 레벨 칸만 숫자 편집 (범위 확인은 매니저가)
        m_gemGrid.SetEditInput(false, IsDigitCharacter);  // 보석 표는 숫자만 입력 받음
        m_gemGrid.SetOnCellEdited([this](std::size_t row, std::size_t column, const std::wstring& text)  // 보석 칸 편집이 끝나면
        {
            if (column != ToColumn(CombatGemColumn::COLUMN_TARGET_LEVEL)) return;  // 목표 레벨 열이 아니면 무시
            if (const auto onGemCellEdited{ m_onGemCellEdited }) onGemCellEdited(row, text);  // 등록된 콜백이 있으면 행 · 글자를 알림
        });

        // 보석 목표: 고르면 번호만 알림
        m_gemTargetBox.SetOnSelectionChanged([this]  // 보석 전체 목표 선택이 바뀌면
        {
            const std::optional<std::size_t> index{ m_gemTargetBox.GetSelectedIndex() };  // 선택한 번호
            if (const auto onGemTargetSelected{ m_onGemTargetSelected }; index.has_value() && onGemTargetSelected) onGemTargetSelected(*index);  // 콜백이 있고 번호가 있으면 알림
        });

        // 순위 카드: 행 단위로 고르고 (편집 없음), 조회 전에는 버튼 잠금
        m_efficiencyGrid.SetSelectionMode(UI::GridSelectionMode::SELECT_ROW);  // 행 전체 선택
        m_efficiencyGrid.SetVisible(false);  // 행이 없으면 빈 상태 문구를 보여 줌
        m_priceButton.SetEnabled(false);  // 조회 전이면 비활성
        m_priceButton.SetOnClick([this]  // 시세 갱신 버튼을 누르면
        {
            if (const auto onPriceRefresh{ m_onPriceRefresh }) onPriceRefresh();  // 등록된 콜백이 있으면 알림
        });

        // 목록형 카드: 선택 상자 · 안내 · 표 (Tab 순서 = 카드 순서)
        for (std::size_t index{}; index < CARD_COUNT; ++index)  // 카드마다 부품 만들기
        {
            ListCard& card{ m_cards[index] };  // 카드 참조
            card.m_panel = Panel{ Core::RectF{}, std::wstring{ CARD_TITLES[index] }, std::wstring{ CARD_HINTS[index] } };  // 카드 상자 초기화
            card.m_combo = &m_host.Emplace<UI::ComboBox>();  // 선택 상자 생성
            card.m_hint = &m_host.Emplace<UI::Label>(std::wstring{ HINT_DEFAULT_TEXT }, NOTE_TEXT_STYLE, Theme::MUTED_TEXT_COLOR);  // 선택한 행 안내 글자 생성
            card.m_grid = &m_host.Emplace<UI::Grid>(platform, MakeListColumns(index == static_cast<std::size_t>(CombatCard::CARD_ENGRAVING) ? SETUP_WEIGHTS : LIST_WEIGHTS), 0);  // 목록 표 생성

            card.m_grid->SetRowHeight(Theme::GRID_ROW_HEIGHT_COMPACT);  // 낮은 행 (읽기 전용 표는 채울 때 줄 수에 맞춤)
            card.m_combo->SetEnabled(false);  // 처음에는 선택 상자 비활성
            card.m_isReadOnly = IS_READ_ONLY_CARD[index];  // 읽기 전용 카드 여부
            card.m_combo->SetOnSelectionChanged([this, index] { OnCardChoice(index); });  // 선택 상자에서 고르면 카드 선택 처리

            card.m_grid->SetEditInput(false, IsDigitCharacter);  // 목록 표는 숫자만 입력 받음
            card.m_grid->SetOnSelectionChanged([this, index] { SyncCardEditor(index); });  // 표에서 행을 고르면 선택 상자 · 안내 갱신
            card.m_grid->SetOnCellEdited([this, index](std::size_t row, std::size_t column, const std::wstring& text)  // 목록 표 칸 편집이 끝나면
            {
                if (column != LIST_TARGET_COLUMN) return;  // 목표 열이 아니면 무시
                if (const auto onCardEdited{ m_onCardEdited }) onCardEdited(static_cast<CombatCard>(index), row, text);  // 등록된 콜백이 있으면 카드 · 행 · 글자를 알림
            });
        }
    }

    CombatSimulatorView::~CombatSimulatorView() = default;  // 소멸자 기본 구현 (부품은 바탕 클래스의 호스트가 해제)

    void CombatSimulatorView::SetOnSearch(std::function<void(const std::wstring& characterName)> onSearch)  // 조회 알림 연결
    {
        m_onSearch = std::move(onSearch);  // 콜백 보관
    }

    void CombatSimulatorView::SetOnGearCellEdited(std::function<void(std::size_t row, CombatGearColumn column, const std::wstring& text)> onGearCellEdited)  // 장비 칸 편집 알림 연결
    {
        m_onGearCellEdited = std::move(onGearCellEdited);  // 콜백 보관
    }

    void CombatSimulatorView::SetOnQualityChanged(std::function<void(const std::wstring& text)> onQualityChanged)  // 무기 품질 변경 알림 연결
    {
        m_onQualityChanged = std::move(onQualityChanged);  // 콜백 보관
    }

    void CombatSimulatorView::SetOnGemTargetSelected(std::function<void(std::size_t index)> onGemTargetSelected)  // 보석 목표 선택 알림 연결
    {
        m_onGemTargetSelected = std::move(onGemTargetSelected);  // 콜백 보관
    }

    void CombatSimulatorView::SetOnGemCellEdited(std::function<void(std::size_t row, const std::wstring& text)> onGemCellEdited)  // 보석 칸 편집 알림 연결
    {
        m_onGemCellEdited = std::move(onGemCellEdited);  // 콜백 보관
    }

    void CombatSimulatorView::SetOnCardEdited(std::function<void(CombatCard card, std::size_t row, const std::wstring& text)> onCardEdited)  // 목록형 카드 편집 알림 연결
    {
        m_onCardEdited = std::move(onCardEdited);  // 콜백 보관
    }

    void CombatSimulatorView::SetOnPriceRefresh(std::function<void()> onPriceRefresh)  // 시세 갱신 알림 연결
    {
        m_onPriceRefresh = std::move(onPriceRefresh);  // 콜백 보관
    }

    void CombatSimulatorView::SetCharacterName(std::wstring name)  // 캐릭터 이름 칸 글자 설정
    {
        m_nameBox.SetText(std::move(name));  // 이름 입력 칸에 글자 반영
    }

    void CombatSimulatorView::SetSearchBusy(bool isBusy)  // 조회 중 표시 설정
    {
        m_searchButton.SetEnabled(!isBusy);  // 조회 중에는 버튼 비활성
        m_searchButton.SetText(std::wstring{ isBusy ? SEARCH_BUSY_TEXT : SEARCH_TEXT });  // 조회 중이면 "조회 중..." 글자로 바꿈
    }

    void CombatSimulatorView::SetStatusText(std::wstring text, bool isError)  // 상태 글자 설정
    {
        m_statusLabel.SetText(std::move(text));  // 상태 글자 반영
        m_statusLabel.SetColor(isError ? Theme::ALERT_TEXT_COLOR : Theme::TEXT_COLOR);  // 오류면 경고색, 아니면 기본색
    }

    // 장비 표 다시 채우기 (목표 칸 = 편집 가능하면 어두운 입력 바탕, 바뀐 칸은 강조색 · 굵게, 아이템 = 등급 색)
    void CombatSimulatorView::ShowGears(const std::vector<CombatGearRow>& rows)  // 장비 표 다시 채우기
    {
        const UI::GridCellStyle readonlyStyle{ Theme::READONLY_BACK_COLOR, Theme::TEXT_COLOR };  // 읽기 전용 칸 모양
        const UI::GridCellStyle lockedStyle{ Theme::READONLY_BACK_COLOR, Theme::MUTED_TEXT_COLOR };  // 잠긴 칸 모양 (흐린 글자색)

        if (m_gearGrid.GetRowCount() != rows.size()) InvalidateLayout();  // 행 수가 바뀌면 카드 높이를 다시 계산
        m_gearGrid.SetRowCount(rows.size());  // 행 개수 맞추기
        for (std::size_t row{}; row < rows.size(); ++row)  // 행마다
        {
            const CombatGearRow& gear{ rows[row] };  // 이번 행의 장비
            const auto setCell{ [this, row](CombatGearColumn column, const std::wstring& text, const UI::GridCellStyle& style, bool isEditable)  // 칸 하나를 채우는 람다
            {
                m_gearGrid.SetCellText(row, ToColumn(column), text);  // 칸 글자 설정
                m_gearGrid.SetCellStyle(row, ToColumn(column), style);  // 칸 모양 설정
                m_gearGrid.SetCellEditable(row, ToColumn(column), isEditable);  // 칸 편집 가능 여부 설정
            } };

            const UI::GridCellStyle targetStyle{ Theme::INPUT_BACK_COLOR, gear.m_hasChange ? Theme::UP_TEXT_COLOR : Theme::TEXT_COLOR,  // 목표 칸 모양 (바뀌었으면 강조색 · 굵게)
                gear.m_hasChange ? Core::FontWeight::BOLD : Core::FontWeight::NORMAL };

            setCell(CombatGearColumn::COLUMN_PART, gear.m_partName, UI::GridCellStyle{ Theme::LABEL_BACK_COLOR, Theme::HEADER_TEXT_COLOR, Core::FontWeight::BOLD }, false);  // 부위 이름 칸 (편집 불가)
            setCell(CombatGearColumn::COLUMN_ITEM, gear.m_itemName, UI::GridCellStyle{ Theme::CELL_BACK_COLOR, Theme::GetGradeColor(gear.m_gradeName), Core::FontWeight::BOLD }, false);  // 아이템 이름 칸 (등급 색, 편집 불가)
            setCell(CombatGearColumn::COLUMN_CURRENT_ENHANCEMENT, gear.m_currentEnhancement, readonlyStyle, false);  // 2부 현재 슬롯 재련 칸
            setCell(CombatGearColumn::COLUMN_CURRENT_ADVANCED, gear.m_currentAdvanced, readonlyStyle, false);  // 2부 현재 위상 칸
            setCell(CombatGearColumn::COLUMN_TARGET_ENHANCEMENT, gear.m_targetEnhancement, gear.m_isTargetEditable ? targetStyle : lockedStyle, gear.m_isTargetEditable);  // 2부 목표 칸 (위 8행 = 재련, 마력 주입 부위 = 위상)
            const bool isAdvancedEditable{ gear.m_isTargetEditable && gear.m_isTargetAdvancedEditable };  // 상급 재련 편집 가능 여부
            setCell(CombatGearColumn::COLUMN_TARGET_ADVANCED, gear.m_targetAdvanced, isAdvancedEditable ? targetStyle : readonlyStyle, isAdvancedEditable);  // 2부 연마 단계 칸 (입력 없음 → 읽기 전용 모양)
        }
    }

    void CombatSimulatorView::SetQualityText(std::wstring currentText)  // 무기 품질 안내 글자 설정
    {
        m_qualityLabel.SetText(std::move(currentText));  // 글자 반영
    }

    void CombatSimulatorView::SetQualityTarget(std::wstring text)  // 무기 품질 목표 칸 글자 설정 (알림 없음)
    {
        if (m_qualityBox.GetText() == text) return;  // 이미 같은 글자면 건너뜀
        m_isUpdatingQualityText = true;  // 코드에서 바꾸는 중 표시 (알림 막기)
        m_qualityBox.SetText(std::move(text));  // 입력 칸에 글자 반영
        m_isUpdatingQualityText = false;  // 표시 해제
    }

    void CombatSimulatorView::SetQualityEnabled(bool isEnabled) noexcept  // 무기 품질 입력 칸 활성 여부 설정
    {
        m_qualityBox.SetEnabled(isEnabled);  // 입력 칸 활성 상태 반영
    }

    void CombatSimulatorView::SetGemText(std::wstring text)  // 보석 요약 글자 설정
    {
        m_gemLabel.SetText(std::move(text));  // 글자 반영
        InvalidateLayout();  // 줄 수에 맞춰 카드 높이를 다시 계산
    }

    void CombatSimulatorView::SetGemTargetItems(std::vector<std::wstring> items)  // 보석 전체 목표 선택지 설정
    {
        m_gemTargetBox.SetItems(std::move(items));  // 선택 상자에 선택지 반영
    }

    void CombatSimulatorView::SetGemTargetIndex(std::size_t index)  // 보석 전체 목표 선택 번호 설정
    {
        m_gemTargetBox.SetSelectedIndex(index);  // 선택 번호 반영
    }

    void CombatSimulatorView::SetGemTargetEnabled(bool isEnabled) noexcept  // 보석 전체 목표 선택 상자 활성 여부 설정
    {
        m_gemTargetBox.SetEnabled(isEnabled);  // 선택 상자 활성 상태 반영
    }

    // 보석 표 다시 채우기 (목표 레벨 = 편집 칸, 바뀐 칸은 강조색 · 굵게)
    void CombatSimulatorView::ShowGems(const std::vector<CombatGemRow>& rows)
    {
        const UI::GridCellStyle readonlyStyle{ Theme::READONLY_BACK_COLOR, Theme::TEXT_COLOR };  // 읽기 전용 칸 모양

        if (m_gemGrid.GetRowCount() != rows.size()) InvalidateLayout();  // 행 수가 바뀌면 카드 높이를 다시 계산
        m_gemGrid.SetVisible(!rows.empty());  // 보석이 없으면 요약 글자만
        m_gemGrid.SetRowCount(rows.size());  // 행 개수 맞추기
        for (std::size_t row{}; row < rows.size(); ++row)  // 행마다
        {
            const CombatGemRow& gem{ rows[row] };  // 이번 행의 보석
            const auto setCell{ [this, row](CombatGemColumn column, const std::wstring& text, const UI::GridCellStyle& style, bool isEditable)  // 칸 하나를 채우는 람다
            {
                m_gemGrid.SetCellText(row, ToColumn(column), text);  // 칸 글자 설정
                m_gemGrid.SetCellStyle(row, ToColumn(column), style);  // 칸 모양 설정
                m_gemGrid.SetCellEditable(row, ToColumn(column), isEditable);  // 칸 편집 가능 여부 설정
            } };

            setCell(CombatGemColumn::COLUMN_SLOT, gem.m_slot, UI::GridCellStyle{ Theme::LABEL_BACK_COLOR, Theme::HEADER_TEXT_COLOR, Core::FontWeight::BOLD }, false);  // 슬롯 번호 칸 (편집 불가)
            setCell(CombatGemColumn::COLUMN_KIND, gem.m_kind, readonlyStyle, false);  // 보석 종류 칸 (편집 불가)
            setCell(CombatGemColumn::COLUMN_CURRENT_LEVEL, gem.m_currentLevel, readonlyStyle, false);  // 현재 레벨 칸 (편집 불가)
            setCell(CombatGemColumn::COLUMN_TARGET_LEVEL, gem.m_targetLevel, UI::GridCellStyle{ Theme::INPUT_BACK_COLOR,  // 목표 레벨 칸 (편집 가능, 바뀌었으면 강조색 · 굵게)
                gem.m_hasChange ? Theme::UP_TEXT_COLOR : Theme::TEXT_COLOR, gem.m_hasChange ? Core::FontWeight::BOLD : Core::FontWeight::NORMAL }, true);
        }
    }

    // 목록형 카드 다시 채우기 (구분 행 = 굵은 제목, 숫자 행 = 목표 칸 편집, 선택 행 = 위 선택 상자로 고르기, 읽기 전용 카드 = 배치할 때 채움)
    void CombatSimulatorView::ShowCard(CombatCard card, std::vector<CombatListRow> rows)
    {
        const std::size_t cardIndex{ static_cast<std::size_t>(card) };  // 카드 번호
        if (cardIndex >= CARD_COUNT) return;  // 범위 밖 카드면 무시

        ListCard& listCard{ m_cards[cardIndex] };  // 카드 참조
        UI::Grid& grid{ *listCard.m_grid };  // 카드의 표
        const std::size_t previousCount{ listCard.m_rows.size() };  // 바뀌기 전 행 수
        listCard.m_rows = std::move(rows);  // 행 목록 보관

        // 표 대신 안내를 보일지: 조회 전 · 줄이 하나도 없다는 안내 행 하나뿐일 때 (연마)
        if (listCard.m_rows.empty()) listCard.m_emptyText = std::wstring{ CARD_EMPTY_TEXTS[cardIndex] };  // 조회 안내
        else if (!listCard.m_isReadOnly && std::ranges::all_of(listCard.m_rows, [](const CombatListRow& row) { return row.m_kind == CombatRowKind::ROW_INFO; }))  // 고칠 줄이 없으면
        {
            listCard.m_emptyText = std::format(LIST_EMPTY_FORMAT, listCard.m_rows.front().m_label, listCard.m_rows.front().m_current);  // 안내 행 글자
        }
        else listCard.m_emptyText.clear();  // 표를 보임
        const bool hasTable{ listCard.m_emptyText.empty() };  // 표를 보이는지
        grid.SetVisible(hasTable);  // 표
        listCard.m_combo->SetVisible(hasTable && !listCard.m_isReadOnly);  // 선택 상자 (고치는 카드만)
        listCard.m_hint->SetVisible(hasTable && !listCard.m_isReadOnly);  // 선택한 행 안내 (고치는 카드만)

        if (listCard.m_isReadOnly)  // 읽기 전용 카드는 글자 폭을 재서 채워야 하니 다음 배치에서
        {
            listCard.m_filledWidth = 0.0f;  // 다시 채우기 표시
            InvalidateLayout();  // 줄 수에 맞춰 카드 높이도 다시 계산
            return;  // 처리 끝
        }
        if (previousCount != listCard.m_rows.size()) InvalidateLayout();  // 행 수가 바뀌면 카드 높이를 다시 계산

        const UI::GridCellStyle readonlyStyle{ Theme::READONLY_BACK_COLOR, Theme::TEXT_COLOR };  // 읽기 전용 칸 모양
        const UI::GridCellStyle labelStyle{ Theme::LABEL_BACK_COLOR, Theme::HEADER_TEXT_COLOR, Core::FontWeight::NORMAL };  // 항목 이름 칸 모양
        const UI::GridCellStyle headerStyle{ Theme::HEADER_BACK_COLOR, Theme::TOTAL_TEXT_COLOR, Core::FontWeight::BOLD };  // 구분 제목 행 모양

        grid.SetRowCount(listCard.m_rows.size());  // 행 개수 맞추기
        for (std::size_t row{}; row < listCard.m_rows.size(); ++row)  // 행마다
        {
            const CombatListRow& item{ listCard.m_rows[row] };  // 이번 행
            const bool isHeader{ item.m_kind == CombatRowKind::ROW_HEADER };  // 구분 제목 행 여부
            const bool isNumber{ item.m_kind == CombatRowKind::ROW_NUMBER };  // 숫자 입력 행 여부

            const auto setCell{ [&grid, row](std::size_t column, const std::wstring& text, const UI::GridCellStyle& style, bool isEditable)  // 칸 하나를 채우는 람다
            {
                grid.SetCellText(row, column, text);  // 칸 글자 설정
                grid.SetCellStyle(row, column, style);  // 칸 모양 설정
                grid.SetCellEditable(row, column, isEditable);  // 칸 편집 가능 여부 설정
            } };

            const UI::GridCellStyle targetStyle{ isNumber ? Theme::INPUT_BACK_COLOR : Theme::CELL_BACK_COLOR, item.m_hasChange ? Theme::UP_TEXT_COLOR : Theme::TEXT_COLOR,  // 목표 칸 모양 (바뀌었으면 강조색 · 굵게)
                item.m_hasChange ? Core::FontWeight::BOLD : Core::FontWeight::NORMAL };

            setCell(LIST_LABEL_COLUMN, item.m_label, isHeader ? headerStyle : labelStyle, false);  // 항목 이름 칸
            setCell(LIST_CURRENT_COLUMN, item.m_current, isHeader ? headerStyle : readonlyStyle, false);  // 현재 값 칸
            setCell(LIST_TARGET_COLUMN, item.m_target, isHeader ? headerStyle : targetStyle, isNumber);  // 목표 값 칸 (숫자 행만 편집 가능)
        }
        SyncCardEditor(cardIndex);  // 선택 상자 · 안내 갱신
    }

    // 순위 행 보관 (열 너비를 글자 폭으로 재야 해서 표는 다음 배치에서 채움)
    void CombatSimulatorView::ShowEfficiency(std::vector<CombatEfficiencyRow> rows, std::wstring emptyTitle, std::wstring emptyHint)
    {
        m_efficiencyRows = std::move(rows);  // 행 목록 보관
        m_efficiencyEmptyTitle = std::move(emptyTitle);  // 빈 상태 제목
        m_efficiencyEmptyHint = std::move(emptyHint);  // 빈 상태 안내
        m_efficiencyGrid.SetVisible(!m_efficiencyRows.empty());  // 행이 있을 때만 표를 보임
        m_efficiencyFilledWidth = 0.0f;  // 다시 채우기 표시
        InvalidateLayout();  // 행 수에 맞춰 카드 높이도 다시 계산
    }

    void CombatSimulatorView::SetEfficiencyNote(std::wstring text, bool isError)  // 순위 카드 안내 글자 설정
    {
        m_efficiencyNote.SetText(std::move(text));  // 글자 반영
        m_efficiencyNote.SetColor(isError ? Theme::ALERT_TEXT_COLOR : Theme::MUTED_TEXT_COLOR);  // 오류면 경고색, 아니면 흐린 색
        InvalidateLayout();  // 줄 수에 맞춰 카드 높이를 다시 계산
    }

    void CombatSimulatorView::SetPriceRefresh(bool isBusy, bool isEnabled)  // 시세 갱신 버튼 상태 설정
    {
        m_priceButton.SetEnabled(isEnabled && !isBusy);  // 갱신 중 · 조회 전에는 비활성
        m_priceButton.SetText(std::wstring{ isBusy ? PRICE_BUSY_TEXT : PRICE_REFRESH_TEXT });  // 갱신 중이면 글자를 바꿈
    }

    // 열마다 가장 넓은 글자 + 여백 (이 너비면 어느 칸도 잘리지 않음)
    CombatSimulatorView::EfficiencyWidths CombatSimulatorView::MeasureEfficiency(bool isShort) const
    {
        const auto& headers{ isShort ? EFFICIENCY_SHORT_HEADERS : EFFICIENCY_HEADERS };  // 너비에 맞는 머리글
        constexpr Core::TextStyle HEADER_STYLE{ Theme::FONT_SIZE_SMALL, Core::FontWeight::NORMAL, Core::TextAlign::LEADING };  // 표 머리글과 같은 글자 모양
        EfficiencyWidths widths{};  // 열 너비
        for (std::size_t column{}; column < EFFICIENCY_COLUMN_COUNT; ++column)  // 머리글 너비부터
        {
            widths[column] = m_measureRenderer->MeasureString(headers[column], HEADER_STYLE, MEASURE_WIDTH).m_width + GRID_CELL_MARGIN;  // 머리글 + 여백
        }
        for (const CombatEfficiencyRow& row : m_efficiencyRows)  // 행마다
        {
            const std::array<std::wstring, EFFICIENCY_COLUMN_COUNT> texts{ GetEfficiencyTexts(row, isShort) };  // 열 글자
            for (std::size_t column{}; column < EFFICIENCY_COLUMN_COUNT; ++column)  // 열마다
            {
                const Core::TextStyle style{ Theme::FONT_SIZE_NORMAL, EFFICIENCY_WEIGHTS[column], EFFICIENCY_ALIGNS[column] };  // 칸 글자 모양
                widths[column] = std::max(widths[column], m_measureRenderer->MeasureString(texts[column], style, MEASURE_WIDTH).m_width + GRID_CELL_MARGIN);  // 더 넓은 쪽
            }
        }
        for (float& width : widths) width = std::ceil(width);  // 소수점 올림 (경계가 정수로 맞춰짐)
        return widths;  // 열 너비 반환
    }

    // 순위 표 채우기: 한 줄 이름이 다 들어가면 한 줄, 모자라면 두 줄 이름 (내용 · 너비가 바뀌었을 때만 → 스크롤로 다시 배치할 때는 그대로)
    void CombatSimulatorView::FillEfficiencyGrid(float gridWidth)
    {
        if (m_efficiencyFilledWidth == gridWidth) return;  // 바뀐 게 없으면 건너뜀
        m_efficiencyFilledWidth = gridWidth;  // 채운 너비 기억
        m_efficiencyGrid.SetRowCount(m_efficiencyRows.size());  // 행 개수 맞추기
        if (m_efficiencyRows.empty()) return;  // 빈 상태 문구는 RenderCards가 그림

        const auto sum{ [](const EfficiencyWidths& values) { return std::accumulate(values.begin(), values.end(), 0.0f); } };  // 너비 합
        EfficiencyWidths widths{ MeasureEfficiency(false) };  // 한 줄 이름 너비
        const bool isShort{ sum(widths) > gridWidth };  // 모자라면 두 줄 이름으로
        if (isShort) widths = MeasureEfficiency(true);  // 두 줄 이름 너비
        widths[EFFICIENCY_NAME_COLUMN] += std::max(gridWidth - sum(widths), 0.0f);  // 남는 너비는 이름 열로

        m_efficiencyGrid.SetColumns(MakeEfficiencyColumns(widths, isShort));  // 열 너비 반영 (모든 칸이 비워짐)
        m_efficiencyRowHeight = isShort ? EFFICIENCY_SHORT_ROW_HEIGHT : Theme::GRID_ROW_HEIGHT;  // 줄 수에 맞는 행 높이
        m_efficiencyGrid.SetRowHeight(m_efficiencyRowHeight);  // 표에 반영
        for (std::size_t row{}; row < m_efficiencyRows.size(); ++row)  // 행마다
        {
            const CombatEfficiencyRow& item{ m_efficiencyRows[row] };  // 이번 행
            const Core::Color& valueColor{ item.m_isProfit ? Theme::HIGHLIGHT_TEXT_COLOR : (item.m_isPriceMissing ? Theme::MUTED_TEXT_COLOR : Theme::TEXT_COLOR) };  // 이득 = 금색, 시세 없음 = 흐린 색
            const Core::Color& backColor{ row == 0 && !item.m_isPriceMissing ? Theme::HIGHLIGHT_BACK_COLOR : Theme::READONLY_BACK_COLOR };  // 1위 행은 강조 바탕
            const std::array<std::wstring, EFFICIENCY_COLUMN_COUNT> texts{ GetEfficiencyTexts(item, isShort) };  // 열 글자
            for (std::size_t column{}; column < EFFICIENCY_COLUMN_COUNT; ++column)  // 열마다
            {
                m_efficiencyGrid.SetCellText(row, column, texts[column]);  // 칸 글자
                m_efficiencyGrid.SetCellStyle(row, column, UI::GridCellStyle{ backColor, valueColor, EFFICIENCY_WEIGHTS[column] });  // 읽기 전용 칸 모양
            }
        }
    }

    // 읽기 전용 표 채우기: 다 들어가면 한 줄, 모자라면 항목 · 이유 글자를 띄어쓰기에서 줄바꿈 (행 높이는 가장 긴 줄 수에 맞춤 → 잘리는 글자 없음)
    void CombatSimulatorView::FillReadOnlyGrid(ListCard& card, float gridWidth)
    {
        if (card.m_filledWidth == gridWidth) return;  // 바뀐 게 없으면 건너뜀
        card.m_filledWidth = gridWidth;  // 채운 너비 기억

        // 열마다 가장 긴 글자 너비 (굵게 기준 → 보통 글자도 넉넉히 들어감)
        constexpr Core::TextStyle CELL_STYLE{ Theme::FONT_SIZE_NORMAL, Core::FontWeight::BOLD, Core::TextAlign::LEADING };  // 칸 글자 모양
        std::array<float, LIST_COLUMN_COUNT> widths{};  // 열 너비
        for (const CombatListRow& row : card.m_rows)  // 행마다
        {
            const std::array<const std::wstring*, LIST_COLUMN_COUNT> texts{ &row.m_label, &row.m_current, &row.m_target };  // 열 글자
            for (std::size_t column{}; column < LIST_COLUMN_COUNT; ++column)  // 열마다
            {
                widths[column] = std::max(widths[column], std::ceil(m_measureRenderer->MeasureString(*texts[column], CELL_STYLE, MEASURE_WIDTH).m_width) + GRID_CELL_MARGIN);  // 더 넓은 쪽
            }
        }

        // 남으면 이유 열로, 모자라면 현재 열은 그대로 두고 항목 · 이유 열을 줄바꿈
        const float freeWidth{ std::max(gridWidth - widths[LIST_CURRENT_COLUMN], 0.0f) };  // 현재 열을 뺀 너비
        if (widths[LIST_LABEL_COLUMN] + widths[LIST_TARGET_COLUMN] > freeWidth) widths[LIST_LABEL_COLUMN] = std::min(widths[LIST_LABEL_COLUMN], freeWidth * WRAP_LABEL_RATIO);  // 항목 열을 줄임
        widths[LIST_TARGET_COLUMN] = std::max(freeWidth - widths[LIST_LABEL_COLUMN], 0.0f);  // 이유 열 = 나머지

        std::vector<UI::GridColumn> columns;  // 열 목록
        columns.reserve(LIST_COLUMN_COUNT);  // 열 개수만큼 메모리 미리 확보
        for (std::size_t column{}; column < LIST_COLUMN_COUNT; ++column) columns.push_back(UI::GridColumn{ std::wstring{ LIST_HEADERS[column] }, widths[column], Core::TextAlign::LEADING });  // 머리글 · 너비 · 왼쪽 정렬
        card.m_grid->SetColumns(std::move(columns));  // 열 너비 반영 (모든 칸이 비워짐)
        card.m_grid->SetRowCount(card.m_rows.size());  // 행 개수 맞추기

        std::size_t maxLines{ 1 };  // 가장 긴 줄 수
        for (std::size_t row{}; row < card.m_rows.size(); ++row)  // 행마다
        {
            const CombatListRow& item{ card.m_rows[row] };  // 이번 행
            const bool isHeader{ item.m_kind == CombatRowKind::ROW_HEADER };  // 구분 제목 행 여부
            const std::array<const std::wstring*, LIST_COLUMN_COUNT> texts{ &item.m_label, &item.m_current, &item.m_target };  // 열 글자
            for (std::size_t column{}; column < LIST_COLUMN_COUNT; ++column)  // 열마다
            {
                WrappedText wrapped{ WrapText(*m_measureRenderer, *texts[column], CELL_STYLE, widths[column] - GRID_CELL_MARGIN) };  // 열 너비에 맞춘 글자
                maxLines = std::max(maxLines, wrapped.m_lineCount);  // 가장 긴 줄 수
                const bool isChanged{ column == LIST_TARGET_COLUMN && item.m_hasChange };  // 바뀐 목표 칸
                const Core::Color& textColor{ isHeader ? Theme::TOTAL_TEXT_COLOR : (isChanged ? Theme::UP_TEXT_COLOR : Theme::TEXT_COLOR) };  // 제목 = 청록, 바뀜 = 강조색
                card.m_grid->SetCellText(row, column, std::move(wrapped.m_text));  // 칸 글자
                card.m_grid->SetCellStyle(row, column, UI::GridCellStyle{ Theme::READONLY_BACK_COLOR, textColor, isHeader || isChanged ? Core::FontWeight::BOLD : Core::FontWeight::NORMAL });  // 칸 모양
            }
        }
        card.m_grid->SetRowHeight(READ_ONLY_ROW_PADDING + READ_ONLY_LINE_HEIGHT * static_cast<float>(maxLines));  // 줄 수에 맞는 행 높이
    }

    // 선택한 행에 맞춰 선택 상자 · 안내 갱신 (선택지가 있는 행이면 상자를 켜고 목표를 표시)
    void CombatSimulatorView::SyncCardEditor(std::size_t cardIndex)
    {
        ListCard& card{ m_cards[cardIndex] };  // 카드 참조
        if (card.m_isReadOnly) return;  // 읽기 전용 카드는 고칠 것이 없음 (표에 전체 글자가 보임)
        const std::optional<std::size_t> selected{ card.m_grid->GetSelectedRow() };  // 표에서 선택한 행 번호
        const CombatListRow* row{ selected.has_value() && *selected < card.m_rows.size() ? &card.m_rows[*selected] : nullptr };  // 선택한 행의 내용 (없으면 빈 포인터)
        if (row == nullptr || row->m_kind == CombatRowKind::ROW_HEADER)  // 선택한 행이 없거나 구분 제목이면
        {
            card.m_combo->SetItems({});  // 선택지 비움
            card.m_combo->SetEnabled(false);  // 선택 상자 비활성
            card.m_hint->SetText(std::wstring{ HINT_DEFAULT_TEXT });  // 기본 안내 글자 표시
            return;  // 처리 끝
        }
        const bool isChoice{ row->m_kind == CombatRowKind::ROW_CHOICE };  // 선택 행 여부
        card.m_combo->SetItems(isChoice ? row->m_choices : std::vector<std::wstring>{});  // 선택 행이면 선택지 설정, 아니면 비움
        card.m_combo->SetSelectedIndex(isChoice ? row->m_selectedChoice : std::nullopt);  // 선택 행이면 현재 목표 선택지 표시
        card.m_combo->SetEnabled(isChoice);  // 선택 행일 때만 선택 상자 활성
        const bool isNumber{ row->m_kind == CombatRowKind::ROW_NUMBER };  // 숫자 입력 행 여부
        card.m_hint->SetText(isNumber ? std::format(HINT_NUMBER_FORMAT, row->m_label, row->m_current, row->m_target)  // 안내 글자: 숫자 행만 입력 방법을 덧붙임
            : std::format(HINT_CHOICE_FORMAT, row->m_label, row->m_current, row->m_target));  // 선택 행 · 계산 제외 행
    }

    // 선택 상자에서 고름 → 선택한 행의 선택지 글자를 알림
    void CombatSimulatorView::OnCardChoice(std::size_t cardIndex)
    {
        ListCard& card{ m_cards[cardIndex] };  // 카드 참조
        const std::optional<std::size_t> selectedRow{ card.m_grid->GetSelectedRow() };  // 표에서 선택한 행 번호
        const std::optional<std::size_t> choice{ card.m_combo->GetSelectedIndex() };  // 선택 상자에서 고른 선택지 번호
        if (!selectedRow.has_value() || !choice.has_value() || *selectedRow >= card.m_rows.size()) return;  // 선택한 행 · 선택지가 없거나 범위 밖이면 무시

        const CombatListRow& row{ card.m_rows[*selectedRow] };  // 선택한 행
        if (row.m_kind != CombatRowKind::ROW_CHOICE || *choice >= row.m_choices.size()) return;  // 선택 행이 아니거나 선택지 번호가 범위 밖이면 무시

        const std::wstring chosenText{ row.m_choices[*choice] };   // 알림 뒤 표가 다시 채워지므로 복사해서 넘김
        if (const auto onCardEdited{ m_onCardEdited }) onCardEdited(static_cast<CombatCard>(cardIndex), *selectedRow, chosenText);  // 등록된 콜백이 있으면 카드 · 행 · 선택지 글자를 알림
    }

    // 히어로 · KPI 글자 보관 + 배율 내역 · 추정 안내 반영
    void CombatSimulatorView::ShowResult(CombatResultText result)
    {
        m_result = std::move(result);  // 히어로 띠는 그릴 때 사용
        m_factorLabel.SetText(m_result.m_factors);  // 배율 내역 글자 반영
        m_noteLabel.SetText(BuildNoteText(m_result.m_note));  // 안내 문구 반영 (서포터 · 공격력 요소 안내 포함)
        InvalidateLayout();  // 줄 수에 맞춰 높이를 다시 계산
    }

    void CombatSimulatorView::Render(Core::Renderer& renderer, const Core::RectF& contentArea)  // 화면 그리기
    {
        m_measureRenderer = &renderer;  // 배치하는 동안 글자 폭을 잴 렌더러
        LayoutPage(contentArea);  // 배치 계산 (크기 · 내용이 같으면 건너뜀)
        m_measureRenderer = nullptr;  // 배치가 끝나면 비움

        PageLayout::DrawFieldLabel(renderer, m_nameLabelBounds, NAME_TEXT);  // "캐릭터"
        PageLayout::DrawFieldLabel(renderer, m_gemTargetLabelBounds, GEM_TARGET_TEXT);  // "모든 보석 목표 레벨"
        RenderHero(renderer);  // 히어로 띠
        RenderCards(renderer);  // 카드 바탕 · 제목 · 빈 안내
        m_host.Render(renderer);  // 부품 그리기 (펼친 목록은 맨 위)
        RenderScrollThumb(renderer);  // 화면 스크롤 막대
    }

    void CombatSimulatorView::RequestSearch()  // 조회 요청 보내기
    {
        m_nameBox.CommitComposition();   // 조합 중인 한글 마지막 글자까지 포함
        if (const auto onSearch{ m_onSearch }) onSearch(m_nameBox.GetText());  // 등록된 콜백이 있으면 이름을 알림
    }

    // 입력 줄 → 히어로 띠 → 배율 내역 → 순위 | 보석 → 장비 | 마력 주입 → 연마 | 각인 · 아크 그리드 → 계산 내역 → 계산 제외 → 추정 안내
    float CombatSimulatorView::PlacePage(Core::RectF area, [[maybe_unused]] float viewHeight)
    {
        const float width{ area.m_right - area.m_left };  // 본문 너비
        PlaceInputs(area);  // 입력 줄
        m_heroBounds = PageLayout::TakeTop(area, PageLayout::HERO_BAND_HEIGHT);  // 히어로 띠

        // 배율 내역 (조회 전이면 자리도 없음)
        const bool hasFactors{ !m_factorLabel.GetText().empty() };  // 보여 줄 글자가 있는지
        m_factorLabel.SetVisible(hasFactors);  // 없으면 숨김
        if (hasFactors) m_factorLabel.SetBounds(PageLayout::TakeTop(area, GetTextHeight(m_factorLabel, width, FACTOR_LINE_HEIGHT)));  // 보통 한 줄

        // 순위(크게) | 보석: 오른쪽 열이 300보다 좁아지면 아래로
        if (PageLayout::CanSplitBody(area, RANK_CARD_MIN_WIDTH))  // 옆에 놓을 수 있으면
        {
            const PageLayout::BodyColumns columns{ PageLayout::SplitBody(area) };  // 왼쪽 넓게 · 오른쪽 좁게
            const float height{ std::max(GetRankHeight(columns.m_main.GetWidth()), GetGemHeight(columns.m_side.GetWidth())) };  // 두 카드 아래를 맞춤
            const float bottom{ area.m_top + height };  // 카드 아래
            PlaceRankCard(Core::RectF{ columns.m_main.m_left, area.m_top, columns.m_main.m_right, bottom });  // 순위 카드
            PlaceGemCard(Core::RectF{ columns.m_side.m_left, area.m_top, columns.m_side.m_right, bottom });  // 보석 카드
            static_cast<void>(PageLayout::TakeTop(area, height));  // 쓴 만큼 아래로
        }
        else  // 좁으면 한 줄에 하나씩
        {
            PlaceRankCard(PageLayout::TakeTop(area, GetRankHeight(width)));  // 순위 카드
            PlaceGemCard(PageLayout::TakeTop(area, GetGemHeight(width)));  // 보석 카드
        }

        ListCard& enchantCard{ m_cards[static_cast<std::size_t>(CombatCard::CARD_ACCESSORY)] };  // 마력 주입 효과
        ListCard& polishCard{ m_cards[static_cast<std::size_t>(CombatCard::CARD_ARK_GRID)] };  // 연마 효과
        ListCard& excludedCard{ m_cards[static_cast<std::size_t>(CombatCard::CARD_BRACELET)] };  // 계산 제외
        ListCard& breakdownCard{ m_cards[static_cast<std::size_t>(CombatCard::CARD_PASSIVE)] };  // 계산 내역
        ListCard& setupCard{ m_cards[static_cast<std::size_t>(CombatCard::CARD_ENGRAVING)] };  // 각인 · 아크 그리드
        if (width >= TWO_COLUMN_MIN_WIDTH)  // 넓으면 두 칸씩 (아래를 맞춤)
        {
            const auto takeRow{ [&area](float height) { return PageLayout::SplitColumns(PageLayout::TakeTop(area, height), TWO_COLUMNS, PageLayout::CARD_GAP); } };  // 한 줄을 두 칸으로
            const float columnWidth{ (width - PageLayout::CARD_GAP) * HALF };  // 한 칸 너비
            const std::vector<Core::RectF> upper{ takeRow(std::max(GetGearHeight(), GetListHeight(enchantCard, columnWidth))) };  // 장비 | 마력 주입 효과
            PlaceGearCard(upper.front());  // 장비 카드
            PlaceListCard(enchantCard, upper.back());  // 마력 주입 효과 카드
            const std::vector<Core::RectF> lower{ takeRow(std::max(GetListHeight(polishCard, columnWidth), GetListHeight(setupCard, columnWidth))) };  // 연마 효과 | 각인 · 아크 그리드
            PlaceListCard(polishCard, lower.front());  // 연마 효과 카드
            PlaceListCard(setupCard, lower.back());  // 각인 · 아크 그리드 카드
        }
        else  // 좁으면 한 줄에 하나씩
        {
            PlaceGearCard(PageLayout::TakeTop(area, GetGearHeight()));  // 장비 카드
            for (ListCard* card : { &enchantCard, &polishCard, &setupCard }) PlaceListCard(*card, PageLayout::TakeTop(area, GetListHeight(*card, width)));  // 마력 주입 · 연마 · 각인과 아크 그리드
        }
        PlaceListCard(breakdownCard, PageLayout::TakeTop(area, GetListHeight(breakdownCard, width)));  // 계산 내역 (행이 많아 한 줄 전체)
        PlaceListCard(excludedCard, PageLayout::TakeTop(area, GetListHeight(excludedCard, width)));  // 계산 제외 (이유가 길어 늘 한 줄 전체)

        const Core::RectF noteBounds{ PageLayout::TakeTop(area, GetTextHeight(m_noteLabel, width, NOTE_MIN_HEIGHT)) };  // 추정 안내
        m_noteLabel.SetBounds(noteBounds);  // 안내 문구 놓기
        return noteBounds.m_bottom;  // 마지막 내용의 아래쪽
    }

    // 입력 줄: 캐릭터 · [조회] · 모든 보석 목표 레벨 · 상태 글자
    void CombatSimulatorView::PlaceInputs(Core::RectF& area)
    {
        constexpr std::array<PageLayout::FieldSize, 4> FIELDS{ { { NAME_BOX_WIDTH, 0.0f }, { SEARCH_BUTTON_WIDTH, 0.0f }, { GEM_TARGET_BOX_WIDTH, 0.0f }, { STATUS_MIN_WIDTH, STATUS_WEIGHT } } };  // 놓는 순서 (합 832 → 가장 좁은 본문 852에 한 줄)
        const std::vector<PageLayout::FieldLabel> slots{ PageLayout::LayoutFieldRow(area, FIELDS) };  // 자리 계산
        std::size_t index{};  // 놓을 순서
        m_nameLabelBounds = slots[index].m_labelBounds;  // "캐릭터" 자리
        m_nameBox.SetBounds(slots[index++].m_controlBounds);  // 이름 칸
        m_searchButton.SetBounds(slots[index++].m_controlBounds);  // 조회 버튼
        m_gemTargetLabelBounds = slots[index].m_labelBounds;  // "모든 보석 목표 레벨" 자리
        m_gemTargetBox.SetBounds(slots[index++].m_controlBounds);  // 보석 전체 목표
        m_statusLabel.SetBounds(slots[index].m_controlBounds);  // 상태 글자는 남은 너비
    }

    float CombatSimulatorView::GetTextHeight(const UI::Label& label, float width, float minHeight) const   // 줄바꿈까지 넣은 글자 높이
    {
        if (label.GetText().empty()) return minHeight;  // 글자가 없으면 최소 높이
        return std::max(minHeight, std::ceil(label.MeasureHeight(*m_measureRenderer, width)));  // 줄 수에 맞는 높이
    }

    // 순위 카드 높이: 제목 / 안내 / 표 (행이 많으면 표 안에서 스크롤)
    float CombatSimulatorView::GetRankHeight(float width)
    {
        FillEfficiencyGrid(std::max(width - PageLayout::GRID_CARD_INSET - PageLayout::GRID_CARD_INSET, 0.0f));  // 행 높이가 이름 줄 수에 달려 있어 먼저 채움
        const std::size_t rows{ std::clamp(m_efficiencyRows.size(), MIN_RANK_ROWS, MAX_RANK_ROWS) };  // 보이는 행 수
        return GetGridCardHeight(rows, m_efficiencyRowHeight) + GetTextHeight(m_efficiencyNote, GetInnerWidth(width), NOTE_MIN_HEIGHT) + INNER_GAP;  // 안내 줄까지
    }

    // 보석 카드 높이: 제목 / 요약 / 기량 / 표 (보석이 없으면 표 없이)
    float CombatSimulatorView::GetGemHeight(float width) const
    {
        const float headHeight{ GetTextHeight(m_gemLabel, GetInnerWidth(width), SUMMARY_MIN_HEIGHT) + INNER_GAP + Theme::CONTROL_HEIGHT + INNER_GAP };  // 요약 · 기량 줄
        if (m_gemGrid.GetRowCount() == 0) return PageLayout::CARD_HEADER_HEIGHT + headHeight + INNER_GAP;  // 표 없음
        return GetGridCardHeight(m_gemGrid.GetRowCount(), Theme::GRID_ROW_HEIGHT_COMPACT) + headHeight;  // 표까지
    }

    float CombatSimulatorView::GetGearHeight() const   // 장비 카드 높이
    {
        return GetGridCardHeight(m_gearGrid.GetRowCount(), Theme::GRID_ROW_HEIGHT_COMPACT);  // 모든 부위가 보이는 높이
    }

    // 목록형 카드 높이: 고치는 카드 = 선택 상자 · 안내 + 표 (12행까지), 읽기 전용 카드 = 모든 행
    float CombatSimulatorView::GetListHeight(ListCard& card, float width)
    {
        if (!card.m_emptyText.empty()) return EMPTY_CARD_HEIGHT;  // 안내만
        if (card.m_isReadOnly)  // 읽기 전용이면
        {
            FillReadOnlyGrid(card, std::max(width - PageLayout::GRID_CARD_INSET - PageLayout::GRID_CARD_INSET, 0.0f));  // 행 높이가 줄 수에 달려 있어 먼저 채움
            return PageLayout::CARD_HEADER_HEIGHT + card.m_grid->GetPreferredHeight() + GRID_HEIGHT_ALLOWANCE + INNER_GAP;  // 모든 행
        }
        return GetGridCardHeight(std::min(card.m_rows.size(), MAX_LIST_ROWS), Theme::GRID_ROW_HEIGHT_COMPACT) + Theme::CONTROL_HEIGHT + INNER_GAP + HINT_HEIGHT + INNER_GAP;  // 선택 상자 · 안내까지
    }

    // 순위 카드: 제목 오른쪽 [시세 갱신] / 안내 / 표
    void CombatSimulatorView::PlaceRankCard(const Core::RectF& bounds)
    {
        m_rankPanel.m_bounds = bounds;  // 카드 영역 기록
        const float left{ bounds.m_left + PageLayout::CARD_PADDING };  // 안쪽 왼쪽
        const float right{ std::max(left, bounds.m_right - PageLayout::CARD_PADDING) };  // 안쪽 오른쪽
        const float buttonTop{ bounds.m_top + (PageLayout::CARD_HEADER_HEIGHT - Theme::CONTROL_HEIGHT) * HALF };  // 버튼 위쪽 (제목 줄 세로 가운데)
        m_priceButton.SetBounds(Core::RectF{ right - PRICE_BUTTON_WIDTH, buttonTop, right, buttonTop + Theme::CONTROL_HEIGHT });  // 시세 갱신 버튼

        const float noteTop{ bounds.m_top + PageLayout::CARD_HEADER_HEIGHT };  // 안내 위쪽
        const float noteBottom{ noteTop + GetTextHeight(m_efficiencyNote, right - left, NOTE_MIN_HEIGHT) };  // 안내 아래쪽
        m_efficiencyNote.SetBounds(Core::RectF{ left, noteTop, right, noteBottom });  // 안내 글자
        const Core::RectF gridBounds{ GetGridBounds(bounds, noteBottom + INNER_GAP) };  // 표 자리
        m_efficiencyGrid.SetBounds(gridBounds);  // 표
        m_rankEmptyBounds = gridBounds;  // 순위가 없으면 같은 자리에 안내
    }

    // 보석 카드: 요약 / 기량 (계산 제외) / 표
    void CombatSimulatorView::PlaceGemCard(const Core::RectF& bounds)
    {
        m_gemPanel.m_bounds = bounds;  // 카드 영역 기록
        const float left{ bounds.m_left + PageLayout::CARD_PADDING };  // 안쪽 왼쪽
        const float right{ std::max(left, bounds.m_right - PageLayout::CARD_PADDING) };  // 안쪽 오른쪽
        float top{ bounds.m_top + PageLayout::CARD_HEADER_HEIGHT };  // 줄 위쪽 위치
        const float summaryBottom{ top + GetTextHeight(m_gemLabel, right - left, SUMMARY_MIN_HEIGHT) };  // 요약 아래쪽
        m_gemLabel.SetBounds(Core::RectF{ left, top, right, summaryBottom });  // 보석 요약
        top = summaryBottom + INNER_GAP;  // 다음 줄로 이동
        const float boxLeft{ std::max(left, right - QUALITY_BOX_WIDTH) };  // 기량 칸 왼쪽
        m_qualityLabel.SetBounds(Core::RectF{ left, top, std::max(left, boxLeft - LABEL_GAP), top + Theme::CONTROL_HEIGHT });  // 기량 안내 (가장 긴 글자 183 → 카드 300에서 194)
        m_qualityBox.SetBounds(Core::RectF{ boxLeft, top, right, top + Theme::CONTROL_HEIGHT });  // 기량 칸
        m_gemGrid.SetBounds(GetGridBounds(bounds, top + Theme::CONTROL_HEIGHT + INNER_GAP));  // 보석 표
    }

    void CombatSimulatorView::PlaceGearCard(const Core::RectF& bounds)   // 장비 카드와 표 놓기
    {
        m_gearPanel.m_bounds = bounds;  // 카드 영역 기록
        m_gearGrid.SetBounds(GetGridBounds(bounds, bounds.m_top + PageLayout::CARD_HEADER_HEIGHT));  // 장비 표
    }

    // 목록형 카드: (고치는 카드) 선택 상자 / 선택한 행 안내 / 표, (읽기 전용 카드) 표만
    void CombatSimulatorView::PlaceListCard(ListCard& card, const Core::RectF& bounds)
    {
        card.m_panel.m_bounds = bounds;  // 카드 영역 기록
        float top{ bounds.m_top + PageLayout::CARD_HEADER_HEIGHT };  // 줄 위쪽 위치
        if (!card.m_isReadOnly)  // 고치는 카드면
        {
            const float left{ bounds.m_left + PageLayout::CARD_PADDING };  // 안쪽 왼쪽
            const float right{ std::max(left, bounds.m_right - PageLayout::CARD_PADDING) };  // 안쪽 오른쪽
            card.m_combo->SetBounds(Core::RectF{ left, top, std::min(right, left + CHOICE_BOX_MAX_WIDTH), top + Theme::CONTROL_HEIGHT });  // 선택 상자 (펼친 목록이 표 위에 덮임)
            top += Theme::CONTROL_HEIGHT + INNER_GAP;  // 다음 줄로 이동
            card.m_hint->SetBounds(Core::RectF{ left, top, right, top + HINT_HEIGHT });  // 선택한 행 안내
            top += HINT_HEIGHT + INNER_GAP;  // 다음 줄로 이동
        }
        card.m_grid->SetBounds(GetGridBounds(bounds, top));  // 표
    }

    // 히어로 = 예상 전투력, KPI = 실제 전투력 · 증감 · 아이템 레벨 · 순위 1위의 1%당 골드
    void CombatSimulatorView::RenderHero(Core::Renderer& renderer) const
    {
        const Core::Color& changeColor{ m_result.m_isUp ? Theme::UP_TEXT_COLOR : (m_result.m_isDown ? Theme::DOWN_TEXT_COLOR : Theme::MUTED_TEXT_COLOR) };  // 오르면 상승색, 내리면 하락색
        const bool hasTop{ !m_efficiencyRows.empty() };  // 순위가 있는지
        const PageLayout::HeroCard hero{ m_result.m_predictedLabel.empty() ? std::wstring{ HERO_LABEL } : m_result.m_predictedLabel, m_result.m_predictedPower, m_result.m_heroSub,  // 이름 · 값 · 설명
            m_result.m_hasResult ? Theme::HIGHLIGHT_TEXT_COLOR : Theme::MUTED_TEXT_COLOR };  // 조회 전이면 흐린 색
        const std::array<PageLayout::KpiItem, 4> items{ {  // 보조 숫자 네 칸
            { std::wstring{ KPI_CURRENT_LABEL }, m_result.m_currentPower, std::wstring{} },  // 실제 전투력
            { std::wstring{ KPI_CHANGE_LABEL }, m_result.m_change, m_result.m_changeSub, changeColor },  // 증감
            { std::wstring{ KPI_ITEM_LEVEL_LABEL }, m_result.m_itemLevel, std::wstring{} },  // 아이템 레벨
            { std::wstring{ KPI_TOP_LABEL }, hasTop ? m_efficiencyRows.front().m_goldPerPercent : std::wstring{ NO_VALUE_TEXT }, hasTop ? m_efficiencyRows.front().m_kpiName : std::wstring{} } } };  // 순위 1위
        PageLayout::DrawHeroBand(renderer, m_heroBounds, hero, items);  // 띠 그리기
    }

    // 카드 바탕 · 제목 · 오른쪽 안내, 내용이 없으면 가운데 안내
    void CombatSimulatorView::RenderCards(Core::Renderer& renderer) const
    {
        const auto drawPanel{ [&renderer](const Panel& panel, float rightReserved)  // 카드 하나를 그리는 람다
        {
            PageLayout::DrawCard(renderer, panel.m_bounds);  // 바탕
            return PageLayout::DrawCardTitle(renderer, panel.m_bounds, panel.m_title, panel.m_hint, rightReserved);  // 제목 → 본문 영역
        } };

        static_cast<void>(drawPanel(m_rankPanel, PRICE_BUTTON_WIDTH + INNER_GAP));  // 순위 카드 (버튼 자리를 비움)
        if (m_efficiencyRows.empty()) PageLayout::DrawEmptyState(renderer, m_rankEmptyBounds, m_efficiencyEmptyTitle, m_efficiencyEmptyHint);  // 순위 없음: 제목 + 해결 방법
        static_cast<void>(drawPanel(m_gemPanel, 0.0f));  // 보석 · 기량 카드
        static_cast<void>(drawPanel(m_gearPanel, 0.0f));  // 장비 카드
        for (const ListCard& card : m_cards)  // 목록형 카드마다
        {
            const Core::RectF body{ drawPanel(card.m_panel, 0.0f) };  // 카드
            if (!card.m_emptyText.empty()) PageLayout::DrawCardMessage(renderer, body, card.m_emptyText);  // 표 대신 안내
        }
    }
}
