# -*- coding: utf-8 -*-
"""2부 전투력 계산 모델: 무기고(공식 API JSON) 한 개를 읽어 스펙을 바꿨을 때의 전투력을 계산한다.

예상 전투력 = (조회 전투력 − 보주 점수) × 공격력 비율 × 효과 배율 비율 + 바뀐 보주 점수
계수는 Combat-Model.json 한 곳에 모아 둔다. 새 상한(보석 13레벨 · 재련 26단계 · 12위상 등)은 표에 값을 추가하거나
시나리오의 "tables"에 적으면 바로 비교된다. 표에 없는 값은 마지막 증가폭으로 이어서 계산하고 "추정"으로 표시한다.

사용법 (프로젝트 폴더에서):
  python tools/Combat-Model.py show 무기고.json                       현재 배율 나눠 보기
  python tools/Combat-Model.py compare 무기고.json 시나리오.json        시나리오 여러 개를 한 표로 비교
  python tools/Combat-Model.py check 사례.json [--limit 0.01]          알고 있는 값과 대조 (넘는 항목이 있으면 종료 코드 1)
시나리오 예시는 tools/Combat-Scenarios.json
"""
import copy, json, math, os, re, sys                                                # 표준 라이브러리

HERE = os.path.dirname(os.path.abspath(__file__))                                  # 이 파일 폴더
TABLE_PATH = os.path.join(HERE, 'Combat-Model.json')                               # 계수표 경로
PERCENT = 100.0                                                                    # % → 비율
WEAPON_PARTS = ('무기', '완갑', '인장', '성물')                                       # 기본 효과가 무기 공격력인 부위
ARMOR_PARTS = ('투구', '견갑', '어깨', '상의', '하의', '장갑', '허리띠')               # 방어구 부위
RELIC_PARTS = ('인장', '성물')                                                       # 보구 부위
ACCESSORY_PARTS = ('목걸이', '귀걸이', '반지', '팔찌')                                # 장신구 부위
REFINE_WEAPON_PARTS = ('무기', '완갑')                                              # 재련 무기 묶음
PART_GROUPS = {'무기류': WEAPON_PARTS, '방어구': ARMOR_PARTS, '보구': RELIC_PARTS, '장신구': ACCESSORY_PARTS,
               '장비': ('무기', '완갑') + ARMOR_PARTS, '전체': WEAPON_PARTS + ARMOR_PARTS + ACCESSORY_PARTS}   # 시나리오에서 쓰는 묶음 이름
SUPPORTER_TITLES = ('축복의 오라', '만개', '절실한 구원', '해방자')                    # 서포터 아크 패시브 칭호
TRAIT_NAMES = ('치명', '특화', '신속', '기량')                                        # 전투 특성
CORE_STEPS = (10, 14, 17)                                                          # 코어 효과가 열리는 포인트
ROUND_CORE = 4                                                                     # 코어 배율 반올림 자리 (18P · 19P)
ANCIENT = '고대'                                                                   # 고대 등급 이름
ADD_KEYS = ('main_stat', 'weapon_attack', 'weapon_percent', 'flat_attack', 'base_percent', 'amplify', 'skill_damage',
            'skill_power', 'special', 'trait', 'attack_percent', 'attack_flat', 'orb_point')   # "add"로 더할 수 있는 값


def strip_tags(text) -> str:
    """태그를 공백으로 바꾸고 겹친 공백을 하나로"""
    return re.sub(r'\s+', ' ', re.sub(r'<[^>]+>', ' ', str(text or ''))).strip()    # 태그 → 공백 → 정리


def to_number(value) -> float:
    """"1,475" 같은 글자 → 실수"""
    match = re.search(r'-?\d[\d,]*\.?\d*', str(value or ''))                            # 첫 숫자
    return float(match.group(0).replace(',', '')) if match else 0.0                # 없으면 0


def tooltip_boxes(node) -> list:
    """툴팁 트리의 (제목, 본문) 상자 목록"""
    boxes = []                                                                     # 결과
    if isinstance(node, dict):                                                     # 객체
        title, body = node.get('Element_000'), node.get('Element_001')             # 상자 후보
        if isinstance(title, str) and isinstance(body, str): boxes.append((strip_tags(title), body))   # 상자
        for value in node.values(): boxes += tooltip_boxes(value)                  # 하위 훑기
    elif isinstance(node, list):                                                   # 배열
        for value in node: boxes += tooltip_boxes(value)                           # 원소 훑기
    return boxes                                                                   # 반환


