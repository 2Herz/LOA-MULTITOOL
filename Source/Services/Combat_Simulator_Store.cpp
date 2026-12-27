module LostArkMultiTool.Services.CombatSimulatorStore;  // 전투력 시뮬레이터 저장소 모듈 구현 파일

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.APPConstants;  // 앱 상수 모듈 가져오기
import LostArkMultiTool.Models.CharacterArmory;  // 캐릭터 무기고 모델 모듈 가져오기
import LostArkMultiTool.Models.CombatExtraState;  // 추가 장착 상태 모듈 가져오기
import LostArkMultiTool.Models.CombatPhaseData;  // 2부 수치 데이터 모듈 가져오기 (위상 · 보석 · 기량 범위)
import LostArkMultiTool.Services.JSONFileStore;  // JSON 파일 저장소 모듈 가져오기
import LostArkMultiTool.Services.JSONValue;  // JSON 값 모듈 가져오기

namespace LostArkMultiTool::Services  // 서비스 네임스페이스 시작
{
    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        // ===== JSON 키 =====
        constexpr std::string_view KEY_CHARACTER_NAME{ "CharacterName" };  // 캐릭터 이름 키
        constexpr std::string_view KEY_TARGETS{ "Targets" };  // 부위별 목표 배열 키
        constexpr std::string_view KEY_PART{ "Part" };  // 부위 이름 키
        constexpr std::string_view KEY_ENHANCEMENT{ "Enhancement" };  // 일반 재련 단계 키
        constexpr std::string_view KEY_ADVANCED{ "Advanced" };  // 상급 재련 단계 키
        constexpr std::string_view KEY_WEAPON_QUALITY{ "WeaponQuality" };  // 무기 품질 목표 키
        constexpr std::string_view KEY_ARMOR_QUALITY{ "ArmorQuality" };  // 서포터 방어구 품질 목표 키
        constexpr std::string_view KEY_GEM_TARGETS{ "GemTargets" };  // 보석 목표 레벨 배열 키

        // ===== 범위 (손으로 고친 파일에서 이상한 값이 와도 안전하게) =====
        constexpr int MIN_VALUE{ 0 };  // 값의 최소 허용 범위
        constexpr int MAX_ENHANCEMENT{ 25 };  // 일반 재련 최대 단계
        constexpr int MAX_ADVANCED_ENHANCEMENT{ 40 };  // 상급 재련 최대 단계
        constexpr int MAX_QUALITY{ 100 };  // 무기 품질 최대값
        constexpr int MAX_GEM_LEVEL{ 10 };  // 보석 최대 레벨

        // 숫자 칸 → 범위 안 정수 (숫자가 아니면 nullopt)
        [[nodiscard]] std::optional<int> ReadInt(const JSONValue& value, int maxValue)  // 숫자 칸 읽기 (범위 안 정수)
        {
            if (value.GetType() != JSONType::NUMBER_VALUE) return std::nullopt;  // 숫자 형식이 아니면 값 없음
            return std::clamp(static_cast<int>(value.GetNumber()), MIN_VALUE, maxValue);  // 0 ~ 최대값으로 제한해 반환
        }

        [[nodiscard]] JSONValue MakeNumber(int value)  // 정수를 JSON 숫자로 만들기
        {
            return JSONValue::CreateNumber(static_cast<double>(value));  // JSON 숫자 값 생성
        }

        // ===== 추가 시스템(Extra) JSON 키 =====
        constexpr std::string_view KEY_EXTRA{ "Extra" };  // 추가 시스템 루트 키
        constexpr std::string_view KEY_ACCESSORIES{ "Accessories" };  // 악세서리 배열 키
        constexpr std::string_view KEY_OPTIONS{ "Options" };  // 옵션 배열 키
        constexpr std::string_view KEY_MAIN_STAT{ "MainStat" };  // 주스탯 키
        constexpr std::string_view KEY_BRACELET_STATS{ "BraceletStats" };  // 팔찌 스탯 배열 키
        constexpr std::string_view KEY_BRACELET_OPTIONS{ "BraceletOptions" };  // 팔찌 옵션 배열 키
        constexpr std::string_view KEY_TYPE{ "Type" };  // 스탯 종류 키
        constexpr std::string_view KEY_VALUE{ "Value" };  // 스탯 값 키
        constexpr std::string_view KEY_STONE{ "Stone" };  // 스톤 배열 키
        constexpr std::string_view KEY_BOOKS{ "Books" };  // 각인서 배열 키
        constexpr std::string_view KEY_NAME{ "Name" };  // 이름 키
        constexpr std::string_view KEY_LEGENDARY{ "Legendary" };  // 전설 여부 키
        constexpr std::string_view KEY_LEVEL{ "Level" };  // 레벨 키
        constexpr std::string_view KEY_AVATARS{ "Avatars" };  // 아바타 배열 키
        constexpr std::string_view KEY_CORES{ "Cores" };  // 아크 코어 배열 키
        constexpr std::string_view KEY_GRADE{ "Grade" };  // 등급 키
        constexpr std::string_view KEY_POINTS{ "Points" };  // 포인트 키
        constexpr std::string_view KEY_ARK_GEM_LEVELS{ "ArkGemLevels" };  // 아크 젬 레벨 배열 키
        constexpr std::string_view KEY_PASSIVE{ "Passive" };  // 아크 패시브 객체 키
        constexpr std::string_view KEY_RANK{ "Rank" };  // 랭크 키
        constexpr std::string_view KEY_ENLIGHTENMENT{ "Enlightenment" };  // 깨달음 키
        constexpr std::string_view KEY_LEVELS{ "Levels" };  // 레벨 배열 키
        constexpr std::string_view KEY_TREE_RANKS{ "TreeRanks" };  // 트리별 랭크 배열 키
        constexpr std::string_view KEY_VAMBRACE{ "Vambrace" };  // 완갑 레벨 키
        constexpr std::string_view KEY_VAMBRACE_GRADE{ "VambraceGrade" };  // 완갑 등급 키 (0 영웅 ~ 3 고대)
        constexpr int MAX_VAMBRACE_GRADE{ static_cast<int>(Models::VambraceGrade::VAMBRACE_ANCIENT) };  // 완갑 등급 최대값 (고대)
        constexpr int MAX_STORED_VALUE{ 100000 };                 // 손으로 고친 파일의 이상한 값을 막는 상한
        constexpr int MAX_AVATAR_GRADE{ static_cast<int>(Models::AvatarGrade::AVATAR_LEGENDARY) };  // 아바타 등급 최대값 (전설)
        constexpr int MAX_CORE_GRADE{ static_cast<int>(Models::ArkCoreGrade::CORE_ANCIENT) };  // 아크 코어 등급 최대값 (고대)

