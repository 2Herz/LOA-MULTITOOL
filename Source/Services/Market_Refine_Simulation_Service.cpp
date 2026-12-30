module LostArkMultiTool.Services.MarketRefineSimulationService;

import std;
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Core.APPExceptions;
import LostArkMultiTool.Core.LocalTime;
import LostArkMultiTool.Core.MarketAPI;
import LostArkMultiTool.Core.RefineSimulationService;
import LostArkMultiTool.Core.TextEncoding;
import LostArkMultiTool.Models.RefineData;
import LostArkMultiTool.Models.RefinePlan;
import LostArkMultiTool.Services.JSONFileStore;
import LostArkMultiTool.Services.JSONValue;

namespace LostArkMultiTool::Services
{
    namespace
    {
        namespace RefineData = Models::RefineData;   // 재련 표 별칭
        using RefineData::EquipmentKind;
        using RefineData::RefineMaterial;

        // ===== JSON 키 (최상위) =====
        constexpr std::string_view KEY_CHARACTER_NAME{ "CharacterName" };   // 마지막으로 조회한 캐릭터 이름 (1부 · 2부 공통)
        constexpr std::string_view KEY_SLOT_REFINE{ "SlotRefine" };         // 2부 슬롯 재련 데이터 묶음 (1부 키와 겹치지 않게 따로 둠)

        // ===== JSON 키 (SlotRefine 안) =====
        constexpr std::string_view KEY_SLOTS{ "Slots" };               // 슬롯별 입력 목록
        constexpr std::string_view KEY_SLOT{ "Slot" };                 // 슬롯 이름
        constexpr std::string_view KEY_SELECTED{ "Selected" };         // 계산 포함 여부
        constexpr std::string_view KEY_START{ "Start" };               // 현재 단계
        constexpr std::string_view KEY_TARGET{ "Target" };             // 목표 단계
        constexpr std::string_view KEY_SUPPORT{ "Support" };           // 선택 재료 사용
        constexpr std::string_view KEY_STAGE_COSTS{ "StageCosts" };    // 고친 단계별 1회 비용 목록 (예전 구간별 "Costs"와 뜻이 달라 키를 따로 둠)
        constexpr std::string_view KEY_KIND{ "Kind" };                 // 무기 · 완갑 · 방어구
        constexpr std::string_view KEY_FROM{ "From" };                 // 시작 단계 (20 = 20 → 21)
        constexpr std::string_view KEY_STONE{ "Stone" };               // 파괴석 · 수호석 수량
        constexpr std::string_view KEY_FUSION{ "Fusion" };             // 루멘테르 융화 재료 수량
        constexpr std::string_view KEY_GOLD{ "Gold" };                 // 골드
        constexpr std::string_view KEY_PRICES{ "Prices" };             // 재료 가격
        constexpr std::string_view KEY_BOUND{ "Bound" };               // 귀속 재료 이름 목록
        constexpr std::string_view KEY_HOLDINGS{ "Holdings" };         // 보유 수량
        constexpr std::string_view KEY_LAST_UPDATED{ "LastUpdated" };  // 마지막 시세 갱신 시각

        // 슬롯 이름 (RefineSlot 순서, 저장 파일 값)
        constexpr std::array<std::string_view, Models::REFINE_SLOT_COUNT> SLOT_NAMES{ "무기", "완갑", "투구", "견갑", "상의", "장갑", "하의", "허리띠" };
        // 종류 이름 (EquipmentKind 순서, 저장 파일 값)
        constexpr std::array<std::string_view, RefineData::KIND_COUNT> KIND_NAMES{ "방어구", "무기", "완갑" };   // 무기 · 완갑 · 방어구 저장 이름
        // 비용 항목 키 (RefineCostField 순서)
        constexpr std::array<std::string_view, Models::REFINE_COST_FIELD_COUNT> COST_FIELD_KEYS{ KEY_STONE, KEY_FUSION, KEY_GOLD };
        // SlotRefine 안에서 이 모델이 읽고 쓰는 키 (나머지는 보존)
        constexpr std::array KNOWN_SLOT_KEYS{ KEY_SLOTS, KEY_STAGE_COSTS, KEY_PRICES, KEY_BOUND, KEY_HOLDINGS, KEY_LAST_UPDATED };   // 보존 목록에서 뺄 키

