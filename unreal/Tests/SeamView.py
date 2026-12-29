"""Matched Cycles views of two loaded, uncut 2114 tyres from FloorView exports.
Run from unreal/ using the same P35M rim and brake directories as FloorView.
  python3 Tests/SeamView.py render <out> <old_floor> <new_floor> <wheels> <brakes>  (bpy 4.3)
  python3 Tests/SeamView.py measure <out> <old_floor> <new_floor> <flex>  (bpy 4.3)
  python3 Tests/SeamView.py sheet <out>  (Pillow)
Both inputs are the supported after.npz and after.csv in their respective folders.
SeamView.csv measures the long strokes of E, L, E in TUBELESS against the
connected shell. Signed axle distance in mm is positive outside the rubber.
foot_lift_mm gives the maximum protrusion of the two normally buried edges.
"""
import argparse
import csv
import hashlib
from pathlib import Path
import shutil
import struct

import numpy as np

import FloorView

# Frozen target of the original 32 mm macro camera in FloorView. Its position
# came from the median of the cut cord vertices in that diagnostic only.
MACRO = (-.0017070286720991135, .09153720991952077, .00009642079162595962)
OVERVIEW = ((0., .087, .007), (-.029, .30, -.113), .177)


def supported(folder):
    with (folder/'after.csv').open() as stream:
        row, = csv.DictReader(stream)
    r = {k: float(v) for k, v in row.items()}
    if (any(r[k] for k in ('air', 'tear', 'arc', 'shift', 'rebound', 'weight')) or
            not np.allclose([r[k] for k in ('drop', 'height', 'scale', 'width', 'uz', 'fx')],
                            [6.0372, 22.4428, 1., .9243697478991596, 1., 1.])):
        raise ValueError(f'{folder} is not the matching, depressurised FL tyre')
    with np.load(folder/'after.npz') as mesh:
        v, f, tags = mesh['xyz'], mesh['faces'], mesh['tags']
        if (np.any(np.isin(tags, [250, 251])) or not np.isfinite(v).all() or
                abs(v[f, 2].min()) > .001 or mesh['height'] != r['height'] or
                not np.allclose(mesh['scale'], [r['scale'], r['width'], r['scale']])):
            raise ValueError(f'{folder} invalid contact or torn mesh')
        print(folder, len(v), 'vertices', len(f), 'triangles, floor mm', v[f, 2].min()*10.)
    return r


def render(out, before, after, wheels, brakes):
    if supported(before) != supported(after):
        raise ValueError('pose or pressure mismatch')
    if out.resolve() in {before.resolve(), after.resolve()}:
        raise ValueError('use a separate output folder')
    out.mkdir(exist_ok=True, parents=True)
    for state, folder in zip(FloorView.STATES, (before, after)):
        shutil.copyfile(folder/'after.npz', out/(state+'.npz'))
    FloorView.render(out, wheels, brakes, macro_focus=MACRO, overview=OVERVIEW)


def reference(flex):
    """Weld the unstressed P35M by position, then take only its connected carcass."""
    raw = (flex/'stock_samara_tyre_l.p35').read_bytes()
    if struct.unpack_from('<4s5I', raw) != (b'P35M', 1, 1, 1, 23798, 63990):
        raise ValueError('expected the single-section FL Samara R13')
    v = np.frombuffer(raw, '<f4', 23798*9, 24).reshape(-1, 9)
    f = np.frombuffer(raw, '<u4', offset=24+23798*36).reshape(-1, 3)
    # Local edge selectors below depend on the exact TyreFlex index order.
    if hashlib.sha256(f).hexdigest() != '5ed6ef57ecfb2d32c9cb6bc9bb9dd1a32122a01acfb6738c0f588bc756524929':
        raise ValueError('unexpected tyre topology, recheck stroke indices')
    points, mapping = np.unique(v[:, :3], axis=0, return_inverse=True)
    tri = mapping.reshape(-1)[f]
    root = np.arange(len(points))

    def find(i):
        while root[i] != i:
            root[i] = root[root[i]]
            i = root[i]
        return i

    for i, j, k in tri:
        root[find(j)] = root[find(k)] = find(i)
    groups = np.array([find(i) for i in tri[:, 0]])
    shell = groups == np.argmax(np.bincount(groups))
    if shell.sum() != 18912:
        raise ValueError('unexpected connected carcass')
    edges = {}
    for glyph, start, x in [('E1', 21144, 1.75351), ('L', 21162, -.30046), ('E2', 21180, -2.35285)]:
        # P35Sidewall::Stroke first emits P-U-F, P-F-E, M-F-V.
        # The embossed ridge is F-E. M-V and P-U should both stay buried.
        idx = f[start:start+3]
        ids = np.stack((idx[1, 1:], idx[2, [0, 2]], idx[0, :2]))
        if (shell[start:start+3].any() or not np.allclose(v[ids, 6], [[-12.6], [-12.79], [-12.79]]) or
                abs(v[ids[0, 0], 0]-x) > .0001 or np.any(v[ids, 1:3] >= 0.)):
            raise ValueError(f'unexpected {glyph} stamp')
        edges[glyph] = ids
    return v[:, :3], f, f[shell], edges


