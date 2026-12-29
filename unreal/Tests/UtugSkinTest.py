"""Validate the staged witness maps against the source atlas and final P35H landmarks.

From unreal/ run python Tests/UtugSkinTest.py Content/PosadkaData after UtugBake.py.
"""
import argparse
import json
from pathlib import Path
import sys
from tempfile import TemporaryDirectory

import numpy as np
from PIL import Image

from UtugSource import ROOT, SRC, read_layer
import KasperBake
import KasperHead

sys.path.insert(0, str(ROOT/'Content/Python/Utug'))
import UtugSkin


def require(condition, label):
    if not condition:
        raise ValueError(label)


def metrics(out, baseline, head):
    box, xyz = UtugSkin._chart(head)
    x, y, z = np.moveaxis(xyz, -1, 0)
    side = abs(x-head['eyes']['centers'][:, 0].mean()*1000.)
    zones = {
        'chin': (side < 16) & (abs(y-1568) < 8),
        'moustache': (abs(side-11) < 6) & (abs(y-1611) < 2),
        'lip': (side < 16) & (abs(y-1599) < 2),
        'nose': (side < 9) & (abs(y-1637) < 8) & (z > 166),
        'forehead': (side < 18) & (abs(y-1686) < 6),
        'cheek': (abs(side-35) < 8) & (abs(y-1630) < 7),
        'crease': (abs(side-52) < 3) & (abs(y-1655) < 1),
    }
    report = {key: {} for key in zones}
    for name in ('face', 'face_n', 'face_r'):
        scale = 2 if name == 'face_r' else 1
        u, v, right, bottom = np.array(box)//scale
        with Image.open(baseline/(name+'.png')) as original, Image.open(out/'utug'/(name+'.png')) as installed:
            require(original.size == installed.size and installed.mode == 'RGB', name+' dimensions')
            delta = np.asarray(installed).astype('i2')-np.asarray(original)
            mask = np.any(delta != 0, axis=2)
            tile = mask[v:bottom, u:right]
            require(tile.any(), name+' missing witness skin finish')
            require(mask.sum() == tile.sum() and not mask[3328//scale:].any(), name+' neck or background')
            if name == 'face_r':
                require(not delta[:, :, 1:].any(), 'Changed specular or blue channel')
            if name == 'face_n':
                directions = np.asarray(installed)[mask]/127.5-1.
                require(directions[:, 2].min() > 0., 'Flipped normal')
                np.testing.assert_allclose(np.linalg.norm(directions, axis=1), 1., atol=.007)
            values = delta[v:bottom, u:right].repeat(scale, 0).repeat(scale, 1)
        for key, area in zones.items():
            samples = values[area & (z > 108.)]
            require(len(samples) > 100, 'Missing region '+key)
            if name == 'face':
                report[key]['tone'] = float(samples[:, 0].mean())
                report[key]['dark_fraction'] = float((samples[:, 0] < -12).mean())
                require(np.max(np.abs(samples[:, 0]-samples[:, 1])) <= 1, 'Red shift '+key)
            elif name == 'face_n':
                report[key]['relief_std'] = float(samples[:, :2].std())
            else:
                report[key]['roughness'] = float(samples[:, 0].mean())
    for key in ('chin', 'moustache'):
        require(-5. < report[key]['tone'] < -.5, 'Stubble tint '+key)
        require(.003 < report[key]['dark_fraction'] < .08, 'Stubble coverage '+key)
    for key in ('cheek', 'forehead', 'lip'):
        require(report[key]['dark_fraction'] < .001, 'Stray follicles '+key)
    require(1. < report['cheek']['relief_std'] < report['crease']['relief_std'] < 12., 'Pores and folds')
    for key in ('nose', 'forehead', 'lip'):
        require(-16. < report[key]['roughness'] < report['cheek']['roughness']-1., 'Skin lobe '+key)
    return report


def check(out):
    with (out/'runtime/utug.rig').open('rb') as stream:
        stream.seek(12)
        centers = np.fromfile(stream, '<f4', 6).reshape(2, 3)
        read_layer(stream)
        vertices, triangles, _ = read_layer(stream)
    head = KasperHead.decode(SRC/'utug_cine.json')
    np.testing.assert_array_equal(head['eyes']['centers'], centers)
    np.testing.assert_array_equal(head['triangles'], triangles)
    np.testing.assert_array_equal(head['uv'], vertices['uv'])
    with TemporaryDirectory() as temp:
        path = Path(temp)
        KasperBake.textures(SRC, path, head, True, None, character='utug')
        surface = dict(head, positions=vertices['p'])
        report = metrics(out, path, surface)
        UtugSkin.finish(surface, path)
        # Also reject edits in unrelated maps or a nondeterministic rebake.
        for name in ('body', 'body_n', 'face', 'face_n', 'face_r'):
            with Image.open(path/(name+'.png')) as a, Image.open(out/'utug'/(name+'.png')) as b:
                require(a.tobytes() == b.tobytes(), 'Unexpected atlas '+name)
    return report


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('out', type=Path, nargs='?', default=ROOT/'Content/PosadkaData')
    print(json.dumps(check(parser.parse_args().out), indent=2, allow_nan=False))
