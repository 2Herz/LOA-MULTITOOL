module LostArkMultiTool.Views.FrontierRewardManager;  // 가디언 프론티어 보상 매니저 모듈 구현 파일

import std;  // 표준 라이브러리 모듈 가져오기
import LostArkMultiTool.Core.AppLogger;                 // 종료 중 저장 실패 기록
import LostArkMultiTool.Core.FrontierRewardCalculator;  // 보상 계산
import LostArkMultiTool.Core.Input;                     // 입력 이벤트
import LostArkMultiTool.Core.Notifier;                  // 알림
import LostArkMultiTool.Core.NumberFormat;              // 천 단위 콤마
import LostArkMultiTool.Core.Platform;                  // 플랫폼 (화면 생성)
import LostArkMultiTool.Core.Renderer;                  // 렌더러 · 색
import LostArkMultiTool.Core.TextEncoding;              // UTF-8 ↔ 화면 글자
import LostArkMultiTool.Core.ToolContext;               // 공용 서비스 묶음
import LostArkMultiTool.Models.Character;               // 저장된 캐릭터 (직업 · 레벨)
import LostArkMultiTool.Models.FrontierRewardData;      // 보상표 · 이름
import LostArkMultiTool.Services.FrontierRewardStore;   // 저장
import LostArkMultiTool.Views.FrontierRewardView;       // 화면
import LostArkMultiTool.Views.PageLayout;               // 히어로 · KPI · 이름 값 줄
import LostArkMultiTool.Views.RosterProvider;           // 원정대 목록
import LostArkMultiTool.Views.Theme;                    // 색

namespace LostArkMultiTool::Views  // 화면 네임스페이스 시작
{
    namespace  // 파일 내부 전용 상수 · 보조 함수 영역 시작
    {
        namespace Data = Models::FrontierRewardData;      // 보상표 (짧게 쓰기)
        namespace Calc = Core::FrontierRewardCalculator;  // 계산 (짧게 쓰기)

        constexpr std::wstring_view TAB_TITLE{ L"가디언 프론티어 보상" };  // 탭 제목 (도구 검색 · 미니 모드에도 보임)

        // ===== 표시 =====
        constexpr int COUNT_DECIMALS{ 0 };                                       // 수량은 정수
        constexpr int LEVEL_DECIMALS{ 2 };                                       // 아이템 레벨 소수 둘째 자리
        constexpr std::size_t MATERIALS_PER_LINE{ 2 };                           // 받는 재료 칸 한 줄에 놓는 재료 수
        constexpr std::wstring_view NONE_TEXT{ L"-" };                           // 안 함
        constexpr std::wstring_view MATERIAL_SEPARATOR{ L" · " };                // 재료 사이
        constexpr std::wstring_view LINE_BREAK{ L"\n" };                         // 재료 줄 바꿈
        constexpr std::wstring_view LEVEL_FORMAT{ L"Lv.{}" };                    // 레벨
        constexpr std::wstring_view DETAIL_FORMAT{ L"{}\n{}" };                  // 직업 + 레벨 두 줄
        constexpr std::wstring_view ITEM_FORMAT{ L"{} {}" };                     // "파괴석 211" · "고대 1800"
        constexpr std::wstring_view COUNT_FORMAT{ L"{}개" };                     // 개수
        constexpr std::wstring_view EQUIPMENT_LABEL_FORMAT{ L"{} {} 장비 · 장신구" };  // "고대 1800 장비 · 장신구"

