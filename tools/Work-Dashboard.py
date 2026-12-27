"""
작업 현황판: 백그라운드 작업을 그림으로 보여 주는 내 PC 전용 화면 (읽기만 함)

- 서버: python tools/Work-Dashboard.py                       → http://127.0.0.1:8765
- 상태 바꾸기 (Verify/live/work_status.json에 기록):
    --title "v1.18.0 …" --steps "단계1|단계2|…"              새 작업 시작
    --step 3                                                  3번째 단계 진행 중 (앞 단계는 완료)
    --agent "세라|기능 · UI|<기록 파일>"                       지금 일하는 담당 (기록 파일은 마지막 동작만 읽음)
    --log "build_all|<로그 파일>"                             아래에 실시간 로그 표시 ("" = 숨김)
    --done                                                    모든 단계 완료
"""
import argparse
import datetime
import http.server
import json
import os
import re
import subprocess
import threading
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))                  # 프로젝트 폴더
STATUS_PATH = os.path.join(ROOT, 'Verify', 'live', 'work_status.json')              # 단계 · 담당 · 로그 상태
PAGE_PATH = os.path.join(ROOT, 'tools', 'Work-Dashboard.html')                      # 화면
HOST, PORT = '127.0.0.1', 8765                                                      # 내 PC에서만 열림
POLL_SECONDS = 2.0                                                                  # 코드 변경 확인 간격
TAIL_BYTES = 262144                                                                 # 기록 · 로그 파일 끝에서 읽을 크기
LOG_LINES = 14                                                                      # 보여 줄 로그 줄 수
FEED_LIMIT = 40                                                                     # 최근 활동 최대 수
HISTORY_LIMIT = 1800                                                                # 변경량 기록 최대 수
SKIP_FILES = ('graphify-out', '요약.pdf', 'All_Code_Create.bat', 'resource.h')       # 작업과 상관없는 파일
SECRET_PATTERN = re.compile(r'(?i)(token|bearer|authorization|api[_-]?key)\S*\s*[:=]?\s*\S+')   # 화면에서 가릴 글자
state_lock = threading.Lock()                                                       # 아래 두 목록 보호
history, feed = [], []                                                              # 변경량 기록 · 최근 활동


def now_text() -> str:
    """지금 시각 (ISO)"""
    return datetime.datetime.now().isoformat(timespec='seconds')


def read_status() -> dict:
    """상태 파일 읽기 (없으면 빈 상태)"""
    try:
        with open(STATUS_PATH, encoding='utf-8') as handle: return json.load(handle)
    except (OSError, ValueError): return {'title': '진행 중인 작업 없음', 'steps': []}


def read_tail(path: str) -> list:
    """파일 끝부분 줄 목록 (없으면 빈 목록)"""
    try:
        with open(path, 'rb') as handle:
            size = handle.seek(0, os.SEEK_END); handle.seek(max(0, size - TAIL_BYTES))   # 끝에서 일부만
            data = handle.read()
    except OSError: return []
    try: text = data.decode('utf-8')                                               # UTF-8 먼저
    except UnicodeDecodeError:
        text = data.decode('utf-8', 'replace')                                     # 잘린 글자 허용
        if text.count('\ufffd') > 20: text = data.decode('cp949', 'replace')       # 한글 윈도우 로그
    return text.replace('\r\n', '\n').replace('\r', '\n').split('\n')


def git(*arguments) -> str:
    """읽기 전용 git 명령 (잠금 파일 없음)"""
    return subprocess.run(['git', '--no-optional-locks', '-c', 'core.quotepath=false', '-c', 'core.safecrlf=false', *arguments], cwd=ROOT, capture_output=True, text=True, encoding='utf-8', errors='replace').stdout


