module LostArkMultiTool.Core.SelfTest.Checks;  // 자체 검사 · 가디언 프론티어 보상 (보상표 · 계산)

import std;  // 표준 라이브러리
import LostArkMultiTool.Core.SelfTest.Support;  // 검사 공통 도구
import LostArkMultiTool.Models.FrontierRewardData;  // 보상표
import LostArkMultiTool.Core.FrontierRewardCalculator;  // 보상 계산
import LostArkMultiTool.Services.FrontierRewardStore;  // 입력 저장소

namespace LostArkMultiTool::Core::SelfTest  // 자체 검사 네임스페이스
{
    namespace  // 이 파일에서만 쓰는 상수 · 도우미
    {
        namespace Frontier = Models::FrontierRewardData;           // 보상표
        namespace Calculator = Core::FrontierRewardCalculator;     // 계산
        using Item = Frontier::RewardItem;                         // 품목
        using Grade = Frontier::EquipmentGrade;                    // 등급
        using Kind = Frontier::MaterialKind;                       // 택1 재료

        // 이름 · 수량 한 쌍 (가이드 문서 표기)
        struct NamedAmount { std::string_view m_name; std::int64_t m_amount; };   // 기대 품목

        // 합계가 기대 품목 · 장비 개수와 정확히 같은지 (적지 않은 품목은 0)
        [[nodiscard]] bool IsTotal(const Calculator::RewardTotal& total, std::initializer_list<NamedAmount> items,   // 합계 비교 함수
            const std::array<std::int64_t, Frontier::EQUIPMENT_GRADE_COUNT>& equipment, std::string& detail)   // 합계 비교
        {
            std::array<std::int64_t, Frontier::REWARD_ITEM_COUNT> expected{};   // 품목 순서 기대값
            std::size_t namedCount{};                                           // 이름을 찾은 수
            for (const NamedAmount& item : items)                               // 기대 품목마다
            {
                for (std::size_t index{}; index < expected.size(); ++index)     // 이름으로 품목 번호 찾기
                {
                    if (Frontier::GetItemName(static_cast<Item>(index)) != item.m_name) continue;   // 다른 품목
                    expected[index] = item.m_amount;                            // 기대값
                    ++namedCount;                                               // 찾음
                }
            }
            for (std::size_t index{}; index < expected.size(); ++index)         // 다른 곳 기록
            {
                if (total.m_items[index] != expected[index]) detail += std::format("{} {}≠{} ", Frontier::GetItemName(static_cast<Item>(index)), total.m_items[index], expected[index]);   // 어긋난 품목
            }
            if (total.m_equipment != equipment) detail += "장비 개수 다름 ";     // 장비
            if (namedCount != items.size()) detail += "모르는 품목 이름 ";       // 이름
            return namedCount == items.size() && total.m_items == expected && total.m_equipment == equipment;   // 모두 같음
        }
    }

