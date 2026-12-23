export module LostArkMultiTool.Core.APPConstants;

import std;

//	프로그램 전체에서 쓰는 상수 모음 (코드에 숫자·문자열을 직접 적지 않기 위함)
export namespace LostArkMultiTool::Core::APPConstants
{
	//	프로그램 버전 (원격 설정의 LatestVersion과 비교 → 패치노트 버전을 올릴 때 같이 올릴 것)
	inline constexpr std::string_view APP_VERSION{ "1.14.1" };

	//	툴별 저장 파일 이름 (툴마다 파일을 따로 씀, 전체 경로는 GetUserDataFilePath가 사용자 데이터 폴더 기준으로 계산)
	//	예전 버전은 실행 파일 폴더에 저장했음 → 처음 실행할 때 한 번만 사용자 데이터 폴더로 가져옴 (예전 파일은 그대로 둠)
	inline constexpr std::string_view ROSTER_DATA_FILE_NAME{ "LostArkRosterData.json" };	//	귀속재료 계산기 (원본 C#과 같은 파일 이름)
	inline constexpr std::string_view GEM_DATA_FILE_NAME{ "GemFinderData.json" };			//	보석 최저가 검색기 (멀티툴 전용 새 파일)
	inline constexpr std::string_view PARADISE_DATA_FILE_NAME{ "ParadiseTrackerData.json" };	//	낙원력 트래커 (멀티툴 전용 새 파일)

	//	원본 낙원력 트래커의 기록 위치 (%LOCALAPPDATA%\낙원력 트래커) → 처음 실행할 때 한 번만 읽어서 가져옴 (원본은 건드리지 않음)
	inline constexpr std::string_view PARADISE_ORIGINAL_FOLDER_NAME{ "낙원력 트래커" };
	inline constexpr std::string_view PARADISE_ORIGINAL_FILE_NAME{ "RosterGrowthData_v2.json" };	//	시즌별 기록 (v2)
	inline constexpr std::string_view PARADISE_LEGACY_FILE_NAME{ "RosterGrowthData.json" };		//	이전 버전 기록 (주차 목록만, v1)
	inline constexpr std::string_view BACKUP_FILE_SUFFIX{ ".bak" };
	inline constexpr std::string_view TEMP_FILE_SUFFIX{ ".tmp" };

	//	사용자 데이터 폴더 (%LOCALAPPDATA% 아래 → exe 위치가 바뀌어도 같은 폴더, 원본 보석·낙원력과 같은 방식)
	//	⚠️ USER_DATA_FOLDER_NAME · KEY_ENTROPY_TEXT는 한 번 정한 뒤 바꾸지 말 것 (저장된 API 키를 못 찾거나 못 풀게 됨)
	inline constexpr std::string_view USER_DATA_FOLDER_NAME{ "LostArkMultiTool" };
	inline constexpr std::string_view API_KEY_FILE_NAME{ "APIKey.dat" };		//	DPAPI로 암호화된 API 키 (세 툴 공용)
	inline constexpr std::string_view KEY_ENTROPY_TEXT{ "LostArkMultiTool" };	//	DPAPI 추가 암호화 보조값

	inline constexpr std::string_view DEFAULT_CHARACTER_NAME{ "본캐" };

	inline constexpr int SECONDS_PER_MINUTE{ 60 };
	inline constexpr int MS_PER_SECOND{ 1000 };
	inline constexpr int MS_PER_MINUTE{ SECONDS_PER_MINUTE * MS_PER_SECOND };

	inline constexpr int AUTO_REFRESH_MINUTES{ 5 };
	inline constexpr int AUTO_REFRESH_INTERVAL_MS{ AUTO_REFRESH_MINUTES * MS_PER_MINUTE };

	inline constexpr int API_TIMEOUT_SECONDS{ 15 };
	inline constexpr int CONFIG_TIMEOUT_SECONDS{ 5 };
	inline constexpr std::string_view DEFAULT_MAINTENANCE_MESSAGE{ "서버 점검중!, 점검이 완료되면 새 파일 다운로드 후에 실행하세요!" };

	//	실행 중 점검 스위치 확인 주기
	inline constexpr int CONFIG_CHECK_INTERVAL_MINUTES{ 30 };
	inline constexpr int CONFIG_CHECK_INTERVAL_MS{ CONFIG_CHECK_INTERVAL_MINUTES * MS_PER_MINUTE };

