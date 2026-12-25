module LostArkMultiTool.Views.DamagePanel;  // 오버레이 딜 지분 패널 모듈 구현

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.Input;  // 입력 이벤트 가져오기
import LostArkMultiTool.Core.Renderer;  // 렌더러 가져오기
import LostArkMultiTool.Views.BossPanel;  // 조 · 억 · 만 단위 글자 가져오기
import LostArkMultiTool.Views.OverlayPanel;  // 패널 기반 가져오기
import LostArkMultiTool.Views.Theme;  // 색 가져오기

namespace LostArkMultiTool::Views  // 화면 네임스페이스 시작
{
    namespace  // 이 파일 전용 상수
    {
        constexpr float DEFAULT_WIDTH{ 300.0f };          // 기본 가로
        // 줄 배치 (예전 크기 = 세 줄, 새 기본 크기 = 네 줄)
        struct DamageLayout
        {
            float m_heroHeight{};        // 지분 % · 인분 줄 높이
            float m_heroFontSize{};      // 지분 % 글자 크기
            float m_portionFontSize{};   // 인분 글자 크기
            float m_stageHeight{};       // 단계 줄 높이 (0 = 따로 없이 첫 줄 오른쪽에 두 줄로)
            float m_basisHeight{};       // 기준 · 최대 체력 대비 줄 높이
            float m_amountHeight{};      // 피해량 · DPS 줄 높이
            float m_amountFontSize{};    // 피해량 · DPS 글자 크기

