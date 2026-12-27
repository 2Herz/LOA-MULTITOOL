module LostArkMultiTool.Core.SelfTest.Checks;  // 자체 검사 · 재련 · 귀속재료

import std;  // 표준 라이브러리
import LostArkMultiTool.Core.SelfTest.Support;  // 검사 공통 도구
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Core.APPExceptions;  // API 키 오류 문구 검사
import LostArkMultiTool.Models.RefineData;
import LostArkMultiTool.Services.JSONValue;
import LostArkMultiTool.Views.ArkGemFinderManager;  // 탭 매니저 헤드리스 생성 검사
import LostArkMultiTool.Views.EngravingFinderManager;  // 탭 매니저 헤드리스 생성 검사
import LostArkMultiTool.Views.RefineBookFinderManager;  // 탭 매니저 헤드리스 생성 검사
import LostArkMultiTool.Views.APIKeyDialog;  // API 키 정리 · 형식 검사
import LostArkMultiTool.Models.Character;  // 2부 재료 키 · 옛 재료 키 보존 검사
import LostArkMultiTool.Models.ItemData;  // 재료 수량
import LostArkMultiTool.Models.UserData;  // 메모리 저장소 검사용
import LostArkMultiTool.Models.MarketItem;  // 강화책 시세 검사용
import LostArkMultiTool.Models.RefineBookQuote;  // 강화책 정렬 결과
import LostArkMultiTool.Services.JSONDataRepository;  // 귀속재료 저장 변환 검사
import LostArkMultiTool.Services.JSONGemDataRepository;  // 보석 저장 변환 검사
import LostArkMultiTool.Services.CombatSimulatorStore;  // 전투력 시뮬레이터 저장 변환 검사
import LostArkMultiTool.Services.InfusionCalculator;  // 마력 주입 계산 검사
import LostArkMultiTool.Core.DataRepository;  // 메모리 저장소 (파일에 쓰지 않음)
import LostArkMultiTool.Services.AssetCalculationService;  // 재료 시세 요청 수 검사
import LostArkMultiTool.Services.MarketRefineBookPriceService;  // 강화책 정렬 검사
import LostArkMultiTool.Core.GemDataRepository;  // 메모리 보석 저장소
import LostArkMultiTool.Models.RefinePlan;  // 재련 입력 · 결과 형식
import LostArkMultiTool.Services.RefineCalculator;  // 재련 계산
import LostArkMultiTool.Services.MarketRefineSimulationService;  // 재련 시세 갱신 검사

namespace LostArkMultiTool::Core::SelfTest  // 자체 검사 네임스페이스
{
    namespace Refine = Models::RefineData;                    // 재련 표

    namespace  // 이 파일에서만 쓰는 상수 · 도우미
    {
        // 메모리에만 있는 저장소 (파일을 읽거나 쓰지 않음)
        class MemoryRepository final : public Core::DataRepository
        {
        public:
            [[nodiscard]] Models::UserData& GetData() override { return m_data; }                                   // 데이터
            [[nodiscard]] const Models::UserData& GetData() const override { return m_data; }                       // 데이터 (읽기)
            [[nodiscard]] const std::optional<std::string>& GetLoadWarning() const noexcept override { return m_warning; }   // 경고 없음
            void Save() override {}                                                                                  // 저장하지 않음

        private:
            Models::UserData m_data;               // 메모리 데이터
            std::optional<std::string> m_warning;  // 읽기 경고 (항상 없음)
        };

        // ===== 재련 수치표 (검사용 사본: 게임 화면 · 공개 수치표를 옮긴 값, 제품 표와 따로 적음) =====
        struct StageRow   // 1회 시도 한 줄
        {
            int m_percent;   // 기본 성공 확률 (%)
            int m_gold;      // 골드
            int m_stone;     // 파괴석 · 수호석
            int m_fusion;    // 루멘테르 융화 재료
            int m_support;   // 선택 재료 전량
        };
        constexpr std::size_t STAGE_ROW_COUNT{ 25 };   // 종류마다 단계 수
        constexpr std::size_t KIND_ROW_COUNT{ 3 };     // 종류 수 (방어구 · 무기 · 완갑, EquipmentKind 순서)
        using KindRows = std::array<StageRow, STAGE_ROW_COUNT>;   // 종류 하나의 표
        constexpr std::array<KindRows, KIND_ROW_COUNT> EXPECTED_ROWS{ {   // 종류별 기대 표
            { {   // 방어구 (0 → 1 부터 24 → 25 까지)
                { 30, 1747, 254, 2, 20 }, { 30, 1839, 268, 3, 20 }, { 30, 1936, 283, 4, 20 }, { 30, 2038, 298, 5, 20 }, { 30, 2146, 314, 6, 20 },   // 0 → 1 ~ 4 → 5
                { 20, 2259, 331, 7, 20 }, { 20, 2378, 349, 8, 20 }, { 20, 2504, 368, 9, 20 }, { 20, 2636, 388, 10, 20 }, { 20, 2775, 409, 11, 20 },   // 5 → 6 ~ 9 → 10
                { 20, 2922, 431, 12, 25 }, { 10, 3076, 454, 13, 25 }, { 10, 3389, 502, 15, 25 }, { 8, 3579, 520, 15, 25 }, { 8, 3943, 574, 18, 25 },   // 10 → 11 ~ 14 → 15
                { 8, 4247, 616, 19, 25 }, { 6, 4433, 636, 19, 30 }, { 6, 4783, 684, 22, 30 }, { 6, 5170, 718, 23, 30 }, { 3, 5170, 746, 23, 30 },   // 15 → 16 ~ 19 → 20
                { 3, 5551, 774, 25, 30 }, { 2, 5778, 794, 26, 40 }, { 2, 6096, 842, 27, 40 }, { 1, 6287, 854, 28, 50 }, { 1, 6597, 900, 30, 50 },   // 20 → 21 ~ 24 → 25
            } },   // 방어구 끝
            { {   // 무기 (0 → 1 부터 24 → 25 까지)
                { 30, 2888, 273, 10, 20 }, { 30, 3040, 288, 11, 20 }, { 30, 3201, 304, 12, 20 }, { 30, 3370, 320, 13, 20 }, { 30, 3548, 337, 14, 20 },   // 0 → 1 ~ 4 → 5
                { 20, 3735, 355, 15, 20 }, { 20, 3932, 374, 16, 20 }, { 20, 4139, 394, 17, 20 }, { 20, 4357, 415, 18, 20 }, { 20, 4587, 437, 19, 20 },   // 5 → 6 ~ 9 → 10
                { 20, 4829, 461, 20, 25 }, { 10, 5084, 486, 22, 25 }, { 10, 5649, 542, 26, 25 }, { 8, 6006, 574, 27, 25 }, { 8, 6552, 626, 30, 25 },   // 10 → 11 ~ 14 → 15
                { 8, 7099, 678, 32, 25 }, { 6, 7466, 710, 33, 30 }, { 6, 8049, 766, 37, 30 }, { 6, 8632, 816, 39, 30 }, { 3, 8653, 822, 40, 30 },   // 15 → 16 ~ 19 → 20
                { 3, 9252, 874, 42, 30 }, { 2, 9595, 902, 44, 40 }, { 2, 10178, 958, 46, 40 }, { 1, 10462, 982, 48, 50 }, { 1, 11029, 1036, 51, 50 },   // 20 → 21 ~ 24 → 25
            } },   // 무기 끝
            { {   // 완갑 (0 → 1 부터 24 → 25 까지)
                { 30, 7885, 502, 33, 30 }, { 30, 8189, 516, 34, 30 }, { 30, 8507, 532, 36, 30 }, { 30, 8841, 546, 37, 30 }, { 30, 8981, 562, 38, 30 },   // 0 → 1 ~ 4 → 5
                { 20, 8981, 528, 38, 40 }, { 20, 9337, 548, 39, 40 }, { 20, 9604, 566, 40, 40 }, { 20, 9604, 584, 40, 40 }, { 20, 9604, 614, 40, 40 },   // 5 → 6 ~ 9 → 10
                { 10, 9604, 534, 40, 40 }, { 10, 9981, 552, 41, 40 }, { 10, 10370, 574, 42, 40 }, { 10, 10785, 596, 45, 40 }, { 10, 10826, 620, 46, 40 },   // 10 → 11 ~ 14 → 15
                { 6, 10826, 580, 46, 50 }, { 6, 11257, 602, 48, 50 }, { 6, 11701, 624, 51, 50 }, { 6, 12167, 648, 53, 50 }, { 6, 12267, 672, 54, 50 },   // 15 → 16 ~ 19 → 20
                { 3, 12267, 630, 54, 50 }, { 3, 12757, 652, 57, 50 }, { 3, 13258, 676, 60, 50 }, { 3, 13780, 700, 64, 50 }, { 3, 14325, 726, 67, 50 },   // 20 → 21 ~ 24 → 25
            } },   // 완갑 끝
        } };   // 75줄

