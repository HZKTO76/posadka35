"""№93. Опорная нога Утюга до и после. Две сборки C++ с одной разметкой и камерой."""
import argparse
from math import pi, radians
from pathlib import Path
import subprocess

import bpy
from mathutils import Vector
import numpy as np

from DuoPoseView import Source
from FeetView import actors, studio


def main(args):
    out = args.out.resolve()
    (out/'images').mkdir(exist_ok=True)
    scene, marks, tips = studio(args.samples)
    scene.render.resolution_x, scene.render.resolution_y = 352, 202
    scene.camera.location = (0., -3., .75)
    scene.camera.rotation_euler = (Vector((0, 0, .12))-scene.camera.location).to_track_quat('-Z', 'Y').to_euler()
    scene.camera.data.ortho_scale = .55
    marks.scale.x, tips.scale.x = .20, .20
    tips.location.y = .17
    source = Source(args.data, 'utug')
    actors(source)
    bodies = [x for x in scene.objects if x.name.startswith('Царёв')]
    assert len(bodies) == 2
    bodies[1].hide_render = True
    actor = bodies[0]
    mesh = actor.data
    from hero_preview import VERTEX
    with (source/'runtime/hero.rig').open('rb') as f:
        f.seek(48)
        bind = np.fromfile(f, VERTEX, len(mesh.vertices))['bind']
    for version in ('before', 'after'):
        with (out/(version+'.bin')).open('rb') as f:
            skin = np.fromfile(f, 'u1', len(bind)*8).reshape(-1, 8)
            ids, weights = skin[:, :4], skin[:, 4:].astype('f')/255
            poses = np.fromfile(f, '<f4').reshape(72, 328)
            assert ids.max() < 25 and np.allclose(weights.sum(axis=1), 1.)
        if version == 'before':
            reference = poses[:, :4]
        else:
            assert np.allclose(reference, poses[:, :4], atol=1e-4)
        for tick in args.ticks or range(72):
            x, y, z, yaw = poses[tick, :4]
            bones = poses[tick, 4:].reshape(27, 3, 4)
            # Индексы и веса читаются из той же сборки, которая записала позу.
            mat = np.einsum('ij,ijab->iab', weights, bones[ids])
            p = np.einsum('iab,ib->ia', mat[:, :, :3], bind[:, :3]) + mat[:, :, 3]
            n = np.einsum('iab,ib->ia', mat[:, :, :3], bind[:, 3:6])
            n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-8)
            mesh.vertices.foreach_set('co', p[:, [2, 0, 1]].ravel())
            mesh.normals_split_custom_set_from_vertices(n[:, [2, 0, 1]])
            mesh.update()
            actor.location = (.05-.01*x, .60+.01*y, .01*z)
            actor.rotation_euler.z = pi-radians(yaw)
            scene.render.filepath = str(out/'images'/f'{version}{tick:02}.jpg')
            bpy.ops.render.render(write_still=True)
    if args.ticks:
        return
    labels = [(12, 'До', '0xffcd83'), (364, 'После', '0x79e4b7'), (111, 'Утюг  ·  5 см', 'white'),
              (463, 'Blender 4.3  ·  вне UE', 'white')]
    filters = ('[0:v][1:v]hstack,pad=704:262:0:30:color=0x101b25,'
               'drawbox=x=351:y=0:w=2:h=232:c=0x101b25:t=fill,'
               "drawtext=font=DejaVu Sans:fontsize=14:fontcolor=white:x=(w-tw)/2:y=h-21:text='№93    /    Опорный шаг    ·    замедлено в 5 раз'")
    for x, label, color in labels:
        filters += f",drawtext=font=DejaVu Sans:fontsize=15:fontcolor={color}:x={x}:y=7:text='{label}'"
    subprocess.run(['ffmpeg', '-loglevel', 'error', '-y', '-framerate', '24', '-i', 'images/before%02d.jpg',
                    '-framerate', '24', '-i', 'images/after%02d.jpg', '-filter_complex', filters,
                    '-frames:v', '72', '-c:v', 'libx264', '-pix_fmt', 'yuv420p', '-an', '-crf', '24',
                    '-preset', 'slow', '-movflags', '+faststart', '-threads', '3', 'Footroll.mp4'], check=True, cwd=out)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('data', type=Path)
    parser.add_argument('out', type=Path)
    parser.add_argument('--samples', type=int, default=5)
    parser.add_argument('--ticks', type=int, nargs='*')
    main(parser.parse_args())
