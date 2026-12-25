module LostArkMultiTool.Core.SelfTest.Checks;  // 자체 검사 · v1.20.0 공용 저장소 · 저장 형식 번호 · 골드 글자

import std;  // 표준 라이브러리
import LostArkMultiTool.Core.SelfTest.Support;  // 검사 공통 도구
import LostArkMultiTool.Core.CharacterArmoryStore;  // 무기고 공용 저장소
import LostArkMultiTool.Services.CombatEfficiency;  // 골드당 순위 항목 (전투력 골드 글자 검사)
import LostArkMultiTool.Core.GemPriceCache;  // 보석 최저가 공용 보관함
import LostArkMultiTool.Core.MarketAPI;  // 가짜 무기고 API의 기반
import LostArkMultiTool.Core.TextEncoding;  // 보고서용 글자 변환
import LostArkMultiTool.Models.CharacterArmory;  // 무기고 형식
import LostArkMultiTool.Models.CharacterInfo;  // 원정대 목록 형식
import LostArkMultiTool.Models.MarketItem;  // 거래소 매물 형식
import LostArkMultiTool.Models.RateLimitState;  // 호출 한도 형식
import LostArkMultiTool.Services.JSONFileStore;  // 저장 형식 번호 검사
import LostArkMultiTool.Services.JSONValue;  // 저장 내용 해석
import LostArkMultiTool.Views.CombatSimulatorDisplay;  // 전투력 순위 행의 골드 글자
import LostArkMultiTool.Views.CombatSimulatorView;  // 순위 행 형식
import LostArkMultiTool.Views.RefineSimulatorCommon;  // 재련 골드 글자

namespace LostArkMultiTool::Core::SelfTest  // 자체 검사 네임스페이스
{
    namespace  // 이 파일에서만 쓰는 상수 · 도우미
    {
        // ===== 가짜 캐릭터 이름 =====
        constexpr std::string_view FIRST_NAME{ "가짜캐릭터가" };   // 성공하는 이름
        constexpr std::string_view OLD_NAME{ "가짜캐릭터나" };     // 늦게 끝나는 옛 조회
        constexpr std::string_view NEW_NAME{ "가짜캐릭터다" };     // 먼저 끝나는 새 조회
        constexpr std::string_view FAIL_NAME{ "가짜캐릭터라" };    // 실패하는 이름

        // 네트워크 없이 무기고 조회 횟수만 세는 가짜 API (GetArmory는 백그라운드 스레드에서 불림)
        class FakeArmoryAPI final : public MarketAPI   // 가짜 무기고 API
        {
        public:
            void SetAPIKey(std::string) override {}   // 키 없음
            [[nodiscard]] double GetPrice(std::string_view, bool, bool) override { return {}; }   // 쓰지 않음
            [[nodiscard]] std::vector<Models::CharacterInfo> GetRoster(std::string_view) override { return {}; }   // 쓰지 않음
            [[nodiscard]] std::vector<Models::MarketItem> SearchMarketItems(int, std::string_view, std::string_view) override { return {}; }   // 쓰지 않음
            [[nodiscard]] std::optional<std::int64_t> GetLowestBuyPrice(std::string_view, int, std::stop_token) override { return std::nullopt; }   // 쓰지 않음
            [[nodiscard]] Models::RateLimitState GetRateLimit() const override { return {}; }   // 쓰지 않음

            // 호출 수를 세고, 이름에 따라 막거나 실패시킨 뒤 이름만 채운 무기고를 돌려줌
            [[nodiscard]] Models::CharacterArmory GetArmory(std::string_view charName) override   // 가짜 무기고 조회
            {
                const int callNumber{ ++m_calls };   // 몇 번째 호출인지
                if (charName == m_gateName && m_gate.valid()) m_gate.wait();   // 문이 열릴 때까지 대기
                if (charName == FAIL_NAME) throw std::runtime_error{ std::format("조회 실패 {}", callNumber) };   // 호출 번호를 담은 실패
                Models::CharacterArmory armory;           // 가짜 결과
                armory.m_characterName = charName;        // 이름
                return armory;                            // 결과
            }

            std::atomic<int> m_calls{};          // GetArmory 호출 수
            std::string m_gateName;              // 문 앞에서 기다릴 이름 (조회 시작 전에만 바꿈)
            std::shared_future<void> m_gate;     // 문 (조회 시작 전에만 바꿈)
        };

