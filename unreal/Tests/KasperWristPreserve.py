"""Compare two complete KasperBake --seated --ramen directories. JSON to stdout."""
import argparse
import json
from pathlib import Path

import numpy as np
from PIL import Image

from KasperHemPreserve import KasperBake, NEW_SIZE, OLD_SIZE, POSE, decode, require, verify
from KasperSkin import CHARTS


HANDS = {side: bounds for side, hand, _, bounds, _ in CHARTS if hand}


def _map(old, new, size):
    with Image.open(old) as a, Image.open(new) as b:
        require(a.mode == b.mode == 'RGB' and a.size == b.size == size, f'Unexpected atlas: {new}')
        changed = np.any(np.asarray(a) != np.asarray(b), axis=2)
    counts = {}
    for side, (x0, y0, x1, y1) in HANDS.items():
        patch = changed[y0:y1, x0:x1]
        counts['right' if side < 0 else 'left'] = int(patch.sum())
        patch[:] = False
    require(not changed.any(), f'Changed pixels outside the hand charts: {new}')
    require(sum(counts.values()) > 0, f'Unchanged hand map: {new}')
    return counts


def _motion(a, b):
    delta = np.linalg.norm(b['p'].astype(float)-a['p'], axis=1)*1000.
    return dict(vertices=len(a), moved=int(np.count_nonzero(delta)),
                max_translation_mm=float(delta.max()),
                normals_changed=int((a['n'] != b['n']).any(1).sum()),
                tangents_changed=int((a['t'] != b['t']).any(1).sum()))


def _rig(old, new, ramen):
    require(len(old) == len(new) and old[:36] == new[:36], 'File length or P35H header changed')
    before, after = decode(old), decode(new)
    report = dict(bytes=len(new))
    for name, (a, f, keys) in before.items():
        b, g, other = after[name]
        require(len(a) == len(b) and f.tobytes() == g.tobytes() and keys.tobytes() == other.tobytes(),
                f'{name} topology or blink changed')
        bracelet = name == 'Teeth' and ramen
        if name != 'Body' and not bracelet:
            require(a.tobytes() == b.tobytes(), f'Unexpected change in {name}')
            continue
        for key in ('uv', 'joints', 'weights'):
            require(a[key].tobytes() == b[key].tobytes(), f'Changed {name} {key}')
        if bracelet:
            # Ramen packs the beads and the cord after the oral geometry.
            # Their vertex colours depend on the fitted bead radius.
            require(len(a) == 4976+9280 and a[:-9280].tobytes() == b[:-9280].tobytes(),
                    'Change outside the bracelet in Ramen Teeth')
            report['bracelet'] = _motion(a[-9280:], b[-9280:])
            require(report['bracelet']['moved'], 'Bracelet did not follow the wrist')
        else:
            # The abdominal chart has its own roughness values. Classify
            # once on Before so changes cannot broaden the permitted area.
            active = (a['colors'][:, 0] == 128) & (a['p'][:, 1] < 1.4)
            require(a[~active].tobytes() == b[~active].tobytes(), 'Body changed outside the arms')
            require(a['colors'].tobytes() == b['colors'].tobytes(), 'Body colours changed')
            require(a['sign'].tobytes() == b['sign'].tobytes(), 'Body tangent handedness changed')
            report['arms'] = _motion(a[active], b[active])
            require(report['arms']['moved'], 'Standing arms did not move')
            correspondence = np.flatnonzero(active), a['p'][active], b['p'][active]
    return report, correspondence


def compare(before, after):
    inputs = {p.name: KasperBake.digest(p) for p in Path('../ppl').glob('kasper*') if p.is_file()}
    require(inputs, 'Run from unreal/ with project sources in ../ppl')
    paths = verify(before, inputs)
    verify(after, inputs)
    face = sorted(name for name in paths if name.startswith('kasper/face'))
    for name in face:
        require((before/name).read_bytes() == (after/name).read_bytes(), f'Changed {name}')
    # verify() checked each bind checksum against its own Melange Body.
    # Only bytes 12..15 (standing checksum) may change in the seated pose.
    a, b = ((root/POSE).read_bytes() for root in (before, after))
    require(a[:12] == b[:12] and a[16:] == b[16:] and a[12:16] != b[12:16],
            'P35S must retain the original seated frames with a new bind checksum')
    results = {}
    reference = None
    for name in ('kasper', 'kasper_melange', 'kasper_ramen'):
        ramen = name == 'kasper_ramen'
        rig = 'runtime/'+name+'.rig'
        metrics, arms = _rig((before/rig).read_bytes(), (after/rig).read_bytes(), ramen)
        if reference is None:
            reference = arms
        else:
            # Same vertex IDs, start and end positions imply identical
            # displacements for every arm vertex, including stationary ones.
            for base, variant in zip(reference, arms, strict=True):
                np.testing.assert_array_equal(base, variant, err_msg=f'Arm mismatch in {name}')
        folder = name.replace('_', '/')
        metrics['changed_pixels'] = {
            key: _map(before/folder/key, after/folder/key, NEW_SIZE if ramen else OLD_SIZE)
            for key in ('body.png', 'body_n.png')}
        results[name] = metrics
    return dict(files_per_export=len(paths), verified_manifests=6, identical_face_maps=face,
                identical_seated_payload_bytes=len(a)-20, consistent_arm_vertices=len(reference[0]),
                outfits=results)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('before', type=Path)
    parser.add_argument('after', type=Path)
    args = parser.parse_args()
    print(json.dumps(compare(args.before, args.after), indent=2, allow_nan=False))
