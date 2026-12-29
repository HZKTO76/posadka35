"""Check the standing Kasper wrist roll on actual C++ streams. Run from unreal/."""
import argparse
import json
from pathlib import Path

import numpy as np

import KasperBoard
import KasperHangScan
import KasperHemScan
import KasperBody
import KasperDigitGap
from KasperSeatProjection import cameras
from KasperWristPreserve import compare, require
from KasperWristRollTest import proportions, span


def measure(path):
    p, f, _ = KasperHangScan._stream(path)['Body']
    rest = KasperBody.decode('../ppl/kasper.json')['positions'].astype(float)*1000.
    return dict(arms=KasperHangScan.measure(path), body=KasperHemScan.measure(path, lifted=True),
                digits=KasperDigitGap.measure(p, f), nail_chords=proportions(rest, p),
                frontal_span_mm=span(p))


def scan(root, pairs):
    report = root/'Report'
    report.mkdir(exist_ok=True)
    if pairs:
        for name, mode in (('', 'wrist'), ('Detail', 'digits'), ('Macro', 'nails')):
            source, target = root/name, report/name
            KasperBoard.report(source/'Before', source/'After', target, mode)
            info = json.loads((target/'Pairs.json').read_text())
            for key in ('vertices', 'triangles', 'bytes'):
                require(info['before'][key] == info['after'][key], 'Geometry budget changed')
            # The upward close-ups are above the feet. Check the complete
            # hands in both poses, including skin outside the sensor, without
            # trying to project the shins from behind the camera plane.
            sets = []
            for stage in ('Before', 'After'):
                points, _, v = KasperHangScan._stream(source/stage)['Body']
                if name == 'Macro':
                    points = points[(v['colors'][:, 0] == 128) & (points[:, 1] < 1000.)]
                sets.append(points)
            points = np.concatenate(sets)
            cameras(info['after']['render']['views'], points, target/'Cameras.csv')
            print('Verified', len(info['boards']), mode)
        return
    preserved = compare(root/'Previous', root/'Data')
    data = {key: measure(root/key) for key in ('Before', 'After')}
    after = data['After']
    arms = after['arms']
    require(arms['arm_crossings'] == arms['opposed_normals'] == arms['split_normals'] == 0,
            'Invalid arm normals or contacts')
    require(arms['bracelet_lower_mm'] > .1 and arms['forearm_lower_mm'] > 1., 'Low clearance')
    for i, side in enumerate(('right', 'left')):
        arm = arms[side]
        gaps = after['digits'][side]
        require(arm['wrist_deg'] < 9. and arm['max_front_deg'] < 12., 'Wrist alignment')
        require(all(22. < a < 45. for a in arm['fingers_deg']), 'Finger alignment')
        require(min(gaps.values()) > 1.4 and 6. < gaps['thumb_index_mm'] < 13., 'Digit spacing')
        require(after['frontal_span_mm'][i] > 40., 'Hand turned edge on')
    for plate in after['nail_chords']:
        require(.95 < plate['min_ratio'] <= plate['max_ratio'] < 1.11, 'Stretched nail')
    for name, results in [('Wrists', data), ('Preserved', preserved)]:
        (report/(name+'.json')).write_text(json.dumps(results, indent=2, allow_nan=False)+'\n')
    print(json.dumps(data, indent=2))


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('root', type=Path)
    cli.add_argument('--pairs', action='store_true')
    scan(**vars(cli.parse_args()))
