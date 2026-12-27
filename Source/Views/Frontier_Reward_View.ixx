export module LostArkMultiTool.Views.FrontierRewardView;  // 가디언 프론티어 보상 화면 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.Platform;             // 입력칸 · 표가 쓰는 플랫폼
import LostArkMultiTool.Core.Renderer;             // 렌더러 · 영역 · 색
import LostArkMultiTool.Views.FinderViewBase;      // 부품 묶음 · 입력 전달 · 세로 스크롤 공통 바탕
import LostArkMultiTool.Views.PageLayout;          // 히어로 띠 · 카드 · 이름 값 줄
import LostArkMultiTool.Views.UI.Button;           // 버튼
import LostArkMultiTool.Views.UI.ComboBox;         // 선택 상자
import LostArkMultiTool.Views.UI.Grid;             // 캐릭터 표
import LostArkMultiTool.Views.UI.TextBox;          // 대표 캐릭터 이름 칸

export namespace LostArkMultiTool::Views  // 화면 네임스페이스 내보내기 시작
{
    // 캐릭터 표 한 줄 (글자는 매니저가 만들어 넘김)
    struct FrontierCharacterRow   // 캐릭터 표 한 줄
    {
        std::wstring m_name;             // 캐릭터 이름
        std::wstring m_detail;           // "직업\nLv.1,740.83"
        int m_stage{};                   // 가장 높은 단계 (0 = 안 함)
        std::size_t m_materialIndex{};   // 택1 재료 번호 (0 = 장비 · 1 = 장신구)
        std::wstring m_gem;              // 합성했을 때 가장 높은 보석 "5레벨 2개" (안 함이면 "-")
        std::wstring m_equipment;        // 장비 · 장신구 ("고대 1800", 안 함이면 "-")
        Core::Color m_equipmentColor{};  // 등급 색
        std::wstring m_materials;        // 받는 재료 (두 줄, 안 함이면 "-")
    };

    // 히어로 띠 · 총합 카드 내용
    struct FrontierOverview   // 요약 표시 값
    {
        PageLayout::HeroCard m_hero;                           // 광휘의 보석 원정대 총합
        std::vector<PageLayout::KpiItem> m_kpis;               // 입력한 캐릭터 · 가장 높은 단계 · 장비 · 장신구
        std::vector<PageLayout::KeyValueRow> m_weeklyRows;     // 주간 보상 원정대 총합 (비면 안내)
        std::vector<PageLayout::KeyValueRow> m_firstClearRows; // 최초 완료 보상 원정대 총합 (비면 안내)
    };

    // 가디언 프론티어 보상 화면
    // 입력 줄(대표 캐릭터 · 동기화 · 모든 캐릭터 재료) → 히어로 띠 → 캐릭터 표 | 주간 총합 · 최초 완료 총합 (좁으면 아래로)
    // 부품 배치 · 표시만 알고, 계산 · 저장 · 동기화는 FrontierRewardManager가 맡음
    class FrontierRewardView final : public FinderViewBase   // 프론티어 보상 탭 화면
    {
    public:
        explicit FrontierRewardView(Core::Platform& platform);  // 부품 생성
        ~FrontierRewardView() override;                         // 소멸 (부품은 바탕 클래스가 정리)

        // ===== 사용자 동작 알림 (매니저가 연결) =====
        void SetOnSyncRoster(std::function<void(const std::wstring& characterName)> onSyncRoster);         // [원정대 동기화] · 이름 칸 Enter
        void SetOnAllMaterialSelected(std::function<void(std::size_t materialIndex)> onSelected);          // 모든 캐릭터 재료를 고름
        void SetOnStageEdited(std::function<void(std::size_t row, const std::wstring& text)> onEdited);    // 최고 단계 칸 편집 확정
        void SetOnMaterialClicked(std::function<void(std::size_t row)> onClicked);                         // 택1 재료 칸을 누름

        // ===== 내용 =====
        void SetCharacterName(std::wstring name);                        // 대표 캐릭터 이름 채우기
        [[nodiscard]] const std::wstring& GetCharacterName() const noexcept;  // 이름 칸에 적힌 글자
        void SetSyncBusy(bool isBusy);                                   // 동기화 중이면 버튼을 잠금
        void SetRows(const std::vector<FrontierCharacterRow>& rows);     // 캐릭터 표 채우기 (모든 캐릭터 재료 선택 상자도 맞춤)
        void SetOverview(FrontierOverview overview);                     // 히어로 띠 · 총합 카드
        void CommitEdit();                                               // 편집 중인 단계 칸 확정 (목록이 바뀌기 전)

        void Render(Core::Renderer& renderer, const Core::RectF& contentArea) override;  // 카드 · 히어로 띠 · 부품 그리기

    private:
        [[nodiscard]] float PlacePage(Core::RectF area, float viewHeight) override;  // 부품 · 카드 배치 (내용 아래쪽 y를 돌려줌)
        void PlaceTable(const Core::RectF& card);                                     // 캐릭터 표 카드 안쪽
        void ShowRow(std::size_t row, const FrontierCharacterRow& content);           // 표 한 줄 글자 · 색
        void RenderTotalCard(Core::Renderer& renderer, const Core::RectF& card, std::wstring_view title, std::wstring_view rightText, std::wstring_view note, std::span<const PageLayout::KeyValueRow> rows) const;  // 총합 카드 한 장

        // 부품은 m_host가 소유 (추가 순서 = Tab 이동 순서)
        UI::TextBox& m_nameBox;        // 대표 캐릭터 이름
        UI::Button& m_syncButton;      // [원정대 동기화]
        UI::ComboBox& m_materialBox;   // 모든 캐릭터 재료
        UI::Grid& m_grid;              // 캐릭터 표

        // 카드 영역 (PlacePage에서 계산, Render에서 그림)
        Core::RectF m_nameLabelBounds;        // "대표 캐릭터" 작은 글자 자리
        Core::RectF m_materialLabelBounds;    // "모든 캐릭터 재료" 작은 글자 자리
        Core::RectF m_heroBounds;             // 히어로 띠
        PageLayout::TableCard m_tableCard;    // 캐릭터 표 카드
        Core::RectF m_weeklyBounds;           // 주간 보상 총합 카드
        Core::RectF m_firstClearBounds;       // 최초 완료 보상 총합 카드

        FrontierOverview m_overview;          // 히어로 · 총합 내용
        std::size_t m_rowCount{};             // 캐릭터 수
        bool m_isMaterialMixed{};             // 캐릭터마다 재료가 다른지 (선택 상자가 비어 보이는 이유 안내)

        std::function<void(const std::wstring&)> m_onSyncRoster;              // 동기화 알림
        std::function<void(std::size_t)> m_onAllMaterialSelected;             // 모든 캐릭터 재료 알림
        std::function<void(std::size_t, const std::wstring&)> m_onStageEdited;  // 단계 편집 알림
        std::function<void(std::size_t)> m_onMaterialClicked;                 // 재료 칸 알림
    };
}
