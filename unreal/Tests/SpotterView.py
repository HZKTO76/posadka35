"""Blender 4.3 Cycles inspection. Run in unreal/ using bpy 4.3 and FFmpeg.
c++ -O2 -std=c++20 Tests/SpotterFrame.cpp -o /tmp/SpotterFrame
python -B Tests/SpotterView.py DATA UTUG WEAR OUT --export /tmp/SpotterFrame
One identical studio camera, real P35H actors and P35W outfits, no UE rendering.
"""
import argparse
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

import bpy

sys.path.insert(0, str(Path(__file__).resolve().parent))
from FirstView import Outfit, studio

WIDTH, HEIGHT = 990, 572
LABELS = (('idle', 'До   ·   В покое'), ('left', '←  Левее'), ('right', 'Правее  →'), ('brake', 'Стоп'))


def capture(args, role, key):
    folder = args.frames
    subprocess.run([args.export.resolve(), args.data, args.utug, args.wear, folder, role, key], check=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.render.resolution_x, scene.render.resolution_y = WIDTH, HEIGHT
    scene.render.resolution_percentage = 100
    scene.render.threads_mode = 'FIXED'
    scene.render.threads = args.threads
    scene.render.image_settings.file_format = 'PNG'
    scene.render.image_settings.color_mode = 'RGB'
    scene.cycles.seed = 35
    scene.cycles.samples, scene.cycles.max_bounces = args.samples, 4
    scene.cycles.use_denoising = not args.no_denoise
    scene.view_settings.view_transform = 'AgX'
    scene.view_settings.look = 'AgX - Medium High Contrast'
    studio.studio()
    studio.aim(scene.camera, (4.68, 0., 1.46), (.08, 0., 1.245))
    scene.camera.data.lens = 75
    studio.actor(Outfit(args, role), folder/'actor.bin', role)
    scene.render.filepath = str(folder/(key+'.png'))
    bpy.ops.render.render(write_still=True)


def sheet(args, role):
    # Keep native pixels. Four shots share an unbroken camera axis facing the driver.
    cmd = ['ffmpeg', '-hide_banner', '-loglevel', 'error', '-filter_complex_threads', '1', '-y']
    for key, _ in LABELS:
        cmd.extend(['-i', key+'.png'])
    filters = ['[0:v][1:v]hstack=inputs=2[top]', '[2:v][3:v]hstack=inputs=2[base]',
               '[top][base]vstack=inputs=2,pad=iw:ih+114:0:64:color=0x10191f',
               f'drawbox=x={WIDTH-2}:y=64:w=4:h={2*HEIGHT}:color=0x10191f:t=fill',
               f'drawbox=x=0:y={64+HEIGHT-2}:w=iw:h=4:color=0x10191f:t=fill']

    def title(text, x, y, size, color='white', bold=False):
        font = 'DejaVuSans-Bold' if bold else 'DejaVuSans'
        filters.append(f"drawtext=fontfile={args.font}/{font}.ttf:fontsize={size}:fontcolor={color}:"
                       f"x={x}:y={y}:text='{text}'")

    name = 'Царёв' if role == 'hero' else 'Утюг'
    title(name+'    /    Два пальца', 26, 15, 32, bold=True)
    title('ПОСАДКА 35     /     МИССИЯ 10', 'w-tw-26', 21, 22, '0x9dc5cd', True)
    for index, (_, label) in enumerate(LABELS):
        x, y = index % 2 * WIDTH + 24, index // 2 * HEIGHT + 84
        title(label, x, y, 34, '0xfffefa', True)
    title('Blender 4.3 Cycles     /     Сетки P35H и одежда P35W     /     Студийный свет     /     Одна камера     /     1,00 с     /     Вне UE',
          26, 64+2*HEIGHT+13, 22, '0xb9ced6')
    graph = ';'.join(filters[:2])+';'+','.join(filters[2:])
    output = args.out.resolve()/('Tsarev.jpg' if role == 'hero' else 'Utug.jpg')
    for quality in (2, 3, 4, 5):
        subprocess.run(cmd+['-filter_complex', graph, '-frames:v', '1', '-q:v', str(quality),
                            '-threads', '1', '-pix_fmt', 'yuvj444p', str(output)], cwd=args.frames, check=True)
        if output.stat().st_size <= 220000:
            break


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ('data', 'utug', 'wear', 'out'):
        parser.add_argument(arg, type=Path)
    parser.add_argument('--export', type=Path, required=True)
    parser.add_argument('--samples', type=int, default=14)
    parser.add_argument('--threads', type=int, default=4)
    parser.add_argument('--no-denoise', action='store_true')
    parser.add_argument('--role', choices=['hero', 'utug', 'both'], default='both')
    parser.add_argument('--font', type=Path, default=Path('/usr/share/fonts/truetype/dejavu'))
    options = parser.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else sys.argv[1:])
    options.out.mkdir(exist_ok=True, parents=True)
    for actor in ('hero', 'utug') if options.role == 'both' else [options.role]:
        with TemporaryDirectory(dir=options.out) as work:
            options.frames = Path(work).resolve()
            for shot, _ in LABELS:
                capture(options, actor, shot)
            sheet(options, actor)
