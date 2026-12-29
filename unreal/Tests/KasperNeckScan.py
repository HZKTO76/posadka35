"""Compare red-shirt P35H exports and C++ KasperFocus captures on the aligned view."""
import argparse
import json
from pathlib import Path

import numpy as np
from PIL import Image

from KasperContoursAssets import cost, motion
from KasperContoursScan import _cut, _front, _normals, _turn
from KasperFaceMetrics import KasperHead, _accessories, _guides, packed
from KasperPortraitScan import ALIGNED, neckline
from KasperSeatProjection import cameras, project

# Approximate last skin row from reference four on a 920 px sensor.
TARGET = {'246': (695, 707), '307': (726, 736), '374': (745, 753),
          '441': (756, 770), '502': (748, 767)}


def maps(before, after):
    result = {}
    for key in ('body', 'body_n', 'face', 'face_n', 'face_r'):
        path = Path('kasper')/(key+'.png')
        with Image.open(before/path) as a, Image.open(after/path) as b:
            if a.size != b.size or a.mode != 'RGB' or b.mode != 'RGB':
                raise ValueError('Unexpected atlas format: '+key)
            count = int(np.count_nonzero((np.asarray(a) != np.asarray(b)).any(2)))
            if bool(count) != key.startswith('body'):
                raise ValueError('Unexpected texture change or missing update: '+key)
            result[key] = dict(changed_texels=count, total_texels=a.width*a.height)
    return result


def capture(folder, rig, report):
    with (folder/'neutral.bin').open('rb') as f:
        if f.read(4) != b'WALK':
            raise ValueError('Invalid KasperFocus capture')
        pose = {}
        for key, (v, _) in rig.items():
            raw = np.fromfile(f, '<f4', count=6*len(v)).reshape(len(v), 2, 3)
            if not np.isfinite(raw).all():
                raise ValueError('Non-finite C++ pose')
            p, n = (raw[:, :, [1, 2, 0]]*[-1., 1., 1.]).transpose(1, 0, 2)
            if key != 'Eyes':  # Only the eyes turn towards the aligned camera.
                np.testing.assert_allclose(p*.01, v['p'], atol=2.e-7, rtol=0.)
                np.testing.assert_allclose(n, v['n'], atol=2.e-7, rtol=0.)
            pose[key] = p*10.
        if f.read(1):
            raise ValueError('Extra C++ vertices')
    # Metal slots above the pouch zipper belong to the refitted necklace.
    metal = rig['Teeth'][0]['uv'][:, 0] == -1.
    y = pose['Teeth'][:, 1]
    links = y[metal & (y > 1350.)]
    report['chain_y_mm'] = np.array([links.min(), links.max()]).round(4).tolist()
    face, tri = rig['Face']
    normals, _ = _normals(pose['Face'], tri)
    report['min_corner_dot'] = float((normals[:, None]*face['n'][tri]).sum(2).min())
    if report['min_corner_dot'] <= 0.:
        raise ValueError('Reversed corner on the neck or face')
    # Front of the throat along X=0, at 1 mm intervals, in the bind frame.
    triangles = pose['Face'][tri]
    lo, hi = triangles[:, :, 1].min(1), triangles[:, :, 1].max(1)
    y = np.arange(1460., 1551.)
    z = np.array([_front(_cut(triangles[(lo <= h) & (hi > h)], h), 0.) for h in y])
    report['throat'] = dict(yz_mm=np.stack((y, z), axis=1)[::5].round(4).tolist(),
                            peak_turn=_turn(y, z, 6))
    edge = neckline(folder, rig)
    report['collar_last_skin_y_px'] = edge
    gap = [max(lo-edge[c], 0., edge[c]-hi) for c, (lo, hi) in TARGET.items()]
    report['mean_outside_band_px'] = float(np.mean(gap))
    return pose


