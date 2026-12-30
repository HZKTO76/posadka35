"""Compare paired --slide telemetry and the 89-degree P35M export, before/after."""
import csv
import math
from pathlib import Path
import statistics
import struct
import sys

import numpy as np


def load(directory, build):
    with (directory / (build + ".csv")).open(encoding="utf-8") as stream:
        result = {}
        for row in csv.DictReader(stream):
            key = tuple(row[k] for k in ("angle_deg","post_cm","width_cm","case","side","tilt","hz"))
            if key in result or not all(math.isfinite(float(v)) for k,v in row.items() if k != "case" and v):
                raise ValueError(f"invalid telemetry {key}")
            result[key] = row
        return result


def panels(file):
    with file.open("rb") as f:
        magic, version, count = struct.unpack("<4sII", f.read(12))
        if (magic, version) != (b"P35M", 1):
            raise ValueError("expected P35M v1")
        for _ in range(count):
            mat, n, nf = struct.unpack("<III", f.read(12))
            buffer = np.frombuffer(f.read(36*n), dtype="<f4").reshape(n,9)
            points = buffer[:,:3].astype(np.float64)
            normals = buffer[:,3:6].astype(np.float64)
            if not np.isfinite(points).all() or not np.isfinite(normals).all():
                raise ValueError("non-finite P35M")
            indices = np.frombuffer(f.read(nf*4), dtype="<u4").reshape(-1,3)
            a,b,c = points[indices].transpose(1,0,2)
            yield mat, indices, points, np.cross(b-a,c-a)
        if f.read(1):
            raise ValueError("trailing P35M data")



def post_gap(file, side=1, travel_cm=0., expected_vertex_gap=None, *,
             angle_deg=89, offset_cm=37.5, width_cm=4., allow_outside=False):
    # The P35M export follows the car. Transform the mesh to post
    # coordinates using the same side and signed travel as SlidingTrial::Drive.
    # Clip every triangle to the finite post window, including triangles
    # spanning its edges without any vertex projecting onto the post.
    c, s = math.cos(math.radians(angle_deg)), math.sin(math.radians(angle_deg))
    half = width_cm*.5
    axes = np.array([[s*side, -c, 0.], [0., 0., 1.], [-c, -s*side, 0.]])
    nearest = math.inf
    crossing = 0
    nearest_vertex = math.inf
    for _, indices, points, _ in panels(file):
        vertices = (points - [194., 53.*side, 0.]) @ axes.T
        vertices[:, 0] += side*(offset_cm + travel_cm)
        if expected_vertex_gap is not None:
            visible = (np.abs(vertices[:, 0]) <= half) & (vertices[:, 1] >= 44.) & (vertices[:, 1] <= 152.)
            if visible.any():
                nearest_vertex = min(nearest_vertex, vertices[visible, 2].min()*10.)
        triangles = vertices[indices]
        lo, hi = triangles.min(axis=1), triangles.max(axis=1)
        possible = (lo[:, 0] <= half) & (hi[:, 0] >= -half) & (lo[:, 1] <= 152.) & (hi[:, 1] >= 44.)
        for tri in triangles[possible]:
            polygon = list(tri)
            for axis, sign, edge in ((0, 1, -half), (0, -1, half), (1, 1, 44.), (1, -1, 152.)):
                clipped = []
                for i, b in enumerate(polygon):
                    a = polygon[i-1]
                    u, v = sign*(a[axis]-edge), sign*(b[axis]-edge)
                    if (u >= 0) != (v >= 0):
                        clipped.append(a+(b-a)*(u/(u-v)))
                    if v >= 0:
                        clipped.append(b)
                polygon = clipped
            if polygon:
                gap = min(p[2] for p in polygon)*10.
                nearest = min(nearest, gap)
                crossing += gap < 0.
    if not allow_outside and not math.isfinite(nearest):
        raise ValueError("post outside mesh")
    if expected_vertex_gap is not None and abs(nearest_vertex-expected_vertex_gap) > .01:
        raise ValueError(f'{file}: exported gap {nearest_vertex:.6f} vs {expected_vertex_gap:.6f} mm')
    return nearest, crossing


def compare_mesh(directory):
    roots = [directory/"shots"/state/"36" for state in ("before","after")]
    for name in ["hubs.csv"]+[f"torp_{i}.p35" for i in range(15) if i!=1]:
        if (roots[0]/name).read_bytes() != (roots[1]/name).read_bytes():
            raise ValueError("unexpected movement outside hood: "+name)
    moved, loss, faces, rotated, peak = 0, 0, 0, 0, 0.
    for a,b in zip(*(panels(root/"torp_1.p35") for root in roots), strict=True):
        if a[0]!=b[0] or not np.array_equal(a[1],b[1]):
            raise ValueError("topology changed")
        travel = np.linalg.norm(a[2]-b[2], axis=1)*10.
        moved += (travel>.1).sum()
        peak = max(peak, float(travel.max()))
        area0 = np.linalg.norm(a[3],axis=1)
        area1 = np.linalg.norm(b[3],axis=1)
        valid = area0>1.e-5
        loss += (valid & (area1<area0*.01)).sum()
        rotated += (valid & (np.sum(a[3]*b[3],axis=1)<0.)).sum()
        faces += valid.sum()
    print(f"P35M: {moved} vertices moved >0.1 mm, peak {peak:.3f} mm. {faces} faces, "
          f"{loss} below 1% area, {rotated} rotated >90 degrees. Other 14 parts and hubs identical.")
    for root in roots:
        gap, count = post_gap(root/"torp_1.p35")
        print(f"{root.parent.name}: {count} clipped triangles behind face, min gap {gap:.3f} mm")
        if (root.parent.name == "before") != (gap < 0):
            raise ValueError("unexpected triangle clearance")
    if not moved or loss or rotated:
        raise ValueError("check local deformation")


def main(root):
    old, new = (load(root,name) for name in ("before","after"))
    if len(old)!=136 or old.keys()!=new.keys():
        raise ValueError("unmatched trials")
    contact = [key for key in old if key[3] in ("still","slow","back","fast")]
    for key, r in new.items():
        if r["pitch_36"]!=old[key]["pitch_36"] or r["mask_36"]!=old[key]["mask_36"]:
            raise ValueError("second hinge impulse")
        if key in contact:
            if int(r["inside"]) or not float(r["fold_mm"]):
                raise ValueError(f"unresolved contact {key}")
        elif key[3] not in ("jump","remove") and (r["inside"]!=old[key]["inside"] or
                r["gap_mm"]!=old[key]["gap_mm"] or float(r["fold_mm"])):
            raise ValueError(f"unwanted interaction {key}")
    print(f"{len(old)} paired runs, {len(contact)} sustained, {len(old)-len(contact)} controls")
    for label, rows in (("before",old),("after",new)):
        runs = [rows[k] for k in contact]
        gaps = [float(r["gap_mm"]) for r in runs if r["gap_mm"]]
        avg = [float(r["step_us"]) for r in runs]
        print(f"{label}: {sum(int(r['inside'])>0 for r in runs)} with vertices behind the post, "
              f"min signed gap {min(gaps):.3f} mm over {len(gaps)} valid projections. "
              f"Median of 12-step means {statistics.median(avg):.2f} us, "
              f"max {max(int(r['most_in_step']) for r in runs)} follow-up traces/step.")
    compare_mesh(root)


if __name__=="__main__":
    main(Path(sys.argv[1]))