        // ===== 2부("Phase2" 묶음) JSON 키 · 범위 =====
        constexpr std::string_view KEY_PHASE2{ "Phase2" };     // 2부 목표 묶음 키
        constexpr std::string_view KEY_PROWESS{ "Prowess" };   // 기량 목표 키
        constexpr std::string_view KEY_SLOTS{ "Slots" };       // 마력 주입 슬롯 목표 배열 키
        constexpr std::string_view KEY_PHASE{ "Phase" };       // 목표 위상 키
        constexpr std::string_view KEY_LINES{ "Lines" };       // 줄 목표 배열 키
        constexpr std::string_view KEY_KIND{ "Kind" };         // 옵션 종류 키
        constexpr std::string_view KEY_POLISH{ "Polish" };     // 연마 부위 목표 배열 키
        constexpr std::string_view KEY_REFINE{ "Refine" };     // 슬롯 재련 목표 배열 키
        constexpr std::string_view KEY_STAGE{ "Stage" };       // 목표 재련 단계 키
        constexpr std::string_view KEY_FROM{ "From" };         // 시작 값 키 (목표를 정할 때의 현재 위상 · 단계 · 레벨 합)
        constexpr std::string_view KEY_BOOK_FROM{ "BookFrom" };       // 시작 각인서 단계 키
        constexpr std::string_view KEY_SLOT_FROM{ "SlotFrom" };       // 시작 각인 슬롯 레벨 키
        constexpr std::string_view KEY_GRADE_FROM{ "GradeFrom" };     // 시작 코어 등급 키
        constexpr std::string_view KEY_POINTS_FROM{ "PointsFrom" };   // 시작 코어 포인트 키
        constexpr std::string_view KEY_GEM_STARTS{ "GemStarts" };     // 시작 보석 레벨 배열 키
        constexpr std::string_view KEY_ENGRAVINGS{ "Engravings" };   // 각인 목표 배열 키
        constexpr std::string_view KEY_BOOK{ "Book" };         // 목표 각인서 단계 키
        constexpr std::string_view KEY_SLOT{ "Slot" };         // 목표 각인 슬롯 레벨 키
        constexpr std::string_view KEY_ARK_CORES{ "ArkCores" };   // 아크 그리드 코어 목표 배열 키
        constexpr std::string_view KEY_INDEX{ "Index" };       // 코어 칸 번호 키
        constexpr std::string_view KEY_ARK_GEMS{ "ArkGems" };  // 젬 효과 목표 배열 키
        constexpr int PHASE_MAX_BOOK_LEVEL{ Models::CombatPhaseData::MAX_ENGRAVING_BOOK_LEVEL };   // 2부 각인서 최고 단계
        constexpr int PHASE_MAX_SLOT_LEVEL{ Models::CombatPhaseData::MAX_ENGRAVING_SLOT_LEVEL };   // 2부 각인 슬롯 최고 레벨
        constexpr int PHASE_MAX_CORE_POINT{ Models::CombatPhaseData::MAX_ARK_CORE_POINT };         // 2부 코어 최고 포인트
        constexpr int PHASE_MAX_ARK_GEM_LEVEL{ Models::CombatPhaseData::MAX_ARK_GEM_LEVEL };       // 2부 젬 효과 최고 레벨 합
        constexpr int MAX_CORE_INDEX{ static_cast<int>(Models::ARK_CORE_COUNT) - 1 };              // 마지막 코어 칸 번호
        constexpr int PHASE_MAX_POLISH_STAGE{ Models::CombatPhaseData::MAX_POLISH_STAGE };   // 2부 연마 최고 단계
        constexpr int PHASE_MAX_GEAR_GRADE{ static_cast<int>(Models::CombatPhaseData::GEAR_GRADE_OPTIONS.size()) - 1 };   // 2부 장비 등급 마지막 칸 번호
        constexpr int PHASE_MAX_REFINE_STAGE{ Models::CombatPhaseData::MAX_REFINE_STAGE };   // 2부 슬롯 재련 최고 단계
        constexpr int PHASE_MAX_GEM_LEVEL{ Models::CombatPhaseData::MAX_GEM_LEVEL };   // 2부 보석 최대 레벨 (성휘 12)
        constexpr int PHASE_MAX_PHASE{ Models::CombatPhaseData::MAX_PHASE };           // 2부 최고 위상
        constexpr int PHASE_MAX_PROWESS{ Models::CombatPhaseData::MAX_PROWESS };       // 2부 기량 상한

        // 이 저장소가 직접 읽고 쓰는 최상위 키 (이 밖의 키는 저장할 때 읽은 그대로 다시 씀 → 사용자 데이터를 지우지 않음)
        constexpr std::array<std::string_view, 7> MANAGED_KEYS{ "CharacterName", "Targets", "WeaponQuality", "ArmorQuality", "GemTargets", "Extra", "Phase2" };

        [[nodiscard]] JSONValue MakeString(const std::string& value)  // 문자열을 JSON 문자열로 만들기
        {
            return JSONValue::CreateString(value);  // JSON 문자열 값 생성
        }

        [[nodiscard]] JSONValue MakeStrings(std::span<const std::string> values)  // 문자열 목록을 JSON 배열로 만들기
        {
            std::vector<JSONValue> items;  // 배열 원소 목록
            items.reserve(values.size());  // 원소 개수만큼 메모리 미리 확보
            for (const std::string& value : values) items.push_back(MakeString(value));  // 각 문자열을 JSON 문자열로 바꿔 추가
            return JSONValue::CreateArray(std::move(items));  // 배열 값 생성
        }

        [[nodiscard]] JSONValue MakeNumbers(std::span<const int> values)  // 정수 목록을 JSON 배열로 만들기
        {
            std::vector<JSONValue> items;  // 배열 원소 목록
            items.reserve(values.size());  // 원소 개수만큼 메모리 미리 확보
            for (const int value : values) items.push_back(MakeNumber(value));  // 각 정수를 JSON 숫자로 바꿔 추가
            return JSONValue::CreateArray(std::move(items));  // 배열 값 생성
        }

        // 객체 만들기 (키와 값을 같은 순서로)
        [[nodiscard]] JSONValue MakeObject(std::initializer_list<std::pair<std::string_view, JSONValue>> members)  // JSON 객체 만들기
        {
            std::vector<std::string> keys;  // 키 목록
            std::vector<JSONValue> values;  // 값 목록
            for (const auto& [key, value] : members)  // 멤버를 순서대로 순회
            {
                keys.emplace_back(key);  // 키 추가
                values.push_back(value);  // 값 추가
            }
            return JSONValue::CreateObject(std::move(keys), std::move(values));  // 객체 값 생성
        }

        // 읽기: 있는 값만 덮어씀 (타입이 다르면 그대로)
        void ReadString(const JSONValue& value, std::string& target)  // 문자열 읽기
        {
            if (value.GetType() == JSONType::STRING_VALUE) target = value.GetString();  // 문자열 형식일 때만 덮어씀
        }

