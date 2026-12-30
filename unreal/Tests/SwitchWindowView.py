"""Compare a switch to the idle lead 1.5 s after Tab, with P35H geometry.

Build Tests/WaitingPose.cpp and Tests/ReunionPose.cpp as OUT/WaitingPose
and OUT/ReunionPose with c++ -O2 -std=c++20. From unreal/ run
python Tests/SwitchWindowView.py DATA OUT         # Python with bpy 4.3
python Tests/SwitchWindowView.py DATA OUT --sheet  # Pillow + DejaVu Sans
"""
import argparse
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

from WaitingView import scene_for

WIDTH, HEIGHT = 620, 716
ROLES = [('hero', 'Царёв'), ('utug', 'Утюг')]


def still(out, row, column):
    return out / f'switch-{ROLES[row][0]}-{column}.png'


def render(args, row, column):
    import bpy
    from DuoPoseView import Source, studio

    role = ROLES[row][0]
    scene = scene_for(args, WIDTH, HEIGHT)
    studio.studio()
    studio.aim(scene.camera, (3.15, -.72, 1.49), (.018, 0., 1.24))
    scene.camera.data.lens = 93.
    # The gait clock is independent of Entry in PosadkaHero::Advance.
    # At 6.5 + 1.5 s Waiting::Amount returns 0 for beat 4. Both
    # exporters keep the same 2.7 s gait clock.
    exe = args.out / ('ReunionPose' if column else 'WaitingPose')
    with TemporaryDirectory(dir=args.out) as folder:
        pose = Path(folder) / 'lead.bin'
        cmd = [str(exe.resolve()), str(args.data), str(args.utug or args.data),
               str(pose), '1' if column else '4', '1', str(row), '1.5']
        if not column:
            cmd.extend(['1', '6.5'])
        subprocess.run(cmd, check=True)
        data = (args.utug or args.data) if row else args.data
        studio.actor(Source(data, role), pose, role)
    scene.render.filepath = str(still(args.out, row, column).resolve())
    bpy.ops.render.render(write_still=True)


def sheet(out):
    from PIL import Image, ImageDraw, ImageFont

    margin, gap, top, footer = 24, 12, 133, 64
    w = 2*(margin+WIDTH)+gap
    h = top+len(ROLES)*(HEIGHT+footer)
    board = Image.new('RGB', (w, h), '#101a24')
    pen = ImageDraw.Draw(board)
    light, muted, accent = '#f6fafe', '#bcd2df', '#83e2ce'

    def label(x, y, text, size, color=light, bold=False, anchor='lm'):
        font = ImageFont.truetype('DejaVuSans'+('-Bold' if bold else '')+'.ttf', size)
        pen.text((x, y), text, font=font, fill=color, anchor=anchor)

    label(margin, 41, 'Через 1,5 с после переключения', 36, bold=True)
    label(w-margin, 42, 'Blender Cycles   /   P35H   /   вне UE', 25, muted, anchor='rm')
    label(margin, 99, 'До   /   Предыдущий жест закончился', 25, muted)
    label(margin+WIDTH+gap, 99, 'После   /   Герой согревает руки', 25, accent)
    for row, (_, name) in enumerate(ROLES):
        y = top+row*(HEIGHT+footer)
        for column in range(2):
            x = margin+column*(WIDTH+gap)
            with Image.open(still(out, row, column)) as image:
                if image.size != (WIDTH, HEIGHT):
                    raise ValueError('Unexpected render size')
                board.paste(image, (x, y))
        label(margin, y+HEIGHT+30, name, 27, bold=True)
        note = ('Камера, освещение и базовая поза одинаковы',
                'Позы из C++   /   Студийный свет   /   Базовые костюмы')[row]
        label(w-margin, y+HEIGHT+30, note, 23, muted, anchor='rm')
    board.save(out/'Switch.jpg', quality=95, subsampling=0)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('data', type=Path)
    cli.add_argument('out', type=Path)
    cli.add_argument('--utug', type=Path)
    cli.add_argument('--samples', type=int, default=32)
    cli.add_argument('--threads', type=int, default=4)
    cli.add_argument('--sheet', action='store_true')
    options = cli.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else None)
    if options.sheet:
        sheet(options.out)
    else:
        for i in range(len(ROLES)):
            for j in range(2):
                render(options, i, j)
