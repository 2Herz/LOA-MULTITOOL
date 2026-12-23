module LostArkMultiTool.Services.AssetCalculationService;

import std;
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Core.APPExceptions;   // API 예외 종류 (재료 하나의 '시세 없음'과 회차 전체 실패를 구분)
import LostArkMultiTool.Core.DataRepository;
import LostArkMultiTool.Core.LocalTime;
import LostArkMultiTool.Core.MarketAPI;
import LostArkMultiTool.Models.Character;
import LostArkMultiTool.Models.ItemData;
import LostArkMultiTool.Models.PriceData;
import LostArkMultiTool.Models.UserData;

namespace LostArkMultiTool::Services
{
    namespace
    {
        using PriceTable = std::unordered_map<std::string, Models::PriceData>;

        // 조회할 재료 정의 (C# MaterialQuery 대응)
        struct MaterialQuery
        {
            std::string_view m_name;
            std::size_t m_col;      // 표의 열 번호 = Core::APPConstants::MAT_KEYS 인덱스
            bool m_isShard;         // 파편 주머니 (소 · 중 · 대 중 파편 1개가 가장 싼 값, 2부 표에는 파편이 없어서 지금은 모두 false)
            bool m_isBundle;        // 묶음 판매 (묶음 개수로 나눈 시세)
            bool m_isConfirmed;     // 거래소에서 조회할 수 있는지 (12/23 API로 확인, false면 조회하지 않음 → 없는 재료 때문에 요청을 쓰지 않게)
        };

        // 표의 열 번호 (MAT_KEYS 인덱스와 같음)
        constexpr std::size_t COL_LIFE_DEST{ 1 };     // 생명의 파괴석
        constexpr std::size_t COL_LIFE_GUARD{ 2 };    // 생명의 수호석
        constexpr std::size_t COL_LIFE_FUSION{ 3 };   // 루멘테르 융화 재료
        constexpr std::size_t COL_EMBER{ 4 };         // 위대한 불씨
        constexpr std::size_t COL_NEEDLE{ 5 };        // 위대한 바늘
        constexpr std::size_t COL_ACC_CORE{ 6 };      // 장신구 마력핵
        constexpr std::size_t COL_RELIC_CORE{ 7 };    // 보구 마력핵

        constexpr double ZERO_PRICE{ 0.0 };

        constexpr std::string_view ACC_CORE_NAME{ "장신구 마력핵" };     // 장신구 마력핵의 거래소 이름 (12/23 API 확인, 66420001)
        constexpr std::string_view RELIC_CORE_NAME{ "보구 마력핵" };     // 보구 마력핵의 거래소 이름 (12/23 API 확인, 66420003)
        constexpr std::string_view LUMENTER_FUSION_NAME{ "루멘테르 융화 재료" };   // 2부 융화 재료의 거래소 이름 (12/23 API 확인, 예전 임시 표기 "2부 융화 재료")

        // 재료 1개 조회에 드는 최대 요청 수 (처음 한 번은 검색 + 상세, 이후엔 기억한 번호로 상세만)
        constexpr int REQUESTS_PER_MATERIAL{ 2 };    // 검색 1 + 오늘 통계 1
        constexpr int REQUESTS_PER_SHARD{ 4 };       // 검색 1 + 주머니 소 · 중 · 대 통계 3

