"""Render paired blink exposures and verify the temporary C++ captures before releasing them."""
import argparse
import json
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

import numpy as np
from PIL import Image, ImageStat

from KasperBoard import report
from KasperSeatProjection import cameras
from PortraitBoard import digest

SETS = [('Red', 0., ['rest']), ('Red', .15, ['tear']),
        ('Red', .5486665, ['sweep', 'night', 'bay']), ('Red', 1., ['seal']),
        ('Grey', 1., ['grey', 'shades'])]


DETAIL = [SETS[0], ('Red', 0., ['iris', 'oblique', 'aligned']), *SETS[1:]]


def render(root, detail=False):
    out = root/'Report'
    out.mkdir(exist_ok=True)
    for look, phase, views in (DETAIL if detail else SETS):
        dest = out/views[0]
        with TemporaryDirectory(dir=root) as work:
            work = Path(work)
            for name in ('Before', 'After'):
                src = root/look/name
                data = work/name
                data.mkdir()
                for item in ('runtime', 'kasper', 'kasper.json'):
                    (data/item).symlink_to((src/item).resolve())
                subprocess.run([root/'Kasper', data/'runtime/kasper.rig', data,
                                '--phase', str(phase)], check=True)
                film = ['--tear-film'] if detail and name == 'After' else []
                subprocess.run(['blender', '-b', '--factory-startup', '-t', '3', '--python-exit-code', '1',
                                '-P', 'Tests/KasperLidPreview.py', '--', data, work/(name+'Frames'),
                                '--views', *views, *film], check=True)
                for key in views:
                    with Image.open(work/(name+'Frames')/(key+'.png')) as frame:
                        stats = ImageStat.Stat(frame.convert('L'))
                        if stats.stddev[0] < 2. or stats.mean[0] < 4.:
                            raise ValueError('Empty or underexposed view: '+key)
            report(work/'Before', work/'After', dest, 'eye-detail' if detail else 'lids')
            record = dest/'Pairs.json'
            pair = json.loads(record.read_text())
            if set(pair['boards']) != set(views):
                raise ValueError('Unexpected blink camera set')
            pair.update(blink=phase, outfit=look)
            record.write_text(json.dumps(pair, indent=2)+'\n')
            for name in ('Before', 'After'):
                target = root/'Frames'/views[0]/name
                shutil.copytree(work/(name+'Frames'), target, dirs_exist_ok=True)


def verify(root, detail=False):
    # Recreate each transient stream from the game rig and check it
    # against the camera manifest before reporting UE camera transforms.
    for look, phase, views in (DETAIL if detail else SETS):
        pair = root/'Report'/views[0]
        log = json.loads((pair/'Pairs.json').read_text())
        if log['blink'] != phase or log['outfit'] != look or set(log['boards']) != set(views):
            raise ValueError('Mismatched blink report')
        for key in views:
            if digest(pair/(key+'.jpg')) != log['boards'][key]:
                raise ValueError('Comparison changed: '+key)
        for name in ('Before', 'After'):
            data = root/look/name
            rig = data/'runtime/kasper.rig'
            frames = root/'Frames'/views[0]/name
            meta = log[name.lower()]
            record = meta['render']
            if detail:
                expected = 1.336 if name == 'After' else 1.5
                if not np.isclose(record.get('eye_ior', 1.5), expected, atol=1.e-6, rtol=0.):
                    raise ValueError('Wrong eye material')
                maps = {p.name: digest(p) for p in (data/'kasper').glob('*.png')}
                if maps != record['maps'] or meta['bake'] != json.loads((data/'kasper.json').read_text()):
                    raise ValueError('Eye atlas or model metadata mismatch')
            if (record != json.loads((frames/'cameras.json').read_text()) or
                    record['rig'] != digest(rig) or set(record['views']) != set(views)):
                raise ValueError('Unexpected blink capture')
            with TemporaryDirectory(dir=root) as tmp:
                subprocess.run([root/'Kasper', rig, tmp, '--phase', str(phase)], check=True,
                               stdout=subprocess.DEVNULL)
                file = Path(tmp)/'neutral.bin'
                pose = digest(file)
                sections = meta['bake']['sections']
                points = np.fromfile(file, '<f4', count=6*sections['Face']['vertices'],
                                     offset=4+24*sections['Body']['vertices']).reshape(-1, 6)
            for key in views:
                shot = record['views'][key]
                path = frames/(key+'.png')
                if pose != shot['pose_sha'] or digest(path) != shot['image_sha']:
                    raise ValueError('Mismatched render input: '+key)
                for field in ('camera', 'glasses', 'lighting'):
                    if shot[field] != log['before']['render']['views'][key][field]:
                        raise ValueError('Camera or light mismatch: '+key)
            if name == 'After':
                cameras(record['views'], points[:, [1, 2, 0]]*[-10., 10., 10.], pair/'Cameras.csv')
        print(look, phase, views, 'C++ poses, images and cameras verified')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('root', type=Path)
    cli.add_argument('--verify-only', action='store_true')
    cli.add_argument('--eye-detail', action='store_true', help='Compare the lash fit and eye material')
    args = cli.parse_args()
    if not args.verify_only:
        render(args.root, args.eye_detail)
    verify(args.root, args.eye_detail)
