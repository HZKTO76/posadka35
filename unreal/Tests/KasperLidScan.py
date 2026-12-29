"""Compare two P35H exports and bound corner orientation throughout the blink."""
import argparse
import json
from pathlib import Path
import struct

import numpy as np

from KasperFaceMetrics import KasperBake


def decode(raw):
    pos = 36
    result = {}
    for name in KasperBake.SECTIONS:
        n, m, k = struct.unpack_from('<III', raw, pos)
        pos += 12
        layer = []
        for fmt, count in ((KasperBake.VERTEX, n), ('<u4', m), (KasperBake.KEY, k)):
            data = np.frombuffer(raw, fmt, count, pos)
            pos += data.nbytes
            layer.append(data)
        layer[1] = layer[1].reshape(-1, 3)
        result[name] = tuple(layer)
    if pos != len(raw):
        raise ValueError('Unexpected P35H length')
    return result


def deltas(layer):
    v, _, keys = layer
    dp, dn = np.zeros((2, len(v), 3))
    dp[keys['id']], dn[keys['id']] = keys['p'], keys['n']
    return dp, dn


def _min_cubic(a, b, c, d):
    # Endpoints and stationary points on the whole [0,1] interval.
    # Solve 3at²+2bt+c=0 using the product of roots near cancellation.
    best = np.minimum(d, a+b+c+d)
    disc = b*b-3.*a*c
    q = -b-np.copysign(np.sqrt(np.maximum(0., disc)), b)
    for num, den in ((q, 3.*a), (c, q)):
        t = np.divide(num, den, out=np.zeros_like(a), where=(den != 0.) & (disc >= 0.))
        t = np.clip(t, 0., 1.)
        best = np.minimum(best, ((a*t+b)*t+c)*t+d)
    return best


def envelope(layer):
    v, tri, _ = layer
    dp, dn = deltas(layer)
    p, n, t = (v[k].astype(float) for k in ('p', 'n', 't'))
    # N(t) and the edges are linear before normalisation. Hence each
    # corner's signed area along its normal is a cubic, including folds
    # which could turn inside out and back between two measured poses.
    a, b, c = (p[tri]*1000.).transpose(1, 0, 2)
    h, i, j = (dp[tri]*1000.).transpose(1, 0, 2)
    x, y, u, w = b-a, c-a, i-h, j-h
    f0, f2 = np.cross(x, y), np.cross(u, w)
    f1 = np.cross(u, y)+np.cross(x, w)

    def dot(m, f):
        return np.einsum('ijk,ik->ij', m[tri], f)

    low = _min_cubic(dot(dn, f2), dot(n, f2)+dot(dn, f1), dot(n, f1)+dot(dn, f0), dot(n, f0))
    # Find the closest approach to a pole of the projected UV tangent
    # independently of the azimuth constraint used in the exporter.
    t /= np.linalg.norm(t, axis=1, keepdims=True)
    a, b, c, q, r = [(x*y).sum(1) for x, y in ((n, n), (n, dn), (dn, dn), (n, t), (dn, t))]
    denom = r*b-q*c
    mid = np.divide(q*b-r*a, denom, out=np.zeros_like(a), where=denom != 0.).clip(0., 1.)
    axis = n+np.stack((np.zeros(len(v)), mid, np.ones(len(v))))[:, :, None]*dn
    axis /= np.linalg.norm(axis, axis=2, keepdims=True)
    clearance = np.linalg.norm(np.cross(axis, t), axis=2)
    return dict(min_signed_double_area_mm2=float(low.min()), opposed_corners=int((low <= 0.).sum()),
                min_tangent_projection=float(clearance.min()), triangles=len(tri),
                vertices=len(v), keys=len(layer[2]))


def compare(before, after):
    if before[:36] != after[:36]:
        raise ValueError('Model or eye centres changed')
    a, b = decode(before), decode(after)
    for name in a:
        if name != 'Face':
            for x, y in zip(a[name], b[name], strict=True):
                np.testing.assert_array_equal(x, y)
    v, i, _ = a['Face']
    w, j, _ = b['Face']
    original = np.full(len(w), -1)
    original[j] = i
    np.testing.assert_array_equal(original[j], i)
    np.testing.assert_array_equal(original[:len(v)], np.arange(len(v)))
    if len(w)-len(v) != 4 or (original < 0).any():
        raise ValueError('Unexpected eyelid split')
    for key in ('p', 'sign', 'colors', 'joints', 'weights', 'uv'):
        np.testing.assert_array_equal(v[key][original], w[key])
    old_dp, old_dn = deltas(a['Face'])
    dp, dn = deltas(b['Face'])
    np.testing.assert_array_equal(old_dp[original], dp)
    changed = (w['n'] != v['n'][original]).any(1)
    adjusted = (dn != old_dn[original]).any(1)
    np.testing.assert_array_equal(changed, (w['t'] != v['t'][original]).any(1))
    eyes = np.frombuffer(after, '<f4', count=6, offset=12).reshape(2, 3)
    radius = np.linalg.norm(w['p'][changed | adjusted, None]-eyes, axis=2).min(1).max()
    start, end = envelope(a['Face']), envelope(b['Face'])
    if not (radius < .023 and end['min_signed_double_area_mm2'] > 0.
            and end['min_tangent_projection'] > .2599):
        raise ValueError('Unstable eyelid frame')
    return dict(before=start, after=end, split_from=original[len(v):].tolist(),
                changed_rest=int(changed.sum()), changed_deltas=int(adjusted.sum()),
                max_eye_distance_mm=float(radius*1000.), bytes_added=len(after)-len(before))


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('root', type=Path)
    args = cli.parse_args()
    result = {}
    for look in ('Red', 'Grey'):
        files = [args.root/look/k/'runtime/kasper.rig' for k in ('Before', 'After')]
        result[look] = compare(*(f.read_bytes() for f in files))
        print(look, result[look])
    for item in ('runtime/kasper_seated.pose', 'kasper/face.png', 'kasper/face_n.png', 'kasper/face_r.png',
                 'kasper/body.png', 'kasper/body_n.png', 'kasper/melange/body.png', 'kasper/melange/body_n.png'):
        if (args.root/'Before'/item).read_bytes() != (args.root/'After'/item).read_bytes():
            raise ValueError('Unexpected change to '+item)
    out = args.root/'Report'
    out.mkdir(exist_ok=True)
    (out/'Fit.json').write_text(json.dumps(result, indent=2, allow_nan=False)+'\n')
