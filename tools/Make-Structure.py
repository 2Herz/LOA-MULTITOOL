# -*- coding: utf-8 -*-
"""멀티툴 구조 설명서(아티팩트) 데이터 만들기

소스(.ixx · .cpp · .vcxproj.filters)를 읽어 파일별 구조 데이터(data.json)를 만든다.
- 선언 · 정의에 달린 주석 → 기능 설명, 함수 본문 안 주석 → 구현 단계
- import · 이 파일을 쓰는 곳 · 파일 안 호출 관계 · 사용 기술(문법 · 라이브러리 · 디자인 패턴)
- 주석이 없는 항목은 이름을 단어로 풀어 "이름으로 추정" 설명을 붙임

사용법 (프로젝트 폴더에서)
    python tools/Make-Structure.py <출력 폴더>
출력 폴더에 data.json이 생긴다. 페이지는 tools/Structure-Page.html.
아티팩트를 갱신할 때는 페이지와 data.json을 같은 폴더에 두고 함께 게시한다 (data.json은 커밋하지 않음).
"""
import io, json, os, re, sys, glob, datetime

# ---------- 이름 → 설명 추정 (주석이 없는 항목) ----------

WORDS = {
    'text': '글자', 'title': '제목', 'label': '라벨', 'color': '색', 'style': '스타일', 'font': '글꼴', 'size': '크기', 'width': '너비', 'height': '높이',
    'rect': '영역', 'area': '영역', 'bounds': '범위', 'position': '위치', 'pos': '위치', 'x': 'X', 'y': 'Y', 'left': '왼쪽', 'right': '오른쪽', 'top': '위', 'bottom': '아래',
    'margin': '여백', 'padding': '안쪽 여백', 'gap': '간격', 'spacing': '간격', 'offset': '오프셋', 'radius': '반지름', 'scale': '배율', 'ratio': '비율', 'alpha': '투명도', 'opacity': '불투명도',
    'count': '개수', 'index': '위치(인덱스)', 'id': 'ID', 'key': '키', 'value': '값', 'values': '값 목록', 'name': '이름', 'names': '이름 목록', 'list': '목록', 'items': '항목 목록', 'item': '항목',
    'row': '행', 'rows': '행 목록', 'column': '열', 'columns': '열 목록', 'cell': '칸', 'cells': '칸 목록', 'grid': '표', 'table': '표', 'chart': '그래프', 'line': '줄', 'lines': '줄들',
    'button': '버튼', 'buttons': '버튼들', 'box': '상자', 'combo': '콤보', 'check': '체크', 'slider': '슬라이더', 'dialog': '대화상자', 'panel': '패널', 'view': '뷰', 'window': '창', 'tab': '탭', 'tabs': '탭들',
    'menu': '메뉴', 'icon': '아이콘', 'image': '이미지', 'frame': '프레임', 'pixel': '픽셀', 'pixels': '픽셀들', 'screen': '화면', 'overlay': '오버레이', 'tooltip': '툴팁', 'toast': '토스트 알림',
    'is': '', 'has': '', 'can': '', 'should': '', 'on': '', 'get': '', 'set': '',
    'enabled': '켜짐', 'visible': '보임', 'hovered': '마우스 올림', 'pressed': '눌림', 'focused': '포커스', 'selected': '선택됨', 'checked': '체크됨', 'busy': '작업 중', 'open': '열림', 'closed': '닫힘',
    'dirty': '변경됨', 'loaded': '불러옴', 'loading': '불러오는 중', 'ready': '준비됨', 'valid': '유효', 'active': '활성', 'expanded': '펼침', 'dragging': '끄는 중', 'editing': '편집 중', 'hidden': '숨김',
    'price': '가격', 'prices': '가격들', 'quote': '시세', 'quotes': '시세들', 'market': '거래소', 'auction': '경매장', 'gem': '보석', 'gems': '보석들', 'engraving': '각인서', 'accessory': '악세서리',
    'book': '책', 'refine': '재련', 'combat': '전투', 'power': '전투력', 'damage': '피해', 'boss': '보스', 'health': '체력', 'buff': '버프', 'buffs': '버프들', 'paradise': '낙원력', 'character': '캐릭터',
    'roster': '원정대', 'class': '직업', 'level': '레벨', 'item_level': '아이템 레벨', 'stat': '스탯', 'stats': '스탯들', 'option': '옵션', 'options': '옵션들', 'tier': '티어', 'grade': '등급', 'quality': '품질',
    'api': 'API', 'url': '주소', 'request': '요청', 'response': '응답', 'server': '서버', 'config': '설정', 'settings': '설정', 'setting': '설정', 'version': '버전', 'notice': '공지', 'message': '메시지',
    'file': '파일', 'path': '경로', 'folder': '폴더', 'directory': '폴더', 'data': '데이터', 'json': 'JSON', 'repository': '저장소', 'store': '저장소', 'cache': '캐시', 'history': '기록', 'log': '로그',
    'time': '시간', 'timer': '타이머', 'interval': '간격', 'seconds': '초', 'second': '초', 'minutes': '분', 'ms': '밀리초', 'delay': '지연', 'elapsed': '지난 시간', 'date': '날짜', 'week': '주', 'day': '일',
    'start': '시작', 'end': '끝', 'begin': '시작', 'min': '최소', 'max': '최대', 'minimum': '최소', 'maximum': '최대', 'default': '기본', 'current': '현재', 'last': '마지막', 'next': '다음', 'previous': '이전', 'prev': '이전',
    'first': '첫', 'total': '합계', 'sum': '합', 'average': '평균', 'step': '단계', 'steps': '단계들', 'state': '상태', 'status': '상태', 'mode': '모드', 'kind': '종류', 'type': '형식',
    'callback': '콜백', 'handler': '처리기', 'event': '이벤트', 'input': '입력', 'mouse': '마우스', 'keyboard': '키보드', 'scroll': '스크롤', 'click': '클릭', 'drag': '끌기', 'hover': '마우스 올림', 'focus': '포커스',
    'renderer': '렌더러', 'render': '그리기', 'draw': '그리기', 'brush': '브러시', 'device': '장치', 'context': '문맥', 'swap': '스왑', 'chain': '체인', 'texture': '텍스처', 'bitmap': '비트맵', 'format': '형식',
    'thread': '스레드', 'task': '작업', 'mutex': '잠금', 'lock': '잠금', 'token': '토큰', 'stop': '중단', 'pending': '대기 중', 'result': '결과', 'results': '결과들', 'error': '오류', 'exception': '예외',
    'manager': '매니저', 'service': '서비스', 'detector': '인식기', 'tracker': '추적기', 'parser': '해석기', 'calculator': '계산기', 'simulator': '시뮬레이터', 'finder': '검색기', 'search': '검색', 'query': '검색 조건',
    'page': '페이지', 'pages': '페이지들', 'sort': '정렬', 'filter': '필터', 'selection': '선택', 'cursor': '커서', 'caret': '입력 커서', 'scroll_offset': '스크롤 위치', 'refresh': '새로 고침', 'auto': '자동',
    'sync': '동기화', 'update': '갱신', 'reset': '초기화', 'save': '저장', 'load': '불러오기', 'notify': '알림', 'notifier': '알림기', 'alarm': '알람', 'target': '목표', 'goal': '목표', 'cost': '비용', 'gold': '골드',
    'material': '재료', 'materials': '재료들', 'count_': '개수', 'chance': '확률', 'probability': '확률', 'rate': '비율', 'bonus': '보너스', 'factor': '배율', 'coefficient': '계수', 'weight': '가중치',
    'ocr': 'OCR', 'template': '템플릿', 'templates': '템플릿들', 'mask': '마스크', 'glyph': '글자 모양', 'digit': '숫자', 'digits': '숫자들', 'nameplate': '이름표', 'shape': '모양', 'shapes': '모양들',
    'transfer': '이관', 'stone': '스톤', 'bracelet': '팔찌', 'avatar': '아바타', 'card': '카드', 'cards': '카드들', 'skill': '스킬', 'gauge': '게이지', 'bar': '막대', 'percent': '퍼센트', 'unit': '단위',
    'dpi': 'DPI', 'tray': '트레이', 'modal': '모달', 'header': '머리글', 'footer': '바닥글', 'content': '내용', 'body': '본문', 'summary': '요약', 'detail': '상세', 'details': '상세', 'note': '메모', 'hint': '힌트',
    'up': '뗌', 'down': '누름', 'submit': '제출', 'move': '이동', 'season': '시즌', 'timeout': '제한 시간', 'prefix': '접두사', 'suffix': '접미사', 'retry': '재시도',
    'hex': '16진수', 'dashed': '점선', 'uniform': '균일', 'states': '상태들', 'confirm': '확인', 'cancel': '취소', 'qty': '수량', 'col': '열', 'yesterday': '어제', 'today': '오늘',
    'period': '기간', 'bid': '입찰', 'hit': '클릭 판정', 'buy': '구매', 'sell': '판매', 'lowest': '최저', 'highest': '최고', 'change': '변화', 'changed': '바뀜', 'delta': '변화량',
    'destiny': '운명', 'guardian': '수호', 'fragment': '파편', 'shard': '파편', 'leap': '돌파', 'fusion': '융화', 'abidos': '아비도스', 'honor': '명예', 'breath': '숨결',
    'tooltip_': '툴팁', 'shadow': '그림자', 'border': '테두리', 'outline': '외곽선', 'fill': '채우기', 'background': '배경', 'back': '배경', 'fore': '전경', 'accent': '강조색',
    'chevron': '꺾쇠', 'arrow': '화살표', 'dot': '점', 'icon_': '아이콘', 'badge': '배지', 'pill': '알약 모양', 'corner': '모서리', 'round': '둥근', 'rounded': '둥근', 'thickness': '두께',
    'small': '작은', 'large': '큰', 'big': '큰', 'bold': '굵은', 'normal': '보통', 'muted': '흐린', 'dim': '흐린', 'bright': '밝은', 'dark': '어두운', 'light': '밝은',
    'warning': '경고', 'success': '성공', 'info': '정보', 'fail': '실패', 'failed': '실패', 'ok': '확인', 'yes': '예', 'no': '아니오', 'unit_': '단위', 'won': '원', 'percent_': '퍼센트',
    'recorded': '기록됨', 'unrecorded': '기록 안 됨', 'score': '점수', 'scores': '점수들', 'record': '기록', 'records': '기록들', 'weekly': '주간', 'daily': '일일', 'raid': '레이드',
    'width_': '너비', 'text_': '글자', 'count__': '개수', 'unlock': '잠금 해제', 'locked': '잠김', 'pick': '고르기', 'choose': '고르기', 'apply': '적용', 'edit': '편집', 'editor': '편집기',
    'placeholder': '안내 글자', 'empty': '빈 상태', 'none': '없음', 'all': '전체', 'week_': '주', 'sample': '샘플', 'samples': '샘플들', 'test': '검사', 'expected': '기대값', 'actual': '실제값',
}