        void ReadStored(const JSONValue& value, int& target)  // 저장된 정수 읽기
        {
            if (value.GetType() == JSONType::NUMBER_VALUE) target = std::clamp(static_cast<int>(value.GetNumber()), MIN_VALUE, MAX_STORED_VALUE);  // 숫자 형식일 때만 0 ~ 상한으로 제한해 덮어씀
        }

        // 배열의 각 칸을 앞에서부터 reader로 읽음 (저장된 칸이 모자라면 나머지는 그대로)
        template <typename Element, std::size_t Count, typename Reader>
        void ReadArray(const JSONValue& array, std::array<Element, Count>& target, Reader reader)  // 배열 읽기 보조 함수
        {
            const std::vector<JSONValue>& items{ array.GetItems() };  // JSON 배열의 원소 목록
            for (std::size_t index{}; index < Count && index < items.size(); ++index) reader(items[index], target[index]);  // 저장된 칸과 대상 칸 중 적은 쪽까지만 읽음
        }

        [[nodiscard]] JSONValue WriteExtra(const Models::ExtraState& extra)  // 추가 시스템 상태를 JSON으로 쓰기
        {
            std::vector<JSONValue> accessories;  // 악세서리 JSON 목록
            for (const Models::AccessoryState& accessory : extra.m_accessories)  // 악세서리 상태 순회
            {
                accessories.push_back(MakeObject({ { KEY_OPTIONS, MakeStrings(accessory.m_options) }, { KEY_MAIN_STAT, JSONValue::CreateNumber(accessory.m_mainStat) } }));  // 옵션 목록과 주스탯을 객체로 저장
            }
            std::vector<JSONValue> braceletStats;  // 팔찌 스탯 JSON 목록
            for (const Models::BraceletStat& stat : extra.m_braceletStats)  // 팔찌 스탯 순회
            {
                braceletStats.push_back(MakeObject({ { KEY_TYPE, MakeString(stat.m_type) }, { KEY_VALUE, MakeNumber(stat.m_value) } }));  // 종류와 값을 객체로 저장
            }
            std::vector<JSONValue> stone;  // 스톤 JSON 목록
            for (const Models::StoneLine& line : extra.m_stone)  // 스톤 줄 순회
            {
                stone.push_back(MakeObject({ { KEY_NAME, MakeString(line.m_name) }, { KEY_LEVEL, MakeNumber(line.m_level) } }));  // 이름과 레벨을 객체로 저장
            }
            std::vector<JSONValue> books;  // 각인서 JSON 목록
            for (const Models::BookState& book : extra.m_books)  // 각인서 순회
            {
                books.push_back(MakeObject({ { KEY_NAME, MakeString(book.m_name) }, { KEY_LEGENDARY, JSONValue::CreateBool(book.m_isLegendary) }, { KEY_LEVEL, MakeNumber(book.m_level) } }));  // 이름 · 전설 여부 · 레벨을 객체로 저장
            }
            std::array<int, Models::AVATAR_SLOT_COUNT> avatars{};  // 아바타 등급을 정수 배열로 변환
            for (std::size_t slot{}; slot < avatars.size(); ++slot) avatars[slot] = static_cast<int>(extra.m_avatars[slot]);  // 슬롯별 등급을 정수로 기록
            std::vector<JSONValue> cores;  // 아크 코어 JSON 목록
            for (const Models::ArkCoreState& core : extra.m_cores)  // 아크 코어 상태 순회
            {
                cores.push_back(MakeObject({ { KEY_GRADE, MakeNumber(static_cast<int>(core.m_grade)) }, { KEY_POINTS, MakeNumber(core.m_points) } }));  // 등급과 포인트를 객체로 저장
            }

            std::vector<std::string> keys;  // 최종 객체의 키 목록
            std::vector<JSONValue> values;  // 최종 객체의 값 목록
            const auto add{ [&](std::string_view key, JSONValue value)  // 키와 값을 함께 추가하는 람다
            {
                keys.emplace_back(key);  // 키 추가
                values.push_back(std::move(value));  // 값 추가
            } };
            add(KEY_ACCESSORIES, JSONValue::CreateArray(std::move(accessories)));  // 악세서리 저장
            add(KEY_BRACELET_STATS, JSONValue::CreateArray(std::move(braceletStats)));  // 팔찌 스탯 저장
            add(KEY_BRACELET_OPTIONS, MakeStrings(extra.m_braceletOptions));  // 팔찌 옵션 저장
            add(KEY_STONE, JSONValue::CreateArray(std::move(stone)));  // 스톤 저장
            add(KEY_BOOKS, JSONValue::CreateArray(std::move(books)));  // 각인서 저장
            add(KEY_AVATARS, MakeNumbers(avatars));  // 아바타 저장
            add(KEY_CORES, JSONValue::CreateArray(std::move(cores)));  // 아크 코어 저장
            add(KEY_ARK_GEM_LEVELS, MakeNumbers(extra.m_arkGemLevels));  // 아크 젬 레벨 저장
            add(KEY_PASSIVE, MakeObject({ { KEY_RANK, MakeNumber(extra.m_passive.m_rank) }, { KEY_ENLIGHTENMENT, MakeString(extra.m_passive.m_enlightenment) },  // 아크 패시브 저장 (랭크 · 깨달음 · 레벨)
                { KEY_LEVELS, MakeNumbers(extra.m_passive.m_levels) }, { KEY_TREE_RANKS, MakeNumbers(extra.m_passive.m_treeRanks) } }));
            if (extra.m_vambraceLevel.has_value()) add(KEY_VAMBRACE, MakeNumber(*extra.m_vambraceLevel));  // 완갑 레벨이 있을 때만 저장
            if (extra.m_vambraceGrade.has_value()) add(KEY_VAMBRACE_GRADE, MakeNumber(static_cast<int>(*extra.m_vambraceGrade)));  // 완갑 등급이 있을 때만 저장
            return JSONValue::CreateObject(std::move(keys), std::move(values));  // 전체 객체 생성 후 반환
        }

