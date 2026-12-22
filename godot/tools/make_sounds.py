"""Синтезирует звуки пробы. Нужен только numpy.

Запуск: python3 tools/make_sounds.py assets/sound
"""
import sys
import wave

import numpy as np

SR = 32000
RNG = np.random.default_rng(1986)


def t(seconds):
    return np.arange(int(SR * seconds)) / SR


def band(x, lo, hi, soft=.35):
    """Полосовой фильтр в частотной области с мягкими краями (замкнут по кругу: годится для петель)."""
    f = np.fft.rfftfreq(len(x), 1 / SR) + 1e-6
    g = 1 / (1 + (lo / f) ** (2 / soft)) / (1 + (f / hi) ** (2 / soft))
    return np.fft.irfft(np.fft.rfft(x) * g, len(x))


def white(n):
    return RNG.normal(size=n)


def put(out, at, x, gain=1.):
    """Кладёт звук в петлю с переносом хвоста в начало."""
    i = (int(at * SR) + np.arange(len(x))) % len(out)
    np.add.at(out, i, x * gain)


def env(x, attack, decay):
    s = t(len(x) / SR)[:len(x)]
    return x * np.minimum(s / attack, 1) * np.exp(-s / decay)


def ring(freqs, decay, seconds):
    s = t(seconds)
    return sum(np.sin(2 * np.pi * f * s + RNG.uniform(0, 6)) * np.exp(-s / (decay * freqs[0] / f)) for f in freqs)


def step_dry():
    n = len(t(.32))
    x = env(band(white(n), 45, 130), .003, .05) * 3.0
    x += env(band(white(n), 900, 4200), .002, .022) * .55
    for _ in range(9):  # песок под подошвой
        g = env(band(white(500), 1800, 7000), .0005, .004)
        at = int(RNG.uniform(.01, .16) * SR)
        x[at:at + 500] += g * RNG.uniform(.1, .45)
    return x


def step_water():
    n = len(t(.75))
    x = env(band(white(n), 250, 1700), .02, .13) * 1.3 + env(band(white(n), 1500, 6000), .03, .09) * .5
    x += env(band(white(n), 50, 180), .006, .08) * 1.6
    for _ in range(14):  # пузыри
        s = t(RNG.uniform(.03, .07))
        f = RNG.uniform(350, 1300)
        b = np.sin(2 * np.pi * f * (s + 4 * s * s)) * np.exp(-s / .015)
        at = int(RNG.uniform(.04, .5) * SR)
        x[at:at + len(b)] += b[:n - at] * RNG.uniform(.05, .3)
    return x


def dynamo():
    out = np.zeros(SR)
    s = t(1.)
    whine = sum(np.sin(2 * np.pi * f * s + .8 * np.sin(2 * np.pi * 3 * s)) / (i + 1) for i, f in enumerate((210, 420, 630, 1260)))
    out += whine * (.35 + .15 * np.sin(2 * np.pi * 3 * s)) * .35
    for i in range(18):
        put(out, i / 18, env(band(white(1500), 1500, 6500), .0004, .006), .9)
        put(out, i / 18, ring([780, 2100], .012, .05), .22)
    return out + band(white(SR), 300, 2500) * .10


def hum():
    s = t(4.)
    x = sum(a * np.sin(2 * np.pi * f * s) for f, a in ((50, 1.), (100, .7), (150, .25), (200, .3), (300, .12), (400, .06)))
    return x * (1 + .08 * np.sin(2 * np.pi * .5 * s)) + band(white(len(s)), 40, 260) * .5


def breath_loop():
    """Дыхание в резиновом противогазе: вдох с клапаном, глухой выдох."""
    s = t(4.4)
    x = np.zeros(len(s))
    inhale = band(white(len(s)), 500, 1900) * np.clip(np.sin(np.pi * np.clip((s - .1) / 1.5, 0, 1)), 0, 1) ** 1.4
    exhale = band(white(len(s)), 140, 700) * np.clip(np.sin(np.pi * np.clip((s - 2.1) / 1.7, 0, 1) ** .7), 0, 1) ** 1.3
    x += inhale * .55 + exhale * 1.2
    for at in (.08, 2.05):
        put(x, at, env(band(white(1600), 300, 1500), .001, .012), .8)
    return x


def gasp():
    s = t(1.3)
    x = band(white(len(s)), 450, 2600) * np.clip(np.sin(np.pi * np.clip(s / .75, 0, 1) ** .6), 0, 1)
    return x + band(white(len(s)), 140, 700) * np.clip(np.sin(np.pi * np.clip((s - .75) / .55, 0, 1)), 0, 1) * 1.2