    // 보상표 = Verify/patch/2026-12-23/2부_가이드_정리.md 4-9절 (주간 15단계 · 최초 완료 15단계)
    void CheckFrontierTables(Reporter& reporter)   // 보상표 대조
    {
        // 문서 표 그대로: 보석 · 등급 · 아이템 레벨 · 파괴석 · 수호석 · 무기 · 방어구 · 보구 마력핵 · 장신구 마력핵 · 보구 조율석 · 장신구 조율석
        struct WeeklyRow { int m_gem; std::string_view m_grade; int m_level; std::array<int, 4> m_equipment; std::array<int, 4> m_accessory; };   // 한 단계
        constexpr std::array<WeeklyRow, 15> WEEKLY{ {   // 15단계
            { 41, "희귀", 1700, { 51, 153, 0, 0 }, { 7, 21, 0, 0 } },        // 1단계
            { 45, "희귀", 1700, { 60, 180, 0, 0 }, { 8, 24, 0, 0 } },        // 2단계
            { 50, "희귀", 1700, { 69, 207, 0, 0 }, { 9, 27, 0, 0 } },        // 3단계
            { 70, "영웅", 1725, { 78, 234, 0, 0 }, { 10, 30, 0, 0 } },       // 4단계
            { 87, "영웅", 1725, { 87, 261, 3, 9 }, { 11, 33, 3, 9 } },       // 5단계
            { 100, "전설", 1750, { 96, 288, 3, 9 }, { 11, 33, 3, 9 } },      // 6단계
            { 108, "전설", 1750, { 105, 315, 3, 9 }, { 12, 36, 3, 9 } },     // 7단계
            { 116, "전설", 1750, { 114, 342, 4, 12 }, { 13, 39, 4, 12 } },   // 8단계
            { 125, "유물", 1775, { 123, 369, 4, 12 }, { 15, 45, 4, 12 } },   // 9단계
            { 133, "유물", 1775, { 132, 396, 4, 12 }, { 16, 48, 4, 12 } },   // 10단계
            { 141, "고대", 1800, { 141, 423, 4, 12 }, { 17, 51, 4, 12 } },   // 11단계
            { 149, "고대", 1800, { 150, 450, 4, 12 }, { 18, 54, 4, 12 } },   // 12단계
            { 158, "고대", 1800, { 159, 477, 5, 15 }, { 20, 60, 5, 15 } },   // 13단계
            { 166, "고대", 1800, { 168, 504, 6, 18 }, { 22, 66, 6, 18 } },   // 14단계
            { 208, "고대", 1800, { 211, 633, 7, 21 }, { 28, 84, 7, 21 } } } };   // 15단계
        constexpr std::array<std::string_view, 4> EQUIPMENT_NAMES{ "생명의 파괴석", "생명의 수호석", "고대 무기 조율석", "고대 방어구 조율석" };   // 장비 재료 열
        constexpr std::array<std::string_view, 4> ACCESSORY_NAMES{ "보구 마력핵", "장신구 마력핵", "고대 보구 조율석", "고대 장신구 조율석" };     // 장신구 재료 열
        const auto isNames{ [](Kind kind, const std::array<std::string_view, 4>& names) {   // 묶음 재료 순서
            return std::ranges::equal(Frontier::GetMaterialItems(kind), names, {}, [](Item item) { return Frontier::GetItemName(item); }); } };   // 이름 비교
        std::string weeklyDetail;   // 어긋난 단계
        for (int stage{ 1 }; stage <= static_cast<int>(WEEKLY.size()); ++stage)   // 15단계
        {
            const WeeklyRow& row{ WEEKLY[static_cast<std::size_t>(stage - 1)] };   // 문서 값
            const Frontier::WeeklyReward* reward{ Frontier::FindWeeklyReward(stage) };   // 앱 값
            if (reward == nullptr || reward->m_gemCount != row.m_gem || Frontier::GetGradeName(reward->m_grade) != row.m_grade || Frontier::GetGradeItemLevel(reward->m_grade) != row.m_level   // 보석 · 등급 · 재료 비교
                || reward->m_equipmentMaterials != row.m_equipment || reward->m_accessoryMaterials != row.m_accessory) weeklyDetail += std::format("{}단계 ", stage);   // 다른 단계
        }
        const bool isMaterialOrder{ isNames(Kind::MATERIAL_EQUIPMENT, EQUIPMENT_NAMES) && isNames(Kind::MATERIAL_ACCESSORY, ACCESSORY_NAMES) };   // 열 순서
        reporter.Check(weeklyDetail.empty() && isMaterialOrder, "프론티어 보상표 · 주간 15단계 = 가이드 4-9절 (보석 · 등급 · 장비 · 장신구 재료)",   // 결과 판정
            weeklyDetail.empty() ? std::format("재료 순서 {}", isMaterialOrder) : weeklyDetail);   // 결과

        const std::array<std::vector<NamedAmount>, 15> firstClear{ {   // 문서 표 그대로
            { { "실링", 500'000 }, { "성장의 비약", 300 } },                        // 1단계
            { { "생명의 파괴석", 300 }, { "생명의 수호석", 900 } },                 // 2단계
            { { "실링", 1'000'000 }, { "각인 비법서", 30 } },                       // 3단계
            { { "성장의 비약", 500 }, { "영웅 각성의 비약", 20 } },                 // 4단계
            { { "고대 무기 조율석", 5 }, { "고대 방어구 조율석", 15 } },            // 5단계
            { { "귀속 골드", 10'000 }, { "성장의 비약", 1'000 } },                  // 6단계
            { { "보구 마력핵", 100 }, { "장신구 마력핵", 300 } },                   // 7단계
            { { "실링", 2'000'000 }, { "영웅 젬 선택 상자", 3 } },                  // 8단계
            { { "고대 무기 조율석", 10 }, { "고대 방어구 조율석", 30 } },           // 9단계
            { { "귀속 골드", 50'000 }, { "루멘테르 융화 재료", 50 } },              // 10단계
            { { "각인 비법서", 60 }, { "전설 각성의 비약", 10 } },                  // 11단계
            { { "실링", 3'000'000 }, { "생명의 파괴석", 2'000 }, { "생명의 수호석", 6'000 } },          // 12단계
            { { "고대 무기 조율석", 15 }, { "고대 방어구 조율석", 45 } },           // 13단계
            { { "전설 각성의 비약", 30 }, { "생명의 파괴석", 3'000 }, { "생명의 수호석", 9'000 } },     // 14단계
            { { "귀속 골드", 100'000 }, { "고정형 영웅 젬 선택 상자", 3 }, { "보구 마력핵", 300 }, { "장신구 마력핵", 900 } } } };   // 15단계
        std::string firstDetail;   // 어긋난 단계
        for (int stage{ 1 }; stage <= static_cast<int>(firstClear.size()); ++stage)   // 15단계
        {
            const std::vector<NamedAmount>& expected{ firstClear[static_cast<std::size_t>(stage - 1)] };   // 문서 값
            const bool isSame{ std::ranges::equal(Frontier::GetFirstClearReward(stage), expected, [](const Frontier::ItemAmount& actual, const NamedAmount& wanted) {   // 순서 · 이름 · 수량
                return Frontier::GetItemName(actual.m_item) == wanted.m_name && actual.m_amount == wanted.m_amount; }) };   // 한 품목
            if (!isSame) firstDetail += std::format("{}단계 ", stage);   // 다른 단계
        }
        reporter.Check(firstDetail.empty(), "프론티어 보상표 · 최초 완료 15단계 = 가이드 4-9절", firstDetail);   // 결과

        const bool isOutside{ std::ranges::all_of(std::array{ -1, 0, 16 }, [](int stage) { return Frontier::FindWeeklyReward(stage) == nullptr && Frontier::GetFirstClearReward(stage).empty(); }) };   // 범위 밖
        reporter.Check(isOutside, "프론티어 보상표 · 범위 밖(-1 · 0 · 16)은 보상 없음");   // 결과
    }

    // 주간 · 최초 완료 합계
    void CheckFrontierCalculator(Reporter& reporter)   // 계산 검사
    {
        using Input = Calculator::CharacterInput;   // 캐릭터 입력
        const std::array<Input, 2> both{ { { 15, Kind::MATERIAL_EQUIPMENT }, { 15, Kind::MATERIAL_EQUIPMENT } } };   // 15단계 장비 2명
        const std::array<Input, 2> mixed{ { { 15, Kind::MATERIAL_EQUIPMENT }, { 6, Kind::MATERIAL_ACCESSORY } } };    // 15단계 장비 + 6단계 장신구

        std::string detail;   // 어긋난 품목
        const Calculator::RewardTotal pair{ Calculator::CalculateWeeklyTotal(both) };   // 2명 합
        reporter.Check(IsTotal(pair, { { "1레벨 광휘의 보석", 416 }, { "생명의 파괴석", 422 }, { "생명의 수호석", 1'266 }, { "고대 무기 조율석", 14 }, { "고대 방어구 조율석", 42 } }, { 0, 0, 0, 0, 2 }, detail)   // 결과 판정
            && pair.GetEquipmentTotal() == 2 && pair.FindBestGrade() == Grade::GRADE_ANCIENT, "프론티어 계산 · 주간 총합 · 15단계 장비 2명 (보석 416 · 고대 2 · 422 · 1,266 · 14 · 42)", detail);   // 결과

        detail.clear();   // 다음 검사
        const Calculator::RewardTotal two{ Calculator::CalculateWeeklyTotal(mixed) };   // 섞인 2명
        reporter.Check(IsTotal(two, { { "1레벨 광휘의 보석", 308 }, { "생명의 파괴석", 211 }, { "생명의 수호석", 633 }, { "고대 무기 조율석", 7 }, { "고대 방어구 조율석", 21 },   // 기대 합계
            { "보구 마력핵", 11 }, { "장신구 마력핵", 33 }, { "고대 보구 조율석", 3 }, { "고대 장신구 조율석", 9 } }, { 0, 0, 1, 0, 1 }, detail),   // 장신구 재료 · 장비 개수
            "프론티어 계산 · 주간 총합 · 15단계 장비 + 6단계 장신구 (보석 308 · 고대 1 · 전설 1 · 재료 8종)", detail);   // 결과

        const bool isEmpty{ std::ranges::all_of(std::array{ 0, -1, 16 }, [](int stage) {   // 범위 밖 단계
            return Calculator::CalculateWeekly(Input{ stage, Kind::MATERIAL_EQUIPMENT }) == Calculator::RewardTotal{}; }) };   // 빈 합계
        reporter.Check(isEmpty && Calculator::CalculateWeeklyTotal({}) == Calculator::RewardTotal{}, "프론티어 계산 · 0 · -1 · 16단계와 빈 원정대는 빈 합계");   // 결과

        detail.clear();   // 다음 검사
        reporter.Check(IsTotal(Calculator::CalculateFirstClear(15), { { "귀속 골드", 160'000 }, { "실링", 6'500'000 }, { "생명의 파괴석", 5'300 }, { "생명의 수호석", 15'900 }, { "루멘테르 융화 재료", 50 },   // 기대 누적
            { "고대 무기 조율석", 30 }, { "고대 방어구 조율석", 90 }, { "보구 마력핵", 400 }, { "장신구 마력핵", 1'200 }, { "성장의 비약", 1'800 }, { "영웅 각성의 비약", 20 }, { "전설 각성의 비약", 40 },   // 조율석 · 마력핵 · 비약
            { "각인 비법서", 90 }, { "영웅 젬 선택 상자", 3 }, { "고정형 영웅 젬 선택 상자", 3 } }, {}, detail), "프론티어 계산 · 최초 완료 15단계 누적", detail);   // 결과

        detail.clear();   // 다음 검사
        reporter.Check(IsTotal(Calculator::CalculateFirstClearTotal(mixed), { { "귀속 골드", 170'000 }, { "실링", 8'000'000 }, { "생명의 파괴석", 5'600 }, { "생명의 수호석", 16'800 }, { "루멘테르 융화 재료", 50 },   // 기대 총합
            { "고대 무기 조율석", 35 }, { "고대 방어구 조율석", 105 }, { "보구 마력핵", 400 }, { "장신구 마력핵", 1'200 }, { "성장의 비약", 3'600 }, { "영웅 각성의 비약", 40 }, { "전설 각성의 비약", 40 },   // 조율석 · 마력핵 · 비약
            { "각인 비법서", 120 }, { "영웅 젬 선택 상자", 3 }, { "고정형 영웅 젬 선택 상자", 3 } }, {}, detail), "프론티어 계산 · 최초 완료 총합 · 15단계 1명 + 6단계 1명", detail);   // 결과

        // 보석 합성 (10레벨까지 3개씩 · 11레벨부터 2개씩)
        const auto isFused{ [](std::int64_t count, std::initializer_list<std::pair<int, std::int64_t>> expected) {   // 1레벨 개수 → 기대 결과 비교
            std::array<std::int64_t, Calculator::MAX_GEM_LEVEL> counts{};                                            // 적지 않은 레벨은 0개
            for (const auto& [level, amount] : expected) counts[static_cast<std::size_t>(level - 1)] = amount;       // 기대 개수
            return Calculator::FuseGems(count).m_counts == counts; } };                                              // 모든 레벨 비교
        reporter.Check(isFused(1'641, { { 7, 2 }, { 5, 2 }, { 3, 2 }, { 2, 1 } }) && isFused(208, { { 5, 2 }, { 4, 1 }, { 3, 2 }, { 1, 1 } }) && isFused(2, { { 1, 2 } })   // 광휘 합성 · 남는 보석
            && Calculator::FuseGems(1'641).FindTopLevel() == 7, "프론티어 보석 합성 · 1,641개 → 7레벨 2 · 5레벨 2 · 3레벨 2 · 2레벨 1 · 208개 → 5레벨 2 …");   // 결과
        reporter.Check(isFused(19'683, { { 10, 1 } }) && isFused(59'049, { { 11, 1 } }) && isFused(118'098, { { 12, 1 } }) && isFused(354'294, { { 12, 3 } })   // 10 → 11은 3개, 11 → 12는 2개, 12는 끝
            && isFused(0, {}) && isFused(-5, {}) && Calculator::FuseGems(0).FindTopLevel() == 0, "프론티어 보석 합성 · 10레벨 3개 → 11 · 11레벨 2개 → 12 · 12는 그대로 · 0개는 없음");   // 결과

        reporter.Check(Calculator::ClampStage(99) == 15 && Calculator::ClampStage(-5) == 0 && Calculator::CalculateFirstClear(99) == Calculator::CalculateFirstClear(15)   // 단계 맞춤
            && Calculator::CalculateFirstClear(0) == Calculator::RewardTotal{}, "프론티어 계산 · 단계 맞춤 (99 → 15 · -5 → 0 · 0단계 최초 완료 없음)");   // 결과
    }

    // 저장 파일 읽기 · 쓰기 · 백업 복구 (임시 폴더에서만, 사용자 파일은 건드리지 않음)
    void CheckFrontierStore(Reporter& reporter)   // 저장소 검사
    {
        using Input = Calculator::CharacterInput;   // 캐릭터 입력
        using Services::FrontierRewardStore;        // 저장소
        namespace fs = std::filesystem;             // 파일 경로

        const fs::path folder{ fs::temp_directory_path() / std::format("loa_frontier_test_{}", std::chrono::steady_clock::now().time_since_epoch().count()) };   // 이번 검사만 쓰는 폴더
        fs::create_directories(folder);             // 폴더 만들기
        const fs::path file{ folder / "Frontier.json" };   // 검사용 저장 파일
        const std::u8string utf8Path{ file.u8string() };   // UTF-8 경로
        const std::string fileName{ utf8Path.begin(), utf8Path.end() };   // 저장소에 넘길 전체 경로

        const auto writeText{ [&file](std::string_view text) { std::ofstream{ file, std::ios::binary } << text; } };   // 파일 통째로 쓰기
        const auto readText{ [&file] { std::ifstream stream{ file, std::ios::binary }; return std::string{ std::istreambuf_iterator<char>{ stream }, {} }; } };   // 파일 통째로 읽기
        const auto isInput{ [](const Input& input, int stage, Kind material) { return input.m_stage == stage && input.m_material == material; } };   // 입력 비교

        try   // 파일 오류도 실패로 보고
        {
            writeText(R"({"DataVersion":1,"Characters":{"A":{"Stage":99,"Material":"EQUIPMENT"},"B":{"Stage":-3,"Material":"UNKNOWN"}},"Future":{"Keep":7}})");   // 범위 밖 값 + 모르는 키
            {
                FrontierRewardStore store{ fileName };   // 읽기
                reporter.Check(isInput(store.GetInput("A"), 15, Kind::MATERIAL_EQUIPMENT) && isInput(store.GetInput("B"), 0, Kind::MATERIAL_EQUIPMENT)   // 범위 맞춤
                    && isInput(store.GetInput("C"), 0, Kind::MATERIAL_EQUIPMENT), "프론티어 저장 · 범위 밖 단계 맞춤 (99 → 15 · -3 → 0) · 없는 캐릭터는 0단계");   // 결과
                store.SetInput("C", Input{ 6, Kind::MATERIAL_ACCESSORY });   // 새 캐릭터 입력
                store.Save();                                                // 첫 저장
            }

            FrontierRewardStore reloaded{ fileName };   // 다시 읽기
            reporter.Check(isInput(reloaded.GetInput("C"), 6, Kind::MATERIAL_ACCESSORY) && isInput(reloaded.GetInput("A"), 15, Kind::MATERIAL_EQUIPMENT),   // 새 값 · 기존 값
                "프론티어 저장 · 저장하고 다시 읽기 · 안 고친 캐릭터 유지");   // 결과
            reporter.Check(readText().contains("Future") && readText().contains("Keep"), "프론티어 저장 · 모르는 키 유지");   // 결과

            reloaded.SetInput("A", Input{ 3, Kind::MATERIAL_EQUIPMENT });   // 한 번 더 바꾸기
            reloaded.Save();                                                // 두 번째 저장 (첫 저장은 백업으로)
            writeText("{ broken");                                          // 저장 파일 망가뜨리기
            const FrontierRewardStore recovered{ fileName };                // 백업으로 복구
            reporter.Check(isInput(recovered.GetInput("C"), 6, Kind::MATERIAL_ACCESSORY) && isInput(recovered.GetInput("A"), 15, Kind::MATERIAL_EQUIPMENT)   // 백업 내용
                && recovered.GetLoadWarning().has_value(), "프론티어 저장 · 망가진 파일은 백업으로 복구하고 안내");   // 결과
        }
        catch (const std::exception& error)   // 읽기 · 쓰기 오류
        {
            reporter.Check(false, "프론티어 저장 · 예외 없음", error.what());   // 실패로 보고
        }

        std::error_code ignored;              // 정리 실패는 결과와 상관없음
        fs::remove_all(folder, ignored);      // 이번에 만든 임시 폴더만 지움
    }
}
