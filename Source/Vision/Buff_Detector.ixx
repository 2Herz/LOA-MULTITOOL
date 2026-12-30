export module LostArkMultiTool.Vision.BuffDetector;  // 버프 타이머 인식기 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Vision.BuffTemplates;  // 버프 종류 · 템플릿 가져오기
import LostArkMultiTool.Vision.FrameImage;  // 캡처 프레임 가져오기

// 보스 체력바 아래 디버프 줄 · 스킬 바 위 버프 줄(2부: 두 줄)에서 암흑 수류탄 · 아드로핀 · 서폿 버프 4종과 남은 시간 읽기
// 1) 아이콘 찾기: 테두리 색(디버프 빨강, 버프 초록 · 서폿 금색 · 크림+짙은 선)으로 된 정사각형 → 가로 테두리 한 줄(6칸 이하 끊김은 이어 봄) + 양옆 세로 테두리 75% 이상
// 2) 종류: 테두리 안쪽을 16x16으로 줄여(상자 평균) 템플릿과 정규화 상관계수 비교 (0.70 이상)
// 3) 남은 시간: 아이콘 아래 글자 줄에서 밝고 둘레가 어두운 픽셀(글자 + 그림자) 중 글자 색(버프: 초록빛 흰색 · 서폿 노란색)만 남기고
//    열 단위로 나눠 숫자 · 소수점 · 단위(초 · 분) 글자 모양을 다이스 계수로 비교 (OCR보다 정확 · 빠름, 1080p 기준 크기로 맞춤)
// 화면 전체를 한 번 훑는 가벼운 픽셀 계산이라 감시 스레드가 짧은 주기로 불러도 됨 (OCR 없음)
//   Buff_Detector.cpp      : 영역 · 아이콘 찾기 · 종류 · 줄 나누기
//   Buff_Detector_Text.cpp : 남은 시간 글자 (칸 맞추기 · 글자 나누기)
// 2부(2026-12-23) 배치: 스킬 바 위 왼쪽에 버프 2줄 — 윗줄 = 다른 캐릭터가 준 버프(서폿 포함), 아랫줄 = 내가 만든 버프 (디버프는 1줄 그대로)
export namespace LostArkMultiTool::Vision  // 화면 인식 네임스페이스 내보내기 시작
{
    // 버프 표시 배치 (1부 코드는 지우지 않고 스위치로 남김)
    enum class BuffLayout
    {
        LAYOUT_PART1,   // 1부: 스킬 바 위 가운데 한 줄 (내 버프 · 남 버프 섞임)
        LAYOUT_PART2    // 2부: 스킬 바 위 왼쪽 두 줄 (윗줄 남 버프 · 아랫줄 내 버프)
    };

    // 아이콘이 있던 줄
    enum class BuffRow
    {
        ROW_DEBUFF,     // 보스 디버프 줄
        ROW_OTHERS,     // 2부 윗줄: 다른 캐릭터가 준 버프 (서폿 포함)
        ROW_SELF,       // 2부 아랫줄: 내가 만든 버프 (자버프)
        ROW_SINGLE      // 1부 한 줄 (누가 줬는지 구분 없음)
    };

    // 알아본 버프 아이콘 하나
    struct BuffIcon
    {
        BuffKind m_kind{};                 // 종류
        PixelRect m_bounds;                // 아이콘 위치 (프레임 기준, 테두리 포함)
        bool m_isDebuff{};                 // 보스 디버프 줄인지
        double m_score{};                  // 템플릿 일치 점수 (0 ~ 1)
        std::optional<double> m_seconds;   // 남은 시간 (초, 못 읽으면 nullopt)
        std::optional<std::size_t> m_skillIndex;   // 서폿 직업 스킬 버프면 GetBuffSkills() 번호
        BuffRow m_row{ BuffRow::ROW_SINGLE };      // 있던 줄 (디버프 · 남 버프 · 내 버프 · 1부 한 줄)
    };

    // 한 장에서 읽은 결과
    struct BuffReading
    {
        std::vector<BuffIcon> m_icons;     // 알아본 아이콘들 (모르는 아이콘은 뺌)
    };

