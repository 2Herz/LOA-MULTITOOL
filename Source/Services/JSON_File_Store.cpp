module;

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#define NOUSER   // winuser.h 제외: GetClassName 같은 매크로 충돌 방지
#include <Windows.h>

module LostArkMultiTool.Services.JSONFileStore;

import std;
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Core.LocalTime;
import LostArkMultiTool.Core.TextEncoding;
import LostArkMultiTool.Services.JSONValue;

namespace LostArkMultiTool::Services
{
    namespace
    {
        constexpr std::string_view UTF8_BOM{ "\xEF\xBB\xBF" };
        constexpr std::string_view CORRUPT_FILE_SUFFIX{ ".corrupt_" };
        constexpr std::string_view KEY_FORMAT_VERSION{ "DataVersion" };         // 형식 번호 키 (낙원력 트래커가 쓰던 이름 그대로)
        constexpr std::string_view NEWER_FILE_SUFFIX_FORMAT{ ".v{}_{}" };       // 더 높은 번호의 원본 보관 이름 (번호 · 시각)
        constexpr std::string_view UNKNOWN_PATH_TEXT{ "(경로를 표시할 수 없음)" };

        // 파일 읽기 결과 상태
        enum class LoadStatus
        {
            NOT_FOUND,
            LOADED,
            CORRUPTED
        };

        // 경로 뒤에 접미사를 붙인 새 경로 ("...json" → "...json.bak")
        std::filesystem::path AppendSuffix(const std::filesystem::path& path, std::string_view suffix)
        {
            std::filesystem::path result{ path };
            result += suffix;
            return result;
        }

        // 경로 → 안내 문구용 UTF-8 (한글 경로가 깨지지 않도록 UTF-16 → UTF-8)
        std::string ToDisplayPath(const std::filesystem::path& path)
        {
            try
            {
                return Core::TextEncoding::WideToUTF8(path.wstring());
            }
            catch (const std::exception&)
            {
                return std::string{ UNKNOWN_PATH_TEXT };
            }
        }

        // 파일 전체를 문자열로 읽음 (UTF-8 BOM은 제거)
        std::string ReadTextFile(const std::filesystem::path& path)
        {
            std::ifstream in{ path, std::ios::binary };
            if (!in) throw std::runtime_error{ "저장 파일을 열지 못했습니다." };

            std::string text{ std::istreambuf_iterator<char>{ in }, std::istreambuf_iterator<char>{} };
            if (std::string_view{ text }.starts_with(UTF8_BOM)) text.erase(0, UTF8_BOM.size());
            return text;
        }

        void WriteTextFile(const std::filesystem::path& path, const std::string& text)
        {
            std::ofstream out{ path, std::ios::binary | std::ios::trunc };
            if (!out) throw std::runtime_error{ "저장 파일을 열지 못했습니다." };

            out << text;
            out.close();
            if (out.fail()) throw std::runtime_error{ "저장 파일 쓰기에 실패했습니다." };
        }

        // 최상위 객체의 형식 번호 (키가 없거나 숫자가 아니면 NO_FORMAT_VERSION = 번호를 적기 전의 예전 파일)
        int ReadFormatVersion(const JSONValue& root)
        {
            const JSONValue& version{ root.FindMember(KEY_FORMAT_VERSION) };   // 번호 칸
            if (version.GetType() != JSONType::NUMBER_VALUE) return NO_FORMAT_VERSION;   // 예전 파일
            constexpr double MAX_VERSION{ static_cast<double>(std::numeric_limits<int>::max()) };   // int로 바꿀 수 있는 가장 큰 값
            return static_cast<int>(std::clamp(version.GetNumber(), 0.0, MAX_VERSION));   // 범위 밖 값도 안전하게
        }