def read_changes() -> dict:
    """커밋 전 변경 → {파일: [더한 줄, 뺀 줄]}"""
    result = {}
    for line in git('diff', 'HEAD', '--numstat').splitlines():                     # 고친 파일
        parts = line.split('\t')
        if len(parts) == 3 and parts[0].isdigit() and not parts[2].startswith(SKIP_FILES): result[parts[2]] = [int(parts[0]), int(parts[1])]
    for name in git('ls-files', '--others', '--exclude-standard').splitlines():    # 새 파일
        if name.startswith(SKIP_FILES): continue
        try:
            with open(os.path.join(ROOT, name), 'rb') as handle: result[name] = [handle.read().count(b'\n'), 0]
        except OSError: continue
    return result


def describe_tool(name: str, data: dict) -> str:
    """담당의 도구 사용 → 짧은 한국어 설명"""
    target = os.path.basename(str(data.get('file_path') or data.get('path') or '').replace('\\', '/'))   # 파일 이름만
    command = str(data.get('command') or '')                                       # 명령
    if name == 'Read': return f'{target} 읽는 중'
    if name in ('Edit', 'Write'): return f'{target} 고치는 중'
    if name in ('Grep', 'Glob'): return '코드 찾는 중'
    if re.search(r'msbuild', command, re.I): return '빌드하는 중'
    if '--self-test' in command: return '자체 검사 돌리는 중'
    if 'graphify' in command: return '코드 지도 살펴보는 중'
    if data.get('description'): return SECRET_PATTERN.sub('…', str(data['description']))[:80]
    return '코드 확인하는 중' if name in ('Bash', 'PowerShell') else '정리하는 중'


def read_agent(agent: dict) -> dict:
    """담당 기록에서 마지막 동작 · 시각만 꺼냄 (내용은 내보내지 않음)"""
    path = agent.get('path') or ''
    result = {'name': agent.get('name', ''), 'role': agent.get('role', ''), 'since': agent.get('since', ''), 'activity': '시작하는 중', 'last': None, 'actions': 0}
    if not os.path.exists(path): return result
    result['last'] = os.path.getmtime(path)                                        # 마지막 움직임
    for line in read_tail(path):                                                   # 끝부분 줄마다
        if '"tool_use"' not in line or '"assistant"' not in line: continue         # 도구 사용 줄만
        try: content = (json.loads(line).get('message') or {}).get('content')
        except ValueError: continue                                                # 잘린 줄
        for item in content if isinstance(content, list) else []:
            if item.get('type') == 'tool_use': result['activity'] = describe_tool(str(item.get('name')), item.get('input') or {}); result['actions'] += 1
    return result


def watch() -> None:
    """코드 변경을 지켜보며 변경량 · 활동 기록"""
    previous = None
    while True:
        try:
            current = read_changes()
            with state_lock:
                total = sum(added + removed for added, removed in current.values())   # 전체 변경량
                if not history or history[-1][1] != total: history.append([time.time(), total])   # 바뀔 때만 기록
                del history[:-HISTORY_LIMIT]
                if previous is not None:
                    for name, counts in current.items():                           # 바뀐 파일마다
                        old = previous.get(name, [0, 0])
                        if counts != old: feed.insert(0, {'time': time.time(), 'file': name, 'added': counts[0] - old[0], 'removed': counts[1] - old[1]})
                    if previous and not current: feed.insert(0, {'time': time.time(), 'file': '커밋 완료', 'added': 0, 'removed': 0})
                del feed[FEED_LIMIT:]
            previous = current
        except OSError: pass                                                       # git을 잠깐 못 부르면 다음에 다시
        time.sleep(POLL_SECONDS)


def build_state() -> dict:
    """화면에 줄 상태 한 벌"""
    status = read_status()
    log = status.get('log') or {}
    lines = [SECRET_PATTERN.sub('…', line)[:220] for line in read_tail(log.get('path', '')) if line.strip()] if log.get('path') else []   # 로그 (토큰 모양 글자는 가림)
    with state_lock: points, events = list(history), list(feed)
    changes = read_changes()
    return {'now': time.time(), 'title': status.get('title', ''), 'started': status.get('started'), 'finished': status.get('finished'), 'steps': status.get('steps', []),
            'agents': [read_agent(agent) for agent in status.get('agents', [])], 'files': [{'name': name, 'added': counts[0], 'removed': counts[1]} for name, counts in changes.items()],
            'history': points, 'feed': events, 'log': {'title': log.get('title', ''), 'lines': lines[-LOG_LINES:], 'count': len(lines)} if log.get('path') else None}


