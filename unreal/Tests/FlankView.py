"""Exact area of the undeformed Niva 21214 door skin below a flat road.
Inputs: original stock 17 directory (K10/K11 P35M), RoofSlide body telemetry.
For per-tick comparisons add --mirrors DIR --poses CSV. Otherwise only clipped
areas of the original door, foot and mirror parts are listed. CSV or CSV.gz.
gap_cm is signed after motion. A positive value is clearance, a negative one
is penetration. Void has no reference plane, so its gap is left blank.
All input vertices in UE centimetres. Poses in UE metres. This is a rigid geometry
diagnostic, not a collision simulation. Area is the sum of submerged triangle
portions, not their shadow or a contact-patch area. No panel deformation here.
"""
import argparse
import csv
import gzip
from pathlib import Path
import struct

import numpy as np


def sections(path):
    data = path.read_bytes()
    magic, version, count = struct.unpack_from("<III", data)
    if magic != 0x4D353350 or version != 1:
        raise ValueError(f"{path} is not P35M v1")
    offset = 12
    for _ in range(count):
        material, vertices, indices = struct.unpack_from("<III", data, offset)
        offset += 12
        xyz = np.frombuffer(data, "<f4", vertices*9, offset).reshape(-1, 9)[:, :3].astype(float)
        rgb = np.frombuffer(data, "u1", vertices*36, offset).reshape(-1, 36)[:, 32:35]
        offset += 36*vertices
        faces = np.frombuffer(data, "<u4", indices, offset).reshape(-1, 3)
        offset += 4*indices
        yield material, xyz, rgb, faces
    if offset != len(data):
        raise ValueError("trailing mesh data")


def components(vertices, faces):
    # Join duplicated seam positions to 0.01 mm. Do not depend on triangle order.
    _, indices = np.unique(np.rint(vertices*1000).astype(int), axis=0, return_inverse=True)
    ids = indices.ravel()[faces]
    root = np.arange(ids.max()+1)
    while True:
        block = root[ids]
        before = root.copy()
        np.minimum.at(root, block, block.min(axis=1)[:, None])
        root = root[root]
        if np.array_equal(before, root):
            break
    keys = root[ids[:, 0]]
    for label in np.unique(keys):
        yield keys == label


def pieces(path):
    # P35Niva.h DoorMirror(). Foot grid and four edges, two rods, turned
    # shell with a 14x14 chrome insert. Other components stay in "door".
    parts = {name: [] for name in ("housing", "glass", "pivot", "arm", "foot", "door")}
    for material, xyz, rgb, faces in sections(path):
        if material != 1:
            parts["door"].append(xyz[faces])
            continue
        for same in components(xyz, faces):
            subset = faces[same]
            mesh = xyz[subset]
            if mesh[:, :, 0].min() < 40. or mesh[:, :, 2].min() < 108.:
                parts["door"].append(mesh)
                continue
            if len(mesh) == 1792:
                glass = np.all(rgb[subset] == [180, 187, 194], axis=(1, 2))
                parts["glass"].append(mesh[glass])
                parts["housing"].append(mesh[~glass])
            else:
                name = {32: "pivot", 64: "arm", 184: "foot"}[len(mesh)]
                parts[name].append(mesh)
    groups = {name: np.concatenate(surfaces) for name, surfaces in parts.items()}
    expected = dict(housing=1400, glass=392, pivot=32, arm=64, foot=184)
    for name, count in expected.items():
        if len(groups[name]) != count:
            raise ValueError(f"check DoorMirror topology in {path} for {name}")
    return groups


def pose(row):
    x, y, z, w = (float(row["q"+i]) for i in "xyzw")
    if not abs(x*x+y*y+z*z+w*w-1.) <= 1.e-8:
        raise ValueError("invalid rotation")
    basis = np.array([
        [1-2*(y*y+z*z), 2*(x*y-w*z), 2*(x*z+w*y)],
        [2*(x*y+w*z), 1-2*(x*x+z*z), 2*(y*z-w*x)],
        [2*(x*z-w*y), 2*(y*z+w*x), 1-2*(x*x+y*y)]])
    origin = np.array([float(row["body_"+i]) for i in "xyz"])*100.
    return basis, origin


def clipped(tri, height):
    # Intersect triangles with z<0. For two low vertices subtract the dry
    # corner. Return the exact surface area and first moment in local space.
    inside = height.min(axis=1) < 0.
    tri, height = tri[inside], height[inside]
    ordered = np.argsort(height, axis=1)
    a, b, c = np.take_along_axis(tri, ordered[:, :, None], axis=1).transpose(1, 0, 2)
    _, middle, high = np.sort(height, axis=1).T
    area = .5*np.linalg.norm(np.cross(b-a, c-a), axis=1)
    moment = area[:, None]*(a+b+c)/3.
    # Swap the highest and lowest vertex for the complementary case.
    for complement, select in ((False, middle >= 0.), (True, (middle < 0.) & (high >= 0.))):
        if not select.any():
            continue
        h = np.sort(height[select], axis=1)
        p, q, r = a[select], b[select], c[select]
        if complement:
            p, r = r, p
            h = h[:, ::-1]
        u = h[:, 0]/(h[:, 0]-h[:, 1])
        v = h[:, 0]/(h[:, 0]-h[:, 2])
        corner = area[select]*u*v
        center = p+((q-p)*u[:, None]+(r-p)*v[:, None])/3.
        if complement:
            area[select] -= corner
            moment[select] -= corner[:, None]*center
        else:
            area[select] = corner
            moment[select] = corner[:, None]*center
    return int(inside.sum()), float(area.sum()), moment.sum(axis=0)


