"""Compare the installed P35H with the wedding witness's own source files.

Run from unreal/ after UtugBake.py. Pass the bake output path to test a staging
directory instead. Does not use a second rig or a platform-specific PNG hash.
"""
import argparse
import json
from pathlib import Path
import struct
import sys

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT.parent/'ppl'
sys.path.insert(0, str(ROOT/'Content/Python/Kasper'))
import KasperHead
from KasperBake import KEY, VERTEX


def read_layer(stream):
    n, m, k = struct.unpack('<III', stream.read(12))
    vertices = np.fromfile(stream, VERTEX, n)
    triangles = np.fromfile(stream, '<i4', m).reshape(-1, 3)
    keys = np.fromfile(stream, KEY, k)
    return vertices, triangles, keys


def check(out):
    with (out/'runtime/utug.rig').open('rb') as stream:
        np.testing.assert_equal(struct.unpack('<4sII', stream.read(12)), (b'P35H', 2, 7))
        eyes = np.fromfile(stream, '<f4', 6).reshape(2, 3)
        body, _, _ = read_layer(stream)
        face, triangles, keys = read_layer(stream)

    # Compare the actual render vertices, including UV splits. Independent of
    # the packer, equal topology alone must not pass for another character.
    controls = dict(smileL=.45, smileR=.45*.86, squintL=.06, squintR=.06)
    head = KasperHead.decode(SRC/'utug_cine.json', controls)
    np.testing.assert_array_equal(eyes, head['eyes']['centers'].astype('<f4'))
    np.testing.assert_array_equal(triangles, head['triangles'])
    for field, name in [('p', 'positions'), ('n', 'normals'), ('uv', 'uv'),
                        ('joints', 'joints'), ('weights', 'weights')]:
        np.testing.assert_array_equal(face[field], head[name].astype(face[field].dtype))
    if not len(keys) or not np.any(keys['p']):
        raise ValueError('Missing blink')

    # Decode the original quantised LOD0 directly. The compacted suit must
    # only contain positions from the witness, except for one placket sample.
    data = json.loads((SRC/'utug.json').read_bytes())
    grid = np.cumsum(data[1:4], axis=1).T
    grid[8842, 1] += 1
    actual = np.rint(body['p']*data[0]['ps']).astype(np.int64)
    np.testing.assert_array_equal(body['p'], (actual/data[0]['ps']).astype('<f4'))
    if set(map(tuple, actual)).difference(map(tuple, grid)):
        raise ValueError('Body outside the Utug source mesh')
    for dest, suffix in [('body', 'c'), ('body_n', 'n')]:
        with Image.open(out/'utug'/(dest+'.png')) as sheet, Image.open(SRC/('utug'+suffix+'.webp')) as src:
            np.testing.assert_array_equal(np.asarray(sheet), np.asarray(src.convert('RGB')))
    print(f'Utug sources match: {len(face)} face vertices, {len(body)} suit/body vertices, both suit maps')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('out', type=Path, nargs='?', default=ROOT/'Content/PosadkaData')
    check(cli.parse_args().out)
