"""Cross-check planted soles, stage-space travel and full mesh contacts from C++."""
import argparse
import filecmp
import json
from pathlib import Path

import numpy as np

from CarryContact import check, scan


def require(condition, message):
    if not condition:
        raise ValueError(message)


def trace(path, columns, duration):
    data = np.loadtxt(path, delimiter=',', skiprows=1)
    rates = (30, 60, 120)
    require(data.shape == (sum(int(duration*hz)+1 for hz in rates), columns)
            and np.isfinite(data).all(), 'Invalid data in '+path.name)
    by_rate = {hz: data[data[:, 0] == hz] for hz in rates}
    for hz, rows in by_rate.items():
        np.testing.assert_array_equal(rows[:, 1], np.arange(int(duration*hz)+1))
        np.testing.assert_allclose(rows[:, 2], rows[:, 1]/hz, atol=1.e-5, rtol=0.)
        np.testing.assert_allclose(rows[:, 2:], by_rate[120][::120//hz, 2:], atol=1.e-4, rtol=0.)
    return by_rate


def gait(root):
    feet = trace(root/'feet.csv', 13, 4.5)
    path = trace(root/'walk.csv', 23, 12.)
    summary = {}
    for rate, soles in feet.items():
        body = path[rate][:len(soles)]
        np.testing.assert_array_equal(body[:, :3], soles[:, :3])
        t = soles[:, 1]/rate
        np.testing.assert_allclose(body[0, 11:14], [-51., 0., -18.])
        np.testing.assert_allclose(path[rate][len(soles)-1:, 11:17], 0., atol=.0001)
        require(np.all(np.diff(body[:, 11]) >= -.0001), 'Root moved backwards')
        require(np.all(np.min(abs(soles[:, [3, 8]]), axis=1) < 1.), 'Neither foot on stage')
        result = {'samples': len(t)}
        for side, (name, start, end) in enumerate((('left', 1.5, 2.35), ('right', 2.8, 3.75))):
            height, drift = soles[:, 3+side*5:5+side*5].T
            ankle = body[:, 17+3*side:20+3*side]
            before, after = t <= start, t >= end
            lock = before | after
            # Combine the actual stage-space ankle error with the largest relative
            # displacement of a sole vertex. Neither component may hide the other.
            anchor = np.where(before[:, None], ankle[0], ankle[-1])
            bound = np.linalg.norm(ankle[lock]-anchor[lock], axis=1)*10.+drift[lock]
            require(bound.max() < .001 and np.max(abs(height[lock])) < 1., 'Support slip '+name)
            require(height.min() > -1. and 80. < height.max() < 85., 'Swing clearance '+name)
            require(np.all(np.diff(ankle[:, 0]) >= -.0001), 'Backwards swing '+name)
            np.testing.assert_allclose(ankle[-1]-ankle[0], [48., 0., 0.], atol=.0001)
            require(body[height.argmax(), 12]*(-1)**side > 10., 'Weight shift away from support')
            result[name] = dict(max_drift_bound_mm=float(bound.max()), peak_mm=float(height.max()),
                                lowest_mm=float(height.min()), travel_cm=float(ankle[-1, 0]-ankle[0, 0]))
        summary[rate] = result
    return summary


def inspect(data, poses, root):
    stills = root/'stills'
    for actor in ('utug', 'kasper'):
        require(filecmp.cmp(poses/('after-'+actor+'.bin'), stills/('000-'+actor+'.bin'), shallow=False),
                'Reference changed for '+actor)
    report = dict(steps=gait(root), poses={})
    for i in range(1, 7):
        key = f'{i:03d}'
        result = scan(data, stills, key)
        check(result, airborne={3: 0, 5: 1}.get(i))
        report['poses'][key] = result
    return report


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for field in ('data', 'poses', 'root'):
        cli.add_argument(field, type=Path)
    args = cli.parse_args()
    print(json.dumps(inspect(args.data, args.poses, args.root), indent=2, allow_nan=False))
