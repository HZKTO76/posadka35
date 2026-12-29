"""Compare the exported C++ poses to each other on the two fixed cameras."""
import argparse
import json
from pathlib import Path

import numpy as np

import KasperBoard
from KasperContoursAssets import cost, motion
from KasperEyeScan import _capture, ALIGNED
from KasperFaceMetrics import packed, KasperHead
from KasperLidScan import decode, deltas, envelope as blink_envelope
from KasperSeatProjection import cameras, project, envelope


ROOM = ((.966, .365, 1.442), (.11, .034, 1.45), 40, 702, 936)


def silhouette(points, tri, grey):
    # Intersect projected triangles, not just vertices. Measure external
    # skin outlines above the neckline, without the rims or the ears' shadows.
    camera = ROOM if grey else ALIGNED
    w, h = camera[-2:]
    flat = project(points, camera)
    cuts = (31, 33, 35, 37, 39) if grey else (50, 52, 54, 56, 58, 60, 62)
    result = {}
    for y in cuts:
        spans = envelope(flat[:, ::-1], tri, h*y*.01)
        a, b = spans[0][0], spans[-1][1]
        result[str(y)] = dict(left_px=round(float(a), 4), right_px=round(float(b), 4),
                              width_pct=round(float((b-a)*100./w), 4))
    return result


def cheek_return(points, tri):
    # A single width constraint can hide a pinched silhouette. Follow the
    # seated far cheek from under the lens to just above the collar.
    flat = project(points, ROOM)[:, ::-1]
    y = np.linspace(.29, .39, 81)*ROOM[-1]
    rows = flat[tri, 0]
    region = tri[(rows.min(1) <= y.max()) & (rows.max(1) >= y.min())]
    left = np.array([envelope(flat, region, row)[0][0] for row in y])
    return float((left-np.minimum.accumulate(left)).max())


def check_outline(a, b, grey):
    # Tolerances for the exported model only. Camera and reference
    # contours are visual estimates, not calibrated phone measurements.
    if grey:
        if not (31. < b['35']['width_pct'] < 32.5 and
                a['35']['width_pct']-b['35']['width_pct'] > 1. and
                abs(a['35']['right_px']-b['35']['right_px']) < .1):
            raise ValueError('Seated cheek profile')
    elif not (44. < b['56']['width_pct'] < 46. and
              15. < a['52']['left_px']-b['52']['left_px'] < 26. and
              2. < b['52']['right_px']-a['52']['right_px'] < 9. and
              b['62']['width_pct'] < a['62']['width_pct']-1.):
        raise ValueError('Standing cheek profile')