        constexpr double GOLD_UNIT{ 1.0 };               // 골드 1 = 1골드
        constexpr double AMOUNT_TOLERANCE{ 1e-6 };       // 수량 · 골드 비교 오차
        constexpr double THIRTY_PERCENT_TRIES{ 3.1988213 }; // 30% 단계 기대 시도 (장인의 기운 = 확률 × 0.465 누적으로 따로 계산)
        constexpr int FIRST_TARGET{ 1 };                 // 0 → 1 목표 단계

        // 두 값이 오차 안인지
        [[nodiscard]] bool IsNearAmount(double actual, double expected) noexcept   // 오차 비교
        {
            return std::abs(actual - expected) < AMOUNT_TOLERANCE;   // 오차 안
        }

        // 재료 → 배열 번호
        [[nodiscard]] constexpr std::size_t ToMaterial(Refine::RefineMaterial material) noexcept   // 재료 번호
        {
            return Refine::ToIndex(material);   // 제품과 같은 번호
        }

        // 지정한 슬롯들을 0 → target으로 올리는 요청 (나머지는 0 → 0)
        [[nodiscard]] Models::RefineRequest MakeRefineRequest(std::initializer_list<Models::RefineSlot> slots, int target)   // 시험 요청 만들기
        {
            Models::RefineRequest request;   // 빈 입력
            for (const Models::RefineSlot slot : slots) request.m_slots[static_cast<std::size_t>(slot)].m_target = target;   // 목표 지정
            return request;                  // 요청
        }

        // 검사용 임시 저장 파일 (만들 때 새 폴더, 사라질 때 통째로 지움 → 사용자 데이터 폴더는 읽지도 쓰지도 않음)
        class TempRefineFile   // 임시 저장 파일 (RAII)
        {
        public:   // 공개 영역
            TempRefineFile()   // 폴더 만들기
                : m_folder{ std::filesystem::temp_directory_path() / std::format("loa_refine_test_{}", std::chrono::steady_clock::now().time_since_epoch().count()) }   // 겹치지 않는 이름
            {
                if (!m_folder.is_absolute() || !std::filesystem::create_directory(m_folder)) throw std::runtime_error{ "임시 폴더를 만들지 못했어요" };   // 상대 경로 방지
            }
            ~TempRefineFile()   // 폴더 지우기
            {
                std::error_code errorCode;                          // 지우기 실패는 무시
                std::filesystem::remove_all(m_folder, errorCode);   // 이 검사가 만든 폴더만 지움
            }
            TempRefineFile(const TempRefineFile&) = delete;              // 복사 금지
            TempRefineFile& operator=(const TempRefineFile&) = delete;   // 복사 대입 금지

            [[nodiscard]] std::filesystem::path GetPath() const { return m_folder / "RefineSimulatorData.json"; }   // 저장 파일 경로
            [[nodiscard]] std::string GetName() const   // 저장소에 넘기는 전체 경로 (UTF-8)
            {
                const std::u8string text{ GetPath().u8string() };     // UTF-8 경로
                return std::string{ text.begin(), text.end() };       // char 문자열로
            }

        private:   // 내부 영역
            std::filesystem::path m_folder;   // 임시 폴더
        };

        // 저장 파일 검사 (임시 폴더에서만)
        void CheckRefineStore(Reporter& reporter)   // 저장 검사
        {
            constexpr int EDIT_STAGE{ 20 };               // 고치는 단계 (20 → 21)
            constexpr double EDIT_GOLD{ 9000.0 };         // 고친 골드
            constexpr double GOLD_HOLDING{ 50000.0 };     // 골드 보유
            constexpr std::size_t KEPT_COSTS{ 1 };        // 예전 파일의 Costs 줄 수
            try   // 저장 실패 기록
            {
                const TempRefineFile file;   // 임시 저장 파일
                std::ofstream{ file.GetPath(), std::ios::binary } << R"({"SlotRefine":{"Costs":[{"Kind":"무기","Band":0,"Gold":100}]}})";   // 예전 구간별 비용 파일

                const auto readRoot{ [&file]() {   // 저장 파일 다시 읽기
                    std::ifstream in{ file.GetPath(), std::ios::binary };   // 바이트 그대로
                    std::string content{ std::istreambuf_iterator<char>{ in }, std::istreambuf_iterator<char>{} };   // 내용
                    if (content.starts_with("\xEF\xBB\xBF")) content.erase(0, std::string_view{ "\xEF\xBB\xBF" }.size());   // BOM 제거
                    return Services::ParseJSONText(content); } };   // JSON

                Services::MarketRefineSimulationService old{ file.GetName() };   // 예전 파일 읽기
                reporter.Check(old.GetCostTable() == Models::RefineCostTable{}, "재련 저장 · 예전 Costs 파일은 기본 비용");   // 결과
                old.SetAttemptCost(Refine::EquipmentKind::KIND_WEAPON, EDIT_STAGE, Models::RefineCostField::FIELD_GOLD, EDIT_GOLD);   // 한 칸 고침
                old.SetHolding(Refine::RefineMaterial::MATERIAL_GOLD, GOLD_HOLDING);   // 골드 보유
                old.Save();   // 저장
                const Services::JSONValue saved{ readRoot() };   // 저장 글자
                reporter.Check(saved.FindMember("SlotRefine").FindMember("Costs").GetItems().size() == KEPT_COSTS, "재련 저장 · 다시 저장해도 예전 Costs 유지");   // 결과

                Services::MarketRefineSimulationService again{ file.GetName() };   // 다시 읽기
                const Models::RefineCostOverride& cell{ again.GetCostTable()[Refine::ToKindIndex(Refine::EquipmentKind::KIND_WEAPON)][Refine::ToStageIndex(EDIT_STAGE)] };   // 고친 칸
                reporter.Check(cell.m_amounts[static_cast<std::size_t>(Models::RefineCostField::FIELD_GOLD)] == EDIT_GOLD, "재련 저장 · 고친 1회 비용 저장 → 읽기");   // 결과
                reporter.Check(again.GetHoldings()[ToMaterial(Refine::RefineMaterial::MATERIAL_GOLD)] == GOLD_HOLDING, "재련 저장 · 골드 보유 저장 → 읽기");   // 결과
                again.SetAttemptCost(Refine::EquipmentKind::KIND_WEAPON, EDIT_STAGE, Models::RefineCostField::FIELD_GOLD, std::nullopt);   // 비움
                again.Save();   // 저장
                const Services::JSONValue cleared{ readRoot() };   // 비운 뒤 글자
                const Services::JSONValue& costs{ cleared.FindMember("SlotRefine").FindMember("StageCosts") };   // 고친 비용 목록
                reporter.Check(costs.GetType() == Services::JSONType::ARRAY_VALUE && costs.GetItems().empty(), "재련 저장 · 비운 칸은 StageCosts에서 빠짐");   // 결과
            }
            catch (const std::exception& error) { reporter.Check(false, "재련 저장 파일", error.what()); }   // 실패 기록
        }
    }