        // ===== 히어로 · KPI =====
        constexpr std::wstring_view HERO_LABEL{ L"합성하면 가장 높은 보석 · 원정대 총합" };        // 히어로 이름
        constexpr std::wstring_view HERO_SUB_FORMAT{ L"이번 주 1레벨 {}개를 합성했을 때" };        // 히어로 설명
        constexpr std::wstring_view GEM_VALUE_FORMAT{ L"{}레벨 {}개" };                            // "7레벨 2개"
        constexpr std::wstring_view RADIANT_LABEL_FORMAT{ L"{}레벨 광휘의 보석" };                 // 10레벨까지
        constexpr std::wstring_view STELLAR_LABEL_FORMAT{ L"{}레벨 성휘의 보석" };                 // 11레벨부터
        constexpr std::wstring_view HERO_EMPTY_VALUE{ L"아직 입력 전" };                           // 입력이 없을 때 값
        constexpr std::wstring_view HERO_NO_ROSTER_SUB{ L"원정대 동기화를 눌러 주세요" };           // 원정대가 없을 때
        constexpr std::wstring_view HERO_NO_STAGE_SUB{ L"캐릭터마다 최고 단계를 적어 주세요" };      // 단계가 없을 때
        constexpr std::wstring_view ENTERED_LABEL{ L"입력한 캐릭터" };                             // KPI 1 이름
        constexpr std::wstring_view ENTERED_FORMAT{ L"{} / {}명" };                                // KPI 1 값
        constexpr std::wstring_view ENTERED_SUB{ L"0단계는 보상 없음" };                           // KPI 1 설명
        constexpr std::wstring_view BEST_STAGE_LABEL{ L"가장 높은 단계" };                         // KPI 2 이름
        constexpr std::wstring_view BEST_STAGE_FORMAT{ L"{}단계" };                                // KPI 2 값
        constexpr std::wstring_view BEST_STAGE_SUB_FORMAT{ L"{}명이 이 단계" };                    // KPI 2 설명
        constexpr std::wstring_view EQUIPMENT_LABEL{ L"장비 · 장신구" };                           // KPI 3 이름
        constexpr std::wstring_view EQUIPMENT_SUB_FORMAT{ L"가장 높은 등급 {} {}" };               // KPI 3 설명

        // ===== 알림 =====
        constexpr std::wstring_view LOAD_WARNING_TITLE{ L"저장 파일 안내" };                                      // 불러오기 경고 제목
        constexpr std::wstring_view SAVE_ERROR_TITLE{ L"저장 오류" };                                            // 저장 오류 제목
        constexpr std::wstring_view SAVE_ERROR_TEXT{ L"가디언 프론티어 입력을 저장하지 못했어요.\n" };           // 저장 오류 앞 문구
        constexpr std::wstring_view INVALID_STAGE_FORMAT{ L"최고 단계는 {} ~ {} 사이로 적어 주세요." };          // 범위 밖 입력
        constexpr std::wstring_view NO_PROVIDER_TEXT{ L"원정대를 불러올 곳이 연결되지 않았어요." };              // 원정대 제공자 없음
        constexpr std::string_view SHUTDOWN_SAVE_FAILED_FORMAT{ "가디언 프론티어 종료 저장 실패: {}" };           // 종료 중 저장 실패 기록

        // UTF-8 이름 → 화면 글자
        [[nodiscard]] std::wstring ToWide(std::string_view text)  // UTF-8 이름 → 화면 글자
        {
            return Core::TextEncoding::UTF8ToWide(text);  // 변환
        }

        // 수량 → "1,234"
        [[nodiscard]] std::wstring FormatCount(std::int64_t count)  // 수량 → "1,234"
        {
            return Core::NumberFormat::FormatNumber(static_cast<double>(count), COUNT_DECIMALS);  // 천 단위 콤마
        }

        // 단계 글자 → 단계 (빈칸 = 0, 숫자가 아니거나 0 ~ 15 밖이면 nullopt)
        [[nodiscard]] std::optional<int> ParseStage(std::wstring_view text)  // 단계 글자 → 단계 (빈칸 = 0, 숫자가 아니거나 0 ~ 15 밖이면 nullopt)
        {
            constexpr int DECIMAL_BASE{ 10 };                                       // 십진수
            int stage{};                                                            // 읽은 값
            for (const wchar_t character : text)                                    // 글자마다
            {
                if (character == L' ') continue;                                    // 붙여 넣은 빈칸은 무시
                if (character < L'0' || character > L'9') return std::nullopt;      // 숫자가 아님
                stage = stage * DECIMAL_BASE + static_cast<int>(character - L'0');  // 자리 올림
                if (stage > Data::MAX_STAGE) return std::nullopt;                   // 넘으면 바로 멈춤 (긴 숫자도 안전)
            }
            return stage;                                                           // 0 ~ 15
        }

