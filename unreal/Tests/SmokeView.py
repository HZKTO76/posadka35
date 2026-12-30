"""№20. Рендер двора вне UE с реальными P35M и кадром поля C++.
Из unreal/ с bpy 4.3 и ../tools/unreal в PYTHONPATH. Нужны SmokeRoute.py,
Tests/SmokeGate.cpp и Tests/SmokePlume.cpp.
python -B Tests/SmokeView.py DATA smoke-stops.csv open.p35 ./SmokePlume Yard.jpg
"""
import argparse
import csv
import json
from math import cos, sin, radians
from pathlib import Path
import subprocess
import sys

import bpy
from mathutils import Vector
import numpy as np

from preview import Reader, point, op


def particle_material(mask):
    """Маски M_Rain из make_materials.py. В Cycles нет экранного DepthFade."""
    mat = bpy.data.materials.new('M_Rain / ' + str(mask))
    mat.use_nodes = True
    graph = mat.node_tree
    graph.nodes.clear()
    node, link = graph.nodes.new, graph.links.new

    def attr(name, key):
        part = node('ShaderNodeAttribute')
        part.attribute_name = name
        return part.outputs[key]

    def calc(operation, *args):
        part = node('ShaderNodeMath')
        part.operation = operation
        for value, socket in zip(args, part.inputs):
            if isinstance(value, bpy.types.NodeSocket):
                link(value, socket)
            else:
                socket.default_value = value
        return part.outputs[0]

    xy = node('ShaderNodeSeparateXYZ')
    link(node('ShaderNodeTexCoord').outputs['UV'], xy.inputs[0])
    x, y = [calc('ABSOLUTE', calc('MULTIPLY_ADD', xy.outputs[i], 2., -1.)) for i in (0, 1)]

    def fade(signal, start):
        step = node('ShaderNodeMapRange')
        step.interpolation_type = 'SMOOTHSTEP'
        step.clamp = True
        link(signal, step.inputs['Value'])
        step.inputs['From Min'].default_value = start
        step.inputs['From Max'].default_value = 1.
        step.inputs['To Min'].default_value = 1.
        step.inputs['To Max'].default_value = 0.
        return step.outputs[0]

    if mask == 0:
        profile = calc('DIVIDE', x, calc('MAXIMUM', .05, calc('MULTIPLY_ADD', -.88, y, 1.)))
        shape = calc('MULTIPLY', fade(profile, .08), fade(y, .32))
    elif mask == 1:
        radius = calc('MULTIPLY_ADD', x, x, calc('MULTIPLY', y, y))
        shape = calc('POWER', calc('MAXIMUM', calc('SUBTRACT', 1., radius), 0.), 3.)
    else:
        raise ValueError('Unexpected plume mask')
    emission = node('ShaderNodeEmission')
    link(attr('Heat', 'Vector'), emission.inputs['Color'])
    mix = node('ShaderNodeMixShader')
    link(calc('MULTIPLY', attr('Coverage', 'Fac'), shape), mix.inputs[0])
    link(node('ShaderNodeBsdfTransparent').outputs[0], mix.inputs[1])
    link(emission.outputs[0], mix.inputs[2])
    link(mix.outputs[0], node('ShaderNodeOutputMaterial').inputs['Surface'])
    return mat


def plume(rows, anchor):
    """Вершины и цвет из C++. Один источник вместо освещения от полигонов."""
    mesh = bpy.data.meshes.new('Plume')
    vertices, faces, heat, opacity = [], [], [], []
    for i, row in enumerate(rows):
        if int(row['quad']) != i//4 or int(row['vertex']) != i%4:
            raise ValueError('Corrupt plume CSV')
        vertices.append(point([row[k+'_cm'] for k in 'xyz']))
        # Те же 8-битные линейные каналы, что в процедурной секции UE.
        rgb = np.array([row[k] for k in 'rgb'])
        # Тот же масштаб света в Cycles, что для точечного источника.
        heat.extend(np.rint(rgb*255.)/255.*row['energy']*.049)
        opacity.append(round(row['opacity']*255.)/255.)
        if i%4 == 3:
            faces.append((i-3, i-2, i-1, i))
    mesh.from_pydata(vertices, [], faces)
    for shape in (0, 1):
        mesh.materials.append(particle_material(shape))
    for i, face in enumerate(mesh.polygons):
        face.material_index = int(rows[4*i]['mask'])
    mesh.uv_layers.new(name='UV0').data.foreach_set('uv', [0., 0., 1., 0., 1., 1., 0., 1.]*len(faces))
    mesh.attributes.new('Heat', 'FLOAT_VECTOR', 'POINT').data.foreach_set('vector', heat)
    mesh.attributes.new('Coverage', 'FLOAT', 'POINT').data.foreach_set('value', opacity)
    mesh.update()
    sheet = op('Plume', mesh)
    yaw = rows[0]['yaw']
    sheet.location, sheet.rotation_euler.z = anchor, -yaw
    sheet.visible_diffuse = sheet.visible_glossy = sheet.visible_shadow = False

    lamp = bpy.data.lights.new('Window', 'POINT')
    lamp.shadow_soft_size = .24
    lamp.use_custom_distance, lamp.cutoff_distance = True, 6.1
    lamp.use_shadow = False
    lamp.color = (1., .208, .039)
    # Как для других контрольных рендеров проекта, Вт Cycles приближённые.
    lamp.energy = rows[0]['lumens']*.049
    light = op('Window', lamp)
    normal = Vector((cos(yaw), -sin(yaw), 0.))
    light.location = anchor+normal*.31+Vector((0., 0., -.08))