        // 조회 결과를 가져오면서 난 예외 문구 (예외가 없으면 빈 글자)
        [[nodiscard]] std::string TakeErrorText(ArmoryLookup& lookup)   // 예외 문구 받기
        {
            try
            {
                static_cast<void>(lookup.TakeResult());   // 결과 가져오기
            }
            catch (const std::runtime_error& error)   // 예외 처리
            {
                return error.what();   // 실패 문구
            }
            return {};   // 예외 없음
        }

        // ===== 저장 형식 번호 검사 =====
        constexpr std::string_view VERSION_KEY{ "DataVersion" };                 // 형식 번호 키
        constexpr std::wstring_view TEMP_FOLDER_PREFIX{ L"LoaMultiTool_SelfTest_" };   // 임시 폴더 이름 앞부분
        constexpr std::string_view NEWER_COPY_PREFIX{ "Newer.json.v99_" };       // 더 높은 번호의 보관 사본 이름 앞부분

        // 검사용 임시 폴더 (만들 때 새로 만들고 사라질 때 통째로 지움)
        class TempFolder   // 임시 폴더 (RAII)
        {
        public:
            TempFolder()   // 폴더 만들기
                : m_path{ std::filesystem::temp_directory_path() / std::format(L"{}{}", TEMP_FOLDER_PREFIX, std::chrono::steady_clock::now().time_since_epoch().count()) }   // 겹치지 않는 이름
            {
                if (!m_path.is_absolute() || !std::filesystem::create_directory(m_path)) throw std::runtime_error{ "임시 폴더를 만들지 못했어요" };   // 상대 경로면 사용자 폴더에 저장되므로 중단
            }

            ~TempFolder()   // 폴더 만들기
            {
                std::error_code errorCode;                      // 지우기 실패는 무시
                std::filesystem::remove_all(m_path, errorCode); // 이 검사가 만든 폴더만 지움
            }

            TempFolder(const TempFolder&) = delete;              // 복사 금지
            TempFolder& operator=(const TempFolder&) = delete;   // 복사 대입 금지

            [[nodiscard]] const std::filesystem::path& GetPath() const noexcept { return m_path; }   // 폴더 경로

        private:
            std::filesystem::path m_path;   // 임시 폴더 전체 경로
        };

        // JSONFileStore에 넘길 이름: 전체 경로(UTF-8)를 넘기면 사용자 데이터 폴더 대신 그 경로를 씀
        [[nodiscard]] std::string ToStoreName(const std::filesystem::path& path)   // 경로 → 저장소 이름
        {
            const std::u8string text{ path.u8string() };             // UTF-8 경로
            return std::string{ text.begin(), text.end() };          // char 문자열로
        }

        // 파일 전체 읽기 (없으면 빈 글자)
        [[nodiscard]] std::string ReadBytes(const std::filesystem::path& path)   // 파일 읽기
        {
            std::ifstream in{ path, std::ios::binary };   // 바이트 그대로
            return std::string{ std::istreambuf_iterator<char>{ in }, std::istreambuf_iterator<char>{} };   // 내용
        }

        // 검사용 파일 쓰기
        void WriteBytes(const std::filesystem::path& path, std::string_view text)   // 파일 쓰기
        {
            std::ofstream out{ path, std::ios::binary | std::ios::trunc };   // 새로 씀
            out << text;                                                     // 내용
        }

        // 폴더 안의 "Newer.json.v99_..." 보관 사본 목록
        [[nodiscard]] std::vector<std::filesystem::path> FindNewerCopies(const std::filesystem::path& folder)   // 보관 사본 찾기
        {
            std::vector<std::filesystem::path> copies;   // 찾은 사본
            for (const std::filesystem::directory_entry& entry : std::filesystem::directory_iterator{ folder })   // 폴더 안 파일마다
            {
                if (ToStoreName(entry.path().filename()).starts_with(NEWER_COPY_PREFIX)) copies.push_back(entry.path());   // 사본 이름
            }
            return copies;   // 결과
        }
    }

