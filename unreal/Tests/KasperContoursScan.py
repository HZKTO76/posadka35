"""Measure the lower face on two pairs of Kasper.cpp captures, in millimetres."""
import argparse
import json
from pathlib import Path

import numpy as np

from KasperFaceMetrics import packed


def _capture(folder):
    layers = packed(folder)
    vertices, faces = layers['Face']
    total = sum(len(v) for v, _ in layers.values())
    captures = {}
    for pose in ('neutral', 'closed'):
        path = folder/(pose+'.bin')
        with path.open('rb') as f:
            if path.stat().st_size != 4+24*total or f.read(4) != b'WALK':
                raise ValueError('Invalid C++ pose '+str(path))
            f.seek(4+24*len(layers['Body'][0]))
            raw = np.fromfile(f, '<f4', count=6*len(vertices)).reshape(-1, 2, 3)
        # Undo the UE conversion of both vectors. Scale only the positions.
        p, n = (raw[:, :, [1, 2, 0]]*[-1., 1., 1.]).transpose(1, 0, 2)
        if not np.isfinite(p).all() or not np.allclose(np.linalg.norm(n, axis=1), 1., atol=1.e-5):
            raise ValueError('Invalid Face stream '+str(path))
        captures[pose] = p*10., n
    if not np.allclose(captures['neutral'][0], vertices['p'].astype(float)*1000., atol=.001, rtol=0.):
        raise ValueError('Face bind positions do not match neutral.bin')
    if np.array_equal(captures['neutral'][0], captures['closed'][0]):
        raise ValueError('Blink endpoints are identical')
    return faces, captures


def _cut(triangles, height):
    """Segments of the actual surface at Y = height, in the XZ plane."""
    a = triangles
    b = np.roll(a, 1, axis=1)
    crossing = (a[:, :, 1] > height) != (b[:, :, 1] > height)
    a, b = a[crossing], b[crossing]
    t = (height-a[:, 1])/(b[:, 1]-a[:, 1])
    return (a+t[:, None]*(b-a))[:, [0, 2]].reshape(-1, 2, 2)


def _front(segments, x):
    # Intersect each segment separately, including a possible overhang.
    a, b = segments.transpose(1, 0, 2)
    hit = (a[:, 0] <= x) != (b[:, 0] <= x)
    a, b = a[hit], b[hit]
    if not len(a):
        raise ValueError(f'No surface at X={x}')
    return np.max(a[:, 1]+(x-a[:, 0])*(b[:, 1]-a[:, 1])/(b[:, 0]-a[:, 0]))


def _turn(y, z, step):
    """Peak absolute change of direction of two adjacent Y secants."""
    theta = np.arctan2(z[step:]-z[:-step], y[step:]-y[:-step])
    turn = np.degrees(abs(theta[step:]-theta[:-step]))
    i = turn.argmax()
    return dict(degrees=round(float(turn[i]), 5), y_mm=float(y[i+step]),
                secant_height_mm=float(y[step]-y[0]))


def _chin(y, z):
    chord = np.interp(y, y[[0, -1]], z[[0, -1]])
    i = np.argmax(chord-z)
    return dict(from_y_mm=float(y[0]), to_y_mm=float(y[-1]), deepest_y_mm=float(y[i]),
                depth_below_chord_mm=round(float(chord[i]-z[i]), 5),
                peak_turn=_turn(y, z, 12))  # 6 mm on the half-millimetre grid


def _profiles(p, tri):
    triangles = p[tri]
    lo, hi = triangles[:, :, 1].min(1), triangles[:, :, 1].max(1)
    grid = np.arange(1540., 1630.5, .5)
    rows = []
    for level in grid:
        segments = _cut(triangles[(lo <= level) & (hi > level)], level)
        x, z = segments.reshape(-1, 2).T
        # Orthographic support in front view and at 45 degrees on either side.
        rows.append([level, x.min(), x.max(), x.max()-x.min(),
                     (z-x).max()/np.sqrt(2.), (z+x).max()/np.sqrt(2.),
                     *(_front(segments, u) for u in (-25., 0., 25.))])
    raw = np.asarray(rows)
    columns = ['y', 'min_x', 'max_x', 'width', 'support_minus45', 'support_plus45',
               'front_x_minus25', 'front_x0', 'front_x_plus25']
    folds = {}
    for i in (6, 7, 8):
        start, stop = (1540., 1562.) if i == 7 else (1544., 1570.)
        mask = (grid >= start) & (grid <= stop)
        folds[columns[i]] = _chin(grid[mask], raw[mask, i])
    turns = {columns[i]: _turn(grid, raw[:, i], 12) for i in (1, 2, 4, 5)}
    widths = {str(int(y)): round(float(row[3]), 5) for y, row in zip(grid, raw)
              if y in (1560., 1580., 1600., 1610., 1620.)}
    return dict(columns_mm=columns, sections_mm=raw[::4].round(5).tolist(),
                widths_mm_by_y=widths, peak_turn=turns, folds=folds)


