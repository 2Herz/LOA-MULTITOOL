module LostArkMultiTool.Core.SelfTest.Checks;  // 자체 검사 · 화면 인식 (공통 · 캐릭터 · 원본 화면)

import std;  // 표준 라이브러리
import LostArkMultiTool.Core.SelfTest.Support;  // 검사 공통 도구
import LostArkMultiTool.Core.TextEncoding;
import LostArkMultiTool.Vision.BossHealthDetector;
import LostArkMultiTool.Vision.BossTimerDetector;  // 광폭화 · 토벌 남은 시간
import LostArkMultiTool.Vision.CombatAnalyzerDetector;  // 전투 분석기 인식기
import LostArkMultiTool.Vision.CharacterDetector;
import LostArkMultiTool.Vision.NameplateMemory;
import LostArkMultiTool.Vision.FrameImage;
import LostArkMultiTool.Vision.ImageFile;
import LostArkMultiTool.Vision.ScreenCaptureService;
import LostArkMultiTool.Vision.ScreenWatcher;
import LostArkMultiTool.Vision.TextRecognizer;
import LostArkMultiTool.Services.CombatSimulatorStore;  // 전투력 시뮬레이터 저장 변환 검사
import LostArkMultiTool.Services.MarketRefineSimulationService;  // 재련 시세 갱신 검사

