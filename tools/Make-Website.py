# -*- coding: utf-8 -*-
"""LOATOOL 안내 웹페이지(docs/index.html) 다시 만들기

tools/Website-Page.html(화면 틀 · 사용법 · 탭 설명)에 아래 값을 채워 docs/index.html로 저장한다.
    버전        : Source/Core/APP_Constants.ixx의 APP_VERSION
    배포일      : 패치노트.md 버전 기록 표
    업데이트    : 패치노트.md 맨 위 절(이번 버전)과 버전 기록 표(전체)
    크기 · 해시 : x64/Release/LostArk-MultiTool.zip (배포한 파일과 같은 파일이어야 함)
GitHub Pages는 저장소의 docs 폴더를 그대로 보여 준다.

사용 (배포 파일을 만든 다음):
    python tools/Make-Website.py
"""
import hashlib
import html
import re
import sys
from itertools import groupby
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent                                        # 저장소 루트
TEMPLATE_PATH = ROOT / 'tools' / 'Website-Page.html'                                 # 화면 틀
OUTPUT_PATH = ROOT / 'docs' / 'index.html'                                           # 결과 페이지
NOTE_PATH = ROOT / '패치노트.md'                                                     # 패치노트
CONSTANTS_PATH = ROOT / 'Source' / 'Core' / 'APP_Constants.ixx'                      # APP_VERSION 위치
PACKAGE_PATH = ROOT / 'x64' / 'Release' / 'LostArk-MultiTool.zip'                    # 배포 파일
DOWNLOAD_URL = 'https://github.com/2Herz/LOA-MULTITOOL/releases/latest/download/LostArk-MultiTool.zip'  # 항상 최신 파일
HISTORY_HEADING = '## 📜 버전 기록'                                                  # 버전 기록 표 제목
OPEN_GROUPS = 2                                                                      # 처음부터 펼쳐 둘 묶음 수
BYTES_PER_MB = 1024 * 1024                                                           # 1MB
VERSION_RE = re.compile(r'APP_VERSION\s*\{\s*"([\d.]+)"')                            # 버전 상수
ROW_RE = re.compile(r'^\|\s*(\d+\.\d+\.\d+)\s*\|\s*(\d{4}-\d{2}-\d{2})\s*\|\s*(.+?)\s*\|\s*$', re.M)  # 기록 표 한 줄
SITE_NAME_RE = re.compile(r'(?:lopec|로펙)\s*', re.I)                                # 외부 사이트 이름 (페이지에는 안 적음)
SYMBOL_RE = re.compile(r'^[^\w가-힣]+')                                              # 제목 앞 그림 글자


def inline(text):
    """마크다운 한 줄 → HTML (굵은 글씨만 처리)"""
    return re.sub(r'\*\*(.+?)\*\*', r'<b>\1</b>', html.escape(text))


def latest_html(section):
    """이번 버전 절(## 제목 · - 항목) → 제목과 목록"""
    parts, is_open = [], False
    for line in section.splitlines():
        if line.startswith('## '):                                                   # 작은 제목
            parts.append(('</ul>' if is_open else '') + f'<h4>{inline(SYMBOL_RE.sub("", line[3:]))}</h4><ul>')
            is_open = True
        elif line.lstrip().startswith('- ') and is_open:                             # 항목
            parts.append(f'<li>{inline(line.lstrip()[2:])}</li>')
    return '\n'.join(parts) + ('</ul>' if is_open else '')


def history_html(rows):
    """버전 기록(최신순) → 1.28 · 1.27처럼 두 자리로 묶은 접는 목록"""
    parts = []
    for index, (group, items) in enumerate(groupby(rows, key=lambda row: row[0].rsplit('.', 1)[0])):
        items = list(items)
        first, last = items[-1][1], items[0][1]                                      # 묶음의 첫 날 · 마지막 날
        period = first if first == last else f'{first} ~ {last}'
        lines = ''.join(f'<li><b>{version}</b><time>{date}</time><p>{inline(SITE_NAME_RE.sub("", text))}</p></li>' for version, date, text in items)
        parts.append(f'<details class="ver"{" open" if index < OPEN_GROUPS else ""}><summary>v{group} <span>{period} · {len(items)}개</span></summary><ul>{lines}</ul></details>')
    return '\n'.join(parts)


def main():
    version = VERSION_RE.search(CONSTANTS_PATH.read_text(encoding='utf-8-sig')).group(1)
    latest, _, table = NOTE_PATH.read_text(encoding='utf-8-sig').partition(HISTORY_HEADING)
    rows = ROW_RE.findall(table)[::-1]                                               # 최신 버전이 먼저
    if not rows or rows[0][0] != version:                                            # 기록 표와 코드의 버전이 다르면 중단
        sys.exit(f'패치노트 기록 표의 마지막 버전이 {version}이 아니에요')
    package = PACKAGE_PATH.read_bytes()
    values = {
        'DOWNLOAD': DOWNLOAD_URL, 'VERSION': version, 'DATE': rows[0][1], 'COUNT': str(len(rows) - 1),
        'SIZE': f'{len(package) / BYTES_PER_MB:.1f}MB', 'SHA': hashlib.sha256(package).hexdigest(),
        'LATEST': latest_html(latest), 'HISTORY': history_html(rows),
    }
    page = re.sub(r'\{\{(\w+)\}\}', lambda match: values[match.group(1)], TEMPLATE_PATH.read_text(encoding='utf-8'))
    OUTPUT_PATH.parent.mkdir(exist_ok=True)
    OUTPUT_PATH.write_text(page, encoding='utf-8', newline='\n')
    print(f'docs/index.html · v{version} · 기록 {len(rows)}개 · {values["SIZE"]} · {values["SHA"][:8]}')


if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    main()
