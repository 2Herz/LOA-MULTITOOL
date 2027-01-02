module LostArkMultiTool.Core.CombatPhaseModel;  // 2부 전투력 상대 모델 모듈 구현 파일

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Models.CharacterArmory;  // 캐릭터 무기고 모델 가져오기
import LostArkMultiTool.Models.CombatExtraState;  // 역할(딜러 · 서포터) · 각인 · 아크 그리드 상태 가져오기
import LostArkMultiTool.Models.CombatPhaseData;  // 2부 수치 데이터 가져오기

namespace LostArkMultiTool::Core  // 코어 네임스페이스 시작
{
    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        namespace Data = Models::CombatPhaseData;  // 2부 수치 데이터 네임스페이스 별칭

        constexpr double BASE_ATTACK_DIVISOR{ 6.0 };   // 기본 공격력 = √(주스탯 × 무기 공격력 ÷ 6)
        constexpr double PERCENT_SCALE{ 100.0 };       // % → 비율
        constexpr double NO_CHANGE_RATIO{ 1.0 };       // 변화 없음 배율

        // ===== 계수 (70레벨 딜러 3,123명 · 서포터 621명의 실제 전투력에 맞춘 값, 같은 식의 도구: tools/Combat-Model.py) =====
        constexpr double MAIN_STAT_BONUS{ 1.09 };         // 주스탯 배율 (아바타 8% + 펫 1%, 장비 합에는 안 들어 있음)
        constexpr double PET_ATTACK_PERCENT{ 1.0 };       // 펫 기본 공격력 % (장비 합에는 안 들어 있음)
        constexpr double AMPLIFY_DIVISOR{ 14000.0 };      // 공격 증폭력 ÷ 이 값 = 늘어나는 비율
        constexpr double SKILL_DAMAGE_WEIGHT{ 1.0 };      // 딜러 스킬 피해 가중치
        constexpr double SKILL_POWER_WEIGHT{ 1.35 };      // 딜러 스킬 위력 가중치
        constexpr double SUPPORT_DAMAGE_WEIGHT{ 3.0 };    // 서포터 스킬 피해 지원 가중치 (표에 없는 수치에 씀)
        constexpr double SUPPORT_POWER_WEIGHT{ 4.05 };    // 서포터 스킬 위력 지원 가중치 (표에 없는 수치에 씀)
        constexpr double POLISH_SPECIAL_RATE{ 0.0002 };   // 연마 특수 효과 1점의 몫 (네 종류가 같음)
        constexpr double CUT_TOLERANCE{ 1e-6 };           // 소수 둘째 자리로 자를 때 부동소수 오차 여유
        constexpr double CORE_ROUND_UNIT{ 10000.0 };      // 코어 배율은 소수 넷째 자리로 반올림

        // 서포터 마력 주입 한 줄의 1위상 몫 (툴팁 수치 0.01% 단위 → 전투력에 들어가는 %, 장신구는 보구의 3분의 1 크기)
        struct SupportLineShare  // 줄 하나의 몫 구조체
        {
            int m_units{};       // 1위상 툴팁 수치 (0.01% 단위)
            double m_share{};    // 1위상에서 전투력에 들어가는 %
        };
        using SupportLineTable = std::array<SupportLineShare, 5>;   // 등급 다섯 개
        constexpr SupportLineTable RELIC_DAMAGE_SHARES{ { { 8, 0.24 }, { 11, 0.33 }, { 14, 0.42 }, { 37, 1.11 }, { 50, 1.50 } } };       // 보구 스킬 피해 지원
        constexpr SupportLineTable RELIC_POWER_SHARES{ { { 11, 0.4448 }, { 15, 0.5883 }, { 18, 0.7670 }, { 37, 1.5010 }, { 50, 2.0261 } } };   // 보구 스킬 위력 지원
        constexpr SupportLineTable ACCESSORY_DAMAGE_SHARES{ { { 3, 0.08 }, { 4, 0.11 }, { 5, 0.14 }, { 12, 0.37 }, { 17, 0.50 } } };      // 장신구 스킬 피해 지원
        constexpr SupportLineTable ACCESSORY_POWER_SHARES{ { { 4, 0.1482667 }, { 5, 0.1961 }, { 6, 0.2556667 }, { 12, 0.5003333 }, { 17, 0.6753667 } } };   // 장신구 스킬 위력 지원

        // 보석 한 개의 몫 (칸 번호 = 레벨, 배율 = 1 + 모든 보석의 합, 피해 칸 · 가속 칸 · 두 역할이 같음)
        constexpr std::array<double, static_cast<std::size_t>(Data::MAX_GEM_LEVEL) + 1> GEM_RATES{   // 0번 칸 = 보석 없음
            0.0, 0.0103, 0.0149, 0.0197, 0.0248, 0.0301,                    // 없음 · 1 ~ 5레벨
            0.0357, 0.0416, 0.0477, 0.0542, 0.0610, 0.0682, 0.0719 };       // 6 ~ 12레벨

        // 각인 하나의 배율 = 1 + 비중 × (0.15 + 0.0075 × (각인서 단계 + 슬롯 레벨)), 서포터 각인은 모두 비중 1
        constexpr double ENGRAVING_BASE{ 0.15 };            // 0단계 · 0레벨 유물 각인의 몫
        constexpr double ENGRAVING_STEP{ 0.0075 };          // 각인서 단계 · 슬롯 레벨 하나의 몫
        constexpr double FULL_ENGRAVING_WEIGHT{ 1.0 };      // 보통 각인 비중
        constexpr double HALF_ENGRAVING_WEIGHT{ 0.5 };      // 절반만 들어가는 각인 비중
        constexpr double SMALL_ENGRAVING_WEIGHT{ 1.0 / 6.0 };   // 6분의 1만 들어가는 각인 비중
        constexpr double NO_ENGRAVING_WEIGHT{ 0.0 };        // 전투력에 안 들어가는 각인 비중 (각성 · 유효 각인이 아닌 각인)
        constexpr std::array<std::string_view, 2> SMALL_ENGRAVINGS{ "승부사", "구슬동자" };   // 6분의 1만 들어가는 딜러 각인
        constexpr std::array<std::string_view, 3> HALF_ENGRAVINGS{ "부러진 뼈", "시선 집중", "마나의 흐름" };   // 절반만 들어가는 딜러 각인
        constexpr std::array<std::string_view, 19> FULL_ENGRAVINGS{   // 모두 들어가는 딜러 유효 각인 (공지 유효 각인에서 각성 · 절반 각인 제외)
            "결투의 대가", "기습의 대가", "달인의 저력", "돌격대장", "마나 효율 증가", "바리케이드", "속전속결", "슈퍼 차지", "아드레날린", "안정된 상태",
            "약자 무시", "에테르 포식자", "예리한 둔기", "원한", "저주받은 인형", "정밀 단도", "질량 증가", "추진력", "타격의 대가" };

