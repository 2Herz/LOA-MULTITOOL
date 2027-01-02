export module LostArkMultiTool.Core.SelfTest.Checks;  // 자체 검사 묶음 선언 (SelfTest 안에서만 사용)

import std;  // 표준 라이브러리
import LostArkMultiTool.Core.SelfTest.Support;  // Reporter

export namespace LostArkMultiTool::Core::SelfTest  // 자체 검사 네임스페이스
{
    // ===== 전투력 (계수 표 · 2부 상대 모델 · 골드당 순위) (Self_Test_Combat.cpp) =====
    void CheckCombatCoefficients(Reporter& reporter);   // 전투력 계수
    void CheckPhaseTables(Reporter& reporter);   // 2부 수치표
    void CheckPhaseModel(Reporter& reporter, const std::filesystem::path& reportPath);   // 2부 상대 모델
    void CheckPhaseRefine(Reporter& reporter, const std::filesystem::path& reportPath);   // 2부 추정 계수 · 슬롯 재련 · 역할별 식
    void CheckPhaseSetup(Reporter& reporter);   // 2부 각인 · 아크 그리드 배율 · 잠금
    void CheckPhaseSetupStore(Reporter& reporter);   // 2부 각인 · 아크 그리드 목표 저장 · 복원
    void CheckTargetExpiry(Reporter& reporter);   // 2부 이미 지나간 목표 버리기 (저장 → 복원)
    void CheckPolishSpecial(Reporter& reporter);   // 2부 연마 특수 (역할 · 목표 줄 · 저장 복원)
    void CheckGemLevels(Reporter& reporter);   // 2부 보석 레벨 0 ~ 13
    void CheckExcludedText(Reporter& reporter);   // "(계산 제외)" 표시 · 배율 이름
    void CheckExcludedLayout(Reporter& reporter);   // 폭 1140 계산 제외 카드 · 아래 안내
    void CheckGearGradeParse(Reporter& reporter, const std::filesystem::path& reportPath);   // 장비 기본 효과 % · 등급 칸 해석
    void CheckOrb(Reporter& reporter);         // 보주 점수 · 시즌 5 기본 공격력
    void CheckGearGrade(Reporter& reporter);   // 목표 등급 계산 · 잠금 · 저장
    void CheckGearGradeTable(Reporter& reporter, const std::filesystem::path& reportPath);   // 장비 표 등급 강조 · 선택지 · 안내 자리
    void CheckCombatEfficiency(Reporter& reporter, const std::filesystem::path& reportPath);   // 골드당 전투력 순위 (보석 · 위상 · 다시 뽑기)

    // ===== 2부 목표 연마 단계 (Self_Test_Polish.cpp) =====
    void CheckPolishStage(Reporter& reporter);   // 연마 단계 계산 · 잠금 · 저장 (직접 만든 상태)
    void CheckPolishArmory(Reporter& reporter, const std::filesystem::path& reportPath);   // 연마 부위 찾기 · 장비 표 강조 (축소본)

    // ===== 골드당 순위의 재련 (Self_Test_Refine_Efficiency.cpp) =====
    void CheckRefineEfficiency(Reporter& reporter, const std::filesystem::path& reportPath);   // 재련 항목 골드 · 묶음 · 순서

    // ===== 무기고 해석 (Self_Test_Armory.cpp) =====
    void CheckArmoryParsePaths(Reporter& reporter, const std::filesystem::path& reportPath);   // 무기고 해석 두 경로 · 오류 경로
    void CheckArmoryV11(Reporter& reporter, const std::filesystem::path& reportPath);   // 2부 무기고 V11 통합 응답 (축소본)
    void CheckArmoryPhaseTwo(Reporter& reporter, const std::filesystem::path& reportPath);   // 2부 무기고 신규 부위 · 마력 주입 줄 · 능력치
    void CheckArmorySetup(Reporter& reporter, const std::filesystem::path& reportPath);   // 2부 각인 슬롯 레벨 · 아크 그리드 젬 효과 해석

    // ===== 마력 주입 (Self_Test_Infusion.cpp) =====
    void CheckInfusionCalculator(Reporter& reporter);   // 마력 주입 계산기
    void CheckInfusionCombination(Reporter& reporter);   // 마력 주입 조합별 기댓값 (Self_Test_Infusion_Combination.cpp)
    void CheckInfusionTransmutePhase(Reporter& reporter);   // 위상 계산의 변성 경험치 · 즉시 상승 (Self_Test_Infusion_Combination.cpp)

    // ===== 실행 중 부담 · 안정성 (Self_Test_Runtime.cpp) =====
    void CheckFrameSignature(Reporter& reporter);      // 바뀔 때만 그리기용 화면 요약
    void CheckWatcherRestart(Reporter& reporter);      // 화면 인식 다시 시작
    void CheckGameWindowRefresh(Reporter& reporter);   // 게임 창 다시 확인
    void CheckInfusionParts(Reporter& reporter);       // 마력 주입 여러 부위 계산
    void CheckInfusionLayout(Reporter& reporter);   // 마력 주입 계산기 배치 · 휠 스크롤
    void CheckInfusionCharacter(Reporter& reporter, const std::filesystem::path& reportPath);   // 마력 주입 계산기 캐릭터 조회 기반 (축소본)
    void CheckGridWheel(Reporter& reporter);   // 표 휠 (3행씩 · 끝에서 화면에 넘김)
    void CheckInfusionCostHeader(Reporter& reporter);   // 마력 주입 비용 표 첫 행