    // 2부 귀속재료 (12/23): 재료 키 표 · 옛 키 보존 · 시세 요청 수
    void CheckMaterialsSecondUpdate(Reporter& reporter)
    {
        constexpr std::size_t EXPECTED_COLUMNS{ 8 };           // 구분 + 재료 7
        constexpr double LEGACY_DEST_AMOUNT{ 100.0 };          // 옛 파일의 Dest 수량
        constexpr double SHARD_AMOUNT{ 7.0 };                  // Shard 수량
        constexpr int EXPECTED_REQUESTS{ 14 };                 // 확인된 재료 7종 × (검색 1 + 통계 1)
        const bool isColumns{ Core::APPConstants::MAT_COLUMN_COUNT == EXPECTED_COLUMNS && Core::APPConstants::MAT_KEYS.size() == EXPECTED_COLUMNS
            && Core::APPConstants::MAT_KEYS[1] == "LifeDest" && Core::APPConstants::MAT_KEYS[5] == "Needle"
            && Core::APPConstants::MAT_KEYS[6] == "AccCore" && Core::APPConstants::MAT_KEYS[7] == "RelicCore"
            && !std::ranges::contains(Core::APPConstants::MAT_KEYS, std::string_view{ "Shard" }) };   // 열 8개 (운파 열 없음)
        const bool isLegacyKeys{ Core::APPConstants::LEGACY_MAT_COUNT == Core::APPConstants::LEGACY_MAT_KEYS.size() && std::ranges::contains(Core::APPConstants::LEGACY_MAT_KEYS, std::string_view{ "Dest" })
            && std::ranges::contains(Core::APPConstants::LEGACY_MAT_KEYS, std::string_view{ "Yong" })
            && std::ranges::contains(Core::APPConstants::LEGACY_MAT_KEYS, std::string_view{ "Shard" }) };   // 옛 7키 보존 목록 (Shard 포함)
        reporter.Check(isColumns && isLegacyKeys, "2부 재료 키 (열 8개 · LifeDest ... RelicCore · 옛 7키(Shard 포함) 보존 목록)");

        // 옛 재료 키 JSON ("Yong": null 포함)은 읽힘
        bool isParsed{};   // 해석 성공 여부
        try
        {
            const Services::JSONValue root{ Services::ParseJSONText(R"({"Dest":{"TopQty":100},"Yong":null,"Shard":{"TopQty":7}})") };   // 옛 재료 묶음
            isParsed = root.GetType() == Services::JSONType::OBJECT_VALUE && root.FindMember("Dest").FindMember("TopQty").GetNumber() == LEGACY_DEST_AMOUNT
                && root.FindMember("Yong").GetType() == Services::JSONType::NULL_VALUE;   // 값 확인
        }
        catch (const std::exception&)
        {
            isParsed = false;   // 해석 실패
        }

        // 옛 키 보존: Dest 100 · Shard 7을 넣어도 새 키(LifeDest 0)가 생기고 옛 키(Dest 100)가 남음
        Models::Character character;   // 새 캐릭터
        std::unordered_map<std::string, Models::ItemData> materials;   // 옛 파일에서 읽은 재료 (Yong 없음)
        Models::ItemData destItem;     // Dest 100
        destItem.SetTopQty(LEGACY_DEST_AMOUNT);
        Models::ItemData shardItem;    // Shard 7
        shardItem.SetTopQty(SHARD_AMOUNT);
        materials.emplace("Dest", destItem);
        materials.emplace("Shard", shardItem);
        character.SetMaterials(std::move(materials));   // 빠진 키는 채워짐
        const bool isKept{ character.GetMaterial("LifeDest").GetTopQty() == 0.0 && character.GetMaterial("Dest").GetTopQty() == LEGACY_DEST_AMOUNT
            && character.GetMaterial("Yong").GetTopQty() == 0.0 && character.GetMaterial("Shard").GetTopQty() == SHARD_AMOUNT };   // 보존
        reporter.Check(isParsed && isKept, "옛 재료 키 JSON 읽기 · 보존 (Dest 100 유지 · LifeDest 0 · Yong null 허용)", std::format("{} · {}", isParsed, isKept));

        // MAT_KEYS · LEGACY_MAT_KEYS 전부 읽기 예외 없음 (새 캐릭터 · 옛 파일에서 읽은 캐릭터 둘 다)
        bool isReadable{ true };   // 예외 없음
        try
        {
            const Models::Character freshCharacter;   // 새 캐릭터
            for (const std::string_view key : Core::APPConstants::MAT_KEYS)
            {
                if (key.empty()) continue;   // 구분 열
                static_cast<void>(freshCharacter.GetMaterial(key));       // 새 캐릭터
                static_cast<void>(character.GetMaterial(key));            // 옛 파일 캐릭터
            }
            for (const std::string_view key : Core::APPConstants::LEGACY_MAT_KEYS)
            {
                static_cast<void>(freshCharacter.GetMaterial(key));       // 새 캐릭터
                static_cast<void>(character.GetMaterial(key));            // 옛 파일 캐릭터
            }
        }
        catch (const std::exception&)
        {
            isReadable = false;   // 키가 빠져 있음
        }
        reporter.Check(isReadable, "재료 키 전부 GetMaterial 읽기 예외 없음 (MAT_KEYS · LEGACY_MAT_KEYS)");

        // 시세 요청 수: 이름이 확인된 재료만 조회
        MemoryRepository repository;   // 메모리 저장소
        const Services::AssetCalculationService service{ repository };   // 재료 자산 서비스
        reporter.Check(service.GetRequestCount() == EXPECTED_REQUESTS, "재료 시세 요청 수 (확인된 재료 7종 = 14)", std::format("{}", service.GetRequestCount()));
    }

