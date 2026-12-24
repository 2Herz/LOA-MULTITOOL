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
    python tools/Collect-Phase2Armory.py --recheck              # 받은 캐릭터 전부를 recheck/<오늘>/에 다시 받기 (원본은 그대로, 전투력 갱신 지연 걸러내기용)
종료 코드: 0 = 성공, 1 = 일부 실패, 2 = 실행 오류 (키 없음 등)
"""
import argparse          # 명령줄 인자
import csv               # lopec 측정 CSV 읽기
import hashlib           # 캐릭터 이름 해시
import importlib.util    # 같은 폴더 도구 모듈 불러오기
import json              # 무기고 저장
import os                # 경로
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


def main() -> int:
    parser = argparse.ArgumentParser(description='2부 전투력 계수용 무기고 모으기')
    parser.add_argument('--limit', type=int, default=DEFAULT_LIMIT, help='이번에 받을 최대 캐릭터 수')
    parser.add_argument('--refresh', action='store_true', help='이미 받은 캐릭터도 다시 받기')
    parser.add_argument('--seed', nargs='*', default=[], help='시작 이름 더하기')
    parser.add_argument('--recheck', action='store_true', help='받은 캐릭터 전부를 recheck/<오늘>/에 다시 받기')
    args = parser.parse_args()
    sys.stdout.reconfigure(encoding='utf-8')                                                # 한글 출력

    api_key = load_key_tool().load_stored_key() or os.environ.get('LOSTARK_API_KEY', '').strip()   # 저장된 키 우선
    if not api_key:
        print('[ERROR] API 키를 찾지 못했어요. (앱에서 키를 등록하거나 LOSTARK_API_KEY 설정)')
        return EXIT_ERROR

    os.makedirs(OUT_DIR, exist_ok=True)                                                     # 저장 폴더
    names_table = json.load(open(NAMES_PATH, encoding='utf-8')) if os.path.exists(NAMES_PATH) else {}   # 해시 → 이름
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
