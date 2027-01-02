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
sys.path.insert(0, str(ROOT/'Content/Python/Utug'))
import KasperBody
import KasperHead
import UtugLids
import UtugPortrait
from KasperStanceTest import crossings
from KasperBake import KEY, VERTEX


def read_layer(stream):
    n, m, k = struct.unpack('<III', stream.read(12))
    vertices = np.fromfile(stream, VERTEX, n)
    triangles = np.fromfile(stream, '<i4', m).reshape(-1, 3)
    keys = np.fromfile(stream, KEY, k)
    return vertices, triangles, keys


def check(out, sources=SRC):
    with (out/'runtime/utug.rig').open('rb') as stream:
        np.testing.assert_equal(struct.unpack('<4sII', stream.read(12)), (b'P35H', 2, 7))
        eyes = np.fromfile(stream, '<f4', 6).reshape(2, 3)
        body, panels, _ = read_layer(stream)
        face, triangles, keys = read_layer(stream)

    # Compare the actual render vertices, including UV splits. Independent of
    # the packer, equal topology alone must not pass for another character.
    controls = dict(smileL=.45, smileR=.45*.86, squintL=.20, squintR=.17,
                    browDnL=.10, browDnR=.11)
    src = sources/'utug_cine.json'
    raw = KasperHead.decode(src, controls)
    head, lid = UtugLids.fit(raw)
    jaw = KasperHead.decode(src, dict(controls, jaw=.28))
    head, lid = UtugPortrait.lip_seal(*map(UtugPortrait.sculpt, (head, lid, jaw)))
    np.testing.assert_array_equal(eyes, head['eyes']['centers'].astype('<f4'))
    np.testing.assert_array_equal(triangles, head['triangles'])
    for field, name in [('p', 'positions'), ('n', 'normals'), ('uv', 'uv'),
                        ('joints', 'joints'), ('weights', 'weights')]:
        np.testing.assert_array_equal(face[field], head[name].astype(face[field].dtype))
    if not len(keys) or not np.any(keys['p']):
        raise ValueError('Missing blink')

    # Independent landmarks in millimetres on both sides. Confirm the
    # new expression as well as the original witness's nose landmark.
    actual = face['p'].astype(float)*1000.
    landmarks = {
        893: (-.57, 1628.11, 183.31), 10315: (20.27, 1622.35, 163.52),
        1218: (-33.02, 1608.21, 149.86), 10424: (32.98, 1610.34, 149.27),
        16470: (51.76, 1627.21, 148.78), 6620: (.89, 1559.24, 156.77),
        9974: (29.47, 1672.24, 158.97), 8987: (-75.77, 1641.25, 53.42),
        18037: (75.13, 1639.57, 53.09)}
    np.testing.assert_allclose(actual[list(landmarks)], list(landmarks.values()), atol=.03, rtol=0.)
    source = raw['positions'].astype(float)*1000.
    keep = (source[:, 1] <= 1530.) | (source[:, 1] >= 1698.) | (source[:, 2] <= 30.)
    np.testing.assert_array_equal(actual[keep], source[keep])
    distance = np.linalg.norm(actual-source, axis=1)
    if distance.max() > 8.5:
        raise ValueError('Unexpected portrait displacement')
    if len(np.unique(keys['id'])) != len(keys):
        raise ValueError('Repeated blink index')
    for field, name in [('p', 'positions'), ('n', 'normals')]:
        delta = np.zeros_like(face[field])
        delta[keys['id']] = keys[field]
        np.testing.assert_array_equal(delta, lid[name]-face[field])
    # The mouth must be stationary during a blink. Scan both lips together,
    # including their hidden returns, for transverse self-intersections.
    mouth = (actual[:, 1] > 1560) & (actual[:, 1] < 1638) & (actual[:, 2] > 120)
    if np.any(mouth[keys['id']]):
        raise ValueError('Blink changes the mouth')
    selected = triangles[mouth[triangles].any(axis=1)]
    hits = crossings(dict(positions=face['p'], triangles=selected))
    if len(hits):
        raise ValueError(f'Witness mouth intersections: {len(hits)}')
    print(f'Utug portrait: max correction {distance.max():.3f} mm, '
          f'no intersections in {len(selected)} lower face triangles')

    # Independently unpack the original body, including the one-sample
    # placket correction. Two local cuts, each with an independent envelope.
    data = json.loads((sources/'utug.json').read_bytes())
    data[2][8842] += 1
    data[2][8843] -= 1
    original = KasperBody._body(data, float(head['cut'][0]))
    np.testing.assert_array_equal(panels, original['triangles'])
    np.testing.assert_array_equal(body['uv'], original['uv'])
    actual = np.rint(body['p']*data[0]['ps']).astype(np.int64)
    np.testing.assert_array_equal(body['p'], (actual/data[0]['ps']).astype('<f4'))
    p = original['positions']
    i = np.arange(len(body))
    pants = (i >= 5658) & (i < 6985)
    allowed = pants & (abs(p[:, 0]) < .065) & (p[:, 1] > .45) & (p[:, 1] < .914)
    delta = np.linalg.norm(body['p']-p, axis=1)
    if delta[pants].max() > .033 or np.count_nonzero(delta[pants]) != 300:
        raise ValueError('Unexpected inside trouser fit')
    np.testing.assert_array_equal(actual[[6191, 6164, 6196, 6118, 5924]], [
        [48, 6649, -37], [0, 6640, 134], [0, 6994, -752], [126, 5291, 226], [108, 5884, 205]])
    coat = (i >= 6985) & (i < 13738)
    sleeves = np.isin(original['joints'][:, 0], [5, 6, 7, 9, 10, 11])
    hem = coat & ~sleeves & (p[:, 1] < 1.06)
    assert np.count_nonzero(hem) == 1156
    x, y, z = p.T
    vent = (abs(x) < .045) & (z < -.066)
    front = (abs(x) < .065) & (y < .94) & (z > .126)
    region = (hem & (vent | front) & (y > .79)) | np.isin(i, [13597, 9658, 9659, 9665])
    np.testing.assert_array_equal(actual[[13597, 9658, 9659, 9665], 2], [1329, 1242, 1247, 1252])
    np.testing.assert_array_equal(p[~(allowed | region)], body['p'][~(allowed | region)])
    if delta[coat].max() > .018 or np.count_nonzero(delta[coat]) != 283:
        raise ValueError('Unexpected jacket fit')
    np.testing.assert_array_equal(actual[[13381, 13382, 9569, 13248]], [
        [-54, 6769, -1064], [-52, 6768, -1063], [-224, 6576, 1244], [-222, 6531, 1243]])
    fixed = ~(pants | hem) | (p[:, 1] < .31) | (p[:, 1] >= 1.06)
    for key in ('joints', 'weights'):
        np.testing.assert_array_equal(body[key][fixed], original[key][fixed])
    _, first, welded = np.unique(p[pants], axis=0, return_index=True, return_inverse=True)
    for key in ('p', 'joints', 'weights'):
        cloth = body[key][pants]
        np.testing.assert_array_equal(cloth, cloth[first][welded.ravel()])
    cloth = panels[pants[panels].all(axis=1)]
    hits = crossings(dict(positions=body['p'], triangles=cloth))
    if len(hits):
        raise ValueError(f'Trouser intersections: {len(hits)}')
    for dest, suffix in [('body', 'c'), ('body_n', 'n')]:
        with Image.open(out/'utug'/(dest+'.png')) as sheet, Image.open(sources/('utug'+suffix+'.webp')) as src:
            np.testing.assert_array_equal(np.asarray(sheet), np.asarray(src.convert('RGB')))
    print(f'Utug sources match: {len(face)} face vertices, {len(body)} suit/body vertices, both suit maps')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('out', type=Path, nargs='?', default=ROOT/'Content/PosadkaData')
    cli.add_argument('--src', type=Path, default=SRC)
    args = cli.parse_args()
    check(args.out, args.src)