        // 직업 · 레벨 두 줄 (모르는 캐릭터면 "-")
        [[nodiscard]] std::wstring MakeDetail(const Models::Character* character)  // 직업 · 레벨 두 줄 (모르는 캐릭터면 "-")
        {
            if (!character) return std::wstring{ NONE_TEXT };                                                        // 저장된 정보 없음
            const std::wstring level{ std::format(LEVEL_FORMAT, Core::NumberFormat::FormatNumber(character->GetItemLevel(), LEVEL_DECIMALS)) };  // "Lv.1,740.83"
            const std::optional<std::string>& className{ character->GetClassName() };                                // 직업
            return className.has_value() ? std::format(DETAIL_FORMAT, ToWide(*className), level) : level;            // 직업을 모르면 레벨만
        }

        // 고른 묶음의 받는 재료 (두 종류씩 한 줄, 0개는 뺌)
        [[nodiscard]] std::wstring MakeMaterialText(const Calc::RewardTotal& reward, Data::MaterialKind material)  // 고른 묶음의 받는 재료 (두 종류씩 한 줄, 0개는 뺌)
        {
            std::wstring text;                                                       // 결과
            std::size_t count{};                                                     // 적은 재료 수
            for (const Data::RewardItem item : Data::GetMaterialItems(material))     // 재료 4종
            {
                const std::int64_t amount{ reward.GetAmount(item) };                 // 수량
                if (amount <= 0) continue;                                           // 낮은 단계의 조율석 등
                if (count > 0) text += count % MATERIALS_PER_LINE == 0 ? LINE_BREAK : MATERIAL_SEPARATOR;  // 앞 재료와 나눔
                text += std::format(ITEM_FORMAT, ToWide(Data::GetItemShortName(item)), FormatCount(amount));  // "파괴석 211"
                ++count;                                                             // 다음 재료
            }
            return text.empty() ? std::wstring{ NONE_TEXT } : text;                  // 받는 것이 없으면 "-"
        }

        // 품목 수량 줄 붙이기 (0개는 뺌)
        void AppendItemRow(std::vector<PageLayout::KeyValueRow>& rows, const Calc::RewardTotal& total, Data::RewardItem item)  // 품목 수량 줄 붙이기 (0개는 뺌)
        {
            const std::int64_t amount{ total.GetAmount(item) };  // 수량
            if (amount <= 0) return;                             // 받지 않음
            rows.push_back(PageLayout::KeyValueRow{ ToWide(Data::GetItemName(item)), FormatCount(amount), Theme::TEXT_COLOR });  // 품목 … 수량
        }

        // 1레벨 보석 수 → 합성했을 때 가장 높은 보석 "7레벨 2개" (없으면 "-")
        [[nodiscard]] std::wstring MakeTopGemText(std::int64_t levelOneCount)  // 1레벨 보석 수 → 가장 높은 보석 글자
        {
            const Calc::FusedGems gems{ Calc::FuseGems(levelOneCount) };      // 끝까지 합성
            const int topLevel{ gems.FindTopLevel() };                        // 가장 높은 레벨
            return topLevel > 0 ? std::format(GEM_VALUE_FORMAT, topLevel, FormatCount(gems.GetCount(topLevel))) : std::wstring{ NONE_TEXT };  // 레벨 + 개수
        }

