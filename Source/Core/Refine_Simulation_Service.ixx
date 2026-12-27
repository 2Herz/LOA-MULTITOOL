export module LostArkMultiTool.Core.RefineSimulationService;

import std;
import LostArkMultiTool.Core.MarketAPI;
import LostArkMultiTool.Models.RefineData;
import LostArkMultiTool.Models.RefinePlan;

export namespace LostArkMultiTool::Core
{
    // 재료 시세 조회 결과 하나 (조회에 성공한 재료만)
    struct RefinePriceQuote
    {
        Models::RefineData::RefineMaterial m_material{};   // 재료
        double m_price{};                                  // 1개당 골드
    };

    // 재련 시뮬레이터의 모델 (2부 슬롯 재련: 슬롯별 현재 · 목표 · 선택 재료, 고친 1회 비용, 재료 가격 · 귀속 · 보유, 저장 파일 포함)
    // 스레드 규칙: FetchPrices만 백그라운드 스레드에서 호출 가능, 나머지는 화면 스레드에서만 호출
    class RefineSimulationService
    {
    public:
        virtual ~RefineSimulationService();

        // ===== 계산 입력 (슬롯) =====
        [[nodiscard]] virtual const Models::RefineRequest& GetRequest() const noexcept = 0;
        virtual void SetStartStage(Models::RefineSlot slot, int stage) = 0;     // 현재 단계 (0 ~ 25로 맞춤, 목표가 더 낮아지면 목표도 같이 올림)
        virtual void SetTargetStage(Models::RefineSlot slot, int stage) = 0;    // 목표 단계 (0 ~ 25로 맞춤)
        virtual void SetSelected(Models::RefineSlot slot, bool isSelected) = 0; // 계산에 넣을지
        virtual void SetUseSupport(Models::RefineSlot slot, bool useSupport) = 0;   // 선택 재료(불씨 · 바늘 전량) 사용

        // ===== 단계별 1회 시도 비용 (표의 기본값 + 사용자가 고친 값) =====
        [[nodiscard]] virtual const Models::RefineCostTable& GetCostTable() const noexcept = 0;   // 고친 값만 들어 있음 (빈 칸 = 기본값)
        virtual void SetAttemptCost(Models::RefineData::EquipmentKind kind, int fromStage, Models::RefineCostField field, std::optional<double> amount) = 0;   // nullopt · 기본값과 같은 값이면 기본값으로 되돌림, 음수는 0

        // ===== 캐릭터 조회 =====
        [[nodiscard]] virtual const std::wstring& GetCharacterName() const noexcept = 0;   // 마지막으로 조회한 캐릭터 이름 (없으면 빈 글자)
        virtual void SetCharacterName(std::wstring name) = 0;                              // 조회한 캐릭터 이름 기억 (저장은 Save)

        // ===== 재료 가격 · 귀속 =====
        [[nodiscard]] virtual const Models::RefinePrices& GetPrices() const noexcept = 0;
        virtual void SetPrice(Models::RefineData::RefineMaterial material, double price) = 0;   // 직접 입력 (다음 시세 갱신 때 덮어씀)
        virtual void SetBound(Models::RefineData::RefineMaterial material, bool isBound) = 0;
        [[nodiscard]] virtual bool HasPrices() const noexcept = 0;                             // 한 번이라도 시세를 받았는지 (저장 파일 포함)
        [[nodiscard]] virtual const std::optional<std::int64_t>& GetLastUpdated() const noexcept = 0;   // 마지막 시세 갱신 시각 (UTC 초)

        // ===== 보유 재료 =====
        [[nodiscard]] virtual const Models::MaterialAmounts& GetHoldings() const noexcept = 0;              // 재료별 보유 수량 (RefineMaterial 순서)
        virtual void SetHolding(Models::RefineData::RefineMaterial material, double amount) = 0;            // 보유 수량 직접 입력 · 불러오기 (음수는 0)

        // 거래소에서 2부 재련 재료 5종 시세 조회 (데이터를 건드리지 않아 백그라운드 스레드에서 호출해도 안전, 매물이 없는 재료는 빠짐)
        [[nodiscard]] virtual std::vector<RefinePriceQuote> FetchPrices(MarketAPI& api) const = 0;
        virtual void ApplyPrices(const std::vector<RefinePriceQuote>& quotes) = 0;

        // ===== 저장 =====
        [[nodiscard]] virtual const std::optional<std::string>& GetLoadWarning() const noexcept = 0;   // 손상 복구 안내 (없으면 nullopt)
        virtual void Save() = 0;   // 실패하면 예외 (화면에서 안내)
    };
}
