"""From unreal/ after check_north.py, needs the same dependencies.
--compare disables the narrow segment metadata only, retaining the identical path.
"""
import argparse
import csv
import os
from pathlib import Path
import subprocess
import sys
import tempfile

DATA = Path('Content/PosadkaData')
SRC = Path('Source/Posadka35')
AFTER = Path('Saved/North/After')


def main():
    arg = argparse.ArgumentParser()
    arg.add_argument('out',type=Path,nargs='?',default=Path('Saved/North/Lanes'))
    arg.add_argument('--compare',action='store_true')
    arg.add_argument('--sanitize',action='store_true')
    args = arg.parse_args()
    out = args.out
    out.mkdir(parents=True,exist_ok=True)
    if not (AFTER/'city_96.p35').is_file():
        raise FileNotFoundError('run python3 -B Tests/check_north.py first')
    with tempfile.TemporaryDirectory(dir=out) as tmp:
        root = Path(tmp)
        def build(test):
            exe = root/(test+'.exe')
            flags = ['-fsanitize=address,undefined','-fno-sanitize-recover=all','-O1','-fno-omit-frame-pointer'] if args.sanitize else ['-O3']
            subprocess.run([os.getenv('CXX','g++'),'-std=c++20','-Wall','-Wextra','-Werror','-Wshadow',
                            '-pedantic',*flags,'-I',SRC,'-ISource/PosadkaBake/Private',
                            'Tests/'+test+'.cpp','-o',exe],check=True)
            return exe
        def run(file,*command):
            with (out/(file+'.csv')).open('wb') as f:
                subprocess.run(command,stdout=f,check=True)

        data = DATA/'runtime/traffic.bin'
        run('Run',build('NorthLanes'),data,out/'Paths.csv',out/'Motion.csv')
        subprocess.run([sys.executable,'-B','Tests/NorthLaneSupport.py',out],check=True)
        stream = build('NorthStream')
        run('StreamBefore',stream,data,'--before')
        run('Stream',stream,data)
        patrol = build('BendPatrol')
        run('Patrol',patrol,DATA,AFTER)
        if args.compare:
            run('PatrolBefore',patrol,DATA,AFTER,'--before')
        for name in (['PatrolBefore','Patrol'] if args.compare else ['Patrol']):
            with (out/(name+'.csv')).open() as f:
                rows = [row for row in csv.DictReader(f) if row['road']=='229']
            if len(rows)!=108:
                raise ValueError('patrol count')
            def count(key):
                return sum(float(r[key])>0. for r in rows)
            def peak(key):
                return round(max(float(r[key]) for r in rows),5)
            print(name,'finished',count('finished'),'body / hubs across centre',count('body_cross'),
                  count('hub_cross'),'hump / pothole m/s',peak('hump_mps'),peak('pit_mps'),
                  'lost sight',count('lost_frames'),'min margin',min(float(r['margin_m']) for r in rows))


if __name__=='__main__':
    main()
