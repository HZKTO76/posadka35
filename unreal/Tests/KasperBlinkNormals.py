"""Measure local normal folds in 33 C++ poses using the fixed aligned camera."""
import argparse
import csv
from pathlib import Path

import numpy as np

from KasperContoursScan import _normals
from KasperEyeScan import ALIGNED
from KasperFaceMetrics import packed
from KasperSeatProjection import project


def negative_fraction(weights):
    """Area of the negative side of a linear field on each nondegenerate triangle."""
    low, middle, high = np.sort(weights, axis=1).T
    result = np.zeros(len(weights))
    result[high < 0.] = 1.
    # The zero line cuts a triangle from the lone negative or positive
    # corner. Multiply the two edge ratios to get its fraction of area.
    single = (low < 0.) & (middle >= 0.)
    double = (middle < 0.) & (high >= 0.)
    a, b, c = low[single], middle[single], high[single]
    result[single] = a*a/((a-b)*(a-c))
    a, b, c = low[double], middle[double], high[double]
    result[double] = 1.-c*c/((c-a)*(c-b))
    return result


def measure(folder):
    vertex, tri = packed(folder)['Face']
    frames = np.fromfile(folder.with_suffix('.bin'), dtype='<f4').reshape(33, len(vertex), 2, 3)
    frames = frames[:, :, :, [1, 2, 0]].astype(float)
    frames[:, :, :, 0] *= -1.
    origin = np.array(ALIGNED[0])[[1, 2, 0]]*1000.
    axis = np.array(ALIGNED[1])[[1, 2, 0]]*1000.-origin
    for i, frame in enumerate(frames):
        p, n = frame.transpose(1, 0, 2)
        p = p*10.
        f, _ = _normals(p, tri)
        dot = (f[:, None]*n[tri]).sum(2)
        bad = dot <= 0.
        active = bad.any(1)
        ids = tri[active]
        front = (f[active]*(origin-p[ids[:, 0]])).sum(1) > 0.
        # Perspective-correct interpolation divides the corner weights
        # by depth. The common positive denominator preserves the sign.
        depth = (p-origin)@axis
        fraction = negative_fraction(dot[active]/depth[ids])
        a, b, c = project(p, ALIGNED)[ids].transpose(1, 0, 2)
        area = .5*np.abs(np.linalg.det(np.stack((b-a, c-a), axis=1)))*fraction
        yield dict(model=folder.name, blink=i/32., corners=int(bad.sum()),
                   below_eyes=int((p[tri[bad], 1] < 1640.).sum()),
                   min_average=round(float(dot.mean(1).min()), 7),
                   projected_px2=round(float(area.sum()), 8),
                   front_px2=round(float(area[front].sum()), 8))


def run(root, dest):
    before, after = (list(measure(root/name)) for name in ('Before', 'After'))
    with dest.open('w', newline='') as handle:
        writer = csv.DictWriter(handle, fieldnames=before[0], lineterminator='\n')
        writer.writeheader()
        writer.writerows(before+after)
    for a, b in zip(before, after):
        if b['below_eyes'] or b['corners'] != a['corners']-a['below_eyes'] or b['min_average'] <= 0.:
            raise ValueError('Unexpected corner normals at blink '+str(b['blink']))
    print(root, 'max front projection in px², without occlusion', max(row['front_px2'] for row in after))


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('root', type=Path)
    cli.add_argument('dest', type=Path)
    run(**vars(cli.parse_args()))