        // 코어 칸마다의 몫 (배율 = 1 + 몫)
        struct CoreRates  // 코어 칸 하나의 몫 구조체
        {
            double m_low{};    // 10 ~ 13P 몫
            double m_middle{}; // 14 ~ 16P 몫
            double m_high{};   // 17P 유물 몫
        };
        constexpr int LOW_CORE_POINT{ 10 };       // 첫 효과가 켜지는 포인트
        constexpr int MIDDLE_CORE_POINT{ 14 };    // 둘째 효과가 켜지는 포인트
        constexpr std::size_t CHAOS_STAR_INDEX{ 5 };   // 혼돈의 별 칸 번호 (공격력 · 무기 공격력으로 따로 계산)
        constexpr std::array<CoreRates, 5> DEALER_CORE_RATES{ {   // 코어 칸 번호 순서 (혼돈의 별은 제외)
            { 0.015, 0.040, 0.075 },      // 질서의 해
            { 0.015, 0.040, 0.075 },      // 질서의 달
            { 0.010, 0.025, 0.045 },      // 질서의 별
            { 0.005, 0.010, 0.027 },      // 혼돈의 해
            { 0.005, 0.010, 0.025 } } };  // 혼돈의 달
        constexpr double ANCIENT_CORE_RATE{ 0.010 };        // 고대 코어가 17P부터 더 받는 몫
        constexpr double CORE_POINT_RATE{ 0.005 / 3.0 };    // 17P를 넘은 포인트 하나의 몫 (20P에서 0.005)

        // 혼돈의 별 "공격" · "무기" 코어 효과 (툴팁 값, 다른 종류는 전투력에 안 들어감)
        struct ChaosStarRates  // 혼돈의 별 효과 표 구조체
        {
            std::string_view m_name;       // 코어 이름
            double m_lowFlat{};            // 10P 고정 수치
            double m_middlePercent{};      // 14P %
            double m_relicPercent{};       // 유물 17P %
            double m_relicFlat{};          // 유물 17P 고정 수치
            double m_ancientPercent{};     // 고대 17P %
            double m_ancientFlat{};        // 고대 17P 고정 수치
            double m_pointPercent{};       // 18 ~ 20P 포인트마다 %
        };
        constexpr ChaosStarRates CHAOS_STAR_ATTACK{ "공격", 900.0, 0.55, 1.10, 1800.0, 1.65, 2700.0, 0.16 };     // 공격력
        constexpr ChaosStarRates CHAOS_STAR_WEAPON{ "무기", 1300.0, 0.75, 1.50, 2600.0, 2.25, 3900.0, 0.23 };    // 무기 공격력

        constexpr std::array<CoreRates, 5> SUPPORT_CORE_RATES{ {   // 서포터 코어 칸 번호 순서 (혼돈의 해 17P만 딜러와 다름)
            { 0.015, 0.040, 0.075 },      // 질서의 해
            { 0.015, 0.040, 0.075 },      // 질서의 달
            { 0.010, 0.025, 0.045 },      // 질서의 별
            { 0.005, 0.010, 0.025 },      // 혼돈의 해
            { 0.005, 0.010, 0.025 } } };  // 혼돈의 달
        constexpr CoreRates SUPPORT_STAR_RATES{ 0.0010, 0.0021, 0.0064 };   // 서포터 혼돈의 별 "무기"가 따로 곱하는 몫 (무기 공격력에도 들어감)
        constexpr double SUPPORT_ANCIENT_STAR_RATE{ 0.0021 };               // 서포터 고대 별이 17P부터 더 받는 몫
        constexpr double SUPPORT_STAR_POINT_RATE{ 0.0005 };                 // 서포터 별의 17P를 넘은 포인트 하나의 몫

        // 등급마다 효과가 켜지는 최고 포인트 (전설은 14P, 영웅은 10P 효과까지)
        constexpr int EPIC_CORE_POINT_CAP{ 13 };         // 영웅 코어 최고 포인트
        constexpr int LEGENDARY_CORE_POINT_CAP{ 16 };    // 전설 코어 최고 포인트

        // 젬 효과가 들어가는 비중 (배율 = 1 + 비중 × 젬 %, ARK_GEM_EFFECT_NAMES 순서, 0 = 계산 안 함)
        constexpr std::array<double, Models::ARK_GEM_EFFECT_COUNT> DEALER_GEM_WEIGHTS{ 1.0, 1.0, 1.0, 0.0, 0.0, 0.0 };      // 딜러 (공격력 · 추가 피해 · 보스 피해)
        constexpr std::array<double, Models::ARK_GEM_EFFECT_COUNT> SUPPORTER_GEM_WEIGHTS{ 0.0, 0.0, 0.0, 0.485, 1.0 / 1.2, 1.0 };   // 서포터 (낙인력 · 아군 공격 강화 · 아군 피해 강화)
        constexpr std::size_t ATTACK_GEM_EFFECT{ 0 };   // 젬 공격력 % 효과 번호 (혼돈의 별 공격력 %와 더해짐)
        constexpr std::size_t ROLE_ARK_GEM_COUNT{ 3 };   // 역할마다 쓰는 젬 효과 수
        constexpr std::array<std::size_t, ROLE_ARK_GEM_COUNT> DEALER_ARK_GEMS{ 0, 2, 1 };      // 딜러 젬 효과 번호 (공격력 · 보스 피해 · 추가 피해)
        constexpr std::array<std::size_t, ROLE_ARK_GEM_COUNT> SUPPORTER_ARK_GEMS{ 5, 4, 3 };   // 서포터 젬 효과 번호 (아군 피해 강화 · 아군 공격 강화 · 낙인력)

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

        // 보주 → 전투력 점수(더하는 값) · 기본 공격력 (안 꼈으면 그대로)
        void ReadOrb(const Models::CharacterArmory& armory, PhaseCombatState& state)
        {
            if (!armory.m_orbItem.has_value()) return;  // 안 꼈으면 끝
            const Models::GearItem& orb{ *armory.m_orbItem };  // 낀 보주
            const auto found{ std::ranges::find_if(Data::ORB_SCORE_WEIGHTS, [&orb](const Data::OrbScoreWeight& item) { return orb.m_name.contains(item.m_name); }) };  // 이름으로 보주 종류 찾기
            const double weight{ found != Data::ORB_SCORE_WEIGHTS.end() ? found->m_weight : Data::DEFAULT_ORB_WEIGHT };  // 점수로 받는 몫
            state.m_orbScore = orb.m_fixedDamage / Data::ORB_DAMAGE_PER_SCORE * weight;  // 고정 피해 → 점수 (시즌 5 보주는 고정 피해가 없어 0)
            if (orb.m_paradiseSeason == Data::FLAT_ATTACK_ORB_SEASON) state.m_orbFlatAttack = Data::ORB_BASE_FLAT_ATTACK + Data::ORB_ATTACK_PER_PARADISE * orb.m_paradisePower;  // 시즌 5 보주의 기본 공격력
            const double power{ armory.m_combatPower.value_or(0.0) };  // 실제 전투력 (모르면 0)
            if (power > state.m_orbScore) state.m_orbShare = state.m_orbScore / power;  // 점수가 차지하는 비율 (전투력이 더 클 때만 → 0으로 나누지 않음)
        }

