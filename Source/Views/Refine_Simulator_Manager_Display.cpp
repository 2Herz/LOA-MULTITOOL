module LostArkMultiTool.Views.RefineSimulatorManager;

// 재련 시뮬레이터 매니저 중 화면 갱신: 히어로 띠 · 슬롯 표 · 재료 표 · 1회 시도 비용 표 · 단계별 상세 · 상태 줄 (2부 슬롯 재련)

import std;
import LostArkMultiTool.Core.BackgroundTask;
import LostArkMultiTool.Core.LocalTime;
import LostArkMultiTool.Core.NumberFormat;
import LostArkMultiTool.Core.RefineSimulationService;
import LostArkMultiTool.Core.TextEncoding;
import LostArkMultiTool.Models.RefineData;
import LostArkMultiTool.Models.RefinePlan;
import LostArkMultiTool.Views.PageLayout;              // 히어로 띠 문구 구조체
import LostArkMultiTool.Views.RefineSimulatorCommon;   // 함께 쓰는 상수 · 문구 · 글자 변환
import LostArkMultiTool.Views.RefineSimulatorView;
import LostArkMultiTool.Views.Theme;                   // 히어로 값 색

namespace LostArkMultiTool::Views
{
    using namespace RefineSimulatorCommon;   // 함께 쓰는 상수 · 함수 (FormatShortGold · SLOT_NAMES · COST_KIND_ORDER 등)

    namespace
    {
        namespace RefineData = Models::RefineData;   // 재련 표 별칭
        using RefineData::EquipmentKind;
        using RefineData::RefineMaterial;

        // ===== 숫자 표시 =====
        constexpr double SMALL_PRICE_LIMIT{ 1.0 };       // 1골드 미만 가격은 소수 넷째 자리까지
        constexpr double MIDDLE_PRICE_LIMIT{ 100.0 };    // 100골드 미만은 소수 둘째 자리까지
        constexpr int SMALL_PRICE_DECIMALS{ 4 };         // 1골드 미만 소수 자리
        constexpr int MIDDLE_PRICE_DECIMALS{ 2 };        // 100골드 미만 소수 자리
        constexpr double SMALL_AMOUNT_LIMIT{ 10.0 };     // 10개 미만 기대 소모는 소수 첫째 자리까지
        constexpr int SMALL_AMOUNT_DECIMALS{ 1 };        // 10개 미만 소수 자리
        constexpr double MIN_SHOWN_AMOUNT{ 0.05 };       // 이보다 적은 기대 소모는 "-"
        constexpr int TRIES_DECIMALS{ 1 };               // 기대 시도 소수 자리
        constexpr int COST_INPUT_DECIMALS{ 2 };          // 1회 비용 입력 칸 소수 자리 (정수면 소수 없이 보임)
        constexpr int RATE_PERCENT_DIVISOR{ 100 };       // 만분율 → 퍼센트 (3000 → 30)
        constexpr int RATE_DECIMALS{ 1 };                // 1.5%처럼 소수 첫째 자리

