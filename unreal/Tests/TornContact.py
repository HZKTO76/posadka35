"""Replay extracted car poses on the actual P35M cuts. No UE runtime required.

From unreal/ use Tests/check_torn_contact.sh. Positions and offsets in cm, results in mm.
The .inl fixture uses a full cut at angle 0 and a fully unseated bead.
"""
import argparse
import csv
from pathlib import Path
import sys

import numpy as np
from TyreSurface import mesh, offset, smooth
from TyreFootprint import normals

PROFILES = {0:"alloy", 1:"steel", 3:"samara", 5:"lanos", 9:"steel", 16:"vaz2112",
            17:"niva_trail", 20:"m150", 22:"tico", 23:"lanos"}


def seated(p, q, normal, height, drop, flange, side, weight):
    """CPU equivalent of RoadContact.Seat after the casing deformation."""
    radial = np.linalg.norm(normal[[0, 2]])
    depth = (28.48-drop)*radial+10.23*abs(normal[1])-height
    if weight <= 0. or radial <= .5 or not .4 < depth < 2.1:
        return q
    down = -normal[[0, 2]]/radial
    penetration = -height-q@normal
    reach = 4.3-.9*smooth(.95, .98, radial)
    wall = smooth(.15, reach, np.hypot(q[:, 0], q[:, 2])-flange)
    width = (.5+.03*smooth(1., 1.15, radial))*wall
    ramp = np.maximum(0., 1.-abs(penetration)/np.maximum(.00001, width))
    load = np.maximum(0., penetration)+.25*width*ramp*ramp
    relief = .01*wall*np.maximum(0., 28.48-p[:, [0, 2]]@down)
    lift = load/depth*(depth-.397+relief)/radial
    spare = np.maximum(0., np.hypot(p[:, 0], p[:, 2])-flange-.225)
    lift -= smooth(5., 7., side*p[:, 1])*np.maximum(0., lift-spare)
    gain = weight*smooth(.4, .58, depth)*(1.-smooth(1.6, 2.1, depth))
    result = q.copy()
    result[:, [0, 2]] -= lift[:, None]*gain*down
    return result


def run(root, rows, model, side, *, dense=False):
    name = f"stock_{PROFILES[model]}_tyre_{'r' if side > 0 else 'l'}"
    vertices, faces = mesh(root/(name+".p35"))
    p, indices = np.unique(vertices[:, :3], axis=0, return_inverse=True)
    f = indices.reshape(-1)[faces]
    used = np.unique(f)
    ref = normals(p, f)
    valid = np.linalg.norm(ref, axis=1) > 1.e-6
    active = model != 17  # In this fixture only 17 has the expedition tyres.
    channel = None
    if dense and model == 17:
        channel = np.all(vertices[faces, 6] == -13., axis=1)
        if not channel.any():
            raise ValueError("Expedition channel missing")
    count = added = local = world_turns = local_turns = 0
    low = new = movement = 0.
    for row in rows:
        if row["id"] != model or row["side"] != side:
            continue
        scale, width = row["scale"], row["width"]
        dims = np.array([scale, width, scale])
        normal = dims*np.array([row["nx"], row["axis"], row["nz"]])
        height = row["height"]
        down = -normal[[0, 2]]/np.linalg.norm(normal[[0, 2]])
        q = p+offset(p, row["drop"], 1., 0., side, row["flange"], down, True, side, 0., np.pi)
        v = seated(p, q, normal, height, row["drop"], row["flange"], side, float(active))
        if not active and not np.array_equal(v, q):
            raise ValueError("Inactive tyre moved")
        before = normals(q, f)*ref
        after = normals(v, f)*ref
        metric = np.array([scale*width, scale**2, scale*width])**2
        world_mask = valid & (after@metric < 0.)
        local_mask = valid & (after.sum(1) < 0.)
        added += np.count_nonzero(world_mask & (before@metric >= 0.))
        local += np.count_nonzero(local_mask & (before.sum(1) >= 0.))
        if channel is not None and np.any(channel & (world_mask | local_mask)):
            raise ValueError(f"Channel folded at {row}")
        world_turns += np.count_nonzero(world_mask)
        local_turns += np.count_nonzero(local_mask)
        low = min(low, 10.*(q[used]@normal+height).min())
        new = min(new, 10.*(v[used]@normal+height).min())
        movement = max(movement, 10.*np.linalg.norm((v[used]-p[used])*dims, axis=1).max())
        count += 1
    result = [model, name, count, int(active), low, new, local, added, movement]
    if dense:
        result.extend((local_turns, world_turns))
    return result


def check_steps(rows, expected_steps):
    ticks = {}
    for row in rows:
        key = (row["side"], row["wet"], row["camber"])
        if key in ticks and row["tick"] != ticks[key]+1:
            raise ValueError(f"Skipped or duplicated step on {key}")
        ticks[key] = row["tick"]
    if len(ticks) != 12 or len(rows) != expected_steps:
        raise ValueError(f"Incomplete dense replay, expected {expected_steps} steps")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("cut", type=Path)
    parser.add_argument("poses", type=Path)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--short-wall", action="store_const", dest="model", const=16,
                      help="use all steps of ReleaseActor.py --dense 16 for the R14 regression")
    mode.add_argument("--trail", action="store_const", dest="model", const=17,
                      help="use all steps of ReleaseActor.py --dense 17 with expedition tyres")
    args = parser.parse_args()
    with args.poses.open() as source:
        rows = [{k:float(v) for k,v in row.items()} for row in csv.DictReader(source)]
    cases = {(x["id"],x["side"],x["wet"],x["camber"]) for x in rows}
    dense = args.model is not None
    models = (args.model,) if dense else tuple(PROFILES)
    expected = {(m,s,w,c) for m in models for s in (-1,1) for w in (0,1) for c in (0,10,20)}
    if dense:
        check_steps(rows, {16:4158, 17:5962}[args.model])
    if cases != expected or not all(.82 <= x["wear"] < 1. for x in rows):
        raise ValueError("Missing phases or incomplete fixture")
    table = csv.writer(sys.stdout, lineterminator="\n")
    fields = ["id","mesh","steps","active","old_min_mm","new_min_mm","added_local","added_world","max_wpo_mm"]
    if dense:
        fields.extend(("local_turns","world_turns"))
    table.writerow(fields)
    bad = []
    for model in models:
        for side in (-1, 1):
            rec = run(args.cut, rows, model, side, dense=dense)
            table.writerow(rec)
            sys.stdout.flush()
            # Count surviving reversals as well as those added by the road correction.
            # Upper bounds per side for the zero-angle regression runs.
            folded = dense and max(rec[9:]) > {16:70, 17:3100}[model]
            contact = rec[3] and not rec[4] < -4. <= rec[5] <= -3.
            if folded or contact or not rec[2] or rec[6] or rec[7] or rec[8] > 120.:
                bad.append(rec)
    if bad:
        raise ValueError(bad)


if __name__ == "__main__":
    main()
