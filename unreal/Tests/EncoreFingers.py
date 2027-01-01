"""Студийный крупный план «На спор». Из unreal/ с bpy 4.3 и ImageMagick."""
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import argparse
import subprocess

import bpy
from mathutils import Vector
from FirstView import Outfit, studio, Reader

# См в базисе Blender. Одинаковые цели и направления для каждой пары.
SHOTS = (
    ('4.53', 'utug', (-3., -37.5, 160.7), (-.65, .75, .13)),
    ('5.75', 'utug', (-19.7, -14.1, 156.8), (.16, -.66, .76)),
    ('7.60', 'hero', (9., 29., 123.5), (-.71, -.55, .40)),
)


def render(args, t, role, aim, direction):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.render.resolution_percentage = 100
    scene.render.resolution_x, scene.render.resolution_y = (626, 438)
    scene.render.threads_mode = 'FIXED'
    scene.render.threads = 3
    scene.render.image_settings.file_format = 'PNG'
    scene.render.image_settings.color_mode = 'RGB'
    scene.cycles.seed = 35
    scene.cycles.samples = 18
    scene.cycles.max_bounces = 3
    scene.cycles.use_denoising = True
    scene.cycles.sample_clamp_indirect = 4
    scene.view_settings.view_transform = 'AgX'
    scene.view_settings.look = 'AgX - Medium High Contrast'
    studio.studio()
    scene.objects['Backdrop'].hide_render = True
    scene.world.color = (.048, .067, .094)
    focus = Vector(aim)*.01
    with TemporaryDirectory(dir=args.out) as temporary:
        frames = Path(temporary)
        subprocess.run([args.export, args.data, args.utug, frames, args.wear,
                        '--encore', t], check=True)
        files = SimpleNamespace(data=args.data, utug=args.utug, frames=frames, wear=args.wear)
        studio.actor(Outfit(files, role), frames/f'{t}-{role}.bin', role)
        if role == 'utug':
            Reader(args.data).place(str(frames/f'{t}-bell'), (0., 0., 0.))
    lamps = [obj for obj in scene.objects if obj.type == 'LIGHT']
    view = Vector(direction).normalized()
    studio.aim(scene.camera, focus + .76*view, focus)
    scene.camera.data.lens = 73. if t == '4.53' else 78.
    scene.camera.data.dof.use_dof = True
    scene.camera.data.dof.focus_distance = .76
    scene.camera.data.dof.aperture_fstop = 14.
    for lamp, (offset, power, color) in zip(lamps, (
            ((-.48, .54, .84), 23, (1., .84, .69)),
            ((.47, -.08, .75), 5, (.68, .81, 1.)),
            ((.36, .37, -.42), 10, (.70, .83, 1.))), strict=True):
        lamp.data.energy, lamp.data.size, lamp.data.color = power, .42, color
        studio.aim(lamp, focus + scene.camera.rotation_euler.to_matrix() @ Vector(offset), focus)
    print('P35 camera', t, tuple(scene.camera.location), tuple(scene.camera.rotation_euler), scene.camera.data.lens)
    scene.render.filepath = str((args.out/f'{args.side}-{t}.png').resolve())
    bpy.ops.render.render(write_still=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('export', 'data', 'utug', 'wear', 'out'):
        parser.add_argument(key, type=Path)
    parser.add_argument('side', choices=('before', 'after'))
    options = parser.parse_args()
    options.out.mkdir(exist_ok=True, parents=True)
    for shot in SHOTS:
        render(options, *shot)