    // ===== 재련 · 귀속재료 (Self_Test_Refine.cpp) =====
    void CheckRefineTables(Reporter& reporter);   // 재련 표
    void CheckMaterialValue(Reporter& reporter);   // 귀속재료 재료 가치 = (상위 + 하위) × 단가
    void CheckMaterialsSecondUpdate(Reporter& reporter);   // 2부 귀속재료 키 · 옛 키 보존 · 요청 수
    void CheckAssetFetch(Reporter& reporter);   // 2부 자산 계산 (가짜 API)
    void CheckRefineBookSecondUpdate(Reporter& reporter);   // 2부 강화책 정렬
    void CheckRefineHoldings(Reporter& reporter);   // 재련 귀속 재료 · 보유
    void CheckRefineStageStore(Reporter& reporter);   // 재련 단계 하나 계산 · 고친 비용 · 저장 파일

    // ===== 시세 · 검색기 (Self_Test_Market.cpp) =====
    void CheckGemCatalog(Reporter& reporter);   // 2부 보석 목록 · 이름 · 조회 키
    void CheckGemLegacyKeep(Reporter& reporter);   // 2부 겁화 · 작열 기록 보존
    void CheckScrollNames(Reporter& reporter, const std::filesystem::path& reportPath);   // 2부 주문서 이름 해석 · 카테고리
    void CheckScrollQuotes(Reporter& reporter);   // 2부 주문서 거래 횟수 구분 · 페이지
    void CheckFinderFormat(Reporter& reporter);   // 검색기 5종 공통 글자 형식

    // ===== 화면 인식 (공통 · 캐릭터 · 원본 화면) (Self_Test_Vision.cpp) =====
    void CheckVision(Reporter& reporter);   // 화면 인식 기반
    void CheckCharacterMatching(Reporter& reporter);   // 현재 캐릭터 이름 맞추기
    void CheckCharacterSamples(Reporter& reporter, const std::filesystem::path& reportPath);   // 현재 캐릭터 실제 화면 샘플
    void CheckCharacterPart2Samples(Reporter& reporter, const std::filesystem::path& reportPath);   // 2부 캐릭터 정보 창 실제 화면 샘플
    void CheckCharacterPriority(Reporter& reporter, const std::filesystem::path& reportPath);   // 정보 창 · 이름표 우선순위
    void CheckSerkaRaidSamples(Reporter& reporter, const std::filesystem::path& reportPath);   // 세르카 원본 OCR (시계 · 인원 · 전투 분석기)
    void CheckCubeBossSamples(Reporter& reporter, const std::filesystem::path& reportPath);   // 큐브 보스 체력 · 서포터 화면 (체력 · 시간 없음)
    void CheckFullScanSaving(Reporter& reporter, const std::filesystem::path& reportPath);    // 화면 전체 OCR 줄이기 (사전 확인 · 상태 전환)
    void CheckVisionBenchmark(Reporter& reporter, const std::filesystem::path& reportPath);   // 화면 인식 정답률 · 속도 측정

    // ===== 화면 인식 (보스 · 버프 · 전투 분석기) (Self_Test_Boss_Buff.cpp) =====
    void CheckBossHealth(Reporter& reporter, const std::filesystem::path& reportPath);   // 보스 체력바
    void CheckCombatAnalyzer(Reporter& reporter, const std::filesystem::path& reportPath);   // 전투 분석기 · 딜 지분
    void CheckBossTimer(Reporter& reporter, const std::filesystem::path& reportPath);   // 광폭화 · 토벌 남은 시간
    void CheckBuffTimer(Reporter& reporter, const std::filesystem::path& reportPath);   // 버프 타이머
    void CheckBuffRows(Reporter& reporter, const std::filesystem::path& reportPath);   // 버프 2줄 배치
    void CheckBuffRawSamples(Reporter& reporter, const std::filesystem::path& reportPath);   // 버프 박스 없는 원본 (붙은 숫자 자르기)
    void CheckBuffRawDebuffs(Reporter& reporter, const std::filesystem::path& reportPath);   // 보스 디버프 원본 (위치 · 글자)

