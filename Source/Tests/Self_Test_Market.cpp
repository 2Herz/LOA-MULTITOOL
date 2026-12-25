module LostArkMultiTool.Core.SelfTest.Checks;  // 자체 검사 · 시세 · 검색기

import std;  // 표준 라이브러리
import LostArkMultiTool.Core.SelfTest.Support;  // 검사 공통 도구
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Services.JSONValue;
import LostArkMultiTool.Core.TextEncoding;
import LostArkMultiTool.Views.FinderFormat;  // 검색기 5종 공통 글자 형식
import LostArkMultiTool.Views.APIKeyDialog;  // API 키 정리 · 형식 검사
import LostArkMultiTool.Models.MarketItem;  // 강화책 시세 검사용
import LostArkMultiTool.Services.JSONDataRepository;  // 귀속재료 저장 변환 검사
import LostArkMultiTool.Services.JSONGemDataRepository;  // 보석 저장 변환 검사
import LostArkMultiTool.Services.CombatSimulatorStore;  // 전투력 시뮬레이터 저장 변환 검사
import LostArkMultiTool.Models.InfusionData;  // 마력 주입 표 검사
import LostArkMultiTool.Core.DataRepository;  // 메모리 저장소 (파일에 쓰지 않음)
import LostArkMultiTool.Models.GemCatalog;  // 보석 조회 대상 검사
import LostArkMultiTool.Models.GemData;  // 보석 기록 보존 검사
import LostArkMultiTool.Models.PriceAlarm;  // 보석 알림
import LostArkMultiTool.Core.GemDataRepository;  // 메모리 보석 저장소
import LostArkMultiTool.Services.AuctionGemPriceService;  // 보석 감시 대상 검사
import LostArkMultiTool.Services.EnchantScrollSearchService;  // 주문서 시세 검사
import LostArkMultiTool.Services.MarketRefineSimulationService;  // 재련 시세 갱신 검사

namespace LostArkMultiTool::Core::SelfTest  // 자체 검사 네임스페이스
{
    // ===== 검색기 공통 글자 형식 (예전 각 화면 · 매니저에 있던 함수와 같은 결과) =====
    void CheckFinderFormat(Reporter& reporter)
    {
        namespace Format = Views::FinderFormat;   // 공통 형식 모듈

        // 금액: 소수점 없이 천 단위 콤마
        reporter.Check(Format::FormatAmount(12345.0) == L"12,345" && Format::FormatAmount(0.0) == L"0" && Format::FormatAmount(1234567.0) == L"1,234,567", "검색기 형식 · 금액 (12,345 · 0 · 1,234,567)");

        // 가격: 0 이하는 "-"
        reporter.Check(Format::FormatPrice(12345.0) == L"12,345" && Format::FormatPrice(0.0) == L"-" && Format::FormatPrice(-5.0) == L"-", "검색기 형식 · 가격 (양수 금액 · 0과 음수는 \"-\")");

        // 변동률: 양수만 "+" 기호
        reporter.Check(Format::FormatRate(3.2) == L"+3.2%" && Format::FormatRate(-1.5) == L"-1.5%" && Format::FormatRate(0.0) == L"0.0%", "검색기 형식 · 변동률 (+3.2% · -1.5% · 0.0%)",
            TextEncoding::WideToUTF8(Format::FormatRate(3.2) + L" " + Format::FormatRate(-1.5) + L" " + Format::FormatRate(0.0)));

        // 등락: 오르면 ▲ · 내리면 ▼ · 0이면 빈 글자
        reporter.Check(Format::FormatDiffSuffix(123) == L" (\u25B2123)" && Format::FormatDiffSuffix(-45) == L" (\u25BC45)" && Format::FormatDiffSuffix(0).empty() && Format::FormatDiffSuffix(1234) == L" (\u25B21,234)", "검색기 형식 · 등락 ( (▲123) · (▼45) · 0은 빈 글자)");
    }

    namespace  // 이 파일에서만 쓰는 상수 · 도우미
    {
        // 메모리에만 있는 보석 저장소 (파일에 쓰지 않음)
        class MemoryGemRepository final : public Core::GemDataRepository
        {
        public:
            [[nodiscard]] Models::GemData& GetData() override { return m_data; }                                          // 데이터
            [[nodiscard]] const Models::GemData& GetData() const override { return m_data; }                              // 데이터 (읽기)
            [[nodiscard]] const std::optional<std::string>& GetLoadWarning() const noexcept override { return m_warning; }   // 경고 없음
            void Save() override {}                                                                                       // 저장하지 않음