def split_words(name):
    n = re.sub(r'^m_', '', name)
    if '_' in n and n.upper() == n:
        parts = n.lower().split('_')
    else:
        parts = re.sub(r'([a-z0-9])([A-Z])', r'\1 \2', re.sub(r'([A-Z]+)([A-Z][a-z])', r'\1 \2', n)).replace('_', ' ').lower().split()
    return [p for p in parts if p]

def to_korean(name):
    words = split_words(name)
    out = []
    for w in words:
        k = WORDS.get(w)
        if k is None:
            out.append(w)
        elif k:
            out.append(k)
    return ' '.join(out).strip()

def guess(item):
    name = item['name']
    kind = item['kind']
    typ = item.get('type', '') or ''
    words = split_words(name)
    phrase = to_korean(name)
    if kind in ('member', 'var'):
        if 'std::function' in typ:
            return (phrase + ' 콜백 (이벤트가 생기면 부를 함수)').strip()
        if words and words[0] in ('is', 'has', 'can', 'should') or typ.strip() == 'bool':
            return (phrase + ' 여부').strip()
        if 'unique_ptr' in typ or 'shared_ptr' in typ:
            return (phrase + ' (소유한 객체)').strip()
        if typ.endswith('&') or typ.endswith('*'):
            return (phrase + ' (빌려 쓰는 참조)').strip()
        if 'vector' in typ or 'array' in typ or 'map' in typ or 'deque' in typ:
            return (phrase + ' 목록').strip()
        if 'optional' in typ:
            return (phrase + ' (없을 수 있음)').strip()
        return phrase
    if kind == 'const':
        return phrase + (' (값 ' + item['value'] + ')' if item.get('value') and len(item['value']) <= 40 else '')
    if kind == 'enum':
        return phrase
    if kind == 'type':
        return (phrase + ' ' + {'class': '클래스', 'struct': '구조체', 'using': '형식 별칭'}.get(item.get('typeKind', ''), '열거형' if 'enum' in item.get('typeKind', '') else '형식')).strip()
    if kind == 'func':
        n = name
        owner_short = (item.get('owner') or '').split('::')[-1]
        if n == owner_short:
            return '생성자: 멤버를 초기화함'
        if n.startswith('~'):
            return '소멸자: 가진 자원을 정리함'
        verbs = [('Get', '을(를) 돌려줌'), ('Set', '을(를) 바꿈'), ('Is', ' 여부를 확인'), ('Has', '이(가) 있는지 확인'), ('Can', ' 가능 여부'),
                 ('On', ' 이벤트 처리'), ('Render', ' 그리기'), ('Draw', ' 그리기'), ('Update', ' 갱신'), ('Load', ' 불러오기'), ('Save', ' 저장'),
                 ('Parse', ' 해석'), ('Find', ' 찾기'), ('Make', ' 만들기'), ('Create', ' 만들기'), ('Build', ' 구성'), ('Reset', ' 초기화'),
                 ('Clear', ' 비우기'), ('Apply', ' 적용'), ('Layout', ' 배치 계산'), ('To', '(으)로 변환'), ('Format', ' 글자 만들기'), ('Detect', ' 인식'),
                 ('Read', ' 읽기'), ('Write', ' 쓰기'), ('Start', ' 시작'), ('Stop', ' 중지'), ('Handle', ' 처리'), ('Refresh', ' 새로 고침'), ('Add', ' 추가'),
                 ('Remove', ' 제거'), ('Select', ' 선택'), ('Show', ' 보여 주기'), ('Hide', ' 숨기기'), ('Open', ' 열기'), ('Close', ' 닫기'), ('Measure', ' 크기 재기'),
                 ('Sync', ' 동기화'), ('Restore', ' 되돌리기'), ('Suspend', ' 잠시 내려놓기'), ('Request', ' 요청'), ('Fetch', ' 받아 오기'), ('Compute', ' 계산'),
                 ('Calculate', ' 계산'), ('Initialize', '초기화'), ('Shutdown', '정리 · 종료'), ('Run', '실행'), ('Feed', ' 넣기'), ('Take', ' 꺼내기'), ('Push', ' 넣기'), ('Pop', ' 빼기')]
        for v, tail in verbs:
            if n.startswith(v) and (len(n) == len(v) or n[len(v)].isupper()):
                rest = to_korean(n[len(v):])
                return (rest + tail).strip() if rest else tail.strip()
        return phrase
    return phrase


ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))   # 프로젝트 폴더 (tools의 상위)
OUT_DIR = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'x64', 'Structure')   # 출력 폴더
os.makedirs(OUT_DIR, exist_ok=True)
OUT = os.path.join(OUT_DIR, 'data.json')
BS = chr(92)