def inspect(groups, basis, origin):
    hits = {}
    for name, tri in groups.items():
        heights = (tri.reshape(-1, 3) @ basis[2] + origin[2]).reshape(-1, 3)
        depth = -float(heights.min())
        if depth > 1.e-8:
            local = tri.reshape(-1, 3)[heights.argmin()]
            count, area, moment = clipped(tri, heights)
            if area > 1.e-12:
                hits[name] = depth, local, count, area, moment
    for name, members in (("cup", ("housing", "glass")), ("mount", ("pivot", "arm", "foot")),
                          ("mirror", ("cup", "mount"))):
        selection = [hits[key] for key in members if key in hits]
        if selection:
            depth, local, *_ = max(selection, key=lambda r: r[0])
            hits[name] = depth, local, sum(r[2] for r in selection), sum(r[3] for r in selection), sum(r[4] for r in selection)
    for name, (depth, local, count, area, moment) in hits.items():
        world = (origin+basis @ local)/100.
        centroid = (origin+basis @ (moment/area))/100.
        yield name, (depth, area, count, *local, *world, *centroid)


def checks():
    # Nominal area 0.5 cm². Horizontal clipping cuts at the edge midpoints.
    tri = np.array([[[0., 0., 0.], [1., 0., 0.], [0., 1., 0.]]])
    for heights, area, xy in (([-1., 1., 1.], .125, 1/6), ([1., -1., -1.], .375, 7/18),
                               ([-1., -1., -1.], .5, 1/3)):
        _, a, m = clipped(tri, np.array([heights]))
        if not np.isclose(a, area) or not np.allclose(m/a, (xy, xy, 0.)):
            raise ValueError("clipper calibration")


def stream(path, mode="rt"):
    return (gzip.open if path.suffix == ".gz" else open)(path, mode, newline="", encoding="utf-8")


KEY = "trial,side,hz,tick,door"
FIELDS = ("depth_cm,area_cm2,triangles,local_x_cm,local_y_cm,local_z_cm,"
          "world_x_m,world_y_m,world_z_m,centroid_x_m,centroid_y_m,centroid_z_m")
CLEAR = (0., 0., 0) + ("",)*9


def fmt(data):
    return [f"{x:.10g}" if x != "" else "" for x in data]


def baseline(path, doors, export):
    seen, stats = {}, {}
    if export:
        export.writerow((KEY+",part,"+FIELDS).split(","))
    with stream(path) as source:
        for row in csv.DictReader(source):
            trial, side = row["trial"], int(row["side"])
            hz, tick = int(row["hz"]), int(row["tick"])
            key = trial, side, tick
            state = tuple(row[k] for k in ("ground", "body_x", "body_y", "body_z", "qx", "qy", "qz", "qw"))
            if key not in seen:
                records = {}
                if row["ground"] != "void":
                    for k, groups in doors.items():
                        for name, data in inspect(groups, *pose(row)):
                            stats.setdefault((trial, side, k, name), []).append((tick, data))
                            records[k, name] = data
                seen[key] = state, records, set()
            previous, records, rates = seen[key]
            if state != previous or hz in rates:
                raise ValueError(("frame rate dependence or duplicate", key, hz))
            rates.add(hz)
            if export:
                for (k, name), data in records.items():
                    export.writerow([trial, side, hz, tick, k, name, *fmt(data)])
    print("poses", len(seen), "samples", sum(len(r[2]) for r in seen.values()))
    for key, events in sorted(stats.items()):
        if not export and key[-1] != "mirror":
            continue
        report("before", key, events)
    return seen


def report(label, key, events):
    if not events:
        print(label, *key, 0, "clipped")
        return
    depth = max(events, key=lambda t: t[1][0])
    area = max(events, key=lambda t: t[1][1])
    print(label, *key, len(events), min(t for t, _ in events), max(t for t, _ in events),
          "max_cm", round(depth[1][0], 5), "@", depth[0],
          "max_cm2", round(area[1][1], 5), "@", area[0])


def frame(row):
    # UE local axes are +X forward, +Y right, +Z up.
    basis = np.array([[float(row[axis+i]) for axis in "fru"] for i in "xyz"])
    origin = np.array([float(row[i]) for i in "xyz"])*100.
    if (not np.isfinite(origin).all() or not np.isfinite(basis).all()
            or np.max(np.abs(basis.T @ basis-np.eye(3))) > 1.e-5 or np.linalg.det(basis) < 0.):
        raise ValueError(("invalid mirror transform", row))
    return basis, origin


