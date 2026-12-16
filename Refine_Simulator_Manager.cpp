module LostArkMultiTool.Views.RefineSimulatorManager;

// 재련 시뮬레이터 매니저 중 생명주기 · 시세 조회(자동 갱신) · 계산 · 저장
// 다른 역할은 같은 모듈의 구현 파일로 나눔 (모두 module LostArkMultiTool.Views.RefineSimulatorManager;)
//   Refine_Simulator_Manager_Lookup.cpp : 캐릭터 무기고 조회 · 귀속재료 계산기 보유량 불러오기
//   Refine_Simulator_Manager_Input.cpp  : 프리셋 · 목표 · 표 칸 편집 등 사용자 입력
//   Refine_Simulator_Manager_Display.cpp: 설정 · 부위 표 · 재료 표 · 경로 표 · 상태 줄 화면 갱신
//   Refine_Simulator_Common (모듈)      : 위 파일들이 함께 쓰는 상수 · 문구 · 글자 변환

import std;
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Core.APPExceptions;
import LostArkMultiTool.Core.BackgroundTask;
import LostArkMultiTool.Core.Input;
import LostArkMultiTool.Core.IntervalTimer;
import LostArkMultiTool.Core.LocalTime;
import LostArkMultiTool.Core.MarketAPI;
import LostArkMultiTool.Core.Notifier;
import LostArkMultiTool.Core.Platform;
import LostArkMultiTool.Core.RefineSimulationService;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Core.ToolContext;
import LostArkMultiTool.Models.RateLimitState;
import LostArkMultiTool.Models.RefineData;
import LostArkMultiTool.Models.RefinePlan;
import LostArkMultiTool.Services.MarketRefineSimulationService;
import LostArkMultiTool.Services.RefineCalculator;
import LostArkMultiTool.Views.RefineSimulatorCommon;   // 함께 쓰는 상수 · 문구 · 글자 변환
import LostArkMultiTool.Views.RefineSimulatorView;

namespace LostArkMultiTool::Views
{
    using namespace RefineSimulatorCommon;   // 함께 쓰는 상수 · 함수 (FormatShortGold · ToWideMessage · 알림 제목 등)

    namespace
    {
        constexpr std::wstring_view TAB_TITLE{ L"재련 시뮬레이터" };

        // ===== 선택지 =====
        constexpr std::array<std::wstring_view, 3> START_PRESET_ITEMS{ L"1700 (에기르 +18 / 상급 20)", L"1730 (세르카 +11)", L"1750 (세르카 +15)" };
        constexpr std::array<std::wstring_view, 2> TARGET_MODE_ITEMS{ L"아이템 레벨", L"부위별 단계" };

        // ===== 문구 =====
        constexpr std::wstring_view BACKGROUND_STATUS_FORMAT{ L"재련 시뮬레이터: {}분마다 재료 시세를 자동으로 갱신해요." };
        constexpr std::wstring_view AUTO_ERROR_FORMAT{ L"{}: {}" };
        constexpr std::wstring_view CALCULATION_ERROR_FORMAT{ L"계산하지 못했어요: {}" };
        constexpr std::wstring_view AUTO_REFRESH_FAILED_TITLE{ L"재련 재료 시세 자동 갱신 실패" };
        constexpr std::wstring_view RATE_SHORTAGE_FORMAT{ L"남은 호출이 부족해서 이번 시세 갱신은 건너뛰었어요.\n{} 이후 다시 시도해 주세요." };
        constexpr std::wstring_view API_KEY_ERROR_TITLE{ L"API 키 오류" };
        constexpr std::wstring_view API_KEY_RETRY_TEXT{ L"\n\nAPI 키를 다시 입력할까요?" };
        constexpr std::wstring_view LOAD_WARNING_TITLE{ L"저장 파일 안내" };
        constexpr std::wstring_view SAVE_ERROR_TITLE{ L"저장 오류" };
        constexpr std::wstring_view SAVE_ERROR_TEXT{ L"재련 시뮬레이터 설정을 저장하지 못했어요.\n" };
        constexpr std::wstring_view CALCULATE_NEED_PRICE_TEXT{ L"시세가 아직 없어서 계산할 수 없어요. [시세 갱신]을 먼저 눌러 주세요." };   // 가격 없이 계산 요청
        constexpr std::wstring_view CALCULATE_DONE_FORMAT{ L"재련 계산 완료 · {}" };   // 계산 완료 토스트 ({} = 요약)
        constexpr std::wstring_view CALCULATE_FAILED_TEXT{ L"재련 계산을 마쳤지만 목표에 도달할 수 없어요. 요약을 확인해 주세요." };   // 목표 도달 불가 토스트
    }