        // ===== 범위 =====
        constexpr double GOLD_PRICE{ 1.0 };                       // 골드 1 = 1골드
        constexpr bool SKIP_GOLD{ false };                        // 가격 목록: 골드 뺌 (항상 1)
        constexpr bool INCLUDE_GOLD{ true };                      // 보유 목록: 골드 포함 (귀속 골드 보유량)
        constexpr double MAX_MATERIAL_PRICE{ 99'999'999.0 };      // 가격 최대값
        constexpr double MAX_HOLDING_AMOUNT{ 9'999'999'999.0 };   // 보유 수량 최대값 (골드 보유까지 담을 수 있게)
        constexpr double MAX_ATTEMPT_AMOUNT{ 99'999'999.0 };      // 1회 비용 항목 최대값

        // 저장 이름 → 재료 (없으면 nullopt)
        [[nodiscard]] std::optional<RefineMaterial> FindMaterial(std::string_view name)
        {
            for (std::size_t index{}; index < RefineData::MATERIAL_COUNT; ++index)   // 재료를 차례로
            {
                const RefineMaterial material{ static_cast<RefineMaterial>(index) };   // 재료
                if (RefineData::GetMaterialInfo(material).m_name == name) return material;   // 이름이 같으면
            }
            return std::nullopt;   // 모르는 이름 (1부 재료 등)
        }

        // 슬롯 → 배열 번호 (경계 검사)
        [[nodiscard]] std::size_t ToSlotIndex(Models::RefineSlot slot)
        {
            const std::size_t index{ static_cast<std::size_t>(slot) };   // 번호
            if (index >= Models::REFINE_SLOT_COUNT) throw std::out_of_range{ "재련 시뮬레이터 슬롯 번호가 범위를 벗어났습니다." };
            return index;
        }

        // 단계 범위 맞춤 (0 ~ 25)
        [[nodiscard]] int ClampStage(double value) noexcept
        {
            return std::clamp(static_cast<int>(value), RefineData::MIN_STAGE, RefineData::MAX_STAGE);   // 범위 안으로
        }

        // { 이름: 수량 } 객체 → 재료별 수량 (모르는 이름은 건너뜀, 읽은 게 있으면 true, isGoldIncluded = 골드도 읽을지)
        bool ReadMaterialObject(const JSONValue& object, double maxValue, bool isGoldIncluded, Models::MaterialAmounts& amounts)   // amounts에 읽은 값만 덮어씀
        {
            bool hasValue{};   // 하나라도 읽었는지
            const std::vector<std::string>& names{ object.GetKeys() };      // 이름 목록
            const std::vector<JSONValue>& values{ object.GetValues() };     // 값 목록
            for (std::size_t index{}; index < std::min(names.size(), values.size()); ++index)   // 짧은 쪽까지 (경계 검사)
            {
                const std::optional<RefineMaterial> material{ FindMaterial(names[index]) };   // 이름 → 재료
                if (!material.has_value()) continue;   // 모르는 재료
                if (*material == RefineMaterial::MATERIAL_GOLD && !isGoldIncluded) continue;   // 골드 가격은 항상 1이라 읽지 않음
                amounts[RefineData::ToIndex(*material)] = std::clamp(values[index].GetNumber(), 0.0, maxValue);   // 범위 안으로
                hasValue = true;
            }
            return hasValue;
        }

        // 재료별 수량 → { 이름: 수량 } 객체 (0 이하는 뺌, isGoldIncluded = 골드도 넣을지)
        [[nodiscard]] JSONValue BuildMaterialObject(const Models::MaterialAmounts& amounts, bool isGoldIncluded)   // 저장용 객체로 바꿈
        {
            std::vector<std::string> keys;     // 이름
            std::vector<JSONValue> values;     // 수량
            for (std::size_t index{}; index < RefineData::MATERIAL_COUNT; ++index)   // 재료 순서대로
            {
                if (amounts[index] <= 0.0) continue;   // 0은 저장하지 않음
                if (index == RefineData::ToIndex(RefineMaterial::MATERIAL_GOLD) && !isGoldIncluded) continue;   // 골드 가격은 항상 1이라 저장하지 않음
                keys.emplace_back(RefineData::GetMaterialInfo(static_cast<RefineMaterial>(index)).m_name);   // 이름 키
                values.push_back(JSONValue::CreateNumber(amounts[index]));                                   // 수량 값
            }
            return JSONValue::CreateObject(std::move(keys), std::move(values));
        }

        // 저장 파일에서 읽은 값 묶음 (끝까지 읽은 뒤에만 모델에 반영)
        struct LoadedSimulation
        {
            Models::RefineRequest m_request;                 // 읽은 슬롯 입력
            Models::RefineCostTable m_costTable{};           // 읽은 고친 1회 비용
            Models::RefinePrices m_prices;                   // 읽은 가격 · 귀속
            bool m_hasPrices{};                              // 가격을 읽었는지
            std::optional<std::int64_t> m_lastUpdated;       // 읽은 갱신 시각
            std::wstring m_characterName;                    // 읽은 캐릭터 이름
            Models::MaterialAmounts m_holdings{};            // 읽은 보유 수량
            std::vector<std::string> m_preservedKeys;        // 보존할 최상위 키
            std::vector<JSONValue> m_preservedValues;        // 보존할 값
            std::vector<std::string> m_preservedSlotKeys;    // 보존할 SlotRefine 안의 키
            std::vector<JSONValue> m_preservedSlotValues;    // 보존할 SlotRefine 안의 값
        };

        // 읽지 않는 키 모으기 (다시 저장할 때 그대로 씀)
        void ReadPreserved(const JSONValue& root, const JSONValue& slotRefine, LoadedSimulation& loaded)
        {
            // 최상위: CharacterName · SlotRefine 말고는 읽지 않고 보존 (1부 TargetMode · Starts · Prices · Holdings 등)
            const std::vector<std::string>& rootKeys{ root.GetKeys() };      // 최상위 키
            const std::vector<JSONValue>& rootValues{ root.GetValues() };    // 최상위 값
            for (std::size_t index{}; index < std::min(rootKeys.size(), rootValues.size()); ++index)   // 경계 검사
            {
                if (rootKeys[index] == KEY_CHARACTER_NAME || rootKeys[index] == KEY_SLOT_REFINE) continue;   // 2부에서 다시 쓰는 키
                loaded.m_preservedKeys.push_back(rootKeys[index]);       // 키 그대로
                loaded.m_preservedValues.push_back(rootValues[index]);   // 값 그대로
            }

            const std::vector<std::string>& slotKeys{ slotRefine.GetKeys() };      // 2부 묶음의 키
            const std::vector<JSONValue>& slotValues{ slotRefine.GetValues() };    // 2부 묶음의 값
            for (std::size_t index{}; index < std::min(slotKeys.size(), slotValues.size()); ++index)   // 경계 검사
            {
                if (std::ranges::contains(KNOWN_SLOT_KEYS, std::string_view{ slotKeys[index] })) continue;   // 아래에서 읽고 다시 쓰는 키
                loaded.m_preservedSlotKeys.push_back(slotKeys[index]);       // 키 그대로 (예전 구간별 비용 등)
                loaded.m_preservedSlotValues.push_back(slotValues[index]);   // 값 그대로
            }
        }

        // 슬롯별 현재 · 목표 · 선택 재료 (request = 기본값에서 시작)
        void ReadSlots(const JSONValue& slotRefine, Models::RefineRequest& request)
        {
            for (const JSONValue& entry : slotRefine.FindMember(KEY_SLOTS).GetItems())   // 슬롯 목록
            {
                const auto found{ std::ranges::find(SLOT_NAMES, entry.FindMember(KEY_SLOT).GetString()) };   // 슬롯 이름 찾기
                if (found == SLOT_NAMES.end()) continue;   // 모르는 슬롯은 건너뜀
                Models::RefineSlotSetting setting;   // 읽은 입력
                const JSONValue& selected{ entry.FindMember(KEY_SELECTED) };   // 선택 칸 (없으면 기본 = 선택)
                setting.m_isSelected = selected.GetType() == JSONType::BOOL_VALUE ? selected.GetBool() : true;
                setting.m_start = ClampStage(entry.FindMember(KEY_START).GetNumber());   // 현재 단계
                setting.m_target = std::max(setting.m_start, ClampStage(entry.FindMember(KEY_TARGET).GetNumber()));   // 목표 단계 (현재보다 낮으면 현재로)
                setting.m_useSupport = entry.FindMember(KEY_SUPPORT).GetBool();   // 선택 재료
                request.m_slots[static_cast<std::size_t>(std::distance(SLOT_NAMES.begin(), found))] = setting;
            }
        }

        // 고친 단계별 1회 비용
        void ReadStageCosts(const JSONValue& slotRefine, Models::RefineCostTable& costTable)
        {
            for (const JSONValue& entry : slotRefine.FindMember(KEY_STAGE_COSTS).GetItems())   // 고친 1회 비용 목록
            {
                const auto kindFound{ std::ranges::find(KIND_NAMES, entry.FindMember(KEY_KIND).GetString()) };   // 종류 이름 찾기
                const JSONValue& from{ entry.FindMember(KEY_FROM) };   // 시작 단계 칸
                if (kindFound == KIND_NAMES.end() || from.GetType() != JSONType::NUMBER_VALUE) continue;   // 모르는 종류 · 단계 없음
                const double fromStage{ from.GetNumber() };   // 시작 단계
                if (!(fromStage >= RefineData::MIN_STAGE && fromStage < RefineData::MAX_STAGE)) continue;   // 범위 밖
                Models::RefineCostOverride& cost{ costTable[static_cast<std::size_t>(std::distance(KIND_NAMES.begin(), kindFound))][RefineData::ToStageIndex(static_cast<int>(fromStage))] };   // 채울 칸
                for (std::size_t field{}; field < Models::REFINE_COST_FIELD_COUNT; ++field)   // 항목마다
                {
                    const JSONValue& amount{ entry.FindMember(COST_FIELD_KEYS[field]) };   // 고친 값 (없으면 기본값)
                    if (amount.GetType() == JSONType::NUMBER_VALUE) cost.m_amounts[field] = std::clamp(amount.GetNumber(), 0.0, MAX_ATTEMPT_AMOUNT);   // 범위 안으로
                }
            }
        }

        // 재료 가격 · 귀속 · 보유 수량 · 갱신 시각
        void ReadMaterials(const JSONValue& slotRefine, LoadedSimulation& loaded)
        {
            loaded.m_hasPrices = ReadMaterialObject(slotRefine.FindMember(KEY_PRICES), MAX_MATERIAL_PRICE, SKIP_GOLD, loaded.m_prices.m_prices);   // 2부 재료 가격만
            for (const JSONValue& name : slotRefine.FindMember(KEY_BOUND).GetItems())   // 귀속 목록
            {
                if (const std::optional<RefineMaterial> material{ FindMaterial(name.GetString()) }) loaded.m_prices.m_isBound[RefineData::ToIndex(*material)] = true;
            }
            ReadMaterialObject(slotRefine.FindMember(KEY_HOLDINGS), MAX_HOLDING_AMOUNT, INCLUDE_GOLD, loaded.m_holdings);   // 보유 수량

            const double updated{ slotRefine.FindMember(KEY_LAST_UPDATED).GetNumber() };   // 갱신 시각
            if (updated > 0.0) loaded.m_lastUpdated = static_cast<std::int64_t>(updated);
        }
    }