def check_mesh(a, b):
    for key, (v, tri) in a.items():
        w, other = b[key]
        if key == 'Hair':
            np.testing.assert_array_equal(tri, other)
            for attr in ('uv', 'joints', 'weights', 'colors'):
                np.testing.assert_array_equal(v[attr], w[attr])
            fixed = v['p'][:, 1] > 1.56
            np.testing.assert_array_equal(v[fixed], w[fixed])
            v, tri, _ = _guides(v, tri)
            w, other, _ = _guides(w, other)
        if key == 'Teeth':  # Exclude the refitted chain and zipper pull.
            v, tri, _ = _accessories(key, v, tri)
            w, other, _ = _accessories(key, w, other)
        np.testing.assert_array_equal(tri, other)
        if key in ('Body', 'Face'):
            for attr in ('uv', 'joints', 'weights', 'sign'):
                np.testing.assert_array_equal(v[attr], w[attr])
            if key == 'Body':
                np.testing.assert_array_equal(v['colors'], w['colors'])
        else:
            np.testing.assert_array_equal(v, w)
    v, w = a['Face'][0], b['Face'][0]
    x, y, z = v['p'].astype(float).T*1000.
    fixed = (y >= 1546.) | (z <= 26.)
    np.testing.assert_array_equal(v['p'][fixed], w['p'][fixed])
    # Local occlusion can only darken RGB under the chin in the original bind pose.
    delta = w['colors'].astype(int)-v['colors']
    changed = (delta != 0).any(1)
    fold = (abs(x) < 65.) & (y > 1510.) & (y < 1546.) & (z > 122.)
    if not changed.any() or (changed & ~fold).any() or (delta > 0).any() or delta[:, 3].any():
        raise ValueError('Unexpected submental fold colour change')
    return int(changed.sum())


def compare(before, after):
    a, b = packed(before), packed(after)
    changed = check_mesh(a, b)
    ids = KasperHead.decode('../ppl/kasper_cine.json')['source_vertex']
    data = dict(camera=ALIGNED, target_y_px=TARGET, changed_fold_rgb=changed, maps=maps(before, after),
                before=cost(before, a, ids), after=cost(after, b, ids))
    # The two C++ streams include the blink, lashes and camera-directed
    # gaze. Remove only the neutral face positions before comparing them.
    old_pose, new_pose = motion(before, a), motion(after, b)
    count = sum(len(b[k][0]) for k in ('Face', 'Lashes', 'Eyes'))
    if new_pose.shape != (35, 2+3*count) or np.count_nonzero(new_pose[:, 1] == 1.) != 8:
        raise ValueError('Incomplete gaze or blink capture')
    np.testing.assert_array_equal(old_pose, new_pose)
    data['identical_motion'] = dict(samples=len(new_pose), closed=int((new_pose[:, 1] == 1.).sum()))
    p = capture(before, a, data['before'])
    q = capture(after, b, data['after'])
    np.testing.assert_array_equal(p['Eyes'], q['Eyes'])
    poles = [np.flatnonzero(a['Eyes'][0]['joints'][:, 0] == j)[0] for j in (25, 26)]
    centres = np.fromfile(after/'runtime/kasper.rig', '<f4', count=6, offset=12).reshape(2, 3)
    np.testing.assert_allclose(project(q['Eyes'][poles], ALIGNED),
                               project(centres*1000., ALIGNED), rtol=0., atol=.01)
    anchors = [989, 1621, 2364]
    np.testing.assert_array_equal(p['Face'][anchors], q['Face'][anchors])
    data['unchanged_landmarks_px'] = dict(zip(('nose_base', 'lip_seam', 'lower_lip'),
                                              project(q['Face'][anchors], ALIGNED).round(4).tolist()))
    for column, (lo, hi) in TARGET.items():
        old, new = (data[k]['collar_last_skin_y_px'][column] for k in ('before', 'after'))
        mid = .5*(lo+hi)
        if not (lo-5. <= new <= hi+5. and abs(new-mid) < abs(old-mid)):
            raise ValueError('Collar alignment regression at column '+column)
    code = a['Body'][0]['colors'][:, 0]
    data['movement'] = {}
    for name, key, mask in [('neck', 'Face', slice(None)), ('shirt', 'Body', code == 230),
                            ('sling', 'Body', np.isin(code, [148, 177])),
                            ('pouch', 'Body', np.isin(code, [103, 186]))]:
        d = np.linalg.norm(q[key][mask]-p[key][mask], axis=1)
        if not (d > .001).any():
            raise ValueError('Missing movement: '+name)
        data['movement'][name] = dict(moved_over_1um=int((d > .001).sum()), max_mm=round(float(d.max()), 5))
    return data, np.vstack((q['Body'], q['Face']))


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('root', type=Path)
    cli.add_argument('out', type=Path)
    args = cli.parse_args()
    data, points = compare(args.root/'Before', args.root/'After')
    args.out.mkdir(parents=True, exist_ok=True)
    pairs = args.out/'Pairs.json'
    if pairs.is_file():
        views = json.loads(pairs.read_text())['after']['render']['views']
        np.testing.assert_equal(views['aligned']['camera'], json.loads(json.dumps(ALIGNED)))
        cameras(views, points, args.out/'Cameras.csv')
    (args.out/'Neck.json').write_text(json.dumps(data, indent=2, allow_nan=False)+'\n')
    print(args.root, data['after']['collar_last_skin_y_px'], data['movement'])
