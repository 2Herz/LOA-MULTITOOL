module LostArkMultiTool.Views.Application;

// Application 구현 중 화면 틀 그리기: 프레임 그리기 순서 · 왼쪽 메뉴 · 페이지 머리말 · 메뉴 버튼 배치 · 영역/위치 계산
// (v1.20.0: 위 막대를 없애고 버전 · API 상태를 왼쪽 메뉴 아래로 옮김, 메뉴를 네 묶음으로 나눔)

import std;
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Core.FrameSignature;
import LostArkMultiTool.Core.Input;
import LostArkMultiTool.Core.Notifier;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Core.TextEncoding;
import LostArkMultiTool.Core.ToolManager;
import LostArkMultiTool.Views.DX11Renderer;
import LostArkMultiTool.Views.PageLayout;
import LostArkMultiTool.Views.Theme;
import LostArkMultiTool.Views.UI.Button;
import LostArkMultiTool.Views.UI.ControlHost;
import LostArkMultiTool.Views.UI.OverlayNotifier;
import LostArkMultiTool.Views.UI.TextBox;

namespace LostArkMultiTool::Views
{
    namespace
    {
        // ===== 왼쪽 메뉴 위: 로고 · 도구 검색칸 (DIP) =====
        constexpr float SIDEBAR_WIDTH{ 208.0f };         // 왼쪽 메뉴 너비
        constexpr float SIDEBAR_PADDING{ 12.0f };        // 메뉴 항목 좌우 여백
        constexpr float LOGO_TOP{ 14.0f };               // 로고 아이콘 위쪽 위치
        constexpr float LOGO_ICON_SIZE{ 28.0f };         // 로고 아이콘 크기
        constexpr float LOGO_ICON_LEFT{ 20.0f };         // 로고 아이콘 왼쪽 위치
        constexpr float LOGO_TEXT_GAP{ 10.0f };          // 로고 아이콘과 글자 사이
        constexpr float LOGO_ICON_RADIUS{ 6.0f };        // 로고 아이콘 모서리 (글자 로고일 때)
        constexpr float LOGO_ICON_OPACITY{ 1.0f };       // 로고 아이콘 불투명도
        constexpr float SEARCH_BOX_TOP{ 52.0f };         // 도구 검색칸 위치 (로고 아래)
        constexpr float SEARCH_BOX_HEIGHT{ 34.0f };      // 도구 검색칸 높이

        // ===== 왼쪽 메뉴 가운데: 묶음 이름 · 도구 항목 (높이는 창 높이에 맞춰 최소 ~ 최대 사이) =====
        constexpr float NAV_TOP{ 92.0f };                // 첫 묶음 이름 위치
        constexpr float NAV_ITEM_MIN_HEIGHT{ 30.0f };    // 항목 최소 높이
        constexpr float NAV_ITEM_MAX_HEIGHT{ 40.0f };    // 항목 최대 높이
        constexpr float NAV_LABEL_MIN_HEIGHT{ 20.0f };   // 묶음 이름 줄 최소 높이
        constexpr float NAV_LABEL_MAX_HEIGHT{ 26.0f };   // 묶음 이름 줄 최대 높이
        constexpr float NAV_GROUP_MIN_GAP{ 6.0f };       // 묶음 사이 최소 간격
        constexpr float NAV_GROUP_MAX_GAP{ 16.0f };      // 묶음 사이 최대 간격
        constexpr float NAV_ITEM_GAP{ 2.0f };            // 같은 묶음 항목 사이 간격
        constexpr float NAV_LABEL_INSET{ 12.0f };        // 묶음 이름 왼쪽 여백 (항목 아이콘과 맞춤)
        constexpr float NAV_ICON_LEFT{ 12.0f };          // 항목 안 아이콘 왼쪽 위치
        constexpr float NAV_ICON_WIDTH{ 20.0f };         // 아이콘 칸 너비
        constexpr float NAV_TEXT_LEFT{ 44.0f };          // 항목 안 이름 왼쪽 위치
        constexpr float NAV_TEXT_RIGHT_PADDING{ 8.0f };  // 항목 이름 오른쪽 여백

