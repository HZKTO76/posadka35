"""Matched wedding witness portraits. Only the old Utug side of UtugKros is the baseline."""
import argparse
import json
from pathlib import Path
import struct

from PIL import Image, ImageDraw

from PortraitBoard import LABELS, check, digest, font

VIEWS = ('front', 'angle', 'side')
MAPS = ('body.png', 'body_n.png', 'face.png', 'face_n.png', 'face_r.png')
REFERENCE = Path(__file__).resolve().parents[1]/'Docs/Handoff/UtugKros/Pairs.json'


def read(folder, baseline=False):
    ref = json.loads(REFERENCE.read_text())
    record = json.loads((folder/'cameras.json').read_text())
    for key in ('engine', 'seed', 'studio', 'gait'):
        check(record[key] == ref[key], key)
    check(record['rig'] == digest(folder/'runtime/hero.rig'), 'rig')
    if baseline:
        check(record['rig'] == ref['rig'][1], 'expected Utug from kros at 4d1b7a8')
    check(record['gait'] == digest(folder/'runtime/hero.gait'), 'gait')
    check(record['maps'] == {name: digest(folder/'hero'/name) for name in MAPS}, 'maps')
    check(set(record['views']) == set(VIEWS), 'required views')
    pose = digest(folder/'idle.bin')
    for name in VIEWS:
        view = record['views'][name]
        for key in ('pose', 'eye', 'target', 'lens', 'width', 'height'):
            check(view[key] == ref['views'][name][key], name+' '+key)
        check(view['pose_sha'] == pose, 'pose')
        check(view['image_sha'] == digest(folder/(name+'.png')), name)
    return record


def board(name, folders, common, out):
    w, h = common['views'][name]['width'], common['views'][name]['height']
    result = Image.new('RGB', (w*2+48, h+165), '#10171f')
    draw = ImageDraw.Draw(result)
    draw.text((20, 15), 'Утюг   /   '+LABELS[name], font=font(30, True), fill='#f4f6f5')
    draw.text((result.width-20, 25), 'ПОСАДКА 35     /     СВАДЬБА', anchor='rt',
              font=font(15, True), fill='#9daebb')
    for i, (label, colour) in enumerate((('До    /    Утюг из сцены с Каспером', '#c8d1d9'),
                                         ('После    /    Уточнение по фотографиям', '#86e7c2'))):
        x = 20+(w+8)*i
        draw.rectangle((x, 68, x+3, 88), fill=colour)
        draw.text((x+14, 67), label, font=font(17, True), fill=colour)
        with Image.open(folders[i]/(name+'.png')) as frame:
            check(frame.size == (w, h), name+' resolution')
            result.paste(frame, (x, 104))
    draw.text((20, h+123), f"Blender {common['blender']} Cycles    /    P35H и поза из C++"
              "    /    85 мм    /    Одинаковые камера и свет    /    Вне UE",
              font=font(17), fill='#b5c3ce')
    result.save(out, quality=95, subsampling=0, optimize=True)


def compare_suit(before, after):
    # WALK writes six floats per vertex. Permit a different pose only
    # where the trouser or lower jacket vertices in the two P35H sources actually differ.
    def load(path):
        with (path/'runtime/hero.rig').open('rb') as f:
            f.seek(48)
            body = f.read(16782*60)
        with (path/'idle.bin').open('rb') as f:
            check(f.read(4) == b'WALK', 'WALK')
            pose = f.read(16782*24)
        check(len(body) == 16782*60 and len(pose) == 16782*24, 'suit length')
        return body, pose

    old, a = load(before)
    new, b = load(after)
    for i in range(16782):
        u, v = i*60, i*24
        if 5658 <= i < 6985 and old[u:u+60] != new[u:u+60]:
            check(old[u+40:u+52] == new[u+40:u+52], 'trouser UV or colour')
            continue
        if 6985 <= i < 13738 and old[u:u+60] != new[u:u+60]:
            x, y, z = struct.unpack_from('<fff', old, u)
            check(old[u+40:u+52] == new[u+40:u+52], 'jacket UV or colour')
            if y >= 1.06:
                # Only the lapel tip moves. The five neighbours change
                # shading frames, including the top of the inner facing.
                check(i in (9685, 13594, 13596, 13597, 13598, 13697)
                      and (i == 13597 or old[u:u+12] == new[u:u+12])
                      and old[u+52:u+60] == new[u+52:u+60], 'lapel fold')
            if old[u:u+40] != new[u:u+40]:
                check(.79 < y and abs(x) < .09 and (z < -.04 or z > .09), 'jacket surface')
            continue
        check(a[v:v+24] == b[v:v+24], 'posed suit')


def compare(before, after, out):
    records = [read(before, True), read(after)]
    views = [r.pop('views') for r in records]
    maps = [r.pop('maps') for r in records]
    rigs = [r.pop('rig') for r in records]
    check(records[0] == records[1], 'render settings')
    check(rigs[0] != rigs[1], 'identical rigs')
    for key in ('body.png', 'body_n.png'):
        check(maps[0][key] == maps[1][key], 'suit map '+key)
    compare_suit(before, after)
    pairs = dict(**records[0], views={}, maps=maps, rig=rigs, idle_s=.23)
    out.mkdir(parents=True, exist_ok=True)
    for name in VIEWS:
        rows = [r[name] for r in views]
        poses = [row.pop('pose_sha') for row in rows]
        images = [row.pop('image_sha') for row in rows]
        check(rows[0] == rows[1] and poses[0] != poses[1] and images[0] != images[1], name)
        pairs['views'][name] = dict(**rows[0], pose_sha=poses, image_sha=images)
        dest = out/(name+'.jpg')
        board(name, (before, after), pairs, dest)
        pairs['views'][name]['board_sha'] = digest(dest)
    (out/'Pairs.json').write_text(json.dumps(pairs, indent=2)+'\n')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--cached', action='store_true', help='test a saved baseline against the sample count')
    parser.add_argument('before', type=Path)
    parser.add_argument('after_or_samples')
    parser.add_argument('out', type=Path, nargs='?')
    args = parser.parse_args()
    if args.cached:
        try:
            check(read(args.before, True)['samples'] == int(args.after_or_samples), 'sample count')
        except (OSError, KeyError, ValueError):
            raise SystemExit(1)
    elif args.out is None:
        parser.error('output path required')
    else:
        compare(args.before, Path(args.after_or_samples), args.out)