        // ===== 문구 =====
        constexpr std::wstring_view EMPTY_TEXT{ L"-" };                          // 값 없음
        constexpr std::wstring_view SELECTED_TEXT{ L"포함" };                    // 계산 포함
        constexpr std::wstring_view UNSELECTED_TEXT{ L"제외" };                  // 계산 제외
        constexpr std::wstring_view SUPPORT_OFF_TEXT{ L"안 씀" };                // 선택 재료 안 씀
        constexpr std::wstring_view SUPPORT_EMBER_FORMAT{ L"불씨 {}" };          // 무기 선택 재료
        constexpr std::wstring_view SUPPORT_NEEDLE_FORMAT{ L"바늘 {}" };         // 방어구 선택 재료
        constexpr std::wstring_view TRIES_FORMAT{ L"{}회" };                     // 시도 수
        constexpr std::wstring_view DISTRIBUTION_FORMAT{ L"{} · {}회" };         // 중앙값 · 운 나쁜 10%
        constexpr std::wstring_view COST_MISSING_TEXT{ L"비용 미입력" };         // 1회 비용 없음
        constexpr std::wstring_view ATTEMPT_MISSING_TEXT{ L"미입력" };           // 단계 1회 비용 없음
        constexpr std::wstring_view TRADE_TEXT{ L"거래" };                       // 거래 재료
        constexpr std::wstring_view BOUND_TEXT{ L"귀속" };                       // 귀속 재료
        constexpr std::wstring_view GOLD_TRADE_TEXT{ L"일반 골드" };             // 골드 (거래)
        constexpr std::wstring_view GOLD_BOUND_TEXT{ L"귀속 골드" };             // 골드 (귀속)
        constexpr std::wstring_view KIND_WEAPON_TEXT{ L"무기" };                 // 1회 비용 표 종류
        constexpr std::wstring_view KIND_ARMOR_TEXT{ L"방어구" };                // 1회 비용 표 종류
        constexpr std::wstring_view BAND_SINGLE_FORMAT{ L"{}→{}" };              // 한 단계 구간
        constexpr std::wstring_view BAND_RANGE_FORMAT{ L"{}→{} ~ {}→{}" };       // 여러 단계 구간
        constexpr std::wstring_view RATE_FORMAT{ L"{}%" };                       // 확률
        constexpr std::wstring_view RATE_SUPPORT_FORMAT{ L"{}% (2배)" };         // 선택 재료 확률
        constexpr std::wstring_view STAGE_FORMAT{ L"{} → {}" };                  // 단계별 상세 단계
        constexpr std::wstring_view STAGE_TITLE_FORMAT{ L"단계별 상세 · {}" };   // 단계별 상세 카드 제목
        constexpr std::wstring_view TOTAL_FORMAT{ L"총 기대 {}" };                                       // 총 골드
        constexpr std::wstring_view TOTAL_HOLDING_FORMAT{ L"총 기대 {} (보유 −{})" };                     // 보유 반영 총 골드
        constexpr std::wstring_view TOTAL_MISSING_FORMAT{ L"총 골드: 비용 미입력 {}단계" };               // 1회 비용 없음
        constexpr std::wstring_view TOTAL_PRICE_MISSING_SUFFIX{ L" · 시세 없는 재료 0G" };                // 시세가 없는 재료가 있음
        constexpr std::wstring_view TOTAL_EMPTY_TEXT{ L"총 기대 -" };                                    // 결과 없음
        constexpr std::wstring_view SUMMARY_NO_SLOT_TEXT{ L"포함한 슬롯의 목표 단계를 현재보다 높게 정해 주세요." };   // 계산할 슬롯 없음
        constexpr std::wstring_view SUMMARY_REGRESSION_TEXT{ L"목표가 현재보다 낮은 슬롯이 있어요. (단계 낮추기는 안 돼요)" };   // 목표 < 현재

        // ===== 히어로 띠 =====
        constexpr std::wstring_view HERO_LABEL{ L"기대 골드 합" };                                       // 포함한 슬롯 전체
        constexpr std::wstring_view HERO_WAITING_TEXT{ L"계산 중..." };                                  // 아직 결과 없음
        constexpr std::wstring_view HERO_WAITING_SUB{ L"잠시만 기다려 주세요" };   // 결과를 기다리는 동안 설명
        constexpr std::wstring_view HERO_ERROR_TEXT{ L"계산 실패" };                                     // 계산 예외
        constexpr std::wstring_view HERO_ERROR_SUB{ L"아래 슬롯 재련 카드의 안내를 봐 주세요" };   // 오류 내용이 보이는 곳
        constexpr std::wstring_view HERO_NO_SLOT_TEXT{ L"목표 없음" };                                   // 계산할 슬롯 없음
        constexpr std::wstring_view HERO_NO_SLOT_SUB{ L"목표를 현재보다 높게 넣으면 계산해요" };   // 계산하려면 할 일
        constexpr std::wstring_view HERO_REGRESSION_TEXT{ L"목표 확인" };                                // 목표 < 현재
        constexpr std::wstring_view HERO_REGRESSION_SUB{ L"목표가 현재보다 낮은 슬롯이 있어요" };   // 계산할 수 없는 이유
        constexpr std::wstring_view HERO_MISSING_TEXT{ L"비용 미입력" };                                 // 1회 비용 없음
        constexpr std::wstring_view HERO_MISSING_SUB_FORMAT{ L"[1회 시도 비용] 주황색 줄을 채워요 ({}단계)" };   // 무엇을 넣어야 하는지
        constexpr std::wstring_view HERO_PRICE_MISSING_SUB{ L"시세 없는 재료는 0 G로 계산했어요" };   // 합계가 실제보다 적을 수 있음을 알림
        constexpr std::wstring_view HERO_HOLDING_SUB_FORMAT{ L"보유 재료로 {} 아낌" };   // 보유분으로 줄어든 골드
        constexpr std::wstring_view HERO_TOTAL_SUB{ L"포함한 슬롯을 목표까지 올릴 때 평균" };   // 합계의 뜻 (평소)
        constexpr std::wstring_view KPI_EMPTY_TEXT{ L"계산 전" };                                        // 결과 없음
        constexpr std::wstring_view KPI_EXPECTED_LABEL{ L"기대 시도" };   // 기대 시도 칸 이름
        constexpr std::wstring_view KPI_EXPECTED_SUB_FORMAT{ L"시뮬 중앙값 {}회" };   // 시뮬레이션 중앙값
        constexpr std::wstring_view KPI_MAX_LABEL{ L"장기백" };   // 장기백 칸 이름
        constexpr std::wstring_view KPI_MAX_SUB{ L"가장 운이 없을 때" };   // 장기백의 뜻
        constexpr std::wstring_view KPI_UNLUCKY_LABEL{ L"불운 10% 시도" };   // 불운 10% 칸 이름
        constexpr std::wstring_view KPI_UNLUCKY_SUB_FORMAT{ L"시뮬레이션 {}회" };   // 시뮬레이션 횟수
        constexpr std::wstring_view KPI_MEDIAN_COST_LABEL{ L"골드 중앙 · 불운 10%" };   // 골드 분포 칸 이름
        constexpr std::wstring_view KPI_MEDIAN_COST_SUB_FORMAT{ L"불운 {}" };                // 이름에 10%가 있어 짧게 (좁은 창에서 안 잘리게)
        constexpr std::wstring_view KPI_NO_COST_TEXT{ L"비용 입력 전" };                                 // 골드 분포 없음
        constexpr std::wstring_view KPI_NO_COST_SUB{ L"1회 비용이 필요해요" };   // 골드 분포를 낼 수 없는 이유

