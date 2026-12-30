module LostArkMultiTool.Views.CalculatorManager;

// 귀속재료 계산기 매니저 중 화면 갱신: 캐릭터 목록 · 고른 항목 · 표 · 합계 · 그래프 · 히어로 띠 (Calculator_Manager.cpp에서 나눔)

import std;
import LostArkMultiTool.Core.APPConstants;
import LostArkMultiTool.Core.AssetCalculator;
import LostArkMultiTool.Core.DataRepository;
import LostArkMultiTool.Core.NumberFormat;
import LostArkMultiTool.Core.Platform;
import LostArkMultiTool.Core.TextEncoding;
import LostArkMultiTool.Core.ToolContext;
import LostArkMultiTool.Models.Character;
import LostArkMultiTool.Models.ItemData;
import LostArkMultiTool.Models.PriceData;
import LostArkMultiTool.Models.UserData;
import LostArkMultiTool.Views.CalculatorCommon;   // 함께 쓰는 상수 · 수량 읽기
import LostArkMultiTool.Views.CalculatorView;
import LostArkMultiTool.Views.UI.LineChart;

namespace LostArkMultiTool::Views
{
    using namespace CalculatorCommon;   // 함께 쓰는 상수 · 함수 (FIRST_MATERIAL_INDEX · EMPTY_QUANTITY · GetQuantity)

    namespace
    {
        constexpr std::size_t ROSTER_ITEM_INDEX{ 0 };        // 캐릭터 선택 0번 = 원정대 총합
        constexpr std::size_t FIRST_CHARACTER_INDEX{ 1 };    // 캐릭터 선택 1번 = 레벨이 가장 높은 캐릭터
        constexpr int AMOUNT_DECIMALS{ 0 };

        // ===== 문구 =====
        constexpr std::wstring_view CHART_TITLE_TEXT{ L"날짜별 원정대 총 자산 (골드)" };   // 총자산 숫자는 히어로 띠에 따로 표시
        constexpr std::wstring_view ROSTER_ITEM_FORMAT{ L"원정대 총합 (캐릭터 {}명)" };      // 캐릭터 선택 맨 위 항목
        constexpr std::wstring_view CHART_EMPTY_TEXT{ L"아직 자산 기록이 없어요 · [시세 갱신] 후 기록돼요" };
        constexpr std::wstring_view TRAY_TOOLTIP_FORMAT{ L"원정대 자산: {} 골드" };

        // 캐릭터 선택에 보일 글자: "이름 (직업, Lv.1740.83)" (원본 GetDisplayName)
        [[nodiscard]] std::wstring MakeDisplayName(const std::string& name, const Models::Character& character)
        {
            const std::wstring wideName{ Core::TextEncoding::UTF8ToWide(name) };
            const std::optional<std::string>& className{ character.GetClassName() };
            if (!className.has_value() || className->empty()) return wideName;

            return std::format(L"{} ({}, Lv.{})", wideName, Core::TextEncoding::UTF8ToWide(*className), character.GetItemLevel());
        }

        // 저장 키 "yyyy-MM-dd" → 그래프 글자 "MM/dd" (형식이 다르면 그대로)
        [[nodiscard]] std::wstring ToChartDateLabel(const std::string& historyKey)
        {
            if (const auto date{ Models::UserData::ParseHistoryKey(historyKey) }; date.has_value())
            {
                return std::format(L"{:02}/{:02}", static_cast<unsigned>(date->month()), static_cast<unsigned>(date->day()));
            }
            return Core::TextEncoding::UTF8ToWide(historyKey);
        }
    }

    // 선택 번호 → 고른 항목 (0번 = 원정대 총합, 1번부터 캐릭터)
    CalculatorSelection ResolveCalculatorSelection(std::optional<std::size_t> selectedIndex, std::size_t characterCount) noexcept
    {
        if (!selectedIndex.has_value() || characterCount == 0) return {};                                    // 고른 항목 없음
        if (*selectedIndex == ROSTER_ITEM_INDEX) return CalculatorSelection{ true, std::nullopt };           // 원정대 총합

        const std::size_t characterIndex{ *selectedIndex - FIRST_CHARACTER_INDEX };                          // 이름 번호
        if (characterIndex >= characterCount) return {};                                                     // 경계 검사
        return CalculatorSelection{ false, characterIndex };                                                 // 캐릭터
    }

