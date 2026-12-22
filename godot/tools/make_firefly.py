"""Лепит «Светляка» (ТЗ-21) из простых форм и сохраняет GLB со скелетом. Нужен только numpy.

Запуск: python3 tools/make_firefly.py assets/creature/firefly.glb
"""
import json
import struct
import sys

import numpy as np

VOXEL = 0.0155
BONES = [  # имя, родитель, положение. Лицом к -Z, рост 2,3 м
    ("hips", -1, (0, 1.14, 0)), ("spine", 0, (0, 1.32, .03)), ("chest", 1, (0, 1.55, .05)),
    ("neck", 2, (0, 1.86, -.01)), ("head", 3, (0, 1.98, -.05)),
    ("arm_r", 2, (.21, 1.78, .02)), ("fore_r", 5, (.47, 1.40, .05)), ("hand_r", 6, (.70, 1.00, 0)),
    ("arm_l", 2, (-.21, 1.78, .02)), ("fore_l", 8, (-.47, 1.40, .05)), ("hand_l", 9, (-.70, 1.00, 0)),
    ("leg_r", 0, (.115, 1.10, 0)), ("shin_r", 11, (.15, .60, -.03)), ("foot_r", 12, (.16, .10, .03)),
    ("leg_l", 0, (-.115, 1.10, 0)), ("shin_l", 14, (-.15, .60, -.03)), ("foot_l", 15, (-.16, .10, .03)),
]
TIPS = {4: (0, 2.27, -.06), 7: (.80, .76, -.03), 10: (-.80, .76, -.03), 13: (.17, .03, -.18), 16: (-.17, .03, -.18)}
EYES = [np.array((.048, 2.125, -.155)), np.array((-.048, 2.125, -.155))]
RNG = np.random.default_rng(26)


def smin(a, b, k):
    h = np.clip(.5 + .5 * (b - a) / k, 0, 1)
    return b + (a - b) * h - k * h * (1 - h)


def capsule(p, a, b, ra, rb, strands=0.0, count=7):
    a, b = np.asarray(a, float), np.asarray(b, float)
    ab = b - a
    t = np.clip((p - a) @ ab / (ab @ ab), 0, 1)
    d = p - (a + t[..., None] * ab)
    r = ra + (rb - ra) * t
    if strands:  # волокна вдоль конечности, как пучок графитовых стержней
        axis = ab / np.linalg.norm(ab)
        u = np.cross(axis, (0, 0, 1.0) if abs(axis[2]) < .9 else (1.0, 0, 0))
        u /= np.linalg.norm(u)
        ang = np.arctan2(d @ np.cross(axis, u), d @ u) + t * 1.3
        r = r + strands * (np.abs(np.sin(ang * count / 2)) - .6)
    return np.linalg.norm(d, axis=-1) - r


def ellipsoid(p, c, r):
    r = np.asarray(r, float)
    q = (p - np.asarray(c, float)) / r
    k = np.linalg.norm(q, axis=-1)
    return (k - 1) * r.min()


_noise = [np.fft.ifftn(np.fft.fftn(RNG.normal(size=(64,) * 3)) *
                       np.exp(-((np.add.outer(np.add.outer(np.fft.fftfreq(64) ** 2, np.fft.fftfreq(64) ** 2),
                                              np.fft.fftfreq(64) ** 2)) * s))).real for s in (260., 60.)]
_noise = [n / n.std() for n in _noise]


def noise(p, scale, layer):
    q = p * scale
    i = np.floor(q).astype(int)
    f = q - i
    f = f * f * (3 - 2 * f)
    n, out = _noise[layer], 0
    for dx in (0, 1):
        for dy in (0, 1):
            for dz in (0, 1):
                w = np.abs(1 - dx - f[..., 0]) * np.abs(1 - dy - f[..., 1]) * np.abs(1 - dz - f[..., 2])
                out = out + w * n[(i[..., 0] + dx) % 64, (i[..., 1] + dy) % 64, (i[..., 2] + dz) % 64]
    return out


def core(p):
    """Светящееся нутро грудной клетки."""
    return ellipsoid(p, (0, 1.58, .035), (.092, .19, .066))