    // 기본 저장 파일
    MarketRefineSimulationService::MarketRefineSimulationService()
        : MarketRefineSimulationService{ Core::APPConstants::REFINE_SIMULATOR_DATA_FILE_NAME }   // 사용자 데이터 폴더
    {
    }

    // 저장 파일을 지정해 만들고 읽기
    MarketRefineSimulationService::MarketRefineSimulationService(std::string_view fileName)   // 기본값을 채운 뒤 파일을 읽음
        : m_fileStore{ fileName }   // 상대 이름이면 사용자 데이터 폴더, 전체 경로면 그 파일
    {
        // 기본값: 8슬롯 모두 선택 · 0 → 0단계 · 선택 재료 안 씀 (RefineSlotSetting 기본값), 골드 단가 1
        m_prices.m_prices[RefineData::ToIndex(RefineMaterial::MATERIAL_GOLD)] = GOLD_PRICE;
        Load();
    }

    void MarketRefineSimulationService::Load()
    {
        // 변환이 끝까지 성공한 파일만 반영 (실패하면 백업으로 다시 시도, 둘 다 없으면 기본값)
        std::optional<LoadedSimulation> loaded;   // 끝까지 읽은 값

        JSONLoadResult result{ m_fileStore.Load([&](const JSONValue& root)
        {
            if (root.GetType() != JSONType::OBJECT_VALUE) throw std::runtime_error{ "재련 시뮬레이터 저장 파일 형식이 올바르지 않습니다." };

            LoadedSimulation reading;       // 이번에 읽는 값 (손상 파일 → 백업으로 다시 읽을 때 앞 시도 값이 섞이지 않음)
            reading.m_request = m_request;   // 기본값에서 시작
            reading.m_prices = m_prices;     // 가격 · 귀속도 기본값에서 시작
            reading.m_characterName = Core::TextEncoding::UTF8ToWide(root.FindMember(KEY_CHARACTER_NAME).GetString());   // 없으면 빈 글자

            const JSONValue& slotRefine{ root.FindMember(KEY_SLOT_REFINE) };   // 2부 묶음 (없으면 null → 아래는 모두 기본값)
            ReadPreserved(root, slotRefine, reading);              // 보존할 키
            ReadSlots(slotRefine, reading.m_request);              // 슬롯 입력
            ReadStageCosts(slotRefine, reading.m_costTable);       // 고친 1회 비용
            ReadMaterials(slotRefine, reading);                    // 가격 · 귀속 · 보유 · 갱신 시각
            loaded = std::move(reading);                           // 끝까지 읽었으면 확정
        }) };

        m_loadWarning = std::move(result.m_warning);
        if (!loaded.has_value()) return;   // 읽지 못했으면 기본값

        m_request = loaded->m_request;
        m_costTable = loaded->m_costTable;
        m_prices = loaded->m_prices;
        m_hasPrices = loaded->m_hasPrices;
        m_lastUpdated = loaded->m_lastUpdated;
        m_characterName = std::move(loaded->m_characterName);
        m_holdings = loaded->m_holdings;
        m_preservedKeys = std::move(loaded->m_preservedKeys);       // 1부 키는 다시 저장할 때 그대로 씀
        m_preservedValues = std::move(loaded->m_preservedValues);
        m_preservedSlotKeys = std::move(loaded->m_preservedSlotKeys);       // SlotRefine 안의 모르는 키도 그대로 씀
        m_preservedSlotValues = std::move(loaded->m_preservedSlotValues);   // 위 키의 값
    }

