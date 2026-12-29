"""Из unreal/ — python3 Tests/ArchContact.py Content/PosadkaData/runtime > poses.csv

Удар в столб как в WheelSweep. Накат 12 м/с после контакта задаётся
отдельно. Шасси и зазоры из методов актора, плоская опора без Chaos.
"""
import argparse
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import TyreOnset


def source():
    kit = TyreOnset.source().split('static void Capture(')[0]
    damage = Path('Source/Posadka35/PosadkaDamage.cpp').read_text(encoding='utf8')
    start = damage.index('void APosadkaCar::AlignMounts(')
    align = damage[start:damage.index('\n}',start)+2].replace('FMath::Clamp', 'std::clamp')
    # Replace ReleaseActor's no-op rim scrape recorder by the real shell and panels.
    start = kit.index('    struct Parts\n')
    kit = kit[:start]+"""
    PosadkaDamage::Bodies Bodies;
    PosadkaStance::Fit ClearanceMap;
    bool IsDamaged() const {return Bodies.Damaged();}
    void AlignMounts(bool bIntermediate);
""" + kit[kit.index('    struct Fragments',start):]
    tests = Path(__file__).with_suffix('.inl').read_text(encoding='utf8')
    return '#include "PosadkaFit.h"\n#include "BumperTrials.h"\n'+kit+align+'\n'+tests


def run():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('runtime', type=Path)
    parser.add_argument('--sanitize', action='store_true')
    args = parser.parse_args()
    flags = ['-O1','-g1','-no-pie','-fsanitize=address,undefined','-fno-sanitize-recover=all'] if args.sanitize else ['-O3']
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder)/'ArchContact.cpp'
        path.write_text(source(), encoding='utf8')
        exe = path.with_suffix('.exe')
        subprocess.run([os.getenv('CXX','g++'), '-std=c++20', *flags, '-Wall','-Wextra','-Werror','-Wshadow',
                        '-pedantic','-ITests','-ISource/Posadka35','-ISource/PosadkaBake/Private',str(path),'-o',str(exe)],
                       check=True)
        lines = subprocess.check_output([str(exe), str(args.runtime)], text=True).splitlines()
    print(lines[0])
    if len(lines)!=1+12*210:
        raise ValueError('incomplete trials')
    for start in range(1,len(lines),210):
        ticks = lines[start:start+120]
        if lines[start+120:start+180]!=ticks[1::2] or lines[start+180:start+210]!=ticks[3::4]:
            raise ValueError(f'frame-dependent response, trial starting with {ticks[0]}')
        sys.stdout.write('\n'.join(ticks)+'\n')


if __name__ == '__main__':
    run()