        private:
            Models::GemData m_data;                // 메모리 데이터
            std::optional<std::string> m_warning;  // 읽기 경고 (항상 없음)
        };
    }

    // 5. 보석 목록 · 이름 · 조회 대상 키
    void CheckGemCatalog(Reporter& reporter)
    {
        constexpr std::size_t EXPECTED_GEM_COUNT{ 6 };   // 광휘 4 + 성휘 2
        const std::vector<Models::GemSelection> expected{ { "광휘", 10 }, { "광휘", 9 }, { "광휘", 8 }, { "광휘", 7 }, { "성휘", 12 }, { "성휘", 11 } };   // 기대 목록 (종류 순서 · 높은 레벨부터)
        const std::vector<Models::GemSelection> all{ Models::GemCatalog::GetAllGems() };   // 실제 목록
        reporter.Check(all.size() == EXPECTED_GEM_COUNT && all == expected, "2부 보석 · 조회 대상 (광휘 10 · 9 · 8 · 7 / 성휘 12 · 11)", std::format("{}개", all.size()));   // 결과

        const Models::GemType* radiant{ Models::GemCatalog::FindType("광휘") };   // 광휘
        const Models::GemType* stellar{ Models::GemCatalog::FindType("성휘") };   // 성휘
        const bool isNames{ radiant != nullptr && stellar != nullptr
            && Models::GemCatalog::MakeItemName(*radiant, 10) == "10레벨 광휘의 보석" && Models::GemCatalog::MakeItemName(*radiant, 7) == "7레벨 광휘의 보석"
            && Models::GemCatalog::MakeItemName(*stellar, 11) == "11레벨 성휘의 보석" && Models::GemCatalog::MakeItemName(*stellar, 12) == "12레벨 성휘의 보석" };   // 거래소 이름
        reporter.Check(isNames, "2부 보석 · 거래소 이름 (10 · 7레벨 광휘의 보석 / 11 · 12레벨 성휘의 보석)");   // 결과

        constexpr std::size_t TRACKED_KEY_COUNT{ 4 };     // 조회 대상 키 수
        constexpr std::size_t UNTRACKED_KEY_COUNT{ 6 };   // 조회 대상이 아닌 키 수
        const std::array<std::string_view, TRACKED_KEY_COUNT> trackedKeys{ "광휘_7", "광휘_10", "성휘_11", "성휘_12" };                                // 조회 대상 키
        const std::array<std::string_view, UNTRACKED_KEY_COUNT> untrackedKeys{ "광휘_6", "광휘_11", "성휘_10", "성휘_13", "겁화_10", "작열_9" };       // 조회 대상이 아닌 키
        const bool isTracked{ std::ranges::all_of(trackedKeys, [](std::string_view key) { return Models::GemCatalog::IsTrackedKey(key); }) };       // 전부 true
        const bool isUntracked{ std::ranges::none_of(untrackedKeys, [](std::string_view key) { return Models::GemCatalog::IsTrackedKey(key); }) };  // 전부 false
        reporter.Check(isTracked && isUntracked, "2부 보석 · IsTrackedKey (광휘 7 · 10 · 성휘 11 · 12 true / 광휘 6 · 11 · 성휘 10 · 13 · 겁화 · 작열 false)", std::format("{} · {}", isTracked, isUntracked));   // 결과
    }

