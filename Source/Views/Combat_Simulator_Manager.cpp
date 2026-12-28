module LostArkMultiTool.Views.CombatSimulatorManager;  // 전투력 시뮬레이터 매니저 모듈 구현 파일

// 전투력 시뮬레이터 매니저 중 생명주기 · 화면 갱신 · 저장
// 다른 역할은 같은 모듈의 구현 파일과 상태 없는 모듈로 나눔
//   Combat_Simulator_Manager_Lookup.cpp : 캐릭터 무기고 조회 · 다른 탭의 조회 결과 반영
//   Combat_Simulator_Manager_Price.cpp  : 보석 시세 조회 · 골드당 전투력 순위
//   Combat_Simulator_Manager_Input.cpp  : 장비 표 · 보석 표 · 목록형 카드 입력
//   Combat_Simulator_Display (모듈)     : 상태 줄 · 표 행 · 결과 글자 만들기
//   Combat_Simulator_Targets (모듈)     : 목표 ↔ 저장 목표 변환

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.BackgroundTask;  // 백그라운드 작업 모듈 가져오기
import LostArkMultiTool.Core.CharacterArmoryStore;  // 캐릭터 무기고 공용 저장소 가져오기
import LostArkMultiTool.Core.CombatPhaseModel;  // 2부 전투력 상대 모델 가져오기
import LostArkMultiTool.Core.GemPriceCache;  // 보석 최저가 공용 보관함 가져오기
import LostArkMultiTool.Core.Input;  // 입력 모듈 가져오기
import LostArkMultiTool.Core.Notifier;  // 알림 모듈 가져오기
import LostArkMultiTool.Core.Platform;  // 플랫폼 모듈 가져오기
import LostArkMultiTool.Core.Renderer;  // 렌더러 모듈 가져오기
import LostArkMultiTool.Core.ToolContext;  // 도구 문맥 모듈 가져오기
import LostArkMultiTool.Models.CharacterArmory;  // 캐릭터 무기고 모델 가져오기
import LostArkMultiTool.Services.CombatSimulatorStore;  // 전투력 시뮬레이터 저장소 가져오기
import LostArkMultiTool.Views.CombatPhaseEditor;  // 2부 목록형 카드 편집기 가져오기
import LostArkMultiTool.Views.CombatSimulatorDisplay;  // 화면 글자 · 표 행 만들기 가져오기
import LostArkMultiTool.Views.CombatSimulatorTargets;  // 목표 저장 · 복원 가져오기
import LostArkMultiTool.Views.CombatSimulatorView;  // 전투력 시뮬레이터 화면 가져오기
import LostArkMultiTool.Views.MaterialPriceProvider;  // 재료 시세 제공 인터페이스 가져오기

namespace LostArkMultiTool::Views  // 화면 네임스페이스 시작
{
    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        constexpr std::wstring_view TAB_TITLE{ L"전투력 시뮬레이터" };  // 탭 제목

        // ===== 2부 카드 (CombatCard 이름은 1부 그대로, 쓰임새만 바뀜) =====
        constexpr CombatCard CARD_ENCHANT{ CombatCard::CARD_ACCESSORY };   // 마력 주입 효과 카드
        constexpr CombatCard CARD_POLISH{ CombatCard::CARD_ARK_GRID };     // 연마 효과 카드
        constexpr CombatCard CARD_SETUP{ CombatCard::CARD_ENGRAVING };     // 각인 · 아크 그리드 카드
        constexpr CombatCard CARD_EXCLUDED{ CombatCard::CARD_BRACELET };   // 계산 제외 카드
        constexpr CombatCard CARD_BREAKDOWN{ CombatCard::CARD_PASSIVE };   // 계산 내역 카드

