module LostArkMultiTool.Services.JSONMarketAlarmRepository;

import std;                                            // std::array · std::ranges
import LostArkMultiTool.Core.APPConstants;             // 목표가 최대값
import LostArkMultiTool.Core.MarketAlarmRepository;    // 저장소 인터페이스
import LostArkMultiTool.Models.MarketAlarm;            // 거래소 품목 알림
import LostArkMultiTool.Services.JSONFileStore;        // 안전한 파일 읽기 · 쓰기
import LostArkMultiTool.Services.JSONHelper;           // 구조 확인 · 숫자 읽기 도우미 (저장소 공용)
import LostArkMultiTool.Services.JSONValue;            // JSON 값

namespace LostArkMultiTool::Services
{
    namespace
    {
        // ===== 저장 파일 키 이름 (목표가 · 상태는 보석 저장 파일과 같은 이름) =====
        constexpr std::string_view KEY_ALARMS{ "Alarms" };              // 알림 배열
        constexpr std::string_view KEY_TAB{ "Tab" };                    // 탭 이름
        constexpr std::string_view KEY_ITEM_NAME{ "ItemName" };         // 거래소 이름
        constexpr std::string_view KEY_GRADE_NAME{ "GradeName" };       // 등급
        constexpr std::string_view KEY_TARGET_PRICE{ "TargetPrice" };   // 목표가
        constexpr std::string_view KEY_IS_TRIGGERED{ "IsTriggered" };   // 목표가 이하인지

        constexpr std::string_view STRUCTURE_ERROR_MESSAGE{ "목표가 알림 저장 파일 구조가 올바르지 않습니다." };
        constexpr JSONStrictReader READER{ STRUCTURE_ERROR_MESSAGE };   // 구조가 어긋나면 위 문구로 예외

        // 탭 ↔ 저장 파일의 글자 (열거형 순서가 바뀌어도 파일이 어긋나지 않게 글자로 저장)
        struct TabName
        {
            Models::MarketAlarmTab m_tab;   // 탭
            std::string_view m_name;        // 파일에 적는 글자
        };
        constexpr std::size_t TAB_COUNT{ 3 };   // 탭 수
        constexpr std::array<TabName, TAB_COUNT> TAB_NAMES{ {   // 탭마다 한 줄
            { Models::MarketAlarmTab::TAB_ENGRAVING, "Engraving" },       // 유각
            { Models::MarketAlarmTab::TAB_ARK_GEM, "ArkGem" },            // 젬
            { Models::MarketAlarmTab::TAB_REFINE_BOOK, "RefineBook" } } };   // 강화책

        // 문자열 멤버 (없거나 null이면 빈 글자, 문자열이 아니면 구조 오류)
        std::string ReadString(const JSONValue& object, std::string_view key)
        {
            const JSONValue& value{ object.FindMember(key) };   // 그 키의 값
            if (IsNullOrMissing(value)) return {};              // 없음
            READER.RequireType(value, JSONType::STRING_VALUE);  // 문자열이어야 함
            return value.GetString();                           // 글자
        }

        // 참 · 거짓 멤버 (없거나 null이면 false, 불리언이 아니면 구조 오류)
        bool ReadBool(const JSONValue& object, std::string_view key)
        {
            const JSONValue& value{ object.FindMember(key) };   // 그 키의 값
            if (IsNullOrMissing(value)) return false;           // 없음
            READER.RequireType(value, JSONType::BOOL_VALUE);    // 불리언이어야 함
            return value.GetBool();                             // 값
        }
    }

    JSONMarketAlarmRepository::JSONMarketAlarmRepository(std::string_view fileName)   // 파일 읽기
        : m_fileStore{ fileName }   // 사용자 데이터 폴더의 새 파일 (가져올 이전 파일 없음)
    {
        // 변환이 끝까지 성공한 파일만 반영 (중간에 실패하면 m_alarms는 그대로 → 백업 파일로 다시 시도)
        JSONLoadResult result{ m_fileStore.Load([this](const JSONValue& root) { m_alarms = ReadAlarms(root); }) };
        m_loadWarning = std::move(result.m_warning);   // 손상 복구 안내 보관
    }

    std::shared_ptr<Core::MarketAlarmRepository> JSONMarketAlarmRepository::GetShared()   // 세 탭 공용
    {
        static std::weak_ptr<Core::MarketAlarmRepository> shared;   // 살아 있는 저장소를 가리킴 (수명은 탭들이 나눠 가짐)
        if (std::shared_ptr<Core::MarketAlarmRepository> alive{ shared.lock() }) return alive;   // 이미 다른 탭이 만듦

        std::shared_ptr<Core::MarketAlarmRepository> created{ std::make_shared<JSONMarketAlarmRepository>(MARKET_ALARM_FILE_NAME) };   // 처음 쓰는 탭이 만듦
        shared = created;   // 다음 탭이 찾을 수 있게
        return created;     // 함께 쓸 저장소
    }

