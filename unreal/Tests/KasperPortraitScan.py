"""Compare paired P35H portraits and project C++ landmarks onto the aligned view."""
import argparse
from filecmp import cmp
import json
from pathlib import Path

import numpy as np
from PIL import Image

from KasperContoursAssets import cost
from KasperContoursScan import _changes, _normals
from KasperEyeScan import ALIGNED, _capture
from KasperFaceMetrics import packed, KasperHead
from KasperSeatProjection import cameras, project

LIFT_MM = 4.45


def maps(before, after):
    def pixels(folder, name):
        with Image.open(folder/'kasper'/(name+'.png')) as image:
            if image.mode != 'RGB':
                raise ValueError('Unexpected channels: '+name)
            return np.asarray(image)

    data = {}
    for name in ('body', 'body_n', 'face', 'face_n', 'face_r'):
        a, b = pixels(before, name), pixels(after, name)
        if a.shape != b.shape:
            raise ValueError('Map size changed: '+name)
        changed = (a != b).any(axis=2)
        if changed.any() != name.startswith('face'):
            raise ValueError('Unexpected texture change or missing update: '+name)
        data[name] = dict(changed_texels=int(changed.sum()), total_texels=changed.size)
    return data


def landmarks(points):
    # Approximate vertical bands visually estimated on reference four,
    # converted to a 920 px frame. Only the model is projected here.
    result = {}
    for name, index, lo, hi in (('nose_base', 989, 481., 484.),
                                ('lip_seam', 1621, 516.5, 519.),
                                ('lower_lip', 2364, 534., 536.)):
        a, b = project(np.stack([p[index] for p in points]), ALIGNED)
        middle = (lo+hi)*.5
        if not (lo-1. <= b[1] <= hi+1. and abs(b[1]-middle) < abs(a[1]-middle)):
            raise ValueError('Portrait alignment regression: '+name)
        result[name] = dict(vertex=index, target_y_px=[lo, hi],
                            before_px=a.round(4).tolist(), after_px=b.round(4).tolist())
    return result


def _column(points, triangles, column, rows):
    """Frontmost surface at a column, as reciprocal camera depth."""
    q = project(points, ALIGNED)
    xyz = points[:, [2, 0, 1]]*.001
    depth = (xyz-ALIGNED[0])@np.subtract(ALIGNED[1], ALIGNED[0])
    x = q[triangles, 0]
    strip = triangles[(x.min(1) <= column) & (x.max(1) > column)]
    a, b, c = q[strip].transpose(1, 0, 2)
    r, s = b-a, c-a
    w = r[:, 0]*s[:, 1]-s[:, 0]*r[:, 1]
    active = abs(w) > 1.e-10
    a, r, s, w = a[active], r[active], s[active], w[active, None]
    dx, dy = column-a[:, :1], rows-a[:, 1:]
    u = (dx*s[:, 1:]-dy*s[:, :1])/w
    v = (dy*r[:, :1]-dx*r[:, 1:])/w
    d = 1./depth[strip[active]]
    hit = (1.-u-v)*d[:, :1]+u*d[:, 1:2]+v*d[:, 2:]
    return np.where((u >= 0.) & (v >= 0.) & (u+v <= 1.), hit, -np.inf).max(0)


def neckline(folder, rig):
    # Include the back of the shirt in the depth test. Its top projects
    # much higher than the visible collar and is hidden by the throat.
    start = len(rig['Body'][0])
    end = start+len(rig['Face'][0])
    p = np.fromfile(folder/'neutral.bin', '<f4', count=6*end, offset=4).reshape(-1, 6)
    p = p[:, [1, 2, 0]]*[-10., 10., 10.]
    y = np.arange(550., 805., .25)
    edge = {}
    for column in (246, 307, 374, 441, 502):
        face = _column(p[start:], rig['Face'][1], column, y)
        body = _column(p[:start], rig['Body'][1], column, y)
        crossing = np.flatnonzero((body[1:] > face[1:]) & (face[:-1] >= body[:-1]))
        if len(crossing) != 1 or not np.isfinite(np.maximum(body, face)).all():
            raise ValueError('Ambiguous collar transition at column '+str(column))
        edge[str(column)] = float(y[crossing[0]])
    return edge