        // 장비 하나 → 연마 부위 (안 낀 부위는 건너뜀)
        void AddPolishPart(const std::optional<Models::GearItem>& item, std::vector<PhasePolishPart>& parts)
        {
            if (!item.has_value()) return;  // 안 낀 부위는 건너뜀
            PhasePolishPart part{ item->m_type, Data::GetPolishGroup(item->m_type), item->m_polishStage, {} };  // Type · 묶음 · 단계로 부위 생성
            part.m_gradeName = item->m_grade;  // 등급 이름
            part.m_baseEffect = part.m_group == Data::PolishGroup::GROUP_WEAPON ? item->m_weaponAttack : item->m_mainStat;  // 기본 효과 (무기 · 완갑 · 인장 · 성물 = 무기 공격력, 나머지 = 힘민지)
            part.m_basePercent = item->m_baseEffectPercent;  // 추가 효과 "장비 기본 효과 +N%"
            part.m_grade = Data::FindGearGrade(item->m_grade, item->m_baseEffectPercent, item->m_elaStage);  // 현재 등급 칸 번호 (모르는 등급이면 없음)
            for (const Models::GearEffectLine& effect : item->m_polishLines)  // 툴팁 연마 줄마다
            {
                part.m_lines.push_back(PhasePolishLine{ Data::ParsePolishKind(effect.m_name, effect.m_isPercent), effect.m_value, effect.m_isPercent, effect.m_name });  // 종류 · 수치 · % 여부 · 이름으로 줄 추가
            }
            parts.push_back(std::move(part));  // 부위 목록에 추가
        }

        // 장비 하나 → 슬롯 재련 부위 (안 낀 부위 · 재련 부위가 아니면 건너뜀)
        void AddRefinePart(const std::optional<Models::GearItem>& item, std::vector<PhaseRefinePart>& parts)
        {
            if (!item.has_value()) return;  // 안 낀 부위는 건너뜀
            const std::optional<Data::RefineGroup> group{ Data::FindRefineGroup(item->m_type) };  // 무기 · 완갑 / 방어구
            if (!group.has_value()) return;  // 재련 부위가 아니면 건너뜀

            // 단계 = m_enhancement (V11 EnhanceLevel, 툴팁 "[재련] N단계"와 같은 값), 증폭력 = 툴팁 값 (못 읽으면 단계의 표 값)
            const double amplify{ item->m_attackAmplify > 0.0 ? item->m_attackAmplify : Data::GetAttackAmplify(*group, item->m_enhancement) };  // 현재 공격 증폭력
            parts.push_back(PhaseRefinePart{ item->m_type, *group, item->m_enhancement, amplify });  // Type · 묶음 · 단계 · 증폭력으로 부위 추가
        }

        // % 합 → 1 + 비율
        [[nodiscard]] double ToRate(double percent) noexcept
        {
            return NO_CHANGE_RATIO + percent / PERCENT_SCALE;  // 9.5% → 1.095
        }

        // 소수 둘째 자리에서 버림 (게임 표시와 같은 방식)
        [[nodiscard]] double CutPercent(double percent) noexcept  // % 버림
        {
            return std::floor(percent * PERCENT_SCALE + CUT_TOLERANCE) / PERCENT_SCALE;  // 부동소수 오차만큼 여유를 두고 버림
        }

        // 마력 주입 스킬 줄 하나가 전투력에 들어가는 % = 1위상 몫 × 위상 배율을 소수 둘째 자리에서 버림
        [[nodiscard]] double GetSkillLineEffect(const PhaseSlot& slot, double value, bool isPower, bool isSupporter)  // 스킬 줄 몫 조회
        {
            const double rate{ Data::GetPhaseEffectRate(slot.m_phase) };  // 위상 배율 (1위상 = 1)
            const double units{ std::ceil(value * PERCENT_SCALE / rate - CUT_TOLERANCE) };  // 툴팁 수치 → 1위상 수치 (0.01% 단위, 버리기 전으로 되돌리므로 올림)
            const double base{ units / PERCENT_SCALE };  // 1위상 %
            if (!isSupporter) return CutPercent((isPower ? SKILL_POWER_WEIGHT : SKILL_DAMAGE_WEIGHT) * base * rate);  // 딜러: 계수 × 1위상 % × 위상 배율

            const bool isRelic{ slot.m_group == Data::EnchantGroup::GROUP_RELIC };  // 보구인지
            const SupportLineTable& table{ isPower ? (isRelic ? RELIC_POWER_SHARES : ACCESSORY_POWER_SHARES) : (isRelic ? RELIC_DAMAGE_SHARES : ACCESSORY_DAMAGE_SHARES) };  // 줄에 맞는 표
            const auto found{ std::ranges::find(table, static_cast<int>(units), &SupportLineShare::m_units) };  // 1위상 수치로 찾기
            const double share{ found != table.end() ? found->m_share : (isPower ? SUPPORT_POWER_WEIGHT : SUPPORT_DAMAGE_WEIGHT) * base };  // 표에 없으면 가중치로 계산
            return CutPercent(share * rate);  // 위상 배율을 곱하고 버림
        }

        // 목표 단계 · 등급의 기본 효과 증가분 = 목표 기본 효과 × (1 + 목표 %) − 현재 기본 효과 × (1 + 현재 %)
        [[nodiscard]] double GetEffectIncrease(const PhasePolishPart& target, const PhasePolishPart& current) noexcept
        {
            const bool isGradeChanged{ target.m_grade != current.m_grade && target.m_grade.has_value() && current.m_grade.has_value() };  // 등급을 바꿨는지
            if (!isGradeChanged && target.m_stage == current.m_stage) return current.m_effectIncrease;  // 현재 그대로면 현재 값

            int gradeSteps{};  // 오르내린 등급 단계 수
            double scaleRatio{ NO_CHANGE_RATIO };  // 등급 단계로 설명되지 않는 배율의 비 (에스더로 바꾸거나 에스더에서 바꿀 때만 1이 아님)
            double goalPercent{ current.m_basePercent };  // 목표 장비 기본 효과 % (등급을 안 바꾸면 현재 %)
            if (isGradeChanged)  // 등급을 바꿨으면
            {
                const Data::GearGradeOption& goal{ Data::GEAR_GRADE_OPTIONS[*target.m_grade] };  // 목표 등급 (번호는 ApplyGearGrade가 확인)
                const Data::GearGradeOption& now{ Data::GEAR_GRADE_OPTIONS[*current.m_grade] };  // 현재 등급
                gradeSteps = goal.m_step - now.m_step;  // 목표 − 현재
                scaleRatio = goal.m_effectScale / now.m_effectScale;  // 목표 ÷ 현재 (배율은 모두 1 이상)
                goalPercent = goal.m_basePercent;  // 목표 등급의 %
            }
            const double goalEffect{ std::round(current.m_baseEffect * std::pow(Data::POLISH_STAGE_RATIO, target.m_stage - current.m_stage) * std::pow(Data::GEAR_GRADE_RATIO, gradeSteps) * scaleRatio) };  // 목표 기본 효과 (툴팁처럼 정수)
            return goalEffect * ToRate(goalPercent) - current.m_baseEffect * ToRate(current.m_basePercent);  // %까지 곱한 차이
        }

        // 목표 등급 · 단계에 맞게 효과 줄 수를 맞춤 (고대 · 에스더는 1단계마다 1줄, 그 밖의 등급은 줄 없음)
        void SyncPolishLines(PhasePolishPart& target, const PhasePolishPart& current)
        {
            const bool isUnchanged{ target.m_grade == current.m_grade && target.m_stage == current.m_stage };  // 등급 · 단계가 현재 그대로인지
            const std::string_view gradeName{ target.m_grade.has_value() ? Data::GEAR_GRADE_OPTIONS[*target.m_grade].m_gradeName : std::string_view{ target.m_gradeName } };  // 목표 등급 이름
            const std::size_t openedCount{ Data::HasPolishLines(gradeName) ? static_cast<std::size_t>(target.m_stage) : 0 };  // 열리는 줄 수
            const std::size_t lineCount{ isUnchanged ? current.m_lines.size() : openedCount };  // 현재 그대로면 읽은 줄 수
            if (target.m_lines.size() > lineCount) target.m_lines.erase(target.m_lines.begin() + static_cast<std::ptrdiff_t>(lineCount), target.m_lines.end());  // 닫히는 줄은 뺌
            while (target.m_lines.size() < lineCount)  // 모자라면 채움
            {
                const std::size_t index{ target.m_lines.size() };  // 채울 줄 번호
                target.m_lines.push_back(index < current.m_lines.size() ? current.m_lines[index] : MakeOpenedPolishLine());  // 지금 있는 줄이면 그 줄, 새로 열리면 확률 평균 줄
            }
        }

