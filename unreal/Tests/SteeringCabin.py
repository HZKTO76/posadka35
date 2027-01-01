"""Проверка перехвата руля в салоне 2114 на обеих моделях и всех четырёх костюмах."""
import argparse
import csv
import io
import math
from pathlib import Path
import subprocess
import sys


# В первой группе счётчиков число поз с касанием, в *_pairs сумма
# пересечений треугольников. Счётчики рукавов входят в итоги по руке.
PARTS = ('handle', 'tube', 'wheel', 'gear', 'seats', 'panels', 'body', 'knees',
         'sleeve_wheel', 'sleeve_body', 'sleeve_knees')
CONTACTS = [side+'_'+part for side in ('left', 'right') for part in PARTS] + ['arms']


def check(args, slot, before):
    mode = '--one-hand' if args.single else '--rapid' if args.rapid else '--transfer'
    cmd = [args.check, args.data, args.utug, args.panels, mode, str(args.steps)]
    if slot:
        cmd.extend([args.wardrobe, str(slot)])
    if before:
        cmd.append('--before')
    rows = list(csv.DictReader(io.StringIO(subprocess.check_output(cmd, text=True))))
    if len(rows) != 2*(args.steps+1):
        raise ValueError(f'Incomplete transfer sweep {cmd}')
    version = 'before' if before else 'after'
    keys = [key for key in CONTACTS if not args.single or not key.startswith('right_')]
    for actor in ('hero', 'utug'):
        group = [r for r in rows if r['actor'] == actor]
        if [int(r['step']) for r in group] != list(range(args.steps+1)):
            raise ValueError(f'Missing transfer steps for {actor} {cmd}')
        if args.single and not before:
            arc = [float(r['left_arc_rad']) for r in group]
            if (not all(map(math.isfinite, arc)) or max(arc) < 1.13 or min(arc) > -.19
                    or any(abs(b-a) > .08501 for a, b in zip(arc, arc[1:]))):
                raise ValueError(f'Incomplete one-hand travel {actor} {slot}')
        poses = [0]*len(keys)
        pairs = [0]*len(keys)
        touched = 0
        for step, row in enumerate(group):
            angle = float(row['steer_rad'])
            target = .74*(2*step-args.steps)/args.steps
            if args.rapid:
                key = (step-args.steps//2)/(args.steps//72)
                target = .74*max(-1., min(1., 1.3*math.sin(math.radians(10*key))))
            if int(row['slot']) != slot or not math.isclose(angle, target, abs_tol=2e-6 if args.rapid else 1e-6):
                raise ValueError(f'Unexpected pose for {actor}, step {step} {cmd}')
            counts = [int(row[key]) for key in keys]
            if min(counts) < 0:
                raise ValueError(f'Unchecked contacts for {actor}, step {step} {cmd}')
            if any(counts):
                touched += 1
                if not before and touched == 1:
                    first = [key for key, n in zip(keys, counts) if n]
                    print(f'{actor} slot {slot}, step {step}, {angle} rad, {", ".join(first)}', file=sys.stderr)
            for i, count in enumerate(counts):
                poses[i] += count > 0
                pairs[i] += count
        yield [actor, slot, version, len(group), touched, *poses, *pairs]


def braking(args, slot):
    cmd = [args.check, args.data, args.utug, args.panels, '--turn-pull', '168']
    if slot:
        cmd.extend([args.wardrobe, str(slot)])
    rows = list(csv.DictReader(io.StringIO(subprocess.check_output(cmd, text=True))))
    if len(rows) != 4*169:
        raise ValueError(f'Incomplete handbrake sweep {cmd}')
    for offset in range(0, len(rows), 169):
        group = rows[offset:offset+169]
        who = 'hero' if offset < 338 else 'utug'
        side = -1 if offset % 338 == 0 else 1
        gaps = []
        for tick, r in enumerate(group):
            turn = side*.56*math.sin(tick*4.5/120)
            if (int(r['step']) != tick or int(r['slot']) != slot or r['actor'] != who
                    or abs(float(r['steer_rad'])-turn) > 1.e-6):
                raise ValueError(f'Unexpected series {cmd} {offset} {tick}')
            if any(int(r[key]) for key in (*PARTS[:7], 'lever_panels')):
                raise ValueError(f'Lever or arm collision {cmd} {offset} {tick}')
            if float(r['weight']) == 1:
                if float(r['angle_rad']) != .165:
                    raise ValueError(f'Lever angle {cmd} {offset} {tick}')
                for digit in ('thumb', 'index', 'middle', 'ring', 'little', 'palm'):
                    distance = min(float(r[f'{part}_{digit}_mm']) for part in ('handle', 'tube'))
                    if not 0 < distance < 2:
                        raise ValueError(f'Grip lost {cmd} {offset} {tick} {digit}')
                    gaps.append(distance)
        if not gaps or float(group[-1]['reach']) != 0:
            raise ValueError(f'Incomplete release {cmd} {offset}')
        yield [who, slot, side, len(group), len(gaps)//6, min(gaps), max(gaps)]


def returning(args, slot):
    cmd = [args.check, args.data, args.utug, args.panels, '--return', '40']
    if slot:
        cmd.extend([args.wardrobe, str(slot)])
    rows = list(csv.DictReader(io.StringIO(subprocess.check_output(cmd, text=True))))
    if len(rows) != 16*41:
        raise ValueError(f'Incomplete return {cmd}')
    offset = 0
    for actor in ('hero', 'utug'):
        for side in (-1, 1):
            for peak, stop in ((math.pi/2, 0.), (1.984, .70),
                               (2.368, .802 if actor == 'utug' else .777), (2.368, 1.14)):
                group = rows[offset:offset+41]
                offset += len(group)
                for tick, row in enumerate(group):
                    if (int(row['step']) != tick or row['actor'] != actor or int(row['slot']) != slot
                            or abs(float(row['steer_rad'])*3.2-side*stop) > 2e-6):
                        raise ValueError(f'Wrong return pose {cmd} {offset} {tick}')
                    hits = [key for key in CONTACTS if int(row[key]) != 0]
                    if hits:
                        raise ValueError(f'{actor} slot {slot} peak {side*peak} stop {side*stop} tick {tick} {hits}')
                arc = [float(row['left_arc_rad']) for row in group]
                if (not all(map(math.isfinite, arc)) or abs(arc[0]-arc[-1]) < .05
                        or max(abs(b-a) for a, b in zip(arc, arc[1:])) > .0551
                        or abs(arc[-1]-arc[-2]) > .0001):
                    raise ValueError(f'Unexpected left return {cmd} {offset}')
                yield [actor, slot, round(side*peak, 5), side*stop, len(group), arc[0], arc[-1], 0]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('check', 'data', 'utug', 'panels', 'out'):
        parser.add_argument(key, type=Path)
    parser.add_argument('--wardrobe', type=Path, help='Корень с runtime/wardrobe, по умолчанию DATA')
    parser.add_argument('--steps', type=int, default=144, help='Число шагов, кратное 72 для --rapid')
    modes = parser.add_mutually_exclusive_group()
    modes.add_argument('--single', action='store_true', help='Левая рука при поднятом ручнике')
    modes.add_argument('--rapid', action='store_true', help='Контрруление с шагом физики 1/120 с')
    parser.add_argument('--returning', type=Path, help='Проверить обе руки при возврате с ручника')
    parser.add_argument('--braking', type=Path, help='Ещё одна сводка для поворота при работе с ручником')
    args = parser.parse_args()
    if not 1 <= args.steps <= 10000:
        parser.error('steps must be in 1..10000')
    if args.single and args.steps < 72:
        parser.error('at least 72 steps required for one-hand travel')
    if args.rapid and args.steps % 72:
        parser.error('--rapid steps must be a multiple of 72')
    args.check = args.check.resolve()
    args.wardrobe = args.wardrobe or args.data
    if args.returning:
        with args.returning.open('w', newline='') as stream:
            output = csv.writer(stream, lineterminator='\n')
            output.writerow(['actor', 'slot', 'peak_rad', 'stop_rad', 'poses', 'left_start', 'left_end', 'hit_poses'])
            for slot in range(4):
                output.writerows(returning(args, slot))
    if args.braking:
        with args.braking.open('w', newline='') as stream:
            output = csv.writer(stream, lineterminator='\n')
            output.writerow(['actor', 'slot', 'direction', 'poses', 'hold_poses', 'min_mm', 'max_mm'])
            for slot in range(4):
                output.writerows(braking(args, slot))
    remaining = 0
    with args.out.open('w', newline='') as stream:
        output = csv.writer(stream, lineterminator='\n')
        keys = [key for key in CONTACTS if not args.single or not key.startswith('right_')]
        output.writerow(['actor', 'slot', 'version', 'poses', 'hit_poses', *keys,
                         *(key+'_pairs' for key in keys)])
        for slot in range(4):
            # The old static driver has no one-handed movement to compare.
            for before in ((False,) if args.single else (True, False)):
                for row in check(args, slot, before):
                    output.writerow(row)
                    if not before:
                        remaining += row[4]
    if remaining:
        print(f'Found {remaining} poses with contacts after transfer. See {args.out}', file=sys.stderr)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
