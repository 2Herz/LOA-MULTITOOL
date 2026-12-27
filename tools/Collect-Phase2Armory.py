# -*- coding: utf-8 -*-
"""2부 전투력 계수 맞추기용 무기고 모으기 (오픈 API 실제 전투력 CombatPower)

시작 이름(1부 lopec 측정 캐릭터 · --seed로 준 이름)에서 원정대 목록(siblings)으로 넓혀 가며,
아이템 레벨 1700 이상 캐릭터의 무기고 전체를 받아 Verify/combat_phase2/armory/<해시>.json으로 저장한다.
(파일 이름은 캐릭터 이름의 SHA-1 앞 12자리, 이름 ↔ 해시 표는 같은 폴더 names.json · 둘 다 gitignore)

API 키
    - 기본: 앱이 저장한 키 (%LOCALAPPDATA%\\LostArkMultiTool\\APIKey.dat, Windows DPAPI · 같은 Windows 계정에서만 풀림)
    - 대신: LOSTARK_API_KEY 환경 변수
    키는 화면 · 파일 · 로그 어디에도 남기지 않는다.

사용:
    python tools/Collect-Phase2Armory.py --limit 300            # 아직 안 받은 캐릭터를 최대 300명까지
    python tools/Collect-Phase2Armory.py --limit 300 --refresh  # 받은 캐릭터도 다시 받기 (바꾸기 전 / 후 쌍 만들 때)
    python tools/Collect-Phase2Armory.py --seed 이름1 이름2     # 시작 이름 더하기
    python tools/Collect-Phase2Armory.py --supporters 200       # 서포터 4직업(바드 · 홀리나이트 · 발키리 · 도화가) 서포터 칭호를 직업마다 200명까지
    python tools/Collect-Phase2Armory.py --recheck              # 받은 캐릭터 전부를 recheck/<오늘>/에 다시 받기 (원본은 그대로, 전투력 갱신 지연 걸러내기용)
    python tools/Collect-Phase2Armory.py --fresh 1200           # 받은 원정대와 겹치지 않는 새 캐릭터를 armory_fresh/에 1200명까지 (계수 검증용, 끊기면 이어받음)
종료 코드: 0 = 성공, 1 = 일부 실패, 2 = 실행 오류 (키 없음 등)
"""
import argparse          # 명령줄 인자
import csv               # lopec 측정 CSV 읽기
import hashlib           # 캐릭터 이름 해시
import importlib.util    # 같은 폴더 도구 모듈 불러오기
import json              # 무기고 저장
import os                # 경로
import random            # 시작 이름 섞기
import sys               # 종료 코드 · 출력 인코딩
import time              # 요청 간격 · 받은 시각
import urllib.error      # HTTP 오류 구분
import urllib.parse      # 이름 주소 인코딩
import urllib.request    # API 요청

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))                          # 저장소 루트
LOPEC_CSV = os.path.join(ROOT, 'Verify', 'lopec_results', 'lopec_all.csv')                  # 1부 lopec 측정 (시작 이름, gitignore)
OUT_DIR = os.path.join(ROOT, 'Verify', 'combat_phase2', 'armory')                           # 저장 위치 (gitignore)
NAMES_PATH = os.path.join(OUT_DIR, 'names.json')                                            # 이름 ↔ 해시 표 (gitignore)
RECHECK_ROOT = os.path.join(ROOT, 'Verify', 'combat_phase2', 'recheck')                     # 다시 받기 저장 위치 (날짜 폴더, gitignore)
SUPPORTER_TITLES = {'바드': '절실한 구원', '홀리나이트': '축복의 오라', '발키리': '해방자', '도화가': '만개'}   # 서포터 직업 → 서포터 아크 패시브 칭호 (Fit-Phase2Combat.py와 같음)
SUPPORTER_PROGRESS_EVERY = 10                                                               # 서포터 수집 진행 표시 간격
FRESH_DIR = os.path.join(ROOT, 'Verify', 'combat_phase2', 'armory_fresh')                   # 새 캐릭터 저장 위치 (gitignore)
FRESH_TRIED_PATH = os.path.join(FRESH_DIR, 'tried.json')                                    # 이미 물어본 시작 이름 (끊겼을 때 이어받기, gitignore)
FRESH_PER_ROSTER = 4                                                                        # 원정대 하나에서 받을 최대 캐릭터 수 (한 사람에게 쏠리지 않게)
FRESH_INTERVAL_SECONDS = 0.66                                                                # 새 캐릭터 요청 시작 간격 (분당 약 90회, 제한 100회 아래)
FRESH_EXPLORE_RATE = 0.2                                                                    # 잘 나오는 뒷말만 쓰지 않고 아무 뒷말이나 시험하는 비율
FRESH_PROGRESS_EVERY = 25                                                                   # 새 캐릭터 진행 표시 간격
FRESH_SEED = 20261227                                                                       # 시작 이름 섞기 고정 씨앗
FRESH_PREFIXES = ('꼬마 아기 작은 큰 귀요미 귀여운 예쁜 멋진 검은 하얀 빨간 파란 푸른 붉은 은빛 금빛 달빛 별빛 새벽 아침 저녁 노을 여름 겨울 가을 봄날 바람 구름 하늘 바다 '
                  '눈꽃 벚꽃 장미 딸기 사과 포도 레몬 망고 복숭아 자몽 수박 감자 고구마 옥수수 당근 양파 마늘 김치 만두 떡볶이 라면 치킨 피자 초코 커피 우유 치즈 버터 '
                  '고양이 강아지 토끼 여우 늑대 호랑이 사자 판다 펭귄 수달 다람쥐 햄스터 오리 병아리 참새 부엉이 나비 잠자는 배고픈 졸린 화난 웃는 행복한 슬픈 외로운 '
                  '천재 바보 초보 고수 전설 최강 무적 폭풍 번개 얼음 불꽃 강철 황금 다이아 루비 진주 유리 종이 인형 마법 요정 천사 악마 유령 용사 왕자 공주 대왕 할머니 할아버지 '
                  '엄마 아빠 언니 오빠 누나 막내 선생 박사 사장 부장 백수 직장인 퇴근 월급 주말 휴가 낮잠 야근 '
                  '하얀눈 첫눈 소나기 무지개 안개 이슬 서리 햇살 햇님 달님 별님 은하수 우주 지구 화성 목성 토성 혜성 유성 태양 보름달 초승달 그믐 자정 정오 오후 '
                  '튤립 국화 백합 민들레 해바라기 라일락 수국 동백 매화 연꽃 소나무 대나무 단풍 낙엽 도토리 밤톨 호두 땅콩 아몬드 캐슈넛 호박 오이 가지 토마토 상추 배추 무우 '
                  '김밥 순대 튀김 어묵 우동 돈까스 카레 짜장 짬뽕 탕수육 냉면 국밥 삼겹살 곱창 족발 보쌈 갈비 불고기 비빔밥 계란 두부 된장 고추장 간장 소금 설탕 후추 꿀단지 '
                  '케이크 쿠키 도넛 마카롱 와플 푸딩 젤리 사탕 껌딱지 콜라 사이다 맥주 소주 막걸리 와인 녹차 홍차 라떼 모카 카푸치노 에스프레소 빙수 팥빵 식빵 호빵 붕어빵 '
                  '돌고래 고래 상어 문어 오징어 새우 가재 거북이 개구리 도마뱀 공룡 코끼리 기린 하마 코알라 캥거루 다람이 너구리 두더지 고슴도치 비둘기 까치 까마귀 독수리 올빼미 '
                  '검정 분홍 보라 초록 노랑 하양 주황 남색 회색 민트 핑크 블랙 화이트 레드 블루 실버 골드 라임 체리 베리 로즈 루나 스텔라 제로 '
                  '느린 빠른 강한 약한 착한 나쁜 이상한 수상한 평범한 특별한 완벽한 게으른 부지런한 똑똑한 멍청한 용감한 겁많은 조용한 시끄러운 뜨거운 차가운 따뜻한 시원한 달콤한 매콤한').split()   # 흔한 닉네임 앞말