        // 저장된 목표를 현재 값(base) 위에 덮어 읽음 (빠진 칸은 현재 값 그대로, 범위는 CombatExtra::Clamp가 맞춤)
        [[nodiscard]] Models::ExtraState ReadExtra(const JSONValue& root, Models::ExtraState extra)  // JSON에서 추가 시스템 목표 읽기
        {
            ReadArray(root.FindMember(KEY_ACCESSORIES), extra.m_accessories, [](const JSONValue& item, Models::AccessoryState& accessory)  // 악세서리 배열 읽기
            {
                ReadArray(item.FindMember(KEY_OPTIONS), accessory.m_options, [](const JSONValue& option, std::string& text) { ReadString(option, text); });  // 옵션 배열 읽기
                if (item.FindMember(KEY_MAIN_STAT).GetType() == JSONType::NUMBER_VALUE) accessory.m_mainStat = item.FindMember(KEY_MAIN_STAT).GetNumber();  // 주스탯이 숫자일 때만 반영
            });
            ReadArray(root.FindMember(KEY_BRACELET_STATS), extra.m_braceletStats, [](const JSONValue& item, Models::BraceletStat& stat)  // 팔찌 스탯 배열 읽기
            {
                ReadString(item.FindMember(KEY_TYPE), stat.m_type);  // 종류 읽기
                ReadStored(item.FindMember(KEY_VALUE), stat.m_value);  // 값 읽기
            });
            ReadArray(root.FindMember(KEY_BRACELET_OPTIONS), extra.m_braceletOptions, [](const JSONValue& option, std::string& text) { ReadString(option, text); });  // 팔찌 옵션 배열 읽기
            ReadArray(root.FindMember(KEY_STONE), extra.m_stone, [](const JSONValue& item, Models::StoneLine& line)  // 스톤 배열 읽기
            {
                ReadString(item.FindMember(KEY_NAME), line.m_name);  // 이름 읽기
                ReadStored(item.FindMember(KEY_LEVEL), line.m_level);  // 레벨 읽기
            });
            ReadArray(root.FindMember(KEY_BOOKS), extra.m_books, [](const JSONValue& item, Models::BookState& book)  // 각인서 배열 읽기
            {
                ReadString(item.FindMember(KEY_NAME), book.m_name);  // 이름 읽기
                if (item.FindMember(KEY_LEGENDARY).GetType() == JSONType::BOOL_VALUE) book.m_isLegendary = item.FindMember(KEY_LEGENDARY).GetBool();  // 전설 여부가 불리언일 때만 반영
                ReadStored(item.FindMember(KEY_LEVEL), book.m_level);  // 레벨 읽기
            });
            ReadArray(root.FindMember(KEY_AVATARS), extra.m_avatars, [](const JSONValue& item, Models::AvatarGrade& grade)  // 아바타 배열 읽기
            {
                int value{ static_cast<int>(grade) };  // 현재 등급을 정수로 시작값 삼음
                ReadStored(item, value);  // 저장된 값으로 덮어씀
                grade = static_cast<Models::AvatarGrade>(std::min(value, MAX_AVATAR_GRADE));  // 최대 등급을 넘지 않게 열거형으로 되돌림
            });
            ReadArray(root.FindMember(KEY_CORES), extra.m_cores, [](const JSONValue& item, Models::ArkCoreState& core)  // 아크 코어 배열 읽기
            {
                int grade{ static_cast<int>(core.m_grade) };  // 현재 등급을 정수로 시작값 삼음
                ReadStored(item.FindMember(KEY_GRADE), grade);  // 저장된 등급 읽기
                core.m_grade = static_cast<Models::ArkCoreGrade>(std::min(grade, MAX_CORE_GRADE));  // 최대 등급을 넘지 않게 열거형으로 되돌림
                ReadStored(item.FindMember(KEY_POINTS), core.m_points);  // 포인트 읽기
            });
            ReadArray(root.FindMember(KEY_ARK_GEM_LEVELS), extra.m_arkGemLevels, [](const JSONValue& item, int& level) { ReadStored(item, level); });  // 아크 젬 레벨 배열 읽기

            const JSONValue& passive{ root.FindMember(KEY_PASSIVE) };  // 아크 패시브 객체
            ReadStored(passive.FindMember(KEY_RANK), extra.m_passive.m_rank);  // 랭크 읽기
            extra.m_passive.m_treeRanks.fill(extra.m_passive.m_rank);  // 트리별 랭크가 없던 예전 저장 파일이면 랭크로 채움
            ReadArray(passive.FindMember(KEY_TREE_RANKS), extra.m_passive.m_treeRanks, [](const JSONValue& item, int& rank) { ReadStored(item, rank); });  // 트리별 랭크 배열 읽기
            ReadString(passive.FindMember(KEY_ENLIGHTENMENT), extra.m_passive.m_enlightenment);  // 깨달음 읽기
            ReadArray(passive.FindMember(KEY_LEVELS), extra.m_passive.m_levels, [](const JSONValue& item, int& level) { ReadStored(item, level); });  // 레벨 배열 읽기

            if (root.FindMember(KEY_VAMBRACE).GetType() == JSONType::NUMBER_VALUE)  // 완갑 레벨이 숫자일 때만 반영
            {
                int level{};  // 완갑 레벨 임시 변수
                ReadStored(root.FindMember(KEY_VAMBRACE), level);  // 값 읽기
                extra.m_vambraceLevel = level;  // 완갑 레벨 반영
            }
            if (root.FindMember(KEY_VAMBRACE_GRADE).GetType() == JSONType::NUMBER_VALUE)  // 완갑 등급이 숫자일 때만 반영
            {
                int grade{};  // 완갑 등급 임시 변수
                ReadStored(root.FindMember(KEY_VAMBRACE_GRADE), grade);  // 값 읽기
                extra.m_vambraceGrade = static_cast<Models::VambraceGrade>(std::min(grade, MAX_VAMBRACE_GRADE));  // 최대 등급을 넘지 않게 열거형으로 반영
            }
            return Models::CombatExtra::Clamp(extra);  // 입력 범위에 맞춰 보정하고 반환
        }

        // 객체 하나의 칸 모음 (값이 없는 칸은 키도 쓰지 않음)
        struct ObjectParts  // 객체 칸 모음
        {
            std::vector<std::string> m_keys;    // 키 목록
            std::vector<JSONValue> m_values;    // 값 목록 (키와 같은 순서)

            void Add(std::string_view key, JSONValue value)  // 칸 하나 추가
            {
                m_keys.emplace_back(key);  // 키
                m_values.push_back(std::move(value));  // 값
            }

            void AddNumber(std::string_view key, const std::optional<int>& value)  // 값이 있을 때만 숫자 칸 추가
            {
                if (value.has_value()) Add(key, MakeNumber(*value));  // 없으면 키를 쓰지 않음
            }

            [[nodiscard]] JSONValue Take()  // 모은 칸 → 객체 (한 번만 부름)
            {
                return JSONValue::CreateObject(std::move(m_keys), std::move(m_values));  // 객체 반환
            }
        };