        // ===== 왼쪽 메뉴 아래: 오버레이 버튼 / [문제 보고][API 키] / API 상태 · 버전 =====
        constexpr float SIDEBAR_BOTTOM_PADDING{ 12.0f }; // 메뉴 아래쪽 여백
        constexpr float STATUS_HEIGHT{ 20.0f };          // API 상태 · 버전 줄 높이
        constexpr float STATUS_GAP{ 8.0f };              // 버튼과 상태 줄 사이
        constexpr float STATUS_DOT_RADIUS{ 4.0f };       // API 상태 점 반지름
        constexpr float STATUS_DOT_LEFT{ 12.0f };        // 상태 점 가운데 x (메뉴 항목 왼쪽 기준)
        constexpr float STATUS_TEXT_LEFT{ 24.0f };       // 상태 글자 왼쪽 위치 (메뉴 항목 왼쪽 기준)
        constexpr float BOTTOM_BUTTON_HEIGHT{ 34.0f };   // 아래 버튼 높이
        constexpr float BOTTOM_BUTTON_GAP{ 6.0f };       // 아래 버튼 사이 간격 (가로 · 세로)
        constexpr float NAV_BOTTOM_GAP{ 10.0f };         // 마지막 메뉴 항목과 아래 버튼 사이 최소 간격
        constexpr float BOTTOM_AREA_HEIGHT{ NAV_BOTTOM_GAP + BOTTOM_BUTTON_HEIGHT + BOTTOM_BUTTON_GAP + BOTTOM_BUTTON_HEIGHT   // 버튼 두 줄과 그 사이 간격
            + STATUS_GAP + STATUS_HEIGHT + SIDEBAR_BOTTOM_PADDING };   // 아래 구역 전체 높이
        constexpr float HALF{ 0.5f };                    // 가운데 정렬 계산용

        // 창 최소 높이 736에서 제목 표시줄 · 테두리(약 39)를 뺀 안쪽 높이보다 조금 낮게 잡은 값 → 이 높이에서도 메뉴가 겹치지 않아야 함
        constexpr float MIN_CLIENT_HEIGHT{ 690.0f };

        // ===== 페이지 머리말 (DIP) =====
        constexpr float PAGE_HEADER_HEIGHT{ 64.0f };       // 페이지 머리말 높이 (제목 + 질문 한 줄)
        constexpr float PAGE_TITLE_TOP{ 14.0f };           // 제목 줄 위쪽
        constexpr float PAGE_TITLE_HEIGHT{ 44.0f };        // 제목 줄 높이
        constexpr float PAGE_QUESTION_GAP{ 14.0f };        // 제목과 질문 사이
        constexpr float PAGE_QUESTION_DROP{ 4.5f };        // 질문을 아래로 내려 제목과 글자 밑선을 맞춤 (크기 26 · 15의 밑선 차이)
        constexpr float CONTENT_INSET{ 8.0f };             // 탭 내용 좌우 여백 (PageLayout::PAGE_PADDING 16과 합쳐 24)

        // ===== 탭 전환 페이드 =====
        constexpr float NO_FADE{ 0.0f };   // 페이드가 끝난 상태 (Application.cpp의 NO_FADE와 같은 값)

        // ===== 화면 틀 문구 =====
        constexpr std::wstring_view LOGO_TITLE_TEXT{ L"LOATOOL" };                     // 로고 글자
        constexpr std::wstring_view LOGO_ICON_TEXT{ L"L" };                            // 로고 아이콘 안 글자 (그림을 못 읽었을 때)
        constexpr std::wstring_view TOOL_SEARCH_EMPTY_TEXT{ L"검색 결과가 없어요" };     // 맞는 도구가 없을 때
        constexpr std::wstring_view STATUS_READY_FORMAT{ L"API 연결됨 · v{}" };          // API 키가 저장되어 있음 + 버전
        constexpr std::wstring_view STATUS_MISSING_FORMAT{ L"API 키 미등록 · v{}" };     // API 키가 없음 + 버전
        // 메뉴 묶음 번호 (보이는 순서)
        constexpr std::size_t GROUP_MARKET{ 0 };       // 시세
        constexpr std::size_t GROUP_CALCULATOR{ 1 };   // 계산
        constexpr std::size_t GROUP_ROSTER{ 2 };       // 내 원정대
        constexpr std::size_t GROUP_IN_GAME{ 3 };      // 게임 중
        constexpr std::array<std::wstring_view, GROUP_IN_GAME + 1> GROUP_NAMES{ L"시세", L"계산", L"내 원정대", L"게임 중" };   // 메뉴 묶음 이름 (묶음 번호 순서)