        // 저장할 JSON 텍스트에 형식 번호 넣기 (키가 이미 있으면 그 자리 값만 바꾸고, 없으면 맨 앞에 · 최상위가 객체가 아니면 그대로)
        std::string AddFormatVersion(const std::string& jsonText, int formatVersion)
        {
            const JSONValue root{ ParseJSONText(jsonText) };   // 저장할 내용
            if (root.GetType() != JSONType::OBJECT_VALUE) return jsonText;   // 배열 등은 번호를 넣을 자리가 없음

            std::vector<std::string> keys{ root.GetKeys() };      // 최상위 키
            std::vector<JSONValue> values{ root.GetValues() };    // 최상위 값 (키와 같은 순서)
            JSONValue version{ JSONValue::CreateNumber(static_cast<double>(formatVersion)) };   // 이 프로그램이 쓰는 번호
            if (const auto found{ std::ranges::find(keys, KEY_FORMAT_VERSION) }; found != keys.end())   // 이미 있음 (트래커 · 모르는 키를 보존하는 저장소)
            {
                values[static_cast<std::size_t>(std::distance(keys.begin(), found))] = std::move(version);   // 값만 바꿈
            }
            else   // 처음 적음
            {
                keys.insert(keys.begin(), std::string{ KEY_FORMAT_VERSION });   // 맨 앞에 키
                values.insert(values.begin(), std::move(version));              // 맨 앞에 값
            }
            return WriteJSONText(JSONValue::CreateObject(std::move(keys), std::move(values)));   // 같은 모양(2칸 들여쓰기)으로 다시 씀
        }

        // 파일 읽기: 없음 / 성공 / 손상 구분 (파싱이나 onLoaded 변환이 실패하면 예외 없이 CORRUPTED)
        LoadStatus TryLoad(const std::filesystem::path& path, const std::function<void(const JSONValue&)>& onLoaded)
        {
            std::error_code errorCode;
            if (!std::filesystem::exists(path, errorCode)) return LoadStatus::NOT_FOUND;

            try
            {
                onLoaded(ParseJSONText(ReadTextFile(path)));
                return LoadStatus::LOADED;
            }
            catch (const std::exception&)
            {
                return LoadStatus::CORRUPTED;
            }
        }

        // 손상본은 별도 이름으로 보관하고, 본 파일 자리는 비움 → 보관 위치(또는 실패 사유) 반환
        std::string PreserveCorruptFile(const std::filesystem::path& savePath)
        {
            std::filesystem::path corruptPath{ AppendSuffix(savePath, CORRUPT_FILE_SUFFIX) };
            corruptPath += Core::LocalTime::MakeTimestamp();

            try
            {
                std::filesystem::rename(savePath, corruptPath);
                return ToDisplayPath(corruptPath);
            }
            catch (const std::filesystem::filesystem_error& error)
            {
                return std::format("(보관 실패: {})", error.what());
            }
        }
    }

    JSONFileStore::JSONFileStore(std::string_view fileName, std::vector<std::filesystem::path> importPaths, int formatVersion)   // 저장 파일 · 백업 · 임시 파일 경로와 형식 번호 정하기
        : m_savePath{ Core::APPConstants::GetUserDataFilePath(fileName) }
        , m_backupPath{ AppendSuffix(m_savePath, Core::APPConstants::BACKUP_FILE_SUFFIX) }
        , m_tempPath{ AppendSuffix(m_savePath, Core::APPConstants::TEMP_FILE_SUFFIX) }
        , m_importPaths{ std::move(importPaths) }
        , m_formatVersion{ formatVersion }   // 저장할 때 적는 번호
    {}

    JSONLoadResult JSONFileStore::Load(const std::function<void(const JSONValue&)>& onLoaded)
    {
        m_newerPath.clear();   // 다시 읽으면 처음부터 확인
        int fileVersion{};     // 읽은 파일의 형식 번호
        const std::function<void(const JSONValue&)> onLoadedWithVersion{ [&onLoaded, &fileVersion](const JSONValue& root)   // 원래 변환에 형식 번호 읽기를 더한 함수
        {
            onLoaded(root);                          // 모델 변환 (아는 값만 읽음, 실패하면 손상으로 처리)
            fileVersion = ReadFormatVersion(root);   // 끝까지 읽은 파일의 번호
        } };

        const LoadStatus status{ TryLoad(m_savePath, onLoadedWithVersion) };   // 저장 파일부터 읽기
        if (status == LoadStatus::LOADED)   // 정상으로 읽음
        {
            RememberNewerFile(m_savePath, fileVersion);   // 나중 버전이 만든 파일이면 덮어쓰기 전에 보관하도록
            return {};
        }

        // 저장 파일이 없음: 처음 실행 → 이전 위치 · 다른 프로그램의 파일을 한 번만 가져옴
        if (status == LoadStatus::NOT_FOUND)
        {
            std::optional<std::string> importMessage{ TryImport(onLoaded) };
            const bool isImported{ importMessage.has_value() };
            return JSONLoadResult{ std::move(importMessage), isImported };
        }

        // 손상본을 먼저 치워야 다음 저장 때 .bak이 손상본으로 덮어써지지 않음
        const std::string corruptLocation{ PreserveCorruptFile(m_savePath) };
        const bool isRecovered{ TryLoad(m_backupPath, onLoadedWithVersion) == LoadStatus::LOADED };   // 백업에서 되살렸는지
        if (isRecovered) RememberNewerFile(m_backupPath, fileVersion);   // 백업이 나중 버전의 것이어도 보관

        return JSONLoadResult{ isRecovered
            ? std::format("저장 파일이 손상되어 백업에서 복구했습니다.\n손상된 원본: {}", corruptLocation)
            : std::format("저장 파일이 손상되어 새로 시작합니다.\n손상된 원본: {}", corruptLocation) };
    }