        // 각인 · 아크 그리드 목표 읽기 (키가 없는 예전 파일이면 빈 목록 = 현재 유지)
        void ReadSetupTargets(const JSONValue& root, CombatPhaseSettings& phase)  // 각인 · 아크 그리드 목표 읽기
        {
            for (const JSONValue& item : root.FindMember(KEY_ENGRAVINGS).GetItems())  // 각인 목표마다
            {
                CombatEngravingTarget target;  // 각인 목표
                ReadString(item.FindMember(KEY_NAME), target.m_name);  // 각인 이름
                target.m_bookLevel = ReadInt(item.FindMember(KEY_BOOK), PHASE_MAX_BOOK_LEVEL);  // 각인서 단계 (없으면 현재 유지)
                target.m_slotLevel = ReadInt(item.FindMember(KEY_SLOT), PHASE_MAX_SLOT_LEVEL);  // 슬롯 레벨 (없으면 현재 유지)
                target.m_startBook = ReadInt(item.FindMember(KEY_BOOK_FROM), PHASE_MAX_BOOK_LEVEL);  // 시작 각인서 단계 (없으면 모름)
                target.m_startSlot = ReadInt(item.FindMember(KEY_SLOT_FROM), PHASE_MAX_SLOT_LEVEL);  // 시작 슬롯 레벨 (없으면 모름)
                if (!target.m_name.empty()) phase.m_engravingTargets.push_back(std::move(target));  // 이름을 읽었을 때만 추가
            }
            for (const JSONValue& item : root.FindMember(KEY_ARK_CORES).GetItems())  // 코어 목표마다
            {
                const std::optional<int> index{ ReadInt(item.FindMember(KEY_INDEX), MAX_CORE_INDEX) };  // 코어 칸 번호
                if (!index.has_value()) continue;  // 칸 번호를 못 읽으면 건너뜀
                CombatArkCoreTarget target;  // 코어 목표
                target.m_slotIndex = *index;  // 칸 번호 기록
                ReadString(item.FindMember(KEY_NAME), target.m_name);  // 코어 이름
                if (const std::optional<int> grade{ ReadInt(item.FindMember(KEY_GRADE), MAX_CORE_GRADE) }; grade.has_value()) target.m_grade = static_cast<Models::ArkCoreGrade>(*grade);  // 등급 (유물 · 고대가 아니면 복원할 때 거름)
                target.m_points = ReadInt(item.FindMember(KEY_POINTS), PHASE_MAX_CORE_POINT);  // 포인트 (없으면 현재 유지)
                if (const std::optional<int> start{ ReadInt(item.FindMember(KEY_GRADE_FROM), MAX_CORE_GRADE) }; start.has_value()) target.m_startGrade = static_cast<Models::ArkCoreGrade>(*start);  // 시작 등급 (없으면 모름)
                target.m_startPoints = ReadInt(item.FindMember(KEY_POINTS_FROM), PHASE_MAX_CORE_POINT);  // 시작 포인트 (없으면 모름)
                phase.m_arkCoreTargets.push_back(std::move(target));  // 코어 목표 추가
            }
            for (const JSONValue& item : root.FindMember(KEY_ARK_GEMS).GetItems())  // 젬 효과 목표마다
            {
                CombatArkGemTarget target;  // 젬 효과 목표
                ReadString(item.FindMember(KEY_NAME), target.m_name);  // 효과 이름
                const std::optional<int> level{ ReadInt(item.FindMember(KEY_LEVEL), PHASE_MAX_ARK_GEM_LEVEL) };  // 레벨 합
                if (target.m_name.empty() || !level.has_value()) continue;  // 이름 · 레벨을 못 읽으면 건너뜀
                target.m_level = *level;  // 레벨 합 기록
                target.m_startLevel = ReadInt(item.FindMember(KEY_FROM), PHASE_MAX_ARK_GEM_LEVEL);  // 시작 레벨 합 (없으면 모름)
                phase.m_arkGemTargets.push_back(std::move(target));  // 젬 효과 목표 추가
            }
        }

        // 각인 · 아크 그리드 목표 쓰기 (바꾼 것이 있는 묶음만 → 안 바꾼 파일은 예전과 같은 모양)
        void WriteSetupTargets(const CombatPhaseSettings& phase, std::vector<std::string>& keys, std::vector<JSONValue>& values)  // 각인 · 아크 그리드 목표 쓰기
        {
            const auto addArray{ [&keys, &values](std::string_view key, std::vector<JSONValue> items)  // 비어 있지 않은 배열만 추가하는 람다
            {
                if (items.empty()) return;  // 바꾼 것이 없으면 키를 쓰지 않음
                keys.emplace_back(key);  // 키 추가
                values.push_back(JSONValue::CreateArray(std::move(items)));  // 값 추가
            } };

            std::vector<JSONValue> engravings;  // 각인 목표 JSON 목록
            for (const CombatEngravingTarget& target : phase.m_engravingTargets)  // 각인 목표마다
            {
                ObjectParts parts;  // 객체 칸 목록
                parts.Add(KEY_NAME, MakeString(target.m_name));  // 각인 이름
                parts.AddNumber(KEY_BOOK, target.m_bookLevel);  // 바꾼 각인서 단계
                parts.AddNumber(KEY_SLOT, target.m_slotLevel);  // 바꾼 슬롯 레벨
                parts.AddNumber(KEY_BOOK_FROM, target.m_startBook);  // 시작 각인서 단계
                parts.AddNumber(KEY_SLOT_FROM, target.m_startSlot);  // 시작 슬롯 레벨
                engravings.push_back(parts.Take());  // 객체 추가
            }
            addArray(KEY_ENGRAVINGS, std::move(engravings));  // 각인 목표 묶음

            std::vector<JSONValue> cores;  // 코어 목표 JSON 목록
            for (const CombatArkCoreTarget& target : phase.m_arkCoreTargets)  // 코어 목표마다
            {
                ObjectParts parts;  // 객체 칸 목록
                parts.Add(KEY_INDEX, MakeNumber(target.m_slotIndex));  // 코어 칸 번호
                parts.Add(KEY_NAME, MakeString(target.m_name));  // 코어 이름
                if (target.m_grade.has_value()) parts.Add(KEY_GRADE, MakeNumber(static_cast<int>(*target.m_grade)));  // 바꾼 등급
                parts.AddNumber(KEY_POINTS, target.m_points);  // 바꾼 포인트
                if (target.m_startGrade.has_value()) parts.Add(KEY_GRADE_FROM, MakeNumber(static_cast<int>(*target.m_startGrade)));  // 시작 등급
                parts.AddNumber(KEY_POINTS_FROM, target.m_startPoints);  // 시작 포인트
                cores.push_back(parts.Take());  // 객체 추가
            }
            addArray(KEY_ARK_CORES, std::move(cores));  // 코어 목표 묶음

            std::vector<JSONValue> gems;  // 젬 효과 목표 JSON 목록
            for (const CombatArkGemTarget& target : phase.m_arkGemTargets)  // 젬 효과 목표마다
            {
                ObjectParts parts;  // 객체 칸 목록
                parts.Add(KEY_NAME, MakeString(target.m_name));  // 효과 이름
                parts.Add(KEY_LEVEL, MakeNumber(target.m_level));  // 목표 레벨 합
                parts.AddNumber(KEY_FROM, target.m_startLevel);  // 시작 레벨 합
                gems.push_back(parts.Take());  // 객체 추가
            }
            addArray(KEY_ARK_GEMS, std::move(gems));  // 젬 효과 목표 묶음
        }

