export module LostArkMultiTool.Views.ViewCommon;   // 탭 화면 공용 도우미 모듈

import std;                                // std::vector · std::wstring · std::span
import LostArkMultiTool.Core.Notifier;      // 저장 실패 안내
import LostArkMultiTool.Views.PageLayout;   // 카드 테두리와 표 사이 간격
import LostArkMultiTool.Views.UI.Button;    // 작업 중 잠글 버튼
import LostArkMultiTool.Views.UI.LineChart; // 기록이 없으면 숨길 그래프
import LostArkMultiTool.Views.UI.TextBox;   // 이름 입력칸

// 탭 화면 여러 개가 함께 쓰는 작은 도우미 (안내 문구 · 입력칸 글자 판별 · 버튼 · 그래프 상태 · 목록 항목 · 열 번호 · 카드 너비)
// 각 화면 .cpp에 똑같이 들어 있던 것을 한곳에 모음 (결과는 예전과 같음)
export namespace LostArkMultiTool::Views::ViewCommon
{
    // ===== 알림 제목 =====
    inline constexpr std::wstring_view NOTICE_TITLE{ L"알림" };                   // 일반 안내
    inline constexpr std::wstring_view LOAD_WARNING_TITLE{ L"저장 파일 안내" };   // 손상 복구 · 이전 위치 기록 가져오기
    inline constexpr std::wstring_view SAVE_ERROR_TITLE{ L"저장 오류" };          // 저장 실패

    // ===== 캐릭터 이름 · 조회 =====
    inline constexpr std::wstring_view EMPTY_NAME_TEXT{ L"캐릭터 이름을 입력해 주세요." };   // 이름 칸이 비었을 때
    inline constexpr std::wstring_view LOOKUP_TEXT{ L"조회" };                                // 조회 버튼
    inline constexpr std::wstring_view LOOKUP_BUSY_TEXT{ L"조회 중..." };                     // 조회 중 버튼

    // ===== 원정대 동기화 =====
    inline constexpr std::wstring_view SYNC_TEXT{ L"원정대 동기화" };                          // 동기화 버튼
    inline constexpr std::wstring_view SYNC_BUSY_TEXT{ L"동기화 중..." };                      // 동기화 중 버튼
    inline constexpr std::wstring_view ROSTER_NOT_FOUND_TEXT{ L"캐릭터 정보를 찾을 수 없어요." };   // 결과가 비었을 때
    inline constexpr std::wstring_view ROSTER_ERROR_TEXT{ L"오류 발생: " };                    // 오류 내용 앞 글자
    inline constexpr std::wstring_view ROSTER_DONE_FORMAT{ L"총 {}개의 캐릭터 연동 완료!" };   // 완료 토스트 (캐릭터 수)

    // ===== 아직 값이 없을 때 =====
    inline constexpr std::wstring_view INITIAL_STATUS_TEXT{ L"아직 조회하지 않았어요." };   // 처음 상태 줄
    inline constexpr std::wstring_view HERO_EMPTY_VALUE{ L"아직 조회 전" };                 // 히어로 값 자리

    // ===== 알림 · 부품 상태 =====

    // 저장 실패 대화상자 (내용 = text + 오류 글자, 제목은 SAVE_ERROR_TITLE)
    void ShowSaveError(Core::Notifier& notifier, std::wstring_view text, const std::exception& error);

    // 작업 중이면 버튼을 잠그고 글자를 busyText로, 끝나면 풀고 idleText로
    void SetButtonBusy(UI::Button& button, bool isBusy, std::wstring_view busyText, std::wstring_view idleText);

    // 입력칸 글자를 콜백에 넘김 (조합 중인 한글 마지막 글자까지 포함, 콜백이 없으면 확정만)
    void SubmitText(UI::TextBox& box, const std::function<void(const std::wstring&)>& onSubmit);

    // 그래프에 기록을 넣고 기록이 없으면 숨김 → 그릴 기록이 있는지
    [[nodiscard]] bool ShowChart(UI::LineChart& chart, std::vector<UI::ChartPoint> points);

    // ===== 숫자 글자 =====

    // 골드 금액 "1,234 G" (소수 없이)
    [[nodiscard]] std::wstring FormatGold(double value);

    // 숫자만 있는 글자 → 정수 (maxValue를 넘으면 maxValue로 맞춤, 비었거나 숫자가 아닌 글자가 섞이면 nullopt)
    [[nodiscard]] std::optional<int> ParseCappedDigits(std::wstring_view text, int maxValue) noexcept;

    // ===== 입력칸에 받을 글자 =====
    [[nodiscard]] bool IsDigitCharacter(wchar_t character) noexcept;     // 숫자만
    [[nodiscard]] bool IsIntegerCharacter(wchar_t character) noexcept;   // 숫자 · 콤마
    [[nodiscard]] bool IsDecimalCharacter(wchar_t character) noexcept;   // 숫자 · 콤마 · 소수점

    // 글자 배열 → 콤보 상자 항목
    [[nodiscard]] std::vector<std::wstring> MakeItems(std::span<const std::wstring_view> texts);

    // 열 열거값 → 열 번호
    template <typename Column>
    [[nodiscard]] constexpr std::size_t ToColumn(Column column) noexcept
    {
        return static_cast<std::size_t>(column);   // 열거 값 그대로
    }

    // 열 너비 합 + 카드 테두리와 표 사이 = 글자가 잘리지 않는 카드 너비
    template <std::size_t Count>
    [[nodiscard]] constexpr float GetCardWidth(const std::array<float, Count>& widths) noexcept   // 표 카드 최소 너비
    {
        float width{ PageLayout::GRID_CARD_INSET + PageLayout::GRID_CARD_INSET };   // 좌우 여백
        for (const float columnWidth : widths) width += columnWidth;                // 열 너비
        return width;   // 필요한 카드 너비
    }
}
