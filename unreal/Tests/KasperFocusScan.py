"""Compare both C++ gaze streams with the same head, lashes and blink timing."""
import argparse
import csv
from pathlib import Path

import numpy as np

from KasperEyeScan import ALIGNED, _capture
from KasperFaceMetrics import packed
from KasperGaze import _check_closed, _contact_counts


def check(root, out):
    model = root/'After'
    rig = packed(model)
    layers = ('Face', 'Lashes', 'Eyes')
    count = sum(len(rig[k][0]) for k in layers)
    frames = []
    for key in ('After.gaze', 'Focus.gaze'):
        data = np.fromfile(root/key, '<f4').reshape(35, 2+3*count)
        if not np.isfinite(data).all():
            raise ValueError('Nonfinite '+key)
        frames.append(data)
    rest, aimed = frames
    n = len(rig['Eyes'][0])
    np.testing.assert_array_equal(rest[:, :-3*n], aimed[:, :-3*n])
    centres = np.fromfile(model/'runtime/kasper.rig', '<f4', count=6, offset=12).reshape(2, 3)
    target = np.array(ALIGNED[0])[[1, 2, 0]]-centres
    poles = [np.flatnonzero(rig['Eyes'][0]['joints'][:, 0] == j)[0] for j in (25, 26)]
    rows = []
    for index, sample in enumerate(aimed):
        p = sample[2:].reshape(-1, 3)[:, [1, 2, 0]]*[-.01, .01, .01]
        cuts = np.cumsum([len(rig[k][0]) for k in layers[:-1]])
        face, lashes, eyes = [dict(positions=xyz, triangles=rig[k][1])
                              for k, xyz in zip(layers, np.split(p, cuts), strict=True)]
        if index == 0 and (root/'Focus/neutral.bin').exists():
            pose = _capture(root/'Focus/neutral.bin', rig)
            np.testing.assert_array_equal(pose['Eyes'], eyes['positions'])
            np.testing.assert_array_equal(pose['Face'], face['positions'])
        lashes['strand_ids'] = np.arange(len(lashes['triangles'])//4)
        embedded, free = _contact_counts(eyes, lashes)
        if embedded or free:
            raise ValueError(('Focused lash/cornea contact', index, embedded, free))
        time, blink = map(float, sample[:2])
        row = dict(time_s=round(time, 5), blink=round(blink, 6), root_contacts=embedded, free_contacts=free)
        for state, stream in zip(('default', 'focus'), frames, strict=True):
            points = stream[index, -3*n:].reshape(-1, 3)[poles][:, [1, 2, 0]]*[-.01, .01, .01]
            axis = points-centres
            errors = np.degrees(np.arctan2(np.linalg.norm(np.cross(axis, target), axis=1),
                                           (axis*target).sum(1)))
            if index == 0 and state == 'focus' and errors.max() >= .01:
                raise ValueError('Gaze misses portrait camera')
            for side, angle in zip('AB', errors, strict=True):
                row[state+'_deg_'+side] = round(float(angle), 6)
        if blink == 1.:
            for side, centre in zip('AB', centres, strict=True):
                _check_closed(face, eyes, centre, side, time)
        rows.append(row)
    if sum(row['blink'] == 1. for row in rows) != 8:
        raise ValueError('Incomplete blink sequence')
    with out.open('w', newline='') as handle:
        writer = csv.DictWriter(handle, fieldnames=rows[0].keys(), lineterminator='\n')
        writer.writeheader()
        writer.writerows(rows)
    print(rows[0])


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('root', type=Path)
    cli.add_argument('out', type=Path)
    check(**vars(cli.parse_args()))
