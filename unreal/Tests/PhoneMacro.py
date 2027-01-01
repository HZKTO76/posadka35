"""Verify pressure along the phone edge, with a macro lens outside UE."""
from pathlib import Path
from math import radians
from tempfile import TemporaryDirectory
import argparse
import subprocess
import bpy
from mathutils import Matrix, Vector
from DuoPoseView import Source, studio
from RoofSlideView import Reader, op, point, setup


def render(args, actor, mode):
    scene = setup(args.samples, 1)
    scene.render.resolution_x, scene.render.resolution_y = 472, 342
    scene.camera.data.clip_start = .001
    scene.world.color = (.23, .27, .34)
    scene.camera.data.lens = 33
    data = args.utug if actor == 'utug' else args.data
    with TemporaryDirectory(dir=args.out) as job:
        stream = Path(job)/'pose.bin'
        xyz = subprocess.check_output([args.out/'PhoneMacro', args.data, args.utug, stream, actor, mode])
        x, y, z, yaw = map(float, xyz.split())
        phone = Reader(args.data).place(str((args.out/'phone').resolve()), point((x, y, z)))
        phone.rotation_euler = (0., 0., -radians(yaw))
        studio.hero_preview.place(Source(data, actor), stream, Vector(), Matrix.Identity(3),
                                  (0., 0., 0., 0.), lambda layer, mesh: op(actor+'_'+layer, mesh))
    bpy.context.view_layer.update()

    def local(x, y, z):
        return phone.matrix_world @ Vector((x*.01, -y*.01, z*.01))

    eye, aim = local(0.35, -4., -.4), local(.78, 3.3, -.82)
    studio.aim(scene.camera, eye, aim)
    source = bpy.data.lights.new('Edge', 'AREA')
    source.energy, source.size, source.color = .42, .12, (1., .82, .72)
    studio.aim(op('Edge', source), local(8., -5., 10.), aim)
    rim = bpy.data.lights.new('Rim', 'AREA')
    rim.energy, rim.size, rim.color = 1.6, .08, (.74, .86, 1.)
    studio.aim(op('Rim', rim), local(1.6, 11., 6.), aim)
    scene.render.filepath = str((args.out/f'{actor}-{mode}.png').resolve())
    bpy.ops.render.render(write_still=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('data', 'utug', 'out'):
        parser.add_argument(name, type=Path)
    parser.add_argument('--actors', nargs='+', default=['hero', 'utug'])
    parser.add_argument('--samples', type=int, default=14)
    options = parser.parse_args()
    for role in options.actors:
        for side in ('before', 'after'):
            render(options, role, side)
