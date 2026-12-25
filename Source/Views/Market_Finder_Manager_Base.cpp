module LostArkMultiTool.Views.MarketFinderManagerBase;

import std;                                          // std::format · std::optional
import LostArkMultiTool.Core.APPConstants;           // 자동 갱신 주기
import LostArkMultiTool.Core.APPExceptions;          // API 키 · 호출 한도 · 점검 예외
import LostArkMultiTool.Core.BackgroundTask;         // 백그라운드 조회
import LostArkMultiTool.Core.IntervalTimer;          // 자동 갱신 주기
import LostArkMultiTool.Core.LocalTime;              // 지금 시각 · 시계 글자
import LostArkMultiTool.Core.MarketAPI;              // 거래소 API · 호출 한도
import LostArkMultiTool.Core.Notifier;               // 알림 · 토스트
import LostArkMultiTool.Core.ToolContext;            // 공용 서비스 묶음
import LostArkMultiTool.Models.MarketItem;           // 거래소 시세 한 품목
import LostArkMultiTool.Models.RateLimitState;       // 남은 호출 수
import LostArkMultiTool.Views.FinderFormat;          // 예외 메시지 → 화면 문구
import LostArkMultiTool.Views.FinderManagerBase;     // 검색기 매니저 공통 바탕
import LostArkMultiTool.Views.FinderViewBase;        // 검색기 화면 공통 바탕
import LostArkMultiTool.Views.MarketFinderViewBase;  // 갱신 버튼 · 자동 갱신 체크가 있는 화면 바탕

namespace LostArkMultiTool::Views
{
    namespace
    {
        using FinderFormat::ToWideMessage;   // 예외 메시지 → 화면 문구

        // ===== 문구 (젬 · 유각 · 강화책 공통) =====
        constexpr std::wstring_view BACKGROUND_STATUS_FORMAT{ L"{}: {}분마다 시세를 자동으로 갱신해요." };   // 트레이 안내 ("유각: 5분마다 …")
        constexpr std::wstring_view NOTICE_TITLE{ L"알림" };
        constexpr std::wstring_view ERROR_TITLE{ L"오류" };
        constexpr std::wstring_view RATE_LIMIT_TITLE{ L"호출 한도" };
        constexpr std::wstring_view MAINTENANCE_TITLE{ L"API 서버 점검" };
        constexpr std::wstring_view RATE_SHORTAGE_FORMAT{ L"남은 호출이 부족해서 이번 시세 갱신은 건너뛰었어요.\n{} 이후 다시 시도해 주세요." };
    }

    MarketFinderManagerBase::MarketFinderManagerBase(const MarketFinderTexts& texts)   // 생성 (검색기마다 다른 안내 글자를 받음)
        : m_texts{ texts }   // 검색기마다 다른 안내 글자 (상수 문자열을 가리킴)
    {
    }

    MarketFinderManagerBase::~MarketFinderManagerBase() = default;   // 조회는 파생 매니저 소멸자에서 StopRefresh로 먼저 끝냄

    FinderViewBase* MarketFinderManagerBase::GetFinderView() const noexcept   // 공통 바탕이 쓰는 화면 = 시세 검색기 화면
    {
        return GetMarketView();   // 그리기 · 입력 · 포커스도 같은 화면으로
    }

    void MarketFinderManagerBase::OnQuotesApplied()   // 시세 반영 직후 (기본: 없음)
    {
        // 기본: 반영 직후 할 일 없음 (유각은 일별 최저가 기록)
    }

    void MarketFinderManagerBase::PollExtraTasks()   // 다른 백그라운드 작업 확인 (기본: 없음)
    {
        // 기본: 다른 백그라운드 작업 없음 (젬은 원정대 동기화)
    }

    void MarketFinderManagerBase::Update(double deltaSeconds)   // 보는 탭의 프레임 갱신 (화면 + 백그라운드 작업)
    {
        MarketFinderViewBase* view{ GetMarketView() };   // 화면 (Initialize 전이면 없음)
        if (!view) return;

        view->Update(deltaSeconds);
        UpdateBackground(deltaSeconds);   // 백그라운드 작업은 안 보는 탭과 같은 흐름
    }

    void MarketFinderManagerBase::UpdateBackground([[maybe_unused]] double deltaSeconds)   // 안 보는 탭의 가벼운 갱신 (화면 갱신 없음)
    {
        if (!GetMarketView()) return;   // 화면 (Initialize 전이면 없음)

        // 조회가 끝났으면 결과 반영, 자동 갱신 주기가 되면 조회 (다른 탭 · 트레이에 숨어 있어도 진행, 표는 바로 채워 둠 → 탭을 다시 열면 최신)
        if (m_refreshTask.IsReady()) FinishRefresh();
        PollExtraTasks();
        if (m_autoTimer.Poll()) RequestRefresh(true);
    }

    std::optional<std::wstring> MarketFinderManagerBase::GetBackgroundStatus() const   // 트레이 안내 (자동 갱신이 켜져 있을 때만)
    {
        const MarketFinderViewBase* view{ GetMarketView() };          // 화면 (없으면 안내 없음)
        if (!view || !view->IsAutoRefreshChecked()) return std::nullopt;
        return std::format(BACKGROUND_STATUS_FORMAT, m_texts.m_shortName, Core::APPConstants::AUTO_REFRESH_MINUTES);
    }

