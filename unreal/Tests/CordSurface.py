"""Independent P35M inspection at full tear. Units are local cm before wheel scaling.
python3 Tests/CordSurface.py Saved/Cord/sources Saved/Cord/cut --angle 0 > Saved/Cord/check.csv
The two inputs contain CordSource's tyre catalogue and the corresponding cuts.
CPU vertex displacement is from TyreSurface, with no Unreal renderer required.
"""
import argparse
import csv
from pathlib import Path
import struct
import sys

import numpy as np
from scipy.spatial import cKDTree

from TyreSurface import offset


def parts(path):
    data = path.read_bytes()
    magic, version, count = struct.unpack_from('<4sII', data)
    if (magic, version) != (b'P35M', 1):
        raise ValueError(path)
    pos = 12
    for _ in range(count):
        material, nv, ni = struct.unpack_from('<III', data, pos)
        pos += 12
        v = np.frombuffer(data, '<f4', nv*9, pos).reshape(-1, 9)[:, :8].astype(float)
        alpha = np.frombuffer(data, 'u1', nv*36, pos).reshape(-1, 36)[:, -1]
        pos += nv*36
        f = np.frombuffer(data, '<u4', ni, pos).reshape(-1, 3)
        pos += ni*4
        if not np.isfinite(v).all() or f.max() >= nv:
            raise ValueError(path)
        yield material, v, alpha, f
    if pos != len(data):
        raise ValueError(path)


def height(tris, xz):
    """Axial ray intersections, on a single side only. Return NaN through holes."""
    a, b, c = tris.transpose(1, 0, 2)
    u, v = b-a, c-a
    det = u[:, 0]*v[:, 2]-u[:, 2]*v[:, 0]
    lo, hi = tris.min(axis=1), tris.max(axis=1)
    out = np.full(len(xz), np.nan)
    for first in range(0, len(xz), 128):
        x, z = xz[first:first+128].T[:, :, None]
        i, j = np.nonzero((x >= lo[:, 0]-1.e-5) & (x <= hi[:, 0]+1.e-5) &
                          (z >= lo[:, 2]-1.e-5) & (z <= hi[:, 2]+1.e-5) & (abs(det) > 1.e-12))
        dx, dz = x[i, 0]-a[j, 0], z[i, 0]-a[j, 2]
        s = (dx*v[j, 2]-dz*v[j, 0])/det[j]
        t = (dz*u[j, 0]-dx*u[j, 2])/det[j]
        hit = (s >= -1.e-5) & (t >= -1.e-5) & (s+t <= 1.00001)
        out[first+i[hit]] = (a[j, 1]+s*u[j, 1]+t*v[j, 1])[hit]
    return out


def normals(tris):
    # P35M clockwise winding.
    a, b, c = tris.transpose(1, 0, 2)
    return np.cross(c-a, b-a)


def footprint(points, faces, down, angle, side, flange, stamped, clearance):
    # Compare the compressed outer skin to its own unloaded geometry.
    # Turns at the shoulder are reported even where the fold hides them.
    floor = flange+clearance
    chosen = faces[(points[:, [0, 2]] @ down)[faces].max(axis=1) > flange-4.6]
    used, index = np.unique(chosen, return_inverse=True)
    index = index.reshape(-1, 3)
    p = points[used]
    q = p+offset(p, 28.48-floor, 1., angle, side, flange, down, stamped, side, angle, 1.)
    n = normals(q[index])
    valid = np.linalg.norm(n, axis=1) > 1.e-10
    turns = ((n*normals(p[index])).sum(axis=1) < 0.) & valid
    height = q[:, [0, 2]] @ down
    contact = (abs(p[:, 1]) <= 7.) & (abs(height-floor) < 1.e-6)
    return int((~valid).sum()), int(turns.sum()), round(abs(height.max()-floor)*10., 7), int(contact.sum())