    std::vector<Models::MarketAlarm>& JSONMarketAlarmRepository::GetAlarms()   // 모든 탭의 알림
    {
        return m_alarms;   // 고칠 수 있는 목록
    }

    const std::vector<Models::MarketAlarm>& JSONMarketAlarmRepository::GetAlarms() const   // 읽기 전용
    {
        return m_alarms;   // 읽기만 하는 목록
    }

    std::optional<std::string> JSONMarketAlarmRepository::TakeLoadWarning()   // 안내 문구 꺼내기
    {
        return std::exchange(m_loadWarning, std::nullopt);   // 꺼낸 뒤에는 비움
    }

    void JSONMarketAlarmRepository::Save()   // 저장
    {
        m_fileStore.Save(BuildJSONText(m_alarms));   // 임시 파일 → 교체 방식 (기존 파일은 .bak으로 보관)
    }

    std::vector<Models::MarketAlarm> JSONMarketAlarmRepository::ReadAlarms(const JSONValue& root)   // JSON → 알림
    {
        READER.RequireType(root, JSONType::OBJECT_VALUE);   // 최상위는 객체여야 함
        std::vector<Models::MarketAlarm> alarms;            // 결과
        const JSONValue& alarmsValue{ root.FindMember(KEY_ALARMS) };   // 알림 배열
        if (IsNullOrMissing(alarmsValue)) return alarms;    // 알림이 없음
        READER.RequireType(alarmsValue, JSONType::ARRAY_VALUE);        // 배열이어야 함

        for (const JSONValue& alarmValue : alarmsValue.GetItems())     // 알림마다
        {
            if (IsNullOrMissing(alarmValue)) continue;                 // null은 건너뜀 (보석과 같음)
            READER.RequireType(alarmValue, JSONType::OBJECT_VALUE);    // 객체여야 함

            const std::string tabText{ ReadString(alarmValue, KEY_TAB) };   // 탭 글자
            Models::MarketAlarmItem item{ .m_name = ReadString(alarmValue, KEY_ITEM_NAME), .m_gradeName = ReadString(alarmValue, KEY_GRADE_NAME) };   // 품목 (탭은 아래에서)
            const double target{ std::min(READER.ReadNumber(alarmValue, KEY_TARGET_PRICE, 0.0), static_cast<double>(Core::APPConstants::MAX_TARGET_PRICE)) };   // 최대값으로 제한
            const bool isTriggered{ ReadBool(alarmValue, KEY_IS_TRIGGERED) };   // 마지막 상태

            const auto tabName{ std::ranges::find(TAB_NAMES, std::string_view{ tabText }, &TabName::m_name) };   // 아는 탭인지
            if (tabName == TAB_NAMES.end() || item.m_name.empty() || !(target >= 1.0)) continue;   // 쓸 수 없는 알림은 버림
            item.m_tab = tabName->m_tab;   // 탭
            if (std::ranges::find(alarms, item, &Models::MarketAlarm::GetItem) != alarms.end()) continue;   // 같은 품목은 첫 번째만

            alarms.emplace_back(std::move(item), std::llround(target)).SetTriggered(isTriggered);   // 추가 + 상태 되살리기
        }
        return alarms;   // 파일에 적힌 순서
    }

    std::string JSONMarketAlarmRepository::BuildJSONText(const std::vector<Models::MarketAlarm>& alarms)   // 알림 → JSON 글자
    {
        std::vector<JSONValue> items;   // 알림 객체들
        items.reserve(alarms.size());   // 미리 확보
        for (const Models::MarketAlarm& alarm : alarms)   // 알림마다
        {
            const Models::MarketAlarmItem& item{ alarm.GetItem() };   // 품목
            const auto tabName{ std::ranges::find(TAB_NAMES, item.m_tab, &TabName::m_tab) };   // 탭 글자
            if (tabName == TAB_NAMES.end()) continue;   // 있을 수 없지만 잘못된 값은 쓰지 않음
            items.push_back(JSONValue::CreateObject(   // 알림 하나
                { std::string{ KEY_TAB }, std::string{ KEY_ITEM_NAME }, std::string{ KEY_GRADE_NAME }, std::string{ KEY_TARGET_PRICE }, std::string{ KEY_IS_TRIGGERED } },   // 키 순서
                { JSONValue::CreateString(std::string{ tabName->m_name }), JSONValue::CreateString(item.m_name), JSONValue::CreateString(item.m_gradeName),   // 품목
                  MakeNumber(alarm.GetTargetPrice()), JSONValue::CreateBool(alarm.IsTriggered()) }));   // 목표가 · 상태
        }
        return WriteJSONText(JSONValue::CreateObject({ std::string{ KEY_ALARMS } }, { JSONValue::CreateArray(std::move(items)) }));   // 최상위 객체
    }
}