def read(path):
    with io.open(path, encoding='utf-8-sig', errors='replace') as f:
        return f.read().replace('\r\n', '\n').split('\n')

STR_RE = re.compile(r'(L|u8|u|U)?"(?:[^"\\\n]|\\.)*"|(L|u8|u|U)?\'(?:[^\'\\\n]|\\.)+\'')
RAW_RE = re.compile(r'(L|u8)?R"\((.*?)\)"')

def split_comment(line):
    # 문자열 밖의 // 위치로 코드와 주석을 나눔
    masked = RAW_RE.sub(lambda m: 'S' * len(m.group(0)), line)
    masked = STR_RE.sub(lambda m: 'S' * len(m.group(0)), masked)
    idx = masked.find('//')
    if idx < 0:
        return line, masked, ''
    return line[:idx], masked[:idx], line[idx + 2:].strip()

def clean_comment(text):
    return text.strip().strip('/').strip()

SECTION_RE = re.compile(r'^=+\s*(.*?)\s*=+$')
SCOPE_RE = re.compile(r'^(?:export\s+)?(?:template\s*<.*>\s*)?(namespace|class|struct|enum\s+class|enum\s+struct|enum|union)\b\s*([\w:]*)')
ACCESS_RE = re.compile(r'^(public|private|protected)\s*:$')

FUNC_TAIL_RE = re.compile(r'\)\s*((const|noexcept|override|final|mutable|volatile|&|&&)\b\s*|noexcept\s*\(.*?\)\s*|->\s*[^{]+)*$')
INIT_LIST_RE = re.compile(r'\)\s*(const\s*)?(noexcept\s*)?:\s*\S')

def looks_func(head):
    if FUNC_TAIL_RE.search(head):
        return True
    # 생성자 초기화 목록: 본문 { 바로 앞이 ) 또는 } 일 때만 (": m_a{ 1 }" 중간 조각은 아님)
    return bool(INIT_LIST_RE.search(head)) and head.rstrip()[-1:] in (')', '}')

def norm_ws(s):
    return re.sub(r'\s+', ' ', s).strip()

def func_name(before_paren):
    m = re.search(r'(operator\s*(?:\(\)|[^\s(]+)|~?[\w]+(?:::~?[\w]+)*)\s*$', before_paren)
    return m.group(1) if m else None