        constexpr std::wstring_view NO_PRICE_TEXT{ L"[시세 갱신]을 누르면 재료 5종 시세를 받아 골드로 환산해요. (확률 · 시도 수는 지금도 계산돼요)" };   // 시세 없음
        constexpr std::wstring_view REFRESHING_TEXT{ L"재료 시세 조회 중..." };   // 시세 조회 중
        constexpr std::wstring_view CALCULATING_TEXT{ L"계산 중..." };            // 계산 중
        constexpr std::wstring_view STATUS_FORMAT{ L"마지막 시세 갱신 {} · 기대값 + 시뮬레이션 (확률 · 선택 재료 2배는 제보 기준)" };   // 마지막 갱신
        constexpr std::wstring_view STATUS_NO_UPDATE_TEXT{ L"직접 입력한 가격으로 계산했어요." };   // 갱신 기록 없음
        constexpr std::wstring_view LOOKING_UP_FORMAT{ L"'{}' 조회 중..." };   // 조회 중 상태 줄

        // 가격 글자 (작은 값은 소수 자리 더)
        [[nodiscard]] std::wstring FormatPrice(double price)
        {
            if (price <= 0.0) return std::wstring{ EMPTY_TEXT };   // 시세 없음
            if (price < SMALL_PRICE_LIMIT) return Core::NumberFormat::FormatNumber(price, SMALL_PRICE_DECIMALS);
            if (price < MIDDLE_PRICE_LIMIT) return Core::NumberFormat::FormatNumber(price, MIDDLE_PRICE_DECIMALS);
            return Core::NumberFormat::FormatNumber(price, GOLD_DECIMALS);
        }

        // 기대 소모 글자
        [[nodiscard]] std::wstring FormatAmount(double amount)
        {
            if (amount < MIN_SHOWN_AMOUNT) return std::wstring{ EMPTY_TEXT };   // 거의 0
            return Core::NumberFormat::FormatNumber(amount, amount < SMALL_AMOUNT_LIMIT ? SMALL_AMOUNT_DECIMALS : GOLD_DECIMALS);
        }

        // 시도 수 글자 ("12.4회")
        [[nodiscard]] std::wstring FormatTries(double tries)
        {
            return std::format(TRIES_FORMAT, Core::NumberFormat::FormatNumber(tries, TRIES_DECIMALS));
        }

        // 만분율 → 퍼센트 숫자 글자 ("30" · "1.5")
        [[nodiscard]] std::wstring FormatRateNumber(int rate)
        {
            if (rate % RATE_PERCENT_DIVISOR == 0) return std::to_wstring(rate / RATE_PERCENT_DIVISOR);   // 정수 퍼센트
            return Core::NumberFormat::FormatNumber(static_cast<double>(rate) / RATE_PERCENT_DIVISOR, RATE_DECIMALS);   // 소수 퍼센트
        }

