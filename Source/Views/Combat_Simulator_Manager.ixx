export module LostArkMultiTool.Views.CombatSimulatorManager;  // 전투력 시뮬레이터 매니저 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.BackgroundTask;  // 백그라운드 작업 모듈 가져오기
import LostArkMultiTool.Core.CharacterArmoryStore;  // 캐릭터 무기고 공용 저장소 가져오기
import LostArkMultiTool.Core.CombatPhaseModel;  // 2부 전투력 상대 모델 가져오기
import LostArkMultiTool.Core.Input;  // 입력 모듈 가져오기
import LostArkMultiTool.Core.Renderer;  // 렌더러 모듈 가져오기
import LostArkMultiTool.Core.ToolContext;  // 도구 문맥 모듈 가져오기
import LostArkMultiTool.Core.ToolManager;  // 도구 매니저 기반 모듈 가져오기
import LostArkMultiTool.Models.CharacterArmory;  // 캐릭터 무기고 모델 가져오기
import LostArkMultiTool.Services.CombatSimulatorStore;  // 전투력 시뮬레이터 저장소 가져오기
import LostArkMultiTool.Views.CombatPhaseEditor;  // 2부 목록형 카드 편집기 가져오기
import LostArkMultiTool.Views.CombatSimulatorView;  // 전투력 시뮬레이터 화면 가져오기
import LostArkMultiTool.Views.MaterialPriceProvider;  // 재료 시세 제공 인터페이스 가져오기 (마력핵 시세)

export namespace LostArkMultiTool::Views  // 화면 네임스페이스 내보내기 시작
{
    // 전투력 시뮬레이터 최상위 매니저 (2부: 캐릭터 무기고 조회 → 목표 슬롯 재련 · 위상 · 마력 주입 줄 · 연마 줄 · 보석 → 예상 전투력 추정)
    // ToolManager(탭으로 동작) 상속 (Application이 하나만 만들어 소유)
    // 화면구성 · 렌더링 = CombatSimulatorView, 화면 글자 = CombatSimulatorDisplay, 카드 행 = CombatPhaseEditor,
    // 계산 = CombatPhaseModel (실제 전투력 기준 상대 모델: 예상 = 실제 × 목표 피해 배율 ÷ 현재 피해 배율, 1부 계수는 쓰지 않음),
    // 골드당 전투력 순위 = CombatEfficiency (보석 시세는 여기서 백그라운드 조회 · 보석 최저가 탭과 GemPriceCache를 함께 씀, 마력핵 · 재련 재료 시세는 MaterialPriceProvider에서 읽고 [시세 갱신] 때 그쪽 갱신을 요청, 순위는 저장하지 않음),
    // 저장 = CombatSimulatorStore (마지막 캐릭터 이름 + 2부 목표 "Phase2", 1부 목표는 지우지 않고 그대로 둠), 조회 = CharacterArmoryStore (재련 · 마력 주입 탭과 결과를 함께 씀)
    class CombatSimulatorManager final : public Core::ToolManager
    {
    public:  // 공개 멤버 시작
        CombatSimulatorManager();                                        // 시세 연결 없이 생성 (헤드리스 검사용, 마력핵 시세 없음)
        explicit CombatSimulatorManager(MaterialPriceProvider& priceProvider);   // 생성 (시세 제공자는 Application이 소유 · 이 매니저보다 늦게 해제)
        ~CombatSimulatorManager() override;                              // 소멸
        CombatSimulatorManager(const CombatSimulatorManager&) = delete;            // 복사 금지 (하나만 존재)
        CombatSimulatorManager& operator=(const CombatSimulatorManager&) = delete;   // 복사 대입 금지

        [[nodiscard]] std::wstring_view GetTabTitle() const noexcept override;  // 탭 제목 조회

        void Initialize(Core::ToolContext& context) override;  // 초기화: 저장소 · 계산기 · 편집기 · 화면 생성
        void Shutdown() override;  // 종료: 백그라운드 작업 대기 후 정리

        void OnActivated() override;  // 탭이 선택되었을 때
        void OnDeactivated() override;  // 탭이 선택 해제되었을 때

