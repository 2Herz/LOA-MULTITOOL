module LostArkMultiTool.Models.TransferData;  // 2부 이관 표 모듈 구현 파일

import std;  // 표준 라이브러리 모듈 가져오기

namespace LostArkMultiTool::Models::TransferData  // 2부 이관 표 네임스페이스 시작
{
    namespace  // 파일 내부 전용 표 영역 시작
    {
        // ===== 장비 이관 표 (기존 장비 Lv "초과 ~ 이하" → 이관 장비, 11/25 공지 표 티어 4 구간과 같음) =====
        constexpr std::array<GearTransferRow, 26> GEAR_TABLE{ {
            { 1675, "고급", 0, 1675 },   // 1600 초과 ~ 1675 이하
            { 1680, "고급", 1, 1680 },   // 1675 초과 ~ 1680 이하
            { 1685, "고급", 2, 1685 },   // 1680 초과 ~ 1685 이하
            { 1690, "고급", 3, 1690 },   // 1685 초과 ~ 1690 이하
            { 1695, "고급", 4, 1695 },   // 1690 초과 ~ 1695 이하
            { 1700, "희귀", 0, 1700 },   // 1695 초과 ~ 1700 이하
            { 1705, "희귀", 1, 1705 },   // 1700 초과 ~ 1705 이하
            { 1710, "희귀", 2, 1710 },   // 1705 초과 ~ 1710 이하
            { 1715, "희귀", 3, 1715 },   // 1710 초과 ~ 1715 이하
            { 1720, "희귀", 4, 1720 },   // 1715 초과 ~ 1720 이하 (방송 예시: 1720 → 희귀 4연마)
            { 1725, "영웅", 0, 1725 },   // 1720 초과 ~ 1725 이하
            { 1730, "영웅", 1, 1730 },   // 1725 초과 ~ 1730 이하
            { 1735, "영웅", 2, 1735 },   // 1730 초과 ~ 1735 이하
            { 1740, "영웅", 3, 1740 },   // 1735 초과 ~ 1740 이하
            { 1745, "영웅", 4, 1745 },   // 1740 초과 ~ 1745 이하
            { 1750, "전설", 0, 1750 },   // 1745 초과 ~ 1750 이하
            { 1755, "전설", 1, 1755 },   // 1750 초과 ~ 1755 이하
            { 1760, "전설", 2, 1760 },   // 1755 초과 ~ 1760 이하
            { 1765, "전설", 3, 1765 },   // 1760 초과 ~ 1765 이하
            { 1770, "전설", 4, 1770 },   // 1765 초과 ~ 1770 이하
            { 1775, "유물", 2, 1785 },   // 1770 초과 ~ 1775 이하 (20강 이상 구간은 지금보다 높게 지급)
            { 1780, "유물", 3, 1790 },   // 1775 초과 ~ 1780 이하
            { 1785, "유물", 4, 1795 },   // 1780 초과 ~ 1785 이하
            { 1790, "고대", 0, 1800 },   // 1785 초과 ~ 1790 이하
            { 1795, "고대", 2, 1810 },   // 1790 초과 ~ 1795 이하
            { 1800, "고대", 3, 1815 },   // 1795 초과 ~ 1800 이하 (25강 무기 기준)
        } };

