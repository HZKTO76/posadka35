"""Hair projection cost before occlusion. No estimate of GPU time or actual TSR."""
import csv
import json
from pathlib import Path

import numpy as np

from KasperFaceMetrics import packed
from KasperSeatProjection import project


def _area(vertices):
    # Twice the area of the fan about the first vertex.
    a = vertices[..., 1:-1, :]-vertices[..., :1, :]
    b = vertices[..., 2:, :]-vertices[..., :1, :]
    return .5*np.abs(np.sum(a[..., 0]*b[..., 1]-a[..., 1]*b[..., 0], axis=-1))


def _clip(triangle, size):
    points = list(triangle)
    for axis, edge, side in ((0, 0., 1.), (0, size[0], -1.), (1, 0., 1.), (1, size[1], -1.)):
        poly = []
        for a, b in zip(points, points[1:]+points[:1]):
            u = (a[axis]-edge)*side
            v = (b[axis]-edge)*side
            if u >= 0.:
                poly.append(a)
            if (u >= 0.) != (v >= 0.):
                poly.append(a+(b-a)*(u/(u-v)))
        if len(poly) < 3:
            return 0.
        points = poly
    return _area(np.asarray(points))


def _measure(points, tri, end, penultimate, size):
    v = points[tri]
    low, high = v.min(1), v.max(1)
    visible = ((high > 0.) & (low < size)).all(1)
    full = ((low >= 0.) & (high <= size)).all(1)
    area = _area(v[full]).sum()+sum(_clip(t, size) for t in v[visible & ~full])
    # The terminal edge may be oblique to the screen-space direction of
    # growth. Only its perpendicular component contributes to thickness.
    left, right = points[end], points[end+1]
    centre = .5*(left+right)
    axis = centre-.5*(points[penultimate]+points[penultimate+1])
    length = np.linalg.norm(axis, axis=1)
    in_frame = (length > 1.e-8) & ((centre >= 0.) & (centre < size)).all(1)
    if not in_frame.any():
        raise ValueError('View misses the haircut')
    cross = (right-left)*axis[:, ::-1]
    widths = np.abs(cross[in_frame, 0]-cross[in_frame, 1])/length[in_frame]
    return dict(sum_px2=round(float(area), 2), tips=int(in_frame.sum()),
                median_width_px=round(float(np.median(widths)), 5),
                below_one_px=int((widths < 1.).sum()), below_quarter_px=int((widths < .25).sum()))


def rows(path, views):
    parts = packed(path)
    total = sum(len(v) for v, _ in parts.values())
    start = sum(len(v) for v, _ in list(parts.values())[:list(parts).index('Hair')])
    raw = np.fromfile(path/'neutral.bin', '<f4', offset=4).reshape(total, 6)
    count = 8219*8+288*12
    hair, tri = parts['Hair']
    data = raw[start:start+count, [1, 2, 0]].astype(float)*[-10., 10., 10.]
    np.testing.assert_allclose(data, hair['p'][:count]*1000., atol=.0002, rtol=0.)
    tri = tri[:8219*6+288*12]
    # Read final span via shared indices, including the 288 nine-span strips.
    end = np.arange(8219)*8+6
    earlier = np.full(count, -1, dtype=int)
    earlier[tri[::2, 2]] = tri[::2, 0]
    if (earlier[end] < 0).any():
        raise ValueError('Missing terminal span')
    for name, record in views.items():
        camera = record['camera']
        xy = project(data, camera)
        pixels = np.array(camera[-2:])
        # Preserve vertical field of view when fitting 16:9. This is a
        # hypothetical output resolution, independent of the render scale.
        for size in (pixels, np.array([2560, 1440])):
            uv = (xy-.5*pixels)*(size[1]/pixels[1])+.5*size
            yield dict(model=path.name, view=name, width=size[0], height=size[1],
                       **_measure(uv, tri, end, earlier[end], size))


def report(root):
    folder = root/'Report'
    sources = json.loads((folder/'Pairs.json').read_text())
    records = []
    for label in ('Before', 'After'):
        records.extend(rows(root/label, sources[label.lower()]['render']['views']))
    with (folder/'Footprint.csv').open('w', newline='') as f:
        out = csv.DictWriter(f, fieldnames=list(records[0]), lineterminator='\n')
        out.writeheader()
        out.writerows(records)


if __name__ == '__main__':
    import sys
    report(Path(sys.argv[1]))