def effect_lines(body) -> list:
    """효과 본문 → (이름, 수치, 퍼센트 여부)"""
    lines = []                                                                     # 결과
    for raw in re.split(r'<br\s*/?>', body or '', flags=re.I):                     # 줄마다
        match = re.match(r'(.+?) \+([\d.,]+)(%?)', strip_tags(raw))                # 이름 +수치%
        if match: lines.append((match.group(1).strip(), to_number(match.group(2)), bool(match.group(3))))   # 줄 추가
    return lines                                                                   # 반환


# ===== 무기고 → 스펙 =====
def read_gear(item: dict) -> dict:
    """장비 한 부위 읽기"""
    gear = dict(part=item['Type'], grade=item['Grade'], base=0.0, plus=0.0, polish=0, refine=0, amplify=0.0,
                phase=0, phase_attack=0.0, ela=0, lines=[], infusion=[])           # 부위 값
    boxes = tooltip_boxes(json.loads(item.get('Tooltip') or '{}'))                 # 툴팁 상자
    for title, body in boxes:                                                      # 상자마다
        lines = effect_lines(body)                                                 # 효과 줄
        stage = re.search(r'\](?: 위상)? (\d+)단계', title)                         # 단계 숫자
        if title == '기본 효과':                                                   # 기본 효과
            wanted = ('무기 공격력',) if gear['part'] in WEAPON_PARTS else ('힘', '민첩', '지능')   # 볼 이름
            gear['base'] = next((value for name, value, _ in lines if name in wanted), 0.0)   # 첫 값
        elif title == '추가 효과': gear['plus'] = next((v for n, v, p in lines if '장비 기본 효과' in n and p), 0.0)   # 기본 효과 +%
        elif '[재련]' in title:                                                    # 재련
            gear['refine'] = int(stage.group(1)) if stage else 0                   # 단계
            gear['amplify'] = sum(v for n, v, _ in lines if n == '공격 증폭력')     # 증폭력
        elif '[연마]' in title: gear['polish'], gear['lines'] = int(stage.group(1)) if stage else 0, lines   # 연마
        elif title.endswith('마력 주입 효과'): gear['phase'], gear['infusion'] = (int(stage.group(1)) if stage else gear['phase']), lines   # 마력 주입 줄 (1위상은 한 상자)
        elif '[마력 주입]' in title:                                               # 위상
            gear['phase'] = int(stage.group(1)) if stage else 0                    # 위상
            gear['phase_attack'] = sum(v for n, v, p in lines if n == '기본 공격력' and p)   # 위상 기본 공격력 %
    ela = re.search(r'엘라 부여 *(\d)', strip_tags(item.get('Tooltip')))            # 에스더 엘라 단계
    gear['ela'] = int(ela.group(1)) if ela and item['Grade'] == '에스더' else 0      # 에스더만
    return gear                                                                    # 반환