    // 6. 겁화 · 작열 기록 보존 (Prune) + 알림은 감시 대상에서 빠짐
    void CheckGemLegacyKeep(Reporter& reporter)
    {
        constexpr std::string_view OLD_DAY{ "2020-01-01" };      // 아주 오래된 날짜
        constexpr std::string_view KEPT_DAY{ "2099-01-01" };     // 남길 날짜
        constexpr std::string_view OLDEST_KEPT{ "2026-01-01" };  // 남길 가장 오래된 날짜
        constexpr std::int64_t SAMPLE_PRICE{ 1000 };             // 가짜 가격
        constexpr std::int64_t SAMPLE_TARGET{ 5000 };            // 가짜 목표가
        Models::GemData data;                                    // 보석 저장 데이터
        data.GetHistory()["겁화_10"][std::string{ OLD_DAY }] = SAMPLE_PRICE;      // 1부 기록 (아주 오래됨)
        data.GetHistory()["광휘_10"][std::string{ OLD_DAY }] = SAMPLE_PRICE;      // 2부 기록 (오래됨 → 삭제 대상)
        data.GetHistory()["광휘_10"][std::string{ KEPT_DAY }] = SAMPLE_PRICE;     // 2부 기록 (남김)
        data.GetLastPrices()["작열_9"] = SAMPLE_PRICE;                            // 1부 마지막 가격
        data.GetAlarms().emplace_back(Models::GemSelection{ "겁화", 10 }, SAMPLE_TARGET);   // 1부 알림
        const bool isChanged{ data.Prune(OLDEST_KEPT) };         // 정리
        const bool isLegacyKept{ data.GetHistory().at("겁화_10").contains(std::string{ OLD_DAY }) && data.GetLastPrices().contains("작열_9") && data.GetAlarms().size() == 1 };   // 1부 데이터 보존
        const auto& radiantDays{ data.GetHistory().at("광휘_10") };   // 광휘 기록
        const bool isRadiantPruned{ isChanged && !radiantDays.contains(std::string{ OLD_DAY }) && radiantDays.contains(std::string{ KEPT_DAY }) };   // 오래된 날짜만 삭제
        reporter.Check(isLegacyKept && isRadiantPruned, "2부 보석 · Prune (겁화 기록 · 작열 마지막 가격 · 겁화 알림 보존 / 광휘 오래된 날짜만 삭제)", std::format("{} · {}", isLegacyKept, isRadiantPruned));   // 결과

        // 감시 대상: 겁화 알림은 빠지고 광휘 알림만
        MemoryGemRepository repository;                                                                // 메모리 보석 저장소
        repository.GetData().GetAlarms().emplace_back(Models::GemSelection{ "겁화", 10 }, SAMPLE_TARGET);   // 겁화 알림
        repository.GetData().GetAlarms().emplace_back(Models::GemSelection{ "광휘", 10 }, SAMPLE_TARGET);   // 광휘 알림
        const Services::AuctionGemPriceService service{ repository };                                  // 보석 시세 서비스
        const std::vector<Models::GemSelection> watched{ service.GetWatchedTargets() };                // 감시 대상
        reporter.Check(watched.size() == 1 && watched[0] == Models::GemSelection{ "광휘", 10 }, "2부 보석 · GetWatchedTargets (겁화 알림 제외 · 광휘 알림만)", std::format("{}개", watched.size()));   // 결과
    }

