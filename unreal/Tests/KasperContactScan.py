"""Measure both P35H face streams written by the PosadkaRig C++ path."""
import argparse
import csv
from pathlib import Path
import sys

import numpy as np

sys.path.insert(0, str(Path('Content/Python/Kasper').resolve()))
from KasperFaceMetrics import packed
from KasperContactTest import winding
from KasperStanceTest import crossings


def scan(folder, stream):
    vertex, tri = packed(folder)['Face']
    frames = np.fromfile(stream, dtype='<f4').reshape(33, len(vertex), 2, 3)
    if not np.isfinite(frames).all():
        raise ValueError('Non-finite P35H output')
    # Positions arrive in UE centimetres. Undo the axis mapping before
    # checking the original face winding and the decoded metre tolerance.
    frames = frames[:, :, :, [1, 2, 0]].astype(float)
    frames[:, :, :, 0] *= -1.
    frames[:, :, 0] *= .01
    np.testing.assert_allclose(frames[0, :, 0], vertex['p'], atol=2.e-7, rtol=0.)
    for step, frame in enumerate(frames):
        pos, normal = frame.transpose(1, 0, 2)
        pairs = crossings(dict(positions=pos, triangles=tri))
        area, dot, reversed_faces = winding(tri, pos, normal)
        yield dict(blink=step/32., intersections=len(pairs), reversed=reversed_faces,
                   min_area_mm2=round(area, 8), minimum_normal_dot=round(dot, 7))


def main(root, dest):
    rows = []
    for label in ('Before', 'After'):
        results = list(scan(root/label, root/(label+'.bin')))
        rows.extend(dict(model=label, **row) for row in results)
        print(label, 'open/half/closed',
              [(r['intersections'], r['reversed']) for r in results[::16]],
              'minimum area', min(r['min_area_mm2'] for r in results),
              'minimum normal dot', min(r['minimum_normal_dot'] for r in results))
    with dest.open('w', newline='') as handle:
        writer = csv.DictWriter(handle, fieldnames=list(rows[0]), lineterminator='\n')
        writer.writeheader()
        writer.writerows(rows)
    if any(r['intersections'] or r['reversed'] or r['min_area_mm2'] <= .004
           for r in rows if r['model'] == 'After'):
        raise ValueError('Face contact regression, inspect '+str(dest))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('root', 'dest'):
        parser.add_argument(key, type=Path)
    main(**vars(parser.parse_args()))
