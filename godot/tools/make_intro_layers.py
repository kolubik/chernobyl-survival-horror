"""Слои интро (docs/intro_chronology_spec.md) в Blender: город, Блок №4, купол, передний план, ДП-5В.

Нужен Python с пакетами: pip install bpy numpy pillow
Запуск: python3 tools/make_intro_layers.py <папка> [доля размера] [имена через запятую]
"""
import math, os, random, sys
import bpy, bmesh
import numpy as np
from mathutils import Matrix, Vector, noise

OUT = sys.argv[1]
SCALE = float(sys.argv[2]) if len(sys.argv) > 2 else 1.0
ONLY = sys.argv[3].split(',') if len(sys.argv) > 3 else None
W, H = int(2048 * SCALE), int(1024 * SCALE)
HORIZON = 0.62  # доля высоты сверху
EYE = 14.0
PLANT = Vector((75, 900, 0))


def srgb(code):
    c = [int(code[i:i + 2], 16) / 255 for i in (0, 2, 4)]
    return tuple(x / 12.92 if x < .04045 else ((x + .055) / 1.055) ** 2.4 for x in c)


# --- Геометрия ---

class Mesh:
    """Копит четырёхугольники с номером материала."""

    def __init__(self):
        self.v, self.f, self.m = [], [], []

    def quad(self, a, b, c, d, mat=0):
        i = len(self.v)
        self.v += [tuple(a), tuple(b), tuple(c), tuple(d)]
        self.f.append((i, i + 1, i + 2, i + 3))
        self.m.append(mat)

    def box(self, lo, hi, mat=0, turn=None):
        x0, y0, z0 = lo
        x1, y1, z1 = hi
        p = [Vector((x, y, z)) for z in (z0, z1) for y in (y0, y1) for x in (x0, x1)]
        if turn:
            p = [turn @ q for q in p]
        for a, b, c, d in ((0, 1, 5, 4), (1, 3, 7, 5), (3, 2, 6, 7), (2, 0, 4, 6), (4, 5, 7, 6), (2, 3, 1, 0)):
            self.quad(p[a], p[b], p[c], p[d], mat)

    def tube(self, a, b, r0, r1, mat=0, sides=6):
        a, b = Vector(a), Vector(b)
        axis = (b - a).normalized()
        side = axis.orthogonal().normalized()
        other = axis.cross(side)
        ring = [side * math.cos(t * math.tau / sides) + other * math.sin(t * math.tau / sides) for t in range(sides)]
        for i in range(sides):
            p, q = ring[i], ring[(i + 1) % sides]
            self.quad(a + p * r0, a + q * r0, b + q * r1, b + p * r1, mat)

    def build(self, name, mats, smooth=False):
        mesh = bpy.data.meshes.new(name)
        mesh.from_pydata(self.v, [], self.f)
        for m in mats:
            mesh.materials.append(m)
        mesh.polygons.foreach_set('material_index', self.m)
        if smooth:
            mesh.polygons.foreach_set('use_smooth', [True] * len(self.f))
        mesh.update()
        ob = bpy.data.objects.new(name, mesh)
        bpy.context.scene.collection.objects.link(ob)
        return ob


# --- Материалы: всё тонет в дымке по расстоянию ---

HAZE = {}


def material(name, color, rough=.9, noise_scale=.15, contrast=.5, emit=None, haze=True, stain=True, metal=0.0):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    n, l = m.node_tree.nodes, m.node_tree.links
    out = n['Material Output']
    b = n['Principled BSDF']
    b.inputs['Roughness'].default_value = rough
    b.inputs['Metallic'].default_value = metal
    base = srgb(color)
    geo = n.new('ShaderNodeNewGeometry')
    tex = n.new('ShaderNodeTexNoise')
    tex.inputs['Scale'].default_value = noise_scale
    tex.inputs['Detail'].default_value = 8
    mapping = n.new('ShaderNodeMapping')
    mapping.inputs['Scale'].default_value = (1, 1, .22 if stain else 1)  # потёки вниз
    l.new(geo.outputs['Position'], mapping.inputs['Vector'])
    l.new(mapping.outputs['Vector'], tex.inputs['Vector'])
    ramp = n.new('ShaderNodeValToRGB')
    ramp.color_ramp.elements[0].position = .32
    ramp.color_ramp.elements[1].position = .68
    ramp.color_ramp.elements[0].color = (*[c * (1 - contrast) for c in base], 1)
    ramp.color_ramp.elements[1].color = (*base, 1)
    l.new(tex.outputs['Fac'], ramp.inputs['Fac'])
    l.new(ramp.outputs['Color'], b.inputs['Base Color'])
    last = b.outputs['BSDF']
    if emit:
        b.inputs['Emission Color'].default_value = (*emit[0], 1)
        b.inputs['Emission Strength'].default_value = emit[1]
    if haze:
        cam = n.new('ShaderNodeCameraData')
        fac = n.new('ShaderNodeMapRange')
        fac.inputs['From Min'].default_value = HAZE['near']
        fac.inputs['From Max'].default_value = HAZE['far']
        fac.inputs['To Max'].default_value = HAZE['max']
        fac.interpolation_type = 'SMOOTHSTEP'
        glow = n.new('ShaderNodeEmission')
        glow.inputs['Color'].default_value = (*HAZE['color'], 1)
        mix = n.new('ShaderNodeMixShader')
        l.new(cam.outputs['View Distance'], fac.inputs['Value'])
        l.new(fac.outputs['Result'], mix.inputs['Fac'])
        l.new(last, mix.inputs[1])
        l.new(glow.outputs['Emission'], mix.inputs[2])
        last = mix.outputs['Shader']
    l.new(last, out.inputs['Surface'])
    return m


