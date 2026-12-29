"""Replay the left rollover on the deformed P35M panels, before material effects.
From unreal/, with bpy 4.3. Uses the RoofSlide panel exporter on both meshes.
Keeps only the last pair of panel sets, for an optional matched Cycles shot.
"""
import argparse
import csv
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

from FlankView import pose, sections
from MirrorClearance import check, geometry, samples
import RoofSlide


def main(args):
    rows = {t: r for (s, t), r in samples(args.body, 'asphalt') if s == -1}
    heads = {t: r for (s, t), r in samples(args.poses, 'asphalt') if s == -1 and r['door'] == '10'}
    args.out.mkdir(parents=True, exist_ok=False)
    before, after, split = (args.out/k for k in ('before', 'after', 'split'))
    for folder in (before, after, split):
        folder.mkdir()
    for part in args.src.glob('klassik_*.p35'):
        src = args.split if part.stem in ('klassik_10', 'klassik_11') else args.src
        shutil.copyfile(src/part.name, split/part.name)
    for name in ('niva_mirror_l.p35', 'niva_mirror_r.p35'):
        shutil.copyfile(args.split/name, after/name)
    with tempfile.TemporaryDirectory() as tmp, (args.out/'contact.csv').open('w', newline='') as output:
        exe = Path(tmp)/'export.exe'
        code = exe.with_suffix('.cpp')
        code.write_text(RoofSlide.source(), encoding='utf-8')
        subprocess.run([os.getenv('CXX', 'g++'), '-std=c++20', '-O2', '-Wall', '-Werror', '-Wextra',
                        '-Wshadow', '-pedantic', '-ITests', '-ISource/Posadka35',
                        '-ISource/PosadkaBake/Private', str(code), '-o', str(exe)], check=True)
        log = csv.writer(output)
        log.writerow(('tick', 'old_door_and_mirror_mm', 'new_door_mm', 'new_mirror_mm', 'overlap_pairs'))
        # Last frame for MirrorView. Every query uses the same body pose on both sides.
        for tick in ([args.shot] if args.shot else [*range(203, 244), 257]):
            for source, dest in ((args.src, before), (split, after)):
                subprocess.run([str(exe), str(source), str(dest), str(tick)], stdout=subprocess.DEVNULL, check=True)
            row = rows[tick]
            axis, origin = pose(row)

            def low(folder):
                return 10*min((v@axis[2] + origin[2]).min()
                              for _, v, _, _ in sections(folder/'klassik_10.p35'))

            body, mirrors = geometry(after, after)
            gap, _, overlap, _ = check(body, mirrors[10], 10, row, heads[tick])
            log.writerow([tick, low(before), low(after), gap, sum(overlap.values())])
            output.flush()
            if gap < 0 or low(after) < 0 or (overlap and
                    (tick != 203 or set(overlap) - {'10m17', '10m1'})):
                raise ValueError((tick, gap, overlap))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for k in ('body', 'poses', 'src', 'split', 'out'):
        parser.add_argument(k, type=Path)
    parser.add_argument('--shot', type=int, choices=range(203, 258))
    main(parser.parse_args())
