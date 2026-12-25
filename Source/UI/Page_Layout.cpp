module LostArkMultiTool.Views.PageLayout;

import std;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Views.Theme;

namespace LostArkMultiTool::Views::PageLayout
{
    namespace
    {
        constexpr float HALF{ 0.5f };                          // 가운데 계산
        constexpr float BOTH_SIDES{ 2.0f };                    // 여백을 양쪽에 적용

        // ===== 카드 머리말 =====
        constexpr float TITLE_RIGHT_GAP{ 12.0f };              // 제목과 오른쪽 글자 사이
        constexpr float LIVE_DOT_RADIUS{ 3.0f };               // LIVE 점 반지름
        constexpr float LIVE_DOT_GAP{ 8.0f };                  // 점과 글자 사이
        constexpr float LIVE_TEXT_WIDTH{ 34.0f };              // "LIVE" 글자 너비

        // ===== 통계 카드 =====
        constexpr float ICON_BOX_SIZE{ 36.0f };                // 통계 카드 아이콘 상자 한 변
        constexpr float ICON_BOX_RADIUS{ 8.0f };               // 아이콘 상자 모서리
        constexpr float ICON_BACK_ALPHA{ 0.14f };              // 아이콘 상자 바탕 투명도
        constexpr float STAT_TEXT_GAP{ 14.0f };                // 아이콘과 글자 사이
        constexpr float STAT_LABEL_HEIGHT{ 18.0f };            // 통계 이름 줄 높이
        constexpr float STAT_VALUE_HEIGHT{ 30.0f };            // 통계 값 줄 높이
        constexpr float STAT_SUB_GAP{ 8.0f };                  // 값과 작은 글자 사이

        // ===== 히어로 띠 =====
        constexpr float HERO_WIDTH_RATIO{ 0.30f };             // 히어로 칸 너비 (띠 너비 대비)
        constexpr float HERO_MIN_WIDTH{ 280.0f };              // 히어로 칸 최소 너비
        constexpr float HERO_MAX_WIDTH{ 380.0f };              // 히어로 칸 최대 너비
        constexpr float HERO_LABEL_HEIGHT{ 20.0f };            // 히어로 이름 줄 높이
        constexpr float HERO_VALUE_HEIGHT{ 54.0f };            // 히어로 값 줄 높이 (글자 40)
        constexpr float HERO_SUB_HEIGHT{ 20.0f };              // 히어로 설명 줄 높이
        constexpr float KPI_PADDING{ 14.0f };                  // KPI 칸 좌우 여백
        constexpr float KPI_LABEL_HEIGHT{ 18.0f };             // KPI 이름 줄 높이
        constexpr float KPI_VALUE_HEIGHT{ 30.0f };             // KPI 값 줄 높이 (글자 22)
        constexpr float KPI_SUB_HEIGHT{ 18.0f };               // KPI 설명 줄 높이
        constexpr float KPI_LINE_GAP{ 4.0f };                  // KPI 줄 사이 간격
        constexpr float DIVIDER_INSET{ 18.0f };                // 세로 구분선 위아래 여백

        // ===== 글자 맞추기 =====
        constexpr float FIT_STEP{ 1.0f };                      // 한 번에 줄이는 글자 크기
        constexpr float FIT_TOLERANCE{ 0.5f };                 // 글자 너비 반올림 오차 허용
        constexpr float HERO_VALUE_MIN_SIZE{ 20.0f };          // 히어로 값을 줄이는 한계
        constexpr float KPI_VALUE_MIN_SIZE{ 14.0f };           // KPI 값을 줄이는 한계
        constexpr wchar_t HIGH_SURROGATE_FIRST{ 0xD800 };      // 두 칸짜리 글자(이모지 등)의 앞 조각 범위
        constexpr wchar_t HIGH_SURROGATE_LAST{ 0xDBFF };       // 두 칸짜리 글자의 앞 조각 끝
        constexpr std::wstring_view ELLIPSIS_TEXT{ L"…" };     // 말줄임표

        // ===== 본문 두 열 · 이름 값 줄 · 표 아래 줄 · 빈 상태 =====
        constexpr float SIDE_COLUMN_RATIO{ 0.30f };            // 오른쪽 열 너비 (본문 너비 대비)
        constexpr float KEY_VALUE_GAP{ 12.0f };                // 이름과 값 사이
        constexpr float KEY_VALUE_BOTTOM_PADDING{ 10.0f };     // 마지막 줄 아래 여백
        constexpr float FOOTER_TEXT_GAP{ 16.0f };              // 표 아래 왼쪽 · 오른쪽 글자 사이
        constexpr std::size_t MIN_CARD_ROWS{ 3 };              // 행이 없거나 적어도 확보하는 표 행 수 (빈 안내 자리)
        constexpr std::size_t MIN_VISIBLE_ROWS{ 8 };           // 자리가 모자라도 한 번에 보이는 표 행 수
        constexpr float TABLE_HEIGHT_ALLOWANCE{ 2.0f };        // 픽셀 맞춤 때문에 마지막 행이 빠지지 않게 두는 여유
        constexpr float EMPTY_TITLE_HEIGHT{ 24.0f };           // 빈 상태 제목 줄
        constexpr float EMPTY_HINT_HEIGHT{ 20.0f };            // 빈 상태 안내 줄
        constexpr std::wstring_view LIVE_TEXT{ L"LIVE" };      // 실시간 표시