def flat(name, color, strength=1.0):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    n = m.node_tree.nodes
    e = n.new('ShaderNodeEmission')
    e.inputs['Color'].default_value = (*color, 1)
    e.inputs['Strength'].default_value = strength
    m.node_tree.links.new(e.outputs['Emission'], n['Material Output'].inputs['Surface'])
    return m


# --- Сцена ---

def reset(world, strength=1.0):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s = bpy.context.scene
    s.render.engine = 'CYCLES'
    s.cycles.device = 'CPU'
    s.cycles.samples = 32 if SCALE > .5 else 24
    s.cycles.use_denoising = True
    s.cycles.max_bounces = 3
    s.render.film_transparent = True
    s.render.resolution_x, s.render.resolution_y = W, H
    s.render.image_settings.file_format = 'PNG'
    s.render.image_settings.color_mode = 'RGBA'
    s.view_settings.view_transform = 'Standard'
    w = bpy.data.worlds.new('w')
    s.world = w
    w.use_nodes = True
    bg = next(n for n in w.node_tree.nodes if n.type == 'BACKGROUND')
    bg.inputs['Color'].default_value = (*world, 1)
    bg.inputs['Strength'].default_value = strength
    cam = bpy.data.cameras.new('c')
    cam.angle = math.radians(55)
    cam.shift_y = (HORIZON - .5) * H / W
    cam.clip_end = 5000
    ob = bpy.data.objects.new('c', cam)
    ob.location = (0, 0, EYE)
    ob.rotation_euler = (math.radians(90), 0, 0)
    s.collection.objects.link(ob)
    s.camera = ob


def sun(direction, color, strength, angle=3):
    d = bpy.data.lights.new('sun', 'SUN')
    d.energy, d.color, d.angle = strength, color, math.radians(angle)
    o = bpy.data.objects.new('sun', d)
    o.rotation_euler = Vector(direction).to_track_quat('-Z', 'Y').to_euler()
    bpy.context.scene.collection.objects.link(o)


def lamp(at, color, power, size=.3):
    d = bpy.data.lights.new('lamp', 'POINT')
    d.energy, d.color, d.shadow_soft_size = power, color, size
    o = bpy.data.objects.new('lamp', d)
    o.location = at
    bpy.context.scene.collection.objects.link(o)


def shoot(name):
    path = os.path.join(OUT, name + '.png')
    bpy.context.scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
    print('слой', name, flush=True)


# --- Город. Одинаковый в Актах I и III: зерно одно ---

WALL, SEAM, GLASS, DARK, LIT, ROOF, PARAPET = range(7)


