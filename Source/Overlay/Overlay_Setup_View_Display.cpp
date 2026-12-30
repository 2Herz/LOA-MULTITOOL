module LostArkMultiTool.Views.OverlaySetupView;  // 오버레이 · 인식 설정 화면 모듈 구현 (히어로 띠: 인식 상태 · 보조 숫자)

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.Renderer;  // 색 형식 가져오기
import LostArkMultiTool.Views.OverlayManager;  // 오버레이 요소 형식 가져오기
import LostArkMultiTool.Views.PageLayout;  // 히어로 · KPI 형식 가져오기
import LostArkMultiTool.Views.Theme;  // 색 가져오기
import LostArkMultiTool.Views.VisionManager;  // 현재 캐릭터 · 화면 인식 상태 형식 가져오기
import LostArkMultiTool.Vision.ScreenWatcher;  // 감시 상태 가져오기

// Overlay_Setup_View.cpp에서 옮김 (문구 · 색 · 조건은 그대로)
namespace LostArkMultiTool::Views  // 화면 네임스페이스 시작
{
    namespace  // 이 파일 전용 상수
    {
        using OverlaySetupText::NONE_TEXT;           // 값이 없을 때 글자 (Overlay_Setup_View.ixx, 두 구현 파일이 함께 씀)
        using OverlaySetupText::SHORTCUT_EDIT_KEY;   // 조작 모드 단축키 글자

        // ===== 히어로 · KPI =====
        constexpr std::wstring_view HERO_LABEL{ L"인식 상태" };                                // 히어로 이름
        constexpr std::wstring_view HERO_OFF_VALUE{ L"꺼짐" };                                 // 화면 인식을 안 켬
        constexpr std::wstring_view HERO_OFF_SUB{ L"[인식 설정]에서 켤 수 있어요" };   // 꺼짐일 때 할 일
        constexpr std::wstring_view HERO_WATCHING_VALUE{ L"정상" };                            // 감시 중
        constexpr std::wstring_view HERO_WATCHING_SUB{ L"게임 화면을 읽고 있어요" };   // 정상일 때 설명
        constexpr std::wstring_view HERO_NO_GAME_VALUE{ L"게임 창 없음" };                     // 게임 창을 못 찾음
        constexpr std::wstring_view HERO_NO_GAME_SUB{ L"게임을 켜면 자동으로 찾아요" };   // 게임 창이 없을 때 설명
        constexpr std::wstring_view HERO_BACKGROUND_VALUE{ L"쉬는 중" };                       // 게임이 맨 앞이 아님
        constexpr std::wstring_view HERO_BACKGROUND_SUB{ L"게임이 맨 앞일 때 읽어요" };   // 쉬는 중일 때 설명
        constexpr std::wstring_view HERO_UNSUPPORTED_VALUE{ L"지원 안 함" };                   // 창 캡처 · OCR 없음
        constexpr std::wstring_view HERO_ERROR_VALUE{ L"캡처 오류" };                          // 다음 주기에 다시 시도
        constexpr std::wstring_view HERO_DETAIL_SUB{ L"[인식 설정]에서 이유를 볼 수 있어요" };  // 긴 설명은 인식 정보 카드에
        constexpr std::wstring_view HERO_STOPPED_VALUE{ L"멈춤" };                             // 감시기가 아직 안 돎
        constexpr std::wstring_view HERO_STOPPED_SUB{ L"[다시 찾기]를 눌러 보세요" };   // 멈췄을 때 할 일
        constexpr std::wstring_view KPI_PANEL_LABEL{ L"켜진 패널" };                           // KPI 1
        constexpr std::wstring_view KPI_PANEL_FORMAT{ L"{} / {}" };                            // 표시로 켠 수 / 전체
        constexpr std::wstring_view KPI_OVERLAY_ON_SUB{ L"오버레이 켜짐" };   // KPI 1 설명: 켜짐
        constexpr std::wstring_view KPI_OVERLAY_OFF_SUB{ L"오버레이가 꺼져 있어요" };   // KPI 1 설명: 꺼짐 (패널을 켜도 안 보임)
        constexpr std::wstring_view KPI_CHARACTER_LABEL{ L"현재 캐릭터" };                     // KPI 2
        constexpr std::wstring_view KPI_CHARACTER_FORMAT{ L"{} · {:.2f}" };                    // 직업 · 아이템 레벨
        constexpr std::wstring_view KPI_LEVEL_FORMAT{ L"Lv.{:.2f}" };                          // 직업을 모를 때
        constexpr std::wstring_view KPI_CHECKING_VALUE{ L"확인 중" };                          // 아직 못 알아봄
        constexpr std::wstring_view KPI_CHECKING_SUB{ L"이름표나 정보 창(P)" };                // 보여 줄 것
        constexpr std::wstring_view KPI_NO_ROSTER_SUB{ L"원정대 동기화 필요" };                // 원정대가 없음
        constexpr std::wstring_view KPI_VISION_OFF_SUB{ L"화면 인식 꺼짐" };                   // 인식을 안 켬
        constexpr std::wstring_view KPI_EDIT_LABEL{ L"조작 모드" };                            // KPI 3
        constexpr std::wstring_view KPI_EDITING_SUB{ L"편집 중" };                             // 패널을 옮길 수 있음
        constexpr std::wstring_view KPI_LOCKED_SUB{ L"잠김" };                                 // 클릭이 게임으로 지나감
    }