class Parser:
    def __init__(self, lines, is_ixx):
        self.lines = lines
        self.is_ixx = is_ixx
        self.items = []        # 선언 · 정의 목록
        self.header = []       # 파일 머리 설명 주석
        self.imports = []
        self.module = ''

    def scope_owner(self, stack):
        names = [s['name'] for s in stack if s['kind'] in ('class', 'struct', 'union') and s['name']]
        return '::'.join(names)

    def run(self):
        stack = []                 # 열린 범위 (namespace / class / struct / enum)
        pending = []               # 바로 위 주석 줄들
        section = ''               # ===== 구역 =====
        stmt = ''; stmt_masked = ''; stmt_comments = []; stmt_line = 0
        body = None                # 함수 본문을 읽는 중이면 그 정보
        seen_code = False
        template_prefix = ''
        for no, raw in enumerate(self.lines, 1):
            code, masked, comment = split_comment(raw)
            # ----- 함수 본문 안 -----
            if body is not None:
                for ch in masked:
                    if ch == '{': body['depth'] += 1
                    elif ch == '}': body['depth'] -= 1
                c = clean_comment(comment)
                if c:
                    sm = SECTION_RE.match(c)
                    body['steps'].append(sm.group(1) if sm else c)
                body['text'].append(masked)
                if body['depth'] <= 0:
                    body['item']['endLine'] = no
                    body['item']['impl'] = body['steps']
                    body['item']['bodyText'] = '\n'.join(body['text'])
                    body = None
                continue
            stripped = masked.strip()
            if not stripped and not stmt:
                c = clean_comment(comment)
                if c:
                    sm = SECTION_RE.match(c)
                    if sm:
                        section = sm.group(1); pending = []
                    else:
                        pending.append(c)
                    if not seen_code or (not stack and not self.items):
                        if not any(s['kind'] in ('class', 'struct') for s in stack):
                            self.header_candidate = True
                elif not comment:
                    if not seen_code and pending:
                        self.header.extend(pending); pending = []
                    pending = [] if seen_code else pending
                continue
            # 머리 주석: 첫 범위가 열리기 전의 주석
            if stripped.startswith('export module') or stripped.startswith('module ') or stripped.startswith('module;'):
                self.module = norm_ws(re.sub(r'^(export\s+)?module\s*', '', stripped).rstrip(';'))
                if comment: self.module_comment = clean_comment(comment)
                continue
            if stripped.startswith('import ') or stripped.startswith('export import '):
                name = norm_ws(re.sub(r'^(export\s+)?import\s*', '', stripped).rstrip(';'))
                self.imports.append({'name': name, 'note': clean_comment(comment)})
                if pending and not stack:
                    self.header.extend(pending); pending = []
                continue
            if stripped.startswith('#'):
                continue
            if not stack and pending and not seen_code:
                self.header.extend(pending); pending = []
            seen_code = True
            # 접근 지정자
            am = ACCESS_RE.match(stripped)
            if am and not stmt:
                if stack: stack[-1]['access'] = am.group(1)
                pending = []
                continue
            if not stmt:
                stmt_line = no
            stmt += ' ' + code.strip(); stmt_masked += ' ' + stripped
            if comment:
                c = clean_comment(comment)
                if c and not SECTION_RE.match(c): stmt_comments.append(c)
            sm_ = stmt_masked.strip()
            # 닫는 중괄호 (범위 끝)
            if re.fullmatch(r'\}\s*;?', sm_):
                if stack: stack.pop()
                stmt = ''; stmt_masked = ''; stmt_comments = []; pending = []
                continue
            # 열거형 안: NAME, // 설명
            if stack and stack[-1]['kind'].startswith('enum'):
                parts = [p for p in re.split(r',', re.sub(r'\}.*$', '', sm_)) if p.strip()]
                for p in parts:
                    nm = re.match(r'\s*(\w+)\s*(=\s*(.+))?', p)
                    if nm:
                        self.items.append({'kind': 'enum', 'name': nm.group(1), 'owner': stack[-1]['name'], 'value': (nm.group(3) or '').strip(),
                                           'desc': ' '.join(pending + stmt_comments), 'line': stmt_line, 'section': section})
                closed = '}' in sm_
                stmt = ''; stmt_masked = ''; stmt_comments = []; pending = []
                if closed and stack: stack.pop()
                continue
            depth_paren = sm_.count('(') - sm_.count(')')
            depth_brace = sm_.count('{') - sm_.count('}')
            if depth_paren > 0:
                continue
            if re.match(r'^(export\s+)?template\s*<', sm_) and not re.search(r'>\s*\S', re.sub(r'^(export\s+)?template\s*<[^>]*>', 'T>', sm_)):
                # template <typename T> 줄만 있으면 다음 줄과 합침
                continue
            # 범위 시작 / 함수 본문 시작 판단
            if depth_brace > 0:
                # 아직 닫히지 않은 첫 { 위치
                d = 0; pos = -1
                for i, ch in enumerate(sm_):
                    if ch == '{':
                        if d == 0: pos = i
                        d += 1
                    elif ch == '}':
                        d -= 1
                head = sm_[:pos].strip() if pos >= 0 else sm_
                scm = SCOPE_RE.match(re.sub(r'^\s*\[\[.*?\]\]\s*', '', head))
                is_func = looks_func(head)
                if scm and not is_func:
                    kind = scm.group(1).replace('  ', ' ')
                    name = scm.group(2)
                    base = ''
                    bm = re.search(r':\s*(.+)$', head[scm.end():]) if kind != 'namespace' else None
                    if bm: base = norm_ws(bm.group(1))
                    doc = ' '.join(pending + stmt_comments)
                    st = {'kind': 'enum' if kind.startswith('enum') else kind, 'name': name, 'access': 'private' if kind == 'class' else 'public'}
                    stack.append(st)
                    if kind != 'namespace':
                        self.items.append({'kind': 'type', 'typeKind': kind, 'name': name, 'owner': self.scope_owner(stack[:-1]), 'base': base,
                                           'desc': doc, 'line': stmt_line, 'section': section})
                    elif kind == 'namespace' and not name and doc:
                        st['doc'] = doc
                    stmt = ''; stmt_masked = ''; stmt_comments = []; pending = []
                    # 한 줄 안에서 이미 닫힌 경우는 없음 (depth_brace > 0)
                    continue
                if is_func:
                    item = self.make_func(head, stack, pending, stmt_comments, stmt_line, section, has_body=True, raw=stmt)
                    remaining = sm_[pos:]
                    dd = remaining.count('{') - remaining.count('}')
                    body = {'depth': dd, 'steps': [], 'item': item, 'text': [remaining]}
                    stmt = ''; stmt_masked = ''; stmt_comments = []; pending = []
                    continue
                # 여러 줄 초기화 → 계속 모음
                continue
            if sm_.endswith('}') and not SCOPE_RE.match(sm_):
                d = 0; start = -1
                for i in range(len(sm_) - 1, -1, -1):
                    ch = sm_[i]
                    if ch == '}': d += 1
                    elif ch == '{':
                        d -= 1
                        if d == 0: start = i; break
                head = sm_[:start].strip() if start > 0 else ''
                if head and looks_func(head):
                    item = self.make_func(head, stack, pending, stmt_comments[:1], stmt_line, section, has_body=True, raw=stmt)
                    item['impl'] = stmt_comments[1:]
                    item['bodyText'] = sm_[start:]
                    item['endLine'] = no
                    stmt = ''; stmt_masked = ''; stmt_comments = []; pending = []
                    continue
            if sm_.endswith(';') or sm_.endswith('};'):
                self.classify(stmt.strip(), sm_, stack, pending, stmt_comments, stmt_line, section)
                stmt = ''; stmt_masked = ''; stmt_comments = []; pending = []
                continue
            # 다음 줄에 { 가 오는 범위 머리 · 함수 머리 → 계속 모음
            continue
        return self

    def make_func(self, head, stack, pending, comments, line, section, has_body, raw=''):
        h = re.sub(r'\[\[[^\]]*\]\]', '', head).strip()
        h = re.sub(r'^(export\s+)', '', h)
        # 생성자 초기화 목록은 시그니처에서 뺌
        d = 0; cut = len(h)
        for i, ch in enumerate(h):
            if ch == '(': d += 1
            elif ch == ')':
                d -= 1
                if d == 0:
                    rest = h[i + 1:]
                    m = re.match(r'\s*(const\s*)?(noexcept\s*)?:\s*\S', rest)
                    if m and not rest.strip().startswith('::'):
                        cut = i + 1 + rest.index(':')
                        break
        sig = norm_ws(h[:cut])
        before = sig[:sig.index('(')] if '(' in sig else sig
        name = func_name(before) or before.split()[-1] if before.split() else '?'
        owner = self.scope_owner(stack)
        if '::' in name:
            parts = name.split('::')
            owner = '::'.join(parts[:-1]); name = parts[-1]
        anon = any(s['kind'] == 'namespace' and not s['name'] for s in stack)
        access = stack[-1].get('access', '') if stack and stack[-1]['kind'] in ('class', 'struct') else ''
        flags = []
        for kw in ('virtual', 'static', 'constexpr', 'consteval', 'inline', 'explicit', 'friend'):
            if re.search(r'\b' + kw + r'\b', before): flags.append(kw)
        tail = sig[sig.rfind(')'):] if ')' in sig else ''
        for kw in ('const', 'noexcept', 'override', 'final'):
            if re.search(r'\b' + kw + r'\b', tail): flags.append(kw)
        if '= 0' in sig: flags.append('pure')
        if '= delete' in raw: flags.append('delete')
        if '= default' in raw: flags.append('default')
        if '[[nodiscard]]' in head: flags.append('nodiscard')
        item = {'kind': 'func', 'name': name, 'owner': owner, 'sig': re.sub(r'\s*=\s*(0|delete|default)\s*$', '', sig),
                'desc': ' '.join(pending + comments), 'line': line, 'section': section, 'access': access,
                'flags': flags, 'anon': anon, 'hasBody': has_body}
        self.items.append(item)
        return item

    def classify(self, text, masked, stack, pending, comments, line, section):
        t = re.sub(r'\[\[[^\]]*\]\]', '', masked).strip()
        t = re.sub(r'^export\s+', '', t)
        if t.startswith(('using ', 'typedef ')):
            m = re.match(r'(?:using|typedef)\s+(\w+)\s*=?\s*(.*);', t)
            self.items.append({'kind': 'type', 'typeKind': 'using', 'name': m.group(1) if m else t, 'owner': self.scope_owner(stack), 'base': norm_ws(m.group(2)) if m else '',
                               'desc': ' '.join(pending + comments), 'line': line, 'section': section})
            return
        if t.startswith(('friend ', 'static_assert', 'return', 'namespace ')):
            return
        scm = SCOPE_RE.match(t)
        if scm and t.count('{') == 0:
            return   # 앞 선언 (class X;)
        # 함수 선언인지: 첫 ( 앞에 { 또는 = 가 없으면 함수
        p = t.find('(')
        b = min([i for i in (t.find('{'), t.find('=')) if i >= 0] or [len(t)])
        angle = t[:p].count('<') - t[:p].count('>') if p >= 0 else 0
        if p >= 0 and p < b and angle <= 0 and func_name(t[:p]):
            self.make_func(text.rstrip(';'), stack, pending, comments, line, section, has_body=False, raw=t)
            return
        # 변수 · 상수
        decl = t.rstrip(';').strip()
        m = re.match(r'^(.*?)([\w]+)\s*(\[[^\]]*\])?\s*(\{.*\}|=\s*.*)?$', decl)
        if not m:
            return
        typ = norm_ws(m.group(1)); name = m.group(2); init = (m.group(4) or '').strip()
        if init.startswith('='): init = init[1:].strip()
        if init.startswith('{') and init.endswith('}'): init = init[1:-1].strip()
        if not typ or typ in ('return', 'delete', 'case', 'goto'):
            return
        is_const = bool(re.search(r'\b(constexpr|consteval|constinit)\b', typ)) or bool(re.match(r'^(static\s+|inline\s+)*const\b', typ))
        owner = self.scope_owner(stack)
        anon = any(s['kind'] == 'namespace' and not s['name'] for s in stack)
        kind = 'const' if is_const else ('member' if owner else 'var')
        rawtext = norm_ws(text.rstrip(';'))
        val = init
        # 원문의 초기값 (문자열 포함)
        mi = re.search(re.escape(name) + r'\s*(\[[^\]]*\])?\s*(\{.*\}|=\s*.*)$', rawtext)
        if mi:
            v = mi.group(2).strip()
            if v.startswith('='): v = v[1:].strip()
            if v.startswith('{') and v.endswith('}'): v = v[1:-1].strip()
            val = v
        self.items.append({'kind': kind, 'name': name, 'type': re.sub(r'\b(static|inline|constexpr|constinit|mutable)\b\s*', '', typ).strip() or typ, 'value': val[:160],
                           'owner': owner, 'desc': ' '.join(pending + comments), 'line': line, 'section': section, 'anon': anon,
                           'access': stack[-1].get('access', '') if stack and stack[-1]['kind'] in ('class', 'struct') else '',
                           'static': 'static' in typ})

