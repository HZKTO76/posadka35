"""Measure the packed P35H, including a conservative bound over the entire blink."""
import argparse
import csv
import json
from pathlib import Path

import numpy as np
from scipy.spatial import cKDTree
from PIL import Image

from KasperEyeScan import ALIGNED, project
from KasperGroomTest import hits
from KasperLidScan import decode, deltas, envelope


def endpoints(layer):
    start = layer[0]['p'].astype(float)
    return np.stack((start, start+deltas(layer)[0]), 1)*1000.


def bound(model, centres):
    eye, faces, keys = model['Eyes']
    joints = eye['joints'][:, 0]
    if (len(keys) or not np.array_equal(np.unique(joints), [25, 26])
            or np.ptp(joints[faces], axis=1).any() or (eye['weights'][:, 0] != 255).any()):
        raise ValueError('Each globe must rotate rigidly')
    lash, triangles, _ = model['Lashes']
    strands = endpoints(model['Lashes']).reshape(-1, 6, 2, 3)
    pattern = [0, 1, 2, 1, 3, 2, 2, 3, 4, 3, 5, 4]
    np.testing.assert_array_equal(triangles.reshape(-1, 12), np.arange(len(strands))[:, None]*6+pattern)
    if (lash['joints'][:, 0] != 4).any() or (lash['weights'][:, 0] != 255).any():
        raise ValueError('Unexpected lash bone')
    roots = strands[:, :2].mean(1)
    skin = endpoints(model['Face'])
    tri = model['Face'][1]
    stats = []
    for side, centre in enumerate(centres):
        # Every gaze rotation stays inside the sphere. Find one separating
        # plane per ribbon, then test all six vertices at both endpoints.
        # Their interpolants and all barycentric combinations stay on the
        # same side of the plane, even between the sampled blink phases.
        globe = eye['p'][joints == side+25].astype(float)*1000.
        radius = np.linalg.norm(globe-centre, axis=1).max()
        orig = roots[:, 0]-centre
        path = roots[:, 1]-roots[:, 0]
        t = np.clip(-(orig*path).sum(1)/np.maximum(1.e-16, (path*path).sum(1)), 0., 1.)
        axis = orig+t[:, None]*path
        axis /= np.linalg.norm(axis, axis=1, keepdims=True)
        gap = np.einsum('ijkl,il->ijk', strands-centre, axis).min()-radius
        if not gap > .12:
            raise ValueError('Unproven clearance at eye '+str(side))

        # Reconstruct a single matching pair of skin anchors directly
        # from the packed face, including the four split eyelid vertices.
        local = roots[roots[:, 0, 0]*centre[0] > 0.]
        near = np.linalg.norm(skin[:, 0]-centre, axis=1) < 23.
        grid = np.array([(i, j, 8-i-j) for i in range(9) for j in range(9-i)])
        points = np.einsum('ijkl,mj->imkl', skin[tri[near[tri].all(1)]], (grid+.25)/8.75)
        candidates = points.reshape(-1, 6)
        _, ids = cKDTree(candidates).query(local.reshape(-1, 6))
        error = np.linalg.norm(candidates[ids].reshape(-1, 2, 3)-local, axis=2).max()
        if len(np.unique(ids)) != len(local) or not error < .0002:
            raise ValueError('Duplicate or detached follicle')
        stats.append(dict(joint=25+side, radius_mm=float(radius), clearance_mm=float(gap),
                          roots=len(local), max_anchor_error_mm=float(error)))
    return stats


def readings(model, centres, fitted):
    info = envelope(model['Lashes'])
    v, tri, _ = model['Lashes']
    p = v['p'].astype(float)*1000.
    strips = p.reshape(-1, 3, 2, 3)
    middle = strips.mean(2)
    width = np.linalg.norm(strips[:, 0, 1]-strips[:, 0, 0], axis=1)
    length = np.linalg.norm(np.diff(middle, axis=1), axis=2).sum(1)
    rise = middle[:, -1, 1]-middle[:, 0, 1]
    upper = v['n'][::6, 1] < 0.
    a, b, c = project(p, ALIGNED)[tri].transpose(1, 0, 2)
    x, y = (b-a).T
    z, w = (c-a).T
    # Surface projection before occlusion. This is not a visible pixel count.
    area = (.5*abs(x*w-z*y)).reshape(len(upper), 4).sum(1)
    for name, mask in [('upper', upper), ('lower', ~upper)]:
        info[name] = dict(count=int(mask.sum()), width_mm=float(np.median(width[mask])),
                          length_mm=float(np.median(length[mask])), dy_mm=float(np.median(rise[mask])),
                          projected_area_px2=float(area[mask].sum()))
    info['distinct_rgba'] = len(np.unique(v['colors'], axis=0))
    if fitted:
        if (info['opposed_corners'] or info['min_tangent_projection'] <= .8 or
                not (rise[~upper] < 0.).all() or not (rise[upper] > 0.).all()):
            raise ValueError('Lash frame or direction')
        info['bounds'] = bound(model, centres)
    return info


