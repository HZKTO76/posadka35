"""Right front R13 at 101 deg. P35M + shader positions in world centimetres.
  python3 -B Tests/RuptureView.py render <out>    (bpy 4.3)
  python3 -B Tests/RuptureView.py sheet <out>     (Pillow)
Read before.npz and after.npz in <out>. No deformation, ground or camera
motion is added. Edge length is measured in 3D, independent of its projection.
"""
import argparse
from pathlib import Path

import numpy as np

STATES = ('before', 'after')
CAMERAS = {
    'tread': ((.128, 0., -.004), (.138, -.012, -.285), .224),
    'macro': ((.133, -.061, -.004), (.089, -.045, -.156), .063),
}


def load(out):
    pair = []
    for state in STATES:
        with np.load(out/(state+'.npz')) as src:
            data = dict(src)
        xyz, faces, uv = data['xyz'], data['faces'], data['uv']
        if ((xyz.shape, faces.shape) not in (((34690, 3), (29504, 3)), ((34918, 3), (29732, 3))) or
                not np.isfinite(xyz).all() or
                uv.shape != (len(xyz), 2) or data['tags'].shape != (len(xyz),) or
                not np.isin([250, 251], data['tags']).all() or faces.min() < 0 or faces.max() >= len(xyz) or
                not np.array_equal(faces[12486], [3192, 3594, 3595]) or
                not np.allclose(uv[faces[12486], 0], [-12.79, -12.79, -12.973333]) or
                not np.isclose(data['height'], 19.45) or not np.allclose(data['scale'], [1., 16.5/17.85, 1.]) or
                not np.allclose(xyz[3594, :2], [13.18472, 6.249729], atol=.005) or
                abs(xyz[faces, 2].min()+(.40 if state=="before" else .1975)) > .001):
            raise ValueError(f'{state} not the 101 degree, torn right front reference')
        if pair and any(not np.array_equal(pair[0][k], data[k]) for k in ('faces', 'tags', 'uv')):
            raise ValueError('mismatched topology')
        data['edge'] = 10.*np.linalg.norm(xyz[3594]-xyz[3595])
        print(state, 'edge 3594-3595 mm', data['edge'])
        pair.append(data)
    return pair


def render(out):
    import bpy
    from mathutils import Vector
    from ArchView import build, finish
    print('Blender', bpy.app.version_string, 'Cycles outside UE')
    pair = load(out)
    for view, (target, offset, width) in CAMERAS.items():
        for state, data in zip(STATES, pair):
            bpy.ops.wm.read_factory_settings(use_empty=True)
            scene = bpy.context.scene
            scene.render.engine = 'CYCLES'
            scene.render.threads_mode = 'FIXED'
            scene.render.threads = 2
            scene.cycles.samples = 12
            scene.cycles.seed = 35
            scene.cycles.use_denoising = True
            scene.cycles.max_bounces = 3
            scene.render.resolution_percentage = 100
            scene.render.resolution_x, scene.render.resolution_y = 800, 420
            scene.view_settings.view_transform = 'AgX'
            scene.view_settings.look = 'AgX - Medium High Contrast'
            scene.world = bpy.data.worlds.new('Studio')
            scene.world.color = (.145, .165, .19)
            # Uniform rubber. UV and vertex colour do not paint in tread grooves.
            rubber = finish('Rubber', (.018, .019, .021), .64, 0., 1460.)
            lip = finish('Torn edge', (.042, .041, .039), .8)
            cord = finish('Threads', (.27, .21, .16), .69)
            tag = data['tags'][data['faces']].min(axis=1)
            ids = (tag == 251).astype(int)+2*(tag == 250)
            build('R13', data['xyz'], data['faces'], [rubber, lip, cord], ids)
            camera = bpy.data.cameras.new('Contact patch')
            eye = bpy.data.objects.new('Contact patch', camera)
            scene.collection.objects.link(eye)
            scene.camera = eye
            camera.type, camera.ortho_scale = 'ORTHO', width
            camera.clip_start = .001
            focus = Vector(target)
            eye.location = focus+Vector(offset)
            eye.rotation_euler = (focus-eye.location).to_track_quat('-Z', 'Y').to_euler()
            for pos, power, size, color in (((-.28, .014, -.04), 3.9, .078, (1., .87, .72)),
                                             ((.025, -.28, -.061), 2.65, .089, (.64, .81, 1.)),
                                             ((.06, .13, -.28), .98, .19, (.86, .93, 1.))):
                light = bpy.data.lights.new('Softbox', 'AREA')
                light.energy, light.size, light.color = power, size, color
                lamp = bpy.data.objects.new('Softbox', light)
                scene.collection.objects.link(lamp)
                lamp.location = focus+Vector(pos)
                lamp.rotation_euler = (focus-lamp.location).to_track_quat('-Z', 'Y').to_euler()
            scene.render.filepath = str((out/f'{view}_{state}.png').resolve())
            bpy.ops.render.render(write_still=True)


def sheet(out):
    from PIL import Image, ImageDraw, ImageFont
    bg, ink, dim, mint = '#101920', '#f0f5f6', '#abc1cb', '#7ee5c3'
    plate = Image.new('RGB', (1664, 1275), bg)
    draw = ImageDraw.Draw(plate)

    def label(x, y, text, size=22, color=ink, bold=False, anchor='lm'):
        font = ImageFont.truetype('DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf', size)
        draw.text((x, y), text, fill=color, font=font, anchor=anchor)

    label(24, 43, 'ВАЗ-2114    /    Разрыв передней правой шины', 39, bold=True)
    label(1640, 44, 'R13    /    ПОВОРОТ КОЛЕСА 101°', 23, dim, True, 'rm')
    label(24, 103, 'Вид снизу без дорожного покрытия    ·    Вся ширина протектора    ·    Одинаковые камера и свет в каждой паре', 24, dim)
    draw.line((24, 145, 1640, 145), '#40505d', 2)
    for i, (state, data) in enumerate(zip(STATES, load(out))):
        x = 24+816*i
        label(x, 185, 'После' if i else 'До', 30, mint if i else ink, True)
        for stem, y in [('tread', 219), ('macro', 704)]:
            with Image.open(out/f'{stem}_{state}.png') as src:
                if src.size != (800, 420):
                    raise ValueError('expected 800 × 420')
                plate.paste(src.convert('RGB'), (x, y))
        length = f"{data['edge']:.6f}".replace('.', ',')
        label(x, 1160, f'Длина ребра 3594–3595    /    {length} мм', 25, mint if i else ink, True)
    label(24, 671, 'Канавки у внешнего края протектора', 25, bold=True)
    label(1640, 671, 'Длина ребра измерена в 3D по вершинам сетки', 23, dim, anchor='rm')
    draw.line((24, 1198, 1640, 1198), '#40505d', 2)
    label(24, 1236, 'Blender 4.3 Cycles    /    Вне UE', 24, mint, True)
    label(1640, 1236, 'Сетка P35M после WPO    ·    Диагностический свет и материал', 23, dim, anchor='rm')
    plate.save(out/'RuptureView.jpg', quality=95, subsampling=0)
    plate.resize((998, 765), Image.Resampling.LANCZOS).save(out/'preview.jpg', quality=93)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('mode', choices=('render', 'sheet'))
    parser.add_argument('out', type=Path)
    args = parser.parse_args()
    if args.mode == 'render':
        render(args.out)
    else:
        sheet(args.out)
