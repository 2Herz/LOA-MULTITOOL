module LostArkMultiTool.Core.SelfTest.Checks;  // 자체 검사 · 화면 인식 (보스 · 버프 · 전투 분석기)

import std;  // 표준 라이브러리
import LostArkMultiTool.Core.SelfTest.Support;  // 검사 공통 도구
import LostArkMultiTool.Core.TextEncoding;
import LostArkMultiTool.Vision.BossHealthDetector;
import LostArkMultiTool.Vision.BuffDetector;  // 버프 타이머 인식기
import LostArkMultiTool.Vision.BossTimerDetector;  // 광폭화 · 토벌 남은 시간
import LostArkMultiTool.Vision.BuffTemplates;  // 버프 종류
import LostArkMultiTool.Views.BossPanel;
import LostArkMultiTool.Vision.CombatAnalyzerDetector;  // 전투 분석기 인식기
import LostArkMultiTool.Views.DamagePanel;  // 딜 지분 계산
import LostArkMultiTool.Vision.FrameImage;
import LostArkMultiTool.Vision.ImageFile;
import LostArkMultiTool.Vision.ScreenCaptureService;
import LostArkMultiTool.Vision.TextRecognizer;
import LostArkMultiTool.Services.CombatSimulatorStore;  // 전투력 시뮬레이터 저장 변환 검사
import LostArkMultiTool.Services.InfusionCalculator;  // 마력 주입 계산 검사
import LostArkMultiTool.Services.RefineCalculator;  // 재련 계산
import LostArkMultiTool.Services.MarketRefineSimulationService;  // 재련 시세 갱신 검사

namespace LostArkMultiTool::Core::SelfTest  // 자체 검사 네임스페이스
{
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