    // 7. 주문서 이름 해석 · 카테고리 코드 · 실제 50건 이름
    void CheckScrollNames(Reporter& reporter, const std::filesystem::path& reportPath)
    {
        using Services::EnchantScrollSearchService;   // 주문서 검색 서비스
        using Models::ScrollPart;                     // 부위
        using Models::ScrollNameInfo;                 // 이름에서 읽은 값
        const bool isParsed{ EnchantScrollSearchService::ParseScrollName("1등급 목걸이 마력 주입 주문서") == ScrollNameInfo{ ScrollPart::PART_NECKLACE, 1 }
            && EnchantScrollSearchService::ParseScrollName("6등급 반지 마력 주입 주문서") == ScrollNameInfo{ ScrollPart::PART_RING, 6 }
            && EnchantScrollSearchService::ParseScrollName("3등급 귀걸이 마력 주입 주문서") == ScrollNameInfo{ ScrollPart::PART_EARRING, 3 } };   // 해석되는 이름
        reporter.Check(isParsed, "2부 주문서 · 이름 해석 (1등급 목걸이 · 6등급 반지 · 3등급 귀걸이)");   // 결과

        constexpr std::size_t BAD_NAME_COUNT{ 7 };   // 거부할 이름 수
        const std::array<std::string_view, BAD_NAME_COUNT> badNames{ "0등급 목걸이 마력 주입 주문서", "7등급 반지 마력 주입 주문서", "12등급 반지 마력 주입 주문서", "인장 마력 주입 주문서",
            "1등급 인장 마력 주입 주문서", "1등급 목걸이", "" };   // 해석되면 안 되는 이름
        const bool isRejected{ std::ranges::none_of(badNames, [](std::string_view name) { return EnchantScrollSearchService::ParseScrollName(name).has_value(); }) };   // 전부 nullopt
        reporter.Check(isRejected, "2부 주문서 · 이름 거부 (0 · 7 · 12등급 · 인장 · 부위 없음 · 빈 글자 → nullopt)");   // 결과

        const bool isCategory{ EnchantScrollSearchService::GetCategoryCode(std::nullopt) == Core::APPConstants::SCROLL_CATEGORY_CODE && EnchantScrollSearchService::GetCategoryCode(ScrollPart::PART_NECKLACE) == Core::APPConstants::NECKLACE_SCROLL_CATEGORY_CODE
            && EnchantScrollSearchService::GetCategoryCode(ScrollPart::PART_EARRING) == Core::APPConstants::EARRING_SCROLL_CATEGORY_CODE && EnchantScrollSearchService::GetCategoryCode(ScrollPart::PART_RING) == Core::APPConstants::RING_SCROLL_CATEGORY_CODE };   // 상수
        constexpr int ALL_CODE{ 250000 };        // 전체
        constexpr int NECKLACE_CODE{ 250020 };   // 목걸이
        constexpr int EARRING_CODE{ 250010 };    // 귀걸이
        constexpr int RING_CODE{ 250030 };       // 반지
        const bool isCodeValue{ EnchantScrollSearchService::GetCategoryCode(std::nullopt) == ALL_CODE && EnchantScrollSearchService::GetCategoryCode(ScrollPart::PART_NECKLACE) == NECKLACE_CODE
            && EnchantScrollSearchService::GetCategoryCode(ScrollPart::PART_EARRING) == EARRING_CODE && EnchantScrollSearchService::GetCategoryCode(ScrollPart::PART_RING) == RING_CODE };   // 실제 값
        reporter.Check(isCategory && isCodeValue, "2부 주문서 · 카테고리 코드 (전체 250000 · 목걸이 250020 · 귀걸이 250010 · 반지 250030)");   // 결과

        // 실제 응답 50건의 이름이 전부 해석되는지 (이름 · 거래 횟수만 남긴 축소본)
        const std::optional<std::filesystem::path> fixture{ SecondUpdateFixture::FindFixture(reportPath.parent_path(), SecondUpdateFixture::SCROLL_FILE) };   // 축소본
        if (!fixture.has_value())
        {
            reporter.Check(true, "2부 주문서 · 실제 50건 이름 해석 (건너뜀)", "축소본 없음");   // 데이터 없는 PC
            return;
        }
        constexpr std::size_t EXPECTED_ITEMS{ 50 };   // 250000 전체 건수
        const Services::JSONValue root{ Services::ParseJSONText(SecondUpdateFixture::ReadText(*fixture)) };   // 축소본
        std::size_t parsedCount{};   // 해석된 건수
        for (const Services::JSONValue& item : root.FindMember("Items").GetItems())   // 항목마다
        {
            if (EnchantScrollSearchService::ParseScrollName(item.FindMember("Name").GetString()).has_value()) ++parsedCount;   // 해석 성공
        }
        reporter.Check(root.FindMember("Items").GetItems().size() == EXPECTED_ITEMS && parsedCount == EXPECTED_ITEMS, "2부 주문서 · 실제 응답 50건 이름이 전부 해석됨", std::format("{}/{}", parsedCount, EXPECTED_ITEMS));   // 결과
    }