        // 1회 비용 입력 칸 글자 (0 = 빈 칸)
        [[nodiscard]] std::wstring FormatCostInput(double amount)
        {
            if (amount <= 0.0) return std::wstring{};   // 미입력
            const bool isInteger{ amount == std::floor(amount) };   // 정수인지
            return Core::NumberFormat::FormatNumber(amount, isInteger ? GOLD_DECIMALS : COST_INPUT_DECIMALS);
        }

        // 구간 글자 ("0→1 ~ 4→5")
        [[nodiscard]] std::wstring FormatBand(const RefineData::ProbabilityBand& band)
        {
            if (band.m_firstFrom == band.m_lastFrom) return std::format(BAND_SINGLE_FORMAT, band.m_firstFrom, band.m_firstFrom + 1);
            return std::format(BAND_RANGE_FORMAT, band.m_firstFrom, band.m_firstFrom + 1, band.m_lastFrom, band.m_lastFrom + 1);
        }

        // 포함한 슬롯 중 이 종류 · 구간을 지나가는 슬롯이 있는지 (현재 ≤ 시작 단계 < 목표)
        [[nodiscard]] bool IsBandUsed(const Models::RefineRequest& request, EquipmentKind kind, const RefineData::ProbabilityBand& band)
        {
            for (std::size_t slot{}; slot < Models::REFINE_SLOT_COUNT; ++slot)   // 슬롯마다
            {
                const Models::RefineSlotSetting& setting{ request.m_slots[slot] };   // 입력
                if (!setting.m_isSelected || Models::GetSlotKind(static_cast<Models::RefineSlot>(slot)) != kind) continue;   // 제외 · 다른 종류
                if (setting.m_start <= band.m_lastFrom && setting.m_target > band.m_firstFrom) return true;   // 구간과 겹침
            }
            return false;
        }

        // 금액이 아닌 히어로 (안내 · 오류, 골드색을 쓰지 않음)
        [[nodiscard]] PageLayout::HeroCard MakeGuideHero(std::wstring_view value, std::wstring_view sub)
        {
            return PageLayout::HeroCard{ std::wstring{ HERO_LABEL }, std::wstring{ value }, std::wstring{ sub }, Theme::HEADER_TEXT_COLOR };   // 이름 · 상태 · 할 일
        }

        // 결과가 없을 때 보조 숫자 (칸 이름은 그대로 → 결과가 나와도 자리가 바뀌지 않음)
        [[nodiscard]] std::vector<PageLayout::KpiItem> MakeEmptyKpiItems()
        {
            std::vector<PageLayout::KpiItem> items;   // 결과
            for (const std::wstring_view label : { KPI_EXPECTED_LABEL, KPI_MAX_LABEL, KPI_UNLUCKY_LABEL, KPI_MEDIAN_COST_LABEL })   // 칸마다
            {
                items.push_back(PageLayout::KpiItem{ std::wstring{ label }, std::wstring{ KPI_EMPTY_TEXT } });   // "계산 전"
            }
            return items;
        }

        // 계산 결과 → 기대 골드 합 (비용 미입력이면 무엇을 넣어야 하는지)
        [[nodiscard]] PageLayout::HeroCard MakeResultHero(const Models::RefineResult& result)
        {
            if (!result.m_totalCost.has_value()) return MakeGuideHero(HERO_MISSING_TEXT, std::format(HERO_MISSING_SUB_FORMAT, result.m_missingCostStages));   // 1회 비용이 비어 있음
            PageLayout::HeroCard hero{ std::wstring{ HERO_LABEL }, FormatShortGold(*result.m_totalCost), std::wstring{ HERO_TOTAL_SUB } };   // "59.0만 G" (골드색)
            if (result.m_isPriceMissing) hero.m_sub = std::wstring{ HERO_PRICE_MISSING_SUB };   // 실제보다 적게 나온 것을 먼저 알림
            else if (result.m_holdingSavings >= MIN_SHOWN_AMOUNT) hero.m_sub = std::format(HERO_HOLDING_SUB_FORMAT, FormatShortGold(result.m_holdingSavings));   // 보유분
            return hero;   // 히어로 띠에 그릴 내용
        }

