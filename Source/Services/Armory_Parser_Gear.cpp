module LostArkMultiTool.Services.ArmoryParser;  // 무기고 해석기 모듈 구현: 장비 툴팁 글자 → 단계 · 능력치 · 연마 옵션 · 팔찌 · 스톤

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Models.CharacterArmory;  // 장비 모델 가져오기
import LostArkMultiTool.Models.CombatCoefficientData;  // 팔찌 스탯 종류 이름 표 가져오기
import LostArkMultiTool.Models.CombatExtraState;  // 추가 장착 상태 모델 가져오기
import LostArkMultiTool.Models.CombatPhaseData;  // 2부 수치 데이터 (보주 Type)

namespace LostArkMultiTool::Services::ArmoryText  // 모듈 안에서만 쓰는 툴팁 글자 도구 네임스페이스 시작
{
    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        constexpr std::string_view ENCHANT_MARKER{ "[마력 주입]" };        // 툴팁 "[마력 주입] 위상 1단계" (EnchantLevel 칸이 없을 때 대신 읽음)
        constexpr std::string_view ENCHANT_PHASE_TEXT{ "위상" };           // 마력 주입 줄의 위상 글자
        constexpr std::string_view ITEM_LEVEL_TIER_MARKER{ "(티어" };              // V11 장비 툴팁 "아이템 레벨 1785 (티어 4)"의 티어 표시 (예전 "아이템 티어 4"가 없을 때)
        constexpr std::string_view ATTACK_AMPLIFY_MARKER{ "공격 증폭력" };         // V11 슬롯 재련 효과 "공격 증폭력 +1830" (허리띠는 "+609 · 생명 활성력 +350")
        constexpr std::string_view FIXED_DAMAGE_MARKER{ "의 고정 피해" };          // 보주 효과의 고정 피해 표시 글자 (숫자가 바로 앞에 있음)
        constexpr std::string_view PARADISE_POWER_MARKER{ "달성 최대 낙원력" };   // 보주 효과의 낙원력 표시 글자 (앞 = 시즌, 콜론 뒤 = 값)
        constexpr char VALUE_COLON{ ':' };                                         // 낙원력 값 앞의 글자
        constexpr std::string_view ADVANCED_MARKER{ "[상급 재련]" };  // 상급 재련 표시 글자
        constexpr std::string_view ITEM_LEVEL_MARKER{ "아이템 레벨" };  // 장비 아이템 레벨 표시 글자 (툴팁 제목 줄)
        constexpr std::string_view ITEM_TIER_MARKER{ "아이템 티어" };   // 장신구 · 팔찌 · 스톤 티어 표시 글자
        constexpr std::string_view ELA_STAGE_MARKER{ "엘라 부여" };     // 에스더 무기 엘라 단계 표시 글자
        constexpr std::string_view BASIC_EFFECT_MARKER{ "기본 효과" };  // 기본 효과 구간 표시 글자
        constexpr std::string_view EFFECT_WORD{ "효과" };                        // 다음 묶음 제목 ("추가 효과" 등) = 기본 효과 구간 끝
        constexpr std::array<std::string_view, 3> MAIN_STAT_MARKERS{ "힘 +", "민첩 +", "지능 +" };  // 주스탯 표시 글자 (힘 · 민첩 · 지능)
        constexpr std::string_view WEAPON_ATTACK_MARKER{ "무기 공격력 +" };  // 무기 공격력 표시 글자
        constexpr std::string_view BRACELET_LOCKED_MARK{ "bracelet_locked" };       // 고정 줄 (스탯 · 고정 옵션)
        constexpr std::string_view BRACELET_CHANGEABLE_MARK{ "bracelet_changeable" };   // 바꿀 수 있는 옵션 줄의 시작
        constexpr std::string_view STAT_NUMBER_PREFIX{ "+" };  // 스탯 수치 앞 기호

