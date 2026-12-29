"""Project the C++ carry and walking shoe bounds through the 2.39:1 rehearsal camera."""
import argparse
import itertools
import json
from pathlib import Path

import numpy as np
from scipy.spatial import ConvexHull
from scipy.spatial.transform import Rotation

from CarryFraming import heads, unit
from UtugSource import read_layer


def body(data, poses, name):
    with (data/'runtime'/(name+'.rig')).open('rb') as rig, (poses/('after-'+name+'.bin')).open('rb') as pose:
        rig.seek(36)
        if pose.read(4) != b'WALK':
            raise ValueError(name)
        vertices, _, _ = read_layer(rig)
        points = np.fromfile(pose, '<f4', len(vertices)*6).reshape(len(vertices), 6)[:, :3]
        if name == 'utug':
            legs = (vertices['joints'] >= 13) & (vertices['joints'] <= 20)
            points = points[~(legs & (vertices['weights'] > 0)).any(1)]
    return points[ConvexHull(points).vertices].astype(float)


def margin(points, eye, axes, lens):
    def project(axis):
        return axis @ points.T - (axis*eye).sum(1)[:, None]

    depth = project(axes[0])
    if not np.all(depth > 0.):
        raise ValueError('Projection behind the camera')
    edge = np.maximum(abs(project(axes[1])), abs(project(axes[2]))*2.39)
    return float((.5 - lens/36.*(edge/depth).max(1)).min())


def measure(rows, hulls, hz):
    eye, aim, lens = rows[:, 3:6], rows[:, 6:9], rows[:, 9]
    forward = unit(aim-eye)
    right = unit(np.cross([0., 0., 1.], forward))
    axes = (forward, right, np.cross(forward, right))
    np.testing.assert_allclose(np.tan(np.deg2rad(rows[:, 10])*.5), 18./lens, atol=.00001)
    # Transform the entire camera basis into the pair's frame. Reconstructing
    # 'up' afterwards would lose the relative roll of the two characters.
    inverse = Rotation.from_euler('xyz', rows[:, 14:17], degrees=True).inv()
    pivot = [0., 0., 86.5]
    origin = inverse.apply(eye-pivot-rows[:, 11:14])+pivot
    basis = [inverse.apply(a) for a in axes]
    wide = int(4.5*hz)+1
    margins = {}
    for name, points in hulls.items():
        n = len(rows) if name.endswith('head') else wide
        margins[name] = margin(points, origin[:n], [a[:n] for a in basis], lens[:n])
    # Separate ankle tracks in world cm. The boxes include the soles and
    # extend past both the heel and toe of the two shoes in the P35H pose.
    corners = np.array(list(itertools.product((-11., 24.), (-12., 12.), (-11., 7.))))
    for name, column in [('left_shoe_box', 17), ('right_shoe_box', 20)]:
        margins[name] = margin(corners, eye[:wide]-rows[:wide, column:column+3],
                               [a[:wide] for a in axes], lens[:wide])
    if min(margins.values()) < .05:
        raise ValueError(f'Framing margin below 5% at {hz} Hz: {margins}')
    speed = hz*np.linalg.norm(np.diff(eye, axis=0), axis=1)
    turn = hz*np.degrees(2.*np.arcsin(np.linalg.norm(np.diff(forward, axis=0), axis=1)*.5))
    zoom = hz*abs(np.diff(rows[:, 10]))
    if speed.max() > 100. or turn.max() > 20. or zoom.max() > 30.:
        raise ValueError('Discontinuous camera move')
    return dict(samples=len(rows), wide_samples=wide, min_margin=margins,
                max_cm_s=float(speed.max()), max_turn_deg_s=float(turn.max()),
                max_fov_deg_s=float(zoom.max()))


def check(data, poses, path):
    fields = ('hz,frame,time,x,y,z,aim_x,aim_y,aim_z,lens_mm,hfov_deg,'
              'rx,ry,rz,roll,pitch,yaw,lx,ly,lz,dx,dy,dz').split(',')
    with path.open() as stream:
        names = stream.readline().strip().split(',')
        trace = np.loadtxt(stream, delimiter=',', usecols=[names.index(k) for k in fields])
    if not np.isfinite(trace).all() or len(trace) != 2523:
        raise ValueError('Invalid walk trace')
    full = trace[trace[:, 0] == 120]
    hulls = {}
    for name in ('utug', 'kasper'):
        hulls[name+'_head'] = heads(data, poses, name)
        hulls[name+'_body'] = body(data, poses, name)
    result = {}
    for hz in (30, 60, 120):
        rows = trace[trace[:, 0] == hz]
        np.testing.assert_array_equal(rows[:, 1], np.arange(12*hz+1))
        np.testing.assert_allclose(rows[:, 2], rows[:, 1]/hz, atol=.00001)
        np.testing.assert_allclose(rows[:, 2:], full[::120//hz, 2:], rtol=0., atol=.0001)
        # End on the two previously photographed camera marks and hold.
        np.testing.assert_allclose(rows[int(7.5*hz), 3:10], [270, 246, 254, 31, -11, 129, 48])
        np.testing.assert_allclose(rows[int(10.5*hz):, 3:10]-[226, 155, 232, 26.5, -25.5, 152, 76], 0., atol=.0001)
        result[hz] = measure(rows, hulls, hz)
    return result


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('data', 'poses', 'trace'):
        cli.add_argument(key, type=Path)
    args = cli.parse_args()
    print(json.dumps(check(args.data, args.poses, args.trace), indent=2, allow_nan=False))