FRESH_SUFFIXES = ('바드 홀나 도화가 발키리 소서 블레이드 데모닉 리퍼 버서커 디트 워로드 슬레이어 배마 인파 기공 창술 스커 브커 블래 호크 건슬 데헌 스카 서머너 알카 기상 환수 '
                  '법사 전사 암살 총잡이 누나 언니 아빠 엄마 이 님 짱 맨 킹 왕 냥 멍 콩 별 꽃 '
                  '블레 소울 브레 스트 디스트 홀리 도화 발키 환수사 기상술사 창술사 기공사 인파이터 배틀 가디언 나이트 요정 소녀 소년 공주 왕자 토끼 고양이 곰 달 비 눈 봄 '
                  '맛 빵 떡 단 러버 마스터 도둑 장인 요리사 박사').split()   # 흔한 닉네임 뒷말 (직업 줄임말 포함)
PROGRESS_EVERY = 100                                                                        # 다시 받기 진행 표시 간격
ARMORY_URL = 'https://developer-lostark.game.onstove.com/armories/characters/{}'            # 무기고 전체
SIBLINGS_URL = 'https://developer-lostark.game.onstove.com/characters/{}/siblings'          # 원정대 목록
TIMEOUT_SECONDS = 30                                                                        # 요청 제한 시간
REQUEST_INTERVAL_SECONDS = 0.75                                                             # 요청 간격 (분당 100회 제한 아래로, 앱 사용분 여유)
MIN_ITEM_LEVEL = 1700.0                                                                     # 2부 엔드 콘텐츠 입장 아이템 레벨 (이 아래는 건너뜀)
HASH_LENGTH = 12                                                                            # 파일 이름에 쓰는 해시 길이
DEFAULT_LIMIT = 300                                                                         # 한 번에 받을 최대 캐릭터 수
RATE_LIMIT_STATUS = 429                                                                     # 호출 한도 초과 HTTP 상태
RATE_LIMIT_WAIT_SECONDS = 60                                                                # 한도 초과 시 기다릴 시간
EXIT_OK, EXIT_PARTIAL, EXIT_ERROR = 0, 1, 2                                                 # 종료 코드