        constexpr Core::TextStyle TITLE_STYLE{ Theme::FONT_SIZE_CARD_TITLE, Core::FontWeight::BOLD, Core::TextAlign::LEADING };       // 카드 제목
        constexpr Core::TextStyle RIGHT_STYLE{ Theme::FONT_SIZE_SMALL, Core::FontWeight::NORMAL, Core::TextAlign::TRAILING };         // 오른쪽 보조 글자
        constexpr Core::TextStyle LIVE_STYLE{ Theme::FONT_SIZE_TINY, Core::FontWeight::BOLD, Core::TextAlign::LEADING };              // LIVE
        constexpr Core::TextStyle ICON_STYLE{ Theme::FONT_SIZE_CARD_TITLE, Core::FontWeight::BOLD, Core::TextAlign::CENTER };         // 아이콘
        constexpr Core::TextStyle LABEL_STYLE{ Theme::FONT_SIZE_SMALL, Core::FontWeight::NORMAL, Core::TextAlign::LEADING };          // 작은 이름 · 설명 (통계 · KPI · 입력칸)
        constexpr Core::TextStyle VALUE_STYLE{ Theme::FONT_SIZE_KPI, Core::FontWeight::BOLD, Core::TextAlign::LEADING };              // 통계 · KPI 값
        constexpr Core::TextStyle SUB_STYLE{ Theme::FONT_SIZE_SMALL, Core::FontWeight::BOLD, Core::TextAlign::LEADING };              // 통계 값 옆 작은 글자
        constexpr Core::TextStyle HERO_TEXT_STYLE{ Theme::FONT_SIZE_NORMAL, Core::FontWeight::NORMAL, Core::TextAlign::LEADING };     // 히어로 이름 · 설명
        constexpr Core::TextStyle HERO_VALUE_STYLE{ Theme::FONT_SIZE_HERO, Core::FontWeight::BOLD, Core::TextAlign::LEADING };        // 히어로 값
        constexpr Core::TextStyle ROW_LABEL_STYLE{ Theme::FONT_SIZE_NORMAL, Core::FontWeight::NORMAL, Core::TextAlign::LEADING };     // 이름 값 줄의 이름
        constexpr Core::TextStyle ROW_VALUE_STYLE{ Theme::FONT_SIZE_NORMAL, Core::FontWeight::BOLD, Core::TextAlign::TRAILING };      // 이름 값 줄의 값
        constexpr Core::TextStyle FOOTER_LEFT_STYLE{ Theme::FONT_SIZE_SMALL, Core::FontWeight::NORMAL, Core::TextAlign::LEADING };    // 표 아래 왼쪽
        constexpr Core::TextStyle FOOTER_RIGHT_STYLE{ Theme::FONT_SIZE_SMALL, Core::FontWeight::NORMAL, Core::TextAlign::TRAILING };  // 표 아래 오른쪽
        constexpr Core::TextStyle EMPTY_TITLE_STYLE{ Theme::FONT_SIZE_NORMAL, Core::FontWeight::BOLD, Core::TextAlign::CENTER };      // 빈 상태 제목
        constexpr Core::TextStyle EMPTY_HINT_STYLE{ Theme::FONT_SIZE_SMALL, Core::FontWeight::NORMAL, Core::TextAlign::CENTER };      // 빈 상태 안내

        // 좁은 카드 안내 (여러 줄)
        constexpr Core::TextStyle MESSAGE_STYLE{ .m_size = Theme::FONT_SIZE_NORMAL, .m_align = Core::TextAlign::CENTER, .m_wrap = Core::TextWrap::WORD_WRAP };

        // 행이 모두 보이는 표 카드 높이 (제목 줄 + 머리글 + 행 + 아래 줄)
        [[nodiscard]] float GetTableCardHeight(std::size_t rowCount, float rowHeight, float footerHeight) noexcept
        {
            return CARD_HEADER_HEIGHT + Theme::GRID_HEADER_HEIGHT + rowHeight * static_cast<float>(rowCount) + TABLE_HEIGHT_ALLOWANCE + footerHeight;   // 위에서부터 더하기
        }

