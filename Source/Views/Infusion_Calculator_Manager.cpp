module LostArkMultiTool.Views.InfusionCalculatorManager;  // 마력 주입 계산기 매니저 모듈 구현 파일

// 마력 주입 계산기 매니저 중 생명주기 · 사용자 입력 · 계산 · 화면 전달 · 저장
//   Infusion_Calculator_Manager_Lookup.cpp : 캐릭터 조회 · 부위 목록 · 선택 저장 (같은 모듈의 구현 파일)
//   Infusion_Calculator_Manager_Combination.cpp : 줄별 기댓값 · 등급 조합 (같은 모듈의 구현 파일)
//   Infusion_Calculator_Display (모듈)     : 계산 결과 → 카드 · 표 행 · 안내 문구
//   Infusion_Calculator_Format (모듈)      : 숫자 · 옵션 글자, 화면 입력 ↔ 계산 입력

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.AppLogger;     // 종료 중 저장 실패 기록
import LostArkMultiTool.Core.CharacterArmoryStore;   // 다른 탭과 함께 쓰는 무기고 조회
import LostArkMultiTool.Core.Input;         // 입력 모듈
import LostArkMultiTool.Core.Notifier;      // 알림 (저장 오류 · 불러오기 경고)
import LostArkMultiTool.Core.Platform;      // 플랫폼 (화면 생성)
import LostArkMultiTool.Core.Renderer;      // 렌더러
import LostArkMultiTool.Core.TextEncoding;  // UTF-8 ↔ 화면 글자
import LostArkMultiTool.Core.ToolContext;   // 공용 서비스 묶음
import LostArkMultiTool.Models.CharacterArmory;   // 캐릭터 무기고 (장신구 · 팔찌 · 인장 · 성물 위상 · 마력 주입 줄)
import LostArkMultiTool.Models.CombatPhaseData;   // 옵션 이름 · 수치 (GetEnchantValue · FindEnchantGrade) · 위상 기본 효과
import LostArkMultiTool.Models.InfusionData;      // 1회 비용 · 패키지 · 부위 수
import LostArkMultiTool.Services.InfusionCalculator;       // 계산
import LostArkMultiTool.Services.InfusionCalculatorStore;  // 저장
import LostArkMultiTool.Views.InfusionCalculatorDisplay;   // 카드 · 표 행 · 안내 문구
import LostArkMultiTool.Views.InfusionCalculatorFormat;    // 숫자 · 옵션 글자, 입력 변환
import LostArkMultiTool.Views.InfusionCalculatorView;      // 화면
import LostArkMultiTool.Views.MaterialPriceProvider;       // 마력핵 시세

namespace LostArkMultiTool::Views  // 화면 네임스페이스 시작
{
    using namespace InfusionCalculatorFormat;   // 글자 형식 함수 · 함께 쓰는 상수 (InfusionCalculatorFormat 모듈)

    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        namespace PhaseData = Models::CombatPhaseData;   // 옵션 종류 · 등급 · 수치 (짧게 쓰기)
        namespace Calc = Services::InfusionCalculator;   // 계산 (짧게 쓰기)
        namespace Data = Models::InfusionData;           // 확률 · 비용 표 (짧게 쓰기)

        constexpr std::wstring_view TAB_TITLE{ L"마력 주입 계산기" };   // 탭 제목 (왼쪽 메뉴 · 도구 검색 키워드)

        // ===== 저장 =====
        constexpr double SAVE_DELAY_SECONDS{ 1.0 };   // 마지막 입력 뒤 이만큼 입력이 없으면 저장 (글자마다 파일을 쓰지 않게)

