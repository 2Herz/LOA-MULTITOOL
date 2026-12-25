export module LostArkMultiTool.Services.JSONFileStore;

import std;
import LostArkMultiTool.Services.JSONValue;

export namespace LostArkMultiTool::Services
{
    // 저장 파일 읽기 결과
    struct JSONLoadResult
    {
        std::optional<std::string> m_warning;   // 손상 복구 · 이전 기록 가져오기 안내 문구 (문제가 없었으면 nullopt)
        bool m_isImported{};                    // 저장 파일이 없어서 이전 위치 · 다른 프로그램의 파일을 가져옴 → 받는 쪽이 새 위치에 저장할 것
    };

    // 저장 파일 형식 번호 (최상위 객체의 "DataVersion")
    // 규칙: 번호가 없는 예전 파일은 지금과 똑같이 읽음 · 저장할 때 이 프로그램이 쓰는 번호를 적음
    //       더 높은 번호(나중 버전이 만든 파일)는 아는 값만 읽고, 처음 덮어쓰기 전에 원본을 "파일이름.v번호_시각"으로 보관
    inline constexpr int NO_FORMAT_VERSION{ 0 };        // 번호를 쓰지 않음 (원본 C# 프로그램과 같은 이름 · 형식을 쓰는 파일)
    inline constexpr int DEFAULT_FORMAT_VERSION{ 1 };   // 처음 붙이는 번호 (형식을 바꾸면 그 저장소가 더 큰 번호를 넘김)

    // 툴별 저장 파일 하나를 안전하게 읽고 쓰는 도우미 (툴마다 이 객체를 하나씩 가짐)
    // - 위치: 사용자 데이터 폴더 (%LOCALAPPDATA%\LostArkMultiTool) → exe 위치가 바뀌거나 쓰기 권한이 없는 폴더에 있어도 저장됨
    // - 읽기: 손상(파싱·변환 실패)이면 손상본을 따로 보관하고 백업(.bak)으로 다시 시도
    //         저장 파일이 없으면 가져올 파일 목록(importPaths)을 차례로 시도 (각 파일의 .bak까지, 가져온 원본은 건드리지 않음)
    // - 쓰기: 임시 파일(.tmp)에 먼저 쓰고 원자적으로 교체 (기존 파일은 .bak으로 보관)
    class JSONFileStore
    {
    public:
        // fileName: 사용자 데이터 폴더 기준 저장 파일 이름 (예: APPConstants::ROSTER_DATA_FILE_NAME)
        // importPaths: 저장 파일이 없을 때 처음 한 번 읽어 올 파일들 (앞에 있는 것부터 시도)
        // formatVersion: 저장할 때 적는 형식 번호 (NO_FORMAT_VERSION이면 적지도 확인하지도 않음)
        explicit JSONFileStore(std::string_view fileName, std::vector<std::filesystem::path> importPaths = {}, int formatVersion = DEFAULT_FORMAT_VERSION);

        // 저장 파일(손상 시 백업, 없으면 가져올 파일)을 읽어 onLoaded에 넘김. onLoaded가 예외를 던지면 그 파일은 손상으로 처리
        [[nodiscard]] JSONLoadResult Load(const std::function<void(const JSONValue&)>& onLoaded);

        // JSON 텍스트에 형식 번호를 넣어 임시 파일 → 교체 방식으로 저장 (폴더가 없으면 만듦)
        // 더 높은 번호의 파일을 읽었으면 먼저 원본을 보관하고, 보관하지 못하면 예외를 던지고 덮어쓰지 않음
        void Save(const std::string& jsonText);

    private:
        // 읽은 파일의 형식 번호가 이 프로그램보다 높으면 기억 (다음 Save가 덮어쓰기 전에 보관)
        void RememberNewerFile(const std::filesystem::path& path, int version);

        // 기억해 둔 더 높은 번호의 파일을 "파일이름.v번호_시각"으로 복사 (없으면 아무 일도 안 함)
        void PreserveNewerFile();

        // 저장 파일이 없을 때: 가져올 파일을 차례로 시도 (성공하면 안내 문구, 하나도 없으면 nullopt)
        [[nodiscard]] std::optional<std::string> TryImport(const std::function<void(const JSONValue&)>& onLoaded) const;

        std::filesystem::path m_savePath;     // 경로는 생성할 때 한 번만 계산해 둠
        std::filesystem::path m_backupPath;
        std::filesystem::path m_tempPath;
        std::vector<std::filesystem::path> m_importPaths;
        int m_formatVersion{ DEFAULT_FORMAT_VERSION };   // 저장할 때 적는 형식 번호
        std::filesystem::path m_newerPath;    // 아직 보관하지 않은 더 높은 번호의 파일 (없으면 빈 경로)
        int m_newerVersion{};                 // 그 파일의 번호
    };
}
