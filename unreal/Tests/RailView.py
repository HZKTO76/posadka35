"""№93. Хват Царёва перед прыжком, одинаковая контрольная камера в Blender 4.3.

Из unreal/ с ../tools/unreal:Content/Python:Tests в PYTHONPATH
python Tests/RailView.py Content/PosadkaData UtugData Saved/Rail Old/WaveExport New/WaveExport
"""
import argparse
from pathlib import Path
import subprocess

import bpy
from mathutils import Matrix
from WaveView import LAYERS, Source, op, point, render, studio, transform


# Исход 7, ритм задан. 473/120 с — ближайший отсчёт к отрыву минус 0,4 с.
TICK = 473
WIDTH, HEIGHT = 736, 492


def shot(args, exporter, stem):
    def export(tick):
        return subprocess.check_output([exporter, args.data, args.utug, args.out,
                                        '7', str(tick), '1'], text=True)

    export(-1)
    rows = [list(map(float, row.split())) for row in export(TICK).splitlines()]
    # Первые три P35M — мост и его окружение. Диск и всплески за пределами кадра.
    parts = render(args.data, None, [args.out / f'part{i}.p35' for i in range(3)],
                   eye=(84, 240, 133), target=(119, 195, 118), lens=72,
                   samples=args.samples, threads=3)
    for obj, row in zip(parts, rows[1:4], strict=True):
        obj.hide_render = not row[6]
        obj.matrix_world = transform(row) @ Matrix.Diagonal([*row[7:10], 1.])

    scene = bpy.context.scene
    scene.objects['Backdrop'].hide_render = True
    # Мягкий отражённый свет под поручнем, чтобы проверить кончики пальцев.
    fill = op('Fill', bpy.data.lights.new('Fill', 'AREA'))
    fill.location = point((123, 241, 99))
    fill.data.color, fill.data.size, fill.data.energy = (.96, .95, 1.), .60, 2.2
    fill.rotation_euler = (point((119, 199, 115))-fill.location).to_track_quat('-Z', 'Y').to_euler()
    scene.view_settings.exposure = -.75
    scene.render.resolution_x, scene.render.resolution_y = WIDTH, HEIGHT
    scene.render.image_settings.file_format = 'PNG'
    # После камеры и десяти частей сцены WaveExport даёт положение актёра.
    studio.actor(Source(args.data, 'hero'), args.out / 'hero.bin', 'hero')
    for layer in LAYERS[:-1]:
        scene.objects['hero_' + layer].matrix_world = transform(rows[11] + [0., 0.])

    scene.render.filepath = str((args.out / f'{stem}.png').resolve())
    bpy.ops.render.render(write_still=True)


def comparison(folder):
    subprocess.run([
        'convert', 'before.png', 'after.png', '+append', '+repage', '-background', '#101922',
        '-gravity', 'north', '-splice', '0x70', '-gravity', 'south', '-splice', '0x52',
        '-fill', '#101922', '-draw', f'rectangle {WIDTH-2},70 {WIDTH+1},{HEIGHT+69}',
        '-gravity', 'northwest', '-font', 'DejaVu-Sans-Bold', '-pointsize', '26',
        '-fill', '#ffd293', '-annotate', '+23+18', '№ 93    /    Царёв на мосту',
        '-gravity', 'northeast', '-font', 'DejaVu-Sans', '-pointsize', '21',
        '-fill', '#c3d2db', '-annotate', '+23+22', 'За 0,4 с до отрыва    ·    Blender 4.3 Cycles вне UE',
        '-gravity', 'southwest', '-font', 'DejaVu-Sans-Bold', '-pointsize', '23',
        '-fill', '#eef3f5', '-annotate', '+23+12', 'До', '-annotate', f'+{WIDTH+23}+12', 'После',
        '-gravity', 'southeast', '-font', 'DejaVu-Sans', '-pointsize', '19',
        '-fill', '#b7cbd1', '-annotate', '+23+14', 'WaveExport   ·   P35H / P35M',
        '-sampling-factor', '4:2:0', '-quality', '85', 'Rail.jpg',
    ], check=True, cwd=folder)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('data', 'utug', 'out', 'before', 'after'):
        parser.add_argument(name, type=Path)
    parser.add_argument('--samples', type=int, default=16)
    options = parser.parse_args()
    options.out.mkdir(parents=True, exist_ok=True)
    shot(options, options.before, 'before')
    shot(options, options.after, 'after')
    comparison(options.out)
