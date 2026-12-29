"""Measure Kasper's crown on paired P35H poses, then verify the Cycles views."""
import argparse
import json
from pathlib import Path

import numpy as np
from PIL import Image

import KasperBoard
from KasperContoursAssets import cost, motion
from KasperEyeScan import ALIGNED, _capture
from KasperFaceMetrics import KasperHead, packed
from KasperLidScan import decode, deltas, envelope
from KasperSeatProjection import cameras, project


def write(root, name, data):
    (root/'Report'/name).write_text(json.dumps(data, indent=2, allow_nan=False)+'\n')


def hairline(folder, source):
    parts = packed(folder)
    v, _ = parts['Face']
    # There are four normal splits around the eyelids in the P35H export.
    splits = [87, 6131, 9336, 15220]
    np.testing.assert_array_equal(v[-4:], v[splits])
    report = cost(folder, parts, np.r_[source, source[splits]])
    pose = _capture(folder/'neutral.bin', parts)
    np.testing.assert_allclose(pose['Face'], v['p'], atol=2.e-7, rtol=0.)
    raw = (folder/'runtime/kasper.rig').read_bytes()
    face = decode(raw)['Face']
    status = envelope(face)
    if status['opposed_corners'] or status['min_tangent_projection'] < .2599:
        raise ValueError('Blink regression')
    # The selected neutral pose holds the gaze target for all twelve views.
    gaze = np.fromfile(folder.with_name(folder.name+'-focus.gaze'), '<f4').reshape(35, -1)
    eyes = gaze[0, -3*len(parts['Eyes'][0]):].reshape(-1, 3)
    np.testing.assert_array_equal(pose['Eyes'], eyes[:, [1, 2, 0]]*[-.01, .01, .01])
    skin = pose['Face']*1000.
    hair = parts['Hair'][0][:8219*8+288*12]
    points = hair['p'].astype(float)*1000.
    xy = project(points, ALIGNED)
    # Endpoint statistics exclude the extra stations on the 288 long
    # strips. The sample is one centreline tip for each original guide.
    tips = project(points[:8219*8].reshape(-1, 4, 2, 3)[:, -1].mean(1), ALIGNED)
    column = np.abs(tips[:, 0]-385.) < 55.
    brow = column & (tips[:, 1] > 330.) & (tips[:, 1] < 380.)
    return dict(cost=report, blink=status, scalp_top_mm=float(skin[:, 1].max()),
                scalp_top_px=float(project(skin, ALIGNED)[:, 1].min()),
                groom_top_mm=float(points[:, 1].max()), groom_top_px=float(xy[:, 1].min()),
                tip_y_p01_px=float(np.percentile(tips[:, 1], 1.)),
                tips_over_brow=int(brow.sum()), median_upper_rgba=np.median(
                    hair['colors'][points[:, 1] > 1710.], axis=0).tolist())


