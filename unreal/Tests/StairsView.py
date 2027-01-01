"""№93. Последствия выбора у башни. C++ и игровые риги, Blender 4.3 вне UE."""
import argparse
import math
from pathlib import Path
import subprocess

import bpy
import numpy as np
from hero_preview import AXIS, LAYERS
from DuoPoseView import Source, studio
from RiverView import render
from preview import op, point
from ClashView import transform
from TermsView import attach, uniform


def main(args):
    folder = args.out / 'scene'
    folder.mkdir(parents=True, exist_ok=True)

    def export(tick):
        return subprocess.check_output([args.out / 'StairsExport', args.data, args.utug, folder,
                                        str(args.plan), str(tick)], text=True)

    export(-1)
    files = [folder / f'piece{i}.p35' for i in range(7)] + [folder/'hat.p35', folder/'jacket.p35']
    props = render(args.data, None, files, samples=args.samples, threads=4)
    scene = bpy.context.scene
    for obj in scene.objects:
        if obj.name == 'Backdrop' or obj.type == 'LIGHT':
            obj.hide_render = True
    scene.render.resolution_x, scene.render.resolution_y = args.width, 2*round(args.width/4.78)
    scene.render.use_persistent_data = True
    scene.camera.data.clip_start, scene.camera.data.clip_end = .10, 450
    lights, cast = [], {}
    for tick in args.ticks:
        rows = [list(map(float, line.split())) for line in export(tick).splitlines()]
        x, y, z, u, v, w, fov, cut = rows[0]
        scene.camera.data.lens = 18/math.tan(math.radians(fov*.5))
        scene.camera.location = point((x, y, z))
        scene.camera.rotation_euler = (point((u, v, w))-scene.camera.location).to_track_quat('-Z', 'Y').to_euler()
        for item, row in zip(props[:7], rows[1:8], strict=True):
            item.hide_render = not row[6]
            item.matrix_world = transform(row)
        if not lights:
            lights = [op('Practical', bpy.data.lights.new('Lamp', 'POINT')) for _ in rows[13:]]
        for lamp, values in zip(lights, rows[13:], strict=True):
            lamp.location = point(values[:3])
            lamp.data.energy, lamp.data.color, lamp.data.shadow_soft_size = values[6]/9., values[3:6], .07
        for name, actor in zip(('hero', 'utug', 'captain'), rows[8:11], strict=True):
            pose = folder / (name+'.bin')
            if name not in cast:
                source = Source(args.utug, name) if name == 'utug' else Source(args.data, 'hero')
                studio.actor(source, pose, name)
                cast[name] = [scene.objects[name+'_'+layer] for layer in LAYERS[:-1]]
                if name == 'captain':
                    uniform(cast[name], folder / 'tint.bin')
            else:
                with pose.open('rb') as src:
                    if src.read(4) != b'WALK':
                        raise ValueError('Expected WALK')
                    for obj in cast[name]:
                        mesh = obj.data
                        values = np.fromfile(src, '<f4', len(mesh.vertices)*6).reshape(-1, 6)
                        mesh.vertices.foreach_set('co', (values[:, :3]*AXIS*.01).ravel())
                        mesh.normals_split_custom_set_from_vertices(values[:, 3:]*AXIS)
                        mesh.update()
            for item in cast[name]:
                item.matrix_world = transform(actor+[0., 0.])
        for obj, bone in zip(props[7:], rows[11:13], strict=True):
            obj.matrix_world = cast['captain'][0].matrix_world @ attach(bone)
        scene.render.filepath = str((folder/f't{args.plan}-{tick}.jpg').resolve())
        bpy.ops.render.render(write_still=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('data', 'utug', 'out'):
        parser.add_argument(key, type=Path)
    parser.add_argument('--samples', type=int, default=5)
    parser.add_argument('--width', type=int, default=672)
    parser.add_argument('--plan', type=int, default=1, choices=(1, 2, 3))
    parser.add_argument('ticks', nargs='+', type=int, help='1/120 s')
    main(parser.parse_args())