        // ===== 에스더 무기 이관 표 (11/25 공지: 진화 · 엘라 → 엘라 단계 · 레벨 · 무기 슬롯 재련 · 환급 기운 · 환급 키트) =====
        constexpr std::array<EstherTransferRow, 20> ESTHER_TABLE{ {
            { 0, 0, 1100, 1, 0, 1100, 0, 0, 0 },           // 0진화
            { 1, 0, 1200, 1, 0, 1100, 0, 1, 10 },          // 1진화
            { 2, 0, 1300, 1, 0, 1100, 0, 3, 310 },         // 2진화
            { 3, 0, 1400, 1, 0, 1100, 0, 8, 810 },         // 3진화
            { 4, 0, 1500, 1, 0, 1100, 0, 18, 1810 },       // 4진화
            { 5, 0, 1600, 1, 0, 1100, 0, 28, 3310 },       // 5진화
            { 6, 0, 1625, 2, 0, 1625, 0, 20, 3000 },       // 6진화
            { 7, 0, 1635, 2, 0, 1625, 0, 40, 7000 },       // 7진화
            { 6, 1, 1650, 2, 0, 1625, 9, 40, 11500 },      // 6진화 엘라1
            { 7, 1, 1665, 2, 0, 1625, 9, 60, 15500 },      // 7진화 엘라1
            { 6, 2, 1675, 2, 0, 1625, 9, 60, 20000 },      // 6진화 엘라2
            { 8, 0, 1645, 2, 0, 1625, 11, 70, 12000 },     // 8진화
            { 7, 2, 1695, 3, 0, 1735, 12, 20, 12000 },     // 7진화 엘라2
            { 7, 3, 1785, 3, 0, 1735, 14, 20, 14500 },     // 7진화 엘라3
            { 8, 1, 1680, 3, 0, 1735, 14, 30, 8500 },      // 8진화 엘라1
            { 8, 2, 1715, 3, 0, 1735, 18, 50, 17000 },     // 8진화 엘라2
            { 8, 3, 1775, 3, 0, 1735, 20, 50, 19500 },     // 8진화 엘라3
            { 9, 2, 1745, 3, 0, 1735, 22, 80, 24000 },     // 9진화 엘라2
            { 9, 3, 1800, 4, 0, 1840, 25, 20, 10500 },     // 9진화 엘라3
            { 10, 3, 1830, 4, 5, 1865, 25, 0, 0 },         // 10진화 엘라3 (4단계 + 연마 5, 환급 없음)
        } };

        // ===== 서포터 직업 (이 밖의 직업은 딜러, 팔찌 이관에서 서포터 옵션만 있는 팔찌 제외 판정에 씀) =====
        constexpr std::array<std::string_view, 4> SUPPORTER_CLASSES{ "바드", "도화가", "홀리나이트", "발키리" };

        // ===== 유효 각인 (11/25 공지 "유효 각인 및 어빌리티 스톤 이관 기준") =====
        constexpr std::array<std::string_view, 22> DEALER_ENGRAVINGS{
            "각성", "결투의 대가", "기습의 대가", "달인의 저력", "돌격대장", "마나 효율 증가", "바리케이드", "부러진 뼈",
            "속전속결", "슈퍼 차지", "시선 집중", "아드레날린", "안정된 상태", "약자 무시", "에테르 포식자", "예리한 둔기",
            "원한", "저주받은 인형", "정밀 단도", "질량 증가", "추진력", "타격의 대가" };   // 딜러 22종
        constexpr std::array<std::string_view, 11> SUPPORTER_ENGRAVINGS{
            "각성", "구슬동자", "급소 타격", "마나의 흐름", "분쇄의 주먹", "위기 모면", "전문의", "정기 흡수",
            "중갑 착용", "최대 마나 증가", "폭발물 전문가" };   // 서포터 11종

        // ===== 2부 슬롯 ↔ 기준 부위 =====
        constexpr std::array<SlotPair, SLOT_COUNT_PER_SIDE> ARMOR_SIDE_PAIRS{ {
            { "무기", "무기", false },     // 무기 = 무기
            { "투구", "투구", false },     // 투구 = 투구
            { "견갑", "어깨", false },     // 견갑 = API "어깨"
            { "상의", "상의", false },     // 상의 = 상의
            { "하의", "하의", false },     // 하의 = 하의
            { "장갑", "장갑", false },     // 장갑 = 장갑
            { "완갑", "무기", false },     // 완갑 = 무기 기준
            { "허리띠", "무기", true },    // 새 슬롯, 무기 기준
        } };
        constexpr std::array<SlotPair, SLOT_COUNT_PER_SIDE> ACCESSORY_SIDE_PAIRS{ {
            { "목걸이", "투구", false },   // 투구 → 목걸이
            { "귀걸이1", "어깨", false },  // 견갑 → 귀걸이1
            { "귀걸이2", "상의", false },  // 상의 → 귀걸이2
            { "반지1", "하의", false },    // 하의 → 반지1
            { "반지2", "장갑", false },    // 장갑 → 반지2
            { "성물", "무기", true },      // 새 슬롯, 무기 기준
            { "인장", "무기", true },      // 새 슬롯(지금 팔찌가 주문서로 이관), 무기 기준
            { "팔찌", "무기", false },     // 무기 기준 (팔찌 슬롯은 새로 키움)
        } };

