"""From unreal/ run python3 -B Tests/check_fences.py [--reference] [--out Saved/Fences].
Standalone P35M. Optional 12-segment washer reference for the macro in FencePreview.
"""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile

parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--out',type=Path,default=Path('Saved/Fences'))
parser.add_argument('--reference',action='store_true')
args=parser.parse_args()
bake=Path('Source/PosadkaBake/Private')
out=args.out/('Reference12' if args.reference else '.')
out.mkdir(parents=True,exist_ok=True)
with tempfile.TemporaryDirectory(dir=out) as temp:
    h=(bake/'P35Fence.h').read_text(encoding='utf-8')
    cpp=Path('Tests/Fence.cpp').read_text(encoding='utf-8')
    if args.reference:
        if h.count(',28,')!=2 or cpp.count('(29*4+6*11)')!=1:
            raise RuntimeError('review flange tessellation')
        h=h.replace(',28,',',12,')
        cpp=cpp.replace('(29*4+6*11)','(13*4+6*11)')
    p=Path(temp)
    (p/'P35Fence.h').write_text(h,encoding='utf-8')
    (p/'Audit.cpp').write_text(cpp,encoding='utf-8')
    subprocess.run([os.getenv('CXX','g++'),'-std=c++20','-O2','-Wall','-Wextra','-Wshadow','-Werror',
                    '-pedantic','-I'+str(bake),p/'Audit.cpp','-o',p/'Fence.exe'],check=True)
    subprocess.run([p/'Fence.exe','Content/PosadkaData/meshes',out],check=True)
