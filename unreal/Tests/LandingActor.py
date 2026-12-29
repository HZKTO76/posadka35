"""Reproduce airborne wheel contact with an inclined plane in the actual car Step.
From unreal/: python3 Tests/LandingActor.py > Saved/actor-landing.csv
The UE queries and movement sweep are stubbed, see ReleaseActor.inl.
"""
import argparse
import csv
import io
import os
from pathlib import Path
import subprocess
import sys
import tempfile

import TyreOnset

PLANE = """
struct World
{
    double Slope=0.;
    bool Inside=false;
    bool LineTraceSingleByObjectType(FHitResult& Hit,FVector A,FVector B,
        const FCollisionObjectQueryParams&,const FCollisionQueryParams&) const
    {
        const double Start=A.Z-A.X*Slope,End=B.Z-B.X*Slope;
        if (Start<0. || End>=0.) return false;
        Hit.ImpactPoint=A+(B-A)*(Start/(Start-End));
        Hit.ImpactNormal=FVector{-Slope,0.,1.}*(1./std::hypot(1.,Slope));
        Hit.bStartPenetrating=Inside;
        return true;
    }
};
"""


def source():
    kit = TyreOnset.source()
    kit = kit[:kit.index('// Проверяем восстановление на копии.')]
    start = kit.index('struct World\n')
    kit = kit[:start] + PLANE + kit[kit.index('\n};', start)+3:]
    return kit + Path(__file__).with_suffix('.inl').read_text(encoding='utf-8')


def check_wheel(path):
    """Check the mesh pose and the material plane on the dry 2114, not just the chassis."""
    with path.open() as file:
        poses = [dict((k, float(v)) for k, v in row.items()) for row in csv.DictReader(file)]
    if [p['tick'] for p in poses] != list(range(1, 33)):
        raise ValueError('incomplete 2114 wheel poses')
    if any(p['tear'] or p['weight'] or p['air'] != 1. for p in poses[:3]):
        raise ValueError('damage before impact')
    if not abs(poses[2]['height'] - 28.08) < .01:
        raise ValueError('intact tyre clips the slope before touchdown')
    if not (poses[3]['height'] > 27.8 and poses[3]['tear'] > .6 and poses[3]['air'] < 1.):
        raise ValueError('the first tear does not use the current road')
    for prev, p in zip(poses[2:], poses[3:]):
        if not (p['weight'] > 0. and abs(p['height'] - p['c23']) < 1.e-5):
            raise ValueError(('incorrect contact plane', p['tick']))
        if not 0. <= p['air'] <= prev['air']:
            raise ValueError(('incorrect pressure', p['tick']))
    if not (poses[17]['air'] > 0. and poses[18]['air'] == 0.):
        raise ValueError('unexpected time to deflate')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--report', action='store_true', help='record baseline mismatches')
    parser.add_argument('--wheel', type=Path, help='export the dry front-left 2114 on the 18% rise')
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        cpp = Path(tmp)/'Landing.cpp'
        cpp.write_text(source(), encoding='utf-8')
        exe = cpp.with_suffix('.exe')
        subprocess.run([os.getenv('CXX', 'g++'), '-std=c++20', '-Wall', '-Wextra', '-Wshadow',
                        '-Werror', '-pedantic', '-O3', '-ITests', '-ISource/Posadka35',
                        '-ISource/PosadkaBake/Private', str(cpp), '-o', str(exe)], check=True)
        files = [str(args.wheel)] if args.wheel else []
        replay = subprocess.run([str(exe), *files], text=True, stdout=subprocess.PIPE)
        if replay.returncode != 5:  # Only the extra contact checks can return 5.
            replay.check_returncode()
        result = replay.stdout
    sys.stdout.write(result)
    rows = list(csv.DictReader(io.StringIO(result)))
    trials = {}
    failed = 0
    for row in rows:
        key = tuple(row[name] for name in ('id', 'wet', 'trial', 'tick'))
        sample = {k: v for k, v in row.items() if k != 'hz'}
        if trials.setdefault(key, sample) != sample:
            raise ValueError(('frame rate dependence', row))
        failed += row['mask'] != row['expected']
    count = 24*2*6
    if len(rows) != count*3*32 or len(trials) != count*32:
        raise ValueError('incomplete landing replay')
    print(count*3, 'runs,', len(rows), 'samples,', failed, 'incorrect masks', file=sys.stderr)
    if (failed or replay.returncode) and not args.report:
        raise ValueError('incorrect tyre failure during Step')
    if args.wheel and not args.report:
        check_wheel(args.wheel)


if __name__ == '__main__':
    main()
