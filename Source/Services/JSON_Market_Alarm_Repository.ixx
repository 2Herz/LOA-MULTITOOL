export module LostArkMultiTool.Services.JSONMarketAlarmRepository;

import std;                                            // std::shared_ptr · std::vector
import LostArkMultiTool.Core.MarketAlarmRepository;    // 저장소 인터페이스
import LostArkMultiTool.Models.MarketAlarm;            // 거래소 품목 알림
import LostArkMultiTool.Services.JSONFileStore;        // 안전한 파일 읽기 · 쓰기
import LostArkMultiTool.Services.JSONValue;            // 순수 변환 함수의 입력 형식

export namespace LostArkMultiTool::Services
{
    // 목표가 알림 저장 파일 이름 (사용자 데이터 폴더 기준, 유각 · 젬 · 강화책 공용 새 파일)
    inline constexpr std::string_view MARKET_ALARM_FILE_NAME{ "MarketAlarmData.json" };

    // 거래소 품목 목표가 알림 JSON 저장소
    // 파일을 안전하게 읽고 쓰는 일은 JSONFileStore(형식 번호 · 손상 시 백업 복구 · 임시 파일 교체)가 맡고 여기서는 모델 변환만 함
    class JSONMarketAlarmRepository final : public Core::MarketAlarmRepository
    {
    public:
        explicit JSONMarketAlarmRepository(std::string_view fileName);   // 파일을 읽어 채움 (없으면 빈 목록, 새로 만들지 않음)

        // 세 탭이 함께 쓰는 저장소 (먼저 부른 탭이 만들고, 마지막 탭이 놓으면 사라짐 · 화면 스레드에서만)
        // 탭마다 따로 만들면 서로의 알림을 덮어쓰므로 반드시 하나만 씀
        [[nodiscard]] static std::shared_ptr<Core::MarketAlarmRepository> GetShared();

        [[nodiscard]] std::vector<Models::MarketAlarm>& GetAlarms() override;               // 모든 탭의 알림
        [[nodiscard]] const std::vector<Models::MarketAlarm>& GetAlarms() const override;   // 읽기 전용
        [[nodiscard]] std::optional<std::string> TakeLoadWarning() override;                // 손상 복구 안내 (한 번만)
        void Save() override;                                                               // 임시 파일 → 교체 저장

        // ===== 순수 변환 (파일을 읽거나 쓰지 않음 → 단위 검사에서 직접 부를 수 있음) =====
        // 루트 JSON → 알림 (구조가 어긋나면 예외, 모르는 탭 · 빈 이름 · 0 이하 목표가 · 중복은 버림)
        [[nodiscard]] static std::vector<Models::MarketAlarm> ReadAlarms(const JSONValue& root);
        // 알림 → 저장 파일 글자 (형식 번호는 JSONFileStore가 넣음)
        [[nodiscard]] static std::string BuildJSONText(const std::vector<Models::MarketAlarm>& alarms);

    private:
        JSONFileStore m_fileStore;                    // 저장 파일 도우미
        std::vector<Models::MarketAlarm> m_alarms;    // 메모리의 알림
        std::optional<std::string> m_loadWarning;     // 아직 보여 주지 않은 손상 복구 안내
    };
}
