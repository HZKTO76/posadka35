"""Measure visible Kasper eye openings on the aligned portrait camera.

Run from unreal/ with the folder holding Before and After captures.
Only the skin and cornea are tested, omitting lashes, frames and lenses.
"""
import argparse
import json
from pathlib import Path

import numpy as np

from PIL import Image

from KasperContoursAssets import cost
from KasperFaceMetrics import packed, KasperHead
from KasperEyesTest import front
from KasperSeatProjection import project, cameras

# KasperContoursPreview.aligned is also used by Blender (which imports bpy).
ALIGNED = ((1.05, -.0402, 1.708), (.119, .0488, 1.6331), 66.8235, 920, 920)
STEP = .0625


def _capture(path, parts):
    count = sum(len(v) for v, _ in parts.values())
    with path.open('rb') as f:
        if f.read(4) != b'WALK' or path.stat().st_size != 4+24*count:
            raise ValueError(f'Unexpected C++ pose in {path}')
        a = np.fromfile(f, '<f4').reshape(count, 6)
    if not np.isfinite(a).all():
        raise ValueError(f'Non-finite pose in {path}')
    # UE centimetres to P35H metres. The last three floats are normals.
    p = a[:, [1, 2, 0]]*[-.01, .01, .01]
    result = {}
    start = 0
    for key, (v, _) in parts.items():
        if key in ('Face', 'Eyes'):
            result[key] = p[start:start+len(v)]
        start += len(v)
    return result


def measure(folder, camera=ALIGNED):
    folder = Path(folder)
    parts = packed(folder)
    centres = np.fromfile(folder/'runtime/kasper.rig', '<f4', count=6, offset=12).reshape(2, 3)
    position, target, lens, width, height = camera
    forward = np.subtract(target, position)
    forward /= np.linalg.norm(forward)
    focal_px = lens*max(width, height)/36.

    def projection(p):
        return project(p*1000., camera), (p[:, [2, 0, 1]]-position)@forward

    _, depth = projection(centres)
    output = dict(camera=camera, step_mm=STEP, eyes={})
    for pose in ('neutral', 'closed'):
        p = _capture(folder/(pose+'.bin'), parts)
        np.testing.assert_allclose(p['Eyes'], parts['Eyes'][0]['p'], atol=2.e-7, rtol=0.)
        projected = {key: projection(v) for key, v in p.items()}
        for i, suffix in enumerate(('A', 'B')):
            pole = np.flatnonzero(parts['Eyes'][0]['joints'][:, 0] == 25+i)[0]
            centre = projected['Eyes'][0][pole]
            distance = depth[i]
            scale = focal_px/(1000.*distance)

            def sample(key):
                # Sample on the plane through the globe centre, with the
                # origin on the ray through the corneal pole. Reciprocal
                # camera depth is linear across a projected triangle.
                xy, d = projected[key]
                xyz = np.column_stack(((xy-centre)*[1., -1.]*distance/focal_px,
                                       distance*(distance-d)/d))
                mesh = dict(positions=xyz, triangles=parts[key][1])
                return front(mesh, np.zeros(3), STEP)

            x, y, eye = sample('Eyes')
            skin = sample('Face')[2]
            visible = eye > skin
            if pose == 'closed':
                if visible.any():
                    raise ValueError(f'Closed eyelid leak {suffix}: {visible.sum()} samples')
                output['eyes'][suffix]['closed_visible_samples'] = 0
                continue
            central = y[visible & (x == 0.)]
            if not central.size or not central.min() < 0. < central.max():
                raise ValueError(f'Corneal pole obscured in neutral pose {suffix}')
            if np.any(np.diff(central) > STEP):
                raise ValueError(f'Disconnected opening through pole {suffix}')
            span = float(np.ptp(central))
            output['eyes'][suffix] = dict(
                pole_px=centre.round(4).tolist(),
                upper_mm=float(central.max()), lower_mm=float(central.min()),
                height_mm=span, height_px=round(span*scale, 4),
                area_mm2=float(visible.sum()*STEP**2),
                centroid_mm=[round(float(a[visible].mean()), 5) for a in (x, y)])
    return output


def compare(root, out):
    old, new = root/'Before', root/'After'
    a, b = packed(old), packed(new)
    ids = KasperHead.decode('../ppl/kasper_cine.json')['source_vertex']
    report = dict(before=cost(old, a, ids), after=cost(new, b, ids), changes={}, maps={})
    for part, (v, tri) in a.items():
        w, faces = b[part]
        np.testing.assert_array_equal(faces, tri)
        for key in ('uv', 'weights', 'joints'):
            np.testing.assert_array_equal(w[key], v[key])
        delta = np.linalg.norm(w['p'].astype(float)-v['p'], axis=1)*1000.
        color = (v['colors'] != w['colors']).any(1)
        report['changes'][part] = dict(moved_over_1um=int((delta > .001).sum()),
                                      max_mm=round(float(delta.max()), 6), rgba_changed=int(color.sum()))
        if part in ('Teeth', 'Glasses', 'Body'):
            np.testing.assert_array_equal(v, w)
        elif part == 'Eyes':
            for key in v.dtype.names:
                if key != 'colors':
                    np.testing.assert_array_equal(v[key], w[key])
            if not color.any():
                raise ValueError('Missing iris colour change')
        elif part == 'Face':
            x, y, z = v['p'][delta > 0].T
            if not len(x) or (abs(y-1.66) > .008).any() or (abs(abs(x)-.027) > .013).any():
                raise ValueError('Unexpected lid deformation')
        elif delta.max() < .1:
            raise ValueError('Missing deformation in '+part)
    data = {}
    for key, folder in [('before', old), ('after', new)]:
        table = np.fromfile(folder.with_suffix('.gaze'), '<f4').reshape(35, -1)
        data[key] = np.column_stack((table[:, :2], table[:, -3*len(a['Eyes'][0]):]))
    np.testing.assert_array_equal(data['before'], data['after'])
    report['unchanged_gaze_frames'] = 35
    for name in ('face', 'face_n', 'face_r'):
        def pixels(folder):
            with Image.open(folder/'kasper'/(name+'.png')) as image:
                return np.asarray(image, dtype=np.int16)
        delta = np.abs(pixels(new)-pixels(old))
        report['maps'][name] = dict(changed_texels=int((delta.max(2) > 0).sum()),
                                    total_texels=delta.shape[0]*delta.shape[1])
    results = dict(before=measure(old), after=measure(new))
    for side in ('A', 'B'):
        start, end = [result['eyes'][side] for result in results.values()]
        if (start['pole_px'] != end['pole_px'] or start['lower_mm'] != end['lower_mm']
                or not .9 <= end['height_mm']-start['height_mm'] <= 1.3
                or not 1.07 < end['area_mm2']/start['area_mm2'] < 1.18):
            raise ValueError('Unexpected aperture change '+side)
    for name, obj in [('Assets', report), ('Aperture', results)]:
        (out/(name+'.json')).write_text(json.dumps(obj, indent=2, allow_nan=False)+'\n')
    if (out/'Pairs.json').exists():
        views = json.loads((out/'Pairs.json').read_text())['after']['render']['views']
        if 'aligned' in views:
            np.testing.assert_equal(views['aligned']['camera'], json.loads(json.dumps(ALIGNED)))
        points = _capture(new/'neutral.bin', b)['Face']
        cameras(views, points*1000., out/'Cameras.csv')
    print(root, report['changes'], results['after']['eyes'])


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('root', type=Path)
    cli.add_argument('out', type=Path)
    compare(**vars(cli.parse_args()))
