module LostArkMultiTool.Views.TrackerManager;

// 낙원력 트래커 매니저 중 생명주기 · 원정대 동기화 · 닉네임 변경 확인 · 저장
// 다른 역할은 같은 모듈의 구현 파일로 나눔 (모두 module LostArkMultiTool.Views.TrackerManager;)
//   Tracker_Manager_Season.cpp : 주차 · 시즌 추가 · 기간 · 지난 주차 수정 · 낙원력 입력 · 주차 잠금
//   Tracker_Manager_Display.cpp: 시즌 목록 · 표 · 통계 · 그래프 · 히어로 띠 · 캐릭터별 목록 · 오버레이 요약
//   Tracker_Common (모듈)      : 위 파일들이 함께 쓰는 상수 · 날짜 글자

import std;
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Core.APIErrorNotice;   // 조회 오류 → 종류 · 안내 문구 · 키 재입력 질문 (탭 공용)
import LostArkMultiTool.Core.BackgroundTask;
import LostArkMultiTool.Core.GrowthCalculator;
import LostArkMultiTool.Core.GrowthDataRepository;
import LostArkMultiTool.Core.Input;
import LostArkMultiTool.Core.IntervalTimer;
import LostArkMultiTool.Core.LocalTime;
import LostArkMultiTool.Core.MarketAPI;
import LostArkMultiTool.Core.Notifier;
import LostArkMultiTool.Core.Platform;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Core.RosterService;
import LostArkMultiTool.Core.TextEncoding;
import LostArkMultiTool.Core.TextTools;   // 공백 정리 · 화면 문구 · 날짜 글자 (탭 공용)
import LostArkMultiTool.Core.ToolContext;
import LostArkMultiTool.Models.CharacterInfo;
import LostArkMultiTool.Models.GrowthData;
import LostArkMultiTool.Models.Season;
import LostArkMultiTool.Services.GrowthCalculationService;
import LostArkMultiTool.Services.JSONGrowthDataRepository;
import LostArkMultiTool.Services.RosterChangeService;
import LostArkMultiTool.Views.FinderViewBase;   // 화면 공통 바탕 (갱신 · 입력 전달)
import LostArkMultiTool.Views.TrackerView;

namespace LostArkMultiTool::Views
{
    using Core::TextTools::ToWideMessage;   // 예외 메시지 · 저장 글자(UTF-8) → 화면 문구

    namespace
    {
        constexpr std::wstring_view TAB_TITLE{ L"낙원력 트래커" };

        // ===== 문구 =====
        constexpr std::wstring_view LOAD_WARNING_TITLE{ L"저장 파일 안내" };   // 손상 복구 · 원본 낙원력 트래커 기록 가져오기
        constexpr std::wstring_view NOTICE_TITLE{ L"알림" };
        constexpr std::wstring_view SAVE_ERROR_TITLE{ L"저장 오류" };
        constexpr std::wstring_view SAVE_ERROR_TEXT{ L"저장에 실패했어요. 입력한 값은 화면에 남아 있고 다음 저장 때 다시 시도해요.\n" };
        constexpr std::wstring_view MAINTENANCE_TITLE{ L"서버 점검" };   // 다른 탭은 "API 서버 점검"
        constexpr std::wstring_view EMPTY_NAME_TEXT{ L"캐릭터 이름을 입력해 주세요." };
        constexpr std::wstring_view RENAMING_TEXT{ L"닉네임 변경 확인을 먼저 마쳐 주세요." };
        constexpr std::wstring_view ROSTER_NOT_FOUND_TEXT{ L"캐릭터 정보를 찾을 수 없어요." };
        constexpr std::wstring_view ROSTER_ERROR_TEXT{ L"오류 발생: " };
        constexpr std::wstring_view ROSTER_DONE_FORMAT{ L"총 {}개의 캐릭터 연동 완료!" };
        constexpr std::wstring_view ROSTER_RENAMED_FORMAT{ L" (닉네임 변경 {}건의 기록을 옮겼어요)" };
        constexpr std::wstring_view RENAME_TITLE{ L"닉네임 변경 확인" };
        constexpr std::wstring_view RENAME_QUESTION_FORMAT{
            L"'{}'({}) 캐릭터가 원정대에서 사라지고,\n같은 서버 · 직업의 '{}' 캐릭터가 새로 생겼어요.\n\n닉네임을 바꾼 같은 캐릭터라면 예전 기록을 '{}'(으)로 옮길까요?" };

