"""Check all 120 Hz body positions between the 24 Hz exposures."""
import argparse
import json
from pathlib import Path

import numpy as np
from scipy.spatial.transform import Rotation

from CarryFraming import unit
from CarryWalkFraming import margin
from CarryWalkSweep import _Rig, _near, _self, _margin


def inspect(data, poses, output):
    u = _Rig(data, 'utug')
    k = _Rig(data, 'kasper')
    positions = np.memmap(output/'body120.bin', dtype='<f4', mode='r').reshape(541, u.body_count, 3)
    path = np.loadtxt(output/'walk.csv', delimiter=',', skiprows=1)
    rows = path[path[:, 0] == 120][:541]
    np.testing.assert_array_equal(rows[:, 1], np.arange(541))
    eye, aim = rows[:, 3:6], rows[:, 6:9]
    forward = unit(aim-eye)
    right = unit(np.cross([0., 0., 1.], forward))
    axes = (forward, right, np.cross(forward, right))
    # The passenger's torso, trousers, shoes and hands are one rigid section.
    # Map both characters into final stage space to reuse its reference mesh.
    inverse = Rotation.from_euler('xyz', rows[:, 14:17], degrees=True).inv()
    passenger = k.read(poses/'after-kasper.bin')[:k.body_count]
    faces = k.faces[:k.body_faces]
    pivot = np.array([0., 0., 86.5])
    legs = u.faces[u.legs]
    clearance, border = 100., 1.
    for i, samples in enumerate(positions):
        if not np.isfinite(samples).all():
            raise ValueError('Nonfinite body positions')
        points = samples.astype(float)
        border = min(border, margin(points, eye[i:i+1], [a[i:i+1] for a in axes], rows[i:i+1, 9]))
        xyz = (inverse[i].apply(points-rows[i, 11:14]-pivot)+pivot)*10.
        lower = xyz[legs]
        low, high = lower.min((0, 1)), lower.max((0, 1))
        local = _near(xyz, u.faces[:u.body_faces], low, high)
        for region, pairs in _self(u, xyz, local).items():
            if pairs:
                raise ValueError(f'Frame {i}, {region}: {len(pairs)} crossings')
        nearby = _near(passenger, faces, low-100., high+100.)
        clearance = min(clearance, _margin(lower, passenger[faces[nearby]], 100.))
    if border < .05 or clearance < 1.:
        raise ValueError(f'Insufficient space, frame border {border}, body clearance {clearance} mm')
    return dict(samples=len(positions), hz=120, body_vertices=u.body_count, leg_crossings=0,
                clearance_lower_bound_mm=clearance, min_body_margin=border)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('data', 'poses', 'output'):
        parser.add_argument(key, type=Path)
    print(json.dumps(inspect(**vars(parser.parse_args())), indent=2, allow_nan=False))