    const Models::RefineRequest& MarketRefineSimulationService::GetRequest() const noexcept
    {
        return m_request;
    }

    // 현재 단계 (목표가 현재보다 낮아지면 목표를 현재로 올림)
    void MarketRefineSimulationService::SetStartStage(Models::RefineSlot slot, int stage)
    {
        Models::RefineSlotSetting& setting{ m_request.m_slots[ToSlotIndex(slot)] };   // 고칠 슬롯
        setting.m_start = ClampStage(static_cast<double>(stage));   // 범위 안으로
        setting.m_target = std::max(setting.m_target, setting.m_start);   // 목표 ≥ 현재 유지
    }

    // 목표 단계 (현재보다 낮으면 현재로)
    void MarketRefineSimulationService::SetTargetStage(Models::RefineSlot slot, int stage)
    {
        Models::RefineSlotSetting& setting{ m_request.m_slots[ToSlotIndex(slot)] };   // 고칠 슬롯
        setting.m_target = std::max(setting.m_start, ClampStage(static_cast<double>(stage)));   // 범위 · 현재 이상
    }

    void MarketRefineSimulationService::SetSelected(Models::RefineSlot slot, bool isSelected)
    {
        m_request.m_slots[ToSlotIndex(slot)].m_isSelected = isSelected;   // 계산 포함 여부
    }

