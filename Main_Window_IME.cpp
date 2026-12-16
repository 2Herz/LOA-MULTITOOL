module;

#define NOMINMAX                  // min · max 매크로를 막음 (std::min · std::max와 충돌 방지)
#define WIN32_LEAN_AND_MEAN       // 잘 쓰지 않는 Windows 헤더는 빼고 읽음
#include <Windows.h>              // HWND · POINT · RECT
#include <imm.h>                  // 한글 입력기(IME) 조합 · 위치

#pragma comment(lib, "imm32.lib")   // Imm* 함수

module LostArkMultiTool.Views.MainWindowIME;

import std;
import LostArkMultiTool.Core.Input;

namespace LostArkMultiTool::Views::MainWindowIME
{
    namespace
    {
        // 창의 IME 상태 (IME를 꺼 둔 상태면 비어 있음)
        class IMEContext
        {
        public:
            explicit IMEContext(HWND window) noexcept
                : m_window{ window }
                , m_context{ ::ImmGetContext(window) }
            {}

            ~IMEContext()
            {
                if (m_context != nullptr) ::ImmReleaseContext(m_window, m_context);
            }

            IMEContext(const IMEContext&) = delete;
            IMEContext& operator=(const IMEContext&) = delete;

            [[nodiscard]] HIMC Get() const noexcept
            {
                return m_context;
            }

            [[nodiscard]] explicit operator bool() const noexcept
            {
                return m_context != nullptr;
            }

        private:
            HWND m_window{};
            HIMC m_context{};
        };

        // IME 조합 문자열 읽기 (GCS_RESULTSTR = 확정된 글자, GCS_COMPSTR = 조합 중인 글자)
        std::wstring ReadCompositionString(HIMC context, DWORD kind)
        {
            const LONG byteCount{ ::ImmGetCompositionStringW(context, kind, nullptr, 0) };
            if (byteCount <= 0) return {};

            std::wstring text(static_cast<std::size_t>(byteCount) / sizeof(wchar_t), L'\0');
            ::ImmGetCompositionStringW(context, kind, text.data(), static_cast<DWORD>(byteCount));
            return text;
        }
    }

    void Associate(void* window, bool isEnabled)
    {
        // 기본 IME 연결 · 해제 (다시 켜도 한/영 상태는 그대로 유지됨)
        ::ImmAssociateContextEx(static_cast<HWND>(window), nullptr, isEnabled ? IACE_DEFAULT : 0);
    }

    void SetPosition(void* window, long left, long top, long right, long bottom)
    {
        const IMEContext context{ static_cast<HWND>(window) };   // 메인 창 IME 상태
        if (!context) return;

        COMPOSITIONFORM composition{};
        composition.dwStyle = CFS_FORCE_POSITION;
        composition.ptCurrentPos = POINT{ left, top };
        ::ImmSetCompositionWindow(context.Get(), &composition);

        // 한자 변환 후보 창은 커서 아래에 (커서 영역은 가리지 않게)
        CANDIDATEFORM candidate{};
        candidate.dwIndex = 0;
        candidate.dwStyle = CFS_EXCLUDE;
        candidate.ptCurrentPos = POINT{ left, bottom };
        candidate.rcArea = RECT{ left, top, right, bottom };
        ::ImmSetCandidateWindow(context.Get(), &candidate);
    }

    void CancelComposition(void* window)
    {
        const IMEContext context{ static_cast<HWND>(window) };   // 메인 창 IME 상태
        if (context) ::ImmNotifyIME(context.Get(), NI_COMPOSITIONSTR, CPS_CANCEL, 0);
    }

    // 한글 조합: 확정된 글자 → TextInputEvent, 조합 중인 글자 → CompositionEvent
    // (다음 글자를 치기 시작하면 "확정 + 새 조합"이 메시지 하나로 함께 옴 → 확정을 먼저 보냄)
    void ReadComposition(void* window, std::intptr_t flags, const std::function<void(const Core::InputEvent&)>& emit)
    {
        const IMEContext context{ static_cast<HWND>(window) };   // 메인 창 IME 상태
        if (!context) return;

        const bool hasResult{ (flags & GCS_RESULTSTR) != 0 };
        const bool hasComposition{ (flags & GCS_COMPSTR) != 0 };

        if (hasResult)
        {
            std::wstring result{ ReadCompositionString(context.Get(), GCS_RESULTSTR) };
            if (!result.empty()) emit(Core::TextInputEvent{ std::move(result) });
        }

        if (hasComposition)
        {
            emit(Core::CompositionEvent{ ReadCompositionString(context.Get(), GCS_COMPSTR) });
        }
        else if (!hasResult)
        {
            emit(Core::CompositionEvent{});   // 둘 다 없으면 조합 취소
        }
    }
}
