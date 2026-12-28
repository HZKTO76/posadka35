"""From unreal/ after check_north.py and check_north_lanes.py.
Provides the same three transforms to the clearance test and Blender.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
from NorthPlants import DATA, catalog


def main():
    cli = argparse.ArgumentParser()
    cli.add_argument('--paths',type=Path,default=Path('Saved/North/Lanes/Paths.csv'))
    cli.add_argument('--out',type=Path,default=Path('Saved/North/Canopy'))
    opt = cli.parse_args()
    out = opt.out
    out.mkdir(exist_ok=True,parents=True)
    world = json.loads((DATA/'runtime/world.json').read_bytes())
    source = ''.join(f'{mesh} {i} {x} {y} {z}\n'
                     for tile,mesh,i,_,x,y,z,_,_ in catalog(world) if tile=='detail_96')
    with tempfile.TemporaryDirectory(dir=out) as folder:
        def build(name):
            exe = Path(folder)/(name+'.exe')
            subprocess.run([os.getenv('CXX','g++'),'-std=c++20','-O2','-Wall','-Wextra','-Werror',
                            '-Wshadow','-pedantic','-ISource/Posadka35','-ISource/PosadkaBake/Private',
                            'Tests/'+name+'.cpp','-o',exe],check=True)
            return exe
        placements = subprocess.check_output([build('NorthCanopy')],input=source,text=True)
        after = out/'After.txt'
        after.write_text(placements,encoding='utf-8')
        subprocess.run([build('Porches'),DATA/'meshes',folder],check=True)
        subprocess.run([sys.executable,'-B','Tests/NorthContinuation.py',build('NorthPlants'),
                        Path(folder)/'After','Saved/North/After',out,'--after',after,'--paths',opt.paths],check=True)


if __name__=='__main__':
    main()