            [[nodiscard]] constexpr float GetHeight() const noexcept { return m_heroHeight + m_stageHeight + m_basisHeight + m_amountHeight; }   // 내용 높이
        };
        constexpr DamageLayout COMPACT_LAYOUT{ 35.0f, 26.0f, 16.0f, 0.0f, 16.0f, 20.0f, 14.0f };   // 예전에 저장한 크기 (내용 71 → 패널 109 그대로)
        constexpr DamageLayout ROOMY_LAYOUT{ 43.0f, 32.0f, 18.0f, 20.0f, 17.0f, 24.0f, 18.0f };    // 새 기본 크기 (내용 104 → 패널 142)
        constexpr float DEFAULT_HEIGHT{ OverlayPanel::FRAME_HEIGHT + ROOMY_LAYOUT.GetHeight() };   // 기본 세로 (142)
        constexpr float HEIGHT_TOLERANCE{ 0.5f };         // 높이 비교 여유 (저장 · 계산 오차)
        constexpr float PORTION_GAP{ 8.0f };              // 지분 %와 인분 사이
        constexpr float STAGE_GAP{ 8.0f };                // 단계 이름과 다음 단계까지 사이
        constexpr float BUTTON_WIDTH{ 54.0f };            // 단추 가로
        constexpr float BUTTON_HEIGHT{ 18.0f };           // 단추 세로
        constexpr float BUTTON_RADIUS{ 5.0f };            // 단추 모서리
        constexpr float BORDER_WIDTH{ 1.0f };             // 테두리 두께
        constexpr float HOVER_ALPHA{ 0.30f };             // 마우스 올림 바탕 투명도
        constexpr float BUTTON_BACK_ALPHA{ 0.12f };       // 단추 바탕 투명도
        constexpr float NOTE_FONT_SIZE{ 14.0f };          // 안내 글자 크기
        constexpr float DETAIL_FONT_SIZE{ 12.0f };        // 기준 · 다음 단계까지 글자 크기
        constexpr float STAGE_FONT_SIZE{ 14.0f };         // 단계 글자 크기
        constexpr float BUTTON_FONT_SIZE{ 11.0f };        // 단추 글자 크기
        constexpr float HALF{ 0.5f };                     // 절반
        constexpr double REFRESH_SECONDS{ 0.3 };          // 값 다시 받는 간격
        constexpr double PERCENT{ 100.0 };                // 백분율
        constexpr double MAX_SHARE{ 1.0 };                // 지분 상한 (읽은 시각 차이로 100%를 넘지 않게)
        constexpr int DEALERS_EIGHT{ 6 };                 // 8인 딜러 수
        constexpr int DEALERS_FOUR{ 3 };                  // 4인 딜러 수
        constexpr std::array<double, 2> STAGE_EIGHT{ 0.15, 0.20 };   // 8인 단계 기준 (강투 · 잔혈)
        constexpr std::array<double, 2> STAGE_FOUR{ 0.30, 0.40 };    // 4인 단계 기준
        constexpr std::array<std::wstring_view, 3> STAGE_NAMES{ L"투사", L"강투", L"잔혈" };   // 단계 이름
        constexpr std::wstring_view TITLE_TEXT{ L"딜 지분" };                                    // 제목
        constexpr std::wstring_view TITLE_FORMAT{ L"딜 지분 · {}인" };                           // 제목 + 인원
        constexpr std::wstring_view TITLE_AUTO_FORMAT{ L"딜 지분 · {}인 (자동)" };               // 화면에서 알아본 인원
        constexpr std::int64_t TRILLION{ 1'000'000'000'000 };                                    // 조
        constexpr std::int64_t HUNDRED_MILLION{ 100'000'000 };                                   // 억
        constexpr std::int64_t TEN_THOUSAND{ 10'000 };                                           // 만
        constexpr std::wstring_view SHORT_FORMAT{ L"{:.2f}{}" };                                 // "854.51억"
        constexpr std::wstring_view DAMAGE_LABEL{ L"내 피해량" };                                // 아래 줄 왼쪽 이름
        constexpr std::wstring_view DPS_LABEL{ L"DPS" };                                         // 아래 줄 오른쪽 이름
        constexpr std::wstring_view SHARE_FORMAT{ L"{:.2f}%" };                                  // 깎인 체력 대비 지분 (가장 크게)
        constexpr std::wstring_view PORTION_FORMAT{ L"{:.2f}인분" };                             // 몇 인분
        constexpr std::wstring_view BASIS_FORMAT{ L"깎인 체력 기준  ·  최대 체력의 {:.2f}%" };     // 큰 숫자의 기준 · 최대 체력 대비
        constexpr std::wstring_view NEXT_STAGE_FORMAT{ L"{}까지 {:.2f}%p" };                     // 다음 단계까지 모자란 지분
        constexpr std::wstring_view NO_BOSS_TEXT{ L"보스 체력을 읽으면 지분을 계산해요" };          // 보스 없음
        constexpr std::wstring_view NO_DAMAGE_TEXT{ L"아직 피해량이 없어요" };                     // 피해량 없음
        constexpr std::wstring_view EMPTY_VALUE_TEXT{ L"-" };                                    // 값 없음
        constexpr std::wstring_view SIZE_BUTTON_FORMAT{ L"{}인 ⇄" };                             // 인원 단추
        constexpr Core::TextStyle NOTE_STYLE{ NOTE_FONT_SIZE };                                                             // 안내
        constexpr Core::TextStyle DETAIL_STYLE{ DETAIL_FONT_SIZE };                                                         // 기준 · 다음 단계까지
        constexpr Core::TextStyle STAGE_STYLE{ STAGE_FONT_SIZE, Core::FontWeight::BOLD };                                   // 단계
        constexpr Core::TextStyle BUTTON_STYLE{ BUTTON_FONT_SIZE, Core::FontWeight::BOLD, Core::TextAlign::CENTER };        // 단추

        // 지금 내용 높이에 맞는 배치
        [[nodiscard]] const DamageLayout& SelectLayout(float contentHeight) noexcept
        {
            return contentHeight >= ROOMY_LAYOUT.GetHeight() - HEIGHT_TOLERANCE ? ROOMY_LAYOUT : COMPACT_LAYOUT;   // 새 기본 높이면 네 줄
        }

        // 인원별 단계 기준 (강투 · 잔혈)
        [[nodiscard]] const std::array<double, 2>& GetStageLimits(int raidSize) noexcept
        {
            return raidSize == DamagePanel::RAID_SIZE_FOUR ? STAGE_FOUR : STAGE_EIGHT;   // 4인 · 8인
        }

        // 오른쪽 맞춤으로 바꾼 글자 모양
        [[nodiscard]] constexpr Core::TextStyle ToTrailing(Core::TextStyle style) noexcept
        {
            style.m_align = Core::TextAlign::TRAILING;   // 오른쪽
            return style;                                // 나머지는 그대로
        }

        // 값 → 한국어 단위 글자 (없으면 "-")
        [[nodiscard]] std::wstring FormatAmount(const std::optional<std::int64_t>& value)
        {
            return value ? DamagePanel::FormatShort(*value) : std::wstring{ EMPTY_VALUE_TEXT };   // 전투 분석기처럼 축약
        }

        // 단계 색 (투사 흐리게 · 강투 강조 · 잔혈 금색)
        [[nodiscard]] Core::Color GetStageColor(int stage) noexcept
        {
            constexpr int STAGE_STRONG{ 1 };   // 강투
            if (stage <= 0) return Theme::MUTED_TEXT_COLOR;               // 투사
            return stage == STAGE_STRONG ? Theme::ACCENT_COLOR : Theme::HIGHLIGHT_TEXT_COLOR;   // 강투 · 잔혈
        }
    }

