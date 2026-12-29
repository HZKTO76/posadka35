"""Run from unreal/: PYTHONPATH=Content/Python/Kasper python3 Tests/KasperGroomTest.py

NumPy only unless --contacts (SciPy). Both cases read Kasper's project
data locally. The optional check tests the free ribbon segments against
face triangles. The first segment, with its embedded root, is excluded.
"""
import argparse
from pathlib import Path

import numpy as np

from KasperHead import decode
from KasperGroom import build, scalp_mask, lash_pair
import KasperEyes


def check(ok, reason):
    if not ok:
        raise ValueError('Kasper groom: ' + reason)


def dot(a, b):
    return np.einsum('...i,...i->...', a, b)


def pierce(a, b):
    # Moller-Trumbore, each of the three finite edges of a against b.
    line = np.roll(a, -1, axis=1) - a
    x, y, z = b.transpose(1, 0, 2)
    u, v = (y-x)[:, None], (z-x)[:, None]
    p = np.cross(line, v)
    det = dot(u, p)
    valid = np.abs(det) > 1.e-12
    inv = 1./np.where(valid, det, 1.)
    delta = a-x[:, None]
    s = dot(delta, p)*inv
    q = np.cross(delta, u)
    t, r = dot(line, q)*inv, dot(v, q)*inv
    return (valid & (s >= 0) & (t >= 0) & (s+t <= 1) & (r >= 0) & (r <= 1)).any(1)


