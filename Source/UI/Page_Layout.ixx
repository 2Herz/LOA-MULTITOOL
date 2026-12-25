export module LostArkMultiTool.Views.PageLayout;

import std;
import LostArkMultiTool.Core.Renderer;
import LostArkMultiTool.Views.Theme;

// 공통 화면 틀 (v1.20.0 상황판): 입력 줄 → 히어로 띠 → 본문 카드(왼쪽 넓게 · 오른쪽 좁게)
// 탭마다 같은 모양을 쓰도록 그리기 · 배치 계산만 모음 (상태 없음 → 함수 모음)
export namespace LostArkMultiTool::Views::PageLayout
{
    // ===== 크기 (DIP) =====
    inline constexpr float PAGE_MAX_WIDTH{ 1440.0f };     // 본문 열 최대 너비 (넓은 창에서는 가운데 정렬)
    inline constexpr float PAGE_PADDING{ 16.0f };         // 탭 내용 영역 좌우 · 아래 여백 (GetPageArea, 머리말 제목 왼쪽과 맞음)
    inline constexpr float CARD_GAP{ 14.0f };             // 카드 사이 간격
    inline constexpr float CARD_PADDING{ 18.0f };         // 카드 안쪽 여백
    inline constexpr float CARD_RADIUS{ 12.0f };          // 카드 모서리
    inline constexpr float CARD_HEADER_HEIGHT{ 46.0f };   // 카드 머리말 (제목 한 줄) 높이
    inline constexpr float STAT_CARD_HEIGHT{ 78.0f };     // 통계 카드 높이 (예전 화면용, 새 화면은 히어로 띠)
    inline constexpr float FILTER_BAR_HEIGHT{ 58.0f };    // 검색 · 분류 · 정렬 줄 카드 높이 (예전 화면용, 새 화면은 LayoutFieldRow)
    inline constexpr float CONTROL_HEIGHT{ Theme::CONTROL_HEIGHT };       // 입력칸 · 버튼 높이
    inline constexpr float TABLE_FOOTER_HEIGHT{ 34.0f };  // 표 아래 "총 N개" 줄 높이
    inline constexpr float GRID_ROW_HEIGHT{ Theme::GRID_ROW_HEIGHT };     // 표 행 높이 (배지 · 추이 선이 들어가는 표도 같음)
    inline constexpr float GRID_CARD_INSET{ 8.0f };       // 카드 테두리와 표 사이 (표 칸 안쪽 여백 10과 합쳐 카드 제목 왼쪽과 글자가 맞음)

    inline constexpr float HERO_BAND_HEIGHT{ 118.0f };    // 히어로 띠 높이
    inline constexpr float FIELD_LABEL_HEIGHT{ 18.0f };   // 입력칸 위 작은 이름 줄 높이
    inline constexpr float FIELD_LABEL_GAP{ 4.0f };       // 이름과 입력칸 사이
    inline constexpr float FIELD_ROW_HEIGHT{ FIELD_LABEL_HEIGHT + FIELD_LABEL_GAP + CONTROL_HEIGHT };   // 입력 줄 한 줄 높이 (이름 + 입력칸)
    inline constexpr float FIELD_GAP{ 12.0f };            // 입력칸 사이 간격
    inline constexpr float KEY_VALUE_ROW_HEIGHT{ 32.0f }; // "이름 … 값" 한 줄 높이
    inline constexpr float SIDE_COLUMN_MIN_WIDTH{ 300.0f };   // 오른쪽 좁은 열 최소 너비
    inline constexpr float CHART_CARD_MIN_HEIGHT{ 260.0f };   // 그래프 카드 최소 높이
    inline constexpr float CHART_CARD_MAX_HEIGHT{ 360.0f };   // 그래프 카드 최대 높이 (세로로 긴 창에서도 이보다 늘리지 않음)

    // 통계 카드 한 장의 내용 (예전 화면용)
    struct StatCard
    {
        std::wstring m_icon;          // 아이콘 글자 (예: L"▤", L"↗", L"◎", L"◷")
        Core::Color m_iconColor;      // 아이콘 · 아이콘 바탕 색
        std::wstring m_label;         // 작은 회색 이름 (예: "평균 시세 변동")
        std::wstring m_value;         // 큰 값 (예: "+2.4%")
        std::wstring m_sub;           // 값 오른쪽 작은 글자 (예: "최근 7일", 비우면 없음)
        Core::Color m_subColor;       // 작은 글자 색 (등락이면 상승 · 하락 색)
    };