    DamagePanel::DamagePanel(std::function<DamageShareSource()> provider, std::function<int()> getRaidSize, std::function<void(int)> setRaidSize)
        : OverlayPanel{ std::string{ PANEL_ID }, std::wstring{ TITLE_TEXT }, Core::SizeF{ DEFAULT_WIDTH, DEFAULT_HEIGHT }, false }   // 크기 고정 패널
        , m_provider{ std::move(provider) }          // 값 함수
        , m_getRaidSize{ std::move(getRaidSize) }    // 인원 읽기
        , m_setRaidSize{ std::move(setRaidSize) }    // 인원 바꾸기
    {
    }

    std::optional<DamageShare> DamagePanel::Calculate(std::int64_t damage, std::int64_t current, std::int64_t maximum, int raidSize) noexcept
    {
        const std::int64_t depleted = maximum - current;                                       // 깎인 체력
        if (maximum <= 0 || depleted <= 0 || damage < 0) return std::nullopt;                  // 계산할 수 없음
        const bool isFour = raidSize == RAID_SIZE_FOUR;                                        // 4인
        DamageShare share;                                                                     // 결과
        share.m_depletedShare = std::min(static_cast<double>(damage) / static_cast<double>(depleted), MAX_SHARE);   // 깎인 체력 대비
        share.m_maximumShare = std::min(static_cast<double>(damage) / static_cast<double>(maximum), MAX_SHARE);     // 최대 체력 대비
        share.m_portions = share.m_depletedShare * (isFour ? DEALERS_FOUR : DEALERS_EIGHT);   // 몇 인분
        const auto& stages = GetStageLimits(raidSize);                                         // 단계 기준
        share.m_stage = static_cast<int>(std::ranges::count_if(stages, [&share](double limit) { return share.m_depletedShare >= limit; }));   // 넘은 기준 수
        return share;
    }

    std::optional<double> DamagePanel::GetNextStageGap(double depletedShare, int raidSize) noexcept   // 다음 단계까지 모자란 지분 (0 ~ 1)
    {
        for (const double limit : GetStageLimits(raidSize))                                    // 낮은 단계부터
            if (depletedShare < limit) return limit - depletedShare;                           // 아직 못 넘은 첫 기준까지
        return std::nullopt;                                                                   // 가장 높은 단계
    }

    std::wstring DamagePanel::FormatShort(std::int64_t value)
    {
        const auto format = [value](std::int64_t unit, std::wstring_view mark)       // 단위로 나눈 소수 두 자리
            {
                return std::format(SHORT_FORMAT, static_cast<double>(value) / static_cast<double>(unit), mark);
            };
        if (value >= TRILLION) return format(TRILLION, L"조");                       // 1.23조
        if (value >= HUNDRED_MILLION) return format(HUNDRED_MILLION, L"억");         // 854.51억
        if (value >= TEN_THOUSAND) return format(TEN_THOUSAND, L"만");               // 4827.14만
        return std::to_wstring(value);                                                // 그대로
    }

    bool DamagePanel::IsAutoRaidSize() const noexcept
    {
        return m_source.m_boss && m_source.m_boss->m_raidSize.has_value();           // 화면에서 알아봄
    }