def compare(folder, source, grey):
    paths = [folder/name for name in ('Before', 'After')]
    files = [(p/'runtime/kasper.rig').read_bytes() for p in paths]
    if files[0][:36] != files[1][:36]:
        raise ValueError('Model format or eye centre changed')
    a, b = map(decode, files)
    for key in a:
        np.testing.assert_array_equal(a[key][1], b[key][1])
        if key in ('Lashes', 'Eyes', 'Glasses', 'Body'):
            np.testing.assert_array_equal(a[key][0], b[key][0])
            np.testing.assert_array_equal(a[key][2], b[key][2])
    v, tri, _ = a['Face']
    w = b['Face'][0]
    for field in ('uv', 'sign', 'joints', 'weights'):
        np.testing.assert_array_equal(v[field], w[field])
    # The teeth share a section with the newly seated silver chain.
    ta, tb = a['Teeth'][0], b['Teeth'][0]
    chain = (ta['uv'][:, 0] < 0.) & (ta['p'][:, 1] > 1.35)
    np.testing.assert_array_equal(ta[~chain], tb[~chain])
    maps = {}
    for file in ('face', 'face_n', 'face_r', 'body', 'body_n'):
        first, last = [KasperBoard.digest(p/'kasper'/(file+'.png')) for p in paths]
        if first != last:
            raise ValueError('Map changed '+file)
        maps[file] = last

    # Recover the four coincident lid copies before measuring both UV
    # charts. Validate the mapping on both versions for this topology.
    repeat = [87, 6131, 9336, 15220]
    ids = np.r_[source, source[repeat]]
    samples = []
    streams = []
    for path, layer in zip(paths, (a, b)):
        face = layer['Face'][0]
        np.testing.assert_array_equal(face[-4:], face[repeat])
        parts = packed(path)
        report = cost(path, parts, ids)
        blink = blink_envelope(layer['Face'])
        if blink['opposed_corners'] or blink['min_tangent_projection'] < .2599:
            raise ValueError('Blink orientation')
        pose = _capture(path/'neutral.bin', parts)
        np.testing.assert_allclose(pose['Face'], face['p'], atol=2.e-7, rtol=0.)
        rows = silhouette(pose['Face']*1000., tri, grey)
        samples.append(dict(cost=report, blink=blink, cuts=rows))
        if grey:
            backtrack = cheek_return(pose['Face']*1000., tri)
            if backtrack > .35:
                raise ValueError('Local pinch in left cheek silhouette')
            samples[-1]['max_cheek_return_px'] = backtrack
        streams.append(motion(path, parts))
    check_outline(samples[0]['cuts'], samples[1]['cuts'], grey)
    move = np.linalg.norm((v['p'].astype(float)-w['p'])*1000., axis=1)
    # Differences in diced blink keys at the outer cheek must remain
    # below two microns at all phases. All other gaze data is invariant.
    dp = np.linalg.norm(deltas(a['Face'])[0]-deltas(b['Face'])[0], axis=1)*1000.
    end = 2+3*len(v)
    np.testing.assert_array_equal(streams[0][:, :2], streams[1][:, :2])
    np.testing.assert_array_equal(streams[0][:, end:], streams[1][:, end:])
    trace = (streams[1][:, 2:end]-streams[0][:, 2:end]).reshape(-1, 3)
    drift = np.linalg.norm(trace, axis=1).max()*10.
    if drift > .002 or dp.max() > .002 or not 11. < move.max() < 17.:
        raise ValueError('Unexpected cheek or blink displacement')
    return dict(camera=ROOM if grey else ALIGNED, maps=maps,
                before=samples[0], after=samples[1], moved_over_micron=int((move > .001).sum()),
                max_move_mm=float(move.max()), max_blink_delta_mm=float(dp.max()),
                cpp_max_blink_delta_mm=float(drift))


def boards(root, look):
    folder = root/look
    out = root/'Report'/look
    left, right = folder/'Before', folder/'After'
    KasperBoard.report(left, right, out, 'profile-'+look.lower())
    result = json.loads((out/'Pairs.json').read_text())
    views = result['after']['render']['views']
    grey = look == 'Grey'
    name, camera = ('portrait', ROOM) if grey else ('aligned', ALIGNED)
    if views[name]['camera'] != json.loads(json.dumps(camera)) or any(
            view['glasses'] != grey for view in views.values()):
        raise ValueError('Wrong camera or glasses')
    if grey and result['before']['seated'] != result['after']['seated']:
        raise ValueError('Seated pose changed')
    points = _capture(right/'neutral.bin', packed(right))['Face']*1000.
    cameras(views, points, out/'Cameras.csv')
    return len(result['boards'])


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('root', type=Path)
    cli.add_argument('--pairs', action='store_true')
    args = cli.parse_args()
    looks = ('Red', 'Grey')
    if args.pairs:
        print('Verified', sum(boards(args.root, look) for look in looks), 'pairs')
    else:
        source = KasperHead.decode('../ppl/kasper_cine.json', {})['source_vertex']
        result = {k: compare(args.root/k, source, k == 'Grey') for k in looks}
        for look, row in result.items():
            y = '35' if look == 'Grey' else '56'
            print(look, y, '% of frame height', row['before']['cuts'][y], row['after']['cuts'][y])
        (args.root/'Report'/'Fit.json').write_text(json.dumps(result, indent=2, allow_nan=False)+'\n')