	//	로스트아크 하루가 바뀌는 시각 (일일 컨텐츠 초기화 오전 6시 → 그래프 · 일별 기록의 날짜 기준)
	inline constexpr int DAILY_RESET_HOUR{ 6 };
	//	지금 게임 시즌 기간 (수요일 시작, 낙원력 트래커에서 기간을 넣지 않은 시즌의 "이번 주차"를 이 날짜로 계산 → 오버레이)
	//	낙원 시즌 5 (12/23 2부 업데이트 공지): 2026.12.23 (수) ~ 2027.3.17 (수) 점검 전 = 12주 → 마지막 게임 날짜는 3.16 (화, 06시 기준)
	//	종료일은 [시즌 추가] 기본값과 같은 규칙(마지막 주 화요일)으로 적음 → GetPeriodWeekCount = 12
	inline constexpr int LIVE_SEASON_NUMBER{ 5 };																										//	지금 시즌 번호 (낙원 시즌 5)
	inline constexpr std::chrono::year_month_day LIVE_SEASON_START{ std::chrono::year{ 2026 }, std::chrono::month{ 12 }, std::chrono::day{ 23 } };   // 2026.12.23 (수)
	inline constexpr std::chrono::year_month_day LIVE_SEASON_END{ std::chrono::year{ 2027 }, std::chrono::month{ 3 }, std::chrono::day{ 16 } };      // 2027.3.16 (화, 3.17 수요일 점검 전까지)
	//	지난 시즌 4 기간 (기간 없이 기록한 시즌 4의 "이번 주차"는 예전처럼 이 날짜로 계산 → 기존 기록 · 주차 그대로)
	inline constexpr int PREVIOUS_SEASON_NUMBER{ 4 };																									//	지난 시즌 번호 (시즌 4)
	inline constexpr std::chrono::year_month_day PREVIOUS_SEASON_START{ std::chrono::year{ 2026 }, std::chrono::month{ 9 }, std::chrono::day{ 9 } };     // 2026.9.9 (수)
	inline constexpr std::chrono::year_month_day PREVIOUS_SEASON_END{ std::chrono::year{ 2026 }, std::chrono::month{ 12 }, std::chrono::day{ 16 } };    // 2026.12.16

	//	상위 재료(결정·위대한·상급) 사용 기준 아이템 레벨
	inline constexpr double TOP_MATERIAL_MIN_LEVEL{ 1730.00 };

	//	표와 열 번호(1~7)와 같은 순서의 재료 키 (0번은 구분 열이라 비워 둠)
	//	2부 <신들의 전쟁> 재료 (12/23): 생명의 파괴석 · 생명의 수호석 · 루멘테르 융화 재료 · 위대한 불씨 · 위대한 바늘 · 장신구 마력핵 · 보구 마력핵
	//	장신구 마력핵 = "AccCore" · 보구 마력핵 = "RelicCore" (12/23 새로 정한 저장 키 → ⚠️ 저장 파일 키라 이후 절대 바꾸지 말 것)
	//	운명의 파편("Shard")은 2부 거래소에서 주머니가 사라져 표에서 뺌 → 아래 LEGACY_MAT_KEYS로 옮겨 저장 수량만 보존
	//	⚠️ 키는 저장 파일(LostArkRosterData.json)의 재료 이름 → 한 번 정한 뒤 바꾸지 말 것
	inline constexpr std::size_t MAT_COLUMN_COUNT{ 8 };
	inline constexpr std::array<std::string_view, MAT_COLUMN_COUNT> MAT_KEYS
	{
		"", "LifeDest", "LifeGuard", "LifeFusion", "Ember", "Needle", "AccCore", "RelicCore"   //	구분 · 생명의 파괴석 · 생명의 수호석 · 루멘테르 융화 · 위대한 불씨 · 위대한 바늘 · 장신구 마력핵 · 보구 마력핵
	};

	//	표에 없는 옛 재료 키 (1부 운명의 파괴석 · 수호석 · 돌파석, 아비도스 융화, 용암 · 빙하의 숨결 + 2부에서 표에서 뺀 운명의 파편)
	//	표에는 안 보이지만 저장 파일에 남은 수량은 지우지 않고 그대로 읽고 다시 저장함 (재련 시뮬레이터 보유량 불러오기도 이 키를 씀)
	inline constexpr std::size_t LEGACY_MAT_COUNT{ 7 };
	inline constexpr std::array<std::string_view, LEGACY_MAT_COUNT> LEGACY_MAT_KEYS
	{
		"Dest", "Guard", "Leap", "Fusion", "Yong", "Bing", "Shard"   //	운명의 파괴석 · 수호석 · 돌파석 · 아비도스 융화 · 용암의 숨결 · 빙하의 숨결 · 운명의 파편
	};

