"""№25–27. Внешняя проверка компоновки P35M, P35H и камер в Cycles. Вне UE."""
import argparse
import math
from pathlib import Path
import subprocess

import bpy
import numpy as np
from hero_preview import LAYERS, AXIS
from mathutils import Matrix
from DuoPoseView import Source, studio
from RiverView import render
from preview import op, point


def frame(args, t, output, cache=None, shift=False, bill=False):
    out = args.out.resolve()

    def get(s):
        name = 'BillCast' if bill else 'ShiftCast' if shift else 'BulletinCast'
        route = [str(args.bill)] if bill else []
        if args.miss:
            route.append("--miss")
        return subprocess.check_output([out/name, args.data, args.utug, out, str(s), *route], text=True)

    values = list(map(float, get(round(t*120)).split(',')))
    x, y, z, u, v, w, fov, cut = values[:8]
    if bill:
        actor = values[8:12]
        props = np.array(values[12:42]).reshape(-1, 6)
        names = ['bill-room', 'bill-cart', 'bill-bag'] + ['bill-gate'] * 3
    elif shift:
        actor = values[8:12]
        props = np.array(values[12:36]).reshape(-1, 6)
        names = ['cafe', 'ticket34', 'ticket35', 'ticket36', 'glass']
    else:
        pad, actor = values[8:11], values[11:15]
        props = [(1, *pad, 0, 0)]
        names = ['cafe', 'remote']
    lights = np.array(values[42 if bill else 36 if shift else 15:]).reshape(-1, 7)
    if cache is None:
        cache = {}
    if not cache:
        cache["parts"] = render(args.data, None, [out/(name+'.p35') for name in names],
                                samples=args.samples, threads=args.threads)
        for obj in bpy.context.scene.objects:
            if obj.name == 'Backdrop' or obj.type == 'LIGHT':
                obj.hide_render = True
        bpy.context.scene.world.color = (.07, .09, .145)
    objects = cache["parts"]
    scene = bpy.context.scene
    scene.camera.data.lens = 18/math.tan(math.radians(fov*.5))
    scene.camera.location = point((x, y, z))
    scene.camera.rotation_euler = (point((u, v, w))-scene.camera.location).to_track_quat('-Z', 'Y').to_euler()
    scene.view_settings.exposure = 0.
    scene.render.resolution_x = args.width
    scene.render.resolution_y = 2*round(args.width/4.8)
    scene.render.image_settings.quality = 92

    for item, (show, px, py, pz, yaw, pitch) in zip(objects[1:], props, strict=True):
        item.hide_render = not show
        item.location = point((px, py, pz))
        item.rotation_euler = (0., -math.radians(pitch), -math.radians(yaw))

    def model(name, folder, base, yaw):
        pose = out/(name+'.bin')
        if name not in cache:
            studio.actor(Source(folder, name), pose, name)
            cache[name] = True
        else:
            with pose.open('rb') as src:
                if src.read(4) != b'WALK':
                    raise ValueError('Expected WALK')
                for layer in LAYERS[:-1]:
                    mesh = scene.objects[name+'_'+layer].data
                    data = np.fromfile(src, '<f4', len(mesh.vertices)*6).reshape(-1, 6)
                    mesh.vertices.foreach_set('co', (data[:, :3]*AXIS*.01).ravel())
                    mesh.normals_split_custom_set_from_vertices(data[:, 3:]*AXIS)
                    mesh.update()
        shift = Matrix.Translation(point(base)) @ Matrix.Rotation(math.radians(-yaw), 4, 'Z')
        for item in scene.objects:
            if item.name.startswith(name+'_'):
                item.hide_render = False
                item.matrix_world = shift

    model('utug', args.utug, actor[:3], actor[3])
    for i, light in enumerate(lights):
        xyz, color, flux = light[:3], light[3:6], light[6]
        if i not in cache:
            cache[i] = bpy.data.lights.new(f'practical-{i}', 'POINT')
            op(cache[i].name, cache[i]).location = point(xyz)
        lamp = cache[i]
        lamp.energy, lamp.color, lamp.shadow_soft_size = flux/9., color, .07

    scene.render.filepath = str(output.resolve())
    bpy.ops.render.render(write_still=True)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('data', type=Path)
    cli.add_argument('out', type=Path)
    cli.add_argument('utug', type=Path)
    cli.add_argument('--samples', type=int, default=6)
    cli.add_argument('--threads', type=int, default=5)
    cli.add_argument('--width', type=int, default=576)
    cli.add_argument('--times', nargs='+', type=float,
                     default=[1, 4, 6, 8.5, 10.15, 12, 18.5, 22.5, 24.8])
    cli.add_argument('--sequence', action='store_true')
    scene = cli.add_mutually_exclusive_group()
    cli.add_argument('--miss', action='store_true', help='№27. Позднее нажатие и освобождение колеса')
    scene.add_argument('--bill', type=int, choices=[1, 2], help='№27. Приёмная или запасной выход')
    scene.add_argument('--shift', action='store_true', help='№26. Дежурная смена')
    cli.add_argument('--span', type=int, nargs=2, default=None)
    a = cli.parse_args()
    if a.miss and not a.bill:
        cli.error("--miss requires --bill")
    cache = {}
    if a.sequence:
        (a.out/'frames').mkdir(exist_ok=True)
        for i in range(*(a.span or (0, 162 if a.bill else 168 if a.shift else 200))):
            t = i/(6 if a.bill else 8)
            frame(a, t, a.out/'frames'/f'{i:04d}.jpg', cache, a.shift, a.bill)
    else:
        for time in a.times:
            frame(a, time, a.out/f't{time:.2f}.jpg', cache, a.shift, a.bill)
