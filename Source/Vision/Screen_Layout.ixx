export module LostArkMultiTool.Vision.ScreenLayout;  // 화면 배치(레이아웃) 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기

// 화면 인식 사용자 폴더 위치 (사용자 데이터 폴더\Vision)
// - 1부 화면 배치(창고 · 상단바 · 낙원 UI · 툴팁) 저장 · 불러오기는 그 인식기를 없애 안 쓰게 돼서 지우고, 폴더 위치만 남김 (게임 화면 저장 --capture-game이 씀)
export namespace LostArkMultiTool::Vision  // 화면 인식 네임스페이스 내보내기 시작
{
    // 화면 인식 폴더 도우미 (상태 없음, 정적 함수만)
    class ScreenLayoutStore
    {
    public:
        ScreenLayoutStore() = delete;   // 만들지 않음 (정적 함수만 씀)

        [[nodiscard]] static std::filesystem::path GetTemplateFolder();   // 템플릿 폴더 (사용자 데이터 폴더\Vision)
    };
}