def read_spec(armory: dict, tables: dict) -> dict:
    """무기고 응답 → 계산에 쓰는 스펙"""
    armory = armory.get('data', armory)                                            # 감싼 응답 풀기
    profile = armory['ArmoryProfile']                                              # 프로필
    stats = {s['Type']: to_number(s['Value']) for s in profile.get('Stats') or []}   # 능력치
    spec = dict(power=to_number(profile['CombatPower']), shown_attack=stats.get('공격력', 0.0),
                role='SUPPORTER' if (armory.get('ArkPassive') or {}).get('Title') in SUPPORTER_TITLES else 'DEALER',
                trait=sum(stats.get(n, 0.0) for n in TRAIT_NAMES), gear=[], gems=[], engravings=[], cores=[], grid={},
                orb_point=0.0, orb_flat=0.0, factor=1.0, add={k: 0.0 for k in ADD_KEYS})   # 스펙
    for item in armory.get('ArmoryEquipment') or []:                               # 장비마다
        if item['Type'] != '보주': spec['gear'].append(read_gear(item)); continue    # 보주가 아니면 부위로
        text, orb = strip_tags(item['Tooltip']), tables['Orb']                     # 보주 글자
        season = re.search(r'시즌\s*5 달성 최대 낙원력 *: *([\d,]+)', text)          # 시즌 5
        damage = re.search(r'([\d,]{7,}) *의 고정 피해', text)                      # 고정 피해
        if season: spec['orb_flat'] = orb['SeasonFlat'] + orb['SeasonPerPower'] * to_number(season.group(1))   # 기본 공격력
        elif damage: spec['orb_point'] = to_number(damage.group(1)) / orb['PointDivisor'] * next((w for n, w in orb['Weights'].items() if n in item['Name']), 1.0)   # 점수 (이름별 비중 = 타격 수 · 재사용 대기시간 몫)
    for skill in armory.get('ArmorySkills') or []:                                 # 보석
        for slot in ('DamageGem', 'HasteGem'):                                     # 피해 · 가속
            if skill.get(slot): spec['gems'].append(int(to_number(skill[slot].get('Level'))))   # 레벨
    for effect in (armory.get('ArmoryEngraving') or {}).get('Effects') or []:      # 각인
        spec['engravings'].append([effect['Name'], (effect.get('Level') or 0), (effect.get('EnhanceLevel') or 0)])   # 이름 · 각인서 · 슬롯
    grid = armory.get('ArkGrid') or {}                                             # 아크 그리드
    for slot in grid.get('Slots') or []:                                           # 코어
        head, _, name = strip_tags(slot['Name']).partition(' 코어')                 # 칸 이름 · 코어 이름
        spec['cores'].append([head, name.strip(' :'), slot['Grade'], int(slot.get('Point') or 0)])   # 코어
    for effect in grid.get('Effects') or []:                                       # 젬
        match = re.search(r'\+([\d.]+)%', strip_tags(effect['Tooltip']))            # %
        spec['grid'][effect['Name']] = float(match.group(1)) if match else 0.0      # 저장
    return spec                                                                    # 반환


# ===== 마력 주입 =====
def cut(value: float) -> float:
    """소수 둘째 자리에서 버림 (게임 표시와 같은 방식)"""
    return math.floor(value * PERCENT + 1e-6) / PERCENT                            # 부동소수 오차만큼 여유


def phase_scale(phase: int, tables: dict) -> float:
    """위상 배율 = (100 + 15 × (위상 − 1)) ÷ 100"""
    data = tables['Phase']                                                         # 표
    return (data['Base'] + data['Step'] * (max(phase, 1) - 1)) / data['Base']       # 배율


def first_unit(value: float, scale: float) -> float:
    """표시된 값 → 1위상 값 (곱해서 버렸을 때 같은 값이 되는 가장 작은 수)"""
    return math.ceil(value * PERCENT / scale - 1e-6) / PERCENT                     # 0.01 단위로 올림


def skill_effect(gear: dict, name: str, value: float, role: str, tables: dict) -> float:
    """스킬 피해 · 위력 한 줄이 전투력에 들어가는 %"""
    data, scale = tables['Skill'][role], phase_scale(gear['phase'], tables)          # 표 · 위상 배율
    unit, kind = first_unit(value, scale), 'Power' if '위력' in name else 'Damage'     # 1위상 값 · 종류
    group = '보구' if gear['part'] in RELIC_PARTS else '장신구'                         # 부위 묶음
    exact = data.get('Lines', {}).get(kind, {}).get(group, {}).get(f'{unit:g}', data[kind] * unit)   # 1위상 몫 (표가 없으면 계수 × 값)
    return cut(exact * scale)                                                      # 위상 배율을 곱하고 버림


# ===== 표 읽기 (상한을 넘으면 이어서 추정) =====
def table_value(table, level: int, notes: set, label: str) -> float:
    """레벨 표 값. 표보다 높으면 마지막 증가폭으로 이어서 계산하고 추정으로 표시"""
    values = {int(k): v for k, v in (table.items() if isinstance(table, dict) else enumerate(table))}   # 레벨 → 값
    top = max(values)                                                              # 표의 최고 레벨
    if level in values: return values[level]                                       # 표에 있음
    if level < min(values): return 0.0                                             # 낮으면 0
    notes.add(f'{label} {top}→{level}은 추정')                                      # 추정 표시
    return values[top] + (values[top] - values[top - 1]) * (level - top)            # 이어서 계산


def core_points(core: list, tables: dict) -> int:
    """등급 상한까지 반영한 포인트"""
    return min(core[3], tables['Core']['GradeCap'].get(core[2], tables['Core']['MaxPoint']))   # 전설 14P · 영웅 10P


