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


def tread_mask(vertices, faces, ids):
    """Identify complete Trail lugs without grabbing sidewall, cord or tread channels."""
    selected = ((np.hypot(vertices[:, 0], vertices[:, 2]) > 26.01) &
                (np.abs(vertices[:, 1]) < 8.45) & (vertices[:, 6] > -12.95))
    # The WPO is computed per vertex in UE. Our compact replay merges coincident
    # positions, so their membership must also agree at UV and normal splits.
    mask = np.zeros(ids.max()+1, dtype=bool)
    mask[ids[selected]] = True
    chosen = selected[faces]
    if not chosen.any() or not np.array_equal(mask[ids], selected) or np.any(chosen.any(1) != chosen.all(1)):
        raise ValueError("Incomplete lug or shared vertex has two contact modes")
    return mask


def compression(points, normal, height, drop, flange, weight, tear, *, rest, trail_side):
    """Deform the seated surface along the road normal in radial space."""
    travel = 28.48-drop-flange
    if not (18.<flange<20. and weight>0. and tear>.9 and travel>.3 and drop>0.):
        return points
    n = normal[[0,2]]
    scale = max(.5, np.linalg.norm(n))
    travel_to_ground = height/scale-flange
    extra = np.clip(travel-travel_to_ground,0.,.4)
    strength = smooth(.05,.25,weight)*smooth(.9,1.,tear)*smooth(0.,.06,drop)
    down = -n/scale
    free = points[:,[0,2]]@down-flange-.3
    fraction = np.clip(free/(travel-.3),0.,1.)
    result = points.copy()
    seated = .75*extra*fraction
    radius = np.hypot(rest[:,0],rest[:,2])
    release = .20*smooth(.30,.60,radius-flange)
    room = free+release
    lower, taper = np.clip(room/(travel-.3+release),0.,1.), 1.
    if trail_side:
        camber = np.clip(-points[:,1]*normal[1]/scale,0.,.3)
        lower = np.clip((room+.5*camber*np.clip(room/.35,0.,1.))/(travel-.3+release),0.,1.)
        lip = (rest[:,1]*trail_side>0.)*smooth(.2,.4,10.23*abs(normal[1]))
        taper -= .15*lip*smooth(7.,8.3,abs(rest[:,1]))*smooth(21.55,25.55,rest[:,[0,2]]@down)
    bottomed = min(.75*extra,.45*(travel-.3))*lower**(1.5 if trail_side else 1.25)*taper
    rise = bottomed+smooth(.9,2.9,travel)*(seated-bottomed)
    y = points[:,1]
    bank = smooth(.85,1.25,-10.23*normal[1]*np.sign(y))
    overlap = -(height+points@normal)-scale*strength*rise
    guard = smooth(.30,.60,radius-flange)*smooth(6.,9.,abs(y))
    lift = .22*np.clip(overlap,0.,.45)*smooth(0.,.15,overlap)
    rise += lift*(1.-smooth(.9,2.9,travel))*bank*guard/scale
    result[:,[0,2]] += (strength/scale)*rise[:,None]*n
    return result


