# -*- coding: utf-8 -*-
"""2부 전투력 계수 맞추기 (오픈 API 실제 전투력 CombatPower 회귀, 분석 전용)

입력: Verify/combat_phase2/armory/<해시>.json (tools/Collect-Phase2Armory.py가 모은 무기고 원본, names.json은 열지 않음)
출력: Verify/combat_phase2/fit_report.md (사람용 보고서), Verify/combat_phase2/coefficients.json (앱에 넣을 후보 계수)

순서
    1. 특징 추출: 앱 해석기(Armory_Parser.cpp)와 같은 규칙으로 장비 기본 효과 · 공격 증폭력 · 마력 주입 · 위상 · 연마 · 보석 · 능력치 · 각인 · 아크 그리드를 읽음
    2. 프로필 공격력 회귀: 공격 증폭력 환산 β(격자 탐색) · 고정 기본 공격력 순서 가정 검증
    3. 전투력 회귀: 지금 상대 모델(고정 계수 1) → 계수 풀기 → 치명 · 특화 · 신속 → 각인 → 아크 그리드 → 직업 순으로 넣어 봄
    4. 5겹 교차검증 오차 중앙값 · 90% 지점 · 3σ 밖 샘플 수, 샘플이 모자란 항목은 "샘플 부족"
numpy만 씀 (scipy 없음). API를 부르지 않고, 캐릭터 이름 · 키를 읽거나 출력하지 않는다.

사용:
    python tools/Fit-Phase2Combat.py
"""
import glob              # 무기고 파일 목록
import json              # 무기고 · 결과 읽고 쓰기
import os                # 경로
import re                # 툴팁 글자 해석
import sys               # 출력 인코딩 · 종료 코드
import time              # 보고서 작성 시각
from collections import Counter   # 개수 세기 · 숫자 특징 담기

import numpy as np       # 회귀 계산

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))                 # 저장소 루트
DATA_DIR = os.path.join(ROOT, 'Verify', 'combat_phase2')                           # 2부 계수 작업 폴더
ARMORY_DIR = os.path.join(DATA_DIR, 'armory')                                      # 무기고 원본 폴더
NAMES_FILE_NAME = 'names.json'                                                     # 이름 ↔ 해시 표 (분석에 쓰지 않고 건너뜀)
REPORT_PATH = os.path.join(DATA_DIR, 'fit_report.md')                              # 사람용 보고서
RECHECK_ROOT = os.path.join(DATA_DIR, 'recheck')                                   # 다시 받은 무기고 (날짜 폴더, Collect-Phase2Armory.py --recheck)
COEFFICIENTS_PATH = os.path.join(DATA_DIR, 'coefficients.json')                    # 앱 후보 계수
EXIT_OK, EXIT_ERROR = 0, 2                                                         # 종료 코드 (성공 · 실행 오류)

MIN_ITEM_LEVEL = 1700.0                                                            # 이 아래 캐릭터는 분석에서 뺌 (수집 기준과 같음)
SUPPORTER_TITLES = ('축복의 오라', '만개', '절실한 구원', '해방자')                    # 서포터 아크 패시브 칭호 (Combat_Supporter_Data.cpp와 같음)
BASE_ATTACK_DIVISOR = 6.0                                                          # 기본 공격력 = √(주스탯 × 무기 공격력 ÷ 6)
PERCENT = 100.0                                                                    # % → 비율
PROWESS_PER_POINT = 2.86 / 100.0 / 100.0                                           # 기량 1포인트당 피해 비율 (100당 +2.86%)
GEM_DAMAGE_PERCENTS = (0, 8, 12, 16, 20, 24, 28, 32, 36, 40, 44, 48, 50)            # 보석 레벨별 피해량 % (0번 = 없음)
GEM_HASTE_PERCENTS = (0, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 27)              # 보석 레벨별 재사용 대기시간 감소 % (가속 칸, 툴팁 실측 1~12레벨)
SKILL_SLOT_COUNT = 11                                                              # 보석 칸이 있는 스킬 수 (스킬별 보석 합을 나누는 고정값)
GEM_BASE_ATTACK_PERCENTS = (0, 0, 0.05, 0.1, 0.2, 0.3, 0.45, 0.6, 0.8, 1.0, 1.2, 1.4, 1.6)   # 보석 레벨별 기본 공격력 %
MAIN_STAT_MARKERS = ('힘 +', '민첩 +', '지능 +')                                      # 기본 효과 주스탯 표시 (먼저 나오는 것 하나)
WEAPON_ATTACK_PARTS = ('무기', '완갑', '인장', '성물')                                 # 기본 효과에 무기 공격력이 있는 부위
AMPLIFY_GRID = {                                                                   # 공격 증폭력 환산 형태별 β 격자
    'MULTIPLY': np.linspace(0.0, 0.0003, 301),                                     # 공격력 × (1 + β × 증폭력)
    'ADD_BASE': np.linspace(0.0, 120.0, 241),                                      # (기본 공격력 + β × 증폭력) × (1 + 기본 공격력 %)
    'ADD_PERCENT': np.linspace(0.0, 0.0003, 301),                                  # (1 + 기본 공격력 % + β × 증폭력)
}
AMPLIFY_EXAMPLE = 10000.0                                                          # 보고서 예시 증폭력 (β 크기 감 잡기용)
FOLD_COUNT = 5                                                                     # 교차검증 겹 수
RANDOM_SEED = 20261224                                                             # 교차검증 나누기 고정 씨앗
OUTLIER_SIGMA = 3.0                                                                # 이상치 기준 (잔차 표준편차 배수)
P90 = 90                                                                           # 오차 90% 지점
SAMPLES_PER_PARAMETER = 10                                                         # 계수 하나에 필요한 최소 샘플 수
MIN_VARYING_SAMPLES = 15                                                           # 값이 퍼진 샘플이 이보다 적으면 "샘플 부족"
MIN_CLASS_SAMPLES = 5                                                              # 직업 효과를 넣으려면 직업당 이만큼 필요
HIGH_ITEM_LEVEL = 1790.0                                                           # 앱 사용자 주 구간 (엔드 콘텐츠 상위) 따로 확인
APP_READY_MEDIAN = 1.0                                                             # 교차검증 오차 중앙값(%)이 이보다 작으면 앱에 넣을 만함
APP_READY_P90 = 3.0                                                                # 교차검증 90% 지점(%)이 이보다 작으면 앱에 넣을 만함
FIXED_COEFFICIENT_TOLERANCE = 0.25                                                 # 고정 계수 검증: |계수 − 1| 이 안이면 "1 근처"
CLEAN_ITEM_LEVEL = 1740.0                                                          # 정제 구간: 이 아래는 같은 장비여도 전투력 퍼짐이 커서 뺌 (이상치 조사 결과)
HUBER_K = 1.345                                                                    # 로버스트 회귀(Huber) 경계 (잔차 척도 배수, 정규분포 효율 95%)
HUBER_ITERATIONS = 30                                                              # 로버스트 회귀 가중치 다시 계산 횟수
MAD_TO_SIGMA = 0.6745                                                              # 중앙 절대 편차 → 표준편차 환산
EXTREME_RESIDUAL = 0.40                                                            # 극단 이상치 기준 (로그 잔차, 약 ±40%)
ITEM_LEVEL_BANDS = ((1700.0, 1740.0), (1740.0, 1770.0), (1770.0, 1790.0), (1790.0, 9999.0))   # 아이템 레벨 구간 (이상치 조사용)
STABLE_POWER_TOLERANCE = 0.005                                                     # 두 번 받은 전투력 차이가 이 비율 안이면 "같음" (0.5%)
SUPPORT_REPEATS = 20                                                               # 서포터 교차검증 반복 수 (표본이 적어 나누기 운을 평균)
BOOTSTRAP_COUNT = 300                                                              # 서포터 계수 오차용 부트스트랩 수
SUPPORT_CURVE = (0.5, 0.65, 0.8, 1.0)                                              # 서포터 학습 곡선 표본 비율
SUPPORT_GRID_KEYS = {'아군 피해 강화': 'grid_ally_damage_percent', '아군 공격 강화': 'grid_ally_attack_percent', '낙인력': 'grid_brand_percent'}   # 아크 그리드 지원 효과 → 특징
MIN_STABLE_SAMPLES = 200                                                           # 이만큼 모여야 "두 번 다 같은 캐릭터" 회귀를 판단 기준으로 씀
SE_MULTIPLIER = 2.0                                                                # 고정 계수 검증: 표준오차 몇 배까지 "구분 안 됨"으로 볼지


# ===================== 툴팁 해석 (Armory_Parser.cpp와 같은 규칙) =====================

def strip_tags(text) -> str:
    """태그를 공백으로 바꾸고 겹친 공백을 하나로 (StripTags + NormalizeSpaces)"""
    return re.sub(r'\s+', ' ', re.sub(r'<[^>]+>', ' ', text or '')).strip()        # 태그 → 공백 → 공백 정리


def tooltip_boxes(tooltip) -> list:
    """툴팁 트리에서 (제목, 본문) 상자들을 넣은 순서대로 (FindPartBody가 훑는 순서)"""
    boxes = []                                                                     # 찾은 상자 목록

    def visit(node):                                                               # 재귀로 훑기
        if isinstance(node, dict):                                                 # 객체면
            title, body = node.get('Element_000'), node.get('Element_001')         # 상자 제목 · 본문 후보
            if isinstance(title, str) and isinstance(body, str): boxes.append((title, body))   # 둘 다 글자면 상자
            for value in node.values(): visit(value)                               # 하위 값 훑기
        elif isinstance(node, list):                                               # 배열이면
            for value in node: visit(value)                                        # 원소 훑기
    visit(tooltip)                                                                 # 루트부터
    return boxes                                                                   # 상자 목록 반환


