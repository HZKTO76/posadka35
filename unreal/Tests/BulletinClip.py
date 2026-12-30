#!/usr/bin/env python3
"""№25–30. Собрать проверочное видео из Cycles, раскладки C++ и звуков сцены."""
from functools import lru_cache
from pathlib import Path
import argparse
import subprocess

from PIL import Image, ImageDraw, ImageFont


@lru_cache(maxsize=128)
def font(size):
    return ImageFont.truetype('DejaVuSans-Bold.ttf', size)


def label(pen, x, y, w, h, color, caption):
    size = round(h * .86)
    while size > 1 and font(size).getlength(caption) > w:
        size -= 1
    pen.text((x+w/2, y+h/2), caption, font=font(size), anchor='mm', fill=color)


def display(out, portraits, frame, commands, title):
    # Подложка охватывает чёрные полосы по обеим сторонам кадра 2.39.
    overlay = Image.new('RGBA', (1280, 720))
    pen = ImageDraw.Draw(overlay)
    label(pen, 42, 21, 462, 36, '#7deadd', title)
    label(pen, 772, 21, 470, 36, '#c9d7e4', 'Blender Cycles   ·   вне UE')
    for code, x, y, w, h, rgb, words in commands:
        x, y, w, h = map(float, (x, y, w, h))
        if y < 87 and title.startswith('27'):
            y += 76  # Первый ряд пробы занят заголовком и источником.
        bounds = tuple(map(round, (x, y, x+w, y+h)))
        if code == 'B':
            pen.rectangle(bounds, '#'+rgb)
        elif code == 'T':
            label(pen, x, y, w, h, '#'+rgb, words)
        else:
            assert code == 'P'
            picture = portraits[int(rgb, 16)]
            shape = (bounds[2]-bounds[0], bounds[3]-bounds[1])
            overlay.paste(picture.resize(shape, Image.Resampling.LANCZOS), bounds)
    target = Image.new('RGB', (576, 324), '#080e16')
    with Image.open(out/'frames'/f'{frame:04d}.jpg') as base:
        assert base.size == (576, 240)
        target.paste(base, (0, 42))
    layer = overlay.resize(target.size, Image.Resampling.LANCZOS)
    target.paste(layer, (0, 0), layer)
    return target


def main(out, folder, sample, shift, bill, miss, dawn=None, steps=None, delights=None):
    seconds = 31 if steps else 27 if bill or delights else 21 if shift else 25
    route_id = bill or dawn or steps or delights
    rate = 6 if route_id else 8
    name = 'Steps' if steps else 'Dawn' if dawn else 'Bill' if bill else 'Shift' if shift else 'Bulletin'
    title = '27   /   ДОКТОР БИЛЛ' if bill else '26   /   ДЕЖУРНАЯ СМЕНА' if shift else '25   /   НАС УЖЕ ПОКАЗЫВАЮТ'
    if dawn:
        title = '28   /   ДО ПЕРВЫХ ПЕТУХОВ'
    if steps:
        title = '29   /   ОТ СТЕНЫ ДО СТЕНЫ'
    if delights:
        name, title = 'Delights', '30   /   НА БИС'
    player = out / (name + 'Hud')
    route = [str(route_id)] if route_id else []
    if miss:
        route.append("--miss")
    movie = name + '.mp4'
    if (shift or route_id) and not sample:
        from BulletinTrack import export
        rows = subprocess.check_output([player, '--audio', *route], text=True).splitlines()
        events = [(int(t), int(cue), int(mask) if delights else None)
                  for t, cue, mask in map(str.split, rows)]
        export(out/(name + 'Sound'), out/'mix.wav', events, seconds)
    portraits = []
    for i in range(0 if shift or route_id else 2):
        with Image.open(folder/f'frame{i}.jpg') as photo:
            portraits.append(photo.convert('RGB'))
    lines = subprocess.check_output([player, '--frames', *route], encoding='utf-8')
    frames = [[] for _ in range(seconds*rate)]
    for row in lines.splitlines():
        index, *data = row.split('\t')
        frames[int(index)].append(data)
    assert all(frames)
    if sample:
        for frame in sample:
            display(out, portraits, frame, frames[frame], title).save(out/f'preview{frame}.jpg', quality=93)
        return
    args = ['ffmpeg', '-v', 'error', '-y', '-f', 'rawvideo', '-s', '576x324', '-pix_fmt', 'rgb24',
            '-r', str(rate), '-i', 'pipe:0', '-i', 'mix.wav', '-c:v', 'libx264', '-crf', '26',
            '-pix_fmt', 'yuv420p', '-threads', '2', '-preset', 'slow', '-c:a', 'aac',
            '-b:a', '56k', '-movflags', '+faststart', '-t', str(seconds), movie]
    with subprocess.Popen(args, cwd=out, stdin=subprocess.PIPE) as encoder:
        for index, layer in enumerate(frames):
            encoder.stdin.write(display(out, portraits, index, layer, title).tobytes())
    if encoder.returncode:
        raise subprocess.CalledProcessError(encoder.returncode, args)
    subprocess.run(['ffmpeg', '-v', 'error', '-xerror', '-i', movie, '-f', 'null', '-'],
                   cwd=out, check=True)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('out', type=Path)
    cli.add_argument('--portraits', default=Path('Content/PosadkaStory/Bulletin'), type=Path)
    scene = cli.add_mutually_exclusive_group()
    scene.add_argument('--shift', action='store_true')
    cli.add_argument('--miss', action='store_true', help='№27. Позднее нажатие и освобождение колеса')
    scene.add_argument('--bill', type=int, choices=[1, 2], help='Тот же выход, что при рендере')
    scene.add_argument('--delights', type=int, choices=[1, 2, 3], help='Запись из №29 для сцены на бис')
    scene.add_argument('--steps', type=int, choices=[1, 2, 3], help='Версия записи из StarletView')
    scene.add_argument('--dawn', type=int, choices=[1, 2, 3, 4], help='Номер дороги из StarletView')
    cli.add_argument('--sample', type=int, nargs='+')
    args = cli.parse_args()
    if args.miss and not args.bill:
        cli.error("--miss requires --bill")
    main(args.out, args.portraits, args.sample, args.shift, args.bill, args.miss, args.dawn, args.steps, args.delights)
