module LostArkMultiTool.Core.SelfTest.Checks;  // 자체 검사 · 무기고 해석

import std;  // 표준 라이브러리
import LostArkMultiTool.Core.SelfTest.Support;  // 검사 공통 도구
import LostArkMultiTool.Models.CharacterArmory;
import LostArkMultiTool.Services.ArmoryParser;
import LostArkMultiTool.Services.JSONValue;
import LostArkMultiTool.Models.CombatExtraState;  // 스톤 각인 줄
import LostArkMultiTool.Core.CombatPhaseModel;  // 해석 값 → 2부 계산 입력

namespace LostArkMultiTool::Core::SelfTest  // 자체 검사 네임스페이스
{
    namespace  // 이 파일에서만 쓰는 상수 · 도우미
    {
        constexpr std::string_view VERIFY_FOLDER{ "Verify" };          // 측정 데이터 최상위 폴더 (gitignore)
        constexpr std::string_view RESULTS_FOLDER{ "lopec_results" };  // 저장해 둔 무기고 응답이 있는 폴더

        // 실행 파일 위쪽 폴더에서 측정 데이터 폴더 찾기 (없으면 nullopt)
        [[nodiscard]] std::optional<std::filesystem::path> FindDataDirectory(const std::filesystem::path& start)   // 자료 폴더 찾기
        {
            std::error_code error;   // 예외 없이 검사
            for (std::filesystem::path folder{ std::filesystem::absolute(start, error) }; !folder.empty(); folder = folder.parent_path())   // 위로 올라가며
            {
                const std::filesystem::path candidate{ folder / VERIFY_FOLDER / RESULTS_FOLDER };   // 후보
                if (std::filesystem::is_directory(candidate, error)) return candidate;              // 찾음
                if (folder == folder.parent_path()) break;                                          // 드라이브 루트
            }
            return std::nullopt;   // 없음
        }
    }

