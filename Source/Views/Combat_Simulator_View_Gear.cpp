module LostArkMultiTool.Views.CombatSimulatorView;  // 전투력 시뮬레이터 화면 모듈 구현 파일

// 전투력 시뮬레이터 화면 중 장비 카드: 장비 표 채우기 · 고른 행의 목표 등급 선택

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.Renderer;  // 렌더러 모듈 가져오기 (글자 굵기)
import LostArkMultiTool.Views.Theme;  // 테마(색 · 글꼴 크기) 모듈 가져오기
import LostArkMultiTool.Views.UI.ComboBox;  // 선택 상자 부품 가져오기
import LostArkMultiTool.Views.UI.Grid;  // 표 부품 가져오기
import LostArkMultiTool.Views.UI.Label;  // 글자 상자 부품 가져오기

namespace LostArkMultiTool::Views  // 화면 네임스페이스 시작
{
    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        constexpr std::wstring_view GRADE_DEFAULT_HINT{ L"표에서 장비 행을 고르면 여기서 목표 등급을 정할 수 있어요. 등급을 올리는 비용은 골드당 순위에 넣지 않아요." };  // 행을 고르기 전 안내

        [[nodiscard]] constexpr std::size_t ToGearColumn(CombatGearColumn column) noexcept  // 장비 열 → 열 번호 변환
        {
            return static_cast<std::size_t>(column);  // 열거형 값을 번호로 변환
        }
    }

    void CombatSimulatorView::SetOnGearGradeSelected(std::function<void(std::size_t row, std::size_t gradeIndex)> onGearGradeSelected)  // 장비 목표 등급 선택 알림 연결
    {
        m_onGearGradeSelected = std::move(onGearGradeSelected);  // 콜백 보관
    }

    void CombatSimulatorView::SetOnGearRowSelected(std::function<void(std::size_t row)> onGearRowSelected)  // 장비 표 행 선택 알림 연결
    {
        m_onGearRowSelected = std::move(onGearRowSelected);  // 콜백 보관
    }

    // 장비 표에서 다른 행을 고름 → 등급 선택 상자를 맞추고 알림
    void CombatSimulatorView::OnGearRowChanged()
    {
        SyncGearGrade();  // 등급 선택 상자 · 안내 갱신
        const std::optional<std::size_t> row{ m_gearGrid.GetSelectedRow() };  // 고른 행 번호
        if (!row.has_value()) return;  // 고른 행이 없으면 끝
        if (const auto onGearRowSelected{ m_onGearRowSelected }) onGearRowSelected(*row);  // 등록된 콜백이 있으면 알림
    }

    // 장비 표 다시 채우기 (목표 칸 = 편집 가능하면 어두운 입력 바탕, 바뀐 칸은 강조색 · 굵게, 아이템 = 등급 색)
    void CombatSimulatorView::ShowGears(const std::vector<CombatGearRow>& rows)  // 장비 표 다시 채우기
    {
        m_gearRows = rows;  // 고른 행의 등급 선택지를 찾을 때 씀
        const UI::GridCellStyle readonlyStyle{ Theme::READONLY_BACK_COLOR, Theme::TEXT_COLOR };  // 읽기 전용 칸 모양
        const UI::GridCellStyle lockedStyle{ Theme::READONLY_BACK_COLOR, Theme::MUTED_TEXT_COLOR };  // 잠긴 칸 모양 (흐린 글자색)

        if (m_gearGrid.GetRowCount() != rows.size()) InvalidateLayout();  // 행 수가 바뀌면 카드 높이를 다시 계산
        m_gearGrid.SetRowCount(rows.size());  // 행 개수 맞추기
        for (std::size_t row{}; row < rows.size(); ++row)  // 행마다
        {
            const CombatGearRow& gear{ rows[row] };  // 이번 행의 장비
            const auto setCell{ [this, row](CombatGearColumn column, const std::wstring& text, const UI::GridCellStyle& style, bool isEditable)  // 칸 하나를 채우는 람다
            {
                m_gearGrid.SetCellText(row, ToGearColumn(column), text);  // 칸 글자 설정
                m_gearGrid.SetCellStyle(row, ToGearColumn(column), style);  // 칸 모양 설정
                m_gearGrid.SetCellEditable(row, ToGearColumn(column), isEditable);  // 칸 편집 가능 여부 설정
            } };

            const auto makeTargetStyle{ [](bool hasChange)  // 목표 칸 모양 (바뀌었으면 강조색 · 굵게)
            {
                return UI::GridCellStyle{ Theme::INPUT_BACK_COLOR, hasChange ? Theme::UP_TEXT_COLOR : Theme::TEXT_COLOR, hasChange ? Core::FontWeight::BOLD : Core::FontWeight::NORMAL };  // 입력 바탕 + 강조
            } };

            setCell(CombatGearColumn::COLUMN_PART, gear.m_partName, UI::GridCellStyle{ Theme::LABEL_BACK_COLOR, Theme::HEADER_TEXT_COLOR, Core::FontWeight::BOLD }, false);  // 부위 이름 칸 (편집 불가)
            setCell(CombatGearColumn::COLUMN_ITEM, gear.m_itemName, UI::GridCellStyle{ Theme::CELL_BACK_COLOR, gear.m_hasGradeChange ? Theme::UP_TEXT_COLOR : Theme::GetGradeColor(gear.m_gradeName), Core::FontWeight::BOLD }, false);  // 아이템 이름 칸 (등급 색, 목표 등급이 바뀌면 강조색, 편집 불가)
            setCell(CombatGearColumn::COLUMN_CURRENT_ENHANCEMENT, gear.m_currentEnhancement, readonlyStyle, false);  // 2부 현재 슬롯 재련 칸
            setCell(CombatGearColumn::COLUMN_CURRENT_ADVANCED, gear.m_currentAdvanced, readonlyStyle, false);  // 2부 현재 위상 칸
            setCell(CombatGearColumn::COLUMN_TARGET_ENHANCEMENT, gear.m_targetEnhancement, gear.m_isTargetEditable ? makeTargetStyle(gear.m_hasChange) : lockedStyle, gear.m_isTargetEditable);  // 2부 목표 칸 (위 8행 = 재련, 마력 주입 부위 = 위상)
            setCell(CombatGearColumn::COLUMN_TARGET_ADVANCED, gear.m_targetAdvanced, gear.m_isTargetAdvancedEditable ? makeTargetStyle(gear.m_hasAdvancedChange) : readonlyStyle, gear.m_isTargetAdvancedEditable);  // 2부 목표 연마 칸 (잠긴 부위는 읽기 전용 모양)
            m_gearGrid.SetCellEditText(row, ToGearColumn(CombatGearColumn::COLUMN_TARGET_ADVANCED), gear.m_targetAdvancedEdit);  // 편집할 때는 목표 숫자만 ("3 → 5" 칸 → "5")
        }
        SyncGearGrade();  // 고른 행의 선택지 · 안내도 새 내용으로
    }

    // 고른 행에 맞춰 등급 선택 상자 · 안내 갱신 (선택지가 있는 행일 때만 켬)
    void CombatSimulatorView::SyncGearGrade()
    {
        const std::optional<std::size_t> selected{ m_gearGrid.GetSelectedRow() };  // 표에서 고른 행 번호
        const CombatGearRow* row{ selected.has_value() && *selected < m_gearRows.size() ? &m_gearRows[*selected] : nullptr };  // 고른 행의 내용 (없으면 빈 포인터)
        const bool canChoose{ row != nullptr && !row->m_gradeChoices.empty() };  // 등급을 고를 수 있는 행인지
        m_gearGradeBox.SetItems(canChoose ? row->m_gradeChoices : std::vector<std::wstring>{});  // 선택지 (잠긴 행이면 비움)
        m_gearGradeBox.SetSelectedIndex(canChoose ? row->m_selectedGrade : std::nullopt);  // 목표 등급 표시
        m_gearGradeBox.SetEnabled(canChoose);  // 고를 수 있을 때만 활성
        m_gearGradeHint.SetText(row != nullptr && !row->m_gradeHint.empty() ? row->m_gradeHint : std::wstring{ GRADE_DEFAULT_HINT });  // 행 안내 또는 기본 안내
    }

    // 등급 선택 상자에서 고름 → 고른 행 · 등급 칸 번호를 알림
    void CombatSimulatorView::OnGearGradeChoice()
    {
        const std::optional<std::size_t> row{ m_gearGrid.GetSelectedRow() };  // 표에서 고른 행 번호
        const std::optional<std::size_t> grade{ m_gearGradeBox.GetSelectedIndex() };  // 고른 등급 칸 번호
        if (!row.has_value() || !grade.has_value()) return;  // 고른 행 · 등급이 없으면 무시
        if (const auto onGearGradeSelected{ m_onGearGradeSelected }) onGearGradeSelected(*row, *grade);  // 등록된 콜백이 있으면 알림
    }
}
