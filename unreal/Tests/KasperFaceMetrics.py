"""Measure both packed P35H files and the actual PNGs. Run from unreal/."""
import argparse
import json
from pathlib import Path
import struct
import sys

import numpy as np
from PIL import Image

sys.path.insert(0, str(Path('Content/Python/Kasper').resolve()))
import KasperBake
import KasperHead
from KasperContourTest import _sample


def packed(folder):
    data = (folder/'runtime/kasper.rig').read_bytes()
    if struct.unpack_from('<4sII', data) != (b'P35H', 2, len(KasperBake.SECTIONS)):
        raise ValueError('Expected a Kasper P35H v2 model')
    pos = 36
    layers = {}
    for name in KasperBake.SECTIONS:
        n, count, keys = struct.unpack_from('<III', data, pos)
        pos += 12
        verts = np.frombuffer(data, KasperBake.VERTEX, n, pos)
        pos += verts.nbytes
        faces = np.frombuffer(data, '<u4', count, pos).reshape(-1, 3)
        pos += faces.nbytes+keys*KasperBake.KEY.itemsize
        layers[name] = verts, faces
    if pos != len(data):
        raise ValueError('Unexpected P35H length')
    return layers


def measure(folder, face, ids):
    verts, triangles = face
    uv = verts['uv']
    jaw = np.flatnonzero(uv[:, 1] < .8)
    neck = np.flatnonzero((uv[:, 1] > .82) & (uv[:, 0] > .42))
    shared, a, b = np.intersect1d(ids[jaw], ids[neck], return_indices=True)
    if len(shared) != 96:
        raise ValueError('Jaw seam mismatch')
    x, y, z = uv[triangles].astype(float).transpose(1, 0, 2)
    det = (y[:, 0]-x[:, 0])*(z[:, 1]-x[:, 1])-(y[:, 1]-x[:, 1])*(z[:, 0]-x[:, 0])
    errors = {}
    for name in ('face', 'face_n', 'face_r'):
        with Image.open(folder/'kasper'/(name+'.png')) as sheet:
            gap = abs(_sample(sheet, uv[jaw[a]])-_sample(sheet, uv[neck[b]]))
        errors[name] = dict(mean=float(gap.mean()), maximum=float(gap.max()))
    return dict(collapsed_uv=int(np.sum(abs(det) < 1.e-12)), seam_vertices=len(shared),
                seam_bilinear_byte_error=errors,
                png_bytes=sum(p.stat().st_size for p in (folder/'kasper').glob('*.png')))


def _guides(v, t):
    # The end of Hair may contain a variable number of independently
    # sampled single-triangle stubble tips. They have no persistent IDs.
    count = np.bincount(t.ravel(), minlength=len(v))
    last = np.flatnonzero((count[t] > 1).any(axis=1))[-1]+1
    size = int(t[:last].max())+1
    if not np.array_equal(t[last:].ravel(), np.arange(size, len(v))):
        raise ValueError('Unexpected Kasper stubble topology')
    return v[:size], t[:last], int(len(t)-last)


def report(before, after):
    prev, new = packed(before), packed(after)
    ids = KasperHead.decode('../ppl/kasper_cine.json', {})['source_vertex']
    data = {key: measure(src, mesh['Face'], ids) for key, src, mesh in
            [('before', before, prev), ('after', after, new)]}
    data['differences'] = {}
    for name in prev:
        a, t = prev[name]
        b, u = new[name]
        if name == 'Hair':
            a, t, old_count = _guides(a, t)
            b, u, new_count = _guides(b, u)
            data['stubble_triangles'] = dict(before=old_count, after=new_count)
        if (not np.array_equal(t, u) or not np.array_equal(a['joints'], b['joints'])
                or not np.array_equal(a['weights'], b['weights'])):
            raise ValueError('Unexpected topology or skin change in '+name)
        mm = np.linalg.norm(a['p'].astype(float)-b['p'], axis=1)*1000.
        data['differences'][name] = dict(existing_vertices=len(a), moved=int((mm > .001).sum()),
                                         maximum_mm=float(mm.max()))
    return data


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('before', 'after', 'out'):
        parser.add_argument(key, type=Path)
    args = parser.parse_args()
    args.out.write_text(json.dumps(report(args.before, args.after), indent=2)+'\n')
