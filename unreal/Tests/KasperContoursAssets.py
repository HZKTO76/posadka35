"""Check face motion, seams and cost on exported red and seated grey Kasper poses."""
import argparse
import json
from pathlib import Path

import numpy as np
from PIL import Image

from KasperFaceMetrics import packed, measure, KasperHead
from KasperContoursScan import _capture
from KasperSeatProjection import cameras, envelope, project


def cost(folder, parts, ids):
    meshes = {k: dict(vertices=len(v), triangles=len(t)) for k, (v, t) in parts.items()}
    maps = measure(folder, parts['Face'], ids)
    if maps['collapsed_uv'] or any(x['maximum'] > 2. for x in maps['seam_bilinear_byte_error'].values()):
        raise ValueError('Kasper face UV seam')
    return dict(sections=meshes, **{k: sum(item[k] for item in meshes.values())
                for k in ('vertices', 'triangles')}, **maps,
                p35h_bytes=(folder/'runtime/kasper.rig').stat().st_size)


def motion(folder, parts):
    # Compare actual local motion across 35 samples. Head shape can change,
    # but the blink, lash positions and both eyes must remain identical.
    a = np.fromfile(folder.with_suffix('.gaze'), '<f4').reshape(35, -1)
    end = 2+3*len(parts['Face'][0])
    if not np.isfinite(a).all():
        raise ValueError('Invalid C++ gaze')
    a[:, 2:end] -= a[:1, 2:end].copy()
    return a


def portrait(folder, parts, view):
    # Only the head skin is projected. Keep these horizontal cuts clear
    # of the shoulders and the collar. The corneal poles give a consistent
    # framing landmark even if the eyelid obscures part of the pupil.
    camera = view['camera']
    w, h = camera[-2:]
    tri, poses = _capture(folder)
    flat = project(poses['neutral'][0], camera)
    eyes = parts['Eyes'][0]
    offset = sum(len(parts[k][0]) for k in ('Body', 'Face', 'Lashes'))
    xyz = np.fromfile(folder/'neutral.bin', '<f4', count=6*len(eyes), offset=4+24*offset).reshape(-1, 6)
    poles = [np.flatnonzero(eyes['joints'][:, 0] == i)[0] for i in (25, 26)]
    p = xyz[poles][:, [1, 2, 0]]*[-10., 10., 10.]
    np.testing.assert_allclose(p, eyes['p'][poles]*1000., atol=.001, rtol=0.)
    centre = project(p, camera)*[100./w, 100./h]
    rows = {}
    # Percentages of the whole sensor. They are not physical dimensions.
    for level in ((30, 31, 33, 35, 37) if view['glasses'] else (54, 56, 58, 60, 62)):
        intervals = envelope(flat[:, ::-1], tri, h*level*.01)
        if not intervals:
            raise ValueError('No facial contour at '+str(level))
        left, right = np.array([intervals[0][0], intervals[-1][-1]])*100./w
        rows[str(level)] = dict(left=round(left, 3), right=round(right, 3), width=round(right-left, 3))
    return dict(eye_centre=centre.mean(0).round(3).tolist(),
                eye_spacing_x=round(float(np.ptp(centre[:, 0])), 3), face_rows=rows)


def compare(root, out):
    before, after = root/'Before', root/'After'
    a, b = packed(before), packed(after)
    for key in ('Body', 'Face', 'Lashes', 'Teeth', 'Eyes', 'Glasses'):
        # Refitting the rolled collar and silver links also updates their
        # local UV coordinates. All other skin charts remain in place.
        v = a[key][0]
        fixed = np.ones(len(v), bool)
        if key == 'Teeth':
            # Only the 112 links may change. The red outfit also has a
            # metal zip pull immediately after the silver links.
            first = np.flatnonzero(v['uv'][:, 0] == -1.)[0]
            fixed[first:first+112*14*6] = False
        if key == 'Body':
            fixed = (v['p'][:, 1] < 1.50) | (abs(v['p'][:, 0]) > .13)
        np.testing.assert_array_equal(v['uv'][fixed], b[key][0]['uv'][fixed])
        for name in ('weights', 'joints'):
            np.testing.assert_array_equal(a[key][0][name], b[key][0][name])
        np.testing.assert_array_equal(a[key][1], b[key][1])
    for key in ('Eyes', 'Lashes', 'Glasses'):
        np.testing.assert_array_equal(a[key][0], b[key][0])
    np.testing.assert_array_equal(motion(before, a), motion(after, b))
    ids = KasperHead.decode('../ppl/kasper_cine.json', {})['source_vertex']
    result = dict(before=cost(before, a, ids), after=cost(after, b, ids),
                  unchanged_eye_lash_blink_frames=35, textures={})
    for name in ('face', 'face_n', 'face_r'):
        def read(folder):
            with Image.open(folder/'kasper'/(name+'.png')) as im:
                return np.asarray(im, dtype=np.int16)
        delta = np.abs(read(after)-read(before))
        active = delta.max(2) > 0
        if not active.any():
            raise ValueError('No changes in '+name)
        result['textures'][name] = dict(changed_texels=int(active.sum()), total_texels=active.size,
                                        mean_absolute_delta_on_changed_texels=delta[active].mean(0).round(5).tolist())
    (out/'Assets.json').write_text(json.dumps(result, indent=2, allow_nan=False)+'\n')
    pairs = out/'Pairs.json'
    if pairs.is_file():
        views = json.loads(pairs.read_text())['after']['render']['views']
        points = _capture(after)[1]['neutral'][0]
        cameras(views, points, out/'Cameras.csv')
        key = 'aligned' if 'aligned' in views else 'portrait'
        view = views[key]
        framing = dict(view=key, units='Percent of sensor from top left. C++ mesh only.',
                       before=portrait(before, a, view), after=portrait(after, b, view))
        if key == 'aligned':
            check = framing['after']
            np.testing.assert_allclose([*check['eye_centre'], check['eye_spacing_x']],
                                       [40.5, 45.2, 10.9], atol=.05, rtol=0.)
        # Catch an accidental swap of the two lower-face fits.
        # These are tolerances on the rendered model, not a likeness score.
        row = '56' if key == 'aligned' else '35'
        width = framing['after']['face_rows'][row]['width']
        lo, hi = (43., 46.) if key == 'aligned' else (32., 35.)
        if not lo < width < hi:
            raise ValueError('Unexpected lower face width in '+key)
        (out/'Framing.json').write_text(json.dumps(framing, indent=2, allow_nan=False)+'\n')
    print('Verified', root, result['after']['vertices'], 'vertices,', result['after']['triangles'], 'triangles')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('root', 'out'):
        cli.add_argument(key, type=Path)
    args = cli.parse_args()
    compare(args.root, args.out)