        constexpr float FONT_SIZE_LOGO{ 19.0f };   // 로고 글자 크기
        constexpr Core::TextStyle LOGO_TITLE_STYLE{ FONT_SIZE_LOGO, Core::FontWeight::BOLD, Core::TextAlign::LEADING };               // 로고 글자
        constexpr Core::TextStyle LOGO_ICON_STYLE{ Theme::FONT_SIZE_TAB, Core::FontWeight::BOLD, Core::TextAlign::CENTER };           // 로고 아이콘 글자
        constexpr Core::TextStyle GROUP_NAME_STYLE{ Theme::FONT_SIZE_SMALL, Core::FontWeight::NORMAL, Core::TextAlign::LEADING };     // 묶음 이름
        constexpr Core::TextStyle NAV_ICON_STYLE{ Theme::FONT_SIZE_TAB, Core::FontWeight::NORMAL, Core::TextAlign::CENTER };          // 메뉴 아이콘
        constexpr Core::TextStyle ACTIVE_TAB_STYLE{ Theme::FONT_SIZE_TAB, Core::FontWeight::BOLD, Core::TextAlign::LEADING };         // 선택한 메뉴 이름
        constexpr Core::TextStyle INACTIVE_TAB_STYLE{ Theme::FONT_SIZE_TAB, Core::FontWeight::NORMAL, Core::TextAlign::LEADING };     // 다른 메뉴 이름
        constexpr Core::TextStyle STATUS_STYLE{ Theme::FONT_SIZE_SMALL, Core::FontWeight::NORMAL, Core::TextAlign::LEADING };         // API 상태 · 버전
        constexpr Core::TextStyle PAGE_TITLE_STYLE{ Theme::FONT_SIZE_PAGE_TITLE, Core::FontWeight::BOLD, Core::TextAlign::LEADING };  // 머리말 큰 제목
        constexpr Core::TextStyle PAGE_QUESTION_STYLE{ Theme::FONT_SIZE_TAB, Core::FontWeight::NORMAL, Core::TextAlign::LEADING };    // 머리말 질문

        // 메뉴 항목 · 묶음 이름 · 묶음 간격의 높이
        struct NavSizes
        {
            float m_itemHeight{};    // 항목 하나 높이
            float m_labelHeight{};   // 묶음 이름 줄 높이
            float m_groupGap{};      // 묶음 사이 간격
        };

        constexpr NavSizes MIN_NAV_SIZES{ NAV_ITEM_MIN_HEIGHT, NAV_LABEL_MIN_HEIGHT, NAV_GROUP_MIN_GAP };   // 가장 좁게
        constexpr NavSizes MAX_NAV_SIZES{ NAV_ITEM_MAX_HEIGHT, NAV_LABEL_MAX_HEIGHT, NAV_GROUP_MAX_GAP };   // 가장 넓게

        // 모든 도구가 보일 때 메뉴 전체 높이 (묶음 이름 + 항목 + 간격)
        [[nodiscard]] constexpr float GetNavHeight(const NavSizes& sizes, std::size_t toolCount, std::size_t groupCount) noexcept
        {
            return sizes.m_itemHeight * static_cast<float>(toolCount)             // 항목
                + NAV_ITEM_GAP * static_cast<float>(toolCount - groupCount)       // 같은 묶음 항목 사이
                + sizes.m_labelHeight * static_cast<float>(groupCount)            // 묶음 이름
                + sizes.m_groupGap * static_cast<float>(groupCount - 1);          // 묶음 사이
        }

        // 창 높이에 맞는 메뉴 높이 (남는 자리만큼 최소 → 최대로 고르게 늘림, 정수로 내림 → 합이 자리를 넘지 않음)
        [[nodiscard]] NavSizes GetNavSizes(float windowHeight, std::size_t toolCount, std::size_t groupCount) noexcept
        {
            const float available{ windowHeight - NAV_TOP - BOTTOM_AREA_HEIGHT };                      // 메뉴가 쓸 수 있는 높이
            const float minHeight{ GetNavHeight(MIN_NAV_SIZES, toolCount, groupCount) };               // 가장 좁을 때 높이
            const float maxHeight{ GetNavHeight(MAX_NAV_SIZES, toolCount, groupCount) };               // 가장 넓을 때 높이
            const float ratio{ std::clamp((available - minHeight) / (maxHeight - minHeight), 0.0f, 1.0f) };   // 늘리는 정도 (0 ~ 1)
            return NavSizes{ std::floor(std::lerp(NAV_ITEM_MIN_HEIGHT, NAV_ITEM_MAX_HEIGHT, ratio)),   // 항목
                std::floor(std::lerp(NAV_LABEL_MIN_HEIGHT, NAV_LABEL_MAX_HEIGHT, ratio)),              // 묶음 이름
                std::floor(std::lerp(NAV_GROUP_MIN_GAP, NAV_GROUP_MAX_GAP, ratio)) };                  // 묶음 간격
        }
    }

