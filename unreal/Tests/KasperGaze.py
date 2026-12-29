"""Quantify eye apertures, eyelash contacts and motion in the runtime C++ stream."""
import argparse
import csv
from pathlib import Path
import sys

import numpy as np

sys.path.insert(0, str(Path("Content/Python/Kasper").resolve()))
from KasperEyesTest import front
from KasperFaceMetrics import packed
from KasperGroomTest import hits
from KasperLidsTest import _opening


def _motion(samples, tracks, rig, centres):
    # Expected local yaw and pitch in radians, including the transitions
    # sampled by KasperGaze.cpp. Neither a fixed gaze nor swapped times pass.
    schedule = [(0., 0., 0., 0.), (1.15, 0., .027163, 0.), (1.5, 0., .096, .024),
                (1.95, 0., .072145, .018036), (5.1, 0., -.102, 0.), (5.8, 0., -.065138, 0.),
                (6.9, 0., 0., .05), (9.3, 0., .055, 0.), (13.14, 0., -.055034, -.008205),
                (13.8, 0., -.070, -.029), (15.69, 0., 0., 0.)]
    for start in (2.82, 7.16, 7.53, 11.84):
        for dt, blink in zip((0., .032, .066, .075, .131, .184), (0., .5, 1., 1., .507143, 0.)):
            schedule.append((start+dt, blink, 0., .05 if start == 7.16 else 0.))
    expected = np.array(sorted(schedule))
    if not np.allclose(samples[:, :2], expected[:, :2], rtol=0., atol=2.e-5):
        raise ValueError('Unexpected blink or sample times')
    closed = np.flatnonzero(expected[:, 1] == 1.)[0]
    for name, xyz in tracks.items():
        rest = rig[name][0]['p'].astype(float)
        if not np.allclose(xyz[0], rest, rtol=0., atol=2.e-7):
            raise ValueError('Wrong initial pose: '+name)
        if name != 'Eyes':
            target = xyz[closed]
            if np.linalg.norm(target-rest, axis=1).max() < .001:
                raise ValueError('Stationary blink: '+name)
            for frame, blink in zip(xyz, samples[:, 1]):
                if not np.allclose(frame, rest+blink*(target-rest), rtol=0., atol=4.e-7):
                    raise ValueError('Incorrect blink interpolation: '+name)
    # Check all vertices around their own pivot in source metres. This
    # covers both axes, both eyes and the rest holds between gaze shifts.
    pivot = centres[rig['Eyes'][0]['joints'][:, 0]-25]
    x, y, z = (rig['Eyes'][0]['p'].astype(float)-pivot).T
    for frame, (time, _, yaw, pitch) in zip(tracks['Eyes'], expected):
        cy, sy, cx, sx = np.cos(yaw), np.sin(yaw), np.cos(pitch), np.sin(pitch)
        depth = sx*y+cx*z
        rotated = np.column_stack((cy*x+sy*depth, cx*y-sx*z, cy*depth-sy*x))
        if not np.allclose(frame, pivot+rotated, rtol=0., atol=1.e-6):
            raise ValueError(('Incorrect gaze', time))


def _contact_counts(eyes, lashes):
    # hits() tests all but the embedded first segment. Swap the two
    # segments per ribbon to measure the root independently. Counts
    # represent intersecting triangle pairs, not distinct eyelashes.
    tri = lashes['triangles'].reshape(-1, 4, 3)
    free = int(hits(eyes, lashes).sum())
    swapped = np.roll(tri, 2, axis=1).reshape(-1, 3)
    root = int(hits(eyes, dict(lashes, triangles=swapped)).sum())
    return root, free