def measure(out, before, after, flex):
    """Signed height along the axle. Only positive foot height means a lifted edge."""
    import bpy  # Initialise mathutils in standalone Blender Python.
    from mathutils.bvhtree import BVHTree
    print("Blender", bpy.app.version_string, "BVH outside UE")
    if supported(before) != supported(after):
        raise ValueError('pose or pressure mismatch')
    ref, faces, shell, edges = reference(flex)
    rows = []
    for state, folder in zip(FloorView.STATES, (before, after)):
        with np.load(folder/'after.npz') as data:
            p = data['xyz']
            rest = ref*data['scale']+[0., 0., data['height']]
            top = ref[:, 2] > 0.
            if (not np.array_equal(faces, data['faces']) or p.shape != ref.shape or
                    not np.allclose(p[:, 0], rest[:, 0]) or not np.allclose(p[top], rest[top])):
                raise ValueError(f'{folder} differs from the zero-spin FL reference')
        xyz = p*[.01, -.01, .01]
        tree = BVHTree.FromPolygons(xyz, shell, all_triangles=True)
        for glyph, ids in edges.items():
            for label, (a, b) in zip(('ridge', 'foot1', 'foot2'), xyz[ids]):
                h = []
                for x, y, z in np.linspace(a, b, 1001):
                    hit = tree.ray_cast((x, .145, z), (0., -1., 0.))[0]
                    if hit is None:
                        raise ValueError(f'missing shell under {glyph}')
                    h.append((y-hit.y)*1000.)
                if state == 'after' and (min(h) <= 0. if label == 'ridge' else max(h) >= 0.):
                    raise ValueError(('raised foot or sunken crest', glyph, label, min(h), max(h)))
                gap = 0. if label == 'ridge' else max(0., max(h))
                rows.append([state, glyph, label, len(h), *[f'{n:.6f}' for n in (min(h), max(h), h[0], h[-1], gap)]])
    out.mkdir(exist_ok=True, parents=True)
    with (out/'SeamView.csv').open('w', newline='') as stream:
        writer = csv.writer(stream, lineterminator='\n')
        writer.writerow('state glyph edge samples min_mm max_mm start_mm end_mm foot_lift_mm'.split())
        writer.writerows(rows)


def sheet(out):
    from PIL import Image, ImageDraw, ImageFont
    bg, ink, dim, mint = '#101920', '#f0f5f6', '#abc1cb', '#7ee5c3'
    plate = Image.new('RGB', (1664, 1200), bg)
    draw = ImageDraw.Draw(plate)

    def label(x, y, text, size=22, color=ink, bold=False, anchor='lm'):
        font = ImageFont.truetype('DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf', size)
        draw.text((x, y), text, fill=color, font=font, anchor=anchor)

    label(24, 43, 'ВАЗ-2114    /    Боковина спущенной шины', 40, bold=True)
    label(1640, 44, 'R13     /     ПЕРЕДНЕЕ ЛЕВОЕ', 24, dim, True, 'rm')
    label(24, 104, 'Стенд    ·    4 с после прокола    ·    Давление 0 %    ·    Без разрыва корда    ·    Высота оси 224,428 мм', 25, dim)
    draw.line((24, 145, 1640, 145), '#40505d', 2)
    for i, state in enumerate(FloorView.STATES):
        x = 24+816*i
        label(x, 185, 'После' if i else 'До', 30, mint if i else ink, True)
        for stem, y in [('side_', 219), ('macro_', 704)]:
            with Image.open(out/(stem+state+'.png')) as src:
                if src.size != (800, 420):
                    raise ValueError('expected 800 × 420')
                plate.paste(src.convert('RGB'), (x, y))
    label(1640, 185, f'Ширина кадра {OVERVIEW[2]*1000:g} мм', 22, dim, anchor='rm')
    label(24, 671, 'Край пятна контакта    /    Вид снизу', 24, bold=True)
    label(1640, 671, 'Ширина кадра 32 мм', 22, dim, anchor='rm')
    draw.line((24, 1145, 1640, 1145), '#40505d', 2)
    label(24, 1175, 'Blender 4.3 Cycles    /    Вне UE', 23, mint, True)
    label(1640, 1175, 'Сетка P35M    ·    C++ и TYRE_CONTACT    ·    Одинаковые камера и свет в каждой паре', 22, dim, anchor='rm')
    plate.save(out/'SeamView.jpg', quality=95, subsampling=0)
    plate.resize((998, 720), Image.Resampling.LANCZOS).save(out/'preview.jpg', quality=93)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    modes = parser.add_subparsers(dest='mode', required=True)
    for mode, args in [('render', ['out', 'before', 'after', 'wheels', 'brakes']),
                       ('measure', ['out', 'before', 'after', 'flex']), ('sheet', ['out'])]:
        cli = modes.add_parser(mode)
        for key in args:
            cli.add_argument(key, type=Path)
    values = vars(parser.parse_args())
    {'render': render, 'measure': measure, 'sheet': sheet}[values.pop('mode')](**values)
