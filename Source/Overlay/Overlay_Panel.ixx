export module LostArkMultiTool.Views.OverlayPanel;  // 인게임 오버레이 패널 기반 모듈 선언 (내보내기)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.Input;  // 입력 이벤트 가져오기
import LostArkMultiTool.Core.Renderer;  // 렌더러 가져오기

// 인게임 오버레이에 띄우는 패널 하나 (컴포넌트 패턴: 오버레이 매니저가 패널들을 모아 그림)
// 공통: 반투명 카드 + 머리말(제목) / 조작 모드에서만 머리말 끌어 옮기기 · 닫기(×) · 크기 조절(오른쪽 아래)
// 내용은 파생 패널이 RenderContent · HandleContentInput으로 채움 (템플릿 메서드 패턴)
export namespace LostArkMultiTool::Views  // 화면 네임스페이스 내보내기 시작
{
    // 패널 기반 (추상)
    class OverlayPanel
    {
    public:
        static constexpr float FRAME_HEIGHT{ 38.0f };   // 패널 세로에서 내용이 아닌 높이 (머리말 28 + 내용 위 2 + 아래 8 → 기본 크기 = 이 값 + 내용 높이)
        static constexpr float SIDE_PADDING{ 20.0f };   // 패널 가로에서 내용이 아닌 너비 (왼쪽 10 + 오른쪽 10)

        OverlayPanel(std::string id, std::wstring title, Core::SizeF defaultSize, bool isResizable);   // 이름 · 제목 · 기본 크기 · 크기 조절 여부
        virtual ~OverlayPanel();                                                                        // 가상 소멸자

        OverlayPanel(const OverlayPanel&) = delete;              // 복사 금지
        OverlayPanel& operator=(const OverlayPanel&) = delete;   // 복사 대입 금지

        [[nodiscard]] const std::string& GetId() const noexcept;      // 패널 이름 (설정 저장 키)
        [[nodiscard]] const Core::RectF& GetBounds() const noexcept;  // 지금 그리는 위치 · 크기 (오버레이 기준 DIP, 화면 안으로 끌어온 값)
        [[nodiscard]] const Core::RectF& GetUserBounds() const noexcept;   // 사용자가 정한 위치 · 크기 (설정에 저장하는 값, 끌어오기 전 원본)
        void SetBounds(const Core::RectF& bounds) noexcept;          // 위치 · 크기 바꾸기 (사용자 위치 · 그리는 위치 모두)
        [[nodiscard]] bool IsVisible() const noexcept;                // 보이는지
        void SetVisible(bool isVisible) noexcept;                     // 보이기 · 숨기기
        [[nodiscard]] Core::SizeF GetDefaultSize() const noexcept;    // 기본 크기
        [[nodiscard]] const std::wstring& GetTitle() const noexcept;  // 기본 제목 (설정 탭 목록용)
        [[nodiscard]] float GetAlpha() const noexcept;                // 요소 투명도 (0.1 ~ 1)
        void SetAlpha(float alpha) noexcept;                          // 요소 투명도 바꾸기 (패널 전체 · 글자까지)
        void ClampInto(const Core::RectF& area) noexcept;             // 그리는 위치만 오버레이 영역 안으로 (사용자 위치는 그대로 둠)

        virtual void Update(double deltaSeconds);                                                 // 프레임 갱신 (기본: 할 일 없음)
        virtual void Render(Core::Renderer& renderer, float backOpacity, bool isInteractive);     // 카드 · 머리말 · 내용 그리기 (게임 화면에 붙는 패널은 바꿔 그림)
        [[nodiscard]] virtual bool HandleInput(const Core::InputEvent& event, bool isInteractive); // 입력 (처리했으면 true)
        [[nodiscard]] virtual Core::CursorShape GetCursor() const noexcept;                      // 마우스 커서 모양
        [[nodiscard]] bool IsChanged() noexcept;                                                  // 사용자가 옮기거나 닫았는지 (확인하면 초기화 → 설정 저장 신호)
        [[nodiscard]] virtual bool IsContentAvailable() const noexcept;                          // 지금 보여 줄 내용이 있는지 (없으면 평소엔 안 그림, 기본: 늘 있음)