def _check_closed(face, eyes, centre, suffix, time):
    # Test both the orthographic front and the perspective portrait used
    # for _opening. Project to the plane of each globe centre in metres.
    camera = np.array([.004, 1.637, 1.186])-centre
    def project(mesh):
        p = mesh['positions']-centre
        depth = camera[2]-p[:, 2:]
        p[:, :2] = (p[:, :2]*camera[2]-camera[:2]*p[:, 2:])/depth
        # Reciprocal camera depth is linear across projected triangles.
        p[:, 2:] *= camera[2]/depth
        return dict(mesh, positions=centre+p)
    for name, pair in [('front', (eyes, face)), ('portrait', (project(eyes), project(face)))]:
        globe, skin = [front(mesh, centre, .125)[2] for mesh in pair]
        if (globe > skin).any():
            raise ValueError(('Light leak', name, suffix, time))


def measure(path):
    rig = packed(path)
    layers = ('Face', 'Lashes', 'Eyes')
    stride = 2+3*sum(len(rig[key][0]) for key in layers)
    samples = np.fromfile(path.with_suffix('.gaze'), '<f4').reshape(-1, stride)
    centres = np.fromfile(path/'runtime/kasper.rig', '<f4', offset=12, count=6).reshape(2, 3)
    if len(samples) != 35 or not np.isfinite(samples).all():
        raise ValueError('Unexpected C++ gaze output')
    start, tracks = 2, {}
    for key in layers:
        end = start+3*len(rig[key][0])
        xyz = samples[:, start:end].reshape(len(samples), -1, 3)
        tracks[key] = xyz[:, :, [1, 2, 0]].astype(float)*[-.01, .01, .01]
        start = end
    _motion(samples, tracks, rig, centres)
    for i, (time, blink) in enumerate(samples[:, :2]):
        face, lashes, eyes = [dict(positions=tracks[k][i], triangles=rig[k][1]) for k in layers]
        face['eyes'] = dict(centers=centres)
        lashes['strand_ids'] = np.arange(len(lashes['triangles'])//4)
        eyes['joints'] = rig['Eyes'][0]['joints']
        # Pole normals are radial on both original corneal caps. Recover
        # each from its animated C++ position and its own pivot, in metres.
        direction = eyes['positions']-centres[eyes['joints'][:, 0]-25]
        eyes['normals'] = direction/np.linalg.norm(direction, axis=1, keepdims=True)
        root, free = _contact_counts(eyes, lashes)
        row = dict(time_s=round(float(time), 4), blink=round(float(blink), 6),
                   root_lashes_eye=root, free_lashes_eye=free)
        if free or (root and path.name != 'Before'):
            raise ValueError(('Lash hit', time, 'root', root, 'free', free))
        for index in range(2):
            suffix = 'A' if index == 0 else 'B'
            pole = np.flatnonzero(eyes['joints'][:, 0] == 25+index)[0]
            shift = (eyes['positions'][pole]-tracks['Eyes'][0, pole])*1000.
            row['pole_dx_mm_'+suffix] = round(float(shift[0]), 4)
            row['pole_dy_mm_'+suffix] = round(float(shift[1]), 4)
            if blink == 1.:
                _check_closed(face, eyes, centres[index], suffix, time)
                height = area = 0.
            else:
                dx, dy, area, height = _opening(face, eyes, index)
                if height <= 0 or (blink == 0. and (dx > 2.5 or dy > 1.5)):
                    raise ValueError(('Eye aperture', suffix, time, height, dx, dy))
            row['height_mm_'+suffix] = round(float(height), 4)
            row['sclera_mm2_'+suffix] = round(float(area), 4)
        yield row


def compare(directory, out):
    data = [[dict(model=k, **row) for row in measure(directory/k)] for k in ('Before', 'After')]
    for a, b in zip(*data, strict=True):
        if a['time_s'] != b['time_s'] or a['blink'] != b['blink']:
            raise ValueError('Inconsistent pose samples')
    print('Resting projection', data[0][0], data[1][0], sep='\n')
    with out.open('w', newline='') as f:
        writer = csv.DictWriter(f, fieldnames=list(data[0][0]), lineterminator='\n')
        writer.writeheader()
        for frames in data:
            writer.writerows(frames)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('folder', type=Path)
    cli.add_argument('out', type=Path)
    args = cli.parse_args()
    compare(args.folder, args.out)
