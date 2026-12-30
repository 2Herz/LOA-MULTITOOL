module LostArkMultiTool.Views.CalculatorManager;

// 귀속재료 계산기 매니저 중 생명주기 · 시세 갱신 · 원정대 동기화 · 보유수량 입력 · 저장
// 다른 역할은 같은 모듈의 구현 파일로 나눔 (모두 module LostArkMultiTool.Views.CalculatorManager;)
//   Calculator_Manager_Display.cpp: 캐릭터 목록 · 표 · 합계 · 그래프 · 히어로 띠 화면 갱신
//   Calculator_Common (모듈)      : 위 파일들이 함께 쓰는 상수 · 수량 읽기

import std;
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Core.APIErrorNotice;   // 조회 오류 → 종류 · 안내 문구 · 키 재입력 질문 (탭 공용)
import LostArkMultiTool.Core.AssetCalculator;
import LostArkMultiTool.Core.BackgroundTask;
import LostArkMultiTool.Core.DataRepository;
import LostArkMultiTool.Core.Input;
import LostArkMultiTool.Core.IntervalTimer;
import LostArkMultiTool.Core.LocalTime;
import LostArkMultiTool.Core.MarketAPI;
import LostArkMultiTool.Core.Notifier;
import LostArkMultiTool.Core.Platform;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Core.TextEncoding;
import LostArkMultiTool.Core.TextTools;   // 공백 정리 · 화면 문구 · 날짜 글자 (탭 공용)
import LostArkMultiTool.Core.ToolContext;
import LostArkMultiTool.Models.Character;
import LostArkMultiTool.Models.CharacterInfo;
import LostArkMultiTool.Models.ItemData;
import LostArkMultiTool.Models.PriceData;
import LostArkMultiTool.Models.RateLimitState;
import LostArkMultiTool.Models.UserData;
import LostArkMultiTool.Services.AssetCalculationService;
import LostArkMultiTool.Services.JSONDataRepository;
import LostArkMultiTool.Views.CalculatorCommon;        // 함께 쓰는 상수 · 수량 읽기
import LostArkMultiTool.Views.CalculatorView;
import LostArkMultiTool.Views.FinderViewBase;          // 화면 공통 바탕 (갱신 · 입력 전달)
import LostArkMultiTool.Views.MaterialPriceProvider;   // 재료 시세 제공 인터페이스 (마력 주입 계산기용)

namespace LostArkMultiTool::Views
{
    using namespace CalculatorCommon;      // 함께 쓰는 상수 · 함수 (FIRST_MATERIAL_INDEX · EMPTY_QUANTITY · GetQuantity)
    using Core::TextTools::ToWideMessage;   // 예외 메시지(UTF-8) → 화면 문구

    namespace
    {
        constexpr std::wstring_view TAB_TITLE{ L"귀속재료 계산기" };

        // 직전 수량 (지난 입력 대비 증감 계산용)
        [[nodiscard]] double GetPreviousQuantity(const Models::ItemData& item) noexcept
        {
            return item.GetPreviousTopQty() + item.GetPreviousBottomQty();   // 직전 수량
        }

        // 새 수량 기록: 지금 수량을 직전 수량으로 남기고, 합계는 상위 칸 · 하위 칸은 0 (옛 저장 형식과 호환)
        void SetQuantity(Models::ItemData& item, double quantity) noexcept
        {
            item.SetPreviousTopQty(GetQuantity(item));   // 직전 수량 = 바뀌기 전 수량
            item.SetPreviousBottomQty(EMPTY_QUANTITY);   // 하위 직전 칸은 비움
            item.SetTopQty(quantity);                    // 수량은 상위 칸에
            item.SetBottomQty(EMPTY_QUANTITY);           // 하위 칸은 비움
        }

