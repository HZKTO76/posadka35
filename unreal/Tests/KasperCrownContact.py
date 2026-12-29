"""From unreal/ run python3 Tests/KasperCrownContact.py Saved/KasperCrown.

Use both red P35H files, including the packed blink keys. No bake or UE.
Units are millimetres. Only the original scalp guide IDs and barycentric
weights are read from the source head. All surfaces come from the exports.
"""
import argparse
import json
from pathlib import Path
import struct

import numpy as np
from scipy.spatial import cKDTree

from KasperFaceMetrics import KasperBake, KasperHead
from KasperGroomTest import pierce
from KasperLidScan import decode, deltas
from KasperProfileContact import require
from KasperSeatScan import _gap
from KasperSpecsTest import _clearance, _pairs
from KasperSweepTest import _exposure
from KasperWispsTest import _groups, _turn


def distal_half(strip):
    # Clip each of the two first-span triangles at t=.5. Preserve the
    # original diagonal B-C even on folded or twisted hair ribbons.
    a, b = strip[:, 0].transpose(1, 0, 2)
    c, d = strip[:, 1].transpose(1, 0, 2)
    ac, bc, bd = .5*(a+c), .5*(b+c), .5*(b+d)
    return np.stack((ac, bc, c, bc, bd, c, c, bd, d), axis=1).reshape(-1, 3, 3)


def blink_gap(hair, skin, movement):
    # Relative to half-blink every point in a face triangle moves by at
    # most half the largest vertex displacement. Group similar bounds so
    # large eyelid excursions don't invalidate the result at the temples.
    shift = .5*np.linalg.norm(movement, axis=2).max(1)
    bins = np.ceil(np.log2(np.maximum(.001, shift)))
    lower = .25
    for level in np.unique(bins):
        pick = bins == level
        travel = shift[pick].max()
        mid = skin[pick]+.5*movement[pick]
        margin = travel+lower
        lo, hi = mid.min((0, 1))-margin, mid.max((0, 1))+margin
        near = ((hair.min(1) <= hi) & (hair.max(1) >= lo)).all(1)
        if near.any():
            bound = _clearance(hair[near], mid, margin, vertex_edges=True)-travel
            require(bound > 0., f'Hair/skin separation unproven during blink ({bound:.6f} mm)')
            lower = min(lower, bound)
    return float(lower)


def scalp(model, ids):
    # Hair starts with three spans per guide. 288 selected guides have
    # six extra spans each, then brows, beard and stubble follow.
    h, f, keys = model['Hair']
    n = len(ids)
    end = 8*n+12*288
    count = 6*n+12*288
    v, tri = h[:end], f[:count]
    require(not len(keys) and (f[count:] >= end).all() and tri.max() < end, 'Unexpected scalp layout')
    require((v['joints'] == [4, 0, 0, 0]).all() and (v['weights'] == [255, 0, 0, 0]).all(),
            'Scalp must move with head joint 4')
    layer = dict(positions=v['p'], triangles=tri, strand_ids=ids)
    short, long = _groups(layer)
    require(long[0].shape == (288, 10, 2), 'Refined guide budget changed')
    used = np.concatenate((short[0].ravel(), long[0].ravel()))
    np.testing.assert_array_equal(np.sort(used), np.arange(end))
    return v, layer, (short, long)


def visible_skin(skin, eye, ids, weights):
    # Test geometric self-occlusion, independent of the hairstyle. Exclude
    # only the parent triangle at the exact endpoint of each finite ray.
    samples = np.einsum('ij,ijk->ik', weights, skin[ids])
    a, b, c = skin[ids].transpose(1, 0, 2)
    visible = (np.cross(b-a, c-a)*(eye-samples)).sum(1) > 0.
    def screen(p):
        return (p[..., :2]-eye[:2])/(p[..., 2:]-eye[2])

    xy = screen(skin)
    lo, hi = xy.min(1), xy.max(1)
    tree = cKDTree(screen(samples))
    groups = tree.query_ball_point(.5*(lo+hi), .5*(hi-lo).max(1), p=np.inf)
    i = np.repeat(np.arange(len(groups)), list(map(len, groups)))
    j = np.concatenate(groups).astype(int)
    other = i != ids[j]
    i, j = i[other], j[other]
    ray = np.stack((samples[j], np.broadcast_to(eye, (len(j), 3)), samples[j]), axis=1)
    visible[j[pierce(ray, skin[i])]] = False
    return visible