    void JSONFileStore::Save(const std::string& jsonText)
    {
        // 0) 사용자 데이터 폴더가 아직 없으면 만듦 (첫 저장)
        std::filesystem::create_directories(m_savePath.parent_path());

        // 나중 버전이 만든 파일을 읽었으면 원본을 먼저 보관 (실패하면 예외 → 덮어쓰지 않음)
        PreserveNewerFile();

        // 1) 임시 파일에 먼저 전부 씀 (여기서 실패하면 기존 저장본은 그대로)
        WriteTextFile(m_tempPath, m_formatVersion == NO_FORMAT_VERSION ? jsonText : AddFormatVersion(jsonText, m_formatVersion));

        // 2) 처음 저장이면 그냥 이름 변경
        if (!std::filesystem::exists(m_savePath))
        {
            std::filesystem::rename(m_tempPath, m_savePath);
            return;
        }

        // 3) 기존 저장본은 .bak으로 보관하면서 원자적으로 교체 (원본 File.Replace와 같은 역할)
        if (::ReplaceFileW(m_savePath.c_str(), m_tempPath.c_str(), m_backupPath.c_str(), 0, nullptr, nullptr)) return;

        // 4) 교체가 막히면(교체를 지원하지 않는 드라이브 등) 복사로 대신함 (원본 IOException 대응)
        //    덮어쓰기 전에 기존 저장본을 .bak으로 복사 → 대체 경로에서도 직전 저장본이 남아 손상 시 복구할 수 있음
        std::filesystem::copy_file(m_savePath, m_backupPath, std::filesystem::copy_options::overwrite_existing);
        std::filesystem::copy_file(m_tempPath, m_savePath, std::filesystem::copy_options::overwrite_existing);
        std::filesystem::remove(m_tempPath);
    }

    void JSONFileStore::RememberNewerFile(const std::filesystem::path& path, int version)   // 이 버전보다 나중 형식의 파일이면 기억
    {
        if (m_formatVersion == NO_FORMAT_VERSION || version <= m_formatVersion) return;   // 번호를 쓰지 않거나 아는 형식
        m_newerPath = path;         // 보관할 파일
        m_newerVersion = version;   // 보관 이름에 쓸 번호
    }

    void JSONFileStore::PreserveNewerFile()   // 나중 버전의 파일을 덮어쓰기 전에 따로 보관
    {
        if (m_newerPath.empty()) return;   // 보관할 것이 없음
        if (std::filesystem::exists(m_newerPath))   // 그사이 지워졌으면 덮어쓸 것도 없음
        {
            std::filesystem::copy_file(m_newerPath, AppendSuffix(m_savePath, std::format(NEWER_FILE_SUFFIX_FORMAT, m_newerVersion, Core::LocalTime::MakeTimestamp())));   // 원본 복사 (실패하면 예외)
        }
        m_newerPath.clear();   // 한 번만 보관
    }

    std::optional<std::string> JSONFileStore::TryImport(const std::function<void(const JSONValue&)>& onLoaded) const
    {
        for (const std::filesystem::path& importPath : m_importPaths)
        {
            // 본 파일 → 그 파일의 백업 순서 (없거나 손상이면 다음 후보, 가져온 파일은 읽기만 함)
            const std::array<std::filesystem::path, 2> candidates{ importPath, AppendSuffix(importPath, Core::APPConstants::BACKUP_FILE_SUFFIX) };
            for (const std::filesystem::path& candidate : candidates)
            {
                if (TryLoad(candidate, onLoaded) != LoadStatus::LOADED) continue;

                return std::format("이전 기록을 가져왔습니다.\n가져온 파일: {}\n(원본 파일은 그대로 남아 있어요)", ToDisplayPath(candidate));
            }
        }
        return std::nullopt;
    }
}