def effect_lines(body) -> list:
    """효과 상자 본문 → (이름, 수치, 퍼센트 여부) 줄들 (ReadEffectLines와 같음: <br>로 나누고 마지막 " +" 뒤 수치)"""
    lines = []                                                                     # 읽은 줄
    for html_line in re.split(r'<br\s*/?>', body or '', flags=re.I):              # <br>마다
        text = strip_tags(html_line)                                               # 태그 지운 줄
        separator = text.rfind(' +')                                               # 이름과 수치 사이
        if separator <= 0: continue                                                # 수치 · 이름이 없으면 건너뜀
        match = re.match(r'[\d.,]+', text[separator + 2:])                         # 수치 글자
        if not match: continue                                                     # 수치가 없으면 건너뜀
        is_percent = text[separator + 2 + len(match.group(0)):].startswith('%')    # 수치 바로 뒤 '%'
        lines.append((text[:separator], float(match.group(0).replace(',', '')), is_percent))   # 줄 추가
    return lines                                                                   # 줄 목록 반환


def to_number(value) -> float:
    """문자열("1,475") 또는 숫자 → 실수 (못 읽으면 0)"""
    try:
        return float(str(value).replace(',', ''))                                  # 쉼표를 지우고 변환
    except ValueError:                                                             # 숫자가 아니면
        return 0.0                                                                 # 0


def first_percent(text) -> float:
    """글자 속 첫 "N%" 수치 (없으면 0)"""
    match = re.search(r'([\d.]+)%', strip_tags(text))                              # 첫 % 수치
    return float(match.group(1)) if match else 0.0                                 # 수치 또는 0


def recompute(numbers: Counter) -> Counter:
    """원재료 특징 → 묶음 특징 (주스탯 · 무기 공격력 · 고정 기본 공격력 · 기본 공격력 % · 스킬 %)"""
    numbers['main_stat'] = (numbers['main_stat_base'] + numbers['enchant_main_stat'] + numbers['polish_main_stat']) * (1.0 + numbers['avatar_main_percent'] / PERCENT)   # 주스탯 (아바타 % 반영)
    numbers['weapon_attack'] = numbers['weapon_attack_base'] * (1.0 + numbers['polish_weapon_percent'] / PERCENT)   # 무기 공격력 (연마 % 반영)
    numbers['flat'] = numbers['enchant_flat'] + numbers['polish_flat']             # 고정 기본 공격력 합
    numbers['base_percent'] = numbers['gem_base_percent'] + numbers['phase_base_percent']   # 기본 공격력 % 합
    numbers['skill_percent'] = numbers['skill_power'] + numbers['skill_damage']    # 스킬 % 합
    return numbers                                                                 # 묶음 특징을 채운 사전


# ===================== 특징 추출 =====================

def extract(armory: dict):
    """무기고 하나 → 특징 사전 (분석 대상이 아니면 None)"""
    profile = armory.get('ArmoryProfile') or {}                                    # 프로필
    power = to_number(profile.get('CombatPower'))                                  # 실제 전투력
    item_level = to_number(profile.get('ItemAvgLevel'))                            # 평균 아이템 레벨
    if power <= 0 or item_level < MIN_ITEM_LEVEL: return None                      # 전투력 없음 · 기준 아래는 뺌
    stats = {stat.get('Type'): to_number(stat.get('Value')) for stat in profile.get('Stats') or []}   # 프로필 능력치
    title = (armory.get('ArkPassive') or {}).get('Title')                          # 아크 패시브 칭호

    feature = Counter()                                                            # 숫자 특징 (없는 키 = 0)
    feature['power'] = power                                                       # 실제 전투력
    feature['item_level'] = item_level                                             # 아이템 레벨
    for key, stat_name in (('crit', '치명'), ('spec', '특화'), ('swift', '신속'), ('prowess', '기량'), ('profile_attack', '공격력'), ('health', '최대 생명력')):
        feature[key] = stats.get(stat_name, 0.0)                                   # 능력치 (없으면 0)

    for item in armory.get('ArmoryEquipment') or []:                               # 장비마다
        item_type = item.get('Type')                                               # 부위 이름
        try:
            boxes = tooltip_boxes(json.loads(item.get('Tooltip') or '{}'))         # 툴팁 상자
        except json.JSONDecodeError:                                               # 툴팁이 JSON이 아니면
            continue                                                               # 이 장비는 건너뜀
        basic = next((body for head, body in boxes if strip_tags(head) == '기본 효과'), None)   # 기본 효과 상자
        if basic is not None:                                                      # 있으면
            text = strip_tags(basic)                                               # 본문 글자
            found = [(text.find(marker), marker) for marker in MAIN_STAT_MARKERS if text.find(marker) >= 0]   # 주스탯 위치
            if found:                                                              # 주스탯이 있으면
                position, marker = min(found)                                      # 가장 앞 주스탯
                feature['main_stat_base'] += to_number(re.match(r'[\d,]*', text[position + len(marker):]).group(0) or 0)   # 주스탯 더함
            weapon = re.search(r'무기 공격력 \+([\d,]+)', text)                     # 무기 공격력
            if weapon and item_type in WEAPON_ATTACK_PARTS: feature['weapon_attack_base'] += to_number(weapon.group(1))   # 무기류 무기 공격력 더함
        all_text = strip_tags(' '.join(body for _, body in boxes))                 # 상자 본문 전체
        amplify = re.search(r'공격 증폭력 \+([\d,]+)', all_text)                     # 슬롯 재련 공격 증폭력
        if amplify: feature['amplify'] += to_number(amplify.group(1))              # 증폭력 더함
        feature['slot_refine_sum'] += to_number(item.get('EnhanceLevel'))          # 슬롯 재련 단계 합 (참고)
        for head, body in boxes:                                                   # 상자마다
            if '마력 주입 효과' in head:                                              # 마력 주입 줄
                for name, value, is_percent in effect_lines(body):                 # 줄마다
                    if name == '스킬 위력': feature['skill_power'] += value          # 스킬 위력 %
                    elif name == '스킬 피해': feature['skill_damage'] += value       # 스킬 피해 %
                    elif name == '스킬 위력 지원': feature['support_skill_power'] += value     # 서포터: 스킬 위력 지원 %
                    elif name == '스킬 피해 지원': feature['support_skill_damage'] += value    # 서포터: 스킬 피해 지원 %
                    elif name == '기본 공격력' and not is_percent: feature['enchant_flat'] += value   # 기본 공격력
                    elif name.startswith('힘'): feature['enchant_main_stat'] += value   # 힘 / 민첩 / 지능
                    else: feature['enchant_other_lines'] += 1                      # 계산 제외 줄 수
            if '위상 기본 효과' in head:                                              # 위상 기본 효과
                for name, value, is_percent in effect_lines(body):                 # 줄마다
                    if name == '기본 공격력' and is_percent: feature['phase_base_percent'] += value   # 기본 공격력 %
            if '[연마]' in head:                                                     # 연마 상자
                stage = re.search(r'(\d+)\s*단계', strip_tags(head))                 # 연마 단계
                if stage: feature['polish_stage_sum'] += int(stage.group(1))        # 단계 합 (참고)
                for name, value, is_percent in effect_lines(body):                 # 줄마다
                    if name == '무기 공격력' and is_percent: feature['polish_weapon_percent'] += value   # 무기 공격력 %
                    elif name == '기본 공격력' and not is_percent: feature['polish_flat'] += value   # 기본 공격력
                    elif name.startswith('힘'): feature['polish_main_stat'] += value   # 힘 · 민첩 · 지능
                    elif name in ('극대화', '숙련도'): feature['polish_special'] += value   # 특수 효과 (딜러, 앱은 v1.24.0부터 1점 = 로그 0.0002로 계산)
                    else: feature['polish_other_lines'] += 1                       # 그 밖 줄 수

    damage_gems = []                                                               # 피해 칸 (1 + 피해량 %)
    for skill in armory.get('ArmorySkills') or []:                                 # 스킬마다
        for key in ('DamageGem', 'HasteGem'):                                      # 피해 · 가속 칸
            gem = skill.get(key)                                                   # 칸의 보석
            if not gem: continue                                                   # 빈 칸은 건너뜀
            level = int(re.sub(r'\D', '', str(gem.get('Level'))) or 0)             # "Lv.8" → 8
            if not 0 < level < len(GEM_DAMAGE_PERCENTS): continue                  # 모르는 레벨은 건너뜀
            feature['gem_base_percent'] += GEM_BASE_ATTACK_PERCENTS[level]         # 슬롯 공용 기본 공격력 %
            feature['damage_gem_level_sum' if key == 'DamageGem' else 'haste_gem_level_sum'] += level   # 칸별 보석 레벨 합 (서포터 회귀용)
            if key == 'DamageGem':                                                 # 피해 칸
                damage_gems.append(1.0 + GEM_DAMAGE_PERCENTS[level] / PERCENT)     # 평균용
                feature['gem_damage_slot_log'] += np.log1p(GEM_DAMAGE_PERCENTS[level] / PERCENT) / SKILL_SLOT_COUNT   # 스킬별 피해 (보석 없는 스킬 = 0)
            else:                                                                  # 가속 칸
                feature['gem_haste_slot_log'] += -np.log1p(-GEM_HASTE_PERCENTS[level] / PERCENT) / SKILL_SLOT_COUNT   # 스킬별 재사용 대기시간 (1 / (1 − 감소율))
                feature['haste_gem_count'] += 1                                    # 가속 칸 수
            feature['gem_count'] += 1                                              # 보석 칸 수 (피해 + 가속)
    feature['gem_damage_mean'] = float(np.mean(damage_gems)) if damage_gems else 1.0   # 피해 칸 평균 (없으면 1)

    for avatar in armory.get('ArmoryAvatars') or []:                               # 아바타마다
        if avatar.get('IsInner') is False or not avatar.get('Tooltip'): continue   # 덧입기 · 툴팁 없음은 건너뜀
        try:
            avatar_boxes = tooltip_boxes(json.loads(avatar['Tooltip']))            # 아바타 툴팁 상자
        except json.JSONDecodeError:                                               # 툴팁이 JSON이 아니면
            continue                                                               # 건너뜀
        for head, body in avatar_boxes:                                            # 상자마다
            match = re.search(r'(?:힘|민첩|지능) \+([\d.]+)%', strip_tags(body)) if strip_tags(head) == '기본 효과' else None   # 주스탯 %
            if match: feature['avatar_main_percent'] += float(match.group(1))      # 아바타 주스탯 %

    engravings = (armory.get('ArmoryEngraving') or {}).get('Effects') or []        # 각인
    feature['engraving_level_sum'] = sum(effect.get('Level') or 0 for effect in engravings)            # 각인 Level 합
    feature['engraving_enhance_sum'] = sum(effect.get('EnhanceLevel') or 0 for effect in engravings)   # 각인 EnhanceLevel 합

    grid = armory.get('ArkGrid') or {}                                             # 아크 그리드
    for effect in grid.get('Effects') or []:                                       # 젬 효과 요약
        key = {'공격력': 'grid_attack_percent', '추가 피해': 'grid_additional_percent', '보스 피해': 'grid_boss_percent'}.get(effect.get('Name'))   # 효과 → 특징 이름
        key = key or SUPPORT_GRID_KEYS.get(effect.get('Name'))                     # 지원 효과면 서포터 특징 이름
        if key: feature[key] = first_percent(effect.get('Tooltip'))                # 툴팁의 % 수치
    feature['grid_core_points'] = sum(slot.get('Point') or 0 for slot in grid.get('Slots') or [])   # 코어 포인트 합

    node_multiplier = 1.0                                                          # 아크 패시브 노드 "적에게 주는 피해" 곱
    for style in (armory.get('ArkPassive') or {}).get('Styles') or []:             # 직업 각인 노드 6개 (2부: 칭호마다 고정)
        try:
            body = strip_tags(json.loads(style.get('Tooltip') or '{}').get('Element_002', {}).get('value', ''))   # 노드 설명 글자
        except (json.JSONDecodeError, AttributeError):                             # 툴팁이 JSON이 아니면
            continue                                                               # 이 노드는 건너뜀
        for value in re.findall(r'적에게 주는 피해가 ([\d.]+)% 증가', body):       # 피해 증가 문장마다
            node_multiplier *= 1.0 + float(value) / PERCENT                        # 곱해 쌓기
    feature['ark_node_damage_log'] = float(np.log(node_multiplier))                # 노드 피해 (로그)
    return {'numbers': recompute(feature), 'class': profile.get('CharacterClassName') or '', 'title': title or '', 'supporter': title in SUPPORTER_TITLES}   # 특징 · 직업 · 칭호 · 서포터 여부


