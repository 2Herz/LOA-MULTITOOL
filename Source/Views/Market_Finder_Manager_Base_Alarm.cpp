module LostArkMultiTool.Views.MarketFinderManagerBase;

// 거래소 시세 매니저 바탕 중 목표가 알림: 카드 연결 · 추가 · 삭제 · 시세 갱신 때 판정 · 목록 채우기 (유각 · 젬 · 강화책 공통)
// 규칙과 문구는 보석 탭(GemFinderManager)과 같음

import std;                                                   // std::ranges · std::optional
import LostArkMultiTool.Core.GemPriceService;                 // Core::RefreshResult (새로 도달한 알림 · 저장 실패)
import LostArkMultiTool.Core.MarketAlarmBook;                 // 탭별 알림 추가 · 삭제 · 판정
import LostArkMultiTool.Core.MarketAlarmRepository;           // 알림 저장소
import LostArkMultiTool.Core.Notifier;                        // 대화상자 종류
import LostArkMultiTool.Core.ToolContext;                     // 공용 서비스 묶음
import LostArkMultiTool.Models.MarketAlarm;                   // 거래소 품목 알림
import LostArkMultiTool.Services.JSONMarketAlarmRepository;   // 알림 저장 파일 (MarketAlarmData.json)
import LostArkMultiTool.Views.FinderAlarm;                    // 알림 목록 한 행 · 상태
import LostArkMultiTool.Views.FinderFormat;                   // UTF-8 → 화면 글자
import LostArkMultiTool.Views.FinderNotice;                   // 목표가 알림 안내 문구
import LostArkMultiTool.Views.MarketAlarmCard;                // 목표가 알림 카드
import LostArkMultiTool.Views.MarketFinderViewBase;           // 카드를 가진 화면
import LostArkMultiTool.Views.ViewCommon;                     // 저장 오류 안내 (탭 공용)

namespace LostArkMultiTool::Views
{
    std::wstring MarketFinderManagerBase::MakeAlarmName(const Models::MarketAlarmItem& item) const   // 알림 목록 이름 (기본)
    {
        return FinderFormat::ToWideMessage(item.m_name.c_str());   // 거래소 이름 그대로
    }

    // 목표가 알림 카드 → 이 매니저 + 저장된 알림 표시
    void MarketFinderManagerBase::ConnectAlarmControls(Models::MarketAlarmTab tab)   // 알림 카드 연결
    {
        MarketAlarmCard* card{ GetMarketView()->GetAlarmCard() };   // 방금 만든 화면의 카드
        if (!card) return;                                          // 카드가 없는 화면

        m_alarmRepository = Services::JSONMarketAlarmRepository::GetShared();   // 세 탭이 하나를 함께 씀 (서로 덮어쓰지 않게)
        m_alarmBook = std::make_unique<Core::MarketAlarmBook>(tab, *m_alarmRepository);   // 이 탭의 알림만 다룸
        FinderNotice::ShowLoadWarning(m_context->m_notifier, m_alarmRepository->TakeLoadWarning());   // 손상 복구 안내 (먼저 연 탭에서 한 번만)

        card->SetOnAdd([this] { AddAlarm(); });                                                // [추가/변경] · Enter
        card->SetOnRemove([this] { RemoveAlarm(); });                                          // [삭제]
        card->SetOnAlarmSelected([this](std::size_t alarmIndex) { SelectAlarm(alarmIndex); });   // 목록에서 고름

        RefreshAlarmChoices();   // 조회 전에는 걸어 둔 알림 품목만
        RefreshAlarmList();      // 저장된 알림 (확인 전)
    }