    // 8. 거래 횟수 구분 + 9. 페이지 나누기 · 거르기
    void CheckScrollQuotes(Reporter& reporter)
    {
        using Services::EnchantScrollSearchService;   // 주문서 검색 서비스
        constexpr std::size_t EXPECTED_QUOTES{ 5 };   // 2등급 1줄 + 1등급 4줄 (이름 형식이 다른 항목은 버림)
        const auto makeItem{ [](std::string name, std::optional<int> count) { Models::MarketItem item; item.m_name = std::move(name); item.m_tradeRemainCount = count; return item; } };   // 항목 만들기
        FakeMarketAPI api;   // 가짜 API
        api.m_items.push_back(makeItem("2등급 목걸이 마력 주입 주문서", 1));   // 2등급
        api.m_items.push_back(makeItem("1등급 목걸이 마력 주입 주문서", 0));   // 1등급 · 횟수 0
        api.m_items.push_back(makeItem("1등급 목걸이 마력 주입 주문서", 2));   // 1등급 · 횟수 2
        api.m_items.push_back(makeItem("1등급 목걸이 마력 주입 주문서", std::nullopt));   // 1등급 · 횟수 null
        api.m_items.push_back(makeItem("1등급 목걸이 마력 주입 주문서", 1));   // 1등급 · 횟수 1
        api.m_items.push_back(makeItem("인장 마력 주입 주문서", 1));          // 형식이 다름 → 버림
        const EnchantScrollSearchService service;   // 서비스
        const std::vector<Models::EnchantScrollQuote> quotes{ service.FetchQuotes(api, Models::ScrollPart::PART_NECKLACE) };   // 시세 줄
        constexpr std::size_t GRADE_ONE_LINES{ 4 };   // 1등급 줄 수
        const std::array<std::optional<int>, GRADE_ONE_LINES> expectedCounts{ 2, 1, 0, std::nullopt };   // 1등급 줄의 기대 순서
        bool isOrdered{ quotes.size() == EXPECTED_QUOTES };   // 줄 수
        for (std::size_t index{}; isOrdered && index < expectedCounts.size(); ++index)   // 1등급 줄마다
        {
            isOrdered = quotes[index].m_info.m_grade == 1 && quotes[index].m_item.m_tradeRemainCount == expectedCounts[index];   // 1등급 · 횟수 순서
        }
        isOrdered = isOrdered && quotes[expectedCounts.size()].m_info.m_grade == 2;   // 2등급은 마지막
        reporter.Check(isOrdered && api.m_lastCategory == Core::APPConstants::NECKLACE_SCROLL_CATEGORY_CODE, "2부 주문서 · 거래 횟수별 줄 유지 (2 → 1 → 0 → null · 1등급이 2등급보다 먼저 · 형식 다른 항목 버림)", std::format("{}줄", quotes.size()));   // 결과

        // 페이지: 23줄 → 10 · 10 · 3
        constexpr int LINE_COUNT{ 23 };      // 줄 수
        constexpr int PART_KIND_COUNT{ 3 };  // 부위 종류 수 (줄마다 번갈아)
        constexpr int GRADE_KIND_COUNT{ 6 }; // 등급 종류 수 (줄마다 번갈아)
        constexpr std::size_t FILTERED_COUNT{ 3 };   // 반지 6등급 줄 수
        constexpr int PAGE_LINES{ 10 };      // 한 페이지 줄 수
        constexpr int LAST_PAGE_LINES{ 3 };  // 마지막 페이지 줄 수
        constexpr int PAGE_COUNT{ 3 };       // 페이지 수
        constexpr int FAR_PAGE{ 9 };         // 범위 밖 페이지
        std::vector<Models::EnchantScrollQuote> lines;   // 23줄
        for (int index{}; index < LINE_COUNT; ++index)   // 줄마다
        {
            Models::EnchantScrollQuote quote;   // 한 줄
            quote.m_item.m_name = std::format("줄{}", index);   // 이름 (순서 확인용)
            quote.m_info = Models::ScrollNameInfo{ static_cast<Models::ScrollPart>(index % PART_KIND_COUNT), (index % GRADE_KIND_COUNT) + 1 };   // 부위 · 등급 번갈아
            lines.push_back(std::move(quote));   // 추가
        }
        const Models::EnchantScrollPage first{ EnchantScrollSearchService::MakePage(lines, 1) };           // 1쪽
        const Models::EnchantScrollPage last{ EnchantScrollSearchService::MakePage(lines, PAGE_COUNT) };   // 3쪽
        const Models::EnchantScrollPage below{ EnchantScrollSearchService::MakePage(lines, 0) };           // 0쪽 → 1쪽
        const Models::EnchantScrollPage above{ EnchantScrollSearchService::MakePage(lines, FAR_PAGE) };    // 9쪽 → 3쪽
        const Models::EnchantScrollPage empty{ EnchantScrollSearchService::MakePage({}, 1) };              // 빈 목록
        const bool isPaging{ first.m_quotes.size() == PAGE_LINES && first.m_pageCount == PAGE_COUNT && first.m_totalCount == LINE_COUNT && first.m_page == 1
            && last.m_quotes.size() == LAST_PAGE_LINES && last.m_page == PAGE_COUNT && below.m_page == 1 && above.m_page == PAGE_COUNT
            && empty.m_page == 0 && empty.m_pageCount == 0 && empty.m_quotes.empty() };   // 페이지 계산
        reporter.Check(isPaging, "2부 주문서 · 페이지 (23줄 → 10줄 · 3쪽 · 23개 / 3쪽 3줄 / 0 → 1쪽 / 9 → 3쪽 / 빈 목록 0쪽)",
            std::format("{}줄 · {}쪽 · 마지막 {}줄", first.m_quotes.size(), first.m_pageCount, last.m_quotes.size()));   // 결과

        // 거르기: 반지 6등급 = 줄5 · 줄11 · 줄17 (순서 유지)
        const std::vector<Models::EnchantScrollQuote> filtered{ EnchantScrollSearchService::Filter(lines, Models::ScrollPart::PART_RING, 6) };   // 반지 6등급
        const bool isFiltered{ filtered.size() == FILTERED_COUNT && filtered[0].m_item.m_name == "줄5" && filtered[1].m_item.m_name == "줄11" && filtered[2].m_item.m_name == "줄17" };   // 순서대로
        reporter.Check(isFiltered, "2부 주문서 · Filter (반지 · 6등급은 그 줄만 순서대로)", std::format("{}줄", filtered.size()));   // 결과
    }
}
