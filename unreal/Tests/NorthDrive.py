"""Dynamic crossing test for the northern end of Molodezhnaya on baked P35M.
From unreal/ with Python, NumPy and a C++20 compiler, after both area exports:
python -B Tests/NorthDrive.py Saved/Porches/After Saved/North/After Saved/North/Drive

The real APosadkaCar::Step advances the vehicle at 120 Hz. The host replaces
UE math and static wheel traces. Geometry is taken from the two city tiles,
with no Chaos hull sweep, dynamic traffic, vegetation or decorative layers.
Map data © OpenStreetMap contributors, ODbL 1.0.
"""
import argparse
import json
from pathlib import Path
import subprocess
import tempfile

import numpy as np

import BankCapture
from KharovskPoints import sections
from KharovskReference import DATA


def export(before, after, file):
    world = json.loads((DATA / 'runtime/world.json').read_bytes())
    tiles = {t['mesh']: t for t in world['tiles'] if t['mesh']}
    with file.open('w') as fp:
        for stage, root in enumerate((before, after)):
            for key in ('city_95', 'city_96'):
                folder = root if (root / (key+'.p35')).exists() else before
                if key == 'city_96' and folder != root:
                    raise ValueError(f'Missing pavement in {root}')
                for _, material, points, faces in sections(tiles[key], folder):
                    if not faces:
                        continue
                    tri = np.asarray(points)[np.asarray(faces)]
                    selected = ((tri.max(1) >= (-1605., -1265., .2)) &
                                (tri.min(1) <= (-1561., -1180., 2.1))).all(1)
                    for n in np.flatnonzero(selected):
                        # Face.Section in the BankCapture shim stores the MI here.
                        print(stage, int(key[5:]), material, n, *(tri[n].ravel()*100), file=fp)


def source():
    code = BankCapture.source(Path('Source/Posadka35/PosadkaCar.cpp'))
    code = code[:code.index('static void Capture(')]
    # Save the face chosen by each actual chassis ray. Subsequent side
    # and damage probes must never overwrite those first four hits.
    code = code.replace('static inline int Calls=0;', '''static inline int Calls=0, MI[4]{};''')
    code = code.replace('        return Found;', '''        if (Calls<=4)
            MI[Calls-1]=Found ? All[Hit.FaceIndex].Section : -1;
        return Found;''')
    if 'MI[Calls-1]' not in code:
        raise ValueError('check static trace hook')
    return code + Path(__file__).with_suffix('.inl').read_text(encoding='utf-8')


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    for name in ('before', 'after', 'out'):
        cli.add_argument(name, type=Path)
    args = cli.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(tmp) / 'NorthDrive.cpp'
        data = path.with_suffix('.txt')
        export(args.before, args.after, data)
        BankCapture.build(path, source())
        subprocess.run([str(path.with_suffix('')), str(data), str(args.out)], check=True)


if __name__ == '__main__':
    main()
