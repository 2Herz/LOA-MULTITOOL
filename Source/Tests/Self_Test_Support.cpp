module LostArkMultiTool.Core.SelfTest.Support;  // 자체 검사 공통 도구 정의

import std;  // 표준 라이브러리
import LostArkMultiTool.Core.APPExceptions;  // 요청 오류 흉내

namespace LostArkMultiTool::Core::SelfTest  // 자체 검사 네임스페이스
{
    namespace  // 이 파일에서만 쓰는 상수
    {
        constexpr std::string_view PASS_TEXT{ "PASS" };                        // 통과 표시
        constexpr std::string_view FAIL_TEXT{ "FAIL" };                        // 실패 표시
        constexpr std::string_view NOTE_TEXT{ "NOTE" };                        // 안내 표시 (실패 수에 안 셈)
        constexpr std::wstring_view SAMPLE_FOLDER{ L"Verify/screens" };        // 샘플 폴더 (실행 파일 위쪽에서 찾음)
        constexpr int MAX_PARENT_SEARCH{ 6 };                                  // 위로 올라가며 찾을 최대 단계
        constexpr std::wstring_view FIXTURE_FOLDER{ L"Verify/patch/2026-12-23/fixtures" };   // 축소본 폴더 (개발 PC에만 있음, 개인 값은 가짜로 바꾼 파일)
        constexpr int FIXTURE_MAX_PARENT_SEARCH{ 6 };                          // 축소본을 찾아 올라갈 최대 단계
    }

    // ===== 보고서 =====
    void Reporter::Check(bool isPassed, std::string_view name, std::string_view detail)   // 결과 한 줄
    {
        if (!isPassed) ++m_failCount;                                                    // 실패 수
        m_lines += std::format("[{}] {}{}{}\n", isPassed ? PASS_TEXT : FAIL_TEXT, name,
            detail.empty() ? "" : " : ", detail);                                        // 한 줄 기록
    }

    void Reporter::Note(std::string_view text)   // 안내 한 줄
    {
        m_lines += std::format("[{}] {}\n", NOTE_TEXT, text);   // 한 줄 기록
    }

    int Reporter::GetFailCount() const noexcept { return m_failCount; }             // 실패 항목 수
    const std::string& Reporter::GetText() const noexcept { return m_lines; }       // 보고서 본문

    // ===== 샘플 · 축소본 파일 =====
    std::optional<std::filesystem::path> FindSampleFolder(const std::filesystem::path& start)   // 샘플 폴더 찾기
    {
        std::filesystem::path folder = start;                                 // 지금 폴더
        for (int step = 0; step < MAX_PARENT_SEARCH; ++step)                  // 위로 올라가며
        {
            std::error_code error;                                            // 예외 없는 검사용
            if (std::filesystem::is_directory(folder / SAMPLE_FOLDER, error)) return folder / SAMPLE_FOLDER;   // 찾음
            if (!folder.has_parent_path() || folder.parent_path() == folder) break;   // 맨 위
            folder = folder.parent_path();                                    // 한 단계 위
        }
        return std::nullopt;   // 없음
    }

    namespace SecondUpdateFixture  // 축소본 찾기 · 읽기
    {
        std::optional<std::filesystem::path> FindFixture(const std::filesystem::path& start, std::wstring_view fileName)   // 축소본 찾기
        {
            std::filesystem::path folder{ start };                                   // 지금 폴더
            for (int step{}; step < FIXTURE_MAX_PARENT_SEARCH; ++step)               // 위로 올라가며
            {
                std::error_code error;                                               // 예외 없는 검사용
                const std::filesystem::path candidate{ folder / FIXTURE_FOLDER / fileName };   // 후보 경로
                if (std::filesystem::is_regular_file(candidate, error)) return candidate;      // 찾음
                if (!folder.has_parent_path() || folder.parent_path() == folder) break;        // 맨 위
                folder = folder.parent_path();                                       // 한 단계 위
            }
            return std::nullopt;   // 없음
        }

        std::string ReadText(const std::filesystem::path& path)   // 파일 전체 읽기
        {
            std::ifstream file{ path, std::ios::binary };   // 파일
            return std::string{ std::istreambuf_iterator<char>{ file }, std::istreambuf_iterator<char>{} };   // 내용
        }
    }

    // ===== 가짜 시세 API =====
    void FakeMarketAPI::SetAPIKey(std::string) {}   // 키 없음
    void FakeMarketAPI::CancelRequests() noexcept {}   // 끊을 요청 없음

    double FakeMarketAPI::GetPrice(std::string_view itemName, bool isShard, bool isBundle)   // 호출 기록 + 가짜 단가
    {
        m_priceCalls.push_back(PriceCall{ std::string{ itemName }, isShard, isBundle });   // 호출 기록
        if (itemName == m_runtimeFailName) throw std::runtime_error{ "시세를 찾을 수 없습니다" };   // 매물 없음 흉내
        if (itemName == m_requestFailName) throw Core::APIRequestException{ REQUEST_FAIL_STATUS, "요청 실패" };   // 요청 오류 흉내
        return m_price;   // 일정한 가격
    }

    std::vector<Models::CharacterInfo> FakeMarketAPI::GetRoster(std::string_view) { return {}; }   // 쓰지 않음
    Models::CharacterArmory FakeMarketAPI::GetArmory(std::string_view) { return {}; }               // 쓰지 않음

    std::vector<Models::MarketItem> FakeMarketAPI::SearchMarketItems(int categoryCode, std::string_view, std::string_view)   // 준비한 응답
    {
        m_lastCategory = categoryCode;   // 요청한 카테고리 기록
        return m_items;                  // 준비한 응답
    }

    std::optional<std::int64_t> FakeMarketAPI::GetLowestBuyPrice(std::string_view, int, std::stop_token) { return std::nullopt; }   // 쓰지 않음
    Models::RateLimitState FakeMarketAPI::GetRateLimit() const { return {}; }   // 쓰지 않음

    // ===== 가짜 운영체제 =====
    FakeClipboardPlatform::FakeClipboardPlatform(std::wstring clipboardText) : m_clipboardText{ std::move(clipboardText) } {}   // 붙여 넣을 글자
    std::wstring FakeClipboardPlatform::GetClipboardText() { return m_clipboardText; }                          // 클립보드 읽기
    bool FakeClipboardPlatform::SetClipboardText(std::wstring_view text) { m_clipboardText = std::wstring{ text }; return true; }   // 클립보드 쓰기
    void FakeClipboardPlatform::SetCursor(CursorShape) {}                                      // 사용 안 함
    void FakeClipboardPlatform::SetIMEEnabled(bool) {}                                         // 사용 안 함
    void FakeClipboardPlatform::SetIMEPosition(const RectF&) {}                                // 사용 안 함
    void FakeClipboardPlatform::CancelComposition() {}                                         // 사용 안 함
    bool FakeClipboardPlatform::OpenURL(std::wstring_view) { return false; }                   // 사용 안 함
    bool FakeClipboardPlatform::IsWindowShown() const { return true; }                         // 사용 안 함
    void FakeClipboardPlatform::RestoreWindow() {}                                             // 사용 안 함
    void FakeClipboardPlatform::ShowTrayBalloon(std::wstring_view, std::wstring_view, NoticeKind) {}   // 사용 안 함
    void FakeClipboardPlatform::SetTrayTooltip(std::wstring_view) {}                           // 사용 안 함
}