    // 버프 타이머 인식기 (상태 없는 함수 모음)
    class BuffDetector
    {
    public:
        static constexpr double MIN_SKILL_SCORE{ 0.85 };  // 직업 스킬 버프 점수 하한 (통합 아이콘이 아닌 아이콘만, 스킬 그림은 게임 화면과 조금 달라 높게)
        static constexpr double MIN_ICON_SCORE{ 0.70 };   // 종류 점수 하한 (샘플: 같은 아이콘이 다른 전투에서 0.79까지 떨어짐, 다른 아이콘 0.49 이하)
        static constexpr BuffLayout ACTIVE_LAYOUT{ BuffLayout::LAYOUT_PART2 };   // 지금 쓰는 버프 배치 (1부로 돌리려면 LAYOUT_PART1)

        [[nodiscard]] static PixelRect GetDebuffArea(int frameWidth, int frameHeight) noexcept;   // 보스 디버프 줄을 찾을 영역 (위쪽 가운데)
        [[nodiscard]] static PixelRect GetBuffArea(int frameWidth, int frameHeight) noexcept;     // 버프 줄을 찾을 영역 (2부: 스킬 바 위 왼쪽 두 줄, 1부: 아래쪽 가운데 한 줄)
        // 버프 아이콘마다 줄 나누기 (2부: 두 줄이면 아래 줄 = 내 버프 · 위 줄 = 남 버프, 한 줄이면 높이 비율로, 1부: 모두 ROW_SINGLE), icons와 같은 순서
        [[nodiscard]] static std::vector<BuffRow> ClassifyRows(std::span<const PixelRect> icons, int frameHeight);
        // 아이콘 테두리 찾기 (isDebuff: 빨간 테두리, 아니면 초록 · 금색 테두리), 왼쪽부터
        [[nodiscard]] static std::vector<PixelRect> FindIcons(const FrameImage& frame, const PixelRect& area, bool isDebuff);
        // 아이콘 종류 (템플릿 점수가 가장 높은 종류와 점수, 점수가 하한보다 낮으면 nullopt)
        [[nodiscard]] static std::optional<std::pair<BuffKind, double>> Identify(const FrameImage& frame, const PixelRect& icon);
        // 서폿 직업 스킬 버프 (GetBuffSkills() 번호와 점수, 하한보다 낮으면 nullopt)
        [[nodiscard]] static std::optional<std::pair<std::size_t, double>> IdentifySkill(const FrameImage& frame, const PixelRect& icon);
        // 아이콘 아래 남은 시간 글자 ("18s" · "0.7s" · "5m", 못 읽으면 nullopt, 자체 검사용으로도 공개)
        [[nodiscard]] static std::optional<std::string> ReadText(const FrameImage& frame, const PixelRect& icon, bool isDebuff);
        // 글자 → 초 ("18s" → 18, "0.7s" → 0.7, "5m" → 300, 형식이 틀리면 nullopt)
        [[nodiscard]] static std::optional<double> ParseSeconds(std::string_view text) noexcept;
        // 프레임 한 장 읽기 (디버프 줄 + 내 버프 줄)
        [[nodiscard]] static BuffReading Detect(const FrameImage& frame);
    };
}

// 구현 파일 두 개가 함께 쓰는 픽셀 도우미 (내보내지 않음 → 이 모듈 안에서만 보임)
namespace LostArkMultiTool::Vision::BuffDetail
{
    inline constexpr int RGB_CHANNELS{ 3 };   // 템플릿 채널 수
    inline constexpr double TINY{ 1e-6 };     // 0으로 나누기 방지
    inline constexpr double HALF{ 0.5 };      // 절반 (가장 가까운 픽셀)

    // 픽셀 R · G · B
    struct Rgb
    {
        int m_red{};     // 빨강
        int m_green{};   // 초록
        int m_blue{};    // 파랑
    };

    [[nodiscard]] Rgb PixelAt(const FrameImage& frame, int x, int y) noexcept;   // 프레임 픽셀 (범위 밖이면 검정)
}
