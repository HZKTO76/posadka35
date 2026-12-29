"""From unreal/ run python3 Tests/KasperProfileContact.py Saved/KasperProfile.

Check the final P35H geometry, including the P35S seated body. Distances in
millimetres. Triangle clearances are conservative lower bounds, clipped at
the search margin. No generated head or wardrobe substitutes for the export.
"""
import argparse
import json
from pathlib import Path
import struct
import zlib

import numpy as np

from KasperFaceMetrics import KasperBake, KasperHead, _guides
from KasperLidScan import decode, deltas
from KasperChainTest import _nearest
from KasperCurbTest import _hidden, _linking
from KasperGroomTest import pierce
from KasperSeatScan import _crossings
from KasperSpecsTest import _bounds, _clearance, _pairs


def require(ok, detail):
    if not ok:
        raise ValueError(detail)


def gap(label, a, b, minimum, margin=1.):
    space = float(_clearance(a, b, margin, vertex_edges=True))
    require(space > minimum, f'{label} gap {space:.6f} mm, expected > {minimum}')
    return space


def facial_hair(model, skin, guide, blink_height):
    hair, tri, _ = model['Hair']
    v, f, count = _guides(hair, tri)
    ids = np.flatnonzero(guide['length'] > 0)
    require(len(ids) == 11000 and 1900 <= count <= 2190, 'Missing beard or stubble')
    # The last multi-segment ribbons are beard and moustache. Recover roots
    # independently from the original guide IDs and the *exported* skin.
    start = len(v)-6*len(ids)
    ribbons = v['p'][start:].astype(float).reshape(-1, 3, 2, 3)*1000.
    faces = f[-4*len(ids):].astype(int)-start
    pattern = np.array([0, 1, 2, 1, 3, 2, 2, 3, 4, 3, 5, 4])
    np.testing.assert_array_equal(faces.reshape(-1, 12), 6*np.arange(len(ids))[:, None]+pattern)
    weights = guide['barycentric'][ids].astype(float)
    weights /= weights.sum(1, keepdims=True)
    roots = np.einsum('ij,ijk->ik', weights, skin[guide['triangle'][ids]])
    error = np.linalg.norm(roots-ribbons[:, 0].mean(1), axis=1).max()
    require(error < .001, f'Detached beard roots by {error} mm')
    tips = hair['p'][len(v):].astype(float).reshape(-1, 3, 3)*1000.
    require(max(tips[..., 1].max(), ribbons[..., 1].max())+.25 < blink_height,
            'Moving eyelid triangles in facial hair contact zone')

    # Single-triangle stubble lacks persistent guide IDs. Each embedded root
    # must exit the skin in the first .15 mm, including around the chin fold.
    base = tips[:, :2].mean(1)
    direction = tips[:, 2]-base
    end = base+.15*direction/np.linalg.norm(direction, axis=1, keepdims=True)
    rays = np.stack((base, end, base), axis=1)
    attached = [r[pierce(r, s), 0] for r, s in _pairs(rays, skin, .001)]
    require(attached and len(np.unique(np.vstack(attached), axis=0)) == count,
            'Detached stubble roots')
    growth = tips[:, 2:]-tips[:, :2]
    tips[:, :2] += .15*growth/np.linalg.norm(growth, axis=2, keepdims=True)
    delta = ribbons[:, 1]-ribbons[:, 0]
    ribbons[:, 0] += delta*np.minimum(.95, .20/np.linalg.norm(delta, axis=2, keepdims=True))
    beard = ribbons.reshape(-1, 3)[faces]
    return dict(beard_roots=len(ids), max_root_error_mm=float(error), stubble_roots=count,
                beard_skin_mm=gap('Beard', beard, skin, .001, .25),
                stubble_skin_mm=gap('Stubble', tips, skin, .012, .25))