        // ===== 2부 <신들의 전쟁> 귀속 재료 (12/23 오픈 API V11.0.0 실제 응답으로 확정) =====
        //   - 거래소 '성장 재료'(50000, 1부 이름 '강화 재료') 카테고리에 있음 → WinHTTP_Market_API.cpp의 MARKET_CATEGORY_CODE 그대로 씀
        //   - 2부 재료는 모두 BundleCount 1 (1부 파괴석은 10개 묶음이었음) → 오늘 평균가 = 1개 단가 (m_isBundle = false)
        //   - 거래소에 상위 · 하위(결정 등) 아이템이 따로 없음 (재료마다 한 종류) → 하위 단가 = 상위 단가
        //   - 운명의 파편 주머니(소 · 중 · 대)는 거래소에서 사라짐 → 계산기 표에서 운파 열을 뺌 (저장 수량은 LEGACY_MAT_KEYS로 보존, 자산 계산에 안 들어감)
        //   - 아이템 ID: 생명의 파괴석 66420011 · 생명의 수호석 66420012 · 위대한 불씨 66420013 · 위대한 바늘 66420014 · 루멘테르 융화 재료 66420015
        //                장신구 마력핵 66420001 · 보구 마력핵 66420003 (둘 다 희귀 · 묶음 1)
        constexpr std::array MATERIALS{
            MaterialQuery{ .m_name = "생명의 파괴석", .m_col = COL_LIFE_DEST, .m_isShard = false, .m_isBundle = false, .m_isConfirmed = true },      // 66420011 · 일반 · 묶음 1
            MaterialQuery{ .m_name = "생명의 수호석", .m_col = COL_LIFE_GUARD, .m_isShard = false, .m_isBundle = false, .m_isConfirmed = true },     // 66420012 · 일반 · 묶음 1
            MaterialQuery{ .m_name = LUMENTER_FUSION_NAME, .m_col = COL_LIFE_FUSION, .m_isShard = false, .m_isBundle = false, .m_isConfirmed = true },   // 66420015 · 영웅 · 묶음 1
            MaterialQuery{ .m_name = Core::APPConstants::GREAT_EMBER_KEYWORD, .m_col = COL_EMBER, .m_isShard = false, .m_isBundle = false, .m_isConfirmed = true },     // 66420013 · 영웅 · 묶음 1 (강화책 검색기와 같은 상수)
            MaterialQuery{ .m_name = Core::APPConstants::GREAT_NEEDLE_KEYWORD, .m_col = COL_NEEDLE, .m_isShard = false, .m_isBundle = false, .m_isConfirmed = true },   // 66420014 · 영웅 · 묶음 1 (강화책 검색기와 같은 상수)
            MaterialQuery{ .m_name = ACC_CORE_NAME, .m_col = COL_ACC_CORE, .m_isShard = false, .m_isBundle = false, .m_isConfirmed = true },     // 66420001 · 희귀 · 묶음 1
            MaterialQuery{ .m_name = RELIC_CORE_NAME, .m_col = COL_RELIC_CORE, .m_isShard = false, .m_isBundle = false, .m_isConfirmed = true }  // 66420003 · 희귀 · 묶음 1
        };

        // 단가 갱신 (처음이면 직전값 = 현재값 → 등락 0)
        void UpdatePriceDict(PriceTable& dict, const std::string& key, double newPrice)
        {
            Models::PriceData& data{ dict[key] };
            const double currentPrice{ data.GetCurrent() };
            data.SetPrevious(currentPrice == ZERO_PRICE ? newPrice : currentPrice);
            data.SetCurrent(newPrice);
        }

        // 현재 단가 조회 (없으면 0)
        double GetCurrentPrice(const PriceTable& dict, std::string_view key)
        {
            const auto found{ dict.find(std::string{ key }) };
            return found != dict.end() ? found->second.GetCurrent() : ZERO_PRICE;
        }

        // 캐릭터 한 명의 재료 가치 계산 → 합계 반환
        double ApplyMaterialValues(Models::Character& charData, const PriceTable& topPrices, const PriceTable& botPrices)
        {
            double total{};
            for (const std::string_view key : Core::APPConstants::MAT_KEYS)
            {
                if (key.empty()) continue;

                Models::ItemData& item{ charData.GetMaterial(key) };
                item.SetCalculatedTopValue(std::floor(item.GetTopQty() * GetCurrentPrice(topPrices, key)));
                item.SetCalculatedBotValue(std::floor(item.GetBottomQty() * GetCurrentPrice(botPrices, key)));
                total += item.GetCalculatedTopValue() + item.GetCalculatedBotValue();
            }
            return total;
        }
    }

    AssetCalculationService::AssetCalculationService(Core::DataRepository& repository)
        : m_repository{ repository }
    {}

    void AssetCalculationService::AddAssetCalculatedListener(std::function<void()> listener)
    {
        if (!listener) return;   // 빈 함수는 등록하지 않음 (C# event 구독 없음과 같음)
        m_assetCalculatedListeners.push_back(std::move(listener));
    }

    std::unordered_map<std::string, Models::PriceData> AssetCalculationService::GetTopPrices() const
    {
        std::scoped_lock lock{ m_pricesMutex };
        return m_topPrices;   // 복사본 반환 → 호출 쪽은 잠금 없이 안전하게 읽음
    }

    std::unordered_map<std::string, Models::PriceData> AssetCalculationService::GetBotPrices() const
    {
        std::scoped_lock lock{ m_pricesMutex };
        return m_botPrices;
    }

    bool AssetCalculationService::HasPrices() const
    {
        std::scoped_lock lock{ m_pricesMutex };
        return !m_topPrices.empty() && !m_botPrices.empty();
    }

    // 갱신 한 번에 드는 최대 거래소 요청 수 (재료마다 검색 + 통계, 파편 주머니 재료가 다시 생기면 주머니 3종)
    int AssetCalculationService::GetRequestCount() const noexcept
    {
        int count{};   // 요청 수 합계
        for (const MaterialQuery& material : MATERIALS)   // 2부 재료마다
        {
            if (!material.m_isConfirmed) continue;   // 거래소에 없는 재료는 조회하지 않음
            count += material.m_isShard ? REQUESTS_PER_SHARD : REQUESTS_PER_MATERIAL;   // 파편은 주머니 3종
        }
        return count;   // 합계 반환
    }

