"""Project the C++ body on the same sensor as KasperSeatedPreview.room.

The numbers refer to model geometry, not measurements of a photograph.
"""
import argparse
import json
from pathlib import Path

import numpy as np

from KasperSeatScan import _read


def project(p, camera):
    # Convert P35H millimetres to Blender world metres and project with
    # Blender's automatic sensor fit (36 mm on the longer dimension).
    position, target, lens, width, height = camera
    forward = np.subtract(target, position)
    forward /= np.linalg.norm(forward)
    right = np.cross(forward, [0., 0., 1.])
    right /= np.linalg.norm(right)
    up = np.cross(right, forward)
    rays = p[:, [2, 0, 1]]*.001-position
    depth = rays@forward
    if depth.min() <= 0.:
        raise ValueError('Portrait camera intersects pose')
    focal = lens*max(width, height)/36.
    return np.column_stack((width*.5+focal*(rays@right)/depth, height*.5-focal*(rays@up)/depth))


def envelope(flat, tri, column):
    """Return the merged filled intervals along a vertical sensor line."""
    x = flat[tri, 0]
    active = tri[(x.min(1) <= column) & (x.max(1) > column)]
    a = flat[active]
    b = np.roll(a, 1, axis=1)
    cuts = (a[:, :, 0] > column) != (b[:, :, 0] > column)
    a, b = a[cuts], b[cuts]
    y = a[:, 1]+(b[:, 1]-a[:, 1])*(column-a[:, 0])/(b[:, 0]-a[:, 0])
    bands = []
    for lo, hi in sorted(map(tuple, np.sort(y.reshape(-1, 2), axis=1))):
        if bands and lo <= bands[-1][1]+1.e-6:
            bands[-1][1] = max(bands[-1][1], hi)
        else:
            bands.append([lo, hi])
    return bands


def silhouette(folder, camera):
    _, tri, p, _, _, _ = _read(folder)
    flat = project(p, camera)
    w, h = camera[-2:]
    report = {}
    for percent in (10, 15, 80, 85, 90, 95):
        # On the high shoulder, only the jersey should set the contour.
        intervals = envelope(flat, tri, percent*w*.01)
        gaps = sum(max(0., min(h, lo)-max(.55*h, end))
                   for (_, end), (lo, _) in zip(intervals, intervals[1:]))
        report[str(percent)] = dict(top_pct=round(float(100.*intervals[0][0]/h), 3),
                                    opening_px=round(float(gaps), 3))
    return report


def measure(before, after, camera):
    return dict(camera=camera, units='Column and top in percent, openings in lower 45% of sensor in pixels',
                standing=silhouette(before, camera), seated=silhouette(after, camera))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('before', 'after', 'pairs'):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    data = json.loads((args.pairs/'Pairs.json').read_text())
    camera = data['after']['render']['views']['room']['camera']
    results = measure(args.before, args.after, camera)
    (args.pairs/'Silhouette.json').write_text(json.dumps(results, indent=2)+'\n')
    print(results)
