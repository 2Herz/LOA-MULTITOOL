module LostArkMultiTool.Vision.ScreenLayout;  // 화면 배치 모듈 구현

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.APPConstants;  // 경로 상수 가져오기

namespace LostArkMultiTool::Vision  // 화면 인식 네임스페이스 시작
{
    std::filesystem::path ScreenLayoutStore::GetTemplateFolder()
    {
        return Core::APPConstants::GetUserDataFilePath(Core::APPConstants::VISION_TEMPLATE_FOLDER_NAME);   // 사용자 데이터 폴더\Vision
    }
}
