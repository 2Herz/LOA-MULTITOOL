export module LostArkMultiTool.Views.CombatPhaseEditor;  // 2부 목록형 카드 편집기 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.CombatPhaseModel;  // 2부 상대 모델 가져오기
import LostArkMultiTool.Models.CharacterArmory;  // 캐릭터 무기고 모델 가져오기
import LostArkMultiTool.Views.CombatSimulatorView;  // 전투력 시뮬레이터 화면 (카드 행 형식) 가져오기

export namespace LostArkMultiTool::Views  // 화면 네임스페이스 내보내기 시작
{
    // 2부 목록형 카드 5개의 행 만들기 + 사용자가 고른 선택지를 목표에 반영 (화면 부품을 모름 → 행 글자만 만들어 줌)
    //   마력 주입 효과 카드: 슬롯마다 제목 행(위상 · 위상 기본 효과) + 줄 행(종류 · 등급 선택)
    //   연마 효과 카드: 장비 표에서 고른 부위의 제목 행 + 기본 효과 행 + 줄 행(번뜩임 값으로 바꿔 보기, 목표에서 새로 열리는 줄 포함)
    //   각인 · 아크 그리드 카드: 각인(각인서 단계 · 슬롯 레벨 선택) + 코어(등급 · 포인트 선택) + 역할에 맞는 젬 효과 3개(레벨 합 입력), 자료 범위 밖이면 계산 제외로 잠금
    //   계산 제외 카드: 전투력 영향을 확인하지 못했거나 화면에서 바꿀 수 없어 계산에 넣지 않은 효과 목록 (읽기 전용)
    //   계산 내역 카드: 주스탯 · 무기 공격력 · 기본 공격력 · 공격 증폭력 · 스킬 % (서포터는 지원 합) · 보석 · 각인 · 아크 그리드 · 연마 특수와 요소별 배율 (읽기 전용)
    // 마력 주입 선택지 · 계산 제외 표시는 상태의 역할(딜러 · 서포터)에 맞춤
    // 행 배치는 현재 상태 모양(슬롯 · 줄 수)으로만 정해짐 → 같은 상태를 넘기면 BuildRows와 Apply의 행 번호가 늘 같음
    class CombatPhaseEditor
    {
    public:  // 공개 멤버 시작
        // 마력 주입 효과 카드 행
        [[nodiscard]] std::vector<CombatListRow> BuildEnchantRows(const Core::PhaseCombatState& current, const Core::PhaseCombatState& target) const;

        // 연마 효과 카드 행 (줄이 있는 부위가 없으면 안내 행 하나)
        [[nodiscard]] std::vector<CombatListRow> BuildPolishRows(const Core::PhaseCombatState& current, const Core::PhaseCombatState& target, std::optional<std::size_t> partIndex) const;  // partIndex = 고른 연마 부위 (없으면 안내 한 줄)

        // 각인 · 아크 그리드 카드 행 (정보가 하나도 없으면 안내 행 하나)
        [[nodiscard]] std::vector<CombatListRow> BuildSetupRows(const Core::PhaseCombatState& current, const Core::PhaseCombatState& target) const;  // 각인 · 아크 그리드 행 만들기 선언

        // 계산 제외 카드 행 (무기고 원본 값 + 현재 상태, 목표는 고대 장비의 연마 단계를 올렸는지 확인할 때만 씀)
        [[nodiscard]] std::vector<CombatListRow> BuildExcludedRows(const Models::CharacterArmory& armory, const Core::PhaseCombatState& current, const Core::PhaseCombatState& target) const;  // 계산 제외 카드 행 만들기 함수 선언

        // 계산 내역 카드 행 (현재 → 목표 값 · 요소별 배율)
        [[nodiscard]] std::vector<CombatListRow> BuildBreakdownRows(const Core::PhaseCombatResult& result) const;

        // 마력 주입 줄 행에서 고른 선택지 글자 → 목표 반영 (바꿨으면 true, 제목 행 · 범위 밖 · 모르는 글자면 false)
        [[nodiscard]] bool ApplyEnchant(std::size_t row, const std::wstring& text, const Core::PhaseCombatState& current, Core::PhaseCombatState& target) const;

        // 각인 · 코어 행에서 고른 선택지 글자 또는 젬 효과 행에 넣은 숫자 → 목표 반영 (바꿨으면 true, 계산 제외 행이면 false)
        [[nodiscard]] bool ApplySetup(std::size_t row, const std::wstring& text, const Core::PhaseCombatState& current, Core::PhaseCombatState& target) const;  // 각인 · 아크 그리드 입력 반영 선언

        // 연마 줄 행에서 고른 선택지 글자 → 목표 반영 (바꿨으면 true)
        [[nodiscard]] bool ApplyPolish(std::size_t row, const std::wstring& text, const Core::PhaseCombatState& current, Core::PhaseCombatState& target, std::optional<std::size_t> partIndex) const;  // partIndex = 고른 연마 부위
    };
}