    // ===== 무기고 공용 저장소 =====
    void CheckArmoryStore(Reporter& reporter)   // 저장소 검사 본체
    {
        try
        {
            FakeArmoryAPI api;                                          // 저장소보다 오래 살아야 함
            const auto store{ std::make_shared<CharacterArmoryStore>() };   // 빈 저장소
            const std::string firstName{ FIRST_NAME };                  // 조회 이름

            // 같은 이름을 동시에 두 번 → API 1번
            ArmoryLookup first;                                         // 첫 번째 탭
            ArmoryLookup second;                                        // 두 번째 탭
            first.Start(store, api, firstName);                         // 조회 시작
            second.Start(store, api, firstName);                        // 같은 이름 → 합류
            const SharedArmory firstResult{ first.TakeResult() };       // 첫 번째 결과 (끝날 때까지 기다림)
            const SharedArmory secondResult{ second.TakeResult() };     // 두 번째 결과
            const int joinedCalls{ api.m_calls };                       // 호출 수
            reporter.Check(joinedCalls == 1 && firstResult != nullptr && firstResult == secondResult, "무기고 저장소 · 같은 이름 동시 2번 요청 → API 1번",   // 검사 기록
                std::format("호출 {}번 · 같은 결과 {}", joinedCalls, firstResult == secondResult));   // 세부

            // 끝난 뒤 다시 요청 → API 2번
            first.Start(store, api, firstName);                         // 새로 받기
            const SharedArmory againResult{ first.TakeResult() };       // 새 결과
            const int againCalls{ api.m_calls };                        // 호출 수
            reporter.Check(againCalls == 2 && againResult != nullptr && againResult != firstResult && store->GetLatest() == againResult,   // 검사 기록
                "무기고 저장소 · 끝난 뒤 다시 요청 → 새로 받기 (API 2번)", std::format("호출 {}번", againCalls));   // 세부

            // 실패 → 마지막 결과 유지 · 기다리던 쪽 모두 같은 예외
            const SharedArmory latestBefore{ store->GetLatest() };      // 실패 전 마지막 결과
            const std::uint64_t numberBefore{ store->GetLatestNumber() };   // 실패 전 순번
            const std::string failName{ FAIL_NAME };                    // 실패하는 이름
            first.Start(store, api, failName);                          // 조회
            second.Start(store, api, failName);                         // 합류
            const std::string firstError{ TakeErrorText(first) };       // 첫 번째가 받은 예외
            const std::string secondError{ TakeErrorText(second) };     // 두 번째가 받은 예외
            const bool isKept{ store->GetLatest() == latestBefore && store->GetLatestNumber() == numberBefore };   // 마지막 결과 그대로
            const int failCalls{ api.m_calls - againCalls };            // 실패 조회의 호출 수
            reporter.Check(isKept && failCalls == 1 && !firstError.empty() && firstError == secondError,   // 검사 기록
                "무기고 저장소 · 실패 → 마지막 결과 유지 · 기다리던 쪽 모두 같은 예외",   // 검사 기록
                std::format("유지 {} · 호출 {}번 · '{}' / '{}'", isKept, failCalls, firstError, secondError));   // 세부

            // TakeShared는 한 번만
            ArmoryLookup other;                                         // 조회한 적 없는 탭
            const SharedArmory taken{ other.TakeShared(*store) };       // 처음
            const SharedArmory takenAgain{ other.TakeShared(*store) };  // 두 번째
            const SharedArmory own{ first.TakeShared(*store) };         // 실패 조회를 직접 시작한 탭 (그 전 결과는 지나감)
            reporter.Check(taken == latestBefore && taken != nullptr && takenAgain == nullptr && own == nullptr,   // 검사 기록
                "무기고 저장소 · TakeShared는 다른 탭의 새 결과를 한 번만",   // 검사 기록
                std::format("처음 {} · 두 번째 빈 값 {} · 직접 조회한 탭 빈 값 {}", taken == latestBefore, takenAgain == nullptr, own == nullptr));   // 세부
        }
        catch (const std::exception& error) { reporter.Check(false, "무기고 저장소 · 합류 · 다시 받기 · 실패", error.what()); }   // 예외

        // 늦게 끝난 옛 조회가 새 결과를 덮지 않음
        try
        {
            FakeArmoryAPI api;                                          // 저장소보다 오래 살아야 함
            const auto store{ std::make_shared<CharacterArmoryStore>() };   // 빈 저장소
            ArmoryLookup oldLookup;                                     // 먼저 시작한 탭
            ArmoryLookup newLookup;                                     // 나중에 시작한 탭
            std::promise<void> gate;                                    // 뒤에 선언 → 중간에 예외가 나도 먼저 사라지며 문이 열림
            api.m_gateName = OLD_NAME;                                  // 옛 조회만 막음
            api.m_gate = gate.get_future().share();                     // 문
            oldLookup.Start(store, api, std::string{ OLD_NAME });       // 옛 조회
            newLookup.Start(store, api, std::string{ NEW_NAME });       // 새 조회
            const SharedArmory newResult{ newLookup.TakeResult() };     // 새 조회가 먼저 끝남
            const bool isOldWaiting{ !oldLookup.IsReady() };            // 옛 조회는 아직
            gate.set_value();                                           // 옛 조회를 끝냄
            const SharedArmory oldResult{ oldLookup.TakeResult() };     // 옛 결과
            const bool isNewKept{ store->GetLatest() == newResult };    // 새 결과 유지
            reporter.Check(isOldWaiting && isNewKept && oldResult != nullptr && oldResult->m_characterName == OLD_NAME,   // 검사 기록
                "무기고 저장소 · 늦게 끝난 옛 조회가 새 결과를 덮지 않음", std::format("옛 대기 {} · 새 결과 유지 {}", isOldWaiting, isNewKept));   // 세부
        }
        catch (const std::exception& error) { reporter.Check(false, "무기고 저장소 · 늦게 끝난 옛 조회", error.what()); }   // 예외
    }