def load_key_tool():
    """같은 폴더 Fetch-RegressionArmory.py의 DPAPI 키 읽기를 그대로 빌려 씀 (키 처리 코드를 한 곳에만 둠)"""
    path = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'Fetch-RegressionArmory.py')   # 키 읽기 도구
    spec = importlib.util.spec_from_file_location('fetch_regression_armory', path)        # 모듈 명세
    module = importlib.util.module_from_spec(spec)                                         # 빈 모듈
    spec.loader.exec_module(module)                                                        # 실행 (main은 안 부름)
    return module                                                                          # load_stored_key를 가진 모듈


def name_hash(name: str) -> str:
    """캐릭터 이름 → 파일 이름용 해시"""
    return hashlib.sha1(name.encode('utf-8')).hexdigest()[:HASH_LENGTH]                    # SHA-1 앞 12자리


def seed_names(extra: list[str]) -> list[str]:
    """시작 이름: 1부 lopec 측정 캐릭터 + 명령줄로 준 이름"""
    names = list(extra)                                                                     # 명령줄 이름 먼저
    if os.path.exists(LOPEC_CSV):                                                           # lopec CSV가 있으면
        with open(LOPEC_CSV, encoding='utf-8-sig', newline='') as handle:
            for row in csv.DictReader(handle):                                             # 측정 줄마다
                name = (row.get('캐릭터') or '').strip()                                   # 캐릭터 이름
                if name and name not in names: names.append(name)                          # 처음 보는 이름만
    return names                                                                            # 시작 이름 목록