        // 2부 목표 묶음 읽기 (타입이 다른 칸 · 모르는 키는 건너뜀 → 예외 없음)
        [[nodiscard]] CombatPhaseSettings ReadPhase(const JSONValue& root)
        {
            CombatPhaseSettings phase;  // 읽은 2부 목표
            ReadString(root.FindMember(KEY_CHARACTER_NAME), phase.m_characterName);  // 목표를 만든 캐릭터
            for (const JSONValue& level : root.FindMember(KEY_GEM_TARGETS).GetItems())  // 보석 목표 레벨마다
            {
                phase.m_gemTargets.push_back(ReadInt(level, PHASE_MAX_GEM_LEVEL).value_or(MIN_VALUE));  // 0 ~ 12 (0 = 현재 유지, 매니저가 거름)
            }
            for (const JSONValue& level : root.FindMember(KEY_GEM_STARTS).GetItems())  // 보석 시작 레벨마다 (키가 없는 예전 파일이면 빈 목록)
            {
                phase.m_gemStarts.push_back(ReadInt(level, PHASE_MAX_GEM_LEVEL).value_or(MIN_VALUE));  // 0 ~ 12 (0 = 모름)
            }
            phase.m_prowessTarget = ReadInt(root.FindMember(KEY_PROWESS), PHASE_MAX_PROWESS);  // 예전 기량 목표 (계산에 안 쓰고 보존만, 숫자가 아니면 없음)
            for (const JSONValue& slot : root.FindMember(KEY_SLOTS).GetItems())  // 마력 주입 슬롯 목표마다
            {
                CombatPhaseSlotTarget target;  // 슬롯 목표
                ReadString(slot.FindMember(KEY_TYPE), target.m_type);  // 부위 Type
                target.m_phase = ReadInt(slot.FindMember(KEY_PHASE), PHASE_MAX_PHASE).value_or(MIN_VALUE);  // 목표 위상 (없으면 0 = 현재 유지)
                target.m_startPhase = ReadInt(slot.FindMember(KEY_FROM), PHASE_MAX_PHASE);  // 시작 위상 (없으면 모름)
                for (const JSONValue& line : slot.FindMember(KEY_LINES).GetItems())  // 줄 목표마다
                {
                    CombatPhaseLineTarget lineTarget;  // 줄 목표
                    ReadString(line.FindMember(KEY_KIND), lineTarget.m_kind);  // 옵션 종류 이름
                    ReadString(line.FindMember(KEY_GRADE), lineTarget.m_grade);  // 옵션 등급 이름
                    target.m_lines.push_back(std::move(lineTarget));  // 줄 목표 추가
                }
                phase.m_slotTargets.push_back(std::move(target));  // 슬롯 목표 추가
            }
            for (const JSONValue& part : root.FindMember(KEY_POLISH).GetItems())  // 연마 부위 목표마다
            {
                CombatPolishPartTarget target;  // 부위 목표
                ReadString(part.FindMember(KEY_TYPE), target.m_type);  // 부위 Type
                for (const JSONValue& line : part.FindMember(KEY_LINES).GetItems())  // 줄 목표마다
                {
                    std::string key;  // 종류 키 (문자열이 아니면 빈 글자 = 현재 유지)
                    ReadString(line, key);  // 종류 키 읽기
                    target.m_lines.push_back(std::move(key));  // 줄 목표 추가
                }
                target.m_stage = ReadInt(part.FindMember(KEY_STAGE), PHASE_MAX_POLISH_STAGE);  // 목표 연마 단계 (0 ~ 5로 맞춤, 없으면 현재 유지)
                target.m_startStage = ReadInt(part.FindMember(KEY_FROM), PHASE_MAX_POLISH_STAGE);  // 시작 연마 단계 (없으면 모름)
                target.m_grade = ReadInt(part.FindMember(KEY_GRADE), PHASE_MAX_GEAR_GRADE);  // 목표 등급 칸 번호 (예전 파일이면 없음 = 현재 유지)
                target.m_startGrade = ReadInt(part.FindMember(KEY_GRADE_FROM), PHASE_MAX_GEAR_GRADE);  // 시작 등급 칸 번호 (없으면 모름)
                phase.m_polishTargets.push_back(std::move(target));  // 부위 목표 추가
            }
            for (const JSONValue& part : root.FindMember(KEY_REFINE).GetItems())  // 슬롯 재련 목표마다 (키가 없는 예전 파일이면 빈 목록 = 현재 유지)
            {
                CombatRefineTarget target;  // 부위 목표
                ReadString(part.FindMember(KEY_TYPE), target.m_type);  // 부위 Type
                const std::optional<int> stage{ ReadInt(part.FindMember(KEY_STAGE), PHASE_MAX_REFINE_STAGE) };  // 목표 단계 (0 ~ 25로 맞춤)
                if (target.m_type.empty() || !stage.has_value()) continue;  // 부위 · 단계를 못 읽으면 건너뜀 (0단계도 목표가 될 수 있어서 기본값으로 채우지 않음)
                target.m_stage = *stage;  // 목표 단계 기록
                target.m_startStage = ReadInt(part.FindMember(KEY_FROM), PHASE_MAX_REFINE_STAGE);  // 시작 재련 단계 (없으면 모름)
                phase.m_refineTargets.push_back(std::move(target));  // 부위 목표 추가
            }
            ReadSetupTargets(root, phase);  // 각인 · 아크 그리드 목표
            return phase;  // 2부 목표 반환
        }

