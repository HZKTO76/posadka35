"""Сводка StationArms по всем костюмам. Запуск из unreal/ после Passenger.sh."""
import argparse
import csv
import sys
from pathlib import Path


def groups(path):
    rows = {}
    with path.open(encoding='utf-8', newline='') as source:
        for row in csv.DictReader(source):
            key = (int(row['utug']), int(row['case']))
            poses = rows.setdefault(key, {})
            tick = int(row['tick'])
            if tick in poses:
                raise ValueError(f'{path} duplicate {key} frame {tick}')
            poses[tick] = row
    if len(rows) != 12 or sum(map(len, rows.values())) != 1856:
        raise ValueError(f'{path} missing poses')
    return rows


def compare(before, folder):
    old = groups(before)
    variants = [groups(folder / f'StationArms{suffix}.csv') for suffix in ('', '-1', '-2', '-3')]
    output = csv.writer(sys.stdout, lineterminator='\n')
    output.writerow(('actor', 'case', 'poses', 'before_deg', 'after_deg', 'max_tick', 'min_lens_mm'))
    for key, base in sorted(old.items()):
        actor, case = key
        previous = max(float(p['wrist_max']) for p in base.values())
        peak, at, lens = 0, None, float('inf')
        for current in variants:
            if current[key].keys() != base.keys():
                raise ValueError(f'{key} unmatched ticks')
            for tick, row in current[key].items():
                if any(row[k] != base[tick][k] for k in ('yaw', 'pitch', 'hold')):
                    raise ValueError(f'{key} different aim at {tick}')
                if float(row['wrist_max']) > peak:
                    peak, at = float(row['wrist_max']), tick
                lens = min(lens, float(row['lens_cm']) * 10)
        if case == 0 and variants[0][key] != base:
            raise ValueError('Square insert changed')
        if case and peak >= previous:
            raise ValueError(f'{key} wrist peak did not improve')
        output.writerow(('utug' if actor else 'hero', case, len(base)*len(variants),
                         previous, peak, at, round(lens, 3)))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path, help='Passenger.sh output folder')
    parser.add_argument('--before', type=Path, default=Path('Docs/Handoff/StationGesture/Arms.csv'))
    args = parser.parse_args()
    compare(args.before, args.output)