    // 히어로: 화면 인식이 지금 되고 있는지
    PageLayout::HeroCard OverlaySetupView::BuildHero() const
    {
        const auto make = [](std::wstring_view value, std::wstring_view sub, const Core::Color& color)   // 히어로 하나
            { return PageLayout::HeroCard{ std::wstring{ HERO_LABEL }, std::wstring{ value }, std::wstring{ sub }, color }; };   // 이름은 늘 "인식 상태"
        if (!m_snapshot.m_isVisionEnabled || !m_snapshot.m_vision) return make(HERO_OFF_VALUE, HERO_OFF_SUB, Theme::MUTED_TEXT_COLOR);   // 꺼짐
        switch (m_snapshot.m_vision->m_status.m_state)                                                   // 감시 상태별
        {
        case Vision::WatcherState::WATCHER_WATCHING:    return make(HERO_WATCHING_VALUE, HERO_WATCHING_SUB, Theme::NOTICE_SUCCESS_COLOR);   // 정상 (초록)
        case Vision::WatcherState::WATCHER_NO_GAME:     return make(HERO_NO_GAME_VALUE, HERO_NO_GAME_SUB, Theme::CAUTION_TEXT_COLOR);   // 게임 창 없음 (주의 색)
        case Vision::WatcherState::WATCHER_BACKGROUND:  return make(HERO_BACKGROUND_VALUE, HERO_BACKGROUND_SUB, Theme::CAUTION_TEXT_COLOR);   // 쉬는 중 (주의 색)
        case Vision::WatcherState::WATCHER_UNSUPPORTED: return make(HERO_UNSUPPORTED_VALUE, HERO_DETAIL_SUB, Theme::CAUTION_TEXT_COLOR);   // 지원 안 함 (주의 색)
        case Vision::WatcherState::WATCHER_ERROR:       return make(HERO_ERROR_VALUE, HERO_DETAIL_SUB, Theme::CAUTION_TEXT_COLOR);   // 캡처 오류 (주의 색)
        case Vision::WatcherState::WATCHER_STOPPED:     break;                                           // 아래
        }
        return make(HERO_STOPPED_VALUE, HERO_STOPPED_SUB, Theme::MUTED_TEXT_COLOR);                      // 멈춤
    }

    // KPI 3칸: 켜진 패널 · 현재 캐릭터 · 조작 모드 단축키
    std::vector<PageLayout::KpiItem> OverlaySetupView::BuildKpis() const
    {
        const auto shownCount = std::ranges::count_if(m_snapshot.m_elements, &OverlayElementInfo::m_isVisible);   // [표시]로 켠 패널 수
        std::vector<PageLayout::KpiItem> items;                                                          // 결과
        items.push_back(PageLayout::KpiItem{ std::wstring{ KPI_PANEL_LABEL }, std::format(KPI_PANEL_FORMAT, shownCount, m_snapshot.m_elements.size()),   // 이름 · 켠 수 / 전체
            std::wstring{ m_snapshot.m_isOverlayEnabled ? KPI_OVERLAY_ON_SUB : KPI_OVERLAY_OFF_SUB },   // 오버레이 전체가 켜졌는지
            m_snapshot.m_isOverlayEnabled ? Theme::MUTED_TEXT_COLOR : Theme::CAUTION_TEXT_COLOR });      // 켜진 패널

        const CurrentCharacterSummary& character = m_snapshot.m_character;                               // 현재 캐릭터
        PageLayout::KpiItem characterItem{ std::wstring{ KPI_CHARACTER_LABEL }, std::wstring{ NONE_TEXT }, std::wstring{ KPI_VISION_OFF_SUB } };   // 인식 꺼짐
        switch (character.m_state)                                                                       // 상태별
        {
        case CurrentCharacterState::CHARACTER_VISION_OFF: break;                                         // 기본값 그대로
        case CurrentCharacterState::CHARACTER_NO_ROSTER:  characterItem.m_sub = KPI_NO_ROSTER_SUB; break;   // 원정대 없음
        case CurrentCharacterState::CHARACTER_CHECKING:   characterItem.m_value = KPI_CHECKING_VALUE; characterItem.m_sub = KPI_CHECKING_SUB; break;   // 확인 중
        case CurrentCharacterState::CHARACTER_KNOWN:                                                     // 확인됨
            characterItem.m_value = character.m_name;                                                    // 이름
            characterItem.m_sub = character.m_itemLevel <= 0.0 ? character.m_className                   // 레벨을 모르면 직업만
                : character.m_className.empty() ? std::format(KPI_LEVEL_FORMAT, character.m_itemLevel) : std::format(KPI_CHARACTER_FORMAT, character.m_className, character.m_itemLevel);   // 직업을 모르면 레벨만, 알면 직업 · 레벨
            break;
        }
        items.push_back(std::move(characterItem));                                                       // 현재 캐릭터
        items.push_back(PageLayout::KpiItem{ std::wstring{ KPI_EDIT_LABEL }, std::wstring{ SHORTCUT_EDIT_KEY },   // 이름 · 조작 모드 단축키
            std::wstring{ m_snapshot.m_isEditing ? KPI_EDITING_SUB : KPI_LOCKED_SUB }, m_snapshot.m_isEditing ? Theme::ACCENT_COLOR : Theme::MUTED_TEXT_COLOR });   // 조작 모드
        return items;                                                                                    // 세 칸
    }
}
