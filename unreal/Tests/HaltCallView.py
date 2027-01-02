"""№79. Из unreal/ c bpy 4.3 и ImageMagick.
c++ -std=c++20 -Os -ISource/Posadka35 Tests/HaltCallView.cpp -o HaltCallView
python -B Tests/HaltCallView.py ./HaltCallView DATA UTUG HaltCall.jpg
"""
import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import bpy
from mathutils import Matrix, Vector
from DuoPoseView import Source
from PortraitPreview import STUDIO, aim, hero_preview, obj


def render(args, folder):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.render.resolution_x, scene.render.resolution_y = 328, 336
    scene.render.resolution_percentage = 100
    scene.render.threads_mode, scene.render.threads = 'FIXED', 3
    scene.render.image_settings.file_format = 'JPEG'
    scene.render.image_settings.quality = 96
    scene.render.image_settings.color_mode = 'RGB'
    scene.cycles.seed, scene.cycles.samples = 35, args.samples
    scene.cycles.max_bounces = 3
    scene.cycles.use_denoising = True
    scene.view_settings.look = 'AgX - Medium High Contrast'
    scene.world = bpy.data.worlds.new('Студия')
    scene.world.color = (.057, .087, .122)

    for actor in ('hero', 'utug'):
        hero = actor == 'hero'
        source = Source(args.data if hero else args.utug, actor)
        shift = Vector((.24, -.36, -.245)) if hero else Vector()
        for col, (key, tick) in enumerate((('before', 57), ('after', 57), ('after', 172))):
            pose = folder/'pose.bin'
            subprocess.run([args.exe.resolve(), args.data, args.utug, pose, actor, key, str(tick)], check=True)
            hero_preview.place(source, pose, shift, Matrix.Identity(3), (0., 0., 0., 0.), obj)
            pose.unlink()
            if scene.camera is None:
                # Положение камеры и света из первого кадра сохраняем для обоих.
                bpy.context.view_layer.update()
                eyes = scene.objects['Eye']
                focus = sum(map(Vector, eyes.bound_box), Vector())/8 + Vector((-.04, 0., -.022))
                scene.camera = obj('Камера', bpy.data.cameras.new('Камера'))
                scene.camera.data.lens = 90.
                scene.camera.data.sensor_fit = 'HORIZONTAL'
                aim(scene.camera, focus + Vector((.79, .11, .025)), focus)
                for offset, watts, tint, size in STUDIO:
                    light = obj('Софтбокс', bpy.data.lights.new('Свет', type='AREA'))
                    light.data.energy, light.data.color, light.data.size = watts, tint, size
                    aim(light, focus + Vector(offset), focus)
            scene.render.filepath = str(folder/f'{actor}{col}.jpg')
            bpy.ops.render.render(write_still=True)
            for item in list(scene.objects):
                if item.type == 'MESH':
                    bpy.data.objects.remove(item, do_unlink=True)


def sheet(folder, out):
    cmd = ['convert', '-background', '#101c28', '-font', 'DejaVu-Sans-Bold', '-pointsize', '17']
    for actor, name in (('hero', 'Царёв'), ('utug', 'Утюг')):
        cmd += ['(', *(f'{actor}{i}.jpg' for i in range(3)), '+append', '+repage',
                '-gravity', 'north', '-splice', '0x42', '-gravity', 'northwest']
        for i, (title, color) in enumerate(((name+'    /    до', '#ffc589'),
                                            ('Гудок    /    0,48 с', '#78e1c5'),
                                            ('Ответ    /    1,43 с', '#78e1c5'))):
            cmd += ['-fill', color, '-annotate', f'+{16+328*i}+10', title]
        cmd += [')']
    cmd += ['-append', '+repage', '-gravity', 'south', '-splice', '0x42', '-font', 'DejaVu-Sans',
            '-fill', '#c2d7e5', '-annotate', '+0+10',
            '№79    /    Громкая связь      •      P35H, посадка за рулём      •      Blender Cycles вне UE',
            '-quality', '87', out.resolve()]
    subprocess.run(cmd, cwd=folder, check=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    for key in ('exe', 'data', 'utug', 'out'):
        parser.add_argument(key, type=Path)
    parser.add_argument('--samples', type=int, default=9)
    opts = parser.parse_args()
    with TemporaryDirectory() as tmp:
        render(opts, Path(tmp))
        sheet(Path(tmp), opts.out)