        // 보주 효과: 고정 피해 · 시즌 최대 낙원력 (없는 값은 0 그대로)
        void ReadOrbEffect(std::string_view text, Models::GearItem& item)
        {
            if (const std::size_t damage{ text.find(FIXED_DAMAGE_MARKER) }; damage != std::string_view::npos)  // "…의 고정 피해"가 있으면 (시즌 3 · 4 보주)
            {
                item.m_fixedDamage = static_cast<double>(ReadNumberBefore(text, damage).value_or(0));  // 앞의 숫자 = 고정 피해
            }
            const std::size_t power{ text.find(PARADISE_POWER_MARKER) };  // "달성 최대 낙원력" 위치
            if (power == std::string_view::npos) return;  // 없으면 끝
            item.m_paradiseSeason = static_cast<int>(ReadNumberBefore(text, power).value_or(0));  // "시즌5 달성…" → 5
            const std::size_t colon{ text.find(VALUE_COLON, power) };  // 값 앞의 콜론
            if (colon != std::string_view::npos) item.m_paradisePower = static_cast<double>(ReadNumberAt(text, colon + 1).value_or(0));  // 콜론 뒤의 낙원력
        }

        // 기본 효과 구간 [시작, 끝) (없으면 nullopt)
        [[nodiscard]] std::optional<std::pair<std::size_t, std::size_t>> FindBasicEffect(std::string_view text)
        {
            const std::size_t begin{ text.find(BASIC_EFFECT_MARKER) };  // 기본 효과 시작 위치 찾기
            if (begin == std::string_view::npos) return std::nullopt;  // 없으면 값 없음

            const std::size_t contentBegin{ begin + BASIC_EFFECT_MARKER.size() };  // 내용 시작 위치
            const std::size_t end{ text.find(EFFECT_WORD, contentBegin) };  // 내용 끝 위치 (다음 "효과" 글자)
            return std::pair{ contentBegin, end == std::string_view::npos ? text.size() : end };  // 끝이 없으면 글자 끝까지로 범위 반환
        }