    // 강화책 (12/23): 위대한 불씨 · 바늘만 남기고 정확한 이름 먼저 정렬
    void CheckRefineBookSecondUpdate(Reporter& reporter)
    {
        constexpr std::size_t EXPECTED_QUOTES{ 3 };   // 야금술 빼고 3개
        Services::MarketRefineBookPriceService service;   // 강화책 시세 서비스
        std::vector<Models::MarketItem> items;            // 거래소 응답 (메모리)
        for (const std::string_view name : { "야금술 : 업화 [15-18]", "위대한 바늘", "위대한 불씨 (귀속)", "위대한 불씨" })
        {
            Models::MarketItem item;
            item.m_name = std::string{ name };   // 이름
            items.push_back(std::move(item));
        }
        service.ApplyQuotes(std::move(items));   // 정리
        const auto& quotes{ service.GetQuotes() };   // 결과
        const bool isSorted{ quotes.size() == EXPECTED_QUOTES && quotes[0].m_item.m_name == "위대한 불씨" && quotes[1].m_item.m_name == "위대한 불씨 (귀속)"
            && quotes[2].m_item.m_name == "위대한 바늘" };   // 불씨 → 불씨(귀속) → 바늘
        reporter.Check(isSorted, "강화책 정렬 (야금술 버림 · 불씨 → 불씨(귀속) → 바늘)", std::format("{}개", quotes.size()));
    }

    // 4. 자산 계산: 재료 7종만 · 묶음 아님 · 한 재료 실패는 나머지 반영 · API 오류는 위로
    void CheckAssetFetch(Reporter& reporter)
    {
        constexpr int EXPECTED_REQUESTS{ 14 };               // 재료 7종 × 2
        constexpr std::size_t EXPECTED_CALLS{ 7 };           // GetPrice 호출 수
        constexpr std::size_t EXPECTED_KEYS_AFTER_FAIL{ 6 }; // 하나 실패 뒤 반영된 재료 수
        constexpr std::string_view SHARD_NAME{ "운명의 파편 주머니" };   // 거래소에 없는 재료
        const std::array<std::string_view, EXPECTED_CALLS> expectedNames{ "생명의 파괴석", "생명의 수호석", "루멘테르 융화 재료", "위대한 불씨", "위대한 바늘", "장신구 마력핵", "보구 마력핵" };   // 조회해야 할 이름

        MemoryRepository repository;                                       // 메모리 저장소
        Services::AssetCalculationService service{ repository };           // 자산 서비스
        FakeMarketAPI api;                                                 // 가짜 API
        service.FetchMarketPrices(api);                                    // 시세 갱신
        bool isNames{ api.m_priceCalls.size() == EXPECTED_CALLS };         // 호출 7번
        bool isNoBundle{ true };                                           // 묶음 아님
        bool isNoShard{ true };                                            // 파편 주머니 호출 없음
        for (const FakeMarketAPI::PriceCall& call : api.m_priceCalls)      // 호출마다
        {
            isNames = isNames && std::ranges::contains(expectedNames, std::string_view{ call.m_name });   // 기대 이름 안
            isNoBundle = isNoBundle && !call.m_isBundle;                   // 묶음 false
            isNoShard = isNoShard && call.m_name != SHARD_NAME && !call.m_isShard;   // 파편 주머니 아님
        }
        reporter.Check(service.GetRequestCount() == EXPECTED_REQUESTS && isNames && isNoBundle && isNoShard, "2부 자산 계산 · 요청 수 14 · 재료 7종만 · 묶음 아님 · 파편 주머니 호출 없음",
            std::format("요청 수 {} · 호출 {}번", service.GetRequestCount(), api.m_priceCalls.size()));   // 결과

        // 한 재료가 runtime_error → 나머지 6개 반영
        MemoryRepository failRepository;                                   // 메모리 저장소
        Services::AssetCalculationService failService{ failRepository };   // 자산 서비스
        FakeMarketAPI failApi;                                             // 가짜 API
        failApi.m_runtimeFailName = "위대한 불씨";                          // 이 재료만 실패
        failService.FetchMarketPrices(failApi);                            // 시세 갱신 (예외 없이 끝나야 함)
        const auto topPrices{ failService.GetTopPrices() };                // 반영된 단가
        reporter.Check(topPrices.size() == EXPECTED_KEYS_AFTER_FAIL && !topPrices.contains("Ember") && topPrices.contains("Needle"), "2부 자산 계산 · 한 재료 시세 없음이어도 나머지 6개 반영", std::format("{}개", topPrices.size()));   // 결과

        // APIRequestException은 위로 전달
        MemoryRepository throwRepository;                                  // 메모리 저장소
        Services::AssetCalculationService throwService{ throwRepository }; // 자산 서비스
        FakeMarketAPI throwApi;                                            // 가짜 API
        throwApi.m_requestFailName = "생명의 수호석";                       // 이 재료에서 요청 오류
        bool isPropagated{};                                               // 위로 전달됐는지
        try { throwService.FetchMarketPrices(throwApi); }                  // 시세 갱신
        catch (const APIRequestException&) { isPropagated = true; }        // 기대한 오류
        reporter.Check(isPropagated && !throwService.HasPrices(), "2부 자산 계산 · APIRequestException은 위로 전달 (부분 반영 없음)", std::format("{}", isPropagated));   // 결과
    }