        // 합성한 보석 줄 붙이기 (높은 레벨부터, 짝이 안 맞아 남는 낮은 레벨도 모두)
        void AppendGemRows(std::vector<PageLayout::KeyValueRow>& rows, std::int64_t levelOneCount)  // 합성한 보석 줄 붙이기
        {
            const Calc::FusedGems gems{ Calc::FuseGems(levelOneCount) };      // 끝까지 합성
            for (int level{ Calc::MAX_GEM_LEVEL }; level > 0; --level)        // 높은 레벨부터
            {
                const std::int64_t count{ gems.GetCount(level) };             // 그 레벨 개수
                if (count <= 0) continue;                                     // 없음
                rows.push_back(PageLayout::KeyValueRow{ level <= Calc::MAX_RADIANT_GEM_LEVEL ? std::format(RADIANT_LABEL_FORMAT, level) : std::format(STELLAR_LABEL_FORMAT, level),  // 광휘 · 성휘 이름
                    std::format(COUNT_FORMAT, FormatCount(count)), Theme::HIGHLIGHT_TEXT_COLOR });  // 개수 · 골드색
            }
        }

        // 합계 → 카드 줄 (보석 → 장비 · 장신구 높은 등급부터 → 나머지 품목)
        [[nodiscard]] std::vector<PageLayout::KeyValueRow> MakeTotalRows(const Calc::RewardTotal& total)  // 합계 → 카드 줄 (보석 → 장비 · 장신구 높은 등급부터 → 나머지 품목)
        {
            std::vector<PageLayout::KeyValueRow> rows;                           // 결과
            AppendGemRows(rows, total.GetAmount(Data::RewardItem::ITEM_GEM));    // 합성한 보석을 맨 위에
            for (std::size_t index{ Data::EQUIPMENT_GRADE_COUNT }; index > 0; --index)  // 높은 등급부터
            {
                const Data::EquipmentGrade grade{ static_cast<Data::EquipmentGrade>(index - 1) };  // 등급
                const std::int64_t count{ total.GetEquipmentCount(grade) };                        // 개수
                if (count <= 0) continue;                                                          // 받지 않음
                rows.push_back(PageLayout::KeyValueRow{ std::format(EQUIPMENT_LABEL_FORMAT, ToWide(Data::GetGradeName(grade)), Data::GetGradeItemLevel(grade)),  // "고대 1800 장비 · 장신구"
                    std::format(COUNT_FORMAT, FormatCount(count)), Theme::GetGradeColor(Data::GetGradeName(grade)) });                                          // "3개" · 등급 색
            }
            for (std::size_t index{}; index < Data::REWARD_ITEM_COUNT; ++index)  // 나머지 품목
            {
                if (const Data::RewardItem item{ static_cast<Data::RewardItem>(index) }; item != Data::RewardItem::ITEM_GEM) AppendItemRow(rows, total, item);  // 보석은 위에서 넣음
            }
            return rows;                                                         // 카드에 넘김
        }

        // 캐릭터 한 명의 보상 → 표 한 줄
        [[nodiscard]] FrontierCharacterRow MakeCharacterRow(const std::string& name, const std::wstring& detail, const Calc::CharacterInput& input)  // 캐릭터 한 명의 보상 → 표 한 줄
        {
            const Calc::RewardTotal reward{ Calc::CalculateWeekly(input) };                     // 이번 주 보상
            FrontierCharacterRow row;                                                           // 결과
            row.m_name = ToWide(name);                                                          // 이름
            row.m_detail = detail;                                                              // 직업 · 레벨
            row.m_stage = input.m_stage;                                                        // 단계
            row.m_materialIndex = static_cast<std::size_t>(input.m_material);                   // 택1 재료
            row.m_gem = NONE_TEXT;                                                              // 안 함 기본값
            row.m_equipment = NONE_TEXT;                                                        // 안 함 기본값
            row.m_equipmentColor = Theme::MUTED_TEXT_COLOR;                                     // 안 함 기본색
            if (const std::optional<Data::EquipmentGrade> grade{ reward.FindBestGrade() }; grade.has_value())  // 보상이 있으면
            {
                row.m_gem = MakeTopGemText(reward.GetAmount(Data::RewardItem::ITEM_GEM));       // 합성했을 때 가장 높은 보석
                row.m_equipment = std::format(ITEM_FORMAT, ToWide(Data::GetGradeName(*grade)), Data::GetGradeItemLevel(*grade));  // "고대 1800"
                row.m_equipmentColor = Theme::GetGradeColor(Data::GetGradeName(*grade));        // 등급 색
            }
            row.m_materials = MakeMaterialText(reward, input.m_material);                       // 받는 재료
            return row;                                                                         // 표 한 줄
        }

