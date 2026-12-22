"""Окна стелса «Эхо-Матери» для тоннеля З2, зала З5 и коллектора З7 (docs/world_scale_and_streaming.md).

Любой услышанный шум считается провалом. Графа ещё нет: тварь идёт по прямой, расстояния трёхмерные.
Радиусы берутся из docs/data/DT_NoiseProfiles.csv. Запуск: python3 Tests/stealth_windows.py
"""
import csv, math, os, sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
R = {}
for row in csv.DictReader(open(os.path.join(ROOT, 'docs', 'data', 'DT_NoiseProfiles.csv'), encoding='utf-8-sig')):
    R[row['Action'], row['Surface'] == 'WaterDeep'] = float(row['RadiusCm']) / 100
CROUCH, WALK, BOLT = 'StepCrouch', 'StepWalk', 'BoltImpact'
SPEED = {(CROUCH, False): .9, (CROUCH, True): .6, (WALK, False): 1.8, (WALK, True): 1.2}
REACT, TO_NOISE, PATROL, SEARCH, SEARCH_SHELTER = .5, 1.8, 1.0, 8.0, 6.0
WATER, DRY = True, False
failed = []


def check(ok, what):
    if not ok:
        failed.append(what)


def lerp(a, b, k):
    return tuple(x + (y - x) * k for x, y in zip(a, b))


def after_bolt(t, home, target, back):
    """Где тварь через t секунд после удара болта."""
    if t < REACT:
        return home
    t -= REACT
    way = math.dist(home, target)
    if t < way / TO_NOISE:
        return lerp(home, target, t * TO_NOISE / way)
    t -= way / TO_NOISE + SEARCH
    way = math.dist(target, back)
    return target if t < 0 or way == 0 else lerp(target, back, min(1, t * PATROL / way))


def samples(path, gait):
    out, t = [], 0
    for a, b, wet in path:
        length, v = math.dist(a, b), SPEED[gait, wet]
        n = max(2, int(length / v / .2))
        out += [(t + length / v * i / n, lerp(a, b, i / n), R[gait, wet]) for i in range(n + 1)]
        t += length / v
    return out, t


def windows(steps, where, seconds=30, hz=10):
    """Отрезки моментов старта, при которых игрока не слышно ни разу."""
    out, start = [], None
    for k in range(int(seconds * hz) + 1):
        ok = all(math.dist(where(k / hz + t), at) > r for t, at, r in steps)
        if ok and start is None:
            start = k / hz
        if start is not None and not ok:
            out.append((start, (k - 1) / hz))
            start = None
    return out + ([(start, seconds)] if start is not None else [])


def text(w):
    if not w:
        return 'нет'
    a, b = max(w, key=lambda s: s[1] - s[0])
    return f'{a:.1f}–{b:.1f} с'


# --- З2: тоннель, отметка по x, ниша в 4 м сбоку ---
X = lambda m, y=0: (m, y, 0)
print('З2. Окна после удара болта (присед)')
ISLANDS = [(0, 2), (8, 10), (17, 19), (27, 30), (36, 42), (49, 51), (59, 62), (68, 70), (76, 82)]
check(max(b[0] - a[1] for a, b in zip(ISLANDS, ISLANDS[1:])) <= 8, 'брод длиннее 8 м')
niche = [(X(51), X(51, 4), DRY), (X(51, 4), X(53, 4), DRY), (X(53, 4), X(57, 4), WATER), (X(57, 4), X(59, 4), DRY), (X(59, 4), X(59), DRY)]
for name, home, path, marks in [
    ('О2–О3, Т1', 23, [(X(19), X(27), WATER)], (8, 10, 12, 28)),
    ('О5–О6, Т5', 55, [(X(51), X(59), WATER)], (40, 42, 44, 60)),
    ('О5–О6 нишей Б', 55, niche, (40, 42, 44, 48, 60)),
]:
    steps, seconds = samples(path, CROUCH)
    line = []
    for mark in marks:
        wet = not any(a <= mark <= b for a, b in ISLANDS)
        check(abs(home - mark) < R[BOLT, wet], f'{name}: болт {mark} не слышен')
        w = windows(steps, lambda t: after_bolt(t, X(home), X(mark), X(home)))
        line.append(f'{mark} м: {text(w)}')
        check(bool(w) != (mark in (28, 60)), f'{name}: болт {mark}')
    print(f'  {name}, {seconds:.1f} с: ' + '; '.join(line))