        void Update(double deltaSeconds) override;  // 프레임 갱신
        void UpdateBackground(double deltaSeconds) override;   // 안 보는 탭: 백그라운드 작업 결과 반영 · 자동 갱신만 (화면 갱신 뺌)
        void Render(Core::Renderer& renderer, const Core::RectF& contentArea) override;  // 화면 그리기

        [[nodiscard]] bool HandleInput(const Core::InputEvent& event) override;  // 입력 처리
        [[nodiscard]] Core::CursorShape GetCursor() const noexcept override;  // 마우스 커서 모양 조회

    private:  // 비공개 멤버 시작
        // ===== 조회 =====
        void RequestSearch(const std::wstring& characterName);  // 무기고 조회 요청
        void FinishSearch();   // 백그라운드 조회가 끝났을 때 (화면 스레드에서)
        void HandleAPIKeyError(const std::string& message);  // API 키 오류 처리
        void ApplySharedArmory(Core::SharedArmory armory);  // 다른 탭이 조회한 캐릭터 반영 (토스트 · 파일 저장 없음)
        void ApplyArmory(Core::SharedArmory armory, bool isShared);   // 무기고 → 현재 상태 + 목표 (같은 캐릭터면 저장된 목표 복원, isShared면 파일에 쓰지 않음)
        [[nodiscard]] const Models::CharacterArmory* GetArmory() const noexcept;   // 조회한 무기고 (조회 전이면 nullptr)

        // ===== 골드당 전투력 순위 =====
        // 백그라운드에서 받은 보석 하나의 최저가 (화면 스레드에서 공용 보관함에 넣음)
        struct GemPriceEntry
        {
            std::string m_itemName;                // 거래소 이름 (공용 보관함의 키)
            std::optional<std::int64_t> m_price;   // 최저가 (매물이 없으면 nullopt)
            std::int64_t m_fetchedAt{};            // 받은 시각 (UTC 초)
        };

        // 백그라운드 조회 한 번의 결과 (중간에 실패해도 그전까지 받은 값은 씀)
        struct GemPriceFetch
        {
            std::vector<GemPriceEntry> m_entries;     // 받은 최저가
            std::optional<std::string> m_error;       // 실패 이유 (UTF-8, 성공이면 nullopt)
        };

        void RequestGemPrices(bool isForced);  // 순위에 필요한 보석 시세 조회 (isForced = 10분이 안 지났어도 다시)
        void FinishGemPrices();  // 보석 시세 조회가 끝났을 때 (화면 스레드에서)
        void CheckSharedPrices();  // 보석 최저가 탭이 새로 받은 시세가 있으면 반영 (API 호출 없음)
        void RefreshEfficiency();  // 순위 다시 계산 + 카드 채우기 (조회 · 시세가 바뀐 프레임에만)
        void RefreshEfficiencyNote();  // 순위 카드 안내 줄 · 시세 갱신 버튼 상태

        // ===== 사용자 입력 =====
        void OnGearCellEdited(std::size_t row, CombatGearColumn column, const std::wstring& text);  // 장비 칸 편집 처리 (2부: 위 8행 = 목표 재련, 그 아래 = 목표 위상, 마지막 열 = 목표 연마)
        void OnPolishCellEdited(std::size_t row, const std::wstring& text);  // 목표 연마 단계 처리 (0 ~ 5, 빈 값 · 문자면 현재 단계)
        void OnGearRowSelected(std::size_t row);  // 장비 표에서 고른 행 → 연마 효과 카드에 그 장비
        [[nodiscard]] std::optional<std::size_t> GetPolishPart() const;  // 연마 효과 카드에 보여 줄 부위 (고른 행, 고르기 전이면 고대 · 에스더 장비)
        void OnGearGradeSelected(std::size_t row, std::size_t gradeIndex);  // 장비 표에서 고른 행의 목표 등급 처리
        void OnRefineCellEdited(std::size_t row, const std::wstring& text);  // 슬롯 재련 행의 목표 단계 처리 (0 ~ 25, 빈 값 · 문자면 현재 단계)
        void OnQualityChanged(const std::wstring& text);  // 2부: 기량 칸 (계산 제외 · 입력 잠금, 알림이 오면 현재 값으로 되돌림)
        void OnGemTargetSelected(std::size_t index);                       // 모든 보석 목표 (한꺼번에)
        void OnGemCellEdited(std::size_t row, const std::wstring& text);   // 보석 하나 목표 (개별로 덮어씀)
        void OnCardEdited(CombatCard card, std::size_t row, const std::wstring& text);   // 목록형 카드의 선택 (2부: 마력 주입 줄 · 연마 줄)