        // 한 줄 글자의 너비 (칸 너비를 넘는지 볼 때)
        [[nodiscard]] float GetTextWidth(Core::Renderer& renderer, std::wstring_view text, const Core::TextStyle& style, float maxWidth)
        {
            return text.empty() ? 0.0f : renderer.MeasureString(text, style, maxWidth).m_width;   // 빈 글자는 재지 않음
        }

        // 칸에 들어가는 만큼만 남기고 끝에 "…" (글자 크기를 다 줄인 뒤의 마지막 수단)
        [[nodiscard]] std::wstring CutWithEllipsis(Core::Renderer& renderer, std::wstring_view text, const Core::TextStyle& style, float maxWidth)
        {
            const float textLimit{ maxWidth - GetTextWidth(renderer, ELLIPSIS_TEXT, style, maxWidth) };   // 말줄임표를 뺀 너비
            const std::vector<float> positions{ renderer.MeasureCaretPositions(text, style) };           // 글자 경계마다 x 위치 (글자 수 + 1)
            std::size_t length{};                                                                        // 남길 글자 수
            while (length < text.size() && length + 1 < positions.size() && positions[length + 1] <= textLimit) ++length;   // 들어가는 데까지
            if (length > 0 && text[length - 1] >= HIGH_SURROGATE_FIRST && text[length - 1] <= HIGH_SURROGATE_LAST) --length;   // 두 칸짜리 글자를 반으로 자르지 않음
            return std::wstring{ text.substr(0, length) }.append(ELLIPSIS_TEXT);                         // 앞부분 + "…"
        }

        // KPI 한 칸 (이름 · 값 · 설명 세 줄을 세로 가운데에)
        void DrawKpi(Core::Renderer& renderer, const Core::RectF& cell, const KpiItem& item)
        {
            const float left{ cell.m_left + KPI_PADDING };                                               // 글자 왼쪽
            const float right{ std::max(left, cell.m_right - KPI_PADDING) };                             // 글자 오른쪽
            const float subHeight{ item.m_sub.empty() ? 0.0f : KPI_LINE_GAP + KPI_SUB_HEIGHT };           // 설명이 없으면 두 줄
            const float textHeight{ KPI_LABEL_HEIGHT + KPI_LINE_GAP + KPI_VALUE_HEIGHT + subHeight };     // 전체 높이
            const float top{ (cell.m_top + cell.m_bottom - textHeight) * HALF };                         // 세로 가운데
            const float valueTop{ top + KPI_LABEL_HEIGHT + KPI_LINE_GAP };                               // 값 줄 위
            const float subTop{ valueTop + KPI_VALUE_HEIGHT + KPI_LINE_GAP };                            // 설명 줄 위

            DrawFittedString(renderer, item.m_label, Core::RectF{ left, top, right, top + KPI_LABEL_HEIGHT }, Theme::MUTED_TEXT_COLOR, LABEL_STYLE, Theme::FONT_SIZE_TINY);   // 이름
            DrawFittedString(renderer, item.m_value, Core::RectF{ left, valueTop, right, valueTop + KPI_VALUE_HEIGHT }, Theme::HEADER_TEXT_COLOR, VALUE_STYLE, KPI_VALUE_MIN_SIZE);   // 값
            DrawFittedString(renderer, item.m_sub, Core::RectF{ left, subTop, right, subTop + KPI_SUB_HEIGHT }, item.m_subColor, LABEL_STYLE, Theme::FONT_SIZE_TINY);   // 설명
        }
    }

    Core::RectF GetPageColumn(const Core::RectF& area) noexcept
    {
        const float width{ area.m_right - area.m_left };                               // 쓸 수 있는 너비
        if (width <= PAGE_MAX_WIDTH) return area;                                       // 좁으면 그대로
        const float left{ area.m_left + (width - PAGE_MAX_WIDTH) * HALF };              // 가운데 정렬
        return Core::RectF{ left, area.m_top, left + PAGE_MAX_WIDTH, area.m_bottom };    // 최대 너비 열
    }

    Core::RectF GetPageArea(const Core::RectF& contentArea) noexcept   // 탭 내용이 들어가는 영역 (좌우 · 아래 여백을 뺌)
    {
        const Core::RectF column{ GetPageColumn(contentArea) };                         // 넓으면 가운데 열
        const float left{ column.m_left + PAGE_PADDING };                               // 왼쪽 여백
        return Core::RectF{ left, column.m_top, std::max(left, column.m_right - PAGE_PADDING),   // 왼쪽 · 위 · 오른쪽
            std::max(column.m_top, column.m_bottom - PAGE_PADDING) };                   // 오른쪽 · 아래 여백 (좁은 미니 창에서도 뒤집히지 않게)
    }

