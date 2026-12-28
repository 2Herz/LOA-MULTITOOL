"""
2부 전투력 추정 계수 검증: 같은 캐릭터의 바꾸기 전 / 후 무기고 쌍으로 앱의 상대 모델을 시험

- 입력: Verify/combat_phase2/armory (먼저 받은 것) · recheck/<날짜> (다시 받은 것, Collect-Phase2Armory.py --recheck)
- 대상: 보석 정보 있음 · 아이템 레벨 1740 이상 · 각인과 아크 그리드가 그대로 · 장비나 보석이 바뀐 캐릭터
- 비교: 예상 배율(목표 ÷ 현재) 대 실제 전투력 배율
- 출력: Verify/combat_phase2/pair_report.md (캐릭터 이름 없음)

사용: python tools/Check-Phase2Pairs.py [--recheck 2026-12-25]
"""
import argparse
import glob
import importlib.util
import json
import os
import re

import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))                  # 프로젝트 폴더
DATA_DIR = os.path.join(ROOT, 'Verify', 'combat_phase2')                            # 수집 폴더
REPORT_PATH = os.path.join(DATA_DIR, 'pair_report.md')                              # 보고서
AMPLIFY_RATE = 7e-5                                                                 # 공격 증폭력 1당 공격력 배율
SKILL_POWER_EXPONENT = 1.3                                                          # 스킬 위력 지수 (딜러)
SKILL_DAMAGE_EXPONENT = 1.0                                                         # 스킬 피해 지수 (딜러)
GEM_LOGS = (0, 0, 0.0020, 0.0060, 0.0100, 0.0140, 0.0180, 0.0224, 0.0268, 0.0306, 0.0346, 0.0389, 0.0414)   # 보석 한 개의 로그 배율 (딜러, 1 ~ 12레벨, 피해 · 가속 같음)
POLISH_SPECIAL_RATE = 0.0002                                                        # 연마 특수 효과 1점의 로그 배율
POLISH_SPECIALS = {False: ('극대화', '숙련도'), True: ('가호', '성흔')}                 # 역할마다 세는 연마 특수 효과
WEAPON_TYPES = ('무기', '완갑', '인장', '성물')                                        # 기본 효과가 무기 공격력인 부위
SUPPORT_EXPONENT = 1.0                                                              # 지원 요소 지수 (서포터, 가중치는 아래에 따로)
SUPPORT_DAMAGE_WEIGHT, SUPPORT_POWER_WEIGHT = 3.0, 4.2                              # 1 + 3.0 × 스킬 피해 지원 + 4.2 × 스킬 위력 지원 (v1.24.2)
SUPPORT_GEM_RATE = 0.40                                                             # 보석 레벨 합 100당 로그 배율 (서포터)
MIN_ITEM_LEVEL = 1740.0                                                             # 검증 대상 최소 아이템 레벨
PERCENT = 100.0                                                                     # % 환산
MIN_CHANGE = 1e-6                                                                   # 이보다 작으면 안 바뀐 것
OUTLIER_WIDTH = 0.004                                                               # 계수 다시 맞출 때 이 로그 오차부터 무게를 줄임
OUTLIER_CUT = 8.0                                                                   # 폭의 이 배를 넘으면 뺌 (API 늦은 갱신)
FOLD_COUNT, REPEAT_COUNT = 5, 20                                                    # 교차검증 겹 · 반복
FIXED_KEYS = ('engraving_level_sum', 'engraving_enhance_sum', 'grid_additional_percent', 'grid_boss_percent', 'grid_core_points', 'grid_attack_percent',
              'grid_ally_damage_percent', 'grid_ally_attack_percent', 'grid_brand_percent')   # 그대로여야 하는 값 (앱에서 못 바꾸는 것)

