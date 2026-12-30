module LostArkMultiTool.Views.DX11COM;

import std;

namespace LostArkMultiTool::Views
{
    namespace
    {
        constexpr long SUCCESS_RESULT{ 0 };   // S_OK (이보다 작으면 실패)
    }

    // 실패한 DirectX 호출을 예외로 (어떤 단계에서 실패했는지 + HRESULT 값)
    void ThrowIfFailed(long result, std::string_view stepName)
    {
        if (result >= SUCCESS_RESULT) return;   // SUCCEEDED와 같은 조건 (0 이상 = 성공)

        const auto code{ static_cast<unsigned long>(result) };
        throw std::runtime_error{ std::vformat("{} 실패 (HRESULT 0x{:08X})", std::make_format_args(stepName, code)) };
    }
}