        // 딜러 각인 이름 → 비중
        [[nodiscard]] double GetEngravingWeight(std::string_view name) noexcept  // 각인 비중 조회
        {
            if (std::ranges::contains(FULL_ENGRAVINGS, name)) return FULL_ENGRAVING_WEIGHT;  // 유효 각인
            if (std::ranges::contains(HALF_ENGRAVINGS, name)) return HALF_ENGRAVING_WEIGHT;  // 절반 각인
            return std::ranges::contains(SMALL_ENGRAVINGS, name) ? SMALL_ENGRAVING_WEIGHT : NO_ENGRAVING_WEIGHT;  // 6분의 1 각인 · 그 밖은 0
        }

        // 각인 요소: 각인마다의 배율을 곱함 (서포터 각인은 모두 비중 1, 계산 제외 각인은 건너뜀)
        [[nodiscard]] double MeasureEngravings(const PhaseCombatState& state)  // 각인 요소 재기
        {
            double factor{ NO_CHANGE_RATIO };  // 배율 곱
            for (const PhaseEngraving& engraving : state.m_engravings)  // 각인마다
            {
                if (!IsEngravingCounted(engraving)) continue;  // 자료 범위 밖이면 건너뜀
                const double steps{ static_cast<double>(engraving.m_bookLevel + engraving.m_slotLevel) };  // 각인서 단계 + 슬롯 레벨
                const double weight{ state.m_isSupporter ? FULL_ENGRAVING_WEIGHT : GetEngravingWeight(engraving.m_name) };  // 각인 비중
                factor *= NO_CHANGE_RATIO + weight * (ENGRAVING_BASE + ENGRAVING_STEP * steps);  // 각인 하나의 배율
            }
            return factor;  // 배율 (각인이 없으면 1)
        }

        // 등급 상한까지 맞춘 코어 포인트 (0 ~ 20)
        [[nodiscard]] int GetCorePoints(const PhaseArkCore& core) noexcept  // 효과를 볼 포인트 조회
        {
            const int cap{ core.m_grade == Models::ArkCoreGrade::CORE_EPIC ? EPIC_CORE_POINT_CAP
                : core.m_grade == Models::ArkCoreGrade::CORE_LEGENDARY ? LEGENDARY_CORE_POINT_CAP : Data::MAX_ARK_CORE_POINT };  // 등급 상한
            return std::clamp(core.m_points, 0, cap);  // 상한을 넘은 포인트는 효과 없음
        }

        // 코어 하나 → 몫 (소수 넷째 자리 반올림, 10P 미만 · 모르는 칸 · 딜러의 혼돈의 별은 0)
        [[nodiscard]] double GetCoreRate(const PhaseArkCore& core, bool isSupporter) noexcept  // 코어 몫 조회
        {
            const bool isSupportStar{ isSupporter && core.m_slotIndex == CHAOS_STAR_INDEX && core.m_name == CHAOS_STAR_WEAPON.m_name };  // 서포터의 "무기" 별인지
            const std::array<CoreRates, 5>& table{ isSupporter ? SUPPORT_CORE_RATES : DEALER_CORE_RATES };  // 역할에 맞는 표
            const int points{ GetCorePoints(core) };  // 등급 상한까지 맞춘 포인트
            if (points < LOW_CORE_POINT || (!isSupportStar && core.m_slotIndex >= table.size())) return 0.0;  // 효과가 안 켜진 코어 · 표에 없는 칸
            const CoreRates& rates{ isSupportStar ? SUPPORT_STAR_RATES : table[core.m_slotIndex] };  // 이 칸의 표
            if (points < MIDDLE_CORE_POINT) return rates.m_low;  // 10 ~ 13P
            if (points < Data::MIN_ARK_CORE_POINT) return rates.m_middle;  // 14 ~ 16P
            const double ancientRate{ core.m_grade != Models::ArkCoreGrade::CORE_ANCIENT ? 0.0 : isSupportStar ? SUPPORT_ANCIENT_STAR_RATE : ANCIENT_CORE_RATE };  // 고대 몫
            const double pointRate{ isSupportStar ? SUPPORT_STAR_POINT_RATE : CORE_POINT_RATE };  // 17P를 넘은 포인트 하나의 몫
            const double rate{ rates.m_high + ancientRate + static_cast<double>(points - Data::MIN_ARK_CORE_POINT) * pointRate };  // 17 ~ 20P
            return std::round(rate * CORE_ROUND_UNIT) / CORE_ROUND_UNIT;  // 소수 넷째 자리 반올림
        }

        // 아크 그리드 코어 몫: 칸마다의 배율을 곱함
        [[nodiscard]] double MeasureArkCores(const PhaseCombatState& state)  // 코어 몫 재기
        {
            double factor{ NO_CHANGE_RATIO };  // 배율 곱
            for (const PhaseArkCore& core : state.m_arkCores) factor *= NO_CHANGE_RATIO + GetCoreRate(core, state.m_isSupporter);  // 코어마다
            return factor;  // 배율 (코어가 없으면 1)
        }

        // 혼돈의 별 코어가 주는 고정 수치 · % (이름이 다르면 0)
        struct ChaosStarBonus  // 혼돈의 별 효과 합 구조체
        {
            double m_flat{};      // 고정 수치
            double m_percent{};   // %
        };
        [[nodiscard]] ChaosStarBonus GetChaosStarBonus(const PhaseCombatState& state, const ChaosStarRates& rates) noexcept  // 혼돈의 별 효과 재기
        {
            ChaosStarBonus bonus;  // 효과 합
            if (state.m_isSupporter && &rates == &CHAOS_STAR_ATTACK) return bonus;  // 서포터는 공격력 효과가 전투력에 안 들어감 (무기 공격력만)
            for (const PhaseArkCore& core : state.m_arkCores)  // 코어마다
            {
                if (core.m_slotIndex != CHAOS_STAR_INDEX || core.m_name != rates.m_name) continue;  // 이 종류의 혼돈의 별이 아니면 건너뜀
                const int points{ GetCorePoints(core) };  // 등급 상한까지 맞춘 포인트
                if (points >= LOW_CORE_POINT) bonus.m_flat += rates.m_lowFlat;  // 10P 효과
                if (points >= MIDDLE_CORE_POINT) bonus.m_percent += rates.m_middlePercent;  // 14P 효과
                if (points < Data::MIN_ARK_CORE_POINT) continue;  // 17P 미만이면 여기까지
                const bool isAncient{ core.m_grade == Models::ArkCoreGrade::CORE_ANCIENT };  // 고대인지
                bonus.m_flat += isAncient ? rates.m_ancientFlat : rates.m_relicFlat;  // 17P 고정 수치
                bonus.m_percent += (isAncient ? rates.m_ancientPercent : rates.m_relicPercent)  // 17P %
                    + static_cast<double>(points - Data::MIN_ARK_CORE_POINT) * rates.m_pointPercent;  // 18 ~ 20P %
            }
            return bonus;  // 효과 합 반환
        }

