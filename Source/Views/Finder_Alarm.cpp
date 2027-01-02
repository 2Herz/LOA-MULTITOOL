module LostArkMultiTool.Views.FinderAlarm;

import std;                                     // std::array · std::ranges
import LostArkMultiTool.Core.APPConstants;      // 목표가 최대값
import LostArkMultiTool.Core.NumberFormat;      // 입력한 글자 → 숫자
import LostArkMultiTool.Core.Renderer;          // 글자 정렬
import LostArkMultiTool.Views.FinderFormat;     // 금액 글자 · 빈 값
import LostArkMultiTool.Views.Theme;            // 행 색
import LostArkMultiTool.Views.UI.Grid;          // 알림 표
import LostArkMultiTool.Views.UI.TextBox;       // 목표가 입력칸
import LostArkMultiTool.Views.ViewCommon;       // 숫자 · 콤마 판별

namespace LostArkMultiTool::Views::FinderAlarm
{
    namespace
    {
        // ===== 열 =====
        constexpr std::size_t COL_NAME{ 0 };        // 품목
        constexpr std::size_t COL_TARGET{ 1 };      // 목표가
        constexpr std::size_t COL_CURRENT{ 2 };     // 현재 최저가
        constexpr std::size_t COL_STATE{ 3 };       // 상태
        constexpr std::size_t COLUMN_COUNT{ 4 };    // 열 수
        constexpr std::size_t TARGET_PRICE_MAX_LENGTH{ 14 };   // "100,000,000" + 여유

        // ===== 글자 =====
        constexpr std::wstring_view TARGET_HEADER{ L"목표가" };         // 머리글
        constexpr std::wstring_view CURRENT_HEADER{ L"현재 최저가" };   // 머리글
        constexpr std::wstring_view STATE_HEADER{ L"상태" };            // 머리글
        constexpr std::wstring_view STATE_OUT_OF_RANGE{ L"범위 밖" };   // 뜻은 표 아래 줄에 풀어 씀
        constexpr std::wstring_view STATE_NOT_CHECKED{ L"확인 전" };    // 이번 실행에서 아직 조회 전
        constexpr std::wstring_view STATE_REACHED{ L"✔ 도달" };        // 목표가 이하
        constexpr std::wstring_view STATE_WAITING{ L"대기" };           // 아직 비쌈

        [[nodiscard]] std::wstring_view GetStateText(AlarmState state) noexcept   // 상태 글자
        {
            switch (state)
            {
                case AlarmState::ALARM_OUT_OF_RANGE: return STATE_OUT_OF_RANGE;   // 범위 밖
                case AlarmState::ALARM_NOT_CHECKED:  return STATE_NOT_CHECKED;    // 확인 전
                case AlarmState::ALARM_REACHED:      return STATE_REACHED;        // 도달
                default:                             return STATE_WAITING;        // 대기
            }
        }

        // 도달: 다크 초록 + 밝은 초록 글자 / 조회 범위 밖: 흐린 글자
        [[nodiscard]] UI::GridCellStyle GetRowStyle(AlarmState state) noexcept
        {
            switch (state)
            {
                case AlarmState::ALARM_REACHED:      return UI::GridCellStyle{ Theme::REACHED_BACK_COLOR, Theme::REACHED_TEXT_COLOR };   // 도달
                case AlarmState::ALARM_OUT_OF_RANGE: return UI::GridCellStyle{ Theme::CELL_BACK_COLOR, Theme::MUTED_TEXT_COLOR };        // 범위 밖
                default:                             return UI::GridCellStyle{ Theme::CELL_BACK_COLOR, Theme::TEXT_COLOR };              // 확인 전 · 대기
            }
        }

        // 정수 골드 → "12,345"
        [[nodiscard]] std::wstring FormatInteger(std::int64_t value)
        {
            return FinderFormat::FormatAmount(static_cast<double>(value));   // 검색기 공용 형식
        }
    }