    // 조회에 성공했을 때만 부름 (실패하면 이전 상태 · 알림이 그대로)
    bool MarketFinderManagerBase::ApplyAlarms(bool isAuto)   // 새 시세로 판정
    {
        if (!m_alarmBook) return true;   // 알림을 쓰지 않는 화면

        m_alarmQuotes = MakeAlarmQuotes();   // 새 시세
        m_hasAlarmQuotes = true;             // 이제 "확인 전"이 아님
        const Core::RefreshResult result{ m_alarmBook->Apply(m_alarmQuotes) };   // 판정 + 바뀐 상태 저장
        FinderNotice::NotifyReached(m_context->m_platform, result.m_reachedAlarms);   // 저장 실패와 상관없이 알림은 항상 표시
        RefreshAlarmChoices();   // 새로 나온 품목까지
        RefreshAlarmList();      // 상태 · 현재 최저가
        if (!result.m_saveError.has_value()) return true;   // 저장했거나 바뀐 게 없음

        const std::wstring message{ FinderNotice::MakePriceSaveError(*result.m_saveError) };   // "시세는 갱신됐지만 …"
        if (isAuto) ShowAutoError(ViewCommon::SAVE_ERROR_TITLE, message);   // 자동 갱신은 같은 오류를 한 번만
        else m_context->m_notifier.ShowMessage(std::wstring{ ViewCommon::SAVE_ERROR_TITLE }, message, Core::NoticeKind::NOTICE_WARNING, nullptr);   // 직접 누른 갱신은 대화상자
        return false;   // 완료 토스트를 띄우지 않음
    }

    // 표에서 고른 품목 → 알림 입력칸 + 현재 최저가를 목표가에 미리 채움 (매물이 없으면 목표가는 그대로)
    void MarketFinderManagerBase::SelectAlarmItem(const std::string& name, std::string_view gradeName)   // 표 선택 반영
    {
        const auto found{ std::ranges::find_if(m_alarmChoices, [&name, gradeName](const Models::MarketAlarmItem& item)   // 이름 · 등급이 같은 품목
        {
            return item.m_name == name && item.m_gradeName == gradeName;   // 등급만 다른 품목과 섞이지 않게
        }) };
        if (found == m_alarmChoices.end()) return;   // 아직 조회하지 않음

        SelectAlarmChoice(*found);   // 품목
        if (const std::optional<std::int64_t> price{ GetAlarmPrice(*found) }; price.has_value()) GetMarketView()->GetAlarmCard()->SetTargetPrice(*price);   // 표에 보이는 값과 같게
    }

    // 알림 목록의 선택이 바뀔 때마다 삭제 대상 · 입력칸 · 표 · 그래프를 같은 품목으로
    void MarketFinderManagerBase::SelectAlarm(std::size_t alarmIndex)   // 알림 고르기
    {
        const std::vector<Models::MarketAlarm> alarms{ m_alarmBook->GetAlarms() };   // 표와 같은 순서
        if (alarmIndex >= alarms.size()) return;   // 경계 검사

        const Models::MarketAlarm& alarm{ alarms[alarmIndex] };   // 고른 알림
        m_selectedAlarm = alarm.GetItem();                        // 삭제 대상
        SelectAlarmChoice(alarm.GetItem());                       // 입력칸 품목
        GetMarketView()->GetAlarmCard()->SetTargetPrice(alarm.GetTargetPrice());   // 입력칸 목표가
        ShowAlarmItem(alarm.GetItem());                           // 표 · 그래프
    }