    // ===== 무기고 해석 두 경로 비교 (글자 직접 해석 vs JSONValue 경유) + 오류 경로 =====
    void CheckArmoryParsePaths(Reporter& reporter, const std::filesystem::path& reportPath)
    {
        const std::optional<std::filesystem::path> dataDirectory{ FindDataDirectory(reportPath.parent_path()) };   // Verify/lopec_results
        const std::filesystem::path armoryDirectory{ dataDirectory.value_or(std::filesystem::path{}) / "regression" / "armory" };   // 무기고 폴더
        bool isFormatError{};   // 형식 오류가 났는지
        try { (void)Services::ParseArmory(std::string_view{ "<html>" }); }   // HTML 응답
        catch (const Services::ArmoryFormatError&) { isFormatError = true; }  // 기대한 오류
        reporter.Check(isFormatError, "무기고 해석 · HTML 응답 → ArmoryFormatError");   // 오류 경로 1
        isFormatError = false;   // 다시 초기화
        try { (void)Services::ParseArmory(std::string_view{ "" }); }   // 빈 응답
        catch (const Services::ArmoryFormatError&) { isFormatError = true; }  // 기대한 오류
        reporter.Check(isFormatError, "무기고 해석 · 빈 글자 → ArmoryFormatError");   // 오류 경로 2

        if (!dataDirectory.has_value() || !std::filesystem::is_directory(armoryDirectory))
        {
            reporter.Check(true, "무기고 해석 두 경로 비교 (건너뜀)", "저장된 무기고 응답 없음");   // 데이터 없는 PC
            return;
        }
        std::vector<std::filesystem::path> files;   // 무기고 JSON 파일들
        for (const std::filesystem::directory_entry& entry : std::filesystem::directory_iterator{ armoryDirectory })   // 폴더 순회
        {
            if (entry.path().extension() == ".json") files.push_back(entry.path());   // JSON만
        }
        std::ranges::sort(files);   // 매번 같은 순서
        std::size_t comparedCount{};   // 비교한 파일 수
        std::size_t mismatchCount{};   // 다른 파일 수
        std::string firstMismatch;     // 처음 다른 파일 이름
        for (const std::filesystem::path& path : files)   // 파일마다 (전부 비교)
        {
            std::ifstream file{ path, std::ios::binary };   // 파일
            const std::string text{ std::istreambuf_iterator<char>{ file }, std::istreambuf_iterator<char>{} };   // 내용
            const Models::CharacterArmory direct{ Services::ParseArmory(std::string_view{ text }) };   // 새 경로
            const Models::CharacterArmory viaValue{ Services::ParseArmory(Services::ParseJSONText(text)) };   // 기존 경로
            bool isSame{ direct.m_characterName == viaValue.m_characterName && direct.m_className == viaValue.m_className
                && direct.m_itemAvgLevel == viaValue.m_itemAvgLevel && direct.m_combatPower == viaValue.m_combatPower
                && direct.m_totalMainStat == viaValue.m_totalMainStat && direct.m_gemLevels == viaValue.m_gemLevels
                && direct.m_gemKinds == viaValue.m_gemKinds && direct.m_gemBaseAttackRate == viaValue.m_gemBaseAttackRate };   // 기본 필드
            for (std::size_t index{}; index < Models::GEAR_PART_COUNT; ++index)   // 부위마다
            {
                const std::optional<Models::GearItem>& left{ direct.m_gears[index] };      // 새 경로 장비
                const std::optional<Models::GearItem>& right{ viaValue.m_gears[index] };   // 기존 경로 장비
                if (left.has_value() != right.has_value()) { isSame = false; continue; }   // 장비 유무가 다름
                if (!left.has_value()) continue;   // 둘 다 없음
                isSame = isSame && left->m_type == right->m_type && left->m_name == right->m_name && left->m_grade == right->m_grade
                    && left->m_enhancement == right->m_enhancement && left->m_advancedEnhancement == right->m_advancedEnhancement
                    && left->m_quality == right->m_quality && left->m_mainStat == right->m_mainStat && left->m_weaponAttack == right->m_weaponAttack
                    && left->m_itemLevel == right->m_itemLevel && left->m_tier == right->m_tier && left->m_elaStage == right->m_elaStage;   // 레벨 · 품질 포함
            }
            for (std::size_t index{}; index < direct.m_extra.m_accessories.size(); ++index)   // 악세서리마다
            {
                isSame = isSame && direct.m_extra.m_accessories[index] == viaValue.m_extra.m_accessories[index];   // 옵션 · 주스탯
                isSame = isSame && direct.m_accessoryItems[index].has_value() == viaValue.m_accessoryItems[index].has_value();   // 장비 정보 유무
                if (isSame && direct.m_accessoryItems[index].has_value())
                {
                    isSame = direct.m_accessoryItems[index]->m_quality == viaValue.m_accessoryItems[index]->m_quality
                        && direct.m_accessoryItems[index]->m_tier == viaValue.m_accessoryItems[index]->m_tier;   // 품질 · 티어
                }
            }
            isSame = isSame && direct.m_extra.m_braceletStats == viaValue.m_extra.m_braceletStats && direct.m_extra.m_braceletOptions == viaValue.m_extra.m_braceletOptions
                && direct.m_extra.m_stone == viaValue.m_extra.m_stone && direct.m_extra.m_books == viaValue.m_extra.m_books
                && direct.m_extra.m_cores == viaValue.m_extra.m_cores && direct.m_extra.m_arkGemLevels == viaValue.m_extra.m_arkGemLevels
                && direct.m_extra.m_passive == viaValue.m_extra.m_passive && direct.m_extra.m_vambraceLevel == viaValue.m_extra.m_vambraceLevel
                && direct.m_extra.m_isEstherWeapon == viaValue.m_extra.m_isEstherWeapon && direct.m_extra.m_role == viaValue.m_extra.m_role
                && direct.m_braceletItem.has_value() == viaValue.m_braceletItem.has_value() && direct.m_stoneItem.has_value() == viaValue.m_stoneItem.has_value();   // 나머지 필드
            ++comparedCount;   // 비교 수
            if (!isSame)
            {
                if (mismatchCount == 0) firstMismatch = path.filename().string();   // 처음 다른 파일
                ++mismatchCount;   // 다른 파일 수
            }
        }
        reporter.Check(comparedCount > 0 && mismatchCount == 0, "무기고 해석 · 글자 직접 해석 = JSONValue 경유 해석",
            std::format("{}개 비교 · 다른 파일 {}개 {}", comparedCount, mismatchCount, firstMismatch));   // 요약
    }