        // ===== 문구 =====
        constexpr std::wstring_view SYNC_RUNNING_TEXT{ L"원정대 불러오는 중..." };          // 동기화 진행 상태
        constexpr std::wstring_view SYNC_DONE_FORMAT{ L"마지막 동기화 {}" };                 // 동기화 성공 시각
        constexpr std::wstring_view SYNC_FAILED_TEXT{ L"동기화 실패" };                      // 동기화 실패 상태
        constexpr std::wstring_view RESET_TITLE{ L"입력 초기화" };
        constexpr std::wstring_view RESET_QUESTION_FORMAT{ L"{}의 보유 수량을 모두 0으로 되돌릴까요?\n입력한 수량이 지워져요." };
        constexpr std::wstring_view RESET_DONE_TEXT{ L"입력한 수량을 초기화했어요." };
        constexpr std::wstring_view RESET_NO_CHARACTER_TEXT{ L"먼저 캐릭터를 골라 주세요." };
        constexpr std::wstring_view BACKGROUND_STATUS_FORMAT{ L"{}분마다 시세를 자동으로 갱신해요." };

        constexpr std::wstring_view LOAD_WARNING_TITLE{ L"저장 파일 안내" };   // 손상 복구 · 이전 위치 기록 가져오기
        constexpr std::wstring_view RATE_SHORTAGE_FORMAT{ L"API 호출 한도가 부족해서 이번 시세 갱신은 건너뛰었어요.\n{}쯤 다시 시도해 주세요." };
        constexpr std::wstring_view NOTICE_TITLE{ L"알림" };
        constexpr std::wstring_view ERROR_TITLE{ L"오류" };
        constexpr std::wstring_view SAVE_ERROR_TITLE{ L"저장 오류" };
        constexpr std::wstring_view SAVE_ERROR_TEXT{ L"저장에 실패했어요.\n" };
        constexpr std::wstring_view REFRESH_DONE_TEXT{ L"시세 동기화 완료!" };
        constexpr std::wstring_view AUTO_REFRESH_FAILED_TEXT{ L"시세 자동 갱신 실패: " };
        constexpr std::wstring_view EMPTY_NAME_TEXT{ L"캐릭터 이름을 입력해 주세요." };
        constexpr std::wstring_view ROSTER_NOT_FOUND_TEXT{ L"캐릭터 정보를 찾을 수 없어요." };
        constexpr std::wstring_view ROSTER_ERROR_TEXT{ L"오류 발생: " };
        constexpr std::wstring_view ROSTER_DONE_FORMAT{ L"총 {}개의 캐릭터 연동 완료!" };
    }

    CalculatorManager::CalculatorManager() = default;

    CalculatorManager::~CalculatorManager() = default;

    std::wstring_view CalculatorManager::GetTabTitle() const noexcept
    {
        return TAB_TITLE;
    }

    void CalculatorManager::Initialize(Core::ToolContext& context)
    {
        m_context = &context;

        // 모델: 저장 파일(LostArkRosterData.json) → 시세 · 계산
        m_repository = std::make_unique<Services::JSONDataRepository>();
        m_calculator = std::make_unique<Services::AssetCalculationService>(*m_repository);
        m_calculator->AddAssetCalculatedListener([this] { RefreshView(); });

        // 화면: 사용자 동작을 매니저 함수로 연결
        m_view = std::make_unique<CalculatorView>(context.m_platform);
        m_view->SetOnSyncRoster([this](const std::wstring& mainCharacterName) { SyncRoster(mainCharacterName); });
        m_view->SetOnRefresh([this] { StartRefresh(false); });
        m_view->SetOnAutoRefreshChanged([this](bool isEnabled) { SetAutoRefresh(isEnabled); });
        m_view->SetOnCharacterSelected([this] { SelectCharacter(); });
        m_view->SetOnResetInput([this] { ResetInput(); });
        m_view->SetOnQuantityEdited([this](std::size_t materialIndex, double quantity) { EditQuantity(materialIndex, quantity); });   // 보유수량 수정

        // 저장 파일이 손상돼 복구했으면 알림 (원본 Form1_Load)
        if (const std::optional<std::string>& warning{ m_repository->GetLoadWarning() }; warning.has_value())
        {
            context.m_notifier.ShowMessage(std::wstring{ LOAD_WARNING_TITLE }, ToWideMessage(warning->c_str()), Core::NoticeKind::NOTICE_WARNING, nullptr);
        }

        LoadCharacterList();
        RefreshView();
    }