    // 알림 추가 / 목표가 변경 (같은 품목이면 목표가만 변경)
    void MarketFinderManagerBase::AddAlarm()   // [추가/변경]
    {
        MarketAlarmCard& card{ *GetMarketView()->GetAlarmCard() };       // 입력칸
        const std::optional<std::size_t> choice{ card.GetChoice() };     // 고른 품목 번호
        if (!choice.has_value() || *choice >= m_alarmChoices.size())     // 아직 고를 품목이 없음
        {
            FinderNotice::ShowNoAlarmItem(m_context->m_notifier);   // 조회 안내
            return;   // 추가하지 않음
        }
        const std::int64_t targetPrice{ card.GetTargetPrice() };   // 입력한 목표가
        if (targetPrice <= 0)                                      // 비었거나 0
        {
            FinderNotice::ShowEmptyTarget(m_context->m_notifier);   // 입력 요청
            return;   // 추가하지 않음
        }

        const Models::MarketAlarmItem item{ m_alarmChoices[*choice] };   // 목록을 다시 채워도 안전하게 복사
        try
        {
            m_alarmBook->SetAlarm(item, targetPrice, GetAlarmPrice(item));   // 저장까지
            m_selectedAlarm = item;   // 방금 추가한 알림을 선택 상태로
            FinderNotice::ShowAlarmSaved(m_context->m_notifier, MakeAlarmName(item), targetPrice);   // 완료 토스트 (알림 목록과 같은 이름)
        }
        catch (const std::exception& error)
        {
            ViewCommon::ShowSaveError(m_context->m_notifier, FinderNotice::SAVE_ERROR_TEXT, error);   // 알림은 원래대로 되돌아감
        }

        card.SetTargetPrice(targetPrice);   // 입력한 값을 콤마 형식으로 다시 표시
        RefreshAlarmList();                 // 새 알림 · 바뀐 목표가
    }

    // 선택한 알림만, 확인을 받은 뒤 삭제
    void MarketFinderManagerBase::RemoveAlarm()   // [삭제]
    {
        const std::vector<Models::MarketAlarm> alarms{ m_alarmBook->GetAlarms() };   // 이 탭의 알림
        const auto selected{ m_selectedAlarm.has_value() ? std::ranges::find(alarms, *m_selectedAlarm, &Models::MarketAlarm::GetItem) : alarms.end() };   // 고른 알림
        if (selected == alarms.end())   // 고르지 않았거나 이미 없음
        {
            FinderNotice::ShowNoAlarmSelected(m_context->m_notifier);   // 선택 요청
            return;   // 지우지 않음
        }

        const std::wstring name{ MakeAlarmName(selected->GetItem()) };   // 질문 · 토스트에 쓸 이름 (알림 목록과 같은 이름)
        FinderNotice::AskRemoveAlarm(m_context->m_notifier, name, selected->GetTargetPrice(), [this, item = selected->GetItem(), name](bool isYes)   // 예 / 아니요
        {
            if (!isYes || !GetMarketView()) return;   // 아니요 · 답하기 전에 프로그램이 닫힘

            try
            {
                m_alarmBook->RemoveAlarm(item);   // 저장까지
                m_selectedAlarm.reset();          // 고른 알림 없음
                FinderNotice::ShowAlarmRemoved(m_context->m_notifier, name);   // 완료 토스트
            }
            catch (const std::exception& error)
            {
                ViewCommon::ShowSaveError(m_context->m_notifier, FinderNotice::SAVE_ERROR_TEXT, error);   // 알림은 원래 자리로 되돌아감
            }
            RefreshAlarmChoices();   // 조회 목록에 없던 품목이면 입력칸에서도 뺌
            RefreshAlarmList();      // 목록
        });
    }

    // 품목 목록 상자: 조회한 품목(표와 같은 순서) + 조회 결과에 없는 알림 품목 (고르던 품목은 유지)
    void MarketFinderManagerBase::RefreshAlarmChoices()   // 품목 목록 다시 채우기
    {
        std::vector<Models::MarketAlarmItem> choices;   // 새 목록
        for (const Core::MarketAlarmQuote& quote : m_alarmQuotes) choices.push_back(quote.m_item);   // 조회한 품목
        for (const Models::MarketAlarm& alarm : m_alarmBook->GetAlarms())   // 걸어 둔 알림
        {
            if (!std::ranges::contains(choices, alarm.GetItem())) choices.push_back(alarm.GetItem());   // 목표가를 바꿀 수 있게
        }
        if (choices == m_alarmChoices) return;   // 그대로면 펼쳐 둔 목록을 닫지 않음

        MarketAlarmCard& card{ *GetMarketView()->GetAlarmCard() };       // 입력칸
        const std::optional<std::size_t> previous{ card.GetChoice() };   // 고르던 번호
        std::size_t selectedIndex{};                                     // 새 번호 (못 찾으면 첫 품목, 보석 탭과 같음)
        if (previous.has_value() && *previous < m_alarmChoices.size())   // 고르던 품목이 있음
        {
            const auto found{ std::ranges::find(choices, m_alarmChoices[*previous]) };   // 새 목록에서 찾기
            if (found != choices.end()) selectedIndex = static_cast<std::size_t>(std::distance(choices.begin(), found));   // 그 자리
        }

        std::vector<std::wstring> names;   // 목록 상자 글자
        for (const Models::MarketAlarmItem& item : choices) names.push_back(FinderFormat::ToWideMessage(item.m_name.c_str()));   // 거래소 이름 그대로
        m_alarmChoices = std::move(choices);   // 번호 → 품목
        card.SetChoices(std::move(names), selectedIndex);   // 비어 있으면 선택 없음
    }