def sample_sites(model, after):
    # Freeze KasperSweepTest's sample triangle IDs and barycentric weights
    # on Before. Filtering the lower After crown by world Y again would
    # silently drop the outer third of the patch.
    v, tri, _ = model['Face']
    skin = v['p'][tri].astype(float)*1000.
    new = after['Face'][0]['p'][tri].astype(float)*1000.
    a, b, c = skin.transpose(1, 0, 2)
    n = np.cross(b-a, c-a)
    n /= np.linalg.norm(n, axis=1, keepdims=True)
    centre = skin.mean(1)
    x, y, z = centre.T
    w = np.array([[i+1/3, j+1/3, 5-i-j-2/3] for i in range(5) for j in range(5-i)])/5.
    for eye in np.array([[51., 1700., 820.], [4., 1637., 1186.]]):
        visible = (n*(eye-centre)).sum(1) > 80.
        sites = np.flatnonzero(visible & (abs(x) < 34.) & (y > 1720.) & (z > 66.))
        i, j = np.where(skin[sites, :, 1]@w.T > 1744.)
        common = visible_skin(skin, eye, sites[i], w[j]) & visible_skin(new, eye, sites[i], w[j])
        require(common.sum() > 2000, 'Scalp sample count dropped')
        yield eye, sites[i[common]], w[j[common]]