	//	===== 보석 최저가 검색기 =====
	//	검색 조건 (광휘 7 ~ 10레벨 · 성휘 11 · 12레벨만 조회 → 호출 수 절약)
	//	2부(12/23, 오픈 API V11): 경매장 API 삭제 → 보석은 거래소 '보석'(210000, 신설) POST /markets/items에서 현재 최저가로 조회
	//	거래소 보석 이름 = "N레벨 광휘의 보석"(1~10) · "N레벨 성휘의 보석"(11 · 12), ID = 65043000 + 레벨 × 10, 피해 · 가속 구분 없음
	inline constexpr int GEM_CATEGORY_CODE{ 210000 };		//	거래소 '보석' 카테고리 (1부에서는 경매장 같은 코드)
	inline constexpr int GEM_TIER_4{ 4 };
	inline constexpr int MIN_GEM_LEVEL{ 7 };				//	조회하는 가장 낮은 레벨 (광휘 7레벨)
	inline constexpr int MAX_GEM_LEVEL{ 12 };				//	조회하는 가장 높은 레벨 (성휘 12레벨, 2부 전에는 10)
	inline constexpr int RADIANT_GEM_MAX_LEVEL{ 10 };		//	광휘의 보석 최고 레벨 (1 ~ 10)
	inline constexpr int STELLAR_GEM_MIN_LEVEL{ 11 };		//	성휘의 보석 최저 레벨 (11 · 12)
	inline constexpr std::int64_t MAX_TARGET_PRICE{ 100'000'000 };	//	목표가 입력 최대값

	//	경매장 통신
	inline constexpr int MAX_CONCURRENT_REQUESTS{ 3 };		//	동시에 보내는 요청 수 (호출 한도 보호)
	inline constexpr int MAX_SEARCH_PAGES{ 20 };			//	정확한 이름의 매물을 찾을 때까지 넘겨볼 최대 페이지
	inline constexpr int MAX_TRANSIENT_RETRIES{ 1 };		//	일시적 오류(네트워크 · 5xx) 재시도 횟수
	inline constexpr int TRANSIENT_RETRY_DELAY_MS{ 500 };	//	재시도 전 대기 시간
	inline constexpr std::size_t ERROR_DETAIL_MAX_LENGTH{ 120 };	//	오류 메시지에 붙일 서버 설명 최대 길이 (바이트)

	//	자동 갱신 주기 (감시 주기마다 확인하고, 전체 주기가 되면 그 회차를 전체 갱신으로 실행)
	inline constexpr std::size_t WATCH_INTERVAL_OPTION_COUNT{ 4 };
	inline constexpr std::array<int, WATCH_INTERVAL_OPTION_COUNT> WATCH_INTERVAL_SECONDS_OPTIONS{ 10, 15, 30, 60 };
	inline constexpr int DEFAULT_WATCH_INTERVAL_SECONDS{ 10 };
	inline constexpr std::size_t FULL_INTERVAL_OPTION_COUNT{ 3 };
	inline constexpr std::array<int, FULL_INTERVAL_OPTION_COUNT> FULL_INTERVAL_MINUTES_OPTIONS{ 1, 3, 5 };
	inline constexpr int DEFAULT_FULL_INTERVAL_MINUTES{ 1 };

	//	호출 한도 (공식 가이드: 분당 100회)
	inline constexpr int RATE_LIMIT_PER_MINUTE{ 100 };
	inline constexpr int RATE_LIMIT_WINDOW_SECONDS{ 60 };				//	Reset 헤더가 없을 때 가정하는 한도 구간 길이
	inline constexpr int RATE_LIMIT_SAFETY_MARGIN{ 10 };				//	갱신 후에도 이만큼은 남아 있어야 시작함
	inline constexpr int RATE_LIMIT_FALLBACK_COOLDOWN_SECONDS{ 60 };	//	429인데 초기화 시각을 모를 때 쉬는 시간
	inline constexpr int MAINTENANCE_RETRY_MINUTES{ 5 };				//	API 서버 점검(503) 중 자동 갱신 재시도 간격