    // 도구 번호 → 메뉴 · 머리말 문구 (순서 = m_tools 순서, 보이는 순서는 TOOL_DISPLAY_ORDER)
    const Application::ToolMenuInfo& Application::GetToolMenuInfo(std::size_t index) noexcept
    {
        static constexpr std::array<ToolMenuInfo, TOOL_COUNT> TOOL_MENU_INFOS{ {   // 도구별 메뉴 · 머리말 문구 (m_tools 순서)
            { L"▤", L"귀속재료", L"귀속재료 계산기", L"우리 원정대 재료, 전부 얼마일까?", GROUP_ROSTER },   // 귀속재료 (내 원정대)
            { L"◆", L"보석", L"보석 최저가", L"지금 보석이 얼마일까?", GROUP_MARKET },   // 보석 (시세)
            { L"▲", L"낙원력", L"낙원력 트래커", L"이번 주 누가 아직 안 했지?", GROUP_ROSTER },   // 낙원력 (내 원정대)
            { L"↗", L"유각", L"유각 시세", L"유물 각인서, 지금 사도 될까?", GROUP_MARKET },   // 유각 (시세)
            { L"✦", L"주문서", L"마력 주입 주문서", L"내 부위에 맞는 주문서가 얼마일까?", GROUP_MARKET },   // 주문서 (시세)
            { L"▣", L"강화책", L"강화책 시세", L"재련 보조 재료, 어떤 게 쌀까?", GROUP_MARKET },   // 강화책 (시세)
            { L"◈", L"젬", L"젬 시세", L"내 귀속 젬까지 치면 얼마일까?", GROUP_MARKET },   // 젬 (시세)
            { L"⚔", L"전투력", L"전투력 시뮬레이터", L"다음에 뭘 올리면 가장 이득일까?", GROUP_CALCULATOR },   // 전투력 (계산)
            { L"⚒", L"재련", L"재련 시뮬레이터", L"목표 단계까지 골드가 얼마나 들까?", GROUP_CALCULATOR },   // 재련 (계산)
            { L"◎", L"마력 주입", L"마력 주입 계산기", L"원하는 옵션까지 얼마나 들까?", GROUP_CALCULATOR },   // 마력 주입 (계산)
            { L"⚙", L"오버레이", L"오버레이 · 인식 설정", L"게임 위에 뭘 띄울까?", GROUP_IN_GAME },   // 오버레이 · 인식 설정 (게임 중)
            { L"★", L"프론티어", L"가디언 프론티어 보상", L"이번 주 원정대가 받을 보상은?", GROUP_ROSTER }   // 가디언 프론티어 보상 (내 원정대)
        } };   // { 아이콘, 메뉴 이름, 머리말 제목, 한 줄 질문, 묶음 번호 }

        // 탭을 추가 · 이동했을 때 표가 어긋나지 않게 컴파일 시간에 검사
        static_assert(!TOOL_MENU_INFOS.back().m_menuName.empty(), "도구 메뉴 문구 수가 도구 수보다 적어요");
        static_assert(GROUP_NAMES.size() == TOOL_GROUP_COUNT, "메뉴 묶음 이름 수가 묶음 수와 달라요");   // 묶음을 늘리고 이름을 빠뜨리면 여기서 걸림
        static_assert([]   // 보이는 순서표 검사: 모든 도구가 한 번씩, 같은 묶음끼리 이어지는지
        {
            std::array<bool, TOOL_COUNT> isListed{};             // 도구마다 순서표에 나왔는지
            std::size_t previousGroup{};                         // 앞 항목의 묶음 번호 (첫 묶음은 0)
            for (const std::size_t tool : TOOL_DISPLAY_ORDER)    // 보이는 순서대로
            {
                if (tool >= TOOL_COUNT || isListed[tool]) return false;                  // 범위 밖 · 두 번 나옴
                const std::size_t group{ TOOL_MENU_INFOS[tool].m_group };                // 이 도구의 묶음
                if (group < previousGroup || group >= TOOL_GROUP_COUNT) return false;    // 묶음이 흩어짐 · 없는 묶음
                isListed[tool] = true;                                                   // 나옴 표시
                previousGroup = group;                                                   // 다음 비교용
            }
            return true;   // 모든 도구가 한 번씩, 묶음 순서대로
        }(), "TOOL_DISPLAY_ORDER에 빠지거나 겹친 도구가 있거나 묶음이 이어지지 않아요");   // 순서표가 어긋나면 여기서 걸림

        return TOOL_MENU_INFOS[std::min(index, TOOL_COUNT - 1)];   // 범위를 벗어나도 안전하게
    }

