"""Transverse sections through the loaded left Samara R13 in two FloorView exports.
From unreal/ with the LandingTrace Python dependencies:
  python3 -B Tests/SeamSection.py Saved/Free56/Source/flex Saved/FlatFace/view Saved/ContactSeam/c --check > Saved/section.csv

Both inputs use after.npz (uncut). Coordinates are millimetres. The signed
distance to the nearest shell segment is positive outside the casing. Heights
and gaps are in the YZ section, independent of camera and vertex normals.
The default 1201 cuts cover only the central 60 mm. Use --full for the
entire TUBELESS stamp including its outer stems. Neither bounds the full tyre.
"""
import argparse
import csv
from pathlib import Path
import sys

import numpy as np

from LandingTrace import load


RINGS = (229.60, 239.16, 259.98)


def groups(v, faces):
    # P35Sidewall::Stroke uses U=-12.79 at both roots and -12.60 at the ridge.
    uv = v[faces, 6]
    relief = np.isclose(uv.min(1), -12.79) & np.isclose(uv.max(1), -12.60)
    # Correct the 48 chord radii before distinguishing the beads from the ticks.
    x, z = v[:, 0], v[:, 2]
    half = np.pi/48.
    r = 10.*np.hypot(x, z)*np.cos(np.arctan2(x, z) % (2.*half)-half)/np.cos(half)
    profile = r[faces]
    masks = {f'R{radius:.2f}': relief & (np.abs(profile-radius) < .81).all(1) for radius in RINGS}
    masks['ticks'] = relief & (profile.min(1) > 240.4) & (profile.max(1) < 258.7)
    # Exclude arrows in the same radial band beyond either end of TUBELESS.
    masks['letters'] = (relief & (profile.min(1) > 200.) & (profile.max(1) < 227.)
                        & (np.abs(x[faces]) < 8.).all(1) & (z[faces] < 0.).all(1))
    if [mask.sum() for mask in masks.values()] != [192, 192, 192, 936, 294]:
        raise ValueError('unexpected R13 mould topology')
    return relief, r, masks


def distances(points, shell):
    # Dotting with a single triangle normal gives an ambiguous sign at a
    # corner. Count shell crossings towards -Y, with half-open Z intervals.
    a, b = shell.transpose(1, 0, 2)
    d = b-a
    delta = points[:, None, :]-a
    t = np.clip((delta*d).sum(2)/(d*d).sum(1), 0., 1.)
    gap = np.linalg.norm(delta-t[:, :, None]*d, axis=2).min(1)
    z = points[:, 1, None]
    crosses = (a[:, 1] > z) != (b[:, 1] > z)
    dy = delta[:, :, 1]*d[:, 0]/np.where(d[:, 1] != 0., d[:, 1], 1.)
    inside = np.count_nonzero(crosses & (dy < delta[:, :, 0]), axis=1) % 2
    return np.where(inside, -gap, gap)


def sections(v, f, q, cuts):
    relief, radius, masks = groups(v, f)
    # Snap sin(pi) to zero, retaining separate wedge indices. At an exact
    # vertex select the positive X half-open interval and discard point hits.
    q[np.abs(q[:, 0]) < 1.e-9, 0] = 0.
    bottom = (v[f, 2] < 0.).all(1)
    longitudinal = q[f, 0]
    low, high = longitudinal.min(1), longitudinal.max(1)
    for x in cuts:
        ids = np.flatnonzero(bottom & (low <= x) & (high > x))
        side = longitudinal[ids] > x
        rows, col = np.where(side != np.roll(side, -1, axis=1))
        i, j = f[ids[rows], col], f[ids[rows], (col+1)%3]
        a, b = q[i], q[j]
        t = (x-a[:, 0])/(b[:, 0]-a[:, 0])
        cut = a[:, 1:] + t[:, None]*(b[:, 1:]-a[:, 1:])
        segments = cut.reshape(-1, 2, 2)
        shell = segments[~relief[ids] & (np.linalg.norm(segments[:, 1]-segments[:, 0], axis=1) > 1.e-9)]
        # Only actual crest and root edges count. A diagonal of a bevel
        # intersects the section too, but is not part of its attachment.
        edge = np.isclose(v[i, 6], v[j, 6]) & relief[ids[rows]]
        gap = np.full(len(cut), np.nan)
        gap[edge] = distances(cut[edge], shell)
        outer = np.isclose(v[i, 6], -12.60)
        for name, mask in masks.items():
            selected = edge & mask[ids[rows]]
            tips = np.flatnonzero(selected & outer)
            roots = np.flatnonzero(selected & ~outer)
            if not len(tips) and not len(roots):
                continue
            row = dict(x_mm=x, feature=name, angle_deg='', span_mm='', crest_min_mm='', crest_max_mm='',
                       root_min_mm='', root_max_mm='')
            for label, points in [('crest', tips), ('root', roots)]:
                if len(points):
                    row[label+'_min_mm'] = gap[points].min()
                    row[label+'_max_mm'] = gap[points].max()
            if name.startswith('R'):
                if len(roots) != 2 or len(tips) != 2 or np.linalg.norm(cut[tips[0]]-cut[tips[1]]) > .001:
                    raise ValueError(('split or missing crest', x, name))
                # Secant angle between the two roots at the common crest.
                # The sign detects a reversal even on a steeply sloping patch.
                left, right = cut[roots[np.argsort(radius[i[roots]])]]
                u, w = np.array([left, right])-cut[tips].mean(0)
                row['angle_deg'] = np.degrees(np.arctan2(u[1]*w[0]-u[0]*w[1], u@w))
                row['span_mm'] = np.linalg.norm(right-left)
            yield row