    protected:
        virtual void RenderContent(Core::Renderer& renderer, const Core::RectF& content) = 0;   // 내용 그리기
        [[nodiscard]] virtual bool HandleContentInput(const Core::InputEvent& event, const Core::RectF& content);   // 내용 입력 (기본: 안 받음)
        [[nodiscard]] virtual std::wstring GetTitleText() const;                                // 머리말 글자 (기본: 제목)
        [[nodiscard]] Core::RectF GetContentRect() const noexcept;                              // 머리말을 뺀 내용 영역
        [[nodiscard]] bool IsInteractive() const noexcept;                                      // 지금 조작 모드인지 (마지막으로 그릴 때 기준)
        void SetHeight(float height) noexcept;                                                  // 내용에 맞춰 높이 바꾸기 (크기 조절 안 되는 패널)
        [[nodiscard]] float GetUserContentHeight() const noexcept;                              // 사용자 크기(저장 값)에서 내용이 쓸 수 있는 높이

        // 패널들이 같이 쓰는 그리기 도우미
        [[nodiscard]] static Core::TextStyle FitStyle(Core::Renderer& renderer, std::wstring_view text, Core::TextStyle style, float maxWidth);   // 너비를 넘으면 글자 크기를 줄인 모양
        static void DrawMeter(Core::Renderer& renderer, const Core::RectF& track, double ratio, const Core::Color& color);                         // 남은 비율 막대 (0 ~ 1)
        static void DrawLabelValue(Core::Renderer& renderer, const Core::RectF& rect, std::wstring_view label, std::wstring_view value,   // 자리 · 이름 · 값
            float valueSize, const Core::Color& valueColor, Core::TextAlign align);                                                                // "작은 이름 + 굵은 값" 한 줄
        [[nodiscard]] static Core::RectF AlignBaseline(const Core::RectF& rect, float largeSize, float smallSize) noexcept;                       // 큰 글자 옆 작은 글자의 밑선 맞춤 자리

    private:
        [[nodiscard]] Core::RectF GetHeaderRect() const noexcept;   // 머리말 영역
        [[nodiscard]] Core::RectF GetCloseRect() const noexcept;    // 닫기 단추 영역
        [[nodiscard]] Core::RectF GetGripRect() const noexcept;     // 크기 조절 손잡이 영역

        std::string m_id;                 // 패널 이름
        std::wstring m_title;             // 제목
        Core::SizeF m_defaultSize;        // 기본 크기
        bool m_isResizable{};             // 크기 조절 되는지
        Core::RectF m_bounds;             // 그리는 위치 · 크기 (사용자 위치를 화면 안으로 끌어온 값, 그리기 · 클릭 판정용)
        Core::RectF m_userBounds;         // 사용자가 정한 위치 · 크기 (드래그 · 크기 조절 · 불러오기로만 바뀜, 저장용)
        Core::RectF m_clampArea;          // 마지막으로 끌어온 오버레이 영역 (드래그를 끝낼 때 화면 밖이면 이 안으로)
        bool m_isMoved{};                 // 이번 끌기 · 조절에서 실제로 움직였는지 (누르기만 하면 사용자 위치를 안 바꿈)
        bool m_isVisible{ true };         // 보이는지
        bool m_isDragging{};              // 머리말 끄는 중
        bool m_isResizing{};              // 크기 조절 중
        bool m_isHoverClose{};            // 닫기 위에 마우스
        bool m_isHoverHeader{};           // 머리말 위에 마우스
        bool m_isChanged{};               // 옮김 · 닫음 · 크기 바뀜
        bool m_isInteractive{};           // 마지막으로 그릴 때 조작 모드였는지 (내용이 단추를 보일지 정함)
        float m_alpha{ 1.0f };            // 요소 투명도
        Core::PointF m_dragOffset;        // 끌기 시작점과 패널 왼쪽 위의 차이
    };
}