GEAR_COUNT_ENGRAVING, CORE_COUNT = 5, 6                                             # 장착 각인 · 코어 수
MIN_CORE_POINT, MAX_EXTRA_POINT = 17, 3                                             # 코어 포인트 기준 · 그 위로 세는 최대 포인트
CORE_GRADES = ('고대', '유물')                                                       # 검증한 코어 등급
SETUP_NAMES = ('각인 슬롯 첫 레벨', '각인 슬롯 다음 레벨', '각인서 단계 합', '젬 1', '젬 2', '젬 3', '고대 코어 수', '코어 17P 초과 포인트')   # 각인 · 그리드 항
SETUP_GEMS = {False: ('grid_attack_percent', 'grid_boss_percent', 'grid_additional_percent'),
              True: ('grid_ally_damage_percent', 'grid_ally_attack_percent', 'grid_brand_percent')}   # 역할마다 세는 젬 효과
SETUP_RATES = {False: (0.0064, 0.0064, 0.0064, 1.0, 1.0, 1.0, 0.008, 0.0018), True: (0.0064, 0.0064, 0.0064, 0.9, 0.7, 0.3, 0.0099, 0.0013)}   # 앱 계수 (v1.24.0)


def load_fit():
    """회귀 도구를 모듈로 불러오기 (특징 추출을 같이 씀)"""
    spec = importlib.util.spec_from_file_location('phase2_fit', os.path.join(ROOT, 'tools', 'Fit-Phase2Combat.py'))   # 파일 이름에 '-'가 있어 직접 불러옴
    module = importlib.util.module_from_spec(spec); spec.loader.exec_module(module)   # 실행
    return module


def value(sample: dict, key: str) -> float:
    """특징 값 (없으면 0)"""
    return float(sample['numbers'].get(key, 0.0))


def percent_log(sample: dict, *keys) -> float:
    """% 합 → 로그 배율"""
    return float(np.log1p(sum(value(sample, key) for key in keys) / PERCENT))


def attack_log(sample: dict, with_amplify: bool) -> float:
    """공격력 요소 (로그). with_amplify면 공격 증폭력도 곱함"""
    base = (np.sqrt(max(value(sample, 'main_stat') * value(sample, 'weapon_attack'), 1.0) / 6.0) + value(sample, 'flat')) * (1.0 + value(sample, 'base_percent') / PERCENT)   # 기본 공격력
    return float(np.log(base) + (np.log1p(AMPLIFY_RATE * value(sample, 'amplify')) if with_amplify else 0.0))   # 증폭력


def enrich(fit, document: dict, sample: dict) -> dict:
    """특징에 보석 로그 합 · 연마 특수 합 · '장비 기본 효과 +%'를 더함"""
    numbers, supporter = sample['numbers'], sample['supporter']                    # 특징 · 역할
    levels = [int(re.sub(r'\D', '', str(skill[key].get('Level'))) or 0) for skill in document.get('ArmorySkills') or [] for key in ('DamageGem', 'HasteGem') if skill.get(key)]   # 보석 레벨
    numbers['gem_log'] = sum(GEM_LOGS[min(level, len(GEM_LOGS) - 1)] for level in levels)   # 보석 로그 합
    special, weapon, weapon_extra, main_extra = 0.0, 0.0, 0.0, 0.0                 # 특수 합 · 무기 공격력 합 · 늘어난 무기 공격력 · 늘어난 주스탯
    for item in document.get('ArmoryEquipment') or []:                             # 부위마다
        base, percent = '', 0.0                                                    # 기본 효과 글자 · 장비 기본 효과 %
        for head, body in fit.tooltip_boxes(json.loads(item.get('Tooltip') or '{}')):   # 상자마다
            text = fit.strip_tags(body)                                            # 태그 뺀 글자
            if fit.strip_tags(head).strip() == '기본 효과': base = text              # 기본 효과 상자
            found = re.search(r'장비 기본 효과 \+([\d.]+)', text)                    # 추가 효과 줄
            if found: percent = float(found.group(1)) / PERCENT                    # % → 비율
            if '[연마]' in head: special += sum(amount for name, amount, _ in fit.effect_lines(body) if name in POLISH_SPECIALS[supporter])   # 연마 특수
        found = re.search(r'무기 공격력 \+(\d+)' if item.get('Type') in WEAPON_TYPES else r'(?:힘|민첩|지능) \+(\d+)', base)   # 기본 효과 숫자
        amount = float(found.group(1)) if found else 0.0                           # 없으면 0
        if item.get('Type') in WEAPON_TYPES: weapon += amount; weapon_extra += amount * percent   # 무기 공격력
        else: main_extra += amount * percent                                       # 주스탯
    numbers['polish_special_role'] = special                                       # 역할에 맞는 특수 합
    if weapon > 0.0: numbers['weapon_attack'] *= 1.0 + weapon_extra / weapon       # 무기 공격력에 반영
    numbers['main_stat'] += main_extra                                             # 주스탯에 반영
    return sample