def compare(args, before, export):
    meshes = {}
    for door, suffix in ((10, "l"), (11, "r")):
        file = args.mirrors/f"niva_mirror_{suffix}.p35"
        tri = np.concatenate([xyz[faces] for _, xyz, _, faces in sections(file) if len(faces)])
        if not np.isfinite(tri).all() or (tri[:, :, 1]*(-1 if door == 10 else 1)).min() <= 0:
            raise ValueError(("invalid or swapped mesh", file))
        meshes[door] = tri, np.unique(tri.reshape(-1, 3), axis=0)
        print("moving", door, len(tri), "triangles")
    export.writerow((KEY+",mode,angle,ground,before_depth_cm,before_area_cm2,gap_cm,"+FIELDS).split(","))
    cache, stats, runs, changes, rest = {}, {}, set(), [], []
    with stream(args.poses) as source:
        for row in csv.DictReader(source):
            trial, side = row["trial"], int(row["side"])
            hz, tick, door = (int(row[k]) for k in ("hz", "tick", "door"))
            key = trial, side, tick
            state, records, rates = before[key]
            if hz not in rates or door not in meshes:
                raise ValueError(("unmatched pose", key, hz, door))
            runs.add((trial, side, hz))
            current = tuple(v for k, v in row.items() if k != "hz")
            if (key, door) not in cache or current != cache[key, door][0]:
                basis, origin = frame(row)
                tri, vertices = meshes[door]
                data, gap = CLEAR, ""
                if state[0] != "void":
                    gap = float((vertices @ basis[2]).min() + origin[2])
                    if gap < -1.e-8:
                        data = dict(inspect({"unit": tri}, basis, origin))["unit"]
                if (key, door) in cache:
                    changes.append((key, door, hz))
                else:
                    cache[key, door] = current, (gap, data), set()
            else:
                gap, data = cache[key, door][1]
            rates = cache[key, door][2]
            if hz in rates:
                raise ValueError(("duplicate mirror pose", key, door, hz))
            rates.add(hz)
            if data[0]:
                stats.setdefault((trial, side, door, hz), []).append((tick, data))
            if row["mode"] == "3" and gap != "":
                rest.append((gap, key, door, hz))
            old = records.get((door, "mirror"), CLEAR)
            export.writerow([trial, side, hz, tick, door, row["mode"], row["angle"], state[0],
                             *fmt((*old[:2], gap, *data))])
    if not cache:
        raise ValueError("no mirror poses")
    for key, (_, _, rates) in before.items():
        for hz in rates:
            if (*key[:2], hz) in runs:
                for door in meshes:
                    if (key, door) not in cache or hz not in cache[key, door][2]:
                        raise ValueError(("missing mirror pose", key, door, hz))
    print("mirror poses", len(cache), "samples", sum(len(r[2]) for r in cache.values()))
    for key, events in sorted(stats.items()):
        report("after", key, events)
    worst = max(((d[0], key, tick) for key, events in stats.items() for tick, d in events), default=(0.,))
    print("max_depth_cm", *worst, "rate dependent poses", len(changes))
    if args.max_depth_cm is not None and worst[0] > args.max_depth_cm:
        raise ValueError(("excess penetration (cm)", worst))
    if rest:
        print("resting samples", len(rest), "max_gap_cm", *max(rest))
    if args.max_rest_gap_cm is not None and (not rest or max(rest)[0] > args.max_rest_gap_cm):
        raise ValueError("no road rest or excessive resting clearance")
    if changes:
        raise ValueError(("frame rate changed mirror pose", changes[0]))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("panels", type=Path)
    parser.add_argument("telemetry", type=Path)
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--poses", type=Path, help="both doors at every tick in each included run")
    parser.add_argument("--mirrors", type=Path, help="directory with moving niva_mirror_l/r.p35")
    parser.add_argument("--max-depth-cm", type=float, help="assert maximum penetration after movement")
    parser.add_argument("--max-rest-gap-cm", type=float, help="require sleeping on the road within this distance")
    args = parser.parse_args()
    limits = [v for v in (args.max_depth_cm, args.max_rest_gap_cm) if v is not None]
    if any(not np.isfinite(v) or v < 0 for v in limits):
        parser.error("distance limits must be finite and nonnegative")
    if bool(args.poses) != bool(args.mirrors) or (limits and not args.poses):
        parser.error("comparison needs --poses and --mirrors")
    inputs = [args.telemetry, args.poses]
    inputs.extend(args.panels/f"klassik_{k}.p35" for k in (10, 11))
    if args.mirrors:
        inputs.extend(args.mirrors/f"niva_mirror_{i}.p35" for i in ("l", "r"))
    if args.out.resolve() in {p.resolve() for p in inputs if p is not None}:
        parser.error("output cannot overwrite input")
    checks()
    doors = {k: pieces(args.panels/f"klassik_{k}.p35") for k in (10, 11)}
    for k, groups in doors.items():
        print(k, {name: len(tri) for name, tri in groups.items()})
    with stream(args.out, "wt") as target:
        export = csv.writer(target)
        before = baseline(args.telemetry, doors, None if args.poses else export)
        if args.poses:
            compare(args, before, export)


if __name__ == "__main__":
    main()
