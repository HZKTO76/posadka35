"""Verify the complete clothing bake against C++ poses, not just generator arrays."""
import argparse
import json
from pathlib import Path

import numpy as np

from KasperFaceMetrics import packed, report
from KasperSpecsTest import _clearance


def require(test, what):
    if not test:
        raise ValueError(what)


def check(before, after):
    result = report(before, after)
    old, new = packed(before), packed(after)
    # Compare complete packed streams, including blink endpoints via C++ below.
    for name in ('Face', 'Lashes', 'Hair', 'Eyes', 'Glasses'):
        for a, b in zip(old[name], new[name]):
            np.testing.assert_array_equal(a, b)
    for name in ('face', 'face_n', 'face_r'):
        file = Path('kasper')/(name+'.png')
        require((before/file).read_bytes() == (after/file).read_bytes(), name)
    layers = {}
    for mode in ('neutral', 'closed'):
        stream = (after/(mode+'.bin')).read_bytes()
        require(stream[:4] == b'WALK', mode)
        data = np.frombuffer(stream, '<f4', offset=4).reshape(-1, 6)
        start = 0
        for name, (vertices, faces) in new.items():
            section = data[start:start+len(vertices)]
            # UE cm -> bind-space mm. Static layers must not move on blink.
            points = section[:, [1, 2, 0]].astype(float)*[-10., 10., 10.]
            if mode == 'closed' and name not in ('Face', 'Lashes'):
                np.testing.assert_array_equal(layers[name], points)
            else:
                layers[name] = points
            if mode == 'neutral':
                np.testing.assert_allclose(vertices['p'].astype(float)*1000., points, atol=.0001)
            start += len(vertices)
        require(start == len(data), 'pose length')
    # Split by actual UV charts, matching the material selections made in UE.
    vertices, t = new['Body']
    colors = vertices['colors'][:, 0]
    groups = {}
    for name, selector in [('strap', np.isin(colors, [148, 177])),
                           ('pouch', np.isin(colors, [103, 186])),
                           ('clothing', ~np.isin(colors, [148, 177, 103, 186]))]:
        faces = t[selector[t[:, 0]]]
        require(len(faces) and selector[faces].all(), name)
        groups[name] = layers['Body'][faces]
    require(len(groups['clothing']) == len(old['Body'][1]), 'body triangle count')
    metal, indices = new['Teeth']
    require((metal['uv'][:, 0] <= 0.).all(), 'detail mask')
    for name, selector in [('necklace', (metal['uv'][:, 0] == -1) & (layers['Teeth'][:, 1] > 1450.)),
                           ('slider', (metal['uv'][:, 0] == -1) & (layers['Teeth'][:, 1] < 1450.))]:
        faces = indices[selector[indices[:, 0]]]
        require(len(faces) and selector[faces].all(), name)
        groups[name] = layers['Teeth'][faces]
    result['triangles'] = {key: len(v) for key, v in groups.items()}
    distances = {}
    for one, two in [('strap', 'clothing'), ('strap', 'necklace'), ('pouch', 'clothing'),
                     ('pouch', 'strap'), ('slider', 'pouch'), ('necklace', 'clothing')]:
        gap = _clearance(groups[one], groups[two], 2.)
        require(gap > 0., 'collision '+one+' '+two)
        distances[one+'_'+two] = float(gap)
    result['cpp_lower_bounds_mm_capped_at_2'] = distances
    print(result['triangles'], distances)
    return result


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for k in ('before', 'after', 'out'):
        cli.add_argument(k, type=Path)
    args = cli.parse_args()
    args.out.write_text(json.dumps(check(args.before, args.after), indent=2)+'\n')