    // ===== 보석 최저가 보관함 =====
    void CheckGemPriceCache(Reporter& reporter)   // 보관함 검사 본체
    {
        constexpr std::int64_t FETCHED_AT{ 1'000'000 };    // 받은 시각
        constexpr std::int64_t FRESH_AGE{ 599 };           // 아직 신선한 나이 (초)
        constexpr std::int64_t EXPIRED_AGE{ 600 };         // 만료되는 나이 (초)
        constexpr std::int64_t PRICE{ 12'345 };            // 처음 가격
        constexpr std::int64_t OTHER_PRICE{ 999 };         // 다른 가격
        const std::string name{ "10레벨 광휘의 보석" };    // 거래소 이름

        GemPriceCache cache;                               // 빈 보관함
        cache.Store(name, PRICE, FETCHED_AT);              // 처음 값

        reporter.Check(cache.IsFresh(name, FETCHED_AT + FRESH_AGE), "보석 보관함 · 599초는 신선");                 // 경계 안
        reporter.Check(!cache.IsFresh(name, FETCHED_AT + EXPIRED_AGE), "보석 보관함 · 600초는 만료");              // 경계 밖

        const std::uint64_t priceRevision{ cache.GetPriceRevision() };    // 가격 번호
        const std::uint64_t updateRevision{ cache.GetUpdateRevision() };  // 값 번호
        cache.Store(name, OTHER_PRICE, FETCHED_AT - 1);                   // 더 오래된 시각의 값
        const CachedGemPrice* entry{ cache.Find(name) };                  // 보관 칸
        const bool isIgnored{ entry != nullptr && entry->m_price == PRICE && entry->m_fetchedAt == FETCHED_AT   // 값 · 시각 · 번호가 그대로인지
            && cache.GetPriceRevision() == priceRevision && cache.GetUpdateRevision() == updateRevision };   // 아무것도 안 바뀜
        reporter.Check(isIgnored, "보석 보관함 · 더 오래된 시각의 값은 무시");   // 검사 기록

        cache.Store(name, PRICE, FETCHED_AT + 1);                         // 같은 가격, 더 나중 시각
        entry = cache.Find(name);                                         // 다시 찾기
        const bool isSameRevision{ entry != nullptr && entry->m_fetchedAt == FETCHED_AT + 1   // 시각과 값 번호만 바뀌었는지
            && cache.GetPriceRevision() == priceRevision && cache.GetUpdateRevision() > updateRevision };   // 시각만 바뀜
        reporter.Check(isSameRevision, "보석 보관함 · 같은 가격이면 가격 번호 그대로 (시각 · 값 번호만 갱신)",   // 검사 기록
            std::format("가격 번호 {} → {}", priceRevision, cache.GetPriceRevision()));   // 세부
    }

    // ===== 저장 파일 형식 번호 (임시 폴더에서만) =====
    void CheckFormatVersion(Reporter& reporter)   // 형식 번호 검사 본체
    {
        constexpr int NEWER_VERSION{ 99 };     // 나중 버전의 번호
        constexpr int TRACKER_VERSION{ 2 };    // 낙원력 트래커 형식 번호
        const auto ignore{ [](const Services::JSONValue&) {} };   // 읽은 내용을 쓰지 않는 콜백
        const auto versionOf{ [](const Services::JSONValue& root) { return static_cast<int>(root.FindMember(VERSION_KEY).GetNumber()); } };   // 형식 번호 (없으면 0)

        try
        {
            const TempFolder folder;   // 이 검사 전용 폴더

            // 번호 없는 파일이 똑같이 읽힘
            const std::filesystem::path plainPath{ folder.GetPath() / L"Plain.json" };   // 예전 파일
            const std::string original{ R"({"CharacterName":"테스트","Value":7,"List":[1,2]})" };   // 번호 없는 내용
            WriteBytes(plainPath, original);                                             // 준비
            Services::JSONFileStore plainStore{ ToStoreName(plainPath) };                // 기본 번호 1
            std::string loadedText;                                                      // 읽은 내용
            const Services::JSONLoadResult result{ plainStore.Load([&loadedText](const Services::JSONValue& root) { loadedText = Services::WriteJSONText(root); }) };   // 읽기
            const bool isSame{ loadedText == Services::WriteJSONText(Services::ParseJSONText(original)) };   // 내용 동일
            const bool isQuiet{ !result.m_warning.has_value() && !result.m_isImported && ReadBytes(plainPath) == original };   // 안내 없음 · 파일 그대로
            reporter.Check(isSame && isQuiet, "저장 형식 번호 · 번호 없는 파일이 똑같이 읽힘", std::format("동일 {} · 조용함 {}", isSame, isQuiet));   // 세부

            // 저장하면 맨 앞에 DataVersion 1
            plainStore.Save(original);                                                   // 저장
            const Services::JSONValue saved{ Services::ParseJSONText(ReadBytes(plainPath)) };   // 저장 결과
            const bool isFirst{ saved.GetKeys() == std::vector<std::string>{ std::string{ VERSION_KEY }, "CharacterName", "Value", "List" } };   // 맨 앞 · 순서 유지
            reporter.Check(isFirst && versionOf(saved) == Services::DEFAULT_FORMAT_VERSION, "저장 형식 번호 · 저장하면 맨 앞에 DataVersion 1",   // 검사 기록
                std::format("번호 {} · 순서 {}", versionOf(saved), isFirst));   // 세부

            // 번호 99인 파일을 읽고 저장 → 원본과 같은 ".v99_시각" 사본
            const std::filesystem::path newerPath{ folder.GetPath() / L"Newer.json" };   // 나중 버전 파일
            const std::string newerText{ R"({"DataVersion":99,"A":1,"Unknown":true})" };   // 모르는 키 포함
            WriteBytes(newerPath, newerText);                                            // 준비
            Services::JSONFileStore newerStore{ ToStoreName(newerPath) };                // 기본 번호 1
            static_cast<void>(newerStore.Load(ignore));                                  // 읽기
            newerStore.Save(R"({"A":2})");                                               // 덮어쓰기
            const std::vector<std::filesystem::path> copies{ FindNewerCopies(folder.GetPath()) };   // 보관 사본
            const bool isCopied{ copies.size() == 1 && ReadBytes(copies.front()) == newerText };    // 원본과 같음
            const Services::JSONValue overwritten{ Services::ParseJSONText(ReadBytes(newerPath)) };   // 덮어쓴 파일
            reporter.Check(isCopied && versionOf(overwritten) == Services::DEFAULT_FORMAT_VERSION,   // 검사 기록
                "저장 형식 번호 · 번호 99 파일은 원본을 .v99_시각 사본으로 보관한 뒤 저장",   // 검사 기록
                std::format("사본 {}개 · 원본과 같음 {} · 저장 번호 {} (읽은 번호 {})", copies.size(), isCopied, versionOf(overwritten), NEWER_VERSION));   // 세부

            // NO_FORMAT_VERSION이면 번호 없음
            const std::filesystem::path sharedPath{ folder.GetPath() / L"NoVersion.json" };   // 원본 프로그램과 같이 쓰는 형식
            Services::JSONFileStore sharedStore{ ToStoreName(sharedPath), {}, Services::NO_FORMAT_VERSION };   // 번호 없음
            sharedStore.Save(original);                                                  // 저장
            reporter.Check(ReadBytes(sharedPath) == original, "저장 형식 번호 · NO_FORMAT_VERSION이면 번호를 넣지 않음 (내용 그대로)");   // 검사 기록

            // 번호 2 유지
            const std::filesystem::path trackerPath{ folder.GetPath() / L"Tracker.json" };   // 트래커 형식
            const std::string trackerText{ R"({"DataVersion":2,"Value":7})" };               // 이미 번호가 있는 내용
            WriteBytes(trackerPath, trackerText);                                            // 준비
            Services::JSONFileStore trackerStore{ ToStoreName(trackerPath), {}, TRACKER_VERSION };   // 번호 2
            static_cast<void>(trackerStore.Load(ignore));                                    // 읽기
            trackerStore.Save(trackerText);                                                  // 저장
            const Services::JSONValue tracker{ Services::ParseJSONText(ReadBytes(trackerPath)) };   // 저장 결과
            const bool isSingle{ tracker.GetKeys() == std::vector<std::string>{ std::string{ VERSION_KEY }, "Value" } };   // 키가 늘지 않음
            reporter.Check(isSingle && versionOf(tracker) == TRACKER_VERSION, "저장 형식 번호 · 번호 2 저장소는 2 유지 (키 중복 없음)",   // 검사 기록
                std::format("번호 {} · 키 {}개", versionOf(tracker), tracker.GetKeys().size()));   // 세부
        }
        catch (const std::exception& error) { reporter.Check(false, "저장 형식 번호", error.what()); }   // 예외
    }

    // ===== 골드 글자 =====
    void CheckGoldText(Reporter& reporter)   // 골드 글자 검사 본체
    {
        constexpr std::array<std::pair<double, std::wstring_view>, 4> COMBAT_CASES{ {   // 시험 값과 기대 글자
            { 8'250.0, L"8,250" }, { 283'000.0, L"28.3만" }, { 99'996'000.0, L"1.0억" }, { -283'000.0, L"-28.3만" } } };   // 골드 → 전투력 순위 글자
        constexpr double REFINE_GOLD{ 590'000.0 };                   // 재련 골드
        constexpr std::wstring_view REFINE_TEXT{ L"59.0만 G" };      // 재련 글자

        std::vector<Services::EfficiencyItem> items;   // 순위 항목 (골드만 채움)
        for (const auto& [gold, text] : COMBAT_CASES)   // 하나씩
        {
            Services::EfficiencyItem item;             // 보석 항목
            item.m_gold = gold;              // 골드
            items.push_back(item);           // 목록에
        }
        const std::vector<Views::CombatEfficiencyRow> rows{ Views::BuildEfficiencyRows(items) };   // 화면 행 (골드 글자 함수는 비공개라 행으로 확인)
        bool isCombatMatched{ rows.size() == COMBAT_CASES.size() };   // 행 수
        std::wstring combatDetail;                                    // 실제 글자
        for (std::size_t index{}; index < rows.size() && index < COMBAT_CASES.size(); ++index)   // 하나씩
        {
            isCombatMatched = isCombatMatched && rows[index].m_gold == COMBAT_CASES[index].second;   // 글자 비교
            combatDetail += rows[index].m_gold + L" / ";                                             // 보고서용
        }
        reporter.Check(isCombatMatched, "골드 글자 · 전투력 순위 (8,250 · 28.3만 · 1.0억 · -28.3만)", TextEncoding::WideToUTF8(combatDetail));   // 결과

        const std::wstring refineText{ Views::RefineSimulatorCommon::FormatShortGold(REFINE_GOLD) };   // 재련 글자
        reporter.Check(refineText == REFINE_TEXT, "골드 글자 · 재련 590000 → 59.0만 G", TextEncoding::WideToUTF8(refineText));   // 결과
    }
}
