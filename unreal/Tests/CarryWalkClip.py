"""Render the 24 Hz C++ WALK samples in Blender 4.3 and mux a silent MP4.
From unreal/ with bpy and ffmpeg (libx264, drawtext, DejaVu Sans) on PATH:
python Tests/CarryWalkClip.py Data Frames Clip Walk.mp4
"""
import argparse
import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

import bpy
import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
import CarryView as studio
from CarryWalkView import WALK

FPS = 24
COUNT = 108
SIZE = 544


def update_pose(name, path, expected_size):
    # Topology and UVs are invariant. Refresh all C++ positions and split
    # normals, omitting the driving glasses just like hero_preview.place.
    with path.open('rb') as stream:
        if path.stat().st_size != expected_size or stream.read(4) != b'WALK':
            raise ValueError('Unexpected WALK file '+str(path))
        for layer in studio.hero_preview.LAYERS:
            if layer == 'Glasses':
                continue
            mesh = bpy.data.objects[name+'_'+layer].data
            v = np.fromfile(stream, '<f4', len(mesh.vertices)*6).reshape(-1, 6)
            if not np.all(np.isfinite(v)):
                raise ValueError('Invalid C++ vertex in '+str(path))
            mesh.vertices.foreach_set('co', (v[:, :3]*studio.hero_preview.AXIS*.01).ravel())
            mesh.update()
            mesh.normals_split_custom_set_from_vertices(v[:, 3:]*studio.hero_preview.AXIS)


def render(data, frames, out, samples):
    out.mkdir(parents=True, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.render.use_persistent_data = True
    scene.render.resolution_x = scene.render.resolution_y = SIZE
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = 'PNG'
    scene.render.image_settings.color_mode = 'RGB'
    scene.cycles.samples = samples
    scene.cycles.seed = 151
    scene.cycles.use_denoising = True
    scene.cycles.denoising_prefilter = 'FAST'
    scene.cycles.denoising_quality = 'BALANCED'
    studio.studio()
    studio.aim(scene.camera, *WALK[:2])
    scene.camera.data.lens = WALK[2]
    record = dict(blender=bpy.app.version_string, camera=WALK[:3], size=SIZE, fps=FPS,
                  samples=samples, engine='CYCLES', frames={}, rigs={}, maps={})
    with TemporaryDirectory(dir=out) as tmp:
        sizes = {}
        for name in studio.ACTORS:
            root = Path(tmp)/name
            (root/'runtime').mkdir(parents=True)
            (root/'hero').mkdir()
            rig = data/'runtime'/(name+'.rig')
            studio._stage(rig, root/'runtime/hero.rig')
            record['rigs'][name] = studio.digest(rig)
            for atlas in studio.ASSETS:
                path = data/name/(atlas+'.png')
                studio._stage(path, root/'hero'/path.name)
                record['maps'][name+'/'+path.name] = studio.digest(path)
            first = frames/f'000-{name}.bin'
            studio.actor(root, first, name)
            sizes[name] = first.stat().st_size
        # 108 display intervals in [0, 4.5). Keep the exact t=4.5 closing
        # sample as an extra PNG to check the landing without adding a frame.
        for i in range(COUNT+1):
            path = out/f'{i:03d}.png'
            frame = dict(t=i/FPS, poses={})
            for name in studio.ACTORS:
                src = frames/f'{i:03d}-{name}.bin'
                if i:
                    update_pose(name, src, sizes[name])
                frame['poses'][name] = studio.digest(src)
            frame['bounds_uv'] = studio.frame_bounds(scene, 'walk')
            scene.render.filepath = str(path.resolve())
            bpy.ops.render.render(write_still=True)
            frame['sha256'] = studio.digest(path)
            record['frames'][path.name] = frame
    (out/'clip.json').write_text(json.dumps(record, indent=2)+'\n')


def encode(out, movie):
    vf = ("pad=iw:ih+46:0:0:color=0x111921,"
          "drawtext=font='DejaVu Sans':fontsize=17:fontcolor=0xe0ebf3:"
          "text='Blender 4.3 Cycles   /   P35H и C++   /   Вне UE':"
          "x=(w-text_w)/2:y=h-23-text_h/2")
    subprocess.run(['ffmpeg', '-hide_banner', '-loglevel', 'error', '-y', '-framerate', str(FPS),
                    '-i', str(out/'%03d.png'), '-frames:v', str(COUNT), '-an', '-vf', vf,
                    '-c:v', 'libx264', '-crf', '15', '-pix_fmt', 'yuv420p',
                    '-movflags', '+faststart', str(movie)], check=True)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('data', 'frames', 'out', 'movie'):
        cli.add_argument(key, type=Path)
    cli.add_argument('--samples', type=int, default=3)
    args = cli.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else sys.argv[1:])
    render(args.data, args.frames, args.out, args.samples)
    encode(args.out, args.movie)