    int DamagePanel::GetEffectiveRaidSize() const
    {
        if (IsAutoRaidSize()) return *m_source.m_boss->m_raidSize;                    // 가디언 토벌 · 보스 이름으로 알아본 인원
        return m_getRaidSize ? m_getRaidSize() : RAID_SIZE_EIGHT;                     // 설정
    }

    void DamagePanel::Update(double deltaSeconds)
    {
        SetHeight(SelectLayout(GetUserContentHeight()).GetHeight());           // 저장된 높이에 맞는 배치의 높이 (예전에 저장한 109면 109 그대로, 잘리지 않게 매번 맞춤)
        m_refreshElapsed += deltaSeconds;                                      // 시간 누적
        if (m_hasSource && m_refreshElapsed < REFRESH_SECONDS) return;         // 아직
        m_refreshElapsed = 0.0;                                                // 초기화
        if (m_provider) m_source = m_provider();                               // 값 받기
        m_hasSource = true;                                                    // 받음
    }

    bool DamagePanel::IsContentAvailable() const noexcept
    {
        return m_source.m_combat.has_value();                                  // 전투 분석기가 보일 때만
    }

    std::wstring DamagePanel::GetTitleText() const
    {
        if (IsAutoRaidSize()) return std::format(TITLE_AUTO_FORMAT, GetEffectiveRaidSize());   // "딜 지분 · 4인 (자동)"
        return std::format(TITLE_FORMAT, GetEffectiveRaidSize());                               // "딜 지분 · 8인"
    }

    Core::RectF DamagePanel::GetSizeButtonRect(const Core::RectF& content) const noexcept
    {
        const DamageLayout& layout = SelectLayout(content.GetHeight());                                   // 배치
        const float rowTop = content.m_top + layout.m_heroHeight;                                         // 둘째 줄 (네 줄이면 단계 줄, 세 줄이면 기준 줄)
        const float rowHeight = layout.m_stageHeight > 0.0f ? layout.m_stageHeight : layout.m_basisHeight;   // 그 줄 높이
        const float top = rowTop + (rowHeight - BUTTON_HEIGHT) * HALF;                                    // 세로 가운데
        return Core::RectF{ content.m_right - BUTTON_WIDTH, top, content.m_right, top + BUTTON_HEIGHT };  // 오른쪽 끝 (글자와 안 겹치는 자리)
    }