	//	알림 · 기록
	inline constexpr int HISTORY_KEEP_DAYS{ 365 };			//	시세 기록 보관 기간
	inline constexpr std::size_t MAX_BALLOON_LINES{ 4 };	//	트레이 풍선 글자 수 제한(약 255자) 때문에 줄 수 제한

	//	===== 유각 시세 검색기 =====
	//	거래소 검색 조건 (유물 등급 각인서 전체를 현재 최저가 순으로 받아옴)
	inline constexpr int ENGRAVING_CATEGORY_CODE{ 40000 };				//	거래소 '각인서' 카테고리
	inline constexpr std::string_view RELIC_GRADE_NAME{ "유물" };			//	유물 등급 (= 유각)
	inline constexpr int MAX_MARKET_PAGES{ 20 };							//	거래소 목록을 넘겨볼 최대 페이지 (한 페이지 10개 → 최대 200개)

	//	===== 악세 검색기 =====
	//	경매장 검색 조건 (4티어 악세서리, 부위 · 등급은 화면에서 고름)
	inline constexpr int NECKLACE_CATEGORY_CODE{ 200010 };				//	경매장 '목걸이' 카테고리
	inline constexpr int EARRING_CATEGORY_CODE{ 200020 };				//	경매장 '귀걸이' 카테고리
	inline constexpr int RING_CATEGORY_CODE{ 200030 };					//	경매장 '반지' 카테고리
	inline constexpr int ACCESSORY_TIER{ 4 };
	inline constexpr std::string_view ANCIENT_GRADE_NAME{ "고대" };
	inline constexpr std::string_view POLISH_OPTION_KEYWORD{ "연마" };	//	검색 옵션 중 연마 효과 묶음을 찾을 때 쓰는 글자
	inline constexpr std::size_t MAX_ACCESSORY_OPTION_FILTERS{ 3 };		//	한 번에 거는 연마 효과 조건 수
	inline constexpr int ACCESSORY_BASE_OPTION_GROUP{ 1 };				//	경매장 검색 옵션 '장신구 기본 효과' 묶음 (EtcOptions.Value)
	inline constexpr int MAIN_STAT_OPTION_CODE{ 11 };					//	그 묶음의 '힘 / 민첩 / 지능' (EtcSubs.Value, 최소 수치로 검색)

	//	===== 마력 주입 주문서 시세 (2부, 악세 검색기 탭 자리) =====
	//	거래소 '주문서' 카테고리 (12/23 오픈 API 확인: 고대 · 묶음 1, 같은 ID가 남은 거래 횟수 0 · 1 · 2별로 따로 나옴, 인장 주문서는 거래소에 없음)
	inline constexpr int SCROLL_CATEGORY_CODE{ 250000 };				//	거래소 '주문서' 전체
	inline constexpr int EARRING_SCROLL_CATEGORY_CODE{ 250010 };		//	주문서 > 귀걸이 (ID 66112740 ~ 45)
	inline constexpr int NECKLACE_SCROLL_CATEGORY_CODE{ 250020 };		//	주문서 > 목걸이 (ID 66112730 ~ 35)
	inline constexpr int RING_SCROLL_CATEGORY_CODE{ 250030 };			//	주문서 > 반지 (ID 66112750 ~ 55)
	inline constexpr int MIN_SCROLL_GRADE{ 1 };							//	주문서 최고 등급 (1등급이 가장 비쌈)
	inline constexpr int MAX_SCROLL_GRADE{ 6 };							//	주문서 최저 등급
	inline constexpr std::size_t SCROLL_PAGE_SIZE{ 10 };				//	주문서 목록 한 페이지 줄 수 (화면에서 나눔)