        // 2026-12-25 원본 4장 + 기존 레이드 화면: 고정 4칸 켜짐 · 꺼짐, 중첩 숫자, 밝은 바닥 글자, Detect 결과 전체
        static constexpr double SECONDS_TOLERANCE{ 0.05 };   // 남은 시간 허용 오차 (초)
        static constexpr double NO_SECONDS{ -1.0 };          // 시간을 못 읽음
        struct ScreenIcon { int m_x; int m_y; Vision::BuffRow m_row; std::string_view m_text; };   // 기대 아이콘 (빈 글자 = 시간이 없어야 함)
        struct ScreenFound { Vision::BuffKind m_kind; double m_seconds; Vision::BuffRow m_row; };   // 기대 Detect 결과 (종류 · 초 · 줄)
        struct ScreenSample { std::wstring_view m_file; std::vector<ScreenIcon> m_icons; std::vector<ScreenFound> m_found; };   // 화면 한 장
        using Row = Vision::BuffRow;     // 줄 이름 줄임
        using Kind = Vision::BuffKind;   // 종류 이름 줄임
        const std::vector<ScreenSample> screens{   // 화면마다 기대 아이콘 · 알아본 버프
            { L"vision/2026-12-25/support_buffs_chaos.webp", { { 715, 884, Row::ROW_OTHERS, "15s" }, { 744, 884, Row::ROW_OTHERS, "7s" }, { 773, 884, Row::ROW_OTHERS, "22s" },   // 화면 하나의 기대 아이콘
                { 802, 884, Row::ROW_OTHERS, "35s" }, { 831, 884, Row::ROW_OTHERS, "35s" }, { 802, 943, Row::ROW_SELF, "16s" }, { 831, 943, Row::ROW_SELF, "" } }, {} },   // 동료 버프 (오탐 0)
            { L"vision/2026-12-25/boss_hp_cube_seed.webp", { { 779, 884, Row::ROW_OTHERS, "34s" }, { 808, 884, Row::ROW_OTHERS, "6s" }, { 837, 884, Row::ROW_OTHERS, "34s" },   // 화면 하나의 기대 아이콘
                { 808, 943, Row::ROW_SELF, "17s" }, { 837, 943, Row::ROW_SELF, "" }, { 938, 183, Row::ROW_DEBUFF, "11s" } }, {} },   // 큐브 (오탐 0)
            { L"vision/2026-12-25/support_fixed4_active.webp", { { 628, 884, Row::ROW_OTHERS, "6s" }, { 657, 884, Row::ROW_OTHERS, "6s" }, { 686, 884, Row::ROW_OTHERS, "4s" }, { 715, 884, Row::ROW_OTHERS, "13s" },   // 화면 하나의 기대 아이콘
                { 744, 884, Row::ROW_OTHERS, "2m" }, { 773, 884, Row::ROW_OTHERS, "10s" }, { 802, 884, Row::ROW_OTHERS, "12s" }, { 831, 884, Row::ROW_OTHERS, "0.3s" },   // 이어지는 조건
                { 744, 943, Row::ROW_SELF, "" }, { 773, 943, Row::ROW_SELF, "25s" }, { 802, 943, Row::ROW_SELF, "17s" }, { 831, 943, Row::ROW_SELF, "" },   // 이어지는 조건
                { 932, 183, Row::ROW_DEBUFF, "1s" }, { 960, 183, Row::ROW_DEBUFF, "9s" }, { 988, 183, Row::ROW_DEBUFF, "6s" }, { 1016, 183, Row::ROW_DEBUFF, "11s" },   // 이어지는 조건
                { 1044, 183, Row::ROW_DEBUFF, "14s" }, { 1072, 183, Row::ROW_DEBUFF, "19s" }, { 1100, 183, Row::ROW_DEBUFF, "19s" } },   // 이어지는 조건
                { { Kind::BUFF_GRENADE, 14.0, Row::ROW_DEBUFF }, { Kind::BUFF_SUPPORT_HYPER, 10.0, Row::ROW_OTHERS }, { Kind::BUFF_SUPPORT_IDENTITY, 12.0, Row::ROW_OTHERS }, { Kind::BUFF_SUPPORT_ATTACK, 0.3, Row::ROW_OTHERS } } },   // 기대 아이콘 · 버프
            { L"vision/2026-12-25/support_fixed4_partial.webp", { { 626, 885, Row::ROW_OTHERS, "4s" }, { 655, 885, Row::ROW_OTHERS, "4s" }, { 684, 885, Row::ROW_OTHERS, "1s" }, { 713, 885, Row::ROW_OTHERS, "10s" },   // 화면 하나의 기대 아이콘
                { 742, 885, Row::ROW_OTHERS, "2m" }, { 771, 885, Row::ROW_OTHERS, "" }, { 800, 885, Row::ROW_OTHERS, "9s" }, { 829, 885, Row::ROW_OTHERS, "6s" },   // 이어지는 조건
                { 771, 944, Row::ROW_SELF, "" }, { 800, 944, Row::ROW_SELF, "12s" }, { 829, 944, Row::ROW_SELF, "12s" },   // 이어지는 조건
                { 930, 184, Row::ROW_DEBUFF, "37s" }, { 958, 184, Row::ROW_DEBUFF, "18s" }, { 986, 184, Row::ROW_DEBUFF, "8s" }, { 1014, 184, Row::ROW_DEBUFF, "8s" },   // 이어지는 조건
                { 1042, 184, Row::ROW_DEBUFF, "" }, { 1070, 184, Row::ROW_DEBUFF, "1s" }, { 1098, 184, Row::ROW_DEBUFF, "11s" }, { 1126, 184, Row::ROW_DEBUFF, "7s" } },   // 이어지는 조건
                { { Kind::BUFF_GRENADE, 37.0, Row::ROW_DEBUFF }, { Kind::BUFF_SUPPORT_IDENTITY, 9.0, Row::ROW_OTHERS }, { Kind::BUFF_SUPPORT_ATTACK, 6.0, Row::ROW_OTHERS } } } };   // 꺼진 초각 스킬은 없어야 함
        for (const ScreenSample& sample : screens)   // 화면마다
        {
            const std::string name{ Core::TextEncoding::WideToUTF8(std::wstring{ sample.m_file }) };   // 보고용 이름
            const auto frame{ Vision::ImageFile::Load(folder->parent_path() / sample.m_file) };        // 이미지
            if (!frame.has_value()) { reporter.Check(true, std::format("버프 원본 {} (건너뜀)", name), "파일 없음"); continue; }   // 없으면 건너뜀
            std::vector<std::pair<Vision::PixelRect, Vision::BuffRow>> icons;   // 찾은 아이콘 · 줄
            for (const Vision::PixelRect& icon : Vision::BuffDetector::FindIcons(*frame, Vision::BuffDetector::GetDebuffArea(frame->GetWidth(), frame->GetHeight()), true)) icons.emplace_back(icon, Row::ROW_DEBUFF);   // 디버프
            const std::vector<Vision::PixelRect> buffs{ Vision::BuffDetector::FindIcons(*frame, Vision::BuffDetector::GetBuffArea(frame->GetWidth(), frame->GetHeight()), false) };   // 버프
            const std::vector<Vision::BuffRow> rows{ Vision::BuffDetector::ClassifyRows(buffs, frame->GetHeight()) };   // 버프 줄
            for (std::size_t index{}; index < buffs.size(); ++index) icons.emplace_back(buffs[index], rows[index]);      // 합치기
            std::string failures;      // 틀린 것
            std::size_t matched{};     // 맞은 아이콘 수
            for (const ScreenIcon& expected : sample.m_icons)   // 기대 아이콘마다
            {
                const auto found{ std::ranges::find_if(icons, [&expected](const auto& icon) { return icon.second == expected.m_row && std::abs(icon.first.m_x - expected.m_x) <= POSITION_TOLERANCE && std::abs(icon.first.m_y - expected.m_y) <= POSITION_TOLERANCE; }) };   // 위치 · 줄
                const std::string text{ found == icons.end() ? std::string{ "아이콘 없음" } : Vision::BuffDetector::ReadText(*frame, found->first, expected.m_row == Row::ROW_DEBUFF).value_or("") };   // 글자
                if (text == expected.m_text) ++matched;   // 맞음
                else failures += std::format(" [({}, {}): {} (정답 {})]", expected.m_x, expected.m_y, text, expected.m_text);   // 틀림
            }
            const Vision::BuffReading reading{ Vision::BuffDetector::Detect(*frame) };   // 알아본 버프
            const bool isFound{ reading.m_icons.size() == sample.m_found.size() && std::ranges::all_of(sample.m_found, [&reading](const ScreenFound& expected)   // 이어지는 조건
                { return std::ranges::any_of(reading.m_icons, [&expected](const Vision::BuffIcon& icon) { return icon.m_kind == expected.m_kind && icon.m_row == expected.m_row && std::abs(icon.m_seconds.value_or(NO_SECONDS) - expected.m_seconds) <= SECONDS_TOLERANCE; }); }) };   // 종류 · 줄 · 시간이 모두 같음
            reporter.Check(icons.size() == sample.m_icons.size() && matched == sample.m_icons.size() && isFound, std::format("버프 원본 {} (아이콘 · 줄 · 시간 · 알아본 종류)", name),   // 이어지는 조건
                std::format("아이콘 {}/{} · 맞음 {} · 알아본 버프 {}/{} {}{}", icons.size(), sample.m_icons.size(), matched, reading.m_icons.size(), sample.m_found.size(), isFound, failures));   // 결과
        }