def previous_log(sample: dict) -> float:
    """v1.17.2 상대 모델 (비교용)"""
    return attack_log(sample, False) + percent_log(sample, 'skill_power', 'skill_damage') + float(np.log(max(value(sample, 'gem_damage_mean'), 1.0)))


def terms(sample: dict) -> list:
    """지수를 곱할 항 (공격력 · 증폭력 제외)"""
    if sample['supporter']:                                                        # 서포터: 지원 합 · 보석 레벨 합 · 연마 특수
        return [float(np.log1p((SUPPORT_DAMAGE_WEIGHT * value(sample, 'support_skill_damage') + SUPPORT_POWER_WEIGHT * value(sample, 'support_skill_power')) / PERCENT)), (value(sample, 'damage_gem_level_sum') + value(sample, 'haste_gem_level_sum')) / PERCENT, value(sample, 'polish_special_role')]
    return [percent_log(sample, 'skill_power'), percent_log(sample, 'skill_damage'), value(sample, 'gem_log'), value(sample, 'polish_special_role')]   # 딜러


def robust_fit(design, target):
    """크게 벗어난 쌍을 빼며 지수 맞추기 (절편 없음)"""
    weight = np.ones(len(target))                                                  # 무게
    for _ in range(100):                                                           # 되풀이
        scale = np.sqrt(weight)                                                    # 최소제곱 무게
        result = np.linalg.lstsq(design * scale[:, None], target * scale, rcond=None)[0]   # 지수
        error = np.abs(target - design @ result)                                   # 오차
        weight = np.where(error < OUTLIER_WIDTH, 1.0, OUTLIER_WIDTH / np.maximum(error, 1e-12)) * (error < OUTLIER_CUT * OUTLIER_WIDTH)   # 새 무게
    return result


def summarize(error) -> str:
    """로그 오차 → '중앙값 / 75% / 90%' 표 칸"""
    percent = np.abs(np.expm1(error)) * PERCENT                                    # 오차 %
    return ' | '.join(f'{number:.2f}%' for number in np.percentile(percent, (50, 75, 90)))