        // 모든 캐릭터 입력 → 히어로 · KPI · 총합 카드
        [[nodiscard]] FrontierOverview MakeOverview(std::span<const Calc::CharacterInput> inputs)  // 모든 캐릭터 입력 → 히어로 · KPI · 총합 카드
        {
            const Calc::RewardTotal weekly{ Calc::CalculateWeeklyTotal(inputs) };               // 주간 원정대 총합
            const auto enteredCount{ std::ranges::count_if(inputs, [](const Calc::CharacterInput& input) { return input.m_stage > Data::NO_STAGE; }) };  // 단계를 적은 캐릭터 수
            int bestStage{ Data::NO_STAGE };                                                    // 가장 높은 단계
            for (const Calc::CharacterInput& input : inputs) bestStage = std::max(bestStage, input.m_stage);  // 캐릭터마다
            const auto bestCount{ std::ranges::count(inputs, bestStage, &Calc::CharacterInput::m_stage) };    // 그 단계인 캐릭터 수
            const bool hasReward{ enteredCount > 0 };                                           // 보여 줄 보상이 있는지

            FrontierOverview overview;                                                          // 결과
            overview.m_hero.m_label = HERO_LABEL;                                               // 히어로 이름
            overview.m_hero.m_value = hasReward ? MakeTopGemText(weekly.GetAmount(Data::RewardItem::ITEM_GEM)) : std::wstring{ HERO_EMPTY_VALUE };  // 보석 총합
            overview.m_hero.m_sub = hasReward ? std::format(HERO_SUB_FORMAT, FormatCount(weekly.GetAmount(Data::RewardItem::ITEM_GEM))) : std::wstring{ inputs.empty() ? HERO_NO_ROSTER_SUB : HERO_NO_STAGE_SUB };  // 설명 · 다음에 할 일
            if (!hasReward) overview.m_hero.m_valueColor = Theme::MUTED_TEXT_COLOR;             // 값이 없으면 흐리게

            overview.m_kpis.push_back(PageLayout::KpiItem{ std::wstring{ ENTERED_LABEL }, std::format(ENTERED_FORMAT, enteredCount, inputs.size()), std::wstring{ ENTERED_SUB } });  // 입력한 캐릭터
            overview.m_kpis.push_back(PageLayout::KpiItem{ std::wstring{ BEST_STAGE_LABEL }, hasReward ? std::format(BEST_STAGE_FORMAT, bestStage) : std::wstring{ NONE_TEXT },      // 가장 높은 단계
                hasReward ? std::format(BEST_STAGE_SUB_FORMAT, bestCount) : std::wstring{} });                                                                                       // 그 단계 인원
            const std::optional<Data::EquipmentGrade> bestGrade{ weekly.FindBestGrade() };      // 가장 높은 등급
            overview.m_kpis.push_back(PageLayout::KpiItem{ std::wstring{ EQUIPMENT_LABEL }, bestGrade.has_value() ? std::format(COUNT_FORMAT, FormatCount(weekly.GetEquipmentTotal())) : std::wstring{ NONE_TEXT },  // 장비 · 장신구 개수
                bestGrade.has_value() ? std::format(EQUIPMENT_SUB_FORMAT, ToWide(Data::GetGradeName(*bestGrade)), Data::GetGradeItemLevel(*bestGrade)) : std::wstring{} });                                       // 가장 높은 등급

            overview.m_weeklyRows = MakeTotalRows(weekly);                                      // 주간 카드
            overview.m_firstClearRows = MakeTotalRows(Calc::CalculateFirstClearTotal(inputs));  // 최초 완료 카드 (가디언 1종 기준)
            return overview;                                                                    // 화면에 넘김
        }
    }