def red_checks(folder, a, b, poses):
    oral = a['Teeth'][0]['uv'][:, 0] != -1.
    for key in ('Body', 'Eyes', 'Glasses', 'Lashes', 'Face', 'Teeth'):
        v, tri = a[key]
        w, other = b[key]
        np.testing.assert_array_equal(tri, other)
        for attr in v.dtype.names:
            if key == 'Face' and attr in ('p', 'n', 't', 'colors'):
                continue
            if key == 'Teeth' and attr == 'p':
                # U = -1 marks metal links and zip hardware, which stay put.
                delta = (w['p'].astype(float)-v['p'])*1000.
                lift = np.zeros_like(delta)
                lift[oral, 1] = LIFT_MM
                np.testing.assert_allclose(delta, lift, rtol=0., atol=.0002)
            else:
                np.testing.assert_array_equal(v[attr], w[attr])
    eyes = a['Eyes'][0]
    poles = [np.flatnonzero(eyes['joints'][:, 0] == j)[0] for j in (25, 26)]
    centres = np.fromfile(folder/'runtime/kasper.rig', '<f4', count=6, offset=12).reshape(2, 3)
    np.testing.assert_array_equal(poses[0]['Eyes'], poses[1]['Eyes'])
    np.testing.assert_allclose(project(poses[0]['Eyes'][poles]*1000., ALIGNED),
                               project(centres*1000., ALIGNED), rtol=0., atol=.01)
    points = [pose['Face']*1000. for pose in poses]
    v, tri = a['Face']
    w = b['Face'][0]
    np.testing.assert_array_equal(v['p'][:, ::2], w['p'][:, ::2])
    np.testing.assert_allclose(np.linalg.norm(w['n'], axis=1), 1., atol=2.e-7)
    change = _changes((points[0], v['n']), (points[1], w['n']), tri)
    change['changed_normals'] = int((v['n'] != w['n']).any(1).sum())
    change['changed_rgba'] = int((v['colors'] != w['colors']).any(1).sum())
    if not change['changed_normals'] or change['max_mm'] > LIFT_MM+.0002:
        raise ValueError('Unexpected face displacement or missing normals update')
    return dict(camera=ALIGNED, landmarks=landmarks(points), face=change,
                oral=dict(vertices=int(oral.sum()), lift_mm=LIFT_MM))


def compare(before, after, grey):
    a, b = packed(before), packed(after)
    ids = KasperHead.decode('../ppl/kasper_cine.json')['source_vertex']
    poses = [_capture(path/'neutral.bin', rig) for path, rig in ((before, a), (after, b))]
    for pose, rig in zip(poses, (a, b)):
        np.testing.assert_allclose(pose['Face'], rig['Face'][0]['p'], atol=2.e-7, rtol=0.)
    report = dict(before=cost(before, a, ids), after=cost(after, b, ids),
                  maps=maps(before, after))
    # Test every corner separately. The face average can conceal an
    # inverted normal along the narrow creases at the corners of the mouth.
    for label, pose, rig in zip(('before', 'after'), poses, (a, b)):
        vertices, tri = rig['Face']
        normals, _ = _normals(pose['Face'].astype(float)*1000., tri)
        dots = (normals[:, None]*vertices['n'][tri]).sum(2)
        report[label]['opposed_face_corners'] = int((dots <= 0.).sum())
        report[label]['min_corner_dot'] = float(dots.min())
    if report['after']['opposed_face_corners']:
        raise ValueError('Inverted corner normal on the neutral face')
    if grey:
        for key, (v, tri) in a.items():
            w, other = b[key]
            np.testing.assert_array_equal(tri, other)
            for name in v.dtype.names:
                if key != 'Face' or name not in ('n', 't', 'sign'):
                    np.testing.assert_array_equal(v[name], w[name])
        if not cmp(before/'runtime/kasper_seated.pose', after/'runtime/kasper_seated.pose', shallow=False):
            raise ValueError('Seated pose changed')
        frames = [np.fromfile(path/'neutral.bin', '<f4', offset=4).reshape(-1, 6)
                  for path in (before, after)]
        np.testing.assert_array_equal(frames[0][:, :3], frames[1][:, :3])
        report['unchanged_geometry_and_pose'] = True
        report['changed_normals'] = int((frames[0][:, 3:] != frames[1][:, 3:]).any(1).sum())
    else:
        report.update(red_checks(after, a, b, poses))
        for label, path, rig in (('before', before, a), ('after', after, b)):
            report[label]['collar_last_skin_y_px'] = neckline(path, rig)
        if report['before']['collar_last_skin_y_px'] != report['after']['collar_last_skin_y_px']:
            raise ValueError('Unexpected change below the chin')
    return report, poses[1]['Face']*1000.


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('root', type=Path)
    cli.add_argument('out', type=Path)
    args = cli.parse_args()
    data, face = compare(args.root/'Before', args.root/'After', args.root.name == 'Grey')
    args.out.mkdir(parents=True, exist_ok=True)
    pairs = args.out/'Pairs.json'
    if pairs.is_file():
        views = json.loads(pairs.read_text())['after']['render']['views']
        if 'camera' in data:
            np.testing.assert_equal(views['aligned']['camera'], json.loads(json.dumps(ALIGNED)))
        cameras(views, face, args.out/'Cameras.csv')
    (args.out/'Portrait.json').write_text(json.dumps(data, indent=2, allow_nan=False)+'\n')
    print(args.root, data.get('landmarks', data['maps']))