        // ===== 연마 효과 상 · 중 · 하 (2026-11 장신구 툴팁 905개에서 확인한 수치) =====
        constexpr std::array<PolishTier, 18> POLISH_TIERS{ {
            { "추가피해", { 2.6, 1.6, 0.7 } },                          // 딜러 목걸이
            { "적에게주는피해", { 2.0, 1.2, 0.55 } },                   // 딜러 목걸이
            { "공격력%", { 1.55, 0.95, 0.4 } },                         // 딜러 귀걸이
            { "무기공격력%", { 3.0, 1.8, 0.8 } },                       // 딜러 귀걸이 · 서포터 귀걸이
            { "치명타적중률", { 1.55, 0.95, 0.4 } },                    // 딜러 반지
            { "치명타피해", { 4.0, 2.4, 1.1 } },                        // 딜러 반지
            { "낙인력", { 8.0, 4.8, 2.15 } },                           // 서포터 목걸이
            { "세레나데,신앙,조화게이지획득량", { 6.0, 3.6, 1.6 } },    // 서포터 목걸이
            { "아군공격력강화효과", { 5.0, 3.0, 1.35 } },               // 서포터 반지
            { "아군피해량강화효과", { 7.5, 4.5, 2.0 } },                // 서포터 반지
            { "공격력+", { 390.0, 195.0, 80.0 } },                      // 자잘한 옵션 (세 번째 칸)
            { "무기공격력+", { 960.0, 480.0, 195.0 } },                 // 자잘한 옵션 · 서포터 귀걸이
            { "최대생명력", { 6500.0, 3250.0, 1300.0 } },               // 서포터 귀걸이 세 번째 칸
            { "파티원보호막효과", { 3.5, 2.1, 0.95 } },                 // 서포터 귀걸이 세 번째 칸
            { "파티원회복효과", { 3.5, 2.1, 0.95 } },                   // 서포터 귀걸이 세 번째 칸
            { "상태이상공격지속시간", { 1.0, 0.5, 0.2 } },              // 점수 없는 옵션 (표시용)
            { "전투중생명력회복량", { 50.0, 25.0, 10.0 } },             // 점수 없는 옵션 (표시용)
            { "최대마나", { 30.0, 15.0, 6.0 } },                        // 점수 없는 옵션 (표시용)
        } };
        constexpr std::array<std::string_view, POLISH_RANK_COUNT + 1> POLISH_RANK_NAMES{ "상", "중", "하", "×" };   // 등급 이름 (번호 = PolishRank, × = 옵션 없음)

        // 세 번째 칸으로 인정하는 옵션 (11/25 공지 "딜러/서포터별 옵션 정보")
        constexpr std::array<std::string_view, 2> ATTACK_FILLERS{ "공격력+", "무기공격력+" };   // 딜러 목걸이 · 귀걸이 · 반지
        constexpr std::array<std::string_view, 2> SUPPORT_NECK_RING_FILLERS{ "무기공격력+", "최대생명력" };   // 서포터 목걸이 · 반지
        constexpr std::array<std::string_view, 3> SUPPORT_EARRING_FILLERS{ "최대생명력", "파티원보호막효과", "파티원회복효과" };   // 서포터 귀걸이

        constexpr std::array<AccessoryRule, 3> DEALER_RULES{ {
            { "목걸이", { "추가피해", "적에게주는피해" }, ATTACK_FILLERS },   // 딜러 목걸이
            { "귀걸이", { "공격력%", "무기공격력%" }, ATTACK_FILLERS },         // 딜러 귀걸이
            { "반지", { "치명타적중률", "치명타피해" }, ATTACK_FILLERS },       // 딜러 반지
        } };
        constexpr std::array<AccessoryRule, 3> SUPPORTER_RULES{ {
            { "목걸이", { "낙인력", "세레나데,신앙,조화게이지획득량" }, SUPPORT_NECK_RING_FILLERS },   // 서포터 목걸이
            { "귀걸이", { "무기공격력%", "무기공격력+" }, SUPPORT_EARRING_FILLERS },                   // 서포터 귀걸이
            { "반지", { "아군공격력강화효과", "아군피해량강화효과" }, SUPPORT_NECK_RING_FILLERS },      // 서포터 반지
        } };

