module LostArkMultiTool.Core.CombatPhaseModel;  // 2부 전투력 상대 모델 모듈 구현 파일

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Models.CharacterArmory;  // 캐릭터 무기고 모델 가져오기
import LostArkMultiTool.Models.CombatPhaseData;  // 2부 수치 데이터 가져오기

namespace LostArkMultiTool::Core  // 코어 네임스페이스 시작
{
    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        namespace Data = Models::CombatPhaseData;  // 2부 수치 데이터 네임스페이스 별칭

        constexpr double BASE_ATTACK_DIVISOR{ 6.0 };   // 기본 공격력 = √(주스탯 × 무기 공격력 ÷ 6)
        constexpr double PERCENT_SCALE{ 100.0 };       // % → 비율
        constexpr double NO_CHANGE_RATIO{ 1.0 };       // 변화 없음 배율
        constexpr std::string_view DAMAGE_GEM_KIND{ "겁화" };     // 무기고 해석기의 피해 칸 보석 종류 이름 (V11 DamageGem · 1부 겁화)
        constexpr std::string_view LEGACY_DAMAGE_GEM_KIND{ "멸화" };   // 1부 T3 피해 보석 이름 (예전 응답도 피해 칸으로 읽음)
        constexpr std::size_t WEAPON_ATTACK_PART_COUNT{ 4 };          // 기본 효과에 무기 공격력이 있는 부위 수 (무기 · 완갑 · 인장 · 성물)

        // 보석 종류 이름 → 칸 (겁화 · 멸화 = 피해 칸, 그 밖 = 가속 칸)
        [[nodiscard]] PhaseGemSlot ToGemSlot(std::string_view kind) noexcept
        {
            return kind == DAMAGE_GEM_KIND || kind == LEGACY_DAMAGE_GEM_KIND ? PhaseGemSlot::GEM_DAMAGE : PhaseGemSlot::GEM_HASTE;  // 피해 보석이면 피해 칸
        }

        // 장비 하나 → 마력 주입 슬롯 (마력 주입 부위가 아니면 아무것도 안 함)
        void AddSlot(const std::optional<Models::GearItem>& item, std::vector<PhaseSlot>& slots)
        {
            if (!item.has_value()) return;  // 안 낀 부위는 건너뜀
            const std::optional<Data::EnchantGroup> group{ Data::FindEnchantGroup(item->m_type) };  // 보구 / 장신구
            if (!group.has_value()) return;  // 마력 주입 부위가 아니면 건너뜀

            PhaseSlot slot{ item->m_type, item->m_name, item->m_grade, *group, item->m_enchantLevel, item->m_polishStage, {} };  // Type · 이름 · 등급 · 묶음 · 위상 · 연마 단계로 슬롯 생성
            for (const Models::GearEffectLine& effect : item->m_enchantLines)  // 툴팁 마력 주입 줄마다
            {
                PhaseEnchantLine line;  // 줄 하나
                line.m_kind = Data::ParseEnchantKind(effect.m_name);  // 이름 → 종류
                line.m_value = effect.m_value;  // 지금 위상의 수치
                line.m_isPercent = effect.m_isPercent;  // 퍼센트 옵션인지
                line.m_name = effect.m_name;  // 툴팁 이름 그대로
                if (line.m_kind.has_value()) line.m_grade = Data::FindEnchantGrade(*group, *line.m_kind, slot.m_phase, effect.m_value);  // 표에서 등급 찾기 (없으면 nullopt)
                slot.m_lines.push_back(std::move(line));  // 슬롯에 줄 추가
            }
            slots.push_back(std::move(slot));  // 슬롯 목록에 추가
        }

