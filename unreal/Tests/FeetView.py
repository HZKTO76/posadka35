"""Проверка шага Царёва в Blender 4.3 Cycles без UE.
Из unreal/ после сборки Tests/FeetClip.cpp:
Saved/FeetClip Content/PosadkaData Saved/steps.bin
python Tests/FeetView.py Content/PosadkaData Saved/steps.bin Saved/view
"""
import argparse
from pathlib import Path
import struct
import subprocess
import sys

import bpy
from mathutils import Vector
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools/unreal"))
from hero_preview import VERTEX, material


def add(name, data):
    obj = bpy.data.objects.new(name, data)
    bpy.context.scene.collection.objects.link(obj)
    return obj


def actors(source):
    with (source / 'runtime/hero.rig').open('rb') as stream:
        if struct.unpack('<4sII', stream.read(12)) != (b'P35H', 2, 7):
            raise ValueError('Ожидалась сетка P35H')
        stream.seek(24, 1)
        nv, ni, _ = struct.unpack('<III', stream.read(12))
        v = np.fromfile(stream, VERTEX, nv)
        ix = np.fromfile(stream, '<i4', ni)
    v['uv'][:, 1] = 1 - v['uv'][:, 1]
    ids = v['links'][:, :4]
    weights = v['links'][:, 4:].astype('f') / 255
    if ids.max() >= 25 or not np.allclose(weights.sum(axis=1), 1):
        raise ValueError('Некорректные веса')
    appearance = material(source, 'Body')
    layers = []
    for x in [-.875, .875]:
        mesh = bpy.data.meshes.new('Царёв')
        mesh.from_pydata(v['bind'][:, :3].tolist(), [], ix.reshape(-1, 3).tolist())
        mesh.polygons.foreach_set('use_smooth', np.ones(ni//3, dtype=bool))
        mesh.materials.append(appearance)
        mesh.uv_layers.new(name='UV0').data.foreach_set('uv', v['uv'][ix].ravel())
        tint = mesh.color_attributes.new("Tint", "FLOAT_COLOR", "POINT")
        tint.data.foreach_set('color', (v['rgba'].astype('f')/255).ravel())
        add('Царёв', mesh).location.x = x
        layers.append(mesh)

    def apply(pair):
        for mesh, sample in zip(layers, pair, strict=True):
            # Те же четыре веса и матрицы 3×4, что и в PosadkaRig::Skin.
            # Метры P35G (влево, вверх, вперёд) → метры Blender.
            bones = sample[1:].reshape(27, 3, 4)
            skin = np.einsum('ij,ijab->iab', weights, bones[ids])
            points = np.einsum('iab,ib->ia', skin[:, :, :3], v['bind'][:, :3]) + skin[:, :, 3]
            normals = np.einsum('iab,ib->ia', skin[:, :, :3], v['bind'][:, 3:6])
            normals /= np.maximum(np.linalg.norm(normals, axis=1, keepdims=True), 1e-8)
            mesh.vertices.foreach_set('co', points[:, [2, 0, 1]].ravel())
            mesh.normals_split_custom_set_from_vertices(normals[:, [2, 0, 1]])
            mesh.update()
    return apply


def studio(samples):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    render = scene.render
    render.engine = 'CYCLES'
    render.threads_mode, render.threads = 'FIXED', 4
    render.resolution_percentage = 100
    render.resolution_x, render.resolution_y = 640, 212
    render.image_settings.file_format = 'JPEG'
    render.image_settings.quality = 94
    render.use_persistent_data = True
    scene.cycles.samples = samples
    scene.cycles.max_bounces = 2
    scene.cycles.use_denoising = True
    scene.world = bpy.data.worlds.new('Павильон')
    scene.world.color = (.34, .42, .51)
    camera = add('Парная камера', bpy.data.cameras.new('Сбоку'))
    camera.location = (0, -4, 1.37)
    camera.rotation_euler = (Vector((0, 0, .465))-camera.location).to_track_quat('-Z', 'Y').to_euler()
    camera.data.type, camera.data.ortho_scale = 'ORTHO', 3.5
    scene.camera = camera
    for direction, power, tint in [((.29, -.66, 1), 4.3, (1., .89, .75)), ((-.19, .8, .63), 2.4, (.65, .81, 1.))]:
        sun = add('Свет', bpy.data.lights.new('Лампа', 'SUN'))
        sun.rotation_euler = Vector(direction).to_track_quat('Z', 'Y').to_euler()
        sun.data.energy, sun.data.angle, sun.data.color = power, .27, tint

    def form(title, rgb, strips):
        vertices, faces = [], []
        for a, b, c, d, bottom, top in strips:
            i = len(vertices)
            vertices.extend([(a, c, bottom), (b, c, bottom), (b, d, top), (a, d, top)])
            faces.append((i, i+1, i+2, i+3))
        mesh = bpy.data.meshes.new(title)
        mesh.from_pydata(vertices, [], faces)
        mat = bpy.data.materials.new(title)
        mat.diffuse_color = (*rgb, 1.)
        mesh.materials.append(mat)
        return add(title, mesh)

    form('Пол', (.22, .27, .31), [(-3, 3, -1.8, 1.5, 0, 0)])
    form('Стена', (.147, .196, .245), [(-3, 3, 1.45, 1.45, 0, 3)])
    marks = form('25 см', (.70, .78, .80), [(x/4-.006, x/4+.006, -.35, 1.45, .0001, .0001)
                                                for x in range(-9, 10)])
    tips = form('Метки', (.96, .46, .055), [(x/4-.017, x/4+.017, -.45, -.28, .0002, .0002)
                                               for x in range(-9, 10)])
    return scene, marks, tips


def main(args):
    steps = np.fromfile(args.steps, '<f4').reshape(72, 2, 325)
    if not np.isfinite(steps).all() or not np.allclose(steps[:, 0, 0], steps[:, 1, 0]):
        raise ValueError('Траектории для сравнения должны совпадать')
    out = args.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    scene, marks, tips = studio(args.samples)
    skin = actors(args.data)
    for i, frame in enumerate(steps):
        skin(frame)
        # Камера едет вместе с героями. В этой системе движется только линейка.
        marks.location.x = tips.location.x = -float(frame[0, 0] % .25)
        scene.render.filepath = str(out / f'feet{i:02}.jpg')
        bpy.ops.render.render(write_still=True)
    titles = [(12, 'До', '0xffcd83'), (332, 'После', '0x79e4b7'),
              (105, 'Царёв  ·  25 см', 'white'), (456, 'Blender 4.3  ·  вне UE', 'white')]
    filters = 'pad=640:240:0:28:color=0x101b25,drawbox=x=319:y=0:w=2:h=240:c=0x101b25:t=fill'
    for x, text, color in titles:
        filters += f",drawtext=font=DejaVu Sans:fontsize=15:fontcolor={color}:x={x}:y=6:text='{text}'"
    subprocess.run(['ffmpeg', '-hide_banner', '-loglevel', 'error', '-y', '-framerate', '18', '-i',
                    'feet%02d.jpg', '-frames:v', '72', '-vf', filters, '-c:v', 'libx264', '-pix_fmt',
                    'yuv420p', '-an', '-crf', '22', '-movflags', '+faststart', '-threads', '3', 'Feet.mp4'],
                   check=True, cwd=out)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('data', 'steps', 'out'):
        parser.add_argument(key, type=Path)
    parser.add_argument('--samples', type=int, default=4)
    main(parser.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else sys.argv[1:]))
