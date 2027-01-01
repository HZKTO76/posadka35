"""Подъём телефона и взгляд на водителя. Студийная проверка P35H вне UE.
Из unreal/ с bpy 4.3, ImageMagick и DejaVu Sans
python Tests/StationGesture.py EXE DATA UTUG phone.p35 OUT --before OLD_EXE [--video]
"""
import argparse
from math import isfinite, radians
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import bpy
from mathutils import Vector
from DuoPoseView import Source, studio
from RoofSlideView import Reader, point

# В системе кузова UE, см. Камеры и свет не следуют за телефоном или лицом.
SHOTS = (
    (34, (117., 136., 104.), (-19., 36., 101.), 74., 'Подъём телефона'),
    (264, (87., -82., 99.), (-18., 35., 100.), 69., 'Взгляд на водителя'),
)
WRIST = (90, (91., -80., 155.), (-18., 30., 102.), 66., 'Наведение')
WIDTH, HEIGHT = 590, 450


def draw(args, exe, side, tick, eye, target, lens, _, folder=None):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.render.resolution_percentage = 100
    scene.render.resolution_x, scene.render.resolution_y = (384, 294) if args.video else (WIDTH, HEIGHT)
    scene.render.threads_mode = 'FIXED'
    scene.render.threads = 3
    scene.render.image_settings.file_format = 'PNG'
    scene.render.image_settings.color_mode = 'RGB'
    scene.cycles.seed = 35
    scene.cycles.samples = args.samples
    scene.cycles.max_bounces = 4
    scene.cycles.use_denoising = True
    scene.view_settings.view_transform = 'AgX'
    scene.view_settings.look = 'AgX - Medium High Contrast'
    studio.studio()
    scene.objects['Backdrop'].hide_render = True
    scene.world.color = (.050, .075, .105)
    data = args.utug if args.actor == 'utug' else args.data
    with TemporaryDirectory(dir=args.out) as temp:
        stream = Path(temp)/'pose.bin'
        cmd = [exe.resolve(), args.data, args.utug, stream, args.actor, str(tick)]
        if args.wrist:
            cmd.append('station')
        raw = subprocess.check_output(cmd)
        x, y, z, pitch, yaw, roll = map(float, raw.split())
        if not all(map(isfinite, (x, y, z, pitch, yaw, roll))):
            raise ValueError('Nonfinite phone pose')
        studio.actor(Source(data, args.actor), stream, args.actor)
    phone = Reader(args.data).place(str(args.phone.resolve().with_suffix('')), point((x, y, z)))
    # Как в PassengerView. Перенос FRotator через отражение Y в базисе Blender.
    phone.rotation_euler = (radians(roll), -radians(pitch), -radians(yaw))

    focus = point(target)
    studio.aim(scene.camera, point(eye), focus)
    scene.camera.data.lens = lens
    lamps = [obj for obj in scene.objects if obj.type == 'LIGHT']
    for lamp, (offset, power, size, tint) in zip(lamps, (
            ((-.87, .74, 1.22), 43., .97, (1., .82, .68)),
            ((.83, -.11, 1.06), 13., .79, (.68, .84, 1.)),
            ((.42, .73, -.82), 32., .65, (.62, .79, 1.))), strict=True):
        lamp.data.energy, lamp.data.size, lamp.data.color = power, size, tint
        studio.aim(lamp, focus + scene.camera.rotation_euler.to_matrix() @ Vector(offset), focus)
    frame = (folder or args.out)/f'{args.actor}-{tick}-{side}.png'
    scene.render.filepath = str(frame)
    bpy.ops.render.render(write_still=True)
    return frame


