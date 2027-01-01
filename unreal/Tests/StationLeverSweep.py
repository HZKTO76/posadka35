"""Сравнение с неподвижным хватом обода. Запуск из unreal/ после подготовки 15 панелей."""
import argparse
import csv
import io
from pathlib import Path
import subprocess


def check(args, angle, steps, slot, before):
    steps = 1 if before else steps
    cmd = [args.check, args.data, args.utug, args.panels, str(angle), str(steps)]
    if slot:
        cmd.extend([args.wardrobe, str(slot)])
    if before:
        cmd.append('--before')
    rows = list(csv.DictReader(io.StringIO(subprocess.check_output(cmd, text=True))))
    if len(rows) != 2*(steps+1):
        raise ValueError(f'Incomplete sweep {cmd}')
    for actor in ('hero', 'utug'):
        group = [r for r in rows if r['actor'] == actor]
        if [int(r['step']) for r in group] != list(range(steps+1)):
            raise ValueError(f'Missing steps for {actor}')
        end = group[-1]
        distances = [min(float(end[obj+'_'+digit+'_mm']) for obj in ('tube', 'handle'))
                     for digit in ('thumb', 'index', 'middle', 'ring', 'little', 'palm')]
        obstacles = ('wheel', 'gear', 'seats', 'panels', 'handle', 'tube', 'body')
        hits = [sum(int(r[key]) > 0 for r in group) for key in obstacles]
        legs = [int(group[0][key]) for key in ('legs', 'leg_wheel', 'leg_gear')]
        if any(int(r['lever_panels']) for r in group):
            raise ValueError(f'Lever touches the interior beyond its pivot {cmd} {actor}')
        if any(float(r['angle_rad']) and float(r['reach']) != 1 for r in group):
            raise ValueError(f'Moving lever before completed contact {cmd} {actor}')
        if before:
            if min(distances) < 100:
                raise ValueError(f'Unexpected initial grip {cmd} {actor}')
            # Оба отсчёта — одна и та же поза из предыдущей версии.
            hits = [n//2 for n in hits]
        else:
            if abs(float(end['tip_z_cm'])-52.546) > .001 or float(end['angle_rad']) != .165:
                raise ValueError(f'Unexpected travel {cmd} {actor}')
            if any(hits+legs) or not all(0 < mm < 2 for mm in distances):
                raise ValueError(f'{cmd} {actor} contacts {hits} {legs}, gaps {distances}')
        yield [actor, slot, angle, 'before' if before else 'after', 1 if before else len(group),
               *hits, *legs, *distances, end['angle_rad'], end['tip_z_cm'], end['mount']]


def check_lift(args):
    command = [args.check, args.data, args.utug, args.panels, '0', '100', '--all-gaps']
    rows = list(csv.DictReader(io.StringIO(subprocess.check_output(command, text=True))))
    names = 'actor weight reach angle_rad tip_z_cm lever_panels mount'.split()
    fingers = 'thumb index middle ring little palm'.split()
    with args.lift.open('w', newline='') as stream:
        out = csv.writer(stream, lineterminator='\n')
        out.writerow(names+[key+'_mm' for key in fingers])
        for actor in ('hero', 'utug'):
            prior, contact = 48.5, None
            group = [row for row in rows if row['actor'] == actor]
            if [int(row['step']) for row in group] != list(range(101)):
                raise ValueError(f'Incomplete lever travel for {actor}')
            for row in group:
                step = int(row['step'])
                tip = float(row['tip_z_cm'])
                if tip < prior or (step <= 81 and tip != 48.5) or int(row['lever_panels']):
                    raise ValueError(f'Unexpected handle travel {actor} at step {step}')
                prior = tip
                if step < 80 and step % 5:
                    continue
                gaps = [min(float(row[k+'_'+f+'_mm']) for k in ('tube', 'handle')) for f in fingers]
                if step >= 81:
                    if contact is None:
                        contact = gaps
                    if any(not (0 < d < 2 and abs(d-base) < .01) for d, base in zip(gaps, contact)):
                        raise ValueError(f'Fingers slip during lift {actor} {step} {gaps}')
                out.writerow([row[key] for key in names] + gaps)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('check', 'data', 'utug', 'panels', 'out'):
        parser.add_argument(key, type=Path)
    parser.add_argument('--wardrobe', type=Path)
    parser.add_argument('--lift', type=Path)
    args = parser.parse_args()
    args.check = args.check.resolve()
    if args.lift:
        check_lift(args)
    with args.out.open('w', newline='') as file:
        output = csv.writer(file, lineterminator='\n')
        output.writerow('actor slot steer_rad version poses wheel gear seats panels handle tube body legs '
                        'leg_wheel leg_gear thumb_mm index_mm middle_mm ring_mm little_mm palm_mm angle_rad tip_z_cm mount'.split())
        for slot in range(4 if args.wardrobe else 1):
            for angle in (-.74, 0, .74):
                for before in (True, False):
                    output.writerows(check(args, angle, 60 if slot else 480, slot, before))
        for angle in (-.27, .27):
            output.writerows(check(args, angle, 120, 0, False))
        for angle in (-.62, -.5, -.4, -.33, -.2, -.14, -.1, -.05, .05, .085, .1, .12, .14, .16,
                      .18, .2, .22, .24, .30, .35, .4, .5, .62):
            output.writerows(check(args, angle, 72, 0, False))


if __name__ == '__main__':
    main()