def check(title: str, pairs: list, exponents: tuple, names: tuple) -> list:
    """한 역할 검증 → 마크다운 줄"""
    attack = np.array([attack_log(after, True) - attack_log(before, True) for before, after in pairs])   # 공격력 · 증폭력 변화
    design = np.array([[b - a for a, b in zip(terms(before), terms(after))] for before, after in pairs])   # 항 변화
    target = np.array([np.log(value(after, 'power') / value(before, 'power')) for before, after in pairs])   # 실제 변화
    previous = np.array([previous_log(after) - previous_log(before) for before, after in pairs])   # 이전 앱 예상
    changed = (np.abs(attack) > MIN_CHANGE) | (np.abs(design) > MIN_CHANGE).any(axis=1)   # 바뀐 쌍만
    attack, design, target, previous = attack[changed], design[changed], target[changed], previous[changed]
    folds = []                                                                     # 교차검증 결과
    for repeat in range(REPEAT_COUNT):                                             # 반복
        order, error = np.random.default_rng(repeat).permutation(len(target)), np.zeros(len(target))   # 섞기
        for fold in range(FOLD_COUNT):                                             # 겹
            test = order[fold::FOLD_COUNT]; train = np.setdiff1d(order, test)      # 시험 · 학습
            error[test] = target[test] - attack[test] - design[test] @ robust_fit(design[train], target[train] - attack[train])   # 시험 오차
        folds.append(np.percentile(np.abs(np.expm1(error)) * PERCENT, (50, 75, 90)))   # 저장
    free = robust_fit(design, target - attack)                                     # 자유롭게 맞춘 지수 (참고)
    lines = [f'## {title} (바뀐 쌍 {len(target)}개)', '', '| 방식 | 오차 중앙값 | 75% 지점 | 90% 지점 |', '|---|---|---|---|',
             f'| 변화 없음으로 봄 | {summarize(target)} |', f'| v1.17.2 | {summarize(target - previous)} |',
             f'| **앱 추정 계수** | {summarize(target - attack - design @ np.array(exponents))} |',
             '| 계수를 다시 맞춘 교차검증 | ' + ' | '.join(f'{number:.2f}%' for number in np.mean(folds, axis=0)) + ' |', '', '| 항 | 앱 계수 | 자유롭게 맞춘 값 | 바뀐 쌍 |', '|---|---|---|---|']
    lines += [f'| {name} | {fixed} | {fitted:.4g} | {int((np.abs(design[:, index]) > MIN_CHANGE).sum())} |' for index, (name, fixed, fitted) in enumerate(zip(names, exponents, free))]   # 계수 표
    return lines + ['']


def read_setup(document: dict, sample: dict):
    """무기고 → (각인 이름, 코어 이름, 각인 · 그리드 항). 검증 범위 밖이면 None"""
    engravings = ((document.get('ArmoryEngraving') or {}).get('Effects')) or []   # 장착 각인
    cores = ((document.get('ArkGrid') or {}).get('Slots')) or []                   # 코어
    if len(engravings) != GEAR_COUNT_ENGRAVING or len(cores) != CORE_COUNT: return None   # 덜 낀 캐릭터
    if any(core['Grade'] not in CORE_GRADES or core['Point'] < MIN_CORE_POINT for core in cores): return None   # 범위 밖 코어
    slots = [item.get('EnhanceLevel') or 0 for item in engravings]                 # 각인 슬롯 레벨
    row = [sum(level >= 1 for level in slots), sum(max(level - 1, 0) for level in slots), sum(item.get('Level') or 0 for item in engravings)]   # 각인
    row += [percent_log(sample, key) for key in SETUP_GEMS[sample['supporter']]]   # 젬
    row += [sum(core['Grade'] == CORE_GRADES[0] for core in cores), sum(min(core['Point'] - MIN_CORE_POINT, MAX_EXTRA_POINT) for core in cores)]   # 코어
    return {item['Name'] for item in engravings}, row


def app_log(sample: dict) -> float:
    """각인 · 그리드를 뺀 앱 모델 (로그)"""
    exponents = (SUPPORT_EXPONENT, SUPPORT_GEM_RATE, POLISH_SPECIAL_RATE) if sample['supporter'] else (SKILL_POWER_EXPONENT, SKILL_DAMAGE_EXPONENT, 1.0, POLISH_SPECIAL_RATE)   # 역할 지수
    return attack_log(sample, True) + float(np.dot(terms(sample), exponents))      # 합


def check_setup(title: str, pairs: list, supporter: bool) -> list:
    """각인 · 아크 그리드가 바뀐 쌍 검증 → 마크다운 줄"""
    design = np.array([np.subtract(after_row, before_row) for _, _, before_row, after_row in pairs], float)   # 항 변화
    target = np.array([np.log(value(after, 'power') / value(before, 'power')) - app_log(after) + app_log(before) for before, after, _, _ in pairs])   # 앱 모델로 못 설명한 변화
    lines = [f'## {title}: 각인 · 아크 그리드가 바뀐 쌍 {len(target)}개', '', '| 방식 | 오차 중앙값 | 75% 지점 | 90% 지점 |', '|---|---|---|---|',
             f'| 각인 · 그리드를 계산에서 뺌 | {summarize(target)} |', f'| **앱 추정 계수** | {summarize(target - design @ np.array(SETUP_RATES[supporter]))} |', '', '| 항 | 앱 계수 | 바뀐 쌍 |', '|---|---|---|']
    return lines + [f'| {name} | {rate} | {int((np.abs(design[:, index]) > MIN_CHANGE).sum())} |' for index, (name, rate) in enumerate(zip(SETUP_NAMES, SETUP_RATES[supporter]))] + ['']