# ---------- 기술 탐지 ----------
TECH = [
    # (분류, 이름, 정규식, 설명)
    ('문법', 'C++23 모듈', r'^\s*(export\s+)?module\b', '.ixx 인터페이스 + .cpp 구현으로 나눈 모듈 (헤더 대신 import)'),
    ('문법', 'import std', r'\bimport\s+std\s*;', '표준 라이브러리를 모듈 하나로 가져옴 (C++23)'),
    ('문법', 'std::print / println', r'std::print(ln)?\b', 'C++23 서식 출력'),
    ('문법', 'std::format', r'std::format\b', '형식 문자열로 글자 만들기 (C++20)'),
    ('문법', 'std::expected', r'std::expected\b', '값 또는 오류를 돌려주는 C++23 형식'),
    ('문법', 'std::optional', r'std::optional\b|std::nullopt', '값이 없을 수 있음을 형식으로 표현'),
    ('문법', 'std::variant', r'std::variant\b|std::visit\b', '여러 형식 중 하나를 담는 합 형식'),
    ('문법', 'std::span', r'std::span\b', '연속 메모리를 복사 없이 가리키는 뷰'),
    ('문법', 'string_view', r'std::(w)?string_view\b', '문자열을 복사 없이 넘기는 뷰'),
    ('문법', 'ranges · views', r'std::ranges::|std::views::|\|\s*std::views', 'C++20 범위 알고리즘 · 지연 뷰'),
    ('문법', 'std::ranges::to', r'std::ranges::to\b', '범위를 컨테이너로 바로 모으기 (C++23)'),
    ('문법', 'concepts · requires', r'\brequires\b|\bconcept\b', '템플릿 인자 제약 (C++20)'),
    ('문법', 'constexpr 상수', r'\bconstexpr\b', '컴파일 시간 상수 (매직 넘버 대신 이름 붙인 값)'),
    ('문법', 'consteval', r'\bconsteval\b', '반드시 컴파일 시간에 계산하는 함수'),
    ('문법', '람다', r'\[[&=]?(this|&|=|[\w&, ]*)\]\s*\(', '이름 없는 함수 객체 (콜백 · 알고리즘 조건)'),
    ('문법', '구조적 바인딩', r'\bauto\s*&{0,2}\s*\[', 'auto [a, b] = … 로 묶음 풀기'),
    ('문법', '[[nodiscard]]', r'\[\[nodiscard', '반환값을 버리면 경고'),
    ('문법', '[[maybe_unused]]', r'\[\[maybe_unused', '쓰지 않는 인자 경고 끄기'),
    ('문법', 'noexcept', r'\bnoexcept\b', '예외를 던지지 않음을 표시'),
    ('문법', 'enum class', r'\benum\s+class\b', '범위가 있는 강한 형식 열거형'),
    ('문법', '템플릿', r'\btemplate\s*<', '형식에 독립적인 일반화 코드'),
    ('문법', '이동 의미론', r'std::move\b|&&\s*\w+\s*[,)]', '복사 대신 이동으로 자원 넘기기'),
    ('문법', '지정 초기화', r'\{\s*\.\w+\s*=', '.멤버 = 값 형태의 집합체 초기화 (C++20)'),
    ('문법', 'std::chrono', r'std::chrono::', '시간 · 기간 형식'),
    ('문법', 'std::filesystem', r'std::filesystem::', '파일 · 폴더 경로 다루기'),
    ('문법', 'std::to_underlying', r'std::to_underlying\b', '열거형 → 정수 (C++23)'),
    ('문법', 'std::bit_cast', r'std::bit_cast\b', '비트 그대로 형식 바꾸기 (C++20)'),
    ('문법', 'deducing this', r'\bthis\s+auto\b|\(this\s+\w', '명시적 객체 매개변수 (C++23)'),
    ('문법', 'std::unreachable', r'std::unreachable\b', '도달할 수 없는 경로 표시 (C++23)'),
    ('문법', '예외 처리', r'\btry\b\s*\{|\bcatch\s*\(|\bthrow\b', 'try · catch · throw로 오류 전파'),
    ('문법', '코루틴', r'\bco_await\b|\bco_return\b', 'C++20 코루틴 (비동기 대기)'),
    ('메모리', 'unique_ptr', r'std::unique_ptr\b|std::make_unique\b', '단독 소유 스마트 포인터'),
    ('메모리', 'shared_ptr', r'std::shared_ptr\b|std::make_shared\b|std::weak_ptr\b', '공유 소유 스마트 포인터'),
    ('메모리', 'ComPtr / com_ptr', r'ComPtr<|winrt::com_ptr', 'COM 객체를 RAII로 관리'),
    ('메모리', 'RAII 정리', r'~\w+\s*\(\s*\)', '소멸자에서 자원을 자동 정리'),
    ('스레드', 'std::jthread', r'std::jthread\b', '종료 시 자동 join하는 스레드 (C++20)'),
    ('스레드', 'stop_token', r'std::stop_token\b|std::stop_source\b|stop_requested', '협조적 스레드 중단'),
    ('스레드', 'std::thread', r'std::thread\b', '작업 스레드'),
    ('스레드', 'mutex · lock', r'std::(shared_)?mutex\b|std::(scoped|unique|lock)_(lock|guard)\b|std::shared_lock\b', '공유 상태를 잠금으로 보호'),
    ('스레드', 'atomic', r'std::atomic\b|std::atomic_', '잠금 없는 원자 변수'),
    ('스레드', 'condition_variable', r'std::condition_variable', '조건이 될 때까지 대기 · 깨우기'),
    ('스레드', 'future · async', r'std::future\b|std::async\b|std::promise\b', '비동기 작업 결과'),
    ('라이브러리', 'Win32 API', r'\bHWND\b|\bWPARAM\b|\bLPARAM\b|::SendMessage|CreateWindow|DefWindowProc|GetWindowRect|::MessageBox', '창 · 메시지 · 시스템 호출'),
    ('라이브러리', 'nlohmann/json', r'#include\s*<nlohmann/|nlohmann::', 'JSON 해석 · 출력 (v3.12.0 단일 헤더, ordered_json으로 키 순서 유지, ThirdParty/nlohmann)'),
    ('라이브러리', 'Direct3D 11',r'ID3D11|D3D11_|D3D11Create', 'GPU 렌더링 장치 · 스왑 체인'),
    ('라이브러리', 'Direct2D', r'ID2D1|D2D1_|D2D1::', '2D 도형 · 이미지 그리기'),
    ('라이브러리', 'DirectWrite', r'IDWrite|DWRITE_', '글꼴 · 글자 배치'),
    ('라이브러리', 'DXGI', r'IDXGI|DXGI_', '스왑 체인 · 어댑터 · 표면'),
    ('라이브러리', 'WIC', r'IWICImaging|IWIC|GUID_WIC', '이미지 파일 읽기 · 쓰기 (Windows Imaging Component)'),
    ('라이브러리', 'C++/WinRT', r'winrt::', 'WinRT API를 C++로 호출'),
    ('라이브러리', 'Windows.Graphics.Capture', r'Graphics::Capture|GraphicsCapture|Direct3D11CaptureFramePool', '게임 창 화면 캡처 (WGC)'),
    ('라이브러리', 'Windows.Media.Ocr', r'Media::Ocr|OcrEngine', '윈도우 내장 글자 인식'),
    ('라이브러리', 'WinHTTP', r'WinHttp|HINTERNET', 'HTTP 요청 (로스트아크 Open API · Gist)'),
    ('라이브러리', 'DPAPI', r'CryptProtectData|CryptUnprotectData|DATA_BLOB', 'API 키 암호화 저장 (사용자 계정 기준)'),
    ('라이브러리', 'Shell 알림 영역', r'Shell_NotifyIcon|NOTIFYICONDATA', '트레이 아이콘 · 풍선 알림'),
    ('라이브러리', 'DWM', r'Dwm\w+\(', '창 테두리 · 다크 모드 · 합성 효과'),
    ('라이브러리', 'ShellExecute', r'ShellExecute', '브라우저 · 파일 열기'),
    ('라이브러리', '크래시 덤프', r'MiniDumpWriteDump|SetUnhandledExceptionFilter', '예기치 않은 종료 시 덤프 기록'),
    ('라이브러리', 'JSON (자체 파서)', r'JSONValue|JSON_Value|JSONObject|ParseJSON', '자체 JSON 값 · 파서'),
]
PATTERNS = [
    ('싱글톤 (CRTP)', r'Singleton<\w+>', '프로그램에 하나만 있는 매니저 (GetInstance, 함수 안 static)'),
    ('인터페이스 · 추상 클래스', r'virtual[^;{]*=\s*0\s*;', '순수 가상 함수로 계약만 정의하고 구현은 다른 모듈이 맡음'),
    ('구현체 (인터페이스 상속)', r'(class|struct)\s+\w+\s+(final\s*)?:\s*public\s+(\w+::)*(Market\w*|\w*Repository|\w*Service|Renderer|Platform|Control|ToolManager|Dialog|Notifier|\w*Detector|\w*Panel|\w*Component)\b', '추상 클래스를 상속해 실제 동작을 구현'),
    ('옵저버 · 콜백', r'std::function<|On\w+Callback|SetOn\w+\(', '이벤트가 생기면 등록된 함수를 불러 알림'),
    ('컴포넌트', r'Component\b', '기능 단위를 부품으로 나눠 조합'),
    ('팩토리', r'\bCreate\w*\([^)]*\)\s*(const)?\s*(->|;|\{)|std::make_unique<', '객체 생성을 한곳에 모음'),
    ('리포지트리', r'Repository\b', '저장소 접근을 인터페이스 뒤로 숨김'),
    ('의존성 주입', r'ToolContext|SetRenderer|Initialize\(\s*\w*Context', '필요한 객체를 밖에서 넘겨받음'),
    ('상태 기계', r'enum\s+class\s+\w*(State|Phase|Mode)\b', '열거형 상태에 따라 동작을 바꿈'),
    ('추적기 · 필터', r'Tracker\b', '여러 번 읽은 값을 모아 믿을 만한 값만 냄'),
    ('템플릿 매칭', r'TemplateMatcher|MatchTemplate', '미리 저장한 그림과 비교해 위치 · 종류 판단'),
]