    // 히어로: 이 화면에서 가장 중요한 답 하나
    struct HeroCard
    {
        std::wstring m_label;                                      // 이름 (예: "9레벨 최저가")
        std::wstring m_value;                                      // 가장 큰 값 (예: "829,999 G", 데이터가 없으면 "아직 조회 전")
        std::wstring m_sub;                                        // 아래 설명 (예: "목표가까지 29,999 G", 데이터가 없으면 다음에 할 일)
        Core::Color m_valueColor{ Theme::HIGHLIGHT_TEXT_COLOR };   // 값 색 (기본 골드)
    };

    // 히어로 오른쪽 보조 숫자 한 칸
    struct KpiItem
    {
        std::wstring m_label;                                  // 이름 (예: "마지막 갱신")
        std::wstring m_value;                                  // 값 (예: "06:48")
        std::wstring m_sub;                                    // 아래 설명 (예: "5분마다 자동", 비우면 없음)
        Core::Color m_subColor{ Theme::MUTED_TEXT_COLOR };     // 설명 색 (등락이면 상승 · 하락 색)
    };

    // 입력 줄의 칸 하나가 바라는 너비 (LayoutFieldRow에 넘김)
    struct FieldSize
    {
        float m_minWidth{};   // 가장 긴 글자가 들어가는 최소 너비
        float m_weight{};     // 남는 너비를 나눠 가질 비율 (0이면 m_minWidth로 고정 → 버튼 · 체크 상자)
    };

    // 배치된 입력칸 하나 (이름 자리 + 입력칸 자리)
    struct FieldLabel
    {
        Core::RectF m_labelBounds;     // 이름 자리 (DrawFieldLabel에 넘김)
        Core::RectF m_controlBounds;   // 입력칸 · 버튼 자리 (Control::SetBounds에 넘김)
    };

    // "이름 … 값" 한 줄 (오른쪽 요약 카드)
    struct KeyValueRow
    {
        std::wstring m_label;                               // 왼쪽 회색 이름
        std::wstring m_value;                               // 오른쪽 굵은 값
        Core::Color m_valueColor{ Theme::TEXT_COLOR };      // 값 색
    };

    // 본문 두 열 (왼쪽 넓게 = 가장 많이 보는 표, 오른쪽 좁게 = 그래프 · 알림 · 요약)
    struct BodyColumns
    {
        Core::RectF m_main;   // 왼쪽 (약 70%)
        Core::RectF m_side;   // 오른쪽 (약 30%, 최소 SIDE_COLUMN_MIN_WIDTH)
    };

    // 표 카드 안쪽 배치 (LayoutTableCard 결과)
    struct TableCard
    {
        Core::RectF m_bounds;         // 카드 전체 (DrawCard · DrawCardTitle에 넘김)
        Core::RectF m_gridBounds;     // 표 자리 (Grid::SetBounds, 행이 없으면 머리글만)
        Core::RectF m_emptyBounds;    // 행이 없을 때 안내 자리 (DrawEmptyState)
        Core::RectF m_footerBounds;   // 표 아래 줄 (DrawTableFooter)
    };

    // ===== 배치 =====

    // 본문 영역 → 가운데 정렬된 열 (최대 PAGE_MAX_WIDTH, 좁으면 그대로)
    [[nodiscard]] Core::RectF GetPageColumn(const Core::RectF& area) noexcept;

    // 탭이 받은 내용 영역 → 입력 줄 · 히어로 · 본문을 놓을 영역 (좌우 · 아래 여백을 뺌, 위는 머리말 바로 아래부터)
    [[nodiscard]] Core::RectF GetPageArea(const Core::RectF& contentArea) noexcept;

    // 가로로 count칸 나누기 (사이 간격 gap, weights가 비어 있으면 같은 너비)
    [[nodiscard]] std::vector<Core::RectF> SplitColumns(const Core::RectF& area, std::size_t count, float gap, std::span<const float> weights = {});

    // 위에서부터 height만큼 떼어 냄 → 떼어 낸 영역, area는 남은 아래쪽(간격 gap 포함)으로 줄어듦
    [[nodiscard]] Core::RectF TakeTop(Core::RectF& area, float height, float gap = CARD_GAP) noexcept;

    // 입력 줄 배치: area 맨 위에 "이름 + 입력칸"을 왼쪽부터 놓음, 최소 너비가 한 줄에 다 안 들어가면 다음 줄로 넘김
    // area는 쓴 줄 수만큼(+ CARD_GAP) 아래로 줄어듦, 결과는 fields와 같은 순서
    [[nodiscard]] std::vector<FieldLabel> LayoutFieldRow(Core::RectF& area, std::span<const FieldSize> fields, float gap = FIELD_GAP);

    // 본문 → 왼쪽 넓은 열 + 오른쪽 좁은 열
    [[nodiscard]] BodyColumns SplitBody(const Core::RectF& area) noexcept;

