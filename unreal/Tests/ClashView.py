"""№92, проверка общих камер C++ на P35M/P35H в Cycles 4.3. Вне UE."""
import argparse
import json
import math
from pathlib import Path
import subprocess
import bpy
import numpy as np
from mathutils import Matrix
from hero_preview import AXIS, LAYERS
from DuoPoseView import Source, studio
from RiverView import render
from preview import Reader, lighting, op, point
from garage_materials import laminate


def transform(t):
    x, y, z, yaw, pitch, roll = t[:6]
    return (Matrix.Translation(point((x, y, z))) @ Matrix.Rotation(-math.radians(yaw), 4, 'Z')
            @ Matrix.Rotation(-math.radians(pitch), 4, 'Y') @ Matrix.Rotation(math.radians(roll), 4, 'X'))


def city(data, center):
    reader = Reader(data)
    root = transform([*center[:2], 0., center[2], 0., 0.]).inverted()
    world = json.loads((data/'runtime/world.json').read_text())
    for tile in world["tiles"]:
        at = point(tile["center"])
        if (root @ at).length > 245:
            continue
        for field in ("mesh", "deco"):
            if tile[field]:
                item = reader.place(tile[field], at)
                item.matrix_world = root @ Matrix.Translation(at)
        for field in tile["foliage"]:
            for x, y, z, a, scale in field["instances"]:
                pos = root @ point((x, y, z))
                if pos.length < 87:
                    reader.place(field['mesh'], pos, math.radians(center[2]-a), scale)


def main(args):
    folder = args.out/'scene'
    folder.mkdir(parents=True, exist_ok=True)

    def export(t):
        return subprocess.check_output([args.out/'ClashExport', args.data, args.utug, folder,
                                        str(args.plan), str(t)], text=True)

    (folder/'signals.csv').write_text(export(-1))
    center, *assets = (folder/'vehicles.txt').read_text().splitlines()
    files = [folder/f'van{i}.p35' for i in range(10)]+[args.data/'meshes'/f'{s}.p35' for s in assets]
    parts = render(args.data, None, files, samples=args.samples, threads=3)
    glass = parts[1].data.materials
    glass[0] = glass[0].copy()
    laminate(glass[0], .19)
    scene = bpy.context.scene
    for obj in scene.objects:
        if obj.name == 'Backdrop' or obj.type == 'LIGHT':
            obj.hide_render = True
    city(args.data, list(map(float, center.split())))
    lighting(scene, True, point((0., 0., 0.)), Matrix.Identity(3))
    scene.render.resolution_x, scene.render.resolution_y = args.width, 2*round(args.width/4.78)
    scene.render.use_persistent_data = True
    scene.camera.data.clip_start = .10
    scene.camera.data.clip_end = 450
    lights = [op('Practical', bpy.data.lights.new('Lamp', 'POINT')) for _ in range(6)]
    cast = {}
    for frame in args.ticks:
        rows = [list(map(float, line.split())) for line in export(frame/120).splitlines()]
        x, y, z, u, v, w, fov, cut = rows[0]
        scene.camera.data.lens = 18/math.tan(math.radians(fov*.5))
        scene.camera.location = point((x, y, z))
        scene.camera.rotation_euler = (point((u, v, w))-scene.camera.location).to_track_quat('-Z', 'Y').to_euler()
        base = transform(rows[1])
        for i, obj in enumerate(parts):
            obj.hide_render = not rows[i+1][6]
            if i in (4, 5):
                s = -1 if i == 4 else 1
                obj.matrix_world = base @ transform([-215., 76.*s, 0., -s*rows[16][0], 0., 0.])
            else:
                obj.matrix_world = transform(rows[i+1])
        for lamp, values in zip(lights, rows[19:], strict=True):
            lamp.location = point(values[:3])
            lamp.data.energy, lamp.data.color, lamp.data.shadow_soft_size = values[6]/9., values[3:6], .07
        for (name, data), actor in zip([('hero', args.data), ('utug', args.utug)], rows[17:19]):
            hidden = cut in (1001, 1003)
            if not hidden:
                pose = folder/(name+'.bin')
                if name not in cast:
                    studio.actor(Source(data, name), pose, name)
                    cast[name] = [scene.objects[name+'_'+layer] for layer in LAYERS[:-1]]
                else:
                    with pose.open('rb') as src:
                        if src.read(4) != b'WALK':
                            raise ValueError('Expected WALK')
                        for obj in cast[name]:
                            mesh = obj.data
                            data = np.fromfile(src, '<f4', len(mesh.vertices)*6).reshape(-1, 6)
                            mesh.vertices.foreach_set('co', (data[:, :3]*AXIS*.01).ravel())
                            mesh.normals_split_custom_set_from_vertices(data[:, 3:]*AXIS)
                            mesh.update()
            for item in cast.get(name, []):
                item.hide_render = hidden
                item.matrix_world = base @ transform(actor+[0., 0.])
        scene.render.filepath = str((folder/f't{frame}.jpg').resolve())
        bpy.ops.render.render(write_still=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for k in ('data', 'utug', 'out'):
        parser.add_argument(k, type=Path)
    parser.add_argument('--samples', type=int, default=4)
    parser.add_argument('--width', type=int, default=672)
    parser.add_argument('--plan', type=int, default=1, choices=range(1, 5))
    parser.add_argument('ticks', nargs='+', type=int, help="1/120 s")
    main(parser.parse_args())