def detect_tech(text, items):
    out = []
    for cat, name, pat, desc in TECH:
        if re.search(pat, text, re.M):
            out.append({'cat': cat, 'name': name, 'desc': desc, 'count': len(re.findall(pat, text, re.M))})
    for name, pat, desc in PATTERNS:
        if re.search(pat, text):
            out.append({'cat': '디자인 패턴', 'name': name, 'desc': desc, 'count': len(re.findall(pat, text))})
    return out

# ---------- 필터 (솔루션 탐색기 폴더) ----------
def load_filters():
    path = os.path.join(ROOT, '로스트아크 멀티툴.vcxproj.filters')
    s = io.open(path, encoding='utf-8-sig').read().replace('&amp;', '&')
    m = {}
    for inc, flt in re.findall(r'<\w+ Include="([^"]*)"\s*>\s*<Filter>([^<]*)</Filter>', s):
        m[inc.rsplit('\\', 1)[-1]] = flt                                  # 폴더를 뺀 파일 이름 → 필터
    return m

def name_desc(name):
    rules = [(r'^Get(.+)', '{} 값을 돌려줌'), (r'^Set(.+)', '{} 값을 바꿈'), (r'^Is(.+)', '{} 상태인지 확인'), (r'^Has(.+)', '{}이(가) 있는지 확인'),
             (r'^On(.+)', '{} 이벤트 처리'), (r'^Render(.*)', '{} 그리기'), (r'^Update(.*)', '{} 갱신'), (r'^Load(.+)', '{} 불러오기'), (r'^Save(.+)', '{} 저장'),
             (r'^Parse(.*)', '{} 해석'), (r'^Find(.+)', '{} 찾기'), (r'^Make(.+)', '{} 만들기'), (r'^Create(.+)', '{} 만들기'), (r'^Build(.+)', '{} 구성'),
             (r'^Reset(.*)', '{} 초기화'), (r'^Clear(.*)', '{} 비우기'), (r'^Draw(.+)', '{} 그리기'), (r'^Apply(.+)', '{} 적용'), (r'^Initialize$', '초기화'),
             (r'^Shutdown$', '정리 · 종료'), (r'^Layout(.*)', '{} 배치 계산'), (r'^To(.+)', '{}(으)로 변환'), (r'^Format(.*)', '{} 글자 만들기'), (r'^Detect(.*)', '{} 인식'),
             (r'^Read(.+)', '{} 읽기'), (r'^Start(.*)', '{} 시작'), (r'^Stop(.*)', '{} 중지'), (r'^Handle(.+)', '{} 처리'), (r'^Refresh(.*)', '{} 새로 고침')]
    for pat, tmpl in rules:
        m = re.match(pat, name)
        if m:
            word = m.group(1) if m.groups() else ''
            word = re.sub(r'(?<!^)(?=[A-Z][a-z])', ' ', word).strip()
            return tmpl.format(word).strip()
    return ''

