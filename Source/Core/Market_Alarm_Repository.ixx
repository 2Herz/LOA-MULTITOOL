export module LostArkMultiTool.Core.MarketAlarmRepository;

import std;                                     // std::vector · std::optional
import LostArkMultiTool.Models.MarketAlarm;     // 거래소 품목 알림

export namespace LostArkMultiTool::Core
{
    // 유각 · 젬 · 강화책 탭의 목표가 알림 저장소 인터페이스 (실제 구현은 JSON 저장소, 세 탭이 하나를 함께 씀)
    // 화면 스레드에서만 사용
    class MarketAlarmRepository
    {
    public:
        virtual ~MarketAlarmRepository();   // 구현을 인터페이스 포인터로 지워도 안전하게

        [[nodiscard]] virtual std::vector<Models::MarketAlarm>& GetAlarms() = 0;               // 모든 탭의 알림 (추가한 순서)
        [[nodiscard]] virtual const std::vector<Models::MarketAlarm>& GetAlarms() const = 0;   // 읽기 전용

        // 손상 복구 안내 문구를 한 번만 꺼냄 (세 탭 중 먼저 여는 탭만 안내 → 같은 창이 세 번 뜨지 않음)
        [[nodiscard]] virtual std::optional<std::string> TakeLoadWarning() = 0;

        virtual void Save() = 0;   // 파일에 저장 (실패하면 예외)
    };
}