    std::vector<Core::RectF> SplitColumns(const Core::RectF& area, std::size_t count, float gap, std::span<const float> weights)
    {
        std::vector<Core::RectF> columns;                                               // 결과
        if (count == 0) return columns;                                                 // 나눌 칸 없음
        columns.reserve(count);                                                         // 칸 수만큼

        const float usable{ std::max(0.0f, area.m_right - area.m_left - gap * static_cast<float>(count - 1)) };   // 간격을 뺀 너비
        const bool hasWeights{ weights.size() == count };                               // 비율을 줬는지
        const float totalWeight{ hasWeights ? std::accumulate(weights.begin(), weights.end(), 0.0f) : static_cast<float>(count) };   // 비율 합

        float left{ area.m_left };                                                      // 다음 칸 왼쪽
        for (std::size_t index{}; index < count; ++index)
        {
            const float weight{ hasWeights ? weights[index] : 1.0f };                   // 이 칸 비율
            const float width{ totalWeight > 0.0f ? usable * weight / totalWeight : 0.0f };   // 이 칸 너비
            columns.push_back(Core::RectF{ left, area.m_top, left + width, area.m_bottom });   // 칸 추가
            left += width + gap;                                                        // 다음 칸으로
        }
        return columns;
    }

    Core::RectF TakeTop(Core::RectF& area, float height, float gap) noexcept
    {
        const float bottom{ std::min(area.m_bottom, area.m_top + height) };             // 떼어 낼 아래 경계
        const Core::RectF taken{ area.m_left, area.m_top, area.m_right, bottom };        // 떼어 낸 영역
        area.m_top = std::min(area.m_bottom, bottom + gap);                             // 남은 영역은 간격 아래부터
        return taken;
    }

    std::vector<FieldLabel> LayoutFieldRow(Core::RectF& area, std::span<const FieldSize> fields, float gap)   // 입력칸 한 묶음 배치 (넘치면 다음 줄로, area는 그만큼 줄어듦)
    {
        std::vector<FieldLabel> slots;                                                  // 결과 (fields와 같은 순서)
        slots.reserve(fields.size());                                                   // 칸 수만큼
        const float areaWidth{ std::max(0.0f, area.m_right - area.m_left) };            // 쓸 수 있는 너비

        float rowTop{ area.m_top };                                                     // 지금 줄 위
        for (std::size_t first{}; first < fields.size();)                               // 줄마다
        {
            // 이 줄에 들어갈 칸 고르기 (최소 너비 기준, 적어도 하나)
            float usedWidth{ fields[first].m_minWidth };                                // 이 줄 최소 너비 합
            float totalWeight{ fields[first].m_weight };                                // 이 줄 비율 합
            std::size_t last{ first + 1 };                                              // 이 줄 마지막 칸의 다음
            for (; last < fields.size() && usedWidth + gap + fields[last].m_minWidth <= areaWidth; ++last)   // 들어가는 데까지
            {
                usedWidth += gap + fields[last].m_minWidth;                             // 간격 + 최소 너비
                totalWeight += fields[last].m_weight;                                   // 비율 더하기
            }

            // 남는 너비를 비율대로 나눠 왼쪽부터 놓기
            const float spareWidth{ std::max(0.0f, areaWidth - usedWidth) };            // 남는 너비
            const float controlTop{ rowTop + FIELD_LABEL_HEIGHT + FIELD_LABEL_GAP };    // 입력칸 위
            float left{ area.m_left };                                                  // 다음 칸 왼쪽
            for (std::size_t index{ first }; index < last; ++index)                     // 이 줄 칸마다
            {
                const float extraWidth{ totalWeight > 0.0f ? spareWidth * fields[index].m_weight / totalWeight : 0.0f };   // 나눠 받는 너비
                const float right{ left + std::min(areaWidth, fields[index].m_minWidth + extraWidth) };                     // 칸 오른쪽 (한 칸이 화면보다 넓으면 화면에 맞춤)
                slots.push_back(FieldLabel{ Core::RectF{ left, rowTop, right, rowTop + FIELD_LABEL_HEIGHT },   // 입력칸 위 이름 자리
                    Core::RectF{ left, controlTop, right, controlTop + CONTROL_HEIGHT } });                                 // 이름 자리 · 입력칸 자리
                left = right + gap;                                                     // 다음 칸으로
            }
            rowTop += FIELD_ROW_HEIGHT + (last < fields.size() ? gap : 0.0f);           // 다음 줄로 (마지막 줄이면 간격 없음)
            first = last;                                                               // 다음 줄 첫 칸
        }

        if (!fields.empty()) area.m_top = std::min(area.m_bottom, rowTop + CARD_GAP);   // 남은 영역은 간격 아래부터
        return slots;
    }