class Handler(http.server.BaseHTTPRequestHandler):
    """화면(/)과 상태(/state) 두 주소만 응답"""
    def do_GET(self):
        if self.path.split('?')[0] == '/state': body, kind = json.dumps(build_state(), ensure_ascii=False).encode('utf-8'), 'application/json; charset=utf-8'
        elif self.path.split('?')[0] == '/':
            with open(PAGE_PATH, 'rb') as handle: body, kind = handle.read(), 'text/html; charset=utf-8'
        else: self.send_error(404); return
        self.send_response(200); self.send_header('Content-Type', kind); self.send_header('Cache-Control', 'no-store'); self.send_header('Content-Length', str(len(body))); self.end_headers()
        self.wfile.write(body)

    def log_message(self, *arguments): pass                                        # 요청 기록 끔


def update_status(options) -> None:
    """명령 인자로 상태 파일 갱신"""
    status = read_status()
    if options.title: status = {'title': options.title, 'started': now_text(), 'steps': [], 'agents': [], 'log': None}   # 새 작업
    if options.steps: status['steps'] = [{'name': name.strip(), 'state': 'pending'} for name in options.steps.split('|')]
    if options.step:                                                               # 단계 이동
        for index, step in enumerate(status['steps'], 1):
            state = 'done' if index < options.step else 'active' if index == options.step else 'pending'
            if state != 'pending' and not step.get('start'): step['start'] = now_text()
            if state == 'done' and not step.get('end'): step['end'] = now_text()
            if state != 'done': step.pop('end', None)
            step['state'] = state
    if options.agent is not None:                                                  # 담당 바꾸기 (같은 일을 계속하면 맡은 시각 유지)
        since = {(agent.get('name'), agent.get('role')): agent.get('since') for agent in status.get('agents', [])}
        agents = [dict(zip(('name', 'role', 'path'), item.split('|'))) for item in options.agent if item]
        status['agents'] = [dict(agent, since=since.get((agent.get('name'), agent.get('role'))) or now_text()) for agent in agents]
    if options.log is not None: status['log'] = dict(zip(('title', 'path'), options.log.split('|', 1))) if options.log else None
    if options.done:                                                               # 끝
        for step in status['steps']: step['state'] = 'done'; step.setdefault('end', now_text())
        status.update(agents=[], log=None, finished=now_text())
    os.makedirs(os.path.dirname(STATUS_PATH), exist_ok=True)
    with open(STATUS_PATH + '.tmp', 'w', encoding='utf-8') as handle: json.dump(status, handle, ensure_ascii=False, indent=1)
    os.replace(STATUS_PATH + '.tmp', STATUS_PATH)                                  # 읽는 중에도 깨지지 않게 바꿔치기
    print('상태 갱신')


def main() -> None:
    """인자가 있으면 상태 갱신, 없으면 서버"""
    parser = argparse.ArgumentParser()
    for name in ('--title', '--steps', '--log'): parser.add_argument(name)
    parser.add_argument('--agent', action='append'); parser.add_argument('--step', type=int); parser.add_argument('--done', action='store_true')
    options = parser.parse_args()
    if options.title or options.steps or options.step or options.agent is not None or options.log is not None or options.done: update_status(options); return
    threading.Thread(target=watch, daemon=True).start()                            # 변경 지켜보기
    print(f'http://{HOST}:{PORT}', flush=True)
    http.server.ThreadingHTTPServer((HOST, PORT), Handler).serve_forever()


if __name__ == '__main__':
    main()
