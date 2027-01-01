"""Реакция водителя у вокзала. Студийная проверка P35H вне UE.
Из unreal/ с bpy 4.3, ImageMagick и DejaVu Sans
python Tests/StationDriver.py EXE DATA UTUG OUT --actor utug --samples 16
"""
import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import bpy
from mathutils import Matrix, Vector
from DuoPoseView import Source
from PortraitPreview import STUDIO, aim, hero_preview, obj

WIDTH, HEIGHT = 404, 448
ROWS = (('caught', 'Номер снят'), ('miss', 'Промах'))
SIDES = ('before', 'after')


def render(args, folder):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.render.resolution_percentage = 100
    scene.render.resolution_x, scene.render.resolution_y = WIDTH, HEIGHT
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

    hero = args.actor == 'hero'
    source = Source(args.data if hero else args.utug, args.actor)
    # Как в PassengerView, CAR1 включает очки Царёва. Смещение сиденья
    # уже есть в вершинах Torp, поэтому компенсируем перенос из hero_preview.
    shift = Vector((.24, -.36, -.245)) if hero else Vector()
    pose = folder/'pose.bin'
    for result, _ in ROWS:
        for side in SIDES:
            subprocess.run([args.exe.resolve(), args.data, args.utug, pose, args.actor,
                            result, side, str(args.tick)], check=True)
            with pose.open('rb') as stream:
                if stream.read(4) != (b'CAR1' if hero else b'WALK'):
                    raise ValueError('Unexpected driver stream')
            hero_preview.place(source, pose, shift, Matrix.Identity(3), (0., 0., 0., 0.), obj)
            pose.unlink()
            if scene.camera is None:
                # Только первый контрольный кадр задаёт ракурс и свет всей серии.
                bpy.context.view_layer.update()
                eyes = scene.objects['Eye']
                focus = sum(map(Vector, eyes.bound_box), Vector()) / 8 + Vector((-.04, 0., -.016))
                scene.camera = obj('Camera', bpy.data.cameras.new('Camera'))
                scene.camera.data.lens = 90
                scene.camera.data.sensor_fit = 'HORIZONTAL'
                aim(scene.camera, focus + Vector((.70, -.125, .018)), focus)
                for offset, power, tint, size in STUDIO:
                    lamp = obj('Softbox', bpy.data.lights.new('area', type='AREA'))
                    lamp.data.energy, lamp.data.color, lamp.data.size = power, tint, size
                    aim(lamp, focus + Vector(offset), focus)

            scene.render.filepath = str(folder/f'{result}-{side}.png')
            bpy.ops.render.render(write_still=True)
            for item in list(scene.objects):
                if item.type == 'MESH':
                    bpy.data.objects.remove(item, do_unlink=True)
            bpy.data.orphans_purge(do_recursive=True)


def comparison(args, folder):
    cmd = ['convert', '-background', '#101c28', '-font', 'DejaVu-Sans-Bold', '-pointsize', '22']
    clock = f'{args.tick/120:.3f}'.replace('.', ',')
    for result, title in ROWS:
        files = [f'{result}-{key}.png' for key in SIDES]
        cmd.extend(['(', *files, '+append', '+repage', '-gravity', 'north', '-splice', '0x50',
                    '-fill', '#101c28', '-draw', f'rectangle {WIDTH-2},50 {WIDTH+1},{HEIGHT+49}',
                    '-fill', '#ffcf95', '-annotate', '+0+12', f'{title}   /   +{clock} с',
                    '-fill', '#edf5fa', '-gravity', 'northwest', '-annotate', '+20+12', 'До',
                    '-gravity', 'northeast', '-annotate', '+20+12', 'После', ')'])
    actor = 'Царёв' if args.actor == 'hero' else 'Утюг'
    cmd.extend(['-append', '+repage', '-gravity', 'south', '-splice', '0x48',
                '-font', 'DejaVu-Sans', '-pointsize', '19', '-fill', '#c6d5e0', '-annotate', '+0+12',
                f'{actor} за рулём   /   P35H   /   Blender 4.3 Cycles вне UE',
                '-strip', '-sampling-factor', '4:2:0', '-quality', '90', '-define', 'jpeg:extent=104KB',
                args.out/f'StationDriver-{args.actor}.jpg'])
    subprocess.run(cmd, cwd=folder, check=True)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('exe', 'data', 'utug', 'out'):
        cli.add_argument(key, type=Path)
    cli.add_argument('--actor', choices=('utug', 'hero'), default='utug')
    cli.add_argument('--samples', type=int, default=16)
    cli.add_argument('--tick', type=int, default=44, help='Такт после действия при 120 Гц')
    options = cli.parse_args()
    options.out = options.out.resolve()
    options.out.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=options.out) as temp:
        render(options, Path(temp))
        comparison(options, Path(temp))