    void CalculatorManager::Shutdown()
    {
        // 진행 중인 요청이 끝날 때까지 기다린 뒤 정리 (Application이 공용 API를 지우기 전에 → 사라진 객체를 쓰지 않게)
        m_autoRefreshTimer.Stop();
        m_isAutoRefreshEnabled = false;
        m_refreshTask.Wait();
        m_rosterTask.Wait();

        m_view.reset();
        m_calculator.reset();
        m_repository.reset();
        m_context = nullptr;
    }

    void CalculatorManager::OnActivated()
    {
        if (m_view) m_view->RestoreFocus();
    }

    void CalculatorManager::OnDeactivated()
    {
        if (m_view) m_view->SuspendFocus();   // 편집 중인 칸 확정 · IME 끔
    }

    void CalculatorManager::Update(double deltaSeconds)
    {
        if (!m_view) return;

        m_view->Update(deltaSeconds);
        UpdateBackground(deltaSeconds);   // 백그라운드 작업은 안 보는 탭과 같은 흐름
    }

    void CalculatorManager::UpdateBackground([[maybe_unused]] double deltaSeconds)   // 안 보는 탭의 가벼운 갱신 (화면 갱신 없음)
    {
        if (!m_view) return;   // 초기화 전 · 정리 뒤

        // 백그라운드 작업이 끝났으면 결과 반영 (다른 탭을 보거나 트레이에 숨어 있어도 진행, 결과는 화면 부품에 바로 채워 둠 → 탭을 다시 열면 최신)
        if (m_refreshTask.IsReady()) FinishRefresh();
        if (m_rosterTask.IsReady()) FinishRosterSync();
        if (m_autoRefreshTimer.Poll()) StartRefresh(true);
    }

    void CalculatorManager::RequestRefresh()
    {
        if (m_view) StartRefresh(false);   // [시세 갱신]과 같은 흐름 (끝나면 알림)
    }

    // ===== 원정대 목록 (오버레이 화면 인식이 현재 캐릭터 비교에 씀) =====
    const std::vector<std::string>& CalculatorManager::GetRosterNames() const noexcept
    {
        return m_characterNames;   // 캐릭터 선택 순서의 이름
    }

    std::uint64_t CalculatorManager::GetRosterRevision() const noexcept
    {
        return m_rosterRevision;   // 목록을 다시 만들 때마다 1씩 늘어남
    }

    const Models::Character* CalculatorManager::FindCharacter(const std::string& name) const
    {
        return m_repository ? m_repository->GetData().FindCharacter(name) : nullptr;   // 저장된 캐릭터 (없으면 nullptr)
    }

    bool CalculatorManager::IsRosterSyncing() const noexcept
    {
        return m_rosterTask.IsRunning();   // 원정대 불러오는 중
    }

    void CalculatorManager::RefreshRoster(const std::wstring& mainCharacterName)
    {
        if (m_context) SyncRoster(mainCharacterName);   // [원정대 불러오기]와 같은 흐름 (끝나면 목록 · 레벨 갱신)
    }

    // ===== 재료 시세 (마력 주입 계산기가 마력핵 시세를 빌려 씀) =====
    std::optional<double> CalculatorManager::FindMaterialPrice(std::string_view materialKey) const
    {
        if (!m_calculator) return std::nullopt;   // 초기화 전 · 정리 뒤
        const auto prices{ m_calculator->GetTopPrices() };   // 재료 단가 복사본 (잠금은 서비스 안에서, 백그라운드 갱신과 겹쳐도 안전)
        const auto found{ prices.find(std::string{ materialKey }) };   // 저장 키로 찾기
        if (found == prices.end() || !(found->second.GetCurrent() > 0.0)) return std::nullopt;   // 아직 시세 없음
        return found->second.GetCurrent();   // 1개 단가
    }

