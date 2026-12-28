"""Compare SeamContact captures on all 24 stock cars, with matching assembly states."""
import argparse
import csv
import sys
from pathlib import Path


def read(path):
    rows = {}
    trials = [('rest', 0, 0.), ('wall', 0, 19.4), ('post', -1, 19.4),
              ('post', 1, 19.4), ('load', -1, 25.), ('load', 1, 25.)]
    expected = {(i, test, side, speed, tick, wheel)
                for i in range(24) for test, side, speed in trials
                for tick in ([0] if not speed else range(1, 16)) for wheel in range(2)}
    with path.open(encoding='utf-8', newline='') as f:
        for r in csv.DictReader(f):
            key = (int(r['variant']), r['test'], int(r['side']), float(r['speed_mps']),
                   int(r['tick']), int(r['corner']))
            if key in rows or key not in expected:
                raise ValueError(f'{path} duplicate or unknown sample {key}')
            modes = tuple(int(r[k]) for k in ('wing_mode', 'door_mode', 'bumper_mode'))
            counts = tuple(int(r[k]) for k in ('wing_door', 'wing_body', 'bumper_wing'))
            if (min(counts) < 0 or any(x not in range(4) for x in modes)
                    or (not key[4] and any(modes)) or r['folds'] not in ('0', '1')):
                raise ValueError(f'{path} bad mode or count at {key}')
            rows[key] = (r['car'], r['folds'], modes), counts
    if rows.keys() != expected or len({r[0][1] for r in rows.values()}) != 1:
        raise ValueError(f'{path} incomplete coverage or mixed fold modes')
    return rows


def compare(old, new):
    table = csv.writer(sys.stdout, lineterminator='\n')
    table.writerow(['variant', 'car', 'pair', 'rest_left', 'rest_right', 'steps',
                    'before_hits', 'after_hits', 'before_pairs', 'after_pairs',
                    'cleared', 'new_hits', 'more_pairs', 'peak_increase'])
    for key in old:
        if old[key][0] != new[key][0] or (not key[4] and old[key] != new[key]):
            raise ValueError(f'changed car, rest mesh or attachment state at {key}')
    failures = []
    for i in range(24):
        keys = [k for k in old if k[0] == i and k[4]]
        name = new[keys[0]][0][0]
        for n, pair in enumerate(('wing_door', 'wing_body', 'bumper_wing')):
            rest = [old[i, 'rest', 0, 0., 0, w][1][n] for w in range(2)]
            a, b = ([data[k][1][n] for k in keys] for data in (old, new))
            hits = [sum(v > 0 for v in counts) for counts in (a, b)]
            table.writerow([i, name, pair, *rest, len(keys), *hits, sum(a), sum(b),
                            sum(x > 0 and y == 0 for x, y in zip(a, b)),
                            sum(x == 0 and y > 0 for x, y in zip(a, b)),
                            sum(x < y for x, y in zip(a, b)),
                            max(0, max(y-x for x, y in zip(a, b)))])
            if (n < 2 and sum(b) > sum(a)) or any(x == 0 and y > 0 for x, y in zip(a, b)):
                failures.append(f'{name} {pair}')
    for side in (-1, 1):
        for step in (9, 11):
            key = 19, 'post', side, 19.4, step, int(side > 0)
            if new[key][1][0]:
                failures.append(f'21106 pole {side:+} tick {step}')
    if failures:
        raise ValueError('unexpected seam contact in ' + ', '.join(failures))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('before', type=Path)
    parser.add_argument('after', type=Path)
    args = parser.parse_args()
    try:
        compare(read(args.before), read(args.after))
    except (KeyError, OSError, TypeError, ValueError) as error:
        parser.error(str(error))
