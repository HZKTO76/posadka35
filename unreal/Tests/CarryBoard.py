"""Pair full-resolution CarryView exposures, checking the pose and frame provenance."""
import argparse
import csv
import json
from pathlib import Path

from PIL import Image, ImageDraw

from PortraitBoard import check, digest, font


def compare(data, poses, frames):
    record = json.loads((frames/'cameras.json').read_text())
    check(record['engine'] == 'CYCLES' and record['scale'] == 100, 'final Cycles frames')
    # Verify both photographed endpoints against the C++ path used in UE.
    with (poses/'camera.csv').open(newline='') as stream:
        trace = list(csv.DictReader(stream))
    for key, row in [('cinema', trace[0]), ('faces', trace[-1])]:
        if key not in record['views']:
            continue
        camera = record['stage'][key]
        check(abs(camera['aspect']-2.39) < .00001, 'scope aspect')
        check(abs(camera['horizontal_fov_deg']-float(row['hfov_deg'])) < .0001, 'scope lens')
        for vector, prefix in [('eye_cm', ''), ('aim_cm', 'aim_')]:
            for axis, value in zip('xyz', camera[vector]):
                check(abs(value-float(row[prefix+axis])) < .001, key+' '+vector)
    for name in ('utug', 'kasper'):
        check(digest(data/'runtime'/(name+'.rig')) == record['rigs'][name], name)
        pair = [state+'-'+name+'.bin' for state in ('before', 'after')]
        for key in pair:
            check(digest(poses/key) == record['poses'][key], key)
        check(record['poses'][pair[0]] != record['poses'][pair[1]], 'identical poses for '+name)
    for key, sha in record['maps'].items():
        check(digest(data/key) == sha, key)
    labels = {'front': 'АНФАС', 'angle': 'ТРИ ЧЕТВЕРТИ',
              'cinema': 'КАМЕРА СЦЕНЫ   2,39∶1', 'faces': 'КРУПНЫЙ ПЛАН'}
    for key, camera in record['views'].items():
        w, h = camera[-2:]
        cells = [('before', 'До   /   Оба стоят', '#c8d1d9'),
                 ('after', 'После   /   Утюг несёт Каспера', '#86e7c2')]
        if key == 'faces':
            cells = cells[1:]
        board = Image.new('RGB', (len(cells)*(w+12)+48, h+208), '#111921')
        draw = ImageDraw.Draw(board)
        draw.text((30, 18), 'Утюг и Каспер', font=font(42, True), fill='#f4f6f5')
        draw.text((board.width-30, 32), 'ПОСАДКА 35     /     СВАДЬБА     /     '+labels[key],
                  font=font(24, True), fill='#acbecd', anchor='rt')
        for i, (state, title, color) in enumerate(cells):
            file = frames/(state+'-'+key+'.png')
            check(record['frames'][file.name] == digest(file), file.name)
            x = 30+i*(w+12)
            draw.rectangle((x, 87, x+5, 115), fill=color)
            draw.text((x+20, 82), title, font=font(26, True), fill=color)
            with Image.open(file) as image:
                check(image.size == (w, h), file.name)
                board.paste(image, (x, 132))
        paired = '     /     Одинаковые камера и свет' if len(cells) > 1 else ''
        draw.text((30, h+154), 'Blender '+record['blender']+' Cycles     /     Сетки P35H и позы из C++'
                  +paired+'     /     Вне Unreal Engine', font=font(24), fill='#b5c3ce')
        board.save(frames/(key+'.jpg'), quality=95, subsampling=0, optimize=True)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('data', 'poses', 'frames'):
        cli.add_argument(key, type=Path)
    compare(**vars(cli.parse_args()))