        // 계산 결과 → 기대 시도 · 장기백 · 불운 10% · 골드 중앙값
        [[nodiscard]] std::vector<PageLayout::KpiItem> MakeResultKpiItems(const Models::RefineResult& result)
        {
            const Models::RefineDistribution& distribution{ result.m_distribution };   // 전체 분포
            const bool hasCost{ distribution.m_medianCost.has_value() && distribution.m_unluckyCost.has_value() };   // 골드 분포가 있는지
            return std::vector<PageLayout::KpiItem>{   // 왼쪽부터 보일 순서
                // 평균 시도 수 + 중앙값
                PageLayout::KpiItem{ std::wstring{ KPI_EXPECTED_LABEL }, FormatTries(result.m_expectedTries), std::format(KPI_EXPECTED_SUB_FORMAT, distribution.m_medianTries) },
                PageLayout::KpiItem{ std::wstring{ KPI_MAX_LABEL }, std::format(TRIES_FORMAT, result.m_maxTries), std::wstring{ KPI_MAX_SUB } },   // 최대 시도 수
                PageLayout::KpiItem{ std::wstring{ KPI_UNLUCKY_LABEL }, std::format(TRIES_FORMAT, distribution.m_unluckyTries),   // 운이 나쁜 10%의 시도 수
                    std::format(KPI_UNLUCKY_SUB_FORMAT, Core::NumberFormat::FormatNumber(static_cast<double>(result.m_trialCount), GOLD_DECIMALS)) },   // 몇 번 돌린 결과인지
                PageLayout::KpiItem{ std::wstring{ KPI_MEDIAN_COST_LABEL }, hasCost ? FormatShortGold(*distribution.m_medianCost) : std::wstring{ KPI_NO_COST_TEXT },   // 골드 중앙값 (비용이 있을 때만)
                    hasCost ? std::format(KPI_MEDIAN_COST_SUB_FORMAT, FormatShortGold(*distribution.m_unluckyCost)) : std::wstring{ KPI_NO_COST_SUB } } };   // 불운 10% 골드 또는 필요한 입력
        }
    }

    // ===================== 화면 갱신 =====================

    void RefineSimulatorManager::RefreshAll()
    {
        if (!m_view) return;   // 초기화 전
        RefreshSetup();
        RefreshSlots();
        RefreshMaterials();
        RefreshCosts();
        RefreshStages();
        RefreshStatus();
    }

    // 히어로 띠 (기대 골드 · 시도 · 분포) + 슬롯 카드 제목 오른쪽 안내 (오류 · 계산할 수 없는 이유, 결과가 있으면 비움)
    void RefineSimulatorManager::RefreshSetup()
    {
        if (m_calculationError.has_value())   // 계산 예외
        {
            m_view->SetSummaryText(*m_calculationError, true);
            m_view->SetHero(MakeGuideHero(HERO_ERROR_TEXT, HERO_ERROR_SUB), MakeEmptyKpiItems());   // 계산 실패 안내
            return;
        }
        if (!m_result.has_value())   // 아직 결과 없음
        {
            m_view->SetSummaryText(std::wstring{}, false);
            m_view->SetHero(MakeGuideHero(HERO_WAITING_TEXT, HERO_WAITING_SUB), MakeEmptyKpiItems());   // 계산 중 안내
            return;
        }

        switch (m_result->m_failure)
        {
        case Models::RefineFailure::FAILURE_NO_SLOT:   // 안내
            m_view->SetSummaryText(std::wstring{ SUMMARY_NO_SLOT_TEXT }, false);   // 할 일
            m_view->SetHero(MakeGuideHero(HERO_NO_SLOT_TEXT, HERO_NO_SLOT_SUB), MakeEmptyKpiItems());   // 목표를 넣으라는 안내
            return;
        case Models::RefineFailure::FAILURE_REGRESSION:   // 오류
            m_view->SetSummaryText(std::wstring{ SUMMARY_REGRESSION_TEXT }, true);   // 오류 색으로
            m_view->SetHero(MakeGuideHero(HERO_REGRESSION_TEXT, HERO_REGRESSION_SUB), MakeEmptyKpiItems());   // 목표를 확인하라는 안내
            return;
        case Models::RefineFailure::FAILURE_NONE: break;
        }

        m_view->SetSummaryText(std::wstring{}, false);   // 요약 숫자는 히어로 띠에
        m_view->SetHero(MakeResultHero(*m_result), MakeResultKpiItems(*m_result));   // 기대 골드 + 보조 숫자
    }

