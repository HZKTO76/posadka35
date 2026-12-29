"""True sagittal slice of the C++ neutral pose. No projection of the source photos."""
import argparse
import csv
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

from KasperFaceMetrics import packed
from KasperStanceTest import crossings
from PortraitBoard import font
import KasperHead


def layers(folder, ranges):
    rig = packed(folder)
    stream = (folder/'neutral.bin').read_bytes()
    if stream[:4] != b'WALK':
        raise ValueError('Expected a Kasper neutral C++ stream')
    data = np.frombuffer(stream, dtype='<f4', offset=4).reshape(-1, 6)
    # C++ writes (Z,-X,Y) in cm. Recover the P35H axes in mm.
    points = data[:, [1, 2, 0]].astype(float)*[-10., 10., 10.]
    offset = 0
    for name, (verts, faces) in rig.items():
        p = points[offset:offset+len(verts)]
        offset += len(verts)
        if name == 'Face':
            u, v = verts['uv'].T
            lining = ((u > .29) & (u < .42) & (v > .82))[faces].all(1)
            yield 'skin', p[faces[~lining]]
            yield 'lining', p[faces[lining]]
        if name == 'Teeth':
            start = 0
            for part, count in ranges.items():
                t = faces[(faces.min(1) >= start) & (faces.max(1) < start+count)]
                yield part, p[t]
                start += count
    if len(points) != offset:
        raise ValueError('Pose length mismatch')


def cut(triangles, x):
    t = triangles[(triangles[:, :, 0].min(1) <= x) & (triangles[:, :, 0].max(1) > x)]
    other = np.roll(t, 1, axis=1)
    crossed = (t[:, :, 0] > x) != (other[:, :, 0] > x)
    a, b = t[crossed], other[crossed]
    mid = a+(b-a)*((x-a[:, 0])/(b[:, 0]-a[:, 0]))[:, None]
    return mid[:, [2, 1]].reshape(-1, 2, 2)


def contacts(groups):
    # Keep the axes, precision and layer membership of the C++ pose.
    xyz = np.vstack(list(groups.values()))*.001
    ends = np.cumsum([len(g) for g in groups.values()])
    tri = np.arange(xyz.size//3).reshape(-1, 3)
    pairs = crossings(dict(positions=xyz.reshape(-1, 3), triangles=tri))
    a, b = np.searchsorted(ends, pairs, side='right').T
    labels = list(groups)
    return {(left, right): int(((a == i) & (b == j)).sum())
            for i, left in enumerate(labels)
            for j, right in enumerate(labels[i:], i)}


def draw_section(root, out):
    model = KasperHead.decode('../ppl/kasper_cine.json', {})
    ranges = {k: len(v['positions']) for k, v in model['solids'].items()}
    colors = dict(skin='#bfbac0', lining='#69ede1', teeth='#f8d888', tongue='#f97e87')
    diagram = Image.new('RGB', (1620, 820), '#10171f')
    draw = ImageDraw.Draw(diagram)
    draw.text((30, 19), 'Каспер    /    Внутренняя поверхность рта', font=font(32, True), fill='#f1f5fa')
    draw.text((1590, 32), 'СЕЧЕНИЕ    X = −1,25 мм', anchor='rt', font=font(19, True), fill='#9cabb9')
    for offset, key, label in [(32, 'lining', 'Внутренняя стенка'), (360, 'tongue', 'Язык'),
                               (502, 'teeth', 'Зубы и дёсны'), (750, 'skin', 'Кожа')]:
        draw.line((offset, 92, offset+30, 92), fill=colors[key], width=4)
        draw.text((offset+44, 78), label, font=font(20), fill='#e7eef5')
    tables = []
    for i, name in enumerate(('Before', 'After')):
        left = 30+i*790
        label = ('ДО    /    83a0230', 'ПОСЛЕ    /    Подгонка внутренней стенки')[i]
        draw.text((left, 136), label, font=font(22, True), fill=['#cedae5', '#69ede1'][i])
        tile = Image.new('RGB', (2310, 1620), '#17232f')
        line = ImageDraw.Draw(tile)
        for x in range(0, 2310, 180):
            line.line((x, 0, x, 1620), fill='#243644', width=2)
        for y in range(0, 1620, 180):
            line.line((0, y, 2310, y), fill='#243644', width=2)
        mesh = dict(layers(root/name, ranges))
        tables.append(contacts(mesh))
        sections = {key: cut(tri, -1.25) for key, tri in mesh.items()}
        for key in ('skin', 'tongue', 'teeth', 'lining'):
            for segment in (sections[key]-[50., 1650.])*[18., -18.]:
                line.line(tuple(segment.ravel()), fill=colors[key], width=9 if key != 'skin' else 6)
        diagram.paste(tile.resize((770, 540), Image.Resampling.LANCZOS), (left, 182))
    draw.text((30, 757), 'Геометрия P35H    /    Нейтральная поза из C++    /    Шаг сетки 10 мм',
              font=font(21), fill='#b1bfcd')
    draw.text((1590, 757), 'Технический разрез вне UE', anchor='rt', font=font(21), fill='#b1bfcd')
    diagram.save(out)
    old, new = tables
    with out.with_suffix('.csv').open('w', newline='') as handle:
        rows = csv.writer(handle, lineterminator='\n')
        rows.writerow(['surface_a', 'surface_b', 'before', 'after'])
        for pair, amount in old.items():
            rows.writerow([*pair, amount, new[pair]])
    for pair, amount in new.items():
        if amount > old[pair] or ('lining' in pair and amount):
            raise ValueError('Interior contact regression in '+str(pair))


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('root', 'out'):
        cli.add_argument(key, type=Path)
    draw_section(**vars(cli.parse_args()))