    // 2. 무기고 V11 통합 응답 (개인 값을 가짜로 바꾼 축소본) + 인장 · 성물 · 보주 툴팁
    void CheckArmoryV11(Reporter& reporter, const std::filesystem::path& reportPath)
    {
        constexpr std::size_t EXPECTED_GEM_COUNT{ 11 };           // 장착 보석 수
        constexpr int EXPECTED_GEM_LEVEL{ 8 };                    // 보석 레벨
        constexpr double EXPECTED_GEM_RATE{ 0.088 };              // 0.8% × 11개
        constexpr double RATE_TOLERANCE{ 1e-9 };                  // 비교 오차
        constexpr int EXPECTED_ENHANCE{ 20 };                     // 재련 단계
        constexpr int EXPECTED_ACCESSORY_TIER{ 4 };               // 장신구 티어
        constexpr int ENGRAVING_GRUDGE_LEVEL{ 0 };                // 원한 Level
        constexpr int ENGRAVING_ADRENALINE_LEVEL{ 3 };            // 아드레날린 Level
        constexpr std::string_view KIND_DAMAGE{ "겁화" };          // 피해 칸 종류
        constexpr std::string_view KIND_HASTE{ "작열" };           // 가속 칸 종류
        const std::optional<std::filesystem::path> fixture{ SecondUpdateFixture::FindFixture(reportPath.parent_path(), SecondUpdateFixture::ARMORY_FILE) };   // 축소본
        if (!fixture.has_value())
        {
            reporter.Check(true, "무기고 V11 해석 (건너뜀)", "축소본 없음");   // 데이터 없는 PC
            return;
        }
        const std::string text{ SecondUpdateFixture::ReadText(*fixture) };   // 축소본 글자
        const Models::CharacterArmory armory{ Services::ParseArmory(std::string_view{ text }) };   // 실제 앱 해석기
        const Services::JSONValue root{ Services::ParseJSONText(text) };   // 기대값 계산용 트리

        // 보석: 레벨 11개 모두 8 · 종류는 피해 칸 겁화 / 가속 칸 작열 · 기본 공격력 합
        std::vector<std::string> expectedKinds;   // 스킬 순서대로 기대하는 종류
        for (const Services::JSONValue& skill : root.FindMember("ArmorySkills").GetItems())   // 스킬마다
        {
            if (skill.FindMember("DamageGem").GetType() == Services::JSONType::OBJECT_VALUE) expectedKinds.emplace_back(KIND_DAMAGE);   // 피해 칸
            if (skill.FindMember("HasteGem").GetType() == Services::JSONType::OBJECT_VALUE) expectedKinds.emplace_back(KIND_HASTE);     // 가속 칸
        }
        const bool isGemLevels{ armory.m_gemLevels.size() == EXPECTED_GEM_COUNT && std::ranges::all_of(armory.m_gemLevels, [](int level) { return level == EXPECTED_GEM_LEVEL; }) };   // 11개 모두 8
        const bool isGemKinds{ armory.m_gemKinds == expectedKinds && std::ranges::count(armory.m_gemKinds, std::string{ KIND_DAMAGE }) > 0 && std::ranges::count(armory.m_gemKinds, std::string{ KIND_HASTE }) > 0 };   // 종류
        const bool isGemRate{ std::abs(armory.m_gemBaseAttackRate - EXPECTED_GEM_RATE) < RATE_TOLERANCE };   // 0.088
        reporter.Check(isGemLevels && isGemKinds && isGemRate, "무기고 V11 · 보석 (11개 모두 8레벨 · 피해 겁화 / 가속 작열 · 기본 공격력 0.088)",
            std::format("{}개 · 종류 {} · 비율 {}", armory.m_gemLevels.size(), isGemKinds, armory.m_gemBaseAttackRate));   // 결과

        // 장비 6부위 재련 20 · 완갑 20 · 연마 단계
        bool isGears{ true };   // 6부위 재련 20
        for (std::size_t index{}; index < Models::GEAR_PART_COUNT; ++index)   // 부위마다
        {
            isGears = isGears && armory.m_gears[index].has_value() && armory.m_gears[index]->m_enhancement == EXPECTED_ENHANCE;   // 재련 20
        }
        const bool isVambrace{ armory.m_extra.m_vambraceLevel.has_value() && *armory.m_extra.m_vambraceLevel == EXPECTED_ENHANCE };   // 완갑 20
        reporter.Check(isGears && isVambrace, "무기고 V11 · 장비 6부위(견갑 포함) 재련 20 · 완갑 20", std::format("{} · {}", isGears, isVambrace));   // 결과

        const auto polishOf{ [&armory](Models::GearPart part) { const auto& gear{ armory.m_gears[Models::ToGearIndex(part)] }; return gear.has_value() ? gear->m_polishStage : -1; } };   // 부위 연마 단계
        constexpr int POLISH_WEAPON{ 2 };    // 무기 연마
        constexpr int POLISH_ARMOR{ 3 };     // 투구 · 견갑 · 하의 연마
        reporter.Check(polishOf(Models::GearPart::PART_WEAPON) == POLISH_WEAPON && polishOf(Models::GearPart::PART_HELMET) == POLISH_ARMOR
            && polishOf(Models::GearPart::PART_SHOULDER) == POLISH_ARMOR && polishOf(Models::GearPart::PART_PANTS) == POLISH_ARMOR,
            "무기고 V11 · 연마 (무기 2 · 투구 · 견갑 · 하의 3)",
            std::format("{} · {} · {} · {}", polishOf(Models::GearPart::PART_WEAPON), polishOf(Models::GearPart::PART_HELMET), polishOf(Models::GearPart::PART_SHOULDER), polishOf(Models::GearPart::PART_PANTS)));   // 결과

        // 장신구 티어 4 · 목걸이 위상 1 · 연마 2 / 팔찌 위상 1 · 연마 2
        bool isAccessoryTier{ true };   // 장신구 5개 티어 4
        for (const std::optional<Models::GearItem>& accessory : armory.m_accessoryItems)   // 장신구마다
        {
            isAccessoryTier = isAccessoryTier && accessory.has_value() && accessory->m_tier == EXPECTED_ACCESSORY_TIER;   // 티어 4
        }
        constexpr int PHASE_ONE{ 1 };        // 위상 1
        constexpr int POLISH_ACCESSORY{ 2 }; // 장신구 연마
        const bool isNecklace{ armory.m_accessoryItems[0].has_value() && armory.m_accessoryItems[0]->m_enchantLevel == PHASE_ONE && armory.m_accessoryItems[0]->m_polishStage == POLISH_ACCESSORY };   // 목걸이
        const bool isBracelet{ armory.m_braceletItem.has_value() && armory.m_braceletItem->m_enchantLevel == PHASE_ONE && armory.m_braceletItem->m_polishStage == POLISH_ACCESSORY };   // 팔찌
        reporter.Check(isAccessoryTier && isNecklace && isBracelet, "무기고 V11 · 장신구 티어 4 · 목걸이 · 팔찌 위상 1 · 연마 2", std::format("{} · {} · {}", isAccessoryTier, isNecklace, isBracelet));   // 결과

        // 각인 (원한 Level 0 · 아드레날린 Level 3) · 역할 딜러
        const auto findBook{ [&armory](std::string_view name) -> const Models::BookState* { for (const Models::BookState& book : armory.m_extra.m_books) { if (book.m_name == name) return &book; } return nullptr; } };   // 이름으로 각인 찾기
        const Models::BookState* grudge{ findBook("원한") };            // 원한
        const Models::BookState* adrenaline{ findBook("아드레날린") };   // 아드레날린
        const bool isBooks{ grudge != nullptr && grudge->m_level == ENGRAVING_GRUDGE_LEVEL && adrenaline != nullptr && adrenaline->m_level == ENGRAVING_ADRENALINE_LEVEL };   // 각인 레벨
        reporter.Check(isBooks && armory.m_extra.m_role == Models::CombatRole::ROLE_DEALER, "무기고 V11 · 각인 (원한 Level 0 · 아드레날린 Level 3) · 역할 딜러", std::format("{}", isBooks));   // 결과

        // 툴팁 직접 해석: 인장 위상 4 · 연마 3 / 성물 1 · 2 / 보주 0 · 0
        struct TooltipCase
        {
            std::string_view m_type;   // 장비 Type
            int m_phase;               // 기대 위상
            int m_polish;              // 기대 연마
        };
        constexpr std::size_t TOOLTIP_CASE_COUNT{ 3 };   // 검사할 장비 수
        constexpr std::array<TooltipCase, TOOLTIP_CASE_COUNT> CASES{ { { "인장", 4, 3 }, { "성물", 1, 2 }, { "보주", 0, 0 } } };   // 인장 · 성물 · 보주
        std::size_t matchedCount{};   // 맞은 장비 수
        for (const TooltipCase& testCase : CASES)   // 장비마다
        {
            for (const Services::JSONValue& equipment : root.FindMember("ArmoryEquipment").GetItems())   // 장비 목록에서
            {
                if (equipment.FindMember("Type").GetString() != testCase.m_type) continue;   // 다른 장비
                Models::GearItem item;                                  // 비어 있는 장비
                item.m_type = std::string{ testCase.m_type };            // Type
                Services::ParseGearTooltip(equipment.FindMember("Tooltip").GetString(), false, item);   // 툴팁만 해석
                if (item.m_enchantLevel == testCase.m_phase && item.m_polishStage == testCase.m_polish) ++matchedCount;   // 위상 · 연마 일치
                break;   // 첫 장비만
            }
        }
        reporter.Check(matchedCount == TOOLTIP_CASE_COUNT, "무기고 V11 · 툴팁 해석 (인장 위상 4 · 연마 3 / 성물 1 · 2 / 보주 0 · 0)", std::format("{}/{}", matchedCount, TOOLTIP_CASE_COUNT));   // 결과
    }