def seated(p, q, normal, height, drop, flange, side, weight, *, lugs=None, first_down=None, heel=False, free_lugs=True, samara=False, tear=0., compressed=True):
    """CPU equivalent of RoadContact.Seat after the casing deformation."""
    def finish(points):
        if not heel or not compressed:
            return points
        return compression(points,normal,height,drop,flange,weight,tear,rest=p,
                           trail_side=side if lugs is not None else 0.)

    radial = np.linalg.norm(normal[[0, 2]])
    depth = (28.48-drop)*radial+10.23*abs(normal[1])-height
    # The casing push precedes the plane projection. Apply only the
    # difference here so the same unloaded q can be used at several weights.
    stamp = 0.
    flat_support = 1.-smooth(.4,.65,10.23*abs(normal[1]))
    if heel and weight > 0. and tear > 0. and drop > 0.:
        first = -normal[[0,2]]/radial if first_down is None else first_down
        wall = abs(p[:,1])
        parted = smooth(.65,1.,tear)
        support = 1.-parted
        if lugs is None:
            mask = np.ones(len(wall),bool) if tear < 1. else wall > 7.
            split = parted if samara and 18.<flange<20. else 0.
            high_side = normal[1]*p[mask,1] > 0.
            bank = smooth(.3,.4,10.23*abs(normal[1]))
            support += parted*np.maximum(flat_support*(1.+bank*split),high_side*split)
        else:
            stamp = smooth(8.24,8.68,wall)*smooth(.9,1.,tear)*flat_support
            mask = (wall > 7.) & ~lugs
            support += .25*parted*(p[mask,1]*side > 0.)*smooth(.2,.4,10.23*abs(normal[1]))
        bottom = p[mask][:,[0,2]]@first
        radius = np.hypot(p[mask,0],p[mask,2])
        band = smooth(7.,8.3,wall[mask])
        gap = bottom-28.48+drop+.0005*band*np.maximum(0.,27.25-bottom)
        rise = np.maximum(0.,radius-bottom)
        free = smooth(.4,1.4,radius-flange)*rise/(rise+.5)
        width = max(.0001,min(3.5,.9*drop))
        # Independent piecewise quadratics on the lower and upper end.
        ramp = 25.55-bottom
        bevel = np.where(ramp < .35, np.maximum(0.,ramp+.35)**2/1.4,
                         np.where(ramp > 3.65, 4.-np.maximum(0.,4.35-ramp)**2/1.4,ramp))
        # offset() includes the free road-tyre fold. Blend from that
        # profile at contact instead of counting the same lift twice.
        free_wall = parted if samara and 18.<flange<20. else 0.
        gap += .006*free_wall*band*bevel
        corrected = gap+.006*(support-free_wall)*smooth(0.,.25,weight)*band*bevel
        if lugs is None and tear < 1.:
            extra = max(0.,28.48-drop-height/max(.5,radial))
            limit = max(0.,min(.50,28.48-drop-flange-.44))
            gain = smooth(.05,.25,weight)*smooth(0.,.06,drop)*(1.-parted)
            ease = max(0.,1.-abs(extra-limit)/.05)
            corrected += gain*max(0.,min(extra,limit)-.0125*ease*ease)*smooth(0.,.05,extra)*smooth(0.,.08,limit)
        def push(d):
            rolling = .125*width*free*(.5+.5*smooth(1.5,6.,wall[mask]))*np.maximum(0.,1.-abs(d)/width)**4
            slope = .002*(1.-parted)*smooth(0.,3.,rise)*np.maximum(0.,28.48-bottom)*smooth(0.,2.,d)
            return np.maximum(0.,d)+rolling+slope
        delta = push(corrected)-push(gap)
        if lugs is not None:
            w = min(.65,width)
            slope = stamp[mask]*smooth(22.,24.,radius)*smooth(0.,.25,weight)
            delta += .125*w*(1.-free)*np.maximum(0.,1.-abs(corrected)/w)**4*slope
        q = q.copy()
        q[np.ix_(mask,[0,2])] -= delta[:,None]*first
        if samara and tear == 1.:
            # Loaded lower shoulder, unloaded grooves on the high side.
            radius = np.hypot(p[:,0],p[:,2])
            band = (radius>27.5)&(wall<7.25)
            y = p[band,1]
            bottom = p[band][:,[0,2]]@first
            gap = bottom-28.48+drop+.0005*smooth(7.,8.3,abs(y))*np.maximum(0.,27.25-bottom)
            bulge = np.sign(y)*min(1.28,.31*drop)*smooth(24.98-drop,28.48-drop,bottom)*smooth(4.,8.3,abs(y))
            clearance = height+normal[1]*(y+bulge)-(28.48-drop)*radial
            gain = smooth(0.,.03,weight)*np.maximum(1.-smooth(0.,.4,depth),smooth(.4,.8,clearance))
            taper = .001*gain*smooth(0.,2.4,radius[band]-bottom)*np.maximum(0.,28.48-bottom)*smooth(0.,2.,gap)
            q[np.ix_(band,[0,2])] -= taper[:,None]*first
    result = q.copy()
    if free_lugs and lugs is not None and (weight <= 0. or depth < .2):
        first = -normal[[0, 2]]/radial if first_down is None else first_down
        support = smooth(25.48-drop,28.48-drop,q[lugs][:, [0, 2]]@first)
        bottom = p[lugs][:, [0, 2]]@first
        rise = np.hypot(p[lugs,0],p[lugs,2])-bottom
        taper = .00375*smooth(0.,3.,drop)*smooth(0.,.4,rise)*np.maximum(0.,28.48-bottom)
        relief = taper*support*(1.-smooth(0.,.2,depth if weight>0. else 0.))
        result[np.ix_(lugs,[0,2])] -= relief[:,None]*first
    if weight <= 0. or radial <= .5 or not (0. if heel and lugs is not None else .4) < depth < 2.1:
        return finish(result)
    down = -normal[[0, 2]]/radial
    penetration = -height-q@normal
    reach = 4.3-.9*smooth(.95, .98, radial)
    wall = smooth(.15, reach, np.hypot(q[:, 0], q[:, 2])-flange)
    width = (.5+.03*smooth(1., 1.15, radial))*wall
    if lugs is not None:
        width = (1.30-1.15*smooth(0., .40, normal[1]*p[:, 1]))*wall
    ramp = np.maximum(0., 1.-abs(penetration)/np.maximum(.00001, width))
    load = np.maximum(0., penetration)+.25*width*ramp*ramp
    shoulder = smooth(.65, 1., -normal[1]*p[:, 1]) if heel and lugs is None else 0.
    shoulder += .28*stamp
    relief = (.01+.004*shoulder)*wall*np.maximum(0., 28.48-p[:, [0, 2]]@down)
    residual = .395 if lugs is not None else .397
    lift = load/depth*(depth-residual+relief)/radial
    spare = np.maximum(0., np.hypot(p[:, 0], p[:, 2])-flange-.225)
    lift -= smooth(5., 7., side*p[:, 1])*np.maximum(0., lift-spare)
    if lugs is not None:
        first = down if first_down is None else first_down
        y = p[lugs, 1]
        outer = abs(y) > 4.
        edge = np.where(y*normal[1] > 0., np.where(outer, 4., 0.), np.where(outer, 9.70, 3.65))
        floor = 28.48-drop
        row_depth = floor*radial-height-np.sign(y)*edge*normal[1]
        relief = .008*np.maximum(0., 28.48-p[lugs][:, [0, 2]]@first)
        support = smooth(floor-3., floor, q[lugs][:, [0, 2]]@first)
        lift[lugs] = (np.maximum(0., row_depth-.39)+relief)*support/radial
    gain = weight*smooth(.4, .58, depth)*(1.-smooth(1.6, 2.1, depth))
    lift *= gain
    if heel and lugs is not None:
        ramp_in = .5*weight*smooth(0.,.2,depth)*(1.-smooth(.4,.58,depth))
        lift[lugs] += relief*ramp_in*support/radial
    result[:, [0, 2]] -= lift[:, None]*down
    return finish(result)


