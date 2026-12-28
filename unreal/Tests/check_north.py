"""From unreal/ with Python 3.10+, g++ or clang++, NumPy, SciPy, Pillow & DejaVu.
Run after RestoreData. Writes only into a local directory under Saved/.
"""
import csv
import os
from pathlib import Path
import subprocess
import sys
import tempfile

OUT = Path('Saved/North')
DATA = Path('Content/PosadkaData')


def run(*args, out=None):
    if out:
        with out.open('w', encoding='utf-8') as stream:
            subprocess.run(args, stdout=stream, check=True)
    else:
        subprocess.run(args, check=True)


def test(name, *args):
    run(sys.executable, '-B', 'Tests/'+name+'.py', *args)


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    test('NorthGraph')
    with tempfile.TemporaryDirectory(dir=OUT) as tmp:
        def build(name):
            exe = Path(tmp)/(name+'.exe')
            run(os.getenv('CXX','g++'),'-std=c++20','-O2','-Wall','-Wextra','-Werror',
                '-Wshadow','-pedantic','-ISource/Posadka35','-ISource/PosadkaBake/Private',
                'Tests/'+name+'.cpp','-o',exe)
            return exe
        # Baseline includes the prior changes on both city tiles.
        run(build('Porches'),DATA/'meshes',tmp)
        run(build('NorthPavement'),DATA/'meshes',OUT)
        for key in ('city_96','detail_96'):
            src = Path('After')/(key+'.p35')
            if (Path(tmp)/src).read_bytes()!=(OUT/'Before'/src.name).read_bytes():
                raise ValueError('baseline mismatch '+key)
        plants = build('NorthPlants')
        run(build('Flora'), DATA/'runtime/flora.bin','--json','-1596','-1222','-1577','-1251',
            '-1577','-1195',OUT/'Flora.json')
        test('NorthPlants',plants,OUT/'Flora.json',OUT/'Before',OUT,'--after',OUT/'After')
        test('NorthSurface',OUT,plants)
        test('NorthDrive',Path(tmp)/'After',OUT/'After',OUT/'Drive')
        test('NorthPlot',OUT/'Before',OUT/'After',OUT/'Drive')
        run(build('NorthTraffic'),DATA/'runtime/traffic.bin',out=OUT/'Traffic.csv')
    with (OUT/'Traffic.csv').open(encoding='utf-8') as stream:
        rows = list(csv.DictReader(stream))
    print('Experimental lane extension only:')
    for actor,n in (('civil',24),('patrol',18)):
        trials = [row for row in rows if row['actor']==actor]
        if len(trials)!=n:
            raise ValueError('missing AI trials')
        gap = min(float(row['edge_margin_m']) for row in trials)
        missing = sum(int(row['despawn']) for row in trials)
        print(actor, 'runs',n,'min edge margin (m)',gap,'despawns',missing)
    print('Review AI telemetry separately. These tests do not run Unreal Engine.')


if __name__=='__main__':
    main()
