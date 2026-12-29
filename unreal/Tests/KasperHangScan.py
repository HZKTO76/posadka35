"""Measure the exported standing arms and verify C++ frames, in millimetres."""
import argparse
import json
from pathlib import Path

import numpy as np

from KasperFaceMetrics import packed
from KasperLidScan import decode
import KasperBody
import KasperBoard
from KasperSeatProjection import cameras
from KasperSpecsTest import _clearance
from KasperStanceTest import crossings


def _angle(u, v):
    return float(np.degrees(np.arccos(np.clip(np.dot(u, v)/np.linalg.norm(u)/np.linalg.norm(v), -1., 1.))))


def _fingers(raw, points, side):
    # Recover the four rays from the unposed source mesh before measuring
    # their end-to-end direction in the posed C++ stream. No per-finger bones.
    rest = raw['positions']*1000.
    choose = (raw['kind'] == 0) & (rest[:, 0]*side > 0.) & (rest[:, 1] < 705.)
    xyz, first, weld = np.unique(rest[choose], axis=0, return_index=True, return_inverse=True)
    ids = np.flatnonzero(choose)[first]
    mapping = np.full(len(choose), -1)
    mapping[choose] = weld.ravel()
    faces = raw['triangles']
    tri = mapping[faces[choose[faces].all(1)]]
    label = np.arange(len(ids))
    for _ in range(len(ids)):
        prev = label.copy()
        np.minimum.at(label, tri, label[tri].min(1)[:, None])
        label = label[label]
        if np.array_equal(prev, label):
            break
    digits = []
    for component in np.unique(label):
        rows = np.flatnonzero(label == component)
        if len(rows) < 10:
            continue
        rows = rows[xyz[rows, 1].argsort()]
        ray = points[ids[rows[:8]]].mean(0)-points[ids[rows[-8:]]].mean(0)
        digits.append((float(xyz[rows, 2].mean()), _angle(ray, [0., -1., 0.])))
    if len(digits) != 4:
        raise ValueError('Unrecognised finger topology')
    return [round(v, 3) for _, v in sorted(digits)]


def _side(raw, points, skin, side):
    def joint(index):
        return ((raw['joints'] == index)*raw['weights']).sum(1) > 67
    top = 5 if side == 1 else 9
    pivot = []
    for joint_id in range(top, top+3):
        region = (raw['kind'] == 0) & joint(joint_id) & joint(joint_id+1)
        pivot.append(points[:len(region)][region].mean(0))
    e, w, k = pivot
    mesh = skin[(side*skin[:, :, 0] > 0.).all(1)]
    other = np.roll(mesh, -1, axis=1)
    sections = []
    for height in range(1070, 829, -30):
        cut = (mesh[:, :, 1] >= height) & (other[:, :, 1] < height)
        a, b = mesh[cut], other[cut]
        chord = a+(height-a[:, 1:2])*(b-a)/(b[:, 1:2]-a[:, 1:2])
        sections.append(.5*(chord.min(0)+chord.max(0)))
    rise = np.diff(np.array(sections), axis=0)
    angle = np.degrees(np.arctan2(abs(rise[:, 0]), -rise[:, 1]))
    return dict(wrist_deg=round(_angle(w-e, k-w), 3), max_front_deg=round(float(angle.max()), 3),
                fingers_deg=_fingers(raw, points, side),
                elbow_wrist_knuckles_mm=np.round(pivot, 3).tolist(),
                sections_mm=np.round(sections, 3).tolist())


def _stream(folder):
    parts = packed(folder)
    path = folder/'neutral.bin'
    with path.open('rb') as file:
        if file.read(4) != b'WALK':
            raise ValueError('Expected standing C++ pose')
        xyz = np.fromfile(file, '<f4').reshape(-1, 6)
    if len(xyz) != sum(len(v) for v, _ in parts.values()) or not np.isfinite(xyz).all():
        raise ValueError('Unexpected capture length or values')
    points = xyz[:, [1, 2, 0]]*[-10., 10., 10.]
    data = {}
    offset = 0
    for layer, (v, tri) in parts.items():
        pos = points[offset:offset+len(v)]
        if layer in ('Body', 'Teeth'):
            np.testing.assert_allclose(pos, v['p']*1000., atol=.0002, rtol=0.)
            data[layer] = pos, tri, v
        offset += len(v)
    return data


def measure(folder):
    streams = _stream(folder)
    p, f, v = streams['Body']
    metal, mf, _ = streams['Teeth']
    raw = KasperBody.decode('../ppl/kasper.json')
    # The same underlying skin, jersey and trouser islands are used in
    # all three outfits. Red carries extra strap and bag charts at the end.
    arms = (v['colors'][:, 0] == 128) & (p[:, 1] < 1400.)
    skin = f[arms[f].any(1)]
    if not len(skin):
        raise ValueError('Missing arms')
    cloth = f[(v['colors'][f, 0] != 128).all(1)]
    _, first, group = np.unique(p[arms], axis=0, return_index=True, return_inverse=True)
    n = v['n'][arms]
    seams = np.any(n != n[first[group.ravel()]], axis=1)
    a, b, c = p[skin].transpose(1, 0, 2)
    cross = np.cross(b-a, c-a)
    dot = np.einsum('ij,ikj->ik', cross/np.linalg.norm(cross, axis=1, keepdims=True), v['n'][skin])
    contacts = crossings(dict(positions=p*.001, triangles=skin))
    data = dict(split_normals=int(seams.sum()), right=_side(raw, p, p[skin], -1), left=_side(raw, p, p[skin], 1),
                arm_crossings=len(contacts), opposed_normals=int((dot <= 0.).sum()),
                garment_lower_mm=float(_clearance(p[skin], p[cloth], 4., vertex_edges=True)))
    moved_band = skin[(p[skin, 1] < 1150.).any(1)]
    data['forearm_lower_mm'] = float(_clearance(p[moved_band], p[cloth], 4., vertex_edges=True))
    if len(metal) == 14256:
        bracelet = mf[-18560:]
        data['bracelet_lower_mm'] = float(_clearance(p[skin], metal[bracelet], 2., vertex_edges=True))
    return data