def necklace(model, skin):
    v, f, _ = model['Teeth']
    # Negative U marks metal. The red outfit also has a zipper below 1.35 m.
    mask = (v['uv'][:, 0] == -1.) & (v['p'][:, 1] > 1.35)
    ids = np.flatnonzero(mask)
    require(len(ids) == 112*14*6 and np.all(np.diff(ids) == 1), 'Missing necklace')
    p = v['p'][ids].astype(float)*1000.
    tri = f[mask[f].any(1)].astype(int)-ids[0]
    require(np.all(tri.reshape(112, 168*3)//84 == np.arange(112)[:, None]), 'Mixed chain topology')
    require(not len(_crossings(p, tri)), 'Chain self-intersection')
    loops = p.reshape(112, 14, 6, 3).mean(2)
    np.testing.assert_array_equal(abs(_linking(loops)), np.ones(112))
    links = p[tri].reshape(112, -1, 3, 3)
    centre, radius = _bounds(links.reshape(112, -1, 3))
    close = (abs(centre[:, None]-centre) <= radius[:, None]+radius+.5).all(2)
    i, j = np.where(np.triu(close, k=1))
    space = min(_clearance(links[a], links[b], .5) for a, b in zip(i, j))
    require(space > .05, f'Inter-link clearance {space} mm')
    chain = p[tri]
    report = dict(links=112, interlink_mm=float(space), chain_skin_mm=gap('Chain/skin', chain, skin, .05))
    return p.reshape(112, -1, 3), chain, report


def clothing(body, code, grey, skin, loops, chain):
    shirt = (code >= 206) & (code <= 225) if grey else code == 230
    centres = loops.mean(1)
    hidden = _hidden(centres, body[shirt])
    covered = int(np.sum((centres[:, 2] > 42.) & hidden))
    low, high = (15, 25) if grey else (18, 26)
    require(hidden[0] and low <= covered <= high and np.count_nonzero(hidden != np.roll(hidden, 1)) == 2,
            f'Unexpected chain tuck ({covered} front links)')
    # Verify support as well as separation. Reject a chain hovering above
    # the shoulders even when every triangle pair passes the collision test.
    surface = np.vstack((skin, body))
    lo, hi = surface.min(1), surface.max(1)
    distances = []
    for link in loops:
        near = ((lo <= link.max(0)+2.) & (hi >= link.min(0)-2.)).all(1)
        require(near.any(), 'Floating link')
        distances.append(_nearest(link, surface[near]))
    require(max(distances) < 1., f'Unsupported link ({max(distances)} mm)')
    result = dict(covered_front_links=covered, max_support_upper_mm=float(max(distances)))
    for name, surface, minimum in [('chain', chain, .05), ('face', skin, .5)]:
        cotton = gap(name+'/collar', surface, body[shirt], minimum)
        other = gap(name+'/body', surface, body[~shirt], minimum)
        result[name+'_collar_mm'] = cotton
        result[name+'_body_mm'] = min(cotton, other)
    return result


def check(folder, guide, seated=None):
    raw = (folder/'runtime/kasper.rig').read_bytes()
    require(struct.unpack_from('<4sII', raw) == (b'P35H', 2, len(KasperBake.SECTIONS)), 'P35H v2 required')
    model = decode(raw)
    for name, (v, _, keys) in model.items():
        require(np.isfinite(v['p']).all() and np.isfinite(keys['p']).all(), f'Invalid {name} coordinates')
        require(not len(keys) or name in ('Face', 'Lashes'), f'Unexpected {name} blink animation')
    face, tri, _ = model['Face']
    p = face['p'].astype(float)*1000.
    skin = p[tri]
    dp = deltas(model['Face'])[0]*1000.
    # Entire swept Y range of each triangle moved by the linear blink.
    moving = (dp[tri] != 0.).any((1, 2))
    height = np.minimum(p[:, 1], p[:, 1]+dp[:, 1])[tri[moving]].min()
    specs, f, _ = model['Glasses']
    frame = specs['p'][f].astype(float)*1000.
    specs_gaps = []
    for w in (0., .5, 1.):
        require(not len(_crossings(p+w*dp, tri)), f'Face self-intersection at blink {w}')
        specs_gaps.append(gap('Glasses/cheek', frame, (p+w*dp)[tri], .05))
    loops, chain, result = necklace(model, skin)
    result.update(facial_hair(model, skin, guide, height))
    result.update(face_crossings=0, glasses_skin_mm_by_blink=specs_gaps)
    body, f, _ = model['Body']
    poses = {'standing': body['p']}
    if seated is not None:
        pose = seated.read_bytes()
        header = (b'P35S', 1, len(body), zlib.adler32(body.tobytes()+f.tobytes()), zlib.adler32(pose[20:]))
        require(struct.unpack_from('<4sIIII', pose) == header, 'P35S mismatch with grey Body')
        poses['seated'] = np.frombuffer(pose, '<f4', offset=20).reshape(len(body), 10)[:, :3]
        require(np.isfinite(poses['seated']).all(), 'Invalid P35S coordinates')
    for name, xyz in poses.items():
        garment = xyz[f].astype(float)*1000.
        require(max(garment[..., 1].max(), chain[..., 1].max())+1. < height,
                'Moving eyelid triangles in collar contact zone')
        # Both contact surfaces are entirely above this crop in Y.
        upper = garment[..., 1].max(1) >= min(skin[..., 1].min(), chain[..., 1].min())-2.
        code = body['colors'][f[upper, 0], 0]
        result[name] = clothing(garment[upper], code, seated is not None, skin, loops, chain)
    return result


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('root', type=Path)
    root = cli.parse_args().root
    source = KasperHead.decode(Path('../ppl/kasper_cine.json'))['hair']['beard']
    report = dict(red=check(root/'After', source),
                  grey=check(root/'Grey/After', source, root/'After/runtime/kasper_seated.pose'))
    output = root/'Report/Contact.json'
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(json.dumps(report, indent=2, allow_nan=False)+'\n', encoding='utf-8')
    print(output, report)
