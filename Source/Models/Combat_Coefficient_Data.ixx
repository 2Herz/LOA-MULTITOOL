export module LostArkMultiTool.Models.CombatCoefficientData;  // 계수 데이터 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기

// 무기고 해석 · 목표 범위 보정에 쓰는 이름 표와 상한 (손으로 고치는 파일)
// 1부 전투력 계수 표는 쓰는 곳이 없어 지웠음 → 2부 전투력 수치는 CombatPhaseData에 있음
export namespace LostArkMultiTool::Models::CombatCoefficientData  // 계수 데이터 네임스페이스 내보내기 시작
{
    inline constexpr int ENGRAVING_BOOK_MAX_LEVEL{ 4 };   // 각인서 최고 레벨
    inline constexpr int STONE_MAX_LEVEL{ 4 };            // 어빌리티 스톤 각인 최고 레벨

    // 팔찌 스탯 종류 이름 표 ("없음" 포함)
    [[nodiscard]] std::span<const std::string_view> GetBraceletStatTypes() noexcept;

    // 아크 패시브 칭호가 서포터 칭호인지
    [[nodiscard]] bool IsSupporterTitle(std::string_view title) noexcept;
}