    RefineSimulatorManager::RefineSimulatorManager() = default;

    RefineSimulatorManager::~RefineSimulatorManager() = default;

    std::wstring_view RefineSimulatorManager::GetTabTitle() const noexcept
    {
        return TAB_TITLE;
    }

    void RefineSimulatorManager::Initialize(Core::ToolContext& context)
    {
        m_context = &context;

        // 모델: 시작 · 목표 · 재료 가격 · 귀속 (RefineSimulatorData.json)
        m_service = std::make_unique<Services::MarketRefineSimulationService>();
        if (const std::optional<std::string>& warning{ m_service->GetLoadWarning() }; warning.has_value())
        {
            context.m_notifier.ShowMessage(std::wstring{ LOAD_WARNING_TITLE }, ToWideMessage(warning->c_str()), Core::NoticeKind::NOTICE_WARNING, nullptr);
        }

        // 화면: 사용자 동작을 매니저 함수로 연결
        m_view = std::make_unique<RefineSimulatorView>(context.m_platform);
        m_view->SetOnRefresh([this] { RequestRefresh(false); });
        m_view->SetOnAutoRefreshChanged([this](bool isEnabled)
        {
            m_isAutoRefreshWanted = isEnabled;
            SetAutoRefresh(isEnabled);
        });
        m_view->SetOnStartPresetSelected([this](std::size_t index) { OnStartPresetSelected(index); });
        m_view->SetOnLookup([this](const std::wstring& name) { RequestLookup(name); });   // [조회] · 이름 칸 Enter 연결
        m_view->SetOnCalculate([this] { OnCalculateClicked(); });   // [계산] 버튼 연결
        m_view->SetOnTargetModeSelected([this](std::size_t index) { OnTargetModeSelected(index); });
        m_view->SetOnTargetItemLevelChanged([this](const std::wstring& text) { OnTargetItemLevelChanged(text); });
        m_view->SetOnSlotCellClicked([this](std::size_t row, RefineSlotColumn column) { OnSlotCellClicked(row, column); });
        m_view->SetOnSlotCellEdited([this](std::size_t row, RefineSlotColumn column, const std::wstring& text) { OnSlotCellEdited(row, column, text); });
        m_view->SetOnMaterialCellClicked([this](std::size_t row, RefineMaterialColumn column) { OnMaterialCellClicked(row, column); });
        m_view->SetOnMaterialCellEdited([this](std::size_t row, RefineMaterialColumn column, const std::wstring& text) { OnMaterialCellEdited(row, column, text); });

        std::vector<std::wstring> presetItems;
        for (const std::wstring_view item : START_PRESET_ITEMS) presetItems.emplace_back(item);
        m_view->SetStartPresetItems(std::move(presetItems));

        std::vector<std::wstring> modeItems;
        for (const std::wstring_view item : TARGET_MODE_ITEMS) modeItems.emplace_back(item);
        m_view->SetTargetModeItems(std::move(modeItems));

        m_view->SetCharacterName(m_service->GetCharacterName());   // 저장된 마지막 조회 이름 복원
        m_resultRequest = m_service->GetRequest();
        RefreshAll();
    }

    void RefineSimulatorManager::Shutdown()
    {
        // 진행 중인 요청 · 계산이 끝날 때까지 기다린 뒤 정리 (Application이 공용 API를 지우기 전에)
        m_autoTimer.Stop();
        m_refreshTask.Wait();
        m_calculationTask.Wait();
        m_armoryTask.Wait();   // 진행 중인 무기고 조회도 끝날 때까지 대기

        m_view.reset();
        m_service.reset();
        m_catalog.reset();
        m_context = nullptr;
    }

    void RefineSimulatorManager::OnActivated()
    {
        if (m_view) m_view->RestoreFocus();
    }