    BodyColumns SplitBody(const Core::RectF& area) noexcept   // 본문을 왼쪽 표 · 오른쪽 보조 열로 나눔
    {
        const float usable{ std::max(0.0f, area.m_right - area.m_left - CARD_GAP) };     // 간격을 뺀 너비
        const float sideWidth{ std::min(usable * HALF, std::max(SIDE_COLUMN_MIN_WIDTH, usable * SIDE_COLUMN_RATIO)) };   // 오른쪽 너비 (아주 좁은 미니 창에서는 절반까지만)
        const float sideLeft{ area.m_right - sideWidth };                               // 오른쪽 열 왼쪽
        return BodyColumns{ Core::RectF{ area.m_left, area.m_top, std::max(area.m_left, sideLeft - CARD_GAP), area.m_bottom },   // 왼쪽 열
            Core::RectF{ sideLeft, area.m_top, area.m_right, area.m_bottom } };         // 오른쪽 열
    }

    bool CanSplitBody(const Core::RectF& area, float mainMinWidth) noexcept   // 두 열로 나눠도 글자가 다 들어가는지
    {
        const BodyColumns columns{ SplitBody(area) };                                    // 나눠 봤을 때
        return columns.m_side.m_right - columns.m_side.m_left >= SIDE_COLUMN_MIN_WIDTH   // 오른쪽 열이 너무 좁지 않고
            && columns.m_main.m_right - columns.m_main.m_left >= mainMinWidth;           // 표 글자도 다 들어감
    }

    float FitTableCardHeight(std::size_t rowCount, float availableHeight, float rowHeight, float footerHeight) noexcept   // 남은 높이에 맞춘 표 카드 높이
    {
        const std::size_t rows{ std::max(rowCount, MIN_CARD_ROWS) };                     // 빈 안내 자리 확보
        const float fullHeight{ GetTableCardHeight(rows, rowHeight, footerHeight) };     // 모두 보이는 높이
        const float minHeight{ GetTableCardHeight(std::min(rows, MIN_VISIBLE_ROWS), rowHeight, footerHeight) };   // 자리가 모자라도 이만큼은
        return std::min(fullHeight, std::max(minHeight, availableHeight));               // 넘치면 표가 안에서 스크롤
    }

    TableCard LayoutTableCard(const Core::RectF& card, bool isEmpty, float footerHeight) noexcept   // 표 카드 안 자리 나누기
    {
        const float bodyTop{ std::min(card.m_bottom, card.m_top + CARD_HEADER_HEIGHT) };   // 제목 줄 아래
        const float footerTop{ std::max(bodyTop, card.m_bottom - footerHeight) };          // 아래 줄 위
        const float gridBottom{ isEmpty ? std::min(footerTop, bodyTop + Theme::GRID_HEADER_HEIGHT) : footerTop };   // 행이 없으면 머리글만
        const float left{ card.m_left + GRID_CARD_INSET };                                 // 표 왼쪽
        const float right{ std::max(left, card.m_right - GRID_CARD_INSET) };               // 표 오른쪽
        return TableCard{ card, Core::RectF{ left, bodyTop, right, gridBottom },   // 카드 전체 · 표
            Core::RectF{ card.m_left, gridBottom, card.m_right, footerTop },   // 행이 없을 때 안내 자리
            Core::RectF{ card.m_left, footerTop, card.m_right, card.m_bottom } };          // 카드 · 표 · 안내 · 아래 줄
    }

    Core::RectF GetChartBounds(const Core::RectF& card) noexcept   // 그래프 카드 안 그래프 자리
    {
        const float top{ std::min(card.m_bottom, card.m_top + CARD_HEADER_HEIGHT) };       // 제목 줄 아래
        const float left{ card.m_left + GRID_CARD_INSET };                                 // 그래프 왼쪽 (그래프 안에도 여백이 있어 조금만 띄움)
        return Core::RectF{ left, top, std::max(left, card.m_right - GRID_CARD_INSET), std::max(top, card.m_bottom - GRID_CARD_INSET) };   // 그래프 자리
    }

    float GetKeyValueCardHeight(std::size_t rowCount) noexcept   // 이름 · 값 줄이 모두 보이는 카드 높이
    {
        return CARD_HEADER_HEIGHT + KEY_VALUE_ROW_HEIGHT * static_cast<float>(rowCount) + KEY_VALUE_BOTTOM_PADDING;   // 제목 + 줄 + 아래 여백
    }

    void DrawFittedString(Core::Renderer& renderer, std::wstring_view text, const Core::RectF& rect, const Core::Color& color,   // 칸에 맞춰 글자를 줄여 그리기
        Core::TextStyle style, float minSize)   // 원래 모양 · 최소 크기
    {
        const float maxWidth{ rect.m_right - rect.m_left };                                          // 칸 너비
        if (text.empty() || maxWidth <= 0.0f) return;                                                // 그릴 것 · 자리 없음

        float textWidth{ GetTextWidth(renderer, text, style, maxWidth) };                            // 지금 크기의 글자 너비
        while (textWidth > maxWidth + FIT_TOLERANCE && style.m_size > minSize)                       // 넘치면 한 단계씩 줄임
        {
            style.m_size = std::max(minSize, style.m_size - FIT_STEP);                               // 한 단계 작게
            textWidth = GetTextWidth(renderer, text, style, maxWidth);                               // 다시 재기
        }

        if (textWidth <= maxWidth + FIT_TOLERANCE) renderer.DrawString(text, rect, color, style);     // 들어감
        else renderer.DrawString(CutWithEllipsis(renderer, text, style, maxWidth), rect, color, style);   // 마지막 수단: 말줄임
    }

