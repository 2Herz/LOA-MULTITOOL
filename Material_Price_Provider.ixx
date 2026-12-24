export module LostArkMultiTool.Views.MaterialPriceProvider;  // 재료 시세 제공 인터페이스 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기

// 거래소 재료 시세를 빌려주는 좁은 인터페이스 (귀속재료 계산기가 구현, 마력 주입 계산기가 마력핵 시세에 씀)
// 시세를 쓰는 탭은 계산기 구체 클래스 · 시세 서비스를 모르고 이 함수들만 앎 → 같은 시세를 두 번 받지 않음 (API 호출을 늘리지 않음)
export namespace LostArkMultiTool::Views  // 화면 네임스페이스 내보내기 시작
{
    // 재료 시세 제공자
    class MaterialPriceProvider
    {
    public:
        virtual ~MaterialPriceProvider();  // 가상 소멸자 (정의는 .cpp)

        // 저장 키(APPConstants::MAT_KEYS, 예: "AccCore" · "RelicCore") → 1개 단가 (아직 시세를 받지 않았으면 nullopt)
        [[nodiscard]] virtual std::optional<double> FindMaterialPrice(std::string_view materialKey) const = 0;
        [[nodiscard]] virtual std::uint64_t GetPriceRevision() const noexcept = 0;   // 시세 갱신이 끝날 때마다 바뀌는 번호 (같으면 다시 읽을 필요 없음)
        [[nodiscard]] virtual bool IsPriceRefreshing() const noexcept = 0;           // 시세 갱신 중
        virtual void RefreshPrices() = 0;                                            // 시세 갱신 요청 (귀속재료 계산기의 [시세 갱신]과 같은 흐름 · 같은 호출)
    };
}