    void DamagePanel::RenderContent(Core::Renderer& renderer, const Core::RectF& content)
    {
        const DamageLayout& layout = SelectLayout(content.GetHeight());       // 배치
        const bool hasStageRow = layout.m_stageHeight > 0.0f;                 // 단계 줄이 따로 있는지 (새 기본 크기)
        const Core::RectF hero{ content.m_left, content.m_top, content.m_right, content.m_top + layout.m_heroHeight };           // 첫 줄 (지분 · 인분)
        const Core::RectF stageRow{ content.m_left, hero.m_bottom, content.m_right, hero.m_bottom + layout.m_stageHeight };      // 단계 줄
        const Core::RectF basisRow{ content.m_left, stageRow.m_bottom, content.m_right, stageRow.m_bottom + layout.m_basisHeight };   // 기준 줄
        const Core::RectF amountRow{ content.m_left, basisRow.m_bottom, content.m_right, basisRow.m_bottom + layout.m_amountHeight };   // 피해량 · DPS 줄
        const int raidSize = GetEffectiveRaidSize();                          // 인원 (화면에서 알아본 값 먼저)
        const std::optional<std::int64_t> damage = m_source.m_combat ? m_source.m_combat->m_reading.m_damage : std::nullopt;   // 내 피해량
        const std::optional<std::int64_t> dps = m_source.m_combat ? m_source.m_combat->m_reading.m_dps : std::nullopt;         // DPS

        constexpr float DAMAGE_WIDTH_RATIO{ 0.56f };                          // 피해량 칸 너비 비율 (나머지는 DPS)
        const float amountSplit = amountRow.m_left + amountRow.GetWidth() * DAMAGE_WIDTH_RATIO;   // 두 칸 경계
        DrawLabelValue(renderer, Core::RectF{ amountRow.m_left, amountRow.m_top, amountSplit, amountRow.m_bottom }, DAMAGE_LABEL, FormatAmount(damage),   // 마지막 줄 왼쪽 칸
            layout.m_amountFontSize, Theme::HEADER_TEXT_COLOR, Core::TextAlign::LEADING);          // 피해량
        DrawLabelValue(renderer, Core::RectF{ amountSplit, amountRow.m_top, amountRow.m_right, amountRow.m_bottom }, DPS_LABEL, FormatAmount(dps),   // 마지막 줄 오른쪽 칸
            layout.m_amountFontSize, Theme::TEXT_COLOR, Core::TextAlign::TRAILING);                // DPS

        const bool isInteractive = IsInteractive();                                                  // 조작 모드 (단추)
        if (isInteractive)                                                                           // 8인 · 4인 단추
        {
            const Core::RectF button = GetSizeButtonRect(content);
            renderer.FillRoundedRect(button, BUTTON_RADIUS, Core::WithAlpha(Theme::ACCENT_COLOR, m_isHoverButton ? HOVER_ALPHA : BUTTON_BACK_ALPHA));
            renderer.DrawRoundedRect(button, BUTTON_RADIUS, Theme::ACCENT_COLOR, BORDER_WIDTH);
            renderer.DrawString(std::format(SIZE_BUTTON_FORMAT, raidSize), button, Theme::TEXT_COLOR, BUTTON_STYLE);
        }

        const auto share = damage && m_source.m_boss   // 피해량과 보스 체력을 둘 다 읽었을 때만
            ? Calculate(*damage, m_source.m_boss->m_reading.m_current, m_source.m_boss->m_reading.m_maximum, raidSize) : std::nullopt;   // 지분
        if (!share)                                                                                  // 피해량 · 보스가 없거나 아직 안 깎임
        {
            const std::wstring_view note = damage ? NO_BOSS_TEXT : NO_DAMAGE_TEXT;                   // 안내
            renderer.DrawString(note, hero, Theme::MUTED_TEXT_COLOR, FitStyle(renderer, note, NOTE_STYLE, hero.GetWidth()));   // 첫 줄에
            return;
        }

        // 첫 줄: 깎인 체력 대비 지분 (가장 크게, 골드) + 인분
        const Core::TextStyle heroStyle{ layout.m_heroFontSize, Core::FontWeight::BOLD };            // 지분 글꼴
        const Core::TextStyle portionStyle{ layout.m_portionFontSize, Core::FontWeight::BOLD };      // 인분 글꼴
        const std::wstring shareText = std::format(SHARE_FORMAT, share->m_depletedShare * PERCENT);  // "18.60%"
        const float portionLeft = hero.m_left + renderer.MeasureString(shareText, heroStyle, hero.GetWidth()).m_width + PORTION_GAP;   // 지분 바로 오른쪽
        renderer.DrawString(shareText, hero, Theme::HIGHLIGHT_TEXT_COLOR, heroStyle);                // 지분
        renderer.DrawString(std::format(PORTION_FORMAT, share->m_portions),   // "1.12인분"
            AlignBaseline(Core::RectF{ portionLeft, hero.m_top, hero.m_right, hero.m_bottom }, layout.m_heroFontSize, layout.m_portionFontSize), Theme::TEXT_COLOR, portionStyle);   // 인분 (밑선 맞춤)

        // 단계 + 다음 단계까지 (새 기본 크기는 한 줄, 예전 크기는 첫 줄 오른쪽에 두 줄)
        const std::size_t stageIndex = static_cast<std::size_t>(std::clamp(share->m_stage, 0, static_cast<int>(STAGE_NAMES.size()) - 1));   // 단계 번호
        const std::wstring_view stageName = STAGE_NAMES[stageIndex];                                 // 단계 이름
        const float heroMiddle = hero.m_top + hero.GetHeight() * HALF;                               // 첫 줄 가운데 (두 줄로 나눌 자리)
        const auto gap = GetNextStageGap(share->m_depletedShare, raidSize);                          // 다음 단계까지 (가장 높은 단계면 없음)
        const bool isStacked = !hasStageRow && gap.has_value();                                      // 첫 줄 오른쪽에 두 줄로 쌓는지
        if (hasStageRow) renderer.DrawString(stageName, stageRow, GetStageColor(share->m_stage), STAGE_STYLE);   // 단계 (왼쪽)
        else renderer.DrawString(stageName, Core::RectF{ hero.m_left, hero.m_top, hero.m_right, isStacked ? heroMiddle : hero.m_bottom },   // 두 줄로 쌓으면 첫 줄 위쪽 절반만 씀
            GetStageColor(share->m_stage), ToTrailing(STAGE_STYLE));                                 // 단계 (오른쪽 위)
        if (gap)                                                                                     // 다음 단계까지
        {
            const std::wstring gapText = std::format(NEXT_STAGE_FORMAT, STAGE_NAMES[std::min(stageIndex + 1, STAGE_NAMES.size() - 1)], *gap * PERCENT);   // "잔혈까지 1.40%p"
            if (hasStageRow)                                                                         // 단계 이름 오른쪽
            {
                const float gapLeft = stageRow.m_left + renderer.MeasureString(stageName, STAGE_STYLE, stageRow.GetWidth()).m_width + STAGE_GAP;   // 이름 뒤
                renderer.DrawString(gapText, AlignBaseline(Core::RectF{ gapLeft, stageRow.m_top, stageRow.m_right, stageRow.m_bottom }, STAGE_FONT_SIZE, DETAIL_FONT_SIZE), Theme::ACCENT_COLOR, DETAIL_STYLE);   // 다음 단계까지 (단계 이름과 밑선 맞춤)
            }
            else renderer.DrawString(gapText, Core::RectF{ hero.m_left, heroMiddle, hero.m_right, hero.m_bottom }, Theme::ACCENT_COLOR, ToTrailing(DETAIL_STYLE));   // 단계 이름 아래
        }

        // 기준 · 최대 체력 대비 (예전 크기의 조작 모드에서는 이 줄 오른쪽에 단추가 있음)
        const float basisWidth = basisRow.GetWidth() - (isInteractive && !hasStageRow ? BUTTON_WIDTH : 0.0f);   // 글자 너비
        const std::wstring basisText = std::format(BASIS_FORMAT, share->m_maximumShare * PERCENT);   // "깎인 체력 기준 · 최대 체력의 5.12%"
        renderer.DrawString(basisText, Core::RectF{ basisRow.m_left, basisRow.m_top, basisRow.m_left + basisWidth, basisRow.m_bottom }, Theme::MUTED_TEXT_COLOR,   // 조작 모드 단추를 피한 자리
            FitStyle(renderer, basisText, DETAIL_STYLE, basisWidth));                                // 기준 줄
    }

