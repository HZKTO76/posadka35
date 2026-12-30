"""Two-key reunion with Beat 0 at the same times on the same P35H rigs.
From unreal/ with an existing OUT, bpy 4.3 for stills, Pillow for the sheet.

c++ -O2 -std=c++20 Tests/ReunionLookFrame.cpp -o OUT/ReunionLookFrame
python Tests/ReunionLookView.py DATA OUT --utug UTUGDATA
python Tests/ReunionLookView.py DATA OUT --sheet

Each still is a render of one or two C++ WALK files. The sheet emits
ReunionLook.jpg and ReunionLookFrames.csv, with signed UE yaw in degrees.
"""
import argparse
from math import radians
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

from WaitingView import scene_for


WIDTH, PORTRAIT, DUO = 684, 552, 300
ACTORS = ('hero', 'utug')
ANGLE = 52
TICKS = (252, 234, 234)  # 4.2, 3.9 and 3.9 seconds after Tab


def still(args, row, state):
    return args.out / f'look-{row}-{state}.png'


def render(args, row, state):
    import bpy
    from DuoPoseView import Source, studio

    pair = row == 2
    scene = scene_for(args, WIDTH, DUO if pair else PORTRAIT)
    scene.render.resolution_percentage = args.percent
    studio.studio()
    if pair:
        studio.aim(scene.camera, (4.95, 0., 1.59), (0., 0., 1.245))
        scene.camera.data.lens = 62.
    else:
        studio.aim(scene.camera, (1.29, .14 if not row else -.14, 1.625),
                   (.08, .035 if not row else -.018, 1.586))
        scene.camera.data.lens = 85.

    with TemporaryDirectory(dir=args.out) as folder:
        pose = Path(folder)/'pose.bin'
        for who in (range(2) if pair else [row]):
            name = ACTORS[who]
            sign = 1 if who else -1
            cmd = [str((args.pose or args.out/'ReunionLookFrame').resolve()),
                   str(args.data), str(args.utug or args.data), str(pose), str(who),
                   str(state), str(TICKS[row]), str(sign*ANGLE)]
            result = subprocess.run(cmd, check=True, stdout=subprocess.PIPE, text=True)
            record = f'{row},{state},{name},{TICKS[row]},{sign*ANGLE},' + ','.join(result.stdout.split())
            print(record, flush=True)
            (args.out/f'look-{row}-{state}-{name}.csv').write_text(record+'\n', encoding='utf8')
            src = (args.utug or args.data) if who else args.data
            studio.actor(Source(src, name), pose, name)
            if pair:
                # Only the rigid world placement changes for the wide shot.
                # Blender Y is the opposite of UE Y. Local target bearings
                # are the same ones the C++ routine receives for each actor.
                for obj in scene.objects:
                    if obj.name.startswith(name+'_'):
                        obj.location.y = sign
                        obj.rotation_euler.z = -sign*radians(90-ANGLE)
    scene.render.filepath = str(still(args, row, state).resolve())
    bpy.ops.render.render(write_still=True)


def sheet(args):
    from PIL import Image, ImageDraw, ImageFont

    rows = []
    for i in range(3):
        for state in range(2):
            for name in (ACTORS if i == 2 else (ACTORS[i],)):
                path = args.out/f'look-{i}-{state}-{name}.csv'
                values = path.read_text(encoding='utf8').strip().split(',')
                sign = 1 if name == 'utug' else -1
                if values[:5] != [str(i), str(state), name, str(TICKS[i]), str(sign*ANGLE)]:
                    raise ValueError('Unexpected take in '+str(path))
                rows.append(values)
    header = 'row,after,actor,tick60,target_deg,head_deg,eye0_deg,eye1_deg,closed\n'
    (args.out/'ReunionLookFrames.csv').write_text(header + ''.join(','.join(r)+'\n' for r in rows), encoding='utf8')

    margin, gap, top, caption = 24, 12, 138, 68
    w = 2*(margin+WIDTH)+gap
    h = top + DUO + 2*PORTRAIT + 3*caption
    board = Image.new('RGB', (w, h), '#101a24')
    pen = ImageDraw.Draw(board)
    light, muted, accent = '#f6fafe', '#bcd2df', '#83e2ce'

    def label(x, y, text, size, color=light, bold=False, anchor='lm'):
        font = ImageFont.truetype('DejaVuSans'+('-Bold' if bold else '')+'.ttf', size)
        pen.text((x, y), text, font=font, fill=color, anchor=anchor)

    label(margin, 42, 'Два ключа    /    Встреча после разлуки', 36, bold=True)
    label(w-margin, 42, 'Blender Cycles    /    P35H    /    вне UE', 24, muted, anchor='rm')
    label(margin, 104, 'До    /    Поворот головы задан жестом', 26, muted)
    label(margin+WIDTH+gap, 104, 'После    /    Взгляд на собеседника', 26, accent)
    y = top
    for row in (2, 0, 1):
        height = DUO if row == 2 else PORTRAIT
        for state in range(2):
            with Image.open(still(args, row, state)) as image:
                if image.size != (WIDTH, height):
                    raise ValueError('Render all stills at full resolution')
                board.paste(image, (margin+state*(WIDTH+gap), y))
        y += height
        stamp = f'{TICKS[row]/60:.1f} с'.replace('.', ',')
        if row == 2:
            title = f'Через {stamp} после переключения на Царёва'
            note = 'Дистанция 2 м    /    Одинаковые камеры и свет'
        else:
            # Absolute turns, direction stated in the caption.
            before, after = (abs(float(r[5])) for r in rows[2*row:2*row+2])
            title = ('Царёв слушает', 'Утюг отвечает')[row]+f'    /    {stamp}'
            direction = ('влево', 'вправо')[row]
            note = f'Поворот головы {direction}    {before:.1f}° → {after:.1f}°    /    Собеседник под углом {ANGLE}°'
            note = note.replace('.', ',')
        label(margin, y+caption//2, title, 25, bold=True)
        label(w-margin, y+caption//2, note, 22, muted, anchor='rm')
        y += caption
    board.save(args.out/'ReunionLook.jpg', quality=95, subsampling=0)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('data', type=Path)
    cli.add_argument('out', type=Path)
    cli.add_argument('--utug', type=Path)
    cli.add_argument('--pose', type=Path)
    cli.add_argument('--samples', type=int, default=16)
    cli.add_argument('--threads', type=int, default=2)
    cli.add_argument('--percent', type=int, default=100)
    cli.add_argument('--sheet', action='store_true')
    cli.add_argument('--rows', type=int, nargs='+', choices=range(3), default=range(3))
    cli.add_argument('--states', type=int, nargs='+', choices=range(2), default=range(2))
    args = cli.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else None)
    if args.sheet:
        sheet(args)
    else:
        for row in args.rows:
            for state in args.states:
                render(args, row, state)
