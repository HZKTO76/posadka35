#!/usr/bin/env python3
"""№25. Собрать проверочное видео из Cycles, раскладки C++ и звуков сцены."""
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


def display(out, portraits, frame, commands):
    # Подложка охватывает чёрные полосы по обеим сторонам кадра 2.39.
    overlay = Image.new('RGBA', (1280, 720))
    pen = ImageDraw.Draw(overlay)
    label(pen, 42, 21, 462, 36, '#7deadd', '25   /   НАС УЖЕ ПОКАЗЫВАЮТ')
    label(pen, 772, 21, 470, 36, '#c9d7e4', 'Blender Cycles   ·   вне UE')
    for code, x, y, w, h, rgb, words in commands:
        x, y, w, h = map(float, (x, y, w, h))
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


def main(out, folder, sample):
    portraits = []
    for i in range(2):
        with Image.open(folder/f'frame{i}.jpg') as photo:
            portraits.append(photo.convert('RGB'))
    lines = subprocess.check_output([out/'BulletinHud', '--frames'], encoding='utf-8')
    frames = [[] for _ in range(200)]
    for row in lines.splitlines():
        index, *data = row.split('\t')
        frames[int(index)].append(data)
    assert all(frames)
    if sample:
        for frame in sample:
            display(out, portraits, frame, frames[frame]).save(out/f'preview{frame}.jpg', quality=93)
        return
    args = ['ffmpeg', '-v', 'error', '-y', '-f', 'rawvideo', '-s', '576x324', '-pix_fmt', 'rgb24',
            '-r', '8', '-i', 'pipe:0', '-i', 'mix.wav', '-c:v', 'libx264', '-crf', '26',
            '-pix_fmt', 'yuv420p', '-threads', '2', '-preset', 'slow', '-c:a', 'aac',
            '-b:a', '56k', '-movflags', '+faststart', '-t', '25', 'Bulletin.mp4']
    with subprocess.Popen(args, cwd=out, stdin=subprocess.PIPE) as encoder:
        for index, layer in enumerate(frames):
            encoder.stdin.write(display(out, portraits, index, layer).tobytes())
    if encoder.returncode:
        raise subprocess.CalledProcessError(encoder.returncode, args)
    subprocess.run(['ffmpeg', '-v', 'error', '-xerror', '-i', 'Bulletin.mp4', '-f', 'null', '-'],
                   cwd=out, check=True)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('out', type=Path)
    cli.add_argument('--portraits', default=Path('Content/PosadkaStory/Bulletin'), type=Path)
    cli.add_argument('--sample', type=int, nargs='+')
    args = cli.parse_args()
    main(args.out, args.portraits, args.sample)