for name, a, b, home in [('О3–О4', 30, 36, 23), ('О4–О5', 42, 49, 55), ('О6–О7', 62, 68, 55)]:
    gap = min(abs(a - home), abs(b - home)) - R[CROUCH, WATER]
    print(f'  {name} без болта: запас {gap:.0f} м')
    check(gap > 0, name)

# --- З5: зал 40 x 30, x на восток, y на север ---
ROUTE = [(4, 10, 3), (13, 24, 3), (25, 22.5, 4.2), (35, 23.5, 3)]
LEGS = [math.dist(a, b) for a, b in zip(ROUTE, ROUTE[1:])]
CYCLE = 2 * sum(LEGS)


def patrol(t):
    s = t * PATROL % CYCLE
    s = min(s, CYCLE - s)
    for a, b, length in zip(ROUTE, ROUTE[1:], LEGS):
        if s <= length:
            return lerp(a, b, s / length)
        s -= length
    return ROUTE[-1]


def is_dry(x, y):
    return x < 2 or x > 38 or y < 2 or y > 28 or (28 <= x <= 31 or 18 <= x <= 21) and 23 <= y <= 28


HALL = {
    'Б1': [((38, 24, 0), (31, 25, 0), WATER)],
    'Б2': [((28, 25, 0), (21, 26, 0), WATER)],
    'Б3': [((18, 26, 0), (12, 28, 0), WATER)],
    'В, мостик': [((25, 14, 5), (25, 27, 5), DRY)],
    'А, западная полоса': [((1, 2, 0), (1, 16, 0), DRY), ((1, 16, 0), (1, 18, 0), WATER), ((1, 18, 0), (1, 28, 0), DRY)],
}
print(f'З5. Патруль Т4: {CYCLE / 2:.0f} м, цикл {CYCLE:.0f} с')
for name, path in HALL.items():
    steps, seconds = samples(path, CROUCH)
    safe = [all(math.dist(patrol(k / 2 + t), at) > r for t, at, r in steps) for k in range(int(CYCLE * 2))]
    wait = worst = 0
    for ok in safe * 2:
        wait = 0 if ok else wait + 1
        worst = max(worst, wait / 2)
    line = f'  {name}: {seconds:.1f} с, без болта ждать до {worst:.1f} с'
    check(any(safe), f'{name}: нет окна')
    if not all(safe):
        best = None
        for x in range(2, 40, 3):
            for y in range(1, 30, 3):
                spot = (x, y, 0)
                if math.dist(spot, path[0][0]) > 12:
                    continue
                late = 0
                for phase in range(0, int(CYCLE), 3):  # любое положение твари в момент удара
                    home = patrol(phase)
                    if math.dist(home, spot) < R[BOLT, not is_dry(x, y)]:
                        w = windows(steps, lambda t: after_bolt(t, home, spot, ROUTE[2]), 12, 2)
                    else:
                        w = windows(steps, lambda t: patrol(phase + t), 12, 2)
                    w = [s for s in w if s[1] - s[0] >= 1.5]
                    if not w or best and w[0][0] >= best[0]:
                        late = None
                        break
                    late = max(late, w[0][0])
                if late is not None and (best is None or late < best[0]):
                    best = late, (x, y)
        check(best, f'{name}: нет цели для болта')
        if best:
            line += f'; болт в точку {best[1]} — не дольше {best[0]:.1f} с, окно от 1,5 с'
    print(line)

# --- З7: коллектор, тварь на отметке 7 ---
print('З7. Выход с предохранителем (присед)')
for name, path, marks in [
    ('на юг', [(X(12), X(8), DRY), (X(8), X(6), WATER), (X(6), X(0), DRY)], (17, 15)),
    ('на север', [(X(12), X(18), WATER), (X(18), X(22), DRY)], (0, 4)),
]:
    steps, _ = samples(path, CROUCH)
    line = []
    for mark in marks:
        w = windows(steps, lambda t: after_bolt(t, X(7), X(mark), X(7)))
        line.append(f'болт {mark} м: {text(w)}')
        check(w, f'З7 {name} {mark}')
    print(f'  {name}: ' + '; '.join(line))

# --- Укрытие: сколько держать дыхание, пока тварь ближе 3 м ---
for name, seconds in [('у занятого укрытия', SEARCH_SHELTER), ('обычный поиск', SEARCH)]:
    hold = 3 / TO_NOISE + seconds + 3 / PATROL
    print(f'Дыхание, {name} {seconds:.0f} с: {hold:.1f} из 12 с')
check(3 / TO_NOISE + SEARCH_SHELTER + 3 / PATROL < 12, 'запаса дыхания не хватает')

print(f'stealth    ошибок {len(failed)}')
print('\n'.join(failed))
sys.exit(bool(failed))