    void RefineSimulatorManager::OnDeactivated()
    {
        if (m_view) m_view->SuspendFocus();
    }

    void RefineSimulatorManager::Update(double deltaSeconds)
    {
        if (!m_view) return;

        m_view->Update(deltaSeconds);
        UpdateBackground(deltaSeconds);   // 백그라운드 작업은 안 보는 탭과 같은 흐름
    }

    void RefineSimulatorManager::UpdateBackground([[maybe_unused]] double deltaSeconds)   // 안 보는 탭의 가벼운 갱신 (화면 갱신 없음)
    {
        if (!m_view) return;   // 초기화 전 · 정리 뒤

        // 시세 조회 · 계산이 끝났으면 반영, 입력이 바뀌었으면 다시 계산, 자동 갱신 주기가 되면 조회
        if (m_refreshTask.IsReady()) FinishRefresh();
        if (m_calculationTask.IsReady()) FinishCalculation();
        if (m_armoryTask.IsReady()) FinishLookup();   // 무기고 조회가 끝났으면 반영
        if (m_isCalculationDirty && !m_calculationTask.IsRunning()) StartCalculation();
        if (m_autoTimer.Poll()) RequestRefresh(true);
    }

    void RefineSimulatorManager::Render(Core::Renderer& renderer, const Core::RectF& contentArea)
    {
        if (m_view) m_view->Render(renderer, contentArea);
    }

    bool RefineSimulatorManager::HandleInput(const Core::InputEvent& event)
    {
        return m_view && m_view->HandleInput(event);
    }

    Core::CursorShape RefineSimulatorManager::GetCursor() const noexcept
    {
        return m_view ? m_view->GetCursor() : Core::CursorShape::CURSOR_ARROW;
    }

    std::optional<std::wstring> RefineSimulatorManager::GetBackgroundStatus() const
    {
        if (!m_view || !m_view->IsAutoRefreshChecked()) return std::nullopt;
        return std::format(BACKGROUND_STATUS_FORMAT, Core::APPConstants::AUTO_REFRESH_MINUTES);
    }

    // 키를 바꿨고 사용자가 자동 갱신을 켜 두었다면 다시 시작 (키 오류로 멈췄던 경우)
    void RefineSimulatorManager::OnAPIKeyChanged()
    {
        if (!m_view || m_view->IsAutoRefreshChecked() || !m_isAutoRefreshWanted) return;
        SetAutoRefresh(true);
    }

    // ===================== 시세 조회 =====================

    void RefineSimulatorManager::RequestRefresh(bool isAuto)
    {
        if (m_refreshTask.IsRunning()) return;   // 이미 조회 중이면 겹치지 않게 건너뜀

        // 남은 호출이 안전 여유분 이하면 이번 회차는 건너뜀 (다른 툴과 키를 함께 쓰므로)
        const std::int64_t now{ Core::LocalTime::GetUnixSeconds() };
        const Models::RateLimitState rate{ m_context->m_marketAPI.GetRateLimit() };
        if (rate.IsExhausted(now))
        {
            if (!isAuto)
            {
                m_context->m_notifier.ShowMessage(std::wstring{ NOTICE_TITLE },
                    std::format(RATE_SHORTAGE_FORMAT, Core::LocalTime::FormatClock(rate.GetResetAtLocal().value_or(now))), Core::NoticeKind::NOTICE_INFO, nullptr);
            }
            return;
        }

        m_isRunningAuto = isAuto;
        m_lookupMessage.reset();   // 시세 갱신을 시작하면 이전 조회 안내는 지움
        m_view->SetRefreshEnabled(false);
        RefreshStatus();

        const Core::RefineSimulationService* service{ m_service.get() };
        Core::MarketAPI* marketAPI{ &m_context->m_marketAPI };
        m_refreshTask.Start([service, marketAPI]
        {
            return service->FetchPrices(*marketAPI);
        });
    }

    // 자동 갱신 켜면 바로 한 번 + 5분마다 (다른 검색기와 같은 방식)
    void RefineSimulatorManager::SetAutoRefresh(bool isEnabled)
    {
        m_view->SetAutoRefreshChecked(isEnabled);
        if (!isEnabled)
        {
            m_autoTimer.Stop();
            return;
        }

        m_lastAutoError.reset();
        m_autoTimer.Start(Core::APPConstants::AUTO_REFRESH_INTERVAL_MS);
        RequestRefresh(true);
    }

