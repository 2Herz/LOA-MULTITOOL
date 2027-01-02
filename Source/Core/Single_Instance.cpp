module;

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <sddl.h>   // 권한 글자 → 보안 설명자

module LostArkMultiTool.Core.SingleInstance;

import std;

namespace LostArkMultiTool::Core
{
    namespace
    {
        constexpr std::wstring_view MUTEX_NAME_PREFIX{ L"Local\\LostArkMultiTool.Running." };   // 실행 중 표시 이름 (로그인한 사용자 안에서만)
        constexpr std::wstring_view EVENT_NAME_PREFIX{ L"Local\\LostArkMultiTool.Show." };      // 창 보이기 신호 이름
        constexpr const wchar_t* SHARED_ACCESS{ L"D:(A;;GA;;;IU)" };   // 로그인한 사용자 누구나 (관리자 권한으로 켠 쪽과 일반 권한으로 켠 쪽이 서로 알아보게)
        constexpr DWORD NO_WAIT_MS{};                                 // 기다리지 않고 확인만

        // 핸들 자동 닫기 (RAII)
        struct HandleCloser
        {
            using pointer = HANDLE;                                   // unique_ptr이 다룰 형식
            void operator()(HANDLE handle) const noexcept { ::CloseHandle(handle); }   // 닫기
        };
        using UniqueHandle = std::unique_ptr<HANDLE, HandleCloser>;   // 핸들 하나 소유

        // LocalFree로 놓는 메모리 (RAII)
        struct LocalMemoryCloser
        {
            void operator()(void* memory) const noexcept { ::LocalFree(memory); }   // 놓기
        };

        // 저장 폴더 경로 → 이름에 넣을 짧은 글자 (경로의 \\는 이름에 쓸 수 없어서 요약 값으로 바꿈)
        [[nodiscard]] std::wstring MakeScopeKey(std::wstring_view scope)
        {
            std::wstring lowered{ scope };                            // 바꿀 복사본
            if (!lowered.empty()) ::CharLowerBuffW(lowered.data(), static_cast<DWORD>(lowered.size()));   // Windows 경로는 대소문자를 구분하지 않음
            return std::format(L"{:016x}", std::hash<std::wstring>{}(lowered));   // 16진수 16글자
        }
    }

    struct SingleInstance::Impl
    {
        UniqueHandle m_mutex;       // 실행 중 표시
        UniqueHandle m_showEvent;   // 창 보이기 신호 (자동 재설정: 한 번 확인하면 꺼짐)
        bool m_isOwner{};           // 실행 중 표시를 이 프로그램이 가졌는지
        bool m_isDenied{};          // 표시는 있는데 열 권한이 없음 (= 다른 권한으로 이미 켜져 있음)
    };

    SingleInstance::SingleInstance(std::wstring_view scope)
        : m_impl{ std::make_unique<Impl>() }
    {
        const std::wstring key{ MakeScopeKey(scope) };                // 저장 폴더마다 다른 이름
        PSECURITY_DESCRIPTOR descriptor{};                            // 만들 표시의 권한
        ::ConvertStringSecurityDescriptorToSecurityDescriptorW(SHARED_ACCESS, SDDL_REVISION_1, &descriptor, nullptr);   // 실패하면 nullptr = 기본 권한
        const std::unique_ptr<void, LocalMemoryCloser> descriptorOwner{ descriptor };   // 함수가 끝나면 놓음
        SECURITY_ATTRIBUTES access{ static_cast<DWORD>(sizeof(SECURITY_ATTRIBUTES)), descriptor, FALSE };               // 핸들은 물려주지 않음

        m_impl->m_mutex.reset(::CreateMutexW(&access, FALSE, (std::wstring{ MUTEX_NAME_PREFIX } + key).c_str()));                // 이미 있으면 그것을 엶
        m_impl->m_isDenied = !m_impl->m_mutex && ::GetLastError() == ERROR_ACCESS_DENIED;                                        // 있지만 열 수 없음
        m_impl->m_showEvent.reset(::CreateEventW(&access, FALSE, FALSE, (std::wstring{ EVENT_NAME_PREFIX } + key).c_str()));     // 신호도 같은 방식
    }

    SingleInstance::~SingleInstance()
    {
        if (m_impl->m_isOwner) ::ReleaseMutex(m_impl->m_mutex.get());   // 다음 프로그램이 바로 켜질 수 있게 (핸들은 자동으로 닫힘)
    }

    bool SingleInstance::Acquire(std::chrono::milliseconds waitTime)
    {
        if (m_impl->m_isDenied) return false;                         // 다른 권한으로 이미 켜져 있음
        if (m_impl->m_isOwner || !m_impl->m_mutex) return true;       // 이미 첫 번째 · 표시를 만들 수 없으면 실행은 막지 않음

        DWORD waited{ ::WaitForSingleObject(m_impl->m_mutex.get(), NO_WAIT_MS) };   // 바로 가질 수 있는지
        if (waited == WAIT_TIMEOUT)                                   // 다른 프로그램이 켜져 있음
        {
            ::AllowSetForegroundWindow(ASFW_ANY);                     // 먼저 켜진 쪽이 창을 맨 앞으로 가져올 수 있게 허락
            if (m_impl->m_showEvent) ::SetEvent(m_impl->m_showEvent.get());   // 창을 보여 달라는 신호
            waited = ::WaitForSingleObject(m_impl->m_mutex.get(), static_cast<DWORD>(std::max<std::int64_t>(waitTime.count(), 0)));   // 끝나는 중이면 이어받음
            if (waited != WAIT_TIMEOUT && m_impl->m_showEvent) ::ResetEvent(m_impl->m_showEvent.get());   // 이어받았으면 내가 보낸 신호는 지움
        }
        m_impl->m_isOwner = waited == WAIT_OBJECT_0 || waited == WAIT_ABANDONED;   // 비정상 종료로 버려진 표시도 이어받음
        return m_impl->m_isOwner || waited == WAIT_FAILED;            // 확인 자체가 실패하면 실행은 막지 않음
    }

    bool SingleInstance::TakeShowRequest() const noexcept
    {
        return m_impl->m_isOwner && m_impl->m_showEvent != nullptr
            && ::WaitForSingleObject(m_impl->m_showEvent.get(), NO_WAIT_MS) == WAIT_OBJECT_0;   // 신호가 와 있으면 꺼내고 true
    }
}
