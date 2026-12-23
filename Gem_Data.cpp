module LostArkMultiTool.Models.GemData;

import std;
import LostArkMultiTool.Models.GemCatalog;
import LostArkMultiTool.Models.PriceAlarm;
import LostArkMultiTool.Models.RefreshSettings;

namespace LostArkMultiTool::Models
{
    std::vector<PriceAlarm>& GemData::GetAlarms() noexcept
    {
        return m_alarms;
    }

    const std::vector<PriceAlarm>& GemData::GetAlarms() const noexcept
    {
        return m_alarms;
    }

    std::map<std::string, std::int64_t>& GemData::GetLastPrices() noexcept
    {
        return m_lastPrices;
    }

    const std::map<std::string, std::int64_t>& GemData::GetLastPrices() const noexcept
    {
        return m_lastPrices;
    }

    std::map<std::string, std::map<std::string, std::int64_t>>& GemData::GetHistory() noexcept
    {
        return m_history;
    }

    const std::map<std::string, std::map<std::string, std::int64_t>>& GemData::GetHistory() const noexcept
    {
        return m_history;
    }

    const RefreshSettings& GemData::GetSettings() const noexcept
    {
        return m_settings;
    }

    void GemData::SetSettings(const RefreshSettings& settings) noexcept
    {
        m_settings = settings;
    }

    void GemData::Normalize()
    {
        m_settings.Normalize();

        // 이름이 빠진 잘못된 알림 제거
        std::erase_if(m_alarms, [](const PriceAlarm& alarm) { return alarm.GetGem().m_typeName.empty(); });

        // 같은 보석에 알림이 여러 개면 첫 번째만 남김 (보석 하나당 알림 하나 규칙)
        std::set<std::string> seenKeys;
        std::erase_if(m_alarms, [&seenKeys](const PriceAlarm& alarm) { return !seenKeys.insert(alarm.GetGemKey()).second; });
    }

    bool GemData::Prune(std::string_view oldestKeptKey)
    {
        bool isChanged{};

        // 조회 대상 보석만 보관 기간이 지난 날짜를 지움
        // 조회 대상이 아닌 보석(1부 겁화 · 작열 등)의 기록 · 마지막 가격은 화면에 안 보일 뿐 지우지 않고 불러온 그대로 다시 저장
        // (2부 전환 때 사용자 기록을 지우지 않기로 함 → 1부 재료 키를 남겨 둔 LEGACY_MAT_KEYS와 같은 방식)
        for (auto& entry : m_history)   // 보석 키마다
        {
            if (!GemCatalog::IsTrackedKey(entry.first)) continue;   // 조회 대상이 아닌 보석은 그대로 둠
            isChanged |= std::erase_if(entry.second, [oldestKeptKey](const auto& day) { return day.first < oldestKeptKey; }) > 0;   // 오래된 날짜만 지움
        }
        return isChanged;   // 바뀐 게 있으면 true
    }
}