def run(root, rows, model, side, *, dense=False, angle=0., tear=1.):
    name = f"stock_{PROFILES[model]}_tyre_{'r' if side > 0 else 'l'}"
    vertices, faces = mesh(root/(name+".p35"))
    p, indices = np.unique(vertices[:, :3], axis=0, return_inverse=True)
    f = indices.reshape(-1)[faces]
    used = np.unique(f)
    ref = normals(p, f)
    valid = np.linalg.norm(ref, axis=1) > 1.e-6
    # ID 17 alone is fitted with the MT option in this fixture.
    lugs = tread_mask(vertices, faces, indices.reshape(-1)) if model == 17 else None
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
        q = p+offset(p, row["drop"], tear, angle, side, row["flange"], down, True, side, 0., np.pi,road_tread=lugs is None)
        v = seated(p, q, normal, height, row["drop"], row["flange"], side, 1., lugs=lugs)
        if not np.isfinite(v).all():
            raise ValueError(f"Invalid displacement at {row}")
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
    result = [model, name, count, 1, low, new, local, added, movement]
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
            folded = dense and max(rec[9:]) > {16:70, 17:0}[model]
            contact = rec[3] and not rec[4] < -4. <= rec[5] <= -3.
            if folded or contact or not rec[2] or rec[6] or rec[7] or rec[8] > 120.:
                bad.append(rec)
    if bad:
        raise ValueError(bad)


if __name__ == "__main__":
    main()