def request_json(url: str, api_key: str):
    """API 요청 → JSON (호출 한도 초과면 한 번 기다렸다 다시)"""
    request = urllib.request.Request(url, headers={'authorization': f'bearer {api_key}', 'accept': 'application/json'})
    for attempt in range(2):                                                                # 한도 초과 시 1번 재시도
        try:
            with urllib.request.urlopen(request, timeout=TIMEOUT_SECONDS) as response:
                text = response.read().decode('utf-8')                                     # 응답 본문
                return json.loads(text) if text.strip() else None                          # 빈 응답 = 없음
        except urllib.error.HTTPError as error:
            if error.code == RATE_LIMIT_STATUS and attempt == 0:                           # 한도 초과
                print(f'[WAIT] 호출 한도 초과 → {RATE_LIMIT_WAIT_SECONDS}초 기다림')
                time.sleep(RATE_LIMIT_WAIT_SECONDS)
                continue                                                                    # 다시 시도
            raise                                                                           # 그 밖 오류는 호출한 쪽에서 처리
    return None                                                                             # 도달하지 않음


def item_level(text) -> float:
    """"1,786.25" 같은 문자열 → 숫자 (못 읽으면 0)"""
    try:
        return float(str(text).replace(',', ''))                                           # 쉼표 빼고 숫자로
    except ValueError:
        return 0.0                                                                          # 못 읽음


def recheck(api_key: str, names_table: dict, limit: int) -> int:
    """이미 받은 캐릭터를 recheck/<오늘 날짜>/<해시>.json에 다시 받기 (원본 armory/는 건드리지 않음, 받은 파일은 건너뜀)"""
    out_dir = os.path.join(RECHECK_ROOT, time.strftime('%Y-%m-%d'))                         # 오늘 날짜 폴더
    os.makedirs(out_dir, exist_ok=True)                                                     # 폴더 만들기
    hashes = sorted(entry[:-len('.json')] for entry in os.listdir(OUT_DIR)                 # 원본이 있는 해시
                    if entry.endswith('.json') and entry != os.path.basename(NAMES_PATH))
    saved, failed = 0, 0                                                                    # 집계
    for key in hashes:                                                                      # 해시마다
        if saved >= limit: break                                                            # 한도
        path = os.path.join(out_dir, f'{key}.json')                                         # 저장 경로
        name = names_table.get(key)                                                         # 이름 (표에 없으면 못 받음)
        if os.path.exists(path) or not name: continue                                       # 이미 받음 · 이름 모름
        try:
            armory = request_json(ARMORY_URL.format(urllib.parse.quote(name)), api_key) or {}   # 무기고 전체
            time.sleep(REQUEST_INTERVAL_SECONDS)
            armory['FetchedAt'] = time.strftime('%Y-%m-%d %H:%M:%S')                        # 받은 시각
            json.dump(armory, open(path, 'w', encoding='utf-8'), ensure_ascii=False)       # 저장 (레벨 기준으로 거르지 않음: 원본과 짝 맞추기)
            saved += 1
            if saved % PROGRESS_EVERY == 0: print(f'[OK] {saved}명 다시 받음')              # 진행 표시 (이름 없음)
        except Exception as error:                                                          # 이 캐릭터만 실패 처리
            failed += 1
            print(f'[FAIL] 무기고 {key}: {error}')
    print(f'다시 받기 완료 · 저장 {saved}명 · 실패 {failed} · 위치 {out_dir}')
    return EXIT_OK if failed == 0 else EXIT_PARTIAL


def count_supporters() -> dict:
    """받아 둔 무기고에서 직업별 서포터 칭호 수"""
    counts = {name: 0 for name in SUPPORTER_TITLES}                                         # 직업별 수
    for entry in os.listdir(OUT_DIR):                                                       # 파일마다
        if not entry.endswith('.json') or entry == os.path.basename(NAMES_PATH): continue  # 이름 표는 건너뜀
        try:
            with open(os.path.join(OUT_DIR, entry), encoding='utf-8') as handle: armory = json.load(handle)
        except (OSError, json.JSONDecodeError):                                             # 읽기 실패
            continue
        class_name = (armory.get('ArmoryProfile') or {}).get('CharacterClassName')         # 직업
        if SUPPORTER_TITLES.get(class_name) == (armory.get('ArkPassive') or {}).get('Title'): counts[class_name] += 1   # 서포터 칭호면 셈
    return counts                                                                           # 직업별 수


