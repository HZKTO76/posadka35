"""Project the C++ body on the same sensor as KasperSeatedPreview.room.

The numbers refer to model geometry, not measurements of a photograph.
"""
import argparse
import csv
import json
from pathlib import Path

import numpy as np

from KasperSeatScan import _read


def project(p, camera):
    # Convert P35H millimetres to Blender world metres and project with
    # Blender's automatic sensor fit (36 mm on the longer dimension).
    position, target, lens, width, height = camera
    forward = np.subtract(target, position)
    forward /= np.linalg.norm(forward)
    right = np.cross(forward, [0., 0., 1.])
    right /= np.linalg.norm(right)
    up = np.cross(right, forward)
    rays = p[:, [2, 0, 1]]*.001-position
    depth = rays@forward
    if depth.min() <= 0.:
        raise ValueError('Portrait camera intersects pose')
    focal = lens*max(width, height)/36.
    return np.column_stack((width*.5+focal*(rays@right)/depth, height*.5-focal*(rays@up)/depth))


def envelope(flat, tri, column):
    """Return the merged filled intervals along a vertical sensor line."""
    x = flat[tri, 0]
    active = tri[(x.min(1) <= column) & (x.max(1) > column)]
    a = flat[active]
    b = np.roll(a, 1, axis=1)
    cuts = (a[:, :, 0] > column) != (b[:, :, 0] > column)
    a, b = a[cuts], b[cuts]
    y = a[:, 1]+(b[:, 1]-a[:, 1])*(column-a[:, 0])/(b[:, 0]-a[:, 0])
    bands = []
    for lo, hi in sorted(map(tuple, np.sort(y.reshape(-1, 2), axis=1))):
        if bands and lo <= bands[-1][1]+1.e-6:
            bands[-1][1] = max(bands[-1][1], hi)
        else:
            bands.append([lo, hi])
    return bands


def silhouette(folder, camera):
    _, tri, p, _, _, _ = _read(folder)
    flat = project(p, camera)
    w, h = camera[-2:]
    report = {}
    for percent in (10, 15, 80, 85, 90, 95):
        # On the high shoulder, only the jersey should set the contour.
        intervals = envelope(flat, tri, percent*w*.01)
        gaps = sum(max(0., min(h, lo)-max(.55*h, end))
                   for (_, end), (lo, _) in zip(intervals, intervals[1:]))
        report[str(percent)] = dict(top_pct=round(float(100.*intervals[0][0]/h), 3),
                                    opening_px=round(float(gaps), 3))
    return report


def measure(before, after, camera):
    return dict(camera=camera, units='Column and top in percent, openings in lower 45% of sensor in pixels',
                standing=silhouette(before, camera), seated=silhouette(after, camera))


def cameras(views, points, dest):
    """Convert the matched Blender views to local UE CineCamera transforms.

    Check the rounded values as printed, including filmback dimensions for
    vertical frames. This is a projection test, independent of rendering.
    """
    fields = ['view', 'x_cm', 'y_cm', 'z_cm', 'pitch_deg', 'yaw_deg', 'roll_deg',
              'lens_mm', 'sensor_width_mm', 'sensor_height_mm', 'width_px', 'height_px',
              'max_projection_error_px']
    ue = points[:, [2, 0, 1]]*[.1, -.1, .1]
    rows = []
    for key, info in views.items():
        eye, target, lens, w, h = camera = info['camera']
        origin = np.round(np.multiply(eye, [100., -100., 100.]), 5)
        x, y, z = np.subtract(target, eye)*[1., -1., 1.]
        pitch, yaw = np.round(np.degrees([np.arctan2(z, np.hypot(x, y)), np.arctan2(y, x)]), 6)
        film = np.round(36.*np.array([w, h])/max(w, h), 6)
        # Recompute UE camera axes from FRotator (roll = 0).
        p, a = np.radians([pitch, yaw])
        f = np.array([np.cos(p)*np.cos(a), np.cos(p)*np.sin(a), np.sin(p)])
        right = np.array([-np.sin(a), np.cos(a), 0.])
        up = np.cross(f, right)
        rays = ue-origin
        xy = np.column_stack((rays@right, -rays@up))/(rays@f)[:, None]
        sensor = (.5+xy*lens/film)*[w, h]
        original = project(points, camera)
        visible = ((original >= 0.) & (original < [w, h])).all(1)
        if not visible.any():
            raise ValueError('Empty frame '+key)
        err = np.linalg.norm(sensor[visible]-original[visible], axis=1).max()
        if not np.isfinite(err) or err > .001:
            raise ValueError('Conversion mismatch '+key)
        rows.append([key, *origin, pitch, yaw, 0, lens, *film, w, h, round(float(err), 8)])
    with dest.open('w', encoding='utf-8', newline='') as output:
        csv.writer(output, lineterminator='\n').writerows([fields, *rows])


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('before', 'after', 'pairs'):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    data = json.loads((args.pairs/'Pairs.json').read_text())
    camera = data['after']['render']['views']['room']['camera']
    results = measure(args.before, args.after, camera)
    (args.pairs/'Silhouette.json').write_text(json.dumps(results, indent=2)+'\n')
    cameras(data['after']['render']['views'], _read(args.after)[2], args.pairs/'Cameras.csv')
    print(results)