def _outfits(root):
    old, new = root.parent/'Data', root/'Data'
    masks = None
    results = {}
    shared = [f.relative_to(old) for f in old.rglob('*.png')]
    if len(shared) != 9 or any((old/f).read_bytes() != (new/f).read_bytes() for f in shared):
        raise ValueError('Unexpected texture differences')
    pose = 'runtime/kasper_seated.pose'
    if (old/pose).read_bytes()[20:] != (new/pose).read_bytes()[20:]:
        raise ValueError('Seated frames changed')
    for name in ('kasper', 'kasper_melange', 'kasper_ramen'):
        path = 'runtime/'+name+'.rig'
        old_data, new_data = (folder/path for folder in (old, new))
        if old_data.stat().st_size != new_data.stat().st_size:
            raise ValueError('Changed P35H size')
        before, after = decode(old_data.read_bytes()), decode(new_data.read_bytes())
        for key in after:
            first, last = before[key], after[key]
            for a, b in zip(first[1:], last[1:], strict=True):
                np.testing.assert_array_equal(a, b)
            a, b = first[0], last[0]
            if key == 'Body':
                for prop in ('uv', 'joints', 'weights', 'colors'):
                    np.testing.assert_array_equal(a[prop], b[prop])
                moved = np.any(a['p'] != b['p'], axis=1)
                if not moved.any() or np.any(a['colors'][moved, 0] != 128) or np.max(a['p'][moved, 1]) >= 1.15:
                    raise ValueError('Pose leaked beyond the arms')
                if masks is None:
                    masks = np.flatnonzero(moved), b['p'][moved]
                np.testing.assert_array_equal(np.flatnonzero(moved), masks[0])
                np.testing.assert_array_equal(b['p'][moved], masks[1])
                arms = (b['colors'][:, 0] == 128) & (b['p'][:, 1] < 1.40)
                _, unique, weld = np.unique(b['p'][arms], axis=0, return_index=True, return_inverse=True)
                ns = b['n'][arms]
                np.testing.assert_array_equal(ns, ns[unique[weld.ravel()]])
                results[name] = dict(vertices_moved=int(moved.sum()), bytes=new_data.stat().st_size)
            elif key == 'Teeth' and name == 'kasper_ramen':
                np.testing.assert_array_equal(a[:-9280], b[:-9280])
                if np.array_equal(a['p'][-9280:], b['p'][-9280:]):
                    raise ValueError('Bracelet did not follow wrist')
            else:
                np.testing.assert_array_equal(a, b)
    return results


def verify(root):
    report = root/'Report'
    report.mkdir(exist_ok=True)
    data = {name: measure(root/name) for name in ('Before', 'After')}
    after = data['After']
    if (after['arm_crossings'] or after['opposed_normals'] or after['split_normals']
            or after['forearm_lower_mm'] < 1. or after['garment_lower_mm'] <= 0.
            or after['garment_lower_mm']+1.e-5 < data['Before']['garment_lower_mm']):
        raise ValueError('Arm contacts or normals '+str(after))
    if after['bracelet_lower_mm'] < .10:
        raise ValueError('Bracelet enters wrist')
    for side in ('left', 'right'):
        arm = after[side]
        if (arm['max_front_deg'] > 16. or arm['wrist_deg'] > 10. or
                not all(20. < a < 50. for a in arm['fingers_deg'])):
            raise ValueError('Arm alignment '+str(arm))
    outfits = _outfits(root)
    print('Matched standing arms, nine maps, seated payload', outfits)
    (report/'Outfits.json').write_text(json.dumps(outfits, indent=2)+'\n')
    (report/'Arms.json').write_text(json.dumps(data, indent=2, allow_nan=False)+'\n')
    for k, entry in data.items():
        print(k, {key: value for key, value in entry.items() if key not in ('right', 'left')})
        for side in ('right', 'left'):
            print(side, *(entry[side][key] for key in ('max_front_deg', 'wrist_deg', 'fingers_deg')))


def boards(root):
    report = root/'Report'
    for folder, name, target in [(root, 'hands', report), (root/'Arms', 'detail', report/'Detail')]:
        KasperBoard.report(folder/'Before', folder/'After', target, name)
        data = json.loads((target/'Pairs.json').read_text())
        if data['before']['render']['maps'] != data['after']['render']['maps']:
            raise ValueError('Changing a map would invalidate the standing comparison')
        for key in ('vertices', 'triangles', 'bytes'):
            if data['before'][key] != data['after'][key]:
                raise ValueError('Geometry budget changed')
        points = _stream(folder/'After')['Body'][0]
        cameras(data['after']['render']['views'], points, target/'Cameras.csv')
        print('Verified', len(data['boards']), 'pairs', name)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('root', type=Path)
    parser.add_argument('--pairs', action='store_true')
    opt = parser.parse_args()
    (boards if opt.pairs else verify)(opt.root)
