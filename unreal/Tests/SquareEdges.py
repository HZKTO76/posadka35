"""Estimate grass card crossings along Oktyabrskaya Square before alpha and wind.
From unreal/ after RestoreData: python3 -B Tests/SquareEdges.py --out Saved/OctGrass
Raw P35F + P35M, independent of C++ filtering. World metres.
Map data © OpenStreetMap contributors, ODbL 1.0.
"""
import argparse
import json
from pathlib import Path

import numpy as np

from NorthPlants import DATA, check, parts, write
from ShrubSearch import heights
from SpruceCollar import contacts
from SquareGrass import field
from TreeMove import distance


def fraction(x, y, seed):
    # Unsigned 32-bit steps in PosadkaFlora::Field::Hash.
    n = (int(x)*374761393+int(y)*668265263+seed*1274126177) & 0xffffffff
    n = ((n ^ (n >> 13))*1274126177) & 0xffffffff
    return (n ^ (n >> 16))/4294967296.


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--out', type=Path, default=Path('Saved/OctGrass'))
    out = cli.parse_args().out
    out.mkdir(exist_ok=True, parents=True)
    world = json.loads((DATA/'runtime/world.json').read_bytes())
    tile = world['tiles'][15]
    _, vertices, faces = next(s for s in parts(DATA/'meshes/city_15.p35') if s[0] == 70)
    walk = vertices[faces[11888:]]+np.array(tile['center'])*.01
    check(len(walk) == 340 and tile['mesh'] == 'city_15', 'review square')
    lo, hi = walk[:, :, :2].min(1), walk[:, :, :2].max(1)
    xy, _, _, raw = field(walk)
    z = raw[:, 2:4].copy().view('<i2').ravel()*.001
    meshes = [np.vstack([v[f] for _, v, f in parts(DATA/'meshes'/(m+'.p35'))]) for m in world['meadow']]
    radii = [np.linalg.norm(t[:, :, :2], axis=-1).max() for t in meshes]
    check(max(radii)*1.2 < 2., 'increase source window in SquareGrass.field')
    level = heights(walk, xy)
    rows = []
    for j, p in enumerate(xy):
        x, y = np.floor(p)
        a, b = -y-1, x
        kind = int(raw[j, 5]) or int(3*fraction(a, b, 11))
        width = .75+.45*fraction(a, b, 5)
        height = .4+.9*(float(raw[j, 4])-1)/254.
        r = width*radii[kind]
        local = walk[((lo <= p+r) & (hi >= p-r)).all(1)]
        if not len(local):
            continue
        gap = distance(p, local)
        if gap > r:
            continue
        az = -2*np.pi*fraction(a, b, 6)
        c, s = width*np.cos(az), width*np.sin(az)
        posed = meshes[kind]@np.array([[c, s, 0.], [-s, c, 0.], [0., 0., height]])+np.r_[p, z[j]]
        hits = len(contacts(posed, local)[0])
        inside = np.isfinite(level[j])
        if inside or hits:
            rows.append([*p, z[j], kind, int(inside), int(not inside or kind == 5), gap, hits])
    write(out/'SquareEdges.csv', 'x_m y_m z_m type inside kept path_xy_m edge_hits', rows)
    removed = [r[-1] for r in rows if not r[5]]
    outside = [r[-1] for r in rows if not r[4] and r[3] != 5]
    gravel = [r[-1] for r in rows if r[3] == 5 and r[4]]
    check(len(removed) == 1925 and min(removed) > 0 and len(gravel) == 22 and not sum(gravel),
          'review roots and gravel')
    print('P35M edge hits before alpha and wind, removed', len(removed), sum(removed),
          'retained outside', len(outside), sum(outside), 'gravel', len(gravel), sum(gravel))


if __name__ == '__main__':
    main()
