"""One camera on the C++ guard trial for VAZ-2111 (id 7, side +1).

Run from unreal/. DIR contains {before,after}.csv and {before,after}-shots
from HoodFleetRepeat --export. Requires the project preview tools in
../tools/unreal (or PYTHONPATH), Blender 4.3, Pillow and DejaVu Sans.

blender -b --factory-startup --python-exit-code 1 -P Tests/HoodRailView.py -- render DIR --data Content/PosadkaData --denoise --samples 16
python3 -B Tests/HoodRailView.py sheet DIR
"""
import argparse
import csv
import json
from pathlib import Path
import sys

STATES = ('before', 'after')
TICKS = (27, 42)
WIDTH, HEIGHT = 800, 572


def shot(root, state, tick):
    return root / (state + '-shots') / str(tick)


def frame(root, state, tick):
    return root / f'rail-{state}-{tick}.png'


def render(args):
    import bpy
    from mathutils import Vector
    sys.path.insert(0, str(Path('Tests').resolve()))
    from RoofSlideView import Reader, laminate, point, setup

    def linear(c):
        return c/12.92 if c <= .04045 else ((c+.055)/1.055)**2.4

    for tick in TICKS:
        for state in STATES:
            if args.single and args.single != f'{state}-{tick}':
                continue
            folder = shot(args.out, state, tick)
            model = json.loads((folder/'lineup.json').read_text(encoding='utf8'))
            if model['variant'] != 7 or model['source'] != 4:
                raise ValueError('Expected VAZ-2111')
            scene = setup(args.samples, 1)
            scene.cycles.use_denoising = args.denoise
            scene.render.threads = args.threads
            scene.render.resolution_x, scene.render.resolution_y = WIDTH, HEIGHT
            scene.render.resolution_percentage = args.percent
            eye = scene.camera
            eye.data.lens = 54.
            eye.location = (3.46, -5.6, 2.99)
            target = Vector((1.23, 0., 1.04))
            eye.rotation_euler = (target-eye.location).to_track_quat('-Z', 'Y').to_euler()
            for obj in scene.objects:
                if obj.type == 'MESH':
                    obj.scale = (10., 10., 1.)
                if obj.type == 'LIGHT':
                    obj.location.x *= -1.
                    if obj.location.x > 3.:
                        obj.data.energy *= 1.25
                    obj.rotation_euler = (target-obj.location).to_track_quat('-Z', 'Y').to_euler()
            reader = Reader(args.data.resolve())
            for row in reader.rows:
                if row['type'] == 'Paint':
                    row['paintColor'] = [linear(((model['rgb'] >> k) & 255)/255) for k in (16, 8, 0)]
            for i in range(15):
                reader.place(str(folder.resolve()/f'partner_{i}'), (0., 0., 0.))
            if 2 in reader.materials and reader.rows[2]['type'] == 'Glass':
                laminate(reader.materials[2], reader.rows[2]['opacity'])
            with (folder/'hubs.csv').open(encoding='utf8', newline='') as stream:
                hubs = list(csv.DictReader(stream))
            if sorted(int(r['corner']) for r in hubs) != list(range(4)):
                raise ValueError('Expected four hubs')
            for hub in hubs:
                tag = ('fl', 'fr', 'rl', 'rr')[int(hub['corner'])]
                origin = point([float(hub[k]) for k in 'xyz'])
                obj = reader.place('partner_wheel_'+tag, origin, -float(hub['toe']))
                obj.scale = (model['scale'], model['widthScale'], model['scale'])
            scene.render.filepath = str(frame(args.out.resolve(), state, tick))
            bpy.ops.render.render(write_still=True)


def records(root):
    result = {}
    for state in STATES:
        with (root/(state+'.csv')).open(encoding='utf8', newline='') as stream:
            trial, = (r for r in csv.DictReader(stream) if (r['id'], r['side'], r['case']) == ('7', '1', 'guard'))
        gap = float(trial['plane_gap_mm'])
        if abs(gap-93.4) > .1 or abs(float(trial['bottom_mm'])-float(trial['vertical_gap_mm'])-820.) > .001:
            raise ValueError('Unexpected entry gap or rail height')
        for tick in TICKS:
            with (shot(root, state, tick)/'parts.csv').open(encoding='utf8', newline='') as stream:
                part, = (r for r in csv.reader(stream) if r[0] == '0')
            mode, mask = map(int, part[1:3])
            if tick == 42 and (mode, mask) != (int(trial['mode']), int(trial['mask'])):
                raise ValueError('Inconsistent final panel state')
            delta = float(trial[f'delta_{tick-24}_deg'])
            result[state, tick] = mode, mask, delta
    return result


def sheet(args):
    from PIL import Image, ImageDraw, ImageFont

    rows = records(args.out)
    board = Image.new('RGB', (2*WIDTH+72, 2*HEIGHT+314), '#0f1720')
    draw = ImageDraw.Draw(board)
    light, muted = '#f6fafe', '#bdcedd'

    def text(x, y, s, size, color=light, bold=False, anchor='lm'):
        font = ImageFont.truetype('DejaVuSans'+('-Bold' if bold else '')+'.ttf', size)
        draw.text((x, y), s, font=font, fill=color, anchor=anchor)

    text(28, 42, 'ВАЗ-2111   /   Капот после повторного удара', 39, bold=True)
    text(board.width-28, 42, 'Blender Cycles   /   вне UE', 28, '#82ecc6', True, 'rm')
    text(28, 98, 'Удар в каркас при 13 м/с    /    Верх балки на высоте 82 см    /    Зазор от капота до плоскости балки при ударе 93,4 мм', 24, muted)
    for i, tick in enumerate(TICKS):
        y = 178+i*(HEIGHT+66)
        for j, state in enumerate(STATES):
            x = 28+j*(WIDTH+16)
            mode, mask, delta = rows[state, tick]
            description = {(1, 1): 'Две петли', (1, 5): 'Одна петля', (2, 7): 'Капот сорван'}[mode, mask]
            text(x, y-31, ('До правки', 'После правки')[j], 25, ('#ffbb84', '#82ecc6')[j], True)
            text(x+WIDTH, y-31, f'{(tick-24)*1000/120:.0f} мс    /    {description}    /    Δ {delta:.1f}°'.replace('.', ','), 24, anchor='rm')
            with Image.open(frame(args.out, state, tick)) as image:
                if image.size != (WIDTH, HEIGHT):
                    raise ValueError('Expected full-size renders')
                board.paste(image, (x, y))
    text(28, board.height-39, 'Δ — разница с углом при ударе только в каркас. Стенд C++ и панели P35M. Одна камера. Студийный свет. Балка скрыта.', 23, muted)
    board.save(args.out/'Rail.jpg', quality=95, subsampling=0)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('mode', choices=['render', 'sheet'])
    cli.add_argument('out', type=Path)
    cli.add_argument('--data', type=Path, default=Path('Content/PosadkaData'))
    cli.add_argument('--threads', type=int, default=3)
    cli.add_argument('--samples', type=int, default=16)
    cli.add_argument('--percent', type=int, default=100)
    cli.add_argument('--denoise', action='store_true')
    cli.add_argument('--single', choices=[f'{s}-{t}' for s in STATES for t in TICKS])
    args = cli.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else None)
    if args.mode == 'render':
        render(args)
    else:
        sheet(args)