def hits(head, groom):
    from scipy.spatial import cKDTree
    skin = head['positions'][head['triangles']].astype(float)*1000.
    low, high = skin.min(1), skin.max(1)
    mid = .5*(low+high)
    radius = np.linalg.norm(high-mid, axis=1).max()
    tree = cKDTree(mid)
    count = len(groom['strand_ids'])
    free = groom['triangles'].reshape(count, -1, 3)[:, 2:]
    ribbons = groom['positions'][free.reshape(-1, 3)].astype(float)*1000.
    result = np.zeros(count, dtype='i4')
    for start in range(0, len(ribbons), 256):
        face = ribbons[start:start+256]
        lo, hi = face.min(1), face.max(1)
        centre = .5*(lo+hi)
        groups = tree.query_ball_point(centre, radius+np.linalg.norm(hi-centre, axis=1))
        i = np.repeat(np.arange(len(face)), list(map(len, groups)))
        j = np.concatenate(groups).astype('i4')
        keep = ((lo[i] <= high[j]) & (hi[i] >= low[j])).all(1)
        i, j = i[keep], j[keep]
        strip, mesh = face[i], skin[j]
        cuts = pierce(strip, mesh) | pierce(mesh, strip)
        np.add.at(result, (i[cuts]+start)//free.shape[1], 1)
    return result


def inspect(head, group, contacts, refine=False, fitted=None):
    def generate(blend=False):
        if fitted is not None:
            return fitted(head, group, follow_skin=blend)
        return build(head, group, follow_skin=blend, refine=refine)
    g = generate()
    tri, p = g['triangles'], g['positions']
    count = len(g['strand_ids'])
    check(np.isfinite(p).all() and tri.min() == 0 and tri.max() == len(p)-1, 'position')
    mesh = p.astype(float)[tri]
    a, b, c = mesh.transpose(1, 0, 2)
    cross = np.cross(b-a, c-a)
    size = np.linalg.norm(cross, axis=1)
    check(size.min() > 1.e-11, 'collapsed triangle')
    normal = g['normals']
    check(np.max(abs(dot(normal, normal)-1.)) < 1.e-6, 'normal length')
    cosine = dot((cross/size[:, None])[:, None], normal[tri])
    check(cosine.min() > 0., 'inverted winding')
    guide = head['hair'][group]
    ids = g['strand_ids']
    surface = head['triangles'][guide['triangle'][ids]]
    origin = np.einsum('ij,ijk->ik', guide['barycentric'][ids].astype(float),
                       head['positions'][surface])
    strips = p.astype(float).reshape(count, -1, 2, 3)
    error = np.linalg.norm(strips[:, 0].mean(1)-origin, axis=1)
    check(error.max() < 3.e-7, 'detached root')
    width = np.linalg.norm(strips[:, :, 0]-strips[:, :, 1], axis=2)
    check((np.diff(width, axis=1) < 0).all(), 'taper')
    check((g['weights'].sum(1) == 255).all() and
          (g['joints'][g['weights'] > 0] == 4).all(), 'P35H rigid joint')
    blended = generate(True)
    check((blended['weights'].sum(1) == 255).all() and
          np.array_equal(blended['positions'], p), 'blended joints')
    print('refined' if refine else 'source', group, count, 'strands', len(p), 'vertices', len(tri), 'triangles',
          'max root distance mm', round(error.max()*1000, 7),
          'min area mm2', round(size.min()*5.e5, 6), flush=True)
    if contacts:
        contact = hits(head, g)
        print(group, 'crossings', int(contact.sum()), 'strands', int((contact > 0).sum()),
              flush=True)
        check(not contact.any(), 'free segments touch skin')
    return strips*1000., size.reshape(count, -1).sum(1)*5.e5


def compare(group, original, refined):
    base, old_area = original
    current, new_area = refined
    a, b = (v[:, 0].mean(1) for v in (base, current))
    check(np.max(np.linalg.norm(a-b, axis=1)) < .001, 'root displacement')
    x, y, _ = a.T
    if group == 'scalp':
        old, new = (v[:, -1, :, 1].mean(1) for v in (base, current))
        check(new.max() < old.max()-12., 'standing ends')
        print('crown height mm', round(old.max(), 3), round(new.max(), 3))
    elif group == 'beard':
        for region, mask in [('chin', y < 1558.), ('moustache', y > 1600.),
                             ('bridge', (y > 1570.) & (y < 1588.) & (abs(x) < 14.))]:
            before, after = old_area[mask].sum(), new_area[mask].sum()
            check(.10 < after/before < .75, 'facial hair density')
            print(region, 'strip area mm2', round(before, 3), round(after, 3))


def blink_test(head, path, contacts):
    blink = decode(path, {'blinkL': 1., 'blinkR': 1.})
    closed = KasperEyes.close_lids(head, blink)
    eye = KasperEyes.build(head['eyes'])
    neutral, target = lash_pair(head, closed)
    guides = head['hair']['lash']
    tri = head['triangles'][guides['triangle']]
    max_error = 0.
    minimum = 1.
    for t in np.linspace(0., 1., 9):
        p = (1.-t)*head['positions']+t*closed['positions']
        v = (1.-t)*neutral['positions']+t*target['positions']
        n = (1.-t)*neutral['normals']+t*target['normals']
        root = np.einsum('ij,ijk->ik', guides['barycentric'].astype(float), p[tri])
        err = np.linalg.norm(root-v.reshape(-1, 3, 2, 3)[:, 0].astype(float).mean(1), axis=1)
        max_error = max(max_error, float(err.max()))
        check(err.max() < 5.e-7, 'detached lash during blink')
        idx = neutral['triangles']
        a, b, c = v[idx].astype(float).transpose(1, 0, 2)
        cross = np.cross(b-a, c-a)
        unit = cross/np.linalg.norm(cross, axis=1, keepdims=True)
        facing = dot(unit[:, None], n[idx])
        minimum = min(minimum, float(facing.min()))
        check(facing.min() > 0., 'flipped lash during blink')
        if contacts:
            lashes = dict(neutral, positions=v)
            skin = hits(dict(head, positions=p), lashes)
            globe = hits(eye, lashes)
            print('blink', t, 'skin', skin.sum(), 'eye', globe.sum(), flush=True)
            check(not skin.any() and not globe.any(), 'lash collision')
    print('blink max root error mm', round(max_error*1000, 7),
          'minimum unnormalised facing', round(minimum, 5))


def main(opt):
    head = decode(opt.path)
    mask = scalp_mask(head)
    check(mask.min() == 0 and mask.max() == 1, 'coverage range')
    check(np.isfinite(mask).all() and len(mask) == len(head['positions']), 'coverage size')
    for group in head['hair']:
        original = inspect(head, group, opt.contacts)
        if group in ('scalp', 'beard'):
            refined = inspect(head, group, opt.contacts, refine=True)
            compare(group, original, refined)
    blink_test(head, opt.path, opt.contacts)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('path', type=Path, nargs='?', default='../ppl/kasper_cine.json')
    parser.add_argument('--contacts', action='store_true')
    main(parser.parse_args())