    // 슬롯 표: 입력 칸 = 지금 입력, 결과 칸 = 지금 입력과 같은 계산 결과가 있을 때만
    void RefineSimulatorManager::RefreshSlots()
    {
        const Models::RefineRequest& request{ m_service->GetRequest() };   // 지금 입력
        const bool hasResult{ m_result.has_value() && m_result->m_failure == Models::RefineFailure::FAILURE_NONE && m_resultRequest == request };   // 결과가 입력과 맞는지

        std::vector<RefineSlotRow> rows;
        rows.reserve(Models::REFINE_SLOT_COUNT);
        for (std::size_t slot{}; slot < Models::REFINE_SLOT_COUNT; ++slot)   // 슬롯마다
        {
            const Models::RefineSlotSetting& setting{ request.m_slots[slot] };   // 입력
            const EquipmentKind kind{ Models::GetSlotKind(static_cast<Models::RefineSlot>(slot)) };   // 무기 · 방어구

            RefineSlotRow row;
            row.m_slotName = std::wstring{ SLOT_NAMES[slot] };
            row.m_isFocused = slot == m_focusSlot;
            row.m_isSelected = setting.m_isSelected;
            row.m_selected = std::wstring{ setting.m_isSelected ? SELECTED_TEXT : UNSELECTED_TEXT };
            row.m_start = std::to_wstring(setting.m_start);
            row.m_target = std::to_wstring(setting.m_target);
            row.m_useSupport = setting.m_useSupport;
            if (!setting.m_useSupport) row.m_support = std::wstring{ SUPPORT_OFF_TEXT };   // "안 씀"
            else if (kind == EquipmentKind::KIND_WEAPON) row.m_support = std::format(SUPPORT_EMBER_FORMAT, RefineData::GetSupportCount(kind));   // "불씨 25"
            else row.m_support = std::format(SUPPORT_NEEDLE_FORMAT, RefineData::GetSupportCount(kind));   // "바늘 20"

            const Models::RefineSlotResult* slotResult{ hasResult ? &m_result->m_slots[slot] : nullptr };   // 이 슬롯 결과
            if (slotResult != nullptr && slotResult->m_isActive)   // 계산한 슬롯
            {
                row.m_hasResult = true;
                row.m_expectedTries = FormatTries(slotResult->m_expectedTries);
                row.m_maxTries = std::format(TRIES_FORMAT, slotResult->m_maxTries);
                row.m_distribution = std::format(DISTRIBUTION_FORMAT, slotResult->m_distribution.m_medianTries, slotResult->m_distribution.m_unluckyTries);
                row.m_isCostMissing = !slotResult->m_expectedCost.has_value();
                row.m_cost = slotResult->m_expectedCost.has_value() ? FormatShortGold(*slotResult->m_expectedCost) : std::wstring{ COST_MISSING_TEXT };
            }
            else   // 결과 없음 · 계산 대상 아님
            {
                row.m_expectedTries = std::wstring{ EMPTY_TEXT };
                row.m_maxTries = std::wstring{ EMPTY_TEXT };
                row.m_distribution = std::wstring{ EMPTY_TEXT };
                row.m_cost = std::wstring{ EMPTY_TEXT };
            }
            rows.push_back(std::move(row));
        }
        m_view->ShowSlots(rows);
    }