def main():
    filters = load_filters()
    sources = {os.path.basename(p): p for ext in ('*.ixx', '*.cpp') for p in glob.glob(os.path.join(ROOT, 'Source', '**', ext), recursive=True)}   # 파일 이름 → 경로
    stems = sorted({os.path.splitext(name)[0] for name in sources})
    modules = []
    mod_by_name = {}
    for stem in stems:
        ixx = sources.get(stem + '.ixx'); cpp = sources.get(stem + '.cpp')
        has_ixx = ixx is not None; has_cpp = cpp is not None
        pi = Parser(read(ixx), True).run() if has_ixx else None
        pc = Parser(read(cpp), False).run() if has_cpp else None
        text = ''
        lines_i = lines_c = 0
        if has_ixx:
            li = read(ixx); lines_i = len(li); text += '\n'.join(li)
        if has_cpp:
            lc = read(cpp); lines_c = len(lc); text += '\n' + '\n'.join(lc)
        items = []
        decl_funcs = {}
        if pi:
            for it in pi.items:
                it['file'] = 'ixx'
                items.append(it)
                if it['kind'] == 'func':
                    decl_funcs.setdefault((it['owner'], it['name']), []).append(it)
        if pc:
            for it in pc.items:
                it['file'] = 'cpp'
                if it['kind'] == 'func' and not it.get('hasBody') and ('default' in it['flags'] or 'delete' in it['flags']):
                    cands = decl_funcs.get((it['owner'], it['name']))
                    if cands:
                        for c in cands:
                            if 'default' in it['flags'] and 'default' not in c['flags']: c['flags'].append('default')
                            c['implLine'] = it['line']
                        continue
                if it['kind'] == 'func' and it.get('hasBody'):
                    cands = decl_funcs.get((it['owner'], it['name']))
                    if cands:
                        # 같은 이름 중 아직 정의를 못 받은 첫 선언과 합침
                        target = next((c for c in cands if not c.get('implLine')), cands[0])
                        target['implLine'] = it['line']; target['impl'] = it.get('impl', [])
                        target['bodyText'] = it.get('bodyText', ''); target['implEnd'] = it.get('endLine')
                        target['cppDesc'] = it['desc']
                        continue
                items.append(it)
        # 짧은 본문은 코드 자체를 같이 보여 줌 (주석이 없는 게터 · 세터의 구현 설명)
        src_lines = {'ixx': read(ixx) if has_ixx else [], 'cpp': read(cpp) if has_cpp else []}
        for it in items:
            if it['kind'] != 'func':
                continue
            if it.get('implLine') and it.get('implEnd'):
                start, end, which = it['implLine'], it['implEnd'], 'cpp'
            elif it.get('endLine'):
                start, end, which = it['line'], it['endLine'], it['file']
            else:
                continue
            body_lines = src_lines[which][start - 1:end]
            it['bodyLines'] = end - start + 1
            if 0 < len(body_lines) <= 10:
                ind = min((len(l) - len(l.lstrip()) for l in body_lines if l.strip()), default=0)
                it['code'] = chr(10).join(l[ind:].rstrip() for l in body_lines)
        # 같은 파일 함수끼리 호출 관계
        funcs = [it for it in items if it['kind'] == 'func']
        names = {f['name'] for f in funcs if len(f['name']) > 2 and f['name'][0].isupper()}
        for f in funcs:
            body = f.get('bodyText', '')
            calls = []
            if body:
                for n in sorted(names):
                    if n != f['name'] and re.search(r'(?<![\w.])' + re.escape(n) + r'\s*\(', body):
                        calls.append(n)
                # 자기 자신 재귀
            f['calls'] = calls
        for f in funcs:
            f.pop('bodyText', None)
            desc = f['desc'] or f.get('cppDesc', '')
            f['descSource'] = 'comment' if desc else 'name'
            if not desc:
                desc = guess(f)
            f['desc'] = desc
            f.pop('cppDesc', None)
            f.pop('hasBody', None)
        for it in items:
            for k in ('bodyText',):
                it.pop(k, None)
            if it['kind'] != 'func':
                it['descSource'] = 'comment' if it['desc'] else 'name'
                if not it['desc']:
                    it['desc'] = guess(it)
        called = {c for f in funcs for c in f['calls']}
        header = []
        if pi: header += pi.header
        if pc and pc.header: header += ['[구현] ' + h for h in pc.header]
        type_docs = [{'name': it['name'], 'desc': it['desc']} for it in items if it['kind'] == 'type' and it['desc']]
        module_name = (pi.module if pi else (pc.module if pc else '')) or ''
        imports = (pi.imports if pi else []) + [x for x in (pc.imports if pc else []) if x['name'] not in {y['name'] for y in (pi.imports if pi else [])}]
        flt = filters.get(stem + '.ixx') or filters.get(stem + '.cpp') or '(필터 없음)'
        mod = {
            'id': stem, 'module': module_name, 'filter': flt, 'files': [x for x, h in ((stem + '.ixx', has_ixx), (stem + '.cpp', has_cpp)) if h],
            'lines': {'ixx': lines_i, 'cpp': lines_c}, 'header': header, 'typeDocs': type_docs,
            'imports': imports, 'tech': detect_tech(text, items), 'items': items,
            'entry': [f['name'] for f in funcs if f['name'] not in called and f.get('access') == 'public'][:40],
        }
        modules.append(mod)
        if module_name: mod_by_name[module_name] = stem
    # 역의존 (이 모듈을 가져다 쓰는 파일)
    for m in modules:
        m['usedBy'] = []
    for m in modules:
        for imp in m['imports']:
            tgt = mod_by_name.get(imp['name'])
            imp['target'] = tgt
            if tgt and tgt != m['id']:
                next(x for x in modules if x['id'] == tgt)['usedBy'].append(m['id'])
    for m in modules:
        m['usedBy'] = sorted(set(m['usedBy']))
    ver = ''
    try:
        for line in read(sources['APP_Constants.ixx']):
            mm = re.search(r'APP_VERSION\w*\s*\{?\s*=?\s*L?"([\d.]+)"', line)
            if mm: ver = mm.group(1); break
    except Exception:
        pass
    stats = {'modules': len(modules), 'lines': sum(m['lines']['ixx'] + m['lines']['cpp'] for m in modules),
             'funcs': sum(1 for m in modules for it in m['items'] if it['kind'] == 'func'),
             'consts': sum(1 for m in modules for it in m['items'] if it['kind'] in ('const', 'enum')),
             'members': sum(1 for m in modules for it in m['items'] if it['kind'] in ('member', 'var')),
             'types': sum(1 for m in modules for it in m['items'] if it['kind'] == 'type'),
             'version': ver, 'date': datetime.date.today().isoformat()}
    with io.open(OUT, 'w', encoding='utf-8') as f:
        json.dump({'stats': stats, 'modules': modules}, f, ensure_ascii=False, separators=(',', ':'))
    print(json.dumps(stats, ensure_ascii=False))

main()