        constexpr int SCHEDULE_CHECK_INTERVAL_MS{ Core::APPConstants::MS_PER_MINUTE };   // 주차가 바뀌었는지 1분마다 확인
    }

    TrackerManager::TrackerManager() = default;

    TrackerManager::~TrackerManager() = default;

    std::wstring_view TrackerManager::GetTabTitle() const noexcept
    {
        return TAB_TITLE;
    }

    void TrackerManager::Initialize(Core::ToolContext& context)
    {
        m_context = &context;

        // 모델: 저장 파일(ParadiseTrackerData.json, 없으면 원본 낙원력 트래커 기록을 가져옴) → 통계 · 원정대 변화
        m_repository = std::make_unique<Services::JSONGrowthDataRepository>();
        m_calculator = std::make_unique<Services::GrowthCalculationService>();
        m_rosterService = std::make_unique<Services::RosterChangeService>();

        // 화면: 사용자 동작을 매니저 함수로 연결
        m_view = std::make_unique<TrackerView>(context.m_platform);
        m_view->SetOnSyncRoster([this](const std::wstring& characterName) { SyncRoster(characterName); });
        m_view->SetOnAddWeek([this] { AddWeek(); });
        m_view->SetOnAddSeason([this] { AddSeason(); });
        m_view->SetOnEditPeriod([this] { EditPeriod(); });
        m_view->SetOnUnlockWeek([this] { UnlockWeek(); });
        m_view->SetOnSeasonSelected([this] { SelectSeason(); });
        m_view->SetOnChartRangeChanged([this] { UpdateChart(); });   // 그래프 기간(4 · 8 · 12주)이 바뀌면 다시 그림
        m_view->SetOnScoreEdited([this](std::size_t weekIndex, std::size_t characterIndex, std::optional<double> score)
        {
            EditScore(weekIndex, characterIndex, score);
        });

        // 저장 파일 복구 · 원본 기록 가져오기 안내 (원본 Form1_Load)
        if (const std::optional<std::string>& warning{ m_repository->GetLoadWarning() }; warning.has_value())
        {
            context.m_notifier.ShowMessage(std::wstring{ LOAD_WARNING_TITLE }, ToWideMessage(*warning), Core::NoticeKind::NOTICE_INFO, nullptr);
        }

        RefreshSeasonList();
        RefreshGridStructure();
        PopulateGridData();

        // 기간 있는 시즌: 이번 주차까지 행 추가 · 잠금 · 이번 주차로 포커스 → 1분마다 주차가 바뀌었는지 확인
        ApplyWeekSchedule(true);
        m_scheduleTimer.Start(SCHEDULE_CHECK_INTERVAL_MS);
    }

    void TrackerManager::Shutdown()
    {
        m_scheduleTimer.Stop();
        // 진행 중인 요청이 끝날 때까지 기다린 뒤 정리 (Application이 공용 API를 지우기 전에 → 사라진 객체를 쓰지 않게)
        m_rosterTask.Wait();

        m_pendingRenames.clear();
        m_isRenaming = false;
        m_view.reset();
        m_rosterService.reset();
        m_calculator.reset();
        m_repository.reset();
        m_context = nullptr;
    }

    void TrackerManager::OnActivated()
    {
        if (m_view) m_view->RestoreFocus();
    }

