"""Generate optional skinned P35W bodies from the two original P35H files.
No portraits, speech data, gait keys or save files are copied into an outfit.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import tempfile

import numpy as np
from PIL import Image

STYLES = {'hero': ('north', 'sport', 'plaid'), 'utug': ('teal', 'wine', 'school')}
VERTEX = np.dtype([('p','<f4',3), ('n','<f4',3), ('t','<f4',3), ('sign','<f4'),
                   ('uv','<f4',2), ('color','u1',4), ('joint','u1',4), ('weight','u1',4)])
assert VERTEX.itemsize == 60


def check(v, tri):
    if v.dtype != VERTEX or len(v.shape) != 1 or tri.ndim != 2 or tri.shape[1] != 3:
        raise ValueError('Invalid body layout')
    if not 0 < len(v) <= 65536 or not 0 < len(tri) <= 4*len(v) or tri.min() < 0 or tri.max() >= len(v):
        raise ValueError('Invalid body topology')
    if not (np.linalg.norm(v['p'], axis=1) <= 2.5).all() or not (np.abs(v['uv']) <= 2.).all():
        raise ValueError('Invalid position or UV')
    if not (np.abs(v['sign']) == 1).all() or v['joint'].max() >= 25 or (v['weight'].sum(1) != 255).any():
        raise ValueError('Invalid tangent sign or skin weights')
    for field in ('n', 't'):
        if not (np.abs((v[field]**2).sum(1)-1) <= .01).all():
            raise ValueError('Invalid normal or tangent')


def source(folder, role):
    blob = (folder/'runtime'/f'{role}.rig').read_bytes()
    n, i, blink = struct.unpack_from('<3I', blob, 36)
    expected = (15519,78561) if role == 'hero' else (16782,86439)
    if blob[:12] != struct.pack('<4sII', b'P35H', 2, 7) or (n,i) != expected or blink:
        raise ValueError(f'Unexpected {role} P35H body')
    v = np.frombuffer(blob, VERTEX, n, 48)
    tri = np.frombuffer(blob, '<i4', i, 48+60*n).reshape(-1,3)
    check(v, tri)
    return v, tri, *(Image.open(folder/role/key).convert('RGB') for key in ('body.png','body_n.png'))


def bake(folder, role, slot, target):
    if role == 'hero':
        from TsarevClothes import build
    else:
        from UtugClothes import build
    style = STYLES[role][slot-1]
    parts = source(folder, role)
    v, tri, color, normal = build(style, *(x.copy() for x in parts))
    check(v, tri)
    if color.size != parts[2].size or normal.size != parts[3].size:
        raise ValueError('Unexpected atlas dimensions')
    target.mkdir(parents=True, exist_ok=True)
    packet = struct.pack('<4s6I', b'P35W', 1, int(role=='utug'), slot, len(v), tri.size, 0)
    (target/'body.wear').write_bytes(packet + v.tobytes() + tri.astype('<i4').tobytes())
    color.save(target/'body.png')
    normal.save(target/'body_n.png')
    print(f'{role} {slot} {style} {len(v)} vertices, {len(tri)} triangles', flush=True)


def generate(data, utug):
    data.mkdir(parents=True, exist_ok=True)
    receipt = {'version': 1, 'files': {}, 'inputs': {}}
    for role in STYLES:
        folder = data if role == 'hero' else utug
        for key in (f'runtime/{role}.rig', f'{role}/body.png', f'{role}/body_n.png'):
            receipt['inputs'][key] = hashlib.sha256((folder/key).read_bytes()).hexdigest()
    for key in ('WardrobeBake.py', 'TsarevClothes.py', 'UtugClothes.py'):
        receipt['inputs'][key] = hashlib.sha256(Path(__file__).with_name(key).read_bytes()).hexdigest()
    with tempfile.TemporaryDirectory(dir=data) as tmp:
        root = Path(tmp)
        for role in STYLES:
            for slot in range(1,4):
                label = f'{role}_{slot}'
                target = root/'wardrobe'/label
                bake(data if role == 'hero' else utug, role, slot, target)
                (root/'runtime'/'wardrobe').mkdir(parents=True, exist_ok=True)
                (target/'body.wear').replace(root/'runtime'/'wardrobe'/(label+'.wear'))
        for path in sorted(root.rglob('*')):
            if path.is_file():
                name = path.relative_to(root)
                receipt['files'][name.as_posix()] = hashlib.sha256(path.read_bytes()).hexdigest()
                (data/name).parent.mkdir(parents=True, exist_ok=True)
                path.replace(data/name)
        (root/'receipt').write_text(json.dumps(receipt, sort_keys=True, indent=2)+'\n', encoding='utf8')
        (root/'receipt').replace(data/'wardrobe'/'receipt.json')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--data', type=Path, default=Path('Content/PosadkaData'))
    cli.add_argument('--utug', type=Path)
    args = cli.parse_args()
    generate(args.data, args.utug or args.data)