def body(p):
    d = None

    def add(e, k=.03):
        nonlocal d
        d = e if d is None else smin(d, e, k)

    # Таз, впалый живот, искривлённый хребет
    add(ellipsoid(p, (0, 1.13, .02), (.115, .095, .080)))
    add(ellipsoid(p, (0, 1.27, .03), (.088, .17, .060)), .05)
    for s in (-1, 1):  # гребни таза и косые мышцы
        add(capsule(p, (s * .055, 1.12, .07), (s * .135, 1.19, -.02), .026, .022), .02)
        add(capsule(p, (s * .125, 1.17, .01), (s * .125, 1.44, .035), .022, .030, .008, 6), .03)
        add(capsule(p, (s * .03, 1.10, -.05), (s * .035, 1.40, -.055), .024, .016, .006, 5), .025)
    add(capsule(p, (0, 1.14, .04), (0, 1.40, .075), .05, .042, .008), .04)
    add(capsule(p, (0, 1.40, .075), (0, 1.80, .085), .042, .05), .03)
    for i in range(13):
        y = 1.17 + i * .056
        z = .095 + .035 * np.sin((y - 1.1) * 3.4)
        add(capsule(p, (0, y, z), (0, y - .012, z + .045), .016, .007), .014)
    # Рёбра: дуги с просветами, видно нутро
    for i in range(7):
        y0 = 1.40 + i * .058
        w = .150 + .018 * np.sin(i / 6 * np.pi) - (.03 if i == 6 else 0)
        for s in (-1, 1):
            prev = None
            for a in np.linspace(0, 1, 7):
                th = a * np.pi * .93
                q = (s * w * np.sin(th), y0 - .055 * a + .03 * np.sin(th), .095 - .10 * (1 - np.cos(th)) + .012)
                if prev is not None:
                    add(capsule(p, prev, q, .0135, .0125), .010)
                prev = q
    add(capsule(p, (0, 1.40, -.092), (0, 1.76, -.085), .016, .022), .015)
    # Плечевой пояс и шея
    for s in (-1, 1):
        add(capsule(p, (s * .03, 1.80, -.055), (s * .21, 1.80, .01), .021, .036), .03)
        add(capsule(p, (s * .05, 1.80, .09), (s * .21, 1.79, .03), .062, .058, .010, 8), .04)
        add(capsule(p, (s * .05, 1.77, -.06), (s * .19, 1.72, -.03), .036, .044, .010, 7), .035)
        add(capsule(p, (s * .155, 1.74, .06), (s * .10, 1.45, .10), .045, .022, .009, 7), .035)
        add(capsule(p, (s * .035, 1.80, .02), (s * .02, 1.99, -.02), .017, .015), .012)
    add(capsule(p, (0, 1.80, .05), (0, 2.0, 0), .052, .046, .009, 9), .03)
    # Череп: вытянутый, челюсть отвисла
    add(ellipsoid(p, (0, 2.165, -.035), (.083, .118, .108)), .03)
    add(ellipsoid(p, (0, 2.08, -.10), (.058, .055, .055)), .03)
    for s in (-1, 1):
        add(capsule(p, (s * .064, 2.09, -.09), (s * .045, 2.105, -.145), .015, .013), .015)
        add(capsule(p, (s * .055, 2.06, -.035), (s * .025, 1.965, -.125), .013, .013), .012)
        add(capsule(p, (s * .06, 2.150, -.125), (s * .01, 2.146, -.143), .013, .012), .022)
    add(capsule(p, (-.025, 1.965, -.125), (.025, 1.965, -.125), .014, .014), .012)
    for eye in EYES:
        d = -smin(-d, np.linalg.norm(p - eye - (0, 0, -.01), axis=-1) - .029, .008)
    d = -smin(-d, ellipsoid(p, (0, 2.025, -.15), (.030, .040, .06)), .01)
    for i in range(5):  # редкие зубы
        x = -.022 + i * .011
        add(capsule(p, (x, 2.052, -.138), (x, 2.030 - .006 * (i % 2), -.141), .0045, .0025), .003)
    # Длинные руки, узлы суставов, когти
    for s in (-1, 1):
        def m(x, y, z):
            return s * x, y, z
        add(capsule(p, m(.21, 1.78, .02), m(.47, 1.40, .05), .064, .046, .012, 8), .04)
        add(ellipsoid(p, m(.47, 1.40, .055), (.043, .047, .043)), .02)
        add(capsule(p, m(.47, 1.40, .05), m(.70, 1.00, 0), .055, .028, .011, 8), .03)
        add(capsule(p, m(.70, 1.00, 0), m(.735, .92, -.01), .030, .040, .006), .02)
        for i, (dx, dz, ln) in enumerate(((-.03, -.045, .8), (-.012, -.018, 1.), (.008, .012, 1.05), (.022, .04, .9))):
            a = (.735 + dx, .90, -.01 + dz)
            b = (a[0] + .035, a[1] - .095 * ln, a[2] * 1.25 - .012)
            c = (b[0] + .012, b[1] - .085 * ln, b[2] - .025)
            e = (c[0] - .004, c[1] - .075 * ln, c[2] - .032)
            add(capsule(p, m(*a), m(*b), .0145, .0115), .012)
            add(ellipsoid(p, m(*b), (.015, .015, .015)), .006)
            add(capsule(p, m(*b), m(*c), .0115, .0095), .006)
            add(capsule(p, m(*c), m(*e), .0095, .0025), .004)
        # Ноги
        add(capsule(p, m(.10, 1.12, .01), m(.15, .62, -.03), .092, .055, .014, 10), .05)
        add(ellipsoid(p, m(.15, .605, -.045), (.050, .056, .050)), .02)
        add(capsule(p, m(.15, .60, -.02), m(.155, .36, .025), .054, .056, .011, 8), .03)
        add(capsule(p, m(.155, .36, .025), m(.16, .10, .03), .054, .028, .009, 8), .025)
        add(capsule(p, m(.16, .075, .055), m(.17, .035, -.10), .034, .026), .025)
        for i in range(4):
            x = .135 + i * .024
            add(capsule(p, m(x, .032, -.09), m(x + .006, .014, -.19 + .012 * i), .015, .006), .010)
    # Обугленная корка: ямы, сколы, трещины поперёк волокон
    d = d + .0055 * noise(p, 26., 0) + .0030 * noise(p, 60., 1)
    d = d + .006 * np.clip(noise(p * (1, 1.8, 1), 20., 1) - 1.0, 0, 1)
    return d