def render(args):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.render.threads_mode, scene.render.threads = 'FIXED', args.threads
    scene.render.resolution_x, scene.render.resolution_y = 960, 540
    scene.render.resolution_percentage = args.percent
    scene.render.image_settings.file_format = 'JPEG'
    scene.render.image_settings.color_mode = 'RGB'
    scene.render.image_settings.quality = 90
    scene.cycles.seed = 35
    scene.cycles.samples = args.samples
    scene.cycles.max_bounces = 4
    scene.cycles.transparent_max_bounces = 48
    scene.cycles.use_denoising = True
    scene.cycles.sample_clamp_indirect = 3.
    scene.view_settings.view_transform = 'AgX'
    scene.view_settings.look = 'AgX - Medium High Contrast'
    scene.world = bpy.data.worlds.new('Night')
    scene.world.color = (.087, .151, .257)

    with args.stops.open(encoding='utf8', newline='') as stream:
        stops = {row['id']: row for row in csv.DictReader(stream)}
    gate = stops['gate']
    eye = np.array(args.eye)*100.
    values = subprocess.check_output([str(args.export.resolve()), '--frame', str(args.seconds),
                                      *map(str, eye)], encoding='utf8')
    rows = [{k: float(v) for k, v in item.items()} for item in csv.DictReader(values.splitlines())]
    anchor = point([rows[0]['w'+k+'_cm'] for k in 'xyz'])
    stop = point([float(stops['smoke'][k+'_m'])*100 for k in 'xyz'])
    if (anchor-stop).length > .01:
        raise ValueError('Window is not on the checked route')
    reader = Reader(args.data)
    world = json.loads((args.data/'runtime/world.json').read_bytes())
    # Радиус и оси как в preview.py. Размещение по выгрузке движка.
    for tile in world['tiles']:
        at = point(tile['center'])
        if max(abs(at[i]-anchor[i]) for i in (0, 1)) > 175.:
            continue
        reader.place(tile['mesh'], at)
        reader.place(tile['deco'], at)
        for field in tile['foliage']:
            for x, y, z, angle, scale in field['instances']:
                pos = point((x, y, z))
                if (pos-anchor).length < 45.:
                    reader.place(field['mesh'], pos, -radians(angle), scale)
    reader.place(str(args.gate.resolve().with_suffix('')),
                 point([float(gate[k+'_m'])*100 for k in 'xyz']), -float(gate['yaw_rad']))
    plume(rows, anchor)
    scene.camera = op('Camera', bpy.data.cameras.new('Gate'))
    scene.camera.location = point(eye)
    scene.camera.data.clip_start = .02
    scene.camera.data.lens = args.lens
    scene.camera.data.sensor_fit = 'HORIZONTAL'
    aim = point(np.array(args.target)*100.)
    scene.camera.rotation_euler = (aim-scene.camera.location).to_track_quat('-Z', 'Y').to_euler()
    scene.render.filepath = str(args.out.resolve())
    bpy.ops.render.render(write_still=True)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for name in ('data', 'stops', 'gate', 'export', 'out'):
        cli.add_argument(name, type=Path)
    cli.add_argument('--eye', nargs=3, type=float, default=(218.21, 551.64, 1.53))
    cli.add_argument('--target', nargs=3, type=float, default=(215.65, 547.05, 2.32))
    cli.add_argument('--lens', type=float, default=23.5)
    cli.add_argument('--seconds', type=float, default=2.16)
    cli.add_argument('--samples', type=int, default=32)
    cli.add_argument('--threads', type=int, default=4)
    cli.add_argument('--percent', type=int, default=100)
    render(cli.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else sys.argv[1:]))