def snapshot_signature(armory: dict) -> tuple:
    """전투력에 걸리는 부분의 지문 (장비 툴팁 · 스킬 보석 · 각인 · 아크 그리드 · 프로필 공격력)"""
    equipment = sorted((item.get('Type') or '', item.get('Tooltip') or '') for item in armory.get('ArmoryEquipment') or [])   # 장비
    gems = sorted((skill.get('Name') or '', json.dumps(skill.get('DamageGem'), sort_keys=True), json.dumps(skill.get('HasteGem'), sort_keys=True))   # 스킬 보석
                  for skill in armory.get('ArmorySkills') or [] if skill.get('DamageGem') or skill.get('HasteGem'))
    engravings = sorted(json.dumps(effect, sort_keys=True, ensure_ascii=False) for effect in (armory.get('ArmoryEngraving') or {}).get('Effects') or [])   # 각인
    grid = json.dumps(armory.get('ArkGrid'), sort_keys=True, ensure_ascii=False)   # 아크 그리드
    attack = next((stat.get('Value') for stat in (armory.get('ArmoryProfile') or {}).get('Stats') or [] if stat.get('Type') == '공격력'), None)   # 프로필 공격력
    return (tuple(equipment), tuple(gems), tuple(engravings), grid, attack)        # 지문


def stable_files() -> tuple:
    """가장 최근 다시 받기 폴더와 원본을 비교해 "두 번 다 같은" 파일 집합 (전투력 0.5% 안 · 장비 · 보석 · 각인 · 그리드 같음) → (집합, 비교한 수, 폴더 이름) (폴더가 없으면 빈 집합)"""
    if not os.path.isdir(RECHECK_ROOT): return set(), 0, ''                        # 다시 받은 적 없음
    folders = sorted(entry for entry in os.listdir(RECHECK_ROOT) if os.path.isdir(os.path.join(RECHECK_ROOT, entry)))   # 날짜 폴더
    if not folders: return set(), 0, ''                                            # 날짜 폴더 없음
    folder = os.path.join(RECHECK_ROOT, folders[-1])                               # 가장 최근
    stable, compared = set(), 0                                                    # 같은 파일 · 비교 수
    for entry in os.listdir(folder):                                               # 다시 받은 파일마다
        original = os.path.join(ARMORY_DIR, entry)                                 # 원본
        if not entry.endswith('.json') or not os.path.exists(original): continue   # 짝이 없으면 건너뜀
        try:
            with open(original, encoding='utf-8') as handle: before = json.load(handle)   # 원본
            with open(os.path.join(folder, entry), encoding='utf-8') as handle: after = json.load(handle)   # 다시 받은 것
        except (OSError, json.JSONDecodeError):                                    # 읽기 실패
            continue                                                               # 건너뜀
        compared += 1                                                              # 비교 수
        power_before = to_number((before.get('ArmoryProfile') or {}).get('CombatPower'))   # 원본 전투력
        power_after = to_number((after.get('ArmoryProfile') or {}).get('CombatPower'))     # 다시 받은 전투력
        if power_before <= 0 or abs(power_after / power_before - 1.0) > STABLE_POWER_TOLERANCE: continue   # 전투력이 바뀜
        if snapshot_signature(before)[:-1] != snapshot_signature(after)[:-1]: continue   # 장비 · 보석 · 각인 · 그리드가 바뀜 (프로필 공격력은 전투력과 무관하게 바뀌기도 해서 보지 않음)
        stable.add(entry)                                                          # 두 번 다 같음
    return stable, compared, folders[-1]                                           # 집합 · 비교 수 · 폴더 이름


def load_samples() -> list:
    """무기고 폴더 → 특징 목록 (names.json · 읽지 못한 파일 · 대상 밖은 건너뜀)"""
    samples = []                                                                   # 특징 목록
    for path in sorted(glob.glob(os.path.join(ARMORY_DIR, '*.json'))):             # 파일마다
        if os.path.basename(path) == NAMES_FILE_NAME: continue                     # 이름 표는 열지 않음
        try:
            with open(path, encoding='utf-8') as handle: armory = json.load(handle)   # 무기고 원본
        except (OSError, json.JSONDecodeError):                                    # 읽기 실패
            continue                                                               # 건너뜀
        if not isinstance(armory, dict): continue                                  # 객체가 아니면 건너뜀
        sample = extract(armory.get('Armory', armory))                             # 특징 추출 (감싼 형식도 받음)
        if sample: sample['file'] = os.path.basename(path); samples.append(sample)  # 대상이면 해시 파일명과 함께 추가
    return samples                                                                 # 특징 목록 반환


# ===================== 회귀 도구 =====================

def ols(columns: list, target):
    """절편 + 열들로 최소제곱 → (계수, 표준오차, 잔차) (계수 0번 = 절편)"""
    design = np.column_stack([np.ones(len(target))] + list(columns))               # 설계 행렬
    coefficient, *_ = np.linalg.lstsq(design, target, rcond=None)                  # 최소제곱 해
    residual = target - design @ coefficient                                       # 잔차
    freedom = max(len(target) - design.shape[1], 1)                                # 자유도
    sigma2 = float(residual @ residual) / freedom                                  # 잔차 분산
    covariance = sigma2 * np.linalg.pinv(design.T @ design)                        # 계수 공분산
    return coefficient, np.sqrt(np.clip(np.diag(covariance), 0.0, None)), residual   # 계수 · 표준오차 · 잔차


def cross_validate(columns: list, target, offset) -> dict:
    """5겹 교차검증: 예측 오차 % (exp(잔차) − 1)의 |중앙값| · 90% 지점 · 3σ 밖 수 (offset = 계수 1로 고정한 항)"""
    count = len(target)                                                            # 샘플 수
    order = np.random.default_rng(RANDOM_SEED).permutation(count)                  # 고정 씨앗으로 섞음
    errors = np.zeros(count)                                                       # 샘플별 로그 오차
    for fold in range(FOLD_COUNT):                                                 # 겹마다
        test = order[fold::FOLD_COUNT]                                             # 시험 샘플
        train = np.setdiff1d(order, test)                                          # 학습 샘플
        coefficient, _, _ = ols([values[train] for values in columns], target[train] - offset[train])   # 학습
        design = np.column_stack([np.ones(len(test))] + [values[test] for values in columns])   # 시험 설계
        errors[test] = target[test] - offset[test] - design @ coefficient          # 시험 오차
    percent = np.abs(np.expm1(errors)) * PERCENT                                   # 오차 %
    sigma = np.std(errors)                                                         # 오차 표준편차
    return {'median': float(np.median(percent)), 'p90': float(np.percentile(percent, P90)),   # 중앙값 · 90% 지점
            'outliers': int(np.sum(np.abs(errors - np.mean(errors)) > OUTLIER_SIGMA * sigma)), 'sd': float(sigma * PERCENT)}   # 3σ 밖 수 · 표준편차 %