    // 알림 목록: 조회 전 → 확인 전, 조회 결과에 없으면 범위 밖, 목표가 이하면 도달, 나머지는 대기
    void MarketFinderManagerBase::RefreshAlarmList()   // 알림 표 다시 채우기
    {
        std::vector<AlarmRow> rows;                 // 표에 보일 행
        std::optional<std::size_t> selectedRow;     // 고른 알림의 행
        for (const Models::MarketAlarm& alarm : m_alarmBook->GetAlarms())   // 추가한 순서
        {
            AlarmState state{ AlarmState::ALARM_WAITING };   // 대기
            if (!m_hasAlarmQuotes) state = AlarmState::ALARM_NOT_CHECKED;                      // 이번 실행에서 아직 조회 전
            else if (!FindAlarmQuote(alarm.GetItem())) state = AlarmState::ALARM_OUT_OF_RANGE;   // 조회 결과에 없는 품목
            else if (alarm.IsTriggered()) state = AlarmState::ALARM_REACHED;                   // 목표가 이하

            if (m_selectedAlarm == alarm.GetItem()) selectedRow = rows.size();   // 다시 채워도 선택 유지
            rows.push_back(AlarmRow{ MakeAlarmName(alarm.GetItem()), alarm.GetTargetPrice(), GetAlarmPrice(alarm.GetItem()), state });   // 이름 · 목표가 · 최저가 · 상태
        }
        MarketFinderViewBase* view{ GetMarketView() };     // 카드를 가진 화면
        view->ShowMarketAlarms(rows);                      // 표
        view->GetAlarmCard()->SelectAlarm(selectedRow);    // 선택
    }

    void MarketFinderManagerBase::SelectAlarmChoice(const Models::MarketAlarmItem& item)   // 입력칸 품목 바꾸기
    {
        const auto found{ std::ranges::find(m_alarmChoices, item) };   // 목록 자리
        if (found == m_alarmChoices.end()) return;                     // 목록에 없으면 그대로
        GetMarketView()->GetAlarmCard()->SelectChoice(static_cast<std::size_t>(std::distance(m_alarmChoices.begin(), found)));   // 알림 없이 바꿈
    }

    const Core::MarketAlarmQuote* MarketFinderManagerBase::FindAlarmQuote(const Models::MarketAlarmItem& item) const noexcept   // 마지막 조회에서 찾기
    {
        const auto found{ std::ranges::find(m_alarmQuotes, item, &Core::MarketAlarmQuote::m_item) };   // 탭 · 이름 · 등급이 모두 같은 품목
        return found != m_alarmQuotes.end() ? &*found : nullptr;   // 없으면 nullptr
    }

    std::optional<std::int64_t> MarketFinderManagerBase::GetAlarmPrice(const Models::MarketAlarmItem& item) const noexcept   // 현재 최저가
    {
        const Core::MarketAlarmQuote* quote{ FindAlarmQuote(item) };   // 마지막 조회
        return quote ? quote->m_price : std::nullopt;                  // 조회 전 · 매물 없음이면 nullopt
    }
}
