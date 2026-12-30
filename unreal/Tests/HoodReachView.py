"""Paired VAZ-2114 studio stills from the --reach trial. Run in unreal/.
Expects DIR/{before,after}-shots/A-B-C/held/36/ from PillarSweep. Side +1, tilt 0.
A is the angle in degrees, B the unsigned offset in cm and C the width in cm.

Render with bpy 4.3, PYTHONPATH=Content/Python plus tools/unreal and dependencies.
The sheet uses Pillow, NumPy and DejaVu Sans. Run both commands in unreal/.
python3 -B Tests/HoodReachView.py render DIR --data Content/PosadkaData --denoise --samples 10
python3 -B Tests/HoodReachView.py sheet DIR
"""
import argparse
import csv
import json
from hashlib import sha256
from math import atan2, cos, radians, sin
from pathlib import Path
import sys

STATES = ('before', 'after')
VIEWS = ('full', 'detail')
W, H = 864, 490


def folder(args, state):
    return args.out / (state+'-shots') / args.case / 'held' / '36'


def frame(args, state, view):
    return args.out / f'reach-{args.case}-held36-{state}-{view}.png'


def digest(root):
    key = sha256()
    for name in ['hubs.csv', 'lineup.json'] + [f'torp_{i}.p35' for i in range(15)]:
        key.update((root/name).read_bytes())
    return key.hexdigest()


def obstacle(args):
    """The front faces reproduce the planes sampled by World in the test.
    Depth is solely for visibility. Positions in local Blender metres.
    """
    import bpy
    from mathutils import Vector
    angle, offset, width = map(float, args.case.split('-'))
    a = radians(angle)
    normal = Vector((-cos(a), sin(a), 0.))
    tangent = Vector((sin(a), cos(a), 0.))
    origin = Vector((1.94, -.53, 0.))
    post = origin - .01*offset*tangent

    def beam(name, at, size, low, high, color):
        thickness = .04
        centre = at - normal*(thickness*.5)
        centre.z = (low+high)*.5
        bpy.ops.mesh.primitive_cube_add(size=1., location=centre,
                                        rotation=(0., 0., atan2(tangent.y, tangent.x)))
        obj = bpy.context.object
        obj.name = name
        obj.scale = (size, thickness, high-low)
        bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
        mat = bpy.data.materials.new(name)
        mat.use_nodes = True
        bs = mat.node_tree.nodes.get('Principled BSDF')
        bs.inputs['Base Color'].default_value = (*color, 1.)
        bs.inputs['Roughness'].default_value = .41
        if name == 'Rail':
            bs.inputs['Alpha'].default_value = .28
        obj.data.materials.append(mat)

    beam('Rail', origin, 2.20, .26, .44, (.16, .20, .24))
    beam('Post', post, .01*width, .44, 1.52, (.89, .22, .026))
    return post


def render(args, *, detail=(.03, .01, 1.049), eye_offset=(.47, -.18, .33), lens=86.):
    import bpy
    from mathutils import Vector
    sys.path.insert(0, str(Path('Tests').resolve()))
    from RoofSlideView import Reader, laminate, point, setup

    for state in args.states:
        root = folder(args, state).resolve()
        signature = digest(root)
        info = json.loads((root/'lineup.json').read_text(encoding='utf8'))
        if info['variant'] != 3:
            raise ValueError('Expected VAZ-2114')
        scene = setup(args.samples, 1)
        scene.cycles.use_denoising = args.denoise
        scene.render.threads = args.threads
        scene.render.resolution_x, scene.render.resolution_y = W, H
        scene.render.resolution_percentage = args.percent
        for obj in scene.objects:
            if obj.type == 'MESH':
                obj.scale = (10., 10., 1.)
            if obj.type == 'LIGHT':
                obj.location.x *= -1.
                focus = Vector((1.16, 0., 1.05))
                obj.rotation_euler = (focus-obj.location).to_track_quat('-Z', 'Y').to_euler()
        post = obstacle(args)
        # Local fill on the underside of the bent sheet.
        bpy.ops.object.light_add(type='AREA', location=post+Vector((.35, .03, .97)))
        fill = bpy.context.object
        fill.data.energy = 2.5
        fill.data.size = .32
        focus = post + Vector((.03, .03, 1.04))
        fill.rotation_euler = (focus-fill.location).to_track_quat('-Z', 'Y').to_euler()
        reader = Reader(args.data.resolve())
        for i in range(15):
            reader.place(str(root/f'torp_{i}'), (0., 0., 0.))
        if 2 in reader.materials and reader.rows[2]['type']=='Glass':
            laminate(reader.materials[2], reader.rows[2]['opacity'])
        with (root/'hubs.csv').open(encoding='utf8', newline='') as stream:
            hubs = list(csv.DictReader(stream))
        if sorted(int(row['corner']) for row in hubs) != list(range(4)):
            raise ValueError('Expected four hubs')
        for row in hubs:
            tag = ('fl', 'fr', 'rl', 'rr')[int(row['corner'])]
            reader.place('torp_wheel_'+tag, point([float(row[k]) for k in 'xyz']), -float(row['toe']))
        eye = scene.camera
        for view in args.views:
            if view == 'full':
                eye.data.lens = 55.
                eye.location = (3.8, -5.9, 4.15)
                target = Vector((.32, -.05, .77))
            else:
                eye.data.lens = lens
                target = post + Vector(detail)
                eye.location = target + Vector(eye_offset)
            eye.rotation_euler = (target-eye.location).to_track_quat('-Z', 'Y').to_euler()
            scene.render.filepath = str(frame(args, state, view).resolve())
            bpy.ops.render.render(write_still=True)
            frame(args, state, view).with_suffix('.sha256').write_text(signature, encoding='ascii')


