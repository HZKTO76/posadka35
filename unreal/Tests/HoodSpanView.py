"""VAZ-2114, two narrow posts at 100 ms. From unreal/ after PillarSweep.
DIR needs {before,after}.csv and {before,after}-shots from --reach.
FLOW needs the same filenames from --span. Motion uses the hood-only exports.

python3 -B Tests/HoodSpanView.py render DIR --data Content/PosadkaData  # bpy 4.3
python3 -B Tests/HoodSpanView.py sheet DIR        # NumPy, Pillow, DejaVu Sans
python3 -B Tests/HoodSpanView.py motion FLOW --require-clear  # NumPy
python3 -B Tests/HoodSpanView.py plot FLOW        # Pillow, DejaVu Sans
"""
import argparse
import csv
import math
from pathlib import Path
import sys

import HoodReachView as view
import numpy as np
from HoodSlideCheck import panels, post_gap

# Anchor, camera offset (metres, relative to the post and anchor), lens (mm).
CAMERAS = {
    '85-71-4': ((.04, -.03, 1.26), (.57, -.42, .25), 72.),
    '87-99-4': ((.035, -.035, .954), (.53, -.54, .24), 94.)
}


def render(args):
    args.denoise = True
    args.views = view.VIEWS
    for args.case, (target, offset, lens) in CAMERAS.items():
        view.render(args, detail=target, eye_offset=offset, lens=lens)


def motion(root, state, require_clear=False):
    """Cross-check the clipped surface against the 120 Hz vertex telemetry.
    An empty projection on the post differs from a positive measured gap.
    """
    results = []
    seen = set()
    with (root/(state+'.csv')).open(encoding='utf8', newline='') as stream:
        for row in csv.DictReader(stream):
            if int(row['hz']) != 120:
                continue
            a, p, w, s, tick = [int(row[k]) for k in ('angle_deg', 'post_cm', 'width_cm', 'side', 'tick')]
            name = f'{a}-{abs(p)}-{w}'
            mode = row['mode']
            key = name, s, mode, tick
            travel = s*float(row['along_cm'])
            speed = {'slow': 80., 'back': -80.}[mode]
            if (key in seen or (a, -p*s) not in ((85, 71), (87, 99), (87, 100)) or
                    s not in (-1, 1) or w not in (4, 6) or not 1 <= tick <= 12 or
                    not math.isclose(travel, speed*tick/120)):
                raise ValueError(f'Unexpected span record {key}')
            seen.add(key)
            mesh = root/(state+'-shots')/name/f'{mode}-{s}'/str(24+tick)/'torp_1.p35'
            vertex = float(row['gap_mm']) if row['gap_mm'] else math.inf
            gap, behind = post_gap(mesh, s, travel, vertex, angle_deg=a, offset_cm=abs(p),
                                   width_cm=w, allow_outside=True)
            if (gap > vertex+.01 or (vertex < 0) != (int(row['inside']) > 0) or
                    (gap < 0) != (behind > 0)):
                raise ValueError(f'Inconsistent clearance for {key}')
            results.append((*key, row['time_ms'], row['along_cm'], row['inside'], row['gap_mm'],
                            behind, f'{gap:.6f}' if math.isfinite(gap) else ''))
    if len(results) != 288:
        raise ValueError(f'Expected 288 hood snapshots for {state}')
    with (root/f'{state}-triangles.csv').open('w', encoding='utf8', newline='') as stream:
        out = csv.writer(stream, lineterminator='\n')
        out.writerow(('post', 'side', 'mode', 'tick', 'time_ms', 'along_cm', 'inside', 'gap_mm',
                      'triangles_behind', 'triangle_gap_mm'))
        out.writerows(results)
    count = sum(r[-2] > 0 for r in results)
    hidden = sum(r[-2] > 0 and r[-4] == '0' for r in results)
    outside = sum(r[-1] == '' for r in results)
    print(f'{state}  {count}/288 penetrating, {hidden} missed by vertices, {outside} outside the post')
    if state == 'after' and require_clear and (count or outside == len(results)):
        raise ValueError('Expected clearance on the sliding hood fixture')