def full(p):
    return np.minimum(body(p), core(p) + .004 * noise(p, 40., 0))


def surface_nets(lo, hi):
    axes = [np.arange(a, b, VOXEL) for a, b in zip(lo, hi)]
    f = np.empty([len(a) for a in axes])
    for ix, x in enumerate(axes[0]):
        g = np.stack(np.meshgrid([x], axes[1], axes[2], indexing="ij"), -1)
        f[ix] = full(g)[0]
    inside = f < 0
    shape = np.array(f.shape) - 1
    corners = [(i, j, k) for i in (0, 1) for j in (0, 1) for k in (0, 1)]
    total = sum(inside[i:i + shape[0], j:j + shape[1], k:k + shape[2]].astype(int) for i, j, k in corners)
    cells = np.argwhere((total > 0) & (total < 8))
    acc, cnt = np.zeros((len(cells), 3)), np.zeros(len(cells))
    for c0 in corners:
        for ax in range(3):
            if c0[ax]:
                continue
            c1 = tuple(v + (n == ax) for n, v in enumerate(c0))
            v0, v1 = f[tuple((cells + c0).T)], f[tuple((cells + c1).T)]
            cross = (v0 < 0) != (v1 < 0)
            t = np.where(cross, v0 / np.where(cross, v0 - v1, 1), 0)
            pt = np.array(c0) + t[:, None] * (np.array(c1) - np.array(c0))
            acc[cross] += pt[cross]
            cnt += cross
    verts = (cells + acc / cnt[:, None]) * VOXEL + np.array(lo)
    index = -np.ones(shape, int)
    index[tuple(cells.T)] = np.arange(len(cells))
    tris = []
    for ax in range(3):
        u, v = (ax + 1) % 3, (ax + 2) % 3
        a = inside.take(range(f.shape[ax] - 1), ax)
        b = inside.take(range(1, f.shape[ax]), ax)
        e = np.argwhere(a != b)
        e = e[(e[:, u] > 0) & (e[:, v] > 0) & (e[:, u] < shape[u]) & (e[:, v] < shape[v])]
        flip = ~a[tuple(e.T)]
        du, dv = np.eye(3, dtype=int)[u], np.eye(3, dtype=int)[v]
        q = [index[tuple((e - s).T)] for s in (du + dv, dv, 0 * du, du)]
        quad = np.stack(q, 1)
        quad[flip] = quad[flip][:, ::-1]
        tris += [quad[:, [0, 1, 2]], quad[:, [0, 2, 3]]]
    return verts, np.concatenate(tris)


def segment_distance(p, a, b):
    ab = b - a
    t = np.clip((p - a) @ ab / max(ab @ ab, 1e-9), 0, 1)
    return np.linalg.norm(p - a - t[:, None] * ab, axis=1)


def skin(verts):
    pos = [np.array(b[2], float) for b in BONES]
    dist = np.full((len(verts), len(BONES)), 1e3)
    for i, (_, parent, _) in enumerate(BONES):
        ends = [pos[j] for j, b in enumerate(BONES) if b[1] == i and not (i in (0, 2) and j in (5, 8, 11, 14))]
        for e in ends or [np.array(TIPS[i], float)]:
            dist[:, i] = np.minimum(dist[:, i], segment_distance(verts, pos[i], e))
    # Рёбра и лопатки держатся только грудью, иначе руки тянут их за собой.
    torso = (np.abs(verts[:, 0]) < .185) & (verts[:, 1] > 1.30) & (verts[:, 1] < 1.80)
    dist[np.ix_(torso, [5, 6, 7, 8, 9, 10])] = 1e3
    dist[verts[:, 1] > 2.0, 3] += .15
    w = 1 / (dist + .012) ** 5
    joints = np.argsort(-w, 1)[:, :4]
    weights = np.take_along_axis(w, joints, 1)
    return joints.astype(np.uint8), (weights / weights.sum(1, keepdims=True)).astype(np.float32)