    void MarketRefineSimulationService::SetUseSupport(Models::RefineSlot slot, bool useSupport)
    {
        m_request.m_slots[ToSlotIndex(slot)].m_useSupport = useSupport;   // 선택 재료 사용
    }

    const Models::RefineCostTable& MarketRefineSimulationService::GetCostTable() const noexcept
    {
        return m_costTable;   // 고친 단계별 1회 비용
    }

    // 1회 비용 한 칸 (비우거나 기본값과 같으면 고치지 않은 것으로 봄 → 저장하지 않음)
    void MarketRefineSimulationService::SetAttemptCost(EquipmentKind kind, int fromStage, Models::RefineCostField field, std::optional<double> amount)   // 저장은 Save에서
    {
        const std::optional<RefineData::StageInfo> info{ RefineData::FindStageInfo(kind, fromStage) };   // 표의 한 줄
        if (!info.has_value()) throw std::out_of_range{ "재련 시뮬레이터 단계가 범위를 벗어났습니다." };   // 0 ~ 24 밖

        const std::size_t fieldIndex{ static_cast<std::size_t>(field) };   // 항목 번호
        std::optional<double>& cell{ m_costTable.at(RefineData::ToKindIndex(kind)).at(RefineData::ToStageIndex(fromStage)).m_amounts.at(fieldIndex) };   // 고칠 칸 (경계 검사)
        cell = amount;   // 새 값
        if (cell.has_value()) cell = std::clamp(*cell, 0.0, MAX_ATTEMPT_AMOUNT);   // 범위 안으로
        if (cell == Models::GetDefaultCost(*info).m_amounts.at(fieldIndex)) cell.reset();   // 기본값과 같으면 되돌림
    }