def core_rate(core: list, role: str, tables: dict) -> float:
    """코어 한 칸의 배율 − 1 (혼돈의 별 공격 · 무기 몫은 공격력에서 따로 계산)"""
    data, points = tables['Core'], core_points(core, tables)                        # 표 · 포인트
    if core[0] == '혼돈의 별':                                                     # 별
        star = data['SupporterStar']                                               # 서포터 별 표
        if role == 'DEALER' or '무기' not in core[1] or points < CORE_STEPS[0]: return 0.0   # 딜러는 배율 없음
        steps, ancient, bonus = star['Rate'], star['Ancient'], star['PerPoint'] * max(points - CORE_STEPS[2], 0)   # 서포터 값
    else:                                                                          # 나머지 칸
        steps = data[role].get(core[0])                                            # 칸 표
        if not steps: return 0.0                                                   # 모르는 칸
        ancient, bonus = data['Ancient'], max(points - CORE_STEPS[2], 0) * data['PointBonus'] / data['PointSpan']   # 고대 · 포인트 몫
    index = sum(points >= step for step in CORE_STEPS) - 1                         # 열린 단계
    if index < 0: return 0.0                                                       # 10P 미만
    rate = steps[index]                                                            # 단계 값
    if index == 2: rate += (ancient if core[2] == ANCIENT else 0.0) + bonus        # 17P부터 고대 · 포인트 몫
    return round(rate, ROUND_CORE)                                                 # 소수 넷째 자리


def star_effect(cores: list, kind: str, tables: dict) -> tuple:
    """혼돈의 별 (고정, %) — kind는 '공격' 또는 '무기'"""
    data = tables['Core']['StarAttack' if kind == '공격' else 'StarWeapon']          # 표
    flat = percent = 0.0                                                           # 합
    for core in cores:                                                             # 코어마다
        if core[0] != '혼돈의 별' or kind not in core[1]: continue                  # 해당 별만
        points, grade = core_points(core, tables), core[2] if core[2] in data['Flat17'] else '유물'   # 포인트 · 등급
        if points >= CORE_STEPS[0]: flat += data['Flat10']                         # 10P
        if points >= CORE_STEPS[1]: percent += data['Percent14']                   # 14P
        if points >= CORE_STEPS[2]:                                                # 17P 이상
            flat += data['Flat17'][grade]                                          # 고정
            percent += data['Percent17'][grade] + data['PerPoint'] * (points - CORE_STEPS[2])   # %
    return flat, percent                                                           # 반환


# ===== 계산 =====
def summarize(spec: dict, tables: dict, notes: set) -> dict:
    """스펙 → 공격력 항목 합계"""
    add, total = spec['add'], {k: spec['add'][k] for k in ADD_KEYS}                 # 직접 더한 값부터
    names = {'스킬 피해': 'skill_damage', '스킬 위력': 'skill_power'} if spec['role'] == 'DEALER' else {'스킬 피해 지원': 'skill_damage', '스킬 위력 지원': 'skill_power'}   # 역할별 이름
    skill = tables['Skill'][spec['role']]                                          # 스킬 계수
    total['skill_effect'] = skill['Damage'] * add['skill_damage'] + skill['Power'] * add['skill_power']   # 직접 더한 몫
    special = [0.0, 0.0]                                                           # 극대화 + 가호, 숙련도 + 성흔
    for gear in spec['gear']:                                                      # 부위마다
        value = gear['base'] * (1 + gear['plus'] / PERCENT)                        # 기본 효과
        total['weapon_attack' if gear['part'] in WEAPON_PARTS else 'main_stat'] += value   # 무기 공격력 / 주스탯
        total['amplify'] += gear['amplify']                                        # 증폭력
        total['base_percent'] += gear['phase_attack']                              # 위상 기본 공격력 %
        for name, number, is_percent in gear['lines'] + gear['infusion']:          # 옵션 줄
            if name == '기본 공격력': total['base_percent' if is_percent else 'flat_attack'] += number   # 기본 공격력
            elif name == '무기 공격력': total['weapon_percent' if is_percent else 'weapon_attack'] += number   # 무기 공격력
            elif '힘' in name or '민첩' in name or '지능' in name: total['main_stat'] += number   # 주스탯
            elif name in names:                                                    # 스킬 피해 · 위력
                total[names[name]] += number                                       # 표시 합
                total['skill_effect'] += skill_effect(gear, name, number, spec['role'], tables)   # 전투력에 들어가는 몫
            elif name in ('극대화', '가호'): special[0] += number                   # 연마 특수 앞줄
            elif name in ('숙련도', '성흔'): special[1] += number                   # 연마 특수 뒷줄
    total['base_percent'] += sum(table_value(tables['GemBaseAttack'], g, notes, '보석 기본 공격력') for g in spec['gems'])   # 보석 기본 공격력
    flat, percent = star_effect(spec['cores'], '무기', tables)                      # 혼돈의 별 : 무기
    total['weapon_attack'] += flat; total['weapon_percent'] += percent              # 무기 공격력에 더함
    flat, percent = star_effect(spec['cores'], '공격', tables)                      # 혼돈의 별 : 공격
    total['attack_flat'] += flat; total['attack_percent'] += percent + (spec['grid'].get('공격력', 0.0) if spec['role'] == 'DEALER' else 0.0)   # 공격력
    total['flat_attack'] += spec['orb_flat']; total['orb_point'] += spec['orb_point']   # 보주
    total['special_front'], total['special_back'] = special[0] + add['special'], special[1]   # 연마 특수
    total['trait'] += spec['trait']                                                # 전투 특성
    return total                                                                   # 반환