    void DrawCard(Core::Renderer& renderer, const Core::RectF& rect)
    {
        renderer.FillRoundedRect(rect, CARD_RADIUS, Theme::CARD_BACK_COLOR);                         // 카드 바탕 (테두리 없음)
    }

    Core::RectF DrawCardTitle(Core::Renderer& renderer, const Core::RectF& card, std::wstring_view title, std::wstring_view rightText, float rightReserved)   // 카드 제목 줄 (제목 + 오른쪽 보조 글자)
    {
        const float headerBottom{ std::min(card.m_bottom, card.m_top + CARD_HEADER_HEIGHT) };         // 머리말 아래 경계
        const float left{ card.m_left + CARD_PADDING };                                              // 글자 왼쪽
        const float right{ std::max(left, card.m_right - CARD_PADDING - rightReserved) };            // 글자 오른쪽 (버튼 자리를 뺌)
        DrawFittedString(renderer, title, Core::RectF{ left, card.m_top, right, headerBottom }, Theme::HEADER_TEXT_COLOR, TITLE_STYLE, Theme::FONT_SIZE_NORMAL);   // 제목

        if (!rightText.empty())                                                                      // 오른쪽 보조 글자 (제목이 쓰고 남은 자리)
        {
            const float titleWidth{ GetTextWidth(renderer, title, TITLE_STYLE, right - left) };      // 제목 너비
            DrawFittedString(renderer, rightText, Core::RectF{ left + titleWidth + TITLE_RIGHT_GAP, card.m_top, right, headerBottom },   // 제목 오른쪽부터 카드 끝까지
                Theme::MUTED_TEXT_COLOR, RIGHT_STYLE, Theme::FONT_SIZE_TINY);                        // 회색 글자
        }
        return Core::RectF{ card.m_left, headerBottom, card.m_right, card.m_bottom };                 // 본문 영역
    }

    void DrawHeroBand(Core::Renderer& renderer, const Core::RectF& rect, const HeroCard& hero, std::span<const KpiItem> items)   // 히어로 + KPI 띠
    {
        DrawCard(renderer, rect);                                                                    // 카드 하나
        const float bandWidth{ rect.m_right - rect.m_left };                                         // 띠 너비
        const float ratioWidth{ std::clamp(bandWidth * HERO_WIDTH_RATIO, HERO_MIN_WIDTH, HERO_MAX_WIDTH) };   // 히어로 너비 (30%, 280 ~ 380)
        const float heroWidth{ items.empty() ? bandWidth : std::min(bandWidth * HALF, ratioWidth) };  // KPI가 없으면 띠 전체, 좁은 미니 창이면 절반까지

        // 왼쪽: 이름 · 가장 큰 값 · 설명
        const float left{ rect.m_left + CARD_PADDING };                                              // 글자 왼쪽
        const float right{ std::max(left, rect.m_left + heroWidth - KPI_PADDING) };                  // 글자 오른쪽
        const float textTop{ (rect.m_top + rect.m_bottom - HERO_LABEL_HEIGHT - HERO_VALUE_HEIGHT - HERO_SUB_HEIGHT) * HALF };   // 세 줄을 세로 가운데에
        const float valueTop{ textTop + HERO_LABEL_HEIGHT };                                         // 값 줄 위
        const float subTop{ valueTop + HERO_VALUE_HEIGHT };                                          // 설명 줄 위
        DrawFittedString(renderer, hero.m_label, Core::RectF{ left, textTop, right, valueTop }, Theme::MUTED_TEXT_COLOR, HERO_TEXT_STYLE, Theme::FONT_SIZE_TINY);   // 이름
        DrawFittedString(renderer, hero.m_value, Core::RectF{ left, valueTop, right, subTop }, hero.m_valueColor, HERO_VALUE_STYLE, HERO_VALUE_MIN_SIZE);   // 큰 값
        DrawFittedString(renderer, hero.m_sub, Core::RectF{ left, subTop, right, subTop + HERO_SUB_HEIGHT }, Theme::TEXT_COLOR, HERO_TEXT_STYLE, Theme::FONT_SIZE_TINY);   // 설명
        if (items.empty()) return;                                                                   // KPI 없음

        // 오른쪽: 같은 너비 KPI, 칸 왼쪽마다 세로선
        const Core::RectF itemArea{ rect.m_left + heroWidth, rect.m_top, rect.m_right, rect.m_bottom };   // KPI 자리
        const std::vector<Core::RectF> cells{ SplitColumns(itemArea, items.size(), 0.0f) };           // 같은 너비로 나눔
        for (std::size_t index{}; index < cells.size(); ++index)                                      // 칸마다
        {
            const Core::RectF& cell{ cells[index] };                                                 // 이 칸
            renderer.DrawLine(cell.m_left, cell.m_top + DIVIDER_INSET, cell.m_left, cell.m_bottom - DIVIDER_INSET, Theme::CARD_BORDER_COLOR, Theme::BORDER_WIDTH);   // 세로 구분선
            DrawKpi(renderer, cell, items[index]);                                                   // 이름 · 값 · 설명
        }
    }