        // ===== 문구 =====
        constexpr std::wstring_view LOAD_WARNING_TITLE{ L"저장 파일 안내" };  // 저장 파일 안내 제목
        constexpr std::wstring_view SAVE_ERROR_TITLE{ L"저장 오류" };  // 저장 오류 제목
        constexpr std::wstring_view SAVE_ERROR_TEXT{ L"전투력 시뮬레이터 설정을 저장하지 못했어요.\n" };  // 저장 오류 안내
    }

    CombatSimulatorManager::CombatSimulatorManager() = default;  // 시세 연결 없이 생성 (헤드리스 검사)

    CombatSimulatorManager::CombatSimulatorManager(MaterialPriceProvider& priceProvider)  // 생성자: 마력핵 시세 제공자 연결
        : m_priceProvider{ &priceProvider }  // 시세 제공자 (Application이 소유, 이 매니저보다 늦게 해제)
    {}

    CombatSimulatorManager::~CombatSimulatorManager() = default;  // 소멸자 기본 구현

    std::wstring_view CombatSimulatorManager::GetTabTitle() const noexcept  // 탭 제목 조회
    {
        return TAB_TITLE;  // 탭 제목 반환
    }

    void CombatSimulatorManager::Initialize(Core::ToolContext& context)  // 초기화
    {
        m_context = &context;  // 도구 문맥 보관

        // 모델: 마지막 캐릭터 이름 · 목표 (CombatSimulatorData.json)
        m_store = std::make_unique<Services::CombatSimulatorStore>();  // 저장소 생성 (저장 파일 불러오기)
        if (const std::optional<std::string>& warning{ m_store->GetLoadWarning() }; warning.has_value())  // 불러올 때 경고가 있으면
        {
            context.m_notifier.ShowMessage(std::wstring{ LOAD_WARNING_TITLE }, ToCombatText(*warning), Core::NoticeKind::NOTICE_WARNING, nullptr);  // 경고 알림 표시
        }

        // 화면: 사용자 동작을 매니저 함수로 연결
        m_view = std::make_unique<CombatSimulatorView>(context.m_platform);  // 화면 생성
        m_view->SetOnSearch([this](const std::wstring& name) { RequestSearch(name); });  // 조회 알림 연결
        m_view->SetOnGearCellEdited([this](std::size_t row, CombatGearColumn column, const std::wstring& text) { OnGearCellEdited(row, column, text); });  // 장비 칸 편집 알림 연결
        m_view->SetOnGearGradeSelected([this](std::size_t row, std::size_t gradeIndex) { OnGearGradeSelected(row, gradeIndex); });  // 장비 목표 등급 알림 연결
        m_view->SetOnGearRowSelected([this](std::size_t row) { OnGearRowSelected(row); });  // 장비 행 선택 알림 연결
        m_view->SetOnQualityChanged([this](const std::wstring& text) { OnQualityChanged(text); });  // 기량 입력 알림 연결 (1부 무기 품질 칸 자리)
        m_view->SetOnGemTargetSelected([this](std::size_t index) { OnGemTargetSelected(index); });  // 보석 목표 선택 알림 연결
        m_view->SetOnGemCellEdited([this](std::size_t row, const std::wstring& text) { OnGemCellEdited(row, text); });  // 보석 칸 편집 알림 연결
        m_view->SetOnCardEdited([this](CombatCard card, std::size_t row, const std::wstring& text) { OnCardEdited(card, row, text); });  // 카드 편집 알림 연결
        m_view->SetOnPriceRefresh([this]  // 시세 갱신 버튼 연결
        {
            RequestGemPrices(true);  // 보석: 10분이 안 지났어도 다시 조회
            if (m_priceProvider != nullptr && !m_priceProvider->IsPriceRefreshing()) m_priceProvider->RefreshPrices();  // 마력핵 · 재련 재료: 귀속재료 계산기의 시세 갱신을 빌려 씀 (끝나면 번호가 바뀌어 순위를 다시 계산)
        });
        m_gemPriceStop = std::stop_source{};  // 새 중단 신호 (정리 뒤 다시 초기화해도 조회할 수 있게)

        m_view->SetGemTargetItems(MakeGemTargetItems());  // 보석 목표 선택지 전달

        // 마지막으로 조회한 이름을 넣어 둠 (2부 목표 이름이 있으면 그것, 없으면 예전 이름 · 조회는 사용자가 누를 때만 → 호출 한도 절약)
        const Services::CombatSimulatorSettings& settings{ m_store->GetSettings() };  // 저장 설정
        const std::string& lastName{ settings.m_phase.m_characterName.empty() ? settings.m_characterName : settings.m_phase.m_characterName };  // 보여 줄 이름
        m_view->SetCharacterName(ToCombatText(lastName));  // 저장된 캐릭터 이름 표시
        RefreshAll();  // 전체 화면 갱신
    }

    void CombatSimulatorManager::Shutdown()  // 종료
    {
        // 진행 중인 요청이 끝날 때까지 기다린 뒤 정리 (Application이 공용 API를 지우기 전에)
        m_gemPriceStop.request_stop();  // 남은 보석 시세 요청 중단
        m_armoryTask.Wait();  // 진행 중인 백그라운드 조회가 끝날 때까지 대기
        m_gemPriceTask.Wait();  // 진행 중인 보석 시세 조회가 끝날 때까지 대기

        m_view.reset();  // 화면 해제
        m_store.reset();  // 저장소 해제
        m_context = nullptr;  // 도구 문맥 해제
    }

    void CombatSimulatorManager::OnActivated()  // 탭이 선택되었을 때
    {
        if (m_view) m_view->RestoreFocus();  // 입력 포커스 복원
    }

    void CombatSimulatorManager::OnDeactivated()  // 탭이 선택 해제되었을 때
    {
        if (m_view) m_view->SuspendFocus();  // 입력 포커스 일시 해제
    }

    void CombatSimulatorManager::Update(double deltaSeconds)  // 프레임 갱신
    {
        if (!m_view) return;  // 화면이 없으면 중단

        m_view->Update(deltaSeconds);  // 화면 갱신
        UpdateBackground(deltaSeconds);  // 백그라운드 작업은 안 보는 탭과 같은 흐름
        if (const Core::SharedArmory shared{ m_armoryTask.TakeShared(*m_context->m_armoryStore) }) ApplySharedArmory(shared);  // 다른 탭이 나중에 조회한 캐릭터 (이 탭을 볼 때만 반영)
        CheckSharedPrices();  // 보석 최저가 탭이 받은 시세
        if (m_isEfficiencyDirty) RefreshEfficiency();  // 조회 · 시세가 바뀌었으면 순위 다시 계산 (이 탭을 볼 때만 → 다른 탭이 멈칫하지 않게)
    }

    void CombatSimulatorManager::UpdateBackground([[maybe_unused]] double deltaSeconds)  // 안 보는 탭의 가벼운 갱신 (화면 갱신 없음)
    {
        if (!m_view) return;  // 화면이 없으면 중단 (초기화 전 · 정리 뒤)

        if (m_armoryTask.IsReady()) FinishSearch();  // 백그라운드 조회가 끝났으면 결과 처리 (결과는 화면 부품에 바로 채워 둠)
        if (m_gemPriceTask.IsReady()) FinishGemPrices();  // 보석 시세 조회가 끝났으면 반영
        if (m_priceProvider != nullptr && m_priceProvider->GetPriceRevision() != m_corePriceRevision)  // 마력핵 · 재련 재료 시세가 새로 들어왔으면
        {
            m_corePriceRevision = m_priceProvider->GetPriceRevision();  // 시세 번호 기억
            m_isEfficiencyDirty = true;  // 순위 다시 계산
        }
    }

    void CombatSimulatorManager::Render(Core::Renderer& renderer, const Core::RectF& contentArea)  // 화면 그리기
    {
        if (m_view) m_view->Render(renderer, contentArea);  // 화면이 있으면 그리기
    }

    bool CombatSimulatorManager::HandleInput(const Core::InputEvent& event)  // 입력 처리
    {
        return m_view && m_view->HandleInput(event);  // 화면이 있으면 입력 전달
    }

    Core::CursorShape CombatSimulatorManager::GetCursor() const noexcept
    {
        return m_view ? m_view->GetCursor() : Core::CursorShape::CURSOR_ARROW;  // 화면이 있으면 커서 모양 반환, 없으면 화살표
    }

    // ===================== 화면 갱신 · 저장 =====================

    void CombatSimulatorManager::RefreshAll()
    {
        RefreshStatus();  // 상태 줄 갱신
        RefreshGears();  // 장비 표 갱신
        RefreshOptions();  // 보석 · 기량 갱신
        RefreshCards();  // 목록형 카드 갱신
        RefreshResult();  // 결과 · 계산 내역 갱신
        m_isEfficiencyDirty = true;  // 순위는 다음 Update에서 한 번만 계산 (현재 상태는 조회할 때만 바뀜)
    }

    // 상태 줄: 조회 중이면 그대로, 오류 · 조회 전 · 캐릭터 요약
    void CombatSimulatorManager::RefreshStatus()
    {
        if (!m_view || m_armoryTask.IsRunning()) return;  // 화면이 없거나 조회 중이면 건너뜀
        m_view->SetStatusText(BuildStatusText(GetArmory(), m_searchError), m_searchError.has_value());  // 상태 글자 (오류면 오류 색)
    }

    // 장비 표 (행은 CombatSimulatorDisplay가 만듦)
    void CombatSimulatorManager::RefreshGears()
    {
        if (m_view) m_view->ShowGears(BuildGearRows(GetArmory(), m_current, m_target));  // 화면이 있으면 장비 표 갱신
    }

    // 마력 주입 · 연마 · 각인과 아크 그리드 · 계산 제외 카드 (계산 내역 카드는 RefreshResult가 결과와 함께 갱신)
    void CombatSimulatorManager::RefreshCards()
    {
        if (!m_view) return;  // 화면이 없으면 중단

        if (m_armory == nullptr)  // 조회 전이면 빈 카드
        {
            m_view->ShowCard(CARD_ENCHANT, {});   // 마력 주입 카드 비움
            m_view->ShowCard(CARD_POLISH, {});    // 연마 카드 비움
            m_view->ShowCard(CARD_SETUP, {});     // 각인 · 아크 그리드 카드 비움
            m_view->ShowCard(CARD_EXCLUDED, {});  // 계산 제외 카드 비움
            return;  // 처리 끝
        }
        m_view->ShowCard(CARD_ENCHANT, m_phaseEditor.BuildEnchantRows(m_current, m_target));  // 마력 주입 효과 카드
        m_view->ShowCard(CARD_POLISH, m_phaseEditor.BuildPolishRows(m_current, m_target, GetPolishPart()));    // 연마 효과 카드
        m_view->ShowCard(CARD_SETUP, m_phaseEditor.BuildSetupRows(m_current, m_target));      // 각인 · 아크 그리드 카드
        m_view->ShowCard(CARD_EXCLUDED, m_phaseEditor.BuildExcludedRows(*m_armory, m_current, m_target));   // 계산 제외 카드
    }

    // 기량 · 보석 상자
    void CombatSimulatorManager::RefreshOptions()
    {
        if (!m_view) return;  // 화면이 없으면 중단
        // 기량: 계산 제외 → 현재 값만 보여 주고 입력은 늘 잠금 (1부 무기 품질 칸 자리)
        const bool isSearched{ m_armory != nullptr };  // 조회했는지
        m_view->SetQualityText(std::wstring{ GetProwessLabel(isSearched) });  // 이름표 (조회 전이면 안내)
        m_view->SetQualityTarget(isSearched ? std::to_wstring(std::lround(m_current.m_prowess)) : std::wstring{});  // 옆 칸에 현재 기량 (조회 전이면 비움)
        m_view->SetQualityEnabled(false);  // 입력 잠금

        m_view->SetGemText(BuildGemSummary(isSearched, m_current.m_gemLevels));  // 보석 요약
        m_view->SetGemTargetEnabled(isSearched && !m_current.m_gemLevels.empty());  // 보석이 있을 때만 전체 목표 선택 상자 활성
        RefreshGems();  // 보석 표 갱신
    }

    // 보석 표 (조회 전 · 보석 없음이면 빈 표) · 전체 목표 선택 표시
    void CombatSimulatorManager::RefreshGems()
    {
        if (!m_view) return;  // 화면이 없으면 중단
        m_view->ShowGems(m_armory != nullptr ? BuildGemRows(m_current, m_target) : std::vector<CombatGemRow>{});  // 보석 표 갱신
        m_view->SetGemTargetIndex(GetGemTargetIndex(m_current, m_target));  // 전체 목표 선택 표시 갱신
    }

    // 조회한 무기고 (조회 전이면 nullptr)
    const Models::CharacterArmory* CombatSimulatorManager::GetArmory() const noexcept
    {
        return m_armory.get();  // 다른 탭과 함께 보는 무기고
    }

    // 현재 → 목표 상대 계산 (실제 전투력 = 조회한 무기고의 CombatPower)
    Core::PhaseCombatResult CombatSimulatorManager::Calculate() const
    {
        std::optional<double> actualPower;  // 실제 전투력 (조회 전 · 정보 없음이면 nullopt)
        if (m_armory != nullptr) actualPower = m_armory->m_combatPower;  // 조회한 무기고의 전투력
        return Core::CalculatePhaseCombat(actualPower, m_current, m_target);  // 상대 계산
    }

    // 결과 상자 · 계산 내역 카드 (글자는 CombatSimulatorDisplay가 만듦)
    void CombatSimulatorManager::RefreshResult()
    {
        if (!m_view) return;  // 화면이 없으면 중단

        const Core::PhaseCombatResult result{ m_armory != nullptr ? Calculate() : Core::PhaseCombatResult{} };  // 상대 계산 (조회 전이면 계산 안 함)
        m_view->ShowResult(BuildResultText(GetArmory(), result));  // 결과 반영
        m_view->ShowCard(CARD_BREAKDOWN, m_armory != nullptr ? m_phaseEditor.BuildBreakdownRows(result) : std::vector<CombatListRow>{});  // 계산 내역 카드 (조회 전이면 비움)
    }

    // 목표 → 2부 저장 설정 (현재와 다른 값만, 변환은 CombatSimulatorTargets)
    void CombatSimulatorManager::StoreTargets()
    {
        Views::StoreTargets(m_current, m_target, m_store->GetSettings().m_phase);  // 이름은 ApplyArmory가 기록
    }

    // 전투력 시뮬레이터 설정(마지막 캐릭터 · 목표값)을 사용자 데이터 폴더에 저장
    void CombatSimulatorManager::SaveData()
    {
        try  // 저장 시도
        {
            m_store->Save();  // 파일에 저장
        }
        catch (const std::exception& error)  // 저장 실패 시
        {
            m_context->m_notifier.ShowMessage(std::wstring{ SAVE_ERROR_TITLE }, std::wstring{ SAVE_ERROR_TEXT } + ToCombatText(error.what()),  // 저장 오류 알림 표시
                Core::NoticeKind::NOTICE_ERROR, nullptr);
        }
    }
}