    std::vector<UI::GridColumn> MakeColumns(std::wstring_view nameHeader, float nameWidth)   // 알림 표 열
    {
        return std::vector<UI::GridColumn>{   // 이름만 왼쪽, 나머지는 오른쪽 정렬
            UI::GridColumn{ std::wstring{ nameHeader }, nameWidth, Core::TextAlign::LEADING },                    // 품목
            UI::GridColumn{ std::wstring{ TARGET_HEADER }, TARGET_COLUMN_WIDTH, Core::TextAlign::TRAILING },      // 목표가
            UI::GridColumn{ std::wstring{ CURRENT_HEADER }, CURRENT_COLUMN_WIDTH, Core::TextAlign::TRAILING },    // 현재 최저가
            UI::GridColumn{ std::wstring{ STATE_HEADER }, STATE_COLUMN_WIDTH, Core::TextAlign::TRAILING } };      // 상태
    }

    void SetupGrid(UI::Grid& grid, std::function<void(std::size_t alarmIndex)> onSelected)   // 선택 방식
    {
        grid.SetSelectionMode(UI::GridSelectionMode::SELECT_ROW);   // 행 단위
        grid.SetSelectionAlwaysVisible(true);                       // 삭제 버튼을 눌러도 선택이 보이게
        grid.SetOnSelectionChanged([&grid, onSelected = std::move(onSelected)]   // 마우스 · 키보드 선택 모두
        {
            const std::optional<std::size_t> row{ grid.GetSelectedRow() };   // 고른 행
            if (row.has_value() && onSelected) onSelected(*row);             // 선택이 풀린 경우는 알리지 않음
        });
    }

    void FillGrid(UI::Grid& grid, const std::vector<AlarmRow>& rows)   // 행 다시 채우기
    {
        grid.SetRowCount(rows.size());   // 행 수가 바뀌면 표가 맞춰 줄고 늘어남
        for (std::size_t row{}; row < rows.size(); ++row)   // 알림마다
        {
            const AlarmRow& alarm{ rows[row] };   // 알림 한 줄
            grid.SetCellText(row, COL_NAME, alarm.m_name);                         // 품목
            grid.SetCellText(row, COL_TARGET, FormatInteger(alarm.m_targetPrice));    // 목표가
            grid.SetCellText(row, COL_CURRENT, alarm.m_currentPrice.has_value() ? FormatInteger(*alarm.m_currentPrice) : std::wstring{ FinderTexts::EMPTY_TEXT });   // 현재 최저가 (없으면 "-")
            grid.SetCellText(row, COL_STATE, std::wstring{ GetStateText(alarm.m_state) });   // 상태

            const UI::GridCellStyle style{ GetRowStyle(alarm.m_state) };   // 상태에 맞는 색
            for (std::size_t column{}; column < COLUMN_COUNT; ++column) grid.SetCellStyle(row, column, style);   // 한 줄 모두
        }
    }

    bool HasOutOfRange(const std::vector<AlarmRow>& rows) noexcept   // 범위 밖 알림 유무
    {
        return std::ranges::any_of(rows, [](const AlarmRow& alarm) noexcept { return alarm.m_state == AlarmState::ALARM_OUT_OF_RANGE; });   // 표 아래 줄 문구 선택용
    }

    void SetupTargetBox(UI::TextBox& box, std::function<void()> onSubmit)   // 목표가 칸 준비
    {
        box.SetIMEAllowed(false);                              // 숫자 칸이라 IME 끔
        box.SetInputFilter(ViewCommon::IsIntegerCharacter);    // 숫자 · 콤마만
        box.SetMaxLength(TARGET_PRICE_MAX_LENGTH);             // 최대 글자 수
        box.SetOnSubmit(std::move(onSubmit));                  // Enter = 추가/변경
    }

    std::int64_t ReadTargetPrice(const UI::TextBox& box) noexcept   // 입력한 목표가
    {
        const double value{ Core::NumberFormat::ParseNumber(box.GetText()) };   // 콤마를 뺀 숫자
        if (!(value > 0.0)) return 0;                                           // 비었거나 0
        if (value >= static_cast<double>(Core::APPConstants::MAX_TARGET_PRICE)) return Core::APPConstants::MAX_TARGET_PRICE;   // 최대값으로 제한
        return static_cast<std::int64_t>(std::llround(value));                  // 정수 골드
    }

    void WriteTargetPrice(UI::TextBox& box, std::int64_t targetPrice)   // 목표가 채우기
    {
        box.SetText(FormatInteger(std::clamp<std::int64_t>(targetPrice, 0, Core::APPConstants::MAX_TARGET_PRICE)));   // 콤마 형식
    }
}