    // ===== 재련 시뮬레이터 2부 슬롯 재련 (확률표 · 장인의 기운 · 몬테카를로 · 시세 5종) =====
    void CheckRefineTables(Reporter& reporter)
    {
        // 확률표: 종류마다 25단계 (% → 만분율), 범위 밖 0, 선택 재료 2배
        constexpr int PERCENT_TO_RATE{ 100 };     // % → 만분율
        constexpr int SUPPORT_FACTOR{ 2 };        // 선택 재료 배수
        constexpr int OUT_OF_RANGE_HIGH{ 25 };    // 범위 밖 (시작 단계로는 불가)
        constexpr int OUT_OF_RANGE_LOW{ -1 };     // 범위 밖
        int wrongRates{};    // 틀린 확률 수
        int wrongRows{};     // 틀린 표 줄 수
        bool isOutside{ true };   // 범위 밖은 0
        for (std::size_t kindIndex{}; kindIndex < KIND_ROW_COUNT; ++kindIndex)   // 종류마다
        {
            const Refine::EquipmentKind kind{ static_cast<Refine::EquipmentKind>(kindIndex) };   // 종류
            for (std::size_t index{}; index < STAGE_ROW_COUNT; ++index)   // 단계마다
            {
                const int stage{ static_cast<int>(index) };                  // 시작 단계
                const StageRow& row{ EXPECTED_ROWS[kindIndex][index] };      // 기대 줄
                if (Refine::GetSuccessRate(kind, stage, false) != row.m_percent * PERCENT_TO_RATE   // 확률 비교
                    || Refine::GetSuccessRate(kind, stage, true) != row.m_percent * PERCENT_TO_RATE * SUPPORT_FACTOR) ++wrongRates;   // 확률 다름
                const std::optional<Refine::StageInfo> info{ Refine::FindStageInfo(kind, stage) };   // 제품 표
                if (!info.has_value() || info->m_baseRate != row.m_percent * PERCENT_TO_RATE || info->m_gold != row.m_gold || info->m_stone != row.m_stone   // 표 줄 비교
                    || info->m_fusion != row.m_fusion || info->m_supportCount != row.m_support) ++wrongRows;   // 표 줄 다름
            }
            isOutside = isOutside && Refine::GetSuccessRate(kind, OUT_OF_RANGE_HIGH, false) == 0 && Refine::GetSuccessRate(kind, OUT_OF_RANGE_LOW, true) == 0   // 확률 0
                && !Refine::FindStageInfo(kind, OUT_OF_RANGE_HIGH).has_value() && !Refine::FindStageInfo(kind, OUT_OF_RANGE_LOW).has_value();   // 25 · -1
        }
        reporter.Check(wrongRates == 0 && isOutside, "재련 확률표 (방어구 · 무기 · 완갑 25단계 · 선택 재료 2배 · 25 · -1은 0)", std::format("틀림 {} · 범위 밖 {}", wrongRates, isOutside));   // 결과
        reporter.Check(wrongRows == 0, "재련 1회 시도 표 75줄 (확률 · 골드 · 강화석 · 융화 재료 · 선택 재료)", std::format("틀림 {}", wrongRows));   // 결과

        // 장기백 · 기대 시도 (실패 누적 = 확률 × 0.465로 따로 계산한 값)
        struct TryCase
        {
            int m_rate;           // 성공 확률 (만분율)
            int m_maxTries;       // 기대 장기백
            double m_expected;    // 기대 시도 수
        };
        constexpr std::size_t TRY_CASE_COUNT{ 8 };   // 확률 종류 수
        constexpr double TRY_TOLERANCE{ 0.001 };     // 허용 오차
        constexpr std::array<TryCase, TRY_CASE_COUNT> TRY_CASES{ { { 100, 217, 88.7063 }, { 200, 109, 44.4714 }, { 300, 73, 29.7258 }, { 600, 37, 14.9779 },   // 만분율 · 장기백 · 기대 시도
            { 800, 28, 11.2895 }, { 1000, 23, 9.1137 }, { 2000, 12, 4.6564 }, { 3000, 9, 3.1988 } } };   // 만분율 · 장기백 · 기대 시도
        std::string tryFailures;   // 틀린 것
        for (const TryCase& testCase : TRY_CASES)   // 확률마다
        {
            const int maxTries{ Services::RefineCalculator::CalculateMaxTries(testCase.m_rate) };                    // 장기백
            const double expected{ Services::RefineCalculator::CalculateExpectedTries(testCase.m_rate) };            // 기대 시도
            if (maxTries != testCase.m_maxTries || std::abs(expected - testCase.m_expected) > TRY_TOLERANCE)   // 다름
            {
                tryFailures += std::format(" [{}: 장기백 {} (정답 {}) · 기대 {:.4f} (정답 {})]", testCase.m_rate, maxTries, testCase.m_maxTries, expected, testCase.m_expected);   // 기록
            }
        }
        reporter.Check(tryFailures.empty(), "재련 장기백 · 기대 시도 (1% ~ 30%)", tryFailures);   // 결과

        // 한 슬롯 0 → 25 · 선택 재료 없음
        struct FullCase { Models::RefineSlot m_slot; std::string_view m_name; double m_expected; int m_maxTries; };   // 슬롯별 기대값
        constexpr std::array<FullCase, KIND_ROW_COUNT> FULL_CASES{ { { Models::RefineSlot::SLOT_HELMET, "방어구", 466.769, 1156 },   // 방어구
            { Models::RefineSlot::SLOT_WEAPON, "무기", 466.769, 1156 }, { Models::RefineSlot::SLOT_VAMBRACE, "완갑", 308.363, 770 } } };   // 방어구 · 무기 · 완갑
        constexpr double FULL_TOLERANCE{ 0.001 };            // 허용 오차
        const Models::RefineCostTable emptyCosts{};          // 빈 비용표 = 기본값
        const Models::RefinePrices noPrices{};               // 시세 없음
        const Models::MaterialAmounts noHoldings{};          // 보유 없음
        for (const FullCase& testCase : FULL_CASES)          // 종류마다
        {
            const Models::RefineResult result{ Services::RefineCalculator::Calculate(MakeRefineRequest({ testCase.m_slot }, Refine::MAX_STAGE), emptyCosts, noPrices, noHoldings) };   // 계산
            const Models::RefineSlotResult& slot{ result.m_slots[static_cast<std::size_t>(testCase.m_slot)] };   // 슬롯 결과
            reporter.Check(result.m_failure == Models::RefineFailure::FAILURE_NONE && std::abs(slot.m_expectedTries - testCase.m_expected) <= FULL_TOLERANCE && slot.m_maxTries == testCase.m_maxTries,   // 실패 · 기대 시도 · 장기백
                std::format("재련 {} 0 → 25 (기대 시도 {:.3f} · 장기백 합 {})", testCase.m_name, testCase.m_expected, testCase.m_maxTries),   // 검사 이름
                std::format("기대 {:.3f} · 장기백 {}", slot.m_expectedTries, slot.m_maxTries));   // 결과
        }

        // 빈 비용표 = 기본값: 무기 0 → 25 재료 = Σ(표의 1회 수량 × 그 단계 기대 시도)
        const Models::RefineRequest request{ MakeRefineRequest({ Models::RefineSlot::SLOT_WEAPON }, Refine::MAX_STAGE) };   // 무기 0 → 25
        const Models::RefineResult full{ Services::RefineCalculator::Calculate(request, emptyCosts, noPrices, noHoldings) };   // 계산
        double goldSum{};     // 기대 골드
        double stoneSum{};    // 기대 강화석
        double fusionSum{};   // 기대 융화 재료
        for (const StageRow& row : EXPECTED_ROWS[Refine::ToKindIndex(Refine::EquipmentKind::KIND_WEAPON)])   // 단계마다
        {
            const double tries{ Services::RefineCalculator::CalculateExpectedTries(row.m_percent * PERCENT_TO_RATE) };   // 기대 시도
            goldSum += row.m_gold * tries;       // 골드
            stoneSum += row.m_stone * tries;     // 강화석
            fusionSum += row.m_fusion * tries;   // 융화 재료
        }
        reporter.Check(IsNearAmount(full.m_materials[ToMaterial(Refine::RefineMaterial::MATERIAL_GOLD)], goldSum)   // 골드
            && IsNearAmount(full.m_materials[ToMaterial(Refine::RefineMaterial::MATERIAL_LIFE_DESTRUCTION)], stoneSum)   // 강화석
            && IsNearAmount(full.m_materials[ToMaterial(Refine::RefineMaterial::MATERIAL_LUMENTER_FUSION)], fusionSum)   // 융화 재료
            && IsNearAmount(full.m_totalCost, goldSum) && full.m_isPriceMissing && full.m_distribution.m_meanTries > 0.0,   // 총액 · 시세 없음 · 분포
            "재련 빈 비용표 = 기본값 (무기 0 → 25 기대 골드 · 재료 = 표 × 기대 시도 · 시세 없음 표시)", std::format("골드 {:.0f} · 기대 {:.0f}", full.m_totalCost, goldSum));   // 결과

        // 비용 고치기: 무기 0 → 1 골드 100 → 기대 골드 = 100 × 3.1988
        constexpr double ONE_STAGE_GOLD{ 100.0 };        // 고친 1회 골드
        constexpr double ONE_STAGE_TOLERANCE{ 0.01 };    // 허용 오차
        Models::RefineCostTable costs{};                 // 비용표
        costs[Refine::ToKindIndex(Refine::EquipmentKind::KIND_WEAPON)][0].m_amounts[static_cast<std::size_t>(Models::RefineCostField::FIELD_GOLD)] = ONE_STAGE_GOLD;   // 0 → 1 골드
        const Models::RefineResult oneResult{ Services::RefineCalculator::Calculate(MakeRefineRequest({ Models::RefineSlot::SLOT_WEAPON }, FIRST_TARGET), costs, noPrices, noHoldings) };   // 계산
        reporter.Check(std::abs(oneResult.m_totalCost - ONE_STAGE_GOLD * THIRTY_PERCENT_TRIES) <= ONE_STAGE_TOLERANCE, "재련 비용 고치기 (무기 0 → 1 골드 100 → 기대 골드 319.88)", std::format("{:.3f}", oneResult.m_totalCost));   // 결과

        // 실패 이유
        Models::RefineRequest regression;   // 목표 < 현재
        Models::RefineSlotSetting& regressionSlot{ regression.m_slots[static_cast<std::size_t>(Models::RefineSlot::SLOT_WEAPON)] };   // 무기 슬롯
        regressionSlot.m_start = 5;    // 현재 5
        regressionSlot.m_target = 3;   // 목표 3
        Models::RefineRequest noSlot;       // 선택한 슬롯 없음
        for (Models::RefineSlotSetting& slot : noSlot.m_slots) { slot.m_isSelected = false; slot.m_target = 1; }   // 전부 선택 해제
        const Models::RefineRequest sameStage;   // 모두 목표 = 현재 (0 = 0)
        const bool isFailureOk{ Services::RefineCalculator::Calculate(regression, emptyCosts, noPrices, noHoldings).m_failure == Models::RefineFailure::FAILURE_REGRESSION
            && Services::RefineCalculator::Calculate(noSlot, emptyCosts, noPrices, noHoldings).m_failure == Models::RefineFailure::FAILURE_NO_SLOT
            && Services::RefineCalculator::Calculate(sameStage, emptyCosts, noPrices, noHoldings).m_failure == Models::RefineFailure::FAILURE_NO_SLOT };   // 세 경우
        reporter.Check(isFailureOk, "재련 계산 실패 이유 (목표 < 현재 = 되돌림 · 포함 슬롯 없음 · 목표 = 현재 = 슬롯 없음)");   // 결과

        // 고정 시드: 같은 입력은 같은 분포 · 10% ≤ 중앙 ≤ 90% ≤ 장기백 합
        const Models::RefineResult again{ Services::RefineCalculator::Calculate(request, emptyCosts, noPrices, noHoldings) };   // 같은 입력 다시
        const Models::RefineDistribution& first{ full.m_distribution };   // 첫 결과
        const Models::RefineDistribution& second{ again.m_distribution }; // 두 번째 결과
        const bool isSame{ first.m_meanTries == second.m_meanTries && first.m_luckyTries == second.m_luckyTries && first.m_medianTries == second.m_medianTries && first.m_unluckyTries == second.m_unluckyTries };   // 같은 분포
        const bool isOrdered{ first.m_luckyTries <= first.m_medianTries && first.m_medianTries <= first.m_unluckyTries && first.m_unluckyTries <= full.m_maxTries };   // 순서
        reporter.Check(isSame && isOrdered, "재련 몬테카를로 (같은 입력 = 같은 분포 · 10% ≤ 중앙 ≤ 90% ≤ 장기백 합)",
            std::format("{} · {} · {} · 장기백 {}", first.m_luckyTries, first.m_medianTries, first.m_unluckyTries, full.m_maxTries));   // 결과

        // 시세 갱신 1회 = GetPrice 5번 (골드 제외, 가짜 API)
        constexpr std::size_t EXPECTED_PRICE_CALLS{ 5 };   // 재료 5종
        const TempRefineFile priceFile;                           // 사용자 파일을 읽지 않는 임시 경로
        const Services::MarketRefineSimulationService service{ priceFile.GetName() };   // 재련 시뮬레이터 모델 (저장 안 함)
        FakeMarketAPI api;                                        // 가짜 API
        const auto quotes{ service.FetchPrices(api) };            // 시세 갱신
        reporter.Check(api.m_priceCalls.size() == EXPECTED_PRICE_CALLS && quotes.size() == EXPECTED_PRICE_CALLS, "재련 시세 갱신 1회 = GetPrice 5번 (골드 제외)", std::format("{}번 · 시세 {}건", api.m_priceCalls.size(), quotes.size()));   // 결과
    }

