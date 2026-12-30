"""Read two HoodFoldExport P35M files and render them without changing the surface.
From unreal/, with Blender 4.3, Pillow, DejaVu Sans and materials.json.
DIR contains before/ and after/, each with torp_1.p35 and fold.csv from
HoodFoldExport. The comparison uses bpy 4.3 and OpenImageDenoise. The CLI
also supports standalone Blender builds without denoising.

blender -b --factory-startup -t 2 --python-exit-code 1 -P Tests/HoodFoldView.py -- render DIR
# Or, in a Python environment with bpy and OpenImageDenoise
python3 -B Tests/HoodFoldView.py render DIR --denoise
python3 -B Tests/HoodFoldView.py sheet DIR
"""
import argparse
import csv
from pathlib import Path
import sys

STATES = ('before', 'after')
VIEWS = ('full', 'detail')
W, H = 864, 456


def material(name, tint, metal, rough, coat):
    import bpy
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    shader = mat.node_tree.nodes['Principled BSDF']
    shader.inputs['Base Color'].default_value = (*tint, 1.)
    shader.inputs['Metallic'].default_value = metal
    shader.inputs['Roughness'].default_value = rough
    shader.inputs['Coat Weight'].default_value = coat
    shader.inputs['Coat Roughness'].default_value = .085
    return mat


def render(args):
    import bpy
    from mathutils import Vector
    sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'tools/unreal'))
    from preview import op, Reader

    def aim(obj, xyz, target):
        obj.location = xyz
        obj.rotation_euler = (Vector(target) - obj.location).to_track_quat('-Z', 'Y').to_euler()

    def area(name, location, power, color, size, height, roll=0.):
        light = bpy.data.lights.new(name, type='AREA')
        light.shape = 'RECTANGLE'
        light.size, light.size_y = size, height
        light.energy = power
        light.color = color
        obj = op(name, light)
        aim(obj, location, (1.65, -.15, .82))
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
    reader = Reader(args.data.resolve())
    reader.materials[20] = material('Blue coat', (.018, .079, .209), .64, .193, .66)
    reader.materials[1] = material('Back', (.012, .016, .021), .25, .38, 0.)
    for state in STATES:
        path = (args.out / state / 'torp_1').resolve()
        hood = op('P35M', reader.read(str(path)))
        for view in VIEWS:
            eye.data.lens = 71.
            if view == 'full':
                aim(eye, (4.47, -1.93, 2.55), (1.50, 0., .79))
            else:
                aim(eye, (2.68, -.536, 1.589), (1.875, -.184, .780))
            scene.render.filepath = str(args.out.resolve() / f'{state}-{view}.png')
            bpy.ops.render.render(write_still=True)
        bpy.data.objects.remove(hood, do_unlink=True)


def sheet(args):
    from PIL import Image, ImageDraw, ImageFont
    board = Image.new('RGB', (W*2+64, H*2+240), '#0f1720')
    draw = ImageDraw.Draw(board)

    def label(x, y, text, size, tint='#eff6fc', bold=False, anchor='lm'):
        face = 'DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf'
        draw.text((x, y), text, font=ImageFont.truetype(face, size), fill=tint, anchor=anchor)

    muted = '#bfd0de'
    label(24, 39, 'Стенд  ·  Два заданных контакта на капоте ВАЗ-2114', 35, bold=True)
    label(board.width-24, 39, 'Blender Cycles  ·  вне UE', 27, '#82ecc6', True, 'rm')
    label(24, 90, '162 мм между точками удара    /    Глубина первой вмятины 205 мм    /    Деформация из C++ HoodSlide на сетке P35M', 24, muted)
    for column, state in enumerate(STATES):
        x = 24 + column*(W+16)
        with (args.out / state / 'fold.csv').open(encoding='utf8', newline='') as stream:
            row, = csv.DictReader(stream)
        count, total = int(row['rotated_over_90deg']), int(row['faces'])
        label(x, 136, ('До правки', 'После правки')[column], 25, ('#ffbb84', '#82ecc6')[column], True)
        label(x+W, 136, f'Поворот граней более чем на 90°     {count} из {total}', 23, anchor='rm')
        for i, view in enumerate(VIEWS):
            with Image.open(args.out / f'{state}-{view}.png') as frame:
                if frame.size != (W, H):
                    raise ValueError('Expected full-size render')
                board.paste(frame, (x, 163+i*(H+16)))
    label(24, board.height-31, 'Упрощённый студийный материал    /    В каждой паре свет и камера одинаковы', 23, muted)
    board.save(args.out / 'Fold.jpg', quality=95, subsampling=0)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('mode', choices=('render', 'sheet'))
    cli.add_argument('out', type=Path)
    cli.add_argument('--data', type=Path, default=Path('Content/PosadkaData'))
    cli.add_argument('--denoise', action='store_true', help='Use a build with OpenImageDenoise')
    cli.add_argument('--threads', type=int, default=3)
    cli.add_argument('--samples', type=int, default=48)
    cli.add_argument('--percent', type=int, default=100)
    options = cli.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else None)
    if options.mode == 'render':
        render(options)
    else:
        sheet(options)
