module LostArkMultiTool.Models.CombatCoefficientData;  // 계수 데이터 모듈 구현 파일

import std;  // 표준 라이브러리 모듈 가져오기

// 손으로 고치는 파일 (1부 전투력 계수 표는 쓰는 곳이 없어 지웠고, 무기고 해석에 쓰는 이름 표만 남음)
namespace LostArkMultiTool::Models::CombatCoefficientData  // 계수 데이터 네임스페이스 시작
{
    namespace  // 파일 내부 전용 표 영역 시작
    {
        // 팔찌 스탯 종류 선택지
        constexpr std::array<std::string_view, 11> BRACELET_STAT_TYPES{ {   // 선택지 11개
            "없음",   // 선택지
            "신속",   // 선택지
            "힘",   // 선택지
            "민첩",   // 선택지
            "지능",   // 선택지
            "치명",   // 선택지
            "특화",   // 선택지
            "제압",   // 선택지
            "인내",   // 선택지
            "숙련",   // 선택지
            "체력",   // 선택지
        } };   // BRACELET_STAT_TYPES 끝

        // 서포터 아크 패시브 칭호 (이 칭호면 서포터로 계산)
        constexpr std::array<std::string_view, 4> SUPPORTER_TITLES{ {   // 서포터 칭호 4개
            "축복의 오라",   // 홀리나이트
            "만개",          // 도화가
            "절실한 구원",   // 바드
            "해방자",        // 발키리
        } };   // SUPPORTER_TITLES 끝
    }   // 익명 네임스페이스 끝

    // 팔찌 스탯 종류 이름 표
    std::span<const std::string_view> GetBraceletStatTypes() noexcept
    {
        return BRACELET_STAT_TYPES;   // 종류 표 반환
    }

    // 칭호가 서포터 칭호인지
    bool IsSupporterTitle(std::string_view title) noexcept
    {
        return std::ranges::find(SUPPORTER_TITLES, title) != SUPPORTER_TITLES.end();   // 표에 있으면 서포터
    }
}   // 계수 데이터 네임스페이스 끝
