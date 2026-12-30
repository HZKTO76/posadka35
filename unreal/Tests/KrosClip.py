"""Silent diagnostic of the 12 s kros scene. From unreal/ after Tests/Carry.sh
g++ -std=c++20 -O2 Tests/KrosClip.cpp -o Saved/krosclip
python Tests/KrosClip.py Saved/Carry.XXXXXXXX/Data Saved/krosclip Saved/movie
Needs bpy 4.3, ffmpeg with libass/libx264, ffprobe and DejaVu Sans.
Only the actor poses, camera and text come from game code. Backdrop and
lighting belong to the test studio. key_s in the CSV marks the 120 Hz input
on the first video frame with a successful outcome.
"""
import argparse
import csv
import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
import time

import bpy

sys.path.insert(0, str(Path(__file__).resolve().parent))
import CarryWalkClip as walk

studio = walk.studio
WIDTH, HEIGHT = 688, 288


def render(args):
    start = time.monotonic()
    out = args.out.resolve()
    out.mkdir(exist_ok=True, parents=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.render.use_persistent_data = True
    scene.render.threads_mode = 'FIXED'
    scene.render.threads = 4
    scene.render.resolution_x, scene.render.resolution_y = WIDTH, HEIGHT
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = 'PNG'
    scene.render.image_settings.color_mode = 'RGB'
    scene.cycles.samples = args.samples
    scene.cycles.seed = 151
    scene.cycles.max_bounces = 3
    scene.cycles.use_denoising = True
    scene.cycles.denoising_prefilter = 'FAST'
    scene.cycles.denoising_quality = 'BALANCED'
    studio.studio()
    # Align the studio sweep with the central azimuth of WalkingCamera.
    # Its side edge would otherwise enter the frame during the wide shot.
    bpy.data.objects['Backdrop'].rotation_euler.z = -.58
    command = ['ffmpeg','-hide_banner','-loglevel','error','-y','-f','image2pipe','-framerate',
               str(args.fps),'-vcodec','png','-i','pipe:0','-an','-c:v','libx264','-threads','1',
               '-preset','veryfast','-crf','12','-pix_fmt','yuv420p',str(out/'stage.mp4')]
    with TemporaryDirectory(dir=out) as tmp, (out/'Kros.csv').open('w',encoding='utf-8',newline='') as csvfile:
        folder = Path(tmp)
        path = folder/'frame.png'
        scene.render.filepath = str(path)
        sizes = {}
        with subprocess.Popen([str(args.solver.resolve()),str(args.data.resolve()/'runtime'),tmp,str(args.fps)],
                              stdin=subprocess.PIPE,stdout=subprocess.PIPE,encoding='utf-8') as actors, \
             subprocess.Popen(command,stdin=subprocess.PIPE) as film:
            header = actors.stdout.readline()
            csvfile.write(header)
            fields = next(csv.reader([header]))
            for i in range(12*args.fps):
                actors.stdin.write('next\n')
                actors.stdin.flush()
                line = actors.stdout.readline()
                row = next(csv.DictReader([line],fieldnames=fields))
                if int(row['frame'])!=i or abs(float(row['time_s'])-i/args.fps)>1.e-6:
                    raise ValueError('invalid solver clock')
                csvfile.write(line)
                csvfile.flush()
                for name in studio.ACTORS:
                    src = folder/(name+'.bin')
                    if not i:
                        root = folder/name
                        (root/'runtime').mkdir(parents=True)
                        (root/'hero').mkdir()
                        studio._stage(args.data/'runtime'/(name+'.rig'),root/'runtime/hero.rig')
                        for atlas in studio.ASSETS:
                            studio._stage(args.data/name/(atlas+'.png'),root/'hero'/(atlas+'.png'))
                        studio.actor(root,src,name)
                        sizes[name] = src.stat().st_size
                    else:
                        walk.update_pose(name,src,sizes[name])
                def vector(key):
                    return tuple(float(row[f'{key}_{axis}_cm'])*sign*.01 for axis,sign in zip('xyz',(1,-1,1)))
                studio.aim(scene.camera,vector('eye'),vector('aim'))
                scene.camera.data.lens = float(row['lens_mm'])
                bpy.ops.render.render(write_still=True)
                film.stdin.write(path.read_bytes())
                print(f'KROS_FRAME {i+1} elapsed {time.monotonic()-start:.2f}s',flush=True)
            actors.stdin.close()
            film.stdin.close()
            if actors.wait() or film.wait():
                raise RuntimeError('solver or video encoding failed')


def caption(args):
    """Frame-aligned review strips outside the native 2.39:1 shot."""
    out = args.out.resolve()
    with (out/'Kros.csv').open(encoding='utf-8', newline='') as src:
        rows = list(csv.DictReader(src))
    if len(rows) != 12*args.fps or rows[-1]['outcome'] != 'success' or \
            [float(r['key_s']) for r in rows if r['key_s']] != [1.6]:
        raise ValueError('incomplete or unexpected take')

    for i, row in enumerate(rows):
        if int(row['frame']) != i or abs(float(row['time_s']) - i/args.fps) > 1.e-6:
            raise ValueError('discontinuous solver time')
        if (row['outcome'] == 'success') != (i/args.fps > 1.6):
            raise ValueError('unexpected signal timing')

    def clock(i):
        n = 100*i//args.fps
        return f'0:00:{n//100:02d}.{n%100:02d}'

    events = ["""[Script Info]
ScriptType: v4.00+
PlayResX: 688
PlayResY: 394
WrapStyle: 2
ScaledBorderAndShadow: yes

[V4+ Styles]
Format: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding
Style: Main,DejaVu Sans,21,&H00FFFFFF,&H00FFFFFF,&H00000000,&H00000000,0,0,0,0,100,100,0,0,1,0,0,5,0,0,0,1

[Events]
Format: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text"""]

    def event(start, end, style, text):
        events.append(f'Dialogue: 0,{clock(start)},{clock(end)},Main,,0,0,0,,{{{style}}}{text}')

    event(0, len(rows), r'\an4\pos(14,20)\fs18\b1', 'У ЗАГСа   /   Утюг и Каспер')
    event(0, len(rows), r'\an6\pos(674,20)\fs16\c&HDECCBE&',
          f'Blender {bpy.app.version[0]}.{bpy.app.version[1]} Cycles   /   Вне UE')
    for key in ('line', 'prompt'):
        start = 0
        for end in range(1, len(rows)+1):
            text = rows[start][key]
            if end < len(rows) and text == rows[end][key]:
                continue
            style = r'\an5\pos(344,348)\fs21'
            if key == 'prompt':
                color = 'ACED95' if rows[start]['outcome']=='success' else \
                    '6ACEFF' if text.startswith('E ') else 'DECCBE'
                style = r'\an5\pos(344,376)\fs17\c&H'+color+'&'
            event(start, end, style, text)
            start = end
    (out/'Kros.ass').write_text('\n'.join(events)+'\n', encoding='utf-8')
    subprocess.run(['ffmpeg','-hide_banner','-loglevel','error','-y','-i','stage.mp4','-an',
                    '-vf','pad=688:394:0:40:color=0x0f1822,ass=Kros.ass',
                    '-c:v','libx264','-threads','2','-preset','medium','-crf','15',
                    '-pix_fmt','yuv420p','-movflags','+faststart','Kros.mp4'],cwd=out,check=True)
    # Check the file itself. Audio or dropped frames would invalidate the trace.
    streams = json.loads(subprocess.check_output([
        'ffprobe', '-v', 'error', '-of', 'json', '-show_entries',
        'stream=codec_type,width,height,nb_frames,duration', str(out/'Kros.mp4')
    ]))['streams']
    if (len(streams) != 1 or streams[0]['codec_type'] != 'video'
            or streams[0]['width'] != WIDTH or streams[0]['height'] != HEIGHT+106
            or int(streams[0]['nb_frames']) != len(rows) or float(streams[0]['duration']) != 12):
        raise ValueError('invalid review clip')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('data','solver','out'):
        cli.add_argument(key,type=Path)
    cli.add_argument('--samples', type=int, default=4)
    cli.add_argument('--fps', type=int, choices=(10, 12, 15, 20, 24, 30), default=12)
    cli.add_argument('--encode-only', action='store_true')
    args = cli.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else sys.argv[1:])
    if not args.encode_only:
        render(args)
    caption(args)
