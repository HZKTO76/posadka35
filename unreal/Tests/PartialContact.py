"""Из unreal/ — Tests/check_partial_contact.sh <каталог TyreFlex>.
Проверка ориентации граней по позам TyreOnset при частичном разрыве.
"""
import csv
from pathlib import Path
import sys
import numpy as np
from TornContact import PROFILES, seated, tread_mask
from TyreFootprint import normals
from TyreSurface import mesh, offset


def probe(root, model, side, poses):
    name=f"stock_{PROFILES[model]}_tyre_{'r' if side > 0 else 'l'}.p35"
    vertices, faces = mesh(root/name)
    p, ids = np.unique(vertices[:, :3], axis=0, return_inverse=True)
    ids = ids.reshape(-1)
    f = ids[faces]
    used = np.unique(f)
    ref = normals(p, f)
    valid = np.linalg.norm(ref, axis=1) > 1.e-6
    lugs = tread_mask(vertices, faces, ids) if model == 17 else None
    for row in poses:
        if row['id'] != model or row['side'] != side:
            continue
        s, w, h, drop, rim = (row[k] for k in ('scale','width','height','drop','flange'))
        n = np.array([s,w,s])*np.array([row['nx'], row['axis'], row['nz']])
        down = -n[[0, 2]]/np.linalg.norm(n[[0, 2]])
        q = p+offset(p, drop, row['tear'], 0., side, rim, down, True,
                     row['shift'], row['angle'], row['arc'])
        result = seated(p, q, n, h, drop, rim, side, row['weight'], lugs=lugs)
        if not np.isfinite(result).all():
            raise ValueError('non-finite surface')
        before = normals(q, f)*ref
        after = normals(result, f)*ref

        def count(metric):
            a = valid & (before@metric < 0.)
            b = valid & (after@metric < 0.)
            return [a.sum(), b.sum(), (b & ~a).sum()]

        low = 10*(result[used]@n+h).min()
        yield [model, side, int(row['wet']), int(row['camber']), int(row['tick']),
               row['tear'], row['air'], row['loss'], row['weight'], low,
               *count(np.ones(3)), *count(np.array([s*w, s*s, s*w])**2)]


def main():
    root = Path(sys.argv[1])
    with (root/'poses.csv').open() as fp:
        poses = [{k:float(v) for k,v in row.items()} for row in csv.DictReader(fp)]
    out = csv.writer(sys.stdout, lineterminator='\n')
    out.writerow('id side wet camber tick tear air loss weight low_mm local_before local_after '
                 'local_added world_before world_after world_added'.split())
    expected = {(w,c,t) for w in (0,1) for c in (0,10,20) for t in range(1,265)}
    for model in (3,17):
        for side in (-1,1):
            rows = list(probe(root, model, side, poses))
            if {tuple(r[2:5]) for r in rows} != expected or len(rows)!=len(expected):
                raise ValueError('incomplete trace')
            out.writerows(rows)
            sys.stdout.flush()
            if any((r[6]==0.) != (r[4]>=18) or r[9]<-4.77 or r[12] or r[15] for r in rows):
                raise ValueError((model,side,'new turn, unexpected pressure or depth'))
            # Остаточные повороты до коррекции поверхности контролируем
            # отдельно, даже когда прижатие к дороге их не добавляет.
            limits = {(3,-1):(54,54), (3,1):(47,47), (17,-1):(24,38), (17,1):(25,39)}
            local, world = limits[model,side]
            if sum(r[11] for r in rows)>local or sum(r[14] for r in rows)>world:
                raise ValueError((model,side,'regression in the underlying carcass'))


if __name__ == '__main__':
    main()