def comparison(args, shots):
    cmd = ['convert', '-background', '#101c28', '-font', 'DejaVu-Sans-Bold', '-pointsize', '22']
    for tick, *_, title in shots:
        files = [f'{args.actor}-{tick}-{key}.png' for key in ('before', 'after')]
        clock = f'{tick/120:.2f}'.replace('.', ',')
        cmd.extend(['(', *files, '+append', '+repage', '-gravity', 'north', '-splice', '0x50',
                    '-fill', '#101c28', '-draw', f'rectangle {WIDTH-2},50 {WIDTH+1},{HEIGHT+49}',
                    '-fill', '#ffcf95', '-annotate', '+0+12', f'{title}   /   {clock} с',
                    '-fill', '#edf5fa', '-gravity', 'northwest', '-annotate', '+20+12', 'До',
                    '-gravity', 'northeast', '-annotate', '+20+12', 'После', ')'])
    actor = 'Царёв' if args.actor == 'hero' else 'Утюг'
    cmd.extend(['-append', '+repage', '-gravity', 'south', '-splice', '0x48',
                '-font', 'DejaVu-Sans', '-pointsize', '19', '-fill', '#c6d5e0', '-annotate', '+0+12',
                f'{actor}   /   P35H, P35G и Handset   /   Blender 4.3 Cycles вне UE',
                '-sampling-factor', '4:2:0', '-quality', '82', f'StationGesture-{args.actor}.jpg'])
    subprocess.run(cmd, cwd=args.out, check=True)


def video(args):
    # Обе пробы на 120 Гц с выводом каждого шестого кадра.
    shot = WRIST if args.wrist else SHOTS[1]
    ticks = range(0, 265, 6) if args.wrist else range(204, 349, 6)
    filters = (
        'tile=2x1:padding=4:color=0x101c28,pad=iw:ih+34:0:34:0x101c28,'
        "drawtext=font='DejaVu Sans':fontsize=18:fontcolor=white:x=14:y=9:text='До',"
        "drawtext=font='DejaVu Sans':fontsize=18:fontcolor=white:x=w-tw-14:y=9:text='После',"
        "drawtext=font='DejaVu Sans':fontsize=16:fontcolor=0xffcf95:x=(w-tw)/2:y=10:"
        "text='Blender 4.3 · вне UE'"
    )
    destination = args.out/f'StationGesture-{args.actor}.mp4'
    with TemporaryDirectory(dir=args.out) as frames:
        folder = Path(frames)
        cmd = ['ffmpeg', '-hide_banner', '-loglevel', 'error', '-f', 'image2pipe',
               '-framerate', '40', '-vcodec', 'png', '-i', 'pipe:0', '-vf', filters,
               '-an', '-r', '20', '-c:v', 'libx264', '-pix_fmt', 'yuv420p', '-threads', '2',
               '-crf', '23', '-preset', 'slow', '-movflags', '+faststart', folder/'preview.mp4']
        with subprocess.Popen(cmd, stdin=subprocess.PIPE) as proc:
            for tick in ticks:
                for exe, side in ((args.before, 'before'), (args.exe, 'after')):
                    frame = draw(args, exe, side, tick, *shot[1:], folder=folder)
                    proc.stdin.write(frame.read_bytes())
                    frame.unlink()
        if proc.returncode:
            raise subprocess.CalledProcessError(proc.returncode, cmd)
        (folder/'preview.mp4').replace(destination)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('exe', 'data', 'utug', 'phone', 'out'):
        cli.add_argument(key, type=Path)
    cli.add_argument('--before', type=Path)
    cli.add_argument('--actor', choices=('utug', 'hero'), default='utug')
    cli.add_argument('--samples', type=int)
    cli.add_argument('--wrist', action='store_true', help='Ракурс со стороны левого локтя у вокзала')
    cli.add_argument('--video', action='store_true', help='Только MP4 выбранного жеста, ffmpeg')
    options = cli.parse_args()
    options.out = options.out.resolve()
    options.out.mkdir(parents=True, exist_ok=True)
    options.samples = options.samples or (4 if options.video else 16)
    if options.video:
        if not options.before:
            cli.error('--video requires --before')
        video(options)
        raise SystemExit
    shots = (WRIST,) if options.wrist else SHOTS
    for shot in shots:
        if options.before:
            draw(options, options.before, 'before', *shot)
        draw(options, options.exe, 'after', *shot)
    if options.before:
        comparison(options, shots)
