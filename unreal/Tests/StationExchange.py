"""Вокзал. Две версии одного плана с пассажиром, водителем и телефоном.
Из unreal/ с bpy 4.3, ImageMagick, DejaVu Sans и ffmpeg для ролика
python Tests/StationExchange.py EXE DATA UTUG phone.p35 OUT --actor utug --tick 55 --samples 12
"""
import argparse
import json
from math import isfinite, radians
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import bpy
from mathutils import Matrix, Vector
from StationDriver import SIDES, STUDIO, aim, hero_preview, obj
from StationGesture import Reader, Source, point
from RoofSlideView import laminate

# В системе кузова UE, см. Точка над капотом чуть ближе к водителю
# оставляет глаза пассажира выше края поднятого аппарата.
EYE, TARGET, LENS = (162., -12., 116.), (-20., 0., 110.), 52.
STILL = (1008, 490)
MOVIE = (608, 296)
NAMES = {'hero': 'Царёв', 'utug': 'Утюг'}


def stage(args):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.render.resolution_percentage = 100
    scene.render.resolution_x, scene.render.resolution_y = MOVIE if args.video else STILL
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
    scene.world = bpy.data.worlds.new('Studio')
    scene.world.color = (.050, .075, .105)
    focus = point(TARGET)
    scene.camera = obj('Camera', bpy.data.cameras.new('Camera'))
    scene.camera.data.sensor_fit = 'HORIZONTAL'
    scene.camera.data.lens = LENS
    aim(scene.camera, point(EYE), focus)
    for offset, power, tint, size in STUDIO:
        lamp = obj('Softbox', bpy.data.lights.new('area', type='AREA'))
        lamp.data.energy, lamp.data.color, lamp.data.size = power, tint, size
        aim(lamp, focus + Vector(offset), focus)
    reader = Reader(args.data)
    if args.panels:
        info = json.loads((args.panels/'lineup.json').read_bytes())
        if info['variant'] != 3 or info['source'] != 3:
            raise ValueError('Expected the Torp from Coachwork variant 3')
        scene.cycles.transparent_max_bounces = 12
        car = args.panels.resolve()
        for index in range(15):
            reader.place(str(car/f'torp_{index}'), Vector())
        reader.place('saray_steering', point(info['steeringOffset']))
        laminate(reader.materials[2], reader.rows[2]['opacity'])
        for side, tint in ((1, (1., .77, .56)), (-1, (.60, .78, 1.))):
            lamp = obj('Fill', bpy.data.lights.new('Fill', type='AREA'))
            lamp.data.energy, lamp.data.size, lamp.data.color = 2.25, .34, tint
            aim(lamp, point((16., 15.*side, 124.)), point((-25., 36.*side, 114.)))
        lamp = obj('Cabin', bpy.data.lights.new('Cabin', type='AREA'))
        lamp.data.energy, lamp.data.size, lamp.data.color = 2.2, .30, (.94, .90, .77)
        aim(lamp, point((-3., 0., 129.)), point((-24., 0., 115.)))
    phone = reader.place(str(args.phone.resolve().with_suffix('')), Vector())
    return scene, phone


def person(args, pose, side, tick, role, name):
    # Первый аргумент роли в EXE всегда указывает пассажира, даже для drive.
    raw = subprocess.check_output([args.exe.resolve(), args.data, args.utug, pose,
                                   args.actor, args.result, side, str(tick), role])
    transform = tuple(map(float, raw.split()))
    if len(transform) != 6 or not all(map(isfinite, transform)):
        raise ValueError(f'Invalid phone pose at {side} {tick} {role}')
    glasses = role == 'drive' and name == 'hero'
    with pose.open('rb') as stream:
        if stream.read(4) != (b'CAR1' if glasses else b'WALK'):
            raise ValueError(f'Unexpected {role} stream for {name}')
    # Как в PassengerView, координаты уже включают посадку в 2114.
    # Компенсируем только старое смещение CAR1 в hero_preview.
    shift = Vector((.24, -.36, -.245)) if glasses else Vector()
    source = Source(args.data if name == 'hero' else args.utug, name)
    hero_preview.place(source, pose, shift, Matrix.Identity(3), (0., 0., 0., 0.),
                       lambda layer, mesh: obj(name+'_'+layer, mesh))
    pose.unlink()
    return transform


