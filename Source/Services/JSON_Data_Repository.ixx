export module LostArkMultiTool.Services.JSONDataRepository;

import std;
import LostArkMultiTool.Core.DataRepository;
import LostArkMultiTool.Models.UserData;
import LostArkMultiTool.Services.JSONFileStore;
import LostArkMultiTool.Services.JSONValue;   // 순수 변환 함수의 입력 형식 (파일 없이 검사할 때 씀)

export namespace LostArkMultiTool::Services
{
    // 귀속재료 계산기 JSON 저장소 (원정대 파일 전용)
    // 파일을 안전하게 읽고 쓰는 일은 JSONFileStore, JSON 해석은 JSONValue가 맡고 여기서는 모델 변환만 함
    class JSONDataRepository final : public Core::DataRepository
    {
    public:
        JSONDataRepository();

        [[nodiscard]] Models::UserData& GetData() override;
        [[nodiscard]] const Models::UserData& GetData() const override;
        [[nodiscard]] const std::optional<std::string>& GetLoadWarning() const noexcept override;
        void Save() override;

        // ===== 순수 변환 (파일을 읽거나 쓰지 않음 → 단위 검사에서 직접 부를 수 있음, 저장소도 같은 함수를 씀) =====
        // 루트 JSON → 모델 (구조가 어긋나면 std::runtime_error, 옛 기록 이관(MigrateLegacyHistory)은 하지 않음 → 생성자가 따로 부름)
        // 2부 재료(MAT_KEYS)는 상위 · 하위 수량을 하나로 합치고, 옛 재료(LEGACY_MAT_KEYS: 1부 재료 · 운파)는 읽은 그대로 둠
        [[nodiscard]] static Models::UserData ReadUserData(const JSONValue& root);
        // 모델 → 저장 파일 글자 (2칸 들여쓰기 + 끝 줄바꿈, 옛 재료는 수량이 남아 있으면 지우지 않고 다시 씀)
        [[nodiscard]] static std::string BuildJSONText(const Models::UserData& data);

    private:
        JSONFileStore m_fileStore;
        Models::UserData m_data;
        std::optional<std::string> m_loadWarning;
    };
}