    // 왼쪽 표(필요한 카드 너비 mainMinWidth) 옆에 오른쪽 열(최소 SIDE_COLUMN_MIN_WIDTH)을 놓을 수 있는지 (false면 아래로 쌓음)
    [[nodiscard]] bool CanSplitBody(const Core::RectF& area, float mainMinWidth) noexcept;

    // 표 카드 높이: 행 수에 딱 맞추되 availableHeight를 넘으면 줄임 (표가 안에서 스크롤, 그래도 몇 행은 항상 보임)
    [[nodiscard]] float FitTableCardHeight(std::size_t rowCount, float availableHeight, float rowHeight = GRID_ROW_HEIGHT, float footerHeight = TABLE_FOOTER_HEIGHT) noexcept;

    // 표 카드 안쪽: 제목 줄 아래 표, 맨 아래 줄 (isEmpty면 표는 머리글만 두고 나머지는 안내 자리)
    [[nodiscard]] TableCard LayoutTableCard(const Core::RectF& card, bool isEmpty, float footerHeight = TABLE_FOOTER_HEIGHT) noexcept;

    // 그래프 카드 안쪽: 제목 줄 아래 그래프 자리
    [[nodiscard]] Core::RectF GetChartBounds(const Core::RectF& card) noexcept;

    // DrawKeyValueRows가 들어가는 카드 전체 높이 (카드 제목 + 줄 수 + 아래 여백)
    [[nodiscard]] float GetKeyValueCardHeight(std::size_t rowCount) noexcept;

    // ===== 그리기 =====

    // 글자가 칸보다 길면 minSize까지 글자 크기를 단계적으로 줄이고, 그래도 넘치면 끝을 "…"로 (한 줄 글자 전용)
    void DrawFittedString(Core::Renderer& renderer, std::wstring_view text, const Core::RectF& rect, const Core::Color& color,
        Core::TextStyle style, float minSize);   // 원래 모양 · 최소 크기

    // 카드 바탕
    void DrawCard(Core::Renderer& renderer, const Core::RectF& rect);

    // 카드 머리말 (제목 + 오른쪽 보조 글자, 구분선 없음) → 머리말 아래 본문 영역 (좌우는 카드 끝까지)
    // 바탕은 그리지 않음 → DrawCard를 먼저 부름, rightReserved = 머리말 오른쪽에 놓은 버튼 · 목록이 차지한 너비
    Core::RectF DrawCardTitle(Core::Renderer& renderer, const Core::RectF& card, std::wstring_view title, std::wstring_view rightText = {},
        float rightReserved = 0.0f);   // 오른쪽에 비워 둘 너비

    // 히어로 띠: 카드 하나 안에 왼쪽 히어로 + 오른쪽 KPI(세로선으로 나눔), rect 높이는 HERO_BAND_HEIGHT
    void DrawHeroBand(Core::Renderer& renderer, const Core::RectF& rect, const HeroCard& hero, std::span<const KpiItem> items);

    // 입력칸 위 작은 이름 (LayoutFieldRow가 준 m_labelBounds에)
    void DrawFieldLabel(Core::Renderer& renderer, const Core::RectF& labelBounds, std::wstring_view text);

    // 요약 카드용 "이름 … 값" 줄 목록 (rect = DrawCardTitle이 준 본문 영역, 좌우 여백은 안에서 뺌, 높이가 모자라면 줄 간격을 좁힘)
    void DrawKeyValueRows(Core::Renderer& renderer, const Core::RectF& rect, std::span<const KeyValueRow> rows);

    // 카드 + 머리말 (예전 화면용: eyebrow는 받기만 하고 그리지 않음) → 머리말 아래 본문 영역
    Core::RectF DrawCardWithHeader(Core::Renderer& renderer, const Core::RectF& rect, std::wstring_view eyebrow, std::wstring_view title,
        std::wstring_view rightText = {}, bool isLive = false);

    // 통계 카드 한 장 (예전 화면용: 아이콘 상자 · 이름 · 큰 값 · 작은 글자)
    void DrawStatCard(Core::Renderer& renderer, const Core::RectF& rect, const StatCard& card);

    // 표 아래 줄: 왼쪽 "총 N개의 검색 결과" · 오른쪽 기준 설명 (회색 작은 글자)
    void DrawTableFooter(Core::Renderer& renderer, const Core::RectF& rect, std::wstring_view leftText, std::wstring_view rightText);

    // 좁은 카드 가운데 안내 (너비에 맞춰 여러 줄로 → 긴 문구도 잘리지 않음)
    void DrawCardMessage(Core::Renderer& renderer, const Core::RectF& rect, std::wstring_view text);

    // 데이터가 없을 때 가운데 안내 (제목 + 해결 방법)
    void DrawEmptyState(Core::Renderer& renderer, const Core::RectF& rect, std::wstring_view title, std::wstring_view hint);
}