        // 알림
        constexpr std::wstring_view LOAD_WARNING_TITLE{ L"저장 파일 안내" };   // 불러오기 경고 제목
        constexpr std::wstring_view SAVE_ERROR_TITLE{ L"저장 오류" };          // 저장 오류 제목
        constexpr std::wstring_view SAVE_ERROR_TEXT{ L"마력 주입 계산기 입력을 저장하지 못했어요.\n" };   // 저장 오류 앞 문구
        constexpr std::wstring_view NO_PRICE_PROVIDER_TEXT{ L"시세를 받을 곳이 연결되지 않았어요." };     // 시세 제공자 없음
        constexpr std::wstring_view CALCULATION_FAILED_TEXT{ L"마력 주입 계산을 끝내지 못했어요. 입력을 다시 바꿔 주세요." };   // 계산 실패 안내
        constexpr std::string_view CALCULATION_FAILED_FORMAT{ "마력 주입 계산 실패: {}" };   // 계산 실패 기록
        constexpr std::string_view SHUTDOWN_SAVE_FAILED_FORMAT{ "마력 주입 계산기 종료 저장 실패: {}" };   // 종료 중 저장 실패 기록
    }

    InfusionCalculatorManager::InfusionCalculatorManager() = default;   // 시세 연결 없이 생성 (헤드리스 검사)

    InfusionCalculatorManager::InfusionCalculatorManager(MaterialPriceProvider& priceProvider)
        : m_priceProvider{ &priceProvider }   // 시세 제공자 (Application이 소유, 이 매니저보다 늦게 해제)
    {}

    InfusionCalculatorManager::~InfusionCalculatorManager() = default;   // 소멸 (화면 · 저장소는 unique_ptr가 정리)

    std::wstring_view InfusionCalculatorManager::GetTabTitle() const noexcept
    {
        return TAB_TITLE;   // "마력 주입 계산기"
    }

    void InfusionCalculatorManager::Initialize(Core::ToolContext& context)
    {
        m_context = &context;   // 공용 서비스

        // 모델: 저장된 입력 (InfusionCalculatorData.json)
        m_store = std::make_unique<Services::InfusionCalculatorStore>();   // 저장 파일 읽기
        if (const std::optional<std::string>& warning{ m_store->GetLoadWarning() }; warning.has_value())   // 손상 복구 등 안내
        {
            context.m_notifier.ShowMessage(std::wstring{ LOAD_WARNING_TITLE }, ToWideMessage(*warning), Core::NoticeKind::NOTICE_WARNING, nullptr);   // 안내 대화상자
        }
        m_request = m_store->GetRequest();   // 저장된 입력
        m_isManualInput = m_store->GetCharacter().m_characterName.empty();   // 한 번도 조회한 적이 없으면 수동 입력을 쓰는 중

        // 화면: 사용자 동작을 매니저 함수로 연결
        m_view = std::make_unique<InfusionCalculatorView>(context.m_platform, MakeKindNames(), MakeSupportNames());   // 화면 생성
        m_view->SetOnInputChanged([this] { OnInputChanged(); });   // 입력 변경
        m_view->SetOnGroupChanged([this] { OnGroupChanged(); });   // 부위 종류 변경
        m_view->SetOnRefreshPrice([this] { OnRefreshPrice(); });   // 시세 갱신
        m_view->SetOnLookup([this](const std::wstring& name) { RequestLookup(name); });   // 캐릭터 조회
        m_view->SetOnPartClicked([this](std::size_t row) { OnPartClicked(row); });       // 부위 포함 ↔ 제외
        m_view->SetOnLineInputChanged([this] { ShowCombinations(); });                       // 줄별 옵션 · 수치
        m_view->SetOnGradeRowSelected([this](std::size_t row) { OnGradeRowSelected(row); });   // 등급 조합 고르기
        m_view->SetInput(ToInputState(m_request, m_store->GetCharacter().m_useCharacter));   // 저장된 입력 채우기
        m_view->SetCharacterName(Core::TextEncoding::UTF8ToWide(m_store->GetCharacter().m_characterName));   // 마지막으로 조회한 이름 (조회는 버튼을 눌러야 함)
        m_view->SetCharacterMode(false, m_store->GetCharacter().m_useCharacter);   // 조회 전에는 수동 입력

        if (m_priceProvider)   // 시세 제공자가 있으면 지금 상태부터
        {
            m_priceRevision = m_priceProvider->GetPriceRevision();       // 시세 번호
            m_isPriceRefreshing = m_priceProvider->IsPriceRefreshing();  // 갱신 중 여부
            m_view->SetRefreshBusy(m_isPriceRefreshing);                 // 버튼 상태
        }
        Recalculate();   // 첫 계산 · 화면 채우기
    }

    void InfusionCalculatorManager::Shutdown()
    {
        if (m_isDirty && m_store)   // 저장하지 않은 입력이 있으면
        {
            try
            {
                m_store->Save();   // 마지막 입력 저장
            }
            catch (const std::exception& error)
            {
                Core::AppLogger::GetInstance().Error(std::format(SHUTDOWN_SAVE_FAILED_FORMAT, error.what()));   // 종료 중이라 대화상자 대신 기록
            }
            m_isDirty = false;   // 저장 시도 끝
        }

        m_calculationTask.Wait();   // 진행 중인 계산이 끝날 때까지
        m_armoryTask.Wait();  // 진행 중인 무기고 조회가 끝날 때까지 (Application이 공용 API를 지우기 전에)
        m_view.reset();       // 화면 해제
        m_store.reset();      // 저장소 해제
        m_context = nullptr;  // 공용 서비스 해제
    }

    void InfusionCalculatorManager::OnActivated()
    {
        if (m_view) m_view->RestoreFocus();   // 입력 포커스 복원
    }

    void InfusionCalculatorManager::OnDeactivated()
    {
        if (m_view) m_view->SuspendFocus();      // 포커스 내려놓기 (한글 조합 확정)
        if (m_isDirty && m_store) SaveData();    // 탭을 떠날 때 바로 저장
    }

    void InfusionCalculatorManager::Update(double deltaSeconds)
    {
        if (!m_view) return;   // 초기화 전 · 정리 뒤

        m_view->Update(deltaSeconds);     // 화면 갱신
        UpdateBackground(deltaSeconds);   // 시세 · 저장은 안 보는 탭과 같은 흐름
        CheckSharedArmory();              // 다른 탭이 나중에 조회한 캐릭터 (이 탭을 볼 때만 반영)
    }

    void InfusionCalculatorManager::UpdateBackground(double deltaSeconds)   // 안 보는 탭의 가벼운 갱신
    {
        if (!m_view) return;   // 초기화 전 · 정리 뒤 (헤드리스 검사에서도 안전)

        if (m_armoryTask.IsReady()) FinishLookup();   // 무기고 조회가 끝났으면 반영
        RefreshPriceState();   // 시세가 새로 들어왔으면 다시 계산
        if (m_calculationTask.IsReady()) FinishCalculation();   // 계산이 끝났으면 화면에 반영
        if (!m_isDirty) return;   // 저장할 것 없음
        m_saveDelaySeconds += deltaSeconds;   // 마지막 입력 뒤 시간
        if (m_saveDelaySeconds >= SAVE_DELAY_SECONDS) SaveData();   // 입력이 멈췄으면 저장
    }

    void InfusionCalculatorManager::Render(Core::Renderer& renderer, const Core::RectF& contentArea)
    {
        if (m_view) m_view->Render(renderer, contentArea);   // 화면 그리기
    }

    bool InfusionCalculatorManager::HandleInput(const Core::InputEvent& event)
    {
        return m_view && m_view->HandleInput(event);   // 화면에 입력 전달
    }

    Core::CursorShape InfusionCalculatorManager::GetCursor() const noexcept
    {
        return m_view ? m_view->GetCursor() : Core::CursorShape::CURSOR_ARROW;   // 화면 커서 (없으면 화살표)
    }

    // ===================== 사용자 동작 =====================

    void InfusionCalculatorManager::OnInputChanged()
    {
        if (!m_view || !m_store) return;   // 초기화 전

        const InfusionInputState input{ m_view->GetInput() };   // 화면 입력
        const Calc::InfusionRequest previous{ m_request };       // 바뀌기 전 입력
        m_request = ToRequest(input);                            // 계산 입력 (범위 안으로)
        const bool isPartEdited{ previous.m_group != m_request.m_group || previous.m_partCount != m_request.m_partCount   // 종류 · 부위 수
            || previous.m_currentPhase != m_request.m_currentPhase || previous.m_currentExp != m_request.m_currentExp };   // 수동 부위 값(종류 · 부위 수 · 위상 · 경험치)을 고쳤는지
        if (isPartEdited && !IsCharacterMode()) m_isManualInput = true;   // 다른 탭의 조회 결과가 수동 입력을 밀어내지 않게
        m_store->SetRequest(m_request);                          // 저장소에 반영 (파일 저장은 잠시 뒤)
        if (input.m_useCharacter != m_store->GetCharacter().m_useCharacter)   // 캐릭터 기준 체크가 바뀌었으면
        {
            Services::InfusionCharacterSettings settings{ m_store->GetCharacter() };   // 지금 설정
            settings.m_useCharacter = input.m_useCharacter;   // 새 값
            if (input.m_useCharacter) m_isManualInput = false;   // 캐릭터 기준을 직접 켰으면 다른 탭의 조회 결과를 써도 됨
            m_store->SetCharacter(std::move(settings));       // 저장소에 반영
            m_view->SetCharacterMode(m_hasArmory && !m_parts.empty(), input.m_useCharacter);   // 수동 칸 잠금 · 표 바꾸기 (부위가 있을 때만 캐릭터 기준)
        }
        m_isDirty = true;                            // 저장할 것 있음
        m_saveDelaySeconds = 0.0;                    // 입력이 이어지는 동안은 미룸
        Recalculate();                               // 다시 계산 · 화면 갱신
    }

    void InfusionCalculatorManager::OnGroupChanged()
    {
        if (!m_view) return;   // 초기화 전
        const InfusionInputState input{ m_view->GetInput() };   // 지금 입력
        const PhaseData::EnchantGroup group{ GROUP_BY_INDEX[std::min(input.m_groupIndex, GROUP_BY_INDEX.size() - 1)] };   // 새 부위 종류
        m_view->SetPartCountText(std::to_wstring(Data::GetSlotCount(group)));   // 부위 수 = 한 캐릭터 부위 수 (보구 2 · 장신구 6), 이어서 화면이 입력 변경을 알림
    }

    void InfusionCalculatorManager::OnRefreshPrice()
    {
        if (!m_priceProvider)   // 시세 제공자가 없으면 안내만
        {
            if (m_context) m_context->m_notifier.ShowToast(std::wstring{ NO_PRICE_PROVIDER_TEXT }, Core::NoticeKind::NOTICE_WARNING);   // 토스트
            return;
        }
        m_priceProvider->RefreshPrices();   // 귀속재료 계산기의 시세 갱신 (같은 호출 · 같은 캐시, 끝나면 그쪽이 알림)
        RefreshPriceState();                // 버튼을 "갱신 중..."으로
    }

    void InfusionCalculatorManager::OnPartClicked(std::size_t row)
    {
        if (row >= m_parts.size() || row >= m_partSelected.size()) return;   // 합계 행 · 범위 밖은 무시 (경계 검사)
        m_partSelected[row] = !m_partSelected[row];   // 포함 ↔ 제외
        StoreSelection();                             // 저장소에 기록
        m_isDirty = true;                             // 저장할 것 있음
        m_saveDelaySeconds = 0.0;                     // 지연 초기화
        Recalculate();                                // 다시 계산
    }

    // ===================== 계산 · 화면 =====================

    std::optional<double> InfusionCalculatorManager::FindCorePrice(PhaseData::EnchantGroup group) const
    {
        if (!m_priceProvider) return std::nullopt;   // 시세 연결 없음
        const std::optional<double> price{ m_priceProvider->FindMaterialPrice(Data::GetCoreMaterialKey(group)) };   // 그 묶음 마력핵
        if (!price.has_value() || !(*price > 0.0)) return std::nullopt;   // 0 · 음수는 시세 없음으로
        return price;   // 마력핵 1개 시세
    }

    void InfusionCalculatorManager::RefreshPriceState()
    {
        if (!m_priceProvider || !m_view) return;   // 시세 연결 없음

        const bool isRefreshing{ m_priceProvider->IsPriceRefreshing() };   // 갱신 중 여부
        if (isRefreshing != m_isPriceRefreshing)   // 바뀌었으면 버튼 상태
        {
            m_isPriceRefreshing = isRefreshing;      // 기억
            m_view->SetRefreshBusy(isRefreshing);    // "갱신 중..." ↔ "시세 갱신"
        }

        const std::uint64_t revision{ m_priceProvider->GetPriceRevision() };   // 시세 번호
        if (revision == m_priceRevision) return;   // 새 시세 없음
        m_priceRevision = revision;   // 기억
        Recalculate();                // 새 시세로 비용 다시 계산
    }

    // 다시 계산 예약 (계산은 백그라운드에서 하고, 끝나면 FinishCalculation이 화면을 갱신 → 입력하는 동안 화면이 멈추지 않음)
    void InfusionCalculatorManager::Recalculate()
    {
        if (!m_view) return;   // 초기화 전
        m_isCalculationDirty = true;                                 // 새 입력으로 다시 계산해야 함
        if (!m_calculationTask.IsRunning()) StartCalculation();      // 쉬고 있으면 바로 시작 (계산 중이면 끝난 뒤 이어서)
    }

    // 지금 입력으로 계산 시작 (입력은 값으로 복사해서 넘김 → 화면 스레드와 함께 쓰는 데이터 없음)
    void InfusionCalculatorManager::StartCalculation()
    {
        m_isCalculationDirty = false;   // 지금 입력을 넘김
        CalculationInput input;         // 계산 입력
        input.m_request = m_request;    // 수동 입력 (조회 전 · 캐릭터 기준을 껐을 때, 캐릭터 기준에서도 옵션 확률 카드에 씀)
        input.m_prices = { FindCorePrice(PhaseData::EnchantGroup::GROUP_RELIC), FindCorePrice(PhaseData::EnchantGroup::GROUP_ACCESSORY) };   // 묶음별 마력핵 시세
        input.m_corePrice = FindCorePrice(m_request.m_group);   // 수동 부위 종류의 마력핵 시세

        // 캐릭터 부위: 부위마다 현재 위상 → 목표 위상, 지금 3줄이 목표를 만족하면 옵션 시도에서 뺌
        const Calc::InfusionRequest normalized{ Calc::Normalize(m_request) };   // 공통 입력
        const Calc::OptionGoal goal{ normalized.m_kinds, normalized.m_minGrade, normalized.m_lineCount };   // 옵션 목표
        input.m_parts.reserve(m_parts.size());   // 자리 미리 잡기
        for (const InfusionArmoryPart& part : m_parts)   // 부위마다
        {
            input.m_parts.push_back(Calc::PartTarget{ part.m_group, std::max(part.m_phase, PhaseData::MIN_PHASE), Calc::IsOptionReached(goal, part.m_lines) });   // 위상 정보가 없으면 1위상으로
        }

        m_calculationTask.Start([input = std::move(input)]   // 백그라운드에서
        {
            CalculationOutput output;   // 결과
            output.m_prices = input.m_prices;         // 계산에 쓴 시세
            output.m_corePrice = input.m_corePrice;   // 수동 부위 시세
            output.m_plan = Calc::Calculate(input.m_request);   // 위상 · 옵션 (부위당)
            output.m_cost = Calc::CalculateCost(input.m_request, output.m_plan, input.m_corePrice);   // 비용 (부위 수 · 시세)
            output.m_partPlans = Calc::CalculateParts(Calc::Normalize(input.m_request), input.m_parts, input.m_prices);   // 부위마다
            return output;   // 화면 스레드로
        });
    }

    // 계산이 끝남 (화면 스레드): 그사이 입력이 또 바뀌었으면 버리고 새 입력으로 다시 계산
    void InfusionCalculatorManager::FinishCalculation()
    {
        try
        {
            CalculationOutput output{ m_calculationTask.TakeResult() };   // 백그라운드에서 난 예외는 여기서 다시 던져짐
            if (m_isCalculationDirty)   // 옛 입력의 결과
            {
                StartCalculation();   // 새 입력으로
                return;
            }
            m_plan = std::move(output.m_plan);             // 수동 결과
            m_cost = std::move(output.m_cost);             // 수동 비용
            m_corePrice = output.m_corePrice;              // 수동 부위 시세
            m_partPlans = std::move(output.m_partPlans);   // 부위 결과

            std::vector<Calc::PartPlan> selectedPlans;   // 선택한 부위 결과 (합계용)
            for (std::size_t index{}; index < m_partPlans.size() && index < m_partSelected.size(); ++index)   // 부위마다 (경계 검사)
                if (m_partSelected[index]) selectedPlans.push_back(m_partPlans[index]);   // 선택한 부위만
            m_partTotal = Calc::SumParts(selectedPlans, Calc::Normalize(m_request));   // 선택 부위 합계
            ShowResults(output.m_prices);   // 계산 결과 → 글자 → 화면
        }
        catch (const std::exception& error)   // 메모리 부족 등
        {
            Core::AppLogger::GetInstance().Error(std::format(CALCULATION_FAILED_FORMAT, error.what()));   // 원인 기록
            if (m_context) m_context->m_notifier.ShowToast(std::wstring{ CALCULATION_FAILED_TEXT }, Core::NoticeKind::NOTICE_ERROR);   // 안내
        }
    }

    // 계산 결과를 글자로 바꿔 화면에 전달 (글자 만들기는 InfusionCalculatorDisplay)
    void InfusionCalculatorManager::ShowResults(const std::array<std::optional<double>, Services::InfusionCalculator::GROUP_COUNT>& prices)
    {
        const InfusionDisplaySource source{ .m_request = m_request, .m_plan = m_plan, .m_cost = m_cost, .m_parts = m_parts, .m_partPlans = m_partPlans,   // 입력 · 계산 결과 · 부위
            .m_partSelected = m_partSelected, .m_partTotal = m_partTotal, .m_characterName = m_characterName, .m_className = m_className,   // 부위 선택 · 합계 · 이름 · 직업
            .m_lookupError = m_lookupError, .m_corePrices = prices, .m_hasPriceProvider = m_priceProvider != nullptr, .m_hasArmory = m_hasArmory,   // 조회 오류 · 시세 · 조회 성공 여부
            .m_isAutoSupporter = m_isAutoSupporter, .m_isCharacterMode = IsCharacterMode() };   // 지금 상태 (이 함수 안에서만 씀)

        InfusionSetupText setup{ BuildSetup(source) };   // 시세 줄 · 요약 · 조회 상태
        m_view->SetPriceText(std::move(setup.m_price.m_text), setup.m_price.m_isWarning);   // 시세 줄
        if (m_armoryTask.IsRunning()) m_view->SetLookupBusy(true);   // 조회 중이면 RequestLookup이 띄운 글자 · 버튼 상태 유지
        else if (setup.m_lookup.has_value()) m_view->SetLookupStatus(std::move(setup.m_lookup->m_text), setup.m_lookup->m_isWarning);   // 조회 상태
        m_view->SetSetupSummary(std::move(setup.m_summary));   // 머리말 요약

        InfusionStatsText stats{ BuildStats(source) };   // 통계 카드 · 안내
        m_view->ShowStats(stats.m_stats);                // 카드
        m_view->SetNotice(std::move(stats.m_notice.m_text), stats.m_notice.m_isWarning);   // 안내 한 줄

        if (source.m_isCharacterMode)   // 캐릭터 기준: 부위 표
        {
            InfusionPartTable parts{ BuildPartTable(source) };   // 부위 표
            m_view->ShowPartRows(parts.m_rows, std::move(parts.m_title), std::move(parts.m_footer));   // 반영
        }
        else   // 수동: 위상 표
        {
            InfusionPhaseTable phases{ BuildPhaseTable(source) };   // 위상 표
            m_view->ShowPhaseRows(phases.m_rows, std::move(phases.m_footer));   // 반영
        }
        InfusionCostTable costs{ BuildCostTable(source) };   // 비용 표
        m_view->ShowCostRows(costs.m_rows, costs.m_headers, std::move(costs.m_footer));   // 반영
        InfusionValueTable values{ BuildValueTable(source) };   // 수치 표
        m_view->ShowValueRows(values.m_rows, std::move(values.m_title), std::move(values.m_linesHeader), std::move(values.m_footer));   // 반영
        ShowCombinations();   // 줄별 기댓값 · 등급 조합
    }

    void InfusionCalculatorManager::SaveData()
    {
        if (!m_store) return;   // 정리 뒤
        try
        {
            m_store->Save();   // 파일에 저장
        }
        catch (const std::exception& error)   // 저장 실패
        {
            if (m_context) m_context->m_notifier.ShowMessage(std::wstring{ SAVE_ERROR_TITLE }, std::wstring{ SAVE_ERROR_TEXT } + ToWideMessage(error.what()),
                Core::NoticeKind::NOTICE_ERROR, nullptr);   // 저장 오류 안내
        }
        m_isDirty = false;          // 실패해도 같은 오류를 반복해서 띄우지 않음 (다음 입력 때 다시 시도)
        m_saveDelaySeconds = 0.0;   // 지연 초기화
    }
}
