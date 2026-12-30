"""Compare FP16 displacement of the VAZ-2115 hood, using P35M geometry with no modifiers.

From unreal/, with bpy 4.3, Pillow, DejaVu Sans and materials.json. DIR/before/ and
DIR/after/ each contain partner_1.p35 and fold.csv from HoodFieldFleet --export.
Requires ../tools/unreal/preview.py or its directory on PYTHONPATH.
Sheet generation requires numpy. For the overhead view supply both stock
meshes in the same order as the exported versions (before, after).
Use --denoise only if the Blender build includes OpenImageDenoise.

python3 -B Tests/HoodFieldView.py render DIR --denoise
python3 -B Tests/HoodFieldView.py sheet DIR --stock OLD/15/partner_1.p35 NEW/15/partner_1.p35
"""
import argparse
import csv
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from HoodFoldView import material, STATES, VIEWS, W, H

FULL = ((4.47, 1.93, 2.55), (1.50, 0., .74), 64.)
# Blender metres. Centre of the bounds of all 14 flipped faces in the original export.
CENTRE = (1.5314, -.0885, .9392)


def render(args):
    import bpy
    from mathutils import Vector
    sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'tools/unreal'))
    from preview import op, Reader

    def aim(obj, xyz, target):
        obj.location = xyz
        obj.rotation_euler = (Vector(target) - obj.location).to_track_quat('-Z', 'Y').to_euler()

    def area(name, xyz, watts, rgb, width, height, roll=0.):
        light = bpy.data.lights.new(name, type='AREA')
        light.shape = 'RECTANGLE'
        light.size, light.size_y = width, height
        light.energy = watts
        light.color = rgb
        obj = op(name, light)
        aim(obj, xyz, CENTRE)
        obj.rotation_euler.rotate_axis('Z', roll)

    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.render.threads_mode = 'FIXED'
    scene.render.threads = args.threads
    scene.cycles.samples = args.samples
    scene.cycles.use_denoising = args.denoise
    scene.cycles.use_adaptive_sampling = False
    scene.cycles.max_bounces = 4
    scene.render.resolution_x, scene.render.resolution_y = W, H
    scene.render.resolution_percentage = args.percent
    scene.render.image_settings.file_format = 'PNG'
    scene.view_settings.view_transform = 'AgX'
    scene.view_settings.look = 'AgX - Medium High Contrast'
    scene.world = bpy.data.worlds.new('Studio')
    scene.world.color = (.034, .047, .071)
    area('Softbox', (2., .7, 3.4), 50., (.74, .85, 1.), 2.3, 1.4)
    area('Key', (.69, .93, 2.26), 14., (.78, .91, 1.), 2.3, .18, -.47)
    area('Band', (.73, .68, 2.55), 7., (.78, .91, 1.), 2.3, .065, -.47)
    area('Rim', (.15, -.5, 1.55), 21., (.53, .68, 1.), 2.45, .15)
    area('Warm', (2.15, -1.1, 1.77), 44., (1., .67, .37), 1.5, .20)
    area('Lip', (3.7, -.35, 1.11), 68., (.59, .76, 1.), 2., .28)
    area('Shoulder', (.82, 1.43, 1.11), 28., (.96, .77, .57), 2.3, .10, .3)
    area('Return', (-.06, -.73, 2.38), 29., (.79, .86, 1.), 2.7, .17, -.1)
    eye = scene.camera = op('Camera', bpy.data.cameras.new('Camera'))
    eye.data.clip_start = .005
    reader = Reader(args.data.resolve())
    reader.materials[21] = material('Blue coat', (.018, .079, .209), .64, .193, .66)
    reader.materials[1] = material('Back', (.012, .016, .021), .25, .38, 0.)
    for state in args.states:
        path = (args.out / state / 'partner_1').resolve()
        hood = op('P35M', reader.read(str(path)))
        for view in args.views:
            # Leave space for the glancing reflection above the fold.
            eye.data.shift_y = 0. if view == 'full' else -.075
            if view == 'full':
                eye.data.lens = FULL[2]
                aim(eye, FULL[0], FULL[1])
            else:
                eye.data.lens = 110.
                aim(eye, (1.551, .04, 1.03), CENTRE)
            scene.render.filepath = str(args.out.resolve() / f'{state}-{view}.png')
            bpy.ops.render.render(write_still=True)
        bpy.data.objects.remove(hood, do_unlink=True)


def centre_px():
    """Project diagnostic centre through the overview camera (36 mm horizontal sensor)."""
    import numpy as np
    eye, target, lens = FULL
    axis = np.subtract(target, eye)
    axis /= np.linalg.norm(axis)
    right = np.cross(axis, [0., 0., 1.])
    right /= np.linalg.norm(right)
    point = np.subtract(CENTRE, eye)
    pixels = W * lens / (36. * point.dot(axis))
    return (round(W/2 + pixels * point.dot(right)), round(H/2 + pixels * point.dot(np.cross(axis, right))))