    std::uint64_t CalculatorManager::GetPriceRevision() const noexcept
    {
        return m_priceRevision;   // 시세 갱신이 끝날 때마다 1씩 늘어남
    }

    bool CalculatorManager::IsPriceRefreshing() const noexcept
    {
        return m_refreshTask.IsRunning();   // 시세 갱신 중
    }

    void CalculatorManager::RefreshPrices()
    {
        RequestRefresh();   // [시세 갱신]과 같은 흐름 (호출 한도 확인 · 끝나면 알림)
    }

    void CalculatorManager::Render(Core::Renderer& renderer, const Core::RectF& contentArea)
    {
        if (m_view) m_view->Render(renderer, contentArea);
    }

    bool CalculatorManager::HandleInput(const Core::InputEvent& event)
    {
        return m_view && m_view->HandleInput(event);
    }

    Core::CursorShape CalculatorManager::GetCursor() const noexcept
    {
        return m_view ? m_view->GetCursor() : Core::CursorShape::CURSOR_ARROW;
    }

    std::optional<std::wstring> CalculatorManager::GetBackgroundStatus() const
    {
        if (!m_isAutoRefreshEnabled) return std::nullopt;
        return std::format(BACKGROUND_STATUS_FORMAT, Core::APPConstants::AUTO_REFRESH_MINUTES);
    }

    // 대표 캐릭터 이름으로 원정대 목록 받기 (원본 Button2_Click 앞부분)
    void CalculatorManager::SyncRoster(const std::wstring& mainCharacterName)
    {
        const std::wstring_view trimmedName{ Core::TextTools::TrimSpaces(mainCharacterName) };
        if (trimmedName.empty())
        {
            m_context->m_notifier.ShowMessage(std::wstring{ NOTICE_TITLE }, std::wstring{ EMPTY_NAME_TEXT }, Core::NoticeKind::NOTICE_INFO, nullptr);
            return;
        }
        if (m_rosterTask.IsRunning()) return;

        m_view->SetSyncBusy(true);
        m_view->SetSyncStatus(std::wstring{ SYNC_RUNNING_TEXT });   // 조회 진행 상태 표시
        Core::MarketAPI* marketAPI{ &m_context->m_marketAPI };
        m_rosterTask.Start([marketAPI, name = Core::TextEncoding::WideToUTF8(trimmedName)] { return marketAPI->GetRoster(name); });
    }

    // 시세 갱신 시작 (원본 RefreshMarketAsync 앞부분) — 수동 · 자동 갱신이 겹치지 않음
    void CalculatorManager::StartRefresh(bool isAuto)
    {
        if (m_refreshTask.IsRunning()) return;

        m_view->CommitEdit();   // 입력 중이던 수량부터 반영

        // 세 툴이 API 키 하나(분당 호출 한도 하나)를 함께 씀 → 보석 검색기 자동 갱신과 겹쳐도 한도를 넘지 않게 먼저 확인
        const std::int64_t now{ Core::LocalTime::GetUnixSeconds() };
        const Models::RateLimitState rate{ m_context->m_marketAPI.GetRateLimit() };
        if (!rate.CanAfford(m_calculator->GetRequestCount(), now))
        {
            const std::wstring message{ std::format(RATE_SHORTAGE_FORMAT, Core::LocalTime::FormatClock(rate.GetResetAtLocal().value_or(now))) };
            if (isAuto) m_context->m_notifier.ShowToast(std::wstring{ AUTO_REFRESH_FAILED_TEXT } + message, Core::NoticeKind::NOTICE_WARNING);
            else m_context->m_notifier.ShowMessage(std::wstring{ NOTICE_TITLE }, message, Core::NoticeKind::NOTICE_INFO, nullptr);
            return;
        }
        m_isAutoRefreshRun = isAuto;
        m_view->SetRefreshBusy(true);

        Core::AssetCalculator* calculator{ m_calculator.get() };
        Core::MarketAPI* marketAPI{ &m_context->m_marketAPI };
        m_refreshTask.Start([calculator, marketAPI] { calculator->FetchMarketPrices(*marketAPI); });
    }

