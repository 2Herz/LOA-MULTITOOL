export module LostArkMultiTool.Services.JSONGemDataRepository;

import std;
import LostArkMultiTool.Core.GemDataRepository;
import LostArkMultiTool.Models.GemData;
import LostArkMultiTool.Services.JSONFileStore;
import LostArkMultiTool.Services.JSONValue;   // 순수 변환 함수의 입력 형식 (파일 없이 검사할 때 씀)

export namespace LostArkMultiTool::Services
{
    // 보석 검색기 JSON 저장소 (GemFinderData.json 전용, 원본 GemDataRepository)
    // 파일을 안전하게 읽고 쓰는 일은 JSONFileStore, JSON 해석 · 작성은 JSONValue가 맡고 여기서는 모델 변환만 함
    class JSONGemDataRepository final : public Core::GemDataRepository
    {
    public:
        JSONGemDataRepository();

        [[nodiscard]] Models::GemData& GetData() override;
        [[nodiscard]] const Models::GemData& GetData() const override;
        [[nodiscard]] const std::optional<std::string>& GetLoadWarning() const noexcept override;
        void Save() override;

        // ===== 순수 변환 (파일을 읽거나 쓰지 않음 → 단위 검사에서 직접 부를 수 있음, 저장소도 같은 함수를 씀) =====
        // 루트 JSON → 모델 (구조가 어긋나면 std::runtime_error, 정리(Normalize · Prune)는 하지 않음 → 생성자가 따로 부름)
        // 1부 보석(겁화 · 작열) 알림 · 마지막 가격 · 기록도 읽은 그대로 담음
        [[nodiscard]] static Models::GemData ReadGemData(const JSONValue& root);
        // 모델 → 저장 파일 글자 (Alarms · LastPrices · History · Settings 순서, 조회 대상이 아닌 보석 키도 그대로 씀)
        [[nodiscard]] static std::string BuildJSONText(const Models::GemData& data);

    private:
        JSONFileStore m_fileStore;
        Models::GemData m_data;
        std::optional<std::string> m_loadWarning;
    };
}