    // ===== 귀속 재료 · 보유 (필요 − 보유만 비용, 거래 재료는 전부 비용) =====
    void CheckRefineHoldings(Reporter& reporter)   // 귀속 검사 본체
    {
        using Material = Refine::RefineMaterial;   // 재료 이름 줄임
        constexpr double STONE_PRICE{ 10.0 };       // 강화석 단가
        constexpr double FUSION_PRICE{ 100.0 };     // 융화 재료 단가
        constexpr double PLENTY{ 1'000'000.0 };     // 넉넉한 보유
        constexpr double PART_STONE{ 100.0 };       // 일부만 있는 강화석
        constexpr double PART_GOLD{ 1000.0 };       // 일부만 있는 골드
        constexpr double SHARED_STONE{ 1000.0 };    // 두 슬롯이 나눠 쓰는 수호석
        const std::size_t gold{ ToMaterial(Material::MATERIAL_GOLD) };                 // 골드 번호
        const std::size_t stone{ ToMaterial(Material::MATERIAL_LIFE_DESTRUCTION) };    // 파괴석 번호
        const std::size_t guardian{ ToMaterial(Material::MATERIAL_LIFE_GUARDIAN) };    // 수호석 번호
        const std::size_t fusion{ ToMaterial(Material::MATERIAL_LUMENTER_FUSION) };    // 융화 재료 번호
        const Models::RefineCostTable emptyCosts{};   // 기본 비용
        const Models::RefineRequest request{ MakeRefineRequest({ Models::RefineSlot::SLOT_WEAPON }, FIRST_TARGET) };   // 무기 0 → 1
        const StageRow& row{ EXPECTED_ROWS[Refine::ToKindIndex(Refine::EquipmentKind::KIND_WEAPON)][0] };   // 1회 수량
        const double needGold{ row.m_gold * THIRTY_PERCENT_TRIES };       // 기대 골드
        const double needStone{ row.m_stone * THIRTY_PERCENT_TRIES };     // 기대 파괴석
        const double needFusion{ row.m_fusion * THIRTY_PERCENT_TRIES };   // 기대 융화 재료
        const double fullCost{ needGold + needStone * STONE_PRICE + needFusion * FUSION_PRICE };   // 전부 살 때
        constexpr double COST_TOLERANCE{ 0.5 };       // 기대 시도 반올림에 따른 골드 오차
        const auto isCost{ [](double actual, double expected) { return std::abs(actual - expected) < COST_TOLERANCE; } };   // 골드 비교

        Models::RefinePrices prices;                  // 시세
        prices.m_prices[gold] = GOLD_UNIT;            // 골드
        prices.m_prices[stone] = STONE_PRICE;         // 파괴석
        prices.m_prices[fusion] = FUSION_PRICE;       // 융화 재료
        Models::RefinePrices bound{ prices };         // 셋 다 귀속
        bound.m_isBound[gold] = bound.m_isBound[stone] = bound.m_isBound[fusion] = true;   // 귀속 표시
        const auto calculate{ [&emptyCosts, &request](const Models::RefinePrices& usedPrices, const Models::MaterialAmounts& holdings) {   // 계산 도우미
            return Services::RefineCalculator::Calculate(request, emptyCosts, usedPrices, holdings); } };   // 계산

        Models::MaterialAmounts plenty{};             // 넉넉한 보유
        plenty[gold] = plenty[stone] = plenty[fusion] = PLENTY;   // 셋 다
        const Models::RefineResult enough{ calculate(bound, plenty) };   // 귀속 · 충분
        reporter.Check(enough.m_totalCost == 0.0 && isCost(enough.m_holdingSavings, fullCost), "재련 귀속 · 보유가 충분하면 0골드",   // 총액 0 · 절약액
            std::format("총 {:.1f} · 절약 {:.1f}", enough.m_totalCost, enough.m_holdingSavings));   // 결과

        Models::MaterialAmounts part{};               // 파괴석 일부만
        part[stone] = PART_STONE;                     // 100개
        const Models::RefineResult shortage{ calculate(bound, part) };   // 귀속 · 부족
        reporter.Check(isCost(shortage.m_totalCost, fullCost - PART_STONE * STONE_PRICE) && IsNearAmount(shortage.m_usedHoldings[stone], PART_STONE),   // 부족분 비용
            "재련 귀속 · 부족하면 부족분만 비용", std::format("총 {:.1f} · 기대 {:.1f}", shortage.m_totalCost, fullCost - PART_STONE * STONE_PRICE));   // 결과

        const Models::RefineResult none{ calculate(bound, Models::MaterialAmounts{}) };   // 귀속 · 보유 0
        reporter.Check(isCost(none.m_totalCost, fullCost) && none.m_holdingSavings == 0.0, "재련 귀속 · 보유 0이면 전량 비용", std::format("{:.1f}", none.m_totalCost));   // 결과

        const Models::RefineResult trade{ calculate(prices, plenty) };   // 거래 · 보유 많음
        reporter.Check(isCost(trade.m_totalCost, fullCost) && trade.m_usedHoldings == Models::MaterialAmounts{}, "재련 거래 재료는 보유 무시", std::format("{:.1f}", trade.m_totalCost));   // 결과

        Models::MaterialAmounts purse{};              // 귀속 골드
        purse[gold] = PART_GOLD;                      // 1000골드
        const Models::RefineResult boundGold{ calculate(bound, purse) };   // 골드만 일부
        reporter.Check(isCost(boundGold.m_totalCost, fullCost - PART_GOLD) && IsNearAmount(boundGold.m_usedHoldings[gold], PART_GOLD), "재련 귀속 골드 1,000 → 총액에서 1,000 빠짐",   // 골드 차감
            std::format("{:.1f}", boundGold.m_totalCost));   // 결과

        // 두 슬롯(투구 · 견갑)이 보유를 나눠 씀 → 한 번만 뺌
        const StageRow& armor{ EXPECTED_ROWS[Refine::ToKindIndex(Refine::EquipmentKind::KIND_ARMOR)][0] };   // 방어구 1회 수량
        constexpr double SLOT_PAIR{ 2.0 };   // 같은 비용의 방어구 슬롯 수
        const double needGuardian{ SLOT_PAIR * armor.m_stone * THIRTY_PERCENT_TRIES };   // 두 슬롯 합
        Models::RefinePrices sharedPrices{ prices };        // 시세
        sharedPrices.m_prices[guardian] = STONE_PRICE;      // 수호석
        sharedPrices.m_isBound[guardian] = true;            // 귀속
        Models::MaterialAmounts stock{};                    // 보유
        stock[guardian] = SHARED_STONE;                     // 1000개
        const Models::RefineResult shared{ Services::RefineCalculator::Calculate(MakeRefineRequest({ Models::RefineSlot::SLOT_HELMET, Models::RefineSlot::SLOT_SHOULDER }, FIRST_TARGET), emptyCosts, sharedPrices, stock) };   // 계산
        const double sharedExpected{ SLOT_PAIR * (armor.m_gold + armor.m_fusion * FUSION_PRICE) * THIRTY_PERCENT_TRIES + (needGuardian - SHARED_STONE) * STONE_PRICE };   // 수호석은 한 번만 뺌
        reporter.Check(needGuardian > SHARED_STONE && isCost(shared.m_totalCost, sharedExpected) && IsNearAmount(shared.m_usedHoldings[guardian], SHARED_STONE),   // 한 번만 차감
            "재련 귀속 · 두 슬롯이 보유를 나눠 쓸 때 한 번만 뺌", std::format("총 {:.1f} · 기대 {:.1f}", shared.m_totalCost, sharedExpected));   // 결과

        // 총액 = 재료별 비용의 합
        double sum{};   // 재료별 (필요 − 보유) × 단가
        for (std::size_t index{}; index < Refine::MATERIAL_COUNT; ++index)   // 재료마다
        {
            sum += Services::RefineCalculator::GetPurchaseAmount(shortage.m_materials[index], part[index], bound.m_isBound[index]) * bound.m_prices[index];   // 재료 비용
        }
        reporter.Check(IsNearAmount(shortage.m_totalCost, sum), "재련 총액 = 재료별 비용의 합", std::format("{:.3f} · {:.3f}", shortage.m_totalCost, sum));   // 결과

        // 시세 0: 부족분이 있을 때만 표시
        Models::RefinePrices unpriced{ bound };   // 파괴석 시세 없음
        unpriced.m_prices[stone] = 0.0;           // 0
        const bool isShortMissing{ calculate(unpriced, part).m_isPriceMissing };     // 부족 → 표시
        const bool isCoveredMissing{ calculate(unpriced, plenty).m_isPriceMissing }; // 충분 → 표시 없음
        reporter.Check(isShortMissing && !isCoveredMissing, "재련 시세 0 · 부족분이 있으면 표시 · 보유로 채우면 표시 없음", std::format("{} · {}", isShortMissing, isCoveredMissing));   // 결과
    }