    void DrawFieldLabel(Core::Renderer& renderer, const Core::RectF& labelBounds, std::wstring_view text)   // 입력칸 위 이름
    {
        DrawFittedString(renderer, text, labelBounds, Theme::MUTED_TEXT_COLOR, LABEL_STYLE, Theme::FONT_SIZE_TINY);   // 회색 작은 이름
    }

    void DrawKeyValueRows(Core::Renderer& renderer, const Core::RectF& rect, std::span<const KeyValueRow> rows)   // 왼쪽 이름 · 오른쪽 값 줄들
    {
        if (rows.empty()) return;                                                                    // 그릴 줄 없음
        const float left{ rect.m_left + CARD_PADDING };                                              // 글자 왼쪽
        const float right{ std::max(left, rect.m_right - CARD_PADDING) };                            // 글자 오른쪽
        const float rowHeight{ std::min(KEY_VALUE_ROW_HEIGHT, std::max(0.0f, rect.m_bottom - rect.m_top) / static_cast<float>(rows.size())) };   // 높이가 모자라면 줄 간격을 좁힘
        float top{ rect.m_top };                                                                     // 지금 줄 위
        for (const KeyValueRow& row : rows)                                                          // 줄마다
        {
            const float valueWidth{ std::min(right - left, GetTextWidth(renderer, row.m_value, ROW_VALUE_STYLE, right - left)) };   // 값이 먼저 자리를 차지
            const float labelRight{ std::max(left, right - valueWidth - KEY_VALUE_GAP) };            // 이름은 나머지 자리
            DrawFittedString(renderer, row.m_label, Core::RectF{ left, top, labelRight, top + rowHeight }, Theme::MUTED_TEXT_COLOR, ROW_LABEL_STYLE, Theme::FONT_SIZE_TINY);   // 왼쪽 이름
            DrawFittedString(renderer, row.m_value, Core::RectF{ left, top, right, top + rowHeight }, row.m_valueColor, ROW_VALUE_STYLE, Theme::FONT_SIZE_TINY);   // 오른쪽 값
            top += rowHeight;                                                                        // 다음 줄로
        }
    }

    Core::RectF DrawCardWithHeader(Core::Renderer& renderer, const Core::RectF& rect, std::wstring_view /*eyebrow*/, std::wstring_view title,   // 카드 바탕과 머리말을 한 번에 (영문 소제목은 이제 안 씀)
        std::wstring_view rightText, bool isLive)
    {
        DrawCard(renderer, rect);                                                                    // 카드
        if (!isLive) return DrawCardTitle(renderer, rect, title, rightText);                         // 제목 + 오른쪽 회색 글자

        const float headerBottom{ rect.m_top + CARD_HEADER_HEIGHT };                                 // 머리말 아래 경계
        const float right{ rect.m_right - CARD_PADDING };                                            // 글자 오른쪽
        const float textLeft{ right - LIVE_TEXT_WIDTH };                                             // LIVE 글자 왼쪽
        renderer.FillEllipse(Core::PointF{ textLeft - LIVE_DOT_GAP, (rect.m_top + headerBottom) * HALF }, LIVE_DOT_RADIUS, LIVE_DOT_RADIUS, Theme::ACCENT_COLOR);   // 점
        renderer.DrawString(LIVE_TEXT, Core::RectF{ textLeft, rect.m_top, right, headerBottom }, Theme::ACCENT_COLOR, LIVE_STYLE);   // LIVE
        return DrawCardTitle(renderer, rect, title, {}, LIVE_TEXT_WIDTH + LIVE_DOT_GAP * BOTH_SIDES);   // 제목 (LIVE 자리를 뺌)
    }