def render(args, folder, pipe=None):
    scene, phone = stage(args)
    fixed = set(scene.objects)
    pose = folder/'pose.bin'
    for tick in range(0, 169, 6) if args.video else (args.tick,):
        for side in SIDES:
            seat = person(args, pose, side, tick, 'seat', args.actor)
            drive = person(args, pose, side, tick, 'drive', args.driver)
            if seat != drive:
                raise ValueError(f'Phone poses disagree at {side} {tick}')
            x, y, z, pitch, yaw, roll = seat
            phone.location = point((x, y, z))
            phone.rotation_euler = (radians(roll), -radians(pitch), -radians(yaw))
            frame = folder/f'{side}.png'
            scene.render.filepath = str(frame)
            bpy.ops.render.render(write_still=True)
            if pipe is not None:
                pipe.write(frame.read_bytes())
                frame.unlink()
            for item in list(scene.objects):
                if item.type == 'MESH' and item not in fixed:
                    bpy.data.objects.remove(item, do_unlink=True)
            bpy.data.orphans_purge(do_recursive=True)


def comparison(args, folder):
    clock = f'{args.tick/120:.3f}'.replace('.', ',')
    headings = (('До', f'{args.title}   /   +{clock} с'),
                ('После', 'Blender 4.3 Cycles вне UE'))
    cmd = ['convert', '-background', '#101c28', '-pointsize', '22']
    for side, (label, description) in zip(SIDES, headings, strict=True):
        cmd.extend(['(', side+'.png', '+repage', '-gravity', 'north', '-splice', '0x50',
                    '-gravity', 'northwest', '-font', 'DejaVu-Sans-Bold', '-fill', '#ffcf95',
                    '-annotate', '+20+11', label, '-gravity', 'northeast',
                    '-font', 'DejaVu-Sans', '-fill', '#edf5fa', '-annotate', '+20+11', description, ')'])
    cmd.extend(['-append', '-strip', '-sampling-factor', '4:2:0', '-quality', '92',
                '-define', 'jpeg:extent=132KB', args.out/(args.stem+'.jpg')])
    subprocess.run(cmd, cwd=folder, check=True)


def video(args, folder):
    # Два входных изображения на один кадр при 20 кадрах/с.
    filters = (
        'tile=1x2:padding=36:color=0x101c28,pad=iw:ih+36:0:36:0x101c28,'
        "drawtext=font='DejaVu Sans':fontsize=18:fontcolor=0xffcf95:x=14:y=9:text='До',"
        "drawtext=font='DejaVu Sans':fontsize=17:fontcolor=white:x=w-tw-14:y=9:"
        f"text='{args.title}',"
        "drawtext=font='DejaVu Sans':fontsize=18:fontcolor=0xffcf95:x=14:y=h/2+9:text='После',"
        "drawtext=font='DejaVu Sans':fontsize=17:fontcolor=white:x=w-tw-14:y=h/2+9:"
        "text='Blender 4.3 Cycles вне UE'"
    )
    preview = folder/'preview.mp4'
    cmd = ['ffmpeg', '-hide_banner', '-loglevel', 'error', '-f', 'image2pipe',
           '-framerate', '40', '-vcodec', 'png', '-i', 'pipe:0', '-vf', filters,
           '-an', '-r', '20', '-c:v', 'libx264', '-pix_fmt', 'yuv420p', '-threads', '2',
           '-crf', '23', '-preset', 'slow', '-movflags', '+faststart', preview]
    with subprocess.Popen(cmd, stdin=subprocess.PIPE) as proc:
        render(args, folder, proc.stdin)
    if proc.returncode:
        raise subprocess.CalledProcessError(proc.returncode, cmd)
    preview.replace(args.out/(args.stem+'.mp4'))


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('exe', 'data', 'utug', 'phone', 'out'):
        cli.add_argument(key, type=Path)
    cli.add_argument('--panels', type=Path, help='Панели салона ВАЗ-2114 из Coachwork/3')
    cli.add_argument('--actor', choices=NAMES, default='utug', help='Пассажир с телефоном')
    cli.add_argument('--tick', type=int, default=55, help='Такт после спуска при 120 Гц')
    cli.add_argument('--samples', type=int)
    cli.add_argument('--miss', action='store_true', help='Промах при съёмке номера')
    cli.add_argument('--video', action='store_true', help='Только MP4, такты 0–168')
    options = cli.parse_args()
    options.samples = options.samples or (4 if options.video else 12)
    options.driver = 'hero' if options.actor == 'utug' else 'utug'
    options.result = 'miss' if options.miss else 'caught'
    outcome = 'Промах' if options.miss else 'Номер снят'
    options.title = f'{outcome}   /   {NAMES[options.actor]} снимает, {NAMES[options.driver]} за рулём'
    options.stem = f'StationExchange-{options.actor}-{options.result}'
    options.out = options.out.resolve()
    options.out.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=options.out) as temp:
        if options.video:
            video(options, Path(temp))
        else:
            render(options, Path(temp))
            comparison(options, Path(temp))