def vertex_gap(root, case):
    """Signed minimum at exported vertices inside the finite post window, mm."""
    from HoodSlideCheck import panels

    angle, offset, width = map(float, case.split('-'))
    a = radians(angle)
    gaps = []
    for _, _, vertices, _ in panels(root/'torp_1.p35'):
        x, y, z = (vertices - [194., 53., 0.]).T
        t = x*sin(a) - y*cos(a) + offset
        valid = (abs(t) <= width*.5) & (z >= 44.) & (z <= 152.)
        gaps.extend(-10.*(x[valid]*cos(a) + y[valid]*sin(a)))
    return min(gaps)


def sheet(args):
    from PIL import Image, ImageDraw, ImageFont

    angle, offset, width = map(int, args.case.split('-'))
    bg, text, muted = '#101820', '#f6fafe', '#bbccdc'
    w = 2*W + 72
    board = Image.new('RGB', (w, 2*H+274), bg)
    draw = ImageDraw.Draw(board)

    def label(x, y, msg, size, color=text, bold=False, anchor='lm'):
        font = ImageFont.truetype('DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf', size)
        draw.text((x, y), msg, fill=color, font=font, anchor=anchor)

    label(28, 38, 'ВАЗ-2114    /    Контакт кромки капота со стойкой', 38, bold=True)
    label(w-28, 38, 'Blender Cycles    /    вне UE', 26, muted, True, 'rm')
    label(28, 89, f'100 мс после второго удара при 13 м/с    •    Угол нормали {angle}°'
          f'    •    Стойка шириной {width} см    •    Смещение {offset} см    •    Шасси зафиксировано', 22, muted)
    for i, state in enumerate(STATES):
        root = folder(args, state)
        signature = digest(root)
        gap = vertex_gap(root, args.case)
        print(state, 'minimum at vertices (mm)', gap, signature)
        x = 28+i*(W+16)
        color = ('#ffbd87', '#7ce3c7')[i]
        label(x, 145, ('ДО', 'ПОСЛЕ')[i], 26, color, True)
        kind = 'за плоскостью стойки' if gap < 0 else 'до плоскости стойки'
        mm = f'{abs(gap):.1f}'.replace('.', ',')
        label(x+W, 145, f'По вершинам капота     {mm} мм {kind}', 23, color, True, 'rm')
        for j, view in enumerate(VIEWS):
            path = frame(args, state, view)
            if path.with_suffix('.sha256').read_text(encoding='ascii') != signature:
                raise ValueError(f'Render source changed for {path}')
            with Image.open(path) as shot:
                if shot.size != (W, H):
                    raise ValueError('Render at full resolution for comparison')
                board.paste(shot, (x, 180+j*(H+16)))
    label(28, 2*H+234, 'Тест C++ HoodSweep   /   Геометрия P35M   /   Одинаковые камеры и студийный свет'
          '   /   Серая балка и оранжевая стойка показывают тестовые плоскости', 20, muted)
    board.save(args.out/'HoodReach.jpg', quality=95, subsampling=0)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('mode', choices=('render', 'sheet'))
    cli.add_argument('out', type=Path)
    cli.add_argument('--data', type=Path, default=Path('Content/PosadkaData'))
    cli.add_argument('--case', default='83-90-4')
    cli.add_argument('--threads', type=int, default=2)
    cli.add_argument('--samples', type=int, default=16)
    cli.add_argument('--percent', type=int, default=100)
    cli.add_argument('--denoise', action='store_true')
    cli.add_argument('--states', nargs='+', choices=STATES, default=STATES)
    cli.add_argument('--views', nargs='+', choices=VIEWS, default=VIEWS)
    options = cli.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else None)
    if options.mode == 'render':
        render(options)
    else:
        sheet(options)
