"""Inspect the packed Utug eye layer after baking. Run from unreal/."""
import argparse
from pathlib import Path
import struct

import numpy as np

from UtugSource import ROOT, SRC, read_layer
import KasperEyes
import KasperHead


def check(data):
    source = KasperHead.decode(SRC/'utug_cine.json')['eyes']
    original = KasperEyes.build(source)
    with (data/'runtime/utug.rig').open('rb') as stream:
        np.testing.assert_equal(struct.unpack('<4sII', stream.read(12)), (b'P35H', 2, 7))
        centers = np.fromfile(stream, '<f4', 6).reshape(2, 3)
        for _ in range(3):
            read_layer(stream)
        eye, tri, keys = read_layer(stream)
    np.testing.assert_array_equal(centers, source['centers'])
    np.testing.assert_array_equal(tri, original['triangles'])
    np.testing.assert_equal(len(keys), 0)
    for field, name in [('p', 'positions'), ('n', 'normals'), ('joints', 'joints'),
                        ('weights', 'weights'), ('uv', 'uv')]:
        np.testing.assert_array_equal(eye[field], original[name])

    for side, center in enumerate(centers):
        globe = eye[eye['joints'][:, 0] == 25+side]
        normal = globe['n'][0].astype(float)
        points = 1000.*(globe['p'].astype(float)-center)
        radius = np.linalg.norm(np.cross(points, normal), axis=1)
        rgb = globe['colors'][:, :3].astype(float)
        film = globe['colors'][:, 3]/255.
        stroma = (radius > 3.5) & (radius < 4.65)
        rim = (radius > 5.6) & (radius < 5.8)
        red, green, blue = rgb[stroma].mean(0)
        if not (8. < red < green < blue < 26. and 1.4 < blue/red < 2.
                and 2. < rgb[stroma, 1].std() < 5.
                and rgb[rim, 1].mean() < green*.35):
            raise ValueError('Iris colour, fibre contrast or limbal ring')
        if not (.12 < film.min() < .16 and .20 < film.max() < .24
                and np.ptp(film[radius < 5.9]) == 0.):
            raise ValueError('Expected continuous corneal film')
        # Halfway between pupil and stroma in the averaged radial profile.
        r, labels = np.unique(radius.round(3), return_inverse=True)
        profile = np.bincount(labels.ravel(), weights=rgb[:, 1])/np.bincount(labels.ravel())
        i = np.flatnonzero(profile > (green+profile[0])*.5)[0]
        diameter = 2.*np.interp((green+profile[0])*.5, profile[i-1:i+1], r[i-1:i+1])
        if not 4.05 < diameter < 4.35:
            raise ValueError('Pupil size out of range')
        print(f'eye {side+25}: pupil {diameter:.3f} mm, linear RGB8 {red:.1f} {green:.1f} {blue:.1f}, '
              f'roughness {film.min():.3f}..{film.max():.3f}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('data', type=Path, nargs='?', default=ROOT/'Content/PosadkaData')
    check(parser.parse_args().data)
