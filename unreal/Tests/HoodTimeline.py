"""Check 12 fixed steps after the 89-degree hood strike, including P35M triangles.

From unreal/: python3 Tests/HoodTimeline.py DIR [--reference DIR/after.csv].
The C++ replay produces DIR/timeline.csv and DIR/shots/intervals/{case}-{side}/25..36.
Use --require-clear to fail if any exported triangle extends behind the finite face.
"""
import argparse
import csv
import math
from pathlib import Path

from HoodSlideCheck import post_gap


# Signed speed along the contact tangent before mirroring. See SlidingTrial::Drive.
SPEED = {'still': 0., 'slow': .8, 'back': -.8, 'fast': 3.}


def read(path, final=False):
    table = {}
    with path.open(encoding='utf8', newline='') as stream:
        for row in csv.DictReader(stream):
            if final and (row['case'] not in SPEED or
                          float(row['angle_deg']) != 89 or int(row['tilt'])):
                continue
            side, hz = int(row['side']), int(row['hz'])
            tick = 12 if final else int(row['tick'])
            key = row['case'], side, hz, tick
            setup = float(row['angle_deg']), float(row['post_cm']), float(row['width_cm']), int(row['tilt'])
            if key in table or setup != (89, -37.5*side, 4, 0):
                raise ValueError(f'{path}: duplicate or wrong post {key}')
            if not final and not math.isclose(float(row['time_ms']), tick*1000/120, abs_tol=1e-6):
                raise ValueError(f'{path}: timestamp {key}')
            q, h, n = (int(row[k]) for k in ('queries', 'hits', 'inside'))
            g = float(row['gap_mm']) if row['gap_mm'] else None
            a = float(row['pitch_36' if final else 'pitch'])
            m = int(row['mask_36' if final else 'mask'])
            if (not (0 <= h <= q <= 6*tick and n >= 0 and math.isfinite(a))
                    or (g is not None and not math.isfinite(g))
                    or (n > 0) != (g is not None and g < 0)):
                raise ValueError(f'{path}: invalid measurements {key}')
            table[key] = q, h, n, g, a, m
    return table


def summary(label, samples):
    ticks = [tick for tick, gap in samples if gap is not None and gap < 0]
    valid = [gap for _, gap in samples if gap is not None]
    times = ','.join(f'{t*1000/120:.3f}' for t in ticks) or 'none'
    low = f'{min(valid):.3f}' if valid else 'n/a'
    print(f'{label}: {len(ticks)}/{len(valid)} projected samples inside, min {low} mm, times (ms) {times}')


def main(root, ref, require_clear):
    raw, last = read(root/'timeline.csv'), read(ref, True)
    expected = {(case, side, hz, t) for case in SPEED for side in (-1, 1)
                for hz in (30, 60, 120) for t in range(120//hz, 13, 120//hz)}
    if raw.keys() != expected or last.keys() != {k for k in expected if k[-1] == 12}:
        raise ValueError('expected 168 timeline and 24 matching final rows')
    for key, value in raw.items():
        case, side, hz, t = key
        if value != raw[case, side, 120, t] or (t == 12 and value != last[key]):
            raise ValueError(f'rate or final mismatch {key}')
    print('168 snapshots, 72 shared times, 24 final rows OK')
    rows = []
    for case in SPEED:
        for side in (1, -1):
            name = f'{case} side {side:+}'
            samples = []
            for t in range(1, 13):
                mesh = root/'shots'/'intervals'/f'{case}-{side}'/str(t+24)/'torp_1.p35'
                travel_cm = SPEED[case]*100*t/120
                q, h, inside, nearest, pitch, mask = raw[case, side, 120, t]
                gap, crossing = post_gap(mesh, side, travel_cm, nearest)
                if nearest is not None and gap > nearest + .01:
                    raise ValueError(f'clipped gap exceeds vertex gap for {name} at tick {t}')
                rows.append([case, side, t, f'{t*1000/120:.6f}', f'{travel_cm:.6f}', q, h,
                             pitch, mask, inside, '' if nearest is None else f'{nearest:.6f}',
                             crossing, f'{gap:.6f}'])
                samples.append((t, gap))
            summary(f'{name} vertices', [(t, raw[case, side, 120, t][3]) for t in range(1, 13)])
            summary(f'{name} triangles', samples)
    with (root/'triangles.csv').open('w', encoding='utf8', newline='') as out:
        w = csv.writer(out, lineterminator='\n')
        w.writerow(['case', 'side', 'tick', 'time_ms', 'travel_cm', 'queries', 'hits', 'pitch', 'mask',
                    'inside', 'gap_mm', 'triangles_behind', 'triangle_gap_mm'])
        w.writerows(rows)
    count = sum(r[-2] > 0 for r in rows)
    print(f'{count}/{len(rows)} snapshots with triangles behind the post')
    if require_clear and count:
        raise ValueError('check triangle clearance')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('root', type=Path)
    cli.add_argument('--reference', type=Path, default=Path(__file__).resolve().parents[1]/'Docs/Handoff/HoodSlide/after.csv')
    cli.add_argument('--require-clear', action='store_true')
    args = cli.parse_args()
    main(args.root, args.reference, args.require_clear)
