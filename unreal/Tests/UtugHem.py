"""Count internal tuxedo contacts in the exact three UtugSeamView poses."""
import argparse
from pathlib import Path
import subprocess

import numpy as np

from UtugSource import crossings, read_layer


def measure(exe, data, actor):
    with (actor/'runtime/utug.rig').open('rb') as f:
        f.seek(36)
        body, tri, _ = read_layer(f)
        stride = 4 + 24*(len(body)+sum(len(read_layer(f)[0]) for _ in range(6)))
        if f.read(1):
            raise ValueError('Trailing P35H data')
    arms = np.isin(body['joints'][:, 0], [5, 6, 7, 9, 10, 11])
    panels = (tri.min(1) >= 6985) & (tri.max(1) < 13738)
    hem = tri[panels & (body['p'][tri, 1].min(1) < 1.15) & ~arms[tri].any(1)]
    if len(hem) != 2804:
        raise ValueError('Unexpected jacket')
    # Both button disks, including their UV splits. See Buttons::Which
    # in UtugButtons.cpp. Each triangle belongs entirely to one layer.
    button = ((6985 <= hem) & (hem <= 7275)) | ((13712 <= hem) & (hem <= 13715))
    if (button.any(1) != button.all(1)).any() or button.all(1).sum() != 448:
        raise ValueError('Unexpected button topology')
    cloth = ~button.any(1)
    raw = subprocess.check_output([exe.resolve(), data, actor])
    if len(raw) != 3*stride:
        raise ValueError('Unexpected pose count')
    total = 0
    print('pose,triangles,internal_pairs,cloth_pairs')
    for i, pose in enumerate(('walk', 'run', 'drive')):
        offset = i*stride
        if raw[offset:offset+4] != b'WALK':
            raise ValueError('Missing pose')
        vertices = np.frombuffer(raw, '<f4', 6*len(body), offset+4).reshape(-1, 6)
        # WALK stores positions in cm. The common tolerance is in metres.
        xyz = vertices[:, :3].astype(float)*.01
        hits = crossings(dict(positions=xyz, triangles=hem))
        pairs = np.count_nonzero(cloth[hits].all(1))
        total += pairs
        print(f'{pose},{len(hem)},{len(hits)},{pairs}')
    return total


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('exe', 'data', 'actor'):
        cli.add_argument(key, type=Path)
    cli.add_argument('--strict', action='store_true',
                     help='Fail if any pose has cloth-to-cloth crossings, excluding buttons')
    args = cli.parse_args()
    pairs = measure(args.exe, args.data, args.actor)
    if args.strict and pairs:
        raise SystemExit(f'Jacket cloth crossings across three poses: {pairs}')
