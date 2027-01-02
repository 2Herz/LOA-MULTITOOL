export module LostArkMultiTool.Core.SelfTest.Support;  // 자체 검사 공통 도구 선언 (SelfTest 안에서만 사용)

import std;  // 표준 라이브러리
import LostArkMultiTool.Core.MarketAPI;  // 가짜 시세 API의 기반
import LostArkMultiTool.Core.Platform;  // 가짜 운영체제의 기반
import LostArkMultiTool.Core.Input;  // 마우스 커서 모양
import LostArkMultiTool.Core.Notifier;  // 알림 종류
import LostArkMultiTool.Core.Renderer;  // 영역 형식
import LostArkMultiTool.Models.CharacterArmory;  // 무기고 형식
import LostArkMultiTool.Models.CharacterInfo;  // 원정대 목록 형식
import LostArkMultiTool.Models.MarketItem;  // 거래소 매물 형식
import LostArkMultiTool.Models.RateLimitState;  // 호출 한도 형식

export namespace LostArkMultiTool::Core::SelfTest  // 자체 검사 네임스페이스
{
    // 검사 결과를 모아 보고서로 만드는 도구
    class Reporter
    {
    public:
        // 한 항목 결과 기록 (실패면 이유도 함께)
        void Check(bool isPassed, std::string_view name, std::string_view detail = {});   // 검사 하나 기록

        // 안내 한 줄 기록 (통과 · 실패에 영향 없음)
        void Note(std::string_view text);   // 안내 줄 기록

        [[nodiscard]] int GetFailCount() const noexcept;              // 실패 항목 수
        [[nodiscard]] const std::string& GetText() const noexcept;    // 보고서 본문

    private:
        int m_failCount{};     // 실패 수
        std::string m_lines;   // 누적 보고서
    };

    // 실행 파일 위쪽 폴더에서 실제 화면 샘플 폴더(Verify/screens) 찾기 (없으면 nullopt)
    [[nodiscard]] std::optional<std::filesystem::path> FindSampleFolder(const std::filesystem::path& start);   // 샘플 폴더 찾기

    // 2부 전투력 모델의 기대 계수 (제품 상수를 가져오지 않고 따로 적음 → 계수가 바뀌면 여기만 고치면 기대값이 따라감)
    namespace ExpectedRates   // 기대 계수 모음
    {
        inline constexpr double AMPLIFY_DIVISOR{ 14000.0 };       // 공격 증폭력 ÷ 이 값 = 늘어나는 비율
        inline constexpr double PET_ATTACK_PERCENT{ 1.0 };        // 펫 기본 공격력 %
        inline constexpr double ENGRAVING_BASE{ 1.15 };           // 0단계 · 0레벨 각인 배율
        inline constexpr double ENGRAVING_STEP{ 0.0075 };         // 각인서 · 슬롯 레벨 하나의 몫 (두 역할)
        inline constexpr double POLISH_SPECIAL_RATE{ 0.0002 };    // 연마 특수 1점의 몫
        inline constexpr std::array<double, 13> GEM_RATES{        // 보석 한 개의 몫 (칸 번호 = 레벨, 0 = 없음, 두 역할)
            0.0, 0.0103, 0.0149, 0.0197, 0.0248, 0.0301, 0.0357, 0.0416, 0.0477, 0.0542, 0.0610, 0.0682, 0.0719 };   // 0 ~ 12레벨
        inline constexpr double FIXTURE_GEM_FACTOR{ 1.0 + 11.0 * GEM_RATES[8] };   // 축소본 보석 11개 (모두 8레벨) 배율

        // 축소본에서 보석 count개를 8레벨 → level로 바꾼 요소 배율 (보석 몫 × 기본 공격력 % 몫, percentStep = 보석 하나의 기본 공격력 % 증가)
        [[nodiscard]] constexpr double GetFixtureGemRatio(int count, int level, double percentStep) noexcept   // 보석 교체 배율
        {
            constexpr double BASE_PERCENT{ 100.0 + 9.50 + PET_ATTACK_PERCENT };   // 축소본 기본 공격력 % (100% 포함)
            return (FIXTURE_GEM_FACTOR + count * (GEM_RATES[static_cast<std::size_t>(level)] - GEM_RATES[8])) / FIXTURE_GEM_FACTOR * (BASE_PERCENT + count * percentStep) / BASE_PERCENT;   // 두 몫의 곱
        }
    }

