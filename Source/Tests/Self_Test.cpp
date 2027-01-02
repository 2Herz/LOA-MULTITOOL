module LostArkMultiTool.Core.SelfTest;

import std;
import LostArkMultiTool.Core.APPConstants;  // 앱 버전
import LostArkMultiTool.Core.SelfTest.Checks;  // 검사 묶음
import LostArkMultiTool.Core.SelfTest.Support;  // Reporter

namespace LostArkMultiTool::Core::SelfTest
{
    namespace  // 이 파일에서만 쓰는 상수
    {
        constexpr std::wstring_view SELF_TEST_ARGUMENT{ L"--self-test" };   // 명령줄 인자
    }

    bool IsRequested(std::wstring_view commandLine) noexcept
    {
        return commandLine.find(SELF_TEST_ARGUMENT) != std::wstring_view::npos;   // 인자 포함 여부
    }

    int Run(const std::filesystem::path& reportPath)
    {
        Reporter reporter;                                       // 결과 모음
        try
        {
            CheckCombatCoefficients(reporter);                   // 전투력 계수
            CheckRefineTables(reporter);                         // 재련 표
            CheckRefineHoldings(reporter);                       // 재련 귀속 재료 · 보유
            CheckRefineStageStore(reporter);                     // 재련 단계 계산 · 저장
            CheckVersionResource(reporter);                      // 실행 파일 버전 정보
            CheckArmoryParsePaths(reporter, reportPath);         // 무기고 해석 두 경로 · 오류 경로
            CheckVision(reporter);                               // 화면 인식 기반
            CheckCharacterMatching(reporter);                    // 현재 캐릭터 이름 맞추기
            CheckCharacterSamples(reporter, reportPath);         // 현재 캐릭터 실제 화면 샘플
            CheckCharacterPart2Samples(reporter, reportPath);    // 2부 캐릭터 정보 창 샘플
            CheckCharacterPriority(reporter, reportPath);        // 정보 창 · 이름표 우선순위
            CheckOverlay(reporter);                              // 인게임 오버레이 투명 창
            CheckTextLayoutCache(reporter);                      // 글자 배치 LRU 캐시
            CheckMiniToolPanel(reporter);                        // 인게임 오버레이 미니 모드
            CheckOverlaySetup(reporter);                         // 설정 탭 부품 · 요소 투명도 · 아이콘
            CheckBossHealth(reporter, reportPath);               // 보스 체력바
            CheckSaveFilePreservation(reporter);                 // 저장 파일 보존 (귀속재료 · 전투력 · 보석)
            CheckInfusionCalculator(reporter);                   // 마력 주입 계산기
            CheckInfusionCombination(reporter);                  // 마력 주입 조합별 기댓값
            CheckInfusionTransmutePhase(reporter);               // 위상 계산의 변성
            CheckFrameSignature(reporter);                       // 화면 요약
            CheckWatcherRestart(reporter);                       // 화면 인식 다시 시작
            CheckGameWindowRefresh(reporter);                    // 게임 창 다시 확인
            CheckInfusionParts(reporter);                        // 마력 주입 여러 부위 계산
            CheckInfusionLayout(reporter);                       // 마력 주입 계산기 배치 · 휠 스크롤
            CheckInfusionCostHeader(reporter);                   // 마력 주입 비용 표 첫 행
            CheckGridWheel(reporter);                            // 표 휠
            CheckCombatAnalyzer(reporter, reportPath);           // 전투 분석기 · 딜 지분
            CheckBuffTimer(reporter, reportPath);                // 버프 타이머
            CheckBossTimer(reporter, reportPath);                // 광폭화 · 토벌 남은 시간
            CheckParadiseWeek(reporter);                         // 낙원력 이번 주차
            CheckParadiseSeasonFive(reporter);                   // 낙원 시즌 5 경계
            CheckMaterialsSecondUpdate(reporter);                // 2부 귀속재료 키 · 옛 키 보존 · 요청 수
            CheckArmoryV11(reporter, reportPath);                // 2부 무기고 V11 통합 응답 (축소본)
            CheckAssetFetch(reporter);                           // 2부 자산 계산 (가짜 API)
            CheckGemCatalog(reporter);                           // 2부 보석 목록 · 이름 · 조회 키
            CheckGemLegacyKeep(reporter);                        // 2부 겁화 · 작열 기록 보존
            CheckScrollNames(reporter, reportPath);              // 2부 주문서 이름 해석 · 카테고리
            CheckScrollQuotes(reporter);                         // 2부 주문서 거래 횟수 구분 · 페이지
            CheckMaterialValue(reporter);                        // 귀속재료 재료 가치 = (상위 + 하위) × 단가
            CheckArmoryPhaseTwo(reporter, reportPath);           // 2부 무기고 신규 부위 · 마력 주입 줄 · 능력치
            CheckPhaseTables(reporter);                          // 2부 수치표
            CheckPhaseModel(reporter, reportPath);               // 2부 상대 모델
            CheckPhaseRefine(reporter, reportPath);              // 2부 추정 계수 · 슬롯 재련 · 역할별 식
            CheckPolishStage(reporter);                          // 2부 목표 연마 단계 · 저장
            CheckPolishArmory(reporter, reportPath);             // 2부 연마 부위 찾기 · 장비 표 강조
            CheckPhaseSetup(reporter);                           // 2부 각인 · 아크 그리드 배율 · 잠금
            CheckPhaseSetupStore(reporter);                      // 2부 각인 · 아크 그리드 목표 저장
            CheckTargetExpiry(reporter);                         // 2부 이미 지나간 목표 버리기
            CheckPolishSpecial(reporter);                        // 2부 연마 특수
            CheckGemLevels(reporter);                            // 2부 보석 레벨 경계
            CheckExcludedText(reporter);                         // 계산 제외 표시 · 배율 이름
            CheckExcludedLayout(reporter);                       // 폭 1140 계산 제외 카드
            CheckGearGradeParse(reporter, reportPath);           // 장비 기본 효과 % · 등급 칸
            CheckOrb(reporter);                                  // 보주 점수 · 시즌 5 기본 공격력
            CheckGearGrade(reporter);                            // 목표 등급 계산 · 잠금 · 저장
            CheckGearGradeTable(reporter, reportPath);           // 장비 표 등급 선택
            CheckArmorySetup(reporter, reportPath);              // 2부 각인 · 아크 그리드 해석
            CheckCombatEfficiency(reporter, reportPath);         // 골드당 전투력 순위 (보석 · 위상 · 다시 뽑기)
            CheckRefineEfficiency(reporter, reportPath);         // 골드당 순위의 재련 항목
            CheckInfusionCharacter(reporter, reportPath);        // 마력 주입 계산기 캐릭터 조회 기반 (축소본)
            CheckBuffRows(reporter, reportPath);                 // 버프 2줄 배치
            CheckBuffRawSamples(reporter, reportPath);           // 버프 박스 없는 원본 (붙은 숫자 자르기)
            CheckBuffRawDebuffs(reporter, reportPath);           // 보스 디버프 원본 (위치 · 글자)
            CheckSerkaRaidSamples(reporter, reportPath);         // 세르카 원본 OCR (시계 · 인원 · 전투 분석기)
            CheckCubeBossSamples(reporter, reportPath);          // 큐브 보스 체력 · 서포터 화면
            CheckRefineBookSecondUpdate(reporter);               // 2부 강화책 정렬
            CheckParadiseManualInput(reporter);                  // 낙원력 손 입력
            CheckPanelUserBounds(reporter);                      // 오버레이 패널 사용자 위치
            CheckBuffPanelKeep(reporter);                        // 버프 읽기가 늦어도 패널 유지
            CheckCalculatorSelection(reporter);                  // 귀속재료 계산기 원정대 총합 선택
            CheckOverlaySizes(reporter);                         // 오버레이 기본 · 저장 크기
            CheckAPIKeyNormalize(reporter);                      // API 키 정리 · 형식
            CheckAPIKeyErrorMessage(reporter);                   // API 키 오류 문구
            CheckTextBoxPaste(reporter);                         // 입력칸 붙여넣기
            CheckJSON(reporter);                                 // JSON 해석 · 출력
            CheckFinderFormat(reporter);                         // 검색기 5종 공통 글자 형식
            CheckManagerInjection(reporter);                     // 매니저 헤드리스 생성 · 주입
            CheckArmoryStore(reporter);                          // 무기고 공용 저장소
            CheckGemPriceCache(reporter);                        // 보석 최저가 보관함
            CheckFormatVersion(reporter);                        // 저장 파일 형식 번호 (임시 폴더)
            CheckGoldText(reporter);                             // 골드 글자
            CheckAPIErrorNotice(reporter);                       // 조회 오류 알림
            CheckTextTools(reporter);                            // 공용 글자 도우미
            CheckCommonHelpers(reporter);                        // JSON · 정렬 · 입력 글자
            CheckSingleInstance(reporter);                       // 중복 실행 막기
            CheckPaintNeeded(reporter);                          // 오버레이 바뀔 때만 그리기
            CheckHTTPClient(reporter);                           // 통신 취소 · 압축 · 시간 초과
            CheckMarketAlarmRules(reporter);                     // 거래소 목표가 알림 규칙
            CheckMarketAlarmBook(reporter);                      // 알림장 · 저장 실패
            CheckMarketAlarmStore(reporter);                     // 알림 저장 파일 (임시 폴더)
            CheckAlarmCardLayout(reporter);                      // 알림 카드 배치
            CheckCappedDigits(reporter);                         // 숫자 글자 읽기
            CheckMovedTabLayouts(reporter);                      // 옮긴 탭 배치
            CheckSetupCardText(reporter);                        // 각인 · 아크 그리드 카드 글자 잘림
            CheckPolishCellText(reporter);                       // 장비 표 연마 칸 글자 잘림
            CheckRefineText(reporter);                           // 재련 순위 이름 · 재료 표 글자
            CheckFrontierTables(reporter);                       // 가디언 프론티어 보상표
            CheckFrontierCalculator(reporter);                   // 가디언 프론티어 합계 계산
            CheckFrontierStore(reporter);                        // 가디언 프론티어 저장 파일 (임시 폴더)
            CheckFrontierLayout(reporter);                       // 가디언 프론티어 탭 배치 · 글자
            CheckGemNextLevelText(reporter);                     // 보석 다음 레벨까지 차액
            CheckFullScanSaving(reporter, reportPath);           // 화면 전체 OCR 줄이기 (사전 확인 · 상태 전환)
            CheckVisionBenchmark(reporter, reportPath);          // 화면 인식 정답률 · 속도 측정
        }
        catch (const std::exception& exception)
        {
            reporter.Check(false, "검사 중 예외", exception.what());   // 예외도 실패로
        }

        std::ofstream file{ reportPath, std::ios::binary | std::ios::trunc };   // 보고서 (UTF-8)
        file << std::format("LostArkMultiTool {} self-test\n", APPConstants::APP_VERSION) << reporter.GetText()
             << std::format("FAILED {}\n", reporter.GetFailCount());           // 마지막 줄 = 실패 수
        return reporter.GetFailCount();                                       // 0이면 통과
    }
}