def huber(columns: list, target):
    """절편 + 열들로 Huber 로버스트 회귀 (가중 최소제곱 반복) → 계수 (0번 = 절편)"""
    design = np.column_stack([np.ones(len(target))] + list(columns))               # 설계 행렬
    coefficient, *_ = np.linalg.lstsq(design, target, rcond=None)                  # 최소제곱으로 시작
    for _ in range(HUBER_ITERATIONS):                                              # 가중치 다시 계산
        residual = target - design @ coefficient                                   # 잔차
        scale = max(float(np.median(np.abs(residual))) / MAD_TO_SIGMA, 1e-12)      # 잔차 척도 (0 보호)
        ratio = np.abs(residual) / (HUBER_K * scale)                               # 경계 대비 크기
        root = np.sqrt(np.where(ratio <= 1.0, 1.0, 1.0 / ratio))                   # 가중치 제곱근 (경계 밖은 줄임)
        coefficient, *_ = np.linalg.lstsq(design * root[:, None], target * root, rcond=None)   # 가중 최소제곱
    return coefficient                                                             # 계수 반환


def robust_cross_validate(columns: list, target) -> dict:
    """5겹 교차검증 (Huber 로버스트 회귀): 예측 오차 % 중앙값 · 90% 지점 (cross_validate와 같은 나누기)"""
    count = len(target)                                                            # 샘플 수
    order = np.random.default_rng(RANDOM_SEED).permutation(count)                  # 고정 씨앗으로 섞음
    errors = np.zeros(count)                                                       # 샘플별 로그 오차
    for fold in range(FOLD_COUNT):                                                 # 겹마다
        test = order[fold::FOLD_COUNT]                                             # 시험 샘플
        train = np.setdiff1d(order, test)                                          # 학습 샘플
        coefficient = huber([values[train] for values in columns], target[train])  # 학습
        design = np.column_stack([np.ones(len(test))] + [values[test] for values in columns])   # 시험 설계
        errors[test] = target[test] - design @ coefficient                         # 시험 오차
    percent = np.abs(np.expm1(errors)) * PERCENT                                   # 오차 %
    return {'median': float(np.median(percent)), 'p90': float(np.percentile(percent, P90))}   # 중앙값 · 90% 지점


def column(samples: list, key: str):
    """샘플들의 숫자 특징 한 열"""
    return np.array([sample['numbers'][key] for sample in samples], dtype=float)   # 열 배열


def varying_count(values) -> int:
    """값이 퍼진 샘플 수 (0이 아닌 값 수와 중앙값과 다른 값 수 중 작은 쪽)"""
    return int(min(np.sum(values != 0), np.sum(values != np.median(values))))      # 퍼진 정도


# ===================== 모델 =====================

def attack_model(samples: list, form: str, beta: float, flat_first: bool = True):
    """공격력 모델 값 (공격 증폭력 형태 · β · 고정 기본 공격력 순서)"""
    main = column(samples, 'main_stat')                                            # 주스탯
    weapon = column(samples, 'weapon_attack')                                      # 무기 공격력
    flat = column(samples, 'flat')                                                 # 고정 기본 공격력
    percent = column(samples, 'base_percent') / PERCENT                            # 기본 공격력 %
    amplify = column(samples, 'amplify')                                           # 공격 증폭력
    grid = 1.0 + column(samples, 'grid_attack_percent') / PERCENT                  # 아크 그리드 공격력 %
    base = np.sqrt(np.clip(main * weapon, 1.0, None) / BASE_ATTACK_DIVISOR)       # √(주스탯 × 무기 공격력 ÷ 6) (0 보호)
    if form == 'ADD_BASE': base = base + beta * amplify                            # 증폭력을 기본 공격력에 더함
    percent_total = 1.0 + percent + (beta * amplify if form == 'ADD_PERCENT' else 0.0)   # 기본 공격력 % (증폭력 % 형태면 더함)
    core = (base + flat) * percent_total if flat_first else base * percent_total + flat   # 고정 기본 공격력 순서 두 가지
    if form == 'MULTIPLY': core = core * (1.0 + beta * amplify)                    # 증폭력을 따로 곱함
    return core * grid                                                             # 그리드 공격력 % 곱함


def fit_profile_attack(samples: list) -> dict:
    """프로필 공격력 = 공격력 모델 × 상수 → 형태 · 순서별 β 격자 탐색 (기울기 1 고정 잔차가 가장 작은 β)"""
    target = np.log(np.clip(column(samples, 'profile_attack'), 1.0, None))         # ln(프로필 공격력)
    results = []                                                                   # 형태 · 순서별 결과
    for form, grid in AMPLIFY_GRID.items():                                        # 형태마다
        for flat_first in (True, False):                                           # 고정 기본 공격력 순서마다
            best = None                                                            # 가장 좋은 β
            for beta in grid:                                                      # β 격자
                residual = target - np.log(attack_model(samples, form, beta, flat_first))   # 기울기 1 잔차
                spread = float(np.std(residual))                                   # 퍼짐
                if best is None or spread < best[0]: best = (spread, float(beta), float(np.mean(residual)))   # 더 좋으면 바꿈
            log_model = np.log(attack_model(samples, form, best[1], flat_first))   # 가장 좋은 β의 모델
            slope, slope_se, _ = ols([log_model], target)                          # 기울기 자유 회귀 (검증용)
            results.append({'form': form, 'flat_first': flat_first, 'beta': best[1], 'sd_percent': best[0] * PERCENT,   # 형태 · 순서 · β · 퍼짐
                            'offset': best[2], 'free_slope': float(slope[1]), 'free_slope_se': float(slope_se[1])})   # 상수 · 자유 기울기
    results.sort(key=lambda item: item['sd_percent'])                              # 퍼짐 작은 순
    return {'best': results[0], 'all': results}                                    # 최선 · 전체


def attack_without(samples: list, best_attack: dict, zeroed: tuple):
    """특징 일부를 0으로 둔 공격력 모델 로그 (효과별 몫 나누기용)"""
    changed = []                                                                   # 바꾼 샘플 목록
    for sample in samples:                                                         # 샘플마다
        numbers = Counter(sample['numbers'])                                       # 숫자 복사
        for key in zeroed: numbers[key] = 0.0                                      # 지정 특징을 0으로
        changed.append({'numbers': recompute(numbers)})                            # 묶음 특징 다시 계산
    return np.log(attack_model(changed, best_attack['form'], best_attack['beta'], best_attack['flat_first']))   # 바꾼 모델 로그


def power_terms(samples: list, best_attack: dict) -> dict:
    """전투력 회귀 항 (모두 로그 배율, 지금 상대 모델이면 계수가 전부 1)"""
    full = np.log(attack_model(samples, best_attack['form'], best_attack['beta'], best_attack['flat_first']))   # 전체 공격력 모델
    enchant = ('enchant_flat', 'enchant_main_stat')                                # 마력 주입 공격력 특징
    polish = enchant + ('polish_flat', 'polish_main_stat', 'polish_weapon_percent')   # + 연마
    gem = polish + ('gem_base_percent',)                                           # + 보석 기본 공격력
    phase = gem + ('phase_base_percent',)                                          # + 위상 기본 효과
    amplify = phase + ('amplify',)                                                 # + 공격 증폭력
    no_enchant, no_polish, no_gem, no_phase, no_amplify = (attack_without(samples, best_attack, keys) for keys in (enchant, polish, gem, phase, amplify))   # 차례로 뺀 모델
    terms = {                                                                      # 효과별 로그 몫 (합 = 전체 공격력 로그 + 스킬 · 보석 · 기량)
        '공격력: 장비 기본 효과 (주스탯 · 무기 공격력 · 아바타 · 그리드 공격력)': no_amplify,   # 나머지 = 장비 기본 효과 몫
        '공격력: 공격 증폭력 (β 반영)': no_phase - no_amplify,                        # 증폭력 몫
        '공격력: 위상 기본 효과': no_gem - no_phase,                                   # 위상 기본 효과 몫
        '공격력: 보석 기본 공격력 %': no_polish - no_gem,                              # 보석 기본 공격력 몫
        '공격력: 연마 (무기 공격력 % · 기본 공격력 · 힘민지)': no_enchant - no_polish,   # 연마 몫
        '공격력: 마력 주입 (기본 공격력 · 힘민지)': full - no_enchant,                 # 마력 주입 공격력 몫
        '스킬 위력 · 스킬 피해 (합산)': np.log1p(column(samples, 'skill_percent') / PERCENT),   # 스킬 %
        '보석 피해량 (피해 칸 평균)': np.log(column(samples, 'gem_damage_mean')),      # 보석 피해량
        '기량 (100당 2.86%)': np.log1p(column(samples, 'prowess') * PROWESS_PER_POINT),   # 기량
    }
    return {'full_attack': full, 'terms': terms}                                   # 전체 공격력 · 항