    const std::wstring& MarketRefineSimulationService::GetCharacterName() const noexcept
    {
        return m_characterName;   // 마지막으로 조회한 캐릭터 이름
    }

    void MarketRefineSimulationService::SetCharacterName(std::wstring name)
    {
        m_characterName = std::move(name);   // 이름만 기억 (저장은 Save)
    }

    const Models::RefinePrices& MarketRefineSimulationService::GetPrices() const noexcept
    {
        return m_prices;
    }

    void MarketRefineSimulationService::SetPrice(RefineMaterial material, double price)
    {
        if (material == RefineMaterial::MATERIAL_GOLD) return;   // 골드는 항상 1
        m_prices.m_prices.at(RefineData::ToIndex(material)) = std::clamp(price, 0.0, MAX_MATERIAL_PRICE);   // 범위 안으로
    }

    void MarketRefineSimulationService::SetBound(RefineMaterial material, bool isBound)
    {
        m_prices.m_isBound.at(RefineData::ToIndex(material)) = isBound;   // 귀속 표시
    }

    bool MarketRefineSimulationService::HasPrices() const noexcept
    {
        return m_hasPrices;
    }

    const std::optional<std::int64_t>& MarketRefineSimulationService::GetLastUpdated() const noexcept
    {
        return m_lastUpdated;
    }

    const Models::MaterialAmounts& MarketRefineSimulationService::GetHoldings() const noexcept
    {
        return m_holdings;   // 재료별 보유 수량
    }

