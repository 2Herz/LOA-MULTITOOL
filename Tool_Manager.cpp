module LostArkMultiTool.Core.ToolManager;

import std;

namespace LostArkMultiTool::Core
{
    ToolManager::~ToolManager() = default;

    std::optional<std::wstring> ToolManager::GetBackgroundStatus() const
    {
        return std::nullopt;   // 기본: 백그라운드 작업 없음
    }

    void ToolManager::OnAPIKeyChanged()
    {}

    void ToolManager::UpdateBackground(double deltaSeconds)   // 보고 있지 않은 탭의 갱신
    {
        Update(deltaSeconds);   // 기본: 보는 탭과 똑같이 갱신 (지금 동작 그대로)
    }
}