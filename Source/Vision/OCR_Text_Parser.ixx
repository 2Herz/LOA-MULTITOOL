export module LostArkMultiTool.Vision.OCRTextParser;  // OCR 글자 해석 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기

// OCR이 읽은 글자 비교 도우미 (상태 없는 함수 모음)
// - OCR은 한 글자를 비슷한 글자로 잘못 읽기도 함 → 이름 · 글자는 띄어쓰기를 지우고 편집 거리로 맞춤
export namespace LostArkMultiTool::Vision::OCRTextParser  // OCR 해석 네임스페이스 내보내기 시작
{
    [[nodiscard]] std::wstring Compact(std::wstring_view text);                                 // 띄어쓰기 · 탭 지우기 (비교용)
    [[nodiscard]] std::size_t FindDistance(std::wstring_view pattern, std::wstring_view text);  // text 안 어딘가와 pattern의 가장 작은 편집 거리 (앞뒤 글자는 무시)
}