def factors(spec: dict, tables: dict, notes: set) -> dict:
    """전투력에 곱해지는 배율들 (공격력 포함)"""
    total, attack, role = summarize(spec, tables, notes), tables['Attack'], spec['role']   # 합계
    main = total['main_stat'] * (1 + (attack['AvatarPercent'] + attack['PetMainPercent']) / PERCENT)   # 주스탯
    weapon = total['weapon_attack'] * (1 + total['weapon_percent'] / PERCENT)       # 무기 공격력
    base = math.sqrt(main * weapon / attack['Divisor']) + total['flat_attack']      # 기본 공격력
    base *= (1 + (total['base_percent'] + attack['PetAttackPercent']) / PERCENT) * (1 + total['amplify'] / attack['AmplifyDivisor'])   # % · 재련
    if role == 'DEALER': base = (base + total['attack_flat']) * (1 + total['attack_percent'] / PERCENT)   # 딜러만 공격력 효과
    engraving = tables['Engraving']                                                # 표
    out = {'공격력': base, '마력 주입': 1 + total['skill_effect'] / PERCENT,
           '보석': 1 + sum(table_value(tables['GemRate'], g, notes, '보석 배율') for g in spec['gems'])}   # 공격력 · 스킬 · 보석
    out['각인'] = 1.0                                                              # 각인
    for name, book, slot in spec['engravings']:                                    # 각인마다
        weight = 1.0 if role == 'SUPPORTER' or name in engraving['Full'] else engraving['Weights'].get(name, 0.0)   # 비중 (목록에 없으면 0)
        out['각인'] *= 1 + weight * (engraving['Base'] + engraving['Step'] * (book + slot))   # 한 칸
    out['코어'] = math.prod(1 + core_rate(core, role, tables) for core in spec['cores'])   # 코어
    wanted = ('보스 피해', '추가 피해') if role == 'DEALER' else ('아군 피해 강화', '아군 공격 강화', '낙인력')   # 역할별 젬
    for name in wanted: out['젬 ' + name] = 1 + spec['grid'].get(name, 0.0) * tables['GridGem'][name] / PERCENT   # 젬
    out['연마 특수'] = (1 + tables['PolishSpecial'] * total['special_front']) * (1 + tables['PolishSpecial'] * total['special_back'])   # 연마 특수
    out['전투 특성'] = 1 + tables['Trait'] * total['trait']                          # 전투 특성
    out['엘라'] = math.prod(tables['Ela'][str(g['ela'])] for g in spec['gear'])      # 엘라
    out['새 효과'] = spec['factor']                                                 # 축성처럼 새로 생긴 배율
    return out                                                                     # 반환


def predict(before: dict, after: dict, tables: dict, new_tables: dict = None, notes: set = None) -> float:
    """바꾼 뒤의 예상 전투력"""
    notes = set() if notes is None else notes                                      # 추정 메모
    new_tables = new_tables or tables                                              # 바뀐 표 (상한 확장)
    old, new = factors(before, tables, set()), factors(after, new_tables, notes)    # 배율
    ratio = math.prod(new[k] / old[k] for k in old)                                # 비율
    point = lambda spec: spec['orb_point'] + spec['add']['orb_point']              # 보주 점수
    return (before['power'] - point(before)) * ratio + point(after)                # 예상


