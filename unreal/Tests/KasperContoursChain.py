"""Check the 112 silver links in both poses after the P35H C++ conversion."""
import argparse
import json
from pathlib import Path

import numpy as np

from KasperFaceMetrics import packed
from KasperCurbTest import _linking
from KasperSpecsTest import _clearance, _bounds
from KasperSeatScan import _crossings


def necklace(folder):
    parts = packed(folder)
    raw = np.fromfile(folder/'neutral.bin', '<f4', offset=4).reshape(-1, 6)
    if len(raw) != sum(len(v) for v, _ in parts.values()) or not np.isfinite(raw).all():
        raise ValueError('Invalid C++ capture')
    mesh = {}
    start = 0
    for key, (vertices, _) in parts.items():
        sample = raw[start:start+len(vertices)]
        mesh[key] = sample[:, [1, 2, 0]]*[-10., 10., 10.]
        if key == 'Teeth':
            normals = sample[:, [4, 5, 3]]*[-1., 1., 1.]
        start += len(vertices)
    # Mouth, chain, optional zip pull. Both pieces of metal have U = -1.
    v, t = parts['Teeth']
    first = np.flatnonzero(v['uv'][:, 0] == -1.)[0]
    end = first+112*14*6
    points = mesh['Teeth'][first:end]
    tri = t[(t >= first).all(1) & (t < end).all(1)].astype(int)-first
    if len(tri) != 112*14*6*2 or not (v['uv'][first:end, 0] == -1.).all():
        raise ValueError('Unknown chain format')
    np.testing.assert_allclose(points, v['p'][first:end].astype(float)*1000., atol=.001, rtol=0.)
    links = _linking(points.reshape(112, 14, 6, 3).mean(2))
    np.testing.assert_array_equal(np.abs(links), np.ones(112))
    xyz = points[tri]
    a, b, c = xyz.transpose(1, 0, 2)
    normal = np.cross(b-a, c-a)
    area = np.linalg.norm(normal, axis=1)
    if area.min()*.5 <= .085:
        raise ValueError('Thin chain triangle')
    cosine = ((normal/area[:, None])[:, None]*normals[first:end][tri]).sum(2)
    if cosine.min() <= .3 or np.median(cosine.mean(1)) <= .8 or len(_crossings(points, tri)):
        raise ValueError('Faceting or intersections in the chain')
    pieces = xyz.reshape(112, -1, 3, 3)
    centre, radius = _bounds(pieces.reshape(112, -1, 3))
    close = (abs(centre[:, None]-centre) <= radius[:, None]+radius+.5).all(2)
    gap, i, j = min((_clearance(pieces[i], pieces[j], .5), int(i), int(j))
                    for i, j in zip(*np.where(np.triu(close, k=1))))
    clear = {k: float(_clearance(xyz, mesh[k][parts[k][1]], 1., vertex_edges=True))
             for k in ('Face', 'Body')}
    if min(gap, *clear.values()) <= .05:
        raise ValueError('Chain clearance under 0.05 mm')
    return dict(links=len(links), triangles=len(tri), min_corner_dot=float(cosine.min()),
                min_area_mm2=float(area.min()*.5), closest_pair=[i, j],
                clearance_lower_bound_mm=dict(links=float(gap), **clear))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('model', type=Path)
    parser.add_argument('out', type=Path)
    args = parser.parse_args()
    report = necklace(args.model)
    args.out.write_text(json.dumps(report, indent=2, allow_nan=False)+'\n')
    print(args.model, report)