def shape(root):
    """Compare the two exported surfaces at each shared physics time."""
    with (root/'after-triangles.csv').open(encoding='utf8') as stream, \
            (root/'shape.csv').open('w', encoding='utf8', newline='') as out:
        writer = csv.writer(out, lineterminator='\n')
        writer.writerow(('post', 'side', 'mode', 'tick', 'triangles', 'below_one_percent',
                         'turned_over_90', 'moved_points', 'peak_mm'))
        frames = moved_frames = total = small = turned = 0
        for row in csv.DictReader(stream):
            case, sign, mode, t = (row[k] for k in ('post', 'side', 'mode', 'tick'))
            path = Path(case)/(mode+'-'+sign)/str(int(t)+24)/'torp_1.p35'
            pairs = [panels(root/(state+'-shots')/path) for state in view.STATES]
            faces = loss = flipped = moved = 0
            peak = 0.
            for a, b in zip(*pairs, strict=True):
                if a[0] != b[0] or not np.array_equal(a[1], b[1]):
                    raise ValueError(f'Topology changed at {path}')
                mm = np.linalg.norm(a[2]-b[2], axis=1)*10.
                moved += (mm > .1).sum()
                peak = max(peak, float(mm.max()))
                normal = np.linalg.norm(a[3], axis=1)
                valid = normal > 1.e-5
                faces += valid.sum()
                loss += (valid & (np.linalg.norm(b[3], axis=1) < normal*.01)).sum()
                flipped += (valid & (np.sum(a[3]*b[3], axis=1) < 0)).sum()
            writer.writerow((case, sign, mode, t, faces, loss, flipped, moved, round(peak, 6)))
            frames += 1
            moved_frames += moved > 0
            total += faces
            small += loss
            turned += flipped
    print(f'{frames} paired frames, {moved_frames} changed, {total} faces, {small} collapsed, {turned} turned >90°')
    if frames != 288 or not moved_frames or not total or small or turned:
        raise ValueError('Unexpected change to stamped sheet')


def held(args, state):
    """Match the exported surface against the C++ held-chassis control."""
    angle, offset, width = map(int, args.case.split('-'))
    with (args.out/(state+'.csv')).open(encoding='utf8', newline='') as stream:
        row, = [r for r in csv.DictReader(stream)
                if [int(r[k]) for k in ('angle_deg', 'post_cm', 'width_cm', 'side')] == [angle, -offset, width, 1]]
    root = view.folder(args, state)
    nearest = float(row['gap_36_mm']) if row['gap_36_mm'] else math.inf
    gap, count = post_gap(root/'torp_1.p35', expected_vertex_gap=nearest,
                          angle_deg=angle, offset_cm=offset, width_cm=width, allow_outside=True)
    print(state, args.case, 'Clipped triangles behind plane', count, 'Signed clearance (mm)', gap)
    if not math.isfinite(gap):
        return 'Капот вне проекции стойки'
    kind = 'Проникновение' if gap < 0 else 'Зазор'
    return f'{kind}   {abs(gap):.1f} мм'.replace('.', ',')


def sheet(args):
    from PIL import Image, ImageDraw, ImageFont

    w, h = view.W, view.H
    width = 2*w+72
    light, muted = '#f6fafe', '#bbccdc'
    board = Image.new('RGB', (width, 4*h+400), '#101820')
    pen = ImageDraw.Draw(board)

    def label(x, y, msg, size, color=light, bold=False, anchor='lm'):
        font = ImageFont.truetype('DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf', size)
        pen.text((x, y), msg, fill=color, font=font, anchor=anchor)

    label(28, 38, 'ВАЗ-2114    /    Повторный удар капотом', 38, bold=True)
    label(width-28, 38, 'Blender Cycles    /    P35M    /    вне UE', 26, muted, True, 'rm')
    label(28, 94, 'Шасси зафиксировано    •    100 мс после удара при 13 м/с    •    Ширина стойки 4 см'
          '    •    Расчёт по треугольникам капота', 24, muted)
    for row, args.case in enumerate(CAMERAS):
        angle, offset, _ = args.case.split('-')
        y = 202 + row*(2*h+112)
        roots = [view.folder(args, state) for state in view.STATES]
        if view.digest(roots[0].parents[1]/'24') != view.digest(roots[1].parents[1]/'24'):
            raise ValueError('Different starting pose')
        for name in ['hubs.csv']+[f'torp_{i}.p35' for i in range(15) if i != 1]:
            if (roots[0]/name).read_bytes() != (roots[1]/name).read_bytes():
                raise ValueError(f'Unexpected movement outside hood in {name}')
        for col, state in enumerate(view.STATES):
            color = ('#ffbd87', '#7ce3c7')[col]
            x = 28+col*(w+16)
            title = ('До', 'После')[col]
            label(x, y-37, f'{title}    /    {angle}°    /    {offset} см', 27, color, True)
            label(x+w, y-37, held(args, state), 23, color, True, 'rm')
            signature = view.digest(roots[col])
            for n, shot in enumerate(view.VIEWS):
                path = view.frame(args, state, shot)
                if path.with_suffix('.sha256').read_text(encoding='ascii') != signature:
                    raise ValueError(f'Render source changed for {path}')
                with Image.open(path) as pic:
                    if pic.size != (w, h):
                        raise ValueError('Render at full resolution for comparison')
                    board.paste(pic, (x, y+n*(h+12)))
    label(28, board.height-39, 'Тест C++ HoodSweep    /    Угол нормали и смещение стойки вдоль балки'
          '    /    Тестовые плоскости    /    Камеры в каждой паре совпадают', 22, muted)
    board.save(args.out/'HoodSpan.jpg', quality=95, subsampling=0)