    // 재료 표: 가격 · 거래 여부 · 보유 · 기대 소모 · 기대 골드 (보유분 제외)
    void RefineSimulatorManager::RefreshMaterials()
    {
        const Models::RefinePrices& prices{ m_service->GetPrices() };   // 가격 · 귀속
        const bool hasResult{ m_result.has_value() && m_result->m_failure == Models::RefineFailure::FAILURE_NONE };   // 결과 있음

        std::vector<RefineMaterialRow> rows;
        rows.reserve(RefineData::MATERIAL_COUNT);
        for (std::size_t index{}; index < RefineData::MATERIAL_COUNT; ++index)   // 재료마다
        {
            const RefineMaterial material{ static_cast<RefineMaterial>(index) };   // 재료
            const bool isGold{ material == RefineMaterial::MATERIAL_GOLD };   // 골드 여부
            const bool isBound{ prices.m_isBound[index] };                   // 귀속 여부
            const double amount{ hasResult ? m_result->m_materials[index] : 0.0 };   // 기대 소모

            RefineMaterialRow row;
            row.m_name = Core::TextEncoding::UTF8ToWide(RefineData::GetMaterialInfo(material).m_name);
            row.m_price = FormatPrice(prices.m_prices[index]);
            row.m_isPriceEditable = !isGold;
            row.m_isBound = isBound;
            row.m_trade = std::wstring{ isGold ? (isBound ? GOLD_BOUND_TEXT : GOLD_TRADE_TEXT) : (isBound ? BOUND_TEXT : TRADE_TEXT) };
            const double owned{ m_service->GetHoldings()[index] };   // 보유 수량
            row.m_owned = Core::NumberFormat::FormatNumber(owned, GOLD_DECIMALS);   // 보유 칸 (0도 그대로 표시)
            row.m_amount = FormatAmount(amount);
            row.m_isShort = !isGold && amount >= MIN_SHOWN_AMOUNT && owned < amount;   // 기대 소모보다 적게 가지고 있으면 강조
            const double used{ (hasResult && !isGold) ? m_result->m_usedHoldings[index] : 0.0 };   // 보유분에서 쓴 수량
            const double purchase{ std::max(0.0, amount - used) };                                // 새로 사야 하는 수량
            row.m_cost = (isBound || purchase < MIN_SHOWN_AMOUNT) ? std::wstring{ EMPTY_TEXT } : FormatGold(purchase * prices.m_prices[index]);   // 부족분만 골드로
            rows.push_back(std::move(row));
        }
        m_view->ShowMaterials(rows);
    }

    // 1회 시도 비용 표: 무기 7구간 → 방어구 7구간 (지금 계산에 쓰는 구간 강조, 쓰는데 비면 주의)
    void RefineSimulatorManager::RefreshCosts()
    {
        const Models::RefineRequest& request{ m_service->GetRequest() };   // 슬롯 입력
        const Models::RefineCostTable& table{ m_service->GetCostTable() };  // 1회 비용

        std::vector<RefineCostRow> rows;
        rows.reserve(COST_KIND_ORDER.size() * RefineData::BAND_COUNT);
        for (const EquipmentKind kind : COST_KIND_ORDER)   // 종류 순서 (입력 처리와 같은 순서)
        {
            for (std::size_t bandIndex{}; bandIndex < RefineData::BAND_COUNT; ++bandIndex)   // 구간마다
            {
                const RefineData::ProbabilityBand& band{ RefineData::GetBand(bandIndex) };   // 구간
                const Models::RefineAttemptCost& cost{ table[RefineData::ToKindIndex(kind)][bandIndex] };   // 입력값

                RefineCostRow row;
                row.m_kind = std::wstring{ kind == EquipmentKind::KIND_WEAPON ? KIND_WEAPON_TEXT : KIND_ARMOR_TEXT };
                row.m_band = FormatBand(band);
                row.m_rate = std::format(RATE_FORMAT, FormatRateNumber(band.m_baseRate));
                row.m_stone = FormatCostInput(cost.m_amounts[static_cast<std::size_t>(Models::RefineCostField::FIELD_STONE)]);
                row.m_fusion = FormatCostInput(cost.m_amounts[static_cast<std::size_t>(Models::RefineCostField::FIELD_FUSION)]);
                row.m_gold = FormatCostInput(cost.m_amounts[static_cast<std::size_t>(Models::RefineCostField::FIELD_GOLD)]);
                row.m_isUsed = IsBandUsed(request, kind, band);
                row.m_isMissing = row.m_isUsed && !Models::HasAttemptCost(cost);
                rows.push_back(std::move(row));
            }
        }
        m_view->ShowCosts(rows);
    }

