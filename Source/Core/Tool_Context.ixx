export module LostArkMultiTool.Core.ToolContext;

import std;
import LostArkMultiTool.Core.CharacterArmoryStore;   // 캐릭터 조회 결과 공용 저장소
import LostArkMultiTool.Core.GemPriceCache;          // 보석 최저가 공용 보관함
import LostArkMultiTool.Core.MarketAPI;
import LostArkMultiTool.Core.Notifier;
import LostArkMultiTool.Core.Platform;

// 최상위 매니저가 Initialize에서 받는 공용 서비스 묶음 (의존성 주입)
// 매니저는 구현 클래스(WinHTTP · DPAPI · DX11)를 모르고 인터페이스만 사용
// 소유자는 Application → 매니저의 Shutdown이 끝날 때까지 유효
// 타입 정의만 있어서 .cpp가 필요 없음
export namespace LostArkMultiTool::Core
{
    struct ToolContext
    {
        Platform& m_platform;
        Notifier& m_notifier;
        MarketAPI& m_marketAPI;                    // 세 툴이 공유하는 API (키 하나)
        std::function<void()> m_openAPIKeyDialog;  // API 키 입력 창 열기 (401 오류 → "다시 입력할까요?"에서 사용)

        // 탭끼리 함께 쓰는 조회 결과 (여기서 만들어 두므로 묶음을 만드는 쪽은 위 네 칸만 채우면 됨, 화면 스레드에서만 사용)
        std::shared_ptr<CharacterArmoryStore> m_armoryStore{ std::make_shared<CharacterArmoryStore>() };   // 캐릭터 무기고 (전투력 · 재련 · 마력 주입)
        std::shared_ptr<GemPriceCache> m_gemPrices{ std::make_shared<GemPriceCache>() };                   // 보석 최저가 (보석 최저가 · 전투력 순위)
    };
}