    FrontierRewardManager::FrontierRewardManager() = default;  // 원정대 연결 없이 생성 (헤드리스 검사)

    FrontierRewardManager::FrontierRewardManager(RosterProvider& rosterProvider)  // 원정대 제공자와 함께 생성
        : m_rosterProvider{ &rosterProvider }  // 원정대 제공자 (Application이 소유, 이 매니저보다 늦게 해제)
    {}  // 본문에서 할 일 없음

    FrontierRewardManager::~FrontierRewardManager() = default;  // 소멸 (화면 · 저장소는 unique_ptr가 정리)

    std::wstring_view FrontierRewardManager::GetTabTitle() const noexcept  // 탭 제목
    {
        return TAB_TITLE;  // "가디언 프론티어 보상"
    }

    void FrontierRewardManager::Initialize(Core::ToolContext& context)  // 저장소 · 화면 생성, 이미 저장된 원정대 표시
    {
        m_context = &context;                                              // 공용 서비스
        m_store = std::make_unique<Services::FrontierRewardStore>();       // 저장 파일 읽기
        if (const std::optional<std::string>& warning{ m_store->GetLoadWarning() }; warning.has_value())  // 손상 복구 등 안내
        {
            context.m_notifier.ShowMessage(std::wstring{ LOAD_WARNING_TITLE }, ToWide(*warning), Core::NoticeKind::NOTICE_WARNING, nullptr);  // 안내 대화상자
        }

        m_view = std::make_unique<FrontierRewardView>(context.m_platform);                                              // 화면 생성
        m_view->SetOnSyncRoster([this](const std::wstring& name) { OnSyncRoster(name); });                              // 동기화
        m_view->SetOnStageEdited([this](std::size_t row, const std::wstring& text) { OnStageEdited(row, text); });      // 단계 입력
        m_view->SetOnMaterialClicked([this](std::size_t row) { OnMaterialClicked(row); });                              // 재료 바꾸기
        m_view->SetOnAllMaterialSelected([this](std::size_t index) { OnAllMaterialSelected(index); });                  // 모든 재료 바꾸기

        RefreshView();  // 원정대가 없을 때 안내부터
        CheckRoster();  // 이미 저장된 원정대가 있으면 바로 표시
    }

    void FrontierRewardManager::Shutdown()  // 저장하지 못한 입력을 다시 저장하고 정리
    {
        if (m_view) m_view->CommitEdit();  // 적던 단계 확정 (확정되면 바로 저장)
        if (m_isDirty && m_store)          // 저장하지 못한 입력이 남았으면
        {
            try   // 예외가 나면 아래에서 처리
            {
                m_store->Save();  // 마지막으로 다시 시도
            }
            catch (const std::exception& error)  // 저장 실패
            {
                Core::AppLogger::GetInstance().Error(std::format(SHUTDOWN_SAVE_FAILED_FORMAT, error.what()));  // 종료 중이라 대화상자 대신 기록
            }
            m_isDirty = false;  // 저장 시도 끝
        }

        m_members.clear();          // 원정대 목록 비우기
        m_rosterRevision.reset();   // 목록 번호 초기화
        m_isSyncing = false;        // 동기화 표시 초기화
        m_view.reset();             // 화면 해제
        m_store.reset();            // 저장소 해제
        m_context = nullptr;        // 공용 서비스 해제
    }

    void FrontierRewardManager::OnActivated()  // 탭이 선택됨 (포커스 복원)
    {
        if (m_view) m_view->RestoreFocus();  // 입력 포커스 복원
    }

    void FrontierRewardManager::OnDeactivated()  // 탭 선택이 풀림 (편집 확정 · 포커스 내려놓기)
    {
        if (!m_view) return;       // 초기화 전
        m_view->CommitEdit();      // 적던 단계 확정
        m_view->SuspendFocus();    // 포커스 내려놓기 (한글 조합 확정)
        // 저장에 실패한 입력은 다음 입력 때 · 종료 때 다시 저장 (안내 창이 열릴 때도 여기로 오므로 다시 시도하면 안내가 겹침)
    }