	//	===== 강화책 검색기 =====
	//	거래소 '성장 재료' 카테고리에서 이름으로 검색 (1부: 야금술 = 무기, 재봉술 = 방어구 / 2부: 위대한 불씨 · 위대한 바늘)
	//	12/23 오픈 API 확인: 50000 이름이 '강화 재료' → '성장 재료'로 바뀜 (하위 50010 슬롯 성장 재료 · 51100 무기 진화 재료 · 230000 아크 그리드 재료), 코드는 그대로
	inline constexpr int REFINE_MATERIAL_CATEGORY_CODE{ 50000 };		//	거래소 '성장 재료' 카테고리 (1부 이름 '강화 재료')
	inline constexpr std::string_view METALLURGY_KEYWORD{ "야금술" };	    //	1부 무기 강화책 (2부에서 안 씀 → 강화책 검색기 목록에서 뺌)
	inline constexpr std::string_view TAILORING_KEYWORD{ "재봉술" };		//	1부 방어구 강화책 (2부에서 안 씀 → 강화책 검색기 목록에서 뺌)
	//	2부 <신들의 전쟁> 선택 재료 (12/23 오픈 API 확인: 거래소 이름 그대로, 위대한 불씨 66420013 · 위대한 바늘 66420014, 영웅 · 묶음 1, 무기/방어구 구분은 API에 없음)
	inline constexpr std::string_view GREAT_EMBER_KEYWORD{ "위대한 불씨" };	//	2부 선택 재료 (무기 쪽 칸으로 표시, 1부 용암의 숨결 · 야금술 자리)
	inline constexpr std::string_view GREAT_NEEDLE_KEYWORD{ "위대한 바늘" };	//	2부 선택 재료 (방어구 쪽 칸으로 표시, 1부 빙하의 숨결 · 재봉술 자리)

	//	===== 젬 시세 검색기 =====
	//	거래소 '강화 재료 > 아크 그리드 재료'의 영웅 등급 젬 (강화 재료 카테고리에서 이름으로 검색)
	inline constexpr std::string_view ORDER_GEM_KEYWORD{ "질서의 젬" };
	inline constexpr std::string_view CHAOS_GEM_KEYWORD{ "혼돈의 젬" };
	inline constexpr std::string_view EPIC_GRADE_NAME{ "영웅" };

	//	귀속 젬 계산기 (젬 탭 아래 표, 원정대 전체 보유 수량을 한 벌로 저장)
	inline constexpr std::string_view BOUND_GEM_DATA_FILE_NAME{ "BoundGemData.json" };	//	멀티툴 전용 새 파일
	inline constexpr int MAX_BOUND_GEM_COUNT{ 99'999 };								//	수량 입력 최대값

	//	===== 재련 시뮬레이터 =====
	inline constexpr std::string_view REFINE_SIMULATOR_DATA_FILE_NAME{ "RefineSimulatorData.json" };	//	시작 · 목표 · 재료 가격 · 귀속 설정 (멀티툴 전용 새 파일)

	//	===== 전투력 시뮬레이터 =====
	inline constexpr std::string_view COMBAT_SIMULATOR_DATA_FILE_NAME{ "CombatSimulatorData.json" };	//	마지막 캐릭터 이름 · 목표 재련 · 품질 · 보석 (멀티툴 전용 새 파일)

	//	===== 화면 인식 =====
	inline constexpr std::string_view SCREEN_LAYOUT_FILE_NAME{ "ScreenLayouts.json" };	//	화면별 읽을 영역 (교정 결과, 멀티툴 전용 새 파일)
	inline constexpr std::string_view VISION_TEMPLATE_FOLDER_NAME{ "Vision" };			//	앵커 · 아이콘 · 숫자 글자 템플릿 폴더 (사용자 데이터 폴더 아래)
	inline constexpr std::string_view NAMEPLATE_MEMORY_FILE_NAME{ "NameplateShapes.json" };	//	현재 캐릭터 머리 위 이름표 모양 기억 (캐릭터별, 멀티툴 전용 새 파일)
	inline constexpr std::string_view VISION_SETTINGS_FILE_NAME{ "VisionSettings.json" };	//	화면 인식 켜기 설정 (멀티툴 전용 새 파일)

	//	===== 인게임 오버레이 =====
	inline constexpr std::string_view OVERLAY_SETTINGS_FILE_NAME{ "OverlaySettings.json" };	//	켜기 · 패널 위치 · 미니 탭 · 불투명도 (멀티툴 전용 새 파일)

	//	실행 파일이 있는 폴더 기준 데이터 파일 전체 경로 (실행 파일 폴더는 처음 한 번만 계산해 캐싱, 예전 저장 위치를 찾을 때 사용)
	std::filesystem::path GetDataFilePath(std::string_view fileName);

	//	사용자 데이터 폴더 기준 파일 전체 경로 (폴더 위치는 처음 한 번만 계산해 캐싱, 폴더 생성은 저장하는 쪽에서)
	std::filesystem::path GetUserDataFilePath(std::string_view fileName);

	//	%LOCALAPPDATA%\폴더\파일 전체 경로 (다른 프로그램의 저장 파일을 찾을 때 사용, 이름은 UTF-8)
	std::filesystem::path GetLocalAppDataFilePath(std::string_view folderName, std::string_view fileName);
}