"""№92, проверка общих камер C++ на P35M/P35H в Cycles 4.3. Вне UE."""
import argparse
import math
from pathlib import Path
import subprocess
import bpy
import numpy as np
from mathutils import Matrix, Vector
from hero_preview import AXIS, LAYERS
from DuoPoseView import Source, studio
from RiverView import render
from preview import lighting, op, point
from garage_materials import laminate
from ClashView import city, transform


def attach(values):
    axis = [Vector(np.array(values[i:i+3])*AXIS) for i in (0, 3, 6)]
    m = Matrix((axis[0], -axis[1], axis[2])).transposed().to_4x4()
    m.translation = point(values[9:])
    return m


def uniform(parts, source):
    with source.open('rb') as file:
        for part in parts:
            mesh = part.data
            c = np.fromfile(file, np.uint8, 4*len(mesh.vertices))
            mesh.color_attributes['Tint'].data.foreach_set('color', c.astype(np.float32)/255)
    cloth = bpy.data.materials.new('Uniform')
    cloth.use_nodes = True
    graph = cloth.node_tree
    color = graph.nodes.new('ShaderNodeVertexColor')
    color.layer_name = 'Tint'
    bsdf = graph.nodes.get('Principled BSDF')
    bsdf.inputs['Roughness'].default_value = .68
    graph.links.new(color.outputs[0], bsdf.inputs['Base Color'])
    parts[0].data.materials[0] = cloth


def main(args):
    folder = args.out/'scene'
    folder.mkdir(parents=True, exist_ok=True)

    def export(t):
        return subprocess.check_output([args.out/'TermsExport', args.data, args.utug, folder,
                                        str(args.plan), str(t)], text=True)

    export(-1)
    center, *assets = (folder/'vehicles.txt').read_text().splitlines()
    files = [folder/f'van{i}.p35' for i in range(10)]+[args.data/'meshes'/f'{s}.p35' for s in assets]
    files += [folder/(name+'.p35') for name in ('rail', 'pistol', 'hat', 'jacket')]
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
        for i, obj in enumerate(parts[:15]):
            obj.hide_render = not rows[i+1][6]
            if i in (4, 5):
                s = -1 if i == 4 else 1
                obj.matrix_world = base @ transform([-215., 76.*s, 0., -s*rows[16][0], 0., 0.])
            else:
                obj.matrix_world = transform(rows[i+1])
        for lamp, values in zip(lights, rows[23:29], strict=True):
            lamp.location = point(values[:3])
            lamp.data.energy, lamp.data.color, lamp.data.shadow_soft_size = values[6]/9., values[3:6], .07
        for (name, data), actor in zip([('hero', args.data), ('utug', args.utug),
                                       ('captain', args.data)], rows[17:20]):
            pose = folder/(name+'.bin')
            if name not in cast:
                studio.actor(Source(data, 'hero' if name == 'captain' else name), pose, name)
                cast[name] = [scene.objects[name+'_'+layer] for layer in LAYERS[:-1]]
                if name == 'captain':
                    uniform(cast[name], folder/'tint.bin')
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
                item.matrix_world = transform(actor+[0., 0.])
        parts[16].hide_render = not rows[22][6]
        parts[16].matrix_world = transform(rows[22])
        for i in range(2):
            parts[17+i].matrix_world = cast['captain'][0].matrix_world @ attach(rows[20+i])
        scene.render.filepath = str((folder/f't{args.plan}-{frame}.jpg').resolve())
        bpy.ops.render.render(write_still=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for k in ('data', 'utug', 'out'):
        parser.add_argument(k, type=Path)
    parser.add_argument('--samples', type=int, default=4)
    parser.add_argument('--width', type=int, default=672)
    parser.add_argument('--plan', type=int, default=1, choices=range(1, 3))
    parser.add_argument('ticks', nargs='+', type=int, help="1/120 s")
    main(parser.parse_args())
