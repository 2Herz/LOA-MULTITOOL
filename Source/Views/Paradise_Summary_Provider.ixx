export module LostArkMultiTool.Views.ParadiseSummaryProvider;  // 낙원력 요약 제공 인터페이스 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기

// 인게임 오버레이 낙원력 패널이 읽는 이번 주 현황 형식 + 그것을 빌려주는 좁은 인터페이스 (낙원력 트래커가 구현)
// 오버레이는 트래커 구체 클래스를 모르고 이 함수만 앎 (요약 형식은 예전 TrackerManager 모듈에서 이곳으로 옮김, 이름은 그대로)
export namespace LostArkMultiTool::Views  // 화면 네임스페이스 내보내기 시작
{
    // 인게임 오버레이 낙원력 패널 한 줄
    struct TrackerOverlayRow
    {
        std::wstring m_name;              // 캐릭터 이름
        std::optional<double> m_score;    // 이번 주 낙원력 (미기록이면 nullopt)
    };

    // 인게임 오버레이 낙원력 패널 내용
    struct TrackerOverlaySummary
    {
        std::wstring m_weekLabel;                 // "N주차" (이번 주차가 없으면 빈 글자)
        std::vector<TrackerOverlayRow> m_rows;    // 지금 원정대 캐릭터 (기록 높은 순, 미기록은 뒤)
        std::size_t m_recordedCount{};            // 기록한 캐릭터 수
    };

    // 낙원력 요약 제공자
    class ParadiseSummaryProvider
    {
    public:
        virtual ~ParadiseSummaryProvider();  // 가상 소멸자 (정의는 .cpp)

        [[nodiscard]] virtual TrackerOverlaySummary GetOverlaySummary() = 0;   // 이번 주 현황 (화면 스레드에서)
    };
}