def _normals(p, tri):
    a, b, c = p[tri].transpose(1, 0, 2)
    cross = np.cross(b-a, c-a)
    area = np.linalg.norm(cross, axis=1)
    if (area <= 1.e-10).any():
        raise ValueError('Degenerate face')
    return cross/area[:, None], .5*area


def _changes(before, after, tri):
    p, _ = before
    q, new_n = after
    x, y, z = p.T
    delta = np.linalg.norm(q-p, axis=1)
    moved = delta > .001
    # Use the same vertices before and after. These are spatial probes,
    # not a new segmentation of the underlying portrait.
    probes = dict(under_chin=(abs(x) <= 30.) & (y >= 1540.) & (y <= 1570.) & (z > 130.),
                  cheek_minus=(x < -55.) & (y > 1545.) & (y < 1616.) & (z > 0.),
                  cheek_plus=(x > 55.) & (y > 1545.) & (y < 1616.) & (z > 0.),
                  ears=(abs(x) > 66.) & (y >= 1616.) & (y < 1652.) & (z > 34.) & (z < 77.),
                  eye_band=(abs(x) < 60.) & (abs(y-1660.) < 24.) & (z > 105.),
                  mouth=(abs(x) < 36.) & (abs(y-1602.) < 13.) & (z > 136.),
                  base=y < 1520.)
    offsets = {key: dict(vertices=int(mask.sum()), moved=int(moved[mask].sum()),
                         max_mm=round(float(delta[mask].max()), 6))
               for key, mask in probes.items()}
    changed = moved[tri].any(1)
    faces = tri[changed]
    report = dict(moved_vertices=int(moved.sum()), max_mm=round(float(delta.max()), 6),
                  changed_triangles=len(faces), probes=offsets)
    if len(faces):
        n, a = _normals(p, faces)
        m, b = _normals(q, faces)
        turn = np.degrees(np.arccos(np.clip((n*m).sum(1), -1., 1.)))
        cosine = (m[:, None]*new_n[faces]).sum(2)
        report.update(normal_rotation_deg_p50_p99_max=np.percentile(turn, [50, 99, 100]).round(5).tolist(),
                      max_rotation_triangle=int(np.flatnonzero(changed)[turn.argmax()]),
                      opposed_corners=int((cosine <= 0.).sum()),
                      min_corner_cosine=round(float(cosine.min()), 6),
                      area_ratio_min_max=np.percentile(b/a, [0, 100]).round(6).tolist())
    return report


def report(before, after):
    tri, a = _capture(before)
    other, b = _capture(after)
    if not np.array_equal(tri, other) or a['neutral'][0].shape != b['neutral'][0].shape:
        raise ValueError('Different Face topology')
    result = dict(source='Kasper.cpp neutral.bin and closed.bin, Face layer of P35H',
                  coordinates='mm, X lateral, Y up, Z forward. Orthographic model sections, not photo measurements.',
                  method='0.5 mm samples, every fourth stored. Movement threshold 0.001 mm. Probe regions in original pose.')
    for pose in a:
        result[pose] = dict(before=_profiles(a[pose][0], tri), after=_profiles(b[pose][0], tri),
                            differences=_changes(a[pose], b[pose], tri))
    blink = [(pair['closed'][0]-pair['neutral'][0]) for pair in (a, b)]
    result['max_blink_delta_change_mm'] = round(float(np.linalg.norm(blink[1]-blink[0], axis=1).max()), 7)
    return result


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('before', 'after', 'out'):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    data = report(args.before, args.after)
    args.out.write_text(json.dumps(data, indent=2, allow_nan=False)+'\n')
    for key in ('before', 'after'):
        row = data['neutral'][key]
        print(key, 'widths', row['widths_mm_by_y'], 'chin', row['folds']['front_x0'], 'turn', row['peak_turn'])
    print('Neutral differences', data['neutral']['differences'])
    print('Maximum change in blink displacement (mm)', data['max_blink_delta_change_mm'])