def plot(args):
    """Panel clearance along the stationary surface for side +1, both directions."""
    from PIL import Image, ImageDraw, ImageFont

    colors = ('#ffbd87', '#7ce3c7')
    light, muted = '#f6fafe', '#bbccdc'
    board = Image.new('RGB', (1664, 1030), '#101820')
    pen = ImageDraw.Draw(board)

    def label(x, y, msg, size, color=light, bold=False, anchor='lm'):
        font = ImageFont.truetype('DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf', size)
        pen.text((x, y), msg, fill=color, font=font, anchor=anchor)

    data = {}
    for state in view.STATES:
        with (args.out/f'{state}-triangles.csv').open(encoding='utf8', newline='') as stream:
            for r in csv.DictReader(stream):
                if r['side'] != '1':
                    continue
                key = state, r['post'], r['mode'], int(r['tick'])
                data[key] = float(r['triangle_gap_mm']) if r['triangle_gap_mm'] else None
    label(36, 42, 'Кромка капота при скольжении вдоль стойки', 35, bold=True)
    label(1628, 42, 'C++    /    P35M    /    вне UE', 25, muted, True, 'rm')
    label(36, 98, 'Минимальный зазор по треугольникам, мм    •    Отрицательные значения показывают проникновение', 22, muted)
    for i, name in enumerate(('До', 'После')):
        label(1385+105*i, 98, name, 24, colors[i], True)
    for j, mode in enumerate(('slow', 'back')):
        for i, case in enumerate(CAMERAS):
            x, y = 104+i*820, 345+j*397
            angle, offset, _ = case.split('-')
            speed = ('+0,8', '−0,8')[j]
            label(x, y-179, f'{angle}°    /    Смещение {offset} см    /    {speed} м/с', 25, bold=True)
            for z in (-100, -50, 0, 50, 100):
                line = y-1.42*z
                pen.line((x, line, x+660, line), fill='#728ca3' if z == 0 else '#2f414e', width=2)
                label(x-15, line, str(z), 19, muted, anchor='rm')
            for tick in (1, 3, 6, 9, 12):
                t = f'{tick*100/12:.1f}'.replace('.0', '').replace('.', ',')
                label(x+60*(tick-1), y+170, t, 20, muted, anchor='mm')
            label(x+694, y+170, 'мс', 18, muted)
            for state, color in zip(view.STATES, colors):
                prev = None
                for tick in range(1, 13):
                    z = data[state, case, mode, tick]
                    if z is None:
                        prev = None
                        continue
                    if abs(z) > 100:
                        raise ValueError('Sample exceeds plotting range')
                    u, v = x+60*(tick-1), y-1.42*z
                    if prev:
                        pen.line((prev, (u, v)), fill=color, width=4)
                    pen.ellipse((u-5, v-5, u+5, v+5), fill=color)
                    prev = (u, v)
    label(36, 971, 'ВАЗ-2114    /    120 Гц    /    Сторона +1    /    Ширина стойки 4 см    /    Начало отсчёта в момент второго удара', 22, muted)
    label(36, 1004, 'Разрыв линии означает, что кромка вышла за пределы стойки. В этих точках зазор не измеряется.', 21, muted)
    board.save(args.out/'HoodSpanMotion.png')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('mode', choices=('render', 'sheet', 'motion', 'plot'))
    parser.add_argument('out', type=Path)
    parser.add_argument('--data', type=Path, default=Path('Content/PosadkaData'))
    parser.add_argument('--states', choices=view.STATES, nargs='+', default=view.STATES)
    parser.add_argument('--threads', type=int, default=2)
    parser.add_argument('--samples', type=int, default=10)
    parser.add_argument('--percent', type=int, default=100)
    parser.add_argument('--require-clear', action='store_true', help='Fail on any penetration in the after motion sequence')
    args = parser.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else None)
    if args.mode == 'render':
        render(args)
    elif args.mode == 'motion':
        for state in args.states:
            motion(args.out, state, args.require_clear)
        if set(args.states) == set(view.STATES):
            shape(args.out)
    elif args.mode == 'plot':
        plot(args)
    else:
        sheet(args)