def calibrate(spec: dict, tables: dict) -> None:
    """표시 공격력에 맞춰 API에 없는 기본 공격력 %(동료 · 음식 · 아바타 차이)를 채움"""
    if not spec['shown_attack']: return                                            # 표시값이 없음
    total = summarize(spec, tables, set())                                         # 합계
    flat = total['attack_flat'] if spec['role'] == 'DEALER' else star_effect(spec['cores'], '공격', tables)[0]   # 표시값에 붙은 고정 공격력
    percent = spec['grid'].get('공격력', 0.0) + star_effect(spec['cores'], '공격', tables)[1]   # 표시값에 붙은 %
    shown = spec['shown_attack'] / (1 + percent / PERCENT) - flat                  # 기본 공격력
    probe = copy.deepcopy(spec); probe['role'] = 'SUPPORTER'                        # 기본 공격력만 계산
    now, known = factors(probe, tables, set())['공격력'], 1 + (total['base_percent'] + tables['Attack']['PetAttackPercent']) / PERCENT   # 계산값 · 아는 %
    spec['add']['base_percent'] += (shown / now - 1) * known * PERCENT              # 모자란 만큼


# ===== 시나리오 =====
def targets(spec: dict, change: dict) -> list:
    """바꿀 부위 목록"""
    wanted = [p for name in change.get('parts', ['전체']) for p in PART_GROUPS.get(name, (name,))]   # 묶음 풀기
    found = [g for g in spec['gear'] if g['part'] in wanted]                        # 부위
    return found[:change['count']] if 'count' in change else found                 # 개수 제한


def apply_change(spec: dict, change: dict, tables: dict, notes: set) -> None:
    """변경 하나를 스펙에 적용 (kind마다 필요한 값은 아래 참고)"""
    kind, gear_table = change['kind'], tables['Gear']                               # 종류
    if kind == 'grade':                                                            # 장비 등급: steps(단계 수) 또는 to(등급 이름)
        order = gear_table['GradeOrder']                                           # 등급 순서
        for gear in targets(spec, change):                                         # 부위마다
            if gear['grade'] not in order: continue                                # 에스더는 건너뜀
            now = order.index(gear['grade'])                                       # 지금 등급
            goal = order.index(change['to']) if 'to' in change else now + change['steps']   # 목표
            if 'to' in change and goal <= now: continue                            # 이미 높음
            if goal >= len(order): notes.add('고대보다 높은 등급은 1단계 1.15배로 추정')   # 새 등급
            gear['base'] *= gear_table['GradeRatio'] ** (goal - now)               # 기본 효과
            gear['grade'] = order[goal] if goal < len(order) else f'{ANCIENT}+{goal - len(order) + 1}'   # 이름
            if 'plus' in change: gear['plus'] = change['plus']                     # 기본 효과 +%
    elif kind == 'polish':                                                         # 연마: to 또는 steps
        for gear in targets(spec, change):                                         # 부위마다
            goal = change.get('to', gear['polish'] + change.get('steps', 0))       # 목표 단계
            gear['base'] *= gear_table['PolishRatio'] ** (goal - gear['polish']); gear['polish'] = goal   # 기본 효과
    elif kind == 'refine':                                                         # 재련: to 또는 steps
        for gear in targets(spec, change):                                         # 부위마다
            if gear['part'] in RELIC_PARTS + ACCESSORY_PARTS: continue             # 재련이 없는 부위
            group = 'WEAPON' if gear['part'] in REFINE_WEAPON_PARTS else 'ARMOR'     # 묶음
            goal = change.get('to', gear['refine'] + change.get('steps', 0))       # 목표 단계
            gear['refine'], gear['amplify'] = goal, table_value(tables['Refine'][group], goal, notes, '재련')   # 증폭력
    elif kind == 'phase':                                                          # 위상: to. 마력 주입 줄도 같은 비율로 커짐
        phase = tables['Phase']                                                    # 표
        for gear in targets(spec, change):                                         # 부위마다
            if not gear['phase']: continue                                         # 마력 주입이 없는 부위
            goal, old, new = change['to'], phase_scale(gear['phase'], tables), phase_scale(change['to'], tables)   # 목표 · 배율
            gear['infusion'] = [(n, cut(first_unit(v, old) * new) if p else math.floor(v / old * new), p) for n, v, p in gear['infusion']]   # 줄 값
            unit = phase['RelicAttack' if gear['part'] in RELIC_PARTS else 'AccessoryAttack']   # 위상 1개 몫
            gear['phase'], gear['phase_attack'] = goal, round(unit * (goal - 1), 2)   # 위상 기본 공격력
    elif kind == 'gem':                                                            # 보석: to 또는 steps, count(없으면 전부)
        count = change.get('count', len(spec['gems']))                             # 개수
        spec['gems'] = [(change.get('to', g + change.get('steps', 0)) if i < count else g) for i, g in enumerate(sorted(spec['gems']))]   # 낮은 것부터
    elif kind == 'engraving':                                                      # 각인: index 또는 name(없으면 전부), book · slot · rename
        for index, item in enumerate(spec['engravings']):                          # 각인마다
            if change.get('index', index) != index or change.get('name', item[0]) != item[0]: continue   # 대상만
            item[0], item[1], item[2] = change.get('rename', item[0]), change.get('book', item[1]), change.get('slot', item[2])   # 값
    elif kind == 'core':                                                           # 코어: slot(없으면 전부), grade · point · name
        for core in spec['cores']:                                                 # 코어마다
            if change.get('slot', core[0]) != core[0]: continue                    # 대상만
            core[1], core[2], core[3] = change.get('name', core[1]), change.get('grade', core[2]), change.get('point', core[3])   # 값
    elif kind == 'grid': spec['grid'][change['name']] = spec['grid'].get(change['name'], 0.0) + change['percent']   # 젬 %p 더하기
    elif kind == 'ela':                                                            # 엘라 단계
        for gear in spec['gear']:                                                  # 부위마다
            if gear['part'] == '무기': gear['ela'] = change['to']                   # 무기만
    elif kind == 'orb': spec['orb_point'], spec['orb_flat'] = change.get('point', 0.0), change.get('flat', 0.0)   # 보주 교체
    elif kind == 'line': targets(spec, change)[0]['lines'].append((change['name'], change['value'], change.get('percent', False)))   # 연마 줄 추가
    elif kind == 'add':                                                            # 합계에 직접 더하기 (새 콘텐츠)
        for key, value in change['values'].items(): spec['add'][key] += value       # 값마다
    elif kind == 'factor': spec['factor'] *= 1 + change['percent'] / PERCENT        # 새 배율 (축성의 보스 피해 등)
    else: raise ValueError(f'모르는 변경 종류: {kind}')                              # 잘못 적음


