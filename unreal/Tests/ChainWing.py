"""python3 Tests/ChainWing.py rest/3 impact/8 impact/72 ... > wing_probe.csv
Крылья ВАЗ-2114. Система UE, мм, пол Z=0. Анализ экспорта ImpactMesh.h до WPO материала.
"""
import csv
from pathlib import Path
import struct
import sys
import numpy as np

def read(path):
    """Разделы P35M с общими индексами по файлу."""
    v, f, m, first = [], [], [], 0
    with open(path, "rb") as io:
        magic, version, n = struct.unpack("<4sII", io.read(12))
        assert (magic, version) == (b"P35M", 1)
        for section in range(n):
            material, nv, ni = struct.unpack("<3I", io.read(12))
            v.append(np.fromfile(io, dtype="<f4", count=9*nv).reshape(nv, 9)[:, :6])
            tri = np.fromfile(io, dtype="<u4", count=ni).reshape(-1, 3)
            assert len(tri) and tri.max() < nv
            f.append(tri + first)
            m.extend([material] * len(tri))
            first += nv
        assert not io.read(1)
    v = np.vstack(v).astype(float)
    assert np.all(np.isfinite(v))
    return v[:, :3]*10., v[:, 3:], np.vstack(f), np.array(m)

def dot(x, y):
    return (x*y).sum(axis=-1)

def normal(points, normals, f):
    a, b, c = points[f].transpose(1, 0, 2)
    cross = np.cross(b-a, c-a)
    return cross, dot(cross, normals[f].sum(axis=1)), np.linalg.norm(cross, axis=1)*.5

def lengths(points, e):
    return np.linalg.norm(points[e[:, 0]] - points[e[:, 1]], axis=1)

def probe(base, folders, part):
    name = f"torp_{part}.p35"
    rest, original, faces, mats = read(base / name)
    a, b, area = normal(rest, original, faces)
    edges = np.unique(np.sort(np.vstack([faces[:, [i, (i+1)%3]] for i in range(3)]), axis=1), axis=0)
    edges = edges[lengths(rest, edges) >= .1]
    ref = lengths(rest, edges)
    for folder in [base] + folders:
        p, n, f, m = read(folder / name)
        assert np.array_equal(f, faces) and np.array_equal(m, mats)
        c, d, size = normal(p, n, f)
        # Поворот >90° к исходной ориентации допустим при загибе целого листа.
        # Смена знака относительно собственных вершинных нормалей указывает на
        # возможную инверсию или ошибку нормалей. Сама по себе не доказывает её.
        valid = (area > .01) & (size > .01)
        rev = valid & (dot(a,c)<0)
        flip = valid & (b*d<0)
        low = np.argmin(p[:, 2])
        cur = lengths(p, edges)
        stretch = cur/ref
        k = stretch.argmax()
        floor = stretch[p[edges,2].min(axis=1)<50.]
        mat = np.unique(m[(f==low).any(axis=1)])
        yield dict(frame=folder.parent.name+"/"+folder.name if folder!=base else "stock", file=part, panel=part-2,
            side="R" if rest[:,1].mean()>0 else "L", vertices=len(p), triangles=len(f),
            z_min_mm=p[low,2], x_low_mm=p[low,0], y_low_mm=p[low,1], stock_x_low_mm=rest[low,0],
            stock_y_low_mm=rest[low,1], stock_z_low_mm=rest[low,2], material_low="/".join(map(str,mat)),
            min_vertex=low, below_zero=(p[:,2]<0).sum(), below_50mm=(p[:,2]<50).sum(),
            triangles_below_zero=(p[f,2].min(axis=1)<0).sum(), edges=len(edges), max_ratio=stretch[k],
            ratio_p99=np.percentile(stretch,99), over_1_5=(stretch>1.5).sum(), over_2=(stretch>2).sum(),
            max_gain_mm=(cur-ref).max(), edge_a=edges[k,0], edge_b=edges[k,1], edge_old_mm=ref[k],
            edge_new_mm=cur[k], max_ratio_below_50mm=floor.max() if len(floor) else "",
            valid=valid.sum(), rotated_90=rev.sum(), normal_sign_changed=flip.sum(),
            changed_area_pct=100*area[flip].sum()/area.sum(), collapsed=((area>.01)&(size<=.01)).sum())

if __name__ == "__main__":
    if len(sys.argv) < 3:
        raise SystemExit(__doc__)
    base, *frames = map(Path, sys.argv[1:])
    rows=[r for part in (8,9) for r in probe(base,frames,part)]
    out=csv.DictWriter(sys.stdout,fieldnames=list(rows[0]),lineterminator="\n")
    out.writeheader()
    for row in rows:
        out.writerow({k:f"{v:.4f}" if isinstance(v,float) else v for k,v in row.items()})