    // 조회가 끝남 → 가격 반영 · 저장 · 다시 계산 (오류는 다른 검색기와 같은 방식으로 안내)
    void RefineSimulatorManager::FinishRefresh()
    {
        m_view->SetRefreshEnabled(true);
        const bool isAuto{ m_isRunningAuto };
        std::optional<std::string> keyError;

        try
        {
            m_service->ApplyPrices(m_refreshTask.TakeResult());   // 백그라운드에서 난 예외는 여기서 다시 던져짐
            m_lastAutoError.reset();
            MarkChanged(true);
        }
        catch (const Core::APIKeyInvalidException& error)
        {
            if (m_view->IsAutoRefreshChecked()) SetAutoRefresh(false);   // 잘못된 키로 계속 재시도하지 않도록 중지 (사용자 설정은 기억)
            keyError = error.what();
        }
        catch (const Core::APIRateLimitException& error)
        {
            if (isAuto) ShowAutoError(RATE_LIMIT_TITLE, ToWideMessage(error.what()));
            else m_context->m_notifier.ShowMessage(std::wstring{ RATE_LIMIT_TITLE }, ToWideMessage(error.what()), Core::NoticeKind::NOTICE_WARNING, nullptr);
        }
        catch (const Core::APIMaintenanceException& error)
        {
            if (isAuto) ShowAutoError(MAINTENANCE_TITLE, ToWideMessage(error.what()));
            else m_context->m_notifier.ShowMessage(std::wstring{ MAINTENANCE_TITLE }, ToWideMessage(error.what()), Core::NoticeKind::NOTICE_INFO, nullptr);
        }
        catch (const std::exception& error)
        {
            if (isAuto) ShowAutoError(AUTO_REFRESH_FAILED_TITLE, ToWideMessage(error.what()));
            else m_context->m_notifier.ShowMessage(std::wstring{ ERROR_TITLE }, ToWideMessage(error.what()), Core::NoticeKind::NOTICE_ERROR, nullptr);
        }

        RefreshStatus();

        // 조회가 끝난 뒤에 키 재입력 안내
        if (keyError.has_value()) HandleAPIKeyError(*keyError);
    }

    // API 키 오류(401): 창이 보이면 다시 입력할지 묻고, 숨어 있으면 풍선 알림 (다른 검색기와 같음)
    void RefineSimulatorManager::HandleAPIKeyError(const std::string& message)
    {
        const std::wstring reason{ ToWideMessage(message.c_str()) };
        if (!m_context->m_platform.IsWindowShown())
        {
            m_context->m_notifier.ShowToast(reason, Core::NoticeKind::NOTICE_ERROR);
            return;
        }

        m_context->m_notifier.AskYesNo(std::wstring{ API_KEY_ERROR_TITLE }, reason + std::wstring{ API_KEY_RETRY_TEXT },
            [openAPIKeyDialog = m_context->m_openAPIKeyDialog](bool isYes)
        {
            if (isYes && openAPIKeyDialog) openAPIKeyDialog();
        });
    }

    // 자동 갱신 오류는 내용이 바뀌었을 때만 알림 (같은 오류 반복 방지, 숨어 있으면 풍선 알림)
    void RefineSimulatorManager::ShowAutoError(std::wstring_view title, const std::wstring& message)
    {
        if (m_lastAutoError == message) return;
        m_lastAutoError = message;
        m_context->m_notifier.ShowToast(std::format(AUTO_ERROR_FORMAT, title, message), Core::NoticeKind::NOTICE_ERROR);
    }

    // ===================== 계산 =====================

    // [계산] 버튼: 가격이 있으면 다시 계산 예약 + 진행 표시 (끝나면 FinishCalculation이 토스트)
    void RefineSimulatorManager::OnCalculateClicked()
    {
        if (!m_service->HasPrices())   // 가격이 없으면
        {
            m_context->m_notifier.ShowMessage(std::wstring{ NOTICE_TITLE }, std::wstring{ CALCULATE_NEED_PRICE_TEXT }, Core::NoticeKind::NOTICE_INFO, nullptr);   // 안내
            return;   // 계산하지 않고 종료
        }
        m_isManualCalculation = true;   // 끝나면 토스트를 띄우도록 표시
        m_isCalculationDirty = true;   // 다음 프레임에 계산 시작
        RefreshStatus();   // 버튼을 "계산 중..."으로
    }

