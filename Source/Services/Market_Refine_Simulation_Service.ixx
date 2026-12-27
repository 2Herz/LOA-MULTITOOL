export module LostArkMultiTool.Services.MarketRefineSimulationService;

import std;
import LostArkMultiTool.Core.MarketAPI;
import LostArkMultiTool.Core.RefineSimulationService;
import LostArkMultiTool.Models.RefineData;
import LostArkMultiTool.Models.RefinePlan;
import LostArkMultiTool.Services.JSONFileStore;
import LostArkMultiTool.Services.JSONValue;

export namespace LostArkMultiTool::Services
{
    // 재련 시뮬레이터 모델 구현 (거래소 시세 + RefineSimulatorData.json 저장, 사용자 데이터 폴더)
    // 형식 (2부): { ...1부 키(TargetMode · Starts · Targets · Prices · Bound · Holdings · LastUpdated 등)는 읽지 않고 그대로 남김...,
    //              "CharacterName": "캐릭터 이름",
    //              "SlotRefine": { "Slots": [ { "Slot": "무기", "Selected": true, "Start": 0, "Target": 25, "Support": false }, ... ],
    //                              "StageCosts": [ { "Kind": "무기", "From": 20, "Gold": 9000 }, ... ],   (고친 칸만, 없는 항목 = 표의 기본값)
    //                              "Prices": { "생명의 파괴석": 71.0, ... }, "Bound": [ "골드", ... ],
    //                              "Holdings": { "골드": 50000, "생명의 파괴석": 1200, ... }, "LastUpdated": 1790000000 } }
    //   SlotRefine 안의 모르는 키(예전 구간별 비용 "Costs" 등)는 계산에 쓰지 않고 그대로 남김
    //   (CharacterName · SlotRefine 안의 각 키는 없어도 됨 = 기본값)
    class MarketRefineSimulationService final : public Core::RefineSimulationService
    {
    public:
        MarketRefineSimulationService();   // 사용자 데이터 폴더의 저장 파일
        explicit MarketRefineSimulationService(std::string_view fileName);   // 저장 파일 지정 (전체 경로면 그 파일, 자체 검사의 임시 폴더용)

        [[nodiscard]] const Models::RefineRequest& GetRequest() const noexcept override;
        void SetStartStage(Models::RefineSlot slot, int stage) override;
        void SetTargetStage(Models::RefineSlot slot, int stage) override;
        void SetSelected(Models::RefineSlot slot, bool isSelected) override;
        void SetUseSupport(Models::RefineSlot slot, bool useSupport) override;

        [[nodiscard]] const Models::RefineCostTable& GetCostTable() const noexcept override;
        void SetAttemptCost(Models::RefineData::EquipmentKind kind, int fromStage, Models::RefineCostField field, std::optional<double> amount) override;   // 1회 비용 한 칸 (nullopt = 기본값)

        [[nodiscard]] const std::wstring& GetCharacterName() const noexcept override;   // 마지막으로 조회한 캐릭터 이름
        void SetCharacterName(std::wstring name) override;                              // 조회한 캐릭터 이름 기억

        [[nodiscard]] const Models::RefinePrices& GetPrices() const noexcept override;
        void SetPrice(Models::RefineData::RefineMaterial material, double price) override;
        void SetBound(Models::RefineData::RefineMaterial material, bool isBound) override;
        [[nodiscard]] bool HasPrices() const noexcept override;
        [[nodiscard]] const std::optional<std::int64_t>& GetLastUpdated() const noexcept override;

        [[nodiscard]] const Models::MaterialAmounts& GetHoldings() const noexcept override;               // 재료별 보유 수량
        void SetHolding(Models::RefineData::RefineMaterial material, double amount) override;            // 보유 수량 설정 (저장은 Save)

        [[nodiscard]] std::vector<Core::RefinePriceQuote> FetchPrices(Core::MarketAPI& api) const override;
        void ApplyPrices(const std::vector<Core::RefinePriceQuote>& quotes) override;

        [[nodiscard]] const std::optional<std::string>& GetLoadWarning() const noexcept override;
        void Save() override;

    private:
        void Load();   // 저장 파일 → 모델 (없거나 손상이면 기본값, 1부 키는 보존 목록으로)

        JSONFileStore m_fileStore;                 // 저장 파일 (백업 · 임시 파일 포함)
        Models::RefineRequest m_request;           // 슬롯별 현재 · 목표 · 선택 재료
        Models::RefineCostTable m_costTable{};     // 사용자가 고친 단계별 1회 비용 (비어 있으면 기본값)
        Models::RefinePrices m_prices;             // 재료 가격 · 귀속
        bool m_hasPrices{};                        // 시세를 한 번이라도 받았는지
        std::optional<std::int64_t> m_lastUpdated; // 마지막 시세 갱신 시각
        std::optional<std::string> m_loadWarning;  // 손상 복구 안내
        std::wstring m_characterName;              // 마지막으로 조회한 캐릭터 이름 (저장 파일에 없으면 빈 글자)
        Models::MaterialAmounts m_holdings{};      // 재료별 보유 수량 (저장 파일에 없으면 모두 0)
        std::vector<std::string> m_preservedKeys;  // 읽기만 하고 그대로 다시 쓰는 최상위 키 (1부 재련 시뮬레이터 키 등)
        std::vector<JSONValue> m_preservedValues;  // 위 키의 값 (같은 순서)
        std::vector<std::string> m_preservedSlotKeys;    // SlotRefine 안에서 그대로 다시 쓰는 키 (예전 구간별 비용 등)
        std::vector<JSONValue> m_preservedSlotValues;    // 위 키의 값 (같은 순서)
    };
}
