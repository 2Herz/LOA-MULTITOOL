module LostArkMultiTool.Models.MarketAlarm;

import std;   // std::llround · std::optional

namespace LostArkMultiTool::Models
{
    MarketAlarm::MarketAlarm(MarketAlarmItem item, std::int64_t targetPrice)   // 대기 상태로 만듦
        : m_item{ std::move(item) }        // 품목
        , m_targetPrice{ targetPrice }     // 목표가
    {
    }

    const MarketAlarmItem& MarketAlarm::GetItem() const noexcept   // 알림을 건 품목
    {
        return m_item;   // 탭 · 이름 · 등급
    }

    std::int64_t MarketAlarm::GetTargetPrice() const noexcept   // 목표가
    {
        return m_targetPrice;   // 골드
    }

    bool MarketAlarm::IsTriggered() const noexcept   // 목표가 이하인지
    {
        return m_isTriggered;   // 마지막 판정 결과
    }

    void MarketAlarm::SetTriggered(bool isTriggered) noexcept   // 저장된 상태 되살리기
    {
        m_isTriggered = isTriggered;   // 화면 표시용 값만 바꿈
    }

    bool MarketAlarm::IsNotified() const noexcept   // 이번 실행에서 알렸는지
    {
        return m_isNotified;   // 저장하지 않는 값
    }

    void MarketAlarm::ChangeTarget(std::int64_t targetPrice, const std::optional<std::int64_t>& price) noexcept   // 목표가 변경
    {
        m_targetPrice = targetPrice;              // 새 목표가
        m_isTriggered = false;                    // 상태를 처음으로
        m_isNotified = false;                     // 알림도 처음으로
        static_cast<void>(Evaluate(price));       // 이미 목표가 이하라면 표시만 (사용자가 방금 건 알림이라 알리지 않음)
    }

    bool MarketAlarm::Evaluate(const std::optional<std::int64_t>& price) noexcept   // 새 시세로 판정
    {
        if (!price.has_value())   // 매물 없음 · 시세 없음
        {
            m_isTriggered = false;   // 도달로 보지 않음 (알림 기록은 그대로 → 같은 값으로 돌아와도 다시 알리지 않음)
            return false;            // 알리지 않음
        }

        m_isTriggered = *price <= m_targetPrice;   // 목표가와 같아도 도달
        if (!m_isTriggered)                        // 목표가보다 비쌈
        {
            m_isNotified = false;   // 다시 내려오면 또 알리게
            return false;           // 알리지 않음
        }

        if (m_isNotified) return false;   // 이미 알림
        m_isNotified = true;              // 이번 실행에서 알림
        return true;                      // 지금 알려야 함
    }

    std::optional<std::int64_t> ToAlarmPrice(double currentMinPrice) noexcept   // 거래소 최저가 → 정수 골드
    {
        if (!(currentMinPrice > 0.0)) return std::nullopt;               // 매물 없음 (숫자가 아닌 값도 여기서 걸러짐)
        const std::int64_t price{ std::llround(currentMinPrice) };       // 화면에 보이는 값과 같게 반올림
        return price > 0 ? std::optional<std::int64_t>{ price } : std::nullopt;   // 반올림해 0이 되면 시세 없음
    }
}