        // ===== 화면 갱신 · 저장 =====
        void RefreshAll();  // 전체 화면 갱신
        void RefreshGears();  // 장비 표 갱신
        void RefreshCards();     // 마력 주입 · 연마 · 계산 제외 카드 (계산 내역 카드는 RefreshResult가 함께 갱신)
        void RefreshOptions();  // 보석 · 기량(현재 값만) 갱신
        void RefreshResult();  // 결과 상자 · 계산 내역 카드 갱신
        [[nodiscard]] Core::PhaseCombatResult Calculate() const;   // 현재 → 목표 상대 계산 (조회한 무기고의 실제 전투력 기준)
        void RefreshStatus();  // 상태 줄 갱신
        void RefreshGems();      // 보석 표 + 모든 보석 목표 선택 표시
        void StoreTargets();     // 목표 → 저장 설정
        void SaveData();  // 저장 설정을 파일에 저장

        Core::ToolContext* m_context{};   // Application이 소유 (Initialize ~ Shutdown 동안만 유효)

        // 선언 순서 = 생성 순서 (화면은 모델 결과를 쓰므로 반대 순서로 해제)
        std::unique_ptr<Services::CombatSimulatorStore> m_store;  // 무기고 저장소 (마지막 캐릭터 이름 · 목표)
        std::unique_ptr<CombatSimulatorView> m_view;  // 전투력 시뮬레이터 화면
        CombatPhaseEditor m_phaseEditor;  // 2부 카드 행 만들기 · 선택 반영 (상태 없음)
        std::optional<std::size_t> m_gearRow;  // 장비 표에서 고른 행 (고르기 전이면 비어 있음)

        Core::ArmoryLookup m_armoryTask;                              // 무기고 조회 (결과는 공용 저장소를 거쳐 다른 탭도 씀)
        Core::SharedArmory m_armory;                                  // 마지막으로 반영한 무기고 (조회 전 = 빈 포인터)
        std::map<std::string, Services::CombatPhaseSettings> m_keptTargets;   // 다른 탭의 조회로 캐릭터가 바뀌기 전에 정해 둔 목표 (캐릭터 이름 → 목표, 메모리에만 보관)
        Core::PhaseCombatState m_current;                             // API 기준 현재 상태 (2부)
        Core::PhaseCombatState m_target;                              // 사용자가 고친 목표 상태 (2부)
        std::optional<std::wstring> m_searchError;                    // 마지막 조회 오류 (상태 줄에 표시)

        // 골드당 전투력 순위 (저장하지 않음)
        MaterialPriceProvider* m_priceProvider{};       // 마력핵 시세 제공자 (Application 소유, 없으면 빈 포인터)
        std::uint64_t m_corePriceRevision{};            // 마지막으로 반영한 마력핵 시세 번호
        std::uint64_t m_gemPriceRevision{};             // 마지막으로 반영한 공용 보석 시세의 가격 번호
        std::uint64_t m_gemUpdateRevision{};            // 마지막으로 반영한 공용 보석 시세의 갱신 번호
        std::optional<std::wstring> m_gemPriceError;    // 마지막 보석 시세 오류 (카드 안내 줄에만 표시)
        bool m_isGemPricePending{};                     // 조회 중에 다른 캐릭터를 조회함 → 끝나면 한 번 더
        bool m_isEfficiencyDirty{};                     // 순위를 다시 계산해야 하는지
        std::stop_source m_gemPriceStop;                // 종료할 때 남은 보석 시세 요청 중단
        Core::BackgroundTask<GemPriceFetch> m_gemPriceTask;   // 보석 시세 조회
    };
}