        // ===== 팔찌 옵션 티어 (11/25 공지 표와 같음, 위에서부터 처음 맞는 규칙) =====
        constexpr std::array<BraceletRule, 23> BRACELET_RULES{ {
            { { "치명타피해저항", "" }, "치피저감 & 아공강", "4티어", "1티어" },              // 서포터 1티어 (치명타 피해보다 먼저 검사)
            { { "치명타저항", "" }, "치저감 & 아공강", "4티어", "1티어" },                    // 서포터 1티어
            { { "방어력을", "감소" }, "방감 & 아공강", "4티어", "1티어" },                     // 서포터 1티어
            { { "보호효과(보호막", "" }, "보호 시 적주피 & 아공강", "4티어", "1티어" },        // 서포터 1티어
            { { "치명타적중률", "치명타로적중시" }, "치적 & 치명 시 피해", "1티어", "" },      // 딜러 1티어
            { { "치명타피해", "치명타로적중시" }, "치피 & 치명 시 피해", "1티어", "" },        // 딜러 1티어
            { { "추가피해", "악마및대악마" }, "추피 & 악마 · 대악마", "1티어", "" },            // 딜러 1티어
            { { "재사용대기시간이", "증가하지만" }, "재사용 대기 증가 & 적주피", "1티어", "" },   // 딜러 1티어
            { { "무력화상태의적", "" }, "적주피 & 무력화 대상 피해", "1티어", "" },            // 딜러 1티어
            { { "아군공격력강화", "" }, "아공강", "", "2티어" },                                // 서포터 2티어
            { { "아군피해량강화", "" }, "아피강", "", "2티어" },                                // 서포터 2티어
            { { "방향성공격이아닌", "" }, "비방향성 적주피", "2티어", "" },                     // 딜러 2티어
            { { "백어택", "" }, "백어택 적주피", "2티어", "" },                                 // 딜러 2티어
            { { "헤드어택", "" }, "헤드어택 적주피", "2티어", "" },                             // 딜러 2티어
            { { "무기공격력", "공격및이동속도" }, "공격 적중 시 무공 · 공이속", "3티어", "3티어" },   // 3티어 (매 초 중첩형)
            { { "무기공격력", "생명력이" }, "무공 & 생명력 50%↑ 무공", "3티어+", "3티어+" },     // 3티어+
            { { "무기공격력", "초마다" }, "무공 & 30초마다 120초 무공", "3티어+", "3티어+" },     // 3티어+
            { { "무기공격력", "" }, "무공", "3티어", "3티어" },                                 // 3티어
            { { "추가피해", "" }, "추피", "2티어", "" },                                        // 딜러 2티어
            { { "적에게주는피해", "" }, "적주피", "2티어", "" },                                // 딜러 2티어
            { { "치명타피해", "" }, "치피", "2티어", "" },                                      // 딜러 2티어
            { { "치명타적중률", "" }, "치적", "2티어", "" },                                    // 딜러 2티어
            { { "공격및이동속도", "" }, "공이속 (점수 없음)", "", "" },                         // 공이속 단일 옵션은 점수 없음
        } };
        constexpr std::array<BraceletStatRule, 6> BRACELET_STAT_RULES{ {
            { "치명", "2티어+", "" },        // 서포터는 치명 점수 없음
            { "특화", "2티어+", "2티어" },   // 딜러 2티어+ · 서포터 2티어
            { "신속", "2티어+", "2티어" },   // 딜러 2티어+ · 서포터 2티어
            { "힘", "5티어", "4티어" },       // 주스탯
            { "민첩", "5티어", "4티어" },     // 주스탯
            { "지능", "5티어", "4티어" },     // 주스탯
        } };