def skin_contacts(model, phases):
    # Cut off the first 0.20 mm of embedded root, using the centreline
    # parameter for both sides. Test the rest of both segments against skin.
    face, lash = (endpoints(model[k]) for k in ('Face', 'Lashes'))
    tri = model['Face'][1]
    corners = face[tri].reshape(len(tri), -1, 3)
    lo, hi = lash.min((0, 1)), lash.max((0, 1))
    keep = ((corners.min(1) <= hi) & (corners.max(1) >= lo)).all(1)
    sections = model['Lashes'][1].reshape(-1, 4, 3)
    # hits() skips two embedded triangles. Supply the clipped first pair
    # again so it tests all four actual triangles of each strand.
    tests = np.concatenate([sections[:, :2], sections], axis=1).reshape(-1, 3)
    for phase in np.linspace(0., 1., phases):
        skin = (1.-phase)*face[:, 0]+phase*face[:, 1]
        strands = ((1.-phase)*lash[:, 0]+phase*lash[:, 1]).reshape(-1, 3, 2, 3)
        axis = strands[:, 1]-strands[:, 0]
        length = np.linalg.norm(axis.mean(1), axis=1)
        if not (length > .2).all():
            raise ValueError('Short lash stem')
        strands[:, 0] += axis*(.2/length)[:, None, None]
        contacts = hits(dict(positions=skin*.001, triangles=tri[keep]),
                        dict(positions=strands.reshape(-1, 3)*.001, triangles=tests,
                             strand_ids=np.arange(len(strands))))
        yield dict(blink=float(phase), intersecting_lashes=int(np.count_nonzero(contacts)))


def skin_maps(folders, manifests):
    maps = [{k: v for k, v in m['outputs'].items() if k.endswith('.png')} for m in manifests]
    if maps[0].keys() != maps[1].keys() or len(maps[0]) != 5:
        raise ValueError('Unexpected atlas list')
    result = {}
    for name in maps[0]:
        if 'face' not in name:
            if maps[0][name] != maps[1][name]:
                raise ValueError('Body map changed')
            continue
        arrays = []
        for path in folders:
            with Image.open(path/name) as image:
                arrays.append(np.array(image))
        a, b = arrays
        if a.shape != b.shape:
            raise ValueError('Face map resized')
        y, x = np.nonzero((a != b).any(2))
        if not 0 < len(y) < a.shape[0]*a.shape[1]*.005:
            raise ValueError('Unexpected extent of waterline change')
        result[name] = dict(pixels=len(y), size=list(a.shape[:2][::-1]),
                            bounds=[int(x.min()), int(y.min()), int(x.max()), int(y.max())],
                            bytes=[(path/name).stat().st_size for path in folders])
    return result


def scan(root):
    result = {}
    for look in ('Red', 'Grey'):
        folders = [root/look/name for name in ('Before', 'After')]
        left, right = [(d/'runtime/kasper.rig').read_bytes() for d in folders]
        if left[:36] != right[:36]:
            raise ValueError('Model or eye centres changed')
        centres = np.frombuffer(right, '<f4', 6, 12).astype(float).reshape(2, 3)*1000.
        before, after = decode(left), decode(right)
        for key in before:
            for a, b in zip(before[key], after[key], strict=True):
                if a.dtype.names and key in ('Lashes', 'Eyes'):
                    skip = {'colors'} if key == 'Eyes' else {'p', 'n', 't', 'colors'}
                    for name in set(a.dtype.names)-skip:
                        np.testing.assert_array_equal(a[name], b[name])
                else:
                    np.testing.assert_array_equal(a, b)
        manifests = [json.loads((f/'kasper.json').read_text()) for f in folders]
        maps = skin_maps(folders, manifests)
        a, b = [model['Eyes'][0]['colors'] for model in (before, after)]
        changed = int((a != b).any(1).sum())
        if not changed or len(left) != len(right):
            raise ValueError('Expected only in-place vertex changes')
        info = dict(bytes_before=len(left), bytes_after=len(right), maps=maps, changed_eye_vertices=changed,
                    before=readings(before, centres, False), after=readings(after, centres, True))
        rows = []
        for stage, model, phases in [('before', before, 5), ('after', after, 33)]:
            for row in skin_contacts(model, phases):
                if stage == 'after' and row['intersecting_lashes']:
                    raise ValueError((look, stage, row))
                rows.append(dict(stage=stage, **row))
        with (root/'Report'/(look+'-skin.csv')).open('w', newline='') as f:
            writer = csv.DictWriter(f, fieldnames=rows[0].keys(), lineterminator='\n')
            writer.writeheader()
            writer.writerows(rows)
        result[look] = info
        print(look, info)
    (root/'Report/Fit.json').write_text(json.dumps(result, indent=2)+'\n')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('root', type=Path)
    scan(parser.parse_args().root)