    // 화면이 지난번과 같으면 그리지 않고 false (마지막 화면이 그대로 남아 있음 → 가만히 있을 때 CPU · GPU를 쓰지 않음)
    bool Application::Render(bool isForced)
    {
        if (!m_renderer || !m_notifier) return false;   // 그릴 준비가 안 됨

        Core::FrameSignature signature{ *m_renderer };   // 실제로 그리지 않고 내용만 요약
        PaintFrame(signature);
        if (!isForced && m_frameSignature == signature.GetValue()) return false;   // 지난 화면과 같음
        if (!m_renderer->BeginFrame()) return false;     // 이번에는 그릴 수 없음 (다음 프레임에 다시)

        PaintFrame(*m_renderer);                         // 실제로 그리기
        m_renderer->EndFrame();                          // 화면에 내보내기
        m_frameSignature = signature.GetValue();         // 지금 화면 기억
        m_sinceRenderSeconds = 0.0;                      // 마지막으로 그린 시각부터 다시 셈
        return true;
    }

    void Application::PaintFrame(Core::Renderer& renderer)
    {
        renderer.Clear(Theme::BACKGROUND_COLOR);   // 전체 배경

        // 1) 선택한 탭 내용
        const Core::RectF contentRect{ GetContentRect() };   // 왼쪽 메뉴 · 머리말을 뺀 영역
        GetVisibleTool().Render(renderer, contentRect);   // 탭 화면 그리기 (미니 모드로 띄운 탭이면 안내만)

        // 2) 페이지 머리말 (큰 제목 · 한 줄 질문)
        RenderPageHeader(renderer);

        // 3) 탭 전환 직후: 머리말 · 내용 위에 배경색을 덮었다가 걷어 냄 (페이드 인)
        if (m_contentFade > NO_FADE)
        {
            const Core::RectF pageRect{ SIDEBAR_WIDTH, 0.0f, renderer.GetWidth(), renderer.GetHeight() };   // 머리말 + 내용 영역
            renderer.FillRect(pageRect, Core::WithAlpha(Theme::BACKGROUND_COLOR, m_contentFade));   // 배경색을 점점 투명하게
        }

        // 4) 왼쪽 메뉴는 내용 위에 그려서 항상 보이게
        RenderSidebar(renderer);

        // 5) 대화상자 · 알림은 맨 위
        m_notifier->Render(renderer, GetScreenRect());
    }

