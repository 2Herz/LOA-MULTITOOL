export module LostArkMultiTool.Views.DX11COM;

import std;

// DirectX 구현 파일(DX11_Renderer · DX11_Text_Layout)이 함께 쓰는 COM 도우미 (DX11_Renderer.cpp에서 옮김, 동작은 그대로)
// Windows 헤더 없이 쓸 수 있게 HRESULT는 같은 형식인 long으로 받음 → Windows 타입은 구현 파일 안에만 둠
export namespace LostArkMultiTool::Views
{
    // COM 객체 전용 스마트 포인터 (소멸 시 Release 자동 호출 → 해제 누락 없음, 이동만 허용)
    // WRL ComPtr 대신 직접 구현: <wrl/client.h>는 C++ 표준 헤더(<new>)를 끌어와 import std와 같은 파일에서 섞이면 안 되기 때문
    template <typename T>
    class COMPtr
    {
    public:
        COMPtr() noexcept = default;

        ~COMPtr()
        {
            Reset();
        }

        COMPtr(const COMPtr&) = delete;
        COMPtr& operator=(const COMPtr&) = delete;

        COMPtr(COMPtr&& other) noexcept
            : m_pointer{ std::exchange(other.m_pointer, nullptr) }
        {}

        COMPtr& operator=(COMPtr&& other) noexcept
        {
            if (this != &other)
            {
                Reset();
                m_pointer = std::exchange(other.m_pointer, nullptr);
            }
            return *this;
        }

        [[nodiscard]] T* Get() const noexcept
        {
            return m_pointer;
        }

        [[nodiscard]] T* operator->() const noexcept
        {
            return m_pointer;
        }

        [[nodiscard]] explicit operator bool() const noexcept
        {
            return m_pointer != nullptr;
        }

        // DirectX 함수의 출력 매개변수용 주소 (갖고 있던 객체는 먼저 놓아줌)
        [[nodiscard]] T** ReleaseAndGetAddressOf() noexcept
        {
            Reset();
            return &m_pointer;
        }

        void Reset() noexcept
        {
            if (m_pointer != nullptr)
            {
                m_pointer->Release();
                m_pointer = nullptr;
            }
        }

    private:
        T* m_pointer{ nullptr };
    };

    // 실패한 DirectX 호출을 예외로 (어떤 단계에서 실패했는지 + HRESULT 값)
    void ThrowIfFailed(long result, std::string_view stepName);
}