    // 자동 갱신 켜면 바로 한 번 + 5분마다 (원본 CheckBox1_CheckedChanged)
    void CalculatorManager::SetAutoRefresh(bool isEnabled)
    {
        m_isAutoRefreshEnabled = isEnabled;
        if (!isEnabled)
        {
            m_autoRefreshTimer.Stop();
            return;
        }

        m_autoRefreshTimer.Start(Core::APPConstants::AUTO_REFRESH_INTERVAL_MS);
        StartRefresh(true);
    }

    // 고른 캐릭터의 수량 표시 → 계산 (원본 ComboBox1_SelectedIndexChanged, 2부부터 레벨 잠금 없음)
    void CalculatorManager::SelectCharacter()
    {
        const bool isRosterTotal{ GetSelection().m_isRosterTotal };   // 원정대 총합을 골랐는지
        m_view->SetRosterMode(isRosterTotal);                         // 총합이면 수량 칸 · [입력 초기화] 잠금
        if (isRosterTotal)                                            // 캐릭터 하나가 아니라 모두의 합계
        {
            ShowRosterSelection();   // 합계로 표 채우기
            return;
        }

        const std::vector<const Models::Character*> characters{ GetDisplayedCharacters() };
        if (characters.empty()) return;

        const Models::Character& character{ *characters.front() };
        for (std::size_t index{ FIRST_MATERIAL_INDEX }; index < Core::APPConstants::MAT_KEYS.size(); ++index)
        {
            const std::string_view key{ Core::APPConstants::MAT_KEYS[index] };
            const Models::ItemData& item{ character.GetMaterial(key) };
            m_view->ShowQuantity(index, GetQuantity(item), GetQuantity(item) - GetPreviousQuantity(item));   // 수량 + 지난 입력 대비 증감
        }

        if (const std::optional<std::string> name{ GetSelectedCharacterName() }; name.has_value()) m_calculator->CalculateCharacterAssets(*name);
    }

    // 보유수량 칸 하나 수정 → 저장 → 다시 계산 (원본 DataGridView1_CellValueChanged)
    void CalculatorManager::EditQuantity(std::size_t materialIndex, double quantity)
    {
        if (materialIndex < FIRST_MATERIAL_INDEX || materialIndex >= Core::APPConstants::MAT_KEYS.size()) return;

        const std::optional<std::string> name{ GetSelectedCharacterName() };
        if (!name.has_value()) return;

        Models::Character* character{ m_repository->GetData().FindCharacter(*name) };
        if (character == nullptr) return;

        Models::ItemData& item{ character->GetMaterial(Core::APPConstants::MAT_KEYS[materialIndex]) };
        const double previousQuantity{ GetQuantity(item) };   // 바뀌기 전 수량

        // 같은 수량을 다시 입력함 ("1000" → "1,000") → 지난 증감 표시를 그대로 되돌려 놓고 끝
        if (quantity == previousQuantity)
        {
            m_view->ShowQuantity(materialIndex, quantity, quantity - GetPreviousQuantity(item));   // 지난 증감 그대로
            return;
        }

        // 바뀌기 전 수량을 직전 수량으로 남겨서 "지난 입력 대비 증감"을 보여 줌 (저장되어 다시 실행해도 유지)
        SetQuantity(item, quantity);                                                  // 새 수량 기록
        m_view->ShowQuantity(materialIndex, quantity, quantity - previousQuantity);   // 수량 + 증감

        TrySave();
        m_calculator->CalculateCharacterAssets(*name);
    }

