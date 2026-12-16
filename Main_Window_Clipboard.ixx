export module LostArkMultiTool.Views.MainWindowClipboard;

import std;

// 메인 창 클립보드 읽기 · 쓰기 (Main_Window.cpp에서 옮김, 동작은 그대로)
// 창 핸들은 void*(HWND)로 받음 → Windows 타입은 구현 파일 안에만 둠
export namespace LostArkMultiTool::Views::MainWindowClipboard
{
    // 클립보드 글자 읽기 (열 수 없거나 글자가 없으면 빈 문자열)
    [[nodiscard]] std::wstring GetText(void* window);

    // 클립보드에 글자 쓰기 (성공하면 true, 메모리는 시스템이 소유)
    bool SetText(void* window, std::wstring_view text);
}
