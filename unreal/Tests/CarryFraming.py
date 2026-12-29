"""Project the visible head layers along the UE camera path from Tests/Carry.cpp."""
import argparse
import json
from pathlib import Path

import numpy as np
from scipy.spatial import ConvexHull

from UtugSource import read_layer
from KasperBake import SECTIONS


def heads(data, poses, actor):
    points = []
    with (data/'runtime'/(actor+'.rig')).open('rb') as rig, (poses/('after-'+actor+'.bin')).open('rb') as pose:
        rig.seek(36)
        if pose.read(4) != b'WALK':
            raise ValueError(actor)
        for name in SECTIONS:
            vertices, _, _ = read_layer(rig)
            coords = np.fromfile(pose, '<f4', len(vertices)*6).reshape(len(vertices), 6)[:, :3]
            if name not in ('Body', 'Glasses'):
                points.append(coords)
    # A perspective extremum of a hull entirely in front of the camera
    # occurs at a vertex. Includes hair, eyes, lashes, mouth and the chain.
    cloud = np.vstack(points).astype(float)
    return cloud[ConvexHull(cloud).vertices]


def unit(v):
    return v/np.linalg.norm(v, axis=1)[:, None]


def margin(head, frames):
    eye, aim = frames[:, 3:6], frames[:, 6:9]
    forward = unit(aim-eye)
    right = unit(np.cross([0., 0., 1.], forward))
    up = np.cross(forward, right)

    def project(axis):
        return axis @ head.T - (axis*eye).sum(1)[:, None]

    depth = project(forward)
    if depth.min() <= 0.:
        raise ValueError('Camera entered head hull')
    tangent = np.tan(np.deg2rad(frames[:, 10])*.5)
    if not np.allclose(tangent, 18./frames[:, 9]):
        raise ValueError('Unexpected horizontal FOV')
    view = np.maximum(abs(project(right)), abs(project(up))*2.39)
    edges = .5-.5*(view/depth/tangent[:, None]).max(1)
    if not np.all(edges >= .05):
        raise ValueError('Head outside safe area')
    return float(edges.min())


def check(data, poses):
    trace = np.loadtxt(poses/'camera.csv', skiprows=1, delimiter=',')
    full = trace[trace[:, 0] == 120]
    if not np.isfinite(trace).all() or len(full) != 1441:
        raise ValueError('Invalid trace')
    hulls = {actor: heads(data, poses, actor) for actor in ('utug', 'kasper')}
    result = {}
    for hz in (30, 60, 120):
        rows = trace[trace[:, 0] == hz]
        np.testing.assert_array_equal(rows[:, 1], np.arange(12*hz+1))
        np.testing.assert_allclose(rows[:, 2:], full[::120//hz, 2:], rtol=0., atol=.0001)
        result[hz] = dict(samples=len(rows), minimum_margin={
            actor: margin(hull, rows) for actor, hull in hulls.items()})
    return result


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('data', type=Path)
    cli.add_argument('poses', type=Path)
    args = cli.parse_args()
    print(json.dumps(check(args.data, args.poses), indent=2, allow_nan=False))