def main() -> None:
    """쌍 만들기 → 검증 → 보고서"""
    parser = argparse.ArgumentParser(); parser.add_argument('--recheck', default='2026-12-25')   # 다시 받은 날짜
    folder = os.path.join(DATA_DIR, 'recheck', parser.parse_args().recheck)        # 다시 받은 폴더
    fit = load_fit()                                                               # 특징 추출
    load = lambda path: json.load(open(path, encoding='utf-8'))                    # 파일 → 응답
    pairs, setups = {False: [], True: []}, {False: [], True: []}                   # 딜러 · 서포터 쌍 (장비 · 각인 그리드)
    for path in sorted(glob.glob(os.path.join(folder, '*.json'))):                 # 다시 받은 파일마다
        origin = os.path.join(DATA_DIR, 'armory', os.path.basename(path))          # 먼저 받은 파일
        if path.endswith('names.json') or not os.path.exists(origin): continue     # 짝 없음
        old, new = load(origin), load(path)                                        # 전 · 후 응답
        before, after = fit.extract(old), fit.extract(new)                         # 전 · 후 특징
        if not before or not after or before['supporter'] != after['supporter'] or before['class'] != after['class']: continue   # 읽기 실패 · 역할 바뀜
        before, after = enrich(fit, old, before), enrich(fit, new, after)          # 보석 표 · 연마 특수 · 장비 기본 효과 %
        if min(value(before, 'gem_count'), value(after, 'gem_count')) <= 0 or value(before, 'item_level') < MIN_ITEM_LEVEL: continue   # 보석 정보 없음 · 낮은 레벨
        first, second = read_setup(old, before), read_setup(new, after)            # 전 · 후 각인 · 그리드
        if first and second and before['title'] == after['title'] and first[0] == second[0] and np.abs(np.subtract(first[1], second[1])).max() > MIN_CHANGE:   # 각인 종류는 그대로, 수치만 바뀜
            setups[before['supporter']].append((before, after, first[1], second[1]))   # 저장
        if any(abs(value(before, key) - value(after, key)) > MIN_CHANGE for key in FIXED_KEYS): continue   # 각인 · 그리드가 바뀜
        pairs[before['supporter']].append((before, after))                         # 저장
    lines = ['# 2부 전투력 추정 계수 검증 (바꾸기 전 / 후 쌍)', '', f'- 먼저 받은 무기고와 {os.path.basename(folder)}에 다시 받은 무기고 비교',
             f'- 보석 정보 있음 · 아이템 레벨 {MIN_ITEM_LEVEL:.0f} 이상 · 각인과 아크 그리드가 그대로인 캐릭터', f'- 공격 증폭력: 공격력 × (1 + {AMPLIFY_RATE} × 증폭력)', '']
    lines += check('딜러', pairs[False], (SKILL_POWER_EXPONENT, SKILL_DAMAGE_EXPONENT, 1.0, POLISH_SPECIAL_RATE), ('스킬 위력', '스킬 피해', '보석 표 합', '연마 특수 1점'))
    lines += check('서포터', pairs[True], (SUPPORT_EXPONENT, SUPPORT_GEM_RATE, POLISH_SPECIAL_RATE), ('스킬 위력 · 피해 지원 (가중치 반영)', '보석 레벨 합 ÷ 100', '연마 특수 1점'))
    lines += check_setup('딜러', setups[False], False) + check_setup('서포터', setups[True], True)   # 각인 · 그리드
    with open(REPORT_PATH, 'w', encoding='utf-8') as handle: handle.write('\n'.join(lines))   # 보고서
    print('\n'.join(lines))


if __name__ == '__main__':
    main()