    // 캐릭터들의 재료 하나 보유수량 합
    double SumMaterialQuantity(std::span<const Models::Character* const> characters, std::string_view materialKey)
    {
        double quantity{};   // 합계
        for (const Models::Character* character : characters)   // 캐릭터마다
        {
            if (character != nullptr) quantity += GetQuantity(character->GetMaterial(materialKey));   // 보유수량을 더함
        }
        return quantity;   // 모든 캐릭터의 합
    }

    // 원정대 총합: 재료마다 모든 캐릭터의 수량 합계 (증감은 캐릭터마다 입력한 때가 달라서 표시하지 않음)
    void CalculatorManager::ShowRosterSelection()
    {
        const std::vector<const Models::Character*> characters{ GetDisplayedCharacters() };   // 모든 캐릭터
        for (std::size_t index{ FIRST_MATERIAL_INDEX }; index < Core::APPConstants::MAT_KEYS.size(); ++index)   // 재료마다
        {
            m_view->ShowQuantity(index, SumMaterialQuantity(characters, Core::APPConstants::MAT_KEYS[index]), EMPTY_QUANTITY);   // 합계 (증감 없음)
        }
        RefreshView();   // 재료값 · 합계 · KPI (캐릭터마다 이미 계산된 값을 더하기만 함)
    }

    // 캐릭터 선택 목록: 맨 위 원정대 총합 + 아이템 레벨 높은 순
    void CalculatorManager::LoadCharacterList()
    {
        const bool wasRosterTotal{ GetSelection().m_isRosterTotal };   // 목록을 바꾸기 전에 원정대 총합을 보고 있었는지
        std::vector<std::pair<const std::string*, const Models::Character*>> sorted;
        for (const auto& [name, character] : m_repository->GetData().GetCharacters()) sorted.emplace_back(&name, &character);

        // 레벨이 같으면 이름순 (실행할 때마다 순서가 바뀌지 않게)
        std::ranges::sort(sorted, [](const auto& left, const auto& right)
        {
            if (left.second->GetItemLevel() != right.second->GetItemLevel()) return left.second->GetItemLevel() > right.second->GetItemLevel();
            return *left.first < *right.first;
        });

        std::vector<std::wstring> items;
        items.reserve(sorted.size() + FIRST_CHARACTER_INDEX);   // 원정대 총합 자리까지
        if (!sorted.empty()) items.push_back(std::format(ROSTER_ITEM_FORMAT, sorted.size()));   // 맨 위 항목 (캐릭터가 없으면 넣지 않음)
        m_characterNames.clear();
        for (const auto& [name, character] : sorted)
        {
            m_characterNames.push_back(*name);
            items.push_back(MakeDisplayName(*name, *character));
        }

        // 기본 선택은 첫 번째 캐릭터 (바로 입력할 수 있게), 원정대 총합을 보고 있었으면 그대로 (캐릭터가 없으면 선택 없음)
        std::optional<std::size_t> selectedIndex;   // 고를 번호
        if (!m_characterNames.empty()) selectedIndex = wasRosterTotal ? ROSTER_ITEM_INDEX : FIRST_CHARACTER_INDEX;   // 총합 유지 · 첫 캐릭터
        m_view->SetCharacterItems(std::move(items), selectedIndex);
        SelectCharacter();
        ++m_rosterRevision;   // 목록이 바뀜 (화면 인식이 이름을 다시 받아 감)
    }

