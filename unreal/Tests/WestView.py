"""№22, Cycles. Реальные сетки и позы из C++, нейтральная студия вне UE."""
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
from garage_materials import laminate


def frame(args, t, output, cache=None):
    out = args.out.resolve()

    def get(s):
        return subprocess.check_output([out/'WestStage', args.data, args.utug, out, str(s)], text=True)

    if not (out/'bed.p35').exists():
        get(-1)
    (x, y, z, u, v, w, fov, loading, door, bx, bz, dx, fold, dz, sx, sy, sz,
     blue1, blue2, at, turn) = map(float, get(t).split(','))
    if cache is None:
        cache = {}
    names = 'body glass door_l door_r wheel_l wheel_r wheel_l wheel_r lift jacks satchel belt bed'.split()
    if not cache:
        cache["parts"] = render(args.data, None, [out/(name+'.p35') for name in names],
                     eye=(-1040, -680, 350), target=(-105, 0, 111),
                     lens=18/math.tan(math.radians(fov*.5)), samples=args.samples, threads=args.threads)
        laminate(cache["parts"][1].data.materials[0], .16)
    objects = cache["parts"]
    scene = bpy.context.scene
    scene.camera.data.lens = 18/math.tan(math.radians(fov*.5))
    scene.camera.location = point((x, y, z))
    scene.camera.rotation_euler = (point((u, v, w))-scene.camera.location).to_track_quat('-Z', 'Y').to_euler()
    scene.view_settings.exposure = -.84 if t >= 11 else -1.32
    scene.render.resolution_x = args.width
    scene.render.resolution_y = 2*round(args.width/4.8)
    scene.render.image_settings.quality = 92

    def offset(obj, xyz, yaw=0.):
        obj.location = point(xyz)
        obj.rotation_euler.z = -math.radians(yaw)

    for i, side in enumerate((-1, 1)):
        offset(objects[2+i], (-215, 76*side, 0), -side*door)
        for axis in range(2):
            wheel = objects[4+axis*2+i]
            offset(wheel, (115-230*axis, 73*side, 37), 0 if axis else 31*turn)
            wheel.rotation_euler.y = at*100/37
    offset(objects[8], (dx, 0, dz))
    objects[8].scale.x = fold
    objects[8].hide_render = loading >= 4.6
    objects[9].scale.z = max(.001, dz/62)
    objects[9].hide_render = loading >= 3.91 or dz < .062
    for obj in objects[10:12]:
        offset(obj, (sx, sy, sz), 90)
        obj.hide_render = loading < 3.52
    offset(objects[12], (bx, 0, bz), -90)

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

    model('hero', args.data, (bx, 0, bz), -90)
    for item in scene.objects:
        if item.name.startswith('utug_'):
            item.hide_render = True
    if loading < 1.14:
        model('utug', args.utug, (bx, 0, bz), -90)
    elif loading >= 5.5:
        model('utug', args.utug, (112, -49, 86), 0)
    for i, (xyz, color, watts) in enumerate([
            ((-106, 0, 191), (.85, .94, 1.), 32.0),
            ((167, -30, 177), (1., .73, .52), 15.),
            ((116, -47, 239), (.035, .172, 1.), blue1*125.),
            ((116, 47, 239), (.035, .172, 1.), blue2*125.)]):
        if i not in cache:
            cache[i] = bpy.data.lights.new(f'practical-{i}', 'POINT')
            op(cache[i].name, cache[i]).location = point(xyz)
        lamp = cache[i]
        lamp.energy, lamp.color, lamp.shadow_soft_size = watts, color, .09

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
    cli.add_argument('--times', nargs='+', type=float, default=[.87, 1.94, 2.92, 3.99, 4.92, 6.2, 8.3, 12., 14.9, 16.95])
    cli.add_argument('--sequence', action='store_true')
    a = cli.parse_args()
    if a.sequence:
        (a.out/'frames').mkdir(exist_ok=True)
        cache = {}
        for i in range(162):
            # Убрана дорога между погрузкой и разговором у съезда.
            t = i/12 if i < 84 else (11+(i-84)/12 if i < 114 else 14+(i-114)/12)
            frame(a, t, a.out/'frames'/f'{i:04d}.jpg', cache)
    else:
        for time in a.times:
            frame(a, time, a.out/f't{time:.2f}.jpg')
