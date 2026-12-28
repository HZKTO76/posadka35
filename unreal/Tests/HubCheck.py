"""Compare matched stock wheel/bumper and wheel/wing triangle intersections."""
import argparse
import csv
import itertools
import math
import sys
from pathlib import Path


def read(path):
    records = {}
    expected = {(i, speed, side, step, wheel)
                for i, wheel in itertools.product(range(24), range(2))
                for speed, side in [(19.4, 0), (19.4, -1), (19.4, 1), (25., -1), (25., 1)]
                for step in range(1 if side else 0, 16)}
    with path.open(encoding='utf8', newline='') as stream:
        for row in csv.DictReader(stream):
            i, side, step, wheel = (int(row[k]) for k in ('variant', 'side', 'tick', 'corner'))
            key = i, float(row['speed_mps']), side, step, wheel
            if key in records or key not in expected:
                raise ValueError(f'{path} duplicate or unknown sample {key}')
            modes = tuple(int(row[k]) for k in ('bumper_mode', 'wing_mode'))
            pose = tuple(float(row[k]) for k in ('dx_cm', 'dy_cm', 'dz_cm', 'toe_rad'))
            counts = tuple(int(row[k]) for k in ('fixed_bumper', 'fixed_wing', 'live_bumper', 'live_wing'))
            if (any(m not in range(4) for m in modes) or not all(map(math.isfinite, pose))
                    or min(counts) < 0 or (step == 0 and any(modes + pose + counts))):
                raise ValueError(f'{path} invalid pose or contact at rest {key}')
            records[key] = (row['car'], modes, pose), counts[2:]
    if records.keys() != expected:
        raise ValueError(f'{path} incomplete coverage, missing {len(expected - records.keys())} samples')
    return records


def compare(old, new):
    table = csv.writer(sys.stdout, lineterminator='\n')
    table.writerow(['variant', 'car', 'panel', 'samples', 'before_hits', 'after_hits',
                    'before_pairs', 'after_pairs', 'cleared', 'new_hits', 'peak_after'])
    failures = []
    for key in old:
        if old[key][0] != new[key][0]:
            raise ValueError(f'unmatched car, attachment state or strut transform {key}')
    for i in range(24):
        keys = [k for k in old if k[0] == i and k[3]]
        name = old[keys[0]][0][0]
        for j, label in enumerate(('bumper', 'wing')):
            a, b = ([data[k][1][j] for k in keys] for data in (old, new))
            ha, hb = (sum(v > 0 for v in counts) for counts in (a, b))
            table.writerow([i, name, label, len(keys), ha, hb, sum(a), sum(b),
                            sum(x > 0 and y == 0 for x, y in zip(a, b)),
                            sum(y > 0 and x == 0 for x, y in zip(a, b)), max(b)])
            if hb > ha or sum(b) > sum(a):
                failures.append(f'{name} {label}')
    # Fixed cameras on the Sport at peak contact, both left and right.
    for side in (-1, 1):
        for step in (9, 11):
            key = 19, 19.4, side, step, int(side > 0)
            if any(new[key][1]):
                failures.append(f'21106 pole {side:+} tick {step}')
    if failures:
        raise ValueError('unexpected tyre contact in ' + ', '.join(failures))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('before', type=Path)
    parser.add_argument('after', type=Path)
    args = parser.parse_args()
    try:
        compare(read(args.before), read(args.after))
    except (KeyError, OSError, TypeError, ValueError) as error:
        parser.error(str(error))