    void FrontierRewardManager::Update(double deltaSeconds)  // 보는 탭: 화면 + 원정대 변경 확인
    {
        if (!m_view) return;             // 초기화 전 · 정리 뒤
        m_view->Update(deltaSeconds);    // 화면 갱신
        CheckRoster();                   // 원정대 변경 확인
    }

    void FrontierRewardManager::UpdateBackground(double)  // 안 보는 탭: 원정대 변경 확인만
    {
        CheckRoster();  // 다른 탭에서 동기화해도 바로 반영
    }

    void FrontierRewardManager::Render(Core::Renderer& renderer, const Core::RectF& contentArea)  // 화면 그리기
    {
        if (m_view) m_view->Render(renderer, contentArea);  // 화면 그리기
    }

    bool FrontierRewardManager::HandleInput(const Core::InputEvent& event)  // 입력 처리
    {
        return m_view && m_view->HandleInput(event);  // 화면에 입력 전달
    }

    Core::CursorShape FrontierRewardManager::GetCursor() const noexcept  // 커서 모양
    {
        return m_view ? m_view->GetCursor() : Core::CursorShape::CURSOR_ARROW;  // 화면 커서 (없으면 화살표)
    }

    // ===================== 사용자 동작 =====================

    void FrontierRewardManager::OnSyncRoster(const std::wstring& characterName)  // [원정대 동기화]
    {
        if (!m_rosterProvider)  // 연결이 없으면 안내만
        {
            if (m_context) m_context->m_notifier.ShowToast(std::wstring{ NO_PROVIDER_TEXT }, Core::NoticeKind::NOTICE_WARNING);  // 토스트
            return;   // 더 할 일 없음
        }
        m_rosterProvider->RefreshRoster(characterName);  // 귀속재료 계산기의 동기화 (빈 이름 · 실패 안내도 그쪽이 함)
        CheckRoster();                                   // 버튼을 "동기화 중..."으로
    }

    void FrontierRewardManager::OnStageEdited(std::size_t row, const std::wstring& text)  // 최고 단계 입력
    {
        if (!m_store || !m_context || row >= m_members.size()) return;  // 초기화 전 · 범위 밖

        const std::optional<int> stage{ ParseStage(text) };  // 글자 → 단계
        if (!stage.has_value())                              // 0 ~ 15가 아니면
        {
            m_context->m_notifier.ShowToast(std::format(INVALID_STAGE_FORMAT, Data::NO_STAGE, Data::MAX_STAGE), Core::NoticeKind::NOTICE_WARNING);  // 안내
            RefreshView();                                   // 원래 값으로 되돌림
            return;   // 더 할 일 없음
        }
        RosterMember& member{ m_members[row] };              // 고친 캐릭터
        member.m_input.m_stage = *stage;                     // 새 단계
        m_store->SetInput(member.m_name, member.m_input);    // 저장소에 반영
        RefreshView();                                       // 다시 계산
        SaveData();                                          // 바로 저장
    }

    void FrontierRewardManager::OnMaterialClicked(std::size_t row)  // 한 캐릭터 재료 바꾸기
    {
        if (!m_store || row >= m_members.size()) return;     // 초기화 전 · 범위 밖
        RosterMember& member{ m_members[row] };              // 누른 캐릭터
        member.m_input.m_material = member.m_input.m_material == Data::MaterialKind::MATERIAL_EQUIPMENT ? Data::MaterialKind::MATERIAL_ACCESSORY : Data::MaterialKind::MATERIAL_EQUIPMENT;  // 장비 ↔ 장신구
        m_store->SetInput(member.m_name, member.m_input);    // 저장소에 반영
        RefreshView();                                       // 다시 계산
        SaveData();                                          // 바로 저장
    }

