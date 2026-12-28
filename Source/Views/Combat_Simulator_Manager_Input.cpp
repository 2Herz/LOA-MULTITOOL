module LostArkMultiTool.Views.CombatSimulatorManager;  // 전투력 시뮬레이터 매니저 모듈 구현 파일

// 전투력 시뮬레이터 매니저 중 사용자 입력: 장비 표(목표 재련 · 위상 · 연마 · 등급) · 보석 목표 · 마력 주입 줄 · 연마 줄 · 각인과 아크 그리드

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.CharacterArmoryStore;  // 캐릭터 무기고 공용 저장소 가져오기
import LostArkMultiTool.Core.CombatPhaseModel;  // 2부 전투력 상대 모델 가져오기
import LostArkMultiTool.Core.NumberFormat;  // 숫자 서식 모듈 가져오기
import LostArkMultiTool.Core.ToolContext;  // 도구 문맥 모듈 가져오기
import LostArkMultiTool.Models.CharacterArmory;  // 캐릭터 무기고 모델 가져오기
import LostArkMultiTool.Models.CombatPhaseData;  // 2부 수치 데이터 가져오기 (위상 · 보석 범위)
import LostArkMultiTool.Views.CombatPhaseEditor;  // 2부 목록형 카드 편집기 가져오기
import LostArkMultiTool.Views.CombatSimulatorDisplay;  // 화면 글자 · 표 행 만들기 가져오기
import LostArkMultiTool.Views.CombatSimulatorTargets;  // 목표 저장 · 복원 가져오기
import LostArkMultiTool.Views.CombatSimulatorView;  // 전투력 시뮬레이터 화면 가져오기

namespace LostArkMultiTool::Views  // 화면 네임스페이스 시작
{
    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        namespace Data = Models::CombatPhaseData;  // 2부 수치 데이터 네임스페이스 별칭

        // ===== 2부 카드 (CombatCard 이름은 1부 그대로, 쓰임새만 바뀜) =====
        constexpr CombatCard CARD_ENCHANT{ CombatCard::CARD_ACCESSORY };   // 마력 주입 효과 카드
        constexpr CombatCard CARD_POLISH{ CombatCard::CARD_ARK_GRID };     // 연마 효과 카드
        constexpr CombatCard CARD_SETUP{ CombatCard::CARD_ENGRAVING };     // 각인 · 아크 그리드 카드

        // ===== 문구 =====
        constexpr std::wstring_view TRIM_CHARACTERS{ L" 　" };   // 일반 공백 · 전각 공백

        [[nodiscard]] std::wstring_view TrimSpaces(std::wstring_view text) noexcept  // 양 끝 공백 제거
        {
            const std::size_t first{ text.find_first_not_of(TRIM_CHARACTERS) };  // 첫 번째 공백 아닌 글자 위치
            if (first == std::wstring_view::npos) return {};  // 전부 공백이면 빈 글자 반환

            const std::size_t last{ text.find_last_not_of(TRIM_CHARACTERS) };  // 마지막 공백 아닌 글자 위치
            return text.substr(first, last - first + 1);  // 공백을 뺀 부분 반환
        }

        // 입력 글자 → 정수 (비었으면 nullopt, 쉼표 · 공백은 NumberFormat이 무시)
        [[nodiscard]] std::optional<int> ParseInteger(const std::wstring& text)  // 입력 글자를 정수로 변환
        {
            if (TrimSpaces(text).empty()) return std::nullopt;  // 비어 있으면 값 없음
            return static_cast<int>(Core::NumberFormat::ParseNumber(text));  // 숫자로 변환해 반환
        }