    void DrawStatCard(Core::Renderer& renderer, const Core::RectF& rect, const StatCard& card)
    {
        DrawCard(renderer, rect);                                                                    // 카드
        const float middleY{ (rect.m_top + rect.m_bottom) * HALF };                                  // 세로 가운데
        const Core::RectF iconRect{ rect.m_left + CARD_PADDING, middleY - ICON_BOX_SIZE * HALF,
            rect.m_left + CARD_PADDING + ICON_BOX_SIZE, middleY + ICON_BOX_SIZE * HALF };             // 아이콘 상자
        renderer.FillRoundedRect(iconRect, ICON_BOX_RADIUS, Core::WithAlpha(card.m_iconColor, ICON_BACK_ALPHA));   // 연한 바탕
        renderer.DrawString(card.m_icon, iconRect, card.m_iconColor, ICON_STYLE);                    // 아이콘

        const float textLeft{ iconRect.m_right + STAT_TEXT_GAP };                                    // 글자 왼쪽
        const float textRight{ rect.m_right - CARD_PADDING };                                        // 글자 오른쪽
        const float labelTop{ middleY - (STAT_LABEL_HEIGHT + STAT_VALUE_HEIGHT) * HALF };            // 두 줄을 세로 가운데에
        renderer.DrawString(card.m_label, Core::RectF{ textLeft, labelTop, textRight, labelTop + STAT_LABEL_HEIGHT }, Theme::MUTED_TEXT_COLOR, LABEL_STYLE);   // 이름

        const Core::RectF valueRect{ textLeft, labelTop + STAT_LABEL_HEIGHT, textRight, labelTop + STAT_LABEL_HEIGHT + STAT_VALUE_HEIGHT };   // 값 줄
        renderer.DrawString(card.m_value, valueRect, Theme::HEADER_TEXT_COLOR, VALUE_STYLE);         // 큰 값
        if (card.m_sub.empty()) return;                                                              // 작은 글자 없음
        const float valueWidth{ renderer.MeasureString(card.m_value, VALUE_STYLE, textRight - textLeft).m_width };   // 값 너비
        renderer.DrawString(card.m_sub, Core::RectF{ std::min(textRight, textLeft + valueWidth + STAT_SUB_GAP), valueRect.m_top, textRight, valueRect.m_bottom },
            card.m_subColor, SUB_STYLE);                                                             // 값 오른쪽 작은 글자
    }

    void DrawTableFooter(Core::Renderer& renderer, const Core::RectF& rect, std::wstring_view leftText, std::wstring_view rightText)
    {
        const float left{ rect.m_left + CARD_PADDING };                                              // 여백 안쪽 왼쪽
        const float right{ std::max(left, rect.m_right - CARD_PADDING) };                            // 여백 안쪽 오른쪽
        DrawFittedString(renderer, leftText, Core::RectF{ left, rect.m_top, right, rect.m_bottom }, Theme::MUTED_TEXT_COLOR, FOOTER_LEFT_STYLE, Theme::FONT_SIZE_TINY);   // "총 N개의 검색 결과"

        const float leftWidth{ GetTextWidth(renderer, leftText, FOOTER_LEFT_STYLE, right - left) };   // 왼쪽 글자 너비
        const float rightLeft{ leftText.empty() ? left : left + leftWidth + FOOTER_TEXT_GAP };        // 오른쪽 글자가 쓸 수 있는 왼쪽 끝 (겹치지 않게)
        DrawFittedString(renderer, rightText, Core::RectF{ rightLeft, rect.m_top, right, rect.m_bottom }, Theme::MUTED_TEXT_COLOR, FOOTER_RIGHT_STYLE, Theme::FONT_SIZE_TINY);   // "거래소 최근 데이터 기준"
    }

    void DrawCardMessage(Core::Renderer& renderer, const Core::RectF& rect, std::wstring_view text)   // 카드 가운데 안내 글자
    {
        const float left{ rect.m_left + CARD_PADDING };                                              // 글자 왼쪽
        renderer.DrawString(text, Core::RectF{ left, rect.m_top, std::max(left, rect.m_right - CARD_PADDING), rect.m_bottom },   // 좌우 여백을 뺀 자리
            Theme::MUTED_TEXT_COLOR, MESSAGE_STYLE);                                                 // 가운데 여러 줄
    }

    void DrawEmptyState(Core::Renderer& renderer, const Core::RectF& rect, std::wstring_view title, std::wstring_view hint)
    {
        const float middleY{ (rect.m_top + rect.m_bottom) * HALF };                                  // 세로 가운데
        renderer.DrawString(title, Core::RectF{ rect.m_left, middleY - EMPTY_TITLE_HEIGHT, rect.m_right, middleY }, Theme::TEXT_COLOR, EMPTY_TITLE_STYLE);   // 제목
        renderer.DrawString(hint, Core::RectF{ rect.m_left, middleY, rect.m_right, middleY + EMPTY_HINT_HEIGHT }, Theme::MUTED_TEXT_COLOR, EMPTY_HINT_STYLE); // 해결 방법
    }
}