    // 시세 갱신이 끝남 → 원정대 기록 · 완료 또는 오류 알림 (원본 RefreshMarketAsync 뒷부분)
    void CalculatorManager::FinishRefresh()
    {
        m_view->SetRefreshBusy(false);
        ++m_priceRevision;   // 시세가 바뀌었을 수 있음 (성공 · 일부 실패 모두) → 마력 주입 계산기가 다시 읽음
        const bool isAuto{ m_isAutoRefreshRun };

        try
        {
            m_refreshTask.TakeResult();   // 백그라운드에서 난 예외는 여기서 다시 던져짐
            m_refreshedText = Core::LocalTime::FormatClock(Core::LocalTime::GetUnixSeconds());   // 마지막 시세 갱신 시각 (아래 계산이 끝나면 화면에 보임)
            m_calculator->CalculateRosterHistory();
            if (!isAuto) m_context->m_notifier.ShowToast(std::wstring{ REFRESH_DONE_TEXT }, Core::NoticeKind::NOTICE_SUCCESS);
        }
        catch (const std::exception& error)
        {
            Core::APIErrorInfo info{ Core::DescribeAPIError(error) };   // 종류 · 문구
            if (info.m_kind == Core::APIErrorKind::API_ERROR_KEY) HandleAPIKeyError(info.m_message);
            // 자동 갱신 오류는 작업을 막지 않게 알림만 (트레이에 숨어 있으면 풍선 알림), 직접 누른 갱신은 대화상자 (한도 · 점검도 이 탭은 같은 제목)
            else if (isAuto) m_context->m_notifier.ShowToast(std::wstring{ AUTO_REFRESH_FAILED_TEXT } + info.m_message, Core::NoticeKind::NOTICE_ERROR);
            else m_context->m_notifier.ShowMessage(std::wstring{ ERROR_TITLE }, std::move(info.m_message), Core::NoticeKind::NOTICE_ERROR, nullptr);
        }
    }

    // 원정대 목록을 받음 → 캐릭터 목록 교체 (기존 캐릭터는 수량 유지) (원본 Button2_Click 뒷부분)
    void CalculatorManager::FinishRosterSync()
    {
        m_view->SetSyncBusy(false);

        std::vector<Models::CharacterInfo> roster;
        try
        {
            roster = m_rosterTask.TakeResult();
        }
        catch (const std::exception& error)
        {
            const Core::APIErrorInfo info{ Core::DescribeAPIError(error) };   // 종류 · 문구
            m_view->SetSyncStatus(std::wstring{ SYNC_FAILED_TEXT });
            if (info.m_kind == Core::APIErrorKind::API_ERROR_KEY) HandleAPIKeyError(info.m_message);
            else m_context->m_notifier.ShowMessage(std::wstring{ ERROR_TITLE }, std::wstring{ ROSTER_ERROR_TEXT } + info.m_message, Core::NoticeKind::NOTICE_ERROR, nullptr);   // 한도 · 점검도 이 탭은 같은 제목
            return;
        }

        if (roster.empty())
        {
            m_view->SetSyncStatus(std::wstring{ SYNC_FAILED_TEXT });
            m_context->m_notifier.ShowMessage(std::wstring{ NOTICE_TITLE }, std::wstring{ ROSTER_NOT_FOUND_TEXT }, Core::NoticeKind::NOTICE_WARNING, nullptr);
            return;
        }

        m_view->SetSyncStatus(std::format(SYNC_DONE_FORMAT, Core::LocalTime::FormatClock(Core::LocalTime::GetUnixSeconds())));   // 마지막 동기화 시각
        std::ranges::stable_sort(roster, std::ranges::greater{}, &Models::CharacterInfo::GetNumericItemLevel);

        Models::UserData& data{ m_repository->GetData() };
        std::unordered_map<std::string, Models::Character> characters;
        for (const Models::CharacterInfo& info : roster)
        {
            // 기존 캐릭터면 보유 수량은 그대로 두고 직업 · 레벨만 갱신
            const Models::Character* existing{ data.FindCharacter(info.GetCharacterName()) };
            Models::Character character{ existing != nullptr ? *existing : Models::Character{} };
            character.SetClassName(info.GetCharacterClassName());
            character.SetItemLevel(info.GetNumericItemLevel());
            characters.insert_or_assign(info.GetCharacterName(), std::move(character));
        }
        data.SetCharacters(std::move(characters));

        LoadCharacterList();

        try
        {
            if (m_calculator->HasPrices()) m_calculator->CalculateRosterHistory();
            else m_repository->Save();
        }
        catch (const std::exception& error)
        {
            m_context->m_notifier.ShowMessage(std::wstring{ SAVE_ERROR_TITLE }, std::wstring{ SAVE_ERROR_TEXT } + ToWideMessage(error.what()),
                Core::NoticeKind::NOTICE_ERROR, nullptr);
        }

        m_context->m_notifier.ShowToast(std::format(ROSTER_DONE_FORMAT, roster.size()), Core::NoticeKind::NOTICE_SUCCESS);
    }