def collect_supporters(api_key: str, names_table: dict, target: int, seeds: list) -> int:
    """서포터 4직업만 골라 받기: 시작 이름 · 받아 둔 이름의 원정대를 훑어 서포터 직업 캐릭터의 무기고를 받음 (직업마다 서포터 칭호 target명까지)"""
    counts = count_supporters()                                                             # 지금 직업별 서포터 수
    print('[START] 지금 서포터 ' + ' · '.join(f'{name} {count}' for name, count in counts.items()))
    roster_names = list(dict.fromkeys(seed_names(seeds) + list(names_table.values())))     # 원정대를 훑을 이름 (중복 제거)
    seen, saved, failed, rosters = set(), 0, 0, 0                                           # 본 이름 · 저장 · 실패 · 훑은 원정대
    for start in roster_names:                                                              # 이름마다
        if all(count >= target for count in counts.values()): break                         # 모두 채움
        if start in seen: continue                                                          # 이미 본 원정대
        try:
            siblings = request_json(SIBLINGS_URL.format(urllib.parse.quote(start)), api_key) or []   # 원정대 목록
            time.sleep(REQUEST_INTERVAL_SECONDS)
        except Exception as error:                                                          # 원정대 실패는 건너뜀
            print(f'[FAIL] 원정대 {name_hash(start)}: {error}')
            seen.add(start)
            continue
        rosters += 1
        seen.update(sibling.get('CharacterName') or '' for sibling in siblings)             # 같은 원정대는 다시 안 훑음
        seen.add(start)
        for sibling in siblings:                                                            # 원정대 캐릭터마다
            name, class_name = sibling.get('CharacterName') or '', sibling.get('CharacterClassName') or ''   # 이름 · 직업
            if class_name not in counts or counts[class_name] >= target: continue          # 서포터 직업이 아니거나 이미 채움
            if item_level(sibling.get('ItemAvgLevel')) < MIN_ITEM_LEVEL: continue           # 1700 미만
            path = os.path.join(OUT_DIR, f'{name_hash(name)}.json')                         # 저장 경로
            if os.path.exists(path):                                                        # 이미 받음 (이미 셈에 들어 있음)
                names_table.setdefault(name_hash(name), name)                               # 중간에 끊겨 이름 표에서 빠졌으면 채움
                continue
            try:
                armory = request_json(ARMORY_URL.format(urllib.parse.quote(name)), api_key) or {}   # 무기고 전체
                time.sleep(REQUEST_INTERVAL_SECONDS)
            except Exception as error:                                                      # 이 캐릭터만 실패
                failed += 1
                print(f'[FAIL] 무기고 {name_hash(name)}: {error}')
                continue
            profile = armory.get('ArmoryProfile') or {}                                     # 프로필
            if item_level(profile.get('ItemAvgLevel')) < MIN_ITEM_LEVEL or not profile.get('CombatPower'): continue   # 1700 미만 · 전투력 없음
            armory['FetchedAt'] = time.strftime('%Y-%m-%d %H:%M:%S')                        # 받은 시각
            json.dump(armory, open(path, 'w', encoding='utf-8'), ensure_ascii=False)       # 저장 (딜러 빌드여도 표본으로 남김)
            names_table[name_hash(name)] = name                                             # 해시 표
            with open(NAMES_PATH, 'w', encoding='utf-8') as handle: json.dump(names_table, handle, ensure_ascii=False, indent=1)   # 끊겨도 이어받게 바로 저장
            saved += 1
            if SUPPORTER_TITLES[class_name] == (armory.get('ArkPassive') or {}).get('Title'): counts[class_name] += 1   # 서포터 칭호면 셈
            if saved % SUPPORTER_PROGRESS_EVERY == 0:                                       # 진행 표시 (이름 없음)
                print(f'[OK] {saved}명 저장 · 원정대 {rosters}개 · ' + ' · '.join(f'{key} {value}' for key, value in counts.items()), flush=True)
    json.dump(names_table, open(NAMES_PATH, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)   # 해시 표 저장
    print(f'서포터 수집 완료 · 저장 {saved}명 · 실패 {failed} · 훑은 원정대 {rosters}개 · 남은 시작 이름 {len([n for n in roster_names if n not in seen])}개')
    print('[END] 서포터 ' + ' · '.join(f'{name} {count}' for name, count in counts.items()))
    return EXIT_OK if failed == 0 else EXIT_PARTIAL


class FreshStarts:
    """시작 이름 후보: 앞말 × 뒷말 조합을 뒷말별로 모아 두고, 새 캐릭터가 잘 나온 뒷말부터 꺼냄 (고정 씨앗)"""

    def __init__(self, tried: set):
        self.random = random.Random(FRESH_SEED)                                             # 고정 씨앗 난수
        self.groups = {}                                                                    # 뒷말 → 남은 이름
        for suffix in ('',) + tuple(dict.fromkeys(FRESH_SUFFIXES)):                         # 뒷말마다 ('' = 앞말 단독)
            names = [prefix + suffix for prefix in dict.fromkeys(FRESH_PREFIXES) if prefix + suffix not in tried]   # 안 물어본 이름
            self.random.shuffle(names)                                                      # 섞기
            self.groups[suffix] = names
        self.score = {suffix: [1, 2] for suffix in self.groups}                             # 뒷말별 [나온 캐릭터, 물어본 수] (시작 값은 골고루 시험하게)

    def take(self):
        """다음 (이름, 뒷말), 다 썼으면 (None, '')"""
        left = [suffix for suffix, names in self.groups.items() if names]                   # 이름이 남은 뒷말
        if not left: return None, ''                                                        # 다 씀
        explore = self.random.random() < FRESH_EXPLORE_RATE                                 # 아무 뒷말이나 시험할지
        suffix = self.random.choice(left) if explore else max(left, key=lambda item: self.score[item][0] / self.score[item][1])   # 뒷말 고르기
        return self.groups[suffix].pop(), suffix

    def learn(self, suffix: str, found: int):
        """이 뒷말에서 나온 새 캐릭터 수 기록"""
        self.score[suffix][0] += found; self.score[suffix][1] += 1


class Pacer:
    """요청 시작 간격 맞추기 (응답이 오래 걸린 만큼은 덜 쉼)"""

    def __init__(self): self.last = 0.0                                                     # 마지막 요청 시각

    def wait(self):
        time.sleep(max(0.0, self.last + FRESH_INTERVAL_SECONDS - time.monotonic()))         # 모자란 만큼만 쉼
        self.last = time.monotonic()


def collect_fresh(api_key: str, known: set, target: int, max_tries: int) -> int:
    """받은 원정대와 겹치지 않는 새 캐릭터 모으기 (공식 API만, 원정대마다 FRESH_PER_ROSTER명까지)"""
    os.makedirs(FRESH_DIR, exist_ok=True)                                                   # 저장 폴더
    names_path = os.path.join(FRESH_DIR, os.path.basename(NAMES_PATH))                      # 새 캐릭터 이름 ↔ 해시 표
    table = json.load(open(names_path, encoding='utf-8')) if os.path.exists(names_path) else {}   # 이어받기
    tried = set(json.load(open(FRESH_TRIED_PATH, encoding='utf-8'))) if os.path.exists(FRESH_TRIED_PATH) else set()   # 물어본 이름
    seen, count, rosters, asked, failed = set(table.values()), len(table), 0, 0, 0          # 본 이름 · 받은 수 · 쓴 원정대 · 물어본 수 · 실패
    starts, pacer = FreshStarts(tried), Pacer()                                             # 후보 · 요청 간격
    while count < target and asked < max_tries:                                             # 다 모으거나 시도 한도까지
        start, suffix = starts.take()                                                       # 다음 후보
        if start is None: break                                                             # 후보를 다 씀
        if start in seen: continue                                                          # 이미 본 원정대
        asked += 1
        pacer.wait()                                                                        # 호출 간격
        try:
            siblings = request_json(SIBLINGS_URL.format(urllib.parse.quote(start)), api_key) or []   # 원정대 목록 (없는 이름이면 빈 값)
        except Exception as error:                                                          # 이 이름만 실패
            failed += 1
            print(f'[FAIL] 원정대 {name_hash(start)}: {error}', flush=True)
            continue
        tried.add(start)                                                                    # 물어봄
        members = [sibling.get('CharacterName') or '' for sibling in siblings]              # 원정대 이름
        if not members or known.intersection(members) or seen.intersection(members):        # 없는 이름 · 기존 표본 · 이미 받은 원정대면 뺌
            starts.learn(suffix, 0); continue
        seen.update(members)                                                                # 다시 안 봄
        fits = [sibling['CharacterName'] for sibling in siblings if item_level(sibling.get('ItemAvgLevel')) >= MIN_ITEM_LEVEL]   # 1700 이상
        random.Random(name_hash(start)).shuffle(fits)                                       # 높은 캐릭터만 뽑히지 않게 섞음
        starts.learn(suffix, len(fits[:FRESH_PER_ROSTER]))                                  # 뒷말 성적
        rosters += bool(fits)                                                               # 쓸 수 있는 원정대
        for name in fits[:FRESH_PER_ROSTER]:                                                # 캐릭터마다
            if count >= target: break                                                       # 다 모음
            pacer.wait()                                                                    # 호출 간격
            try:
                armory = request_json(ARMORY_URL.format(urllib.parse.quote(name)), api_key) or {}   # 무기고 전체
            except Exception as error:                                                      # 이 캐릭터만 실패
                failed += 1
                print(f'[FAIL] 무기고 {name_hash(name)}: {error}', flush=True)
                continue
            profile = armory.get('ArmoryProfile') or {}                                     # 프로필
            if item_level(profile.get('ItemAvgLevel')) < MIN_ITEM_LEVEL or not profile.get('CombatPower'): continue   # 1700 미만 · 전투력 없음
            armory['FetchedAt'] = time.strftime('%Y-%m-%d %H:%M:%S')                        # 받은 시각
            with open(os.path.join(FRESH_DIR, f'{name_hash(name)}.json'), 'w', encoding='utf-8') as handle: json.dump(armory, handle, ensure_ascii=False)   # 저장
            table[name_hash(name)] = name; count += 1                                       # 해시 표 · 받은 수
            if count % FRESH_PROGRESS_EVERY == 0: print(f'[OK] 새 캐릭터 {count}/{target}명 · 원정대 {rosters}개 · 물어본 이름 {asked}개', flush=True)   # 진행 표시 (이름 없음)
        with open(names_path, 'w', encoding='utf-8') as handle: json.dump(table, handle, ensure_ascii=False)   # 끊겨도 이어받게 저장
        with open(FRESH_TRIED_PATH, 'w', encoding='utf-8') as handle: json.dump(sorted(tried), handle, ensure_ascii=False)   # 물어본 이름 저장
    print(f'새 캐릭터 수집 완료 · {count}/{target}명 · 원정대 {rosters}개 · 물어본 이름 {asked}개 · 실패 {failed}', flush=True)
    return EXIT_OK if failed == 0 and count >= target else EXIT_PARTIAL                     # 덜 모였으면 일부 실패


def main() -> int:
    parser = argparse.ArgumentParser(description='2부 전투력 계수용 무기고 모으기')
    parser.add_argument('--limit', type=int, default=DEFAULT_LIMIT, help='이번에 받을 최대 캐릭터 수')
    parser.add_argument('--refresh', action='store_true', help='이미 받은 캐릭터도 다시 받기')
    parser.add_argument('--seed', nargs='*', default=[], help='시작 이름 더하기')
    parser.add_argument('--recheck', action='store_true', help='받은 캐릭터 전부를 recheck/<오늘>/에 다시 받기')
    parser.add_argument('--supporters', type=int, default=0, help='서포터 4직업을 직업마다 이 수까지 (서포터 칭호 기준)')
    parser.add_argument('--fresh', type=int, default=0, help='받은 원정대와 겹치지 않는 새 캐릭터를 이 수까지 armory_fresh/에')
    parser.add_argument('--max-tries', type=int, default=10**9, help='--fresh에서 물어볼 최대 시작 이름 수')
    args = parser.parse_args()
    sys.stdout.reconfigure(encoding='utf-8')                                                # 한글 출력

    api_key = load_key_tool().load_stored_key() or os.environ.get('LOSTARK_API_KEY', '').strip()   # 저장된 키 우선
    if not api_key:
        print('[ERROR] API 키를 찾지 못했어요. (앱에서 키를 등록하거나 LOSTARK_API_KEY 설정)')
        return EXIT_ERROR

    os.makedirs(OUT_DIR, exist_ok=True)                                                     # 저장 폴더
    names_table = json.load(open(NAMES_PATH, encoding='utf-8')) if os.path.exists(NAMES_PATH) else {}   # 해시 → 이름
    if args.fresh > 0: return collect_fresh(api_key, set(names_table.values()) | set(seed_names([])), args.fresh, args.max_tries)   # 새 캐릭터 (기존 표본 · 시작 이름의 원정대 제외)
    if args.supporters > 0: return collect_supporters(api_key, names_table, args.supporters, args.seed)   # 서포터 집중 수집
    if args.recheck: return recheck(api_key, names_table, args.limit if args.limit != DEFAULT_LIMIT else len(names_table))   # 다시 받기 (한도 기본 = 전부)
    queue = seed_names(args.seed)                                                           # 처리할 이름 (앞에서부터)
    seen_rosters, queued = set(), set(queue)                                                # 이미 넓힌 원정대 · 줄에 넣은 이름
    saved, skipped, failed, index = 0, 0, 0, 0                                              # 집계
    while index < len(queue) and saved < args.limit:                                       # 이름이 남아 있고 한도 전이면
        name = queue[index]; index += 1                                                     # 다음 이름
        path = os.path.join(OUT_DIR, f'{name_hash(name)}.json')                             # 저장 경로
        if name not in seen_rosters:                                                        # 원정대를 아직 안 넓혔으면
            seen_rosters.add(name)
            try:
                siblings = request_json(SIBLINGS_URL.format(urllib.parse.quote(name)), api_key) or []   # 원정대 목록
                time.sleep(REQUEST_INTERVAL_SECONDS)
                for sibling in siblings:                                                    # 원정대 캐릭터마다
                    other = sibling.get('CharacterName') or ''                              # 이름
                    seen_rosters.add(other)                                                 # 같은 원정대는 다시 넓힐 필요 없음
                    if other and other not in queued and item_level(sibling.get('ItemAvgLevel')) >= MIN_ITEM_LEVEL:
                        queue.append(other); queued.add(other)                             # 1700 이상만 줄에 추가
            except Exception as error:                                                      # 원정대 실패는 이 이름만 건너뜀
                print(f'[FAIL] 원정대 {name_hash(name)}: {error}')
        if os.path.exists(path) and not args.refresh:                                       # 이미 받음
            continue
        try:
            armory = request_json(ARMORY_URL.format(urllib.parse.quote(name)), api_key) or {}   # 무기고 전체
            time.sleep(REQUEST_INTERVAL_SECONDS)
            profile = armory.get('ArmoryProfile') or {}                                     # 프로필
            if item_level(profile.get('ItemAvgLevel')) < MIN_ITEM_LEVEL or not profile.get('CombatPower'):
                skipped += 1                                                                # 1700 미만 · 전투력 없음
                continue
            armory['FetchedAt'] = time.strftime('%Y-%m-%d %H:%M:%S')                        # 받은 시각
            json.dump(armory, open(path, 'w', encoding='utf-8'), ensure_ascii=False)       # 앱 해석기가 그대로 읽는 전체 응답
            names_table[name_hash(name)] = name                                             # 해시 표
            saved += 1
            if saved % 25 == 0: print(f'[OK] {saved}명 저장')                              # 진행 표시 (이름은 출력 안 함)
        except Exception as error:                                                          # 이 캐릭터만 실패 처리
            failed += 1
            print(f'[FAIL] 무기고 {name_hash(name)}: {error}')
    json.dump(names_table, open(NAMES_PATH, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)   # 해시 표 저장
    print(f'완료 · 저장 {saved}명 · 건너뜀 {skipped} · 실패 {failed} · 대기 이름 {len(queue) - index}개 · 위치 {OUT_DIR}')
    return EXIT_OK if failed == 0 else EXIT_PARTIAL


if __name__ == '__main__':
    sys.exit(main())