def projection(rest, moved, total, count):
    """Overhead XY view of the paint. Draw inverted triangles last, including hidden ones."""
    from PIL import Image, ImageDraw
    import numpy as np
    from HoodSlideCheck import panels
    height, scale = 328, 3
    chart = Image.new('RGB', (W*scale, height*scale), '#1c2a3a')
    pen = ImageDraw.Draw(chart)
    n, bad, red = 0, 0, []
    for old, new in zip(panels(rest), panels(moved), strict=True):
        mat, indices, xyz, normal = new
        if old[0] != mat or not np.array_equal(old[1], indices):
            raise ValueError(f'Check stock topology for {moved}')
        # HoodFoldFixture excludes triangles with twice the area <= 1e-9 m².
        valid = np.linalg.norm(old[3], axis=1) > 1.e-5  # cm²
        flipped = valid & (np.sum(normal * old[3], axis=1) < 0.)
        n += valid.sum()
        bad += flipped.sum()
        if mat != 21:
            continue
        xy = xyz[:, :2] * [.01, -.01]  # Blender metres
        points = (xy - CENTRE[:2]) * [-8000., 8000.] + [W/2, height/2]
        faces = points[indices]
        visible = (faces.max(1) >= 0).all(1) & (faces.min(1) <= [W, height]).all(1)
        for tri, mark in zip(faces[visible], flipped[visible], strict=True):
            path = [tuple(v) for v in tri * scale]
            pen.line(path + [path[0]], fill='#93b7d1', width=scale)
            if mark:
                red.append(path)
    if (n, bad) != (total, count):
        raise ValueError(f'P35M and CSV disagree on {moved}: {(n, bad)} vs {(total, count)}')
    for path in red:
        pen.polygon(path, fill='#fc744f', outline='#ffc59d')
    return chart.resize((W, height), Image.Resampling.LANCZOS)


def sheet(args):
    from PIL import Image, ImageDraw, ImageFont
    board = Image.new('RGB', (W*2+64, H*2+240+(388 if args.stock else 0)), '#0f1720')
    draw = ImageDraw.Draw(board)

    def label(x, y, text, size, tint='#eff6fc', bold=False, anchor='lm'):
        face = 'DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf'
        draw.text((x, y), text, font=ImageFont.truetype(face, size), fill=tint, anchor=anchor)

    muted = '#bfd0de'
    label(24, 39, 'ВАЗ-2115    /    Два заданных удара по капоту', 35, bold=True)
    label(board.width-24, 39, 'Blender Cycles  ·  вне UE', 27, '#82ecc6', True, 'rm')
    label(24, 90, 'Сетка P35M    /    C++ WPO FP16    /    Поле 32 × 16 × 16    /    162 мм между контактами    /    X = 0,35 м, Z = 1,58 м', 24, muted)
    for column, state in enumerate(STATES):
        x = 24 + column*(W+16)
        root = args.out / state
        with (root / 'fold.csv').open(encoding='utf8', newline='') as stream:
            row, = csv.DictReader(stream)
        count, total = int(row['rotated_over_90deg']), int(row['faces'])
        label(x, 136, ('До правки', 'После правки')[column], 25, ('#ffbb84', '#82ecc6')[column], True)
        label(x+W, 136, f'Поворот граней свыше 90°     {count} из {total:,}'.replace(',', ' '), 23, anchor='rm')
        for i, view in enumerate(VIEWS):
            with Image.open(args.out / f'{state}-{view}.png') as frame:
                if frame.size != (W, H):
                    raise ValueError('Expected full-size render')
                board.paste(frame, (x, 163+i*(H+16)))
        cx, cy = centre_px()
        for color, width in [('#172536', 6), ('#ffcf83', 3)]:
            draw.ellipse((x+cx-23, 163+cy-23, x+cx+23, 163+cy+23), outline=color, width=width)
        if args.stock:
            chart = projection(args.stock[column], root / 'partner_1.p35', total, count)
            board.paste(chart, (x, 223+2*H+16))
    if args.stock:
        label(24, 209+2*H, 'Сетка сверху    /    участок 108 × 41 мм', 24, muted)
        label(board.width-24, 209+2*H, 'Оранжевым выделены грани с поворотом свыше 90°', 24, '#ffbb84', anchor='rm')
    label(24, board.height-31, 'Кольцо отмечает участок крупного плана    /    Студийный материал    /    В каждой паре свет и камера одинаковы', 23, muted)
    board.save(args.out / 'Fleet.jpg', quality=95, subsampling=0)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('mode', choices=('render', 'sheet'))
    cli.add_argument('out', type=Path)
    cli.add_argument('--data', type=Path, default=Path('Content/PosadkaData'))
    cli.add_argument('--denoise', action='store_true')
    cli.add_argument('--stock', nargs=2, type=Path, metavar=('OLD', 'NEW'))
    cli.add_argument('--threads', type=int, default=3)
    cli.add_argument('--samples', type=int, default=28)
    cli.add_argument('--percent', type=int, default=100)
    cli.add_argument('--views', nargs='+', choices=VIEWS, default=VIEWS)
    cli.add_argument('--states', nargs='+', choices=STATES, default=STATES)
    options = cli.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else None)
    if options.mode == 'render':
        render(options)
    else:
        sheet(options)