def describe_fit(label: str, names: list, columns: list, target, offset=None) -> dict:
    """회귀 하나 실행 → 계수 표 · 교차검증 · 샘플 부족 표시"""
    fixed = np.zeros(len(target)) if offset is None else offset                    # 고정 항
    coefficient, error, residual = ols(columns, target - fixed)                    # 회귀
    validation = cross_validate(columns, target, fixed)                            # 교차검증
    rows = []                                                                      # 계수 줄
    for index, name in enumerate(names):                                           # 항마다
        spread = varying_count(columns[index])                                     # 퍼진 샘플 수
        rows.append({'name': name, 'value': float(coefficient[index + 1]), 'se': float(error[index + 1]), 'enough': bool(spread >= MIN_VARYING_SAMPLES), 'varying': spread})   # 계수 · 표준오차 · 충분 여부
    shortage = len(target) < SAMPLES_PER_PARAMETER * (len(names) + 1)              # 전체 샘플 수가 계수 수에 비해 모자란지
    return {'label': label, 'count': int(len(target)), 'intercept': float(coefficient[0]), 'rows': rows, 'validation': validation,   # 이름 · 샘플 수 · 절편 · 계수 · 교차검증
            'residual_sd': float(np.std(residual) * PERCENT), 'shortage': bool(shortage)}   # 잔차 퍼짐 · 샘플 부족


def class_columns(samples: list) -> tuple:
    """직업 고정 효과 열 (샘플이 MIN_CLASS_SAMPLES 이상인 직업만, 가장 많은 직업이 기준)"""
    counts = Counter(sample['class'] for sample in samples)                        # 직업별 수
    usable = [name for name, count in counts.most_common() if count >= MIN_CLASS_SAMPLES]   # 쓸 수 있는 직업
    names = usable[1:]                                                             # 첫 직업은 기준 (열 없음)
    columns = [np.array([1.0 if sample['class'] == name else 0.0 for sample in samples]) for name in names]   # 직업 표시 열
    return [f'직업: {name}' for name in names], columns                           # 이름 · 열


def run_power_fits(samples: list, best_attack: dict) -> list:
    """전투력 회귀 단계들 (지금 모델 → 계수 풀기 → 능력치 → 각인 → 그리드 → 직업 → 가정 비교)"""
    target = np.log(column(samples, 'power'))                                      # ln(실제 전투력)
    built = power_terms(samples, best_attack)                                      # 로그 항
    terms = built['terms']                                                         # 효과별 항
    fits = [describe_fit('0. 지금 상대 모델 (모든 계수 1, 절편만)', [], [], target, sum(terms.values()))]   # 고정 모델
    names, columns = list(terms.keys()), list(terms.values())                      # 항 이름 · 값
    fits.append(describe_fit('1. 계수 풀기 (효과별)', names, columns, target))       # 계수 자유
    stat_names = ['치명 (포인트)', '특화 (포인트)', '신속 (포인트)']                   # 능력치 항 이름
    stat_columns = [column(samples, key) for key in ('crit', 'spec', 'swift')]     # 능력치 열
    names, columns = names + stat_names, columns + stat_columns                    # 능력치 추가
    fits.append(describe_fit('2. + 치명 · 특화 · 신속', names, columns, target))     # 능력치 단계
    names = names + ['각인 Level 합', '각인 EnhanceLevel 합']                         # 각인 이름 추가
    columns = columns + [column(samples, 'engraving_level_sum'), column(samples, 'engraving_enhance_sum')]   # 각인 열 추가
    fits.append(describe_fit('3. + 각인', names, columns, target))                  # 각인 단계
    grid_names = ['그리드 추가 피해 (로그)', '그리드 보스 피해 (로그)', '그리드 코어 포인트 합']   # 그리드 항 이름
    grid_columns = [np.log1p(column(samples, 'grid_additional_percent') / PERCENT), np.log1p(column(samples, 'grid_boss_percent') / PERCENT), column(samples, 'grid_core_points')]   # 그리드 열
    names, columns = names + grid_names, columns + grid_columns                    # 그리드 추가
    fits.append(describe_fit('4. + 아크 그리드', names, columns, target))            # 그리드 단계
    extra_names, extra_columns = class_columns(samples)                            # 직업 열
    if extra_names and len(samples) >= SAMPLES_PER_PARAMETER * (len(names) + len(extra_names) + 1) // 2:   # 직업까지 넣을 만큼 샘플이 있으면
        fits.append(describe_fit('5. + 직업 고정 효과', names + extra_names, columns + extra_columns, target))   # 직업 단계
    fits.append(describe_fit('6. + 아크 패시브 노드 피해', names + ['노드 피해 (로그)'], columns + [column(samples, 'ark_node_damage_log')], target))   # 아크 패시브 노드 단계
    gem_index = names.index('보석 피해량 (피해 칸 평균)')                            # 보석 피해 평균 항 위치
    slot_columns = list(columns)                                                   # 스킬별 보석 단계 열
    slot_columns[gem_index] = column(samples, 'gem_damage_slot_log')               # 평균 대신 스킬별 피해 합 ÷ 11
    fits.append(describe_fit('8. 보석을 스킬별로 (피해 합 ÷ 11 + 가속 합 ÷ 11)', [name if index != gem_index else '보석 피해 (스킬별 합 ÷ 11)' for index, name in enumerate(names)] + ['보석 가속 (스킬별 합 ÷ 11)'],   # 스킬별 보석 단계
                             slot_columns + [column(samples, 'gem_haste_slot_log')], target))
    counts = Counter(f"{sample['class']}/{sample['title']}" for sample in samples)   # 직업 각인(칭호)별 수
    styles = [name for name, count in counts.most_common() if count >= MIN_CLASS_SAMPLES][1:]   # 쓸 수 있는 칭호 (첫 칭호는 기준)
    style_columns = [np.array([1.0 if f"{sample['class']}/{sample['title']}" == name else 0.0 for sample in samples]) for name in styles]   # 칭호 표시 열
    if styles:                                                                     # 칭호가 있으면
        fits.append(describe_fit('7. + 직업 각인(칭호) 고정 효과', names + [f'칭호: {name}' for name in styles], columns + style_columns, target))   # 칭호 단계
    # 가정 검증: 공격력 한 덩어리 + 스킬 합산 / 곱
    attack = built['full_attack']                                                  # 전체 공격력 로그
    common_names = ['보석 피해량', '기량'] + stat_names + grid_names                  # 공통 항 이름
    common = [np.log(column(samples, 'gem_damage_mean')), np.log1p(column(samples, 'prowess') * PROWESS_PER_POINT)] + stat_columns + grid_columns   # 공통 항
    fits.append(describe_fit('A. 공격력 한 덩어리 + 스킬 합산', ['공격력 (로그)', '스킬 합산'] + common_names,   # 합산 가정
                             [attack, np.log1p(column(samples, 'skill_percent') / PERCENT)] + common, target))
    fits.append(describe_fit('B. 공격력 한 덩어리 + 스킬 위력 · 피해 따로 (곱 가정)', ['공격력 (로그)', '스킬 위력', '스킬 피해'] + common_names,   # 곱 가정
                             [attack, np.log1p(column(samples, 'skill_power') / PERCENT), np.log1p(column(samples, 'skill_damage') / PERCENT)] + common, target))
    return fits                                                                    # 단계 결과


def grid_stage_columns(samples: list, best_attack: dict) -> tuple:
    """단계 4(+ 아크 그리드)와 같은 항 이름 · 열 (이상치 조사 · 정제 회귀용)"""
    terms = power_terms(samples, best_attack)['terms']                             # 효과별 로그 항
    names = list(terms.keys()) + ['치명 (포인트)', '특화 (포인트)', '신속 (포인트)', '각인 Level 합', '각인 EnhanceLevel 합',   # 항 이름
                                  '그리드 추가 피해 (로그)', '그리드 보스 피해 (로그)', '그리드 코어 포인트 합']
    columns = list(terms.values()) + [column(samples, key) for key in ('crit', 'spec', 'swift', 'engraving_level_sum', 'engraving_enhance_sum')]   # 효과 · 능력치 · 각인 열
    columns += [np.log1p(column(samples, 'grid_additional_percent') / PERCENT), np.log1p(column(samples, 'grid_boss_percent') / PERCENT), column(samples, 'grid_core_points')]   # 그리드 열
    return names, columns                                                          # 이름 · 열