    bool DamagePanel::HandleContentInput(const Core::InputEvent& event, const Core::RectF& content)
    {
        const Core::RectF button = GetSizeButtonRect(content);                                       // 단추 영역
        if (const auto* move = std::get_if<Core::MouseMoveEvent>(&event))                            // 마우스 이동
        {
            m_isHoverButton = button.Contains(move->m_x, move->m_y);                                 // 단추 위
            return false;                                                                            // 이동은 삼키지 않음
        }
        if (std::holds_alternative<Core::MouseLeaveEvent>(event)) { m_isHoverButton = false; return false; }   // 밖으로
        if (const auto* click = std::get_if<Core::MouseButtonEvent>(&event))                         // 마우스 버튼
        {
            if (!content.Contains(click->m_x, click->m_y)) return false;                             // 내용 밖
            if (click->m_isPressed && click->m_button == Core::MouseButton::MOUSE_BUTTON_LEFT && button.Contains(click->m_x, click->m_y))   // 단추
            {
                const int raidSize = m_getRaidSize ? m_getRaidSize() : RAID_SIZE_EIGHT;               // 지금 인원
                if (m_setRaidSize) m_setRaidSize(raidSize == RAID_SIZE_FOUR ? RAID_SIZE_EIGHT : RAID_SIZE_FOUR);   // 8인 ⇄ 4인
            }
            return true;                                                                             // 내용 위 클릭은 삼킴
        }
        return false;                                                                                // 처리 안 함
    }
}