    void MarketRefineSimulationService::SetHolding(RefineMaterial material, double amount)
    {
        m_holdings.at(RefineData::ToIndex(material)) = std::clamp(amount, 0.0, MAX_HOLDING_AMOUNT);   // 음수 · 너무 큰 값은 범위 안으로 (경계 검사)
    }

    // 2부 재련 재료 5종만 거래소 시세 조회 (오늘 평균 거래가, 모두 묶음 1개 단위 → 응답 BundleCount로 나눠도 같은 값)
    std::vector<Core::RefinePriceQuote> MarketRefineSimulationService::FetchPrices(Core::MarketAPI& api) const
    {
        constexpr bool IS_SHARD{ false };   // 파편 주머니 계산 안 함 (2부에는 운명의 파편 없음)
        constexpr bool IS_BUNDLE{ true };   // 응답 BundleCount로 1개 단가 (2부 재료는 1)

        std::vector<Core::RefinePriceQuote> quotes;   // 조회 결과
        quotes.reserve(RefineData::MATERIAL_COUNT);
        for (std::size_t index{}; index < RefineData::MATERIAL_COUNT; ++index)   // 재료를 차례로
        {
            const RefineMaterial material{ static_cast<RefineMaterial>(index) };   // 재료
            const RefineData::MaterialInfo& info{ RefineData::GetMaterialInfo(material) };   // 이름 · 검색어
            if (info.m_marketName.empty()) continue;   // 골드는 조회하지 않음

            try
            {
                quotes.push_back(Core::RefinePriceQuote{ material, api.GetPrice(info.m_marketName, IS_SHARD, IS_BUNDLE) });   // 시세 1건
            }
            catch (const Core::APIKeyInvalidException&) { throw; }       // 키 · 한도 · 점검 · 통신 오류는 회차 전체 실패
            catch (const Core::APIRateLimitException&) { throw; }
            catch (const Core::APIMaintenanceException&) { throw; }
            catch (const Core::APIRequestException&) { throw; }
            catch (const std::runtime_error&)
            {
                // 매물 · 거래 기록이 없는 재료만 건너뜀 (이전 가격 유지)
            }
        }
        return quotes;
    }

    void MarketRefineSimulationService::ApplyPrices(const std::vector<Core::RefinePriceQuote>& quotes)
    {
        for (const Core::RefinePriceQuote& quote : quotes)   // 받은 시세마다
        {
            if (quote.m_material == RefineMaterial::MATERIAL_GOLD || quote.m_price <= 0.0) continue;   // 골드 · 0은 무시
            m_prices.m_prices.at(RefineData::ToIndex(quote.m_material)) = std::min(quote.m_price, MAX_MATERIAL_PRICE);   // 반영
        }

        m_hasPrices = m_hasPrices || !quotes.empty();   // 한 건이라도 받았으면
        m_lastUpdated = Core::LocalTime::GetUnixSeconds();   // 갱신 시각
    }

    const std::optional<std::string>& MarketRefineSimulationService::GetLoadWarning() const noexcept
    {
        return m_loadWarning;
    }

