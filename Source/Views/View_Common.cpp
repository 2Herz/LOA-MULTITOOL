module LostArkMultiTool.Views.ViewCommon;   // 탭 화면 공용 도우미 구현 파일

import std;
import LostArkMultiTool.Core.Notifier;       // 저장 실패 안내
import LostArkMultiTool.Core.NumberFormat;   // 천 단위 콤마
import LostArkMultiTool.Core.TextTools;      // 오류 글자 → 화면 문구
import LostArkMultiTool.Views.UI.Button;     // 작업 중 잠글 버튼
import LostArkMultiTool.Views.UI.LineChart;  // 그래프
import LostArkMultiTool.Views.UI.TextBox;    // 입력칸

namespace LostArkMultiTool::Views::ViewCommon   // 공용 도우미 네임스페이스
{
    namespace   // 이 파일 전용 상수
    {
        constexpr std::wstring_view GOLD_FORMAT{ L"{} G" };   // 골드 글자 모양
        constexpr int GOLD_DECIMALS{ 0 };                     // 골드 소수 자리 (소수 없이)
        constexpr int DECIMAL_BASE{ 10 };                     // 십진수 자리 올림
    }

    // 저장 실패 대화상자
    void ShowSaveError(Core::Notifier& notifier, std::wstring_view text, const std::exception& error)
    {
        notifier.ShowMessage(std::wstring{ SAVE_ERROR_TITLE }, std::wstring{ text } + Core::TextTools::ToWideMessage(error.what()),   // 안내 문구 + 오류 내용
            Core::NoticeKind::NOTICE_ERROR, nullptr);   // 닫은 뒤 할 일 없음
    }

    // 작업 중 버튼 상태
    void SetButtonBusy(UI::Button& button, bool isBusy, std::wstring_view busyText, std::wstring_view idleText)
    {
        button.SetEnabled(!isBusy);                                  // 작업 중에는 겹쳐 누르지 않게 잠금
        // 글자를 조건식 하나(A ? B : C)로 고르면 Release 최적화가 주소 저장을 빠뜨려 잘못된 메모리를 읽음 (v1.28.0 ~ v1.28.1 시세 갱신 중 종료) → 갈래를 나눔
        if (isBusy) button.SetText(std::wstring{ busyText });        // 진행 중 글자
        else button.SetText(std::wstring{ idleText });               // 평소 글자
    }

    // 입력칸 글자를 콜백에 넘김
    void SubmitText(UI::TextBox& box, const std::function<void(const std::wstring&)>& onSubmit)
    {
        box.CommitComposition();   // 조합 중인 한글 마지막 글자까지 포함
        if (const auto callback{ onSubmit }) callback(box.GetText());   // 복사해서 부름 (부르는 동안 콜백이 바뀌어도 안전)
    }

    // 그래프에 기록을 넣고 기록이 없으면 숨김
    bool ShowChart(UI::LineChart& chart, std::vector<UI::ChartPoint> points)
    {
        const bool hasPoints{ !points.empty() };   // 그릴 기록이 있는지
        chart.SetPoints(std::move(points));        // 그래프 안 제목은 비워 둠 (카드 제목이 대신함)
        chart.SetVisible(hasPoints);               // 기록이 없으면 그래프 자리에 안내만
        return hasPoints;                          // 화면이 안내 문구를 그릴지 정함
    }

    // 골드 금액 "1,234 G"
    std::wstring FormatGold(double value)
    {
        return std::format(GOLD_FORMAT, Core::NumberFormat::FormatNumber(value, GOLD_DECIMALS));   // 소수 없이
    }

    // 숫자만 있는 글자 → 정수 (최댓값으로 맞춤)
    std::optional<int> ParseCappedDigits(std::wstring_view text, int maxValue) noexcept
    {
        if (text.empty()) return std::nullopt;   // 비어 있으면 값 없음
        std::int64_t value{};                    // 읽은 값 (곱하는 동안 넘치지 않게 넓은 정수)
        for (const wchar_t character : text)     // 글자마다
        {
            if (!IsDigitCharacter(character)) return std::nullopt;   // 숫자가 아니면 값 없음
            value = std::min<std::int64_t>(value * DECIMAL_BASE + (character - L'0'), maxValue);   // 넘으면 최댓값으로 (긴 숫자도 넘치지 않음)
        }
        return static_cast<int>(value);   // 0 이상 · maxValue 이하라 int에 들어감
    }

    // 숫자만
    bool IsDigitCharacter(wchar_t character) noexcept
    {
        return character >= L'0' && character <= L'9';   // 0 ~ 9
    }

    // 숫자 · 콤마
    bool IsIntegerCharacter(wchar_t character) noexcept
    {
        return IsDigitCharacter(character) || character == L',';   // 천 단위 콤마 허용
    }

    // 숫자 · 콤마 · 소수점
    bool IsDecimalCharacter(wchar_t character) noexcept
    {
        return IsIntegerCharacter(character) || character == L'.';   // 소수점까지 허용
    }

    // 글자 배열 → 콤보 상자 항목
    std::vector<std::wstring> MakeItems(std::span<const std::wstring_view> texts)
    {
        return std::vector<std::wstring>(texts.begin(), texts.end());   // 글자 그대로 복사
    }
}
