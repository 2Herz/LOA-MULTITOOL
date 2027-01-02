export module LostArkMultiTool.Core.SingleInstance;

import std;

// 프로그램이 두 개 켜지는 것을 막음 (두 프로그램이 같은 저장 파일을 쓰면 나중에 저장한 쪽이 앞의 내용을 덮어씀)
// 같은 저장 폴더를 쓰는 프로그램끼리만 겹침으로 봄 → 이름에 저장 폴더 요약 값을 넣음
// 두 번째로 켠 프로그램은 먼저 켜진 쪽에 "창을 보여 줘" 신호를 보내고 끝남
export namespace LostArkMultiTool::Core
{
    class SingleInstance final
    {
    public:
        // scope: 겹침을 가를 글자 (보통 저장 폴더 경로, 대소문자는 구분하지 않음)
        explicit SingleInstance(std::wstring_view scope);
        ~SingleInstance();

        SingleInstance(const SingleInstance&) = delete;              // 핸들을 하나만 소유
        SingleInstance& operator=(const SingleInstance&) = delete;   // 복사 대입도 막음

        // 이 프로그램이 첫 번째인지 확인 (이미 켜져 있으면 그쪽 창을 띄우게 하고 waitTime까지 기다림)
        // 기다리는 동안 먼저 켜진 쪽이 끝나면(업데이트 · 종료 직후) 자리를 이어받아 true, 계속 켜져 있으면 false
        [[nodiscard]] bool Acquire(std::chrono::milliseconds waitTime);

        // 다른 프로그램이 "창을 보여 줘" 신호를 보냈는지 (한 번 확인하면 지워짐, 기다리지 않음)
        [[nodiscard]] bool TakeShowRequest() const noexcept;

    private:
        struct Impl;                       // Windows 핸들을 숨김 (모듈 밖으로 Windows.h가 새지 않게)
        std::unique_ptr<Impl> m_impl;      // 구현
    };
}