    // 2부 무기고 신규 부위 · 마력 주입 줄 · 능력치 · 팔찌 3배 버그 (V11 축소본)
    void CheckArmoryPhaseTwo(Reporter& reporter, const std::filesystem::path& reportPath)
    {
        constexpr double VALUE_TOLERANCE{ 1e-9 };   // 수치 비교 오차
        const std::optional<std::filesystem::path> fixture{ SecondUpdateFixture::FindFixture(reportPath.parent_path(), SecondUpdateFixture::ARMORY_FILE) };   // 축소본
        if (!fixture.has_value()) { reporter.Check(true, "무기고 2부 (건너뜀)", "축소본 없음"); return; }   // 데이터 없는 PC
        const Models::CharacterArmory armory{ Services::ParseArmory(SecondUpdateFixture::ReadText(*fixture)) };   // 실제 앱 해석기

        // 신규 부위: 허리띠 · 인장 · 성물 · 완갑
        const auto& belt{ armory.m_beltItem };       // 허리띠
        const auto& sigil{ armory.m_sigilItem };     // 인장
        const auto& relic{ armory.m_relicItem };     // 성물
        const auto& vambrace{ armory.m_vambraceItem };   // 완갑
        constexpr int BELT_ENHANCE{ 20 };       // 허리띠 재련
        constexpr int BELT_POLISH{ 2 };         // 허리띠 연마
        constexpr int SIGIL_PHASE{ 4 };         // 인장 위상
        constexpr int SIGIL_POLISH{ 3 };        // 인장 연마
        constexpr double SIGIL_BASE_PERCENT{ 0.70 };   // 인장 위상 기본 효과
        constexpr double SIGIL_WEAPON{ 116231.0 };     // 인장 무기 공격력
        constexpr int RELIC_PHASE{ 1 };         // 성물 위상
        constexpr double RELIC_WEAPON{ 115357.0 };     // 성물 무기 공격력
        constexpr double VAMBRACE_WEAPON{ 117688.0 };  // 완갑 무기 공격력
        const bool isBelt{ belt.has_value() && belt->m_enhancement == BELT_ENHANCE && belt->m_polishStage == BELT_POLISH };   // 허리띠
        const bool isSigil{ sigil.has_value() && sigil->m_enchantLevel == SIGIL_PHASE && sigil->m_polishStage == SIGIL_POLISH
            && std::abs(sigil->m_phaseBaseAttackPercent - SIGIL_BASE_PERCENT) < VALUE_TOLERANCE && std::abs(sigil->m_weaponAttack - SIGIL_WEAPON) < VALUE_TOLERANCE };   // 인장
        const bool isRelic{ relic.has_value() && relic->m_enchantLevel == RELIC_PHASE && std::abs(relic->m_weaponAttack - RELIC_WEAPON) < VALUE_TOLERANCE };   // 성물
        const bool isVambrace{ vambrace.has_value() && std::abs(vambrace->m_weaponAttack - VAMBRACE_WEAPON) < VALUE_TOLERANCE };   // 완갑
        reporter.Check(isBelt && isSigil && isRelic && isVambrace, "무기고 2부 · 신규 부위 (허리띠 재련 20 · 연마 2 / 인장 위상 4 · 연마 3 · 기본 효과 0.70 · 무기 공격력 / 성물 위상 1 / 완갑 무기 공격력)",
            std::format("{} · {} · {} · {}", isBelt, isSigil, isRelic, isVambrace));   // 결과

        // 마력 주입 줄 (이름 · 수치 · 퍼센트 여부) + 연마 줄은 빈 목록
        struct LineCase { std::string_view m_name; double m_value; bool m_isPercent; };   // 기대 줄 하나
        const auto checkLines{ [&](const std::optional<Models::GearItem>& item, std::span<const LineCase> expected) -> bool
            {
                if (!item.has_value() || item->m_enchantLines.size() != expected.size() || !item->m_polishLines.empty()) return false;   // 줄 수 · 연마 줄
                for (std::size_t index{}; index < expected.size(); ++index)   // 줄마다
                {
                    const Models::GearEffectLine& line{ item->m_enchantLines[index] };   // 실제 줄
                    if (line.m_name != expected[index].m_name || std::abs(line.m_value - expected[index].m_value) > VALUE_TOLERANCE || line.m_isPercent != expected[index].m_isPercent) return false;   // 다름
                }
                return true;   // 모두 같음
            } };
        constexpr std::array<LineCase, 3> NECKLACE_LINES{ { { "스킬 피해", 0.37, true }, { "스킬 피해", 0.14, true }, { "스킬 피해", 0.11, true } } };   // 목걸이
        constexpr std::array<LineCase, 3> BRACELET_LINES{ { { "기본 공격력", 170.0, false }, { "기본 공격력", 570.0, false }, { "스킬 피해", 0.14, true } } };   // 팔찌
        constexpr std::array<LineCase, 3> SIGIL_LINES{ { { "스킬 피해", 1.60, true }, { "스킬 위력", 0.81, true }, { "스킬 위력", 0.65, true } } };   // 인장
        constexpr std::array<LineCase, 3> RELIC_LINES{ { { "최대 마나", 12.0, false }, { "기본 공격력", 860.0, false }, { "힘 / 민첩 / 지능", 4250.0, false } } };   // 성물
        const bool isNecklaceLines{ checkLines(armory.m_accessoryItems[0], NECKLACE_LINES) };   // 목걸이 (슬롯 0)
        const bool isBraceletLines{ checkLines(armory.m_braceletItem, BRACELET_LINES) };        // 팔찌
        const bool isSigilLines{ checkLines(sigil, SIGIL_LINES) };                              // 인장
        const bool isRelicLines{ checkLines(relic, RELIC_LINES) };                              // 성물
        reporter.Check(isNecklaceLines && isBraceletLines && isSigilLines && isRelicLines, "무기고 2부 · 마력 주입 줄 (목걸이 · 팔찌 · 인장 · 성물, 연마 줄 빈 목록)",
            std::format("{} · {} · {} · {}", isNecklaceLines, isBraceletLines, isSigilLines, isRelicLines));   // 결과

        // 능력치 · 공격 증폭력
        constexpr std::size_t STAT_COUNT{ 6 };        // 능력치 개수
        constexpr double PROWESS_VALUE{ 71.0 };       // 기량
        constexpr double CRITICAL_VALUE{ 276.0 };     // 치명
        constexpr double WEAPON_AMPLIFY{ 1830.0 };    // 무기 공격 증폭력
        constexpr double BELT_AMPLIFY{ 609.0 };       // 허리띠 공격 증폭력
        const std::optional<double> prowess{ Models::FindCharacterStat(armory, "기량") };      // 기량
        const std::optional<double> critical{ Models::FindCharacterStat(armory, "치명") };     // 치명
        const bool isStats{ armory.m_stats.size() == STAT_COUNT && prowess.has_value() && std::abs(*prowess - PROWESS_VALUE) < VALUE_TOLERANCE
            && critical.has_value() && std::abs(*critical - CRITICAL_VALUE) < VALUE_TOLERANCE && !Models::FindCharacterStat(armory, "제압").has_value() };   // 능력치
        const auto& weaponGear{ armory.m_gears[Models::ToGearIndex(Models::GearPart::PART_WEAPON)] };   // 무기
        const bool isAmplify{ weaponGear.has_value() && std::abs(weaponGear->m_attackAmplify - WEAPON_AMPLIFY) < VALUE_TOLERANCE
            && belt.has_value() && std::abs(belt->m_attackAmplify - BELT_AMPLIFY) < VALUE_TOLERANCE };   // 공격 증폭력
        reporter.Check(isStats && isAmplify, "무기고 2부 · 능력치 6개 (기량 71 · 치명 276 · 제압 없음) · 공격 증폭력 (무기 1830 · 허리띠 609)", std::format("{}개 · {} · {}", armory.m_stats.size(), isStats, isAmplify));   // 결과

        // 팔찌 3배 버그: 모든 장비 주스탯 합 · 팔찌 주스탯
        constexpr double TOTAL_MAIN_STAT{ 1955971.0 };    // 모든 장비 주스탯 합
        constexpr double BRACELET_MAIN_STAT{ 178668.0 };  // 팔찌 주스탯
        reporter.Check(std::abs(armory.m_totalMainStat - TOTAL_MAIN_STAT) < VALUE_TOLERANCE && armory.m_braceletItem.has_value() && std::abs(armory.m_braceletItem->m_mainStat - BRACELET_MAIN_STAT) < VALUE_TOLERANCE,
            "무기고 2부 · 팔찌 주스탯 3배 버그 (합 1,955,971 · 팔찌 178,668)", std::format("{} · {}", armory.m_totalMainStat, armory.m_braceletItem.has_value() ? armory.m_braceletItem->m_mainStat : -1.0));   // 결과
    }