def investigate_outliers(samples: list, best_attack: dict) -> dict:
    """이상치 조사: 보석 정보 유무 · 아이템 레벨 구간별 잔차, 정제 구간 최소제곱 vs 로버스트, 극단 이상치 목록"""
    names, columns = grid_stage_columns(samples, best_attack)                      # 단계 4 항
    target = np.log(column(samples, 'power'))                                      # ln(실제 전투력)
    _, _, residual = ols(columns, target)                                          # 단계 4 잔차
    model = np.log(attack_model(samples, best_attack['form'], best_attack['beta'], best_attack['flat_first']))   # 공격력 모델 로그
    attack_residual = np.log(np.clip(column(samples, 'profile_attack'), 1.0, None)) - model   # 프로필 공격력 잔차
    attack_residual -= np.median(attack_residual)                                  # 상수 빼기
    gems = column(samples, 'gem_count')                                            # 보석 칸 수
    levels = column(samples, 'item_level')                                         # 아이템 레벨

    def group(mask) -> dict:                                                       # 묶음 요약
        values = residual[mask]                                                    # 묶음 잔차
        return {'count': int(mask.sum()), 'sd': float(np.std(values) * PERCENT) if mask.any() else 0.0,   # 수 · 표준편차
                'median_abs': float(np.median(np.abs(values)) * PERCENT) if mask.any() else 0.0}   # 절대 중앙값

    clean = (gems > 0) & (levels >= CLEAN_ITEM_LEVEL)                              # 정제 구간 (보석 정보 있음 · 1740 이상)
    clean_columns = [values[clean] for values in columns]                          # 정제 열
    clean_target = target[clean]                                                   # 정제 목표
    clean_robust = huber(clean_columns, clean_target)                              # 정제 구간 로버스트 계수
    stable_set, compared, folder = stable_files()                                  # 두 번 다 같은 파일
    stable = np.array([sample['file'] in stable_set for sample in samples])         # 두 번 다 같은 샘플
    stable_clean = clean & stable                                                  # 정제 구간 ∩ 두 번 다 같음
    stable_result = None                                                           # 두 번 다 같은 캐릭터 회귀 결과
    if stable_clean.sum() >= SAMPLES_PER_PARAMETER * (len(names) + 1):             # 계수 수에 비해 샘플이 충분하면
        stable_columns = [values[stable_clean] for values in columns]              # 열
        stable_target = target[stable_clean]                                       # 목표
        stable_robust = huber(stable_columns, stable_target)                       # 로버스트 계수
        stable_result = {'count': int(stable_clean.sum()), 'ols': cross_validate(stable_columns, stable_target, np.zeros(int(stable_clean.sum()))),   # 수 · 최소제곱
                         'robust': robust_cross_validate(stable_columns, stable_target),   # 로버스트
                         'coefficients': {'절편': float(stable_robust[0]), **{name: float(stable_robust[index + 1]) for index, name in enumerate(names)}}}   # 계수
    extreme = np.where(np.abs(residual) > EXTREME_RESIDUAL)[0]                     # 극단 이상치
    extreme_rows = [{'file': samples[index]['file'], 'class': samples[index]['class'], 'item_level': float(levels[index]),   # 파일(해시) · 직업 · 레벨
                     'power': float(column(samples, 'power')[index]), 'residual': float(np.expm1(residual[index]) * PERCENT),   # 전투력 · 잔차 %
                     'attack_residual': float(np.expm1(attack_residual[index]) * PERCENT), 'gems': int(gems[index])}   # 공격력 잔차 % · 보석 칸
                    for index in extreme[np.argsort(residual[extreme])]]
    return {'attack_sd': float(np.std(attack_residual) * PERCENT), 'power_sd': float(np.std(residual) * PERCENT),   # 공격력 · 전투력 잔차 퍼짐
            'correlation': float(np.corrcoef(residual, attack_residual)[0, 1]),   # 둘의 상관
            'gem_missing': group(gems == 0), 'gem_present': group(gems > 0),       # 보석 정보 유무
            'bands': [(low, high, group((levels >= low) & (levels < high))) for low, high in ITEM_LEVEL_BANDS],   # 레벨 구간
            'clean_count': int(clean.sum()), 'clean_ols': cross_validate(clean_columns, clean_target, np.zeros(int(clean.sum()))),   # 정제 구간 최소제곱
            'clean_robust': robust_cross_validate(clean_columns, clean_target),    # 정제 구간 로버스트
            'clean_coefficients': {'절편': float(clean_robust[0]), **{name: float(clean_robust[index + 1]) for index, name in enumerate(names)}},   # 정제 로버스트 계수
            'extreme': extreme_rows,                                               # 극단 이상치
            'recheck': {'folder': folder, 'compared': compared, 'stable': len(stable_set), 'dealer_stable': int(stable.sum())},   # 다시 받기 비교
            'stable': stable_result}                                               # 두 번 다 같은 캐릭터 회귀


# ===================== 서포터 회귀 =====================

def support_stages(samples: list) -> list:
    """서포터 단계별 항 → [(단계 이름, 항 이름들, 열들)] (앞 단계에 차례로 더함)"""
    def percent_log(*keys):                                                        # % 합 → 로그 배율
        return np.log1p(sum(column(samples, key) for key in keys) / PERCENT)
    groups = [('1. 프로필 공격력', [('프로필 공격력 (로그)', np.log(column(samples, 'profile_attack')))]),
              ('2. + 마력 주입 지원 줄', [('스킬 피해 · 위력 지원 (합산)', percent_log('support_skill_damage', 'support_skill_power'))]),
              ('3. + 아크 그리드 지원 효과', [('아군 피해 강화', percent_log('grid_ally_damage_percent')), ('아군 공격 강화', percent_log('grid_ally_attack_percent')), ('낙인력', percent_log('grid_brand_percent'))]),
              ('4. + 보석 레벨 합', [('피해 칸 레벨 합 ÷ 100', column(samples, 'damage_gem_level_sum') / PERCENT), ('가속 칸 레벨 합 ÷ 100', column(samples, 'haste_gem_level_sum') / PERCENT)]),
              ('5. + 그리드 코어 포인트', [('코어 포인트 합 ÷ 100', column(samples, 'grid_core_points') / PERCENT)]),
              ('6. + 각인', [('각인 Level 합', column(samples, 'engraving_level_sum')), ('각인 EnhanceLevel 합', column(samples, 'engraving_enhance_sum'))])]   # 단계별 항
    stages, names, columns = [], [], []                                            # 결과 · 쌓인 항
    for label, items in groups:                                                    # 단계마다
        names, columns = names + [name for name, _ in items], columns + [values for _, values in items]   # 항 더하기
        stages.append((label, names, columns))                                     # 단계 저장
    return stages                                                                  # 단계 목록


def repeated_cross_validate(columns: list, target, repeats: int = SUPPORT_REPEATS) -> dict:
    """나누기를 바꿔 가며 되풀이한 5겹 교차검증 (Huber) → 중앙값 · 90% 지점 평균"""
    medians, tails = [], []                                                        # 반복별 결과
    design = np.column_stack([np.ones(len(target))] + list(columns))               # 설계 행렬
    for repeat in range(repeats):                                                  # 반복마다
        order = np.random.default_rng(RANDOM_SEED + repeat).permutation(len(target))   # 새로 섞음
        errors = np.zeros(len(target))                                             # 로그 오차
        for fold in range(FOLD_COUNT):                                             # 겹마다
            test = order[fold::FOLD_COUNT]                                         # 시험 샘플
            train = np.setdiff1d(order, test)                                      # 학습 샘플
            errors[test] = target[test] - design[test] @ huber([values[train] for values in columns], target[train])   # 시험 오차
        percent = np.abs(np.expm1(errors)) * PERCENT                               # 오차 %
        medians.append(np.median(percent)); tails.append(np.percentile(percent, P90))   # 반복 결과
    return {'median': float(np.mean(medians)), 'p90': float(np.mean(tails))}       # 평균


def fit_supporters(samples: list) -> dict:
    """서포터 회귀: 단계별 교차검증 · 정제 구간 계수(부트스트랩 오차) · 직업 하나 빼기 · 학습 곡선 · 큰 이상치"""
    clean = [sample for sample in samples if sample['numbers']['gem_count'] > 0 and sample['numbers']['item_level'] >= CLEAN_ITEM_LEVEL]   # 정제 구간
    result = {'count': len(samples), 'clean_count': len(clean), 'classes': dict(Counter(sample['class'] for sample in samples)), 'clean_classes': dict(Counter(sample['class'] for sample in clean))}   # 표본 수
    if len(clean) < SAMPLES_PER_PARAMETER * 2: return result                       # 너무 적으면 수만
    target_all, target = np.log(column(samples, 'power')), np.log(column(clean, 'power'))   # ln(실제 전투력)
    result['stages'] = [{'label': label, 'parameters': len(names), 'all': repeated_cross_validate(all_columns, target_all), 'clean': repeated_cross_validate(clean_columns, target)}   # 단계별 결과
                        for (label, names, all_columns), (_, _, clean_columns) in zip(support_stages(samples), support_stages(clean))]
    _, names, columns = support_stages(clean)[-1]                                  # 마지막 단계 항
    coefficient = huber(columns, target)                                           # 계수
    generator = np.random.default_rng(RANDOM_SEED)                                 # 고정 씨앗
    draws = []                                                                     # 부트스트랩 계수
    for _ in range(BOOTSTRAP_COUNT):                                               # 반복
        picked = generator.integers(0, len(target), len(target))                   # 다시 뽑기
        draws.append(huber([values[picked] for values in columns], target[picked]))   # 계수
    error = np.std(np.array(draws), axis=0)                                        # 계수 오차
    result['intercept'] = float(coefficient[0])                                    # 절편
    result['rows'] = [{'name': name, 'value': float(coefficient[index + 1]), 'se': float(error[index + 1])} for index, name in enumerate(names)]   # 계수 줄
    design = np.column_stack([np.ones(len(target))] + columns)                     # 설계 행렬
    classes = np.array([sample['class'] for sample in clean])                      # 직업
    result['leave_class'] = []                                                     # 직업 하나 빼기
    for name in sorted(set(classes)):                                              # 직업마다
        train, test = classes != name, classes == name                             # 나머지로 맞추고 이 직업으로 시험
        residual = target[test] - design[test] @ huber([values[train] for values in columns], target[train])   # 시험 오차
        result['leave_class'].append({'class': name, 'count': int(test.sum()), 'median': float(np.median(np.abs(np.expm1(residual))) * PERCENT), 'bias': float(np.expm1(np.median(residual)) * PERCENT)})   # 오차 · 치우침
    result['curve'] = []                                                           # 학습 곡선
    for ratio in SUPPORT_CURVE:                                                    # 비율마다
        count, values = int(len(target) * ratio), []                               # 표본 수 · 결과
        for _ in range(SUPPORT_REPEATS):                                           # 뽑기 반복
            picked = generator.choice(len(target), count, replace=False)           # 일부 뽑기
            values.append(repeated_cross_validate([item[picked] for item in columns], target[picked], 1))   # 교차검증
        result['curve'].append({'count': count, 'median': float(np.mean([item['median'] for item in values])), 'p90': float(np.mean([item['p90'] for item in values]))})   # 평균
    residual = target - design @ coefficient                                       # 전체 잔차
    result['outliers'] = [{'file': clean[index]['file'], 'class': clean[index]['class'], 'item_level': clean[index]['numbers']['item_level'], 'power': clean[index]['numbers']['power'],
                           'residual': float(np.expm1(residual[index]) * PERCENT)} for index in np.argsort(-np.abs(residual)) if abs(np.expm1(residual[index])) > 0.10]   # 10% 넘게 빗나간 캐릭터
    return result                                                                  # 결과