def verify(root):
    left, right = [root/key for key in ('Before', 'After')]
    files = {p.relative_to(left) for p in left.rglob('*') if p.is_file() and p.suffix != '.bin'}
    if len(files) != 12:
        raise ValueError('Incomplete Kasper export')
    for path in files-{Path('kasper.json'), Path('runtime/kasper.rig')}:
        if KasperBoard.digest(left/path) != KasperBoard.digest(right/path):
            raise ValueError('Unexpected change to '+str(path))
    a, b = [decode((folder/'runtime/kasper.rig').read_bytes()) for folder in (left, right)]
    for key in a.keys()-{'Hair', 'Face'}:
        for x, y in zip(a[key], b[key], strict=True):
            np.testing.assert_array_equal(x, y)
    # Compare *all* hair outside the scalp including beard stubble.
    for index, start in enumerate((8219*8+288*12, 8219*6+288*12, 0)):
        np.testing.assert_array_equal(a['Hair'][index][start:], b['Hair'][index][start:])
    old, tri, _ = a['Face']
    new = b['Face'][0]
    np.testing.assert_array_equal(tri, b['Face'][1])
    for name in ('uv', 'joints', 'weights', 'colors', 'sign'):
        np.testing.assert_array_equal(old[name], new[name])
    np.testing.assert_array_equal(old['p'][:, [0, 2]], new['p'][:, [0, 2]])
    low = old['p'][:, 1] <= 1.692
    np.testing.assert_array_equal(old['p'][low], new['p'][low])
    drop = (old['p'][:, 1]-new['p'][:, 1]).astype(float)*1000.
    dp = np.linalg.norm(deltas(a['Face'])[0]-deltas(b['Face'])[0], axis=1)*1000.
    r, s = [motion(path, packed(path)) for path in (left, right)]
    end = 2+3*len(old)
    np.testing.assert_array_equal(r[:, :2], s[:, :2])
    np.testing.assert_array_equal(r[:, end:], s[:, end:])
    drift = float(np.linalg.norm((r[:, 2:end]-s[:, 2:end]).reshape(-1, 3), axis=1).max()*10.)
    if dp.max() > .01 or drift > .01 or drop.min() < 0. or not 13.99 < drop.max() < 14.01:
        raise ValueError('Crown or blink motion changed')
    source = KasperHead.decode('../ppl/kasper_cine.json', {})['source_vertex']
    before, after = [hairline(path, source) for path in (left, right)]
    if before['cost'] != after['cost'] or not 20. < after['scalp_top_px']-before['scalp_top_px'] < 27.:
        raise ValueError('Unexpected cost or head height')
    contacts = json.loads((root/'Report/Contact.json').read_text())
    for x, y in zip(*(contacts[key]['scalp_visible'] for key in ('Before', 'After')), strict=True):
        if x['eye_mm'] != y['eye_mm'] or x['rays'] != y['rays'] or x['fraction']-y['fraction'] < .08:
            raise ValueError('Insufficient coverage on the same samples')
    write(root, 'Fit.json', dict(camera=ALIGNED, before=before, after=after,
                                 vertices_over_micron=int((drop > .001).sum()),
                                 max_drop_mm=float(drop.max()), max_blink_delta_mm=float(dp.max()),
                                 cpp_max_blink_delta_mm=drift))
    for key in ('scalp_top_px', 'groom_top_px', 'tip_y_p01_px', 'tips_over_brow'):
        print(key, before[key], after[key])


def boundary(file):
    # Fixed threshold valid for this daylight exposure only. Track the
    # dense edge separately from individual tips, using nine-pixel strips.
    with Image.open(file) as im:
        rgb = np.asarray(im.convert('RGB'))
    rows = []
    for x in range(290, 451, 10):
        band = np.median(rgb[140:375, x-4:x+5, 0], axis=1)
        y = np.flatnonzero(band < 110)+140
        if len(y) < 40:
            raise ValueError('Dark edge missing at '+str(x))
        rows.append(dict(x=x, top=int(y[0]), fringe=int(y[-1])))
    return rows


def boards(root):
    left, right, out = root/'Before', root/'After', root/'Report'
    KasperBoard.report(left, right, out, 'crown')
    pair = json.loads((out/'Pairs.json').read_text())
    for key in ('before', 'after'):
        r = pair[key]['render']
        if abs(r.get('eye_ior', 0.)-1.336) > 1.e-5 or any(v['glasses'] for v in r['views'].values()):
            raise ValueError('Wrong portrait finish')
        if r['views']['aligned']['camera'] != json.loads(json.dumps(ALIGNED)):
            raise ValueError('Wrong daylight camera')
    face = _capture(right/'neutral.bin', packed(right))['Face']*1000.
    cameras(pair['after']['render']['views'], face, out/'Cameras.csv')
    data = {name: boundary(root/(name+'Frames')/'aligned.png') for name in ('Before', 'After')}
    write(root, 'Edges.json', data)
    from KasperCrownFootprint import report
    report(root)
    print('Verified', len(pair['boards']), 'pairs')
    for key, rows in data.items():
        print(key, 'dense top', min(r['top'] for r in rows))


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('root', type=Path)
    cli.add_argument('--pairs', action='store_true')
    args = cli.parse_args()
    (boards if args.pairs else verify)(args.root)