        // 혼돈의 별 배율: 무기 공격력은 √ 안에, 고정 공격력은 증폭력까지 곱한 공격력에, 공격력 %는 젬 공격력 %와 더함
        [[nodiscard]] double MeasureChaosStar(const PhaseCombatState& state, const PhaseMeasure& measure, double baseWeaponAttack)  // 혼돈의 별 몫 재기
        {
            const ChaosStarBonus attack{ GetChaosStarBonus(state, CHAOS_STAR_ATTACK) };   // 공격 코어 효과
            const ChaosStarBonus weapon{ GetChaosStarBonus(state, CHAOS_STAR_WEAPON) };   // 무기 코어 효과
            const double gemPercent{ measure.m_arkGemPercents[ATTACK_GEM_EFFECT] };       // 젬 공격력 %
            double factor{ ToRate(gemPercent + attack.m_percent) / ToRate(gemPercent) };  // 공격력 % 몫 (코어가 없으면 1)
            if (measure.m_attack <= 0.0) return factor;  // 공격력을 못 재면 % 몫만
            const double weaponAttack{ (baseWeaponAttack + weapon.m_flat) * ToRate(measure.m_weaponAttackPercent + weapon.m_percent) };  // 코어까지 넣은 무기 공격력
            const double statRate{ measure.m_mainStat * MAIN_STAT_BONUS / BASE_ATTACK_DIVISOR };  // 주스탯 몫
            const double baseGain{ (std::sqrt(statRate * weaponAttack) - std::sqrt(statRate * measure.m_weaponAttack)) * ToRate(measure.m_baseAttackPercent + PET_ATTACK_PERCENT) };  // 무기 코어로 늘어난 공격력
            factor *= (measure.m_attack + baseGain + attack.m_flat / measure.m_amplifyFactor) / measure.m_attack;  // 고정 공격력은 증폭력을 받지 않아서 나눠 둠
            return factor;  // 혼돈의 별 배율
        }

        // 보석 한 개 → 몫 (피해 칸 · 가속 칸 · 두 역할이 같은 표)
        [[nodiscard]] double GetGemRate(int level) noexcept  // 보석 한 개 몫
        {
            if (level < Data::MIN_GEM_LEVEL) return 0.0;  // 보석 없음 · 잘못된 레벨은 0
            return GEM_RATES[static_cast<std::size_t>(std::min(level, Data::MAX_GEM_LEVEL))];  // 레벨 = 칸 번호 (최고 레벨을 넘으면 최고 레벨로 맞춤)
        }