def merge_tables(tables: dict, extra: dict) -> dict:
    """시나리오의 새 상한 값을 표에 덧붙임 (예: {"GemRate": {"13": 0.08}}, 목록 표는 {"26": 값})"""
    merged = copy.deepcopy(tables)                                                 # 원본 유지
    def join(target, source):                                                      # 재귀로 합치기
        for key, value in source.items():                                          # 항목마다
            if isinstance(target.get(key), list) and isinstance(value, dict): target[key] = {**{str(i): v for i, v in enumerate(target[key])}, **value}   # 목록 표
            elif isinstance(target.get(key), dict) and isinstance(value, dict): join(target[key], value)   # 하위 표
            else: target[key] = value                                              # 값 바꾸기
    join(merged, extra)                                                            # 합치기
    return merged                                                                  # 반환


def run_scenario(spec: dict, scenario: dict, tables: dict) -> tuple:
    """시나리오 하나 → (예상 전투력, 추정 메모)"""
    notes, new_tables, after = set(), merge_tables(tables, scenario.get('tables', {})), copy.deepcopy(spec)   # 준비
    for change in scenario['changes']: apply_change(after, change, new_tables, notes)   # 변경 적용
    if scenario.get('estimated'): notes.add(scenario['estimated'])                  # 적어 둔 가정
    return predict(spec, after, tables, new_tables, notes), notes                   # 예상


# ===== 명령 =====
def load_json(path: str):
    """JSON 파일 읽기"""
    with open(path, encoding='utf-8') as file: return json.load(file)              # UTF-8


def show(path: str, tables: dict) -> None:
    """현재 배율 출력"""
    spec = read_spec(load_json(path), tables)                                      # 스펙
    print(f"전투력 {spec['power']:,.2f} · {'서포터' if spec['role'] == 'SUPPORTER' else '딜러'} · 보주 점수 {spec['orb_point']:.2f}")   # 머리
    for name, value in factors(spec, tables, set()).items(): print(f'  {name:<12} {value:,.6f}')   # 배율
    for name, value in summarize(spec, tables, set()).items(): print(f'    {name:<15} {value:,.4f}')   # 합계