        // 11초를 1초로 · 0.3초를 0.8초로 읽지 않는지 (아이콘 위치를 바로 줌)
        struct ScreenText { std::wstring_view m_file; Vision::PixelRect m_icon; bool m_isDebuff; std::string_view m_text; };   // 화면 · 아이콘 · 기대 글자
        const std::array<ScreenText, 6> texts{ {   // 화면 · 아이콘 · 기대 글자
            { L"screens/raid_cathedral2_game.webp", { 803, 943, 28, 28 }, false, "11s" },        // 서폿 아이덴티티 11초
            { L"screens/raid_cathedral1_full.webp", { 804, 941, 27, 27 }, false, "10s" },        // 서폿 아이덴티티 10초 (밝은 바닥)
            { L"screens/raid_cathedral1_full.webp", { 1046, 180, 28, 28 }, true, "14s" },        // 밝은 바닥 디버프
            { L"screens/raid_cathedral1_full.webp", { 1130, 180, 28, 28 }, true, "8s" },         // 밝은 바닥 디버프
            { L"screens/boss_lumerus_overlay.webp", { 746, 942, 28, 28 }, false, "0.3s" },       // 소수 시간 (밝은 바닥)
            { L"buffs/training_73.webp", { 835, 943, 28, 28 }, false, "10s" } } };               // 서폿 아이덴티티 (전에는 못 읽음)
        std::size_t textMatched{};     // 맞은 글자 수
        std::string textFailures;      // 틀린 글자
        for (const ScreenText& expected : texts)   // 글자마다
        {
            const auto frame{ Vision::ImageFile::Load(folder->parent_path() / expected.m_file) };   // 이미지
            const std::string text{ frame ? Vision::BuffDetector::ReadText(*frame, expected.m_icon, expected.m_isDebuff).value_or("") : std::string{ expected.m_text } };   // 읽은 글자 (파일이 없으면 건너뜀)
            if (text == expected.m_text) ++textMatched;   // 맞음
            else textFailures += std::format(" [{} (정답 {})]", text, expected.m_text);   // 틀림
        }
        reporter.Check(textMatched == texts.size(), "버프 남은 시간 글자 · 밝은 바닥 · 11초 · 소수", std::format("{}/{}{}", textMatched, texts.size(), textFailures));   // 결과
    }

    // 큐브(시드 보스) 체력바와 서포터 화면 (2026-12-25): 큐브 = 숫자 · 글자 위치 · 막대 색 열, 나머지 = 체력 · 시간 없음
    void CheckCubeBossSamples(Reporter& reporter, const std::filesystem::path& reportPath)   // 큐브 · 서포터 화면 검사 본체
    {
        const auto folder{ FindSampleFolder(reportPath.parent_path()) };   // Verify/screens
        if (!folder.has_value()) { reporter.Check(true, "큐브 · 서포터 원본 (건너뜀)", "Verify/screens 없음"); return; }   // 데이터 없는 PC
        const std::filesystem::path rawFolder{ folder->parent_path() / L"vision" / L"2026-12-25" };   // 원본 샘플 폴더
        if (std::error_code folderError; !std::filesystem::is_directory(rawFolder, folderError)) { reporter.Check(true, "큐브 · 서포터 원본 (건너뜀)", "폴더 없음"); return; }   // 폴더 없음

        constexpr std::wstring_view CUBE_FILE{ L"boss_hp_cube_seed.webp" };   // 큐브 시드 보스
        constexpr std::array<std::wstring_view, 3> NO_BOSS_FILES{ L"support_buffs_chaos.webp", L"support_fixed4_active.webp", L"support_fixed4_partial.webp" };   // 체력 · 시간이 없는 화면
        constexpr std::int64_t CUBE_CURRENT{ 164'073'010'025 };   // 현재 체력
        constexpr std::int64_t CUBE_MAXIMUM{ 169'732'606'878 };   // 최대 체력
        constexpr int CUBE_LINES{ 12 };                           // 남은 줄 수
        constexpr Vision::PixelRect CUBE_BOUNDS{ 821, 98, 213, 13 };   // 체력 글자 줄 위치
        constexpr int BOUNDS_TOLERANCE{ 2 };                      // 위치 허용 오차 (픽셀)
        constexpr std::size_t CUBE_COLUMNS{ 217 };                // 막대 색 열 수
        constexpr std::size_t BLUE_COLUMN{ 60 - 1 };              // 60번째 열 (채워진 파란 부분)
        constexpr std::size_t RED_COLUMN{ 210 - 1 };              // 210번째 열 (빈 노란 부분)
        constexpr std::size_t RED{ 0 };                           // 색 배열의 R 칸
        constexpr std::size_t BLUE{ 2 };                          // 색 배열의 B 칸

        bool isCubeLoaded{};                                               // 큐브 파일을 읽었는지
        std::optional<Vision::BossHealthReading> cube;                     // 큐브 체력
        std::optional<Vision::BossTimerReading> cubeTimer;                 // 큐브 시간
        std::array<bool, NO_BOSS_FILES.size()> isLoaded{};                 // 나머지 파일을 읽었는지
        std::array<std::optional<Vision::BossHealthReading>, NO_BOSS_FILES.size()> healths{};   // 나머지 체력
        std::array<std::optional<Vision::BossTimerReading>, NO_BOSS_FILES.size()> timers{};     // 나머지 시간
        std::thread worker{ [&]                                            // OCR 일꾼 스레드
            {
                const Vision::VisionApartment apartment;                   // WinRT 준비
                const Vision::TextRecognizer recognizer;                   // OCR
                if (const auto frame{ Vision::ImageFile::Load(rawFolder / CUBE_FILE) })   // 큐브
                {
                    isCubeLoaded = true;                                   // 읽음
                    cube = Vision::BossHealthDetector::Detect(*frame, recognizer);        // 체력
                    cubeTimer = Vision::BossTimerDetector::Detect(*frame, recognizer);    // 시간
                }
                for (std::size_t index{}; index < NO_BOSS_FILES.size(); ++index)   // 나머지 화면
                {
                    const auto frame{ Vision::ImageFile::Load(rawFolder / NO_BOSS_FILES[index]) };   // 이미지
                    if (!frame.has_value()) continue;                      // 없으면 건너뜀
                    isLoaded[index] = true;                                // 읽음
                    healths[index] = Vision::BossHealthDetector::Detect(*frame, recognizer);   // 체력
                    timers[index] = Vision::BossTimerDetector::Detect(*frame, recognizer);     // 시간
                }
            } };
        worker.join();   // 기다림

        if (!isCubeLoaded) reporter.Check(true, "큐브 보스 체력 (건너뜀)", "파일 없음");   // 파일 없음
        else
        {
            reporter.Check(cube && cube->m_current == CUBE_CURRENT && cube->m_maximum == CUBE_MAXIMUM && cube->m_lines == CUBE_LINES, "큐브 보스 체력 · 현재 · 최대 · 12줄",   // 숫자 확인
                cube ? std::format("{} / {} · {}줄", cube->m_current, cube->m_maximum, cube->m_lines.value_or(0)) : std::string{ "못 읽음" });   // 숫자

            const Vision::PixelRect bounds{ cube && cube->m_textBounds ? *cube->m_textBounds : Vision::PixelRect{} };   // 읽은 글자 위치
            const auto isNear{ [](int actual, int expected) { return std::abs(actual - expected) <= BOUNDS_TOLERANCE; } };   // 허용 오차 안
            reporter.Check(isNear(bounds.m_x, CUBE_BOUNDS.m_x) && isNear(bounds.m_y, CUBE_BOUNDS.m_y) && isNear(bounds.m_width, CUBE_BOUNDS.m_width) && isNear(bounds.m_height, CUBE_BOUNDS.m_height),   // 글자 위치 확인
                "큐브 보스 체력 · 글자 줄 위치 (821,98,213,13 ±2)", std::format("{},{},{},{}", bounds.m_x, bounds.m_y, bounds.m_width, bounds.m_height));   // 위치

            const std::size_t columnCount{ cube ? cube->m_barColumns.size() : 0 };   // 열 수
            bool isColorOk{ columnCount == CUBE_COLUMNS };                           // 열 수가 맞아야 색을 봄
            if (isColorOk)   // 열 수가 맞을 때만
            {
                const Vision::BarColumn& filled{ cube->m_barColumns[BLUE_COLUMN] };   // 채워진 열
                const Vision::BarColumn& empty{ cube->m_barColumns[RED_COLUMN] };     // 빈 열
                isColorOk = filled.m_top[BLUE] > filled.m_top[RED] && filled.m_bottom[BLUE] > filled.m_bottom[RED]   // 위아래 모두 파랑 > 빨강
                    && empty.m_top[RED] > empty.m_top[BLUE] && empty.m_bottom[RED] > empty.m_bottom[BLUE];          // 위아래 모두 빨강 > 파랑
            }
            reporter.Check(isColorOk, "큐브 보스 체력 · 막대 색 열 217개 (60번째 파랑 · 210번째 빨강)", std::format("{}개", columnCount));   // 막대 색

            reporter.Check(!cubeTimer.has_value(), "큐브 보스 · 남은 시간 없음", std::format("{}", cubeTimer ? cubeTimer->m_seconds : -1));   // 화면의 '남은 시간'은 인식 영역 밖
        }

        for (std::size_t index{}; index < NO_BOSS_FILES.size(); ++index)   // 나머지 결과
        {
            const std::string name{ Core::TextEncoding::WideToUTF8(std::wstring{ NO_BOSS_FILES[index] }) };   // 보고용 파일 이름
            if (!isLoaded[index]) { reporter.Check(true, std::format("서포터 화면 {} (건너뜀)", name), "파일 없음"); continue; }   // 파일 없음
            reporter.Check(!healths[index].has_value() && !timers[index].has_value(), std::format("서포터 화면 {} · 보스 체력 · 시간 없음", name),   // 체력 · 시간 모두 없어야 함
                std::format("체력 {} · 시간 {}", healths[index] ? healths[index]->m_current : -1, timers[index] ? timers[index]->m_seconds : -1));   // 실제 값
        }
    }
}
