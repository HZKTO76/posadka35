"""Check BankGuard replays including CPD27, then sample every display phase.

From unreal/: python3 -B Tests/ReboundPhases.py GUARD.csv > Phases.csv
Phase zero is also captured directly by C++ at 30 and 60 Hz. The other
phases are subsamples of the full 120 Hz simulation, not engine captures.
"""
import argparse
import csv
from itertools import product
import math
from pathlib import Path
import sys


KEY = ('id', 'side', 'wet', 'grade', 'cross', 'tick')
ROAD = ((0., 0.), (.03, -.02), (-.027, .031))
RUNS = tuple((model, side, wet, *road)
             for model, side, wet, road in product((3, 17), (-1, 1), (0, 1), ROAD))
RATES = (120, 60, 30)


def gap_mm(r):
    """Clearance of the round section truncated by its free vertical chord.

    The nearest point is an end of the chord unless the true radial
    extremum falls on the retained arc. N already includes nonuniform
    wheel scaling. The lateral support is the full tyre half-width.
    """
    x, z = r['nx'], r['nz']
    ux, uz = r['ux'], r['uz']
    if min(math.hypot(x, z), math.hypot(ux, uz)) <= .5:
        raise ValueError('Invalid road or vertical axis')
    tilt = abs(math.atan2(x*uz-z*ux, x*ux+z*uz))
    arc = math.acos(1.-r['visual_drop']/28.48)
    reach = 28.48*math.cos(max(0., arc-tilt))*math.hypot(x, z) + 10.23*abs(r['ny'])
    return 10.*(r['height']-reach)


def state(r):
    return 'loaded' if r['support'] >= 0. else 'touch' if r['weight'] else 'clear'


def read(path):
    """Validate all presentations; return the same 120 Hz key as LandingTrace."""
    data = {hz: {} for hz in RATES}
    with Path(path).open(newline='') as file:
        for line in csv.DictReader(file):
            r = {key: float(v) for key, v in line.items()}
            key = tuple(r[k] for k in KEY)
            if not all(map(math.isfinite, r.values())) or r['hz'] not in RATES:
                raise ValueError(('invalid capture', key))
            frames = data[r['hz']]
            if key in frames:
                raise ValueError(('duplicate pose', r['hz'], key))
            frames[key] = r
    full = data[120]
    for hz, frames in data.items():
        expected = {(*case, tick) for case in RUNS for tick in range(120//hz, 57, 120//hz)}
        if frames.keys() != expected:
            raise ValueError(('incorrect replay series', hz, len(frames), len(expected)))
        for key, r in frames.items():
            if any(r[k] != full[key][k] for k in r if k != 'hz'):
                raise ValueError(('frame-rate dependent pose', hz, key))
    for key, r in full.items():
        if not (0. <= r['visual_drop'] <= r['drop'] < 28.48 and 0. <= r['weight'] <= 1.
                and r['scale'] > 0. and 0. <= r['rebound'] <= 1.
                and abs(r['visual_drop']-r['drop']*(1.-r['rebound'])) < 2.e-6):
            raise ValueError(('invalid rebound', key))
        if state(r) != 'clear':
            if r['visual_drop'] != r['drop'] or r['rebound'] != 0.:
                raise ValueError(('rebound during contact', key))
        elif gap_mm(r) < -.0001:
            raise ValueError(('free casing below road', key, gap_mm(r)))
    return full


def phases(rows):
    """Peak adjacent-sample changes across the end of flight, in world mm."""
    for hz in RATES:
        stride = 120//hz
        for phase in range(stride):
            pairs = []
            for case in RUNS:
                poses = [rows[(*case, tick)] for tick in range(1, 57) if tick % stride == phase]
                steps = [state(r) for r in poses]
                events = [s for i, s in enumerate(steps) if i == 0 or steps[i-1] != s]
                if events != ['loaded', 'clear', 'touch', 'loaded'] and (
                        events != ['loaded', 'clear', 'loaded'] or hz == 120):
                    raise ValueError(('unexpected landing', case, hz, phase, events))
                last = max(i for i, s in enumerate(steps) if s == 'clear')
                pairs.append((poses[last], poses[last+1]))

            def peak(value):
                return round(10.*max(abs(value(b)-value(a)) for a, b in pairs), 6)

            # The change in compression on each landing must fit within
            # that very pair's travel towards the plane, even at 30 Hz.
            margins = [10.*(a['height']-b['height'] -
                            abs(a['visual_drop']*a['scale']-b['visual_drop']*b['scale']))
                       for a, b in pairs]
            if min(margins) < -.001:
                raise ValueError(('compression exceeds closing travel', hz, phase, min(margins)))
            early = sum(state(b) == 'touch' for _, b in pairs)
            yield dict(hz=hz, phase=phase, landings=len(pairs), visible_touch=early,
                       skipped_touch=len(pairs)-early, max_hub_z_mm=peak(lambda r: r['z']),
                       max_plane_height_mm=peak(lambda r: r['height']),
                       max_visual_drop_mm=peak(lambda r: r['visual_drop']*r['scale']),
                       min_closure_margin_mm=round(min(margins), 6))


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('guard', type=Path)
    report = list(phases(read(cli.parse_args().guard)))
    writer = csv.DictWriter(sys.stdout, fieldnames=report[0], lineterminator='\n')
    writer.writeheader()
    writer.writerows(report)