        // ===== 스톤 활성화 포인트 → 각인 업그레이드 (12/23 공지: 합계 4는 2+2 · 4+0 모두 슬롯 1개 3단계) =====
        constexpr std::array<StoneTransferRow, 9> STONE_TABLE{ {
            { 4, 4, "슬롯 5개 7단계 +@" },   // 8 (4+4)
            { 4, 3, "슬롯 5개 7단계" },      // 7 (4+3)
            { 3, 3, "슬롯 4개 7단계" },      // 6 (3+3)
            { 4, 2, "슬롯 3개 7단계" },      // 6 (4+2)
            { 4, 1, "슬롯 2개 7단계" },      // 5 (4+1)
            { 3, 2, "슬롯 2개 7단계" },      // 5 (3+2, 예: 9/7돌)
            { 3, 1, "슬롯 1개 5단계" },      // 4 (3+1)
            { 2, 2, "슬롯 1개 3단계" },      // 4 (2+2)
            { 4, 0, "슬롯 1개 3단계" },      // 4 (4+0, 12/23 공지에서 추가 · 2+2와 같은 결과)
        } };

        // ===== 반영 안 된 스톤 (합계 5 이상) → 장신구 마력핵 (12/23 공지, 합계 8은 공지에 없음) =====
        constexpr int CORE_SUM_FIVE_COUNT{ 10 };    // 합계 5 (4+1 · 3+2) → 마력핵 10개
        constexpr int CORE_FOUR_TWO_COUNT{ 20 };    // 4+2 → 마력핵 20개
        constexpr int CORE_THREE_THREE_COUNT{ 30 }; // 3+3 → 마력핵 30개
        constexpr int CORE_SUM_SEVEN_COUNT{ 50 };   // 합계 7 (4+3) → 마력핵 50개
        constexpr int CORE_NONE_COUNT{ 0 };         // 표 밖 (마력핵 없음)
        constexpr std::array<StoneCoreRow, 5> STONE_CORE_TABLE{ {
            { 4, 3, CORE_SUM_SEVEN_COUNT },     // 7 (4+3)
            { 3, 3, CORE_THREE_THREE_COUNT },   // 6 (3+3)
            { 4, 2, CORE_FOUR_TWO_COUNT },      // 6 (4+2)
            { 4, 1, CORE_SUM_FIVE_COUNT },      // 5 (4+1)
            { 3, 2, CORE_SUM_FIVE_COUNT },      // 5 (3+2)
        } };

        constexpr std::string_view SOURCE_TEXT{ "12/23 2부 업데이트 공지 기준" };   // 표 출처 (11/25 사전 안내 표 + 12/23 공지 정정)

        // ===== 2부 업데이트 안내 글자 =====
        constexpr std::string_view UPDATE_BEFORE_FORMAT{ "{}/{} 2부 업데이트 적용 · D-{}" };   // 업데이트 전 ("12/23 2부 업데이트 적용 · D-21")
        constexpr std::string_view UPDATE_TODAY_FORMAT{ "{}/{} 2부 업데이트 D-DAY · {}" };      // 업데이트 당일 (D-DAY + 적용 안내)
        constexpr std::string_view UPDATE_APPLIED_TEXT{ "2부 업데이트가 적용됐어요 · 실제 이관 결과는 게임에서 확인해 주세요" };   // 업데이트 당일 · 이후
        constexpr int UPDATE_TODAY_DAYS{ 0 };   // 당일의 남은 일수
    }

    std::span<const GearTransferRow> GetGearTable() noexcept { return GEAR_TABLE; }                 // 장비 이관 표
    std::span<const EstherTransferRow> GetEstherTable() noexcept { return ESTHER_TABLE; }           // 에스더 무기 이관 표
    std::span<const SlotPair> GetArmorSidePairs() noexcept { return ARMOR_SIDE_PAIRS; }             // 장비 쪽 8칸
    std::span<const SlotPair> GetAccessorySidePairs() noexcept { return ACCESSORY_SIDE_PAIRS; }     // 장신구 쪽 8칸
    std::span<const PolishTier> GetPolishTiers() noexcept { return POLISH_TIERS; }                  // 연마 효과 상 · 중 · 하
    std::span<const AccessoryRule> GetDealerAccessoryRules() noexcept { return DEALER_RULES; }      // 딜러 장신구 규칙
    std::span<const AccessoryRule> GetSupporterAccessoryRules() noexcept { return SUPPORTER_RULES; }   // 서포터 장신구 규칙
    std::span<const BraceletRule> GetBraceletRules() noexcept { return BRACELET_RULES; }            // 팔찌 옵션 티어
    std::span<const BraceletStatRule> GetBraceletStatRules() noexcept { return BRACELET_STAT_RULES; }   // 팔찌 스탯 티어
    std::span<const StoneTransferRow> GetStoneTable() noexcept { return STONE_TABLE; }              // 스톤 표
    std::span<const StoneCoreRow> GetStoneCoreTable() noexcept { return STONE_CORE_TABLE; }         // 마력핵 표