        // 목표 재련 · 연마 입력 글자 → 단계 (0 ~ maxStage로 맞춤, 비었거나 숫자가 아닌 글자가 섞이면 nullopt = 현재 단계)
        [[nodiscard]] std::optional<int> ParseRefineStage(std::wstring_view text, int maxStage) noexcept  // 단계 입력 글자 읽기
        {
            constexpr int DECIMAL_BASE{ 10 };  // 십진수 자리 올림
            const std::wstring_view trimmed{ TrimSpaces(text) };  // 양 끝 공백을 뺀 글자
            if (trimmed.empty()) return std::nullopt;  // 비어 있으면 값 없음

            int stage{};  // 읽은 단계
            for (const wchar_t character : trimmed)  // 글자마다
            {
                if (character < L'0' || character > L'9') return std::nullopt;  // 숫자가 아니면 값 없음
                stage = std::min(stage * DECIMAL_BASE + static_cast<int>(character - L'0'), maxStage);  // 최고 단계를 넘으면 최고 단계로 (긴 숫자도 넘치지 않음)
            }
            return stage;  // 단계 반환 (숫자만 읽으므로 0 이상)
        }
    }

    // ===================== 사용자 입력 =====================

    // 장비 표: 마지막 열 = 목표 연마, 위 8행 = 목표 재련, 마력 주입 슬롯 행 = 목표 위상 입력 → 1 ~ 11로 맞춰서 반영 (다른 칸 · 숫자가 아니면 원래 값으로)
    void CombatSimulatorManager::OnGearCellEdited(std::size_t row, CombatGearColumn column, const std::wstring& text)
    {
        if (column == CombatGearColumn::COLUMN_TARGET_ADVANCED)  // 연마 칸이면 (모든 행)
        {
            OnPolishCellEdited(row, text);  // 목표 연마 처리
            return;  // 처리 끝
        }
        if (column == CombatGearColumn::COLUMN_TARGET_ENHANCEMENT && row < REFINE_ROW_COUNT)  // 슬롯 재련 행의 목표 칸이면
        {
            OnRefineCellEdited(row, text);  // 목표 재련 처리
            return;  // 처리 끝
        }

        const std::optional<int> value{ ParseInteger(text) };  // 입력 글자를 정수로 변환
        const bool isPhaseCell{ column == CombatGearColumn::COLUMN_TARGET_ENHANCEMENT && row >= REFINE_ROW_COUNT };  // 마력 주입 슬롯 행의 목표 위상 칸인지
        const std::size_t slotIndex{ isPhaseCell ? row - REFINE_ROW_COUNT : 0 };  // 슬롯 번호
        if (!isPhaseCell || !value.has_value() || slotIndex >= m_target.m_slots.size() || slotIndex >= m_current.m_slots.size()  // 위상 칸이 아니거나 숫자가 아니거나 범위 밖이면
            || m_current.m_slots[slotIndex].m_phase < Data::MIN_PHASE)  // 위상 정보가 없는 슬롯이면
        {
            RefreshGears();  // 장비 표를 원래 값으로 되돌림
            return;  // 처리 끝
        }

        Core::ApplySlotPhase(m_target.m_slots[slotIndex], *value);  // 목표 위상 반영 (범위 맞춤 · 줄 수치 이동)
        StoreTargets();  // 목표 기록
        SaveData();  // 파일에 저장
        RefreshGears();  // 장비 표 갱신
        RefreshCards();  // 마력 주입 카드(위상 · 줄 수치) 갱신
        RefreshResult();  // 결과 갱신
    }

    // 연마 칸: 목표 단계 입력 → 0 ~ 5로 맞춰서 반영 (빈 값 · 문자면 현재 단계로 되돌림, 잠긴 부위 · 안 낀 부위는 무시)
    void CombatSimulatorManager::OnPolishCellEdited(std::size_t row, const std::wstring& text)  // 목표 연마 입력 처리
    {
        if (m_armory == nullptr) return;  // 조회 전이면 무시
        const std::optional<std::size_t> index{ FindPolishIndex(*m_armory, m_current, row) };  // 이 행의 연마 부위 번호 (귀걸이 · 반지는 순서로 구분)
        if (!index.has_value() || *index >= m_target.m_polishParts.size())  // 부위를 못 찾으면
        {
            RefreshGears();  // 장비 표를 원래 값으로 되돌림
            return;  // 처리 끝
        }

        const Core::PhasePolishPart& now{ m_current.m_polishParts[*index] };  // 현재 부위
        Core::ApplyPolishStage(m_target.m_polishParts[*index], now, ParseRefineStage(text, Data::MAX_POLISH_STAGE).value_or(now.m_stage));  // 목표 단계 반영 (못 읽으면 현재 단계, 잠긴 부위는 그대로)
        StoreTargets();  // 목표 기록
        SaveData();  // 파일에 저장
        RefreshGears();  // 장비 표 갱신
        RefreshCards();  // 연마 효과 카드(단계) · 계산 제외 카드(고대 안내) 갱신
        RefreshResult();  // 결과 갱신
    }

    // 장비 표에서 고른 행 → 연마 효과 카드를 그 장비로
    void CombatSimulatorManager::OnGearRowSelected(std::size_t row)  // 행 선택 처리
    {
        if (m_gearRow == row) return;  // 같은 행이면 그대로
        m_gearRow = row;  // 고른 행 기억
        if (m_view && m_armory != nullptr) m_view->ShowCard(CARD_POLISH, m_phaseEditor.BuildPolishRows(m_current, m_target, GetPolishPart()));  // 연마 카드만 갱신
    }

    // 연마 효과 카드에 보여 줄 부위: 고른 행의 장비, 고르기 전이면 지금 낀 첫 고대 · 에스더 장비 (없으면 목표에서 줄이 열리는 첫 장비)
    std::optional<std::size_t> CombatSimulatorManager::GetPolishPart() const  // 보여 줄 부위 번호
    {
        if (m_armory == nullptr) return std::nullopt;  // 조회 전이면 없음
        if (m_gearRow.has_value()) return FindPolishIndex(*m_armory, m_current, *m_gearRow);  // 고른 행의 부위 (안 낀 부위면 없음)
        const std::vector<Core::PhasePolishPart>& parts{ m_target.m_polishParts };  // 목표 부위들
        const auto toIndex{ [&parts](auto found) { return found == parts.end() ? std::optional<std::size_t>{} : std::optional<std::size_t>{ static_cast<std::size_t>(std::distance(parts.begin(), found)) }; } };  // 찾은 자리 → 번호
        const std::optional<std::size_t> ancient{ toIndex(std::ranges::find_if(parts, [](const Core::PhasePolishPart& part) { return Data::HasPolishLines(part.m_gradeName); })) };  // 지금 낀 첫 고대 · 에스더 장비
        return ancient.has_value() ? ancient : toIndex(std::ranges::find_if(parts, [](const Core::PhasePolishPart& part) { return !part.m_lines.empty(); }));  // 없으면 목표에서 줄이 열리는 첫 장비
    }

    // 장비 표에서 고른 행의 목표 등급 (연마 목표 단계는 그대로, 잠긴 부위 · 안 낀 부위는 무시)
    void CombatSimulatorManager::OnGearGradeSelected(std::size_t row, std::size_t gradeIndex)  // 목표 등급 처리
    {
        if (m_armory == nullptr) return;  // 조회 전이면 무시
        const std::optional<std::size_t> index{ FindPolishIndex(*m_armory, m_current, row) };  // 이 행의 부위 번호 (귀걸이 · 반지는 순서로 구분)
        if (index.has_value() && *index < m_target.m_polishParts.size())  // 부위를 찾았으면
        {
            Core::ApplyGearGrade(m_target.m_polishParts[*index], m_current.m_polishParts[*index], gradeIndex);  // 목표 등급 반영 (현재 등급이면 현재 값으로 돌아감)
            StoreTargets();  // 목표 기록
            SaveData();  // 파일에 저장
        }
        RefreshGears();  // 장비 표 갱신 (못 바꿨으면 선택 표시를 되돌림)
        RefreshCards();  // 연마 효과 카드(열리는 줄 · 기본 효과) 갱신
        RefreshResult();  // 결과 갱신
    }

    // 슬롯 재련 행: 목표 단계 입력 → 0 ~ 25로 맞춰서 반영 (빈 값 · 문자면 현재 단계로 되돌림, 안 낀 부위는 무시)
    void CombatSimulatorManager::OnRefineCellEdited(std::size_t row, const std::wstring& text)
    {
        if (m_armory == nullptr || row >= REFINE_ROW_COUNT) return;  // 조회 전 · 범위 밖 행이면 무시
        const std::optional<Models::GearItem>& item{ *GetRefineItems(*m_armory)[row] };  // 이 행의 장비
        const std::optional<std::size_t> index{ item.has_value() ? FindRefineIndex(m_current, item->m_type) : std::nullopt };  // 재련 부위 번호
        if (!index.has_value() || *index >= m_target.m_refineParts.size())  // 안 낀 부위 · 모르는 부위면
        {
            RefreshGears();  // 장비 표를 원래 값으로 되돌림
            return;  // 처리 끝
        }

        const Core::PhaseRefinePart& now{ m_current.m_refineParts[*index] };  // 현재 부위
        Core::ApplyRefineStage(m_target.m_refineParts[*index], now, ParseRefineStage(text, Data::MAX_REFINE_STAGE).value_or(now.m_stage));  // 목표 단계 반영 (못 읽으면 현재 단계)
        StoreTargets();  // 목표 기록
        SaveData();  // 파일에 저장
        RefreshGears();  // 장비 표 갱신
        RefreshResult();  // 결과 갱신
    }

    // 기량 칸: 계산 제외라 입력을 잠가 둠 (혹시 알림이 와도 현재 값으로 되돌리기만 함, 목표 · 저장은 바꾸지 않음)
    void CombatSimulatorManager::OnQualityChanged([[maybe_unused]] const std::wstring& text)
    {
        if (!m_view || m_armory == nullptr) return;  // 화면이 없거나 조회 전이면 무시
        m_view->SetQualityTarget(std::to_wstring(std::lround(m_current.m_prowess)));  // 칸을 현재 기량으로 되돌림 (알림 없음)
    }

    // 모든 보석 목표: 현재 유지 = 현재 레벨로 되돌림, N레벨 = 모두 N, 개별 설정 = 그대로 (표에서 고친 값 유지)
    void CombatSimulatorManager::OnGemTargetSelected(std::size_t index)
    {
        if (index >= GetGemIndividualIndex())  // "개별 설정" 선택이면
        {
            RefreshGems();  // 보석 표만 되돌림
            return;  // 처리 끝
        }

        m_target.m_gemLevels = m_current.m_gemLevels;  // 목표 보석을 현재 레벨로 되돌림
        if (index != GEM_KEEP_INDEX) std::ranges::fill(m_target.m_gemLevels, ToGemLevel(index));   // 고른 레벨로 모두 바꿈
        StoreTargets();  // 목표를 저장 설정에 기록
        SaveData();  // 파일에 저장
        RefreshGems();  // 보석 표 갱신
        RefreshResult();  // 결과 갱신
    }

    // 보석 하나 목표 레벨 입력 → 1 ~ 12로 맞춰서 그 보석만 덮어씀
    void CombatSimulatorManager::OnGemCellEdited(std::size_t row, const std::wstring& text)
    {
        const std::optional<int> value{ ParseInteger(text) };  // 입력 글자를 정수로 변환
        if (row >= m_target.m_gemLevels.size() || !value.has_value())  // 행 번호가 범위 밖이거나 숫자가 아니면
        {
            RefreshGems();   // 숫자가 아니면 원래 값으로 되돌림
            return;  // 처리 끝
        }

        m_target.m_gemLevels[row] = std::clamp(*value, Data::MIN_GEM_LEVEL, Data::MAX_GEM_LEVEL);   // 1 ~ 12
        StoreTargets();  // 목표를 저장 설정에 기록
        SaveData();  // 파일에 저장
        RefreshGems();  // 보석 표 갱신
        RefreshResult();  // 결과 갱신
    }

    // 목록형 카드 선택 (마력 주입 줄 · 연마 줄 · 각인 · 코어 · 젬 효과만 고칠 수 있음, 편집기가 목표 상태에 반영 → 저장 · 화면 갱신)
    void CombatSimulatorManager::OnCardEdited(CombatCard card, std::size_t row, const std::wstring& text)
    {
        bool isChanged{};  // 목표가 바뀌었는지
        if (card == CARD_ENCHANT) isChanged = m_phaseEditor.ApplyEnchant(row, text, m_current, m_target);  // 마력 주입 줄
        else if (card == CARD_POLISH) isChanged = m_phaseEditor.ApplyPolish(row, text, m_current, m_target, GetPolishPart());  // 연마 줄
        else if (card == CARD_SETUP) isChanged = m_phaseEditor.ApplySetup(row, text, m_current, m_target);  // 각인 · 코어 · 젬 효과
        if (isChanged)  // 바뀌었으면 저장
        {
            StoreTargets();  // 목표를 저장 설정에 기록
            SaveData();  // 파일에 저장
        }
        RefreshCards();  // 카드 갱신 (안 바뀌었어도 선택 표시를 되돌림)
        RefreshResult();  // 결과 갱신
    }
}