        // 팔찌 스탯 줄 읽기 ("신속 +119" → 신속, 119, 스탯 종류가 아니면 nullopt)
        [[nodiscard]] std::optional<Models::BraceletStat> ParseBraceletStat(std::string_view text)
        {
            const std::size_t space{ text.find(SPACE_CHARACTER) };  // 첫 공백 위치
            if (space == std::string_view::npos) return std::nullopt;  // 공백이 없으면 값 없음

            const std::string_view type{ text.substr(0, space) };  // 스탯 종류 글자
            const std::span<const std::string_view> types{ Models::CombatCoefficientData::GetBraceletStatTypes() };  // 허용되는 팔찌 스탯 종류 목록
            if (Models::IsNone(type) || std::ranges::find(types, type) == types.end()) return std::nullopt;  // 종류가 없음이거나 목록에 없으면 값 없음

            const std::string_view rest{ text.substr(space + 1) };  // 종류 뒤 나머지 글자
            if (!rest.starts_with(STAT_NUMBER_PREFIX)) return std::nullopt;  // "+" 기호가 없으면 값 없음
            const std::optional<long long> value{ ReadNumberAt(rest, 0) };  // 수치 읽기
            if (!value.has_value()) return std::nullopt;  // 수치가 없으면 값 없음
            return Models::BraceletStat{ std::string{ type }, static_cast<int>(*value) };  // 종류와 수치로 팔찌 스탯 반환
        }
    }

    // 태그를 지운 장비 툴팁에서 재련 · 연마 · 위상 단계, 아이템 레벨 · 티어, 공격 증폭력, 보주 효과 읽기
    void ReadGearStages(std::string_view text, Models::GearItem& item)
    {
        item.m_advancedEnhancement = static_cast<int>(ReadNumberAfter(text, ADVANCED_MARKER, 0, text.size()).value_or(0));  // 상급 재련 단계 읽기
        item.m_itemLevel = static_cast<int>(ReadNumberAfter(text, ITEM_LEVEL_MARKER, 0, text.size()).value_or(0));  // 아이템 레벨 읽기 (제목 줄이 먼저 나옴)
        item.m_tier = static_cast<int>(ReadNumberAfter(text, ITEM_TIER_MARKER, 0, text.size()).value_or(0));  // 아이템 티어 읽기 (장비 부위는 없음)
        if (item.m_tier <= 0) item.m_tier = static_cast<int>(ReadNumberAfter(text, ITEM_LEVEL_TIER_MARKER, 0, text.size()).value_or(0));  // V11: "아이템 레벨 1785 (티어 4)"에서 티어 읽기 (없으면 0)
        item.m_elaStage = static_cast<int>(ReadNumberAfter(text, ELA_STAGE_MARKER, 0, text.size()).value_or(0));  // 에스더 엘라 단계 읽기 (없으면 0)
        item.m_polishStage = static_cast<int>(ReadNumberAfter(text, POLISH_STAGE_MARKER, 0, text.size()).value_or(0));  // 연마 단계 "[연마] 2단계" (없으면 0)
        if (const std::size_t enchant{ text.find(ENCHANT_MARKER) }; enchant != std::string::npos)  // "[마력 주입]" 줄이 있으면 (API 칸이 없을 때 대신 쓸 값)
        {
            item.m_enchantLevel = static_cast<int>(ReadNumberAfter(text, ENCHANT_PHASE_TEXT, enchant, text.size()).value_or(0));  // "위상 1단계" → 1 (API EnchantLevel이 있으면 뒤에서 덮어씀)
        }
        item.m_attackAmplify = static_cast<double>(ReadNumberAfter(text, ATTACK_AMPLIFY_MARKER, 0, text.size()).value_or(0));  // V11 슬롯 재련 효과 "공격 증폭력 +1830" (없으면 0)

        if (item.m_type == Models::CombatPhaseData::ORB_TYPE) ReadOrbEffect(text, item);  // 보주면 고정 피해 · 낙원력 읽기
    }

    // 태그를 지운 장비 툴팁에서 주스탯 · 무기 공격력 읽기
    void ReadGearStats(std::string_view text, bool isWeapon, Models::GearItem& item)
    {
        // 주스탯: 기본 효과 구간에서 힘 · 민첩 · 지능 중 처음 나오는 것
        if (const auto basic{ FindBasicEffect(text) }; basic.has_value())  // 기본 효과 구간을 찾으면
        {
            std::size_t firstPosition{ std::string::npos };  // 가장 앞선 표식 위치
            for (const std::string_view marker : MAIN_STAT_MARKERS)  // 주스탯 표식(힘 · 민첩 · 지능)을 순회
            {
                const std::size_t found{ text.find(marker, basic->first) };  // 구간 안에서 표식 찾기
                if (found < basic->second && found < firstPosition)  // 더 앞선 표식이면
                {
                    firstPosition = found;  // 위치 갱신
                    item.m_mainStat = static_cast<double>(ReadNumberAt(text, found + marker.size()).value_or(0));  // 주스탯 기록
                }
            }
            // 무기 공격력: 기본 효과 구간 안에서만 읽음 (V11은 무기뿐 아니라 완갑 · 인장 · 성물 기본 효과에도 "무기 공격력 +N"이 있음, 다른 장비는 줄이 없어 0)
            item.m_weaponAttack = static_cast<double>(ReadNumberAfter(text, WEAPON_ATTACK_MARKER, basic->first, basic->second).value_or(0));  // 기본 효과의 무기 공격력 기록
        }

        // 팔찌(1부 형식): 주스탯이 기본 효과가 아니라 "팔찌 효과" 묶음에 "힘 +12345"처럼 나옴 → 툴팁 전체의 힘 · 민첩 · 지능 줄을 모두 더함
        // V11 팔찌는 "팔찌 효과" 묶음이 없고 기본 효과에 힘 · 민첩 · 지능 세 줄이 모두 나옴 → 전체를 더하면 3배(+ 마력 주입 줄)가 되므로 기본 효과 값을 그대로 씀
        if (item.m_type == BRACELET_TYPE && text.contains(BRACELET_HEADER))  // 1부 형식 팔찌이면
        {
            double braceletStat{};  // 팔찌 주스탯 합계
            for (const std::string_view marker : MAIN_STAT_MARKERS)  // 주스탯 표식을 순회
            {
                for (std::size_t found{ text.find(marker) }; found != std::string::npos; found = text.find(marker, found + marker.size()))  // 툴팁 전체에서 표식이 나오는 곳마다
                {
                    braceletStat += static_cast<double>(ReadNumberAt(text, found + marker.size()).value_or(0));  // 수치를 합산
                }
            }
            item.m_mainStat = braceletStat;  // 합계 기록
        }

        // 기본 효과 구간을 못 찾은 무기는 툴팁 전체에서 무기 공격력 찾기
        if (isWeapon && item.m_weaponAttack <= 0.0)  // 무기 공격력을 못 읽었으면
        {
            item.m_weaponAttack = static_cast<double>(ReadNumberAfter(text, WEAPON_ATTACK_MARKER, 0, text.size()).value_or(0));  // 툴팁 전체에서 무기 공격력 다시 찾기
        }
    }

    // 악세서리: 연마 효과 상자의 줄들 → 옵션 문구
    void ParseAccessoryOptions(const std::string* body, Models::AccessoryState& accessory)
    {
        if (body == nullptr) return;  // 없으면 중단

        std::size_t index{};  // 옵션 칸 번호
        for (const std::string& line : SplitBreaks(*body))  // 줄바꿈 태그로 나눈 줄을 순회
        {
            const std::string text{ CleanLine(line) };  // 태그를 지운 줄
            if (text.empty()) continue;  // 빈 줄이면 건너뜀
            if (index >= Models::ACCESSORY_OPTION_COUNT) break;  // 옵션 칸이 가득 차면 중단
            accessory.m_options[index++] = text;  // 줄 글자를 옵션으로 기록
        }
    }

    // 팔찌: 고정 줄(스탯 · 고정 옵션)과 바꿀 수 있는 옵션 줄 → 스탯 4개 · 옵션 4개
    // 옵션 하나가 문장 여러 줄이면 아이콘이 없는 다음 줄들을 앞 옵션에 이어 붙임
    void ParseBracelet(const std::string* body, Models::ExtraState& extra)  // 팔찌 효과 해석
    {
        if (body == nullptr) return;  // 없으면 중단

        const bool hasMarks{ body->contains(BRACELET_LOCKED_MARK) || body->contains(BRACELET_CHANGEABLE_MARK) };  // 잠금 · 변경 가능 표식이 있는지
        std::size_t statIndex{};  // 스탯 줄 번호
        std::size_t optionIndex{};  // 옵션 줄 번호
        std::string option;  // 이어 붙이는 중인 옵션 글자
        bool isInOption{};  // 옵션을 쓰는 중인지

        const auto flushOption{ [&]  // 쌓인 옵션을 확정하는 람다
        {
            if (isInOption && optionIndex < Models::BRACELET_OPTION_COUNT) extra.m_braceletOptions[optionIndex++] = Models::RemoveSpaces(option);  // 옵션 중이고 칸이 남아 있으면 공백을 지워 기록
            option.clear();  // 옵션 글자 비움
            isInOption = false;  // 옵션 중 표시 해제
        } };

        for (const std::string& line : SplitBreaks(*body))  // 줄을 순회
        {
            const std::string text{ CleanLine(line) };  // 태그를 지운 줄
            if (text.empty()) continue;  // 빈 줄이면 건너뜀

            const bool isLocked{ line.contains(BRACELET_LOCKED_MARK) };  // 잠금 표식 줄인지
            const bool isChangeable{ line.contains(BRACELET_CHANGEABLE_MARK) };  // 변경 가능 표식 줄인지
            if (hasMarks && !isLocked && !isChangeable)  // 표식이 있는 팔찌에서 표식 없는 줄이면
            {
                if (isInOption) option += SPACE_CHARACTER + text;   // 앞 옵션의 다음 문장
                continue;  // 이어지는 줄이므로 다음으로
            }

            flushOption();  // 이전 옵션 확정
            if (!isChangeable)  // 변경 가능 줄이 아니면
            {
                if (const std::optional<Models::BraceletStat> stat{ ParseBraceletStat(text) }; stat.has_value())  // 스탯 줄로 해석 시도
                {
                    if (statIndex < Models::BRACELET_STAT_COUNT) extra.m_braceletStats[statIndex++] = *stat;  // 스탯 칸이 남아 있으면 기록
                    continue;  // 다음 줄로
                }
            }
            option = text;  // 새 옵션 시작
            isInOption = true;  // 옵션 중 표시
        }
        flushOption();  // 마지막 옵션 확정
    }

    // 스톤: 툴팁 글자의 "[각인] Lv.N" 앞 두 줄 (세 번째는 감소 각인)
    void ParseStone(std::string_view strippedText, Models::ExtraState& extra)  // 어빌리티 스톤 해석
    {
        const std::vector<std::pair<std::string, int>> tags{ FindLevelTags(strippedText) };  // "[이름] Lv.N" 태그 목록
        for (std::size_t index{}; index < Models::STONE_LINE_COUNT && index < tags.size(); ++index)  // 스톤 줄 수만큼 순회
        {
            extra.m_stone[index] = Models::StoneLine{ tags[index].first, tags[index].second };  // 이름과 레벨로 스톤 줄 기록
        }
    }
}