    void FrontierRewardManager::OnAllMaterialSelected(std::size_t materialIndex)  // 모든 캐릭터 재료 바꾸기
    {
        if (!m_store || !m_view || materialIndex >= Data::MATERIAL_KIND_COUNT || m_members.empty()) return;  // 초기화 전 · 범위 밖 · 원정대 없음
        m_view->CommitEdit();                                                    // 적던 단계 먼저 확정
        for (RosterMember& member : m_members)                                   // 지금 원정대 모두
        {
            member.m_input.m_material = static_cast<Data::MaterialKind>(materialIndex);  // 고른 재료
            m_store->SetInput(member.m_name, member.m_input);                    // 저장소에 반영
        }
        RefreshView();                                                           // 다시 계산
        SaveData();                                                              // 바로 저장
    }

    // ===================== 원정대 · 계산 · 저장 =====================

    void FrontierRewardManager::CheckRoster()  // 원정대 목록 번호 · 동기화 상태 확인 (바뀌었을 때만 반영)
    {
        if (!m_rosterProvider || !m_view) return;  // 연결 없음 · 초기화 전 (헤드리스 검사에서도 안전)

        if (const bool isSyncing{ m_rosterProvider->IsRosterSyncing() }; isSyncing != m_isSyncing)  // 동기화 상태가 바뀜
        {
            m_isSyncing = isSyncing;          // 기억
            m_view->SetSyncBusy(isSyncing);   // 버튼 상태
        }
        if (m_rosterRevision == m_rosterProvider->GetRosterRevision()) return;  // 목록이 그대로
        m_view->CommitEdit();                                                   // 표가 바뀌기 전에 적던 단계를 원래 캐릭터에 저장
        RebuildMembers();                                                       // 표 다시 만들기
    }

    void FrontierRewardManager::RebuildMembers()  // 원정대 목록 + 저장된 입력 → 표
    {
        m_rosterRevision = m_rosterProvider->GetRosterRevision();                  // 반영한 번호
        m_members.clear();                                                         // 새로 채움
        for (const std::string& name : m_rosterProvider->GetRosterNames())         // 귀속재료 계산기와 같은 순서
        {
            m_members.push_back(RosterMember{ name, MakeDetail(m_rosterProvider->FindCharacter(name)), m_store->GetInput(name) });  // 이름 · 직업 · 저장된 입력
        }
        if (!m_members.empty() && m_view->GetCharacterName().empty()) m_view->SetCharacterName(ToWide(m_members.front().m_name));  // 이름 칸이 비었으면 첫 캐릭터 (적은 이름은 그대로)
        RefreshView();                                                             // 계산 · 표시
    }

    void FrontierRewardManager::RefreshView()  // 다시 계산해 화면에 넘김
    {
        if (!m_view) return;                           // 초기화 전
        std::vector<FrontierCharacterRow> rows;        // 표
        std::vector<Calc::CharacterInput> inputs;      // 계산 입력
        rows.reserve(m_members.size());                // 한 번에 확보
        inputs.reserve(m_members.size());              // 한 번에 확보
        for (const RosterMember& member : m_members)   // 캐릭터마다
        {
            rows.push_back(MakeCharacterRow(member.m_name, member.m_detail, member.m_input));  // 표 한 줄
            inputs.push_back(member.m_input);                                                  // 계산 입력
        }
        m_view->SetRows(rows);                         // 표
        m_view->SetOverview(MakeOverview(inputs));     // 히어로 · 총합
    }

    void FrontierRewardManager::SaveData()  // 저장 (실패하면 안내하고 다음 기회에 다시)
    {
        if (!m_store) return;       // 초기화 전
        m_isDirty = true;           // 성공할 때까지 남겨 둠
        try   // 예외가 나면 아래에서 처리
        {
            m_store->Save();        // 파일에 저장
            m_isDirty = false;      // 저장 완료
        }
        catch (const std::exception& error)  // 저장 실패
        {
            if (m_context) m_context->m_notifier.ShowMessage(std::wstring{ SAVE_ERROR_TITLE }, std::wstring{ SAVE_ERROR_TEXT } + ToWide(error.what()), Core::NoticeKind::NOTICE_ERROR, nullptr);  // 저장 실패 안내
        }
    }
}