def scan(folder, v, f, cuts):
    with np.load(folder/'after.npz') as data:
        q = 10.*data['xyz']
        scale = data['scale']
        if (not np.array_equal(f, data['faces']) or not np.isfinite(q).all() or
                not np.allclose(scale, [1., 16.5/17.85, 1.]) or not np.isclose(data['height'], 22.4428)):
            raise ValueError('expected matching uncut FloorView geometry')

    def areas(p):
        a, b, c = p[f].transpose(1, 0, 2)
        return np.cross(b-a, c-a)

    n = areas(q)
    turns = ((n*areas(v[:, :3]*scale)).sum(1) < 0.).sum()
    collapsed = (np.linalg.norm(n, axis=1) < 1.e-8).sum()
    print(folder, 'turns', turns, 'collapsed', collapsed, file=sys.stderr)
    if turns or collapsed:
        raise ValueError('reversed or collapsed face')
    return list(sections(v, f, q, cuts))


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('flex', 'before', 'after'):
        cli.add_argument(key, type=Path)
    cli.add_argument('--check', action='store_true',
                     help='require opened rings, seated roots and visible crests in the new sections')
    cli.add_argument('--full', action='store_true', help='sample ±80 mm instead of ±30 mm')
    args = cli.parse_args()
    limit = 1600 if args.full else 600
    cuts = np.arange(-limit, limit+1)/20.
    v, f = load(args.flex, 3, -1)
    old, new = [scan(folder, v, f, cuts) for folder in (args.before, args.after)]
    if [(r['x_mm'], r['feature']) for r in old] != [(r['x_mm'], r['feature']) for r in new]:
        raise ValueError('different section coverage')
    writer = csv.DictWriter(sys.stdout, fieldnames=['state', *old[0]], lineterminator='\n')
    writer.writeheader()
    reference = {}
    for state, rows in [('before', old), ('after', new)]:
        for row in rows:
            writer.writerow(dict(state=state, **row))
        for feature in [*(f'R{r:.2f}' for r in RINGS), 'letters', 'ticks']:
            subset = [r for r in rows if r['feature'] == feature]

            def values(key):
                return np.array([r[key] for r in subset if r[key] != ''])

            angles = values('angle_deg')
            crest = values('crest_min_mm').min()
            root = max((r['root_max_mm'], r['x_mm']) for r in subset if r['root_max_mm'] != '')
            print(state, feature, len(subset), 'cuts, min angle', angles.min() if angles.size else '-',
                  'crest min/max', crest, values('crest_max_mm').max(), 'max root', root[0], 'at x', root[1],
                  file=sys.stderr)
            if feature.startswith('R') and (len(angles) != len(cuts) or angles.min() <= 0.):
                raise ValueError('inverted or missing ring section')
            # Check each central cut and the minimum over the whole band.
            # Further out a wide bevel may narrow as the wall rolls.
            if state == 'before':
                reference[feature] = angles
            elif args.check:
                if crest <= 0. or root[0] >= 0.:
                    raise ValueError(('buried or detached relief', feature))
                if angles.size:
                    centre = np.abs(cuts) <= 30.
                    prior = reference[feature]
                    if angles.min() <= prior.min() or (angles[centre] <= prior[centre]).any():
                        raise ValueError(('closed bevel', feature))


if __name__ == '__main__':
    main()