def block(mesh, rng, x, y, turn, length, floors, ruined, depth=12.0):
    """Панельный дом: швы, утопленные окна, лоджии, надстройки на крыше."""
    t = Matrix.Translation((x, y, 0)) @ Matrix.Rotation(math.radians(turn), 4, 'Z')
    q = lambda a, b, c: t @ Vector((a, b, c))
    fh, pw = 2.8, 3.2
    n = int(length / pw)
    length = n * pw
    h = floors * fh + .9
    mesh.box((-length / 2, 0, 0), (length / 2, depth, h), WALL, t)
    mesh.box((-length / 2 - .15, -.15, h), (length / 2 + .15, depth + .15, h + .7), PARAPET, t)
    for i in range(max(1, n // 7)):
        cx = -length / 2 + (i + .5) * length / max(1, n // 7)
        mesh.box((cx - 2.5, 3, h), (cx + 2.5, 8, h + 3.2), WALL, t)
        for k in range(2):
            ax = cx + rng.uniform(-6, 6)
            mesh.box((ax, 5, h), (ax + .06, 5.06, h + 4.5), PARAPET, t)
            for z in (3.2, 3.8, 4.3):
                mesh.box((ax - .9, 5, h + z), (ax + .9, 5.05, h + z + .05), PARAPET, t)
    loggias = {i for i in range(n) if i % 7 in (2, 5)}
    for f in range(floors):
        z = .9 + f * fh
        mesh.box((-length / 2, -.03, z - .04), (length / 2, 0, z + .04), SEAM, t)
        for i in range(n):
            x0 = -length / 2 + i * pw
            mesh.box((x0 - .03, -.03, z), (x0 + .03, 0, z + fh), SEAM, t)
            lit = rng.random() < .13
            broken = rng.random() < .55
            stair = i % 7 == 0
            if i in loggias:
                mesh.box((x0 + .1, -1.1, z - .1), (x0 + pw - .1, 0, z + .05), WALL, t)
                if not (ruined and rng.random() < .25):
                    mesh.box((x0 + .1, -1.15, z), (x0 + pw - .1, -1.08, z + 1.05), PARAPET, t)
                mesh.box((x0 + .1, -1.1, z), (x0 + .2, 0, z + fh - .1), WALL, t)
                mesh.box((x0 + pw - .2, -1.1, z), (x0 + pw - .1, 0, z + fh - .1), WALL, t)
            a, b = x0 + .75, x0 + pw - .75
            z0, z1 = z + .85, z + 2.3
            if stair:
                a, b, z0, z1 = x0 + 1.0, x0 + 2.2, z + 1.8, z + 2.7
            mat = DARK if ruined and broken else (LIT if lit and not stair else GLASS)
            mesh.quad(q(a, -.02, z0), q(b, -.02, z0), q(b, -.02, z1), q(a, -.02, z1), mat)
            if mat != DARK:
                for u in (a, (a + b) / 2 + .15, b):
                    mesh.box((u - .05, -.06, z0), (u + .05, -.02, z1), PARAPET, t)
                for v in (z0, z1):
                    mesh.box((a, -.06, v - .05), (b, -.02, v + .05), PARAPET, t)
    # Торец: редкие окна
    for f in range(floors):
        z = .9 + f * fh
        for s in (-1, 1):
            e = s * (length / 2 + .02)
            lit = rng.random() < .1
            mesh.box((s * length / 2 - .03, 0, z - .04), (s * length / 2 + .03, depth, z + .04), SEAM, t)
            p = [q(e, 5, z + .85), q(e, 6.6, z + .85), q(e, 6.6, z + 2.3), q(e, 5, z + 2.3)]
            mesh.quad(*(p if s > 0 else p[::-1]), DARK if ruined and rng.random() < .5 else (LIT if lit else GLASS))


def grow_trees(mats, bare):
    """Несколько деревьев-образцов: дальше ставим их связанные копии."""
    out = []
    for k in range(5):
        rng = random.Random(40 + k)
        m = Mesh()
        m.tube((0, 0, 0), (0, 0, 1.6), .16, .12, 0, 6)
        for _ in range(7 if k < 3 else 5):
            a = rng.uniform(0, math.tau)
            branch(m, rng, (0, 0, rng.uniform(1.0, 1.8)), (math.cos(a) * .55, math.sin(a) * .55, 1.0), rng.uniform(2.6, 4.2), .08, 2 if bare and k % 2 else 3,
                   None if bare and k % 2 else (.10, .24, 3))
        o = m.build(f'tree{k}', mats)
        o.location = (0, -500, -100)
        out.append(o)
    return out


def place(tree, rng, x, y, size):
    o = bpy.data.objects.new('t', tree.data)
    o.location = (x, y, 0)
    o.rotation_euler = (0, 0, rng.uniform(0, 6.28))
    o.scale = (size, size, size * rng.uniform(.9, 1.25))
    bpy.context.scene.collection.objects.link(o)


BLOCKS = [  # x, y, поворот, длина, этажи
    (-78, 118, 62, 70, 9), (-120, 205, 12, 90, 9), (-52, 236, 20, 60, 9), (-150, 330, 4, 120, 9), (-34, 345, 78, 80, 9),
    (-105, 440, 0, 110, 9), (-190, 420, 30, 60, 16), (-20, 560, 6, 90, 9), (-95, 600, 0, 40, 16),
    (92, 150, -66, 80, 9), (150, 230, -14, 100, 9), (112, 330, -72, 70, 9), (205, 350, 0, 90, 16), (165, 470, -8, 110, 9),
    (250, 500, 0, 120, 9), (235, 640, 10, 60, 16), (-260, 560, 0, 140, 9),
]


def city(mats, ruined):
    rng = random.Random(1986)
    mesh = Mesh()
    for row in BLOCKS:
        block(mesh, random.Random(hash(row)), row[0], row[1], row[2], row[3], row[4], ruined)
    mesh.build('city', mats)
    ground = Mesh()
    ground.quad((-900, 20, 0), (900, 20, 0), (900, 1500, 0), (-900, 1500, 0), 0)
    ground.box((-7, 20, 0), (9, 860, .05), 1)
    ground.build('ground', [mats[7], mats[8]])
    kinds = grow_trees([mats[10], mats[9]], ruined)
    for i in range(420 if ruined else 300):
        y = 62 + 760 * rng.random() ** 1.3
        x = rng.uniform(-.62, .62) * y
        if -11 < x - 1 < 13:
            x += 24 * (1 if x > 1 else -1)
        place(kinds[rng.randrange(5)], rng, x, y, rng.uniform(.75, 1.7))


def plant(mats, state):
    """ЧАЭС на горизонте. state: 0 целая, 1 разрушенный блок, 2 саркофаг отдельно."""
    m = Mesh()
    t = Matrix.Translation(PLANT)
    if state < 2:
        m.box((-330, 0, 0), (150, 50, 31), 0, t)            # машзал
        for i in range(24):
            m.box((-330 + i * 20, -1.2, 0), (-329 + i * 20, 0, 31), 1, t)
        m.box((-330, -.3, 18), (150, 0, 24), 2, t)
        m.box((-250, 50, 0), (-150, 110, 58), 0, t)          # блок 3
        m.box((-225, 60, 58), (-175, 100, 70), 1, t)
        m.box((-150, 50, 0), (-60, 100, 48), 0, t)
        if state == 0:
            m.box((-60, 50, 0), (40, 110, 58), 0, t)
            m.box((-35, 60, 58), (15, 100, 72), 1, t)
        else:
            rng = random.Random(4)
            for i in range(26):  # рваная стена
                x = -60 + i * 3.9
                top = 52 - 34 * math.exp(-((x + 5) / 24) ** 2) + rng.uniform(-5, 5)
                m.box((x, 50, 0), (x + 4, 66, top), 0, t)
                m.box((x, 96, 0), (x + 4, 110, top + rng.uniform(0, 10)), 1, t)
            for i in range(60):
                x = rng.gauss(-8, 24)
                m.box((0, 0, 0), (rng.uniform(1, 7), 4, rng.uniform(1, 5)), 1, t @ Matrix.Translation((x, 40 + rng.uniform(-14, 10), rng.uniform(0, 14))) @ Matrix.Rotation(rng.uniform(-1, 1), 4, 'Y'))
        # Труба с красно-белыми поясами и фермой
        c = Vector((-105, 80, 0)) + PLANT
        for k in range(10):
            z0, z1 = 62 + k * 9, 62 + (k + 1) * 9
            m.tube(c + Vector((0, 0, z0)), c + Vector((0, 0, z1)), 5.2, 5.2, 3 if k % 2 else 4, 14)
        for i in range(4):
            a = i * math.pi / 2 + .6
            for k in range(8):
                r0, r1 = 13 - k, 12 - k
                z0, z1 = 48 + k * 11, 48 + (k + 1) * 11
                p = lambda r, z, d=0: c + Vector((r * math.cos(a + d), r * math.sin(a + d), z))
                m.tube(p(r0, z0), p(r1, z1), .5, .5, 1, 4)
                m.tube(p(r0, z0), p(r1, z1, math.pi / 2), .3, .3, 1, 4)
                m.tube(p(r1, z1), p(r1, z1, math.pi / 2), .3, .3, 1, 4)
    else:
        for i in range(9):  # каскадная стена и контрфорсы
            m.box((-66, 22 - 0 * i, 0), (46, 34, 12 * 1), 0, t)
        for k, (w, z) in enumerate(((56, 14), (54, 27), (51, 40), (47, 51))):
            m.box((-10 - w, 26 + k * 7, 0), (-10 + w, 100, z), 0, t)
        for i in range(15):
            x = -58 + i * 7.2
            m.box((x, 24, 0), (x + 1.6, 50, 46), 1, t)
        a = [Vector((-57, 44, 51)), Vector((37, 44, 51)), Vector((32, 74, 66)), Vector((-52, 74, 66)), Vector((-57, 104, 51)), Vector((37, 104, 51))]
        a = [t @ p for p in a]
        m.quad(a[0], a[1], a[2], a[3], 2)
        m.quad(a[3], a[2], a[5], a[4], 2)
        m.quad(a[0], a[3], a[4], a[4], 0)
        m.quad(a[1], a[5], a[2], a[2], 0)
        for i in range(12):
            x = -55 + i * 7.6
            m.tube(t @ Vector((x, 44, 51.4)), t @ Vector((x + 1 - i * .1, 74, 66.4)), .5, .5, 1, 4)
    m.build('plant', mats)


# --- Передний план ---

def branch(mesh, rng, at, direction, length, radius, level, leaves=None):
    p, d = Vector(at), Vector(direction).normalized()
    steps = 5
    for i in range(steps):
        bend = Vector((rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(-.7, .9))) * .28
        d = (d + bend).normalized()
        q = p + d * length / steps
        r1 = radius * (1 - (i + 1) / steps * .55)
        mesh.tube(p, q, radius * (1 - i / steps * .55), r1, 0, 5)
        if level > 0 and i > 0:
            for _ in range(2 if level > 1 else 3):
                side = (d + Vector((rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(-.8, 1))) * .95).normalized()
                branch(mesh, rng, q, side, length * rng.uniform(.42, .62), r1 * .6, level - 1, leaves)
        if leaves and level == 0:
            small, big, count = leaves
            for _ in range(count):
                a = q + Vector([rng.uniform(-big, big) for _ in range(3)])
                u = Vector([rng.uniform(-1, 1) for _ in range(3)]).normalized() * rng.uniform(small, big)
                v = u.orthogonal().normalized() * u.length
                mesh.quad(a - u, a + v, a + u, a - v, 1)
        p = q


def aerial(m, x, y, z, h, turn):
    t = Matrix.Translation((x, y, z)) @ Matrix.Rotation(turn, 4, 'Z')
    m.box((-.02, -.02, 0), (.02, .02, h), 1, t)
    m.box((-.55, -.012, h - .15), (.55, .012, h - .12), 1, t)
    for i in range(6):
        k = .42 - i * .035
        m.box((-.5 + i * .19, -k, h - .14), (-.49 + i * .19, k, h - .125), 1, t)


def roof(m):
    """Край крыши под камерой: парапет, вентшахты, антенны."""
    z = EYE - 1.75
    m.box((-9, 3.5, z - 2), (9, 9.0, z), 0)
    m.box((-9, 8.9, z), (9, 9.15, z + .42), 0)
    m.box((-9, 8.82, z + .42), (9, 9.23, z + .47), 1)
    for x, w, h in ((-3.1, .9, .95), (2.0, .7, .75), (3.9, 1.0, 1.05)):
        m.box((x, 7.3, z), (x + w, 8.0, z + h), 0)
        m.box((x - .1, 7.2, z + h), (x + w + .1, 8.1, z + h + .07), 1)
    aerial(m, -2.2, 7.6, z, 3.0, .5)
    aerial(m, 3.2, 7.9, z, 2.6, -.4)
    for i in range(7):
        a = Vector((-2.2 + i * .77, 7.6 + i * .04, z + 2.6 - .5 * math.sin(math.pi * i / 7)))
        b = Vector((-2.2 + (i + 1) * .77, 7.6 + (i + 1) * .04, z + 2.6 - .5 * math.sin(math.pi * (i + 1) / 7)))
        m.tube(a, b, .008, .008, 1, 4)


def lamp_frame(m):
    """Ржавая ферма с аварийной лампой справа."""
    z = EYE - 1.75
    m.box((-9, 3.5, z - 2), (9, 8.6, z), 2)
    for i in range(70):
        rng = random.Random(i)
        m.box((0, 0, 0), (rng.uniform(.04, .35), rng.uniform(.04, .3), rng.uniform(.03, .16)), 2, Matrix.Translation((rng.uniform(-4.5, 4.5), rng.uniform(5.5, 8.5), z)) @ Matrix.Rotation(rng.uniform(0, 3), 4, 'Z') @ Matrix.Rotation(rng.uniform(-.5, .5), 4, 'X'))
    a, b, y = 2.15, 2.95, 7.0
    for x in (a, b):
        m.box((x - .045, y - .045, z), (x + .045, y + .045, z + 5), 0)
        m.box((x - .05, y + .7, z), (x + .04, y + .78, z + 5), 0)
    for i in range(8):
        h = z + i * .62
        m.tube((a, y, h), (b, y, h + .62), .022, .022, 0, 5) if i % 2 else m.tube((b, y, h), (a, y, h + .62), .022, .022, 0, 5)
        m.box((a, y - .02, h - .02), (b, y + .02, h + .02), 0)
        m.box((a - .02, y, h - .02), (a + .02, y + .75, h + .02), 0)
    m.box((a - 1.0, y - .05, z + 2.75), (b + 1.6, y + .05, z + 2.87), 0)
    for i in range(9):  # оборванный кабель
        t0, t1 = i / 9, (i + 1) / 9
        p = lambda t: (a - .95 + .25 * t * t, y - .03, z + 2.75 - 1.5 * t)
        m.tube(p(t0), p(t1), .013, .013, 1, 5)
    # Плафон в решётке
    lx, lz = 1.72, z + 2.52
    m.box((lx - .13, y - .12, lz + .12), (lx + .13, y + .12, lz + .24), 0)
    m.tube((lx, y, lz + .12), (lx, y, lz - .14), .085, .06, 3, 12)
    for i in range(8):
        t = i * math.tau / 8
        m.tube((lx + .12 * math.cos(t), y + .12 * math.sin(t), lz + .12), (lx + .05 * math.cos(t), y + .05 * math.sin(t), lz - .19), .008, .008, 0, 4)
    return Vector((lx, y, lz))


# --- Купол «Второго Взрыва»: клубы, светящиеся изнутри ---

def dome():
    reset((.02, .012, .012), 1)
    sun((.5, .8, -.6), (.75, .55, .5), 1.2, 20)
    m = bpy.data.materials.new('ash')
    m.use_nodes = True
    n, l = m.node_tree.nodes, m.node_tree.links
    b = n['Principled BSDF']
    b.inputs['Base Color'].default_value = (.095, .066, .060, 1)
    b.inputs['Roughness'].default_value = 1
    ao = n.new('ShaderNodeAmbientOcclusion')
    ao.inputs['Distance'].default_value = 26
    ramp = n.new('ShaderNodeValToRGB')
    e = ramp.color_ramp.elements
    e[0].position, e[0].color = .06, (.85, .10, .012, 1)
    e[1].position, e[1].color = .55, (.004, .0008, .0008, 1)
    e.new(.30).color = (.16, .010, .004, 1)
    l.new(ao.outputs['AO'], ramp.inputs['Fac'])
    l.new(ramp.outputs['Color'], b.inputs['Emission Color'])
    b.inputs['Emission Strength'].default_value = 1.0
    for x, power in ((-170, 3.0e5), (150, 3.0e5), (0, 4.5e5)):  # зарево у основания
        lamp(PLANT + Vector((x, -230, 20)), (1, .10, .03), power, 40)
    rng = random.Random(2012)
    cloud = Mesh()
    base = bmesh.new()
    bmesh.ops.create_icosphere(base, subdivisions=5 if SCALE > .4 else 4, radius=1)
    verts = [v.co.copy() for v in base.verts]
    faces = [tuple(v.index for v in f.verts) for f in base.faces]
    base.free()
    for i in range(150):
        a, k = rng.uniform(0, math.pi), rng.random()
        el = math.asin(rng.uniform(0, .98))
        R = 250 if i < 115 else 170
        c = PLANT + Vector((-10 + R * 1.25 * math.cos(el) * math.cos(a), 130 - 90 * math.cos(el) * math.sin(a), R * .86 * math.sin(el)))
        r = rng.uniform(34, 70) * (1 if i < 115 else 1.35)
        seed = Vector((rng.uniform(0, 99), rng.uniform(0, 99), rng.uniform(0, 99)))
        start = len(cloud.v)
        for v in verts:
            d = .84 + .55 * abs(noise.noise(v * 1.5 + seed)) + .34 * abs(noise.noise(v * 3.4 + seed)) + .20 * abs(noise.noise(v * 7 + seed)) + .06 * abs(noise.noise(v * 13 + seed))
            cloud.v.append(tuple(c + v * r * d))
        cloud.f += [tuple(start + j for j in f) for f in faces]
        cloud.m += [0] * len(faces)
    cloud.build('dome', [m], True)
    shoot('act2_dome')


# --- ДП-5В: корпус, шкала, ручка. Стрелку рисует игра ---

def dosimeter():
    reset((.09, .085, .08), 1)
    s = bpy.context.scene
    s.render.resolution_x = s.render.resolution_y = int(1024 * SCALE)
    cam = s.camera
    cam.location, cam.rotation_euler = (0, 0, 10), (0, 0, 0)
    cam.data.shift_y, cam.data.type, cam.data.ortho_scale = 0, 'ORTHO', 2.3
    HAZE.update(near=1, far=2, max=0, color=(0, 0, 0))
    body = material('body', '4b5046', .5, 3, .45, haze=False, stain=False)
    dark = material('dark', '17181a', .35, 4, .4, haze=False, stain=False)
    paper = material('paper', 'b9ae8c', .8, 2.5, .25, haze=False, stain=False)
    ink = material('ink', '15120f', .8, 2, .1, haze=False, stain=False)
    red = material('red', '7c1d14', .7, 2, .2, haze=False, stain=False)
    steel = material('steel', '8b8a84', .35, 6, .5, haze=False, stain=False, metal=.8)

    def rounded(lo, hi, mat, bevel):
        m = Mesh()
        m.box(lo, hi)
        o = m.build('b', [mat])
        w = o.modifiers.new('w', 'WELD')
        w.merge_threshold = .0001
        mod = o.modifiers.new('v', 'BEVEL')
        mod.width, mod.segments = bevel, 5
        for p in o.data.polygons:
            p.use_smooth = True
        return o
    rounded((-1, -1.05, -.6), (1, 1.05, 0), body, .09)
    rounded((-.84, -.06, -.02), (.84, .92, .10), dark, .05)
    rounded((-.76, .02, .06), (.76, .84, .115), paper, .015)
    face = Mesh()
    c = Vector((0, .12, .122))
    ring = lambda r, a: c + Vector((r * math.sin(a), r * math.cos(a), 0))
    lim = math.radians(50)
    for i in range(80):
        a0, a1 = -lim + 2 * lim * i / 80, -lim + 2 * lim * (i + 1) / 80
        face.quad(ring(.545, a0), ring(.555, a0), ring(.555, a1), ring(.545, a1), 0)
        if i > 63:
            face.quad(ring(.565, a0), ring(.595, a0), ring(.595, a1), ring(.565, a1), 1)
    for i in range(26):
        a = -lim + 2 * lim * i / 25
        r = .64 if i % 5 == 0 else .60
        w = .004 if i % 5 == 0 else .0025
        face.quad(ring(.55, a - w / .55), ring(r, a - w / .55), ring(r, a + w / .55), ring(.55, a + w / .55), 0)
    face.build('scale', [ink, red])
    for text, at, size in [(str(i), ring(.43, -lim + 2 * lim * i / 5), .10) for i in range(6)] + [('мР/ч', Vector((.0, .33, .122)), .08), ('ДП-5В', Vector((-.45, -.23, .012)), .11)]:
        cu = bpy.data.curves.new('t', 'FONT')
        cu.body, cu.size, cu.align_x, cu.align_y = text, size, 'CENTER', 'CENTER'
        cu.materials.append(ink if at.z > .1 else paper)
        o = bpy.data.objects.new('t', cu)
        o.location = at
        s.collection.objects.link(o)
    parts = Mesh()
    parts.tube((.45, -.55, 0), (.45, -.55, .2), .29, .25, 0, 40)
    parts.tube((.45, -.55, .2), (.45, -.55, .201), .25, .001, 0, 40)
    parts.box((-.045, -.27, .19), (.045, .27, .3), 0, Matrix.Translation((.45, -.55, 0)) @ Matrix.Rotation(-.7, 4, 'Z'))
    for x, y in ((-.62, -.6), (-.3, -.6)):
        parts.tube((x, y, 0), (x, y, .07), .10, .10, 1, 30)
        parts.tube((x, y, .07), (x, y, .12), .065, .06, 0, 30)
        parts.tube((x, y, .12), (x, y, .121), .06, .001, 0, 30)
    for x in (-.88, .88):
        for y in (-.93, .95):
            parts.tube((x, y, 0), (x, y, .03), .045, .04, 1, 16)
            parts.tube((x, y, .03), (x, y, .031), .04, .001, 1, 16)
    parts.build('parts', [dark, steel])
    a = bpy.data.lights.new('a', 'AREA')
    a.energy, a.size, a.color = 130, 1.6, (1, .8, .6)
    o = bpy.data.objects.new('a', a)
    o.location = (-3, 3, 3.2)
    o.rotation_euler = (Vector((0, 0, 0)) - o.location).to_track_quat('-Z', 'Y').to_euler()
    s.collection.objects.link(o)
    shoot('act2_dosimeter')


# --- Небо: облака на плоскости над головой, уходят к горизонту ---

def fbm(x, y, seed, octaves=6):
    rng = np.random.default_rng(seed)
    out, amp = np.zeros_like(x), .5
    for _ in range(octaves):
        g = rng.random((256, 256))
        xi, yi = np.floor(x).astype(int), np.floor(y).astype(int)
        fx, fy = x - xi, y - yi
        fx, fy = fx * fx * (3 - 2 * fx), fy * fy * (3 - 2 * fy)
        at = lambda a, b: g[(yi + b) % 256, (xi + a) % 256]
        out += amp * ((at(0, 0) * (1 - fx) + at(1, 0) * fx) * (1 - fy) + (at(0, 1) * (1 - fx) + at(1, 1) * fx) * fy)
        x, y, amp = x * 2.03 + 17.1, y * 2.03 + 9.2, amp * .52
    return out


def sky(name, stops, cloud_dark, cloud_lit, glow, cover, seed, stretch=(1.4, 1.0), ash_dome=False):
    u, v = np.meshgrid((np.arange(W) + .5) / W, (np.arange(H) + .5) / H)
    up = np.clip((HORIZON - v) / HORIZON, 0, 1)
    pos = [s[0] for s in stops]
    col = np.stack([np.interp(up, pos, [srgb(s[1])[i] for s in stops]) for i in range(3)], -1)
    depth = 1 / (up * .62 + .045)
    x, y = (u - .54) * depth * 2.2 * stretch[0], depth * 1.0 * stretch[1]
    warp = fbm(x * .6 + 4, y * .6, seed + 9, 4)
    n = fbm(x + warp * 1.6, y + warp * 1.2, seed)
    n2 = fbm(x + warp * 1.6 + .10, y + warp * 1.2 - .16, seed)
    d = np.clip((n - cover + .06) / .30, 0, 1)
    d = d * d * (3 - 2 * d) * np.clip(up * 9, 0, 1)
    lit = np.clip(.45 + (n - n2) * 4.5, 0, 1)
    sunny = np.exp(-(((u - glow[0]) / glow[1]) ** 2 + ((v - HORIZON) / glow[2]) ** 2))
    col += np.array(srgb(glow[3])) * (sunny * glow[4])[..., None]
    a, b = np.array(srgb(cloud_dark)), np.array(srgb(cloud_lit))
    cloud = a + (b - a) * (lit * (.35 + .9 * sunny + .25 * (1 - up)))[..., None]
    col = col * (1 - d[..., None] * .85) + cloud * d[..., None] * .85
    if ash_dome:  # внутренний свод пепельного купола: светлее к кромке, багровый отсвет у земли
        rad = np.hypot((u - .54) / .47, (HORIZON - v) / .50) + (n - .5) * .10
        inside = np.clip((1.0 - rad) / .05, 0, 1)
        col *= (1 - inside * .42)[..., None]
        rim = np.exp(-(np.where(rad < .97, (rad - .97) / .20, (rad - .97) / .035)) ** 2) * np.clip(.25 + 1.5 * (n - .3), 0, 1)
        col += np.array(srgb('6a3f34')) * (rim * .34 + inside * np.exp(-up * 7) * .35)[..., None]
    save(name, np.dstack([col, np.ones((H, W))]))


def save(name, linear):
    c = np.clip(linear, 0, 1)
    rgb = np.where(c[..., :3] < .0031308, c[..., :3] * 12.92, 1.055 * c[..., :3] ** (1 / 2.4) - .055)
    rgb += (np.random.default_rng(1).random(rgb.shape) - .5) / 128  # против полос на плавном небе
    px = np.dstack([np.clip(rgb, 0, 1), c[..., 3]])[::-1].astype(np.float32)
    img = bpy.data.images.new(name, linear.shape[1], linear.shape[0], alpha=True)
    img.alpha_mode = 'STRAIGHT'
    img.pixels.foreach_set(px.ravel())
    img.filepath_raw, img.file_format = os.path.join(OUT, name + '.png'), 'PNG'
    img.save()
    print('слой', name, flush=True)


# --- Акты ---

def city_materials(wall, seam, ruined):
    glass = material('glass', '2a2724' if not ruined else '1d2020', .25, .5, .4)
    return [material('wall', wall, .95, .22, .55 if ruined else .3), material('seam', seam), glass,
            material('hole', '050505'), glass, material('roof', '2a2825'), material('parapet', seam, .9, .3, .5),
            material('ground', '201c17' if not ruined else '23261f', 1, .05, .6, stain=False),
            material('road', '2b2621' if not ruined else '2d2f2d', .8, .08, .5, stain=False),
            material('tree', '34331a' if not ruined else '2c3a2e', 1, .4, .6, stain=False), material('bark', '1f1a15', 1, 2, .4)]


def plant_materials():
    return [material('p', '5f5a52', .9, .03, .4), material('p2', '4a4640', .9, .03, .4), material('p3', '2f2c29'),
            material('red', '6b2a20', .8), material('white', '9a9184', .8)]


def act1_light():
    reset(srgb('4a3a2c'), .75)
    sun((.75, -.55, -.16), (1.0, .56, .26), 2.6, 2)
    sun((-.4, .8, -.5), (.65, .5, .42), .35, 30)
    HAZE.update(near=60, far=1050, max=.80, color=srgb('6b4a30'))


def act1_sky():
    reset((0, 0, 0))
    sky('act1_sky', [(0, 'b07a45'), (.10, '9a6a41'), (.30, '6a4e3a'), (.65, '3a302b'), (1, '1f1c1c')], '2b2320', 'c98a52', (.40, .34, .20, 'e09a50', .55), .47, 3)


def act1_city():
    act1_light()
    city(city_materials('8f8069', '5a4f42', False), False)
    plant(plant_materials(), 0)
    shoot('act1_city')


def act1_windows():
    act1_light()
    black = flat('k', (0, 0, 0))
    white = flat('w', (1, 1, 1))
    mats = [black] * 11
    mats[LIT] = white
    city(mats, False)
    plant([black] * 5, 0)
    bpy.context.scene.cycles.samples = 16
    bpy.context.scene.render.film_transparent = False
    bpy.context.scene.world.node_tree.nodes[0].inputs[0].default_value = (0, 0, 0, 1)
    for n in bpy.context.scene.world.node_tree.nodes:
        if n.type == 'BACKGROUND':
            n.inputs['Strength'].default_value = 0
    shoot('act1_windows')


def act1_near():
    reset(srgb('4a3a2c'), .45)
    sun((.75, -.55, -.16), (1.0, .56, .26), 1.6, 2)
    HAZE.update(near=60, far=1050, max=.0, color=(0, 0, 0))
    m = Mesh()
    roof(m)
    m.build('roof', [material('r', '3a332c', .95, 2.5, .6, haze=False), material('r2', '1d1a18', .6, 3, .4, haze=False)])
    b = Mesh()
    rng = random.Random(7)
    for at, d, l in (((5.6, 6.5, EYE + .6), (-.75, .1, .55), 2.6), ((-5.2, 6.8, EYE + 1.2), (.7, .1, .6), 2.0)):
        branch(b, rng, at, d, l, .05, 3, (.010, .024, 1))
    b.build('tree', [material('bark', '1c1713', 1, 6, .4, haze=False), material('leaf', '3a3a1c', .8, 9, .5, haze=False)])
    shoot('act1_near')


def act2_sky():
    reset((0, 0, 0))
    sky('act2_sky', [(0, '55524e'), (.12, '45464a'), (.4, '2b2e32'), (1, '101214')], '16181a', '5d6062', (.54, .30, .22, '6a5a4c', .25), .44, 11)


def act2_light():
    # Ближе к станции: город позади камеры
    reset(srgb('4a4e4d'), .55)
    sun((.55, .6, -.6), (.8, .85, .9), .55, 30)
    HAZE.update(near=250, far=1500, max=.55, color=srgb('4a4e4d'))
    cam = bpy.context.scene.camera
    cam.location = (PLANT.x - 40, PLANT.y - 470, 20)


def act2_plant():
    act2_light()
    plant(plant_materials(), 1)
    g = Mesh()
    g.quad((-900, 300, 0), (1000, 300, 0), (1000, 1500, 0), (-900, 1500, 0), 0)
    rng = random.Random(3)
    kinds = grow_trees([material('bark', '15130f', 1, 2, .4), material('leaf', '20261f', 1, .4, .6, stain=False)], True)
    for i in range(170):
        y = rng.uniform(520, 870)
        place(kinds[rng.randrange(5)], rng, PLANT.x - 40 + rng.uniform(-.62, .62) * (y - 400), y, rng.uniform(.9, 1.9))
    for i in range(40):  # ограда Зоны
        x = PLANT.x - 160 + i * 6
        g.box((x, 490, 0), (x + .22, 490.2, 6), 2)
        for z in (1, 2.2, 3.4, 4.6, 5.8):
            g.box((x, 490, z), (x + 6, 490.06, z + .06), 2)
    g.build('g', [material('ground', '262624', 1, .05, .6, stain=False), material('none', '000000'), material('fence', '15130f')])
    shoot('act2_plant')


def act2_sarcophagus():
    act2_light()
    plant([material('s', '6c6a66', .9, .06, .55), material('s2', '45433f', .9, .06, .5), material('s3', '5e4a3c', .7, .08, .6)], 2)
    shoot('act2_sarcophagus')


def act3_sky():
    reset((0, 0, 0))
    sky('act3_sky', [(0, '6f6a62'), (.15, '5a5650'), (.45, '3f3b39'), (1, '221d1d')], '241f1f', '7d7369', (.60, .40, .25, '7a5440', .28), .40, 21, (1.1, .8), True)


def act3_city():
    reset(srgb('7a8b99'), .55)
    sun((.3, .7, -.8), (.75, .78, .8), .8, 40)
    HAZE.update(near=70, far=1000, max=.80, color=srgb('544f4a'))
    city(city_materials('6a6b66', '4a3b30', True), True)
    plant(plant_materials(), 1)
    plant(plant_materials(), 2)
    shoot('act3_city')


def act3_frame():
    reset(srgb('7a8b99'), .16)
    sun((.3, .7, -.8), (.75, .78, .8), .35, 40)
    HAZE.update(near=60, far=1050, max=.0, color=(0, 0, 0))
    m = Mesh()
    at = lamp_frame(m)
    m.build('frame', [material('rust', '5e3a24', .85, 5, .75, haze=False, stain=False), material('cable', '0c0b0a', .7, 3, .2, haze=False), material('slab', '3d403f', .95, 1.4, .6, haze=False, stain=False), flat('bulb', srgb('ffb35a'), 2.2)])
    lamp(at + Vector((0, -.25, -.1)), srgb('d9822b'), 22, .1)
    shoot('act3_frame')


def act3_branches():
    reset(srgb('7a8b99'), .10)
    HAZE.update(near=60, far=1050, max=.0, color=(0, 0, 0))
    lamp((1.6, 6.2, EYE + .7), srgb('d9822b'), 14, .2)
    b = Mesh()
    rng = random.Random(9)
    for at, d, l in (((4.2, 5.2, EYE - 1.6), (-.35, .0, .9), 3.0), ((4.4, 5, EYE + 1.4), (-.9, 0, .2), 2.4), ((-4.0, 5, EYE + 2.3), (.9, .1, -.25), 1.9)):
        branch(b, rng, at, d, l, .045, 3)
    b.build('tree', [material('bark', '1d1b18', 1, 6, .5, haze=False)])
    shoot('act3_branches')


def ash():
    """Бесшовная плитка хлопьев: яркость — непрозрачность."""
    n, rng = 512, np.random.default_rng(5)
    out = np.zeros((n, n))
    y, x = np.mgrid[0:n, 0:n]
    for _ in range(170):
        cx, cy, r, k, a = rng.random() * n, rng.random() * n, rng.uniform(.9, 3.2), rng.uniform(.35, 1), rng.random() * 3.14
        dx, dy = (x - cx + n / 2) % n - n / 2, (y - cy + n / 2) % n - n / 2
        u, v = dx * np.cos(a) + dy * np.sin(a), (dy * np.cos(a) - dx * np.sin(a)) * rng.uniform(1.2, 2.4)
        out = np.maximum(out, k * np.exp(-((u * u + v * v) / r ** 2) ** 1.5))
    save('ash', np.dstack([out ** 2.2] * 3 + [np.ones((n, n))]))


LAYERS = [ash, act1_sky, act1_city, act1_windows, act1_near, act2_sky, act2_plant, act2_sarcophagus, dome, dosimeter, act3_sky, act3_city, act3_frame, act3_branches]
os.makedirs(OUT, exist_ok=True)
for layer in LAYERS:
    if ONLY is None or layer.__name__ in ONLY:
        layer()

from PIL import Image  # noqa: E402  игре нужны сжатые слои
for name in os.listdir(OUT):
    if name.endswith('.png'):
        path = os.path.join(OUT, name)
        lossless = name in ('act1_windows.png', 'ash.png')
        Image.open(path).convert('L' if lossless else ('RGB' if 'sky' in name else 'RGBA')).save(path[:-3] + 'webp', quality=92, method=6, lossless=lossless)
        os.remove(path)