        // 2부 목표 묶음 쓰기
        [[nodiscard]] JSONValue WritePhase(const CombatPhaseSettings& phase)
        {
            std::vector<JSONValue> slots;  // 슬롯 목표 JSON 목록
            slots.reserve(phase.m_slotTargets.size());  // 개수만큼 메모리 미리 확보
            for (const CombatPhaseSlotTarget& slot : phase.m_slotTargets)  // 슬롯 목표마다
            {
                std::vector<JSONValue> lines;  // 줄 목표 JSON 목록
                lines.reserve(slot.m_lines.size());  // 개수만큼 메모리 미리 확보
                for (const CombatPhaseLineTarget& line : slot.m_lines) lines.push_back(MakeObject({ { KEY_KIND, MakeString(line.m_kind) }, { KEY_GRADE, MakeString(line.m_grade) } }));  // 종류 · 등급 이름
                ObjectParts parts;  // 객체 칸 목록
                parts.Add(KEY_TYPE, MakeString(slot.m_type));  // 부위 Type
                parts.Add(KEY_PHASE, MakeNumber(slot.m_phase));  // 목표 위상
                parts.Add(KEY_LINES, JSONValue::CreateArray(std::move(lines)));  // 줄 목표
                parts.AddNumber(KEY_FROM, slot.m_startPhase);  // 시작 위상 (위상을 바꾼 슬롯만)
                slots.push_back(parts.Take());  // 객체 추가
            }
            std::vector<JSONValue> polish;  // 연마 부위 목표 JSON 목록
            polish.reserve(phase.m_polishTargets.size());  // 개수만큼 메모리 미리 확보
            for (const CombatPolishPartTarget& part : phase.m_polishTargets)  // 부위 목표마다
            {
                ObjectParts parts;  // 객체 칸 목록
                parts.Add(KEY_TYPE, MakeString(part.m_type));  // 부위 Type
                parts.Add(KEY_LINES, MakeStrings(part.m_lines));  // 줄별 종류 키
                parts.AddNumber(KEY_STAGE, part.m_stage);  // 목표 연마 단계 (바꾼 부위만, 안 바꾸면 예전 형식 그대로)
                parts.AddNumber(KEY_FROM, part.m_startStage);  // 시작 연마 단계 (바꾼 부위만)
                parts.AddNumber(KEY_GRADE, part.m_grade);  // 목표 등급 (바꾼 부위만, 안 바꾸면 예전 형식 그대로)
                parts.AddNumber(KEY_GRADE_FROM, part.m_startGrade);  // 시작 등급 (바꾼 부위만)
                polish.push_back(parts.Take());  // 객체 추가
            }
            std::vector<JSONValue> refine;  // 슬롯 재련 목표 JSON 목록
            refine.reserve(phase.m_refineTargets.size());  // 개수만큼 메모리 미리 확보
            for (const CombatRefineTarget& part : phase.m_refineTargets)  // 부위 목표마다
            {
                ObjectParts parts;  // 객체 칸 목록
                parts.Add(KEY_TYPE, MakeString(part.m_type));  // 부위 Type
                parts.Add(KEY_STAGE, MakeNumber(part.m_stage));  // 목표 단계
                parts.AddNumber(KEY_FROM, part.m_startStage);  // 시작 단계
                refine.push_back(parts.Take());  // 객체 추가
            }

            std::vector<std::string> keys{ std::string{ KEY_CHARACTER_NAME }, std::string{ KEY_GEM_TARGETS } };  // 키 목록 (캐릭터 · 보석)
            std::vector<JSONValue> values{ MakeString(phase.m_characterName), MakeNumbers(phase.m_gemTargets) };  // 값 목록
            if (!phase.m_gemStarts.empty())  // 보석 시작 레벨이 있으면 (보석 목표를 바꿨을 때만)
            {
                keys.emplace_back(KEY_GEM_STARTS);  // 키 추가
                values.push_back(MakeNumbers(phase.m_gemStarts));  // 값 추가
            }
            if (phase.m_prowessTarget.has_value())  // 기량 목표가 있으면
            {
                keys.emplace_back(KEY_PROWESS);  // 키 추가
                values.push_back(MakeNumber(*phase.m_prowessTarget));  // 값 추가
            }
            keys.emplace_back(KEY_SLOTS);  // 슬롯 목표 키
            values.push_back(JSONValue::CreateArray(std::move(slots)));  // 슬롯 목표 값
            keys.emplace_back(KEY_POLISH);  // 연마 목표 키
            values.push_back(JSONValue::CreateArray(std::move(polish)));  // 연마 목표 값
            keys.emplace_back(KEY_REFINE);  // 슬롯 재련 목표 키
            values.push_back(JSONValue::CreateArray(std::move(refine)));  // 슬롯 재련 목표 값
            WriteSetupTargets(phase, keys, values);  // 각인 · 아크 그리드 목표 (바꾼 것만)
            return JSONValue::CreateObject(std::move(keys), std::move(values));  // 2부 목표 객체 반환
        }
    }

    CombatSimulatorStore::CombatSimulatorStore()  // 생성자: 저장 파일 이름으로 파일 저장소 초기화
        : m_fileStore{ Core::APPConstants::COMBAT_SIMULATOR_DATA_FILE_NAME }  // 사용자 데이터 폴더의 전투력 시뮬레이터 파일 이름
    {
        Load();  // 생성과 동시에 불러오기
    }

    void CombatSimulatorStore::Load()  // 저장 파일에서 설정 불러오기
    {
        // 변환이 끝까지 성공한 파일만 반영 (실패하면 백업으로 다시 시도, 둘 다 없으면 기본값)
        std::optional<CombatSimulatorSettings> loaded;  // 변환에 성공한 설정을 담을 임시 값
        JSONValue loadedRoot;  // 변환에 성공한 파일 전체 (모르는 키 보관용)
        JSONLoadResult result{ m_fileStore.Load([&loaded, &loadedRoot](const JSONValue& root)  // 파일 저장소가 읽어 준 루트를 변환
        {
            CombatSimulatorSettings settings{ ReadSettings(root) };  // 루트 → 설정 (루트가 객체가 아니면 예외 → 백업으로 재시도)
            loadedRoot = root;  // 파일 전체 보관 (모르는 키를 저장할 때 다시 씀)
            loaded = std::move(settings);  // 변환 성공 시 임시 값에 보관
        }) };

        m_loadWarning = std::move(result.m_warning);  // 경고 메시지 보관
        if (loaded.has_value())  // 성공했으면
        {
            m_settings = std::move(*loaded);  // 설정 반영
            m_loadedRoot = std::move(loadedRoot);  // 파일 전체 반영
        }
    }

    const CombatSimulatorSettings& CombatSimulatorStore::GetSettings() const noexcept  // 설정 읽기 (const)
    {
        return m_settings;  // 현재 설정 반환
    }

    CombatSimulatorSettings& CombatSimulatorStore::GetSettings() noexcept  // 설정 읽기 (수정용)
    {
        return m_settings;  // 현재 설정 반환
    }

    const std::optional<std::string>& CombatSimulatorStore::GetLoadWarning() const noexcept  // 불러오기 경고 읽기
    {
        return m_loadWarning;  // 경고 반환
    }

    void CombatSimulatorStore::Save()  // 설정을 파일로 저장
    {
        m_fileStore.Save(BuildJSONText(m_settings, m_loadedRoot));  // 설정 + 불러온 루트(모르는 키 보존) → JSON 텍스트 → 파일 저장소에 저장
    }

    // 루트 JSON → 설정 (예전 Load 안의 변환을 그대로 옮김, 동작 같음)
    CombatSimulatorSettings CombatSimulatorStore::ReadSettings(const JSONValue& root)
    {
        if (root.GetType() != JSONType::OBJECT_VALUE) throw std::runtime_error{ "전투력 시뮬레이터 저장 파일 형식이 올바르지 않습니다." };  // 루트가 객체가 아니면 예외 (백업으로 재시도)

        CombatSimulatorSettings settings;  // 새 설정 객체
        settings.m_characterName = root.FindMember(KEY_CHARACTER_NAME).GetString();  // 캐릭터 이름 읽기
        for (const JSONValue& entry : root.FindMember(KEY_TARGETS).GetItems())  // 부위별 목표 순회
        {
            const std::optional<Models::GearPart> part{ Models::FindGearPart(entry.FindMember(KEY_PART).GetString()) };  // 부위 이름으로 부위 찾기
            const std::optional<int> enhancement{ ReadInt(entry.FindMember(KEY_ENHANCEMENT), MAX_ENHANCEMENT) };  // 일반 재련 단계 읽기
            if (!part.has_value() || !enhancement.has_value()) continue;   // 모르는 부위 · 값은 건너뜀

            settings.m_gearTargets[Models::ToGearIndex(*part)] = CombatGearTarget{ *enhancement,  // 부위 번호 칸에 목표 저장
                ReadInt(entry.FindMember(KEY_ADVANCED), MAX_ADVANCED_ENHANCEMENT).value_or(MIN_VALUE) };  // 상급 단계는 없으면 0
        }
        settings.m_weaponQualityTarget = ReadInt(root.FindMember(KEY_WEAPON_QUALITY), MAX_QUALITY);  // 무기 품질 목표 읽기
        settings.m_armorQualityTarget = ReadInt(root.FindMember(KEY_ARMOR_QUALITY), MAX_QUALITY);  // 서포터 방어구 품질 목표 읽기
        for (const JSONValue& level : root.FindMember(KEY_GEM_TARGETS).GetItems())  // 보석 목표 레벨 순회
        {
            settings.m_gemTargets.push_back(ReadInt(level, MAX_GEM_LEVEL).value_or(MIN_VALUE));   // 0 ~ 10 (6 미만 = 현재 그대로 둔 보석, 매니저가 거름)
        }
        if (const JSONValue& extra{ root.FindMember(KEY_EXTRA) }; extra.GetType() == JSONType::OBJECT_VALUE) settings.m_extraTarget = ReadExtra(extra, Models::ExtraState{});  // 추가 시스템 목표가 객체이면 읽기
        if (const JSONValue& phase{ root.FindMember(KEY_PHASE2) }; phase.GetType() == JSONType::OBJECT_VALUE) settings.m_phase = ReadPhase(phase);  // 2부 목표가 객체이면 읽기
        return settings;  // 읽은 설정 반환
    }

    // 설정 + 불러온 루트 → 저장 파일 글자 (예전 Save 안의 변환을 그대로 옮김, 동작 같음)
    std::string CombatSimulatorStore::BuildJSONText(const CombatSimulatorSettings& settings, const JSONValue& loadedRoot)
    {
        std::vector<JSONValue> targets;  // 부위별 목표 JSON 목록
        targets.reserve(Models::GEAR_PART_COUNT);  // 부위 개수만큼 메모리 미리 확보
        for (std::size_t index{}; index < Models::GEAR_PART_COUNT; ++index)  // 모든 부위를 순회
        {
            const std::optional<CombatGearTarget>& target{ settings.m_gearTargets[index] };  // 이 부위의 목표
            if (!target.has_value()) continue;  // 목표가 없는 부위는 건너뜀

            targets.push_back(JSONValue::CreateObject(  // 부위 이름 · 일반 단계 · 상급 단계를 객체로 저장
                { std::string{ KEY_PART }, std::string{ KEY_ENHANCEMENT }, std::string{ KEY_ADVANCED } },
                { JSONValue::CreateString(std::string{ Models::GetGearPartType(Models::ToGearPart(index)) }),
                  MakeNumber(target->m_enhancement), MakeNumber(target->m_advancedEnhancement) }));
        }

        std::vector<std::string> keys{ std::string{ KEY_CHARACTER_NAME }, std::string{ KEY_TARGETS } };  // 최종 객체의 키 목록 (캐릭터 이름 · 목표)
        std::vector<JSONValue> values{ JSONValue::CreateString(settings.m_characterName), JSONValue::CreateArray(std::move(targets)) };  // 최종 객체의 값 목록
        if (settings.m_weaponQualityTarget.has_value())  // 무기 품질 목표가 있으면 저장
        {
            keys.emplace_back(KEY_WEAPON_QUALITY);  // 키 추가
            values.push_back(MakeNumber(*settings.m_weaponQualityTarget));  // 값 추가
        }
        if (settings.m_armorQualityTarget.has_value())  // 서포터 방어구 품질 목표가 있으면 저장
        {
            keys.emplace_back(KEY_ARMOR_QUALITY);  // 키 추가
            values.push_back(MakeNumber(*settings.m_armorQualityTarget));  // 값 추가
        }
        if (!settings.m_gemTargets.empty())  // 보석 목표가 있으면 저장
        {
            std::vector<JSONValue> gemTargets;  // 보석 목표 JSON 목록
            gemTargets.reserve(settings.m_gemTargets.size());  // 개수만큼 메모리 미리 확보
            for (const int level : settings.m_gemTargets) gemTargets.push_back(MakeNumber(level));  // 레벨을 JSON 숫자로 바꿔 추가
            keys.emplace_back(KEY_GEM_TARGETS);  // 키 추가
            values.push_back(JSONValue::CreateArray(std::move(gemTargets)));  // 값 추가
        }

        if (settings.m_extraTarget.has_value())  // 추가 시스템 목표가 있으면 저장
        {
            keys.emplace_back(KEY_EXTRA);  // 키 추가
            values.push_back(WriteExtra(*settings.m_extraTarget));  // 값 추가
        }
        if (!settings.m_phase.m_characterName.empty())  // 2부 목표가 있으면 저장
        {
            keys.emplace_back(KEY_PHASE2);  // 키 추가
            values.push_back(WritePhase(settings.m_phase));  // 값 추가
        }

        // 이 저장소가 모르는 최상위 키는 읽은 그대로 다시 씀 (다른 버전이 넣은 값 · 사용자 데이터를 지우지 않음)
        const std::vector<std::string>& loadedKeys{ loadedRoot.GetKeys() };      // 불러온 파일의 키 목록
        const std::vector<JSONValue>& loadedValues{ loadedRoot.GetValues() };    // 불러온 파일의 값 목록
        for (std::size_t index{}; index < loadedKeys.size() && index < loadedValues.size(); ++index)  // 키마다
        {
            if (std::ranges::find(MANAGED_KEYS, std::string_view{ loadedKeys[index] }) != MANAGED_KEYS.end()) continue;  // 직접 쓰는 키는 건너뜀
            keys.push_back(loadedKeys[index]);  // 모르는 키 그대로
            values.push_back(loadedValues[index]);  // 모르는 값 그대로
        }

        return WriteJSONText(JSONValue::CreateObject(std::move(keys), std::move(values)));  // JSON 텍스트로 만들어 반환 (파일 저장은 Save가 함)
    }
}