    // 단가 · 재료값 · 합계 · 그래프 · 트레이 글자 갱신 (원본 RefreshUI)
    void CalculatorManager::RefreshView()
    {
        if (!m_view) return;

        const auto prices{ m_calculator->GetTopPrices() };   // 재료 단가 (재료당 하나)
        const std::vector<const Models::Character*> characters{ GetDisplayedCharacters() };

        double total{};   // 고른 캐릭터의 재료값 합계
        for (std::size_t index{ FIRST_MATERIAL_INDEX }; index < Core::APPConstants::MAT_KEYS.size(); ++index)
        {
            const std::string key{ Core::APPConstants::MAT_KEYS[index] };   // 재료 키
            if (const auto price{ prices.find(key) }; price != prices.end())
            {
                m_view->ShowPrice(index, price->second.GetCurrent(), price->second.GetDiff());   // 단가 + 등락
            }

            // 고른 캐릭터의 재료값 (캐릭터가 없으면 건너뜀)
            if (characters.empty()) continue;

            double value{};   // 재료값 (수량 × 단가)
            for (const Models::Character* character : characters)
            {
                const Models::ItemData& item{ character->GetMaterial(key) };              // 재료
                value += item.GetCalculatedTopValue() + item.GetCalculatedBotValue();     // 하위 계산값은 언제나 0 (옛 구조 호환)
            }
            m_view->ShowMaterialValue(index, value);   // 재료값 표시
            total += value;                            // 합계에 더함
        }
        if (!characters.empty()) m_view->ShowValueTotals(total);   // 재료값 합계 + ★ 캐릭터 자산 ★
        m_view->ShowRosterTotal(CalculateRosterTotal());   // 어떤 캐릭터를 골라도 표 맨 아래는 원정대 전체
        ShowRosterQuantities();

        const double currentTotal{ UpdateChart() };
        UpdateSummary();   // 히어로 · KPI
        m_context->m_platform.SetTrayTooltip(std::format(TRAY_TOOLTIP_FORMAT, Core::NumberFormat::FormatNumber(currentTotal, AMOUNT_DECIMALS)));
    }

    // 날짜별 원정대 자산 기록 → 그래프 (가장 최근 총 자산 반환)
    double CalculatorManager::UpdateChart()
    {
        std::vector<UI::ChartPoint> points;
        double currentTotal{};
        for (const auto& [dateKey, total] : m_repository->GetData().GetHistory())
        {
            points.push_back(UI::ChartPoint{ ToChartDateLabel(dateKey), total });
            currentTotal = total;
        }

        std::wstring title{ points.empty() ? std::wstring{ CHART_EMPTY_TEXT } : std::wstring{ CHART_TITLE_TEXT } };
        m_view->SetChart(std::move(title), std::move(points));
        return currentTotal;
    }

    // 히어로 · KPI에 보일 값 모으기 (저장된 기록과 이미 계산된 재료값을 읽기만 함 → 계산 · 저장은 그대로)
    void CalculatorManager::UpdateSummary()
    {
        CalculatorSummary summary;                                  // 결과
        const Models::UserData& data{ m_repository->GetData() };    // 저장 데이터

        // 가장 최근 기록 + 바로 앞 기록 (날짜순이라 마지막이 최근)
        for (const auto& [dateKey, total] : data.GetHistory())      // 기록마다
        {
            summary.m_previousTotal = summary.m_recordedTotal;                    // 지금까지의 마지막 → 바로 앞
            summary.m_previousDate = std::move(summary.m_recordedDate);           // 날짜도 함께
            summary.m_recordedTotal = total;                                      // 새 마지막
            summary.m_recordedDate = ToChartDateLabel(dateKey);                   // "12/25"
        }

        summary.m_hasPrices = m_calculator->HasPrices();   // 시세 전이면 계산값이 모두 0
        summary.m_refreshedText = m_refreshedText;         // 마지막 시세 갱신 시각

        // 캐릭터별 자산 (재료값 합계) + 고른 캐릭터(원정대 총합이면 모든 캐릭터)의 합계 · 값이 가장 큰 재료
        const bool isRosterTotal{ GetSelection().m_isRosterTotal };                     // 원정대 총합을 골랐는지
        std::array<double, Core::APPConstants::MAT_KEYS.size()> materialTotals{};       // 고른 범위의 재료별 재료값
        const std::optional<std::string> selectedName{ GetSelectedCharacterName() };   // 고른 캐릭터
        for (const auto& [name, character] : data.GetCharacters())                     // 캐릭터마다
        {
            const bool isSelected{ isRosterTotal || selectedName == name };            // 합계에 넣을 캐릭터인지
            CharacterAsset asset{ Core::TextEncoding::UTF8ToWide(name) };              // 이름
            for (std::size_t index{ FIRST_MATERIAL_INDEX }; index < Core::APPConstants::MAT_KEYS.size(); ++index)   // 재료마다
            {
                const Models::ItemData& item{ character.GetMaterial(Core::APPConstants::MAT_KEYS[index]) };         // 재료
                const double value{ item.GetCalculatedTopValue() + item.GetCalculatedBotValue() };                  // 재료값 (표와 같은 계산값)
                asset.m_total += value;                                                                             // 합계에 더함
                if (isSelected) materialTotals[index] += value;                                                     // 고른 범위의 재료별 합
            }
            if (isSelected)   // 고른 범위의 KPI
            {
                if (!isRosterTotal) summary.m_characterName = asset.m_name;   // 이름 (원정대 총합이면 화면이 인원수로 보여 줌)
                summary.m_characterTotal += asset.m_total;                    // 합계
            }
            summary.m_characters.push_back(std::move(asset));   // 목록에 추가
        }
        for (std::size_t index{ FIRST_MATERIAL_INDEX }; index < materialTotals.size(); ++index)   // 재료마다
        {
            if (materialTotals[index] <= summary.m_topMaterialValue) continue;   // 더 큰 값만
            summary.m_topMaterialIndex = index;                                  // 가장 큰 재료
            summary.m_topMaterialValue = materialTotals[index];                  // 그 재료값
        }
        std::ranges::sort(summary.m_characters, [](const CharacterAsset& left, const CharacterAsset& right)   // 큰 순 (같으면 이름순 → 실행할 때마다 순서가 바뀌지 않게)
        {
            return left.m_total != right.m_total ? left.m_total > right.m_total : left.m_name < right.m_name;   // 금액 → 이름
        });
        m_view->SetSummary(std::move(summary));   // 화면에 넘김
    }

