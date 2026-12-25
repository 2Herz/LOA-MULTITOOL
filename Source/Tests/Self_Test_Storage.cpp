module;

#define NOMINMAX
#include <Windows.h>									// GetModuleFileNameW, GetFileVersionInfoW, VerQueryValueW

#pragma comment(lib, "version.lib")					// 버전 정보 API
#pragma comment(lib, "gdi32.lib")					// 숫자 읽기 검사용 글자 그리기 (GDI)

module LostArkMultiTool.Core.SelfTest.Checks;  // 자체 검사 · 저장 · JSON · API 키 · 실행 파일 정보

import std;  // 표준 라이브러리
import LostArkMultiTool.Core.SelfTest.Support;  // 검사 공통 도구
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Core.APPExceptions;  // API 키 오류 문구 검사
import LostArkMultiTool.Models.CharacterArmory;
import LostArkMultiTool.Services.JSONValue;
import LostArkMultiTool.Views.APIKeyDialog;  // API 키 정리 · 형식 검사
import LostArkMultiTool.Models.Character;  // 2부 재료 키 · 옛 재료 키 보존 검사
import LostArkMultiTool.Models.UserData;  // 메모리 저장소 검사용
import LostArkMultiTool.Services.JSONDataRepository;  // 귀속재료 저장 변환 검사
import LostArkMultiTool.Services.JSONGemDataRepository;  // 보석 저장 변환 검사
import LostArkMultiTool.Services.CombatSimulatorStore;  // 전투력 시뮬레이터 저장 변환 검사
import LostArkMultiTool.Services.InfusionCalculator;  // 마력 주입 계산 검사
import LostArkMultiTool.Models.GemData;  // 보석 기록 보존 검사

namespace LostArkMultiTool::Core::SelfTest  // 자체 검사 네임스페이스
{
    namespace  // 이 파일에서만 쓰는 상수 · 도우미
    {
        constexpr std::size_t EXE_PATH_BUFFER_SIZE{ 32767 };                 // 윈도우가 지원하는 가장 긴 경로 길이

        constexpr std::wstring_view PRODUCT_VERSION_KEY{ L"\\StringFileInfo\\041204b0\\ProductVersion" };   // App_Version.rc 한국어 · 유니코드 블록의 제품 버전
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

    namespace  // 이 파일에서만 쓰는 상수 · 도우미
    {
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
}