    // 2부 무기고 · 주문서 축소본 파일
    namespace SecondUpdateFixture
    {
        inline constexpr std::wstring_view ARMORY_FILE{ L"armory_v11_mini.json" };          // V11 통합 무기고 축소본
        inline constexpr std::wstring_view SCROLL_FILE{ L"scroll_names_cat250000.json" };   // 주문서 50건 이름 · 거래 횟수

        inline constexpr double ORB_SHARE{ 162.2368 / 6205.77 };   // 축소본 보주 점수(고정 피해 162,236,800 ÷ 100만) ÷ 실제 전투력

        // 요소 배율 → 축소본의 전체 배율 (보주 점수 몫은 배율을 받지 않음)
        [[nodiscard]] constexpr double WithOrb(double ratio) noexcept { return 1.0 + (1.0 - ORB_SHARE) * (ratio - 1.0); }   // 1이면 그대로 1

        // 실행 파일 위쪽 폴더에서 축소본 파일 찾기 (없으면 nullopt)
        [[nodiscard]] std::optional<std::filesystem::path> FindFixture(const std::filesystem::path& start, std::wstring_view fileName);   // 시험 자료 찾기

        // 파일 전체 읽기
        [[nodiscard]] std::string ReadText(const std::filesystem::path& path);   // 파일 읽기
    }

    // 네트워크 없이 호출 내용만 기록하는 가짜 시세 API
    class FakeMarketAPI final : public Core::MarketAPI
    {
    public:
        // GetPrice 호출 한 번의 기록
        struct PriceCall
        {
            std::string m_name;    // 아이템 이름
            bool m_isShard{};      // 파편 주머니 여부
            bool m_isBundle{};     // 묶음 여부
        };

        void SetAPIKey(std::string apiKey) override;   // 키 없음
        void CancelRequests() noexcept override;       // 끊을 요청 없음
        [[nodiscard]] double GetPrice(std::string_view itemName, bool isShard, bool isBundle) override;   // 호출 기록 + 가짜 단가
        [[nodiscard]] std::vector<Models::CharacterInfo> GetRoster(std::string_view charName) override;   // 쓰지 않음
        [[nodiscard]] Models::CharacterArmory GetArmory(std::string_view charName) override;              // 쓰지 않음
        [[nodiscard]] std::vector<Models::MarketItem> SearchMarketItems(int categoryCode, std::string_view itemGrade, std::string_view itemName) override;   // 준비한 응답
        [[nodiscard]] std::optional<std::int64_t> GetLowestBuyPrice(std::string_view itemName, int itemTier, std::stop_token stopToken) override;   // 쓰지 않음
        [[nodiscard]] Models::RateLimitState GetRateLimit() const override;   // 쓰지 않음

        static constexpr int REQUEST_FAIL_STATUS{ 400 };    // 요청 오류 상태 코드
        std::vector<PriceCall> m_priceCalls;                // GetPrice 호출 기록
        std::string m_runtimeFailName;                      // 이 이름이면 runtime_error
        std::string m_requestFailName;                      // 이 이름이면 APIRequestException
        std::vector<Models::MarketItem> m_items;            // SearchMarketItems 응답
        int m_lastCategory{};                               // 마지막 요청 카테고리
        double m_price{ 100.0 };                            // 가짜 단가 (모든 재료 같은 값)
    };

    // 입력칸 붙여넣기 검사용 가짜 운영체제 (클립보드만 진짜처럼 동작)
    class FakeClipboardPlatform final : public Platform
    {
    public:
        explicit FakeClipboardPlatform(std::wstring clipboardText);                // 붙여 넣을 글자
        [[nodiscard]] std::wstring GetClipboardText() override;                    // 클립보드 읽기
        bool SetClipboardText(std::wstring_view text) override;                    // 클립보드 쓰기
        void SetCursor(CursorShape shape) override;                                // 사용 안 함
        void SetIMEEnabled(bool isEnabled) override;                               // 사용 안 함
        void SetIMEPosition(const RectF& caretRect) override;                      // 사용 안 함
        void CancelComposition() override;                                         // 사용 안 함
        [[nodiscard]] bool OpenURL(std::wstring_view url) override;                // 사용 안 함
        [[nodiscard]] bool IsWindowShown() const override;                         // 사용 안 함
        void RestoreWindow() override;                                             // 사용 안 함
        void ShowTrayBalloon(std::wstring_view title, std::wstring_view message, NoticeKind kind) override;   // 사용 안 함
        void SetTrayTooltip(std::wstring_view text) override;                      // 사용 안 함

    private:
        std::wstring m_clipboardText;   // 가짜 클립보드
    };
}
