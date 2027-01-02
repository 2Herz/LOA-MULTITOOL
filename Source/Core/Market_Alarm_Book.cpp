module LostArkMultiTool.Core.MarketAlarmBook;

import std;                                            // std::ranges · std::span
import LostArkMultiTool.Core.GemPriceService;          // RefreshResult · ReachedAlarm
import LostArkMultiTool.Core.MarketAlarmRepository;    // 알림 저장소
import LostArkMultiTool.Models.MarketAlarm;            // 거래소 품목 알림

namespace LostArkMultiTool::Core
{
    MarketAlarmBook::MarketAlarmBook(Models::MarketAlarmTab tab, MarketAlarmRepository& repository) noexcept   // 맡을 탭 · 저장소
        : m_tab{ tab }                 // 맡은 탭
        , m_repository{ repository }   // 함께 쓰는 저장소
    {
    }

    std::vector<Models::MarketAlarm> MarketAlarmBook::GetAlarms() const   // 이 탭의 알림만
    {
        std::vector<Models::MarketAlarm> alarms;   // 결과
        for (const Models::MarketAlarm& alarm : std::as_const(m_repository).GetAlarms())   // 모든 탭의 알림
        {
            if (alarm.GetItem().m_tab == m_tab) alarms.push_back(alarm);   // 다른 탭은 건너뜀
        }
        return alarms;   // 추가한 순서 그대로
    }

    RefreshResult MarketAlarmBook::Apply(std::span<const MarketAlarmQuote> quotes)   // 새 시세로 판정
    {
        RefreshResult result;   // 도달한 알림 · 저장 실패 문구
        bool isChanged{};       // 저장할 상태가 바뀌었는지
        for (Models::MarketAlarm& alarm : m_repository.GetAlarms())   // 알림마다
        {
            if (alarm.GetItem().m_tab != m_tab) continue;   // 다른 탭의 알림은 그 탭이 판정
            const auto quote{ std::ranges::find(quotes, alarm.GetItem(), &MarketAlarmQuote::m_item) };   // 이 품목의 시세
            const std::optional<std::int64_t> price{ quote != quotes.end() ? quote->m_price : std::nullopt };   // 목록에 없으면 시세 없음
            const bool wasTriggered{ alarm.IsTriggered() };   // 판정 전 상태
            if (alarm.Evaluate(price))   // 지금 알려야 함 (시세가 있을 때만 true)
            {
                result.m_reachedAlarms.push_back(ReachedAlarm{ alarm.GetItem().m_name, price.value_or(0), alarm.GetTargetPrice() });   // 풍선 글자용
            }
            if (wasTriggered != alarm.IsTriggered()) isChanged = true;   // 상태가 바뀜
        }

        if (!isChanged) return result;   // 저장할 변경이 있을 때만 파일에 씀
        try
        {
            m_repository.Save();   // 바뀐 상태 저장
        }
        catch (const std::exception& error)
        {
            result.m_saveError = error.what();   // 저장 실패는 "시세 갱신 실패"와 구분해서 전달 (알림은 그대로 표시)
        }
        return result;   // 도달한 알림 + 저장 결과
    }

    void MarketAlarmBook::SetAlarm(const Models::MarketAlarmItem& item, std::int64_t targetPrice, const std::optional<std::int64_t>& price)   // 추가 · 변경
    {
        std::vector<Models::MarketAlarm>& alarms{ m_repository.GetAlarms() };   // 모든 탭의 알림
        const auto existing{ std::ranges::find(alarms, item, &Models::MarketAlarm::GetItem) };   // 같은 품목의 알림
        const bool isNew{ existing == alarms.end() };   // 새로 추가하는지
        const std::optional<Models::MarketAlarm> previous{ isNew ? std::nullopt : std::optional<Models::MarketAlarm>{ *existing } };   // 되돌리기용 복사본
        const auto index{ static_cast<std::size_t>(std::distance(alarms.begin(), existing)) };   // 자리 번호 (추가하면 맨 뒤)

        if (isNew) alarms.emplace_back(item, targetPrice);   // 맨 뒤에 추가
        alarms[index].ChangeTarget(targetPrice, price);      // 목표가 · 상태 (번호로 다시 찾으므로 추가 뒤에도 안전)

        try
        {
            m_repository.Save();   // 바로 저장
        }
        catch (...)
        {
            // 저장에 실패하면 화면과 파일이 어긋나지 않게 메모리 상태를 원래대로
            if (isNew) alarms.pop_back();        // 추가 취소
            else alarms[index] = *previous;      // 이전 목표가로
            throw;                               // 원인은 부른 쪽이 안내
        }
    }

    void MarketAlarmBook::RemoveAlarm(const Models::MarketAlarmItem& item)   // 삭제
    {
        std::vector<Models::MarketAlarm>& alarms{ m_repository.GetAlarms() };   // 모든 탭의 알림
        const auto found{ std::ranges::find(alarms, item, &Models::MarketAlarm::GetItem) };   // 지울 알림
        if (found == alarms.end()) return;   // 이미 없음

        const auto index{ std::distance(alarms.begin(), found) };   // 원래 위치
        Models::MarketAlarm removed{ std::move(*found) };           // 되돌리기용
        alarms.erase(found);                                        // 목록에서 뺌

        try
        {
            m_repository.Save();   // 바로 저장
        }
        catch (...)
        {
            alarms.insert(alarms.begin() + index, std::move(removed));   // 원래 위치에 되돌림
            throw;                                                       // 원인은 부른 쪽이 안내
        }
    }
}