namespace LostArkMultiTool::Core::SelfTest  // 자체 검사 네임스페이스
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

    namespace  // 이 파일에서만 쓰는 상수 · 도우미
    {
        constexpr double ITEM_LEVEL_EPSILON{ 0.001 };   // 아이템 레벨 비교 오차
        constexpr std::size_t MIN_SAMPLE_NAMES{ 2 };    // 이름 검사에 필요한 이름 수 (화면 속 캐릭터 + 다른 캐릭터)

        // 샘플 옆 글자 파일의 줄들 (UTF-8, 실제 캐릭터 이름을 코드에 적지 않으려고 따로 둠 · 없으면 빈 목록)
        [[nodiscard]] std::vector<std::wstring> ReadSampleLines(const std::filesystem::path& path)
        {
            std::vector<std::wstring> lines;                       // 결과
            std::ifstream file{ path, std::ios::binary };          // 파일
            std::string line;                                      // 한 줄
            while (std::getline(file, line))                       // 줄마다
            {
                if (line.ends_with('\r')) line.pop_back();         // 줄바꿈 정리
                if (!line.empty()) lines.push_back(Core::TextEncoding::UTF8ToWide(line));   // 빈 줄은 뺌
            }
            return lines;                                          // 줄들
        }
    }

    // 원정대 이름 맞추기 (자모 거리 · 애매함 · 별칭) + 아이템 레벨 읽기 (OCR 없이)
    void CheckCharacterMatching(Reporter& reporter)
    {
        constexpr std::size_t ONE_JAMO{ 1 };                                                // 자모 하나 차이
        const bool isJamo = Vision::CharacterDetector::FindJamoDistance(L"달밝이", L"달박이") == ONE_JAMO      // 겹받침 → 홑받침
            && Vision::CharacterDetector::FindJamoDistance(L"삶터", L"삵터") == ONE_JAMO                       // 받침 하나 다름
            && Vision::CharacterDetector::FindJamoDistance(L"도토리", L"도토리") == 0;                         // 같음
        reporter.Check(isJamo, "현재 캐릭터 · 자모 거리 (달밝이↔달박이 1 · 삶터↔삵터 1)");

        const Vision::CharacterDetector detector{ { L"달밝이", L"별밝이", L"삶터", L"도토리" } };   // 검사 원정대
        const auto fuzzy = detector.MatchName(L"달박이");                                    // 한 자모 오인식
        const auto exact = detector.MatchName(L"도토리");                                    // 정확히 같음
        const auto other = detector.MatchName(L"솔바람");                                      // 다른 사람
        const auto title = detector.MatchName(L"죽음의");                                    // 칭호
        const bool isMatched = fuzzy && fuzzy->first == L"달밝이" && fuzzy->second == ONE_JAMO
            && exact && exact->first == L"도토리" && exact->second == 0 && !other && !title;
        reporter.Check(isMatched, "현재 캐릭터 · 원정대 이름 맞추기 (OCR 한 자모 오인식 · 다른 사람 · 칭호 제외)");

        const Vision::CharacterDetector ambiguous{ { L"가나", L"가다" } };                   // 거리가 같은 두 이름
        reporter.Check(!ambiguous.MatchName(L"가라").has_value(), "현재 캐릭터 · 애매하면 고르지 않음 (가라 → 가나 · 가다)");

        const Vision::CharacterDetector aliased{ { L"달밝이" }, { Vision::CharacterAlias{ L"달밤 이", L"달밝이" } } };   // 별칭 (띄어쓰기 무시)
        const auto alias = aliased.MatchName(L"달밤이");                                     // 별칭 글자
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
        const std::vector<std::wstring> roster = ReadSampleLines(*folder / L"character_names.txt");   // 원정대 (첫 줄 = 화면 속 캐릭터, 마지막 줄 = 다른 사람)
        const std::vector<std::wstring> guild = ReadSampleLines(*folder / L"character_guild.txt");    // 화면 속 길드 이름 (한 줄)
        if (roster.size() < MIN_SAMPLE_NAMES || guild.empty()) { reporter.Note("현재 캐릭터 샘플 검사 건너뜀 (이름 파일 없음)"); return; }   // 정답이 없음
        const std::wstring& ownName = roster.front();                                 // 화면 속 캐릭터
        const std::wstring& otherName = roster[1];                                    // 원정대의 다른 캐릭터

        std::vector<std::pair<std::string, bool>> outcomes;                           // (내용, 통과)
        std::thread worker{ [&]                                                       // OCR 일꾼 스레드
            {
                const Vision::VisionApartment apartment;                              // WinRT · DPI 준비
                const Vision::TextRecognizer recognizer;                              // OCR 엔진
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
                constexpr int EXPECTED_LEFT{ 985 };                                   // 기대 위치 (샘플 기준 내 캐릭터 이름 글자)
                constexpr int EXPECTED_RIGHT{ 1022 };
                constexpr int POSITION_TOLERANCE{ 3 };                                // 허용 오차 (픽셀)
                outcomes.emplace_back(blob ? std::format("내 이름표 위치 x {} ~ {} · y {} · {}×{}", blob->m_bounds.m_x, blob->m_bounds.GetRight() - 1, blob->m_bounds.m_y,
                    blob->m_bounds.m_width, blob->m_bounds.m_height) : std::string{ "내 이름표 위치: 못 찾음" },
                    blob && std::abs(blob->m_bounds.m_x - EXPECTED_LEFT) <= POSITION_TOLERANCE && std::abs(blob->m_bounds.GetRight() - 1 - EXPECTED_RIGHT) <= POSITION_TOLERANCE);

                const auto plate = read(L"character_nameplate.webp");                // 처음: 이름표 OCR로 맞추고 모양 기억
                outcomes.emplace_back("이름표 → 내 캐릭터 (이름표만 3배 OCR · 자모 비교) : " + describe(plate),
                    plate && plate->m_signal == Vision::CharacterSignal::SIGNAL_NAME && plate->m_name == ownName);
                const bool isLearned = blob && memory->Match(blob->m_shape) == std::optional<std::string>{ Core::TextEncoding::WideToUTF8(ownName) };   // 모양 기억
                outcomes.emplace_back("이름표 모양 기억 → 다음부터 모양으로 내 캐릭터 (글자로 한 번 더 확인)", isLearned);

                const auto manual = std::make_shared<Vision::NameplateMemory>(Vision::MemoryStorage::STORAGE_NONE);   // [변경]으로 고를 때 흐름
                if (blob) manual->SetPending(blob->m_shape);                          // 못 알아본 모양 대기
                constexpr std::chrono::seconds PENDING_AGE{ 60 };                     // 대기 시간
                const bool isPicked = manual->LearnPending(Core::TextEncoding::WideToUTF8(otherName), PENDING_AGE)
                    && manual->Match(blob->m_shape) == std::optional<std::string>{ Core::TextEncoding::WideToUTF8(otherName) };   // 고른 캐릭터로 기억
                outcomes.emplace_back("[변경]으로 고르면 그 이름표 모양을 기억", isPicked);
                const Vision::CharacterDetector wrongMemory{ roster, {}, manual };    // 이 이름표 모양이 다른 캐릭터로 기억된 상태
                const auto verified = plateFrame ? std::optional{ wrongMemory.Detect(*plateFrame, recognizer, false, true) } : std::nullopt;   // 로딩 직후 확인
                outcomes.emplace_back("로딩 직후 다시 확인 → 모양이 다른 캐릭터로 기억돼 있어도 이름표 글자로 내 캐릭터 : " + describe(verified),
                    verified && verified->m_signal == Vision::CharacterSignal::SIGNAL_NAME && verified->m_name == ownName);
                // v1.12.9: 창고 화면 (실제 캡처) — 노란 아이템 아이콘을 이름표로 잡고 모양만 닮아 다른 캐릭터로 바뀌던 문제 · 창고 창 제목이 보이면 이름 인식 건너뜀
                const auto storageFrame = load(L"character_storage_wrong.webp");     // 창고 화면
                const auto storageBlob = storageFrame ? Vision::NameplateMemory::FindOwnNameplate(*storageFrame) : std::nullopt;   // 노란 아이템 아이콘 (이름표로 잡힘)
                const auto storageMemory = std::make_shared<Vision::NameplateMemory>(Vision::MemoryStorage::STORAGE_NONE);   // 그 모양을 다른 캐릭터로 잘못 기억한 상태
                if (storageBlob) storageMemory->Learn(Core::TextEncoding::WideToUTF8(otherName), storageBlob->m_shape);
                const Vision::CharacterDetector storageDetector{ roster, {}, storageMemory };   // 인식기
                const auto storageIcon = storageFrame ? std::optional{ storageDetector.Detect(*storageFrame, recognizer, false, false) } : std::nullopt;   // 이름표 덩어리만 (전체 OCR 없이)
                outcomes.emplace_back("창고의 노란 아이콘 모양이 기억돼 있어도 글자가 없으면 바꾸지 않음 : " + describe(storageIcon),
                    storageBlob && storageIcon && storageIcon->m_signal != Vision::CharacterSignal::SIGNAL_NAME);
                Vision::TextResult storageText;                                       // 창고 창 제목 + 원정대 이름이 같이 보이는 OCR 결과
                for (const std::wstring_view line : { std::wstring_view{ L"원정대 창고" }, std::wstring_view{ L"개인창고" }, std::wstring_view{ L"소지품" }, std::wstring_view{ otherName } })
                    storageText.m_lines.push_back(Vision::TextLine{ std::wstring{ line }, Vision::PixelRect{ 960, 400, 40, 13 }, { Vision::TextWord{ std::wstring{ line }, Vision::PixelRect{ 960, 400, 40, 13 } } } });
                const auto storageParsed = detector.Parse(storageText, 1920, 1080);   // 해석
                outcomes.emplace_back("창고 창 제목이 보이면 이름 인식 건너뜀", storageParsed.m_signal != Vision::CharacterSignal::SIGNAL_NAME);
                // v1.12.8: 기억한 모양과 닮아도 그 자리 글자가 원정대 이름이 아니면 바꾸지 않음 (창고 창 노란 글자 → 다른 캐릭터로 읽히던 문제)
                const std::vector<std::wstring> otherRoster(roster.begin() + 1, roster.end());   // 화면 속 캐릭터가 없는 원정대
                const Vision::CharacterDetector strangerPlate{ otherRoster, {}, manual }; // 이 모양을 다른 캐릭터로 기억한 상태
                const auto stranger = plateFrame ? std::optional{ strangerPlate.Detect(*plateFrame, recognizer, false, false) } : std::nullopt;   // 평소 확인
                outcomes.emplace_back("모양은 다른 캐릭터와 같아도 글자가 원정대 이름이 아니면 바꾸지 않음 : " + describe(stranger),
                    stranger && !(stranger->m_signal == Vision::CharacterSignal::SIGNAL_NAME && stranger->m_name == otherName));

                const auto info = read(L"character_info.webp");                      // 캐릭터 정보 창 ("Lv." 줄 위 이름)
                const bool isInfoRead = info && (info->m_signal == Vision::CharacterSignal::SIGNAL_NAME ? info->m_name == ownName
                    : (!info->m_unknownName.empty() && info->m_unknownName != guild.front()));       // 길드 이름(영지 "Lv.38" 줄 위)을 이름으로 잡으면 안 됨
                outcomes.emplace_back("정보 창 → 내 캐릭터 또는 별칭 후보 : " + describe(info) + " · 못 맞춘 글자 '" + (info ? Core::TextEncoding::WideToUTF8(info->m_unknownName) : std::string{}) + "'", isInfoRead);
                if (info && info->m_signal != Vision::CharacterSignal::SIGNAL_NAME && !info->m_unknownName.empty())   // 별칭으로 기억하면 다음엔 맞춤
                {
                    const Vision::CharacterDetector aliased{ roster, { Vision::CharacterAlias{ info->m_unknownName, ownName } } };   // 별칭 인식기
                    const auto infoFrame = load(L"character_info.webp");             // 다시 읽기
                    const auto again = infoFrame ? std::optional{ aliased.Detect(*infoFrame, recognizer) } : std::nullopt;
                    outcomes.emplace_back("정보 창 별칭 기억 → 내 캐릭터 : " + describe(again), again && again->m_signal == Vision::CharacterSignal::SIGNAL_NAME && again->m_name == ownName);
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
                outcomes.emplace_back("이름표 화면 (전체 확인 없이, 확인 요구) → 내 캐릭터 : " + describe(plateBasic),
                    plateBasic && plateBasic->m_signal == Vision::CharacterSignal::SIGNAL_NAME && plateBasic->m_name == ownName);
                const auto plateFull = plateFrame ? std::optional{ detector.Detect(*plateFrame, recognizer, true, true) } : std::nullopt;   // 화면 전체까지 확인
                outcomes.emplace_back("이름표 화면 (전체 확인) → 내 캐릭터 + 화면 전체 확인함 : " + describe(plateFull),
                    plateFull && plateFull->m_signal == Vision::CharacterSignal::SIGNAL_NAME && plateFull->m_name == ownName && plateFull->m_isFullScanned);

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

    // 2부 캐릭터 정보 창 샘플: 이름 · 장착 아이템 레벨 (정답 이름은 샘플 옆 글자 파일에서 읽음, 샘플이 없으면 건너뜀)
    void CheckCharacterPart2Samples(Reporter& reporter, const std::filesystem::path& reportPath)
    {
        const auto folder = FindSampleFolder(reportPath.parent_path());               // 샘플 폴더
        const std::filesystem::path sampleFolder = folder ? folder->parent_path() / L"vision" / L"2026-12-25" : std::filesystem::path{};   // 2부 샘플 폴더
        std::ifstream nameFile{ sampleFolder / L"character_info_part2_name.txt", std::ios::binary };   // 정답 이름 (UTF-8 한 줄)
        std::string answer;                                                           // 정답 이름
        if (!folder || !std::getline(nameFile, answer)) { reporter.Note("2부 정보 창 샘플 검사 건너뜀 (샘플 없음)"); return; }   // 개발 PC가 아님
        if (answer.ends_with('\r')) answer.pop_back();                                // 줄바꿈 정리
        const std::wstring name = Core::TextEncoding::UTF8ToWide(answer);             // 비교할 이름

        std::vector<std::pair<std::string, bool>> outcomes;                           // (내용, 통과)
        std::thread worker{ [&]                                                       // OCR 일꾼 스레드
            {
                constexpr double EXPECTED_LEVEL{ 1789.06 };                           // 화면의 장착 아이템 레벨
                const std::vector<std::wstring> others{ L"가람별", L"도토리", L"해오름" };   // 화면에 없는 가짜 원정대 이름
                std::vector<std::wstring> roster = others;                            // 원정대
                roster.push_back(name);                                               // 정답 이름 추가
                const Vision::VisionApartment apartment;                              // WinRT · DPI 준비
                const Vision::TextRecognizer recognizer;                              // OCR 엔진
                const Vision::CharacterDetector detector{ roster };                   // 원정대에 있는 경우
                const Vision::CharacterDetector stranger{ others };                   // 원정대에 없는 경우 (남의 정보 창)
                const std::array<std::pair<std::string_view, std::wstring_view>, 3> samples{ {   // (설명, 파일)
                    { "창만 자른 원본", L"character_info_part2_crop.png" },   // 창만
                    { "게임 화면 가운데", L"character_info_part2_full_mid.png" },   // 전체 화면
                    { "이름표를 가린 오른쪽", L"character_info_part2_full_over.png" } } };   // 창이 이름표를 가림
                for (const auto& [label, file] : samples)                             // 샘플마다
                {
                    const auto frame = Vision::ImageFile::Load(sampleFolder / file);  // 이미지
                    if (!frame) { outcomes.emplace_back(std::format("{} : 파일을 못 읽음", label), false); continue; }   // 파일 없음
                    const auto started = std::chrono::steady_clock::now();            // 읽기 시작
                    const auto own = detector.Detect(*frame, recognizer);             // 내 정보 창
                    const std::chrono::duration<double, std::milli> elapsed = std::chrono::steady_clock::now() - started;   // 읽는 데 걸린 시간
                    const bool isNamed = own.m_signal == Vision::CharacterSignal::SIGNAL_NAME && own.m_source == Vision::CharacterSource::SOURCE_INFO_WINDOW && own.m_name == name;   // 이름
                    outcomes.emplace_back(std::format("{} → 정보 창에서 이름 · 읽기 {:.0f}ms", label, elapsed.count()), isNamed);   // 이름이 맞는지 + 걸린 시간
                    outcomes.emplace_back(std::format("{} → 아이템 레벨 {:.2f}", label, own.m_itemLevel.value_or(0.0)),   // 읽은 레벨
                        own.m_itemLevel && std::abs(*own.m_itemLevel - EXPECTED_LEVEL) < ITEM_LEVEL_EPSILON);   // 전투력과 섞이지 않은 값
                    const auto other = stranger.Detect(*frame, recognizer);           // 남의 정보 창
                    outcomes.emplace_back(std::format("{} → 원정대에 없으면 확정하지 않고 별칭 후보만", label),   // 남의 정보 창
                        other.m_signal == Vision::CharacterSignal::SIGNAL_NONE && !other.m_itemLevel && !other.m_unknownName.empty());   // 신호 · 레벨은 없고 후보만
                }
            } };
        worker.join();                                                                // 끝날 때까지 기다림
        for (const auto& [text, isPassed] : outcomes) reporter.Check(isPassed, "2부 정보 창 샘플", text);   // 기록
    }

    // 정보 창 · 이름표 우선순위: 이름표를 잘못 읽어도 정보 창이 이기고, 정보 창으로 확인한 캐릭터는 이름표 오인식으로 안 바뀜
    void CheckCharacterPriority(Reporter& reporter, const std::filesystem::path& reportPath)   // 출처 우선순위 · 닮은 이름 · 실제 화면
    {
        // 1) 그림 없이: 출처 우선순위
        const auto makePlate = [](std::wstring name, bool isExact)                    // 이름표 읽기 하나 만들기
            {
                Vision::CharacterReading reading;                                     // 결과
                reading.m_signal = Vision::CharacterSignal::SIGNAL_NAME;              // 이름 찾음
                reading.m_source = Vision::CharacterSource::SOURCE_NAMEPLATE;         // 이름표
                reading.m_name = std::move(name);                                     // 이름
                reading.m_isExact = isExact;                                          // 똑같이 읽었는지
                return reading;                                                       // 돌려줌
            };
        Vision::CharacterArbiter arbiter;                                             // 우선순위 도구
        const bool isFreeFirst = !arbiter.IsHeld(makePlate(L"도토리", true));         // 확인 전에는 이름표를 그대로 씀
        arbiter.Confirm(L"가람별", Vision::CharacterSource::SOURCE_INFO_WINDOW);      // 정보 창으로 확인
        bool isHeldLong = true;                                                       // 보류가 이어졌는지
        for (int count = 1; count < Vision::CharacterArbiter::PLATE_OVERRIDE_REPEATS; ++count) isHeldLong = arbiter.IsHeld(makePlate(L"도토리", true)) && isHeldLong;   // 다른 이름표가 이어짐
        const bool isReleased = !arbiter.IsHeld(makePlate(L"도토리", true));          // 오래 이어지면 따름 (로딩을 놓친 경우)
        bool isFuzzyHeld = true;                                                      // 비슷하게만 읽은 이름표
        for (int count = 0; count <= Vision::CharacterArbiter::PLATE_OVERRIDE_REPEATS; ++count) isFuzzyHeld = arbiter.IsHeld(makePlate(L"도토리", false)) && isFuzzyHeld;   // 끝까지 보류
        arbiter.Reset();                                                              // 로딩 · 선택 화면
        reporter.Check(isFreeFirst && isHeldLong && isReleased && isFuzzyHeld && !arbiter.IsHeld(makePlate(L"도토리", true)),   // 다섯 단계가 모두 맞아야 통과
            "현재 캐릭터 · 정보 창으로 확인한 뒤의 다른 이름표는 보류 (오래 이어지거나 로딩이면 풀림)");   // 우선순위

        // 2) 그림 없이: 비슷한 이름이 둘이면 이름표만으로 정하지 않음
        constexpr int SCREEN_WIDTH{ 1920 };                                           // 가짜 화면 가로
        constexpr int SCREEN_HEIGHT{ 1080 };                                          // 가짜 화면 세로
        constexpr std::array<std::uint8_t, Vision::FrameImage::BYTES_PER_PIXEL> PLATE_COLOR{ 180, 235, 240, 255 };                   // 연한 노란색 (BGRA)
        constexpr Vision::PixelRect PLATE_BOUNDS{ 940, 380, 40, 14 };                 // 이름표 자리
        std::vector<std::uint8_t> pixels(static_cast<std::size_t>(SCREEN_WIDTH) * SCREEN_HEIGHT * Vision::FrameImage::BYTES_PER_PIXEL);   // 픽셀
        for (std::size_t index = 0; index < pixels.size(); ++index) pixels[index] = PLATE_COLOR[index % Vision::FrameImage::BYTES_PER_PIXEL];   // 노란 화면
        const Vision::FrameImage yellow{ SCREEN_WIDTH, SCREEN_HEIGHT, std::move(pixels) };   // 화면
        Vision::TextResult plateText;                                                 // 이름표 OCR 결과 ("가람별"을 한 자모 틀리게 읽음)
        plateText.m_lines.push_back(Vision::TextLine{ L"가암별", PLATE_BOUNDS, { Vision::TextWord{ L"가암별", PLATE_BOUNDS } } });   // 한 줄
        const auto alone = Vision::CharacterDetector{ { L"가람별", L"도토리" } }.Parse(plateText, SCREEN_WIDTH, SCREEN_HEIGHT, &yellow);    // 비슷한 이름 없음
        const auto twins = Vision::CharacterDetector{ { L"가람별", L"가랑별" } }.Parse(plateText, SCREEN_WIDTH, SCREEN_HEIGHT, &yellow);   // 비슷한 이름 있음
        reporter.Check(alone.m_name == L"가람별" && twins.m_signal == Vision::CharacterSignal::SIGNAL_NONE, "현재 캐릭터 · 비슷한 이름이 둘이면 이름표만으로 정하지 않음");   // 비슷한 이름

        // 3) 실제 화면: 캡처 3장 + 이름표가 다른 캐릭터로 보이는 합성 2장
        const auto folder = FindSampleFolder(reportPath.parent_path());               // 샘플 폴더
        const std::filesystem::path sampleFolder = folder ? folder->parent_path() / L"vision" / L"2026-12-27" : std::filesystem::path{};   // 이번 샘플 폴더
        const std::vector<std::wstring> names = folder ? ReadSampleLines(sampleFolder / L"character_priority_names.txt") : std::vector<std::wstring>{};   // 정답 (첫 줄 = 정보 창, 둘째 줄 = 잘못 보이는 이름표)
        constexpr std::size_t NAME_LINES{ 2 };                                        // 필요한 줄 수
        if (names.size() < NAME_LINES) { reporter.Note("정보 창 우선순위 샘플 검사 건너뜀 (샘플 없음)"); return; }   // 개발 PC가 아님
        std::vector<std::pair<std::string, bool>> outcomes;                           // (내용, 통과)
        std::optional<bool> isFoundWithoutLevel;                                      // 레벨 없이도 정답을 고르는지 (닮은 이름 검사가 레벨 판정까지 탔는지 확인용)
        std::thread worker{ [&]                                                       // OCR 일꾼 스레드
            {
                constexpr double SAVED_LEVEL{ 1789.38 };                              // 저장된 레벨 (화면 1789.37의 반올림)
                constexpr double OTHER_LEVEL{ 1700.62 };                              // 다른 캐릭터의 저장된 레벨
                constexpr std::int64_t EXPECTED_LEVEL{ 178937 };                      // 화면 레벨 × 100
                constexpr std::chrono::milliseconds TICK{ 200 };                      // 감시 주기
                constexpr std::chrono::seconds INTERVAL{ 1 };                         // 캐릭터 확인 간격
                constexpr int PLATE_TICKS{ 30 };                                      // 이름표만 보이는 시간 (6초)
                constexpr int INFO_TICKS{ 50 };                                       // 정보 창을 연 시간 (10초)
                const Vision::VisionApartment apartment;                              // WinRT · DPI 준비
                const Vision::TextRecognizer recognizer;                              // OCR 엔진
                const Vision::CharacterDetector detector{ { names[1], names[0] }, {}, nullptr, { OTHER_LEVEL, SAVED_LEVEL } };   // 인식기
                const std::string own = Core::TextEncoding::WideToUTF8(names[0]);     // 정답
                const std::string wrong = Core::TextEncoding::WideToUTF8(names[1]);   // 잘못 보이는 이름
                const auto plate = Vision::ImageFile::Load(sampleFolder / L"character_wrong_plate.png");   // 다른 이름표 화면
                for (const std::wstring_view file : { L"180.webp", L"181.webp", L"182.webp", L"character_info_wrong_plate.png" })   // 정보 창 화면마다
                {
                    const std::string label = Core::TextEncoding::WideToUTF8(file);   // 파일 이름
                    const auto info = Vision::ImageFile::Load(sampleFolder / file);   // 정보 창 화면
                    if (!plate || !info) { outcomes.emplace_back(label + " : 파일을 못 읽음", false); continue; }   // 파일 없음
                    Vision::CharacterTracker tracker;                                 // 감시기와 같은 판단 코드
                    std::chrono::steady_clock::time_point now{ std::chrono::hours{ 1 } };   // 가짜 시계
                    std::string current;                                              // 지금 캐릭터
                    std::int64_t level = 0;                                           // 정보 창 레벨
                    const auto play = [&](const Vision::FrameImage& frame, int ticks) // 같은 화면을 한동안 보여 줌
                        {
                            for (int tick = 0; tick < ticks; ++tick, now += TICK)     // 주기마다
                            {
                                if (!tracker.IsDue(now)) continue;                    // 차례가 아님
                                for (const Vision::ScanResult& result : tracker.Step(detector, frame, recognizer, now, INTERVAL))   // 결과마다
                                {
                                    if (result.m_screenName != Vision::CharacterDetector::SCREEN_NAME) continue;   // 캐릭터 확정만
                                    current = result.m_characterName;                 // 바뀐 캐릭터
                                    for (const Vision::ScanValue& value : result.m_values)   // 값마다
                                        if (value.m_key == Vision::CharacterDetector::ITEM_LEVEL_VALUE_KEY) level = value.m_value;   // 레벨
                                }
                            }
                        };
                    play(*plate, PLATE_TICKS);                                        // 먼저 다른 캐릭터로 잡힘
                    const bool isWrongFirst = current == wrong;                       // 잘못 잡힌 상태
                    play(*info, INFO_TICKS);                                          // 정보 창을 엶
                    const bool isFixed = current == own && level == EXPECTED_LEVEL;   // 바로잡힘
                    play(*plate, PLATE_TICKS);                                        // 창을 닫고 다시 다른 이름표
                    outcomes.emplace_back(label + " → 이름표로 잘못 잡힌 뒤에도 정보 창으로 바뀌고, 닫아도 유지", isWrongFirst && isFixed && current == own);   // 결과
                }

                // 닮은 이름이 원정대에 있을 때 저장된 레벨로 가림 (둘째 글자의 중성을 두 칸 옮긴 가짜 이름)
                constexpr wchar_t VOWEL_SHIFT{ 56 };                                  // 중성 두 칸 (종성 28 × 2)
                std::wstring twin = names[0];                                         // 닮은 이름
                twin[1] = static_cast<wchar_t>(twin[1] + VOWEL_SHIFT);                // 모음만 다름
                const auto frame = Vision::ImageFile::Load(sampleFolder / L"180.webp");   // 정보 창 화면
                const Vision::CharacterDetector similar{ { twin, names[0] }, {}, nullptr, { OTHER_LEVEL, SAVED_LEVEL } };   // 닮은 이름이 있는 원정대
                outcomes.emplace_back("닮은 이름이 있으면 아이템 레벨로 가림", frame && similar.Detect(*frame, recognizer).m_name == names[0]);   // 레벨이 맞는 쪽
                const Vision::CharacterDetector noLevel{ { twin, names[0] } };        // 같은 원정대, 저장된 레벨 없음
                if (frame) isFoundWithoutLevel = noLevel.Detect(*frame, recognizer).m_name == names[0];   // 비교 결과만 남김 (이름은 적지 않음)
                // 저장된 레벨이 오래된 캐릭터를, 레벨이 우연히 같은 닮은 이름으로 바꾸지 않음 (첫 글자의 중성을 한 칸 옮긴 가짜 이름)
                constexpr double STALE_LEVEL{ 1780.0 };                               // 정답 캐릭터의 오래된 저장 레벨 (화면과 다름)
                constexpr wchar_t NEXT_VOWEL_SHIFT{ 28 };                             // 중성 한 칸 (종성 28)
                std::wstring farTwin = names[0];                                      // 정답보다 뚜렷이 먼 닮은 이름
                farTwin[0] = static_cast<wchar_t>(farTwin[0] + NEXT_VOWEL_SHIFT);     // 모음만 다름
                const Vision::CharacterDetector stale{ { names[0], farTwin }, {}, nullptr, { STALE_LEVEL, SAVED_LEVEL } };   // 화면 레벨은 닮은 이름 쪽과 같음
                outcomes.emplace_back("저장된 레벨이 오래돼도 더 가까운 이름을 유지", frame && stale.Detect(*frame, recognizer).m_name == names[0]);   // 이름이 더 가까운 쪽
            } };
        worker.join();                                                                // 끝날 때까지 기다림
        for (const auto& [text, isPassed] : outcomes) reporter.Check(isPassed, "정보 창 우선순위 샘플", text);   // 기록
        if (isFoundWithoutLevel) reporter.Note(std::format("닮은 이름 샘플 · 저장된 레벨 없이도 정답: {}", *isFoundWithoutLevel ? "예 (이 샘플은 이름만으로 갈림)" : "아니오 (레벨로 가림)"));   // 검사가 무엇을 확인했는지
    }

    namespace   // 아래 검사에서만 쓰는 도우미
    {
        // 그림 없이: "전투력" 제목 띠 모양만 정보 창으로 보는지
        void CheckInfoPanelShape(Reporter& reporter)   // 띠 모양 검사
        {
            constexpr int SCREEN_WIDTH{ 1920 };                                           // 가짜 화면 가로
            constexpr int SCREEN_HEIGHT{ 1080 };                                          // 가짜 화면 세로
            constexpr std::array<std::uint8_t, Vision::FrameImage::BYTES_PER_PIXEL> BAND_COLOR{ 32, 45, 75, 255 };   // 띠 갈색 (BGRA)
            const auto makeScreen = [&](const Vision::PixelRect& band)                    // 검은 화면에 갈색 사각형 하나
                {
                    std::vector<std::uint8_t> pixels(static_cast<std::size_t>(SCREEN_WIDTH) * SCREEN_HEIGHT * Vision::FrameImage::BYTES_PER_PIXEL);   // 픽셀
                    for (int y = band.m_y; y < band.GetBottom(); ++y)                     // 줄마다
                        for (int x = band.m_x; x < band.GetRight(); ++x)                  // 칸마다
                            std::ranges::copy(BAND_COLOR, pixels.begin() + (static_cast<std::ptrdiff_t>(y) * SCREEN_WIDTH + x) * Vision::FrameImage::BYTES_PER_PIXEL);   // 색칠
                    return Vision::FrameImage{ SCREEN_WIDTH, SCREEN_HEIGHT, std::move(pixels) };   // 화면
                };
            constexpr Vision::PixelRect LEFT_BAND{ 40, 600, 300, 22 };                    // 왼쪽에 연 정보 창의 띠
            constexpr Vision::PixelRect RIGHT_BAND{ 1600, 900, 300, 22 };                 // 오른쪽 아래로 옮긴 정보 창의 띠
            constexpr Vision::PixelRect BROWN_FLOOR{ 400, 300, 600, 300 };                // 넓은 갈색 바닥
            constexpr Vision::PixelRect SHORT_MARK{ 400, 300, 30, 22 };                   // 짧은 갈색 조각
            const auto isPanel = [&](const Vision::PixelRect& band) { return Vision::CharacterDetector::HasInfoPanel(makeScreen(band)); };   // 사전 확인
            reporter.Check(isPanel(LEFT_BAND) && isPanel(RIGHT_BAND) && !isPanel(BROWN_FLOOR) && !isPanel(SHORT_MARK), "정보 창 사전 확인 · 창 위치와 상관없이 띠 모양만 통과");   // 띠 모양
        }
    }

    // 화면 전체 OCR 줄이기 (v1.27.1): 사전 확인이 정보 창을 놓치지 않는지 + 평소 → 정보 창 → 로딩 → 선택 화면 → 접속 상태 전환
    void CheckFullScanSaving(Reporter& reporter, const std::filesystem::path& reportPath)
    {
        CheckInfoPanelShape(reporter);                                                // 1) 그림 없이: 띠 모양

        // 2) 실제 화면
        const auto folder = FindSampleFolder(reportPath.parent_path());               // 샘플 폴더
        if (!folder) { reporter.Note("화면 전체 OCR 줄이기 샘플 검사 건너뜀 (샘플 없음)"); return; }   // 개발 PC가 아님
        const std::filesystem::path visionFolder = folder->parent_path() / L"vision"; // 화면 인식 샘플
        const std::filesystem::path infoFolder = visionFolder / L"2026-12-27";        // 정보 창 우선순위 샘플
        for (const std::wstring_view file : { L"2026-12-25/character_info_part2_full_mid.png", L"2026-12-25/character_info_part2_full_over.png", L"2026-12-25/character_info_part2_crop.png",
            L"2026-12-27/180.webp", L"2026-12-27/181.webp", L"2026-12-27/182.webp", L"2026-12-27/character_info_wrong_plate.png" })   // 정보 창이 열린 화면마다
        {
            const auto frame = Vision::ImageFile::Load(visionFolder / file);          // 화면
            reporter.Check(frame && Vision::CharacterDetector::HasInfoPanel(*frame), "정보 창 사전 확인 · 열린 화면 통과", Core::TextEncoding::WideToUTF8(file));   // 놓치면 안 됨
        }
        for (const std::wstring_view file : { L"boss_hp.webp", L"boss_hp_low.webp", L"topbar_shard.webp", L"character_nameplate.webp", L"combat_dps_man.webp", L"raid_serka_full.webp" })   // 정보 창이 없는 화면마다
        {
            const auto frame = Vision::ImageFile::Load(*folder / file);               // 화면
            reporter.Check(frame && !Vision::CharacterDetector::HasInfoPanel(*frame), "정보 창 사전 확인 · 전투 · 마을 화면은 건너뜀", Core::TextEncoding::WideToUTF8(file));   // 절약되는지
        }

        // 3) 상태 전환 (감시기와 같은 판단 코드 + 가짜 시계)
        const std::vector<std::wstring> names = ReadSampleLines(infoFolder / L"character_priority_names.txt");   // 첫 줄 = 정보 창 캐릭터, 둘째 줄 = 이름표 캐릭터
        constexpr std::size_t NAME_LINES{ 2 };                                        // 필요한 줄 수
        if (names.size() < NAME_LINES) { reporter.Note("캐릭터 상태 전환 샘플 검사 건너뜀 (이름 샘플 없음)"); return; }   // 개발 PC가 아님
        std::vector<std::pair<std::string, bool>> outcomes;                           // (내용, 통과)
        std::thread worker{ [&]                                                       // OCR 일꾼 스레드
            {
                constexpr std::chrono::milliseconds TICK{ 200 };                      // 감시 주기
                constexpr std::chrono::seconds INTERVAL{ 2 };                         // 캐릭터 확인 간격 (기본값)
                constexpr int STEADY_TICKS{ 100 };                                    // 평소 상태로 두는 시간 (20초)
                constexpr int INFO_TICKS{ 30 };                                       // 정보 창을 알아봐야 하는 시간 (6초)
                constexpr int LOBBY_TICKS{ 50 };                                      // 선택 화면을 알아봐야 하는 시간 (10초)
                constexpr int LOADING_TICKS{ 25 };                                    // 로딩 시간 (5초)
                const Vision::VisionApartment apartment;                              // WinRT · DPI 준비
                const Vision::TextRecognizer recognizer;                              // OCR 엔진
                const Vision::CharacterDetector detector{ { names[1], names[0] } };   // 인식기
                const std::string infoName = Core::TextEncoding::WideToUTF8(names[0]);    // 정보 창 캐릭터
                const std::string plateName = Core::TextEncoding::WideToUTF8(names[1]);   // 이름표 캐릭터
                const auto plate = Vision::ImageFile::Load(infoFolder / L"character_wrong_plate.png");   // 마을 (이름표)
                const auto info = Vision::ImageFile::Load(infoFolder / L"180.webp");  // 정보 창
                const auto loading = Vision::ImageFile::Load(*folder / L"loading.webp");   // 로딩
                const auto lobby = Vision::ImageFile::Load(*folder / L"character_select.webp");   // 캐릭터 선택
                if (!plate || !info || !loading || !lobby) { outcomes.emplace_back("샘플을 못 읽음", false); return; }   // 파일 없음
                Vision::CharacterTracker tracker;                                     // 현재 캐릭터 판단
                std::chrono::steady_clock::time_point now{ std::chrono::hours{ 1 } }; // 가짜 시계
                const auto play = [&](const Vision::FrameImage& frame, int ticks)     // 같은 화면을 한동안 보여 줌 → 알린 것들 ("로딩" 또는 이름)
                    {
                        std::vector<std::string> events;                              // 알린 것들
                        for (int tick = 0; tick < ticks; ++tick, now += TICK)         // 주기마다
                        {
                            if (!tracker.IsDue(now)) continue;                        // 차례가 아님
                            for (const Vision::ScanResult& result : tracker.Step(detector, frame, recognizer, now, INTERVAL))   // 결과마다
                            {
                                if (result.m_screenName == Vision::CharacterDetector::SCREEN_NAME) events.push_back(result.m_characterName);   // 캐릭터 확정
                                if (result.m_screenName == Vision::CharacterDetector::LOADING_SCREEN_NAME) events.emplace_back("로딩");   // 현재 캐릭터 비움
                            }
                        }
                        return events;                                                // 차례대로
                    };
                using Events = std::vector<std::string>;                              // 알린 것들
                outcomes.emplace_back("시작 → 이름표로 확정하고 그대로 유지", play(*plate, STEADY_TICKS) == Events{ plateName });   // 평소 상태
                outcomes.emplace_back("평소 → 정보 창을 열면 6초 안에 바뀜", play(*info, INFO_TICKS) == Events{ infoName });   // 사전 확인 통과
                outcomes.emplace_back("로딩 → 한 번만 알리고 확정 기록을 지움", play(*loading, LOADING_TICKS) == Events{ "로딩" });   // 로딩
                outcomes.emplace_back("선택 화면 → 한 번만 알리고 슬롯 이름은 무시", play(*lobby, STEADY_TICKS) == Events{ "로딩" });   // 선택 화면
                outcomes.emplace_back("접속 로딩 → 한 번만 알림", play(*loading, LOADING_TICKS) == Events{ "로딩" });   // 접속
                outcomes.emplace_back("접속 뒤 → 이름표로 다시 확정", play(*plate, STEADY_TICKS) == Events{ plateName });   // 새 캐릭터
                outcomes.emplace_back("평소 → 로딩을 놓치고 바로 선택 화면이어도 10초 안에 알아봄", play(*lobby, LOBBY_TICKS) == Events{ "로딩" });   // 아래쪽 띠 확인
                outcomes.emplace_back("선택 화면에 오래 있어도 이름을 정하지 않음", play(*lobby, STEADY_TICKS).empty());   // 예전 오인식 회귀
                outcomes.emplace_back("로딩을 놓치고 접속해도 이름표로 확정", play(*plate, STEADY_TICKS) == Events{ plateName });   // 전체 확인으로 풀림
            } };
        worker.join();                                                                // 끝날 때까지 기다림
        for (const auto& [text, isPassed] : outcomes) reporter.Check(isPassed, "캐릭터 상태 전환", text);   // 기록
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
                const std::vector<std::wstring> roster = ReadSampleLines(*folder / L"character_names.txt");   // 원정대 (첫 줄 = 화면 속 캐릭터)
                if (const auto* frame = roster.empty() ? nullptr : frameOf(L"character_nameplate.webp"))
                    for (int run = 0; run < RUNS; ++run)
                    {
                        const auto memory = std::make_shared<Vision::NameplateMemory>(Vision::MemoryStorage::STORAGE_NONE);   // 빈 기억
                        const Vision::CharacterDetector detector{ roster, {}, memory };   // 인식기
                        measure("캐릭터 글자 확인", [&] { return detector.Detect(*frame, recognizer, false, true).m_name == roster.front(); });
                        measure("캐릭터 모양", [&] { return detector.Detect(*frame, recognizer, false, false).m_name == roster.front(); });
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