def measure(model, guide, sites):
    ids = np.flatnonzero(guide['length'] > 0)[::5]
    v, layer, groups = scalp(model, ids)
    p = v['p'].astype(float)*1000.
    f = layer['triangles']
    hair = p[f]
    face, tri, _ = model['Face']
    skin = face['p'][tri].astype(float)*1000.
    motion = deltas(model['Face'])[0][tri]*1000.
    idx = guide['triangle'][ids]
    w = guide['barycentric'][ids].astype(float)
    w /= w.sum(1, keepdims=True)
    roots = p[:8*len(ids)].reshape(-1, 4, 2, 3)[:, 0].mean(1)
    anchor = np.einsum('ij,ijk->ik', w, skin[idx])
    shut = anchor+np.einsum('ij,ijk->ik', w, motion[idx])
    neutral = float(np.linalg.norm(roots-anchor, axis=1).max())
    blink = float(np.linalg.norm(roots-shut, axis=1).max())
    require(neutral < .001 and blink < .12, f'Scalp anchor error {neutral}/{blink} mm')

    a, b, c = hair.transpose(1, 0, 2)
    normal = np.cross(b-a, c-a)
    size = np.linalg.norm(normal, axis=1)
    require(.5*size.min() > .001, 'Collapsed hair triangles')
    np.testing.assert_allclose(np.linalg.norm(v['n'], axis=1), 1., atol=2.e-7)
    facing = np.einsum('ij,ikj->ik', normal/size[:, None], v['n'][f]).min()
    require(facing > .08, f'Opposed scalp normals ({facing})')
    result = dict(guides=len(ids), vertices=len(v), triangles=len(f),
                  max_root_error_mm=neutral, max_blink_root_error_mm=blink,
                  min_area_mm2=float(.5*size.min()), min_normal_dot=float(facing))
    base, free, rays, ray_guides = [], [], [], []
    for label, (index, group) in zip(('ordinary', 'refined'), groups):
        strip = p[index]
        path = strip.mean(2)
        width = np.linalg.norm(strip[:, :, 1]-strip[:, :, 0], axis=2)
        require((width > 0.).all() and (np.diff(width, axis=1) < 0.).all(), 'Lost hair taper')
        require((np.diff(v['uv'][index, 1], axis=1) > 0.).all(), 'Hair UVs folded')
        turn = float(_turn(path))
        require(turn < 28., f'{label} turn {turn:.3f} degrees')
        a, b, c = skin[guide['triangle'][group['strand_ids']]].transpose(1, 0, 2)
        outward = np.cross(b-a, c-a)
        outward /= np.linalg.norm(outward, axis=1, keepdims=True)
        step = path[:, 1]-path[:, 0]
        rise = (step*outward).sum(1)
        require(rise.min() > 0., f"Inward scalp guides {group['strand_ids'][rise <= 0.]}")
        result[label] = dict(guides=len(path), spans=len(path[0])-1, max_turn_deg=turn,
                             min_root_rise_mm=float(rise.min()),
                             median_tip_width_mm=float(np.median(width[:, -1])))
        base.append(distal_half(strip))
        faces = group['triangles'].reshape(len(path), -1, 3)
        free.append(p[faces[:, 2:]].reshape(-1, 3, 3))
        # Ribbon edges can be embedded at the root. Check the shaft axis
        # closer to the root than the whole-width test.
        length = np.linalg.norm(step, axis=1, keepdims=True)
        require(length.min() > .05, 'Undersized root segment')
        start = path[:, 0]+.05*step/length
        rays.append(np.stack((start, path[:, 1], start), axis=1))
        ray_guides.append(group['strand_ids'])
    axes = np.concatenate(rays)
    cuts = []
    for t in (0., .5, 1.):
        failed = [r[pierce(r, s), 0] for r, s in _pairs(axes, skin+t*motion, .001)]
        cuts.append(sum(map(len, failed)))
        if cuts[-1]:
            indices = cKDTree(axes[:, 0]).query(np.concatenate(failed))[1]
            bad = np.unique(np.concatenate(ray_guides)[indices])
            raise ValueError(f'Shaft intersections at blink {t}, scalp guides {bad}')
    result['shaft_hits_by_blink'] = cuts
    result['distal_root_lower_mm'] = blink_gap(np.concatenate(base), skin, motion)
    result['free_lower_mm'] = blink_gap(np.concatenate(free), skin, motion)
    frame, faces, keys = model['Glasses']
    gap = _gap(hair, frame['p'][faces].astype(float)*1000.)
    require(not len(keys) and gap > .05, f'Scalp/glasses clearance {gap} mm')
    result['glasses_lower_mm'] = gap
    # Same two fixed sightlines as KasperForelockTest. Geometric coverage
    # only, independent of colour, roughness, exposure and rendering.
    result['scalp_visible'] = []
    for eye, ids, weights in sites:
        samples = np.einsum('ij,ijk->ik', weights, skin[ids])
        require(samples[:, 1].min() > eye[1], 'Coverage rays above sampled skin')
        result['scalp_visible'].append(dict(eye_mm=eye.tolist(), rays=len(samples),
                                            fraction=_exposure(samples, eye, layer)))
    return result


def compare(root):
    models = {}
    for name in ('Before', 'After'):
        raw = (root/name/'runtime/kasper.rig').read_bytes()
        require(struct.unpack_from('<4sII', raw) == (b'P35H', 2, len(KasperBake.SECTIONS)), 'Expected P35H v2')
        models[name] = decode(raw)
    np.testing.assert_array_equal(models['Before']['Face'][1], models['After']['Face'][1])
    guide = KasperHead.decode(Path('../ppl/kasper_cine.json'))['hair']['scalp']
    sites = list(sample_sites(models['Before'], models['After']))
    return {name: measure(model, guide, sites) for name, model in models.items()}


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('root', type=Path)
    root = cli.parse_args().root
    report = compare(root)
    output = root/'Report/Contact.json'
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(json.dumps(report, indent=2, allow_nan=False)+'\n', encoding='utf-8')
    print(output, report)