    void Application::RenderSidebar(Core::Renderer& renderer)
    {
        static_assert(NAV_TOP + GetNavHeight(MIN_NAV_SIZES, TOOL_COUNT, TOOL_GROUP_COUNT) + BOTTOM_AREA_HEIGHT <= MIN_CLIENT_HEIGHT,   // 가장 좁은 메뉴 + 아래 구역이 창 최소 높이에 들어가는지
            "창 최소 높이에서 메뉴 항목과 아래 버튼이 겹쳐요");   // 도구를 추가하면 여기서 걸림

        const float height{ renderer.GetHeight() };   // 창 높이
        renderer.FillRect(Core::RectF{ 0.0f, 0.0f, SIDEBAR_WIDTH, height }, Theme::SIDEBAR_BACK_COLOR);   // 메뉴 바탕

        // ===== 로고 (프로그램 아이콘 + "LOATOOL") =====
        const Core::RectF logoIcon{ LOGO_ICON_LEFT, LOGO_TOP, LOGO_ICON_LEFT + LOGO_ICON_SIZE, LOGO_TOP + LOGO_ICON_SIZE };   // 아이콘 영역
        if (m_logoImage) renderer.DrawImage(*m_logoImage, logoIcon, LOGO_ICON_OPACITY);   // 프로그램 아이콘
        else                                                                                 // 아이콘을 못 읽으면 글자 로고
        {
            renderer.FillRoundedRect(logoIcon, LOGO_ICON_RADIUS, Theme::ACCENT_COLOR);   // 청록 정사각형
            renderer.DrawString(LOGO_ICON_TEXT, logoIcon, Theme::ACCENT_TEXT_COLOR, LOGO_ICON_STYLE);   // 아이콘 안 글자
        }
        renderer.DrawString(LOGO_TITLE_TEXT, Core::RectF{ logoIcon.m_right + LOGO_TEXT_GAP, logoIcon.m_top, SIDEBAR_WIDTH, logoIcon.m_bottom },   // 로고 아이콘 오른쪽 자리
            Theme::HEADER_TEXT_COLOR, LOGO_TITLE_STYLE);   // "LOATOOL"

        // ===== 선택 표시 (청록으로 꽉 찬 바탕, m_indicatorPosition을 따라 미끄러지듯 이동, 검색으로 숨었으면 그리지 않음) =====
        const bool isActiveVisible{ std::ranges::find(m_visibleTools, m_activeIndex) != m_visibleTools.end() };   // 선택 도구가 목록에 있는지
        const Core::RectF firstRect{ GetTabRect(0) };   // 첫 항목 영역 (좌우 위치 · 높이 기준)
        const float itemHeight{ firstRect.m_bottom - firstRect.m_top };   // 항목 높이
        const float indicatorTop{ GetIndicatorTop() };   // 선택 표시 위쪽
        if (isActiveVisible)
        {
            renderer.FillRoundedRect(Core::RectF{ firstRect.m_left, indicatorTop, firstRect.m_right, indicatorTop + itemHeight },   // 미끄러지는 위치에 항목과 같은 크기로
                Theme::CORNER_RADIUS, Theme::ACCENT_COLOR);   // 청록 바탕
        }

        // 검색 결과가 없으면 안내 (해결 방법: Esc로 검색어 지우기)
        if (m_visibleTools.empty())
        {
            renderer.DrawString(TOOL_SEARCH_EMPTY_TEXT, Core::RectF{ firstRect.m_left + NAV_LABEL_INSET, firstRect.m_top, firstRect.m_right, firstRect.m_bottom },   // 첫 항목이 있던 자리에 안내
                Theme::MUTED_TEXT_COLOR, INACTIVE_TAB_STYLE);   // 회색 안내
        }

        // ===== 묶음 이름 + 도구 항목 (아이콘 + 짧은 이름) — 검색어에 맞는 도구만 =====
        const float labelHeight{ GetNavSizes(height, TOOL_COUNT, TOOL_GROUP_COUNT).m_labelHeight };   // 묶음 이름 줄 높이
        for (std::size_t position{}; position < m_visibleTools.size(); ++position)
        {
            const std::size_t index{ m_visibleTools[position] };   // 도구 번호
            const ToolMenuInfo& info{ GetToolMenuInfo(index) };    // 메뉴 문구
            const Core::RectF tabRect{ GetTabRect(position) };     // 항목 영역 (보이는 순서 기준)
            const bool isActive{ index == m_activeIndex };         // 선택한 탭인지

            if (IsGroupStart(position))   // 묶음 첫 항목 위에 묶음 이름
            {
                renderer.DrawString(GROUP_NAMES[info.m_group], Core::RectF{ tabRect.m_left + NAV_LABEL_INSET, tabRect.m_top - labelHeight, tabRect.m_right, tabRect.m_top },   // 첫 항목 바로 위 이름 줄
                    Theme::MUTED_TEXT_COLOR, GROUP_NAME_STYLE);   // 회색 묶음 이름
            }

            // 선택 표시가 이 항목을 절반 넘게 덮고 있으면 어두운 글자 (미끄러지는 동안에도 글자가 읽히게)
            const bool isCovered{ isActiveVisible && std::abs(indicatorTop - tabRect.m_top) < itemHeight * HALF };
            if (!isCovered && m_hoverIndex == index)   // 선택 표시가 덮은 항목은 마우스를 올려도 그대로
            {
                renderer.FillRoundedRect(tabRect, Theme::CORNER_RADIUS, Core::WithAlpha(Theme::ACCENT_COLOR, Theme::NAV_HOVER_ALPHA));   // 마우스를 올린 항목
            }

            const Core::Color& textColor{ isCovered ? Theme::ACCENT_TEXT_COLOR : Theme::TEXT_COLOR };   // 아이콘 · 이름 색
            renderer.DrawString(info.m_icon, Core::RectF{ tabRect.m_left + NAV_ICON_LEFT, tabRect.m_top,   // 항목 왼쪽 아이콘 칸
                tabRect.m_left + NAV_ICON_LEFT + NAV_ICON_WIDTH, tabRect.m_bottom }, textColor, NAV_ICON_STYLE);   // 아이콘
            renderer.DrawString(info.m_menuName, Core::RectF{ tabRect.m_left + NAV_TEXT_LEFT, tabRect.m_top,   // 아이콘 오른쪽 이름 칸
                tabRect.m_right - NAV_TEXT_RIGHT_PADDING, tabRect.m_bottom }, textColor, isActive ? ACTIVE_TAB_STYLE : INACTIVE_TAB_STYLE);   // 짧은 이름
        }

        // ===== 검색칸 · 아래 버튼 · API 상태와 버전 =====
        LayoutHeader();                     // 창 높이가 바뀌면 버튼이 따라 움직임
        m_headerHost.Render(renderer);   // 도구 검색칸 · 오버레이 · 문제 보고 · API 키

        const float statusBottom{ height - SIDEBAR_BOTTOM_PADDING };   // 상태 줄 아래
        const Core::RectF statusRect{ SIDEBAR_PADDING, statusBottom - STATUS_HEIGHT, SIDEBAR_WIDTH - SIDEBAR_PADDING, statusBottom };   // 상태 줄 영역
        const Core::Color& statusColor{ m_hasAPIKey ? Theme::NOTICE_SUCCESS_COLOR : Theme::NOTICE_ERROR_COLOR };   // 키가 있으면 초록, 없으면 빨강
        renderer.FillEllipse(Core::PointF{ statusRect.m_left + STATUS_DOT_LEFT, (statusRect.m_top + statusRect.m_bottom) * HALF },   // 상태 줄 왼쪽 가운데
            STATUS_DOT_RADIUS, STATUS_DOT_RADIUS, statusColor);   // 상태 점
        const std::wstring versionText{ Core::TextEncoding::UTF8ToWide(Core::APPConstants::APP_VERSION) };   // 현재 버전
        const std::wstring statusText{ m_hasAPIKey ? std::format(STATUS_READY_FORMAT, versionText) : std::format(STATUS_MISSING_FORMAT, versionText) };   // "API 연결됨 · v1.20.0"
        PageLayout::DrawFittedString(renderer, statusText, Core::RectF{ statusRect.m_left + STATUS_TEXT_LEFT, statusRect.m_top, statusRect.m_right, statusRect.m_bottom },   // 점 오른쪽 자리 (길면 글자를 줄임)
            Theme::MUTED_TEXT_COLOR, STATUS_STYLE, Theme::FONT_SIZE_TINY);   // 상태 글자
    }