    // 활성화 포인트 → 장신구 마력핵 수 (표 밖이면 0)
    int FindStoneCoreCount(int high, int low) noexcept
    {
        const int sortedHigh{ std::max(high, low) };   // 높은 쪽 (순서가 바뀌어 들어와도 같게)
        const int sortedLow{ std::min(high, low) };    // 낮은 쪽
        for (const StoneCoreRow& row : STONE_CORE_TABLE)   // 표의 행마다
        {
            if (row.m_high == sortedHigh && row.m_low == sortedLow) return row.m_count;   // 같은 조합
        }
        return CORE_NONE_COUNT;   // 표 밖
    }
    std::string_view GetSourceText() noexcept { return SOURCE_TEXT; }                               // 표 출처
    bool IsSupporterClass(std::string_view className) noexcept { return std::ranges::contains(SUPPORTER_CLASSES, className); }   // 서포터 직업인지
    bool IsDealerEngraving(std::string_view name) noexcept { return std::ranges::contains(DEALER_ENGRAVINGS, name); }            // 딜러 유효 각인인지
    bool IsSupporterEngraving(std::string_view name) noexcept { return std::ranges::contains(SUPPORTER_ENGRAVINGS, name); }      // 서포터 유효 각인인지

    // 상 · 중 · 하 · - 이름
    std::string_view GetPolishRankName(PolishRank rank) noexcept
    {
        const std::size_t index{ static_cast<std::size_t>(rank) };   // 등급 번호
        return index < POLISH_RANK_NAMES.size() ? POLISH_RANK_NAMES[index] : POLISH_RANK_NAMES.back();   // 범위 밖이면 "-"
    }

    // 2부 업데이트 날짜
    std::chrono::year_month_day GetUpdateDate() noexcept
    {
        return UPDATE_DATE;   // 공식 발표 날짜 (2026-12-23)
    }

    // 오늘부터 업데이트까지 남은 일수 (지나면 음수)
    int GetDaysUntilUpdate(const std::chrono::year_month_day& today) noexcept
    {
        if (!today.ok()) return UPDATE_TODAY_DAYS;   // 올바른 날짜가 아니면 당일로 취급 (계산 불가)
        const std::chrono::sys_days updateDays{ UPDATE_DATE };   // 업데이트 날짜 → 일 단위 시점
        const std::chrono::sys_days todayDays{ today };          // 오늘 → 일 단위 시점
        return static_cast<int>((updateDays - todayDays).count());   // 두 날짜 사이 일수
    }

    // 업데이트가 적용됐는지 (당일 포함)
    bool IsUpdateApplied(const std::chrono::year_month_day& today) noexcept
    {
        return GetDaysUntilUpdate(today) <= UPDATE_TODAY_DAYS;   // 남은 일수가 0 이하면 적용
    }

    // 탭 위 안내 한 줄 (UTF-8)
    std::string MakeUpdateNotice(const std::chrono::year_month_day& today)
    {
        const int daysLeft{ GetDaysUntilUpdate(today) };   // 남은 일수
        const unsigned month{ static_cast<unsigned>(UPDATE_MONTH) };   // 업데이트 월 숫자
        const unsigned day{ static_cast<unsigned>(UPDATE_DAY) };       // 업데이트 일 숫자
        if (daysLeft > UPDATE_TODAY_DAYS) return std::format(UPDATE_BEFORE_FORMAT, month, day, daysLeft);   // 업데이트 전 → D-N
        if (daysLeft == UPDATE_TODAY_DAYS) return std::format(UPDATE_TODAY_FORMAT, month, day, UPDATE_APPLIED_TEXT);   // 당일 → D-DAY + 적용 안내
        return std::string{ UPDATE_APPLIED_TEXT };   // 이후 → 적용 안내
    }
}
