"""From unreal/ after RestoreData. C++20, Python 3.10+, NumPy, SciPy, Pillow.
The field checks for Molodezhnaya also require the North road exports.
"""
import argparse
import csv
import os
from pathlib import Path
import subprocess
import sys
import tempfile

DATA = Path('Content/PosadkaData/meshes')


def main():
    arg = argparse.ArgumentParser()
    arg.add_argument('out',type=Path,nargs='?',default=Path('Saved/Spruce'))
    arg.add_argument('--sanitize',action='store_true')
    arg.add_argument('--geometry-only',action='store_true')
    opt = arg.parse_args()
    out = opt.out
    out.mkdir(exist_ok=True,parents=True)
    with tempfile.TemporaryDirectory(dir=out) as tmp:
        test = Path(tmp)/'Spruce.exe'
        flags = (['-fsanitize=address,undefined','-fno-sanitize-recover=all','-fno-omit-frame-pointer','-O1']
                 if opt.sanitize else ['-O2'])
        subprocess.run([os.getenv('CXX','g++'),'-std=c++20','-Wshadow','-Wall','-Wextra','-Werror','-pedantic',
                        *flags,'-ISource/PosadkaBake/Private','Tests/Spruce.cpp','-o',test],check=True)
        with (out/'Geometry.csv').open('wb') as stream:
            subprocess.run([test,DATA,out],stdout=stream,check=True)
    print('Three models, nine meshes, identical MI62 per tree, source and failure checks passed.',flush=True)
    if opt.geometry_only:
        return
    def run(name,*args):
        subprocess.run([sys.executable,'-B','Tests/Spruce'+name+'.py',*args],check=True)
    run('Budget',out)
    with (out/'Budget.csv').open(encoding='utf-8') as f:
        costs = {(r['stage'],r['camera']):r for r in csv.DictReader(f)}
    for stage,view in costs:
        if stage!='after':
            continue
        a,b = costs['before',view],costs[stage,view]
        if (a['roots_390m']!=b['roots_390m'] or int(b['triangles'])>int(a['triangles']) or
                int(b['mi62_triangles'])>int(a['mi62_triangles']) or float(b['mi62_m2'])>float(a['mi62_m2'])):
            raise ValueError('review 390 m budget '+view)
    run('Silhouette',DATA,out/'Near',out/'Checks')
    run('Transitions',out,out/'Checks','--min-iou','.98','--max-area-delta','.02','--max-away','.002')


if __name__=='__main__':
    main()