        // 마력 주입 한 줄을 종류에 맞는 합에 더함 (계산하는 줄만 부름, skillEffect = 전투력에 들어가는 스킬 % 합)
        void AddEnchantLine(const PhaseSlot& slot, const PhaseEnchantLine& line, bool isSupporter, PhaseMeasure& measure, double& skillEffect)
        {
            switch (*line.m_kind)  // 종류별로 더할 곳
            {
                case Data::EnchantKind::KIND_SKILL_POWER:   // 스킬 위력 (딜러만 여기까지 옴)
                    measure.m_skillPowerPercent += line.m_value;  // 스킬 위력 % 합
                    skillEffect += GetSkillLineEffect(slot, line.m_value, true, isSupporter);  // 전투력에 들어가는 %
                    break;  // 다음 줄로
                case Data::EnchantKind::KIND_SKILL_DAMAGE:  // 스킬 피해 (딜러만 여기까지 옴)
                    measure.m_skillDamagePercent += line.m_value;  // 스킬 피해 % 합
                    skillEffect += GetSkillLineEffect(slot, line.m_value, false, isSupporter);  // 전투력에 들어가는 %
                    break;  // 다음 줄로
                case Data::EnchantKind::KIND_SKILL_POWER_SUPPORT:   // 스킬 위력 지원 (서포터만 여기까지 옴)
                    measure.m_supportPowerPercent += line.m_value;  // 스킬 위력 지원 % 합
                    skillEffect += GetSkillLineEffect(slot, line.m_value, true, isSupporter);  // 전투력에 들어가는 %
                    break;  // 다음 줄로
                case Data::EnchantKind::KIND_SKILL_DAMAGE_SUPPORT:  // 스킬 피해 지원 (서포터만 여기까지 옴)
                    measure.m_supportDamagePercent += line.m_value;  // 스킬 피해 지원 % 합
                    skillEffect += GetSkillLineEffect(slot, line.m_value, false, isSupporter);  // 전투력에 들어가는 %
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

        // 마력 주입: 위상 기본 효과 % + 계산하는 줄(역할에 맞는 스킬 줄 · 기본 공격력 · 힘민지) → 전투력에 들어가는 스킬 % 합
        [[nodiscard]] double MeasureEnchants(const PhaseCombatState& state, PhaseMeasure& measure)
        {
            double skillEffect{};  // 전투력에 들어가는 스킬 % 합 (줄마다 버림)
            for (const PhaseSlot& slot : state.m_slots)  // 슬롯마다
            {
                measure.m_baseAttackPercent += Data::GetPhaseBaseAttackPercent(slot.m_group, slot.m_phase);  // 위상 기본 효과 기본 공격력 %
                for (const PhaseEnchantLine& line : slot.m_lines)  // 줄마다
                {
                    if (!IsEnchantLineCounted(line, state.m_isSupporter)) continue;  // 계산 제외 줄은 건너뜀 (역할에 안 맞는 스킬 줄 포함)
                    AddEnchantLine(slot, line, state.m_isSupporter, measure, skillEffect);  // 종류에 맞는 합에 더함
                }
            }
            return skillEffect;  // 스킬 % 합 반환
        }

        // 연마 한 줄을 종류에 맞는 합에 더함 (계산하는 줄만 부름)
        void AddPolishLine(const PhasePolishLine& line, PhaseMeasure& measure, double& firstSpecial, double& secondSpecial)
        {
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
                case Data::PolishKind::KIND_SPECIAL:  // 특수 효과 (역할에 맞는 것만 여기까지 옴)
                    measure.m_polishSpecial += line.m_value;  // 특수 효과 점수 합
                    (Data::IsPolishSecondSpecial(line.m_name) ? secondSpecial : firstSpecial) += line.m_value;  // 숙련도 · 성흔 / 극대화 · 가호 · 그 밖
                    break;  // 다음 줄로
                default:  // 그 밖의 종류는 IsPolishLineCounted에서 이미 걸러짐
                    break;
            }
        }

        // 연마: 목표 단계로 늘어난 기본 효과 + 무기 공격력 % · 기본 공격력 · 힘민지 줄 · 역할에 맞는 특수 효과 줄 → 기본 효과 무기 공격력 합
        [[nodiscard]] double MeasurePolish(const PhaseCombatState& state, PhaseMeasure& measure)
        {
            double firstSpecial{};    // 극대화 · 가호 점수 합
            double secondSpecial{};   // 숙련도 · 성흔 점수 합
            double baseWeaponAttack{ state.m_baseWeaponAttack };  // 기본 효과 무기 공격력 합 (연마 단계 증가분을 더해 감)
            for (const PhasePolishPart& part : state.m_polishParts)  // 부위마다
            {
                (part.m_group == Data::PolishGroup::GROUP_WEAPON ? baseWeaponAttack : measure.m_mainStat) += part.m_effectIncrease;  // 증가분은 묶음에 맞는 합에 더함 (현재 단계 · 등급이면 0)
                for (std::size_t lineIndex{}; lineIndex < part.m_lines.size(); ++lineIndex)  // 줄마다
                {
                    const PhasePolishLine& line{ part.m_lines[lineIndex] };  // 연마 줄
                    if (line.m_isAverage)  // 아직 안 연 줄이면 공식 확률 평균을 더함
                    {
                        const Data::PolishAverage average{ Data::GetPolishAverage(part.m_group, Data::IsPolishSpecialLine(lineIndex)) };  // 줄 위치에 맞는 평균
                        measure.m_weaponAttackPercent += average.m_weaponPercent;  // 무기 공격력 % 합
                        measure.m_flatBaseAttack += average.m_baseAttack;  // 기본 공격력 합
                        measure.m_mainStat += average.m_mainStat;  // 주스탯 합
                        measure.m_polishSpecial += average.m_special;  // 특수 효과 점수 합
                        (Data::IsPolishSecondSpecial(Data::GetPolishSpecialName(part.m_type, state.m_isSupporter)) ? secondSpecial : firstSpecial) += average.m_special;  // 부위에 맞는 특수 효과
                        continue;  // 다음 줄로
                    }
                    if (!IsPolishLineCounted(line, state.m_isSupporter)) continue;  // 계산 제외 줄은 건너뜀 (역할에 안 맞는 특수 효과 포함)
                    AddPolishLine(line, measure, firstSpecial, secondSpecial);  // 종류에 맞는 합에 더함
                }
            }

            measure.m_polishSpecialFactor = (NO_CHANGE_RATIO + POLISH_SPECIAL_RATE * firstSpecial) * (NO_CHANGE_RATIO + POLISH_SPECIAL_RATE * secondSpecial);  // 연마 특수 요소 (특수 효과가 없으면 1)
            return baseWeaponAttack;  // 연마 단계까지 더한 무기 공격력 합 반환
        }

        // 보석: 모든 칸의 기본 공격력 % + 칸별 몫 합 → 피해 · 가속 요소
        void MeasureGems(const PhaseCombatState& state, PhaseMeasure& measure)
        {
            double damageSum{};       // 피해 칸 (1 + 피해량 %) 합 (참고용 평균)
            std::size_t damageCount{};   // 피해 칸 보석 수
            double damageRate{};      // 피해 칸 몫 합
            double hasteRate{};       // 가속 칸 몫 합
            for (std::size_t index{}; index < state.m_gemLevels.size(); ++index)  // 보석마다
            {
                const int level{ state.m_gemLevels[index] };  // 보석 레벨
                measure.m_baseAttackPercent += Data::GetGemBaseAttackPercent(level);  // 슬롯 공용 기본 공격력 %
                const bool isDamage{ index < state.m_gemSlots.size() && state.m_gemSlots[index] == PhaseGemSlot::GEM_DAMAGE };  // 피해 칸인지
                (isDamage ? damageRate : hasteRate) += GetGemRate(level);  // 칸에 맞는 합에 더함
                if (!isDamage) continue;  // 가속 칸이면 다음 보석 (아래는 피해 칸 참고용 평균)
                damageSum += ToRate(Data::GetGemDamagePercent(level));  // 참고용 평균에 더함
                ++damageCount;  // 피해 칸 수 증가
            }
            if (damageCount > 0) measure.m_gemDamageMean = damageSum / static_cast<double>(damageCount);  // 피해 칸 평균 (없으면 1 그대로, 참고용)
            measure.m_gemDamageFactor = NO_CHANGE_RATIO + damageRate;  // 보석 피해 요소 (피해 칸이 없으면 1)
            measure.m_gemHasteFactor = (measure.m_gemDamageFactor + hasteRate) / measure.m_gemDamageFactor;  // 보석 가속 요소: 두 요소를 곱하면 1 + 모든 보석 몫의 합 (피해 요소는 1 이상)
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

        // "장비 기본 효과 +N%": 툴팁 기본 효과 숫자에 안 들어 있으므로 부위마다 숫자 × %를 합에 더함
        for (const PhasePolishPart& part : state.m_polishParts)  // 부위마다
        {
            const double bonus{ part.m_baseEffect * ToRate(part.m_basePercent) - part.m_baseEffect };  // %로 늘어나는 값 (%가 없으면 0)
            (part.m_group == Data::PolishGroup::GROUP_WEAPON ? state.m_baseWeaponAttack : state.m_baseMainStat) += bonus;  // 묶음에 맞는 합에 더함
        }

        // 슬롯 재련 부위: 무기 · 투구 · 견갑 · 상의 · 하의 · 장갑 · 완갑 · 허리띠 (장착한 것만)
        for (const std::optional<Models::GearItem>& gear : armory.m_gears) AddRefinePart(gear, state.m_refineParts);  // 무기 · 방어구 5부위
        AddRefinePart(armory.m_vambraceItem, state.m_refineParts);  // 완갑
        AddRefinePart(armory.m_beltItem, state.m_refineParts);      // 허리띠

        // 각인: 이름이 있는 것만 (유물이 아니면 계산 제외로 표시만 함)
        for (const Models::BookState& book : armory.m_extra.m_books)  // 각인마다
        {
            if (!book.m_name.empty()) state.m_engravings.push_back(PhaseEngraving{ book.m_name, book.m_level, book.m_slotLevel, book.m_isRelic });  // 이름 · 각인서 단계 · 슬롯 레벨 · 유물 여부
        }

        // 아크 그리드: 이름이 있는 코어 + 젬 효과 레벨 합
        for (std::size_t index{}; index < armory.m_extra.m_cores.size(); ++index)  // 코어 칸마다
        {
            const Models::ArkCoreState& core{ armory.m_extra.m_cores[index] };  // 이 칸의 코어
            if (!core.m_name.empty()) state.m_arkCores.push_back(PhaseArkCore{ index, core.m_name, core.m_grade, core.m_points });  // 칸 번호 · 이름 · 등급 · 포인트
        }
        ReadOrb(armory, state);  // 보주 점수 · 기본 공격력
        state.m_arkGemLevels = armory.m_extra.m_arkGemLevels;  // 젬 효과 레벨 합 복사

        state.m_isSupporter = armory.m_extra.m_role == Models::CombatRole::ROLE_SUPPORTER;  // 역할 (아크 패시브 칭호로 판별한 값)
        state.m_prowess = Models::FindCharacterStat(armory, Data::PROWESS_STAT_TYPE).value_or(0.0);  // 기량 (없으면 0, 화면 표시용 · 계산에 쓰지 않음)
        return state;  // 결과 상태 반환
    }

    PhaseMeasure MeasurePhaseState(const PhaseCombatState& state)  // 상태 하나를 잼
    {
        PhaseMeasure measure;  // 잰 값
        measure.m_isSupporter = state.m_isSupporter;  // 역할 기록 (화면 이름표용)
        measure.m_orbScore = state.m_orbScore;  // 보주 점수 (화면 표시용)
        measure.m_flatBaseAttack = state.m_orbFlatAttack;  // 기본 공격력은 시즌 5 보주 값에서 시작
        measure.m_mainStat = state.m_baseMainStat;  // 주스탯은 기본 효과 합에서 시작

        const double skillEffect{ MeasureEnchants(state, measure) };  // 마력 주입 (전투력에 들어가는 스킬 % 합, 줄마다 버림)
        const double baseWeaponAttack{ MeasurePolish(state, measure) };  // 연마 (기본 효과 무기 공격력 합)

        // 엘라: 에스더 무기면 엘라 단계의 배율을 곱함 (에스더가 아닌 등급은 0단계 = 1배)
        for (const PhasePolishPart& part : state.m_polishParts)  // 부위마다
        {
            if (part.m_grade.has_value()) measure.m_elaFactor *= Data::ELA_FACTORS[Data::GEAR_GRADE_OPTIONS[*part.m_grade].m_elaStage];  // 등급 칸의 엘라 단계 몫
        }

        // 슬롯 재련: 부위별 공격 증폭력 합
        for (const PhaseRefinePart& part : state.m_refineParts) measure.m_amplify += part.m_amplify;  // 부위마다 더함
        measure.m_amplifyFactor = NO_CHANGE_RATIO + measure.m_amplify / AMPLIFY_DIVISOR;  // 공격 증폭력 요소

        MeasureGems(state, measure);  // 보석

        // 스킬 요소
        measure.m_supportPercent = measure.m_supportPowerPercent + measure.m_supportDamagePercent;  // 지원 % 합 (참고용)
        measure.m_skillPercent = measure.m_skillPowerPercent + measure.m_skillDamagePercent + measure.m_supportPercent;  // 계산에 넣은 스킬 % 합 (역할에 안 맞는 쪽은 0)
        measure.m_skillFactor = ToRate(skillEffect);  // 1 + 줄마다 전투력에 들어가는 % 합

        // 각인 · 아크 그리드 요소: 역할마다 계수가 다름
        const std::array<double, Models::ARK_GEM_EFFECT_COUNT>& gemWeights{ state.m_isSupporter ? SUPPORTER_GEM_WEIGHTS : DEALER_GEM_WEIGHTS };  // 역할에 맞는 젬 비중
        measure.m_engravingFactor = MeasureEngravings(state);  // 각인 요소
        measure.m_arkGridFactor = MeasureArkCores(state);  // 코어 몫에서 시작
        for (const std::size_t effect : GetRoleArkGems(state.m_isSupporter))  // 역할이 쓰는 젬 효과마다
        {
            measure.m_arkGemPercents[effect] = Data::GetArkGemPercent(effect, state.m_arkGemLevels[effect]);  // 젬 % (툴팁 값)
            measure.m_arkGridFactor *= ToRate(measure.m_arkGemPercents[effect] * gemWeights[effect]);  // 1 + 비중 × 젬 %를 곱함
        }

        // 공격력 요소: 주스탯 · 무기 공격력을 모두 알 때만
        measure.m_weaponAttack = baseWeaponAttack * (NO_CHANGE_RATIO + measure.m_weaponAttackPercent / PERCENT_SCALE);  // 연마 무기 공격력 % 반영
        if (measure.m_mainStat > 0.0 && measure.m_weaponAttack > 0.0)  // 둘 다 있으면
        {
            const double statAttack{ std::sqrt(measure.m_mainStat * MAIN_STAT_BONUS * measure.m_weaponAttack / BASE_ATTACK_DIVISOR) };  // √(주스탯 × 1.09 × 무기 공격력 ÷ 6)
            measure.m_attack = (statAttack + measure.m_flatBaseAttack) * ToRate(measure.m_baseAttackPercent + PET_ATTACK_PERCENT);  // (… + 기본 공격력) × (1 + 기본 공격력 % + 펫 1%)
        }

        measure.m_arkGridFactor *= MeasureChaosStar(state, measure, baseWeaponAttack);  // 혼돈의 별 몫 (공격력을 잰 뒤에 계산)

        measure.m_prowessFactor = NO_CHANGE_RATIO;  // 기량은 계산 제외 (전투 특성은 쓴 포인트 합만 전투력에 들어가서 특성끼리 옮겨도 그대로) → 늘 1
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
        result.m_ratios[ratioOf(PhaseFactorKind::FACTOR_AMPLIFY)] = result.m_target.m_amplifyFactor / result.m_current.m_amplifyFactor;  // 공격 증폭력 (요소 값은 모두 1 이상이라 0으로 나누지 않음)
        result.m_ratios[ratioOf(PhaseFactorKind::FACTOR_SKILL)] = result.m_target.m_skillFactor / result.m_current.m_skillFactor;  // 스킬 (서포터는 지원 합)
        result.m_ratios[ratioOf(PhaseFactorKind::FACTOR_GEM_DAMAGE)] = result.m_target.m_gemDamageFactor / result.m_current.m_gemDamageFactor;  // 보석 피해 칸
        result.m_ratios[ratioOf(PhaseFactorKind::FACTOR_GEM_HASTE)] = result.m_target.m_gemHasteFactor / result.m_current.m_gemHasteFactor;  // 보석 가속 칸
        result.m_ratios[ratioOf(PhaseFactorKind::FACTOR_ENGRAVING)] = result.m_target.m_engravingFactor / result.m_current.m_engravingFactor;  // 각인 (exp 값이라 0으로 나누지 않음, 현재 = 목표면 정확히 1)
        result.m_ratios[ratioOf(PhaseFactorKind::FACTOR_ARK_GRID)] = result.m_target.m_arkGridFactor / result.m_current.m_arkGridFactor;  // 아크 그리드 (현재 = 목표면 정확히 1)
        result.m_ratios[ratioOf(PhaseFactorKind::FACTOR_POLISH_SPECIAL)] = result.m_target.m_polishSpecialFactor / result.m_current.m_polishSpecialFactor;  // 연마 특수 (exp 값이라 0으로 나누지 않음)
        result.m_ratios[ratioOf(PhaseFactorKind::FACTOR_ELA)] = result.m_target.m_elaFactor / result.m_current.m_elaFactor;  // 엘라 (늘 1 이상이라 0으로 나누지 않음)

        const double factorRatio{ std::ranges::fold_left(result.m_ratios, NO_CHANGE_RATIO, std::multiplies<>{}) };  // 요소 배율을 모두 곱함
        // 예상 = (실제 − 보주 점수) × 요소 배율 + 보주 점수 → 실제로 나누면 1 + (1 − 보주 비율) × (요소 배율 − 1) (보주는 화면에서 못 바꿔서 현재 = 목표)
        result.m_totalRatio = NO_CHANGE_RATIO + (NO_CHANGE_RATIO - current.m_orbShare) * (factorRatio - NO_CHANGE_RATIO);  // 전체 배율 (보주 점수가 없으면 요소 배율 그대로)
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

    bool ApplyPolishFlash(PhasePolishPart& part, std::size_t lineIndex, Data::PolishKind kind, bool isSupporter)  // 연마 줄을 번뜩임 값으로 바꾸기
    {
        if (lineIndex >= part.m_lines.size()) return false;  // 범위 밖 줄은 무시 (경계 검사)
        const std::optional<double> flash{ Data::GetPolishFlashValue(part.m_group, Data::IsPolishSpecialLine(lineIndex), kind) };  // 그 줄 위치의 번뜩임 값
        if (!flash.has_value()) return false;  // 그 줄에 나올 수 없는 종류면 그대로

        PhasePolishLine& line{ part.m_lines[lineIndex] };  // 바꿀 줄
        line.m_kind = kind;  // 종류
        line.m_value = *flash;  // 번뜩임 값
        line.m_isPercent = Data::IsPolishPercentKind(kind);  // % 여부
        if (kind == Data::PolishKind::KIND_SPECIAL) line.m_name = std::string{ Data::GetPolishSpecialName(part.m_type, isSupporter) };  // 특수 효과 이름 (글자 보기를 조건식으로 고르지 않음, View_Common의 SetButtonBusy 참고)
        else line.m_name = std::string{ Data::GetPolishKindName(kind) };  // 화면 이름 (특수 효과는 부위 · 역할에 맞게)
        line.m_isAverage = false;  // 고른 값으로 계산
        return true;  // 바꿈
    }

    void ApplyRefineStage(PhaseRefinePart& target, const PhaseRefinePart& current, int stage)  // 슬롯 재련 단계 바꾸기
    {
        const int clamped{ std::clamp(stage, Data::MIN_REFINE_STAGE, Data::MAX_REFINE_STAGE) };  // 단계 범위로 맞춤
        const bool isCurrentStage{ clamped == current.m_stage };  // 현재 단계로 되돌리는지
        target.m_stage = clamped;  // 새 단계 기록
        target.m_amplify = isCurrentStage ? current.m_amplify : Data::GetAttackAmplify(target.m_group, clamped);  // 현재 단계면 툴팁 값 그대로, 아니면 표 값
    }

    bool IsPolishStageEditable(const PhasePolishPart& part) noexcept  // 목표 연마 단계를 바꿀 수 있는지
    {
        return part.m_baseEffect > 0.0;  // 기본 효과를 읽었으면 가능
    }

    PhasePolishLine MakeOpenedPolishLine()  // 새로 열린 줄 만들기
    {
        PhasePolishLine line;  // 종류 · 수치가 없는 줄
        line.m_isAverage = true;  // 공식 확률 평균으로 계산
        return line;  // 줄 반환
    }

    void ApplyPolishStage(PhasePolishPart& target, const PhasePolishPart& current, int stage)  // 연마 단계 바꾸기
    {
        if (!IsPolishStageEditable(current)) return;  // 잠긴 부위는 그대로 둠
        const int clamped{ std::clamp(stage, Data::MIN_POLISH_STAGE, Data::MAX_POLISH_STAGE) };  // 단계 범위로 맞춤
        target.m_stage = clamped;  // 새 단계 기록
        target.m_effectIncrease = GetEffectIncrease(target, current);  // 목표 단계 · 목표 등급으로 증가분 다시 계산
        SyncPolishLines(target, current);  // 효과 줄 수도 단계에 맞춤
    }

    bool IsGearGradeEditable(const PhasePolishPart& part) noexcept  // 목표 등급을 바꿀 수 있는지
    {
        return IsPolishStageEditable(part) && part.m_grade.has_value();  // 기본 효과를 읽었고 아는 등급이면 가능
    }

    void ApplyGearGrade(PhasePolishPart& target, const PhasePolishPart& current, std::size_t gradeIndex)  // 목표 등급 바꾸기
    {
        if (!IsGearGradeEditable(current) || !Data::IsGearGradeAllowed(current.m_type, gradeIndex)) return;  // 잠긴 부위 · 범위 밖 번호 · 무기가 아닌 부위의 에스더는 무시
        target.m_grade = gradeIndex;  // 새 등급 기록
        target.m_effectIncrease = GetEffectIncrease(target, current);  // 목표 단계 · 목표 등급으로 증가분 다시 계산
        SyncPolishLines(target, current);  // 효과 줄 수도 등급에 맞춤
    }

    bool ApplyEngraving(PhaseEngraving& engraving, int bookLevel, int slotLevel)  // 각인 목표 바꾸기
    {
        if (!IsEngravingCounted(engraving)) return false;  // 계산 제외 각인은 바꾸지 않음
        engraving.m_bookLevel = std::clamp(bookLevel, Data::MIN_ENGRAVING_LEVEL, Data::MAX_ENGRAVING_BOOK_LEVEL);  // 각인서 단계 (0 ~ 4)
        engraving.m_slotLevel = std::clamp(slotLevel, Data::MIN_ENGRAVING_LEVEL, Data::MAX_ENGRAVING_SLOT_LEVEL);  // 슬롯 레벨 (0 ~ 7)
        return true;  // 바꿈
    }

    void ApplyArkCore(PhaseArkCore& core, Models::ArkCoreGrade grade, int points) noexcept  // 코어 목표 바꾸기
    {
        core.m_grade = grade;  // 목표 등급
        core.m_points = std::clamp(points, 0, Data::MAX_ARK_CORE_POINT);  // 목표 포인트 (0 ~ 20)
    }

    bool ApplyArkGemLevel(PhaseCombatState& state, std::size_t effectIndex, int level)  // 젬 효과 레벨 합 바꾸기
    {
        if (!std::ranges::contains(GetRoleArkGems(state.m_isSupporter), effectIndex)) return false;  // 역할이 쓰지 않는 효과면 무시 (범위 밖 번호 포함)
        state.m_arkGemLevels[effectIndex] = std::clamp(level, Data::MIN_ARK_GEM_LEVEL, Data::MAX_ARK_GEM_LEVEL);  // 레벨 합 (0 ~ 120)
        return true;  // 바꿈
    }

    std::span<const std::size_t> GetRoleArkGems(bool isSupporter) noexcept  // 역할이 쓰는 젬 효과 번호
    {
        return isSupporter ? std::span<const std::size_t>{ SUPPORTER_ARK_GEMS } : std::span<const std::size_t>{ DEALER_ARK_GEMS };  // 역할에 맞는 목록
    }

    bool HasArkGems(const PhaseCombatState& state) noexcept  // 젬 효과 정보가 있는지
    {
        return std::ranges::any_of(state.m_arkGemLevels, [](int level) { return level > Data::MIN_ARK_GEM_LEVEL; });  // 하나라도 0보다 크면 있음
    }

    bool IsEngravingCounted(const PhaseEngraving& engraving) noexcept  // 각인을 계산에 넣는지
    {
        const bool isBookInRange{ engraving.m_bookLevel >= Data::MIN_ENGRAVING_LEVEL && engraving.m_bookLevel <= Data::MAX_ENGRAVING_BOOK_LEVEL };  // 각인서 단계가 자료 범위 안인지
        const bool isSlotInRange{ engraving.m_slotLevel >= Data::MIN_ENGRAVING_LEVEL && engraving.m_slotLevel <= Data::MAX_ENGRAVING_SLOT_LEVEL };  // 슬롯 레벨이 자료 범위 안인지
        return engraving.m_isRelic && isBookInRange && isSlotInRange;  // 유물이고 범위 안일 때
    }

    bool IsEnchantLineCounted(const PhaseEnchantLine& line, bool isSupporter) noexcept  // 마력 주입 줄을 계산에 넣는지
    {
        if (!line.m_kind.has_value()) return false;  // 모르는 옵션은 제외
        return isSupporter ? Data::IsEnchantSupporterKind(*line.m_kind) : Data::IsEnchantDamageKind(*line.m_kind);  // 역할에 맞는 종류일 때
    }

    bool IsPolishLineCounted(const PhasePolishLine& line, bool isSupporter) noexcept  // 연마 줄을 계산에 넣는지
    {
        if (line.m_isAverage) return true;  // 확률 평균 줄은 늘 계산
        if (!line.m_kind.has_value() || !Data::IsPolishDamageKind(*line.m_kind)) return false;  // 모르는 효과 · 배율에 안 넣는 종류는 제외
        return *line.m_kind != Data::PolishKind::KIND_SPECIAL || Data::IsPolishSpecialForRole(line.m_name, isSupporter);  // 특수 효과는 역할에 맞을 때만
    }
}