    void MarketRefineSimulationService::Save()
    {
        // 슬롯 목록
        std::vector<JSONValue> slotEntries;   // 슬롯별 객체
        slotEntries.reserve(Models::REFINE_SLOT_COUNT);
        for (std::size_t slot{}; slot < Models::REFINE_SLOT_COUNT; ++slot)   // 슬롯 순서대로
        {
            const Models::RefineSlotSetting& setting{ m_request.m_slots[slot] };   // 입력
            slotEntries.push_back(JSONValue::CreateObject(
                { std::string{ KEY_SLOT }, std::string{ KEY_SELECTED }, std::string{ KEY_START }, std::string{ KEY_TARGET }, std::string{ KEY_SUPPORT } },
                { JSONValue::CreateString(std::string{ SLOT_NAMES[slot] }),
                  JSONValue::CreateBool(setting.m_isSelected),
                  JSONValue::CreateNumber(static_cast<double>(setting.m_start)),
                  JSONValue::CreateNumber(static_cast<double>(setting.m_target)),
                  JSONValue::CreateBool(setting.m_useSupport) }));
        }

        // 1회 비용 목록 (고친 칸만)
        std::vector<JSONValue> costEntries;   // 단계별 객체
        for (std::size_t kind{}; kind < RefineData::KIND_COUNT; ++kind)   // 종류마다
        {
            for (std::size_t stage{}; stage < RefineData::STAGE_COUNT; ++stage)   // 단계마다
            {
                const Models::RefineCostOverride& cost{ m_costTable[kind][stage] };   // 고친 값
                if (cost == Models::RefineCostOverride{}) continue;   // 고친 칸이 없으면 저장하지 않음
                std::vector<std::string> keys{ std::string{ KEY_KIND }, std::string{ KEY_FROM } };   // 키
                std::vector<JSONValue> values{ JSONValue::CreateString(std::string{ KIND_NAMES[kind] }),
                    JSONValue::CreateNumber(static_cast<double>(RefineData::MIN_STAGE) + static_cast<double>(stage)) };   // 값
                for (std::size_t field{}; field < Models::REFINE_COST_FIELD_COUNT; ++field)   // 항목마다
                {
                    if (!cost.m_amounts[field].has_value()) continue;   // 기본값인 항목은 뺌
                    keys.emplace_back(COST_FIELD_KEYS[field]);
                    values.push_back(JSONValue::CreateNumber(*cost.m_amounts[field]));   // 고친 수량
                }
                costEntries.push_back(JSONValue::CreateObject(std::move(keys), std::move(values)));
            }
        }

        // 귀속 목록
        std::vector<JSONValue> boundNames;   // 귀속 재료 이름
        for (std::size_t index{}; index < RefineData::MATERIAL_COUNT; ++index)
        {
            if (m_prices.m_isBound[index]) boundNames.push_back(JSONValue::CreateString(std::string{ RefineData::GetMaterialInfo(static_cast<RefineMaterial>(index)).m_name }));
        }

        // SlotRefine 묶음
        std::vector<std::string> slotKeys{ std::string{ KEY_SLOTS }, std::string{ KEY_STAGE_COSTS }, std::string{ KEY_PRICES }, std::string{ KEY_BOUND }, std::string{ KEY_HOLDINGS } };   // 키
        std::vector<JSONValue> slotValues{ JSONValue::CreateArray(std::move(slotEntries)), JSONValue::CreateArray(std::move(costEntries)),
            BuildMaterialObject(m_prices.m_prices, SKIP_GOLD), JSONValue::CreateArray(std::move(boundNames)), BuildMaterialObject(m_holdings, INCLUDE_GOLD) };   // 값
        slotKeys.append_range(m_preservedSlotKeys);         // 모르는 키는 그대로 (예전 구간별 비용 등)
        slotValues.append_range(m_preservedSlotValues);     // 그 값
        if (m_lastUpdated.has_value())   // 갱신 시각이 있을 때만
        {
            slotKeys.emplace_back(KEY_LAST_UPDATED);
            slotValues.push_back(JSONValue::CreateNumber(static_cast<double>(*m_lastUpdated)));
        }

        // 최상위: 보존 키(1부) 그대로 → CharacterName → SlotRefine
        std::vector<std::string> keys{ m_preservedKeys };      // 보존 키 복사
        std::vector<JSONValue> values{ m_preservedValues };    // 보존 값 복사
        if (!m_characterName.empty())   // 이름이 있을 때만 (없으면 필드 생략 = 옛 형식과 같음)
        {
            keys.emplace_back(KEY_CHARACTER_NAME);
            values.push_back(JSONValue::CreateString(Core::TextEncoding::WideToUTF8(m_characterName)));   // UTF-8로 저장
        }
        keys.emplace_back(KEY_SLOT_REFINE);
        values.push_back(JSONValue::CreateObject(std::move(slotKeys), std::move(slotValues)));

        m_fileStore.Save(WriteJSONText(JSONValue::CreateObject(std::move(keys), std::move(values))));
    }
}