    // ===== 단계 하나 계산 · 고친 비용 칸 · 저장 파일 =====
    void CheckRefineStageStore(Reporter& reporter)   // 단계 · 저장 검사 본체
    {
        constexpr int STAGE{ 20 };                 // 20 → 21
        constexpr int BELOW_STAGE{ -1 };           // 범위 밖
        constexpr double SOME_PRICE{ 7.0 };        // 모든 재료 단가
        const Models::RefineCostTable emptyCosts{};   // 기본 비용
        Models::RefinePrices prices;                  // 시세
        prices.m_prices.fill(SOME_PRICE);             // 모두 같은 단가
        const Models::RefineSlot slot{ Models::RefineSlot::SLOT_WEAPON };   // 무기
        const bool isOutside{ !Services::RefineCalculator::CalculateStage(slot, BELOW_STAGE, false, emptyCosts, prices).has_value()   // -1
            && !Services::RefineCalculator::CalculateStage(slot, Refine::MAX_STAGE, false, emptyCosts, prices).has_value() };   // -1 · 25
        reporter.Check(isOutside, "재련 CalculateStage · 단계 -1 · 25는 nullopt");   // 결과

        Models::RefineRequest request{ MakeRefineRequest({ slot }, STAGE + 1) };   // 무기 20 → 21
        request.m_slots[static_cast<std::size_t>(slot)].m_start = STAGE;           // 현재 20
        request.m_slots[static_cast<std::size_t>(slot)].m_useSupport = true;       // 선택 재료
        const Models::RefineResult result{ Services::RefineCalculator::Calculate(request, emptyCosts, prices, Models::MaterialAmounts{}) };   // 전체 계산
        const std::optional<Models::RefineStageResult> stage{ Services::RefineCalculator::CalculateStage(slot, STAGE, true, emptyCosts, prices) };   // 단계 계산
        const Models::RefineSlotResult& slotResult{ result.m_slots[static_cast<std::size_t>(slot)] };   // 슬롯 결과
        reporter.Check(stage.has_value() && IsNearAmount(stage->m_expectedTries, slotResult.m_expectedTries) && stage->m_maxTries == slotResult.m_maxTries   // 시도 · 장기백
            && stage->m_expectedMaterials == slotResult.m_materials && IsNearAmount(stage->m_expectedCost, slotResult.m_expectedCost),   // 재료 · 골드
            "재련 CalculateStage = 한 단계 Calculate의 슬롯 값 (무기 20 → 21 · 선택 재료)");   // 결과

        // 고친 칸 (메모리에서만, 저장하지 않음): 값 → 있음 · 비움 → 없음 · 기본값 → 없음
        constexpr double CHANGED_GOLD{ 1234.0 };   // 고친 골드
        const TempRefineFile cellFile;                     // 사용자 파일을 읽지 않는 임시 경로
        Services::MarketRefineSimulationService service{ cellFile.GetName() };   // 모델 (저장 안 함)
        const auto cell{ [&service]() { return service.GetCostTable()[Refine::ToKindIndex(Refine::EquipmentKind::KIND_WEAPON)][Refine::ToStageIndex(STAGE)]   // 칸 읽기
            .m_amounts[static_cast<std::size_t>(Models::RefineCostField::FIELD_GOLD)]; } };   // 20 → 21 골드 칸
        const auto set{ [&service](std::optional<double> amount) { service.SetAttemptCost(Refine::EquipmentKind::KIND_WEAPON, STAGE, Models::RefineCostField::FIELD_GOLD, amount); } };   // 칸 고치기
        set(CHANGED_GOLD);   // 고침
        const bool isSet{ cell() == CHANGED_GOLD };   // 값 있음
        set(std::nullopt);   // 비움
        const bool isCleared{ !cell().has_value() };   // 없음
        set(CHANGED_GOLD);   // 다시 고침
        set(static_cast<double>(EXPECTED_ROWS[Refine::ToKindIndex(Refine::EquipmentKind::KIND_WEAPON)][STAGE].m_gold));   // 기본값 입력
        reporter.Check(isSet && isCleared && !cell().has_value(), "재련 1회 비용 칸 · 고침 · 비우거나 기본값이면 지움", std::format("{} · {}", isSet, isCleared));   // 결과

        CheckRefineStore(reporter);   // 저장 파일 (임시 폴더)
    }

