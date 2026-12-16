module;

#define NOMINMAX                  // min · max 매크로를 막음 (std::min · std::max와 충돌 방지)
#define WIN32_LEAN_AND_MEAN       // 잘 쓰지 않는 Windows 헤더는 빼고 읽음
#include <Windows.h>              // OpenClipboard · GlobalAlloc · GlobalLock

module LostArkMultiTool.Views.MainWindowClipboard;

import std;

namespace LostArkMultiTool::Views::MainWindowClipboard
{
    namespace
    {
        // ===== RAII 도우미 (얻은 자원은 범위를 벗어나면 자동으로 돌려줌) =====

        // 클립보드 열기 · 닫기
        class ClipboardSession
        {
        public:
            explicit ClipboardSession(HWND window) noexcept
                : m_isOpen{ ::OpenClipboard(window) != FALSE }
            {}

            ~ClipboardSession()
            {
                if (m_isOpen) ::CloseClipboard();
            }

            ClipboardSession(const ClipboardSession&) = delete;
            ClipboardSession& operator=(const ClipboardSession&) = delete;

            [[nodiscard]] bool IsOpen() const noexcept
            {
                return m_isOpen;
            }

        private:
            bool m_isOpen{};
        };

        // 전역 메모리 잠금 (GlobalLock · GlobalUnlock)
        class GlobalLockGuard
        {
        public:
            explicit GlobalLockGuard(HGLOBAL memory) noexcept
                : m_memory{ memory }
                , m_data{ memory != nullptr ? ::GlobalLock(memory) : nullptr }
            {}

            ~GlobalLockGuard()
            {
                if (m_data != nullptr) ::GlobalUnlock(m_memory);
            }

            GlobalLockGuard(const GlobalLockGuard&) = delete;
            GlobalLockGuard& operator=(const GlobalLockGuard&) = delete;

            [[nodiscard]] void* Get() const noexcept
            {
                return m_data;
            }

        private:
            HGLOBAL m_memory{};
            void* m_data{};
        };

        // 클립보드에 넘길 전역 메모리 (넘기기 전에 실패하면 자동 해제, 넘기면 시스템이 소유)
        class GlobalMemory
        {
        public:
            explicit GlobalMemory(std::size_t byteCount) noexcept
                : m_memory{ ::GlobalAlloc(GMEM_MOVEABLE, byteCount) }
            {}

            ~GlobalMemory()
            {
                if (m_memory != nullptr) ::GlobalFree(m_memory);
            }

            GlobalMemory(const GlobalMemory&) = delete;
            GlobalMemory& operator=(const GlobalMemory&) = delete;

            [[nodiscard]] HGLOBAL Get() const noexcept
            {
                return m_memory;
            }

            void Release() noexcept
            {
                m_memory = nullptr;
            }

        private:
            HGLOBAL m_memory{};
        };
    }

    std::wstring GetText(void* window)
    {
        const ClipboardSession session{ static_cast<HWND>(window) };   // 메인 창 핸들로 클립보드 열기
        if (!session.IsOpen()) return {};

        const HANDLE data{ ::GetClipboardData(CF_UNICODETEXT) };
        if (data == nullptr) return {};

        const GlobalLockGuard lock{ data };
        const auto* text{ static_cast<const wchar_t*>(lock.Get()) };
        if (text == nullptr) return {};

        // 메모리 크기 안에서만 읽음 (끝에 0이 없는 잘못된 데이터라도 넘쳐 읽지 않게 → 경계 검사)
        const std::wstring_view raw{ text, ::GlobalSize(data) / sizeof(wchar_t) };
        return std::wstring{ raw.substr(0, raw.find(L'\0')) };
    }

    bool SetText(void* window, std::wstring_view text)
    {
        const ClipboardSession session{ static_cast<HWND>(window) };   // 메인 창 핸들로 클립보드 열기
        if (!session.IsOpen() || !::EmptyClipboard()) return false;

        GlobalMemory memory{ (text.size() + 1) * sizeof(wchar_t) };   // + 1: 끝의 0
        if (memory.Get() == nullptr) return false;

        {
            const GlobalLockGuard lock{ memory.Get() };
            auto* destination{ static_cast<wchar_t*>(lock.Get()) };
            if (destination == nullptr) return false;

            std::ranges::copy(text, destination);
            destination[text.size()] = L'\0';
        }

        if (::SetClipboardData(CF_UNICODETEXT, memory.Get()) == nullptr) return false;
        memory.Release();   // 성공하면 메모리는 클립보드(시스템)가 소유
        return true;
    }
}