    // 단계별 상세: 상세 대상 슬롯의 단계마다 확률 · 기대 시도 · 장기백 · 골드 · 누적
    void RefineSimulatorManager::RefreshStages()
    {
        const std::size_t focus{ std::min(m_focusSlot, Models::REFINE_SLOT_COUNT - 1) };   // 경계 검사
        std::wstring title{ std::format(STAGE_TITLE_FORMAT, SLOT_NAMES[focus]) };   // 카드 제목

        if (!m_result.has_value() || m_result->m_failure != Models::RefineFailure::FAILURE_NONE)   // 결과 없음
        {
            m_view->ShowStages(std::move(title), std::wstring{ TOTAL_EMPTY_TEXT }, {});
            return;
        }

        // 총 골드 (보유 반영 · 미입력 · 시세 없음 안내)
        std::wstring totalText;
        if (m_result->m_totalCost.has_value())   // 모든 단계에 비용이 있음
        {
            totalText = m_result->m_holdingSavings >= MIN_SHOWN_AMOUNT
                ? std::format(TOTAL_HOLDING_FORMAT, FormatShortGold(*m_result->m_totalCost), FormatShortGold(m_result->m_holdingSavings))
                : std::format(TOTAL_FORMAT, FormatShortGold(*m_result->m_totalCost));
        }
        else
        {
            totalText = std::format(TOTAL_MISSING_FORMAT, m_result->m_missingCostStages);   // 미입력 단계 수
        }
        if (m_result->m_isPriceMissing) totalText += TOTAL_PRICE_MISSING_SUFFIX;   // 시세 없는 재료 안내

        const Models::RefineSlotResult& slotResult{ m_result->m_slots[focus] };   // 대상 슬롯 결과
        const bool useSupport{ m_resultRequest.m_slots[focus].m_useSupport };      // 그 결과의 선택 재료 사용
        std::vector<RefineStageRow> rows;
        rows.reserve(slotResult.m_stages.size());
        std::optional<double> cumulative{ 0.0 };   // 누적 골드 (앞 단계에 미입력이 있으면 nullopt)
        for (const Models::RefineStageResult& stage : slotResult.m_stages)   // 단계마다
        {
            RefineStageRow row;
            row.m_stage = std::format(STAGE_FORMAT, stage.m_fromStage, stage.m_fromStage + 1);
            const std::wstring rateNumber{ FormatRateNumber(stage.m_successRate) };   // 확률 숫자
            row.m_rate = useSupport ? std::format(RATE_SUPPORT_FORMAT, rateNumber) : std::format(RATE_FORMAT, rateNumber);   // 선택 재료면 (2배) 표시
            row.m_expectedTries = FormatTries(stage.m_expectedTries);
            row.m_maxTries = std::format(TRIES_FORMAT, stage.m_maxTries);
            row.m_isCostMissing = !stage.m_expectedCost.has_value();
            if (stage.m_expectedCost.has_value() && stage.m_attemptCost.has_value())   // 비용 있음
            {
                row.m_attemptCost = FormatShortGold(*stage.m_attemptCost);
                row.m_expectedCost = FormatShortGold(*stage.m_expectedCost);
                if (cumulative.has_value()) cumulative = *cumulative + *stage.m_expectedCost;   // 누적
            }
            else   // 미입력
            {
                row.m_attemptCost = std::wstring{ ATTEMPT_MISSING_TEXT };
                row.m_expectedCost = std::wstring{ EMPTY_TEXT };
                cumulative.reset();   // 이후 누적은 알 수 없음
            }
            row.m_cumulative = cumulative.has_value() ? FormatShortGold(*cumulative) : std::wstring{ EMPTY_TEXT };
            rows.push_back(std::move(row));
        }
        m_view->ShowStages(std::move(title), std::move(totalText), rows);
    }

    // 상단 상태: 조회 중 · 계산 중 · 가격 없음 · 마지막 갱신 시각
    void RefineSimulatorManager::RefreshStatus()
    {
        if (!m_view) return;   // 초기화 전
        m_view->SetCalculateBusy(m_isManualCalculation && (m_calculationTask.IsRunning() || m_isCalculationDirty));   // 계산 버튼 진행 상태
        if (m_refreshTask.IsRunning())   // 시세 조회 중
        {
            m_view->SetStatusText(std::wstring{ REFRESHING_TEXT });
            return;
        }
        if (m_armoryTask.IsRunning())   // 캐릭터 조회 중
        {
            m_view->SetStatusText(std::format(LOOKING_UP_FORMAT, m_lookupName));
            return;
        }
        if (m_lookupMessage.has_value())   // 조회 결과 · 오류 안내가 있으면 먼저
        {
            m_view->SetStatusText(*m_lookupMessage);
            return;
        }
        if (m_calculationTask.IsRunning() || m_isCalculationDirty)   // 계산 중
        {
            m_view->SetStatusText(std::wstring{ CALCULATING_TEXT });
            return;
        }
        if (!m_service->HasPrices())   // 시세 없음
        {
            m_view->SetStatusText(std::wstring{ NO_PRICE_TEXT });
            return;
        }

        const std::optional<std::int64_t>& lastUpdated{ m_service->GetLastUpdated() };   // 마지막 갱신
        m_view->SetStatusText(lastUpdated.has_value() ? std::format(STATUS_FORMAT, Core::LocalTime::FormatClock(*lastUpdated)) : std::wstring{ STATUS_NO_UPDATE_TEXT });
    }
}