    // 키를 바꿨고 사용자가 자동 갱신을 켜 두었다면 다시 시작 (키 오류로 멈췄던 경우)
    void MarketFinderManagerBase::OnAPIKeyChanged()   // 키를 바꿨을 때 자동 갱신 다시 켜기
    {
        const MarketFinderViewBase* view{ GetMarketView() };   // 화면 (없으면 할 일 없음)
        if (!view || view->IsAutoRefreshChecked() || !m_isAutoRefreshWanted) return;
        SetAutoRefresh(true);
    }

    // 화면의 [시세 갱신] · 자동 갱신 체크 → 이 매니저
    void MarketFinderManagerBase::ConnectRefreshControls()   // [시세 갱신] · 자동 갱신 체크 연결
    {
        MarketFinderViewBase* view{ GetMarketView() };   // 방금 만든 화면
        view->SetOnRefresh([this] { RequestRefresh(false); });   // 직접 갱신
        view->SetOnAutoRefreshChanged([this](bool isEnabled)
        {
            m_isAutoRefreshWanted = isEnabled;   // 사용자가 고른 상태 기억
            SetAutoRefresh(isEnabled);
        });
    }

    // 진행 중인 요청이 끝날 때까지 기다림 (Application이 공용 API를 지우기 전에 → 사라진 객체를 쓰지 않게)
    void MarketFinderManagerBase::StopRefresh()   // 자동 갱신 멈춤 · 조회 끝까지 기다림
    {
        m_autoTimer.Stop();     // 더 이상 새 조회를 시작하지 않음
        m_refreshTask.Wait();   // 진행 중인 조회는 끝까지 기다림
    }

    bool MarketFinderManagerBase::IsRefreshing() const noexcept   // 조회 중인지
    {
        return m_refreshTask.IsRunning();   // 시작했고 결과를 아직 가져가지 않음
    }

    void MarketFinderManagerBase::RequestRefresh(bool isAuto)   // 시세 조회 시작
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

        MarketFinderViewBase* view{ GetMarketView() };   // 조회 중 표시할 화면
        m_isRunningAuto = isAuto;
        view->SetRefreshEnabled(false);
        view->SetStatusText(std::wstring{ m_texts.m_refreshingText });

        m_refreshTask.Start(MakeFetchWork(m_context->m_marketAPI));   // 서비스 조회를 백그라운드에서
    }

    // 자동 갱신 켜면 바로 한 번 + 5분마다 (계산기와 같은 방식)
    void MarketFinderManagerBase::SetAutoRefresh(bool isEnabled)   // 자동 갱신 켜기 · 끄기
    {
        GetMarketView()->SetAutoRefreshChecked(isEnabled);   // 화면 체크 상자도 맞춤 (알림 없음)
        if (!isEnabled)
        {
            m_autoTimer.Stop();
            return;
        }

        m_lastAutoError.reset();
        m_autoTimer.Start(Core::APPConstants::AUTO_REFRESH_INTERVAL_MS);
        RequestRefresh(true);
    }

    // 조회가 끝남 → 시세 반영 · 오류 처리
    void MarketFinderManagerBase::FinishRefresh()   // 조회 결과 반영 · 오류 안내 (화면 스레드에서)
    {
        MarketFinderViewBase* view{ GetMarketView() };   // 결과를 보여 줄 화면
        view->SetRefreshEnabled(true);
        const bool isAuto{ m_isRunningAuto };
        std::optional<std::string> keyError;   // API 키 오류 메시지 (조회가 끝난 뒤 안내)
        bool isApplied{};                      // 시세를 정상으로 받았는지

        try
        {
            ApplyQuotes(m_refreshTask.TakeResult());   // 백그라운드에서 난 예외는 여기서 다시 던져짐
            m_lastAutoError.reset();
            OnQuotesApplied();                         // 반영 직후 할 일 (유각: 일별 최저가 기록)
            isApplied = true;
        }
        catch (const Core::APIKeyInvalidException& error)
        {
            if (view->IsAutoRefreshChecked()) SetAutoRefresh(false);   // 잘못된 키로 계속 재시도하지 않도록 중지 (사용자 설정은 기억)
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
            if (isAuto) ShowAutoError(m_texts.m_autoFailedTitle, ToWideMessage(error.what()));
            else m_context->m_notifier.ShowMessage(std::wstring{ ERROR_TITLE }, ToWideMessage(error.what()), Core::NoticeKind::NOTICE_ERROR, nullptr);
        }

        RefreshQuotes(isApplied);   // 표 · 상태 다시 채우기 (실패해도 이전 시세 · 상태 글자를 되돌림)
        if (isApplied && !isAuto) m_context->m_notifier.ShowToast(std::wstring{ m_texts.m_refreshDoneText }, Core::NoticeKind::NOTICE_SUCCESS);   // 완료 토스트

        // 조회가 끝난 뒤에 키 재입력 안내
        if (keyError.has_value()) HandleAPIKeyError(*keyError);
    }
}