def heartbeat():
    out = np.zeros(int(SR * .92))
    for at, g in ((.02, 1.), (.26, .7)):
        s = t(.25)
        put(out, at, np.sin(2 * np.pi * (62 - 60 * s) * s) * np.exp(-s / .055) * np.minimum(s / .006, 1), g)
    return out


def drip():
    s = t(.35)
    x = np.zeros(len(s))
    for at, f, g in ((0, 1500, 1.), (.045, 1050, .6)):
        q = s[:len(s) - int(at * SR)]
        x[int(at * SR):] += np.sin(2 * np.pi * f * (q + 5 * q * q)) * np.exp(-q / .02) * g
    return x


def crackle():
    """Сухой треск остывающего металла."""
    out = np.zeros(SR * 5)
    at = 0.
    while at < 5:
        f = RNG.uniform(900, 3800)
        put(out, at, ring([f, f * 1.51, f * 2.37], RNG.uniform(.006, .03), .12), RNG.uniform(.15, 1.) ** 2)
        put(out, at, env(band(white(300), 2000, 9000), .0003, .002), RNG.uniform(.2, .9))
        at += RNG.exponential(.12) if RNG.random() < .75 else RNG.uniform(.3, .7)
    for at in (1.1, 3.6):
        put(out, at, ring([140, 233, 391], .09, .5), .5)
    return out


def hiss_loop():
    """Прерывистое шипение: вода на раскалённом графите."""
    out = np.zeros(SR * 4)
    for at, n, g in ((.1, .9, .8), (1.3, .35, .5), (1.9, 1.3, 1.), (3.5, .4, .4)):
        x = band(white(int(SR * n)), 2500, 8500)
        s = np.linspace(0, 1, len(x))
        flutter = .6 + .4 * np.abs(np.sin(2 * np.pi * (9 + 8 * s) * s))
        put(out, at, x * np.minimum(s / .06, 1) * (1 - s) ** 1.6 * flutter, g)
    return out


def hiss_burst():
    """Рывок: резкий выброс пара и хруст."""
    s = t(1.4)
    x = band(white(len(s)), 700, 7500) * np.minimum(s / .02, 1) * np.exp(-s / .38) * (.7 + .3 * np.abs(np.sin(2 * np.pi * 23 * s)))
    x += band(white(len(s)), 60, 240) * np.exp(-s / .25) * 2
    for _ in range(22):
        c = ring([RNG.uniform(400, 1800), RNG.uniform(1900, 3600)], .012, .06)
        at = int(RNG.uniform(0, .5) * SR)
        x[at:at + len(c)] += c * RNG.uniform(.2, .8)
    return x


def scrape():
    """Скрежет ногтей по бетону."""
    s = t(1.5)
    x = band(white(len(s)), 1700, 5200)
    grain = np.clip(band(white(len(s)), 25, 75), 0, None)
    x *= grain / grain.max() * np.clip(np.sin(np.pi * s / 1.5), 0, 1) ** .7 * 5
    return x + np.sin(2 * np.pi * (2350 + 60 * np.sin(2 * np.pi * 5 * s)) * s) * grain / grain.max() * .10 * np.sin(np.pi * s / 1.5)


def save(folder, name, x, peak):
    x = x - x.mean()
    x = np.tanh(x / np.percentile(np.abs(x), 99.7) * 1.1)
    x = x / np.abs(x).max() * peak
    with wave.open(f"{folder}/{name}.wav", "wb") as out:
        out.setnchannels(1)
        out.setsampwidth(2)
        out.setframerate(SR)
        out.writeframes((x * 32767).astype("<i2").tobytes())


if __name__ == "__main__":
    F = sys.argv[1]
    for i in range(3):
        save(F, f"step_dry_{i}", step_dry(), .7)
        save(F, f"step_water_{i}", step_water(), .8)
    for name, make, peak in (("dynamo_loop", dynamo, .7), ("hum_loop", hum, .5), ("breath_loop", breath_loop, .6),
                             ("gasp", gasp, .9), ("heartbeat_loop", heartbeat, .9), ("drip", drip, .6),
                             ("crackle_loop", crackle, .9), ("hiss_loop", hiss_loop, .7), ("hiss_burst", hiss_burst, .95),
                             ("scrape", scrape, .8)):
        save(F, name, make(), peak)
