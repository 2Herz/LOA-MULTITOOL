export module LostArkMultiTool.Views.MainWindowIME;

import std;
import LostArkMultiTool.Core.Input;

// 메인 창 한글 입력기(IME) 처리: 켜기 · 끄기 · 조합 창 위치 · 조합 취소 · 조합 글자 읽기 (Main_Window.cpp에서 옮김, 동작은 그대로)
// 창 핸들은 void*(HWND)로 받음 → Windows 타입은 구현 파일 안에만 둠
export namespace LostArkMultiTool::Views::MainWindowIME
{
    // 기본 IME 연결 · 해제 (다시 켜도 한/영 상태는 그대로 유지됨)
    void Associate(void* window, bool isEnabled);

    // 조합 창 · 한자 후보 창 위치 (실제 픽셀, 커서 영역은 가리지 않게)
    void SetPosition(void* window, long left, long top, long right, long bottom);

    // 조합 중인 글자 취소
    void CancelComposition(void* window);

    // 한글 조합: 확정된 글자 → TextInputEvent, 조합 중인 글자 → CompositionEvent 순서로 emit에 넘김
    void ReadComposition(void* window, std::intptr_t flags, const std::function<void(const Core::InputEvent&)>& emit);
}
