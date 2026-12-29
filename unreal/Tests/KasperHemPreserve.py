"""Compare two complete KasperBake --seated --ramen directories. JSON to stdout."""
import argparse
import json
from pathlib import Path
import struct
import zlib

import numpy as np
from PIL import Image

from KasperFaceMetrics import KasperBake
from KasperLidScan import decode


POSE = 'runtime/kasper_seated.pose'
RAMEN = 'runtime/kasper_ramen.rig'
MAPS = ('kasper/ramen/body.png', 'kasper/ramen/body_n.png')
OLD_SIZE, NEW_SIZE = (2240, 1136), (2240, 1648)


def require(condition, message):
    if not condition:
        raise ValueError(message)


def verify(root, inputs):
    paths = {p.relative_to(root).as_posix() for p in root.rglob('*') if p.is_file()}
    expected = {POSE}
    face = {f'kasper/{name}.png' for name in ('face', 'face_n', 'face_r')}
    for name in ('kasper', 'kasper_melange', 'kasper_ramen'):
        manifest, rig = name+'.json', 'runtime/'+name+'.rig'
        folder = name.replace('_', '/')
        outputs = face | {rig, folder+'/body.png', folder+'/body_n.png'}
        expected.update(outputs | {manifest})
        info = json.loads((root/manifest).read_text(encoding='utf-8'))
        require(info['inputs'] == inputs, f'Source mismatch in {root/manifest}')
        require(set(info['outputs']) == outputs, f'Wrong file list in {root/manifest}')
        for path in outputs:
            require(info['outputs'][path] == KasperBake.digest(root/path), f'Digest mismatch in {root/path}')
        raw = (root/rig).read_bytes()
        require(struct.unpack_from('<4sII', raw) == (b'P35H', 2, len(KasperBake.SECTIONS)),
                f'Invalid header in {root/rig}')
        parts = decode(raw)
        sizes = {key: dict(vertices=len(v), triangles=len(f), blink=len(k)) for key, (v, f, k) in parts.items()}
        require(sizes == info['sections'], f'Section mismatch in {root/manifest}')
        if name == 'kasper_melange':
            pose = (root/POSE).read_bytes()
            v, f, _ = parts['Body']
            bind = zlib.adler32(raw[48:48+v.nbytes+f.nbytes])
            header = (b'P35S', 1, len(v), bind, zlib.adler32(pose[20:]))
            require(len(pose) == 20+40*len(v) and struct.unpack_from('<4sIIII', pose) == header,
                    f'Wrong grey seated pose in {root/POSE}')
    require(paths == expected, f'Unexpected file set in {root}: {sorted(paths ^ expected)}')
    return paths


def arms(before, after):
    v, f, keys = before
    w, g, other = after
    require(len(v) == 59810 and len(w) > len(v) and not len(keys) and not len(other),
            'Expected extended standing Ramen Body')

    def select(layer):
        return (layer['colors'][:, 0] == 128) & (layer['p'][:, 1] < 1.4)

    left, right = select(v), select(w)
    ids = np.flatnonzero(left)
    require(len(ids) > 0 and np.array_equal(ids, np.flatnonzero(right)), 'Arm indices changed')
    faces = f[left[f].any(1)]
    np.testing.assert_array_equal(faces, g[right[g].any(1)])
    for key in ('p', 'n', 'sign', 'colors', 'joints', 'weights'):
        require(v[key][ids].tobytes() == w[key][ids].tobytes(), f'Arm {key} changed')
    # Local V was renormalized across a taller image. Compare source
    # texel coordinates, not the packed fractions or the stretched UE mips.
    uv_error = abs(v['uv'][ids]*OLD_SIZE-w['uv'][ids]*NEW_SIZE).max(0)
    require(uv_error.max() < .001, f'Arm texel moved by {uv_error} pixels')
    dt = np.linalg.norm(w['t'][ids].astype(float)-v['t'][ids], axis=1).max()
    require(dt < .0002, f'Arm tangent drift {dt}')
    return dict(vertices=len(ids), triangles=len(faces), moved=0, max_uv_error_px=uv_error.tolist(),
                max_tangent_delta=float(dt), body_vertices=[len(v), len(w)], body_triangles=[len(f), len(g)])


def compare(before, after):
    inputs = {p.name: KasperBake.digest(p) for p in Path('../ppl').glob('kasper*') if p.is_file()}
    require(inputs, 'Run from unreal/ with project sources in ../ppl')
    paths = verify(before, inputs)
    verify(after, inputs)
    identical = sorted(paths-{RAMEN, 'kasper_ramen.json', *MAPS})
    for path in identical:
        require((before/path).read_bytes() == (after/path).read_bytes(), f'Unrelated change in {path}')
    for path in MAPS:
        with Image.open(before/path) as old, Image.open(after/path) as new:
            require(old.mode == new.mode == 'RGB' and (old.size, new.size) == (OLD_SIZE, NEW_SIZE),
                    f'Unexpected Ramen atlas size or mode in {path}')
            require(old.tobytes() == new.crop((0, 0, *OLD_SIZE)).tobytes(), f'Old texels changed in {path}')
    a, b = ((root/RAMEN).read_bytes() for root in (before, after))
    require(a[:36] == b[:36], 'Ramen eye centres or header changed')
    first, last = decode(a), decode(b)
    for name in first:
        if name != 'Body':
            for old, new in zip(first[name], last[name], strict=True):
                require(old.tobytes() == new.tobytes(), f'Ramen {name} changed')
    return dict(files_per_export=len(paths), verified_manifests=6, byte_identical=identical,
                unchanged_rgb_rows={name: OLD_SIZE[1] for name in MAPS},
                unchanged_sections=[name for name in first if name != 'Body'],
                arms=arms(first['Body'], last['Body']))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('before', type=Path)
    parser.add_argument('after', type=Path)
    args = parser.parse_args()
    print(json.dumps(compare(args.before, args.after), indent=2, allow_nan=False))