    // API 키 오류(401): 자동 갱신 끄기 → 창이 보이면 다시 입력할지 묻고, 숨어 있으면 풍선 알림 (원본 PromptApiKey)
    void CalculatorManager::HandleAPIKeyError(const std::wstring& reason)
    {
        m_view->SetAutoRefreshChecked(false);
        SetAutoRefresh(false);

        Core::AskAPIKeyAgain(*m_context, reason);   // 창이 보이면 질문, 숨어 있으면 풍선 알림
    }

    // 고른 캐릭터의 보유 수량을 모두 0으로 (지워지므로 먼저 확인 → 예: 저장 · 다시 계산, 원본에 없는 새 기능)
    void CalculatorManager::ResetInput()
    {
        m_view->CommitEdit();   // 입력 중이던 칸은 확정한 뒤 지움

        const std::optional<std::string> name{ GetSelectedCharacterName() };
        if (!name.has_value())
        {
            m_context->m_notifier.ShowToast(std::wstring{ RESET_NO_CHARACTER_TEXT }, Core::NoticeKind::NOTICE_INFO);
            return;
        }

        m_context->m_notifier.AskYesNo(std::wstring{ RESET_TITLE }, std::format(RESET_QUESTION_FORMAT, Core::TextEncoding::UTF8ToWide(*name)),
            [this, name = *name](bool isYes)
        {
            if (!isYes || !m_repository || !m_view) return;   // 답하기 전에 프로그램이 종료됐거나 아니요

            Models::Character* character{ m_repository->GetData().FindCharacter(name) };
            if (character == nullptr) return;

            // 재료마다 직전 수량을 남기고 0으로 (지난 입력 대비 증감 표시와 같은 규칙)
            for (std::size_t index{ FIRST_MATERIAL_INDEX }; index < Core::APPConstants::MAT_KEYS.size(); ++index)
            {
                Models::ItemData& item{ character->GetMaterial(Core::APPConstants::MAT_KEYS[index]) };   // 재료
                SetQuantity(item, EMPTY_QUANTITY);                                                        // 직전 수량 남기고 0으로
            }

            TrySave();
            SelectCharacter();   // 표 수량 다시 표시 + 재계산 (총자산 즉시 반영)
            m_context->m_notifier.ShowToast(std::wstring{ RESET_DONE_TEXT }, Core::NoticeKind::NOTICE_SUCCESS);
        });
    }

    void CalculatorManager::TrySave()
    {
        try
        {
            m_repository->Save();
        }
        catch (const std::exception& error)
        {
            m_context->m_notifier.ShowMessage(std::wstring{ SAVE_ERROR_TITLE }, std::wstring{ SAVE_ERROR_TEXT } + ToWideMessage(error.what()),
                Core::NoticeKind::NOTICE_ERROR, nullptr);
        }
    }
}