    // 지금 입력으로 백그라운드 계산 시작 (가격이 그대로면 지난 비용표를 다시 씀)
    void RefineSimulatorManager::StartCalculation()
    {
        m_isCalculationDirty = false;
        if (!m_service->HasPrices())
        {
            RefreshStatus();
            return;   // 가격 없이는 계산하지 않음 (모든 재료가 0골드로 계산되는 것 방지)
        }

        const std::uint64_t revision{ m_service->GetPriceRevision() };
        std::shared_ptr<const Models::RefineCostCatalog> catalog{ m_catalog && m_catalogRevision == revision ? m_catalog : nullptr };
        m_calculationTask.Start([request = m_service->GetRequest(), prices = m_service->GetPrices(), holdings = m_service->GetHoldings(), catalog = std::move(catalog), revision]
        {
            std::shared_ptr<const Models::RefineCostCatalog> usedCatalog{ catalog
                ? catalog : std::make_shared<const Models::RefineCostCatalog>(Services::RefineCalculator::BuildCostCatalog(prices)) };
            Models::RefineRouteResult result{ Services::RefineCalculator::CalculateRoute(request, *usedCatalog) };
            Services::RefineCalculator::ApplyHoldings(result, *usedCatalog, prices, holdings);   // 보유 재료만큼 골드 비용 차감 (경로 순서대로)
            return CalculationOutput{ std::move(usedCatalog), revision, request, std::move(result) };
        });
        RefreshStatus();
    }

    void RefineSimulatorManager::FinishCalculation()
    {
        try
        {
            CalculationOutput output{ m_calculationTask.TakeResult() };
            m_catalog = std::move(output.m_catalog);
            m_catalogRevision = output.m_priceRevision;
            m_resultRequest = output.m_request;
            m_result = std::move(output.m_result);
            m_calculationError.reset();
        }
        catch (const std::exception& error)
        {
            m_result.reset();
            m_calculationError = std::format(CALCULATION_ERROR_FORMAT, ToWideMessage(error.what()));
        }
        RefreshAll();

        // [계산] 버튼으로 시작한 계산이면 완료 토스트 (그 사이 입력이 또 바뀌었으면 다음 계산 뒤에)
        if (m_isManualCalculation && !m_isCalculationDirty)
        {
            m_isManualCalculation = false;   // 대기 해제
            const bool isSuccess{ !m_calculationError.has_value() && m_result.has_value() && m_result->m_failure == Models::RefineFailure::FAILURE_NONE };   // 성공 여부
            if (isSuccess)
            {
                m_context->m_notifier.ShowToast(std::format(CALCULATE_DONE_FORMAT, FormatShortGold(m_result->m_totalCost)), Core::NoticeKind::NOTICE_SUCCESS);   // 총 골드와 함께 완료 알림
            }
            else
            {
                m_context->m_notifier.ShowToast(m_calculationError.value_or(std::wstring{ CALCULATE_FAILED_TEXT }), Core::NoticeKind::NOTICE_WARNING);   // 실패 이유 알림
            }
            RefreshStatus();   // 버튼 상태 복구
        }
    }

    // 입력이 바뀜 → 저장 → 다시 계산 예약 → 설정 · 표 갱신
    void RefineSimulatorManager::MarkChanged(bool isPriceChanged)
    {
        SaveData();
        m_isCalculationDirty = true;
        if (isPriceChanged) RefreshMaterials();
        RefreshSetup();
        RefreshSlots();
        RefreshStatus();
    }

    void RefineSimulatorManager::SaveData()
    {
        try
        {
            m_service->Save();
        }
        catch (const std::exception& error)
        {
            m_context->m_notifier.ShowMessage(std::wstring{ SAVE_ERROR_TITLE }, std::wstring{ SAVE_ERROR_TEXT } + ToWideMessage(error.what()),
                Core::NoticeKind::NOTICE_ERROR, nullptr);
        }
    }
}