    void Application::RenderPageHeader(Core::Renderer& renderer)
    {
        const float width{ renderer.GetWidth() };   // 창 너비
        renderer.FillRect(Core::RectF{ SIDEBAR_WIDTH, 0.0f, width, PAGE_HEADER_HEIGHT }, Theme::BACKGROUND_COLOR);   // 탭 내용이 넘쳐도 머리말이 깨끗하게

        const Core::RectF page{ PageLayout::GetPageArea(GetContentRect()) };   // 본문과 같은 좌우 위치 (넓은 창에서도 제목과 카드 왼쪽이 맞음)
        const Core::RectF column{ page.m_left, PAGE_TITLE_TOP, page.m_right, PAGE_TITLE_TOP + PAGE_TITLE_HEIGHT };   // 제목 줄
        const ToolMenuInfo& info{ GetToolMenuInfo(m_activeIndex) };   // 지금 도구 문구
        renderer.DrawString(info.m_pageTitle, column, Theme::HEADER_TEXT_COLOR, PAGE_TITLE_STYLE);   // 큰 제목

        const float titleWidth{ renderer.MeasureString(info.m_pageTitle, PAGE_TITLE_STYLE, column.m_right - column.m_left).m_width };   // 제목 너비
        PageLayout::DrawFittedString(renderer, info.m_question, Core::RectF{ column.m_left + titleWidth + PAGE_QUESTION_GAP, column.m_top + PAGE_QUESTION_DROP,   // 제목 바로 오른쪽, 글자 밑선을 맞춰 조금 아래로
            column.m_right, column.m_bottom + PAGE_QUESTION_DROP }, Theme::MUTED_TEXT_COLOR, PAGE_QUESTION_STYLE, Theme::FONT_SIZE_TAB);   // 회색 질문 (크기는 그대로, 넘치면 끝을 생략)
    }

    // 도구 검색칸(로고 아래)과 메뉴 아래 버튼 배치 (아래에서 위로: 상태 줄 → [문제 보고][API 키] → 오버레이)
    void Application::LayoutHeader()
    {
        const float left{ SIDEBAR_PADDING };                    // 메뉴 왼쪽
        const float right{ SIDEBAR_WIDTH - SIDEBAR_PADDING };   // 메뉴 오른쪽
        m_toolSearchBox->SetBounds(Core::RectF{ left, SEARCH_BOX_TOP, right, SEARCH_BOX_TOP + SEARCH_BOX_HEIGHT });   // 로고 아래 검색칸

        const float pairTop{ m_renderer->GetHeight() - SIDEBAR_BOTTOM_PADDING - STATUS_HEIGHT - STATUS_GAP - BOTTOM_BUTTON_HEIGHT };   // 나란한 두 버튼 위쪽
        const float pairWidth{ (right - left - BOTTOM_BUTTON_GAP) * HALF };   // 버튼 하나 너비
        m_reportButton->SetBounds(Core::RectF{ left, pairTop, left + pairWidth, pairTop + BOTTOM_BUTTON_HEIGHT });      // 왼쪽 [문제 보고]
        m_apiKeyButton->SetBounds(Core::RectF{ right - pairWidth, pairTop, right, pairTop + BOTTOM_BUTTON_HEIGHT });    // 오른쪽 [API 키]

        const float overlayTop{ pairTop - BOTTOM_BUTTON_GAP - BOTTOM_BUTTON_HEIGHT };   // 인게임 오버레이 버튼은 그 위
        m_overlayButton->SetBounds(Core::RectF{ left, overlayTop, right, overlayTop + BOTTOM_BUTTON_HEIGHT });   // 메뉴 너비 전체
    }