def format_supporters(result: dict) -> list:
    """서포터 회귀 → 마크다운 줄들"""
    listing = lambda counts: ' · '.join(f'{name} {count}' for name, count in counts.items())   # 직업별 수 글자
    lines = ['## 7. 서포터 회귀', '', f"- 전체 {result['count']}명 ({listing(result['classes'])})", f"- 정제 구간 {result['clean_count']}명 ({listing(result['clean_classes'])})", '']   # 표본
    if 'stages' not in result: return lines + ['- 표본이 부족해 회귀를 건너뜀', '']   # 부족
    lines += [f'교차검증 오차 (Huber, 나누기 {SUPPORT_REPEATS}번 평균, 중앙값 / 90% 지점):', '', '| 단계 | 계수 수 | 전체 | 정제 구간 |', '|---|---|---|---|']   # 단계 표
    lines += [f"| {item['label']} | {item['parameters']} | {item['all']['median']:.2f}% / {item['all']['p90']:.2f}% | {item['clean']['median']:.2f}% / {item['clean']['p90']:.2f}% |" for item in result['stages']]
    lines += ['', '### 정제 구간 마지막 단계 계수 (± 부트스트랩 오차)', '', '| 항 | 계수 | 오차 |', '|---|---|---|']   # 계수 표
    lines += [f"| {row['name']} | {row['value']:.4g} | {row['se']:.2g} |" for row in result['rows']]
    lines += ['', '### 직업 하나를 빼고 맞춘 뒤 그 직업으로 시험', '', '| 직업 | 표본 | 오차 중앙값 | 치우침 (실제 − 예측) |', '|---|---|---|---|']   # 직업 빼기 표
    lines += [f"| {item['class']} | {item['count']} | {item['median']:.2f}% | {item['bias']:+.2f}% |" for item in result['leave_class']]
    lines += ['', '### 표본 수별 오차 (정제 구간에서 일부만 뽑음)', '', '| 표본 | 오차 중앙값 | 90% 지점 |', '|---|---|---|']   # 학습 곡선 표
    lines += [f"| {item['count']} | {item['median']:.2f}% | {item['p90']:.2f}% |" for item in result['curve']]
    lines += ['', f"### 10% 넘게 빗나간 캐릭터 ({len(result['outliers'])}명)", '', '| 파일 | 직업 | 아이템 레벨 | 전투력 | 잔차 |', '|---|---|---|---|---|']   # 이상치 표
    return lines + [f"| {row['file']} | {row['class']} | {row['item_level']:.1f} | {row['power']:,.0f} | {row['residual']:+.0f}% |" for row in result['outliers']] + ['']   # 줄 목록


# ===================== 보고서 =====================

def format_fit(fit: dict) -> list:
    """회귀 하나 → 마크다운 줄들"""
    validation = fit['validation']                                                 # 교차검증
    lines = [f"#### {fit['label']}", '',                                           # 제목
             f"- 샘플 {fit['count']}명 · 잔차 표준편차 {fit['residual_sd']:.2f}% · 5겹 교차검증 오차 중앙값 {validation['median']:.2f}% · 90% 지점 {validation['p90']:.2f}% · 3σ 밖 {validation['outliers']}명"
             + (' · **샘플 부족 (계수 수 대비)**' if fit['shortage'] else ''), '']  # 요약
    if fit['rows']:                                                                # 계수가 있으면 표
        lines += ['| 항 | 계수 | 표준오차 | 퍼진 샘플 | 비고 |', '|---|---|---|---|---|']   # 표 머리
        for row in fit['rows']:                                                    # 계수마다
            lines.append(f"| {row['name']} | {row['value']:.4g} | {row['se']:.2g} | {row['varying']} | {'' if row['enough'] else '샘플 부족'} |")   # 표 줄
        lines.append('')                                                           # 빈 줄
    return lines                                                                   # 줄 반환


def verdict_fixed(fit: dict) -> list:
    """고정 계수 검증 (보석 · 위상 · 마력 주입 · 연마 · 기량 계수가 1 근처인지)"""
    lines = ['| 항 | 계수 (±표준오차) | 판정 |', '|---|---|---|']                     # 표 머리
    for row in fit['rows']:                                                        # 계수마다
        if not row['enough']: judge = '샘플 부족'                                    # 퍼진 샘플이 모자람
        elif abs(row['value'] - 1.0) <= FIXED_COEFFICIENT_TOLERANCE: judge = '1 근처 (가정 맞음)'   # 1 근처
        elif abs(row['value'] - 1.0) <= SE_MULTIPLIER * row['se'] + FIXED_COEFFICIENT_TOLERANCE: judge = '1과 구분 안 됨 (표준오차 큼)'   # 불확실
        else: judge = '1에서 벗어남 (가정 다시 볼 것)'                                # 벗어남
        lines.append(f"| {row['name']} | {row['value']:.3f} ± {row['se']:.3f} | {judge} |")   # 표 줄
    return lines                                                                   # 줄 반환


def format_outliers(report: dict) -> list:
    """이상치 조사 → 마크다운 줄들"""
    lines = ['## 5. 이상치 조사 (단계 4 잔차 기준)', '',                               # 절
             f"- 프로필 공격력 잔차 표준편차 {report['attack_sd']:.2f}% · 전투력 잔차 {report['power_sd']:.2f}% · 상관 {report['correlation']:.2f} → 공격력 읽기는 맞고, 전투력 쪽에만 퍼짐이 있음",
             f"- 보석 정보 없음(스킬 보석 칸 0): {report['gem_missing']['count']}명 · 잔차 표준편차 {report['gem_missing']['sd']:.1f}% · 절대 중앙값 {report['gem_missing']['median_abs']:.2f}%",
             f"- 보석 정보 있음: {report['gem_present']['count']}명 · 잔차 표준편차 {report['gem_present']['sd']:.1f}% · 절대 중앙값 {report['gem_present']['median_abs']:.2f}%", '',
             '| 아이템 레벨 | 샘플 | 잔차 표준편차 | 절대 중앙값 |', '|---|---|---|---|']
    for low, high, item in report['bands']:                                        # 구간마다
        label = f'{low:.0f} 이상' if high >= 9999.0 else f'{low:.0f} ~ {high:.0f}'   # 구간 글자
        lines.append(f"| {label} | {item['count']} | {item['sd']:.1f}% | {item['median_abs']:.2f}% |")   # 표 줄
    lines += ['', f"### 정제 구간 (보석 정보 있음 · 아이템 레벨 {CLEAN_ITEM_LEVEL:.0f} 이상, {report['clean_count']}명)", '',
              f"- 최소제곱: 교차검증 오차 중앙값 {report['clean_ols']['median']:.2f}% · 90% 지점 {report['clean_ols']['p90']:.2f}%",
              f"- 로버스트(Huber): 교차검증 오차 중앙값 {report['clean_robust']['median']:.2f}% · 90% 지점 {report['clean_robust']['p90']:.2f}%", '',
              f"### 두 번 다 같은 캐릭터 (다시 받기 {report['recheck']['folder'] or '없음'}: 비교 {report['recheck']['compared']}명 · 같음 {report['recheck']['stable']}명 · 그중 딜러 {report['recheck']['dealer_stable']}명)", '']
    if report['stable']:                                                           # 결과가 있으면
        lines += [f"- 정제 구간 ∩ 두 번 다 같음 {report['stable']['count']}명",
                  f"- 최소제곱: 교차검증 오차 중앙값 {report['stable']['ols']['median']:.2f}% · 90% 지점 {report['stable']['ols']['p90']:.2f}%",
                  f"- 로버스트(Huber): 교차검증 오차 중앙값 {report['stable']['robust']['median']:.2f}% · 90% 지점 {report['stable']['robust']['p90']:.2f}%"]
    else:                                                                          # 샘플 부족 · 다시 받기 없음
        lines.append('- 다시 받은 샘플이 부족해 회귀를 건너뜀')
    lines += ['', f"### 극단 이상치 (|잔차| > {EXTREME_RESIDUAL * PERCENT:.0f}%, {len(report['extreme'])}명)", '',
              '| 파일 | 직업 | 아이템 레벨 | 전투력 | 전투력 잔차 | 공격력 잔차 | 보석 칸 |', '|---|---|---|---|---|---|---|']
    for row in report['extreme']:                                                  # 이상치마다 (이름 없이 해시 파일명)
        lines.append(f"| {row['file']} | {row['class']} | {row['item_level']:.1f} | {row['power']:,.0f} | {row['residual']:+.0f}% | {row['attack_residual']:+.0f}% | {row['gems']} |")
    return lines + ['']                                                            # 줄 목록