def main(path):
    verts, tris = surface_nets((-.90, -.03, -.32), (.90, 2.36, .28))
    eps = .004
    normals = np.stack([full(verts + np.eye(3)[i] * eps) - full(verts - np.eye(3)[i] * eps) for i in range(3)], 1)
    normals /= np.linalg.norm(normals, axis=1, keepdims=True)
    # Обход вершин по нормали
    face = np.cross(verts[tris[:, 1]] - verts[tris[:, 0]], verts[tris[:, 2]] - verts[tris[:, 0]])
    wrong = (face * normals[tris].mean(1)).sum(1) < 0
    tris[wrong] = tris[wrong][:, ::-1]
    ao = np.clip(full(verts + normals * .05) / .05, 0, 1) * .6 + np.clip(full(verts + normals * .015) / .015, 0, 1) * .4
    glow = (core(verts) < body(verts)).astype(float)
    for eye in EYES:
        glow = np.maximum(glow, 1.5 * np.clip(1 - np.linalg.norm(verts - eye - (0, 0, .012), axis=1) / .026, 0, 1))
    joints, weights = skin(verts)
    # Затемнение и веса трёхплоскостной проекции в исходной позе
    color = np.stack([ao, normals[:, 0] ** 2, normals[:, 1] ** 2, np.ones(len(ao))], 1).astype(np.float32)
    arrays = [
        ("POSITION", verts.astype(np.float32), 5126, "VEC3"), ("NORMAL", normals.astype(np.float32), 5126, "VEC3"),
        ("TEXCOORD_0", verts[:, :2].astype(np.float32), 5126, "VEC2"),
        ("TEXCOORD_1", np.stack([verts[:, 2], glow], 1).astype(np.float32), 5126, "VEC2"),
        ("COLOR_0", color, 5126, "VEC4"), ("JOINTS_0", joints, 5121, "VEC4"), ("WEIGHTS_0", weights, 5126, "VEC4"),
    ]
    ibm = np.tile(np.eye(4, dtype=np.float32), (len(BONES), 1, 1))
    for i, b in enumerate(BONES):
        ibm[i, 3, :3] = -np.array(b[2])
    arrays += [("index", tris.astype(np.uint32).reshape(-1), 5125, "SCALAR"), ("ibm", ibm, 5126, "MAT4")]
    blob, views, accessors, attributes = b"", [], [], {}
    for n, (name, data, ctype, kind) in enumerate(arrays):
        raw = data.tobytes()
        views.append({"buffer": 0, "byteOffset": len(blob), "byteLength": len(raw)})
        accessors.append({"bufferView": n, "componentType": ctype, "count": len(data), "type": kind})
        if name == "POSITION":
            accessors[-1].update(min=data.min(0).tolist(), max=data.max(0).tolist())
        if name not in ("index", "ibm"):
            attributes[name] = n
        blob += raw + b"\0" * (-len(raw) % 4)
    nodes = []
    for i, (name, parent, pos) in enumerate(BONES):
        base = np.array(BONES[parent][2]) if parent >= 0 else np.zeros(3)
        node = {"name": name, "translation": (np.array(pos) - base).tolist()}
        kids = [j for j, b in enumerate(BONES) if b[1] == i]
        if kids:
            node["children"] = kids
        nodes.append(node)
    nodes.append({"name": "Firefly", "mesh": 0, "skin": 0})
    doc = {"asset": {"version": "2.0"}, "scene": 0, "scenes": [{"nodes": [0, len(BONES)]}], "nodes": nodes,
           "meshes": [{"name": "Firefly", "primitives": [{"attributes": attributes, "indices": len(arrays) - 2}]}],
           "skins": [{"joints": list(range(len(BONES))), "inverseBindMatrices": len(arrays) - 1, "skeleton": 0}],
           "accessors": accessors, "bufferViews": views, "buffers": [{"byteLength": len(blob)}]}
    text = json.dumps(doc).encode()
    text += b" " * (-len(text) % 4)
    with open(path, "wb") as out:
        out.write(struct.pack("<4sII", b"glTF", 2, 28 + len(text) + len(blob)))
        out.write(struct.pack("<I4s", len(text), b"JSON") + text + struct.pack("<I4s", len(blob), b"BIN\0") + blob)
    print(f"вершин {len(verts)}, треугольников {len(tris)}, высота {verts[:, 1].max():.2f} м")


if __name__ == "__main__":
    main(sys.argv[1])