def compare(path: str, scenario_path: str, tables: dict) -> None:
    """시나리오 비교표 출력"""
    spec, rows = read_spec(load_json(path), tables), []                             # 스펙
    calibrate(spec, tables)                                                        # 표시 공격력에 맞춤
    for scenario in load_json(scenario_path):                                      # 시나리오마다
        power, notes = run_scenario(spec, scenario, tables)                        # 계산
        rows.append((power, scenario, notes))                                      # 저장
    print(f"지금 {spec['power']:,.2f}\n")                                           # 기준
    print('| 스펙업 | 예상 전투력 | 증가 | 비율 | 골드 100만당 | 추정 |\n|---|---|---|---|---|---|')   # 표 머리
    for power, scenario, notes in sorted(rows, key=lambda row: -row[0]):           # 큰 순서
        gain, gold = power - spec['power'], scenario.get('gold')                   # 증가 · 비용
        per = f'{gain / gold * 1e6:+,.2f}' if gold else '-'                        # 골드 효율
        print(f"| {scenario['name']} | {power:,.2f} | {gain:+,.2f} | {100 * (power / spec['power'] - 1):+.3f}% | {per} | {' · '.join(sorted(notes)) or '-'} |")   # 줄


def check(path: str, limit: float, tables: dict) -> int:
    """알고 있는 값과 대조. 사례 파일: [{source, armory, name, expected | ratio, changes, base?, profile?}]"""
    folder, worst, failed, cache = os.path.dirname(os.path.abspath(path)), {}, 0, {}   # 준비
    data = load_json(path)                                                         # 사례
    for case in data['cases']:                                                     # 사례마다
        own = merge_tables(tables, data.get('profiles', {}).get(case['source'], {})) if case.get('profile', True) else tables   # 비교 대상 전용 계수
        key = (case['armory'], case['source'])                                     # 같은 스펙은 한 번만
        if key not in cache: cache[key] = read_spec(load_json(os.path.join(folder, case['armory'])), own)   # 스펙
        spec = copy.deepcopy(cache[key]); spec['power'] = case.get('base', spec['power'])   # 기준 전투력
        for change in case.get('setup', []): apply_change(spec, change, own, set())   # 기준 상태 맞추기
        if 'factor' in case: error = 100 * (factors(spec, own, set())[case['factor']] / case['expected'] - 1)   # 배율 대조
        elif 'total' in case: error = 100 * (summarize(spec, own, set())[case['total']] / case['expected'] - 1) if case['expected'] else 0.0   # 합계 대조
        else: error = 100 * (run_scenario(spec, case, own)[0] / (case.get('expected') or spec['power'] * case['ratio']) - 1)   # 예상 대조
        bad = abs(error) > limit                                                   # 허용치 넘음
        failed += bad; worst.setdefault(case['source'], []).append(abs(error))       # 집계
        if bad or '--all' in sys.argv: print(f"{'✗' if bad else '✓'} {case['source']} · {case['name']}: {error:+.4f}%")   # 줄
    for source, errors in worst.items(): print(f'{source}: {len(errors)}개 중 {sum(e <= limit for e in errors)}개가 {limit}% 이내 · 최대 {max(errors):.4f}%')   # 요약
    return 1 if failed else 0                                                      # 종료 코드


def main() -> int:
    """명령 고르기"""
    sys.stdout.reconfigure(encoding='utf-8')                                       # 한글 출력
    args, tables = [a for a in sys.argv[1:] if not a.startswith('--')], load_json(TABLE_PATH)   # 인자 · 계수
    limit = float(sys.argv[sys.argv.index('--limit') + 1]) if '--limit' in sys.argv else 0.01   # 허용 오차 %
    if len(args) >= 2 and args[0] == 'show': show(args[1], tables); return 0        # 배율 보기
    if len(args) >= 3 and args[0] == 'compare': compare(args[1], args[2], tables); return 0   # 비교
    if len(args) >= 2 and args[0] == 'check': return check(args[1], limit, tables)   # 대조
    print(__doc__); return 2                                                       # 사용법


if __name__ == '__main__': raise SystemExit(main())                                # 실행