    void TrackerManager::OnDeactivated()
    {
        if (!m_view) return;
        m_view->SuspendFocus();   // 편집 중인 칸 확정 · IME 끔

        // 다른 탭으로 가면 [지난 주차 수정]으로 푼 주차는 다시 잠금 (확정이 끝난 뒤)
        if (m_unlockedWeek.has_value())
        {
            m_unlockedWeek.reset();
            ApplyWeekSchedule(false);
        }
    }

    void TrackerManager::Update(double deltaSeconds)
    {
        if (!m_view) return;

        m_view->Update(deltaSeconds);
        UpdateBackground(deltaSeconds);   // 백그라운드 작업은 안 보는 탭과 같은 흐름
    }

    void TrackerManager::UpdateBackground([[maybe_unused]] double deltaSeconds)   // 안 보는 탭의 가벼운 갱신 (화면 갱신 없음)
    {
        if (!m_view) return;   // 초기화 전 · 정리 뒤

        if (m_rosterTask.IsReady()) FinishRosterSync();   // 다른 탭을 보거나 트레이에 숨어 있어도 결과 반영 (표 · 통계는 바로 채워 둠 → 탭을 다시 열면 최신)
        if (!m_scheduleTimer.Poll()) return;              // 1분마다만
        CheckSchedule();                                  // 수요일 06시 점검 시각이 지나면 주차 전환
        UpdateOverview();                                 // 마감까지 남은 시간 · 이번 주 진행
    }

    void TrackerManager::Render(Core::Renderer& renderer, const Core::RectF& contentArea)
    {
        if (m_view) m_view->Render(renderer, contentArea);
    }

    bool TrackerManager::HandleInput(const Core::InputEvent& event)
    {
        return m_view && m_view->HandleInput(event);
    }

    Core::CursorShape TrackerManager::GetCursor() const noexcept
    {
        return m_view ? m_view->GetCursor() : Core::CursorShape::CURSOR_ARROW;
    }

    // 원정대 동기화 시작 (원본 Button1_Click 앞부분)
    void TrackerManager::SyncRoster(const std::wstring& characterName)
    {
        const std::wstring_view trimmedName{ Core::TextTools::TrimSpaces(characterName) };
        if (trimmedName.empty())
        {
            m_context->m_notifier.ShowMessage(std::wstring{ NOTICE_TITLE }, std::wstring{ EMPTY_NAME_TEXT }, Core::NoticeKind::NOTICE_INFO, nullptr);
            return;
        }
        if (m_isRenaming)
        {
            m_context->m_notifier.ShowToast(std::wstring{ RENAMING_TEXT }, Core::NoticeKind::NOTICE_INFO);
            return;
        }
        if (m_rosterTask.IsRunning()) return;

        m_view->CommitEdit();   // 입력 중이던 낙원력부터 반영
        m_view->SetSyncBusy(true);
        Core::MarketAPI* marketAPI{ &m_context->m_marketAPI };
        m_rosterTask.Start([marketAPI, name = Core::TextEncoding::WideToUTF8(trimmedName)] { return marketAPI->GetRoster(name); });
    }