    // 2부 각인 슬롯 레벨 · 유물 여부 · 아크 그리드 젬 효과 해석
    void CheckArmorySetup(Reporter& reporter, const std::filesystem::path& reportPath)   // 각인 · 그리드 해석 검사
    {
        // 직접 만든 응답: 유물 아닌 각인 · 슬롯 레벨 없음 · ArkGrid.Effects (모르는 효과 · 문자 레벨 포함)
        const std::string made{ R"({"ArmoryProfile":{"CombatPower":"1"},"ArmoryEquipment":[],"ArmoryEngraving":{"Effects":[{"Name":"원한","Grade":"전설","Level":2},{"Name":"돌격대장","Grade":"유물","Level":1,"EnhanceLevel":4}]},)"   // 시험 응답 (각인)
            R"("ArkGrid":{"Slots":[{"Index":2,"Name":"질서의 별 코어 : 시험 코어","Point":18,"Grade":"고대","Gems":[]}],"Effects":[{"Name":"공격력","Level":30},{"Name":"보스 피해","Level":52},{"Name":"아군 피해 강화","Level":7},{"Name":"모름","Level":5},{"Name":"추가 피해","Level":"글자"}]}})" };   // 시험 응답
        const Models::CharacterArmory armory{ Services::ParseArmory(std::string_view{ made }) };   // 실제 앱 해석기
        const auto& books{ armory.m_extra.m_books };   // 각인 칸
        const bool isBooks{ books[0].m_name == "원한" && books[0].m_slotLevel == 0 && !books[0].m_isRelic && books[0].m_level == 2   // 두 각인 값 비교
            && books[1].m_name == "돌격대장" && books[1].m_slotLevel == 4 && books[1].m_isRelic && books[1].m_level == 1 };   // 등급 · 슬롯 레벨
        reporter.Check(isBooks, "무기고 2부 · 각인 (전설 = 유물 아님 · EnhanceLevel 없으면 슬롯 0 · 있으면 그 값)", std::format("{} {} · {} {}", books[0].m_slotLevel, books[0].m_isRelic, books[1].m_slotLevel, books[1].m_isRelic));   // 결과
        constexpr std::array<int, Models::ARK_GEM_EFFECT_COUNT> EXPECTED_LEVELS{ 30, 0, 52, 0, 0, 7 };   // 기대 레벨 합
        std::string levels;   // 실제 값
        for (const int level : armory.m_extra.m_arkGemLevels) levels += std::format("{} ", level);   // 기록
        const Core::PhaseCombatState state{ Core::BuildPhaseState(armory) };   // 계산 입력
        const bool isState{ state.m_engravings.size() == 2 && !Core::IsEngravingCounted(state.m_engravings[0]) && Core::IsEngravingCounted(state.m_engravings[1])   // 각인 · 각인 대상 여부
            && state.m_arkCores.size() == 1 && state.m_arkCores[0].m_slotIndex == 2 && state.m_arkCores[0].m_name == "시험 코어" && state.m_arkCores[0].m_points == 18   // 코어 칸 · 이름 · 포인트
            && state.m_arkCores[0].m_grade == Models::ArkCoreGrade::CORE_ANCIENT && state.m_arkGemLevels == EXPECTED_LEVELS };   // 옮겨진 값
        reporter.Check(armory.m_extra.m_arkGemLevels == EXPECTED_LEVELS && isState, "무기고 2부 · ArkGrid.Effects 젬 레벨 합 30/0/52/0/0/7 (모르는 효과 · 문자 레벨 건너뜀) · 코어 → 계산 입력",   // 결과
            std::format("{}· 입력 {}", levels, isState));   // 결과

        // 축소본: 각인 5개의 슬롯 레벨 · 유물 여부
        const std::optional<std::filesystem::path> fixture{ SecondUpdateFixture::FindFixture(reportPath.parent_path(), SecondUpdateFixture::ARMORY_FILE) };   // 축소본
        if (!fixture.has_value()) { reporter.Check(true, "무기고 2부 · 각인 슬롯 (건너뜀)", "축소본 없음"); return; }   // 데이터 없는 PC
        const Models::CharacterArmory sample{ Services::ParseArmory(SecondUpdateFixture::ReadText(*fixture)) };   // 실제 앱 해석기
        struct SlotCase { std::string_view m_name; int m_slot; int m_book; };   // 기대 각인
        constexpr std::array<SlotCase, Models::BOOK_COUNT> CASES{ { { "원한", 7, 0 }, { "돌격대장", 7, 0 }, { "질량 증가", 0, 0 }, { "기습의 대가", 0, 0 }, { "아드레날린", 0, 3 } } };   // 축소본 값
        std::size_t matched{};   // 맞은 수
        for (std::size_t index{}; index < CASES.size(); ++index)   // 각인마다
        {
            const Models::BookState& book{ sample.m_extra.m_books[index] };   // 실제
            if (book.m_name == CASES[index].m_name && book.m_slotLevel == CASES[index].m_slot && book.m_level == CASES[index].m_book && book.m_isRelic) ++matched;   // 일치
        }
        constexpr int FIXTURE_ENGRAVING_STEPS{ 17 };             // 슬롯 레벨 합 14 (7 + 7) + 각인서 단계 합 3
        const double FIXTURE_ENGRAVING_FACTOR{ std::exp(ExpectedRates::ENGRAVING_STEP_RATE * FIXTURE_ENGRAVING_STEPS) };   // 1.114939
        constexpr double FACTOR_TOLERANCE{ 1e-6 };               // 비교 오차
        const Core::PhaseMeasure measure{ Core::MeasurePhaseState(Core::BuildPhaseState(sample)) };   // 잰 값
        reporter.Check(matched == CASES.size() && std::abs(measure.m_engravingFactor - FIXTURE_ENGRAVING_FACTOR) < FACTOR_TOLERANCE && measure.m_arkGridFactor == 1.0,   // 일치 수 · 요소 값
            std::format("무기고 2부 · 축소본 각인 슬롯 7/7/0/0/0 · 모두 유물 · 각인 요소 {:.6f} (아크 그리드 없음 = 1)", FIXTURE_ENGRAVING_FACTOR),   // 검사 이름
            std::format("{}/{} · {:.6f} · {:.6f}", matched, CASES.size(), measure.m_engravingFactor, measure.m_arkGridFactor));   // 결과
    }
}
