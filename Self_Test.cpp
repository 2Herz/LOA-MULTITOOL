module;

#define NOMINMAX
#include <Windows.h>									// GetModuleFileNameW, GetFileVersionInfoW, VerQueryValueW

#pragma comment(lib, "version.lib")					// 버전 정보 API
#pragma comment(lib, "gdi32.lib")					// 숫자 읽기 검사용 글자 그리기 (GDI)

module LostArkMultiTool.Core.SelfTest;

import std;
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Core.APPExceptions;  // API 키 오류 문구 검사
import LostArkMultiTool.Core.CombatRegression;
import LostArkMultiTool.Models.CombatCoefficientData;
import LostArkMultiTool.Models.Season;  // 낙원력 이번 주차 계산
import LostArkMultiTool.Models.WeeklyRecord;  // 낙원력 손 입력 기록
import LostArkMultiTool.Models.RefineData;
import LostArkMultiTool.Models.CharacterArmory;
import LostArkMultiTool.Models.CombatPhaseData;  // 2부 수치표 검사
import LostArkMultiTool.Core.CombatPhaseModel;  // 2부 상대 모델 검사
import LostArkMultiTool.Core.CombatEfficiency;  // 골드당 전투력 순위 검사
import LostArkMultiTool.Services.ArmoryParser;
import LostArkMultiTool.Services.JSONValue;
import LostArkMultiTool.Core.TextEncoding;
import LostArkMultiTool.Vision.BossHealthDetector;
import LostArkMultiTool.Vision.BuffDetector;  // 버프 타이머 인식기
import LostArkMultiTool.Vision.BossTimerDetector;  // 광폭화 · 토벌 남은 시간
import LostArkMultiTool.Vision.BuffTemplates;  // 버프 종류
import LostArkMultiTool.Views.BossPanel;
import LostArkMultiTool.Views.FinderFormat;  // 검색기 5종 공통 글자 형식
import LostArkMultiTool.Views.OverlayPanel;  // 패널 위치 · 사용자 위치 검사
import LostArkMultiTool.Vision.CombatAnalyzerDetector;  // 전투 분석기 인식기
import LostArkMultiTool.Views.DamagePanel;  // 딜 지분 계산
import LostArkMultiTool.Vision.CharacterDetector;
import LostArkMultiTool.Vision.NameplateMemory;
import LostArkMultiTool.Vision.FrameImage;
import LostArkMultiTool.Vision.ImageFile;
import LostArkMultiTool.Vision.ScreenCaptureService;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Views.DX11Renderer;
import LostArkMultiTool.Views.OverlayWindow;
import LostArkMultiTool.Views.MiniToolPanel;
import LostArkMultiTool.Views.CharacterPanel;
import LostArkMultiTool.Views.MainWindow;
import LostArkMultiTool.Views.UI.Slider;
import LostArkMultiTool.Views.UI.TextBox;  // 입력칸 붙여넣기 검사
import LostArkMultiTool.Core.Platform;  // 가짜 클립보드
import LostArkMultiTool.Views.OverlayPlaceholderTool;
import LostArkMultiTool.Core.Input;
import LostArkMultiTool.Core.ToolManager;
import LostArkMultiTool.Vision.ScreenWatcher;
import LostArkMultiTool.Vision.TextRecognizer;
import LostArkMultiTool.Views.GemFinderManager;  // 탭 매니저 헤드리스 생성 검사
import LostArkMultiTool.Views.AccessoryFinderManager;  // 탭 매니저 헤드리스 생성 검사
import LostArkMultiTool.Views.ArkGemFinderManager;  // 탭 매니저 헤드리스 생성 검사
import LostArkMultiTool.Views.EngravingFinderManager;  // 탭 매니저 헤드리스 생성 검사
import LostArkMultiTool.Views.RefineBookFinderManager;  // 탭 매니저 헤드리스 생성 검사
import LostArkMultiTool.Views.CalculatorManager;  // 탭 매니저 헤드리스 생성 검사
import LostArkMultiTool.Views.TrackerManager;  // 탭 매니저 헤드리스 생성 검사
import LostArkMultiTool.Views.CombatSimulatorManager;  // 탭 매니저 헤드리스 생성 검사
import LostArkMultiTool.Views.RefineSimulatorManager;  // 탭 매니저 헤드리스 생성 검사
import LostArkMultiTool.Views.VisionManager;  // 주입 순서 검사
import LostArkMultiTool.Views.OverlayManager;  // 주입 순서 검사
import LostArkMultiTool.Views.OverlaySetupManager;  // 주입 순서 검사
import LostArkMultiTool.Views.APIKeyDialog;  // API 키 정리 · 형식 검사
import LostArkMultiTool.Models.Character;  // 2부 재료 키 · 옛 재료 키 보존 검사
import LostArkMultiTool.Models.ItemData;  // 재료 수량
import LostArkMultiTool.Models.UserData;  // 메모리 저장소 검사용
import LostArkMultiTool.Models.CombatExtraState;  // 스톤 각인 줄
import LostArkMultiTool.Models.MarketItem;  // 강화책 시세 검사용
import LostArkMultiTool.Models.RefineBookQuote;  // 강화책 정렬 결과
import LostArkMultiTool.Services.JSONDataRepository;  // 귀속재료 저장 변환 검사
import LostArkMultiTool.Services.JSONGemDataRepository;  // 보석 저장 변환 검사
import LostArkMultiTool.Services.CombatSimulatorStore;  // 전투력 시뮬레이터 저장 변환 검사
import LostArkMultiTool.Models.InfusionData;  // 마력 주입 표 검사
import LostArkMultiTool.Services.InfusionCalculator;  // 마력 주입 계산 검사
import LostArkMultiTool.Views.InfusionCalculatorManager;  // 탭 매니저 헤드리스 생성 검사
import LostArkMultiTool.Views.InfusionCalculatorView;  // 마력 주입 계산기 배치 검사
import LostArkMultiTool.Views.PageLayout;  // 카드 간격 · 통계 카드 높이
import LostArkMultiTool.Core.DataRepository;  // 메모리 저장소 (파일에 쓰지 않음)
import LostArkMultiTool.Services.AssetCalculationService;  // 재료 시세 요청 수 검사
import LostArkMultiTool.Services.MarketRefineBookPriceService;  // 강화책 정렬 검사
import LostArkMultiTool.Core.MarketAPI;  // 가짜 시세 API
import LostArkMultiTool.Services.WinHTTPMarketAPI;  // 경매장 막음 검사
import LostArkMultiTool.Models.CharacterInfo;  // 원정대 목록 형식
import LostArkMultiTool.Models.RateLimitState;  // 호출 한도 형식
import LostArkMultiTool.Models.GemCatalog;  // 보석 조회 대상 검사
import LostArkMultiTool.Models.GemData;  // 보석 기록 보존 검사
import LostArkMultiTool.Models.PriceAlarm;  // 보석 알림
import LostArkMultiTool.Core.GemDataRepository;  // 메모리 보석 저장소
import LostArkMultiTool.Services.AuctionGemPriceService;  // 보석 감시 대상 검사
import LostArkMultiTool.Services.EnchantScrollSearchService;  // 주문서 시세 검사
import LostArkMultiTool.Models.RefinePlan;  // 재련 입력 · 결과 형식
import LostArkMultiTool.Services.RefineCalculator;  // 재련 계산
import LostArkMultiTool.Services.MarketRefineSimulationService;  // 재련 시세 갱신 검사

namespace LostArkMultiTool::Core::SelfTest
{
    namespace
    {
        namespace Coefficients = Models::CombatCoefficientData;   // 전투력 계수 표
        namespace Refine = Models::RefineData;                    // 재련 표

        constexpr std::wstring_view SELF_TEST_ARGUMENT{ L"--self-test" };   // 명령줄 인자
        constexpr double SHARE_SUM_TOLERANCE{ 1e-4 };                        // 트리별 랭크 몫 합 허용 오차 (소수 5자리 반올림)
        constexpr double EXPECTED_SHARE_SUM{ 1.0 };                          // 몫 합은 1
        constexpr double TOP_GEM_FACTOR{ 1.0 };                              // 10레벨 보석 계수 = 1 (기준)
        constexpr double GEM_FACTOR_TOLERANCE{ 1e-9 };                       // 계수 비교 허용 오차
        constexpr std::size_t PASSIVE_RANK_COUNT{ 7 };                       // 랭크 0 ~ 6
        constexpr double MIN_PROBABILITY{ 0.0 };                             // 확률 하한 (초과해야 함)
        constexpr double MAX_PROBABILITY{ 1.0 };                             // 확률 상한
        constexpr double MAX_UNCERTAINTY_PERCENT{ 5.0 };                     // 계통 오차 추정이 이보다 크면 이상한 값
        constexpr std::string_view PASS_TEXT{ "PASS" };                      // 통과 표시
        constexpr std::string_view FAIL_TEXT{ "FAIL" };                      // 실패 표시
        constexpr std::string_view NOTE_TEXT{ "NOTE" };                      // 안내 표시 (실패 수에 안 셈)
        constexpr std::size_t MAX_REPORTED_FAILURES{ 20 };                   // 보고서에 적을 회귀 초과 줄 수 (오차 큰 순)
        constexpr std::size_t EXE_PATH_BUFFER_SIZE{ 32767 };                 // 윈도우가 지원하는 가장 긴 경로 길이
        constexpr std::wstring_view PRODUCT_VERSION_KEY{ L"\\StringFileInfo\\041204b0\\ProductVersion" };   // App_Version.rc 한국어 · 유니코드 블록의 제품 버전

        // 검사 결과를 모아 보고서로 만드는 도구
        class Reporter
        {
        public:
            // 한 항목 결과 기록 (실패면 이유도 함께)
            void Check(bool isPassed, std::string_view name, std::string_view detail = {})
            {
                if (!isPassed) ++m_failCount;                                                    // 실패 수
                m_lines += std::format("[{}] {}{}{}\n", isPassed ? PASS_TEXT : FAIL_TEXT, name,
                    detail.empty() ? "" : " : ", detail);                                         // 한 줄 기록
            }

            // 안내 한 줄 기록 (통과 · 실패에 영향 없음)
            void Note(std::string_view text)
            {
                m_lines += std::format("[{}] {}\n", NOTE_TEXT, text);   // 한 줄 기록
            }

            [[nodiscard]] int GetFailCount() const noexcept { return m_failCount; }   // 실패 항목 수
            [[nodiscard]] const std::string& GetText() const noexcept { return m_lines; }   // 보고서 본문

        private:
            int m_failCount{};     // 실패 수
            std::string m_lines;   // 누적 보고서
        };

        // 유한한 수인지 (NaN · 무한대 걸러냄)
        [[nodiscard]] bool IsFiniteValue(double value) noexcept
        {
            return std::isfinite(value);   // 표준 검사
        }

        // 키 · 값 표가 비어 있지 않고 모든 값이 유한한지
        void CheckKeyedTable(Reporter& reporter, std::string_view name, std::span<const Coefficients::KeyedValue> table)
        {
            const bool isFinite{ std::ranges::all_of(table, [](const Coefficients::KeyedValue& row) { return IsFiniteValue(row.m_value); }) };   // 값 검사
            const bool hasEmptyKey{ std::ranges::any_of(table, [](const Coefficients::KeyedValue& row) { return row.m_key.empty(); }) };       // 빈 키
            reporter.Check(!table.empty() && isFinite && !hasEmptyKey, name, std::format("{}줄", table.size()));   // 결과
        }

        // ===== 전투력 계수 =====
        void CheckCombatCoefficients(Reporter& reporter)
        {
            // 아크 패시브 트리별 랭크 몫 합 = 1
            const std::span<const double> shares{ Coefficients::GetPassiveRankTreeShares() };                    // 진화 · 깨달음 · 도약
            const double shareSum{ std::accumulate(shares.begin(), shares.end(), 0.0) };                        // 합
            reporter.Check(std::abs(shareSum - EXPECTED_SHARE_SUM) < SHARE_SUM_TOLERANCE, "아크 패시브 트리 몫 합 = 1", std::format("{:.6f}", shareSum));

            // 랭크 배율: 7칸 · 양수 · 랭크가 오를수록 줄지 않음
            const std::span<const double> rankRatios{ Coefficients::GetPassiveRankRatios() };                   // 랭크 0 ~ 6
            const bool isRankPositive{ std::ranges::all_of(rankRatios, [](double ratio) { return IsFiniteValue(ratio) && ratio > 0.0; }) };   // 양수
            const bool isRankSorted{ std::ranges::is_sorted(rankRatios) };                                      // 단조 증가
            reporter.Check(rankRatios.size() == PASSIVE_RANK_COUNT && isRankPositive && isRankSorted, "아크 패시브 랭크 배율 (7칸 · 양수 · 단조)");

            // 보석 계수: 레벨이 오를수록 커지고 마지막(10레벨) = 1
            const std::span<const double> gemFactors{ Coefficients::GetGemFactors() };                          // 첫 레벨부터
            const bool isGemSorted{ std::ranges::is_sorted(gemFactors) };                                       // 단조 증가
            const bool isGemTopOne{ !gemFactors.empty() && std::abs(gemFactors.back() - TOP_GEM_FACTOR) < GEM_FACTOR_TOLERANCE };   // 기준
            reporter.Check(isGemSorted && isGemTopOne, "보석 레벨 계수 (단조 · 10레벨 = 1)");
            reporter.Check(Coefficients::GetNoGemValue() <= gemFactors.front(), "보석 없음 계수 ≤ 첫 레벨 계수");

            // 장비 · 완갑 · 아크 코어 표가 비어 있지 않음
            reporter.Check(!Coefficients::GetEquipmentTables().empty(), "장비 능력치 표", std::format("{}개", Coefficients::GetEquipmentTables().size()));
            reporter.Check(!Coefficients::GetVambraceGrades().empty(), "완갑 등급 표", std::format("{}개", Coefficients::GetVambraceGrades().size()));
            reporter.Check(!Coefficients::GetArkCorePoints().empty(), "아크 코어 포인트 표", std::format("{}줄", Coefficients::GetArkCorePoints().size()));
            reporter.Check(!Coefficients::GetEngravingBooks().empty(), "각인서 효과 표", std::format("{}개", Coefficients::GetEngravingBooks().size()));

            // 키 · 값 표 (빈 키 · NaN 없음)
            CheckKeyedTable(reporter, "악세 연마 옵션", Coefficients::GetAccessoryOptions());
            CheckKeyedTable(reporter, "팔찌 옵션", Coefficients::GetBraceletOptions());
            CheckKeyedTable(reporter, "스톤 레벨 1 효과", Coefficients::GetStoneLevelOne());
            CheckKeyedTable(reporter, "아크 그리드 젬 레벨당 효과", Coefficients::GetArkGemPerLevel());
            CheckKeyedTable(reporter, "아바타 등급별 주스탯 %", Coefficients::GetAvatarPercent());
            CheckKeyedTable(reporter, "깨달음 포인트 배율", Coefficients::GetEnlightenmentRatios());
            CheckKeyedTable(reporter, "계통별 예상 오차", Coefficients::GetUncertainties());

            // 예상 오차는 0 이상 · 상식적인 크기
            const bool isUncertaintyRange{ std::ranges::all_of(Coefficients::GetUncertainties(),
                [](const Coefficients::KeyedValue& row) { return row.m_value >= 0.0 && row.m_value <= MAX_UNCERTAINTY_PERCENT; }) };   // 0 ~ 5%
            reporter.Check(isUncertaintyRange, "계통별 예상 오차 범위 (0 ~ 5%)");

            // 계수 측정 날짜가 적혀 있음 (앱 안내 문구에 표시)
            reporter.Check(!Coefficients::GetCoefficientMeasuredAt().empty(), "계수 측정 날짜 기록");
        }

        // 실행 파일 버전 정보(App_Version.rc)의 제품 버전이 APP_VERSION과 같은지 (버전을 올릴 때 rc를 빠뜨리면 실패)
        void CheckVersionResource(Reporter& reporter)
        {
            std::wstring exePath(EXE_PATH_BUFFER_SIZE, L'\0');                                                   // 실행 파일 경로 버퍼
            const DWORD pathLength{ ::GetModuleFileNameW(nullptr, exePath.data(), static_cast<DWORD>(exePath.size())) };   // 경로 읽기
            exePath.resize(pathLength);                                                                          // 실제 길이로 자름

            DWORD handle{};                                                                                      // 쓰지 않는 값 (API 형식)
            const DWORD infoSize{ ::GetFileVersionInfoSizeW(exePath.c_str(), &handle) };                         // 버전 정보 크기
            std::vector<std::byte> info(infoSize);                                                               // 버전 정보 버퍼
            const bool hasInfo{ infoSize > 0 && ::GetFileVersionInfoW(exePath.c_str(), 0, infoSize, info.data()) != FALSE };   // 읽기

            wchar_t* text{ nullptr };                                                                            // 버퍼 안을 가리키기만 함 (해제 불필요)
            UINT textLength{};                                                                                   // 글자 수 (끝 0 포함)
            const bool hasVersion{ hasInfo && ::VerQueryValueW(info.data(), PRODUCT_VERSION_KEY.data(), reinterpret_cast<void**>(&text), &textLength) != FALSE
                && text != nullptr && textLength > 0 };                                                          // 제품 버전 찾기
            const std::wstring resourceVersion{ hasVersion ? std::wstring{ text } : std::wstring{} };            // 리소스 버전 글자
            const std::wstring appVersion{ APPConstants::APP_VERSION.begin(), APPConstants::APP_VERSION.end() }; // 코드 버전 (ASCII)

            const std::string resourceText{ resourceVersion.begin(), resourceVersion.end() };                    // 보고서용 (버전은 ASCII)
            reporter.Check(resourceVersion == appVersion, "실행 파일 버전 정보",
                std::format("rc {} / APP_VERSION {}", hasVersion ? resourceText : std::string{ "없음" }, APPConstants::APP_VERSION));   // 비교 결과
        }


        // ===== 무기고 해석 두 경로 비교 (글자 직접 해석 vs JSONValue 경유) + 오류 경로 =====
        void CheckArmoryParsePaths(Reporter& reporter, const std::filesystem::path& reportPath)
        {
            const std::optional<std::filesystem::path> dataDirectory{ CombatRegression::FindDataDirectory(reportPath.parent_path()) };   // Verify/lopec_results
            const std::filesystem::path armoryDirectory{ dataDirectory.value_or(std::filesystem::path{}) / "regression" / "armory" };   // 무기고 폴더
            bool isFormatError{};   // 형식 오류가 났는지
            try { (void)Services::ParseArmory(std::string_view{ "<html>" }); }   // HTML 응답
            catch (const Services::ArmoryFormatError&) { isFormatError = true; }  // 기대한 오류
            reporter.Check(isFormatError, "무기고 해석 · HTML 응답 → ArmoryFormatError");   // 오류 경로 1
            isFormatError = false;   // 다시 초기화
            try { (void)Services::ParseArmory(std::string_view{ "" }); }   // 빈 응답
            catch (const Services::ArmoryFormatError&) { isFormatError = true; }  // 기대한 오류
            reporter.Check(isFormatError, "무기고 해석 · 빈 글자 → ArmoryFormatError");   // 오류 경로 2

            if (!dataDirectory.has_value() || !std::filesystem::is_directory(armoryDirectory))
            {
                reporter.Check(true, "무기고 해석 두 경로 비교 (건너뜀)", "저장된 무기고 응답 없음");   // 데이터 없는 PC
                return;
            }
            std::vector<std::filesystem::path> files;   // 무기고 JSON 파일들
            for (const std::filesystem::directory_entry& entry : std::filesystem::directory_iterator{ armoryDirectory })   // 폴더 순회
            {
                if (entry.path().extension() == ".json") files.push_back(entry.path());   // JSON만
            }
            std::ranges::sort(files);   // 매번 같은 순서
            std::size_t comparedCount{};   // 비교한 파일 수
            std::size_t mismatchCount{};   // 다른 파일 수
            std::string firstMismatch;     // 처음 다른 파일 이름
            for (const std::filesystem::path& path : files)   // 파일마다 (전부 비교)
            {
                std::ifstream file{ path, std::ios::binary };   // 파일
                const std::string text{ std::istreambuf_iterator<char>{ file }, std::istreambuf_iterator<char>{} };   // 내용
                const Models::CharacterArmory direct{ Services::ParseArmory(std::string_view{ text }) };   // 새 경로
                const Models::CharacterArmory viaValue{ Services::ParseArmory(Services::ParseJSONText(text)) };   // 기존 경로
                bool isSame{ direct.m_characterName == viaValue.m_characterName && direct.m_className == viaValue.m_className
                    && direct.m_itemAvgLevel == viaValue.m_itemAvgLevel && direct.m_combatPower == viaValue.m_combatPower
                    && direct.m_totalMainStat == viaValue.m_totalMainStat && direct.m_gemLevels == viaValue.m_gemLevels
                    && direct.m_gemKinds == viaValue.m_gemKinds && direct.m_gemBaseAttackRate == viaValue.m_gemBaseAttackRate };   // 기본 필드
                for (std::size_t index{}; index < Models::GEAR_PART_COUNT; ++index)   // 부위마다
                {
                    const std::optional<Models::GearItem>& left{ direct.m_gears[index] };      // 새 경로 장비
                    const std::optional<Models::GearItem>& right{ viaValue.m_gears[index] };   // 기존 경로 장비
                    if (left.has_value() != right.has_value()) { isSame = false; continue; }   // 장비 유무가 다름
                    if (!left.has_value()) continue;   // 둘 다 없음
                    isSame = isSame && left->m_type == right->m_type && left->m_name == right->m_name && left->m_grade == right->m_grade
                        && left->m_enhancement == right->m_enhancement && left->m_advancedEnhancement == right->m_advancedEnhancement
                        && left->m_quality == right->m_quality && left->m_mainStat == right->m_mainStat && left->m_weaponAttack == right->m_weaponAttack
                        && left->m_itemLevel == right->m_itemLevel && left->m_tier == right->m_tier && left->m_elaStage == right->m_elaStage;   // 레벨 · 품질 포함
                }
                for (std::size_t index{}; index < direct.m_extra.m_accessories.size(); ++index)   // 악세서리마다
                {
                    isSame = isSame && direct.m_extra.m_accessories[index] == viaValue.m_extra.m_accessories[index];   // 옵션 · 주스탯
                    isSame = isSame && direct.m_accessoryItems[index].has_value() == viaValue.m_accessoryItems[index].has_value();   // 장비 정보 유무
                    if (isSame && direct.m_accessoryItems[index].has_value())
                    {
                        isSame = direct.m_accessoryItems[index]->m_quality == viaValue.m_accessoryItems[index]->m_quality
                            && direct.m_accessoryItems[index]->m_tier == viaValue.m_accessoryItems[index]->m_tier;   // 품질 · 티어
                    }
                }
                isSame = isSame && direct.m_extra.m_braceletStats == viaValue.m_extra.m_braceletStats && direct.m_extra.m_braceletOptions == viaValue.m_extra.m_braceletOptions
                    && direct.m_extra.m_stone == viaValue.m_extra.m_stone && direct.m_extra.m_books == viaValue.m_extra.m_books
                    && direct.m_extra.m_cores == viaValue.m_extra.m_cores && direct.m_extra.m_arkGemLevels == viaValue.m_extra.m_arkGemLevels
                    && direct.m_extra.m_passive == viaValue.m_extra.m_passive && direct.m_extra.m_vambraceLevel == viaValue.m_extra.m_vambraceLevel
                    && direct.m_extra.m_isEstherWeapon == viaValue.m_extra.m_isEstherWeapon && direct.m_extra.m_role == viaValue.m_extra.m_role
                    && direct.m_braceletItem.has_value() == viaValue.m_braceletItem.has_value() && direct.m_stoneItem.has_value() == viaValue.m_stoneItem.has_value();   // 나머지 필드
                ++comparedCount;   // 비교 수
                if (!isSame)
                {
                    if (mismatchCount == 0) firstMismatch = path.filename().string();   // 처음 다른 파일
                    ++mismatchCount;   // 다른 파일 수
                }
            }
            reporter.Check(comparedCount > 0 && mismatchCount == 0, "무기고 해석 · 글자 직접 해석 = JSONValue 경유 해석",
                std::format("{}개 비교 · 다른 파일 {}개 {}", comparedCount, mismatchCount, firstMismatch));   // 요약
        }

        // ===== lopec 회귀 (실제 엔진 예측 vs lopec 측정, 측정 데이터가 없는 PC면 건너뜀) =====
        void CheckLopecRegression(Reporter& reporter, const std::filesystem::path& reportPath)
        {
            const std::optional<std::filesystem::path> dataDirectory{ CombatRegression::FindDataDirectory(reportPath.parent_path()) };   // 실행 파일 위쪽의 Verify/lopec_results
            if (!dataDirectory.has_value())
            {
                reporter.Check(true, "lopec 회귀 (건너뜀)", "Verify/lopec_results 없음 (측정 데이터는 개발 PC에만 있음)");   // 데이터 없는 PC
                return;
            }

            const CombatRegression::RegressionResult result{ CombatRegression::Run(*dataDirectory) };   // 다시 계산
            if (result.m_isSkipped)
            {
                reporter.Check(true, "lopec 회귀 (건너뜀)", result.m_skipReason);   // 무기고를 아직 안 받음 등
                return;
            }
            for (const std::string& note : result.m_notes) reporter.Note(note);   // 건너뛴 캐릭터 안내
            reporter.Check(result.m_failures.empty(), "lopec 회귀 · 아크 패시브", std::format("{}명 (서포터 {}명) · 6랭크 {}줄 최대 {:.3f}% · 덜 찬 랭크 {}줄 최대 {:.3f}% · 슬라이더 기준 보정 {}명 · 조합 기준 보정 {}명 · 비정상 제외 {}명 · 제외 {}줄 · 초과 {}줄",
                result.m_characterCount, result.m_supporterCount, result.m_fullRankRowCount, result.m_worstFullRankPercent, result.m_partialRankRowCount, result.m_worstPartialRankPercent,
                result.m_offsetCharacterCount, result.m_comboOffsetCharacterCount, result.m_abnormalCount, result.m_exceptionCount, result.m_failures.size()));   // 요약 한 줄
            for (const CombatRegression::RegressionFailure& failure : result.m_failures | std::views::take(MAX_REPORTED_FAILURES))   // 오차 큰 줄부터
            {
                reporter.Note(std::format("초과 {} {} ({}) : {:.3f}% (허용 {}%)", failure.m_character, failure.m_control, failure.m_change, failure.m_errorPercent, failure.m_limitPercent));
            }
        }
    }

    namespace  // 화면 인식 검사
    {
        // 화면 인식 기반 검사 (게임 없이: 확정 규칙 · 운영체제 기능 안내)
        void CheckVision(Reporter& reporter)
        {
            // 1) 확정 규칙: 같은 결과 2번 연속이어야 확정, 이미 낸 결과는 다시 안 냄
            Vision::ScanConfirmer confirmer;                                              // 기본 2프레임
            Vision::ScanResult first{ "character", "본캐", { { "item_level", 100 } } };         // 결과 A
            Vision::ScanResult second{ "character", "본캐", { { "item_level", 120 } } };        // 결과 B
            const bool isFirstHeld = !confirmer.Feed(first);                              // 1번째 A → 보류
            const bool isFirstConfirmed = confirmer.Feed(first).has_value();              // 2번째 A → 확정
            const bool isRepeatSkipped = !confirmer.Feed(first);                          // 3번째 A → 중복이라 안 냄
            const bool isChangeHeld = !confirmer.Feed(second);                            // B 1번째 → 보류
            const bool isChangeConfirmed = confirmer.Feed(second).has_value();            // B 2번째 → 확정
            reporter.Check(isFirstHeld && isFirstConfirmed && isRepeatSkipped && isChangeHeld && isChangeConfirmed,
                "화면 인식 · 2프레임 확정 규칙");

            // 2) 운영체제 기능 (안내만: 실행하는 PC 환경에 따라 다름)
            reporter.Note(std::format("화면 인식 · 창 캡처 지원: {}", Vision::ScreenCaptureService::IsSupported() ? "예" : "아니오"));
            std::string ocrNote;                                                          // OCR 안내
            std::thread ocrWorker{ [&ocrNote]                                             // WinRT 아파트를 따로 쓰는 일꾼
                {
                    const Vision::VisionApartment apartment;                              // 이 스레드의 WinRT 준비
                    const Vision::TextRecognizer recognizer;                              // OCR 엔진
                    ocrNote = recognizer.IsAvailable()
                        ? std::format("화면 인식 · OCR 엔진: 사용 가능 (언어 {})", std::string(recognizer.GetLanguageTag().begin(), recognizer.GetLanguageTag().end()))
                        : std::string{ "화면 인식 · OCR 엔진: 없음 (윈도우 설정 → 언어에서 한국어 OCR 설치 필요)" };   // 결과
                } };
            ocrWorker.join();                                                             // 끝날 때까지 기다림
            reporter.Note(ocrNote);                                                       // 안내 기록
        }
    }

    namespace  // 실제 게임 화면 샘플 검사 (Verify/screens, 개발 PC에만 있음)
    {
        constexpr std::wstring_view SAMPLE_FOLDER{ L"Verify/screens" };   // 샘플 폴더 (실행 파일 위쪽에서 찾음)
        constexpr int MAX_PARENT_SEARCH{ 6 };                             // 위로 올라가며 찾을 최대 단계

        // 실행 파일 위쪽 폴더에서 샘플 폴더 찾기
        [[nodiscard]] std::optional<std::filesystem::path> FindSampleFolder(const std::filesystem::path& start)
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

    }

    namespace  // 현재 캐릭터 인식 검사
    {
        constexpr double ITEM_LEVEL_EPSILON{ 0.001 };   // 아이템 레벨 비교 오차

        // 원정대 이름 맞추기 (자모 거리 · 애매함 · 별칭) + 아이템 레벨 읽기 (OCR 없이)
        void CheckCharacterMatching(Reporter& reporter)
        {
            constexpr std::size_t ONE_JAMO{ 1 };                                                // 자모 하나 차이
            const bool isJamo = Vision::CharacterDetector::FindJamoDistance(L"달밝이", L"달박이") == ONE_JAMO      // 겹받침 → 홑받침
                && Vision::CharacterDetector::FindJamoDistance(L"삶터", L"삵터") == ONE_JAMO                       // 받침 하나 다름
                && Vision::CharacterDetector::FindJamoDistance(L"할머니", L"할머니") == 0;                         // 같음
            reporter.Check(isJamo, "현재 캐릭터 · 자모 거리 (달밝이↔달박이 1 · 삶터↔삵터 1)");

            const Vision::CharacterDetector detector{ { L"달밝이", L"별밝이", L"삶터", L"할머니" } };   // 검사 원정대
            const auto fuzzy = detector.MatchName(L"달박이");                                    // 한 자모 오인식
            const auto exact = detector.MatchName(L"할머니");                                    // 정확히 같음
            const auto other = detector.MatchName(L"솔바람");                                      // 다른 사람
            const auto title = detector.MatchName(L"죽음의");                                    // 칭호
            const bool isMatched = fuzzy && fuzzy->first == L"달밝이" && fuzzy->second == ONE_JAMO
                && exact && exact->first == L"할머니" && exact->second == 0 && !other && !title;
            reporter.Check(isMatched, "현재 캐릭터 · 원정대 이름 맞추기 (OCR 한 자모 오인식 · 다른 사람 · 칭호 제외)");

            const Vision::CharacterDetector ambiguous{ { L"가나", L"가다" } };                   // 거리가 같은 두 이름
            reporter.Check(!ambiguous.MatchName(L"가라").has_value(), "현재 캐릭터 · 애매하면 고르지 않음 (가라 → 가나 · 가다)");

            const Vision::CharacterDetector aliased{ { L"달밝이" }, { Vision::CharacterAlias{ L"외숨 모", L"달밝이" } } };   // 별칭 (띄어쓰기 무시)
            const auto alias = aliased.MatchName(L"외숨모");                                     // 별칭 글자
            reporter.Check(alias && alias->first == L"달밝이" && alias->second == 0, "현재 캐릭터 · 직접 고른 캐릭터(별칭) 기억");

            const auto close = [](std::optional<double> value, double expected) { return value && std::abs(*value - expected) < ITEM_LEVEL_EPSILON; };
            constexpr double EXPECTED_LEVEL{ 1775.0 };                                           // 기대 레벨
            const bool isLevel = close(Vision::CharacterDetector::ParseItemLevel(L"1775.00"), EXPECTED_LEVEL)
                && close(Vision::CharacterDetector::ParseItemLevel(L"1,775.00"), EXPECTED_LEVEL)
                && close(Vision::CharacterDetector::ParseItemLevel(L"I775.0O"), EXPECTED_LEVEL)
                && !Vision::CharacterDetector::ParseItemLevel(L"Lv.70").has_value()
                && !Vision::CharacterDetector::ParseItemLevel(L"전투력").has_value();
            reporter.Check(isLevel, "현재 캐릭터 · 아이템 레벨 읽기 (1775.00 · 1,775.00 · I775.0O, Lv.70 제외)");
        }

        // 실제 화면 샘플: 이름표 · 캐릭터 정보 창 · 로딩 화면 (샘플이 없으면 건너뜀)
        void CheckCharacterSamples(Reporter& reporter, const std::filesystem::path& reportPath)
        {
            const auto folder = FindSampleFolder(reportPath.parent_path());               // 샘플 폴더
            if (!folder) { reporter.Note("현재 캐릭터 샘플 검사 건너뜀 (Verify/screens 없음)"); return; }   // 개발 PC가 아님

            std::vector<std::pair<std::string, bool>> outcomes;                           // (내용, 통과)
            std::thread worker{ [&]                                                       // OCR 일꾼 스레드
                {
                    const Vision::VisionApartment apartment;                              // WinRT · DPI 준비
                    const Vision::TextRecognizer recognizer;                              // OCR 엔진
                    const std::vector<std::wstring> roster{ L"달밝이", L"별밝이", L"삶터", L"캐릭터A", L"솔바람" };   // 원정대 (다른 사람 '솔바람'도 넣어 노란 이름 규칙 검사)
                    const auto memory = std::make_shared<Vision::NameplateMemory>(Vision::MemoryStorage::STORAGE_NONE);   // 파일을 건드리지 않는 모양 기억
                    const Vision::CharacterDetector detector{ roster, {}, memory };       // 인식기
                    const auto load = [&](std::wstring_view file) { return Vision::ImageFile::Load(*folder / file); };   // 이미지 읽기
                    const auto read = [&](std::wstring_view file) -> std::optional<Vision::CharacterReading>   // 샘플 하나 읽기
                        {
                            const auto frame = load(file);                                // 이미지
                            if (!frame) return std::nullopt;                              // 파일 없음
                            return detector.Detect(*frame, recognizer);                   // 인식
                        };
                    const auto describe = [](const std::optional<Vision::CharacterReading>& reading)   // 결과 글자
                        {
                            if (!reading) return std::string{ "파일을 못 읽음" };
                            return std::format("신호 {} · 곳 {} · 이름 '{}' · 레벨 {}", static_cast<int>(reading->m_signal), static_cast<int>(reading->m_source),
                                Core::TextEncoding::WideToUTF8(reading->m_name), reading->m_itemLevel ? std::format("{:.2f}", *reading->m_itemLevel) : std::string{ "-" });
                        };

                    // 내 이름표 찾기 (연한 노란 글자만, 칭호 · 길드 · 다른 사람 제외)
                    const auto plateFrame = load(L"character_nameplate.webp");           // 머리 위 이름표 화면
                    const auto blob = plateFrame ? Vision::NameplateMemory::FindOwnNameplate(*plateFrame) : std::nullopt;   // 내 이름표
                    constexpr int EXPECTED_LEFT{ 985 };                                   // 기대 위치 (샘플 기준 "캐릭터A" 글자)
                    constexpr int EXPECTED_RIGHT{ 1022 };
                    constexpr int POSITION_TOLERANCE{ 3 };                                // 허용 오차 (픽셀)
                    outcomes.emplace_back(blob ? std::format("내 이름표 위치 x {} ~ {} · y {} · {}×{}", blob->m_bounds.m_x, blob->m_bounds.GetRight() - 1, blob->m_bounds.m_y,
                        blob->m_bounds.m_width, blob->m_bounds.m_height) : std::string{ "내 이름표 위치: 못 찾음" },
                        blob && std::abs(blob->m_bounds.m_x - EXPECTED_LEFT) <= POSITION_TOLERANCE && std::abs(blob->m_bounds.GetRight() - 1 - EXPECTED_RIGHT) <= POSITION_TOLERANCE);

                    const auto plate = read(L"character_nameplate.webp");                // 처음: 이름표 OCR로 맞추고 모양 기억
                    outcomes.emplace_back("이름표 → 캐릭터A (이름표만 3배 OCR · 자모 비교) : " + describe(plate),
                        plate && plate->m_signal == Vision::CharacterSignal::SIGNAL_NAME && plate->m_name == L"캐릭터A");
                    const bool isLearned = blob && memory->Match(blob->m_shape) == std::optional<std::string>{ Core::TextEncoding::WideToUTF8(L"캐릭터A") };   // 모양 기억
                    outcomes.emplace_back("이름표 모양 기억 → 다음부터 모양으로 캐릭터A (글자로 한 번 더 확인)", isLearned);

                    const auto manual = std::make_shared<Vision::NameplateMemory>(Vision::MemoryStorage::STORAGE_NONE);   // [변경]으로 고를 때 흐름
                    if (blob) manual->SetPending(blob->m_shape);                          // 못 알아본 모양 대기
                    constexpr std::chrono::seconds PENDING_AGE{ 60 };                     // 대기 시간
                    const bool isPicked = manual->LearnPending(Core::TextEncoding::WideToUTF8(L"달밝이"), PENDING_AGE)
                        && manual->Match(blob->m_shape) == std::optional<std::string>{ Core::TextEncoding::WideToUTF8(L"달밝이") };   // 고른 캐릭터로 기억
                    outcomes.emplace_back("[변경]으로 고르면 그 이름표 모양을 기억", isPicked);
                    const Vision::CharacterDetector wrongMemory{ roster, {}, manual };    // 이 이름표 모양이 다른 캐릭터(달밝이)로 기억된 상태
                    const auto verified = plateFrame ? std::optional{ wrongMemory.Detect(*plateFrame, recognizer, false, true) } : std::nullopt;   // 로딩 직후 확인
                    outcomes.emplace_back("로딩 직후 다시 확인 → 모양이 다른 캐릭터로 기억돼 있어도 이름표 글자로 캐릭터A : " + describe(verified),
                        verified && verified->m_signal == Vision::CharacterSignal::SIGNAL_NAME && verified->m_name == L"캐릭터A");
                    // v1.12.9: 창고 화면 (실제 캡처) — 노란 아이템 아이콘을 이름표로 잡고 모양만 닮아 '캐릭터18'로 바뀌던 문제 · 창고 창 제목이 보이면 이름 인식 건너뜀
                    const auto storageFrame = load(L"character_storage_wrong.webp");     // 창고 화면
                    const auto storageBlob = storageFrame ? Vision::NameplateMemory::FindOwnNameplate(*storageFrame) : std::nullopt;   // 노란 아이템 아이콘 (이름표로 잡힘)
                    const auto storageMemory = std::make_shared<Vision::NameplateMemory>(Vision::MemoryStorage::STORAGE_NONE);   // 그 모양을 달밝이로 잘못 기억한 상태
                    if (storageBlob) storageMemory->Learn(Core::TextEncoding::WideToUTF8(L"달밝이"), storageBlob->m_shape);
                    const Vision::CharacterDetector storageDetector{ roster, {}, storageMemory };   // 인식기
                    const auto storageIcon = storageFrame ? std::optional{ storageDetector.Detect(*storageFrame, recognizer, false, false) } : std::nullopt;   // 이름표 덩어리만 (전체 OCR 없이)
                    outcomes.emplace_back("창고의 노란 아이콘 모양이 기억돼 있어도 글자가 없으면 바꾸지 않음 : " + describe(storageIcon),
                        storageBlob && storageIcon && storageIcon->m_signal != Vision::CharacterSignal::SIGNAL_NAME);
                    Vision::TextResult storageText;                                       // 창고 창 제목 + 원정대 이름이 같이 보이는 OCR 결과
                    for (const std::wstring_view line : { L"원정대 창고", L"개인창고", L"소지품", L"달밝이" })
                        storageText.m_lines.push_back(Vision::TextLine{ std::wstring{ line }, Vision::PixelRect{ 960, 400, 40, 13 }, { Vision::TextWord{ std::wstring{ line }, Vision::PixelRect{ 960, 400, 40, 13 } } } });
                    const auto storageParsed = detector.Parse(storageText, 1920, 1080);   // 해석
                    outcomes.emplace_back("창고 창 제목이 보이면 이름 인식 건너뜀", storageParsed.m_signal != Vision::CharacterSignal::SIGNAL_NAME);
                    // v1.12.8: 기억한 모양과 닮아도 그 자리 글자가 원정대 이름이 아니면 바꾸지 않음 (창고 창 노란 글자 → '캐릭터18'로 읽히던 문제)
                    const std::vector<std::wstring> otherRoster{ L"달밝이", L"별밝이", L"삶터", L"솔바람" };   // 캐릭터A가 없는 원정대
                    const Vision::CharacterDetector strangerPlate{ otherRoster, {}, manual }; // 이 모양을 달밝이로 기억한 상태
                    const auto stranger = plateFrame ? std::optional{ strangerPlate.Detect(*plateFrame, recognizer, false, false) } : std::nullopt;   // 평소 확인
                    outcomes.emplace_back("모양은 달밝이와 같아도 글자가 원정대 이름이 아니면 바꾸지 않음 : " + describe(stranger),
                        stranger && !(stranger->m_signal == Vision::CharacterSignal::SIGNAL_NAME && stranger->m_name == L"달밝이"));

                    const auto info = read(L"character_info.webp");                      // 캐릭터 정보 창 ("Lv." 줄 위 이름)
                    const bool isInfoRead = info && (info->m_signal == Vision::CharacterSignal::SIGNAL_NAME ? info->m_name == L"캐릭터A"
                        : (!info->m_unknownName.empty() && info->m_unknownName != L"길드"));       // 길드 이름("Lv.38" 위)을 이름으로 잡으면 안 됨
                    outcomes.emplace_back("정보 창 → 캐릭터A 또는 별칭 후보 : " + describe(info) + " · 못 맞춘 글자 '" + (info ? Core::TextEncoding::WideToUTF8(info->m_unknownName) : std::string{}) + "'", isInfoRead);
                    if (info && info->m_signal != Vision::CharacterSignal::SIGNAL_NAME && !info->m_unknownName.empty())   // 별칭으로 기억하면 다음엔 맞춤
                    {
                        const Vision::CharacterDetector aliased{ roster, { Vision::CharacterAlias{ info->m_unknownName, L"캐릭터A" } } };   // 별칭 인식기
                        const auto infoFrame = load(L"character_info.webp");             // 다시 읽기
                        const auto again = infoFrame ? std::optional{ aliased.Detect(*infoFrame, recognizer) } : std::nullopt;
                        outcomes.emplace_back("정보 창 별칭 기억 → 캐릭터A : " + describe(again), again && again->m_signal == Vision::CharacterSignal::SIGNAL_NAME && again->m_name == L"캐릭터A");
                    }

                    const auto loading = read(L"loading.webp");                          // 로딩 화면 (픽셀)
                    outcomes.emplace_back("로딩 화면 → 다시 확인 : " + describe(loading),
                        loading && loading->m_signal == Vision::CharacterSignal::SIGNAL_LOADING);
                    const bool isNotLoading = plateFrame && !Vision::CharacterDetector::IsLoadingScreen(*plateFrame);   // 게임 화면은 로딩 아님
                    outcomes.emplace_back("게임 화면은 로딩 화면이 아님", isNotLoading);

                    // v1.13.1: 캐릭터 선택 화면 (실제 캡처) — 슬롯의 이름을 정보 창으로 잡던 문제 · 접속 전이라 캐릭터를 정하지 않음
                    const auto selectFrame = load(L"character_select.webp");             // 캐릭터 선택 화면
                    const auto selectRead = read(L"character_select.webp");              // 기본 인자로 읽기
                    outcomes.emplace_back("선택 화면 → 접속 전 (기본 인자) : " + describe(selectRead),
                        selectRead && selectRead->m_signal == Vision::CharacterSignal::SIGNAL_LOBBY);
                    const auto selectFull = selectFrame ? std::optional{ detector.Detect(*selectFrame, recognizer, true, true) } : std::nullopt;   // 시작 · 로딩 직후 확인
                    outcomes.emplace_back("선택 화면 → 접속 전 + 화면 전체 확인함 : " + describe(selectFull),
                        selectFull && selectFull->m_signal == Vision::CharacterSignal::SIGNAL_LOBBY && selectFull->m_isFullScanned);
                    const auto selectText = selectFrame ? recognizer.Recognize(*selectFrame) : std::nullopt;   // 선택 화면 OCR
                    outcomes.emplace_back("선택 화면 글자에서 아래쪽 버튼 두 개 이상 찾음",
                        selectFrame && selectText && Vision::CharacterDetector::IsLobbyScreen(*selectText, selectFrame->GetHeight()));
                    const auto isLobbyOf = [&](const std::optional<Vision::FrameImage>& frame)   // 샘플 화면이 선택 화면으로 보이는지
                        {
                            const auto ocr = frame ? recognizer.Recognize(*frame) : std::nullopt;   // OCR
                            return ocr && Vision::CharacterDetector::IsLobbyScreen(*ocr, frame->GetHeight());
                        };
                    const auto infoFrameLobby = load(L"character_info.webp");            // 정보 창 화면
                    outcomes.emplace_back("정보 창 · 이름표 · 창고 화면은 선택 화면이 아님",
                        !isLobbyOf(infoFrameLobby) && !isLobbyOf(plateFrame) && !isLobbyOf(storageFrame));
                    // 선택 화면 회귀: 이름표 화면은 화면 전체까지 확인해도 이름 그대로
                    const auto plateBasic = plateFrame ? std::optional{ detector.Detect(*plateFrame, recognizer, false, true) } : std::nullopt;   // 이름표만 (화면 전체 없이)
                    outcomes.emplace_back("이름표 화면 (전체 확인 없이, 확인 요구) → 캐릭터A : " + describe(plateBasic),
                        plateBasic && plateBasic->m_signal == Vision::CharacterSignal::SIGNAL_NAME && plateBasic->m_name == L"캐릭터A");
                    const auto plateFull = plateFrame ? std::optional{ detector.Detect(*plateFrame, recognizer, true, true) } : std::nullopt;   // 화면 전체까지 확인
                    outcomes.emplace_back("이름표 화면 (전체 확인) → 캐릭터A + 화면 전체 확인함 : " + describe(plateFull),
                        plateFull && plateFull->m_signal == Vision::CharacterSignal::SIGNAL_NAME && plateFull->m_name == L"캐릭터A" && plateFull->m_isFullScanned);

                    // OCR 없는 가짜 글자로 선택 화면 판정 (1920x1080)
                    constexpr int FAKE_WIDTH{ 1920 };                                    // 가짜 화면 가로
                    constexpr int FAKE_HEIGHT{ 1080 };                                   // 가짜 화면 세로
                    constexpr int FAKE_LINE_X{ 900 };                                    // 가짜 줄 X
                    constexpr int FAKE_LINE_WIDTH{ 100 };                                // 가짜 줄 가로
                    constexpr int FAKE_LINE_HEIGHT{ 16 };                                // 가짜 줄 세로
                    constexpr int FAKE_BOTTOM_Y{ 1000 };                                 // 아래쪽 줄 Y
                    constexpr int FAKE_BOTTOM_Y2{ 1020 };                                // 아래쪽 둘째 줄 Y
                    constexpr int FAKE_MIDDLE_Y{ 500 };                                  // 가운데 줄 Y
                    const auto fakeLines = [&](std::initializer_list<std::pair<std::wstring_view, int>> lines)   // (글자, Y)로 가짜 OCR 결과 만들기
                        {
                            Vision::TextResult result;                                   // 결과
                            for (const auto& [line, y] : lines)
                            {
                                const Vision::PixelRect box{ FAKE_LINE_X, y, FAKE_LINE_WIDTH, FAKE_LINE_HEIGHT };   // 줄 위치
                                result.m_lines.push_back(Vision::TextLine{ std::wstring{ line }, box, { Vision::TextWord{ std::wstring{ line }, box } } });
                            }
                            return result;
                        };
                    const auto lobbyBottom = detector.Parse(fakeLines({ { L"게임시작", FAKE_BOTTOM_Y }, { L"서버 선택", FAKE_BOTTOM_Y2 } }), FAKE_WIDTH, FAKE_HEIGHT);
                    outcomes.emplace_back("아래쪽 '게임시작' · '서버 선택' → 선택 화면", lobbyBottom.m_signal == Vision::CharacterSignal::SIGNAL_LOBBY);
                    const auto lobbyMiddle = detector.Parse(fakeLines({ { L"게임시작", FAKE_MIDDLE_Y }, { L"서버 선택", FAKE_MIDDLE_Y } }), FAKE_WIDTH, FAKE_HEIGHT);
                    outcomes.emplace_back("같은 글자가 화면 가운데(ESC 메뉴 위치)면 선택 화면 아님", lobbyMiddle.m_signal != Vision::CharacterSignal::SIGNAL_LOBBY);
                    const auto lobbyOneLine = detector.Parse(fakeLines({ { L"외형 변경 캐릭터명변경", FAKE_BOTTOM_Y2 } }), FAKE_WIDTH, FAKE_HEIGHT);
                    outcomes.emplace_back("버튼 두 개가 한 줄로 읽혀도 선택 화면", lobbyOneLine.m_signal == Vision::CharacterSignal::SIGNAL_LOBBY);
                    const auto lobbySingle = detector.Parse(fakeLines({ { L"게임시작", FAKE_BOTTOM_Y } }), FAKE_WIDTH, FAKE_HEIGHT);
                    outcomes.emplace_back("버튼 글자 하나만 보이면 선택 화면 아님", lobbySingle.m_signal != Vision::CharacterSignal::SIGNAL_LOBBY);
                } };
            worker.join();                                                                // 끝날 때까지 기다림
            for (const auto& [text, isPassed] : outcomes) reporter.Check(isPassed, "현재 캐릭터 샘플", text);   // 기록
        }
    }

    namespace  // 인게임 오버레이 검사
    {
        constexpr Core::Color OVERLAY_TEST_CLEAR{ 0.0f, 0.0f, 0.0f, 0.0f };   // 투명 지우기 색

        // 숨은 오버레이 창 + 투명 렌더러를 만들어 한 프레임 그려 봄 (DirectComposition · 미리 곱한 알파 스왑체인)
        void CheckOverlay(Reporter& reporter)
        {
            try
            {
                Views::OverlayWindow window;                                                   // 숨은 투명 창
                Views::DX11Renderer renderer{ window.GetNativeHandle(), window.GetDPI(), Views::SurfaceMode::SURFACE_TRANSPARENT };   // 투명 렌더러
                const bool isBegun = renderer.BeginFrame();                                    // 그리기 시작
                constexpr int TEST_IMAGE_SIZE{ 4 };                                            // 검사 그림 크기
                constexpr std::uint8_t TEST_CHANNEL{ 200 };                                    // 검사 그림 색
                Core::ImageData image;                                                         // 검사 그림 (설정 탭 미리 보기 · 로고와 같은 경로)
                image.m_width = TEST_IMAGE_SIZE;
                image.m_height = TEST_IMAGE_SIZE;
                image.m_version = 1;
                image.m_pixels.assign(static_cast<std::size_t>(TEST_IMAGE_SIZE) * TEST_IMAGE_SIZE * 4, TEST_CHANNEL);   // 불투명한 회색
                if (isBegun)
                {
                    renderer.Clear(OVERLAY_TEST_CLEAR);                                        // 투명으로
                    renderer.DrawImage(image, Core::RectF{ 0.0f, 0.0f, 32.0f, 32.0f }, 1.0f);  // 그림 그리기 (비트맵 만들기)
                    renderer.DrawImage(image, Core::RectF{ 0.0f, 0.0f, 32.0f, 32.0f }, 0.5f);  // 같은 그림 다시 (캐시)
                    renderer.EndFrame();                                                       // 내보내기
                }
                reporter.Check(isBegun, "인게임 오버레이 · 투명 창 · 렌더러 만들기 · 그림 그리기");   // 결과
            }
            catch (const std::exception& error)
            {
                reporter.Check(false, "인게임 오버레이 · 투명 창 · 렌더러 만들기", error.what());   // 실패 이유
            }
        }

        // 글자 배치 LRU 캐시 검사: 적중 · 정렬 무관 키 · 1024칸 밀어내기 · 글자 위치 · 너비 0 우회
        void CheckTextLayoutCache(Reporter& reporter)
        {
            constexpr float CACHE_TEST_SIZE{ 16.0f };                                  // 검사 글자 크기
            constexpr float CACHE_TEST_WIDTH{ 200.0f };                                // 검사 최대 너비
            constexpr std::size_t CACHE_CAPACITY{ 1024 };                              // 캐시 최대 칸 수
            constexpr std::size_t CACHE_OVERFLOW_COUNT{ CACHE_CAPACITY + 1 };          // 넘치게 넣을 글자 수
            constexpr std::uint64_t ONE_STEP{ 1 };                                     // 한 번 늘어남
            try
            {
                Views::OverlayWindow window;                                           // 숨은 투명 창
                Views::DX11Renderer renderer{ window.GetNativeHandle(), window.GetDPI(), Views::SurfaceMode::SURFACE_TRANSPARENT };   // 투명 렌더러
                Core::TextStyle style{ CACHE_TEST_SIZE };                              // 기본 스타일 (왼쪽 정렬)
                const std::wstring_view sample{ L"테스트" };                           // 검사 글자

                // 같은 글자를 두 번 재면 같은 크기 + 적중만 늘어남
                const Core::SizeF first = renderer.MeasureString(sample, style, CACHE_TEST_WIDTH);    // 첫 측정 (miss)
                const Views::TextLayoutCacheStats afterFirst = renderer.GetTextLayoutCacheStats();    // 첫 측정 뒤
                const Core::SizeF second = renderer.MeasureString(sample, style, CACHE_TEST_WIDTH);   // 두 번째 (hit)
                const Views::TextLayoutCacheStats afterSecond = renderer.GetTextLayoutCacheStats();   // 두 번째 뒤
                const bool isHit = first.m_width == second.m_width && first.m_height == second.m_height
                    && afterSecond.m_hitCount == afterFirst.m_hitCount + ONE_STEP && afterSecond.m_missCount == afterFirst.m_missCount;
                reporter.Check(isHit, "글자 배치 캐시 · 같은 글자 두 번 측정 (크기 같음 · hit +1 · miss 그대로)",
                    std::format("hit {}→{} miss {}→{}", afterFirst.m_hitCount, afterSecond.m_hitCount, afterFirst.m_missCount, afterSecond.m_missCount));

                // 정렬만 다른 스타일은 측정용 키가 같아 같은 칸에 적중
                Core::TextStyle leading = style;                                       // 왼쪽
                leading.m_align = Core::TextAlign::LEADING;
                Core::TextStyle centered = style;                                      // 가운데
                centered.m_align = Core::TextAlign::CENTER;
                const Core::SizeF leadingSize = renderer.MeasureString(sample, leading, CACHE_TEST_WIDTH);    // 왼쪽 측정
                const Views::TextLayoutCacheStats beforeAlign = renderer.GetTextLayoutCacheStats();           // 가운데 측정 전
                const Core::SizeF centeredSize = renderer.MeasureString(sample, centered, CACHE_TEST_WIDTH);  // 가운데 측정
                const Views::TextLayoutCacheStats afterAlign = renderer.GetTextLayoutCacheStats();            // 가운데 측정 뒤
                const bool isAlignShared = leadingSize.m_width == centeredSize.m_width && leadingSize.m_height == centeredSize.m_height
                    && afterAlign.m_hitCount == beforeAlign.m_hitCount + ONE_STEP && afterAlign.m_missCount == beforeAlign.m_missCount;
                reporter.Check(isAlignShared, "글자 배치 캐시 · 정렬만 다른 스타일은 같은 칸 적중 (결과 같음)");

                // 서로 다른 글자 1025개 → 밀어내기 발생 · 칸 수는 1024 이하 · 첫 글자는 다시 miss
                std::wstring firstText;                                                // 가장 먼저 잰 글자
                for (std::size_t index = 0; index < CACHE_OVERFLOW_COUNT; ++index)
                {
                    const std::wstring text = std::format(L"캐시검사{}", index);       // 서로 다른 글자
                    if (index == 0) firstText = text;                                  // 첫 글자 기억
                    (void)renderer.MeasureString(text, style, CACHE_TEST_WIDTH);       // 측정 (칸 채움)
                }
                const Views::TextLayoutCacheStats afterFill = renderer.GetTextLayoutCacheStats();   // 채운 뒤
                (void)renderer.MeasureString(firstText, style, CACHE_TEST_WIDTH);      // 밀려난 첫 글자 다시 측정
                const Views::TextLayoutCacheStats afterRetry = renderer.GetTextLayoutCacheStats();  // 다시 잰 뒤
                const bool isEvicted = afterFill.m_evictCount >= 1 && afterFill.m_entryCount <= CACHE_CAPACITY
                    && afterRetry.m_missCount > afterFill.m_missCount && afterRetry.m_entryCount <= CACHE_CAPACITY;
                reporter.Check(isEvicted, "글자 배치 캐시 · 1025개 측정 시 LRU 밀어내기 (evict ≥ 1 · 칸 ≤ 1024 · 첫 글자 다시 miss)",
                    std::format("evict {} entry {} miss {}→{}", afterFill.m_evictCount, afterFill.m_entryCount, afterFill.m_missCount, afterRetry.m_missCount));

                // 글자 위치: 글자 수 + 1개 · 값이 줄어들지 않음
                const std::wstring_view caretText{ L"가나다라마" };                    // 위치 검사 글자
                const std::vector<float> carets = renderer.MeasureCaretPositions(caretText, style);   // 글자 위치들
                bool isMonotonic = !carets.empty();                                    // 단조 증가 여부
                for (std::size_t index = 1; index < carets.size(); ++index)
                    if (carets[index] < carets[index - 1]) isMonotonic = false;        // 줄어들면 실패
                if (carets.size() >= 2 && !(carets.back() > carets.front())) isMonotonic = false;     // 전체로는 늘어나야 함
                reporter.Check(carets.size() == caretText.size() + 1 && isMonotonic, "글자 배치 캐시 · 글자 위치 개수(글자 수+1) · 단조 증가",
                    std::format("개수 {}", carets.size()));

                // 너비 0 사각형은 예전 DrawText 경로 → 예외 없이 캐시 수치 그대로
                if (renderer.BeginFrame())
                {
                    renderer.Clear(OVERLAY_TEST_CLEAR);                                // 투명으로
                    const Views::TextLayoutCacheStats beforeDraw = renderer.GetTextLayoutCacheStats();   // 그리기 전
                    bool isNoThrow = true;                                             // 예외 없음
                    try { renderer.DrawString(sample, Core::RectF{ 0.0f, 0.0f, 0.0f, CACHE_TEST_SIZE }, Core::Color{ 1.0f, 1.0f, 1.0f, 1.0f }, style); }
                    catch (...) { isNoThrow = false; }                                 // 예외가 나면 실패
                    const Views::TextLayoutCacheStats afterDraw = renderer.GetTextLayoutCacheStats();    // 그린 뒤
                    renderer.EndFrame();                                               // 내보내기
                    reporter.Check(isNoThrow && afterDraw.m_hitCount == beforeDraw.m_hitCount && afterDraw.m_missCount == beforeDraw.m_missCount,
                        "글자 배치 캐시 · 너비 0 사각형 DrawString은 DrawText 경로 (예외 없음 · hit/miss 그대로)");
                }
                else reporter.Note("글자 배치 캐시 너비 0 검사 건너뜀 (그릴 대상 없음)");   // 그릴 수 없는 환경
            }
            catch (const std::exception& error)
            {
                reporter.Note(std::format("글자 배치 캐시 검사 건너뜀 (렌더러를 만들 수 없음: {})", error.what()));   // 헤드리스 불가
            }
        }

        // 저장 파일 보존 (순수 변환 함수로 읽고 → 쓰고 → 다시 읽어 파일 없이 검사)
        void CheckSaveFilePreservation(Reporter& reporter)
        {
            constexpr std::int64_t SAMPLE_LIFE_MERGED{ 13 };           // LifeDest 10 + 3 합계
            constexpr std::int64_t SAMPLE_DEST_TOP{ 100 };             // 옛 Dest 상위 수량 (합치지 않음)
            constexpr std::int64_t SAMPLE_DEST_BOTTOM{ 5 };            // 옛 Dest 하위 수량
            constexpr std::int64_t SAMPLE_SHARD{ 7 };                  // 옛 Shard 수량
            constexpr std::int64_t SAMPLE_HISTORY{ 123 };              // 기록 값
            constexpr int SAMPLE_BRACELET_VALUE{ 80 };                 // 팔찌 스탯 값
            constexpr int SAMPLE_ENHANCEMENT{ 20 };                    // 무기 일반 재련 목표
            constexpr int SAMPLE_ADVANCED{ 40 };                       // 무기 상급 재련 목표
            constexpr int SAMPLE_QUALITY{ 100 };                       // 무기 품질 목표
            constexpr int SAMPLE_PROWESS{ 120 };                       // 기량 목표
            constexpr std::int64_t SAMPLE_ALARM_PRICE{ 1'000'000 };    // 알림 목표가
            const auto number = [](const Services::JSONValue& value) { return static_cast<std::int64_t>(value.GetNumber()); };   // JSON 숫자 → 정수

            // T1 귀속재료 계산기 저장 파일
            try
            {
                const std::string input{ R"({"Characters":{"테스트":{"ClassName":"버서커","ItemLevel":1700,"Materials":{"Dest":{"TopQty":100,"BottomQty":5},"Shard":{"TopQty":7},"Yong":null,"LifeDest":{"TopQty":10,"BottomQty":3}}}},"History":{"2026-12-01":123}})" };   // 입력
                const Models::UserData data{ Services::JSONDataRepository::ReadUserData(Services::ParseJSONText(input)) };   // 읽기
                const Models::Character* character{ data.FindCharacter("테스트") };   // 캐릭터
                const bool isMerged{ character && character->GetMaterial("LifeDest").GetTopQty() == SAMPLE_LIFE_MERGED && character->GetMaterial("LifeDest").GetBottomQty() == 0.0
                    && character->GetMaterial("Dest").GetTopQty() == SAMPLE_DEST_TOP && character->GetMaterial("Dest").GetBottomQty() == SAMPLE_DEST_BOTTOM };   // 2부 재료만 합침
                const std::string firstText{ Services::JSONDataRepository::BuildJSONText(data) };   // 첫 저장
                const Services::JSONValue out{ Services::ParseJSONText(firstText) };   // 다시 파싱
                const Services::JSONValue& materials{ out.FindMember("Characters").FindMember("테스트").FindMember("Materials") };   // 재료 묶음
                const bool isWritten{ number(materials.FindMember("Dest").FindMember("TopQty")) == SAMPLE_DEST_TOP && number(materials.FindMember("Dest").FindMember("BottomQty")) == SAMPLE_DEST_BOTTOM
                    && number(materials.FindMember("Shard").FindMember("TopQty")) == SAMPLE_SHARD && number(materials.FindMember("LifeDest").FindMember("TopQty")) == SAMPLE_LIFE_MERGED
                    && number(materials.FindMember("LifeDest").FindMember("BottomQty")) == 0 && materials.FindMember("AccCore").GetType() == Services::JSONType::OBJECT_VALUE
                    && materials.FindMember("RelicCore").GetType() == Services::JSONType::OBJECT_VALUE && materials.FindMember("Yong").GetType() == Services::JSONType::NULL_VALUE };   // 저장 결과
                const bool isHistory{ number(out.FindMember("History").FindMember("2026-12-01")) == SAMPLE_HISTORY };   // 기록 보존
                const bool isStable{ Services::JSONDataRepository::BuildJSONText(Services::JSONDataRepository::ReadUserData(out)) == firstText };   // 두 번째 저장 = 첫 번째
                bool isRejected{};   // 배열 루트 거부
                try { (void)Services::JSONDataRepository::ReadUserData(Services::ParseJSONText("[]")); }   // 구조 오류
                catch (const std::runtime_error&) { isRejected = true; }   // 기대한 예외
                reporter.Check(isMerged && isWritten && isHistory && isStable && isRejected, "저장 파일 · 귀속재료 (2부 합침 · 옛 키 보존 · 기록 · 재저장 동일 · 배열 거부)",
                    std::format("합침 {} · 저장 {} · 기록 {} · 동일 {} · 거부 {}", isMerged, isWritten, isHistory, isStable, isRejected));   // 세부
            }
            catch (const std::exception& error) { reporter.Check(false, "저장 파일 · 귀속재료", error.what()); }   // 예외

            // T2 전투력 시뮬레이터 저장 파일
            try
            {
                const std::string input{ R"({"CharacterName":"테스트","Targets":[{"Part":"무기","Enhancement":20,"Advanced":40}],"WeaponQuality":100,"Extra":{"BraceletStats":[{"Type":"제압","Value":80}]},"Foo":{"Bar":1},"Phase2":{"CharacterName":"테스트","GemTargets":[10],"Prowess":120,"Slots":[],"Polish":[]}})" };   // 입력
                const Services::JSONValue root{ Services::ParseJSONText(input) };   // 루트
                const Services::CombatSimulatorSettings settings{ Services::CombatSimulatorStore::ReadSettings(root) };   // 읽기
                const auto& weapon{ settings.m_gearTargets[static_cast<std::size_t>(Models::GearPart::PART_WEAPON)] };   // 무기 목표
                const bool isRead{ settings.m_extraTarget && settings.m_extraTarget->m_braceletStats[0].m_type == "제압" && settings.m_extraTarget->m_braceletStats[0].m_value == SAMPLE_BRACELET_VALUE
                    && weapon && weapon->m_enhancement == SAMPLE_ENHANCEMENT && weapon->m_advancedEnhancement == SAMPLE_ADVANCED
                    && settings.m_weaponQualityTarget == SAMPLE_QUALITY && settings.m_phase.m_prowessTarget == SAMPLE_PROWESS };   // 읽은 값
                const Services::JSONValue out{ Services::ParseJSONText(Services::CombatSimulatorStore::BuildJSONText(settings, root)) };   // 쓰고 다시 파싱
                const Services::JSONValue& bracelet{ out.FindMember("Extra").FindMember("BraceletStats").GetItems().empty() ? out.FindMember("Extra") : out.FindMember("Extra").FindMember("BraceletStats").GetItems()[0] };   // 팔찌 첫 줄
                const Services::JSONValue& target{ out.FindMember("Targets").GetItems().empty() ? out : out.FindMember("Targets").GetItems()[0] };   // 목표 첫 줄
                const bool isWritten{ bracelet.FindMember("Type").GetString() == "제압" && number(bracelet.FindMember("Value")) == SAMPLE_BRACELET_VALUE
                    && number(out.FindMember("Foo").FindMember("Bar")) == 1 && !out.GetKeys().empty() && out.GetKeys().back() == "Foo"
                    && target.FindMember("Part").GetString() == "무기" && number(target.FindMember("Enhancement")) == SAMPLE_ENHANCEMENT && number(target.FindMember("Advanced")) == SAMPLE_ADVANCED
                    && number(out.FindMember("WeaponQuality")) == SAMPLE_QUALITY && number(out.FindMember("Phase2").FindMember("Prowess")) == SAMPLE_PROWESS };   // 쓴 값
                const Services::JSONValue noFoo{ Services::ParseJSONText(Services::CombatSimulatorStore::BuildJSONText(settings, Services::JSONValue{})) };   // 불러온 루트 없음
                const bool isNoRoot{ noFoo.FindMember("Foo").GetType() == Services::JSONType::NULL_VALUE };   // Foo 없음
                bool isRejected{};   // 배열 루트 거부
                try { (void)Services::CombatSimulatorStore::ReadSettings(Services::ParseJSONText("[]")); }   // 구조 오류
                catch (const std::runtime_error&) { isRejected = true; }   // 기대한 예외
                reporter.Check(isRead && isWritten && isNoRoot && isRejected, "저장 파일 · 전투력 시뮬레이터 (팔찌 옛 스탯 · 모르는 키 맨 뒤 · 1부 목표 · Phase2 · 배열 거부)",
                    std::format("읽기 {} · 쓰기 {} · 루트없음 {} · 거부 {}", isRead, isWritten, isNoRoot, isRejected));   // 세부
            }
            catch (const std::exception& error) { reporter.Check(false, "저장 파일 · 전투력 시뮬레이터", error.what()); }   // 예외

            // T2-2 전투력 시뮬레이터 슬롯 재련 목표 (Phase2.Refine)
            try
            {
                constexpr int CLAMPED_STAGE{ 25 };    // 99를 맞춘 단계
                constexpr int KEPT_STAGE{ 0 };        // 0단계도 목표로 보존
                const std::string oldInput{ R"({"CharacterName":"테스트","Targets":[{"Part":"무기","Enhancement":20,"Advanced":40}],"Phase2":{"CharacterName":"테스트","GemTargets":[10],"Prowess":120,"Slots":[],"Polish":[]}})" };   // Refine 없는 예전 파일
                const Services::CombatSimulatorSettings oldSettings{ Services::CombatSimulatorStore::ReadSettings(Services::ParseJSONText(oldInput)) };   // 예외 없이 읽기
                const bool isOld{ oldSettings.m_phase.m_refineTargets.empty() && oldSettings.m_phase.m_prowessTarget == SAMPLE_PROWESS };   // 빈 목록
                const std::string input{ R"({"CharacterName":"테스트","Targets":[{"Part":"무기","Enhancement":20,"Advanced":40}],"Phase2":{"CharacterName":"테스트","Prowess":120,"Refine":[{"Type":"무기","Stage":99},{"Type":"투구","Stage":"스물"},{"Type":"허리띠","Stage":0}]}})" };   // 범위 밖 · 문자 · 0단계
                const Services::JSONValue root{ Services::ParseJSONText(input) };   // 루트
                const Services::CombatSimulatorSettings settings{ Services::CombatSimulatorStore::ReadSettings(root) };   // 읽기
                const auto isExpected{ [](const std::vector<Services::CombatRefineTarget>& targets) { return targets.size() == 2
                    && targets[0].m_type == "무기" && targets[0].m_stage == CLAMPED_STAGE && targets[1].m_type == "허리띠" && targets[1].m_stage == KEPT_STAGE; } };   // 투구는 건너뜀
                const Services::JSONValue out{ Services::ParseJSONText(Services::CombatSimulatorStore::BuildJSONText(settings, root)) };   // 쓰기
                const Services::CombatSimulatorSettings again{ Services::CombatSimulatorStore::ReadSettings(out) };   // 다시 읽기
                const auto& weapon{ again.m_gearTargets[static_cast<std::size_t>(Models::GearPart::PART_WEAPON)] };   // 1부 무기 목표
                const bool isKept{ weapon && weapon->m_enhancement == SAMPLE_ENHANCEMENT && weapon->m_advancedEnhancement == SAMPLE_ADVANCED
                    && number(out.FindMember("Phase2").FindMember("Prowess")) == SAMPLE_PROWESS };   // 기존 키 보존
                reporter.Check(isOld && isExpected(settings.m_phase.m_refineTargets) && isExpected(again.m_phase.m_refineTargets) && isKept,
                    "저장 파일 · 전투력 시뮬레이터 재련 (예전 파일 빈 목록 · 99 → 25 · 문자 단계 건너뜀 · 다시 읽기 동일 · 1부 목표 · 기량 보존)",
                    std::format("예전 {} · 읽기 {} · 다시 {} · 보존 {}", isOld, isExpected(settings.m_phase.m_refineTargets), isExpected(again.m_phase.m_refineTargets), isKept));   // 세부
            }
            catch (const std::exception& error) { reporter.Check(false, "저장 파일 · 전투력 시뮬레이터 재련", error.what()); }   // 예외

            // T3 보석 검색기 저장 파일
            try
            {
                const std::string input{ R"({"Alarms":[{"TypeName":"겁화","Level":10,"TargetPrice":1000000,"IsTriggered":false}],"LastPrices":{"겁화_10":1500000,"작열_9":400000,"광휘_10":2500000},"History":{"겁화_10":{"2020-01-01":1400000},"작열_9":{"2026-12-01":390000},"광휘_10":{"2020-01-01":1,"2026-12-20":2400000}},"Settings":{"WatchIntervalSeconds":10,"FullIntervalMinutes":1,"IsAutoRefreshEnabled":true}})" };   // 입력
                Models::GemData data{ Services::JSONGemDataRepository::ReadGemData(Services::ParseJSONText(input)) };   // 읽기
                data.Normalize();                                  // 보정
                const bool isPruned{ data.Prune("2026-01-01") };   // 오래된 기록 정리
                const Services::JSONValue out{ Services::ParseJSONText(Services::JSONGemDataRepository::BuildJSONText(data)) };   // 쓰고 다시 파싱
                const Services::JSONValue& alarm{ out.FindMember("Alarms").GetItems().empty() ? out : out.FindMember("Alarms").GetItems()[0] };   // 알림 첫 줄
                const Services::JSONValue& history{ out.FindMember("History") };   // 기록
                const bool isAlarm{ alarm.FindMember("TypeName").GetString() == "겁화" && number(alarm.FindMember("Level")) == 10 && number(alarm.FindMember("TargetPrice")) == SAMPLE_ALARM_PRICE };   // 알림 보존
                const bool isPrices{ out.FindMember("LastPrices").FindMember("겁화_10").GetType() == Services::JSONType::NUMBER_VALUE && out.FindMember("LastPrices").FindMember("작열_9").GetType() == Services::JSONType::NUMBER_VALUE };   // 마지막 가격
                const Services::JSONValue& topHistory{ history.FindMember("광휘_10") };   // 광휘 기록
                const bool isHistory{ history.FindMember("겁화_10").FindMember("2020-01-01").GetType() == Services::JSONType::NUMBER_VALUE
                    && topHistory.FindMember("2026-12-20").GetType() == Services::JSONType::NUMBER_VALUE && topHistory.FindMember("2020-01-01").GetType() == Services::JSONType::NULL_VALUE };   // 기록 정리
                reporter.Check(isAlarm && isPrices && isHistory && isPruned, "저장 파일 · 보석 검색기 (알림 · 마지막 가격 · 기록 정리)",
                    std::format("알림 {} · 가격 {} · 기록 {} · 정리 {}", isAlarm, isPrices, isHistory, isPruned));   // 세부
            }
            catch (const std::exception& error) { reporter.Check(false, "저장 파일 · 보석 검색기", error.what()); }   // 예외
        }

        // 마력 주입 계산기 (표 · 위상 · 옵션 확률 · 분위수 · 비용 · 헤드리스 탭)
        void CheckInfusionCalculator(Reporter& reporter)
        {
            namespace Calc = Services::InfusionCalculator;        // 계산 함수 묶음
            namespace Table = Models::InfusionData;               // 표
            namespace Data = Models::CombatPhaseData;             // 옵션 종류 · 등급
            constexpr double RELATIVE_TOLERANCE{ 1e-6 };          // 상대 허용 오차
            constexpr double TWO_DECIMAL_TOLERANCE{ 0.01 };       // 소수 둘째 자리까지 받은 값의 허용 오차
            constexpr double FOUR_DECIMAL_TOLERANCE{ 5e-4 };      // 소수 넷째 자리까지 받은 값의 허용 오차
            constexpr double SIX_DECIMAL_TOLERANCE{ 5e-6 };       // 소수 여섯째 자리까지 받은 값의 허용 오차
            constexpr double COST_TOLERANCE{ 0.1 };               // 비용 허용 오차 (소수 첫째 자리)
            constexpr double EXACT_TOLERANCE{ 1e-9 };             // 정확히 같아야 하는 값의 허용 오차
            constexpr int ALL_PHASE_STEPS{ 10 };                  // 1 → 11 구간 수
            constexpr int FIRST_STEP_CEILING{ 56 };               // 1 → 2 천장
            constexpr int LAST_STEP_CEILING{ 190 };               // 10 → 11 천장
            constexpr int NEAR_CAP_EXP{ 9900 };                   // 구간 필요 경험치를 넘는 현재 경험치
            constexpr int TOTAL_REQUIRED_EXP{ 145'000 };          // 필요 경험치 합
            constexpr std::int64_t MEDIAN_ATTEMPTS{ 620'629 };    // 최상급 3줄 50% 지점
            constexpr std::int64_t UNLUCKY_ATTEMPTS{ 2'061'684 }; // 최상급 3줄 90% 지점
            constexpr int SCALE{ Table::PROBABILITY_SCALE };      // 확률표 합
            const auto isClose = [](double actual, double expected, double tolerance) { return std::abs(actual - expected) <= tolerance; };   // 절대 오차 비교
            const auto isRelative = [](double actual, double expected, double tolerance) { return std::abs(actual - expected) <= std::abs(expected) * tolerance; };   // 상대 오차 비교
            const auto makeGoal = [](std::size_t kindCount, Data::EnchantGrade grade, int lines)   // 앞에서 kindCount종을 고른 목표
                {
                    Calc::OptionGoal goal;                                            // 목표
                    for (std::size_t index{}; index < kindCount && index < goal.m_kinds.size(); ++index) goal.m_kinds[index] = true;   // 앞 종류부터 켜기
                    goal.m_minGrade = grade;                                          // 최소 등급
                    goal.m_lineCount = lines;                                         // 줄 수
                    return goal;                                                      // 목표
                };

            // 위상
            const Calc::PhasePlan all{ Calc::CalculatePhase(1, 0, 11) };   // 1 → 11
            const double distributionSum{ std::accumulate(all.m_distribution.begin(), all.m_distribution.end(), 0.0) };   // 분포 합
            const bool isPhase{ isRelative(all.m_mean, 516.0574, RELATIVE_TOLERANCE * 10) && all.m_ceiling == 1121 && all.m_steps.size() == ALL_PHASE_STEPS
                && isRelative(distributionSum, 1.0, RELATIVE_TOLERANCE) && isClose(all.m_steps.front().m_mean, 29.04, TWO_DECIMAL_TOLERANCE) && all.m_steps.front().m_ceiling == FIRST_STEP_CEILING
                && isClose(all.m_steps.back().m_mean, 85.19, TWO_DECIMAL_TOLERANCE) && all.m_steps.back().m_ceiling == LAST_STEP_CEILING };   // 전체 위상
            reporter.Check(isPhase, "마력 주입 · 위상 1→11 (평균 516.06 · 천장 1121 · 구간 10 · 분포 합 1)", std::format("평균 {:.4f} · 천장 {} · 구간 {} · 합 {:.9f}", all.m_mean, all.m_ceiling, all.m_steps.size(), distributionSum));   // 세부
            const Calc::PhasePlan capped{ Calc::CalculatePhase(1, NEAR_CAP_EXP, 2) };   // 경험치가 넘치는 구간
            const Calc::PhasePlan none{ Calc::CalculatePhase(Data::MAX_PHASE, 0, Data::MAX_PHASE) };   // 이미 최고 위상
            reporter.Check(capped.m_ceiling == 1 && isClose(capped.m_mean, 1.0, EXACT_TOLERANCE) && none.m_steps.empty() && isClose(none.m_mean, 0.0, EXACT_TOLERANCE),
                "마력 주입 · 위상 경계 (경험치 9900 → 천장 1 · 평균 1 / 11 → 11 구간 없음 · 평균 0)", std::format("천장 {} · 평균 {} · 구간 {} · {}", capped.m_ceiling, capped.m_mean, none.m_steps.size(), none.m_mean));   // 세부

            // 옵션 확률 (스킬 위력 최상급 3줄)
            const Calc::OptionGoal hardGoal{ makeGoal(1, Data::EnchantGrade::GRADE_HIGHEST, 3) };   // 스킬 위력 최상급 3줄
            const Calc::OptionChance hard{ Calc::CalculateOptionChance(hardGoal, Table::MAX_TRANSMUTE_COUNT) };   // 변성 3
            const Calc::OptionChance hardNoTransmute{ Calc::CalculateOptionChance(hardGoal, 0) };               // 변성 0
            const bool isHard{ isRelative(1.0 / hard.m_successChance, 895'378.056, RELATIVE_TOLERANCE) && isRelative(hard.m_transmutesPerInfusion, 0.0024138, 1e-3)
                && isRelative(hardNoTransmute.m_successChance, 1.5160921875e-8, RELATIVE_TOLERANCE) };   // 어려운 목표
            reporter.Check(isHard, "마력 주입 · 스킬 위력 최상급 3줄 (변성 3: 1/P 895,378 · 주입당 변성 0.0024138 / 변성 0: P 1.516e-8)",
                std::format("1/P {:.3f} · 변성 {:.7f} · P0 {:.10e}", 1.0 / hard.m_successChance, hard.m_transmutesPerInfusion, hardNoTransmute.m_successChance));   // 세부
            const auto median{ Calc::GetGeometricQuantile(hard.m_successChance, Calc::MEDIAN_PROBABILITY) };     // 50%
            const auto unlucky{ Calc::GetGeometricQuantile(hard.m_successChance, Calc::UNLUCKY_PROBABILITY) };   // 90%
            reporter.Check(median == MEDIAN_ATTEMPTS && unlucky == UNLUCKY_ATTEMPTS, "마력 주입 · 기하분포 분위수 (50% 620,629 · 90% 2,061,684)",
                std::format("{} · {}", median.value_or(-1), unlucky.value_or(-1)));   // 세부

            // 쉬운 경우
            const Calc::OptionChance highOne{ Calc::CalculateOptionChance(makeGoal(1, Data::EnchantGrade::GRADE_HIGH, 1), 0) };            // 위력 상급 1줄 변성 0
            const Calc::OptionChance highOneTransmute{ Calc::CalculateOptionChance(makeGoal(1, Data::EnchantGrade::GRADE_HIGH, 1), 3) };   // 변성 3
            const Calc::OptionChance highestOne{ Calc::CalculateOptionChance(makeGoal(1, Data::EnchantGrade::GRADE_HIGHEST, 1), 0) };     // 위력 최상급 1줄
            const Calc::OptionChance twoKinds{ Calc::CalculateOptionChance(makeGoal(2, Data::EnchantGrade::GRADE_HIGH, 2), 0) };          // 위력 + 피해 상급 2줄 변성 0
            const Calc::OptionChance twoKindsTransmute{ Calc::CalculateOptionChance(makeGoal(2, Data::EnchantGrade::GRADE_HIGH, 2), 3) };   // 변성 3
            const Calc::OptionChance everything{ Calc::CalculateOptionChance(makeGoal(Table::OPTION_KIND_COUNT, Data::EnchantGrade::GRADE_LOWEST, 3), 3) };   // 7종 최하급 3줄
            const auto everythingQuantile{ Calc::GetGeometricQuantile(everything.m_successChance, Calc::MEDIAN_PROBABILITY) };   // 분위수
            const bool isEasy{ isRelative(highOne.m_successChance, 0.021444853248, RELATIVE_TOLERANCE) && isRelative(highOneTransmute.m_successChance, 0.12141517205, RELATIVE_TOLERANCE)
                && isRelative(highOneTransmute.m_transmutesPerInfusion, 2.3650757, RELATIVE_TOLERANCE) && isRelative(highestOne.m_successChance, 0.00740663828592, RELATIVE_TOLERANCE)
                && isRelative(twoKinds.m_successChance, 0.001003220992, RELATIVE_TOLERANCE) && isRelative(twoKindsTransmute.m_successChance, 0.0183147889, RELATIVE_TOLERANCE)
                && isRelative(twoKindsTransmute.m_transmutesPerInfusion, 0.8826965, RELATIVE_TOLERANCE)
                && isClose(everything.m_successChance, 1.0, EXACT_TOLERANCE) && isClose(everything.m_transmutesPerInfusion, 0.0, EXACT_TOLERANCE) && everythingQuantile == 1 };   // 쉬운 경우들
            reporter.Check(isEasy, "마력 주입 · 옵션 확률 쉬운 경우 (1줄 · 2종 2줄 · 7종 전부 → P 1 · 분위수 1)",
                std::format("{:.12f} · {:.11f} · {:.7f} · {:.14f} · {:.12f} · {:.10f} · {:.7f} · {}", highOne.m_successChance, highOneTransmute.m_successChance, highOneTransmute.m_transmutesPerInfusion,
                    highestOne.m_successChance, twoKinds.m_successChance, twoKindsTransmute.m_successChance, twoKindsTransmute.m_transmutesPerInfusion, everythingQuantile.value_or(-1)));   // 실제 값

            // 위상 + 옵션 함께
            const Calc::PhasePlan twoPhase{ Calc::CalculatePhase(1, 0, 2) };   // 1 → 2
            const double bothMean{ Calc::CalculateBothMean(twoPhase, 0.021444853248) };           // 둘 다 평균
            const double firstChance{ Calc::CalculatePhaseFirstChance(twoPhase, 0.021444853248) };   // 위상 먼저 확률
            reporter.Check(isClose(bothMean, 56.1189, FOUR_DECIMAL_TOLERANCE) && isClose(firstChance, 0.593440, SIX_DECIMAL_TOLERANCE), "마력 주입 · 위상과 옵션 함께 (평균 56.1189 · 위상 먼저 0.593440)",
                std::format("{:.4f} · {:.6f}", bothMean, firstChance));   // 세부
            Calc::InfusionRequest noKindRequest;                                  // 종류를 안 고른 입력
            noKindRequest.m_kinds.fill(false);                                    // 전부 끔
            const Calc::InfusionPlan noKindPlan{ Calc::Calculate(noKindRequest) };   // 계산
            reporter.Check(!noKindPlan.m_hasOptionGoal && isClose(noKindPlan.m_bothMean, noKindPlan.m_phase.m_mean, EXACT_TOLERANCE), "마력 주입 · 종류 없음 (옵션 목표 없음 · 평균 = 위상 평균)",
                std::format("{} · {:.4f} · {:.4f}", noKindPlan.m_hasOptionGoal, noKindPlan.m_bothMean, noKindPlan.m_phase.m_mean));   // 세부

            // 비용 (장신구 6부위 · 스킬 위력 최상급 3줄 · 변성 사용 · 시세 없음)
            Calc::InfusionRequest costRequest;                                    // 기본 = 장신구 6부위 · 스킬 위력만
            costRequest.m_minGrade = Data::EnchantGrade::GRADE_HIGHEST;           // 최상급
            costRequest.m_lineCount = Table::LINE_COUNT;                          // 3줄
            costRequest.m_useTransmute = true;                                    // 변성 사용
            const Calc::InfusionPlan costPlan{ Calc::Calculate(costRequest) };    // 계산
            const Calc::InfusionCost cost{ Calc::CalculateCost(costRequest, costPlan, std::nullopt) };   // 시세 없음
            reporter.Check(isClose(cost.m_controllers, 12'967.6, COST_TOLERANCE) && isClose(cost.m_packageMonths, 432.3, COST_TOLERANCE) && !cost.m_totalGold.has_value(),
                "마력 주입 · 비용 (장신구 6부위 최상급 3줄: 제어기 12,967.6 · 패키지 432.3개월 · 시세 없으면 총 골드 없음)",
                std::format("제어기 {:.1f} · 개월 {:.1f} · 총 골드 {}", cost.m_controllers, cost.m_packageMonths, cost.m_totalGold.has_value()));   // 세부

            // 표
            int kindSum{};                                                        // 종류 확률 합
            for (const Data::EnchantKind kind : Table::GetOptionKinds()) kindSum += Table::GetKindChance(kind);   // 합산
            int gradeSum{};                                                       // 등급 확률 합
            for (std::size_t grade{}; grade < Data::ENCHANT_GRADE_COUNT; ++grade) gradeSum += Table::GetGradeChance(static_cast<Data::EnchantGrade>(grade));   // 합산
            int expSum{};                                                         // 필요 경험치 합
            for (int phase{ Data::MIN_PHASE }; phase < Data::MAX_PHASE; ++phase) if (const auto step{ Table::GetPhaseStep(phase) }) expSum += step->m_requiredExp;   // 합산
            reporter.Check(kindSum == SCALE && gradeSum == SCALE && expSum == TOTAL_REQUIRED_EXP && !Table::GetPhaseStep(Data::MAX_PHASE).has_value()
                && Table::ACCESSORY_CORE_KEY == Core::APPConstants::MAT_KEYS[6] && Table::RELIC_CORE_KEY == Core::APPConstants::MAT_KEYS[7],
                "마력 주입 · 표 (종류 · 등급 확률 합 10,000 · 필요 경험치 합 145,000 · 11위상 구간 없음 · 마력핵 키 = MAT_KEYS)",
                std::format("종류 {} · 등급 {} · 경험치 {}", kindSum, gradeSum, expSum));   // 세부
        }

        // 보스 체력바 읽기 (v1.10.0): 글자 해석 · 단위 글자 · 실제 화면 샘플
        void CheckBossHealth(Reporter& reporter, const std::filesystem::path& reportPath)
        {
            constexpr std::int64_t SAMPLE_HEALTH{ 83'119'120'458 };                    // 샘플 체력 (루멘칼리고)
            constexpr int SAMPLE_LINES{ 100 };                                         // 샘플 줄 수
            const auto parse = [](std::initializer_list<std::wstring_view> lines)      // 줄들 → 해석
                {
                    Vision::TextResult text;                                           // 가짜 OCR 결과
                    for (std::wstring_view line : lines) text.m_lines.push_back(Vision::TextLine{ std::wstring{ line }, {}, {} });
                    return Vision::BossHealthDetector::Parse(text);
                };
            const auto spaced = parse({ L"83.1 19.1 20.458/83.119.120.458", L"X 100" });   // 쉼표를 마침표 · 띄어쓰기로 읽음
            const auto bracket = parse({ L"41.559.560.229/83,119,120,458 )(100" });     // X를 ")("로 읽음, 한 줄
            const auto broken = parse({ L"83.119.120.458i83111의12다458" });            // '/'를 못 읽음 → 버림
            const auto reversed = parse({ L"90,000/80,000" });                          // 현재 > 최대 → 버림
            const bool isParsed = spaced && spaced->m_current == SAMPLE_HEALTH && spaced->m_maximum == SAMPLE_HEALTH && spaced->m_lines == SAMPLE_LINES
                && bracket && bracket->m_current == 41'559'560'229 && bracket->m_lines == SAMPLE_LINES && !broken && !reversed;
            reporter.Check(isParsed, "보스 체력 · 글자 해석 (쉼표 오인식 · X 오인식 · '/' 없음 · 현재 > 최대 제외)");
            // 쉼표를 "1"로 읽어 최대 체력이 10배 (v1.12.2 드렉탈라스 1456억 / 14.71조)
            const auto commaMax = parse({ L"145,626,123,456/1471123,456,789", L"X 99" });            // 최대 체력 쉼표 하나가 1
            const auto commaBoth = parse({ L"1451626,123,456/1471123,456,789", L"X 99" });           // 현재 · 최대 둘 다
            const auto realLong = parse({ L"141,123,456/1,471,123,456", L"X 99" });                  // 진짜 숫자는 그대로
            const bool isCommaFixed = Vision::BossHealthDetector::RepairCommaDigits(L"1471123,456,789") == 147'123'456'789
                && !Vision::BossHealthDetector::RepairCommaDigits(L"145,626,123,456").has_value()
                && !Vision::BossHealthDetector::RepairCommaDigits(L"99.156250680").has_value()
                && commaMax && commaMax->m_current == 145'626'123'456 && commaMax->m_maximum == 147'123'456'789
                && commaBoth && commaBoth->m_current == 145'626'123'456 && commaBoth->m_maximum == 147'123'456'789
                && realLong && realLong->m_current == 141'123'456 && realLong->m_maximum == 1'471'123'456;
            reporter.Check(isCommaFixed, "보스 체력 · 쉼표를 1로 읽은 자릿수 고치기 (14.71조 → 1471.23억)",
                commaMax ? std::format("{} / {}", commaMax->m_current, commaMax->m_maximum) : std::string{ "못 읽음" });
            const auto romanNine = parse({ L"5,395,520,000/5,440,680,000", L"Ⅸ297" });   // X를 로마 숫자 9로 읽음
            reporter.Check(romanNine && romanNine->m_lines == 297 && romanNine->m_current == 5'395'520'000 && romanNine->m_maximum == 5'440'680'000, "보스 체력 · 줄 수 앞 표시를 Ⅸ로 읽음 (297줄)",
                romanNine ? std::format("{} / {} · {}줄", romanNine->m_current, romanNine->m_maximum, romanNine->m_lines.value_or(0)) : std::string{ "못 읽음" });   // 세부

            const bool isFormatted = Views::BossPanel::FormatKoreanNumber(SAMPLE_HEALTH) == L"831억 1912만 458"
                && Views::BossPanel::FormatKoreanNumber(1'234'056'789'012) == L"1조 2340억 5678만 9012"
                && Views::BossPanel::FormatKoreanNumber(100'000'050'003) == L"1000억 5만 3"
                && Views::BossPanel::FormatKoreanNumber(50'000) == L"5만";
            reporter.Check(isFormatted, "보스 체력 · 1의 자리까지 (831억 1912만 458 · 1조 2340억 5678만 9012)");
            const bool isShort = Views::BossPanel::FormatShortHealth(98'746'250'721) == L"987.46억"
                && Views::BossPanel::FormatShortHealth(100'000'000'000) == L"1000억"
                && Views::BossPanel::FormatShortHealth(99'999'999'999) == L"999.99억"
                && Views::BossPanel::FormatShortHealth(1'234'056'789'012) == L"1.23조"
                && Views::BossPanel::FormatShortHealth(50'000) == L"5만"
                && Views::BossPanel::FormatShortHealth(1'200) == L"1200";
            reporter.Check(isShort, "보스 체력 · 체력바 위 짧은 글자 (987.46억 · 1000억 · 999.99억 · 1.23조 · 5만)");

            const auto folder = FindSampleFolder(reportPath.parent_path());           // 샘플 폴더
            if (!folder) { reporter.Note("보스 체력 샘플 검사 건너뜀 (Verify/screens 없음)"); return; }
            const std::filesystem::path serkaFile{ folder->parent_path() / "vision" / "2026-12-24" / "buff_raw_serka_1.webp" };   // 세르카 줄 수 297 캡처
            if (std::error_code serkaError; std::filesystem::exists(serkaFile, serkaError))
            {
                std::optional<Vision::BossHealthReading> serkaReading;                 // 읽은 값
                std::thread serkaWorker{ [&]                                           // OCR 일꾼 스레드
                    {
                        const Vision::VisionApartment apartment;                       // WinRT 준비
                        const Vision::TextRecognizer recognizer;                       // OCR
                        if (const auto frame = Vision::ImageFile::Load(serkaFile)) serkaReading = Vision::BossHealthDetector::Detect(*frame, recognizer);   // 읽기
                    } };
                serkaWorker.join();                                                    // 기다림
                reporter.Check(serkaReading && serkaReading->m_lines == 297, "보스 체력 샘플 (세르카 297줄, Ⅸ 오인식)",
                    serkaReading ? std::format("{} / {} · {}줄", serkaReading->m_current, serkaReading->m_maximum, serkaReading->m_lines.value_or(0)) : std::string{ "못 읽음" });   // 세부
            }
            struct BossSample
            {
                std::wstring_view m_file;      // 파일
                std::int64_t m_current;        // 기대 현재 체력
                int m_lines;                   // 기대 줄 수
                std::string_view m_name;       // 검사 이름
            };
            constexpr std::array BOSS_SAMPLES{
                BossSample{ L"boss_hp.webp", SAMPLE_HEALTH, SAMPLE_LINES, "가득 · 주황 막대" },
                BossSample{ L"boss_hp_half.webp", 37'019'552'389, 45, "절반 · 노란 막대" },
                BossSample{ L"boss_hp_low.webp", 4'816'559'070, 6, "조금 · 파란 막대" } };   // 체력 · 막대 색이 다른 세 장
            std::vector<std::optional<Vision::BossHealthReading>> readings(BOSS_SAMPLES.size());   // 읽은 값
            std::thread worker{ [&]                                                    // OCR 일꾼 스레드
                {
                    const Vision::VisionApartment apartment;                           // WinRT 준비
                    const Vision::TextRecognizer recognizer;                           // OCR
                    for (std::size_t index = 0; index < BOSS_SAMPLES.size(); ++index)  // 샘플마다
                        if (const auto frame = Vision::ImageFile::Load(*folder / BOSS_SAMPLES[index].m_file)) readings[index] = Vision::BossHealthDetector::Detect(*frame, recognizer);
                } };
            worker.join();                                                             // 기다림
            for (std::size_t index = 0; index < BOSS_SAMPLES.size(); ++index)          // 한 장씩: 현재 체력 · 줄 수 (최대 체력은 아래 투표에서)
            {
                const BossSample& sample = BOSS_SAMPLES[index];                        // 기대
                const auto& reading = readings[index];                                 // 읽은 값
                reporter.Check(reading && reading->m_current == sample.m_current && reading->m_lines == sample.m_lines,
                    std::format("보스 체력 샘플 ({})", sample.m_name),
                    reading ? std::format("{} / {} · {}줄", reading->m_current, reading->m_maximum, reading->m_lines.value_or(0)) : std::string{ "못 읽음" });
            }
            Vision::BossHealthTracker tracker;                                         // 여러 장 투표
            std::optional<Vision::BossHealthReading> voted;                            // 마지막 결과
            for (const std::size_t index : { std::size_t{ 2 }, std::size_t{ 0 }, std::size_t{ 1 }, std::size_t{ 1 } })   // 조금 → 가득 → 절반(최대 오인식) 두 번 (v1.12.2~ 크게 튄 값은 두 번 읽어야 받음)
                if (readings[index]) voted = tracker.Feed(*readings[index]);
            reporter.Check(voted && voted->m_maximum == SAMPLE_HEALTH && voted->m_current == BOSS_SAMPLES[1].m_current,
                "보스 체력 · 최대 체력 투표 (한 장 오인식을 고침)",
                voted ? std::format("{} / {}", voted->m_current, voted->m_maximum) : std::string{ "결과 없음" });
            if (voted)                                                                 // 숫자 한 자리를 놓친 값 · 최대보다 큰 값은 지난 값으로 (표시가 튀거나 사라지지 않게)
            {
                constexpr std::int64_t DIGIT_DROP{ 10 };                               // 한 자리 놓침 = 10분의 1
                Vision::BossHealthReading dropped = *voted;                            // 한 자리 놓친 값
                dropped.m_current = voted->m_current / DIGIT_DROP;
                Vision::BossHealthReading over = *voted;                               // 최대보다 큰 값
                over.m_current = voted->m_maximum + 1;
                const auto afterDrop = tracker.Feed(dropped);                          // 한 번 → 지난 값
                const auto afterOver = tracker.Feed(over);                             // 최대 초과 → 지난 값
                reporter.Check(afterDrop && afterDrop->m_current == voted->m_current && afterOver && afterOver->m_current == voted->m_current,
                    "보스 체력 · 튄 값 거르기 (한 자리 놓침 · 최대 초과 → 지난 값 유지)",
                    std::format("{} / {}", afterDrop ? afterDrop->m_current : -1, afterOver ? afterOver->m_current : -1));
            }
            const auto describeColor = [](const std::optional<Vision::BossHealthReading>& reading)   // 막대 색 글자
                { return reading && reading->m_barColor ? std::format("{},{},{}", (*reading->m_barColor)[0], (*reading->m_barColor)[1], (*reading->m_barColor)[2]) : std::string{ "없음" }; };
            const auto isWarm = [](const std::optional<Vision::BossHealthReading>& reading)     // 빨강 · 주황 · 노랑 쪽 (빨강 > 파랑)
                { return reading && reading->m_barColor && (*reading->m_barColor)[0] > (*reading->m_barColor)[2]; };
            const auto isBlue = [](const std::optional<Vision::BossHealthReading>& reading)     // 파랑 쪽 (파랑 > 빨강)
                { return reading && reading->m_barColor && (*reading->m_barColor)[2] > (*reading->m_barColor)[0]; };
            reporter.Check(isWarm(readings[0]) && isWarm(readings[1]) && isBlue(readings[2]), "보스 체력 · 숫자 뒤 막대 색 (주황 · 노랑 · 파랑 → 오버레이 덮개 색)",
                std::format("{} / {} / {}", describeColor(readings[0]), describeColor(readings[1]), describeColor(readings[2])));
            const auto shadeRows = [](const std::optional<Vision::BossHealthReading>& reading)      // 막대 색 줄 수가 숫자 높이 + 위아래 여백인지
                {
                    if (!reading || !reading->m_textBounds) return false;                       // 위치 모름
                    return std::cmp_equal(reading->m_barColumns.size(), reading->m_textBounds->m_width + Vision::BossHealthDetector::COLUMN_EXTRA * 2);
                };
            reporter.Check(shadeRows(readings[0]) && shadeRows(readings[1]) && shadeRows(readings[2]), "보스 체력 · 숫자 위아래 막대 색 열 (v1.12.6 숫자 자리에 막대를 다시 그림)",
                std::format("{} / {} / {}열", readings[0] ? readings[0]->m_barColumns.size() : 0, readings[1] ? readings[1]->m_barColumns.size() : 0, readings[2] ? readings[2]->m_barColumns.size() : 0));

            // 수련장 루메루스 (v1.12.2): 줄 수 없는 체력바 · 쉼표를 마침표로 읽어도 1000억 체력
            constexpr std::int64_t LUMERUS_CURRENT{ 99'156'250'680 };                  // 화면 체력
            constexpr std::int64_t LUMERUS_MAXIMUM{ 100'000'000'000 };                 // 최대 체력
            std::optional<Vision::BossHealthReading> lumerus;                          // 읽은 값
            std::thread lumerusWorker{ [&]                                             // OCR 일꾼 스레드
                {
                    const Vision::VisionApartment apartment;                           // WinRT 준비
                    const Vision::TextRecognizer recognizer;                           // OCR
                    if (const auto frame = Vision::ImageFile::Load(*folder / L"boss_lumerus_missed.webp")) lumerus = Vision::BossHealthDetector::Detect(*frame, recognizer);
                } };
            lumerusWorker.join();                                                      // 기다림
            reporter.Check(lumerus && lumerus->m_current == LUMERUS_CURRENT && lumerus->m_maximum == LUMERUS_MAXIMUM, "보스 체력 샘플 (루메루스 · 1000억)",
                lumerus ? std::format("{} / {}", lumerus->m_current, lumerus->m_maximum) : std::string{ "못 읽음" });
        }

        // 전투 분석기 · 딜 지분 (v1.10.2): 단위 글자 해석 · 보스 샘플 세 장 · 지분 계산
        void CheckCombatAnalyzer(Reporter& reporter, const std::filesystem::path& reportPath)
        {
            using Vision::CombatAnalyzerDetector;
            const bool isAmount = CombatAnalyzerDetector::ParseAmount(L"460,99익") == 46'099'000'000
                && CombatAnalyzerDetector::ParseAmount(L"3.51역") == 351'000'000
                && CombatAnalyzerDetector::ParseAmount(L"4,827.14만") == 48'271'400
                && CombatAnalyzerDetector::ParseAmount(L"5,943.9만") == 59'439'000                    // 소수 한 자리만 읽힘 (v1.11.0에서 5억 9439만으로 10배)
                && CombatAnalyzerDetector::ParseAmount(L"73105억") == 73'105'000'000                  // 소수점을 놓침 (v1.11.3에서 7.31조로 100배)
                && CombatAnalyzerDetector::ParseAmount(L"731 05억") == 73'105'000'000                 // 소수점이 띄어쓰기로 읽힘
                && CombatAnalyzerDetector::ParseAmount(L"12,345") == 12'345
                && !CombatAnalyzerDetector::ParseAmount(L"-").has_value();
            reporter.Check(isAmount, "전투 분석기 · 억 · 만 단위 글자 (460,99익 · 3.51역 · 4,827.14만 · 5,943.9만 · 73105억 · 731 05억 · 12,345 · -)");

            constexpr std::int64_t SAMPLE_HEALTH{ 83'119'120'458 };                    // 샘플 최대 체력
            constexpr std::int64_t HALF_CURRENT{ 37'019'552'389 };                     // 절반 샘플 현재 체력
            constexpr double SHARE_TOLERANCE{ 0.0001 };                                // 지분 비교 허용 오차
            const auto solo = Views::DamagePanel::Calculate(46'099'000'000, HALF_CURRENT, SAMPLE_HEALTH, Views::DamagePanel::RAID_SIZE_EIGHT);   // 혼자 깎은 절반
            const auto quarter = Views::DamagePanel::Calculate(25, 0, 100, Views::DamagePanel::RAID_SIZE_FOUR);                                  // 4인 25%
            const auto strong = Views::DamagePanel::Calculate(17, 0, 100, Views::DamagePanel::RAID_SIZE_EIGHT);                                  // 8인 17%
            const bool isShare = solo && std::abs(solo->m_depletedShare - 1.0) < SHARE_TOLERANCE && solo->m_stage == 2
                && quarter && std::abs(quarter->m_portions - 0.75) < SHARE_TOLERANCE && quarter->m_stage == 0
                && strong && strong->m_stage == 1 && std::abs(strong->m_portions - 1.02) < SHARE_TOLERANCE
                && !Views::DamagePanel::Calculate(10, 100, 100, Views::DamagePanel::RAID_SIZE_EIGHT).has_value();
            reporter.Check(isShare, "딜 지분 · 깎인 체력 대비 · 몇 인분 · 단계 (8인 15% · 20%, 4인 30% · 40%)");

            const auto folder = FindSampleFolder(reportPath.parent_path());           // 샘플 폴더
            if (!folder) { reporter.Note("전투 분석기 샘플 검사 건너뜀 (Verify/screens 없음)"); return; }
            struct CombatSampleFile
            {
                std::wstring_view m_file;                    // 파일
                std::optional<std::int64_t> m_damage;        // 기대 피해량
                std::optional<std::int64_t> m_dps;           // 기대 DPS
            };
            const std::array samples{
                CombatSampleFile{ L"boss_hp.webp", std::nullopt, std::nullopt },                       // 전투 시작 전 ("-")
                CombatSampleFile{ L"boss_hp_half.webp", 46'099'000'000, 351'000'000 },                 // 460.99억 · 3.51억
                CombatSampleFile{ L"boss_hp_low.webp", 78'298'000'000, 343'000'000 },                  // 782.98억 · 3.43억
                CombatSampleFile{ L"combat_dps_man.webp", 2'156'000'000, 58'287'200 },                 // 21.56억 · 5,828.72만 (v1.11.0에서 DPS가 10배로 읽힘)
                CombatSampleFile{ L"combat_guardian_damage.webp", 12'953'000'000, 404'000'000 } };     // 129.53억 · 4.04억 (가디언 토벌, v1.11.3에서 소수점을 놓치면 100배)
            std::vector<std::optional<Vision::CombatReading>> readings(samples.size());   // 읽은 값
            std::thread worker{ [&]                                                    // OCR 일꾼 스레드
                {
                    const Vision::VisionApartment apartment;                           // WinRT 준비
                    const Vision::TextRecognizer recognizer;                           // OCR
                    for (std::size_t index = 0; index < samples.size(); ++index)       // 샘플마다
                        if (const auto frame = Vision::ImageFile::Load(*folder / samples[index].m_file)) readings[index] = CombatAnalyzerDetector::Detect(*frame, recognizer);
                } };
            worker.join();                                                             // 기다림
            for (std::size_t index = 0; index < samples.size(); ++index)
            {
                const auto& reading = readings[index];                                 // 읽은 값
                const bool isPassed = samples[index].m_damage ? (reading && reading->m_damage == samples[index].m_damage && reading->m_dps == samples[index].m_dps) : !reading;
                const std::string outcome = reading ? std::format("피해량 {} · DPS {}", reading->m_damage.value_or(-1), reading->m_dps.value_or(-1)) : std::string{ "값 없음" };
                reporter.Check(isPassed, "전투 분석기 샘플", std::format("{} : {}", std::string(samples[index].m_file.begin(), samples[index].m_file.end()), outcome));
            }
        }

        // 화면 인식 측정 (v1.10.8): 모든 실제 화면 샘플의 정답률 · 단계별 평균 시간 (같은 샘플을 여러 번 → 개선 전후 비교)
        void CheckVisionBenchmark(Reporter& reporter, const std::filesystem::path& reportPath)
        {
            const auto folder = FindSampleFolder(reportPath.parent_path());           // 샘플 폴더
            if (!folder) { reporter.Note("화면 인식 측정 건너뜀 (Verify/screens 없음)"); return; }
            constexpr int RUNS{ 3 };                                                   // 반복 횟수
            constexpr double TARGET_ACCURACY{ 0.99 };                                  // 목표 정답률
            constexpr double PERCENT{ 100.0 };                                         // 백분율
            using Clock = std::chrono::steady_clock;                                   // 시계
            struct Stage { std::string m_name; double m_totalMs{}; int m_count{}; double m_bestMs{ std::numeric_limits<double>::max() }; };   // 단계별 시간 (평균 · 가장 빠른 값)
            std::vector<Stage> stages;                                                 // 단계들
            int correct = 0;                                                           // 맞힌 수
            int total = 0;                                                             // 전체 수
            std::vector<std::string> misses;                                           // 틀린 단계
            const auto measure = [&](std::string_view name, auto&& work)               // 시간 재며 실행 (정답이면 true)
                {
                    const auto start = Clock::now();                                   // 시작
                    const bool isCorrect = work();                                     // 실행
                    const double elapsed = std::chrono::duration<double, std::milli>(Clock::now() - start).count();   // 밀리초
                    auto stage = std::ranges::find(stages, name, &Stage::m_name);      // 단계
                    if (stage == stages.end()) { stages.push_back(Stage{ std::string{ name } }); stage = std::prev(stages.end()); }
                    stage->m_totalMs += elapsed;                                       // 시간 합
                    stage->m_bestMs = std::min(stage->m_bestMs, elapsed);              // 가장 빠른 값 (PC 부하에 덜 흔들림)
                    ++stage->m_count;                                                  // 횟수
                    ++total;                                                           // 전체
                    if (isCorrect) ++correct; else misses.emplace_back(name);          // 정답 · 오답
                };
            std::thread worker{ [&]                                                    // OCR 일꾼 스레드
                {
                    const Vision::VisionApartment apartment;                           // WinRT 준비
                    const Vision::TextRecognizer recognizer;                           // OCR
                    std::map<std::wstring, Vision::FrameImage> frames;                 // 샘플 그림 (읽기 시간은 빼려고 먼저 읽음)
                    const auto frameOf = [&](std::wstring_view file) -> const Vision::FrameImage*   // 샘플 그림
                        {
                            const std::wstring key{ file };                            // 파일 이름
                            if (!frames.contains(key))                                 // 처음
                            {
                                auto loaded = Vision::ImageFile::Load(*folder / key);  // 읽기
                                if (!loaded) return nullptr;                           // 없음
                                frames.emplace(key, std::move(*loaded));               // 기억
                            }
                            return &frames.at(key);
                        };

                    // 보스 체력 · 전투 분석기
                    struct BossCase { std::wstring_view m_file; std::int64_t m_current; std::optional<std::int64_t> m_damage; };   // 보스 샘플
                    const std::array bosses{ BossCase{ L"boss_hp.webp", 83'119'120'458, std::nullopt }, BossCase{ L"boss_hp_half.webp", 37'019'552'389, 46'099'000'000 },
                        BossCase{ L"boss_hp_low.webp", 4'816'559'070, 78'298'000'000 } };
                    std::array<std::optional<Vision::PixelRect>, 3> combatStrips{};   // 샘플마다 찾은 전투 분석기 띠 (감시기처럼 기억)
                    for (int run = 0; run < RUNS; ++run)
                        for (const BossCase& boss : bosses)
                            if (const auto* frame = frameOf(boss.m_file))
                            {
                                measure("보스 체력", [&] { const auto reading = Vision::BossHealthDetector::Detect(*frame, recognizer); return reading && reading->m_current == boss.m_current; });
                                measure("전투 분석기", [&] { const auto reading = Vision::CombatAnalyzerDetector::Detect(*frame, recognizer, &combatStrips[&boss - bosses.data()]); return boss.m_damage ? (reading && reading->m_damage == boss.m_damage) : !reading; });
                            }

                    // 현재 캐릭터 (이름표 글자 확인 · 기억한 모양)
                    const std::vector<std::wstring> roster{ L"달밝이", L"별밝이", L"삶터", L"캐릭터A", L"솔바람" };   // 원정대
                    if (const auto* frame = frameOf(L"character_nameplate.webp"))
                        for (int run = 0; run < RUNS; ++run)
                        {
                            const auto memory = std::make_shared<Vision::NameplateMemory>(Vision::MemoryStorage::STORAGE_NONE);   // 빈 기억
                            const Vision::CharacterDetector detector{ roster, {}, memory };   // 인식기
                            measure("캐릭터 글자 확인", [&] { return detector.Detect(*frame, recognizer, false, true).m_name == L"캐릭터A"; });
                            measure("캐릭터 모양", [&] { return detector.Detect(*frame, recognizer, false, false).m_name == L"캐릭터A"; });
                        }

                    // 같은 화면을 다시 읽을 때 (변경 감지 → OCR 건너뜀, 커서 주변 두 번째 읽기 · 보스 · 전투 분석기가 가만히 있을 때)
                    if (const auto* frame = frameOf(L"boss_hp_half.webp"))
                    {
                        Vision::RegionChangeDetector change;                           // 변경 감지
                        const Vision::PixelRect area = Vision::BossHealthDetector::GetBarArea(frame->GetWidth(), frame->GetHeight());   // 보스 영역
                        (void)change.IsSame(*frame, area);                             // 첫 표본
                        for (int run = 0; run < RUNS; ++run)
                            measure("같은 화면 다시 읽기", [&] { return change.IsSame(*frame, area); });   // 같은 화면 → true (OCR 없이 지난 값)
                    }

                    // 캡처 한 장 복사 (1080p 게임 + 창 테두리 → 게임 영역)
                    constexpr int WINDOW_WIDTH{ 1936 };                                // 창 가로
                    constexpr int WINDOW_HEIGHT{ 1119 };                               // 창 세로
                    constexpr int GAME_WIDTH{ 1920 };                                  // 게임 가로
                    constexpr int GAME_HEIGHT{ 1080 };                                 // 게임 세로
                    constexpr int BORDER{ 8 };                                         // 테두리
                    constexpr int TITLE{ 31 };                                         // 제목 줄
                    constexpr int COPY_RUNS{ 10 };                                     // 반복
                    constexpr std::uint8_t GRAY{ 128 };                                // 채울 값
                    const std::vector<std::uint8_t> buffer(static_cast<std::size_t>(WINDOW_WIDTH) * WINDOW_HEIGHT * Vision::FrameImage::BYTES_PER_PIXEL, GRAY);   // 가짜 화면
                    const Vision::PixelRect client{ BORDER, TITLE, GAME_WIDTH, GAME_HEIGHT };   // 게임 영역
                    for (int run = 0; run < COPY_RUNS; ++run)
                        measure("캡처 복사", [&]
                            {
                                const std::size_t offset = (static_cast<std::size_t>(client.m_y) * WINDOW_WIDTH + client.m_x) * Vision::FrameImage::BYTES_PER_PIXEL;   // 게임 영역 시작 (GPU에서 잘라 복사하는 것과 같음)
                                const auto frame = Vision::FrameImage::FromRows(GAME_WIDTH, GAME_HEIGHT, std::span{ buffer }.subspan(offset), WINDOW_WIDTH * Vision::FrameImage::BYTES_PER_PIXEL);   // 한 번만 복사
                                return frame.GetWidth() == GAME_WIDTH;
                            });
                } };
            worker.join();                                                             // 기다림
            std::string summary;                                                       // 단계별 평균
            double sumMs = 0.0;                                                        // 캡처 복사를 뺀 한 번씩 평균 합
            for (const Stage& stage : stages)
            {
                const double average = stage.m_totalMs / std::max(stage.m_count, 1);  // 평균
                summary += std::format("{}{} {:.1f}ms(최소 {:.1f})", summary.empty() ? "" : " · ", stage.m_name, average, stage.m_bestMs);
                sumMs += average;
            }
            const double accuracy = total > 0 ? static_cast<double>(correct) / total : 0.0;   // 정답률
            std::string missText;                                                      // 틀린 단계
            for (const std::string& miss : misses) missText += " " + miss;
            reporter.Check(accuracy >= TARGET_ACCURACY, "화면 인식 측정 · 정답률 99% 이상",
                std::format("{}/{} ({:.1f}%) · 단계 평균 합 {:.1f}ms · {}{}", correct, total, accuracy * PERCENT, sumMs, summary, missText.empty() ? "" : " · 틀림:" + missText));
        }

        // 낙원력 이번 주차 (v1.10.7): 지난 시즌 4 기간(2026.9.9 수 ~ 12.16)으로 계산, 수요일 06시(게임 날짜)에 다음 주차
        void CheckParadiseWeek(Reporter& reporter)
        {
            Models::Season live;                                                       // 계산용 시즌 (지난 시즌 4)
            live.SetPeriod(Core::APPConstants::PREVIOUS_SEASON_START, Core::APPConstants::PREVIOUS_SEASON_END);
            const auto weekOf = [&live](int year, unsigned month, unsigned day)        // 그날의 주차 번호 (1부터, 없으면 0)
                {
                    const auto index = live.FindWeekIndex(std::chrono::year_month_day{ std::chrono::year{ year }, std::chrono::month{ month }, std::chrono::day{ day } });
                    return index ? static_cast<int>(*index) + 1 : 0;
                };
            const int first = weekOf(2026, 9, 9);                                      // 시즌 첫날
            const int now = weekOf(2026, 11, 28);                                      // 11/28 (토)
            const int tuesday = weekOf(2026, 12, 1);                                   // 다음 주 화요일 (아직 12주차)
            const int wednesday = weekOf(2026, 12, 2);                                 // 다음 주 수요일 (13주차)
            reporter.Check(first == 1 && now == 12 && tuesday == 12 && wednesday == 13, "낙원력 이번 주차 (9/9 → 1주차 · 11/28 → 12주차 · 12/2 수요일 → 13주차)",
                std::format("{} · {} · {} · {}", first, now, tuesday, wednesday));
        }

        // 낙원 시즌 5 (12/23 공지): 12주 · 12/23 1주차 · 12/30 2주차 · 3/16 12주차 · 3/17 없음
        void CheckParadiseSeasonFive(Reporter& reporter)
        {
            constexpr std::size_t SEASON_FIVE_WEEKS{ 12 };                             // 시즌 5 주차 수
            Models::Season live;                                                       // 계산용 시즌 (시즌 5)
            live.SetPeriod(Core::APPConstants::LIVE_SEASON_START, Core::APPConstants::LIVE_SEASON_END);
            const auto weekOf = [&live](int year, unsigned month, unsigned day)        // 그날의 주차 번호 (1부터, 없으면 0)
                {
                    const auto index = live.FindWeekIndex(std::chrono::year_month_day{ std::chrono::year{ year }, std::chrono::month{ month }, std::chrono::day{ day } });
                    return index ? static_cast<int>(*index) + 1 : 0;
                };
            const int eve = weekOf(2026, 12, 22);                                      // 시즌 전날 (없음)
            const int first = weekOf(2026, 12, 23);                                    // 시즌 첫날
            const int tuesday = weekOf(2026, 12, 29);                                  // 첫 화요일 (아직 1주차)
            const int wednesday = weekOf(2026, 12, 30);                                // 다음 수요일 (2주차)
            const int last = weekOf(2027, 3, 16);                                      // 마지막 날
            const int after = weekOf(2027, 3, 17);                                     // 점검일 (없음)
            reporter.Check(live.GetPeriodWeekCount() == SEASON_FIVE_WEEKS && Core::APPConstants::LIVE_SEASON_NUMBER == 5 && Core::APPConstants::PREVIOUS_SEASON_NUMBER == 4
                && eve == 0 && first == 1 && tuesday == 1 && wednesday == 2 && last == static_cast<int>(SEASON_FIVE_WEEKS) && after == 0,
                "낙원 시즌 5 경계 (12주 · 12/22 없음 · 12/23 1주차 · 12/29 1주차 · 12/30 2주차 · 3/16 12주차 · 3/17 없음)",
                std::format("{}주 · {} · {} · {} · {} · {} · {}", live.GetPeriodWeekCount(), eve, first, tuesday, wednesday, last, after));
        }

        // 메모리에만 있는 저장소 (파일을 읽거나 쓰지 않음)
        class MemoryRepository final : public Core::DataRepository
        {
        public:
            [[nodiscard]] Models::UserData& GetData() override { return m_data; }                                   // 데이터
            [[nodiscard]] const Models::UserData& GetData() const override { return m_data; }                       // 데이터 (읽기)
            [[nodiscard]] const std::optional<std::string>& GetLoadWarning() const noexcept override { return m_warning; }   // 경고 없음
            void Save() override {}                                                                                  // 저장하지 않음

        private:
            Models::UserData m_data;               // 메모리 데이터
            std::optional<std::string> m_warning;  // 읽기 경고 (항상 없음)
        };

        // 2부 귀속재료 (12/23): 재료 키 표 · 옛 키 보존 · 시세 요청 수
        void CheckMaterialsSecondUpdate(Reporter& reporter)
        {
            constexpr std::size_t EXPECTED_COLUMNS{ 8 };           // 구분 + 재료 7
            constexpr double LEGACY_DEST_AMOUNT{ 100.0 };          // 옛 파일의 Dest 수량
            constexpr double SHARD_AMOUNT{ 7.0 };                  // Shard 수량
            constexpr int EXPECTED_REQUESTS{ 14 };                 // 확인된 재료 7종 × (검색 1 + 통계 1)
            const bool isColumns{ Core::APPConstants::MAT_COLUMN_COUNT == EXPECTED_COLUMNS && Core::APPConstants::MAT_KEYS.size() == EXPECTED_COLUMNS
                && Core::APPConstants::MAT_KEYS[1] == "LifeDest" && Core::APPConstants::MAT_KEYS[5] == "Needle"
                && Core::APPConstants::MAT_KEYS[6] == "AccCore" && Core::APPConstants::MAT_KEYS[7] == "RelicCore"
                && !std::ranges::contains(Core::APPConstants::MAT_KEYS, std::string_view{ "Shard" }) };   // 열 8개 (운파 열 없음)
            const bool isLegacyKeys{ Core::APPConstants::LEGACY_MAT_COUNT == Core::APPConstants::LEGACY_MAT_KEYS.size() && std::ranges::contains(Core::APPConstants::LEGACY_MAT_KEYS, std::string_view{ "Dest" })
                && std::ranges::contains(Core::APPConstants::LEGACY_MAT_KEYS, std::string_view{ "Yong" })
                && std::ranges::contains(Core::APPConstants::LEGACY_MAT_KEYS, std::string_view{ "Shard" }) };   // 옛 7키 보존 목록 (Shard 포함)
            reporter.Check(isColumns && isLegacyKeys, "2부 재료 키 (열 8개 · LifeDest ... RelicCore · 옛 7키(Shard 포함) 보존 목록)");

            // 옛 재료 키 JSON ("Yong": null 포함)은 읽힘
            bool isParsed{};   // 해석 성공 여부
            try
            {
                const Services::JSONValue root{ Services::ParseJSONText(R"({"Dest":{"TopQty":100},"Yong":null,"Shard":{"TopQty":7}})") };   // 옛 재료 묶음
                isParsed = root.GetType() == Services::JSONType::OBJECT_VALUE && root.FindMember("Dest").FindMember("TopQty").GetNumber() == LEGACY_DEST_AMOUNT
                    && root.FindMember("Yong").GetType() == Services::JSONType::NULL_VALUE;   // 값 확인
            }
            catch (const std::exception&)
            {
                isParsed = false;   // 해석 실패
            }

            // 옛 키 보존: Dest 100 · Shard 7을 넣어도 새 키(LifeDest 0)가 생기고 옛 키(Dest 100)가 남음
            Models::Character character;   // 새 캐릭터
            std::unordered_map<std::string, Models::ItemData> materials;   // 옛 파일에서 읽은 재료 (Yong 없음)
            Models::ItemData destItem;     // Dest 100
            destItem.SetTopQty(LEGACY_DEST_AMOUNT);
            Models::ItemData shardItem;    // Shard 7
            shardItem.SetTopQty(SHARD_AMOUNT);
            materials.emplace("Dest", destItem);
            materials.emplace("Shard", shardItem);
            character.SetMaterials(std::move(materials));   // 빠진 키는 채워짐
            const bool isKept{ character.GetMaterial("LifeDest").GetTopQty() == 0.0 && character.GetMaterial("Dest").GetTopQty() == LEGACY_DEST_AMOUNT
                && character.GetMaterial("Yong").GetTopQty() == 0.0 && character.GetMaterial("Shard").GetTopQty() == SHARD_AMOUNT };   // 보존
            reporter.Check(isParsed && isKept, "옛 재료 키 JSON 읽기 · 보존 (Dest 100 유지 · LifeDest 0 · Yong null 허용)", std::format("{} · {}", isParsed, isKept));

            // MAT_KEYS · LEGACY_MAT_KEYS 전부 읽기 예외 없음 (새 캐릭터 · 옛 파일에서 읽은 캐릭터 둘 다)
            bool isReadable{ true };   // 예외 없음
            try
            {
                const Models::Character freshCharacter;   // 새 캐릭터
                for (const std::string_view key : Core::APPConstants::MAT_KEYS)
                {
                    if (key.empty()) continue;   // 구분 열
                    static_cast<void>(freshCharacter.GetMaterial(key));       // 새 캐릭터
                    static_cast<void>(character.GetMaterial(key));            // 옛 파일 캐릭터
                }
                for (const std::string_view key : Core::APPConstants::LEGACY_MAT_KEYS)
                {
                    static_cast<void>(freshCharacter.GetMaterial(key));       // 새 캐릭터
                    static_cast<void>(character.GetMaterial(key));            // 옛 파일 캐릭터
                }
            }
            catch (const std::exception&)
            {
                isReadable = false;   // 키가 빠져 있음
            }
            reporter.Check(isReadable, "재료 키 전부 GetMaterial 읽기 예외 없음 (MAT_KEYS · LEGACY_MAT_KEYS)");

            // 시세 요청 수: 이름이 확인된 재료만 조회
            MemoryRepository repository;   // 메모리 저장소
            const Services::AssetCalculationService service{ repository };   // 재료 자산 서비스
            reporter.Check(service.GetRequestCount() == EXPECTED_REQUESTS, "재료 시세 요청 수 (확인된 재료 7종 = 14)", std::format("{}", service.GetRequestCount()));
        }

        // 강화책 (12/23): 위대한 불씨 · 바늘만 남기고 정확한 이름 먼저 정렬
        void CheckRefineBookSecondUpdate(Reporter& reporter)
        {
            constexpr std::size_t EXPECTED_QUOTES{ 3 };   // 야금술 빼고 3개
            Services::MarketRefineBookPriceService service;   // 강화책 시세 서비스
            std::vector<Models::MarketItem> items;            // 거래소 응답 (메모리)
            for (const std::string_view name : { "야금술 : 업화 [15-18]", "위대한 바늘", "위대한 불씨 (귀속)", "위대한 불씨" })
            {
                Models::MarketItem item;
                item.m_name = std::string{ name };   // 이름
                items.push_back(std::move(item));
            }
            service.ApplyQuotes(std::move(items));   // 정리
            const auto& quotes{ service.GetQuotes() };   // 결과
            const bool isSorted{ quotes.size() == EXPECTED_QUOTES && quotes[0].m_item.m_name == "위대한 불씨" && quotes[1].m_item.m_name == "위대한 불씨 (귀속)"
                && quotes[2].m_item.m_name == "위대한 바늘" };   // 불씨 → 불씨(귀속) → 바늘
            reporter.Check(isSorted, "강화책 정렬 (야금술 버림 · 불씨 → 불씨(귀속) → 바늘)", std::format("{}개", quotes.size()));
        }

        // 낙원력 손 입력 (화면 인식 제거 후): 주차 추가 · 점수 기록 · 0 이하는 미기록 (메모리에서만, 저장 파일은 건드리지 않음)
        void CheckParadiseManualInput(Reporter& reporter)
        {
            constexpr double SAMPLE_SCORE{ 29492422.0 };                               // 손으로 넣은 낙원력
            Models::Season season;                                                     // 계산용 시즌 (저장 안 함)
            season.AddWeek();                                                          // 1주차
            season.AddWeek();                                                          // 2주차
            auto& records = season.GetRecords();                                       // 주차 기록
            const bool isWeeks = records.size() == 2 && records[0].GetWeekNumber() == 1 && records[1].GetWeekNumber() == 2;   // 주차 번호
            records[1].SetScore("테스트", SAMPLE_SCORE);                               // 손 입력
            const bool isStored = records[1].GetScore("테스트") == SAMPLE_SCORE && records[0].GetScore("테스트") == 0.0;   // 그 주차에만 저장
            records[1].SetScore("테스트", 0.0);                                        // 0 → 미기록
            const bool isCleared = records[1].GetScores().empty();                     // 지워짐
            reporter.Check(isWeeks && isStored && isCleared, "낙원력 손 입력 (주차 추가 · 점수 기록 · 0은 미기록)",
                std::format("{} · {} · {}", isWeeks, isStored, isCleared));
        }

        // 창고 · 소지품 슬롯 (v1.10.3): 마우스 없이 융화 재료 · 숨결 수량 + 캐릭터 확인 전 값 붙잡기
        // 보스 남은 시간 (v1.11.1): 시계 글자 해석 · 관문별 광폭화 표 · 가디언 토벌 타이머 샘플
        void CheckBossTimer(Reporter& reporter, const std::filesystem::path& reportPath)
        {
            using Vision::BossTimerDetector;
            const bool isClock = BossTimerDetector::ParseClock(L"00:17:54") == 1074 && BossTimerDetector::ParseClock(L"19: 13,") == 1153
                && BossTimerDetector::ParseClock(L"19 : 4-7") == 1187 && BossTimerDetector::ParseClock(L"00;06:09") == 369
                && !BossTimerDetector::ParseClock(L"Lv.60") && !BossTimerDetector::ParseClock(L"12:3") && !BossTimerDetector::ParseClock(L"41,462,611");
            reporter.Check(isClock, "보스 남은 시간 시계 글자 (00:17:54 · 19: 13 · 19 : 4-7 · 00;06:09 · 시계 아님)");
            const bool isFraction = BossTimerDetector::ParseClock(L"00:09.58") == 598 && BossTimerDetector::ParseClock(L"00:09\u2022.58") == 598   // 소수 초 · 가운뎃점 끼어듦
                && BossTimerDetector::ParseClock(L"19:47.") == 1187 && !BossTimerDetector::ParseClock(L"1.23");   // 끝 점 · 시계 아님
            reporter.Check(isFraction, "보스 남은 시간 시계 글자 (00:09.58 · 00:09•.58 · 19:47. · 1.23 시계 아님)");   // 결과
            const bool isTable = BossTimerDetector::FindEnrageSeconds(L"대주교, 아르세노스") == 600 && BossTimerDetector::FindEnrageSeconds(L"페투스 안 크라그마") == 780
                && BossTimerDetector::FindEnrageSeconds(L"고통의 마녀, 세르카") == 600 && BossTimerDetector::FindEnrageSeconds(L"죽음의 계율자, 벨가르던") == 600
                && !BossTimerDetector::FindEnrageSeconds(L"루멘칼리고");
            reporter.Check(isTable, "관문별 광폭화 시간 표 (지평의 성당 · 세르카 · 벨가르딘, 이름 한 글자 오인식 · 표에 없는 보스)");
            const bool isRaidSize = BossTimerDetector::FindRaidSize(L"심연의 군수, 가제로스") == 8 && BossTimerDetector::FindRaidSize(L"고통의 마녀, 세르카") == 4
                && BossTimerDetector::FindRaidSize(L"대주교, 아르세노스") == 4 && BossTimerDetector::FindRaidSize(L"죽음의 계율자, 벨가르딘") == 8
                && !BossTimerDetector::FindRaidSize(L"418억 1603만 2557") && !BossTimerDetector::FindRaidSize(L"루멘칼리고")
                && BossTimerDetector::FindRaidSize(L"고통의 마니, 세로가") == 4 && BossTimerDetector::FindRaidSize(L"숙음의 게율자. 벨가르던") == 8   // 실제 OCR 결과
                && !BossTimerDetector::FindRaidSize(L"모든 면역") && !BossTimerDetector::FindRaidSize(L"광폭화까지")
                && BossTimerDetector::FindRaidSize(L"욕망의 주인, 에키드나") == 8 && BossTimerDetector::FindRaidSize(L"관신의 인도자, 아르세노스") == 4
                && BossTimerDetector::IsGuardianStage(L"아게오로스의 잔영 3단계") && BossTimerDetector::IsGuardianStage(L"스콜라키아의 진영 2단계")
                && BossTimerDetector::IsGuardianStage(L"루엔발리고의 진영 3단계") && !BossTimerDetector::IsGuardianStage(L"재입장")
                && !BossTimerDetector::IsGuardianStage(L"종막 : 최후의 날")
                && BossTimerDetector::IsGuardianStage(L"드렉탈라스") && BossTimerDetector::IsGuardianStage(L"드렉탈리스")   // v1.12.4 목표 가디언 칸에 이름만 (한 글자 오인식)
                && BossTimerDetector::FindRaidSize(L"드렉탈라스") == 4 && BossTimerDetector::FindRaidSize(L"크라티오스") == 4;   // 체력바 위 가디언 이름
            reporter.Check(isRaidSize, "콘텐츠 인원 (카제로스 · 에키드나 · 벨가르딘 8 · 세르카 · 성당 4 · 가디언 토벌 잔영 4 · 목록 밖 모름)");
            const bool isShort = Views::DamagePanel::FormatShort(85'451'000'000) == L"854.51억"
                && Views::DamagePanel::FormatShort(982'000'000) == L"9.82억" && Views::DamagePanel::FormatShort(1'230'000'000'000) == L"1.23조"
                && Views::DamagePanel::FormatShort(48'271'400) == L"4827.14만";
            reporter.Check(isShort, "딜 지분 축약 표기 (854.51억 · 9.82억 · 1.23조 · 4827.14만)");

            const auto folder = FindSampleFolder(reportPath.parent_path());           // 샘플 폴더
            if (!folder) { reporter.Note("보스 남은 시간 샘플 검사 건너뜀 (Verify/screens 없음)"); return; }
            struct TimerCase { std::filesystem::path m_file; int m_seconds{}; };
            const std::array cases{
                TimerCase{ *folder / L"combat_dps_man.webp", 19 * 60 + 13 },                       // 가디언 토벌 19:13
                TimerCase{ *folder / L"boss_hp_half.webp", 17 * 60 + 33 },                         // 17:33
                TimerCase{ folder->parent_path() / L"buffs" / L"combat_grenade_1.webp", 19 * 60 + 47 },
                TimerCase{ *folder / L"raid_enrage_kazeros.webp", 17 * 60 + 54 } };                   // 레이드 광폭화까지 00:17:54   // 19:47
            std::vector<std::optional<Vision::BossTimerReading>> readings(cases.size());   // 읽은 값
            struct SizeCase { std::filesystem::path m_file; int m_size{}; };
            const std::array sizeCases{
                SizeCase{ *folder / L"guardian_clear.webp", 4 },                       // 가디언 토벌 (루멘칼리고의 잔영 3단계)
                SizeCase{ *folder / L"combat_dps_man.webp", 4 },
                SizeCase{ *folder / L"raid_kazeros_name.webp", 8 },                    // 카제로스 레이드 (보스 이름)
                SizeCase{ *folder / L"raid_serka_full.webp", 4 },                      // 고통의 마녀, 세르카
                SizeCase{ *folder / L"raid_belgardin_full.webp", 8 },                  // 죽음의 계율자, 벨가르딘
                SizeCase{ *folder / L"raid_cathedral1_full.webp", 4 },                 // 대주교, 아르세노스 (지평의 성당 1관문)
                SizeCase{ *folder / L"raid_cathedral2_game.webp", 4 },                 // 광신의 인도자, 아르세노스 (2관문)
                SizeCase{ *folder / L"guardian_drektalas.webp", 4 } };                 // 드렉탈라스 (목표 가디언 칸에 이름만, v1.12.4)
                // raid_cathedral2_full.webp (광신의 인도자, 아르세노스)는 해상도 낮은 영상 캡처라 이름이 10px로 뭉개져 정답 검사에서 뺌
            std::vector<std::optional<int>> sizes(sizeCases.size());                   // 읽은 인원
            std::vector<std::string> sizeOcr(sizeCases.size());                        // 틀렸을 때 볼 글자
            std::array<std::optional<int>, 2> nameSizes{};                             // 보스 이름 줄로 읽은 인원 (성당 · 벨가르딘)
            std::vector<std::string> ocrLines(cases.size());                           // 못 읽었을 때 볼 OCR 글자 (광폭화 영역)
            std::thread worker{ [&]                                                    // OCR 일꾼 스레드
                {
                    const Vision::VisionApartment apartment;                           // WinRT 준비
                    const Vision::TextRecognizer recognizer;                           // OCR
                    for (std::size_t index = 0; index < cases.size(); ++index)
                        if (const auto frame = Vision::ImageFile::Load(cases[index].m_file))
                        {
                            readings[index] = BossTimerDetector::Detect(*frame, recognizer);   // 읽기
                            if (!readings[index])                                              // 못 읽음 → 광폭화 영역 OCR 글자를 남김
                                if (const auto text = recognizer.Recognize(frame->Crop(BossTimerDetector::GetEnrageArea(frame->GetWidth(), frame->GetHeight())), 2))
                                    for (const Vision::TextLine& line : text->m_lines) ocrLines[index] += " | " + Core::TextEncoding::WideToUTF8(line.m_text);
                        }
                        else ocrLines[index] = " 파일을 못 읽음";
                    struct NameCase { std::wstring_view m_file; Vision::PixelRect m_area; };   // 보스 이름 줄만 (위쪽만 잘린 영상 캡처)
                    const std::array nameCases{
                        NameCase{ L"raid_cathedral_top.webp", Vision::PixelRect{ 420, 0, 400, 45 } },    // 대주교, 아르세노스 (4인)
                        NameCase{ L"raid_belgardin_top.webp", Vision::PixelRect{ 480, 0, 400, 42 } } };  // 죽음의 계율자, 벨가르딘 (8인)
                    for (std::size_t index = 0; index < nameCases.size(); ++index)
                        if (const auto frame = Vision::ImageFile::Load(*folder / nameCases[index].m_file))
                            nameSizes[index] = BossTimerDetector::ReadRaidSizeFromName(frame->Crop(nameCases[index].m_area), recognizer);
                    for (std::size_t index = 0; index < sizeCases.size(); ++index)    // 인원
                        if (const auto frame = Vision::ImageFile::Load(sizeCases[index].m_file))
                        {
                            const auto boss = Vision::BossHealthDetector::Detect(*frame, recognizer);   // 체력 숫자 줄 위치
                            sizes[index] = BossTimerDetector::DetectRaidSize(*frame, recognizer, boss ? boss->m_textBounds : std::nullopt);
                            if (sizes[index].value_or(0) != sizeCases[index].m_size)          // 틀림 → 체력 줄 위치 · 이름 영역 글자를 남김
                            {
                                if (!boss || !boss->m_textBounds) sizeOcr[index] = " 체력바 못 찾음";
                                else
                                {
                                    const auto& bounds = *boss->m_textBounds;                  // 체력 숫자 줄
                                    const int top = bounds.m_y - static_cast<int>(bounds.m_height * 3.5);
                                    const int side = static_cast<int>(bounds.m_width * 0.4);
                                    const auto area = Vision::ClampRect(Vision::PixelRect{ bounds.m_x - side, top, bounds.m_width + side * 2, bounds.m_y - static_cast<int>(bounds.m_height * 0.3) - top }, frame->GetWidth(), frame->GetHeight());
                                    sizeOcr[index] = std::format(" 숫자줄({},{},{},{})", bounds.m_x, bounds.m_y, bounds.m_width, bounds.m_height);
                                    for (const int scale : { 1, 2 })
                                        if (const auto text = recognizer.Recognize(frame->Crop(area), scale))
                                            for (const Vision::TextLine& line : text->m_lines) sizeOcr[index] += std::format(" | x{} {}", scale, Core::TextEncoding::WideToUTF8(line.m_text));
                                }
                            }
                        }
                } };
            worker.join();                                                             // 기다림
            int passed = 0;                                                            // 맞은 수
            std::string details;                                                       // 결과
            for (std::size_t index = 0; index < cases.size(); ++index)
            {
                const auto& reading = readings[index];                                 // 읽은 값
                const bool isRaid = cases[index].m_file.filename() == L"raid_enrage_kazeros.webp";   // 레이드 샘플
                if (reading && reading->m_seconds == cases[index].m_seconds && reading->m_isEnrage == isRaid) ++passed;
                details += std::format(" [{}: {}{}]", Core::TextEncoding::WideToUTF8(cases[index].m_file.filename().wstring()), reading ? std::to_string(reading->m_seconds) : std::string{ "없음" }, ocrLines[index]);
            }
            reporter.Check(passed == static_cast<int>(cases.size()), "가디언 토벌 · 레이드 광폭화 남은 시간 샘플", std::format("{}/{}{}", passed, cases.size(), details));
            int sizePassed = 0;                                                        // 인원 맞은 수
            std::string sizeDetails;                                                   // 결과
            for (std::size_t index = 0; index < sizeCases.size(); ++index)
            {
                if (sizes[index].value_or(0) == sizeCases[index].m_size) ++sizePassed;     // 0 = 모름
                sizeDetails += std::format(" [{}: {}{}]", Core::TextEncoding::WideToUTF8(sizeCases[index].m_file.filename().wstring()), sizes[index] ? std::to_string(*sizes[index]) + "인" : std::string{ "모름" }, sizeOcr[index]);
            }
            reporter.Check(sizePassed == static_cast<int>(sizeCases.size()), "콘텐츠 인원 자동 인식 샘플 (가디언 토벌 잔영 4 · 카제로스 · 벨가르딘 8 · 세르카 · 성당 4)", std::format("{}/{}{}", sizePassed, sizeCases.size(), sizeDetails));
            reporter.Check(nameSizes[0] == 4 && nameSizes[1] == 8, "레이드 보스 이름 줄 인원 (지평의 성당 4 · 벨가르딘 8, 흐린 영상 캡처)",
                std::format("성당 {} · 벨가르딘 {}", nameSizes[0] ? std::to_string(*nameSizes[0]) : std::string{ "모름" }, nameSizes[1] ? std::to_string(*nameSizes[1]) : std::string{ "모름" }));
        }

        // 버프 타이머 (v1.11.0): 암흑 수류탄 · 아드로핀 아이콘 알아보기 + 남은 시간 글자 + 오탐 + 처리 시간
        void CheckBuffTimer(Reporter& reporter, const std::filesystem::path& reportPath)
        {
            constexpr double PARSE_TOLERANCE{ 1e-9 };                                  // 소수 비교 허용 오차
            const auto parsedTenths = Vision::BuffDetector::ParseSeconds("0.7s");      // 0.7초
            const bool isParseOk = Vision::BuffDetector::ParseSeconds("18s") == 18.0 && Vision::BuffDetector::ParseSeconds("5m") == 300.0
                && parsedTenths && std::abs(*parsedTenths - 0.7) < PARSE_TOLERANCE
                && !Vision::BuffDetector::ParseSeconds("s") && !Vision::BuffDetector::ParseSeconds(".5s") && !Vision::BuffDetector::ParseSeconds("12");
            reporter.Check(isParseOk, "버프 남은 시간 글자 해석 (18초 · 0.7초 · 5분 · 틀린 형식)");

            const auto folder = FindSampleFolder(reportPath.parent_path());           // 샘플 폴더 (Verify/screens)
            if (!folder) { reporter.Note("버프 타이머 검사 건너뜀 (Verify/screens 없음)"); return; }
            const std::filesystem::path buffFolder = folder->parent_path() / L"buffs";  // Verify/buffs
            const auto kindName = [](Vision::BuffKind kind) -> std::string_view      // 종류 이름
                {
                    constexpr std::array<std::string_view, Vision::BUFF_KIND_COUNT + 1> NAMES{ "암수", "아드로핀", "초각성기", "초각 스킬", "공증", "아덴", "직업 스킬" };
                    return NAMES[static_cast<std::size_t>(kind)];
                };
            const auto fileName = [](const std::filesystem::path& path) { return Core::TextEncoding::WideToUTF8(path.filename().wstring()); };   // 파일 이름 (UTF-8)

            // 1) 알아본 아이콘 (종류=남은 시간) · 오탐
            struct BuffSampleCase { std::filesystem::path m_file; std::string_view m_expected; };
            const std::array cases{
                BuffSampleCase{ buffFolder / L"combat_grenade_1.webp", "암수=18" },          // 보스 디버프 2개 중 암수
                BuffSampleCase{ buffFolder / L"combat_grenade_2.webp", "암수=8" },
                BuffSampleCase{ buffFolder / L"combat_grenade_3.webp", "암수=0.7" },         // 소수점
                BuffSampleCase{ buffFolder / L"combat_grenade_4.webp", "아드로핀=8" },       // 내 버프 4개 중 아드로핀
                BuffSampleCase{ buffFolder / L"combat_grenade_adrenaline.webp", "암수=18" },  // 다른 전투 (v1.11.0에서 점수 0.79로 놓침)
                BuffSampleCase{ *folder / L"boss_hp_half.webp", "없음" },                    // 다른 디버프 · 버프만 (오탐 없어야 함)
                BuffSampleCase{ *folder / L"boss_hp_low.webp", "없음" },
                BuffSampleCase{ *folder / L"boss_hp.webp", "없음" },
                BuffSampleCase{ *folder / L"storage.png", "없음" },                          // 창고 화면
                BuffSampleCase{ buffFolder / L"training_65.webp", "해그리기=6 공증=6" },      // 도화가 해그리기 (직업 스킬)               // 수련장 (밝은 바닥 · 서폿 노란 글자 · 크림 테두리)
                BuffSampleCase{ buffFolder / L"training_66.webp", "공증=5" },
                BuffSampleCase{ buffFolder / L"training_67.webp", "초각성기=22 초각 스킬=10" },
                BuffSampleCase{ buffFolder / L"training_69.webp", "없음" },
                BuffSampleCase{ buffFolder / L"training_71.webp", "공증=4" },               // 어두운 수련장
                BuffSampleCase{ buffFolder / L"training_72.webp", "초각성기=21 초각 스킬=9" },
                BuffSampleCase{ buffFolder / L"training_75.webp", "없음" },
                BuffSampleCase{ buffFolder / L"training_70.webp", "해그리기=6 공증=6" } };
            int passed = 0;                                                            // 맞은 수
            double totalMs = 0.0;                                                      // 처리 시간 합
            std::string failures;                                                      // 틀린 것
            for (const BuffSampleCase& sample : cases)
            {
                const auto frame = Vision::ImageFile::Load(sample.m_file);            // 이미지
                if (!frame) { failures += std::format(" [{} 못 읽음]", fileName(sample.m_file)); continue; }
                const auto start = std::chrono::steady_clock::now();                  // 시간 재기
                const Vision::BuffReading reading = Vision::BuffDetector::Detect(*frame);   // 읽기
                totalMs += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
                std::string got;                                                       // 결과 글자
                for (const Vision::BuffIcon& icon : reading.m_icons)
                    got += std::format("{}{}={}", got.empty() ? "" : " ",
                        icon.m_skillIndex ? Vision::GetBuffSkills()[*icon.m_skillIndex].m_skill : kindName(icon.m_kind),
                        icon.m_seconds ? std::format("{:g}", *icon.m_seconds) : std::string{ "?" });   // 직업 스킬은 스킬 이름
                if (got.empty()) got = "없음";
                if (got == sample.m_expected) ++passed;
                else failures += std::format(" [{}: {} (정답 {})]", fileName(sample.m_file), got, sample.m_expected);
            }
            reporter.Check(passed == static_cast<int>(cases.size()), "버프 타이머 아이콘 · 남은 시간 (암수 · 아드로핀 · 오탐 없음)",
                std::format("{}/{} · 한 장 평균 {:.1f}ms{}", passed, cases.size(), totalMs / static_cast<double>(cases.size()), failures));

            // 2) 모든 아이콘의 남은 시간 글자 (종류와 상관없이)
            struct TextCase { std::filesystem::path m_file; bool m_isDebuff{}; int m_x{}; int m_y{}; std::string_view m_expected; };
            const std::array texts{
                TextCase{ *folder / L"boss_hp_half.webp", true, 932, 179, "4s" }, TextCase{ *folder / L"boss_hp_half.webp", true, 988, 179, "3s" },
                TextCase{ *folder / L"boss_hp_half.webp", false, 744, 939, "25s" }, TextCase{ *folder / L"boss_hp_half.webp", false, 772, 939, "3s" },
                TextCase{ *folder / L"boss_hp_low.webp", false, 743, 942, "3s" }, TextCase{ *folder / L"boss_hp_low.webp", false, 772, 942, "27s" },
                TextCase{ buffFolder / L"combat_grenade_1.webp", true, 936, 180, "5s" }, TextCase{ buffFolder / L"combat_grenade_1.webp", false, 777, 940, "5m" },
                TextCase{ buffFolder / L"combat_grenade_2.webp", false, 779, 945, "5m" }, TextCase{ buffFolder / L"combat_grenade_3.webp", false, 777, 939, "4m" },
                TextCase{ buffFolder / L"combat_grenade_4.webp", false, 749, 938, "4m" },
                TextCase{ buffFolder / L"combat_grenade_adrenaline.webp", true, 931, 179, "4s" }, TextCase{ buffFolder / L"combat_grenade_adrenaline.webp", false, 800, 939, "0.0s" },
                TextCase{ buffFolder / L"training_65.webp", false, 687, 940, "14s" }, TextCase{ buffFolder / L"training_65.webp", false, 744, 940, "19s" },
                TextCase{ buffFolder / L"training_69.webp", false, 711, 943, "27s" }, TextCase{ buffFolder / L"training_69.webp", false, 740, 943, "9s" },
                TextCase{ buffFolder / L"training_68.webp", false, 805, 940, "10s" }, TextCase{ buffFolder / L"training_65.webp", false, 714, 939, "6s" },
                TextCase{ buffFolder / L"training_75.webp", false, 711, 940, "12s" }, TextCase{ buffFolder / L"training_70.webp", false, 746, 943, "14s" },
                TextCase{ buffFolder / L"training_74.webp", false, 769, 940, "10s" }, TextCase{ buffFolder / L"training_72.webp", false, 800, 940, "21s" } };
            int textPassed = 0;                                                        // 맞은 수
            std::string textFailures;                                                  // 틀린 것
            for (const TextCase& sample : texts)
            {
                const auto frame = Vision::ImageFile::Load(sample.m_file);            // 이미지
                if (!frame) continue;
                const auto area = sample.m_isDebuff ? Vision::BuffDetector::GetDebuffArea(frame->GetWidth(), frame->GetHeight())
                    : Vision::BuffDetector::GetBuffArea(frame->GetWidth(), frame->GetHeight());
                const auto icons = Vision::BuffDetector::FindIcons(*frame, area, sample.m_isDebuff);   // 아이콘들
                const auto nearest = std::ranges::min_element(icons, {}, [&sample](const Vision::PixelRect& icon) { return std::abs(icon.m_x - sample.m_x) + std::abs(icon.m_y - sample.m_y); });
                const auto text = nearest != icons.end() ? Vision::BuffDetector::ReadText(*frame, *nearest, sample.m_isDebuff) : std::nullopt;   // 글자
                if (text && *text == sample.m_expected) ++textPassed;
                else textFailures += std::format(" [{} ({}, {}): {} (정답 {})]", fileName(sample.m_file), sample.m_x, sample.m_y, text.value_or("없음"), sample.m_expected);
            }
            reporter.Check(textPassed == static_cast<int>(texts.size()), "버프 아이콘 아래 남은 시간 글자 (초 · 분 · 두 자리)",
                std::format("{}/{}{}", textPassed, texts.size(), textFailures));
        }

        // 설정 탭 부품 · 요소 투명도 · 프로그램 아이콘 (v1.9.3)
        void CheckOverlaySetup(Reporter& reporter)
        {
            // 값 막대: 10 ~ 100 · 5 단위, 가로 100 + 손잡이 여백
            constexpr double SLIDER_MIN{ 10.0 };                                           // 최솟값
            constexpr double SLIDER_MAX{ 100.0 };                                          // 최댓값
            constexpr double SLIDER_STEP{ 5.0 };                                           // 단위
            constexpr float SLIDER_LEFT{ 0.0f };                                           // 부품 왼쪽
            constexpr float SLIDER_RIGHT{ 114.0f };                                        // 부품 오른쪽 (손잡이 반지름 7 × 2 + 막대 100)
            double committed = 0.0;                                                        // 놓을 때 받은 값
            Views::UI::Slider slider{ SLIDER_MIN, SLIDER_MAX, SLIDER_STEP, nullptr, [&committed](double value) { committed = value; } };
            slider.SetBounds(Core::RectF{ SLIDER_LEFT, 0.0f, SLIDER_RIGHT, 32.0f });       // 위치
            const bool isEnds = slider.ValueFromX(-50.0f) == SLIDER_MIN && slider.ValueFromX(500.0f) == SLIDER_MAX;   // 범위 밖은 끝 값
            const bool isMiddle = slider.ValueFromX(7.0f + 50.0f) == 55.0;                 // 가운데 = 55
            const bool isStep = slider.ValueFromX(7.0f + 51.0f) == 55.0 && slider.ValueFromX(7.0f + 54.0f) == 60.0;   // 5 단위 반올림
            slider.SetValue(83.0);                                                         // 코드로 바꾸기 (85로 맞춤)
            const bool isNormalized = slider.GetValue() == 85.0;
            const bool isKey = slider.OnKeyDown(Core::KeyEvent{ Core::Key::KEY_RIGHT }) && slider.GetValue() == 90.0 && committed == 90.0;   // → 키 = 한 칸 + 저장
            reporter.Check(isEnds && isMiddle && isStep && isNormalized && isKey, "설정 탭 · 값 막대 (범위 · 5 단위 · 키 · 놓을 때 저장)");

            // 요소 투명도 (패널 전체, 10% ~ 100%)
            Views::CharacterPanel panel{ nullptr, nullptr, nullptr };                      // 아무 패널
            panel.SetAlpha(0.0f);                                                          // 너무 작음
            const bool isLow = std::abs(panel.GetAlpha() - 0.1f) < 0.001f;                 // 10%로
            panel.SetAlpha(2.0f);                                                          // 너무 큼
            const bool isHigh = std::abs(panel.GetAlpha() - 1.0f) < 0.001f;                // 100%로
            reporter.Check(isLow && isHigh, "설정 탭 · 요소 투명도 범위 (10% ~ 100%)");

            // 프로그램 아이콘 (exe 리소스 → 메뉴 로고 그림)
            constexpr int ICON_PIXELS{ 64 };                                               // 읽을 크기
            const auto icon = Views::MainWindow::LoadProgramIconImage(ICON_PIXELS);        // 아이콘 그림
            const bool hasOpaque = icon && std::ranges::any_of(std::views::iota(std::size_t{ 0 }, icon->m_pixels.size() / 4),
                [&icon](std::size_t index) { return icon->m_pixels[index * 4 + 3] != 0; }); // 보이는 픽셀이 있음
            reporter.Check(icon && icon->m_width == ICON_PIXELS && icon->m_height == ICON_PIXELS && hasOpaque, "프로그램 아이콘 (exe 리소스 64×64)");
        }

        // 미니 모드 패널: ◀ 처음 → 끝, ▶ 끝 → 처음 순환 + 안내 탭은 입력을 받지 않음 (창 없이 패널만)
        void CheckMiniToolPanel(Reporter& reporter)
        {
            constexpr float PANEL_WIDTH{ 1000.0f };          // 검사 패널 가로
            constexpr float PANEL_HEIGHT{ 640.0f };          // 검사 패널 세로
            constexpr float PREVIOUS_X{ 15.0f };             // ◀ 단추 안 X (안쪽 여백 10 + 5)
            constexpr float NEXT_X{ PANEL_WIDTH - 15.0f };   // ▶ 단추 안 X
            constexpr float SWITCHER_Y{ 40.0f };             // 탭 고르기 줄 안 Y (머리말 28 + 여백 5 + 7)
            constexpr std::size_t TOOL_COUNT{ 3 };           // 검사 탭 수
            constexpr std::size_t LAST_INDEX{ TOOL_COUNT - 1 };   // 마지막 탭

            std::array<Views::OverlayPlaceholderTool, TOOL_COUNT> tools;                   // 가짜 탭들 (안내 탭 재사용)
            const std::array<std::reference_wrapper<Core::ToolManager>, TOOL_COUNT> toolRefs{ tools[0], tools[1], tools[2] };   // 탭 목록
            std::vector<std::size_t> changes;                                              // 바뀐 탭 번호 기록
            Views::MiniToolPanel panel{ toolRefs, 0, [&changes](std::size_t index) { changes.push_back(index); } };   // 첫 탭부터
            panel.SetBounds(Core::RectF{ 0.0f, 0.0f, PANEL_WIDTH, PANEL_HEIGHT });         // 위치 · 크기

            const auto click = [&panel](float x, float y)                                  // 왼쪽 누르고 떼기
                {
                    (void)panel.HandleInput(Core::MouseButtonEvent{ x, y, Core::MouseButton::MOUSE_BUTTON_LEFT, true, 1 }, true);
                    (void)panel.HandleInput(Core::MouseButtonEvent{ x, y, Core::MouseButton::MOUSE_BUTTON_LEFT, false, 1 }, true);
                };
            click(PREVIOUS_X, SWITCHER_Y);                                                 // ◀ (처음 → 끝)
            const bool isWrappedBack = panel.GetToolIndex() == LAST_INDEX;                 // 끝으로 갔는지
            click(NEXT_X, SWITCHER_Y);                                                     // ▶ (끝 → 처음)
            const bool isWrappedForward = panel.GetToolIndex() == 0;                       // 처음으로 갔는지
            const bool isNotified = changes == std::vector<std::size_t>{ LAST_INDEX, 0 }; // 바꿀 때마다 알림
            const bool isPlaceholderPassive = !tools[0].HandleInput(Core::KeyEvent{ Core::Key::KEY_ENTER });   // 안내 탭은 입력을 안 받음
            reporter.Check(isWrappedBack && isWrappedForward && isNotified && isPlaceholderPassive, "인게임 오버레이 · 미니 모드 탭 순환",
                std::format("◀ {} · ▶ {} · 알림 {}개", isWrappedBack, isWrappedForward, changes.size()));
        }

        constexpr double MAX_SAFE_INTEGER{ 9007199254740991.0 };   // 2^53 - 1 (정밀하게 담기는 가장 큰 정수)
        constexpr double HUNDRED_MILLION{ 100000000.0 };           // 지수 표기로 안 바뀌어야 하는 큰 수
        constexpr double THREE{ 3.0 };                             // 소수점이 안 붙어야 하는 정수
        constexpr double ONE_TENTH{ 0.1 };                         // 0.1이 그대로 나와야 함
        constexpr std::size_t BAD_JSON_COUNT{ 7 };                 // 거부해야 할 입력 수

        // 이 글을 해석하면 runtime_error가 나는지
        [[nodiscard]] bool ThrowsOnParse(std::string_view text)
        {
            try
            {
                (void)Services::ParseJSONText(text);   // 해석 시도
            }
            catch (const std::runtime_error&)
            {
                return true;    // 기대한 예외
            }
            catch (...)
            {
                return false;   // 다른 예외는 불합격
            }
            return false;       // 예외 없음
        }

        // 숫자 하나를 쓴 글 (끝 개행 제외)
        [[nodiscard]] std::string WriteNumber(double value)
        {
            std::string text{ Services::WriteJSONText(Services::JSONValue::CreateNumber(value)) };   // 출력
            while (!text.empty() && text.back() == '\n') text.pop_back();                             // 끝 개행 제거
            return text;                                                                              // 결과
        }

        // 검사용 패널 (내용은 비움, 위치 계산만 확인)
        class DummyPanel final : public Views::OverlayPanel
        {
        public:
            DummyPanel() : OverlayPanel{ "dummy", L"검사", Core::SizeF{ DUMMY_PANEL_WIDTH, DUMMY_PANEL_HEIGHT }, true} {}   // 기본 크기 320 x 180

        protected:
            void RenderContent(Core::Renderer&, const Core::RectF&) override {}   // 그릴 내용 없음

        private:
            static constexpr float DUMMY_PANEL_WIDTH{ 320.0f };    // 검사 패널 가로
            static constexpr float DUMMY_PANEL_HEIGHT{ 180.0f };   // 검사 패널 세로
        };

        // ===== 오버레이 패널 사용자 위치 (작은 창에 끌려가도 원래 자리로 복귀) =====
        void CheckPanelUserBounds(Reporter& reporter)
        {
            const Core::RectF saved{ 855.0f, 677.0f, 1175.0f, 857.0f };        // 저장된 사용자 위치
            const Core::RectF smallArea{ 0.0f, 0.0f, 800.0f, 600.0f };         // 게임이 처음 띄우는 작은 창
            const Core::RectF bigArea{ 0.0f, 0.0f, 1920.0f, 1080.0f };         // 실제 게임 화면
            const Core::RectF pulled{ 480.0f, 420.0f, 800.0f, 600.0f };        // 작은 창 안으로 끌려온 자리

            DummyPanel panel;                                                   // 검사 패널
            panel.SetBounds(saved);                                             // 저장된 위치 불러오기
            panel.ClampInto(smallArea);                                         // 작은 창
            const bool isPulled = panel.GetBounds() == pulled && panel.GetUserBounds() == saved;   // 그리는 위치만 끌림
            panel.ClampInto(bigArea);                                           // 큰 창으로 복귀
            const bool isRestored = panel.GetBounds() == saved && panel.GetUserBounds() == saved;  // 원래 자리
            reporter.Check(isPulled && isRestored, "오버레이 패널 · 작은 창에 끌려도 사용자 위치 유지 (큰 창에서 원래 자리)",
                std::format("끌림 {} · 복귀 {}", isPulled, isRestored));

            const Core::RectF huge{ 0.0f, 0.0f, 900.0f, 700.0f };              // 영역보다 큰 패널
            DummyPanel big;                                                     // 큰 패널
            big.SetBounds(huge);                                                // 위치 지정
            big.ClampInto(smallArea);                                           // 영역에 맞춤
            reporter.Check(big.GetBounds() == smallArea && big.GetUserBounds() == huge, "오버레이 패널 · 영역보다 큰 패널은 줄여 그리고 사용자 크기 유지");

            DummyPanel empty;                                                   // 빈 영역 검사 패널
            empty.SetBounds(saved);                                             // 위치 지정
            empty.ClampInto(smallArea);                                         // 먼저 끌림
            empty.ClampInto(Core::RectF{});                                     // 빈 영역
            reporter.Check(empty.GetBounds() == empty.GetUserBounds() && empty.GetBounds() == saved, "오버레이 패널 · 빈 영역이면 사용자 위치 그대로");

            // 드래그: 누르기만 했다가 떼기 → 사용자 위치 유지
            constexpr float HEADER_X{ 150.0f };                                 // 머리말 위 가로
            constexpr float HEADER_Y{ 110.0f };                                 // 머리말 위 세로
            constexpr float OFFSCREEN_X{ 2050.0f };                             // 화면 밖 가로
            const Core::RectF start{ 100.0f, 100.0f, 420.0f, 280.0f };          // 시작 위치
            DummyPanel click;                                                   // 클릭 검사
            click.SetBounds(start);                                             // 위치 지정
            click.ClampInto(smallArea);                                         // 작은 창으로 끌림 (사용자 위치는 그대로여야 함)
            const Core::RectF visible{ click.GetBounds() };                     // 지금 보이는 위치
            (void)click.HandleInput(Core::MouseButtonEvent{ visible.m_left + HEADER_X, visible.m_top + HEADER_Y, Core::MouseButton::MOUSE_BUTTON_LEFT, true, 1 }, true);
            (void)click.HandleInput(Core::MouseButtonEvent{ visible.m_left + HEADER_X, visible.m_top + HEADER_Y, Core::MouseButton::MOUSE_BUTTON_LEFT, false, 1 }, true);
            reporter.Check(click.GetUserBounds() == start, "오버레이 패널 · 누르기만 하고 떼면 사용자 위치 유지");

            // 드래그: 화면 밖에 놓기 → 끌어온 자리가 새 사용자 위치
            DummyPanel drag;                                                    // 드래그 검사
            drag.SetBounds(start);                                              // 위치 지정
            drag.ClampInto(bigArea);                                            // 영역 기억
            (void)drag.HandleInput(Core::MouseButtonEvent{ HEADER_X, HEADER_Y, Core::MouseButton::MOUSE_BUTTON_LEFT, true, 1 }, true);
            (void)drag.HandleInput(Core::MouseMoveEvent{ OFFSCREEN_X, HEADER_Y }, true);
            (void)drag.HandleInput(Core::MouseButtonEvent{ OFFSCREEN_X, HEADER_Y, Core::MouseButton::MOUSE_BUTTON_LEFT, false, 1 }, true);
            reporter.Check(drag.GetUserBounds().m_right == bigArea.m_right && drag.GetUserBounds() == drag.GetBounds(), "오버레이 패널 · 화면 밖에 놓으면 끌어온 자리를 사용자 위치로",
                std::format("오른쪽 {}", drag.GetUserBounds().m_right));
        }

        // ===== API 키 정리 · 형식 =====
        void CheckAPIKeyNormalize(Reporter& reporter)
        {
            constexpr std::wstring_view KEY{ L"eyJhbGciOiJIUzI1NiJ9.eyJzdWIiOiJ0ZXN0In0.abc-_123" };   // 가짜 JWT 모양 (진짜 키 아님)
            const std::wstring key{ KEY };                                                                // 합치기용 복사본
            const auto IsSame = [&](std::wstring_view input) { return Views::NormalizeAPIKey(input) == key; };   // 정리 결과가 키와 같은지
            reporter.Check(IsSame(KEY) && Views::IsAPIKeyFormat(KEY), "API 키 · 올바른 키는 그대로 통과");                  // 변화 없음
            reporter.Check(IsSame(L"bearer " + key) && IsSame(L"Bearer " + key) && IsSame(L"BEARER" + key), "API 키 · 앞의 bearer 제거 (대소문자 무시)");   // 인증 방식 글자
            reporter.Check(IsSame(L"eyJhbGciOiJIUzI1NiJ9. eyJzdWIiOiJ0ZXN0In0 .abc-_123"), "API 키 · 가운데 공백 제거");     // 가운데 공백
            reporter.Check(IsSame(L"\u3000" + key + L"\u3000") && IsSame(L"\u00A0" + key + L"\u00A0"), "API 키 · 전각 공백 · NBSP 제거");   // 특수 공백
            reporter.Check(IsSame(L"\n" + key + L"\r\n") && IsSame(L"\t" + key + L"\t") && IsSame(L"  " + key + L"  "), "API 키 · 줄바꿈 · 탭 · 앞뒤 공백 제거");   // 공백류
            const std::array<std::wstring_view, 11> badKeys{ L"", L"abc", L"eyJhbGciOiJIUzI1NiJ9.eyJzdWIiOiJ0ZXN0In0", L"eyJhbGciOiJIUzI1NiJ9.eyJzdWIiOiJ0ZXN0In0.",
                L"eyJhbGciOiJIUzI1NiJ9..abc", L"abcdefg.eyJzdWIiOiJ0ZXN0In0.abc", L"eyJhbGciOiJ+.eyJzdWIiOiJ0ZXN0In0.abc",
                L"eyJhbGciOiJI/.eyJzdWIiOiJ0ZXN0In0.abc", L"eyJhbGciOiJI.eyJzdWIiOiJ0ZXN0In0.abc=", L"eyJhbGciOiJI.eyJzdWIiOiJ0ZXN0In0.한글",
                L"eyJ.eyJ.abc d" };                                                                          // 거절해야 하는 모양들
            const bool allRejected{ std::ranges::none_of(badKeys, [](std::wstring_view bad) { return Views::IsAPIKeyFormat(bad); }) };   // 모두 거절
            reporter.Check(allRejected, "API 키 · 잘못된 모양 거절 (빈 값 · 점 수 · 빈 조각 · 시작 · 허용 안 된 글자)");   // 형식 검사
        }

        // ===== 입력칸 붙여넣기 검사용 가짜 운영체제 (클립보드만 진짜처럼 동작) =====
        class FakeClipboardPlatform final : public Platform
        {
        public:
            explicit FakeClipboardPlatform(std::wstring clipboardText) : m_clipboardText{ std::move(clipboardText) } {}   // 붙여 넣을 글자
            [[nodiscard]] std::wstring GetClipboardText() override { return m_clipboardText; }                         // 클립보드 읽기
            bool SetClipboardText(std::wstring_view text) override { m_clipboardText = std::wstring{ text }; return true; }   // 클립보드 쓰기
            void SetCursor(CursorShape) override {}                                      // 사용 안 함
            void SetIMEEnabled(bool) override {}                                         // 사용 안 함
            void SetIMEPosition(const RectF&) override {}                                // 사용 안 함
            void CancelComposition() override {}                                         // 사용 안 함
            [[nodiscard]] bool OpenURL(std::wstring_view) override { return false; }     // 사용 안 함
            [[nodiscard]] bool IsWindowShown() const override { return true; }           // 사용 안 함
            void RestoreWindow() override {}                                             // 사용 안 함
            void ShowTrayBalloon(std::wstring_view, std::wstring_view, NoticeKind) override {}   // 사용 안 함
            void SetTrayTooltip(std::wstring_view) override {}                           // 사용 안 함
        private:
            std::wstring m_clipboardText;   // 가짜 클립보드
        };

        // ===== 입력칸 붙여넣기 (칸 전체 바꾸기 옵션) =====
        void CheckTextBoxPaste(Reporter& reporter)
        {
            constexpr std::size_t PASTE_TEST_MAX_LENGTH{ 64 };   // 입력칸 길이 제한 (넉넉히)
            const std::wstring oldKey{ L"OLDKEY" };   // 칸에 있던 옛 글자
            const std::wstring newKey{ L"NEW" };      // 붙여 넣을 새 글자
            FakeClipboardPlatform platform{ newKey };   // 가짜 클립보드
            const auto PasteAfterHome = [&](bool isReplacingAll) -> std::wstring   // 커서를 맨 앞에 두고 Ctrl+V 한 결과
            {
                Views::UI::TextBox box{ platform, L"" };                                   // 입력칸
                box.SetMaxLength(PASTE_TEST_MAX_LENGTH);                                   // 길이 제한 넉넉히
                box.SetPasteReplacesAll(isReplacingAll);                                   // 옵션
                box.SetText(oldKey);                                                       // 옛 글자 (커서는 끝)
                (void)box.OnKeyDown(Core::KeyEvent{ Core::Key::KEY_HOME, false, false, false });   // 커서를 맨 앞으로 (선택 없음)
                (void)box.OnKeyDown(Core::KeyEvent{ Core::Key::KEY_V, true, false, false });       // Ctrl+V
                return box.GetText();                                                      // 결과
            };
            const std::wstring replaced{ PasteAfterHome(true) };    // 옵션 켬
            const std::wstring inserted{ PasteAfterHome(false) };   // 옵션 끔
            reporter.Check(replaced == newKey, "입력칸 붙여넣기 · 칸 전체 바꾸기 켜면 옛 글자가 사라짐", Core::TextEncoding::WideToUTF8(replaced));   // 통째로 교체
            reporter.Check(inserted == newKey + oldKey, "입력칸 붙여넣기 · 끄면 커서 위치에 끼워 넣음", Core::TextEncoding::WideToUTF8(inserted));   // 기존 동작 유지
        }

        // ===== 마력 주입 계산기 배치 검사용 가짜 렌더러 (그리지 않고 영역 · 글자만 기록) =====
        class LayoutProbeRenderer final : public Core::Renderer   // 영역 기록용 렌더러
        {
        public:   // 공개 영역
            // 그리기 한 번의 기록
            struct Mark   // 기록 한 건
            {
                Core::RectF m_rect;       // 그린 영역
                std::wstring m_text;      // 글자 (도형이면 빈 글자)
                bool m_isRounded{};       // 둥근 사각형 채우기인지 (카드 찾기용)
                [[nodiscard]] bool IsSame(const Mark& other) const noexcept   // 같은 그리기인지
                {
                    return m_rect == other.m_rect && m_text == other.m_text && m_isRounded == other.m_isRounded;   // 영역 · 글자 · 종류
                }
            };

            [[nodiscard]] float GetWidth() const noexcept override { return PROBE_SIZE; }    // 화면 너비 (넉넉히)
            [[nodiscard]] float GetHeight() const noexcept override { return PROBE_SIZE; }   // 화면 높이 (넉넉히)
            void Clear(const Core::Color&) override {}                                       // 사용 안 함
            void FillRect(const Core::RectF& rect, const Core::Color&) override { Add(rect); }          // 사각형 채우기
            void DrawRect(const Core::RectF& rect, const Core::Color&, float) override { Add(rect); }   // 사각형 테두리
            void FillRoundedRect(const Core::RectF& rect, float, const Core::Color&) override { m_marks.push_back(Mark{ rect, {}, true }); }   // 둥근 사각형 (카드 후보)
            void DrawRoundedRect(const Core::RectF& rect, float, const Core::Color&, float) override { Add(rect); }   // 둥근 테두리
            void DrawLine(float startX, float startY, float endX, float endY, const Core::Color&, float) override     // 선 (방향은 뒤집힘으로 보지 않음)
            {
                Add(Core::RectF{ std::min(startX, endX), std::min(startY, endY), std::max(startX, endX), std::max(startY, endY) });   // 선을 감싸는 영역
            }
            void DrawDashedLine(float startX, float startY, float endX, float endY, const Core::Color& color, float strokeWidth) override   // 점선
            {
                DrawLine(startX, startY, endX, endY, color, strokeWidth);   // 선과 같게 기록
            }
            void FillEllipse(const Core::PointF& center, float radiusX, float radiusY, const Core::Color&) override { AddEllipse(center, radiusX, radiusY); }          // 원 채우기
            void DrawEllipse(const Core::PointF& center, float radiusX, float radiusY, const Core::Color&, float) override { AddEllipse(center, radiusX, radiusY); }   // 원 테두리
            void DrawCurve(const Core::PointF&, std::span<const Core::BezierSegment>, const Core::Color&, float) override {}   // 사용 안 함
            void FillCurveArea(const Core::PointF&, std::span<const Core::BezierSegment>, float, float, const Core::Color&, const Core::Color&) override {}   // 사용 안 함
            void DrawString(std::wstring_view text, const Core::RectF& rect, const Core::Color&, const Core::TextStyle&) override { m_marks.push_back(Mark{ rect, std::wstring{ text }, false }); }   // 글자
            [[nodiscard]] Core::SizeF MeasureString(std::wstring_view text, const Core::TextStyle&, float) override   // 글자 크기 (어림)
            {
                return Core::SizeF{ PROBE_CHARACTER_WIDTH * static_cast<float>(text.size()), PROBE_LINE_HEIGHT };   // 글자 수 × 고정 폭
            }
            [[nodiscard]] std::vector<float> MeasureCaretPositions(std::wstring_view text, const Core::TextStyle&) override   // 커서 위치 (어림)
            {
                std::vector<float> positions(text.size() + 1);   // 글자 경계 수
                for (std::size_t index{}; index < positions.size(); ++index) positions[index] = PROBE_CHARACTER_WIDTH * static_cast<float>(index);   // 고정 폭
                return positions;   // 경계 목록
            }
            void DrawImage(const Core::ImageData&, const Core::RectF& rect, float) override { Add(rect); }   // 그림
            void PushClip(const Core::RectF&) override {}   // 사용 안 함 (잘리기 전 영역을 검사)
            void PopClip() override {}                      // 사용 안 함
            void PushOpacity(float) override {}             // 사용 안 함
            void PopOpacity() override {}                   // 사용 안 함

            std::vector<Mark> m_marks;   // 그리기 기록

        private:   // 내부 영역
            static constexpr float PROBE_SIZE{ 4000.0f };            // 가짜 화면 크기
            static constexpr float PROBE_CHARACTER_WIDTH{ 7.0f };    // 글자 하나 폭 (어림)
            static constexpr float PROBE_LINE_HEIGHT{ 16.0f };       // 글자 높이 (어림)
            void Add(const Core::RectF& rect) { m_marks.push_back(Mark{ rect, {}, false }); }   // 도형 기록
            void AddEllipse(const Core::PointF& center, float radiusX, float radiusY)          // 원을 감싸는 영역 기록
            {
                Add(Core::RectF{ center.m_x - radiusX, center.m_y - radiusY, center.m_x + radiusX, center.m_y + radiusY });   // 영역
            }
        };

        // ===== 마력 주입 계산기 배치 (본문 폭 · 높이별 넘침, 두 단 · 쌓기, 휠 스크롤) =====
        void CheckInfusionLayout(Reporter& reporter)   // 배치 검사 본체
        {
            using Mark = LayoutProbeRenderer::Mark;                        // 그리기 기록
            constexpr float CONTENT_LEFT{ 188.0f };                        // 본문 왼쪽 (왼쪽 메뉴 뒤)
            constexpr float CONTENT_TOP{ 140.0f };                         // 본문 위 (머리말 뒤)
            constexpr float EDGE_TOLERANCE{ 0.5f };                        // 소수 계산 허용 오차
            constexpr float PAGE_EDGE{ 16.0f };                            // 화면 가장자리 여백
            constexpr float FAR_NOTCHES{ 1000.0f };                        // 끝까지 굴리는 휠 칸 수
            constexpr float PROBE_INSET{ 2.0f };                           // 부품이 없는 여백 안 좌표
            constexpr std::size_t PHASE_ROWS{ 11 };                        // 위상 표 행 수 (구간 10 + 합계)
            constexpr std::size_t COST_ROWS{ 22 };                         // 비용 표 행 수
            constexpr std::size_t VALUE_ROWS{ 9 };                         // 수치 표 행 수
            constexpr std::size_t PART_ROWS{ 11 };                         // 부위 표 행 수 (부위 8 + 합계 3)
            constexpr std::size_t CARD_COUNT{ 9 };                         // 입력 1 + 통계 5 + 표 3
            constexpr float PHASE_CARD_NEEDED{ 579.0f };                   // 위상 카드에 필요한 너비 (열 합 547 + 여백 32)
            constexpr float PART_CARD_NEEDED{ 924.0f };                    // 부위 카드에 필요한 너비 (892 + 32)
            constexpr float COST_CARD_NEEDED{ 429.0f };                    // 비용 카드에 필요한 너비 (수동)
            constexpr float COST_GROUP_CARD_NEEDED{ 471.0f };              // 비용 카드에 필요한 너비 (캐릭터)
            constexpr float VALUE_CARD_NEEDED{ 433.0f };                   // 수치 카드에 필요한 너비
            constexpr std::array<float, 4> WIDTHS{ 976.0f, 1100.0f, 1324.0f, 1440.0f };   // 본문 폭
            constexpr std::array<float, 3> HEIGHTS{ 500.0f, 900.0f, 1300.0f };            // 본문 높이
            constexpr std::wstring_view PHASE_CARD_TITLE{ L"위상 구간" };     // 첫 카드 제목 (수동)
            constexpr std::wstring_view PART_CARD_TITLE{ L"시험 부위" };      // 첫 카드 제목 (캐릭터)
            constexpr std::wstring_view COST_CARD_TITLE{ L"비용 · 기간" };    // 비용 카드 제목
            constexpr std::wstring_view VALUE_CARD_TITLE{ L"시험 수치" };     // 수치 카드 제목
            constexpr std::wstring_view PRICE_SAMPLE{ L"시험 시세" };         // 입력 카드 마지막 줄 글자
            constexpr std::wstring_view LAST_MAIN{ L"끝행-첫표" };            // 첫 표 마지막 행
            constexpr std::wstring_view LAST_COST{ L"끝행-비용" };            // 비용 표 마지막 행
            constexpr std::wstring_view LAST_VALUE{ L"끝행-수치" };           // 수치 표 마지막 행

            bool isInside{ true };      // 좌우가 본문 안 · 뒤집힘 없음
            bool isCards{ true };       // 카드 수 · 겹침 · 필요한 너비
            bool isColumns{ true };     // 두 단 · 쌓기
            bool isScroll{ true };      // 휠 스크롤
            bool isRows{ true };        // 표 마지막 행까지 보임
            std::string insideDetail, cardDetail, columnDetail, scrollDetail, rowDetail;   // 처음 어긋난 곳
            int scrolledCases{};        // 스크롤이 생긴 경우 수
            const auto fail{ [](bool& isPassed, std::string& detail, std::string text) { if (isPassed) detail = std::move(text); isPassed = false; } };   // 처음 실패만 기록

            FakeClipboardPlatform platform{ L"" };   // 가짜 운영체제
            const std::array<std::wstring, Views::INFUSION_KIND_BOX_COUNT> kindNames{ L"스킬 위력", L"스킬 피해", L"기본 공격력", L"힘민지", L"최대 마나", L"물리 방어력", L"마법 방어력" };   // 종류 이름
            const std::array<std::wstring, Views::INFUSION_SUPPORT_BOX_COUNT> supportNames{ L"스킬 위력 지원", L"스킬 피해 지원" };   // 지원 이름

            for (const bool isCharacter : { false, true })   // 수동 · 캐릭터
            {
                for (const float width : WIDTHS)             // 본문 폭마다
                {
                    for (const float height : HEIGHTS)       // 본문 높이마다
                    {
                        const std::string where{ std::format("{} {:.0f}x{:.0f}", isCharacter ? "캐릭터" : "수동", width, height) };   // 경우 이름
                        Views::InfusionCalculatorView view{ platform, kindNames, supportNames };   // 화면
                        std::vector<Views::InfusionPhaseRow> phaseRows(PHASE_ROWS);   // 위상 행
                        std::vector<Views::InfusionCostRow> costRows(COST_ROWS);      // 비용 행
                        std::vector<Views::InfusionValueRow> valueRows(VALUE_ROWS);   // 수치 행
                        std::vector<Views::InfusionPartRow> partRows(PART_ROWS);      // 부위 행
                        phaseRows.back().m_step = LAST_MAIN;      // 마지막 행 표시
                        partRows.back().m_name = LAST_MAIN;       // 마지막 행 표시
                        costRows.back().m_name = LAST_COST;       // 마지막 행 표시
                        valueRows.back().m_name = LAST_VALUE;     // 마지막 행 표시
                        view.SetCharacterMode(isCharacter, isCharacter);   // 모드
                        view.ShowPhaseRows(phaseRows, L"위상 안내");       // 위상 표
                        view.ShowPartRows(partRows, std::wstring{ PART_CARD_TITLE }, L"부위 안내");   // 부위 표
                        view.ShowCostRows(costRows, isCharacter ? std::vector<std::wstring>{ L"보구", L"장신구", L"합계" } : std::vector<std::wstring>{ L"부위당", L"합계" }, L"비용 안내");   // 비용 표
                        view.ShowValueRows(valueRows, std::wstring{ VALUE_CARD_TITLE }, L"1줄 합", L"수치 안내");   // 수치 표
                        view.SetPriceText(std::wstring{ PRICE_SAMPLE }, false);   // 시세 줄

                        const Core::RectF area{ CONTENT_LEFT, CONTENT_TOP, CONTENT_LEFT + width, CONTENT_TOP + height };   // 본문
                        const auto draw{ [&view, &area] { LayoutProbeRenderer renderer; view.Render(renderer, area); return std::move(renderer.m_marks); } };   // 한 번 그리기
                        const auto wheel{ [&view](float x, float y, float notches) { return view.HandleInput(Core::InputEvent{ Core::MouseWheelEvent{ x, y, notches } }); } };   // 휠
                        const auto isSameDraw{ [](const std::vector<Mark>& first, const std::vector<Mark>& second) {   // 같은 화면인지
                            return std::ranges::equal(first, second, [](const Mark& left, const Mark& right) { return left.IsSame(right); }); } };   // 기록을 하나씩 비교
                        // 화면 스크롤 막대(본문 여백 안의 아주 좁은 둥근 사각형)는 내용이 아니라서 아래 끝 · 카드에서 뺌
                        const auto isThumb{ [](const Mark& mark) { return mark.m_isRounded && mark.m_rect.m_right - mark.m_rect.m_left < PAGE_EDGE * 0.5f; } };   // 스크롤 막대인지
                        const auto getBottom{ [&isThumb](const std::vector<Mark>& marks) { float bottom{}; for (const Mark& mark : marks) if (!isThumb(mark)) bottom = std::max(bottom, mark.m_rect.m_bottom); return bottom; } };   // 내용의 아래 끝
                        const auto findText{ [](const std::vector<Mark>& marks, std::wstring_view text) -> const Mark* {   // 글자 찾기
                            const auto found{ std::ranges::find(marks, text, &Mark::m_text) };   // 같은 글자 검색
                            return found == marks.end() ? nullptr : &*found; } };   // 없으면 nullptr
                        // 카드 = 통계 카드 높이 이상인 둥근 사각형
                        const auto getCards{ [&isThumb](const std::vector<Mark>& marks) {   // 카드만 고르기
                            std::vector<Core::RectF> cards;   // 카드 목록
                            for (const Mark& mark : marks) if (mark.m_isRounded && !isThumb(mark) && mark.m_rect.m_bottom - mark.m_rect.m_top >= Views::PageLayout::STAT_CARD_HEIGHT) cards.push_back(mark.m_rect);   // 높은 것만
                            return cards; } };   // 카드 목록 반환
                        const auto checkInside{ [&](const std::vector<Mark>& marks, std::string_view moment) {   // 좌우 · 뒤집힘
                            for (const Mark& mark : marks)   // 기록마다
                            {
                                const Core::RectF& rect{ mark.m_rect };   // 영역
                                if (rect.m_left >= area.m_left - EDGE_TOLERANCE && rect.m_right <= area.m_right + EDGE_TOLERANCE && rect.m_left <= rect.m_right + EDGE_TOLERANCE   // 본문 좌우 안 · 뒤집힘 없음
                                    && rect.m_top <= rect.m_bottom + EDGE_TOLERANCE) continue;   // 정상
                                fail(isInside, insideDetail, std::format("{} {} · {:.1f},{:.1f},{:.1f},{:.1f} '{}'", where, moment, rect.m_left, rect.m_top, rect.m_right, rect.m_bottom,   // 처음 벗어난 것 기록
                                    Core::TextEncoding::WideToUTF8(mark.m_text)));   // 벗어난 것
                            }
                        } };

                        const std::vector<Mark> first{ draw() };   // 처음 화면
                        checkInside(first, "처음");   // 처음 화면 좌우 검사

                        // 카드 9장 · 서로 겹치지 않음 · 표 카드는 필요한 너비 이상
                        const std::vector<Core::RectF> cards{ getCards(first) };   // 카드
                        bool isApart{ cards.size() == CARD_COUNT };   // 카드 수
                        for (std::size_t one{}; one < cards.size(); ++one)   // 카드 하나씩
                        {
                            for (std::size_t two{ one + 1 }; two < cards.size(); ++two)   // 나머지 카드와 비교
                            {
                                const bool isOverlap{ cards[one].m_left < cards[two].m_right - EDGE_TOLERANCE && cards[two].m_left < cards[one].m_right - EDGE_TOLERANCE   // 두 카드 영역이 겹치는지
                                    && cards[one].m_top < cards[two].m_bottom - EDGE_TOLERANCE && cards[two].m_top < cards[one].m_bottom - EDGE_TOLERANCE };   // 겹침
                                isApart = isApart && !isOverlap;   // 겹치면 실패
                            }
                        }
                        const auto findCard{ [&](std::wstring_view title) -> std::optional<Core::RectF> {   // 제목 글자가 든 카드
                            const Mark* mark{ findText(first, title) };   // 제목 글자 위치
                            if (mark == nullptr) return std::nullopt;   // 제목이 없으면 카드 없음
                            for (const Core::RectF& card : cards) if (card.m_left < mark->m_rect.m_left && mark->m_rect.m_left < card.m_right && card.m_top <= mark->m_rect.m_top && mark->m_rect.m_top < card.m_bottom) return card;   // 제목이 든 카드 검색
                            return std::nullopt; } };   // 못 찾음
                        const std::optional<Core::RectF> mainCard{ findCard(isCharacter ? PART_CARD_TITLE : PHASE_CARD_TITLE) };   // 첫 카드
                        const std::optional<Core::RectF> costCard{ findCard(COST_CARD_TITLE) };     // 비용 카드
                        const std::optional<Core::RectF> valueCard{ findCard(VALUE_CARD_TITLE) };   // 수치 카드
                        if (!mainCard || !costCard || !valueCard) { fail(isCards, cardDetail, where + " 표 카드 없음"); continue; }   // 카드 못 찾음
                        const float mainNeeded{ isCharacter ? PART_CARD_NEEDED : PHASE_CARD_NEEDED };          // 첫 카드 필요 너비
                        const float costNeeded{ isCharacter ? COST_GROUP_CARD_NEEDED : COST_CARD_NEEDED };     // 비용 카드 필요 너비
                        if (!isApart || mainCard->m_right - mainCard->m_left < mainNeeded - EDGE_TOLERANCE || costCard->m_right - costCard->m_left < costNeeded - EDGE_TOLERANCE   // 겹침 · 표 카드 너비
                            || valueCard->m_right - valueCard->m_left < VALUE_CARD_NEEDED - EDGE_TOLERANCE)   // 수치 카드 너비
                        {
                            fail(isCards, cardDetail, std::format("{} 카드 {}장 · 겹침 없음 {} · 너비 {:.0f}/{:.0f}/{:.0f}", where, cards.size(), isApart,   // 처음 실패 기록
                                mainCard->m_right - mainCard->m_left, costCard->m_right - costCard->m_left, valueCard->m_right - valueCard->m_left));   // 세 카드 너비
                        }

                        // 두 단: 비용이 첫 카드 오른쪽에 나란히, 수치는 첫 카드 아래 / 쌓기: 첫 카드 아래에 비용 | 수치
                        const bool isTwoColumns{ costCard->m_left >= mainCard->m_right && std::abs(costCard->m_top - mainCard->m_top) < EDGE_TOLERANCE   // 두 단 조건
                            && valueCard->m_top >= mainCard->m_bottom && std::abs(valueCard->m_left - mainCard->m_left) < EDGE_TOLERANCE };   // 수치는 첫 카드 아래 같은 왼쪽
                        const bool isStacked{ costCard->m_top >= mainCard->m_bottom && std::abs(valueCard->m_top - costCard->m_top) < EDGE_TOLERANCE && valueCard->m_left >= costCard->m_right   // 쌓기 조건
                            && std::abs(mainCard->m_right - valueCard->m_right) < EDGE_TOLERANCE };   // 오른쪽 끝 맞춤
                        const bool isWideExpected{ isCharacter ? width >= WIDTHS.back() : width > WIDTHS.front() };   // 수동 = 1100부터, 캐릭터 = 1440만 두 단
                        if (isWideExpected ? !isTwoColumns : !isStacked) fail(isColumns, columnDetail, std::format("{} 두 단 {} · 쌓기 {}", where, isTwoColumns, isStacked));   // 기대한 배치가 아니면 기록

                        // 휠: 끝까지 → 더 → 처음으로
                        const float contentBottom{ getBottom(first) };   // 처음 화면의 아래 끝
                        const bool isOverflow{ contentBottom > area.m_bottom - PAGE_EDGE + EDGE_TOLERANCE };   // 창보다 긴지
                        const float probeX{ area.m_left + PROBE_INSET };   // 여백 좌표
                        const float probeY{ area.m_top + PROBE_INSET };   // 여백 세로 좌표
                        const bool isDownHandled{ wheel(probeX, probeY, -FAR_NOTCHES) };   // 끝까지 내리기
                        const std::vector<Mark> end{ draw() };   // 끝 화면
                        checkInside(end, "끝");   // 끝 화면도 좌우 검사
                        (void)wheel(probeX, probeY, -FAR_NOTCHES);   // 더 내리기
                        const std::vector<Mark> more{ draw() };   // 더 내린 화면
                        const bool isUpHandled{ wheel(probeX, probeY, FAR_NOTCHES) };   // 다시 올리기
                        const std::vector<Mark> back{ draw() };   // 올린 화면
                        const float endBottom{ getBottom(end) };   // 끝 화면 아래 끝
                        const bool isWheelOk{ isDownHandled == isOverflow && isUpHandled == isOverflow && isSameDraw(end, more) && isSameDraw(first, back)   // 휠 동작이 기대와 같은지
                            && (isOverflow ? std::abs(endBottom - (area.m_bottom - PAGE_EDGE)) < EDGE_TOLERANCE : isSameDraw(first, end)) };   // 넘치면 마지막 카드가 여백 위, 아니면 변화 없음
                        if (!isWheelOk)   // 휠 동작이 어긋남
                        {
                            fail(isScroll, scrollDetail, std::format("{} 넘침 {} · 내림 {} · 올림 {} · 끝 아래 {:.1f} (본문 {:.1f}) · 더 내려도 같음 {} · 처음 복귀 {}", where, isOverflow, isDownHandled, isUpHandled,   // 처음 실패 기록
                                endBottom, area.m_bottom, isSameDraw(end, more), isSameDraw(first, back)));   // 실제 값
                        }
                        if (isOverflow) ++scrolledCases;   // 넘친 경우만

                        // 표 위에서 굴려도 화면이 움직임 (표는 행이 다 보여서 휠을 넘겨야 함)
                        if (isOverflow)   // 넘친 경우만
                        {
                            const float gridX{ (mainCard->m_left + mainCard->m_right) * 0.5f };   // 첫 표 가운데
                            const float gridY{ mainCard->m_top + Views::PageLayout::STAT_CARD_HEIGHT + Views::PageLayout::CARD_PADDING };   // 머리글 행 아래
                            if (gridY < area.m_bottom)   // 표가 화면 안에 보일 때
                            {
                                const bool isGridHandled{ wheel(gridX, gridY, -1.0f) };   // 표 위에서 한 칸 내리기
                                const std::vector<Mark> moved{ draw() };   // 움직인 화면
                                if (!isGridHandled || isSameDraw(first, moved)) fail(isScroll, scrollDetail, where + " 첫 표 위 휠이 화면을 못 움직임");   // 안 움직이면 기록
                                (void)wheel(probeX, probeY, FAR_NOTCHES);   // 맨 위로 되돌리기
                                (void)draw();   // 다시 배치
                            }
                        }

                        // 표 마지막 행이 모두 그려짐 (카드 높이가 행 수에 맞음) · 시세 줄은 입력 카드 안
                        const Mark* price{ findText(first, PRICE_SAMPLE) };   // 시세 글자
                        const bool isPriceInside{ price != nullptr && !cards.empty() && price->m_rect.m_bottom <= cards.front().m_bottom + EDGE_TOLERANCE };   // 입력 카드 안인지
                        const auto isLastInside{ [&](std::wstring_view text, const Core::RectF& card) {   // 마지막 행이 카드 안인지
                            const Mark* mark{ findText(first, text) };   // 행 글자 위치
                            return mark != nullptr && mark->m_rect.m_bottom <= card.m_bottom + EDGE_TOLERANCE; } };   // 그려졌고 카드 안
                        if (!isPriceInside || !isLastInside(LAST_MAIN, *mainCard) || !isLastInside(LAST_COST, *costCard) || !isLastInside(LAST_VALUE, *valueCard))   // 하나라도 벗어나면
                        {
                            fail(isRows, rowDetail, std::format("{} 시세 {} · 첫 표 {} · 비용 {} · 수치 {}", where, isPriceInside, isLastInside(LAST_MAIN, *mainCard),   // 처음 실패 기록
                                isLastInside(LAST_COST, *costCard), isLastInside(LAST_VALUE, *valueCard)));   // 실제 값
                        }
                    }
                }
            }
            reporter.Check(isInside, "마력 주입 배치 · 폭 976/1100/1324/1440 × 높이 500/900/1300 · 수동 · 캐릭터 (좌우 안 넘침 · 안 뒤집힘)", insideDetail);   // 결과 기록
            reporter.Check(isCards, "마력 주입 배치 · 카드 9장 안 겹침 · 표 카드는 열 너비 합 이상", cardDetail);   // 결과 기록
            reporter.Check(isColumns, "마력 주입 배치 · 두 단(1440, 수동은 1100부터) / 쌓기(976, 캐릭터는 1324까지)", columnDetail);   // 결과 기록
            reporter.Check(isScroll && scrolledCases > 0, "마력 주입 배치 · 휠 (끝에서 마지막 카드가 본문 안 · 더 내려도 멈춤 · 올리면 처음 · 표 위에서도 동작)",   // 결과 기록
                scrollDetail.empty() ? std::format("스크롤 생긴 경우 {}", scrolledCases) : scrollDetail);   // 실패 내용 또는 경우 수
            reporter.Check(isRows, "마력 주입 배치 · 표 마지막 행 · 시세 줄이 카드 안에 그려짐", rowDetail);   // 결과 기록
        }

        // ===== API 키 오류 문구 (401 서버 설명) =====
        void CheckAPIKeyErrorMessage(Reporter& reporter)
        {
            constexpr std::string_view BASE_MESSAGE{ "API 키가 유효하지 않아요!, 키를 확인해 주세요!" };   // 예전 문구 그대로
            constexpr std::string_view DETAIL_LABEL{ "서버 설명: " };                                    // 서버 설명 앞 글자
            constexpr std::string_view SAMPLE_DETAIL{ "Authorization has been denied for this request." };   // 실제 서버 응답 예
            constexpr std::string_view NO_DETAIL{ "없음 (HTTP 401)" };                                   // 이유가 없을 때
            const std::string plain{ APIKeyInvalidException{}.what() };                                  // 기본 생성자 문구
            reporter.Check(plain == BASE_MESSAGE, "API 키 오류 · 기본 생성자는 예전 문구 그대로", plain);   // 변화 없음
            const std::string withDetail{ APIKeyInvalidException{ std::string{ SAMPLE_DETAIL } }.what() };   // 설명 있는 문구
            reporter.Check(withDetail.starts_with(BASE_MESSAGE) && withDetail.contains(std::format("{}{}", DETAIL_LABEL, SAMPLE_DETAIL)),
                "API 키 오류 · 서버 설명이 문구에 붙음", withDetail);                                       // 설명 포함
            const std::string emptyDetail{ APIKeyInvalidException{ std::string{} }.what() };             // 빈 설명 문구
            reporter.Check(emptyDetail.contains(std::format("{}{}", DETAIL_LABEL, NO_DETAIL)), "API 키 오류 · 설명이 비면 '없음 (HTTP 401)'", emptyDetail);   // 빈 값 대체
        }

        // ===== JSON 해석 · 출력 =====
        void CheckJSON(Reporter& reporter)
        {
            // 왕복: 해석 → 출력
            const std::string expectedRoundTrip{ "{\n  \"이름\": \"한글\",\n  \"b\": [\n    1,\n    2.5,\n    -3\n  ],\n  \"c\": {},\n  \"d\": [],\n  \"e\": null,\n  \"f\": true\n}\n" };   // 기대 출력
            const std::string roundTrip{ Services::WriteJSONText(Services::ParseJSONText(R"({"이름":"한글","b":[1,2.5,-3],"c":{},"d":[],"e":null,"f":true})")) };   // 실제 출력
            reporter.Check(roundTrip == expectedRoundTrip, "JSON 왕복 (해석 → 출력)", roundTrip == expectedRoundTrip ? std::string{} : roundTrip);

            // 키 순서 유지
            const Services::JSONValue ordered{ Services::ParseJSONText(R"({"z":1,"a":2,"m":3})") };   // 순서 섞인 키
            reporter.Check(ordered.GetKeys() == std::vector<std::string>{ "z", "a", "m" }, "JSON 키 순서 유지");

            // 숫자
            reporter.Check(Services::ParseJSONText("9007199254740991").GetNumber() == MAX_SAFE_INTEGER, "JSON 큰 정수 9007199254740991");
            reporter.Check(WriteNumber(ONE_TENTH) == "0.1", "JSON 숫자 0.1 출력", WriteNumber(ONE_TENTH));
            reporter.Check(WriteNumber(HUNDRED_MILLION) == "100000000", "JSON 숫자 1억 출력", WriteNumber(HUNDRED_MILLION));
            reporter.Check(WriteNumber(THREE) == "3", "JSON 숫자 3.0 → 3 출력", WriteNumber(THREE));

            // 잘못된 입력은 runtime_error
            const std::array<std::pair<std::string_view, std::string_view>, BAD_JSON_COUNT> badInputs{ {
                { "\xEF\xBB\xBF{}", "BOM" }, { R"({"a":1,})", "객체 끝 쉼표" }, { "[1,]", "배열 끝 쉼표" },
                { "// c\n{}", "주석" }, { R"({"a":1} x)", "뒤따르는 글" }, { "", "빈 문자열" }, { "1e400", "범위 초과 수" } } };   // 거부해야 할 입력
            for (const auto& [text, label] : badInputs)
                reporter.Check(ThrowsOnParse(text), std::format("JSON 오류 입력 거부 ({})", label));   // 입력마다 한 항목

            // 이스케이프
            reporter.Check(Services::ParseJSONText(R"("A😀")").GetString() == "A\xF0\x9F\x98\x80", "JSON \\u 이스케이프 (서로게이트 쌍)");
            const std::string escaped{ Services::WriteJSONText(Services::JSONValue::CreateString("\"\\\n")) };   // 따옴표 · 역슬래시 · 줄바꿈
            reporter.Check(escaped == "\"\\\"\\\\\\n\"\n", "JSON 문자열 이스케이프 출력", escaped);
        }

        // ===== 매니저 헤드리스 생성 · 주입 · 안 보는 탭 갱신 =====
        // 갱신 횟수만 세는 테스트용 탭 (UpdateBackground 기본 구현이 Update를 부르는지 확인)
        class CountingTool final : public ToolManager
        {
        public:
            [[nodiscard]] std::wstring_view GetTabTitle() const noexcept override { return L"test"; }   // 탭 이름
            void Initialize(ToolContext&) override {}                                                    // 할 일 없음
            void Shutdown() override {}                                                                  // 할 일 없음
            void OnActivated() override {}                                                               // 할 일 없음
            void OnDeactivated() override {}                                                             // 할 일 없음
            void Update(double) override { ++m_updateCount; }                                            // 호출 횟수 세기
            void Render(Renderer&, const RectF&) override {}                                             // 그리지 않음
            [[nodiscard]] bool HandleInput(const InputEvent&) override { return false; }                 // 입력 안 먹음
            [[nodiscard]] CursorShape GetCursor() const noexcept override { return CursorShape{}; }     // 기본 커서
            int m_updateCount{};   // Update 호출 횟수
        };

        // 탭 매니저를 Initialize 없이 만들어 두 갱신을 불러도 예외가 없는지
        template <typename Manager>
        void CheckHeadlessTab(Reporter& reporter, std::string_view name)
        {
            constexpr double HEADLESS_DELTA_SECONDS{ 0.1 };   // 가짜 프레임 시간
            try
            {
                Manager manager;                                   // 창 · 렌더러 없이 생성
                manager.Update(HEADLESS_DELTA_SECONDS);            // 보는 탭 갱신
                manager.UpdateBackground(HEADLESS_DELTA_SECONDS);  // 안 보는 탭 갱신
                reporter.Check(true, std::format("헤드리스 탭 · {} (생성 · Update · UpdateBackground · 소멸)", name));   // 통과
            }
            catch (const std::exception& error)
            {
                reporter.Check(false, std::format("헤드리스 탭 · {}", name), error.what());   // 예외
            }
        }

        void CheckManagerInjection(Reporter& reporter)
        {
            constexpr double INJECTION_DELTA_SECONDS{ 0.1 };   // 가짜 프레임 시간
            // UpdateBackground 기본 구현 = Update 호출
            CountingTool tool;                                       // 더미 탭
            ToolManager& base{ tool };                               // 인터페이스로 호출
            base.UpdateBackground(INJECTION_DELTA_SECONDS);                              // 기본 구현
            reporter.Check(tool.m_updateCount == 1, "ToolManager::UpdateBackground 기본 구현이 Update를 1번 부름", std::format("{}번", tool.m_updateCount));

            // 탭 매니저 11개
            CheckHeadlessTab<Views::GemFinderManager>(reporter, "보석 검색기");
            CheckHeadlessTab<Views::AccessoryFinderManager>(reporter, "장신구 검색기");
            CheckHeadlessTab<Views::ArkGemFinderManager>(reporter, "아크 그리드 젬 검색기");
            CheckHeadlessTab<Views::EngravingFinderManager>(reporter, "각인서 검색기");
            CheckHeadlessTab<Views::RefineBookFinderManager>(reporter, "재련책 검색기");
            CheckHeadlessTab<Views::CalculatorManager>(reporter, "귀속재료 계산기");
            CheckHeadlessTab<Views::TrackerManager>(reporter, "낙원력 트래커");
            CheckHeadlessTab<Views::CombatSimulatorManager>(reporter, "전투력 시뮬레이터");
            CheckHeadlessTab<Views::RefineSimulatorManager>(reporter, "재련 시뮬레이터");
            CheckHeadlessTab<Views::InfusionCalculatorManager>(reporter, "마력 주입 계산기");

            // 주입: 계산기 · 트래커 → 화면 인식 → 오버레이 → 오버레이 설정
            try
            {
                Views::CalculatorManager calculator;                                  // 원정대 목록 제공자
                Views::TrackerManager tracker;                                        // 낙원력 요약 제공자
                Views::VisionManager vision{ calculator };                            // 계산기를 빌림
                Views::OverlayManager overlay{ vision, tracker };                     // 인식기 · 트래커를 빌림
                Views::OverlaySetupManager setup{ vision, overlay };                  // 두 매니저를 빌림
                setup.Update(INJECTION_DELTA_SECONDS);                                                    // 갱신
                setup.UpdateBackground(INJECTION_DELTA_SECONDS);                                          // 안 보는 탭 갱신
                reporter.Check(true, "주입 · 계산기 · 트래커 → 화면 인식 → 오버레이 → 설정 (Initialize 없이 생성 · 소멸)");
            }
            catch (const std::exception& error)
            {
                reporter.Check(false, "주입 · 매니저 연결", error.what());   // 예외
            }
        }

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

        // ===== 2부 오픈 API (V11, 12/23) 검사 : 가짜 시세 API · 축소 무기고 · 보석 · 주문서 =====
        namespace SecondUpdateFixture
        {
            constexpr std::wstring_view FIXTURE_FOLDER{ L"Verify/patch/2026-12-23/fixtures" };   // 축소본 폴더 (개발 PC에만 있음, 개인 값은 가짜로 바꾼 파일)
            constexpr std::wstring_view ARMORY_FILE{ L"armory_v11_mini.json" };                  // V11 통합 무기고 축소본
            constexpr std::wstring_view SCROLL_FILE{ L"scroll_names_cat250000.json" };           // 주문서 50건 이름 · 거래 횟수
            constexpr int FIXTURE_MAX_PARENT_SEARCH{ 6 };                                         // 위로 올라가며 찾을 최대 단계

            // 실행 파일 위쪽 폴더에서 축소본 파일 찾기 (없으면 nullopt)
            [[nodiscard]] std::optional<std::filesystem::path> FindFixture(const std::filesystem::path& start, std::wstring_view fileName)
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

            // 파일 전체 읽기
            [[nodiscard]] std::string ReadText(const std::filesystem::path& path)
            {
                std::ifstream file{ path, std::ios::binary };   // 파일
                return std::string{ std::istreambuf_iterator<char>{ file }, std::istreambuf_iterator<char>{} };   // 내용
            }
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

            void SetAPIKey(std::string) override {}   // 키 없음
            [[nodiscard]] double GetPrice(std::string_view itemName, bool isShard, bool isBundle) override
            {
                m_priceCalls.push_back(PriceCall{ std::string{ itemName }, isShard, isBundle });   // 호출 기록
                if (itemName == m_runtimeFailName) throw std::runtime_error{ "시세를 찾을 수 없습니다" };   // 매물 없음 흉내
                if (itemName == m_requestFailName) throw Core::APIRequestException{ REQUEST_FAIL_STATUS, "요청 실패" };   // 요청 오류 흉내
                return m_price;   // 일정한 가격
            }
            [[nodiscard]] std::vector<Models::CharacterInfo> GetRoster(std::string_view) override { return {}; }   // 쓰지 않음
            [[nodiscard]] Models::CharacterArmory GetArmory(std::string_view) override { return {}; }               // 쓰지 않음
            [[nodiscard]] std::vector<Models::MarketItem> SearchMarketItems(int categoryCode, std::string_view, std::string_view) override
            {
                m_lastCategory = categoryCode;   // 요청한 카테고리 기록
                return m_items;                  // 준비한 응답
            }
            [[nodiscard]] std::optional<std::int64_t> GetLowestBuyPrice(std::string_view, int, std::stop_token) override { return std::nullopt; }   // 쓰지 않음
            [[nodiscard]] Models::RateLimitState GetRateLimit() const override { return {}; }                          // 쓰지 않음

            static constexpr int REQUEST_FAIL_STATUS{ 400 };    // 요청 오류 상태 코드
            std::vector<PriceCall> m_priceCalls;                // GetPrice 호출 기록
            std::string m_runtimeFailName;                      // 이 이름이면 runtime_error
            std::string m_requestFailName;                      // 이 이름이면 APIRequestException
            std::vector<Models::MarketItem> m_items;            // SearchMarketItems 응답
            int m_lastCategory{};                               // 마지막 요청 카테고리
            double m_price{ 100.0 };                            // 가짜 단가 (모든 재료 같은 값)
        };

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

        // 2. 무기고 V11 통합 응답 (개인 값을 가짜로 바꾼 축소본) + 인장 · 성물 · 보주 툴팁
        void CheckArmoryV11(Reporter& reporter, const std::filesystem::path& reportPath)
        {
            constexpr std::size_t EXPECTED_GEM_COUNT{ 11 };           // 장착 보석 수
            constexpr int EXPECTED_GEM_LEVEL{ 8 };                    // 보석 레벨
            constexpr double EXPECTED_GEM_RATE{ 0.088 };              // 0.8% × 11개
            constexpr double RATE_TOLERANCE{ 1e-9 };                  // 비교 오차
            constexpr int EXPECTED_ENHANCE{ 20 };                     // 재련 단계
            constexpr int EXPECTED_ACCESSORY_TIER{ 4 };               // 장신구 티어
            constexpr int ENGRAVING_GRUDGE_LEVEL{ 0 };                // 원한 Level
            constexpr int ENGRAVING_ADRENALINE_LEVEL{ 3 };            // 아드레날린 Level
            constexpr std::string_view KIND_DAMAGE{ "겁화" };          // 피해 칸 종류
            constexpr std::string_view KIND_HASTE{ "작열" };           // 가속 칸 종류
            const std::optional<std::filesystem::path> fixture{ SecondUpdateFixture::FindFixture(reportPath.parent_path(), SecondUpdateFixture::ARMORY_FILE) };   // 축소본
            if (!fixture.has_value())
            {
                reporter.Check(true, "무기고 V11 해석 (건너뜀)", "축소본 없음");   // 데이터 없는 PC
                return;
            }
            const std::string text{ SecondUpdateFixture::ReadText(*fixture) };   // 축소본 글자
            const Models::CharacterArmory armory{ Services::ParseArmory(std::string_view{ text }) };   // 실제 앱 해석기
            const Services::JSONValue root{ Services::ParseJSONText(text) };   // 기대값 계산용 트리

            // 보석: 레벨 11개 모두 8 · 종류는 피해 칸 겁화 / 가속 칸 작열 · 기본 공격력 합
            std::vector<std::string> expectedKinds;   // 스킬 순서대로 기대하는 종류
            for (const Services::JSONValue& skill : root.FindMember("ArmorySkills").GetItems())   // 스킬마다
            {
                if (skill.FindMember("DamageGem").GetType() == Services::JSONType::OBJECT_VALUE) expectedKinds.emplace_back(KIND_DAMAGE);   // 피해 칸
                if (skill.FindMember("HasteGem").GetType() == Services::JSONType::OBJECT_VALUE) expectedKinds.emplace_back(KIND_HASTE);     // 가속 칸
            }
            const bool isGemLevels{ armory.m_gemLevels.size() == EXPECTED_GEM_COUNT && std::ranges::all_of(armory.m_gemLevels, [](int level) { return level == EXPECTED_GEM_LEVEL; }) };   // 11개 모두 8
            const bool isGemKinds{ armory.m_gemKinds == expectedKinds && std::ranges::count(armory.m_gemKinds, std::string{ KIND_DAMAGE }) > 0 && std::ranges::count(armory.m_gemKinds, std::string{ KIND_HASTE }) > 0 };   // 종류
            const bool isGemRate{ std::abs(armory.m_gemBaseAttackRate - EXPECTED_GEM_RATE) < RATE_TOLERANCE };   // 0.088
            reporter.Check(isGemLevels && isGemKinds && isGemRate, "무기고 V11 · 보석 (11개 모두 8레벨 · 피해 겁화 / 가속 작열 · 기본 공격력 0.088)",
                std::format("{}개 · 종류 {} · 비율 {}", armory.m_gemLevels.size(), isGemKinds, armory.m_gemBaseAttackRate));   // 결과

            // 장비 6부위 재련 20 · 완갑 20 · 연마 단계
            bool isGears{ true };   // 6부위 재련 20
            for (std::size_t index{}; index < Models::GEAR_PART_COUNT; ++index)   // 부위마다
            {
                isGears = isGears && armory.m_gears[index].has_value() && armory.m_gears[index]->m_enhancement == EXPECTED_ENHANCE;   // 재련 20
            }
            const bool isVambrace{ armory.m_extra.m_vambraceLevel.has_value() && *armory.m_extra.m_vambraceLevel == EXPECTED_ENHANCE };   // 완갑 20
            reporter.Check(isGears && isVambrace, "무기고 V11 · 장비 6부위(견갑 포함) 재련 20 · 완갑 20", std::format("{} · {}", isGears, isVambrace));   // 결과

            const auto polishOf{ [&armory](Models::GearPart part) { const auto& gear{ armory.m_gears[Models::ToGearIndex(part)] }; return gear.has_value() ? gear->m_polishStage : -1; } };   // 부위 연마 단계
            constexpr int POLISH_WEAPON{ 2 };    // 무기 연마
            constexpr int POLISH_ARMOR{ 3 };     // 투구 · 견갑 · 하의 연마
            reporter.Check(polishOf(Models::GearPart::PART_WEAPON) == POLISH_WEAPON && polishOf(Models::GearPart::PART_HELMET) == POLISH_ARMOR
                && polishOf(Models::GearPart::PART_SHOULDER) == POLISH_ARMOR && polishOf(Models::GearPart::PART_PANTS) == POLISH_ARMOR,
                "무기고 V11 · 연마 (무기 2 · 투구 · 견갑 · 하의 3)",
                std::format("{} · {} · {} · {}", polishOf(Models::GearPart::PART_WEAPON), polishOf(Models::GearPart::PART_HELMET), polishOf(Models::GearPart::PART_SHOULDER), polishOf(Models::GearPart::PART_PANTS)));   // 결과

            // 장신구 티어 4 · 목걸이 위상 1 · 연마 2 / 팔찌 위상 1 · 연마 2
            bool isAccessoryTier{ true };   // 장신구 5개 티어 4
            for (const std::optional<Models::GearItem>& accessory : armory.m_accessoryItems)   // 장신구마다
            {
                isAccessoryTier = isAccessoryTier && accessory.has_value() && accessory->m_tier == EXPECTED_ACCESSORY_TIER;   // 티어 4
            }
            constexpr int PHASE_ONE{ 1 };        // 위상 1
            constexpr int POLISH_ACCESSORY{ 2 }; // 장신구 연마
            const bool isNecklace{ armory.m_accessoryItems[0].has_value() && armory.m_accessoryItems[0]->m_enchantLevel == PHASE_ONE && armory.m_accessoryItems[0]->m_polishStage == POLISH_ACCESSORY };   // 목걸이
            const bool isBracelet{ armory.m_braceletItem.has_value() && armory.m_braceletItem->m_enchantLevel == PHASE_ONE && armory.m_braceletItem->m_polishStage == POLISH_ACCESSORY };   // 팔찌
            reporter.Check(isAccessoryTier && isNecklace && isBracelet, "무기고 V11 · 장신구 티어 4 · 목걸이 · 팔찌 위상 1 · 연마 2", std::format("{} · {} · {}", isAccessoryTier, isNecklace, isBracelet));   // 결과

            // 각인 (원한 Level 0 · 아드레날린 Level 3) · 역할 딜러
            const auto findBook{ [&armory](std::string_view name) -> const Models::BookState* { for (const Models::BookState& book : armory.m_extra.m_books) { if (book.m_name == name) return &book; } return nullptr; } };   // 이름으로 각인 찾기
            const Models::BookState* grudge{ findBook("원한") };            // 원한
            const Models::BookState* adrenaline{ findBook("아드레날린") };   // 아드레날린
            const bool isBooks{ grudge != nullptr && grudge->m_level == ENGRAVING_GRUDGE_LEVEL && adrenaline != nullptr && adrenaline->m_level == ENGRAVING_ADRENALINE_LEVEL };   // 각인 레벨
            reporter.Check(isBooks && armory.m_extra.m_role == Models::CombatRole::ROLE_DEALER, "무기고 V11 · 각인 (원한 Level 0 · 아드레날린 Level 3) · 역할 딜러", std::format("{}", isBooks));   // 결과

            // 툴팁 직접 해석: 인장 위상 4 · 연마 3 / 성물 1 · 2 / 보주 0 · 0
            struct TooltipCase
            {
                std::string_view m_type;   // 장비 Type
                int m_phase;               // 기대 위상
                int m_polish;              // 기대 연마
            };
            constexpr std::size_t TOOLTIP_CASE_COUNT{ 3 };   // 검사할 장비 수
            constexpr std::array<TooltipCase, TOOLTIP_CASE_COUNT> CASES{ { { "인장", 4, 3 }, { "성물", 1, 2 }, { "보주", 0, 0 } } };   // 인장 · 성물 · 보주
            std::size_t matchedCount{};   // 맞은 장비 수
            for (const TooltipCase& testCase : CASES)   // 장비마다
            {
                for (const Services::JSONValue& equipment : root.FindMember("ArmoryEquipment").GetItems())   // 장비 목록에서
                {
                    if (equipment.FindMember("Type").GetString() != testCase.m_type) continue;   // 다른 장비
                    Models::GearItem item;                                  // 비어 있는 장비
                    item.m_type = std::string{ testCase.m_type };            // Type
                    Services::ParseGearTooltip(equipment.FindMember("Tooltip").GetString(), false, item);   // 툴팁만 해석
                    if (item.m_enchantLevel == testCase.m_phase && item.m_polishStage == testCase.m_polish) ++matchedCount;   // 위상 · 연마 일치
                    break;   // 첫 장비만
                }
            }
            reporter.Check(matchedCount == TOOLTIP_CASE_COUNT, "무기고 V11 · 툴팁 해석 (인장 위상 4 · 연마 3 / 성물 1 · 2 / 보주 0 · 0)", std::format("{}/{}", matchedCount, TOOLTIP_CASE_COUNT));   // 결과
        }

        // 2부 무기고 신규 부위 · 마력 주입 줄 · 능력치 · 팔찌 3배 버그 (V11 축소본)
        void CheckArmoryPhaseTwo(Reporter& reporter, const std::filesystem::path& reportPath)
        {
            constexpr double VALUE_TOLERANCE{ 1e-9 };   // 수치 비교 오차
            const std::optional<std::filesystem::path> fixture{ SecondUpdateFixture::FindFixture(reportPath.parent_path(), SecondUpdateFixture::ARMORY_FILE) };   // 축소본
            if (!fixture.has_value()) { reporter.Check(true, "무기고 2부 (건너뜀)", "축소본 없음"); return; }   // 데이터 없는 PC
            const Models::CharacterArmory armory{ Services::ParseArmory(SecondUpdateFixture::ReadText(*fixture)) };   // 실제 앱 해석기

            // 신규 부위: 허리띠 · 인장 · 성물 · 완갑
            const auto& belt{ armory.m_beltItem };       // 허리띠
            const auto& sigil{ armory.m_sigilItem };     // 인장
            const auto& relic{ armory.m_relicItem };     // 성물
            const auto& vambrace{ armory.m_vambraceItem };   // 완갑
            constexpr int BELT_ENHANCE{ 20 };       // 허리띠 재련
            constexpr int BELT_POLISH{ 2 };         // 허리띠 연마
            constexpr int SIGIL_PHASE{ 4 };         // 인장 위상
            constexpr int SIGIL_POLISH{ 3 };        // 인장 연마
            constexpr double SIGIL_BASE_PERCENT{ 0.70 };   // 인장 위상 기본 효과
            constexpr double SIGIL_WEAPON{ 116231.0 };     // 인장 무기 공격력
            constexpr int RELIC_PHASE{ 1 };         // 성물 위상
            constexpr double RELIC_WEAPON{ 115357.0 };     // 성물 무기 공격력
            constexpr double VAMBRACE_WEAPON{ 117688.0 };  // 완갑 무기 공격력
            const bool isBelt{ belt.has_value() && belt->m_enhancement == BELT_ENHANCE && belt->m_polishStage == BELT_POLISH };   // 허리띠
            const bool isSigil{ sigil.has_value() && sigil->m_enchantLevel == SIGIL_PHASE && sigil->m_polishStage == SIGIL_POLISH
                && std::abs(sigil->m_phaseBaseAttackPercent - SIGIL_BASE_PERCENT) < VALUE_TOLERANCE && std::abs(sigil->m_weaponAttack - SIGIL_WEAPON) < VALUE_TOLERANCE };   // 인장
            const bool isRelic{ relic.has_value() && relic->m_enchantLevel == RELIC_PHASE && std::abs(relic->m_weaponAttack - RELIC_WEAPON) < VALUE_TOLERANCE };   // 성물
            const bool isVambrace{ vambrace.has_value() && std::abs(vambrace->m_weaponAttack - VAMBRACE_WEAPON) < VALUE_TOLERANCE };   // 완갑
            reporter.Check(isBelt && isSigil && isRelic && isVambrace, "무기고 2부 · 신규 부위 (허리띠 재련 20 · 연마 2 / 인장 위상 4 · 연마 3 · 기본 효과 0.70 · 무기 공격력 / 성물 위상 1 / 완갑 무기 공격력)",
                std::format("{} · {} · {} · {}", isBelt, isSigil, isRelic, isVambrace));   // 결과

            // 마력 주입 줄 (이름 · 수치 · 퍼센트 여부) + 연마 줄은 빈 목록
            struct LineCase { std::string_view m_name; double m_value; bool m_isPercent; };   // 기대 줄 하나
            const auto checkLines{ [&](const std::optional<Models::GearItem>& item, std::span<const LineCase> expected) -> bool
                {
                    if (!item.has_value() || item->m_enchantLines.size() != expected.size() || !item->m_polishLines.empty()) return false;   // 줄 수 · 연마 줄
                    for (std::size_t index{}; index < expected.size(); ++index)   // 줄마다
                    {
                        const Models::GearEffectLine& line{ item->m_enchantLines[index] };   // 실제 줄
                        if (line.m_name != expected[index].m_name || std::abs(line.m_value - expected[index].m_value) > VALUE_TOLERANCE || line.m_isPercent != expected[index].m_isPercent) return false;   // 다름
                    }
                    return true;   // 모두 같음
                } };
            constexpr std::array<LineCase, 3> NECKLACE_LINES{ { { "스킬 피해", 0.37, true }, { "스킬 피해", 0.14, true }, { "스킬 피해", 0.11, true } } };   // 목걸이
            constexpr std::array<LineCase, 3> BRACELET_LINES{ { { "기본 공격력", 170.0, false }, { "기본 공격력", 570.0, false }, { "스킬 피해", 0.14, true } } };   // 팔찌
            constexpr std::array<LineCase, 3> SIGIL_LINES{ { { "스킬 피해", 1.60, true }, { "스킬 위력", 0.81, true }, { "스킬 위력", 0.65, true } } };   // 인장
            constexpr std::array<LineCase, 3> RELIC_LINES{ { { "최대 마나", 12.0, false }, { "기본 공격력", 860.0, false }, { "힘 / 민첩 / 지능", 4250.0, false } } };   // 성물
            const bool isNecklaceLines{ checkLines(armory.m_accessoryItems[0], NECKLACE_LINES) };   // 목걸이 (슬롯 0)
            const bool isBraceletLines{ checkLines(armory.m_braceletItem, BRACELET_LINES) };        // 팔찌
            const bool isSigilLines{ checkLines(sigil, SIGIL_LINES) };                              // 인장
            const bool isRelicLines{ checkLines(relic, RELIC_LINES) };                              // 성물
            reporter.Check(isNecklaceLines && isBraceletLines && isSigilLines && isRelicLines, "무기고 2부 · 마력 주입 줄 (목걸이 · 팔찌 · 인장 · 성물, 연마 줄 빈 목록)",
                std::format("{} · {} · {} · {}", isNecklaceLines, isBraceletLines, isSigilLines, isRelicLines));   // 결과

            // 능력치 · 공격 증폭력
            constexpr std::size_t STAT_COUNT{ 6 };        // 능력치 개수
            constexpr double PROWESS_VALUE{ 71.0 };       // 기량
            constexpr double CRITICAL_VALUE{ 276.0 };     // 치명
            constexpr double WEAPON_AMPLIFY{ 1830.0 };    // 무기 공격 증폭력
            constexpr double BELT_AMPLIFY{ 609.0 };       // 허리띠 공격 증폭력
            const std::optional<double> prowess{ Models::FindCharacterStat(armory, "기량") };      // 기량
            const std::optional<double> critical{ Models::FindCharacterStat(armory, "치명") };     // 치명
            const bool isStats{ armory.m_stats.size() == STAT_COUNT && prowess.has_value() && std::abs(*prowess - PROWESS_VALUE) < VALUE_TOLERANCE
                && critical.has_value() && std::abs(*critical - CRITICAL_VALUE) < VALUE_TOLERANCE && !Models::FindCharacterStat(armory, "제압").has_value() };   // 능력치
            const auto& weaponGear{ armory.m_gears[Models::ToGearIndex(Models::GearPart::PART_WEAPON)] };   // 무기
            const bool isAmplify{ weaponGear.has_value() && std::abs(weaponGear->m_attackAmplify - WEAPON_AMPLIFY) < VALUE_TOLERANCE
                && belt.has_value() && std::abs(belt->m_attackAmplify - BELT_AMPLIFY) < VALUE_TOLERANCE };   // 공격 증폭력
            reporter.Check(isStats && isAmplify, "무기고 2부 · 능력치 6개 (기량 71 · 치명 276 · 제압 없음) · 공격 증폭력 (무기 1830 · 허리띠 609)", std::format("{}개 · {} · {}", armory.m_stats.size(), isStats, isAmplify));   // 결과

            // 팔찌 3배 버그: 모든 장비 주스탯 합 · 팔찌 주스탯
            constexpr double TOTAL_MAIN_STAT{ 1955971.0 };    // 모든 장비 주스탯 합
            constexpr double BRACELET_MAIN_STAT{ 178668.0 };  // 팔찌 주스탯
            reporter.Check(std::abs(armory.m_totalMainStat - TOTAL_MAIN_STAT) < VALUE_TOLERANCE && armory.m_braceletItem.has_value() && std::abs(armory.m_braceletItem->m_mainStat - BRACELET_MAIN_STAT) < VALUE_TOLERANCE,
                "무기고 2부 · 팔찌 주스탯 3배 버그 (합 1,955,971 · 팔찌 178,668)", std::format("{} · {}", armory.m_totalMainStat, armory.m_braceletItem.has_value() ? armory.m_braceletItem->m_mainStat : -1.0));   // 결과
        }

        // 2부 수치표 (마력 주입 위상별 값 · 위상 기본 효과 · 보석 · 등급 찾기)
        void CheckPhaseTables(Reporter& reporter)
        {
            namespace Data = Models::CombatPhaseData;   // 2부 수치 데이터
            constexpr double TABLE_TOLERANCE{ 1e-9 };   // 수치 비교 오차
            const auto isValue{ [](std::optional<double> actual, double expected) { return actual.has_value() && std::abs(*actual - expected) < TABLE_TOLERANCE; } };   // 같은 수치인지
            const bool isEnchant{ isValue(Data::GetEnchantValue(Data::EnchantGroup::GROUP_RELIC, Data::EnchantKind::KIND_SKILL_POWER, Data::EnchantGrade::GRADE_HIGHEST, 4), 2.17)
                && isValue(Data::GetEnchantValue(Data::EnchantGroup::GROUP_RELIC, Data::EnchantKind::KIND_BASE_ATTACK, Data::EnchantGrade::GRADE_HIGHEST, 4), 4712.0)
                && isValue(Data::GetEnchantValue(Data::EnchantGroup::GROUP_ACCESSORY, Data::EnchantKind::KIND_SKILL_POWER, Data::EnchantGrade::GRADE_LOW, 5), 0.24)
                && isValue(Data::GetEnchantValue(Data::EnchantGroup::GROUP_RELIC, Data::EnchantKind::KIND_MAIN_STAT, Data::EnchantGrade::GRADE_LOWEST, 2), 2932.0) };   // 마력 주입 수치
            reporter.Check(isEnchant, "2부 수치표 · 마력 주입 (보구 스킬 위력 최상급 4위상 2.17 · 기본 공격력 4712 · 장신구 하급 5위상 0.24 · 힘민지 최하급 2위상 2932)");   // 결과
            const bool isBase{ std::abs(Data::GetPhaseBaseAttackPercent(Data::EnchantGroup::GROUP_RELIC, 11) - 2.33) < TABLE_TOLERANCE
                && std::abs(Data::GetPhaseBaseAttackPercent(Data::EnchantGroup::GROUP_ACCESSORY, 8) - 0.54) < TABLE_TOLERANCE
                && Data::GetPhaseBaseAttackPercent(Data::EnchantGroup::GROUP_RELIC, 1) == 0.0 && Data::GetPhaseBaseAttackPercent(Data::EnchantGroup::GROUP_ACCESSORY, 1) == 0.0 };   // 위상 기본 효과
            reporter.Check(isBase, "2부 수치표 · 위상 기본 효과 (보구 11위상 2.33 · 장신구 8위상 0.54 · 1위상 0)");   // 결과
            const bool isGem{ std::abs(Data::GetGemDamagePercent(8) - 36.0) < TABLE_TOLERANCE && std::abs(Data::GetGemBaseAttackPercent(8) - 0.8) < TABLE_TOLERANCE && std::abs(Data::GetGemDamagePercent(12) - 50.0) < TABLE_TOLERANCE };   // 보석
            reporter.Check(isGem, "2부 수치표 · 보석 (8레벨 피해량 36 · 기본 공격력 0.8 · 12레벨 피해량 50)");   // 결과
            const auto grade{ Data::FindEnchantGrade(Data::EnchantGroup::GROUP_ACCESSORY, Data::EnchantKind::KIND_SKILL_DAMAGE, 1, 0.37) };   // 등급 찾기
            reporter.Check(grade.has_value() && *grade == Data::EnchantGrade::GRADE_HIGH, "2부 수치표 · 등급 찾기 (장신구 스킬 피해 1위상 0.37 = 상급)");   // 결과
        }

        // 마력 주입 계산기 · 캐릭터 조회 기반 (축소본 무기고 → 부위 표 3줄 해석 → 부위별 계산 · 합계, 매니저와 같은 순수 함수)
        void CheckInfusionCharacter(Reporter& reporter, const std::filesystem::path& reportPath)
        {
            namespace Calc = Services::InfusionCalculator;        // 계산 함수 묶음
            namespace Table = Models::InfusionData;               // 표
            namespace Data = Models::CombatPhaseData;             // 옵션 종류 · 등급
            using Kind = Data::EnchantKind;                       // 종류 (짧게)
            using Grade = Data::EnchantGrade;                     // 등급 (짧게)
            constexpr double FOUR_DECIMAL_TOLERANCE{ 5e-5 };      // 소수 넷째 자리까지 받은 값의 허용 오차 (±0.00005)
            constexpr double ONE_DECIMAL_TOLERANCE{ 0.05 };       // 소수 첫째 자리까지 받은 값의 허용 오차
            constexpr double EXACT_TOLERANCE{ 1e-9 };             // 정확히 같아야 하는 값의 허용 오차
            constexpr double RELIC_CORE_PRICE{ 100.0 };           // 보구 마력핵 시세 (시험값)
            constexpr double ACCESSORY_CORE_PRICE{ 50.0 };        // 장신구 마력핵 시세 (시험값)
            constexpr int TARGET_ALL{ 11 };                       // 목표 위상 11
            constexpr int TARGET_FIVE{ 5 };                       // 목표 위상 5
            constexpr int OWNED_ACCESSORY_CONTROLLERS{ 30 };      // 보유 장신구 제어기 (시험값)
            constexpr std::size_t EXPECTED_PART_COUNT{ 8 };       // 성물 · 인장 · 장신구 5 · 팔찌
            constexpr std::size_t RELIC_INDEX{ static_cast<std::size_t>(Data::EnchantGroup::GROUP_RELIC) };          // 보구 칸
            constexpr std::size_t ACCESSORY_INDEX{ static_cast<std::size_t>(Data::EnchantGroup::GROUP_ACCESSORY) };  // 장신구 칸
            const std::optional<std::filesystem::path> fixture{ SecondUpdateFixture::FindFixture(reportPath.parent_path(), SecondUpdateFixture::ARMORY_FILE) };   // 축소본
            if (!fixture.has_value()) { reporter.Check(true, "마력 주입 · 캐릭터 기반 (건너뜀)", "축소본 없음"); return; }   // 데이터 없는 PC
            const Models::CharacterArmory armory{ Services::ParseArmory(SecondUpdateFixture::ReadText(*fixture)) };   // 실제 앱 해석기

            const auto isClose = [](double actual, double expected, double tolerance) { return std::abs(actual - expected) <= tolerance; };   // 절대 오차 비교
            const auto isMatch = [&](std::optional<double> actual, double expected, double tolerance) { return actual.has_value() && isClose(*actual, expected, tolerance); };   // 값이 있고 같은지

            // 부위 표 (성물 → 인장 → 목걸이 → 귀걸이 1 · 2 → 반지 1 · 2 → 팔찌, 매니저의 ApplyArmory와 같은 해석)
            struct Part { std::string m_name; Data::EnchantGroup m_group{}; int m_phase{}; std::vector<Calc::CurrentLine> m_lines; };   // 부위 하나
            std::vector<const std::optional<Models::GearItem>*> items{ &armory.m_relicItem, &armory.m_sigilItem };   // 보구 2
            for (const std::optional<Models::GearItem>& item : armory.m_accessoryItems) items.push_back(&item);       // 목걸이 · 귀걸이 2 · 반지 2
            items.push_back(&armory.m_braceletItem);                                                                  // 팔찌
            std::vector<Part> parts;   // 해석한 부위
            for (const std::optional<Models::GearItem>* slot : items)   // 칸마다
            {
                if (slot == nullptr || !slot->has_value()) continue;   // 안 낀 부위
                const Models::GearItem& item{ **slot };                // 장비
                const std::optional<Data::EnchantGroup> group{ Data::FindEnchantGroup(item.m_type) };   // 묶음
                if (!group.has_value()) continue;                      // 마력 주입 부위가 아님
                Part part{ item.m_type, *group, std::max(item.m_enchantLevel, Data::MIN_PHASE), {} };   // 부위 (위상 정보가 없으면 1)
                for (const Models::GearEffectLine& effect : item.m_enchantLines)   // 툴팁 줄마다
                {
                    Calc::CurrentLine line;   // 줄
                    line.m_kind = Data::ParseEnchantKind(effect.m_name);   // 이름 → 종류
                    if (line.m_kind.has_value()) line.m_grade = Data::FindEnchantGrade(*group, *line.m_kind, part.m_phase, effect.m_value);   // 등급 찾기
                    part.m_lines.push_back(line);   // 줄 추가
                }
                parts.push_back(std::move(part));   // 부위 추가
            }
            struct ExpectedLine { Kind m_kind; Grade m_grade; };   // 기대하는 줄
            struct ExpectedPart { Data::EnchantGroup m_group; int m_phase; std::array<ExpectedLine, 3> m_lines; };   // 기대하는 부위
            constexpr Data::EnchantGroup RELIC{ Data::EnchantGroup::GROUP_RELIC };           // 보구
            constexpr Data::EnchantGroup ACCESSORY{ Data::EnchantGroup::GROUP_ACCESSORY };   // 장신구
            const std::array<ExpectedPart, EXPECTED_PART_COUNT> expectedParts{ {
                { RELIC, 1, { { { Kind::KIND_MAX_MANA, Grade::GRADE_LOWEST }, { Kind::KIND_BASE_ATTACK, Grade::GRADE_MIDDLE }, { Kind::KIND_MAIN_STAT, Grade::GRADE_MIDDLE } } } },          // 성물
                { RELIC, 4, { { { Kind::KIND_SKILL_DAMAGE, Grade::GRADE_HIGH }, { Kind::KIND_SKILL_POWER, Grade::GRADE_MIDDLE }, { Kind::KIND_SKILL_POWER, Grade::GRADE_LOW } } } },       // 인장
                { ACCESSORY, 1, { { { Kind::KIND_SKILL_DAMAGE, Grade::GRADE_HIGH }, { Kind::KIND_SKILL_DAMAGE, Grade::GRADE_MIDDLE }, { Kind::KIND_SKILL_DAMAGE, Grade::GRADE_LOW } } } },  // 목걸이
                { ACCESSORY, 1, { { { Kind::KIND_SKILL_DAMAGE, Grade::GRADE_HIGH }, { Kind::KIND_SKILL_DAMAGE, Grade::GRADE_MIDDLE }, { Kind::KIND_SKILL_DAMAGE, Grade::GRADE_LOW } } } },  // 귀걸이 1
                { ACCESSORY, 1, { { { Kind::KIND_SKILL_DAMAGE, Grade::GRADE_HIGH }, { Kind::KIND_SKILL_DAMAGE, Grade::GRADE_MIDDLE }, { Kind::KIND_SKILL_DAMAGE, Grade::GRADE_LOW } } } },  // 귀걸이 2
                { ACCESSORY, 1, { { { Kind::KIND_SKILL_DAMAGE, Grade::GRADE_HIGH }, { Kind::KIND_SKILL_DAMAGE, Grade::GRADE_MIDDLE }, { Kind::KIND_SKILL_DAMAGE, Grade::GRADE_LOW } } } },  // 반지 1
                { ACCESSORY, 1, { { { Kind::KIND_SKILL_DAMAGE, Grade::GRADE_HIGH }, { Kind::KIND_SKILL_DAMAGE, Grade::GRADE_MIDDLE }, { Kind::KIND_SKILL_DAMAGE, Grade::GRADE_LOW } } } },  // 반지 2
                { ACCESSORY, 1, { { { Kind::KIND_BASE_ATTACK, Grade::GRADE_LOWEST }, { Kind::KIND_BASE_ATTACK, Grade::GRADE_HIGH }, { Kind::KIND_SKILL_DAMAGE, Grade::GRADE_MIDDLE } } } }   // 팔찌
            } };   // 기대 부위 표
            bool isTable{ parts.size() == EXPECTED_PART_COUNT };   // 부위 수
            std::string tableDetail{ std::format("부위 {}개", parts.size()) };   // 세부
            for (std::size_t index{}; isTable && index < parts.size(); ++index)   // 부위마다
            {
                const ExpectedPart& expected{ expectedParts[index] };   // 기대
                bool isPart{ parts[index].m_group == expected.m_group && parts[index].m_phase == expected.m_phase && parts[index].m_lines.size() == expected.m_lines.size() };   // 묶음 · 위상 · 줄 수
                for (std::size_t lineIndex{}; isPart && lineIndex < expected.m_lines.size(); ++lineIndex)   // 줄마다
                {
                    const Calc::CurrentLine& line{ parts[index].m_lines[lineIndex] };   // 해석한 줄
                    isPart = line.m_kind == expected.m_lines[lineIndex].m_kind && line.m_grade == expected.m_lines[lineIndex].m_grade;   // 종류 · 등급
                }
                if (!isPart) { isTable = false; tableDetail = std::format("{}번째 {} 어긋남 (위상 {})", index + 1, parts[index].m_name, parts[index].m_phase); }   // 어긋난 부위
            }
            reporter.Check(isTable, "마력 주입 · 캐릭터 부위 표 (성물 1위상 · 인장 4위상 · 장신구 5 · 팔찌 각 3줄 종류 · 등급 해석)", tableDetail);   // 결과

            // 부위별 계산 + 합계 (매니저의 Recalculate와 같은 순서)
            struct Outcome { std::vector<Calc::PartPlan> m_plans; Calc::PartTotal m_total; std::vector<int> m_matched; };   // 계산 결과
            const auto run = [&](const Calc::InfusionRequest& common, const std::array<std::optional<double>, Calc::GROUP_COUNT>& prices)   // 부위별 계산
                {
                    Outcome outcome;   // 결과
                    const Calc::InfusionRequest normalized{ Calc::Normalize(common) };   // 공통 입력
                    const Calc::OptionGoal goal{ normalized.m_kinds, normalized.m_minGrade, normalized.m_lineCount };   // 옵션 목표
                    for (const Part& part : parts)   // 부위마다
                    {
                        const bool isReached{ Calc::IsOptionReached(goal, part.m_lines) };   // 이미 달성
                        outcome.m_matched.push_back(Calc::CountGoalLines(goal, part.m_lines));   // 맞는 줄 수
                        outcome.m_plans.push_back(Calc::CalculatePart(normalized, part.m_group, part.m_phase, isReached, prices[static_cast<std::size_t>(part.m_group)]));   // 부위 계산
                    }
                    outcome.m_total = Calc::SumParts(outcome.m_plans, normalized);   // 합계
                    return outcome;   // 결과
                };
            const auto findKindIndex = [](Kind kind) -> std::size_t   // 확률표 칸 번호
                {
                    const std::span<const Kind> kinds{ Table::GetOptionKinds() };   // 확률표 순서
                    return static_cast<std::size_t>(std::ranges::find(kinds, kind) - kinds.begin());   // 칸
                };
            const std::array<std::optional<double>, Calc::GROUP_COUNT> noPrices{};   // 시세 없음
            std::array<std::optional<double>, Calc::GROUP_COUNT> prices{};           // 시세 있음
            prices[RELIC_INDEX] = RELIC_CORE_PRICE;                                  // 보구 100
            prices[ACCESSORY_INDEX] = ACCESSORY_CORE_PRICE;                          // 장신구 50
            const bool isSix{ parts.size() == EXPECTED_PART_COUNT };                 // 부위 수가 맞아야 아래 번호를 쓸 수 있음

            // 1) 스킬 피해 상급 이상 1줄 · 변성 · 목표 위상 11 · 시세 보구 100 / 장신구 50
            Calc::InfusionRequest damageRequest;   // 공통 입력
            damageRequest.m_kinds.fill(false);                                     // 종류 초기화
            damageRequest.m_kinds[findKindIndex(Kind::KIND_SKILL_DAMAGE)] = true;  // 스킬 피해
            damageRequest.m_minGrade = Grade::GRADE_HIGH;                          // 상급 이상
            damageRequest.m_lineCount = 1;                                         // 1줄
            damageRequest.m_useTransmute = true;                                   // 변성
            damageRequest.m_targetPhase = TARGET_ALL;                              // 목표 11
            const Outcome damage{ run(damageRequest, prices) };   // 계산
            if (isSix)
            {
                const Calc::GroupTotal& relic{ damage.m_total.m_groups[RELIC_INDEX] };   // 보구 합
                const Calc::GroupTotal& accessory{ damage.m_total.m_groups[ACCESSORY_INDEX] };   // 장신구 합
                const int reachedCount{ static_cast<int>(std::ranges::count_if(damage.m_plans, [](const Calc::PartPlan& plan) { return plan.m_isOptionReached; })) };   // 달성 부위 수
                const bool isReached{ reachedCount == 6 && damage.m_plans[0].m_isOptionReached == false && damage.m_plans[7].m_isOptionReached == false && damage.m_plans[1].m_isOptionReached
                    && damage.m_matched[0] == 0 && damage.m_matched[7] == 0 };   // 인장 + 장신구 5 달성, 성물 · 팔찌 미달성
                const bool isPerPart{ isClose(damage.m_plans[0].m_cost.m_controllers, 13.1360, FOUR_DECIMAL_TOLERANCE) && isClose(damage.m_plans[7].m_cost.m_controllers, 13.1360, FOUR_DECIMAL_TOLERANCE) };   // 미달성 부위당 제어기
                reporter.Check(isReached && isPerPart, "마력 주입 · 캐릭터 목표 스킬 피해 상급 1줄 (달성 6 = 인장 + 장신구 5 · 성물 · 팔찌 미달성 · 부위당 제어기 13.1360)",
                    std::format("달성 {} · 성물 {} · 인장 {} · 팔찌 {} · 제어기 {:.4f} · {:.4f}", reachedCount, damage.m_plans[0].m_isOptionReached, damage.m_plans[1].m_isOptionReached,
                        damage.m_plans[7].m_isOptionReached, damage.m_plans[0].m_cost.m_controllers, damage.m_plans[7].m_cost.m_controllers));   // 세부
                const bool isRelicSum{ isClose(relic.m_phaseMean, 941.7057, FOUR_DECIMAL_TOLERANCE) && relic.m_phaseCeiling == 2057 && isClose(relic.m_gold, 2'825'117.1, ONE_DECIMAL_TOLERANCE)
                    && isClose(relic.m_cores, 9'417.1, ONE_DECIMAL_TOLERANCE) && isMatch(relic.m_coreGold, 941'705.7, ONE_DECIMAL_TOLERANCE) && isClose(relic.m_controllers, 13.136, FOUR_DECIMAL_TOLERANCE * 2) };   // 보구 합
                reporter.Check(isRelicSum, "마력 주입 · 캐릭터 보구 합 (위상 평균 941.7057 · 천장 2057 · 골드 2,825,117.1 · 마력핵 9,417.1 · 환산 941,705.7 · 제어기 13.136)",
                    std::format("{:.4f} · {} · {:.1f} · {:.1f} · {:.1f} · {:.4f}", relic.m_phaseMean, relic.m_phaseCeiling, relic.m_gold, relic.m_cores, relic.m_coreGold.value_or(-1.0), relic.m_controllers));   // 세부
                const bool isAccessorySum{ isClose(accessory.m_phaseMean, 3'096.3442, FOUR_DECIMAL_TOLERANCE) && accessory.m_phaseCeiling == 6726 && isClose(accessory.m_gold, 3'096'344.2, ONE_DECIMAL_TOLERANCE)
                    && isClose(accessory.m_cores, 30'963.4, ONE_DECIMAL_TOLERANCE) && isMatch(accessory.m_coreGold, 1'548'172.1, ONE_DECIMAL_TOLERANCE) };   // 장신구 합
                reporter.Check(isAccessorySum, "마력 주입 · 캐릭터 장신구 합 (위상 평균 3,096.3442 · 천장 6726 · 골드 3,096,344.2 · 마력핵 30,963.4 · 환산 1,548,172.1)",
                    std::format("{:.4f} · {} · {:.1f} · {:.1f} · {:.1f}", accessory.m_phaseMean, accessory.m_phaseCeiling, accessory.m_gold, accessory.m_cores, accessory.m_coreGold.value_or(-1.0)));   // 세부
                const bool isTotal{ isMatch(damage.m_total.m_totalGold, 8'411'339.1, ONE_DECIMAL_TOLERANCE) && isClose(damage.m_total.m_packageMonths, 0.4379, FOUR_DECIMAL_TOLERANCE) && damage.m_total.m_reachedCount == 6 };   // 총합
                reporter.Check(isTotal, "마력 주입 · 캐릭터 총 골드 8,411,339.1 · 기간 0.4379개월",
                    std::format("{:.1f} · {:.4f} · 달성 {}", damage.m_total.m_totalGold.value_or(-1.0), damage.m_total.m_packageMonths, damage.m_total.m_reachedCount));   // 세부
            }
            else reporter.Check(false, "마력 주입 · 캐릭터 목표 스킬 피해 상급 1줄", "부위 수가 8이 아님");   // 부위 표가 틀리면 계산 검사 불가

            // 2) 스킬 위력 + 스킬 피해 중급 이상 2줄 · 보유 장신구 제어기 30
            Calc::InfusionRequest twoKindRequest;   // 공통 입력
            twoKindRequest.m_kinds.fill(false);                                      // 종류 초기화
            twoKindRequest.m_kinds[findKindIndex(Kind::KIND_SKILL_POWER)] = true;    // 스킬 위력
            twoKindRequest.m_kinds[findKindIndex(Kind::KIND_SKILL_DAMAGE)] = true;   // 스킬 피해
            twoKindRequest.m_minGrade = Grade::GRADE_MIDDLE;                         // 중급 이상
            twoKindRequest.m_lineCount = 2;                                          // 2줄
            twoKindRequest.m_useTransmute = true;                                    // 변성
            twoKindRequest.m_targetPhase = TARGET_ALL;                               // 목표 11
            twoKindRequest.m_ownedControllers[ACCESSORY_INDEX] = OWNED_ACCESSORY_CONTROLLERS;   // 보유 장신구 제어기
            const Outcome twoKind{ run(twoKindRequest, noPrices) };   // 계산
            if (isSix)
            {
                const Calc::GroupTotal& relic{ twoKind.m_total.m_groups[RELIC_INDEX] };   // 보구 합
                const Calc::GroupTotal& accessory{ twoKind.m_total.m_groups[ACCESSORY_INDEX] };   // 장신구 합
                const bool isMatched{ twoKind.m_matched[1] == 2 && twoKind.m_plans[1].m_isOptionReached && twoKind.m_matched[0] == 0 && !twoKind.m_plans[0].m_isOptionReached
                    && twoKind.m_matched[7] == 1 && !twoKind.m_plans[7].m_isOptionReached && accessory.m_reachedCount == 5 };   // 인장 2/2 · 장신구 5 달성 · 성물 0/2 · 팔찌 1/2
                const bool isPerPart{ isClose(twoKind.m_plans[0].m_cost.m_controllers, 20.4411, FOUR_DECIMAL_TOLERANCE) && isClose(twoKind.m_plans[7].m_cost.m_controllers, 20.4411, FOUR_DECIMAL_TOLERANCE) };   // 부위당 제어기
                const bool isOwned{ isClose(accessory.m_controllerShortage, 0.0, EXACT_TOLERANCE) && isMatch(accessory.m_ownedCoverage, 1.4676, FOUR_DECIMAL_TOLERANCE)
                    && isClose(relic.m_controllerShortage, 20.4411, FOUR_DECIMAL_TOLERANCE) && isClose(relic.m_packageMonths, 0.6814, FOUR_DECIMAL_TOLERANCE) };   // 부족분 · 보유 분량 · 기간
                reporter.Check(isMatched && isPerPart && isOwned, "마력 주입 · 캐릭터 스킬 위력 + 피해 중급 2줄 · 보유 장신구 30 (인장 2/2 · 성물 0/2 · 팔찌 1/2 · 부위당 20.4411 · 장신구 부족 0 · 1.4676부위 · 보구 부족 20.4411 · 0.6814개월)",
                    std::format("줄 {}·{}·{} · 제어기 {:.4f}·{:.4f} · 장신구 부족 {:.4f} · 분량 {:.4f} · 보구 부족 {:.4f} · {:.4f}개월", twoKind.m_matched[0], twoKind.m_matched[1], twoKind.m_matched[7],
                        twoKind.m_plans[0].m_cost.m_controllers, twoKind.m_plans[7].m_cost.m_controllers, accessory.m_controllerShortage, accessory.m_ownedCoverage.value_or(-1.0),
                        relic.m_controllerShortage, relic.m_packageMonths));   // 세부
            }
            else reporter.Check(false, "마력 주입 · 캐릭터 스킬 위력 + 피해 중급 2줄", "부위 수가 8이 아님");   // 부위 표가 틀리면 계산 검사 불가

            // 3) 옵션 없음 · 목표 위상 5 · 시세 없음
            Calc::InfusionRequest phaseOnlyRequest;   // 공통 입력
            phaseOnlyRequest.m_kinds.fill(false);          // 옵션 없음
            phaseOnlyRequest.m_targetPhase = TARGET_FIVE;  // 목표 5
            const Outcome phaseOnly{ run(phaseOnlyRequest, noPrices) };   // 계산
            if (isSix)
            {
                const Calc::GroupTotal& relic{ phaseOnly.m_total.m_groups[RELIC_INDEX] };   // 보구 합
                const bool isPartValue{ isClose(phaseOnly.m_plans[0].m_plan.m_phase.m_mean, 122.4241, FOUR_DECIMAL_TOLERANCE) && phaseOnly.m_plans[0].m_plan.m_phase.m_ceiling == 258
                    && isClose(phaseOnly.m_plans[2].m_plan.m_phase.m_mean, 122.4241, FOUR_DECIMAL_TOLERANCE) && phaseOnly.m_plans[2].m_plan.m_phase.m_ceiling == 258
                    && isClose(phaseOnly.m_plans[1].m_plan.m_phase.m_mean, 32.0151, FOUR_DECIMAL_TOLERANCE) && phaseOnly.m_plans[1].m_plan.m_phase.m_ceiling == 73 };   // 성물 · 장신구 · 인장
                const bool isSum{ isClose(phaseOnly.m_total.m_infusions, 888.9837, FOUR_DECIMAL_TOLERANCE * 2) && isClose(phaseOnly.m_total.m_gold, 1'197'862.0, ONE_DECIMAL_TOLERANCE)
                    && !phaseOnly.m_total.m_totalGold.has_value() && relic.m_partCount == 2 };   // 합계 (시세 없으면 총 골드 없음)
                reporter.Check(isPartValue && isSum, "마력 주입 · 캐릭터 옵션 없음 위상 5 (성물 · 장신구 122.4241 / 천장 258 · 인장 32.0151 / 73 · 주입 합 888.9837 · 골드 1,197,862.0 · 총 골드 없음)",
                    std::format("성물 {:.4f}/{} · 장신구 {:.4f}/{} · 인장 {:.4f}/{} · 주입 {:.4f} · 골드 {:.1f} · 총 골드 {}", phaseOnly.m_plans[0].m_plan.m_phase.m_mean, phaseOnly.m_plans[0].m_plan.m_phase.m_ceiling,
                        phaseOnly.m_plans[2].m_plan.m_phase.m_mean, phaseOnly.m_plans[2].m_plan.m_phase.m_ceiling, phaseOnly.m_plans[1].m_plan.m_phase.m_mean, phaseOnly.m_plans[1].m_plan.m_phase.m_ceiling,
                        phaseOnly.m_total.m_infusions, phaseOnly.m_total.m_gold, phaseOnly.m_total.m_totalGold.has_value()));   // 세부
            }
            else reporter.Check(false, "마력 주입 · 캐릭터 옵션 없음 위상 5", "부위 수가 8이 아님");   // 부위 표가 틀리면 계산 검사 불가

            // 4) 7종 최하급 이상 3줄 → 전부 달성 · 제어기 0
            Calc::InfusionRequest allRequest;   // 공통 입력
            allRequest.m_kinds.fill(true);                    // 7종 전부
            allRequest.m_minGrade = Grade::GRADE_LOWEST;      // 최하급 이상
            allRequest.m_lineCount = Table::LINE_COUNT;       // 3줄
            allRequest.m_useTransmute = true;                 // 변성
            allRequest.m_targetPhase = TARGET_ALL;            // 목표 11
            const Outcome everything{ run(allRequest, noPrices) };   // 계산
            reporter.Check(isSix && everything.m_total.m_reachedCount == static_cast<int>(EXPECTED_PART_COUNT) && isClose(everything.m_total.m_controllers, 0.0, EXACT_TOLERANCE),
                "마력 주입 · 캐릭터 7종 최하급 3줄 (8부위 전부 달성 · 제어기 0)",
                std::format("달성 {} · 제어기 {:.6f}", everything.m_total.m_reachedCount, everything.m_total.m_controllers));   // 세부
        }

        // 2부 상대 모델 (V11 축소본 실측값 · 시나리오 배율 · 연마 배율)
        void CheckPhaseModel(Reporter& reporter, const std::filesystem::path& reportPath)
        {
            namespace Data = Models::CombatPhaseData;   // 2부 수치 데이터
            constexpr double MEASURE_TOLERANCE{ 0.01 };   // 측정값 비교 오차
            constexpr double RATIO_TOLERANCE{ 1e-6 };     // 배율 비교 오차
            constexpr double POWER_TOLERANCE{ 0.01 };     // 전투력 비교 오차
            const std::optional<std::filesystem::path> fixture{ SecondUpdateFixture::FindFixture(reportPath.parent_path(), SecondUpdateFixture::ARMORY_FILE) };   // 축소본
            if (!fixture.has_value()) { reporter.Check(true, "2부 상대 모델 (건너뜀)", "축소본 없음"); return; }   // 데이터 없는 PC
            const Models::CharacterArmory armory{ Services::ParseArmory(SecondUpdateFixture::ReadText(*fixture)) };   // 실제 앱 해석기
            const Core::PhaseCombatState current{ Core::BuildPhaseState(armory) };   // 현재 상태
            const Core::PhaseMeasure measure{ Core::MeasurePhaseState(current) };    // 잰 값
            const auto isNear{ [](double actual, double expected, double tolerance) { return std::abs(actual - expected) < tolerance; } };   // 오차 안인지
            const bool isMeasure{ isNear(measure.m_mainStat, 1960221.0, MEASURE_TOLERANCE) && isNear(measure.m_weaponAttack, 469294.0, MEASURE_TOLERANCE)
                && isNear(measure.m_flatBaseAttack, 1600.0, MEASURE_TOLERANCE) && isNear(measure.m_baseAttackPercent, 9.50, RATIO_TOLERANCE)
                && isNear(measure.m_skillPercent, 6.30, RATIO_TOLERANCE) && isNear(measure.m_gemDamageMean, 1.36, RATIO_TOLERANCE)
                && isNear(measure.m_prowessFactor, 1.0, RATIO_TOLERANCE) && isNear(measure.m_attack, 430511.26, MEASURE_TOLERANCE) };   // 측정값
            reporter.Check(isMeasure, "2부 상대 모델 · 축소본 측정값 (주스탯 · 무기 공격력 · 기본 공격력 · 스킬 % · 보석 평균 · 기량 · 공격력)",
                std::format("주스탯 {} · 무기 {} · 기본 {} · 기본% {} · 스킬% {} · 보석 {} · 기량 {:.6f} · 공격력 {:.2f}", measure.m_mainStat, measure.m_weaponAttack,
                    measure.m_flatBaseAttack, measure.m_baseAttackPercent, measure.m_skillPercent, measure.m_gemDamageMean, measure.m_prowessFactor, measure.m_attack));   // 실제 값

            // 시나리오: 실제 전투력 6,205.77 기준 (배율 · 예상 전투력)
            constexpr double ACTUAL_POWER{ 6205.77 };   // 실제 전투력
            reporter.Check(armory.m_combatPower.has_value() && isNear(*armory.m_combatPower, ACTUAL_POWER, POWER_TOLERANCE), "2부 상대 모델 · 축소본 실제 전투력 6,205.77",
                std::format("{}", armory.m_combatPower.value_or(-1.0)));   // 결과
            struct Scenario { std::string_view m_name; double m_ratio; double m_power; Core::PhaseCombatState m_target; };   // 시나리오 하나
            const auto findSlot{ [](Core::PhaseCombatState& state, std::string_view type) -> Core::PhaseSlot* { for (Core::PhaseSlot& slot : state.m_slots) { if (slot.m_type == type) return &slot; } return nullptr; } };   // 슬롯 찾기
            Core::PhaseCombatState unchanged{ current };                                            // 바꾼 것 없음
            Core::PhaseCombatState gemsTen{ current };                                              // 보석 전부 10레벨
            std::ranges::fill(gemsTen.m_gemLevels, 10);                                             // 10레벨
            Core::PhaseCombatState prowess{ current };                                              // 기량 171
            prowess.m_prowess = 171.0;                                                              // 171
            Core::PhaseCombatState sigil{ current };                                                // 인장 위상 5
            if (Core::PhaseSlot* slot{ findSlot(sigil, "인장") }) Core::ApplySlotPhase(*slot, 5);   // 위상 5
            Core::PhaseCombatState necklace{ current };                                             // 목걸이 1줄 → 스킬 위력 최상급
            if (Core::PhaseSlot* slot{ findSlot(necklace, "목걸이") }) Core::ApplyEnchantLine(*slot, 0, Data::EnchantKind::KIND_SKILL_POWER, Data::EnchantGrade::GRADE_HIGHEST);   // 첫 줄
            const std::array<Scenario, 5> scenarios{ {
                { "바꾼 것 없음", 1.0, 6205.77, unchanged }, { "보석 전부 10레벨", 1.106148, 6864.50, gemsTen }, { "기량 171 (계산 제외 · 배율 1.0)", 1.0, 6205.77, prowess },
                { "인장 위상 5", 1.005655, 6240.86, sigil }, { "목걸이 1줄 스킬 위력 최상급", 1.002859, 6223.51, necklace } } };   // 기대값 (추정 계수 식)
            for (const Scenario& scenario : scenarios)   // 시나리오마다
            {
                const Core::PhaseCombatResult result{ Core::CalculatePhaseCombat(armory.m_combatPower, current, scenario.m_target) };   // 계산
                const bool isPassed{ isNear(result.m_totalRatio, scenario.m_ratio, RATIO_TOLERANCE) && result.m_predictedPower.has_value() && isNear(*result.m_predictedPower, scenario.m_power, POWER_TOLERANCE) };   // 배율 · 전투력
                reporter.Check(isPassed, std::format("2부 상대 모델 · {} (배율 {:.6f} · 전투력 {:.2f})", scenario.m_name, scenario.m_ratio, scenario.m_power),
                    std::format("배율 {:.6f} · 전투력 {:.2f}", result.m_totalRatio, result.m_predictedPower.value_or(-1.0)));   // 실제 값
            }

            // 기량은 계산에서 제외: 목표를 크게 바꿔도 기량 배율은 늘 1.0
            constexpr double HUGE_PROWESS{ 5000.0 };                   // 매우 큰 기량 목표
            Core::PhaseCombatState hugeProwess{ current };             // 기량만 바꾼 목표
            hugeProwess.m_prowess = HUGE_PROWESS;                      // 큰 값
            Core::PhaseCombatState zeroProwess{ current };             // 기량 0 목표
            zeroProwess.m_prowess = 0.0;                               // 0
            const Core::PhaseMeasure hugeMeasure{ Core::MeasurePhaseState(hugeProwess) };   // 큰 값 측정
            const Core::PhaseMeasure zeroMeasure{ Core::MeasurePhaseState(zeroProwess) };   // 0 측정
            const Core::PhaseCombatResult hugeResult{ Core::CalculatePhaseCombat(armory.m_combatPower, current, hugeProwess) };   // 큰 값 계산
            reporter.Check(isNear(hugeMeasure.m_prowessFactor, 1.0, RATIO_TOLERANCE) && isNear(zeroMeasure.m_prowessFactor, 1.0, RATIO_TOLERANCE) && isNear(hugeResult.m_totalRatio, 1.0, RATIO_TOLERANCE),
                "2부 상대 모델 · 기량 목표를 바꿔도 배율 1.0 (계산 제외)",
                std::format("큰 값 {:.6f} · 0 {:.6f} · 총 배율 {:.6f}", hugeMeasure.m_prowessFactor, zeroMeasure.m_prowessFactor, hugeResult.m_totalRatio));   // 실제 값

            // 연마 배율: 직접 만든 상태 (주스탯 1,000,000 · 무기 공격력 100,000 · 무기 줄 하나)
            constexpr double POLISH_MAIN_STAT{ 1000000.0 };    // 주스탯
            constexpr double POLISH_WEAPON_ATTACK{ 100000.0 }; // 무기 공격력
            struct PolishScenario { std::string_view m_name; Data::PolishKind m_kind; bool m_isPercent; double m_from; double m_to; double m_ratio; };   // 연마 시나리오
            const std::array<PolishScenario, 3> polishScenarios{ {
                { "무기 공격력 0.30% → 0.90%", Data::PolishKind::KIND_WEAPON_ATTACK_PERCENT, true, 0.30, 0.90, 1.0029866 },
                { "기본 공격력 600 → 1800", Data::PolishKind::KIND_BASE_ATTACK, false, 600.0, 1800.0, 1.0092522 },
                { "힘민지 3900 → 11700", Data::PolishKind::KIND_MAIN_STAT, false, 3900.0, 11700.0, 1.0038773 } } };   // 기대 배율
            for (const PolishScenario& scenario : polishScenarios)   // 시나리오마다
            {
                Core::PhaseCombatState before;                       // 연마 전
                before.m_baseMainStat = POLISH_MAIN_STAT;            // 주스탯
                before.m_baseWeaponAttack = POLISH_WEAPON_ATTACK;    // 무기 공격력
                Core::PhasePolishPart part;                          // 무기 연마 부위
                part.m_type = "무기";                                // 무기
                part.m_group = Data::PolishGroup::GROUP_WEAPON;      // 무기 묶음
                part.m_lines.push_back(Core::PhasePolishLine{ scenario.m_kind, scenario.m_from, scenario.m_isPercent, std::string{ Data::GetPolishKindName(scenario.m_kind) } });   // 줄 하나
                before.m_polishParts.push_back(part);                // 부위 추가
                Core::PhaseCombatState after{ before };              // 연마 뒤
                after.m_polishParts[0].m_lines[0].m_value = scenario.m_to;   // 수치 바꿈
                const Core::PhaseCombatResult result{ Core::CalculatePhaseCombat(std::nullopt, before, after) };   // 계산
                reporter.Check(isNear(result.m_totalRatio, scenario.m_ratio, RATIO_TOLERANCE), std::format("2부 상대 모델 · 연마 {} (배율 {:.7f})", scenario.m_name, scenario.m_ratio),
                    std::format("배율 {:.7f}", result.m_totalRatio));   // 실제 값
            }
            reporter.Note("전투력 시뮬레이터 저장 파일 보존은 CheckSaveFilePreservation에서 순수 변환 함수로 검사");   // 따로 검사
        }

        // 2부 추정 계수 · 슬롯 재련 (수치표 · 축소본 요소 값 · 재련 단계 바꾸기 · 역할별 식)
        void CheckPhaseRefine(Reporter& reporter, const std::filesystem::path& reportPath)
        {
            namespace Data = Models::CombatPhaseData;   // 2부 수치 데이터
            constexpr double TABLE_TOLERANCE{ 1e-9 };   // 표 값 비교 오차
            constexpr double RATIO_TOLERANCE{ 1e-6 };   // 배율 비교 오차
            constexpr double POWER_TOLERANCE{ 0.01 };   // 전투력 비교 오차
            const auto isNear{ [](double actual, double expected, double tolerance) { return std::abs(actual - expected) < tolerance; } };   // 오차 안인지

            // 공격 증폭력 표: 대표 단계 · 범위 밖 · 단조 증가
            struct AmplifyCase { int m_stage; double m_weapon; double m_armor; };   // 단계별 기대값
            constexpr std::array<AmplifyCase, 6> AMPLIFY_CASES{ {
                { 1, 70.0, 22.0 }, { 20, 1830.0, 609.0 }, { 25, 2679.0, 892.0 }, { 0, 0.0, 0.0 }, { -1, 0.0, 0.0 }, { 26, 0.0, 0.0 } } };   // 대표 단계 · 범위 밖
            bool isAmplifyTable{ true };   // 대표 값 일치
            for (const AmplifyCase& testCase : AMPLIFY_CASES)   // 단계마다
            {
                isAmplifyTable = isAmplifyTable && isNear(Data::GetAttackAmplify(Data::RefineGroup::GROUP_WEAPON, testCase.m_stage), testCase.m_weapon, TABLE_TOLERANCE)
                    && isNear(Data::GetAttackAmplify(Data::RefineGroup::GROUP_ARMOR, testCase.m_stage), testCase.m_armor, TABLE_TOLERANCE);   // 두 묶음
            }
            bool isIncreasing{ true };   // 단계가 오르면 값도 오름
            for (int stage{ Data::MIN_REFINE_STAGE + 1 }; stage <= Data::MAX_REFINE_STAGE; ++stage)   // 1 ~ 25단계
            {
                isIncreasing = isIncreasing && Data::GetAttackAmplify(Data::RefineGroup::GROUP_WEAPON, stage) > Data::GetAttackAmplify(Data::RefineGroup::GROUP_WEAPON, stage - 1)
                    && Data::GetAttackAmplify(Data::RefineGroup::GROUP_ARMOR, stage) > Data::GetAttackAmplify(Data::RefineGroup::GROUP_ARMOR, stage - 1);   // 앞 단계보다 큼
            }
            reporter.Check(isAmplifyTable && isIncreasing, "2부 수치표 · 공격 증폭력 (무기 1/20/25 = 70/1830/2679 · 방어구 22/609/892 · 범위 밖 0 · 단조 증가)",
                std::format("대표 {} · 증가 {}", isAmplifyTable, isIncreasing));   // 결과
            const bool isRefineGroup{ Data::FindRefineGroup("무기") == Data::RefineGroup::GROUP_WEAPON && Data::FindRefineGroup("완갑") == Data::RefineGroup::GROUP_WEAPON
                && Data::FindRefineGroup("허리띠") == Data::RefineGroup::GROUP_ARMOR && Data::FindRefineGroup("견갑") == Data::RefineGroup::GROUP_ARMOR
                && !Data::FindRefineGroup("목걸이").has_value() };   // 부위 → 묶음
            reporter.Check(isRefineGroup, "2부 수치표 · 재련 묶음 (무기 · 완갑 = 무기 / 허리띠 · 견갑 = 방어구 / 목걸이 없음)");   // 결과

            // 보석 재사용 대기시간 감소 %
            constexpr std::array<std::pair<int, double>, 6> HASTE_CASES{ { { 0, 0.0 }, { 1, 6.0 }, { 5, 14.0 }, { 6, 16.0 }, { 12, 27.0 }, { 13, 0.0 } } };   // 레벨 · 기대 %
            const bool isHaste{ std::ranges::all_of(HASTE_CASES, [&isNear](const std::pair<int, double>& testCase) { return isNear(Data::GetGemHastePercent(testCase.first), testCase.second, TABLE_TOLERANCE); }) };   // 모두 일치
            reporter.Check(isHaste, "2부 수치표 · 보석 가속 (레벨 0/1/5/6/12/13 = 0/6/14/16/27/0)");   // 결과

            // 서포터 · 딜러 역할별 식 (직접 만든 상태, 주스탯 · 무기 공격력이 없어 공격력 요소는 1)
            constexpr double SUPPORT_FROM{ 6.30 };            // 지원 합 (전)
            constexpr double SUPPORT_TO{ 6.67 };              // 지원 합 (후)
            constexpr double SUPPORT_SKILL_RATIO{ 1.011181 }; // (1.0667 ÷ 1.063)^3.2
            constexpr double SUPPORT_GEM_RATIO{ 1.003305 };   // exp(0.33 ÷ 100)
            constexpr int ROLE_GEM_LEVEL{ 8 };                // 시험 보석 레벨
            const auto makeState{ [](bool isSupporter, Data::EnchantKind kind, double value) {   // 마력 주입 줄 하나짜리 상태
                Core::PhaseCombatState state;                                            // 빈 상태
                state.m_isSupporter = isSupporter;                                       // 역할
                Core::PhaseSlot slot;                                                    // 슬롯
                slot.m_type = "목걸이";                                                  // 장신구
                slot.m_group = Data::EnchantGroup::GROUP_ACCESSORY;                      // 장신구 묶음
                slot.m_phase = Data::MIN_PHASE;                                          // 1위상
                Core::PhaseEnchantLine line;                                             // 줄
                line.m_kind = kind;                                                      // 종류
                line.m_value = value;                                                    // 수치
                line.m_isPercent = true;                                                 // % 옵션
                slot.m_lines.push_back(line);                                            // 줄 추가
                state.m_slots.push_back(slot);                                           // 슬롯 추가
                return state;                                                            // 상태 반환
            } };
            const auto totalRatio{ [](const Core::PhaseCombatState& before, const Core::PhaseCombatState& after) { return Core::CalculatePhaseCombat(std::nullopt, before, after).m_totalRatio; } };   // 총 배율
            const double supporterPower{ totalRatio(makeState(true, Data::EnchantKind::KIND_SKILL_POWER, SUPPORT_FROM), makeState(true, Data::EnchantKind::KIND_SKILL_POWER, SUPPORT_TO)) };   // 서포터의 스킬 위력 줄
            const double dealerSupport{ totalRatio(makeState(false, Data::EnchantKind::KIND_SKILL_POWER_SUPPORT, SUPPORT_FROM), makeState(false, Data::EnchantKind::KIND_SKILL_POWER_SUPPORT, SUPPORT_TO)) };   // 딜러의 지원 줄
            reporter.Check(isNear(supporterPower, 1.0, RATIO_TOLERANCE) && isNear(dealerSupport, 1.0, RATIO_TOLERANCE), "2부 상대 모델 · 역할에 안 맞는 줄은 배율 1.0 (서포터 스킬 위력 · 딜러 지원)",
                std::format("서포터 {:.6f} · 딜러 {:.6f}", supporterPower, dealerSupport));   // 실제 값
            const Core::PhaseCombatResult supportResult{ Core::CalculatePhaseCombat(std::nullopt, makeState(true, Data::EnchantKind::KIND_SKILL_POWER_SUPPORT, SUPPORT_FROM),
                makeState(true, Data::EnchantKind::KIND_SKILL_POWER_SUPPORT, SUPPORT_TO)) };   // 서포터 지원 합 변화
            const double supportSkill{ supportResult.m_ratios[static_cast<std::size_t>(Core::PhaseFactorKind::FACTOR_SKILL)] };   // 스킬 요소 배율
            reporter.Check(isNear(supportSkill, SUPPORT_SKILL_RATIO, RATIO_TOLERANCE) && isNear(supportResult.m_totalRatio, SUPPORT_SKILL_RATIO, RATIO_TOLERANCE),
                "2부 상대 모델 · 서포터 지원 합 6.30% → 6.67% (스킬 요소 1.011181)", std::format("스킬 {:.6f} · 총 {:.6f}", supportSkill, supportResult.m_totalRatio));   // 실제 값
            Core::PhaseCombatState gemBefore;                                                              // 서포터 보석 상태
            gemBefore.m_isSupporter = true;                                                                // 서포터
            gemBefore.m_gemLevels = { ROLE_GEM_LEVEL, ROLE_GEM_LEVEL };                                    // 보석 2개
            gemBefore.m_gemSlots = { Core::PhaseGemSlot::GEM_DAMAGE, Core::PhaseGemSlot::GEM_HASTE };      // 피해 칸 · 가속 칸
            bool isSupportGem{ true };                                                                     // 두 칸 모두 일치
            std::string supportGemDetail;                                                                  // 세부
            for (std::size_t index{}; index < gemBefore.m_gemLevels.size(); ++index)                       // 칸마다
            {
                Core::PhaseCombatState gemAfter{ gemBefore };                                              // 목표
                ++gemAfter.m_gemLevels[index];                                                             // 레벨 합 +1
                const Core::PhaseCombatResult result{ Core::CalculatePhaseCombat(std::nullopt, gemBefore, gemAfter) };   // 계산
                const Core::PhaseFactorKind kind{ index == 0 ? Core::PhaseFactorKind::FACTOR_GEM_DAMAGE : Core::PhaseFactorKind::FACTOR_GEM_HASTE };   // 바뀐 칸의 요소
                const double ratio{ result.m_ratios[static_cast<std::size_t>(kind)] };                     // 요소 배율
                isSupportGem = isSupportGem && isNear(ratio, SUPPORT_GEM_RATIO, RATIO_TOLERANCE);          // 요소 일치
                supportGemDetail += std::format("{:.6f} ", ratio);                                         // 실제 값
            }
            reporter.Check(isSupportGem, "2부 상대 모델 · 서포터 보석 레벨 합 +1 (보석 요소 1.003305, 피해 · 가속 칸)", supportGemDetail);   // 결과

            // 축소본: 현재 요소 값 · 재련 단계 바꾸기
            const std::optional<std::filesystem::path> fixture{ SecondUpdateFixture::FindFixture(reportPath.parent_path(), SecondUpdateFixture::ARMORY_FILE) };   // 축소본
            if (!fixture.has_value()) { reporter.Check(true, "2부 슬롯 재련 · 축소본 (건너뜀)", "축소본 없음"); return; }   // 데이터 없는 PC
            const Models::CharacterArmory armory{ Services::ParseArmory(SecondUpdateFixture::ReadText(*fixture)) };   // 실제 앱 해석기
            const Core::PhaseCombatState current{ Core::BuildPhaseState(armory) };   // 현재 상태
            const Core::PhaseMeasure measure{ Core::MeasurePhaseState(current) };    // 잰 값
            constexpr double AMPLIFY_SUM{ 7314.0 };          // 8부위 증폭력 합
            constexpr double AMPLIFY_FACTOR{ 1.548550 };     // 증폭력 요소
            constexpr double SKILL_FACTOR{ 1.068342 };       // 스킬 요소
            constexpr double GEM_DAMAGE_FACTOR{ 1.182604 };  // 보석 피해 요소
            constexpr double GEM_HASTE_FACTOR{ 1.140946 };   // 보석 가속 요소
            constexpr std::size_t REFINE_PART_COUNT{ 8 };    // 재련 부위 수
            reporter.Check(!current.m_isSupporter && current.m_refineParts.size() == REFINE_PART_COUNT && isNear(measure.m_amplify, AMPLIFY_SUM, TABLE_TOLERANCE)
                && isNear(measure.m_amplifyFactor, AMPLIFY_FACTOR, RATIO_TOLERANCE) && isNear(measure.m_skillFactor, SKILL_FACTOR, RATIO_TOLERANCE)
                && isNear(measure.m_gemDamageFactor, GEM_DAMAGE_FACTOR, RATIO_TOLERANCE) && isNear(measure.m_gemHasteFactor, GEM_HASTE_FACTOR, RATIO_TOLERANCE),
                "2부 상대 모델 · 축소본 요소 값 (딜러 8부위 · 증폭력 7314 · 1.548550 · 스킬 1.068342 · 보석 피해 1.182604 · 가속 1.140946)",
                std::format("부위 {} · 합 {} · {:.6f} · {:.6f} · {:.6f} · {:.6f}", current.m_refineParts.size(), measure.m_amplify, measure.m_amplifyFactor,
                    measure.m_skillFactor, measure.m_gemDamageFactor, measure.m_gemHasteFactor));   // 실제 값

            const auto weapon{ std::ranges::find(current.m_refineParts, std::string{ "무기" }, &Core::PhaseRefinePart::m_type) };   // 무기 부위
            if (weapon == current.m_refineParts.end()) { reporter.Check(false, "2부 상대 모델 · 재련 단계 바꾸기", "무기 부위 없음"); return; }   // 부위 없음
            const std::size_t weaponIndex{ static_cast<std::size_t>(std::distance(current.m_refineParts.begin(), weapon)) };   // 무기 번호
            constexpr int OVER_STAGE{ 30 };     // 최고 단계를 넘는 입력
            constexpr int UNDER_STAGE{ -3 };    // 최저 단계보다 낮은 입력
            Core::PhaseRefinePart part{ *weapon };                  // 목표 부위
            Core::ApplyRefineStage(part, *weapon, OVER_STAGE);      // 30
            const bool isUpper{ part.m_stage == Data::MAX_REFINE_STAGE && isNear(part.m_amplify, Data::GetAttackAmplify(part.m_group, Data::MAX_REFINE_STAGE), TABLE_TOLERANCE) };   // 25로 맞춤
            Core::ApplyRefineStage(part, *weapon, UNDER_STAGE);     // -3
            const bool isLower{ part.m_stage == Data::MIN_REFINE_STAGE && part.m_amplify == 0.0 };   // 0단계 = 증폭력 0
            Core::ApplyRefineStage(part, *weapon, weapon->m_stage); // 현재 단계로
            reporter.Check(isUpper && isLower && part == *weapon, "2부 상대 모델 · 재련 단계 30 → 25 · −3 → 0 (증폭력 0) · 현재 단계로 되돌리면 현재 부위",
                std::format("상한 {} · 하한 {} · 되돌리기 {}", isUpper, isLower, part == *weapon));   // 결과

            constexpr int FIXTURE_WEAPON_STAGE{ 20 };           // 축소본 무기 재련
            constexpr double WEAPON_UP_RATIO{ 1.041119 };       // 무기 20 → 25 배율
            constexpr double WEAPON_UP_POWER{ 6460.95 };        // 무기 20 → 25 전투력
            Core::PhaseCombatState weaponUp{ current };         // 무기만 올린 목표
            Core::ApplyRefineStage(weaponUp.m_refineParts[weaponIndex], *weapon, Data::MAX_REFINE_STAGE);   // 25단계
            const Core::PhaseCombatResult upResult{ Core::CalculatePhaseCombat(armory.m_combatPower, current, weaponUp) };   // 계산
            reporter.Check(weapon->m_stage == FIXTURE_WEAPON_STAGE && isNear(upResult.m_totalRatio, WEAPON_UP_RATIO, RATIO_TOLERANCE)
                && upResult.m_predictedPower.has_value() && isNear(*upResult.m_predictedPower, WEAPON_UP_POWER, POWER_TOLERANCE),
                "2부 상대 모델 · 무기 재련 20 → 25 (배율 1.041119 · 전투력 6460.95)",
                std::format("단계 {} · 배율 {:.6f} · 전투력 {:.2f}", weapon->m_stage, upResult.m_totalRatio, upResult.m_predictedPower.value_or(-1.0)));   // 실제 값
        }

        // 옵션 다시 뽑기를 가장 단순하게 다시 계산 (35 × 35 × 35를 순서대로 전부, 합치기 · 순열 묶기 없음)
        [[nodiscard]] Core::RerollOutcome CalculateRerollNaive(const Core::PhaseCombatState& current, std::size_t slotIndex)   // 검산용 전수 계산
        {
            namespace Data = Models::CombatPhaseData;       // 2부 수치 데이터
            namespace Infusion = Models::InfusionData;      // 마력 주입 확률
            constexpr double GAIN_LIMIT{ 1e-9 };            // 이보다 커야 오른 것으로 봄
            struct Option { Data::EnchantKind m_kind; Data::EnchantGrade m_grade; double m_chance; };   // 줄 하나의 결과
            std::vector<Option> options;                    // 종류 7 × 등급 5
            for (const Data::EnchantKind kind : Infusion::GetOptionKinds())   // 종류마다
            {
                for (std::size_t grade{}; grade < Data::ENCHANT_GRADE_COUNT; ++grade)   // 등급마다
                {
                    const Data::EnchantGrade enchantGrade{ static_cast<Data::EnchantGrade>(grade) };   // 등급 값
                    const double chance{ static_cast<double>(Infusion::GetKindChance(kind)) / Infusion::PROBABILITY_SCALE
                        * static_cast<double>(Infusion::GetGradeChance(enchantGrade)) / Infusion::PROBABILITY_SCALE };   // 줄 확률
                    options.push_back(Option{ current.m_isSupporter ? Infusion::ToSupportKind(kind) : kind, enchantGrade, chance });   // 서포터는 지원 종류
                }
            }
            Core::PhaseCombatState target{ current };       // 목표 상태
            Core::PhaseSlot& slot{ target.m_slots.at(slotIndex) };   // 다시 뽑을 부위
            slot.m_lines.resize(static_cast<std::size_t>(Infusion::LINE_COUNT));   // 주입 결과는 3줄
            Core::RerollOutcome outcome;                    // 합계
            for (const Option& first : options)             // 첫 줄
            {
                Data::EnchantKind kind{ first.m_kind };     // 첫 줄 종류
                Core::ApplyEnchantLine(slot, 0, kind, first.m_grade);   // 첫 줄 반영
                for (const Option& second : options)        // 둘째 줄
                {
                    Core::ApplyEnchantLine(slot, 1, second.m_kind, second.m_grade);   // 둘째 줄 반영
                    for (const Option& third : options)     // 셋째 줄
                    {
                        Core::ApplyEnchantLine(slot, 2, third.m_kind, third.m_grade);   // 셋째 줄 반영
                        const double gain{ Core::CalculatePhaseCombat(std::nullopt, current, target).m_totalRatio - 1.0 };   // 오른 비율
                        if (gain <= GAIN_LIMIT) continue;   // 안 오르면 제외
                        const double chance{ first.m_chance * second.m_chance * third.m_chance };   // 이 결과의 확률
                        outcome.m_successChance += chance;  // 성공 확률
                        outcome.m_expectedGain += gain * chance;   // 기대 상승
                    }
                }
            }
            return outcome;                                 // 검산 결과
        }

        // 골드당 전투력 순위: 보석 · 위상 · 옵션 다시 뽑기 항목, 정렬과 경계
        void CheckCombatEfficiency(Reporter& reporter, const std::filesystem::path& reportPath)   // 순위 검사 본체
        {
            namespace Data = Models::CombatPhaseData;       // 2부 수치 데이터
            const std::optional<std::filesystem::path> fixture{ SecondUpdateFixture::FindFixture(reportPath.parent_path(), SecondUpdateFixture::ARMORY_FILE) };   // 축소본
            if (!fixture.has_value()) { reporter.Check(true, "골드당 전투력 순위 · 축소본 (건너뜀)", "축소본 없음"); return; }   // 데이터 없는 PC
            const Models::CharacterArmory armory{ Services::ParseArmory(SecondUpdateFixture::ReadText(*fixture)) };   // 실제 앱 해석기
            const Core::PhaseCombatState current{ Core::BuildPhaseState(armory) };   // 현재 상태
            const std::vector<bool>& bounds{ armory.m_gemBounds };   // 귀속 여부

            // 귀속 보석 해석
            constexpr std::size_t GEM_COUNT{ 11 };          // 장착 보석 수
            constexpr std::ptrdiff_t BOUND_COUNT{ 8 };      // 귀속 수
            constexpr std::ptrdiff_t TRADABLE_COUNT{ 3 };   // 거래 가능 수
            const std::ptrdiff_t boundCount{ std::ranges::count(bounds, true) };       // 실제 귀속 수
            const std::ptrdiff_t tradableCount{ std::ranges::count(bounds, false) };   // 실제 거래 가능 수
            reporter.Check(bounds.size() == GEM_COUNT && boundCount == BOUND_COUNT && tradableCount == TRADABLE_COUNT, "골드당 순위 · 축소본 귀속 보석 (11개 중 귀속 8 · 거래 가능 3)",
                std::format("크기 {} · 귀속 {} · 거래 가능 {}", bounds.size(), boundCount, tradableCount));   // 실제 값

            constexpr int LOWER_GEM_LEVEL{ 8 };                   // 낀 보석 레벨
            constexpr int UPPER_GEM_LEVEL{ 9 };                  // 올릴 레벨
            constexpr std::int64_t LOW_PRICE{ 282'990 };    // 8레벨 최저가
            constexpr std::int64_t HIGH_PRICE{ 829'999 };   // 9레벨 최저가
            constexpr double RELIC_CORE_PRICE{ 1066.0 };    // 보구 마력핵 시세
            constexpr double ACCESSORY_CORE_PRICE{ 592.0 };   // 장신구 마력핵 시세
            Core::EfficiencyPrices prices;                  // 시세
            prices.m_gemPrices = { { LOWER_GEM_LEVEL, LOW_PRICE }, { UPPER_GEM_LEVEL, HIGH_PRICE } };   // 보석 시세
            prices.m_corePrices.at(static_cast<std::size_t>(Data::EnchantGroup::GROUP_RELIC)) = RELIC_CORE_PRICE;           // 보구
            prices.m_corePrices.at(static_cast<std::size_t>(Data::EnchantGroup::GROUP_ACCESSORY)) = ACCESSORY_CORE_PRICE;   // 장신구

            const std::vector<Core::EfficiencyItem> items{ Core::BuildEfficiencyItems(current, bounds, prices) };   // 전체 순위
            const auto findItem{ [](const std::vector<Core::EfficiencyItem>& list, auto condition) -> const Core::EfficiencyItem* {   // 조건에 맞는 첫 항목
                const auto found{ std::ranges::find_if(list, condition) };   // 찾기
                return found == list.end() ? nullptr : &*found;              // 없으면 빈 포인터
            } };

            // 보석 항목 4묶음
            constexpr double GAIN_TOLERANCE{ 5e-5 };        // % 표기 오차 (소수 넷째 자리)
            constexpr double PER_PERCENT_TOLERANCE{ 1.0 };  // 1%당 골드 오차
            struct GemCase { Core::PhaseGemSlot m_slot; bool m_isBound; std::size_t m_count; double m_gain; double m_gold; std::optional<double> m_perPercent; };   // 기대값
            const std::array<GemCase, 4> gemCases{ {
                { Core::PhaseGemSlot::GEM_DAMAGE, false, 2, 0.4470, static_cast<double>(HIGH_PRICE - LOW_PRICE), 1'223'731.0 },   // 피해 거래 가능
                { Core::PhaseGemSlot::GEM_DAMAGE, true, 4, 0.4470, static_cast<double>(HIGH_PRICE), std::nullopt },                // 피해 귀속
                { Core::PhaseGemSlot::GEM_HASTE, false, 1, 0.4829, static_cast<double>(HIGH_PRICE - LOW_PRICE), 1'132'866.0 },    // 가속 거래 가능
                { Core::PhaseGemSlot::GEM_HASTE, true, 4, 0.4829, static_cast<double>(HIGH_PRICE), std::nullopt } } };             // 가속 귀속
            bool isGemItems{ true };                        // 모두 일치
            std::string gemDetail;                          // 실제 값
            for (const GemCase& testCase : gemCases)        // 묶음마다
            {
                const Core::EfficiencyItem* item{ findItem(items, [&testCase](const Core::EfficiencyItem& entry) {   // 칸 · 귀속이 같은 보석 항목
                    return entry.m_kind == Core::EfficiencyKind::EFFICIENCY_GEM && entry.m_gemSlot == testCase.m_slot && entry.m_isBound == testCase.m_isBound; }) };
                if (item == nullptr || !item->m_gold.has_value() || !item->m_goldPerPercent.has_value()) { isGemItems = false; gemDetail += "없음 / "; continue; }   // 항목 없음
                const double perPercent{ testCase.m_perPercent.value_or(testCase.m_gold / item->m_gainPercent) };   // 귀속은 골드 ÷ 상승
                isGemItems = isGemItems && item->m_from == LOWER_GEM_LEVEL && item->m_to == UPPER_GEM_LEVEL && item->m_count == testCase.m_count
                    && std::abs(item->m_gainPercent - testCase.m_gain) < GAIN_TOLERANCE && std::abs(*item->m_gold - testCase.m_gold) < PER_PERCENT_TOLERANCE
                    && std::abs(*item->m_goldPerPercent - perPercent) < PER_PERCENT_TOLERANCE;   // 값 비교
                gemDetail += std::format("×{} +{:.4f}% {:.0f}G 1%당 {:.0f} / ", item->m_count, item->m_gainPercent, *item->m_gold, *item->m_goldPerPercent);   // 실제 값
            }
            reporter.Check(isGemItems, "골드당 순위 · 보석 8 → 9 (피해 +0.4470% 1,223,731 G · 가속 +0.4829% 1,132,866 G · 귀속 829,999 G · 묶음 2/4/1/4)", gemDetail);   // 결과
            const std::vector<int> levels{ Core::GetNeededGemLevels(current, bounds) };   // 조회할 레벨
            reporter.Check(levels == std::vector<int>{ LOWER_GEM_LEVEL, UPPER_GEM_LEVEL }, "골드당 순위 · 조회할 보석 레벨 {8, 9}", std::format("개수 {}", levels.size()));   // 결과

            // 옵션 다시 뽑기: 기대값 3부위
            constexpr double CHANCE_TOLERANCE{ 5e-7 };      // 확률 오차 (소수 여섯째 자리)
            constexpr double EXPECTED_TOLERANCE{ 5e-9 };    // 기대 상승 오차 (소수 여덟째 자리)
            const auto findSlot{ [&current](std::string_view type) {   // 종류로 부위 번호 찾기
                return static_cast<std::size_t>(std::ranges::distance(current.m_slots.begin(), std::ranges::find(current.m_slots, type, &Core::PhaseSlot::m_type))); } };
            struct RerollCase { std::string_view m_type; double m_chance; double m_gain; };   // 기대값
            constexpr std::array<RerollCase, 3> REROLL_CASES{ { { "팔찌", 0.073425, 0.00011502 }, { "목걸이", 0.013384, 0.00001423 }, { "성물", 0.339554, 0.00141671 } } };   // 세라 파이썬 값
            bool isReroll{ true };                          // 모두 일치
            std::string rerollDetail;                       // 실제 값
            for (const RerollCase& testCase : REROLL_CASES)   // 부위마다
            {
                const std::size_t index{ findSlot(testCase.m_type) };   // 부위 번호
                const Core::RerollOutcome outcome{ Core::CalculateReroll(current, index) };   // 앱 계산
                isReroll = isReroll && index < current.m_slots.size() && std::abs(outcome.m_successChance - testCase.m_chance) < CHANCE_TOLERANCE
                    && std::abs(outcome.m_expectedGain - testCase.m_gain) < EXPECTED_TOLERANCE;   // 값 비교
                rerollDetail += std::format("{} P {:.6f} G {:.8f} / ", testCase.m_type, outcome.m_successChance, outcome.m_expectedGain);   // 실제 값
            }
            reporter.Check(isReroll, "골드당 순위 · 옵션 다시 뽑기 (팔찌 · 목걸이 · 성물 성공 확률 · 기대 상승)", rerollDetail);   // 결과

            // 전수 계산으로 검산 (딜러 성물, 서포터 목걸이)
            constexpr double NAIVE_TOLERANCE{ 1e-9 };       // 두 계산의 허용 차이
            const auto compareNaive{ [&reporter, NAIVE_TOLERANCE](const Core::PhaseCombatState& state, std::size_t index, std::string_view name) {   // 앱 ↔ 전수 비교
                const Core::RerollOutcome fast{ Core::CalculateReroll(state, index) };    // 앱 계산
                const Core::RerollOutcome naive{ CalculateRerollNaive(state, index) };    // 전수 계산
                reporter.Check(fast.m_successChance > 0.0 && std::abs(fast.m_successChance - naive.m_successChance) < NAIVE_TOLERANCE
                    && std::abs(fast.m_expectedGain - naive.m_expectedGain) < NAIVE_TOLERANCE, name,
                    std::format("앱 P {:.9f} G {:.11f} · 전수 P {:.9f} G {:.11f}", fast.m_successChance, fast.m_expectedGain, naive.m_successChance, naive.m_expectedGain));   // 실제 값
            } };
            compareNaive(current, findSlot("성물"), "골드당 순위 · 다시 뽑기 = 35×35×35 전수 계산 (딜러 성물)");   // 딜러
            Core::PhaseCombatState supporter{ current };    // 같은 장비의 서포터
            supporter.m_isSupporter = true;                 // 역할만 바꿈
            compareNaive(supporter, findSlot("목걸이"), "골드당 순위 · 서포터는 지원 줄로 다시 뽑기 (전수 계산과 같음)");   // 서포터

            // 위상 비용
            constexpr double PHASE_GOLD_TOLERANCE{ 0.1 };   // 골드 오차
            struct PhaseCase { std::string_view m_type; int m_from; double m_gold; };   // 기대값
            constexpr std::array<PhaseCase, 2> PHASE_CASES{ { { "목걸이", 1, 200'953.5 }, { "인장", 4, 437'325.9 } } };   // 평균 비용
            bool isPhaseGold{ true };                       // 모두 일치
            std::string phaseDetail;                        // 실제 값
            for (const PhaseCase& testCase : PHASE_CASES)   // 부위마다
            {
                const Core::EfficiencyItem* item{ findItem(items, [&testCase](const Core::EfficiencyItem& entry) {   // 그 부위의 위상 항목
                    return entry.m_kind == Core::EfficiencyKind::EFFICIENCY_PHASE && entry.m_slotName == testCase.m_type; }) };
                const double gold{ item != nullptr ? item->m_gold.value_or(0.0) : 0.0 };   // 실제 비용
                isPhaseGold = isPhaseGold && item != nullptr && item->m_from == testCase.m_from && item->m_to == testCase.m_from + 1 && std::abs(gold - testCase.m_gold) < PHASE_GOLD_TOLERANCE;   // 비교
                phaseDetail += std::format("{} {:.1f} G / ", testCase.m_type, gold);   // 실제 값
            }
            reporter.Check(isPhaseGold, "골드당 순위 · 위상 평균 비용 (목걸이 1 → 2 200,953.5 G · 인장 4 → 5 437,325.9 G)", phaseDetail);   // 결과

            // 정렬: 상태(이득 → 시세 있음 → 시세 없음) 순, 시세가 있으면 1%당 골드 오름차순
            const auto isSorted{ [](const std::vector<Core::EfficiencyItem>& list) {   // 순서 확인
                return std::ranges::is_sorted(list, [](const Core::EfficiencyItem& left, const Core::EfficiencyItem& right) {   // 앞뒤 비교
                    if (left.m_priceState != right.m_priceState) return left.m_priceState < right.m_priceState;   // 상태 순
                    return left.m_priceState == Core::EfficiencyPriceState::PRICE_KNOWN && *left.m_goldPerPercent < *right.m_goldPerPercent;   // 1%당 골드 순
                });
            } };
            const auto countState{ [](const std::vector<Core::EfficiencyItem>& list, Core::EfficiencyPriceState state) {   // 상태별 개수
                return std::ranges::count(list, state, &Core::EfficiencyItem::m_priceState); } };
            reporter.Check(!items.empty() && isSorted(items) && countState(items, Core::EfficiencyPriceState::PRICE_KNOWN) == std::ssize(items),
                "골드당 순위 · 1%당 골드 오름차순", std::format("항목 {}", items.size()));   // 결과

            Core::EfficiencyPrices profitPrices{ prices };  // 9레벨이 8레벨보다 싼 시세
            profitPrices.m_gemPrices = { { LOWER_GEM_LEVEL, HIGH_PRICE }, { UPPER_GEM_LEVEL, LOW_PRICE } };   // 뒤바꿈
            const std::vector<Core::EfficiencyItem> profitItems{ Core::BuildEfficiencyItems(current, bounds, profitPrices) };   // 순위
            constexpr std::ptrdiff_t PROFIT_COUNT{ 2 };     // 거래 가능 묶음 수 (피해 · 가속)
            reporter.Check(profitItems.size() > 1 && isSorted(profitItems) && countState(profitItems, Core::EfficiencyPriceState::PRICE_PROFIT) == PROFIT_COUNT
                && profitItems[0].m_priceState == Core::EfficiencyPriceState::PRICE_PROFIT && !profitItems[0].m_isBound && !profitItems[0].m_goldPerPercent.has_value()
                && profitItems[1].m_priceState == Core::EfficiencyPriceState::PRICE_PROFIT && !profitItems[1].m_isBound,
                "골드당 순위 · 윗 레벨이 더 싸면 이득으로 맨 위", std::format("이득 {}", countState(profitItems, Core::EfficiencyPriceState::PRICE_PROFIT)));   // 결과

            Core::EfficiencyPrices gemOnly;                 // 마력핵 시세 없음
            gemOnly.m_gemPrices = prices.m_gemPrices;       // 보석만
            const std::vector<Core::EfficiencyItem> gemOnlyItems{ Core::BuildEfficiencyItems(current, bounds, gemOnly) };   // 순위
            const std::vector<Core::EfficiencyItem> noPriceItems{ Core::BuildEfficiencyItems(current, bounds, Core::EfficiencyPrices{}) };   // 시세가 아예 없음
            constexpr std::ptrdiff_t GEM_ITEM_KINDS{ 4 };   // 보석 묶음 수
            reporter.Check(isSorted(gemOnlyItems) && countState(gemOnlyItems, Core::EfficiencyPriceState::PRICE_KNOWN) == GEM_ITEM_KINDS
                && !gemOnlyItems.empty() && gemOnlyItems.back().m_priceState == Core::EfficiencyPriceState::PRICE_UNKNOWN && !gemOnlyItems.back().m_gold.has_value()
                && !noPriceItems.empty() && countState(noPriceItems, Core::EfficiencyPriceState::PRICE_UNKNOWN) == std::ssize(noPriceItems),
                "골드당 순위 · 시세 없는 항목은 맨 아래", std::format("보석만 {} 중 시세 있음 {}", gemOnlyItems.size(), countState(gemOnlyItems, Core::EfficiencyPriceState::PRICE_KNOWN)));   // 결과

            // 최고 단계 · 위상 정보 없음 · 빈 상태
            const auto countKind{ [](const std::vector<Core::EfficiencyItem>& list, Core::EfficiencyKind kind) {   // 종류별 개수
                return std::ranges::count(list, kind, &Core::EfficiencyItem::m_kind); } };
            Core::PhaseCombatState maxState{ current };     // 최고 단계 상태
            std::ranges::fill(maxState.m_gemLevels, Data::MAX_GEM_LEVEL);   // 보석 12레벨
            for (Core::PhaseSlot& slot : maxState.m_slots) Core::ApplySlotPhase(slot, Data::MAX_PHASE);   // 11위상
            const std::vector<Core::EfficiencyItem> maxItems{ Core::BuildEfficiencyItems(maxState, bounds, prices) };   // 순위
            reporter.Check(countKind(maxItems, Core::EfficiencyKind::EFFICIENCY_GEM) == 0 && countKind(maxItems, Core::EfficiencyKind::EFFICIENCY_PHASE) == 0
                && countKind(maxItems, Core::EfficiencyKind::EFFICIENCY_REROLL) > 0 && Core::GetNeededGemLevels(maxState, bounds).empty(),
                "골드당 순위 · 12레벨 보석 · 11위상은 보석 · 위상 항목 없음 (다시 뽑기는 있음)", std::format("남은 항목 {}", maxItems.size()));   // 결과

            Core::PhaseCombatState unknownState{ current };   // 위상 정보 없는 상태
            for (Core::PhaseSlot& slot : unknownState.m_slots) slot.m_phase = 0;   // 위상 0
            const std::vector<Core::EfficiencyItem> unknownItems{ Core::BuildEfficiencyItems(unknownState, bounds, prices) };   // 순위
            reporter.Check(!unknownItems.empty() && countKind(unknownItems, Core::EfficiencyKind::EFFICIENCY_GEM) == std::ssize(unknownItems),
                "골드당 순위 · 위상 0 부위는 빠짐", std::format("남은 항목 {}", unknownItems.size()));   // 결과
            const Core::PhaseCombatState emptyState;        // 빈 상태
            reporter.Check(Core::BuildEfficiencyItems(emptyState, {}, prices).empty() && Core::GetNeededGemLevels(emptyState, {}).empty(), "골드당 순위 · 빈 상태면 빈 목록");   // 결과

            // 걸린 시간 (화면 스레드에서 도는 계산이라 기록만, 판정하지 않음)
            using Clock = std::chrono::steady_clock;        // 시계
            constexpr int TIMING_RUNS{ 5 };                 // 반복 횟수
            double slowest{};                               // 가장 느린 시간
            double total{};                                 // 합
            for (int run{}; run < TIMING_RUNS; ++run)       // 반복
            {
                const Clock::time_point start{ Clock::now() };   // 시작
                const std::size_t count{ Core::BuildEfficiencyItems(current, bounds, prices).size() };   // 계산
                const double elapsed{ std::chrono::duration<double, std::milli>(Clock::now() - start).count() };   // 걸린 ms
                if (count == 0) return;                     // 결과를 써서 계산이 지워지지 않게 함
                slowest = std::max(slowest, elapsed);       // 최대
                total += elapsed;                           // 합
            }
            reporter.Note(std::format("골드당 순위 계산 시간 (부위 {}개, {}회): 평균 {:.1f} ms · 최대 {:.1f} ms", current.m_slots.size(), TIMING_RUNS, total / TIMING_RUNS, slowest));   // 기록
        }

        // 4. 자산 계산: 재료 7종만 · 묶음 아님 · 한 재료 실패는 나머지 반영 · API 오류는 위로
        void CheckAssetFetch(Reporter& reporter)
        {
            constexpr int EXPECTED_REQUESTS{ 14 };               // 재료 7종 × 2
            constexpr std::size_t EXPECTED_CALLS{ 7 };           // GetPrice 호출 수
            constexpr std::size_t EXPECTED_KEYS_AFTER_FAIL{ 6 }; // 하나 실패 뒤 반영된 재료 수
            constexpr std::string_view SHARD_NAME{ "운명의 파편 주머니" };   // 거래소에 없는 재료
            const std::array<std::string_view, EXPECTED_CALLS> expectedNames{ "생명의 파괴석", "생명의 수호석", "루멘테르 융화 재료", "위대한 불씨", "위대한 바늘", "장신구 마력핵", "보구 마력핵" };   // 조회해야 할 이름

            MemoryRepository repository;                                       // 메모리 저장소
            Services::AssetCalculationService service{ repository };           // 자산 서비스
            FakeMarketAPI api;                                                 // 가짜 API
            service.FetchMarketPrices(api);                                    // 시세 갱신
            bool isNames{ api.m_priceCalls.size() == EXPECTED_CALLS };         // 호출 7번
            bool isNoBundle{ true };                                           // 묶음 아님
            bool isNoShard{ true };                                            // 파편 주머니 호출 없음
            for (const FakeMarketAPI::PriceCall& call : api.m_priceCalls)      // 호출마다
            {
                isNames = isNames && std::ranges::contains(expectedNames, std::string_view{ call.m_name });   // 기대 이름 안
                isNoBundle = isNoBundle && !call.m_isBundle;                   // 묶음 false
                isNoShard = isNoShard && call.m_name != SHARD_NAME && !call.m_isShard;   // 파편 주머니 아님
            }
            reporter.Check(service.GetRequestCount() == EXPECTED_REQUESTS && isNames && isNoBundle && isNoShard, "2부 자산 계산 · 요청 수 14 · 재료 7종만 · 묶음 아님 · 파편 주머니 호출 없음",
                std::format("요청 수 {} · 호출 {}번", service.GetRequestCount(), api.m_priceCalls.size()));   // 결과

            // 한 재료가 runtime_error → 나머지 6개 반영
            MemoryRepository failRepository;                                   // 메모리 저장소
            Services::AssetCalculationService failService{ failRepository };   // 자산 서비스
            FakeMarketAPI failApi;                                             // 가짜 API
            failApi.m_runtimeFailName = "위대한 불씨";                          // 이 재료만 실패
            failService.FetchMarketPrices(failApi);                            // 시세 갱신 (예외 없이 끝나야 함)
            const auto topPrices{ failService.GetTopPrices() };                // 반영된 단가
            reporter.Check(topPrices.size() == EXPECTED_KEYS_AFTER_FAIL && !topPrices.contains("Ember") && topPrices.contains("Needle"), "2부 자산 계산 · 한 재료 시세 없음이어도 나머지 6개 반영", std::format("{}개", topPrices.size()));   // 결과

            // APIRequestException은 위로 전달
            MemoryRepository throwRepository;                                  // 메모리 저장소
            Services::AssetCalculationService throwService{ throwRepository }; // 자산 서비스
            FakeMarketAPI throwApi;                                            // 가짜 API
            throwApi.m_requestFailName = "생명의 수호석";                       // 이 재료에서 요청 오류
            bool isPropagated{};                                               // 위로 전달됐는지
            try { throwService.FetchMarketPrices(throwApi); }                  // 시세 갱신
            catch (const APIRequestException&) { isPropagated = true; }        // 기대한 오류
            reporter.Check(isPropagated && !throwService.HasPrices(), "2부 자산 계산 · APIRequestException은 위로 전달 (부분 반영 없음)", std::format("{}", isPropagated));   // 결과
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

        // ===== 재련 시뮬레이터 2부 슬롯 재련 (확률표 · 장인의 기운 · 몬테카를로 · 시세 5종) =====
        void CheckRefineTables(Reporter& reporter)
        {
            // 확률 구간 7개 (시작 단계 범위 → 만분율)
            struct RateBand
            {
                int m_first;   // 구간 첫 시작 단계
                int m_last;    // 구간 마지막 시작 단계
                int m_rate;    // 기대 성공 확률 (만분율)
            };
            constexpr std::size_t BAND_COUNT{ 7 };   // 구간 수
            constexpr std::array<RateBand, BAND_COUNT> BANDS{ { { 0, 4, 3000 }, { 5, 10, 2000 }, { 11, 12, 1000 }, { 13, 15, 800 }, { 16, 18, 600 }, { 19, 21, 300 }, { 22, 24, 150 } } };   // 정재 제보 표
            constexpr int LAST_FROM_STAGE{ 24 };      // 마지막 시작 단계 (24 → 25)
            constexpr int OUT_OF_RANGE_HIGH{ 25 };    // 범위 밖 (시작 단계로는 불가)
            constexpr int OUT_OF_RANGE_LOW{ -1 };     // 범위 밖
            constexpr int SUPPORT_FACTOR{ 2 };        // 선택 재료 배수

            int wrongRates{};      // 틀린 단계 수
            int checkedStages{};   // 확인한 단계 수
            for (const RateBand& band : BANDS)   // 구간마다
            {
                for (int stage{ band.m_first }; stage <= band.m_last; ++stage)   // 구간 안 단계마다
                {
                    ++checkedStages;                                               // 확인 수
                    if (Refine::GetSuccessRate(stage, false) != band.m_rate) ++wrongRates;   // 확률이 다름
                }
            }
            const bool isOutside{ Refine::GetSuccessRate(OUT_OF_RANGE_HIGH, false) == 0 && Refine::GetSuccessRate(OUT_OF_RANGE_LOW, false) == 0 };   // 범위 밖은 0
            reporter.Check(checkedStages == LAST_FROM_STAGE + 1 && wrongRates == 0 && isOutside, "재련 확률표 (0 ~ 24단계 7구간 · 25 · -1은 0)", std::format("{}단계 · 틀림 {}", checkedStages, wrongRates));   // 결과

            int wrongSupport{};   // 선택 재료가 2배가 아닌 단계 수
            for (int stage{ OUT_OF_RANGE_LOW }; stage <= OUT_OF_RANGE_HIGH; ++stage)   // 범위 밖 포함 전부
            {
                if (Refine::GetSuccessRate(stage, true) != SUPPORT_FACTOR * Refine::GetSuccessRate(stage, false)) ++wrongSupport;   // 2배 확인
            }
            reporter.Check(wrongSupport == 0, "재련 선택 재료 확률 2배 (모든 단계)", std::format("틀림 {}", wrongSupport));   // 결과

            // 장기백 · 기대 시도
            struct TryCase
            {
                int m_rate;           // 성공 확률 (만분율)
                int m_maxTries;       // 기대 장기백
                double m_expected;    // 기대 시도 수
                double m_tolerance;   // 허용 오차
            };
            constexpr std::size_t TRY_CASE_COUNT{ 7 };   // 확률 종류 수
            constexpr double TIGHT_TOLERANCE{ 0.001 };   // 일반 허용 오차
            constexpr double LOOSE_TOLERANCE{ 0.01 };    // 1.5% 허용 오차
            constexpr std::array<TryCase, TRY_CASE_COUNT> TRY_CASES{ { { 3000, 5, 2.7731, TIGHT_TOLERANCE }, { 2000, 6, 3.6893, TIGHT_TOLERANCE }, { 1000, 11, 6.8619, TIGHT_TOLERANCE },
                { 800, 14, 8.6099, TIGHT_TOLERANCE }, { 600, 18, 11.1947, TIGHT_TOLERANCE }, { 300, 35, 21.854, TIGHT_TOLERANCE }, { 150, 68, 42.81, LOOSE_TOLERANCE } } };   // 세라 B 계산값
            std::string tryFailures;   // 틀린 것
            for (const TryCase& testCase : TRY_CASES)   // 확률마다
            {
                const int maxTries{ Services::RefineCalculator::CalculateMaxTries(testCase.m_rate) };                    // 장기백
                const double expected{ Services::RefineCalculator::CalculateExpectedTries(testCase.m_rate) };            // 기대 시도
                if (maxTries != testCase.m_maxTries || std::abs(expected - testCase.m_expected) > testCase.m_tolerance)   // 다름
                {
                    tryFailures += std::format(" [{}: 장기백 {} (정답 {}) · 기대 {:.4f} (정답 {})]", testCase.m_rate, maxTries, testCase.m_maxTries, expected, testCase.m_expected);   // 기록
                }
            }
            reporter.Check(tryFailures.empty(), "재련 장기백 · 기대 시도 (3000 ~ 150)", tryFailures);   // 결과

            // 한 슬롯 0 → 25 · 선택 재료 없음 · 비용표 전부 0
            constexpr double FULL_EXPECTED{ 303.1 };      // 0 → 25 기대 시도 합
            constexpr double FULL_TOLERANCE{ 0.2 };       // 허용 오차
            constexpr int FULL_MAX_TRIES{ 488 };          // 0 → 25 장기백 합
            constexpr int FULL_MISSING_STAGES{ 25 };      // 비용 미입력 단계 수
            Models::RefineRequest request;   // 입력 (나머지 슬롯은 0 → 0이라 계산 대상 아님)
            Models::RefineSlotSetting& weapon{ request.m_slots[static_cast<std::size_t>(Models::RefineSlot::SLOT_WEAPON)] };   // 무기 슬롯
            weapon.m_start = Refine::MIN_STAGE;    // 0단계부터
            weapon.m_target = Refine::MAX_STAGE;   // 25단계까지
            const Models::RefineCostTable emptyCosts{};          // 비용표 전부 0
            const Models::RefinePrices noPrices{};               // 시세 없음
            const Models::MaterialAmounts noHoldings{};          // 보유 없음
            const Models::RefineResult full{ Services::RefineCalculator::Calculate(request, emptyCosts, noPrices, noHoldings) };   // 계산
            const Models::RefineSlotResult& weaponResult{ full.m_slots[static_cast<std::size_t>(Models::RefineSlot::SLOT_WEAPON)] };   // 무기 결과
            reporter.Check(full.m_failure == Models::RefineFailure::FAILURE_NONE && std::abs(weaponResult.m_expectedTries - FULL_EXPECTED) <= FULL_TOLERANCE && weaponResult.m_maxTries == FULL_MAX_TRIES,
                "재련 한 슬롯 0 → 25 (기대 시도 ≈ 303.1 · 장기백 합 488)", std::format("기대 {:.3f} · 장기백 {}", weaponResult.m_expectedTries, weaponResult.m_maxTries));   // 결과
            reporter.Check(!full.m_totalCost.has_value() && full.m_missingCostStages == FULL_MISSING_STAGES && full.m_distribution.m_meanTries > 0.0 && !full.m_distribution.m_meanCost.has_value(),
                "재련 비용표 전부 0 (총 골드 없음 · 비용 미입력 25단계 · 시도 분포는 있음 · 평균 골드 없음)", std::format("미입력 {}", full.m_missingCostStages));   // 결과

            // 비용 입력: 무기 구간 0에 1회 골드 100 → 0 → 1 기대 골드 = 100 × 2.7731
            constexpr double ONE_STAGE_GOLD{ 100.0 };        // 1회 시도 골드
            constexpr double ONE_STAGE_EXPECTED{ 277.31 };   // 기대 골드
            constexpr double ONE_STAGE_TOLERANCE{ 0.05 };    // 허용 오차
            constexpr double GOLD_UNIT_PRICE{ 1.0 };         // 골드 1은 1골드
            Models::RefineCostTable costs{};                 // 비용표
            costs[Refine::ToKindIndex(Refine::EquipmentKind::KIND_WEAPON)][0].m_amounts[static_cast<std::size_t>(Models::RefineCostField::FIELD_GOLD)] = ONE_STAGE_GOLD;   // 구간 0 골드
            Models::RefinePrices goldPrices{};               // 골드 단가
            goldPrices.m_prices[Refine::ToIndex(Refine::RefineMaterial::MATERIAL_GOLD)] = GOLD_UNIT_PRICE;   // 골드 = 1
            Models::RefineRequest oneStage;                  // 0 → 1 입력
            oneStage.m_slots[static_cast<std::size_t>(Models::RefineSlot::SLOT_WEAPON)].m_target = 1;   // 목표 1단계
            const Models::RefineResult oneResult{ Services::RefineCalculator::Calculate(oneStage, costs, goldPrices, noHoldings) };   // 계산
            reporter.Check(oneResult.m_totalCost.has_value() && std::abs(*oneResult.m_totalCost - ONE_STAGE_EXPECTED) <= ONE_STAGE_TOLERANCE,
                "재련 비용 입력 (무기 구간 0 골드 100 → 0 → 1 기대 골드 ≈ 277.31)", oneResult.m_totalCost.has_value() ? std::format("{:.3f}", *oneResult.m_totalCost) : std::string{ "없음" });   // 결과

            // 실패 이유
            Models::RefineRequest regression;   // 목표 < 현재
            Models::RefineSlotSetting& regressionSlot{ regression.m_slots[static_cast<std::size_t>(Models::RefineSlot::SLOT_WEAPON)] };   // 무기 슬롯
            regressionSlot.m_start = 5;    // 현재 5
            regressionSlot.m_target = 3;   // 목표 3
            Models::RefineRequest noSlot;       // 선택한 슬롯 없음
            for (Models::RefineSlotSetting& slot : noSlot.m_slots) { slot.m_isSelected = false; slot.m_target = 1; }   // 전부 선택 해제
            const Models::RefineRequest sameStage;   // 모두 목표 = 현재 (0 = 0)
            const bool isFailureOk{ Services::RefineCalculator::Calculate(regression, emptyCosts, noPrices, noHoldings).m_failure == Models::RefineFailure::FAILURE_REGRESSION
                && Services::RefineCalculator::Calculate(noSlot, emptyCosts, noPrices, noHoldings).m_failure == Models::RefineFailure::FAILURE_NO_SLOT
                && Services::RefineCalculator::Calculate(sameStage, emptyCosts, noPrices, noHoldings).m_failure == Models::RefineFailure::FAILURE_NO_SLOT };   // 세 경우
            reporter.Check(isFailureOk, "재련 계산 실패 이유 (목표 < 현재 = 되돌림 · 포함 슬롯 없음 · 목표 = 현재 = 슬롯 없음)");   // 결과

            // 고정 시드: 같은 입력은 같은 분포 · 10% ≤ 중앙 ≤ 90% ≤ 장기백 합
            const Models::RefineResult again{ Services::RefineCalculator::Calculate(request, emptyCosts, noPrices, noHoldings) };   // 같은 입력 다시
            const Models::RefineDistribution& first{ full.m_distribution };   // 첫 결과
            const Models::RefineDistribution& second{ again.m_distribution }; // 두 번째 결과
            const bool isSame{ first.m_meanTries == second.m_meanTries && first.m_luckyTries == second.m_luckyTries && first.m_medianTries == second.m_medianTries && first.m_unluckyTries == second.m_unluckyTries };   // 같은 분포
            const bool isOrdered{ first.m_luckyTries <= first.m_medianTries && first.m_medianTries <= first.m_unluckyTries && first.m_unluckyTries <= full.m_maxTries };   // 순서
            reporter.Check(isSame && isOrdered, "재련 몬테카를로 (같은 입력 = 같은 분포 · 10% ≤ 중앙 ≤ 90% ≤ 장기백 합)",
                std::format("{} · {} · {} · 장기백 {}", first.m_luckyTries, first.m_medianTries, first.m_unluckyTries, full.m_maxTries));   // 결과

            // 시세 갱신 1회 = GetPrice 5번 (골드 제외, 가짜 API)
            constexpr std::size_t EXPECTED_PRICE_CALLS{ 5 };   // 재료 5종
            const Services::MarketRefineSimulationService service;   // 재련 시뮬레이터 모델 (읽기만, 저장 안 함)
            FakeMarketAPI api;                                        // 가짜 API
            const auto quotes{ service.FetchPrices(api) };            // 시세 갱신
            reporter.Check(api.m_priceCalls.size() == EXPECTED_PRICE_CALLS && quotes.size() == EXPECTED_PRICE_CALLS, "재련 시세 갱신 1회 = GetPrice 5번 (골드 제외)", std::format("{}번 · 시세 {}건", api.m_priceCalls.size(), quotes.size()));   // 결과
        }

        // 귀속재료 계산기: 재료 가치 = (상위 + 하위) × 단가 (불러올 때 합치는 함수는 파일 안 전용이라 직접 못 부름)
        void CheckMaterialValue(Reporter& reporter)
        {
            constexpr double TOP_AMOUNT{ 3.0 };          // 상위 수량
            constexpr double BOTTOM_AMOUNT{ 2.0 };       // 하위 수량
            constexpr double UNIT_PRICE{ 10.0 };         // 단가
            constexpr double EXPECTED_VALUE{ 50.0 };     // (3 + 2) × 10
            constexpr double HALF_TOP{ 1.0 };            // 소수 단가 확인용 상위 수량
            constexpr double HALF_BOTTOM{ 1.0 };         // 소수 단가 확인용 하위 수량
            constexpr double HALF_PRICE{ 10.5 };         // 소수 단가
            constexpr double HALF_EXPECTED{ 21.0 };      // floor((1 + 1) × 10.5), 따로 내림하면 20
            const std::string_view characterName{ "테스트" };   // 캐릭터 이름
            const auto valueOf{ [&characterName](double top, double bottom, double price)
            {
                MemoryRepository repository;                                      // 메모리 저장소
                Models::Character character;                                      // 캐릭터
                character.GetMaterial("LifeDest").SetTopQty(top);                 // 상위 수량
                character.GetMaterial("LifeDest").SetBottomQty(bottom);           // 하위 수량
                std::unordered_map<std::string, Models::Character> characters;    // 캐릭터 목록
                characters.emplace(std::string{ characterName }, std::move(character));   // 추가
                repository.GetData().SetCharacters(std::move(characters));        // 저장소에 넣음
                Services::AssetCalculationService service{ repository };          // 자산 서비스
                FakeMarketAPI api;                                                // 가짜 API
                api.m_price = price;                                              // 모든 재료 같은 단가
                service.FetchMarketPrices(api);                                   // 단가 갱신
                service.CalculateCharacterAssets(characterName);                  // 재료 가치 계산
                const Models::ItemData& item{ repository.GetData().FindCharacter(characterName)->GetMaterial("LifeDest") };   // 결과 재료
                return item.GetCalculatedTopValue() + item.GetCalculatedBotValue();   // 가치 합
            } };
            const double plainValue{ valueOf(TOP_AMOUNT, BOTTOM_AMOUNT, UNIT_PRICE) };         // 3 · 2 · 10
            const double halfValue{ valueOf(HALF_TOP, HALF_BOTTOM, HALF_PRICE) };              // 1 · 1 · 10.5
            reporter.Check(plainValue == EXPECTED_VALUE && halfValue == HALF_EXPECTED, "귀속재료 재료 가치 = (상위 + 하위) × 단가 (3 · 2 · 10 = 50 · 1 · 1 · 10.5 = 21)", std::format("{} · {}", plainValue, halfValue));   // 결과
        }

        // 버프 2줄 배치 (2부): 줄 나누기 · 위치 · 남은 시간 글자 · 1부 한 줄
        void CheckBuffRows(Reporter& reporter, const std::filesystem::path& reportPath)
        {
            const auto folder{ FindSampleFolder(reportPath.parent_path()) };   // Verify/screens
            if (!folder.has_value()) { reporter.Check(true, "버프 2줄 배치 (건너뜀)", "Verify/screens 없음"); return; }   // 데이터 없는 PC
            const std::filesystem::path verifyFolder{ folder->parent_path() };                          // Verify
            const std::filesystem::path layoutFile{ verifyFolder / L"vision" / L"2026-12-23" / L"buff_layout_2bu.webp" };   // 2줄 배치 샘플
            const std::filesystem::path boxlessFile{ verifyFolder / L"buffs" / L"part2_rows_boxless.webp" };               // 상자 없는 샘플
            constexpr int POSITION_TOLERANCE{ 2 };   // 위치 허용 오차 (픽셀)
            constexpr std::size_t EXPECTED_ICONS{ 8 };   // 샘플 아이콘 수

            struct IconCase
            {
                int m_x;                     // 왼쪽 X
                int m_y;                     // 위쪽 Y
                Vision::BuffRow m_row;       // 기대 줄
            };
            constexpr std::array<IconCase, EXPECTED_ICONS> ICON_CASES{ { { 717, 880, Vision::BuffRow::ROW_OTHERS }, { 746, 880, Vision::BuffRow::ROW_OTHERS }, { 775, 880, Vision::BuffRow::ROW_OTHERS }, { 804, 880, Vision::BuffRow::ROW_OTHERS },
                { 747, 939, Vision::BuffRow::ROW_SELF }, { 775, 939, Vision::BuffRow::ROW_SELF }, { 804, 939, Vision::BuffRow::ROW_SELF }, { 833, 939, Vision::BuffRow::ROW_SELF } } };   // 기대 위치 · 줄
            if (const auto layoutFrame{ Vision::ImageFile::Load(layoutFile) }; layoutFrame.has_value())
            {
                const Vision::PixelRect area{ Vision::BuffDetector::GetBuffArea(layoutFrame->GetWidth(), layoutFrame->GetHeight()) };   // 버프 영역
                const std::vector<Vision::PixelRect> icons{ Vision::BuffDetector::FindIcons(*layoutFrame, area, false) };                // 아이콘들
                const std::vector<Vision::BuffRow> rows{ Vision::BuffDetector::ClassifyRows(icons, layoutFrame->GetHeight()) };          // 줄 나누기
                std::size_t matched{};   // 기대 위치에 맞은 수
                for (const IconCase& testCase : ICON_CASES)   // 기대 아이콘마다
                {
                    for (std::size_t index{}; index < icons.size() && index < rows.size(); ++index)   // 찾은 아이콘 중에서
                    {
                        if (std::abs(icons[index].m_x - testCase.m_x) <= POSITION_TOLERANCE && std::abs(icons[index].m_y - testCase.m_y) <= POSITION_TOLERANCE && rows[index] == testCase.m_row)
                        {
                            ++matched;   // 위치 · 줄 일치
                            break;       // 다음 기대 아이콘
                        }
                    }
                }
                reporter.Check(icons.size() == EXPECTED_ICONS && rows.size() == icons.size() && matched == EXPECTED_ICONS, "버프 2줄 배치 · 아이콘 8개 · 윗줄 남 버프 4 · 아랫줄 내 버프 4 (위치 ±2px)", std::format("아이콘 {}개 · 일치 {}", icons.size(), matched));   // 결과
                const Vision::BuffReading reading{ Vision::BuffDetector::Detect(*layoutFrame) };   // 같은 화면 읽기
                reporter.Check(reading.m_icons.empty(), "버프 2줄 배치 · 같은 화면 Detect 결과 없음 (모르는 아이콘만)", std::format("{}개", reading.m_icons.size()));   // 결과
            }
            else
            {
                reporter.Check(true, "버프 2줄 배치 (건너뜀)", "buff_layout_2bu.webp 없음");   // 샘플 없음
            }

            // 상자 없는 샘플의 남은 시간 글자
            struct TextCase
            {
                int m_x;                     // 아이콘 왼쪽 X
                int m_y;                     // 아이콘 위쪽 Y
                std::string_view m_text;     // 기대 글자
            };
            constexpr std::size_t TEXT_CASE_COUNT{ 7 };   // 글자 검사 수
            constexpr std::array<TextCase, TEXT_CASE_COUNT> TEXT_CASES{ { { 717, 880, "7s" }, { 746, 880, "5s" }, { 775, 880, "31s" }, { 804, 880, "35s" }, { 747, 939, "24s" }, { 775, 939, "17s" }, { 804, 939, "1s" } } };   // 기대 글자
            if (const auto boxlessFrame{ Vision::ImageFile::Load(boxlessFile) }; boxlessFrame.has_value())
            {
                const Vision::PixelRect area{ Vision::BuffDetector::GetBuffArea(boxlessFrame->GetWidth(), boxlessFrame->GetHeight()) };   // 버프 영역
                const std::vector<Vision::PixelRect> icons{ Vision::BuffDetector::FindIcons(*boxlessFrame, area, false) };                // 아이콘들
                std::string failures;   // 틀린 것
                std::size_t passed{};   // 맞은 수
                for (const TextCase& testCase : TEXT_CASES)   // 기대 글자마다
                {
                    const auto nearest{ std::ranges::min_element(icons, {}, [&testCase](const Vision::PixelRect& icon) { return std::abs(icon.m_x - testCase.m_x) + std::abs(icon.m_y - testCase.m_y); }) };   // 가장 가까운 아이콘
                    const std::optional<std::string> text{ nearest != icons.end() ? Vision::BuffDetector::ReadText(*boxlessFrame, *nearest, false) : std::nullopt };   // 글자
                    if (text.has_value() && *text == testCase.m_text) ++passed;   // 맞음
                    else failures += std::format(" [({}, {}): {} (정답 {})]", testCase.m_x, testCase.m_y, text.value_or("없음"), testCase.m_text);   // 틀림
                }
                reporter.Check(passed == TEXT_CASE_COUNT, "버프 2줄 배치 · 상자 없는 샘플 남은 시간 글자 7개", std::format("{}/{}{}", passed, TEXT_CASE_COUNT, failures));   // 결과
            }
            else
            {
                reporter.Check(true, "버프 상자 없는 샘플 글자 (건너뜀)", "part2_rows_boxless.webp 없음");   // 샘플 없음
            }

            // 1부 샘플(한 줄)은 전부 ROW_SELF
            constexpr std::size_t PART1_FILE_COUNT{ 3 };   // 1부 샘플 수
            const std::array<std::filesystem::path, PART1_FILE_COUNT> part1Files{ folder.value() / L"boss_hp_half.webp", verifyFolder / L"buffs" / L"combat_grenade_4.webp", verifyFolder / L"buffs" / L"training_65.webp" };   // 한 줄 샘플
            bool isSingleRow{ true };   // 전부 내 버프 줄
            std::size_t iconTotal{};    // 확인한 아이콘 수
            for (const std::filesystem::path& file : part1Files)   // 샘플마다
            {
                const auto frame{ Vision::ImageFile::Load(file) };   // 이미지
                if (!frame.has_value()) continue;                    // 없으면 건너뜀
                const Vision::PixelRect area{ Vision::BuffDetector::GetBuffArea(frame->GetWidth(), frame->GetHeight()) };   // 버프 영역
                const std::vector<Vision::PixelRect> icons{ Vision::BuffDetector::FindIcons(*frame, area, false) };         // 아이콘들
                for (const Vision::BuffRow row : Vision::BuffDetector::ClassifyRows(icons, frame->GetHeight()))   // 줄마다
                {
                    ++iconTotal;                                          // 아이콘 수
                    isSingleRow = isSingleRow && row == Vision::BuffRow::ROW_SELF;   // 내 버프 줄이어야 함
                }
            }
            reporter.Check(isSingleRow, "버프 한 줄 샘플은 모두 ROW_SELF", std::format("{}개", iconTotal));   // 결과
        }

        // 박스 없는 원본 샘플 2장 (SplitText 붙은 숫자 자르기 회귀): 아이콘 수 · 줄 · 위치 · 남은 시간 글자
        void CheckBuffRawSamples(Reporter& reporter, const std::filesystem::path& reportPath)
        {
            const auto folder{ FindSampleFolder(reportPath.parent_path()) };   // Verify/screens
            if (!folder.has_value()) { reporter.Check(true, "버프 박스 없는 원본 (건너뜀)", "Verify/screens 없음"); return; }   // 데이터 없는 PC
            const std::filesystem::path rawFolder{ folder->parent_path() / L"vision" / L"2026-12-24" };   // 원본 샘플 폴더
            constexpr int POSITION_TOLERANCE{ 2 };   // 위치 허용 오차 (픽셀)

            // 기대 아이콘 하나 (글자가 비어 있으면 글자는 검사하지 않음)
            struct RawIcon
            {
                int m_x;                  // 왼쪽 X
                int m_y;                  // 위쪽 Y
                Vision::BuffRow m_row;    // 기대 줄
                std::string_view m_text;  // 기대 글자 (빈 글자 = 검사 안 함)
            };
            struct RawSample
            {
                std::wstring_view m_file;             // 파일 이름
                std::vector<RawIcon> m_icons;         // 기대 아이콘들
            };
            using Row = Vision::BuffRow;   // 줄 이름 줄임
            const std::array<RawSample, 2> samples{ {
                { L"buff_raw_serka_1.webp", { { 715, 883, Row::ROW_OTHERS, "35s" }, { 743, 883, Row::ROW_OTHERS, "9s" }, { 773, 883, Row::ROW_OTHERS, "33s" },
                    { 801, 883, Row::ROW_OTHERS, "5s" }, { 830, 883, Row::ROW_OTHERS, "33s" }, { 830, 942, Row::ROW_SELF, "17s" } } },
                { L"buff_raw_serka_2.webp", { { 743, 880, Row::ROW_OTHERS, "6s" }, { 772, 880, Row::ROW_OTHERS, "25s" }, { 801, 880, Row::ROW_OTHERS, "34s" },
                    { 830, 880, Row::ROW_OTHERS, "34s" }, { 831, 939, Row::ROW_SELF, "6s" } } } } };   // 정재 원본 기대값
            for (const RawSample& sample : samples)   // 샘플마다
            {
                const std::string name{ Core::TextEncoding::WideToUTF8(std::wstring{ sample.m_file }) };   // 보고용 이름
                const auto frame{ Vision::ImageFile::Load(rawFolder / sample.m_file) };   // 이미지
                if (!frame.has_value()) { reporter.Check(true, std::format("버프 박스 없는 원본 {} (건너뜀)", name), "파일 없음"); continue; }   // 없으면 건너뜀
                const Vision::PixelRect area{ Vision::BuffDetector::GetBuffArea(frame->GetWidth(), frame->GetHeight()) };   // 버프 영역
                const std::vector<Vision::PixelRect> icons{ Vision::BuffDetector::FindIcons(*frame, area, false) };          // 아이콘들
                const std::vector<Vision::BuffRow> rows{ Vision::BuffDetector::ClassifyRows(icons, frame->GetHeight()) };    // 줄 나누기
                std::size_t matched{};     // 위치 · 줄이 맞은 수
                std::size_t textChecked{}; // 글자 검사 수
                std::size_t textPassed{};  // 글자가 맞은 수
                std::string failures;      // 틀린 것
                for (const RawIcon& expected : sample.m_icons)   // 기대 아이콘마다
                {
                    bool isFound{};   // 찾았는지
                    for (std::size_t index{}; index < icons.size() && index < rows.size(); ++index)   // 찾은 아이콘 중에서
                    {
                        if (std::abs(icons[index].m_x - expected.m_x) > POSITION_TOLERANCE || std::abs(icons[index].m_y - expected.m_y) > POSITION_TOLERANCE || rows[index] != expected.m_row) continue;   // 다른 아이콘
                        isFound = true;   // 위치 · 줄 일치
                        ++matched;        // 맞은 수
                        if (!expected.m_text.empty())   // 글자도 검사
                        {
                            ++textChecked;   // 글자 검사 수
                            const std::optional<std::string> text{ Vision::BuffDetector::ReadText(*frame, icons[index], false) };   // 남은 시간 글자
                            if (text.has_value() && *text == expected.m_text) ++textPassed;   // 맞음
                            else failures += std::format(" [({}, {}): {} (정답 {})]", expected.m_x, expected.m_y, text.value_or("없음"), expected.m_text);   // 틀림
                        }
                        break;   // 다음 기대 아이콘
                    }
                    if (!isFound) failures += std::format(" [({}, {}) 아이콘 없음]", expected.m_x, expected.m_y);   // 못 찾음
                }
                const bool isDetectEmpty{ Vision::BuffDetector::Detect(*frame).m_icons.empty() };   // 모르는 아이콘만 있어야 함
                reporter.Check(icons.size() == sample.m_icons.size() && matched == sample.m_icons.size() && textPassed == textChecked && isDetectEmpty,
                    std::format("버프 박스 없는 원본 {} (아이콘 {}개 · 줄 · 위치 ±2px · 남은 시간 글자 · Detect 결과 없음)", name, sample.m_icons.size()),
                    std::format("아이콘 {}개 · 위치 {} · 글자 {}/{} · Detect 없음 {}{}", icons.size(), matched, textPassed, textChecked, isDetectEmpty, failures));   // 결과
            }
        }

        // 보스 디버프 줄 (2026-12-24): 원본 샘플에서 디버프 아이콘 위치 · 남은 시간 글자
        void CheckBuffRawDebuffs(Reporter& reporter, const std::filesystem::path& reportPath)
        {
            const auto folder{ FindSampleFolder(reportPath.parent_path()) };   // Verify/screens
            if (!folder.has_value()) { reporter.Check(true, "버프 원본 디버프 (건너뜀)", "Verify/screens 없음"); return; }   // 데이터 없는 PC
            const std::filesystem::path rawFolder{ folder->parent_path() / L"vision" / L"2026-12-24" };   // 원본 샘플 폴더
            constexpr int POSITION_TOLERANCE{ 2 };   // 위치 허용 오차 (픽셀)
            struct DebuffIcon { int m_x; int m_y; std::string_view m_text; };   // 기대 디버프 아이콘 (위치 · 글자)
            struct DebuffSample { std::wstring_view m_file; std::vector<DebuffIcon> m_icons; };   // 샘플 한 장
            const std::array<DebuffSample, 2> samples{ {
                { L"buff_raw_serka_1.webp", { { 931, 182, "5s" }, { 959, 182, "11s" } } },   // 아이콘 2개
                { L"buff_raw_serka_2.webp", { { 932, 179, "0.4s" } } } } };                  // 아이콘 1개
            for (const DebuffSample& sample : samples)   // 샘플마다
            {
                const std::string name{ Core::TextEncoding::WideToUTF8(std::wstring{ sample.m_file }) };   // 보고용 이름
                const auto frame{ Vision::ImageFile::Load(rawFolder / sample.m_file) };   // 이미지
                if (!frame.has_value()) { reporter.Check(true, std::format("버프 원본 디버프 {} (건너뜀)", name), "파일 없음"); continue; }   // 없으면 건너뜀
                const Vision::PixelRect area{ Vision::BuffDetector::GetDebuffArea(frame->GetWidth(), frame->GetHeight()) };   // 디버프 영역
                const std::vector<Vision::PixelRect> icons{ Vision::BuffDetector::FindIcons(*frame, area, true) };           // 아이콘들
                std::size_t matched{};   // 위치와 글자가 모두 맞은 수
                std::string failures;    // 틀린 것
                for (const DebuffIcon& expected : sample.m_icons)   // 기대 아이콘마다
                {
                    const auto found{ std::ranges::find_if(icons, [&expected](const Vision::PixelRect& icon) { return std::abs(icon.m_x - expected.m_x) <= POSITION_TOLERANCE && std::abs(icon.m_y - expected.m_y) <= POSITION_TOLERANCE; }) };   // 위치 일치
                    if (found == icons.end()) { failures += std::format(" [({}, {}) 아이콘 없음]", expected.m_x, expected.m_y); continue; }   // 못 찾음
                    const std::optional<std::string> text{ Vision::BuffDetector::ReadText(*frame, *found, true) };   // 남은 시간 글자
                    if (text.has_value() && *text == expected.m_text) ++matched;   // 맞음
                    else failures += std::format(" [({}, {}): {} (정답 {})]", expected.m_x, expected.m_y, text.value_or("없음"), expected.m_text);   // 틀림
                }
                reporter.Check(icons.size() == sample.m_icons.size() && matched == sample.m_icons.size(),
                    std::format("버프 원본 디버프 {} (아이콘 {}개 · 위치 ±2px · 남은 시간 글자)", name, sample.m_icons.size()),
                    std::format("아이콘 {}개 · 맞음 {}{}", icons.size(), matched, failures));   // 결과
            }
        }

        // 세르카 원본 화면 (2026-12-24): 광폭화 시계 · 콘텐츠 인원 · 전투 분석기 실제 OCR
        void CheckSerkaRaidSamples(Reporter& reporter, const std::filesystem::path& reportPath)
        {
            const auto folder{ FindSampleFolder(reportPath.parent_path()) };   // Verify/screens
            if (!folder.has_value()) { reporter.Check(true, "세르카 원본 OCR (건너뜀)", "Verify/screens 없음"); return; }   // 데이터 없는 PC
            const std::filesystem::path rawFolder{ folder->parent_path() / L"vision" / L"2026-12-24" };   // 원본 샘플 폴더
            struct SerkaCase
            {
                std::wstring_view m_file;       // 파일 이름
                int m_seconds;                  // 기대 광폭화 남은 초
                int m_raidSize;                 // 기대 인원
                std::int64_t m_damage;          // 기대 피해량
                std::int64_t m_dps;             // 기대 DPS
            };
            const std::array<SerkaCase, 2> cases{ {
                { L"buff_raw_serka_1.webp", 598, 4, 20'214'200, 2'246'000 },       // 9:58 · 4인
                { L"buff_raw_serka_2.webp", 587, 4, 534'000'000, 26'727'500 } } };  // 9:47 · 4인
            std::array<std::optional<Vision::BossTimerReading>, 2> timers{};      // 광폭화 시계
            std::array<std::optional<int>, 2> sizes{};                            // 인원
            std::array<std::optional<Vision::CombatReading>, 2> combats{};        // 전투 분석기
            std::array<bool, 2> isLoaded{};                                       // 파일을 읽었는지
            std::thread worker{ [&]                                               // OCR 일꾼 스레드
                {
                    const Vision::VisionApartment apartment;                      // WinRT 준비
                    const Vision::TextRecognizer recognizer;                      // OCR
                    for (std::size_t index{}; index < cases.size(); ++index)      // 샘플마다
                    {
                        const auto frame{ Vision::ImageFile::Load(rawFolder / cases[index].m_file) };   // 이미지
                        if (!frame.has_value()) continue;                         // 없으면 건너뜀
                        isLoaded[index] = true;                                   // 읽음
                        timers[index] = Vision::BossTimerDetector::Detect(*frame, recognizer);   // 시계
                        const auto boss{ Vision::BossHealthDetector::Detect(*frame, recognizer) };   // 체력 숫자 줄 위치
                        sizes[index] = Vision::BossTimerDetector::DetectRaidSize(*frame, recognizer, boss.has_value() ? boss->m_textBounds : std::nullopt);   // 인원
                        combats[index] = Vision::CombatAnalyzerDetector::Detect(*frame, recognizer);   // 전투 분석기
                    }
                } };
            worker.join();   // 기다림
            for (std::size_t index{}; index < cases.size(); ++index)   // 결과 확인
            {
                const std::string name{ Core::TextEncoding::WideToUTF8(std::wstring{ cases[index].m_file }) };   // 보고용 이름
                if (!isLoaded[index]) { reporter.Check(true, std::format("세르카 원본 OCR {} (건너뜀)", name), "파일 없음"); continue; }   // 없으면 건너뜀
                const bool isTimer{ timers[index].has_value() && timers[index]->m_seconds == cases[index].m_seconds && timers[index]->m_isEnrage };   // 광폭화 시계
                const bool isSize{ sizes[index].value_or(0) == cases[index].m_raidSize };   // 인원
                const bool isCombat{ combats[index].has_value() && combats[index]->m_damage == cases[index].m_damage && combats[index]->m_dps == cases[index].m_dps };   // 피해량 · DPS
                reporter.Check(isTimer && isSize && isCombat, std::format("세르카 원본 OCR {} (광폭화 시계 · 인원 · 피해량 · DPS)", name),
                    std::format("시계 {} (광폭화 {}) · 인원 {} · 피해량 {} · DPS {}",
                        timers[index].has_value() ? timers[index]->m_seconds : -1, timers[index].has_value() && timers[index]->m_isEnrage,
                        sizes[index].value_or(-1), combats[index].has_value() ? combats[index]->m_damage.value_or(-1) : -1,
                        combats[index].has_value() ? combats[index]->m_dps.value_or(-1) : -1));   // 실제 값
            }
        }
    }

    bool IsRequested(std::wstring_view commandLine) noexcept
    {
        return commandLine.find(SELF_TEST_ARGUMENT) != std::wstring_view::npos;   // 인자 포함 여부
    }

    int Run(const std::filesystem::path& reportPath)
    {
        Reporter reporter;                                       // 결과 모음
        try
        {
            CheckCombatCoefficients(reporter);                   // 전투력 계수
            CheckRefineTables(reporter);                         // 재련 표
            CheckVersionResource(reporter);                      // 실행 파일 버전 정보
            CheckArmoryParsePaths(reporter, reportPath);         // 무기고 해석 두 경로 · 오류 경로
            CheckLopecRegression(reporter, reportPath);          // lopec 회귀
            CheckVision(reporter);                               // 화면 인식 기반
            CheckCharacterMatching(reporter);                    // 현재 캐릭터 이름 맞추기
            CheckCharacterSamples(reporter, reportPath);         // 현재 캐릭터 실제 화면 샘플
            CheckOverlay(reporter);                              // 인게임 오버레이 투명 창
            CheckTextLayoutCache(reporter);                      // 글자 배치 LRU 캐시
            CheckMiniToolPanel(reporter);                        // 인게임 오버레이 미니 모드
            CheckOverlaySetup(reporter);                         // 설정 탭 부품 · 요소 투명도 · 아이콘
            CheckBossHealth(reporter, reportPath);               // 보스 체력바
            CheckSaveFilePreservation(reporter);                 // 저장 파일 보존 (귀속재료 · 전투력 · 보석)
            CheckInfusionCalculator(reporter);                   // 마력 주입 계산기
            CheckInfusionLayout(reporter);                       // 마력 주입 계산기 배치 · 휠 스크롤
            CheckCombatAnalyzer(reporter, reportPath);           // 전투 분석기 · 딜 지분
            CheckBuffTimer(reporter, reportPath);                // 버프 타이머
            CheckBossTimer(reporter, reportPath);                // 광폭화 · 토벌 남은 시간
            CheckParadiseWeek(reporter);                         // 낙원력 이번 주차
            CheckParadiseSeasonFive(reporter);                   // 낙원 시즌 5 경계
            CheckMaterialsSecondUpdate(reporter);                // 2부 귀속재료 키 · 옛 키 보존 · 요청 수
            CheckArmoryV11(reporter, reportPath);                // 2부 무기고 V11 통합 응답 (축소본)
            CheckAssetFetch(reporter);                           // 2부 자산 계산 (가짜 API)
            CheckGemCatalog(reporter);                           // 2부 보석 목록 · 이름 · 조회 키
            CheckGemLegacyKeep(reporter);                        // 2부 겁화 · 작열 기록 보존
            CheckScrollNames(reporter, reportPath);              // 2부 주문서 이름 해석 · 카테고리
            CheckScrollQuotes(reporter);                         // 2부 주문서 거래 횟수 구분 · 페이지
            CheckMaterialValue(reporter);                        // 귀속재료 재료 가치 = (상위 + 하위) × 단가
            CheckArmoryPhaseTwo(reporter, reportPath);           // 2부 무기고 신규 부위 · 마력 주입 줄 · 능력치
            CheckPhaseTables(reporter);                          // 2부 수치표
            CheckPhaseModel(reporter, reportPath);               // 2부 상대 모델
            CheckPhaseRefine(reporter, reportPath);              // 2부 추정 계수 · 슬롯 재련 · 역할별 식
            CheckCombatEfficiency(reporter, reportPath);         // 골드당 전투력 순위 (보석 · 위상 · 다시 뽑기)
            CheckInfusionCharacter(reporter, reportPath);        // 마력 주입 계산기 캐릭터 조회 기반 (축소본)
            CheckBuffRows(reporter, reportPath);                 // 버프 2줄 배치
            CheckBuffRawSamples(reporter, reportPath);           // 버프 박스 없는 원본 (붙은 숫자 자르기)
            CheckBuffRawDebuffs(reporter, reportPath);           // 보스 디버프 원본 (위치 · 글자)
            CheckSerkaRaidSamples(reporter, reportPath);         // 세르카 원본 OCR (시계 · 인원 · 전투 분석기)
            CheckRefineBookSecondUpdate(reporter);               // 2부 강화책 정렬
            CheckParadiseManualInput(reporter);                  // 낙원력 손 입력
            CheckPanelUserBounds(reporter);                      // 오버레이 패널 사용자 위치
            CheckAPIKeyNormalize(reporter);                      // API 키 정리 · 형식
            CheckAPIKeyErrorMessage(reporter);                   // API 키 오류 문구
            CheckTextBoxPaste(reporter);                         // 입력칸 붙여넣기
            CheckJSON(reporter);                                 // JSON 해석 · 출력
            CheckFinderFormat(reporter);                         // 검색기 5종 공통 글자 형식
            CheckManagerInjection(reporter);                     // 매니저 헤드리스 생성 · 주입
            CheckVisionBenchmark(reporter, reportPath);          // 화면 인식 정답률 · 속도 측정
        }
        catch (const std::exception& exception)
        {
            reporter.Check(false, "검사 중 예외", exception.what());   // 예외도 실패로
        }

        std::ofstream file{ reportPath, std::ios::binary | std::ios::trunc };   // 보고서 (UTF-8)
        file << std::format("LostArkMultiTool {} self-test\n", APPConstants::APP_VERSION) << reporter.GetText()
             << std::format("FAILED {}\n", reporter.GetFailCount());           // 마지막 줄 = 실패 수
        return reporter.GetFailCount();                                       // 0이면 통과
    }
}