    // ===== 오버레이 · 화면 배치 · 탭 매니저 (Self_Test_Overlay.cpp) =====
    void CheckOverlay(Reporter& reporter);   // 인게임 오버레이 투명 창
    void CheckTextLayoutCache(Reporter& reporter);   // 글자 배치 LRU 캐시
    void CheckOverlaySetup(Reporter& reporter);   // 설정 탭 부품 · 요소 투명도 · 아이콘
    void CheckMiniToolPanel(Reporter& reporter);   // 인게임 오버레이 미니 모드
    void CheckPanelUserBounds(Reporter& reporter);   // 오버레이 패널 사용자 위치
    void CheckBuffPanelKeep(Reporter& reporter);   // 버프 읽기가 늦어도 패널 유지, 새 화면에 없으면 끝
    void CheckCalculatorSelection(Reporter& reporter);   // 귀속재료 계산기 캐릭터 선택 뜻 · 원정대 총합 수량
    void CheckOverlaySizes(Reporter& reporter);   // 오버레이 기본 · 저장 크기, 다음 단계까지
    void CheckTextBoxPaste(Reporter& reporter);   // 입력칸 붙여넣기
    void CheckManagerInjection(Reporter& reporter);   // 매니저 헤드리스 생성 · 주입

    // ===== 저장 · JSON · API 키 · 실행 파일 정보 (Self_Test_Storage.cpp) =====
    void CheckVersionResource(Reporter& reporter);   // 실행 파일 버전 정보
    void CheckSaveFilePreservation(Reporter& reporter);   // 저장 파일 보존 (귀속재료 · 전투력 · 보석)
    void CheckAPIKeyNormalize(Reporter& reporter);   // API 키 정리 · 형식
    void CheckAPIKeyErrorMessage(Reporter& reporter);   // API 키 오류 문구
    void CheckJSON(Reporter& reporter);   // JSON 해석 · 출력

    // ===== 낙원력 (Self_Test_Paradise.cpp) =====
    void CheckParadiseWeek(Reporter& reporter);   // 낙원력 이번 주차
    void CheckParadiseSeasonFive(Reporter& reporter);   // 낙원 시즌 5 경계
    void CheckParadiseManualInput(Reporter& reporter);   // 낙원력 손 입력

    // ===== 공용 저장소 · 보석 보관함 · 저장 형식 번호 · 골드 글자 (Self_Test_Shared.cpp) =====
    void CheckArmoryStore(Reporter& reporter);   // 무기고 공용 저장소
    void CheckGemPriceCache(Reporter& reporter);   // 보석 최저가 보관함
    void CheckFormatVersion(Reporter& reporter);   // 저장 파일 형식 번호 (임시 폴더)
    void CheckGoldText(Reporter& reporter);   // 골드 글자
    void CheckAPIErrorNotice(Reporter& reporter);   // 조회 오류 알림 · API 키 다시 묻기
    void CheckTextTools(Reporter& reporter);   // 공용 글자 도우미
    void CheckCommonHelpers(Reporter& reporter);   // JSON 손상 예외 · 변동률 정렬 · 입력 글자

    // ===== 중복 실행 · 바뀔 때만 그리기 (Self_Test_Runtime.cpp) · 통신 (Self_Test_Network.cpp) =====
    void CheckSingleInstance(Reporter& reporter);   // 중복 실행 막기 (검사 전용 이름)
    void CheckPaintNeeded(Reporter& reporter);   // 오버레이를 그려야 하는지 · 낙원력 패널 요약 값
    void CheckHTTPClient(Reporter& reporter);   // 취소 · 압축 · 시간 초과 (127.0.0.1만)

    // ===== 거래소 목표가 알림 (Self_Test_Alarm.cpp) =====
    void CheckMarketAlarmRules(Reporter& reporter);   // 도달 · 다시 알림 · 정수 골드
    void CheckMarketAlarmBook(Reporter& reporter);   // 탭 · 등급 구분 · 저장 실패 되돌림
    void CheckMarketAlarmStore(Reporter& reporter);   // 저장 왕복 · 깨진 파일 (임시 폴더)
    void CheckAlarmCardLayout(Reporter& reporter);   // 알림 카드 배치 · 글자
    void CheckCappedDigits(Reporter& reporter);   // 숫자 글자 읽기

    // ===== 가디언 프론티어 보상 (Self_Test_Frontier.cpp) =====
    void CheckFrontierTables(Reporter& reporter);   // 보상표 = 가이드 문서
    void CheckFrontierCalculator(Reporter& reporter);   // 주간 · 최초 완료 합계
    void CheckFrontierStore(Reporter& reporter);   // 저장 · 읽기 · 백업 복구

    // ===== 옮긴 탭 배치 (Self_Test_Layout.cpp) =====
    void CheckMovedTabLayouts(Reporter& reporter);   // 탭 7개 배치 · 휠
    void CheckSetupCardText(Reporter& reporter);   // 각인 · 아크 그리드 카드 글자가 칸에 들어가는지
    void CheckPolishCellText(Reporter& reporter);   // 장비 표 연마 칸 "3 → 5" 글자가 열 폭에 들어가는지
    void CheckRefineText(Reporter& reporter);   // 재련 순위 이름 · 재료 표 귀속 칩 · 부족 글자
    void CheckFrontierLayout(Reporter& reporter);   // 가디언 프론티어 보상 탭 배치 · 글자
    void CheckGemNextLevelText(Reporter& reporter);   // 보석 다음 레벨까지 차액 표시
}