    // 보이는 목록에서 앞 항목과 묶음이 다르면 묶음의 첫 항목
    bool Application::IsGroupStart(std::size_t position) const noexcept
    {
        if (position == 0) return true;                         // 첫 항목 (검색 결과가 없을 때의 안내 자리 포함)
        if (position >= m_visibleTools.size()) return false;    // 범위 밖
        return GetToolMenuInfo(m_visibleTools[position]).m_group != GetToolMenuInfo(m_visibleTools[position - 1]).m_group;   // 묶음이 바뀜
    }

    // 왼쪽 메뉴의 항목 하나 (묶음 이름 · 묶음 간격을 더하며 위에서부터 쌓음)
    Core::RectF Application::GetTabRect(std::size_t position) const noexcept
    {
        const NavSizes sizes{ GetNavSizes(m_renderer->GetHeight(), TOOL_COUNT, TOOL_GROUP_COUNT) };   // 창 높이에 맞는 높이
        float itemTop{ NAV_TOP + sizes.m_labelHeight };   // 첫 항목 위쪽 (첫 묶음 이름 아래)
        for (std::size_t index{ 1 }; index <= position && index < m_visibleTools.size(); ++index)   // 앞 항목들을 지나며
        {
            itemTop += sizes.m_itemHeight + (IsGroupStart(index) ? sizes.m_groupGap + sizes.m_labelHeight : NAV_ITEM_GAP);   // 새 묶음이면 간격 + 묶음 이름
        }
        return Core::RectF{ SIDEBAR_PADDING, itemTop, SIDEBAR_WIDTH - SIDEBAR_PADDING, itemTop + sizes.m_itemHeight };   // 메뉴 좌우 여백 안쪽
    }

    // 선택 표시 위치: 두 항목 사이 비율만큼 실제 화면 위치를 섞음 (묶음 이름 자리를 건너뛰는 거리까지 부드럽게)
    float Application::GetIndicatorTop() const noexcept
    {
        if (m_visibleTools.empty()) return GetTabRect(0).m_top;                                        // 목록이 비었으면 첫 자리
        const std::size_t lastPosition{ m_visibleTools.size() - 1 };                                   // 마지막 항목
        const float position{ std::clamp(m_indicatorPosition, 0.0f, static_cast<float>(lastPosition)) };   // 검색으로 목록이 짧아져도 범위 안으로
        const std::size_t lower{ static_cast<std::size_t>(position) };                                 // 위쪽 항목
        const std::size_t upper{ std::min(lower + 1, lastPosition) };                                  // 아래쪽 항목
        return std::lerp(GetTabRect(lower).m_top, GetTabRect(upper).m_top, position - static_cast<float>(lower));   // 사이 위치
    }

    // 탭 내용 영역: 왼쪽 메뉴 · 페이지 머리말을 뺀 나머지
    Core::RectF Application::GetContentRect() const noexcept
    {
        const float left{ SIDEBAR_WIDTH + CONTENT_INSET };   // 왼쪽 메뉴 오른쪽
        const float right{ std::max(left, m_renderer->GetWidth() - CONTENT_INSET) };   // 창 오른쪽 여백
        return PageLayout::GetPageColumn(Core::RectF{ left, PAGE_HEADER_HEIGHT, right, std::max(PAGE_HEADER_HEIGHT, m_renderer->GetHeight()) });   // 넓은 창에서는 가운데 정렬 열 (창이 아주 작아도 뒤집히지 않게)
    }

    Core::RectF Application::GetScreenRect() const noexcept
    {
        return Core::RectF{ 0.0f, 0.0f, m_renderer->GetWidth(), m_renderer->GetHeight() };   // 창 안쪽 전체
    }

    std::optional<std::size_t> Application::FindTabAt(float x, float y) const noexcept
    {
        for (std::size_t position{}; position < m_visibleTools.size(); ++position)
        {
            if (GetTabRect(position).Contains(x, y)) return m_visibleTools[position];   // 보이는 순서 → 도구 번호
        }
        return std::nullopt;   // 묶음 이름 · 빈 곳
    }

    // 왼쪽 메뉴 · 페이지 머리말 안이면 화면 틀 (탭 내용으로 입력을 보내지 않음)
    bool Application::IsInHeader(float x, float y) const noexcept
    {
        return x < SIDEBAR_WIDTH || y < PAGE_HEADER_HEIGHT;   // 메뉴 너비 안이거나 머리말 아래 경계보다 위
    }
}
