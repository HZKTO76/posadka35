"""Silent paired rehearsal from the game's P35H rigs, WALK poses and unobstructed
camera offsets. From unreal/ after building Tests/ReunionPose.cpp with -O2:
python Tests/ReunionClip.py DATA OUT --pose ./pose [--utug UTUGDATA]
Needs bpy 4.3, ffmpeg with drawtext and DejaVu Sans. No UE or simulated audio.
"""
import argparse
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

import bpy
sys.path.insert(0, str(Path(__file__).resolve().parent))
from DuoPoseView import Source, studio

FPS = 16
W, H = 720, 302


def frame(args, t, pose, path):
    first = t < 3
    role = 'utug' if first else 'hero'
    witness = args.utug or args.data
    src = Source(witness if first else args.data, role)
    subprocess.run([str(args.pose.resolve()), str(args.data), str(witness), str(pose), '2',
                    str(int(first)), str(int(first)), str(t)], check=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s = bpy.context.scene
    s.render.engine = 'CYCLES'
    s.render.resolution_x, s.render.resolution_y = W, H
    s.render.resolution_percentage = 100
    s.render.threads_mode = 'FIXED'
    s.render.threads = args.threads
    s.render.image_settings.file_format = 'PNG'
    s.render.image_settings.color_mode = 'RGB'
    s.cycles.samples = args.samples
    s.cycles.seed = 35
    s.cycles.use_denoising = True
    studio.studio()
    # APosadkaWalker::MomentCamera, first clear flank, UE centimetres to Blender metres.
    u = (t if first else t-3)/3.
    k = u*u*(3.-2.*u)
    eye = (1.91-.22*k, (-1 if first else 1)*(.81-.28*k), 1.59-.06*k)
    studio.aim(s.camera, eye, (0., 0., 1.41))
    s.camera.data.angle = 1.1519173063162575  # 66 degrees
    studio.actor(src, pose, role)
    s.render.filepath = str(path.resolve())
    bpy.ops.render.render(write_still=True)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('data', type=Path)
    cli.add_argument('out', type=Path)
    cli.add_argument('--utug', type=Path)
    cli.add_argument('--pose', required=True, type=Path)
    cli.add_argument('--threads', type=int, default=4)
    cli.add_argument('--samples', type=int, default=6)
    cli.add_argument('--start', type=int, default=0)
    a = cli.parse_args()
    frames = a.out/'clip'
    frames.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=a.out) as tmp:
        for index in range(a.start, FPS*6):
            frame(a, index/FPS, Path(tmp)/'pose.bin', frames/f'{index:03d}.png')
    title = 'drawtext=font=DejaVu Sans:fontcolor=white:fontsize=16:x=(w-text_w)/2'
    layers = ['pad=720:406:0:39:color=0x101a24',
              title + ":y=10:text='Два ключа   /   Blender Cycles   /   Анимация C++   /   Вне UE'"]
    for (hero, words, when) in [('Утюг','Дотащил баян до ДК. До сих пор звон в ухе.','lt(t,3)'),
                                 ('Царёв','Ты же за нотами ходил.','gte(t,3)')]:
        layers.append(title+f":y=350:text='{hero}':enable='{when}':fontcolor=0x83ecd4")
        layers.append(title+f":y=373:text='{words}':enable='{when}':fontsize=20")
    subprocess.run(['ffmpeg','-y','-v','error','-framerate',str(FPS),'-i',str(frames/'%03d.png'),
                    '-an','-vf',','.join(layers),'-movflags','+faststart','-threads','3','-pix_fmt','yuv420p',
                    '-c:v','libx264','-crf','17',str(a.out/'Reunion.mp4')],check=True)