def inspect(row, before, after, angle, clearance=.35):
    name, slot, ink = row['name'], int(row['slot']), int(row['print_slot'])
    side, flange = int(row['side']), float(row['flange'])
    old, new = list(parts(before)), list(parts(after))
    mat, orig, _, src = old[slot]
    _, v, alpha, f = new[slot]
    if [x[0] for x in old] != [x[0] for x in new] or np.any(np.ptp(alpha[f], axis=1)):
        raise ValueError('material slots or mixed triangle tags')
    tags = alpha[f[:, 0]]
    wall, cord = f[tags == 251], f[tags == 250]
    if not len(wall) or not len(cord) or not np.isin(tags, (250, 251, 255)).all():
        raise ValueError('missing wall, threads or unexpected tags')

    p, q = orig[:, :3], v[:, :3]
    radial = np.array([np.cos(angle), np.sin(angle)])
    tangent = np.array([-radial[1], radial[0]])
    h = 28.48-flange
    r0 = flange+(.47 if mat == 1 and 20. < flange < 21. else .53)*h

    def window(points, indices):
        # Keep whole triangles overlapping the region, even across UV seams.
        xz = points[:, [0, 2]]
        x = xz@radial-r0
        z = xz@tangent+.52*x
        def overlaps(values, half):
            t = values[indices]
            return (t.min(axis=1) < half) & (t.max(axis=1) > -half)
        return overlaps(x, .3*h) & overlaps(z, 1.8)

    # Use only the original casing as support. Exclude raised lettering, the
    # mould rings and the extra shoulder blocks on Niva before interpolating.
    idx = src[window(p, src)]
    idx = idx[(side*p[idx, 1]).min(axis=1) > 0.]
    if mat == 1:
        u = orig[idx, 6]
        relief = (abs(u.min(axis=1)+12.79) < .005) & (abs(u.max(axis=1)+12.60) < .005)
        lug = (abs(u+12.79) < .005).all(axis=1)
        idx = idx[~relief & ~lug]
    casing = p[idx]
    w = q[wall]
    unique, ids = np.unique(w.reshape(-1, 3), axis=0, return_inverse=True)
    ids = ids.reshape(-1, 3)
    # Only the two free boundaries of the curled laminate are required
    # to lie on the same axial generators. The intermediate plies turn in.
    # The flap may rise along Y. Locate the boundaries by shared XZ,
    # independently of the height of the undamaged casing.
    _, ix, num = np.unique(unique[:, [0, 2]], axis=0, return_inverse=True, return_counts=True)
    ix = ix.ravel()
    maximum = np.full(len(num), -np.inf)
    np.maximum.at(maximum, ix, side*unique[:, 1])
    minimum = np.full(len(num), np.inf)
    np.minimum.at(minimum, ix, side*unique[:, 1])
    boundary = maximum[ix]-minimum[ix] > .3
    # Adjacent triangles can differ by one float ULP at a UV split.
    upper = boundary & (abs(side*unique[:, 1]-maximum[ix]) < 1.e-5)
    lower = boundary & (abs(side*unique[:, 1]-minimum[ix]) < 1.e-5)
    edges = np.stack((ids, np.roll(ids, -1, axis=1)), axis=2).reshape(-1, 2)
    rim = unique[edges[upper[edges].all(axis=1)]]
    base = unique[edges[lower[edges].all(axis=1)]]
    if not len(rim) or len(base) != len(rim) or 8*len(rim) != len(wall):
        raise ValueError('missing top or bottom contour')
    # Float round-off at the angular seam can split identical positions.
    # Pair full edges, not just individual vertices. Winding is reversed.

    def match(query, pool):
        return cKDTree(pool.reshape(len(pool), -1)).query(query.reshape(len(query), -1))[1]

    reverse = base[:, ::-1, :]
    order = match(rim[:, :, [0, 2]], reverse[:, :, [0, 2]])
    foot = reverse[order].reshape(-1, 3)
    top = rim.reshape(-1, 3)
    thick = side*(top[:, 1]-foot[:, 1])
    axial = np.linalg.norm((top-foot)[:, [0, 2]], axis=1).max()
    end = max(cKDTree(rim[:, k]).query(rim[:, 1-k])[0].max() for k in (0, 1))
    join = f[(tags == 255) & window(q, f)]
    outer = q[np.stack((np.roll(join, -1, axis=1), join), axis=2).reshape(-1, 2)]
    anchor = outer[match(rim, outer)].reshape(-1, 3)
    edge = np.linalg.norm(top-anchor, axis=1).max()

    # Axial probes across the open centre. Include all remaining embossed
    # letters, ink and the wall itself, but not individual loose threads.
    probes = np.linspace(-.10, .10, 13)*h
    rays = (r0+probes[:, None])*radial-.52*probes[:, None]*tangent
    front = [q[join]]
    ink_wrong = 0
    if ink >= 0:
        _, paint, _, faces = new[ink]
        paint_ids = faces[window(paint, faces)]
        front.append(paint[paint_ids, :3])
        ink_wrong = np.sum((normals(front[-1])*paint[paint_ids, 3:6].mean(axis=1)).sum(axis=1) <= 0.)
    surface = np.concatenate(front+[w])
    surface = surface[(side*surface[:, :, 1]).min(axis=1) > 0.]
    blocked = np.isfinite(height(surface, rays)).sum()

    def back(points, indices):
        back_faces = indices[(side*points[indices, 1]).max(axis=1) < 0.]
        # Exact geometric comparison, allowing a different face order.
        raw = np.ascontiguousarray(points[back_faces].reshape(-1, 9))
        return np.sort(raw.view('V72').ravel())
    opposite = back(p, src)
    intact = len(opposite) > 0 and np.array_equal(opposite, back(q, f))
    new_faces = f[tags != 255]
    normal = normals(q[new_faces])
    wrong = np.sum((normal*v[new_faces, 3:6].mean(axis=1)).sum(axis=1) <= 0.)
    skin_wrong = np.sum((normals(q[join])*v[join, 3:6].mean(axis=1)).sum(axis=1) <= 0.)

    # Open in the air, unseated outer bead, both signs of slip, then a
    # loaded contact patch. Compression can flatten the projected opening.
    span = max(0., h-clearance)
    vertex, index = np.unique(new_faces, return_inverse=True)
    index = index.reshape(-1, 3)
    points = np.concatenate([top, foot, anchor, q[vertex]])
    zero = turned = folded = 0
    min_depth, max_gap, collapsed = 100., 0., 0
    runs = ((tangent, 0., 0.), (-radial, span, side), (tangent, .7*span, -side), (radial, span, side))
    for down, drop, shift in runs:
        warped = points+offset(points, drop, 1., angle, side, flange, down, mat == 1, shift, angle, 1.)
        a, b, c = np.split(warped[:3*len(top)], 3)
        now = normals(warped[3*len(top):][index])
        zero += np.sum(np.linalg.norm(now, axis=1) <= 1.e-12)
        # Turning more than 90 degrees inside the flattened contact patch
        # is reported separately. A turn does not imply a self-intersection.
        turns = (normal*now).sum(axis=1) < 0.
        if turns.any():
            moved = warped[3*len(top):][index[turns]]
            floor = 28.48-drop
            flat = np.max(abs(moved[:, :, [0, 2]]@down-floor), axis=1) < 1.e-7
            folded += flat.sum()
            turned += (~flat).sum()
        min_depth = min(min_depth, (side*(a[:, 1]-b[:, 1])).min())
        max_gap = max(max_gap, np.linalg.norm(a-c, axis=1).max())
        collapsed += np.sum(np.linalg.norm(a-b, axis=1) < .01)
    seat = abs(top[:, 1]-height(casing, top[:, [0, 2]])).max()
    flat, rotated, gap, contact = footprint(q, f[tags == 255], radial, angle, side, flange, mat == 1, clearance)
    ok = (seat < .35 and max(edge, end, axial) < .001 and abs(thick-.46).max() < .001 and
          intact and not blocked and not (wrong or skin_wrong or ink_wrong) and
          min_depth > .01 and max_gap < .001 and not (zero or collapsed or turned or folded) and
          flat == 0 and gap < .001 and contact > 0)
    values = (seat, edge, end, axial, thick.min(), thick.max(), min_depth, max_gap)
    return [name, side, flange, len(wall), len(cord), len(rim), *[round(x*10., 6) for x in values],
            int(blocked), int(not intact), wrong, skin_wrong, ink_wrong, collapsed, zero, turned, folded,
            flat, rotated, gap, contact, int(ok)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('cut', type=Path)
    parser.add_argument('--angle', type=float, default=0., help='puncture angle in local radians')
    parser.add_argument('--name', help='inspect a single tyre')
    parser.add_argument('--runtime', action='store_true',
                        help='use actual maximum drop instead of 4 mm extra compression')
    args = parser.parse_args()
    # PosadkaTyreDamage::Collapse limits DropCM to 28.08-(Flange+.35).
    # TYRE_CONTACT places the unloaded tread at 28.48. Keep the legacy
    # stress test as default for comparisons with earlier exports.
    clearance = .35+(.40 if args.runtime else 0.)
    with (args.source/'tyres.csv').open() as file:
        rows = [r for r in csv.DictReader(file) if not args.name or r['name'] == args.name]
    if not rows or (not args.name and (len(rows) != 132 or len({r['name'] for r in rows}) != 132)):
        parser.error('missing tyres')
    writer = csv.writer(sys.stdout)
    writer.writerow(('name,side,flange,wall_tris,cord_tris,top_edges,lift_mm,seam_mm,end_mm,axial_mm,'
                     'thickness_min_mm,thickness_max_mm,wpo_min_mm,wpo_gap_mm,blocked,back_changed,'
                     'wrong_normals,skin_normals,ink_normals,collapsed,zero_area,turns_free,turns_loaded,'
                     'skin_flat,skin_turned,ground_mm,tread_vertices,ok').split(','))
    passed = 0
    for row in rows:
        filename = row['name']+'.p35'
        try:
            result = inspect(row, args.source/'mesh'/filename, args.cut/filename, args.angle, clearance)
        except (ValueError, OSError) as error:
            print(filename, error, file=sys.stderr)
            continue
        writer.writerow(result)
        passed += result[-1]
    print(f'{passed}/{len(rows)} passed', file=sys.stderr)
    return int(passed != len(rows))


if __name__ == '__main__':
    sys.exit(main())