    // 귀속재료 계산기: 재료 가치 = (상위 + 하위) × 단가 (불러올 때 합치는 함수는 파일 안 전용이라 직접 못 부름)
    void CheckMaterialValue(Reporter& reporter)
    {
        constexpr double TOP_AMOUNT{ 3.0 };          // 상위 수량
        constexpr double BOTTOM_AMOUNT{ 2.0 };       // 하위 수량
        constexpr double UNIT_PRICE{ 10.0 };         // 단가
        constexpr double EXPECTED_VALUE{ 50.0 };     // (3 + 2) × 10
        constexpr double HALF_TOP{ 1.0 };            // 소수 단가 확인용 상위 수량
        constexpr double HALF_BOTTOM{ 1.0 };         // 소수 단가 확인용 하위 수량
        constexpr double HALF_PRICE{ 10.5 };         // 소수 단가
        constexpr double HALF_EXPECTED{ 21.0 };      // floor((1 + 1) × 10.5), 따로 내림하면 20
        const std::string_view characterName{ "테스트" };   // 캐릭터 이름
        const auto valueOf{ [&characterName](double top, double bottom, double price)
        {
            MemoryRepository repository;                                      // 메모리 저장소
            Models::Character character;                                      // 캐릭터
            character.GetMaterial("LifeDest").SetTopQty(top);                 // 상위 수량
            character.GetMaterial("LifeDest").SetBottomQty(bottom);           // 하위 수량
            std::unordered_map<std::string, Models::Character> characters;    // 캐릭터 목록
            characters.emplace(std::string{ characterName }, std::move(character));   // 추가
            repository.GetData().SetCharacters(std::move(characters));        // 저장소에 넣음
            Services::AssetCalculationService service{ repository };          // 자산 서비스
            FakeMarketAPI api;                                                // 가짜 API
            api.m_price = price;                                              // 모든 재료 같은 단가
            service.FetchMarketPrices(api);                                   // 단가 갱신
            service.CalculateCharacterAssets(characterName);                  // 재료 가치 계산
            const Models::ItemData& item{ repository.GetData().FindCharacter(characterName)->GetMaterial("LifeDest") };   // 결과 재료
            return item.GetCalculatedTopValue() + item.GetCalculatedBotValue();   // 가치 합
        } };
        const double plainValue{ valueOf(TOP_AMOUNT, BOTTOM_AMOUNT, UNIT_PRICE) };         // 3 · 2 · 10
        const double halfValue{ valueOf(HALF_TOP, HALF_BOTTOM, HALF_PRICE) };              // 1 · 1 · 10.5
        reporter.Check(plainValue == EXPECTED_VALUE && halfValue == HALF_EXPECTED, "귀속재료 재료 가치 = (상위 + 하위) × 단가 (3 · 2 · 10 = 50 · 1 · 1 · 10.5 = 21)", std::format("{} · {}", plainValue, halfValue));   // 결과
    }
}