        // 장비 하나 → 연마 부위 (안 낀 부위는 건너뜀)
        void AddPolishPart(const std::optional<Models::GearItem>& item, std::vector<PhasePolishPart>& parts)
        {
            if (!item.has_value()) return;  // 안 낀 부위는 건너뜀
            PhasePolishPart part{ item->m_type, Data::GetPolishGroup(item->m_type), item->m_polishStage, {} };  // Type · 묶음 · 단계로 부위 생성
            for (const Models::GearEffectLine& effect : item->m_polishLines)  // 툴팁 연마 줄마다
            {
                part.m_lines.push_back(PhasePolishLine{ Data::ParsePolishKind(effect.m_name, effect.m_isPercent), effect.m_value, effect.m_isPercent, effect.m_name });  // 종류 · 수치 · % 여부 · 이름으로 줄 추가
            }
            parts.push_back(std::move(part));  // 부위 목록에 추가
        }
    }

    PhaseCombatState BuildPhaseState(const Models::CharacterArmory& armory)  // 무기고 → 2부 계산 입력
    {
        PhaseCombatState state;  // 결과 상태
        state.m_baseMainStat = armory.m_totalMainStat;  // 장비 기본 효과 주스탯 합 (해석기가 모든 장비의 기본 효과 값을 더해 둠)

        // 기본 효과 무기 공격력: 무기 · 완갑 · 인장 · 성물 (V11은 네 부위 모두 "무기 공격력 +N")
        const std::array<const std::optional<Models::GearItem>*, WEAPON_ATTACK_PART_COUNT> weaponParts{   // 무기 공격력이 있는 부위들
            &armory.m_gears[Models::ToGearIndex(Models::GearPart::PART_WEAPON)], &armory.m_vambraceItem, &armory.m_sigilItem, &armory.m_relicItem };
        for (const std::optional<Models::GearItem>* item : weaponParts)  // 부위마다
        {
            if (item->has_value()) state.m_baseWeaponAttack += (*item)->m_weaponAttack;  // 낀 부위의 무기 공격력을 더함
        }

        // 보석: 레벨 · 칸 (종류 목록이 짧으면 가속 칸으로 봄)
        state.m_gemLevels = armory.m_gemLevels;  // 레벨 복사
        state.m_gemSlots.reserve(armory.m_gemLevels.size());  // 개수만큼 메모리 미리 확보
        for (std::size_t index{}; index < armory.m_gemLevels.size(); ++index)  // 보석마다
        {
            state.m_gemSlots.push_back(index < armory.m_gemKinds.size() ? ToGemSlot(armory.m_gemKinds[index]) : PhaseGemSlot::GEM_HASTE);  // 종류 이름으로 칸 결정
        }

        // 마력 주입 슬롯: 목걸이 · 귀걸이 1 · 2 · 반지 1 · 2 · 팔찌 · 인장 · 성물 (장착한 것만, 이 순서 = 화면 · 저장 순서)
        for (const std::optional<Models::GearItem>& accessory : armory.m_accessoryItems) AddSlot(accessory, state.m_slots);  // 장신구 5개
        AddSlot(armory.m_braceletItem, state.m_slots);  // 팔찌
        AddSlot(armory.m_sigilItem, state.m_slots);     // 인장
        AddSlot(armory.m_relicItem, state.m_slots);     // 성물

        // 연마 부위: 무기 · 투구 · 견갑 · 상의 · 하의 · 장갑 · 완갑 · 허리띠 · 장신구 5 · 팔찌 · 인장 · 성물 (장착한 것만)
        for (const std::optional<Models::GearItem>& gear : armory.m_gears) AddPolishPart(gear, state.m_polishParts);  // 무기 · 방어구 6부위
        AddPolishPart(armory.m_vambraceItem, state.m_polishParts);  // 완갑
        AddPolishPart(armory.m_beltItem, state.m_polishParts);      // 허리띠
        for (const std::optional<Models::GearItem>& accessory : armory.m_accessoryItems) AddPolishPart(accessory, state.m_polishParts);  // 장신구 5개
        AddPolishPart(armory.m_braceletItem, state.m_polishParts);  // 팔찌
        AddPolishPart(armory.m_sigilItem, state.m_polishParts);     // 인장
        AddPolishPart(armory.m_relicItem, state.m_polishParts);     // 성물

        state.m_prowess = Models::FindCharacterStat(armory, Data::PROWESS_STAT_TYPE).value_or(0.0);  // 기량 (없으면 0)
        return state;  // 결과 상태 반환
    }

    PhaseMeasure MeasurePhaseState(const PhaseCombatState& state)  // 상태 하나를 잼
    {
        PhaseMeasure measure;  // 잰 값
        measure.m_mainStat = state.m_baseMainStat;  // 주스탯은 기본 효과 합에서 시작

        // 마력 주입: 위상 기본 효과 % + 계산하는 줄(스킬 위력 · 스킬 피해 · 기본 공격력 · 힘민지)
        for (const PhaseSlot& slot : state.m_slots)  // 슬롯마다
        {
            measure.m_baseAttackPercent += Data::GetPhaseBaseAttackPercent(slot.m_group, slot.m_phase);  // 위상 기본 효과 기본 공격력 %
            for (const PhaseEnchantLine& line : slot.m_lines)  // 줄마다
            {
                if (!IsEnchantLineCounted(line)) continue;  // 계산 제외 줄은 건너뜀
                switch (*line.m_kind)  // 종류별로 더할 곳
                {
                    case Data::EnchantKind::KIND_SKILL_POWER:   // 스킬 위력
                    case Data::EnchantKind::KIND_SKILL_DAMAGE:  // 스킬 피해
                        measure.m_skillPercent += line.m_value;  // 스킬 % 합
                        break;
                    case Data::EnchantKind::KIND_BASE_ATTACK:   // 기본 공격력
                        measure.m_flatBaseAttack += line.m_value;  // 기본 공격력 합
                        break;
                    case Data::EnchantKind::KIND_MAIN_STAT:     // 힘 / 민첩 / 지능
                        measure.m_mainStat += line.m_value;  // 주스탯 합
                        break;
                    default:  // 그 밖의 종류는 IsEnchantLineCounted에서 이미 걸러짐
                        break;
                }
            }
        }

        // 연마: 무기 공격력 % · 기본 공격력 · 힘민지 줄
        for (const PhasePolishPart& part : state.m_polishParts)  // 부위마다
        {
            for (const PhasePolishLine& line : part.m_lines)  // 줄마다
            {
                if (!IsPolishLineCounted(line)) continue;  // 계산 제외 줄은 건너뜀
                switch (*line.m_kind)  // 종류별로 더할 곳
                {
                    case Data::PolishKind::KIND_WEAPON_ATTACK_PERCENT:  // 무기 공격력 %
                        measure.m_weaponAttackPercent += line.m_value;  // 무기 공격력 % 합
                        break;
                    case Data::PolishKind::KIND_BASE_ATTACK:  // 기본 공격력
                        measure.m_flatBaseAttack += line.m_value;  // 기본 공격력 합
                        break;
                    case Data::PolishKind::KIND_MAIN_STAT:  // 힘 · 민첩 · 지능
                        measure.m_mainStat += line.m_value;  // 주스탯 합
                        break;
                    default:  // 그 밖의 종류는 IsPolishLineCounted에서 이미 걸러짐
                        break;
                }
            }
        }

        // 보석: 모든 칸의 기본 공격력 % + 피해 칸 (1 + 피해량 %) 평균
        double damageSum{};       // 피해 칸 (1 + 피해량 %) 합
        std::size_t damageCount{};   // 피해 칸 보석 수
        for (std::size_t index{}; index < state.m_gemLevels.size(); ++index)  // 보석마다
        {
            const int level{ state.m_gemLevels[index] };  // 보석 레벨
            measure.m_baseAttackPercent += Data::GetGemBaseAttackPercent(level);  // 슬롯 공용 기본 공격력 %
            const bool isDamage{ index < state.m_gemSlots.size() && state.m_gemSlots[index] == PhaseGemSlot::GEM_DAMAGE };  // 피해 칸인지
            if (!isDamage) continue;  // 가속 칸은 피해량이 없음
            damageSum += NO_CHANGE_RATIO + Data::GetGemDamagePercent(level) / PERCENT_SCALE;  // 1 + 피해량 %
            ++damageCount;  // 피해 칸 수 증가
        }
        if (damageCount > 0) measure.m_gemDamageMean = damageSum / static_cast<double>(damageCount);  // 피해 칸 평균 (없으면 1 그대로)

        // 공격력 요소: 주스탯 · 무기 공격력을 모두 알 때만
        measure.m_weaponAttack = state.m_baseWeaponAttack * (NO_CHANGE_RATIO + measure.m_weaponAttackPercent / PERCENT_SCALE);  // 연마 무기 공격력 % 반영
        if (measure.m_mainStat > 0.0 && measure.m_weaponAttack > 0.0)  // 둘 다 있으면
        {
            const double statAttack{ std::sqrt(measure.m_mainStat * measure.m_weaponAttack / BASE_ATTACK_DIVISOR) };  // √(주스탯 × 무기 공격력 ÷ 6)
            measure.m_attack = (statAttack + measure.m_flatBaseAttack) * (NO_CHANGE_RATIO + measure.m_baseAttackPercent / PERCENT_SCALE);  // (… + 기본 공격력) × (1 + 기본 공격력 %)
        }

        // 기량: 100당 +2.86%
        measure.m_prowessFactor = NO_CHANGE_RATIO + state.m_prowess / Data::PROWESS_POINT_UNIT * Data::PROWESS_DAMAGE_PERCENT_PER_100 / PERCENT_SCALE;  // 1 + 기량 ÷ 100 × 2.86%
        return measure;  // 잰 값 반환
    }

    PhaseCombatResult CalculatePhaseCombat(std::optional<double> actualPower, const PhaseCombatState& current, const PhaseCombatState& target)  // 현재 → 목표 상대 계산
    {
        PhaseCombatResult result;  // 계산 결과
        result.m_actualPower = actualPower;  // 실제 전투력 기록
        result.m_current = MeasurePhaseState(current);  // 현재 상태를 잼
        result.m_target = MeasurePhaseState(target);  // 목표 상태를 잼
        result.m_hasAttackBasis = result.m_current.m_attack > 0.0 && result.m_target.m_attack > 0.0;  // 공격력 요소를 계산할 수 있는지

        const auto ratioOf{ [](PhaseFactorKind kind) { return static_cast<std::size_t>(kind); } };  // 요소 → 배열 번호
        result.m_ratios[ratioOf(PhaseFactorKind::FACTOR_ATTACK)] = result.m_hasAttackBasis ? result.m_target.m_attack / result.m_current.m_attack : NO_CHANGE_RATIO;  // 공격력 (못 재면 1)
        result.m_ratios[ratioOf(PhaseFactorKind::FACTOR_SKILL)] = (NO_CHANGE_RATIO + result.m_target.m_skillPercent / PERCENT_SCALE) / (NO_CHANGE_RATIO + result.m_current.m_skillPercent / PERCENT_SCALE);  // 스킬 위력 · 스킬 피해
        result.m_ratios[ratioOf(PhaseFactorKind::FACTOR_GEM_DAMAGE)] = result.m_target.m_gemDamageMean / result.m_current.m_gemDamageMean;  // 보석 피해량 (평균은 늘 1 이상)
        result.m_ratios[ratioOf(PhaseFactorKind::FACTOR_PROWESS)] = result.m_target.m_prowessFactor / result.m_current.m_prowessFactor;  // 기량 (기량은 0 이상 → 1 이상)

        result.m_totalRatio = std::ranges::fold_left(result.m_ratios, NO_CHANGE_RATIO, std::multiplies<>{});  // 요소 배율을 모두 곱함
        if (actualPower.has_value()) result.m_predictedPower = *actualPower * result.m_totalRatio;  // 실제 전투력이 있으면 예상 전투력
        return result;  // 결과 반환
    }

    void ApplySlotPhase(PhaseSlot& slot, int phase)  // 슬롯 위상 바꾸기
    {
        if (slot.m_phase < Data::MIN_PHASE) return;  // 위상 정보가 없는 슬롯(1부 응답)은 바꾸지 않음
        const int clamped{ std::clamp(phase, Data::MIN_PHASE, Data::MAX_PHASE) };  // 위상 범위로 맞춤
        const double rateRatio{ Data::GetPhaseEffectRate(clamped) / Data::GetPhaseEffectRate(slot.m_phase) };  // 등급을 모르는 줄에 쓸 비례 배율
        for (PhaseEnchantLine& line : slot.m_lines)  // 줄마다
        {
            std::optional<double> tableValue;  // 표에서 찾은 새 수치
            if (line.m_kind.has_value() && line.m_grade.has_value()) tableValue = Data::GetEnchantValue(slot.m_group, *line.m_kind, *line.m_grade, clamped);  // 등급을 알면 표 값
            line.m_value = tableValue.value_or(line.m_value * rateRatio);  // 표 값이 없으면 비례로 옮김
        }
        slot.m_phase = clamped;  // 새 위상 기록
    }

    void ApplyEnchantLine(PhaseSlot& slot, std::size_t lineIndex, Data::EnchantKind kind, Data::EnchantGrade grade)  // 마력 주입 줄 바꾸기
    {
        if (lineIndex >= slot.m_lines.size()) return;  // 범위 밖 줄은 무시 (경계 검사)
        PhaseEnchantLine& line{ slot.m_lines[lineIndex] };  // 바꿀 줄
        line.m_kind = kind;  // 종류
        line.m_grade = grade;  // 등급
        line.m_value = Data::GetEnchantValue(slot.m_group, kind, grade, std::max(slot.m_phase, Data::MIN_PHASE)).value_or(0.0);  // 슬롯 위상의 표 값 (위상 정보가 없으면 1위상 값)
        line.m_isPercent = Data::IsEnchantPercentKind(kind);  // 퍼센트 옵션인지
        line.m_name = std::string{ Data::GetEnchantKindName(kind) };  // 화면 이름
    }

    bool ApplyPolishFlash(PhasePolishPart& part, std::size_t lineIndex, Data::PolishKind kind)  // 연마 줄을 번뜩임 값으로 바꾸기
    {
        if (lineIndex >= part.m_lines.size()) return false;  // 범위 밖 줄은 무시 (경계 검사)
        const std::optional<double> flash{ Data::GetPolishFlashValue(part.m_group, Data::IsPolishSpecialLine(lineIndex), kind) };  // 그 줄 위치의 번뜩임 값
        if (!flash.has_value()) return false;  // 그 줄에 나올 수 없는 종류면 그대로

        PhasePolishLine& line{ part.m_lines[lineIndex] };  // 바꿀 줄
        line.m_kind = kind;  // 종류
        line.m_value = *flash;  // 번뜩임 값
        line.m_isPercent = Data::IsPolishPercentKind(kind);  // % 여부
        line.m_name = std::string{ Data::GetPolishKindName(kind) };  // 화면 이름
        return true;  // 바꿈
    }

    bool IsEnchantLineCounted(const PhaseEnchantLine& line) noexcept  // 마력 주입 줄을 계산에 넣는지
    {
        return line.m_kind.has_value() && Data::IsEnchantDamageKind(*line.m_kind);  // 종류를 알고 딜러 피해 종류일 때
    }

    bool IsPolishLineCounted(const PhasePolishLine& line) noexcept  // 연마 줄을 계산에 넣는지
    {
        return line.m_kind.has_value() && Data::IsPolishDamageKind(*line.m_kind);  // 종류를 알고 딜러 피해 종류일 때
    }
}
