"""Check the hand on the open 2114 armrest in the SillView WALK stream.

Run after SillOverlap (which checks intersections). The distance here is
between the nearest skinned hand vertex and a triangle, in millimetres.
"""
import argparse
import math
from pathlib import Path
import subprocess

import numpy as np
from SillOverlap import ORIGIN, PANEL, bvh, panel, rig


def measure(args, right, actor, hz):
    side = 'right' if right else 'left'
    door = panel(args.panels / ('torp_11.p35' if right else 'torp_10.p35'))
    tree = bvh(door.reshape(-1, 3), np.arange(door.size//3).reshape(-1, 3))
    path = args.utug / 'runtime/utug.rig' if actor == 'utug' else args.data / 'runtime/hero.rig'
    count, faces, bones = rig(path)
    ids = (11, 12, 22, 24) if right else (7, 8, 21, 23)
    hand = np.unique(faces[np.isin(bones, ids)])
    frames = range(math.ceil(2.06*hz), round(2.5*hz))
    command = [args.exe.resolve(), args.data, args.utug, actor,
               ','.join(map(str, frames)), str(hz), side, '0']
    distances, contacts = [], []
    with subprocess.Popen(command, stdout=subprocess.PIPE) as proc:
        for frame in frames:
            x, y, angle = PANEL.unpack(proc.stdout.read(PANEL.size))
            if proc.stdout.read(4) != b'WALK' or abs(angle - (-65 if right else 65)) > 1.e-5:
                raise ValueError(f'Bad door pose at {frame}')
            pose = np.frombuffer(proc.stdout.read(24*count), '<f4').reshape(count, 6)
            pts = pose[hand, :3] + ORIGIN * [1, -1 if right else 1, 1] - [x, y, 0.]
            c, s = math.cos(math.radians(angle)), math.sin(math.radians(angle))
            local = pts @ [[c, -s, 0], [s, c, 0], [0, 0, 1]]
            d = np.array([tree.find_nearest(p)[3] for p in local])
            contact = local[d.argmin()]
            if not args.baseline and not (
                    .03 < d.min() < .25 and 25 < contact[0] < 35
                    and 66 < abs(contact[1]) < 69 and 67 < contact[2] < 69):
                raise ValueError(f'{actor} {side} {hz} Hz frame {frame}: {contact}, {d.min()} cm')
            distances.append(10*d.min())
            contacts.append(contact)
        if proc.stdout.read(1) or proc.wait():
            raise ValueError('Invalid WALK length or exporter error')
    drift = np.max(np.linalg.norm(np.array(contacts)-contacts[0], axis=1))*10
    if not args.baseline and drift > 0.1:
        raise ValueError(f'Contact moved {drift} mm')
    print(f'{actor},{side},{hz},{len(frames)},{min(distances):.3f},{max(distances):.3f},{drift:.4f}')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ['exe', 'data', 'utug', 'panels']:
        parser.add_argument(name, type=Path)
    parser.add_argument('--baseline', action='store_true', help='measure old version without contact limits')
    args = parser.parse_args()
    print('actor,side,hz,frames,min_mm,max_mm,drift_mm')
    for actor in ('tsarev', 'utug'):
        for right in (False, True):
            for hz in (30, 60, 120):
                measure(args, right, actor, hz)


if __name__ == '__main__':
    main()