    void AssetCalculationService::FetchMarketPrices(Core::MarketAPI& api)
    {
        // 네트워크 호출은 잠금 밖에서 수행 (화면 읽기를 오래 막지 않도록)
        // 임시 맵에 전부 모은 뒤, 모두 성공했을 때만 반영 (부분 갱신 방지)
        std::unordered_map<std::string, double> newTop;
        std::unordered_map<std::string, double> newBot;

        for (const MaterialQuery& material : MATERIALS)   // 2부 재료마다
        {
            if (!material.m_isConfirmed) continue;   // 거래소에 없는 재료는 건너뜀 (단가 칸은 '시세 없음' = 비어 있음)
            const std::string key{ Core::APPConstants::MAT_KEYS.at(material.m_col) };   // 저장 · 표 키
            double price{ ZERO_PRICE };   // 거래소 단가
            try   // 단가 조회
            {
                price = api.GetPrice(material.m_name, material.m_isShard, material.m_isBundle);   // 오늘 평균 거래가 (묶음 1 = 1개 단가)
            }
            catch (const Core::APIKeyInvalidException&) { throw; }       // 키 · 한도 · 점검 · 요청 오류는 이번 갱신 전체 실패 (예전과 같음)
            catch (const Core::APIRateLimitException&) { throw; }        // 호출 한도
            catch (const Core::APIMaintenanceException&) { throw; }      // API 점검
            catch (const Core::APIRequestException&) { throw; }          // 그 밖의 HTTP 오류 · 삭제된 API(HTML)
            catch (const std::runtime_error&)                            // 매물 · 거래 기록이 없는 재료 ("시세를 찾을 수 없습니다")
            {
                continue;   // 이 재료만 '시세 없음' (이전 단가 유지, 나머지 재료는 계속 갱신)
            }
            newTop.insert_or_assign(key, price);   // 상위 단가
            newBot.insert_or_assign(key, price);   // 하위 단가 (거래소에 상위 · 하위 아이템이 따로 없어서 같은 값)
        }

        // 여기서만 잠금: 맵 반영 구간
        std::scoped_lock lock{ m_pricesMutex };
        for (const auto& [key, price] : newTop) UpdatePriceDict(m_topPrices, key, price);
        for (const auto& [key, price] : newBot) UpdatePriceDict(m_botPrices, key, price);
    }

    void AssetCalculationService::CalculateCharacterAssets(std::string_view charName)
    {
        Models::Character* charData{ m_repository.GetData().FindCharacter(charName) };
        if (charData == nullptr) return;   // 없는 캐릭터는 조용히 무시 (원본과 같음)

        {
            std::scoped_lock lock{ m_pricesMutex };
            ApplyMaterialValues(*charData, m_topPrices, m_botPrices);
        }
        NotifyAssetCalculated();   // 리스너는 잠금을 푼 뒤 호출 (데드락 방지)
    }

    void AssetCalculationService::CalculateAllCharacters()
    {
        ApplyAllCharacterValues();
        NotifyAssetCalculated();
    }

    // 모든 캐릭터의 계산값까지 갱신하므로 호출 측에서 CalculateCharacterAssets를 따로 부를 필요 없음 (알림 1회)
    void AssetCalculationService::CalculateRosterHistory()
    {
        if (!HasPrices()) return;   // 시세 없이 0원이 기록되는 것 방지

        const double totalRosterAsset{ ApplyAllCharacterValues() };

        Models::UserData& data{ m_repository.GetData() };
        // 그래프의 하루는 오전 6시(일일 컨텐츠 초기화)부터 → 06시 전 갱신은 전날 기록에 반영
        data.RecordHistory(Models::UserData::MakeHistoryKey(Core::LocalTime::GetGameToday()), totalRosterAsset);

        // 원본 C# finally 대응: 저장이 실패해도 화면 갱신은 보장하고, 예외는 그대로 다시 던짐
        try
        {
            m_repository.Save();
        }
        catch (...)
        {
            NotifyAssetCalculated();
            throw;
        }
        NotifyAssetCalculated();
    }

    double AssetCalculationService::ApplyAllCharacterValues()
    {
        Models::UserData& data{ m_repository.GetData() };

        // 맵 구조는 바뀌지 않으므로 const로 순회하고, 값 수정은 FindCharacter가 준 포인터로 함
        std::scoped_lock lock{ m_pricesMutex };
        double totalRosterAsset{};
        for (const auto& entry : std::as_const(data).GetCharacters())
        {
            if (Models::Character* charData{ data.FindCharacter(entry.first) }; charData != nullptr)
            {
                totalRosterAsset += ApplyMaterialValues(*charData, m_topPrices, m_botPrices);
            }
        }
        return totalRosterAsset;
    }

    void AssetCalculationService::NotifyAssetCalculated()
    {
        for (const auto& listener : m_assetCalculatedListeners)
        {
            listener();
        }
    }
}