    // 원정대 목록을 받음 → 레벨 높은 순 정렬 → 닉네임 변경 후보 확인 → 표 다시 구성 (원본 Button1_Click 뒷부분)
    void TrackerManager::FinishRosterSync()
    {
        m_view->SetSyncBusy(false);

        std::vector<Models::CharacterInfo> roster;
        try
        {
            roster = m_rosterTask.TakeResult();
        }
        catch (const std::exception& error)
        {
            Core::APIErrorInfo info{ Core::DescribeAPIError(error) };   // 종류 · 제목 · 문구
            if (info.m_kind == Core::APIErrorKind::API_ERROR_KEY)
            {
                Core::AskAPIKeyAgain(*m_context, info.m_message);   // 요청이 끝난 뒤에 재입력 안내
                return;
            }
            if (info.m_kind == Core::APIErrorKind::API_ERROR_MAINTENANCE) info.m_title = MAINTENANCE_TITLE;                               // 이 탭의 점검 제목
            if (info.m_kind == Core::APIErrorKind::API_ERROR_OTHER) info.m_message = std::wstring{ ROSTER_ERROR_TEXT } + info.m_message;   // "오류 발생: ..."
            Core::ShowAPIError(m_context->m_notifier, info);
            return;
        }

        if (roster.empty())
        {
            m_context->m_notifier.ShowMessage(std::wstring{ NOTICE_TITLE }, std::wstring{ ROSTER_NOT_FOUND_TEXT }, Core::NoticeKind::NOTICE_WARNING, nullptr);
            return;
        }

        // 템렙 기준으로 가장 높은 캐릭터부터 (같은 레벨은 API 순서 유지 → 원본 OrderByDescending은 안정 정렬)
        std::ranges::stable_sort(roster, std::ranges::greater{}, &Models::CharacterInfo::GetNumericItemLevel);

        // 원정대를 바꾸기 전에 닉네임 변경 후보를 찾아 둠 (확인받은 것만 기록 이전)
        Models::GrowthData& data{ m_repository->GetData() };
        m_pendingRenames = m_rosterService->FindRenameCandidates(data.GetCharacters(), roster, data);
        m_syncedCount = roster.size();
        data.SetCharacters(std::move(roster));
        TrySave();

        RefreshGridStructure();
        PopulateGridData();

        // 후보를 하나씩 물어봄 (대화상자 답을 받은 뒤 다음 후보 → 모두 끝나면 완료 안내)
        m_renameIndex = 0;
        m_renamedCount = 0;
        m_isRenaming = !m_pendingRenames.empty();
        AskNextRename();
    }

    void TrackerManager::AskNextRename()
    {
        if (m_renameIndex >= m_pendingRenames.size())
        {
            FinishRenames();
            return;
        }

        const Core::RenameCandidate& candidate{ m_pendingRenames[m_renameIndex] };
        const std::wstring oldName{ ToWideMessage(candidate.m_oldName) };
        const std::wstring newName{ ToWideMessage(candidate.m_newName) };
        const std::wstring className{ ToWideMessage(candidate.m_className.value_or(std::string{})) };

        m_context->m_notifier.AskYesNo(std::wstring{ RENAME_TITLE }, std::format(RENAME_QUESTION_FORMAT, oldName, className, newName, newName),
            [this](bool isYes)
        {
            if (!m_repository) return;   // 답하기 전에 프로그램이 종료됨

            const Core::RenameCandidate& answered{ m_pendingRenames[m_renameIndex] };
            if (isYes)
            {
                static_cast<void>(m_rosterService->RenameCharacter(m_repository->GetData(), answered.m_oldName, answered.m_newName));
                ++m_renamedCount;
            }
            ++m_renameIndex;
            AskNextRename();
        });
    }

    // 확인이 모두 끝남 → 옮긴 기록이 있으면 저장 · 표 다시 구성 → 완료 안내
    void TrackerManager::FinishRenames()
    {
        m_isRenaming = false;
        m_pendingRenames.clear();

        if (m_renamedCount > 0)
        {
            TrySave();
            RefreshGridStructure();   // 옮긴 캐릭터가 "원정대 제외" 열에서 빠짐
            PopulateGridData();
        }

        std::wstring message{ std::format(ROSTER_DONE_FORMAT, m_syncedCount) };
        if (m_renamedCount > 0) message += std::format(ROSTER_RENAMED_FORMAT, m_renamedCount);
        m_context->m_notifier.ShowToast(std::move(message), Core::NoticeKind::NOTICE_SUCCESS);
    }

    // 저장 실패 시 안내 (화면의 값은 유지 → 다음 저장 때 다시 시도, 원본 TrySave)
    void TrackerManager::TrySave()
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

    Models::Season& TrackerManager::GetCurrentSeason()
    {
        return m_repository->GetData().GetCurrentSeason();   // 저장소가 EnsureValid로 시즌 1개 이상 보장
    }
}