def write_outputs(samples: list, attack_fit: dict, all_fits: list, high_fits: list, high_count: int, outliers: dict, supporter_fit: dict) -> None:
    """보고서 · 계수 후보 파일 쓰기"""
    dealers = [sample for sample in samples if not sample['supporter']]            # 딜러
    supporters = len(samples) - len(dealers)                                       # 서포터 수
    classes = Counter(sample['class'] for sample in dealers)                       # 딜러 직업 분포
    support_classes = Counter(sample['class'] for sample in samples if sample['supporter'])   # 서포터 직업 분포
    best = attack_fit['best']                                                      # 프로필 공격력 최선
    best_fit = min(all_fits, key=lambda fit: fit['validation']['median'])          # 교차검증이 가장 좋은 단계
    use_stable = bool(outliers['stable']) and outliers['stable']['count'] >= MIN_STABLE_SAMPLES   # 두 번 다 같은 캐릭터 결과를 기준으로 쓸지
    robust = outliers['stable']['robust'] if use_stable else outliers['clean_robust']   # 판단 기준 로버스트 결과
    ready = robust['median'] < APP_READY_MEDIAN and robust['p90'] < APP_READY_P90   # 앱에 넣을 만한지 (정제 구간 로버스트 기준)
    thin_classes = [name for name, count in classes.items() if count < MIN_CLASS_SAMPLES]   # 직업 효과를 못 넣는 직업
    lines = ['# 2부 전투력 계수 맞추기 보고서', '',                                     # 제목
             f"- 작성: {time.strftime('%Y-%m-%d %H:%M')} · 스크립트 tools/Fit-Phase2Combat.py · 입력 Verify/combat_phase2/armory (이름 표 제외)",   # 작성 정보
             f"- 샘플: 전체 {len(samples)}명 (딜러 {len(dealers)} · 서포터 {supporters}), 아이템 레벨 {MIN_ITEM_LEVEL:.0f} 이상 · 전투력 있는 캐릭터만 · 상위({HIGH_ITEM_LEVEL:.0f}+) 딜러 {high_count}명",   # 샘플 수
             f"- 딜러 직업 분포 ({len(classes)}직업): " + ', '.join(f'{name} {count}' for name, count in classes.most_common()),   # 직업 분포
             f"- 서포터 직업 분포: " + (', '.join(f'{name} {count}' for name, count in support_classes.most_common()) or '없음') + ' (1차 회귀에서 뺌)',   # 서포터 분포
             f"- 직업 효과를 넣기엔 적은 직업 ({MIN_CLASS_SAMPLES}명 미만): " + (', '.join(sorted(thin_classes)) or '없음'), '',   # 부족 직업
             '## 1. 프로필 공격력으로 공격 증폭력 β 찾기', '',                          # 절
             '프로필 Stats "공격력"을 공격력 모델 × 상수로 설명 (ln 기울기 1 고정, β 격자 탐색). 형태 · 고정 기본 공격력 순서별 결과:', '',   # 설명
             '| 증폭력 형태 | 고정 기본 공격력 순서 | β | 잔차 표준편차 | 상수(ln) | 자유 기울기 |', '|---|---|---|---|---|---|']   # 표 머리
    for item in attack_fit['all']:                                                 # 결과마다
        order = '(기본 + 고정) × (1 + %)' if item['flat_first'] else '기본 × (1 + %) + 고정'   # 순서 글자
        lines.append(f"| {item['form']} | {order} | {item['beta']:.4g} | {item['sd_percent']:.2f}% | {item['offset']:.4f} | {item['free_slope']:.3f} ± {item['free_slope_se']:.3f} |")   # 표 줄
    lines += ['', f"→ 최선: {best['form']} · β = {best['beta']:.4g} (MULTIPLY 형태면 증폭력 {AMPLIFY_EXAMPLE:,.0f} → 공격력 +{best['beta'] * AMPLIFY_EXAMPLE * PERCENT:.1f}%)", '',   # 최선 요약
              '## 2. 실제 전투력 회귀 (딜러 전체)', '']                                  # 절
    for fit in all_fits: lines += format_fit(fit)                                  # 단계마다
    lines += ['## 3. 고정 계수 검증 (단계 1: 효과별 계수 풀기, 지금 상대 모델이면 모두 1)', ''] + verdict_fixed(all_fits[1]) + ['']   # 고정 계수 검증
    lines += [f'## 4. 상위 구간 (아이템 레벨 {HIGH_ITEM_LEVEL:.0f} 이상) 같은 단계', '']   # 상위 구간 절
    for fit in high_fits: lines += format_fit(fit)                                 # 상위 구간 단계
    if high_fits: lines += ['상위 구간 고정 계수 검증:', ''] + verdict_fixed(high_fits[1]) + ['']   # 상위 구간 검증
    lines += format_outliers(outliers)                                             # 이상치 조사
    lines += ['## 6. 판단', '',                                                     # 판단 절
              f"- 딜러 전체에서 교차검증이 가장 좋은 단계: {best_fit['label']} (오차 중앙값 {best_fit['validation']['median']:.2f}% · 90% {best_fit['validation']['p90']:.2f}%)",   # 최선 단계
              f"- 판단 기준 ({'정제 구간 ∩ 두 번 다 같음' if use_stable else '정제 구간'}, 로버스트): 오차 중앙값 {robust['median']:.2f}% · 90% {robust['p90']:.2f}%",   # 판단 기준
              f"- 앱 반영 기준 (중앙값 < {APP_READY_MEDIAN}% · 90% < {APP_READY_P90}%): {'충족' if ready else '미충족 → 아직 앱에 넣지 않음'}", '']   # 기준 충족 여부
    lines += format_supporters(supporter_fit)                                      # 서포터 회귀
    with open(REPORT_PATH, 'w', encoding='utf-8') as handle: handle.write('\n'.join(lines) + '\n')   # 보고서 저장

    candidate = {                                                                  # 앱 후보 계수
        'generatedAt': time.strftime('%Y-%m-%dT%H:%M:%S'),                         # 작성 시각
        'sampleCount': {'total': len(samples), 'dealer': len(dealers), 'supporter': supporters, 'dealerHighItemLevel': high_count},   # 샘플 수
        'appReady': bool(ready),                                                   # 앱에 넣을 만한지
        'profileAttack': best,                                                     # 프로필 공격력 최선 (증폭력 형태 · β)
        'powerFits': [{'label': fit['label'], 'count': fit['count'], 'intercept': fit['intercept'], 'validation': fit['validation'],   # 전투력 단계별
                       'coefficients': {row['name']: {'value': row['value'], 'se': row['se'], 'enough': row['enough']} for row in fit['rows']}} for fit in all_fits],
        'supporter': supporter_fit,                                                # 서포터 회귀 (정제 구간 계수 · 교차검증)
        'stableRobust': outliers['stable'],                                        # 두 번 다 같은 캐릭터 로버스트 (없으면 null)
        'cleanRobust': {'itemLevelMin': CLEAN_ITEM_LEVEL, 'count': outliers['clean_count'], 'validation': robust, 'coefficients': outliers['clean_coefficients']},   # 정제 구간 로버스트
        'note': '분석 후보값. data/ · 앱 코드에는 아직 넣지 않음 (2부 상대 모델 검증용).'   # 안내
    }
    with open(COEFFICIENTS_PATH, 'w', encoding='utf-8') as handle: json.dump(candidate, handle, ensure_ascii=False, indent=2)   # 계수 후보 저장


def main() -> int:
    """특징 추출 → 프로필 공격력 β → 전투력 회귀 → 보고서"""
    sys.stdout.reconfigure(encoding='utf-8')                                       # 한글 출력
    if not os.path.isdir(ARMORY_DIR):                                              # 입력 폴더가 없으면
        print('무기고 폴더가 없어요: Verify/combat_phase2/armory')                   # 안내
        return EXIT_ERROR                                                          # 실행 오류
    samples = load_samples()                                                       # 특징 목록
    dealers = [sample for sample in samples if not sample['supporter']]            # 딜러만 1차 회귀
    if len(dealers) < SAMPLES_PER_PARAMETER * 2:                                   # 너무 적으면
        print(f'딜러 샘플이 {len(dealers)}명뿐이라 회귀를 건너뛰어요.')                # 안내
        return EXIT_ERROR                                                          # 실행 오류
    attack_fit = fit_profile_attack(dealers)                                       # 프로필 공격력 β
    all_fits = run_power_fits(dealers, attack_fit['best'])                         # 전투력 회귀 (딜러 전체)
    high = [sample for sample in dealers if sample['numbers']['item_level'] >= HIGH_ITEM_LEVEL]   # 상위 구간
    high_fits = run_power_fits(high, attack_fit['best'])[:2] if len(high) >= SAMPLES_PER_PARAMETER * 2 else []   # 상위 구간 (고정 · 계수 풀기만)
    outliers = investigate_outliers(dealers, attack_fit['best'])                   # 이상치 조사 · 정제 회귀
    supporter_fit = fit_supporters([sample for sample in samples if sample['supporter']])   # 서포터 회귀
    write_outputs(samples, attack_fit, all_fits, high_fits, len(high), outliers, supporter_fit)   # 결과 쓰기
    print(f'샘플 {len(samples)}명 (딜러 {len(dealers)}) → {os.path.relpath(REPORT_PATH, ROOT)} · {os.path.relpath(COEFFICIENTS_PATH, ROOT)}')   # 완료 안내 (이름 · 키 없음)
    return EXIT_OK                                                                 # 성공


if __name__ == '__main__':                                                         # 직접 실행할 때만
    sys.exit(main())                                                               # 종료 코드로 끝냄
