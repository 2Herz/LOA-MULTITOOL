export module LostArkMultiTool.Views.FinderViewBase;

import std;                                       // 표준 라이브러리
import LostArkMultiTool.Core.Input;               // Core::InputEvent · Core::CursorShape
import LostArkMultiTool.Core.Renderer;            // Core::Renderer · Core::RectF
import LostArkMultiTool.Views.UI.ControlHost;     // 부품 묶음 (포커스 · 입력 · 그리기)

export namespace LostArkMultiTool::Views
{
    // 부품 묶음 하나로 이루어진 탭 화면의 공통 바탕 (시세 검색기 · 계산 탭, 템플릿 메서드 패턴)
    // 부품 묶음(m_host)을 가지고 프레임 갱신 · 입력 · 커서 · 포커스를 그대로 넘겨 줌
    // 화면마다 다른 그리기(Render)와 배치만 파생 화면이 구현함
    // 세로 스크롤: Render에서 LayoutPage를 부르고 PlacePage를 구현한 화면만 씀 (안 쓰는 화면은 예전과 같게 동작)
    class FinderViewBase
    {
    public:
        virtual ~FinderViewBase();   // 파생 화면을 기반 포인터로 지워도 안전하게

        FinderViewBase(const FinderViewBase&) = delete;              // 부품 참조를 들고 있어 복사 금지
        FinderViewBase& operator=(const FinderViewBase&) = delete;   // 대입도 금지

        // ===== 프레임 =====
        void Update(double deltaSeconds);                                                      // 부품 갱신 (깜빡임 · 애니메이션)
        virtual void Render(Core::Renderer& renderer, const Core::RectF& contentArea) = 0;      // 화면마다 다른 그리기
        [[nodiscard]] bool HandleInput(const Core::InputEvent& event);                          // 처리했으면 true (부품이 안 쓴 휠은 화면 스크롤)
        [[nodiscard]] Core::CursorShape GetCursor() const noexcept;                             // 마우스를 올린 부품에 맞는 커서
        void SuspendFocus();   // 다른 탭 · 대화상자로 입력을 넘길 때 (조합 확정 · IME 끔)
        void RestoreFocus();   // 다시 입력을 받을 때

    protected:
        FinderViewBase();   // 파생 화면만 만들 수 있게

        // ===== 배치 · 세로 스크롤 =====
        void LayoutPage(const Core::RectF& contentArea);   // 크기 · 내용이 바뀌었을 때만 PlacePage로 다시 배치 + 스크롤 범위 계산 (Render 맨 앞에서)
        void InvalidateLayout() noexcept;                  // 행 수처럼 높이에 영향을 주는 내용이 바뀜 → 다음 Render에서 다시 배치
        void RenderScrollThumb(Core::Renderer& renderer) const;   // 화면 스크롤 막대 (내용이 창보다 길 때만, Render 맨 뒤에서)

        // 부품 · 카드 놓기 (area = 좌우 여백을 뺀 영역, 스크롤만큼 위로 옮겨 있고 아래는 넉넉히 열려 있음, viewHeight = 한 화면 높이)
        // 반환값: 마지막 내용의 아래쪽 y
        [[nodiscard]] virtual float PlacePage(Core::RectF area, float viewHeight);

        UI::ControlHost m_host;   // 부품 묶음 (파생 화면이 생성자 초기화 목록에서 Emplace → 추가 순서 = Tab 이동 순서)

    private:
        Core::RectF m_pageArea;       // 마지막으로 배치한 내용 영역
        bool m_hasPageLayout{};       // 배치가 최신인지
        float m_scrollOffset{};       // 화면을 내린 높이 (DIP)
        float m_maxScroll{};          // 내릴 수 있는 최대 높이 (0 = 다 보임)
    };
}
