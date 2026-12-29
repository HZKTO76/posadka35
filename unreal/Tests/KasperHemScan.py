"""Compare two real P35H exports in the standing C++ streams, from unreal/."""
import argparse
import json
from pathlib import Path

import numpy as np

import KasperBoard
from KasperHangScan import _stream
from KasperHemLiftTest import seam
from KasperHemPreserve import compare, require
from KasperSeatProjection import cameras
from KasperSeatScan import _crossings, _gap


def measure(path, lifted):
    p, f, v = _stream(path)['Body']
    xyz = p[f]
    rough = v['colors'][:, 0]
    fabric = (rough > 180) & (rough < 230)
    abdomen = (rough >= 129) & (rough <= 135)
    cuff = (rough == 128) & (p[:, 1] < 1140.)
    shirt = xyz[fabric[f].all(1) & (xyz[:, :, 1].min(1) < 1170.)]
    arms = xyz[cuff[f].all(1)]
    x, y, z = p.T
    a, b, c = xyz.transpose(1, 0, 2)
    cross = np.cross(b-a, c-a)
    area = np.linalg.norm(cross, axis=1)
    facing = np.einsum('ij,ikj->ik', cross/area[:, None], v['n'][f])
    uv = v['uv'][f].astype(float)
    det = np.linalg.det(uv[:, 1:]-uv[:, :1])
    report = dict(body_vertices=len(p), body_triangles=len(f),
                  rig_bytes=(path/'runtime/kasper.rig').stat().st_size,
                  body_map_bytes=sum((path/'kasper'/name).stat().st_size for name in ('body.png', 'body_n.png')),
                  crossings=len(_crossings(p, f)), reversed_corners=int((facing <= 0.).sum()),
                  min_area_mm2=float(.5*area.min()), min_uv_determinant_abs=float(abs(det).min()),
                  hem_centre_min_y_mm=float(y[fabric & (abs(x) < 35.) & (z > 220.)].min()),
                  gap_shirt_forearms_mm=_gap(shirt, arms))
    if lifted:
        skin = xyz[abdomen[f].all(1)]
        report.update(waist_seam=seam(v, f), gap_abdomen_forearms_mm=_gap(skin, arms),
                      gap_abdomen_shirt_mm=_gap(skin, shirt))
        require(report['crossings'] == report['reversed_corners'] == 0, 'Invalid mesh contacts')
        require(min(report[k] for k in report if k.startswith('gap_')) > 2., 'Low clearance')
    return report


def scan(root, pairs):
    report = root/'Report'
    report.mkdir(exist_ok=True)
    if pairs:
        for sub, target, mode in ((root, report, 'lift'), (root/'Close', report/'Close', 'waist')):
            KasperBoard.report(sub/'Before', sub/'After', target, mode)
            info = json.loads((target/'Pairs.json').read_text())
            points = _stream(sub/'After')['Body'][0]
            cameras(info['after']['render']['views'], points, target/'Cameras.csv')
            print('Verified', len(info['boards']), mode)
        return
    preserved = compare(root/'Previous', root/'Data')
    data = {key: measure(root/key, key == 'After') for key in ('Before', 'After')}
    delta = data['After']['hem_centre_min_y_mm']-data['Before']['hem_centre_min_y_mm']
    require(185. < delta < 218., 'Unexpected central hem displacement')
    for name, results in [('Hem', data), ('Preserved', preserved)]:
        (report/(name+'.json')).write_text(json.dumps(results, indent=2, allow_nan=False)+'\n')
    print(json.dumps(data, indent=2))


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('root', type=Path)
    cli.add_argument('--pairs', action='store_true')
    scan(**vars(cli.parse_args()))