    // 화면에 표시할 캐릭터 (고른 캐릭터 하나, 원정대 총합이면 모두, 없으면 빈 목록) — 포인터는 저장소 데이터를 가리키기만 함
    std::vector<const Models::Character*> CalculatorManager::GetDisplayedCharacters() const
    {
        std::vector<const Models::Character*> characters;
        const Models::UserData& data{ m_repository->GetData() };

        if (GetSelection().m_isRosterTotal)   // 원정대 총합
        {
            for (const auto& entry : data.GetCharacters()) characters.push_back(&entry.second);   // 모든 캐릭터
            return characters;
        }

        if (const std::optional<std::string> name{ GetSelectedCharacterName() }; name.has_value())
        {
            if (const Models::Character* character{ data.FindCharacter(*name) }; character != nullptr) characters.push_back(character);
        }
        return characters;
    }

    // 모든 캐릭터의 재료값 합계 (시세 갱신 때 모든 캐릭터가 함께 계산되므로 저장된 계산값을 더하기만 함)
    double CalculatorManager::CalculateRosterTotal() const
    {
        double rosterTotal{};
        for (const auto& entry : m_repository->GetData().GetCharacters())
        {
            for (std::size_t index{ FIRST_MATERIAL_INDEX }; index < Core::APPConstants::MAT_KEYS.size(); ++index)
            {
                const Models::ItemData& item{ entry.second.GetMaterial(Core::APPConstants::MAT_KEYS[index]) };
                rosterTotal += item.GetCalculatedTopValue() + item.GetCalculatedBotValue();
            }
        }
        return rosterTotal;
    }

    // 어떤 캐릭터를 골라도 원정대 자산 행은 원정대 전체 수량 (원정대 자산 골드와 같은 기준)
    void CalculatorManager::ShowRosterQuantities()
    {
        for (std::size_t index{ FIRST_MATERIAL_INDEX }; index < Core::APPConstants::MAT_KEYS.size(); ++index)
        {
            double quantity{};   // 원정대 전체 보유수량
            for (const auto& entry : m_repository->GetData().GetCharacters())
            {
                quantity += GetQuantity(entry.second.GetMaterial(Core::APPConstants::MAT_KEYS[index]));   // 캐릭터마다 더함
            }
            m_view->ShowRosterQuantity(index, quantity);   // 숫자 하나로 표시
        }
    }

    // 지금 고른 항목 (화면을 만들기 전이면 선택 없음)
    CalculatorSelection CalculatorManager::GetSelection() const noexcept
    {
        return m_view ? ResolveCalculatorSelection(m_view->GetSelectedCharacterIndex(), m_characterNames.size()) : CalculatorSelection{};   // 선택 번호 → 뜻
    }

    std::optional<std::string> CalculatorManager::GetSelectedCharacterName() const
    {
        const CalculatorSelection selection{ GetSelection() };                      // 고른 항목
        if (!selection.m_characterIndex.has_value()) return std::nullopt;           // 원정대 총합 · 선택 없음
        return m_characterNames[*selection.m_characterIndex];                       // 범위는 ResolveCalculatorSelection이 확인함
    }
}
