"""Exact intersections, world XY in metres, zero-based P35M triangles.
After FenceBranches.py with the same --out and --near. No UE visibility check.
Map © OpenStreetMap contributors, ODbL 1.0.
"""
from pathlib import Path
import csv,json
import numpy as np
from FenceBranches import positions, configure, WORLD
from FenceProfile import section
from NorthPlants import parts,check,write
from TreeRoofs import matrix
from SpruceCollar import contacts,mix


def events(wood,fence):
    lower,upper = wood.min(1),wood.max(1)
    lo,hi = fence.min(1),fence.max(1)
    near = np.flatnonzero(((upper>=lo.min(0))&(lower<=hi.max(0))).all(1))
    if not len(near):
        return
    active = np.flatnonzero(((hi>=lower[near].min(0))&(lo<=upper[near].max(0))).all(1))
    for n in range(0,len(active),160):
        chosen = active[n:n+160]
        left,right,u,w = contacts(wood[near],fence[chosen])
        if not len(left):
            continue
        a,b = near[left],chosen[right]
        pts = mix(wood[a],u)
        check(abs(pts-mix(fence[b],w)).max()<1.e-6,'two-sided witness mismatch')
        yield from zip(a,b,pts)


def main():
    opt = configure()
    _,_,trees,ids,old = positions()
    base = Path('Saved/Fences')
    origin = np.array(json.loads(WORLD.read_bytes())['tiles'][34]['center'])*.01
    v,c,f = section(base/'After/detail_34.p35')
    fence = v[f,:3]*.01+origin
    scales = c[f[:,0],3]
    # Identify the nearest old centre line rather than indexing a fixed number
    # of triangles per sheet. Shared post triangles can be near either end.
    start,_,_ = section(base/'Before/detail_34.p35')
    a,b = (start[:,:2].reshape(-1,4,2)[:,:2]*.01+origin[:2]).transpose(1,0,2)
    d = b-a
    with (opt.out/'BranchMoves.csv').open(encoding='utf-8') as fp:
        moves = {(int(r['tile']),r['name'],int(r['instance'])):np.array(
            [float(r['new_'+s+'_cm']) for s in 'xyz'])*.01 for r in csv.DictReader(fp)}
    result,summary = [],[]
    for i in ids:
        tree = trees[i]
        if tree[0]!=34: continue  # No wood hits on panel 15, see NeedleWitness.py.
        for lod in ('Near','Mid','Far'):
            mi,vertices,faces = next(iter(parts(opt.near.parent/lod/(tree[1]+'.p35'))))
            check(mi==61,'wood slot')
            local = vertices[faces]@matrix(tree)
            start_idx = len(result)
            hits = list(events(local+old[i],fence))
            check(not list(events(local+moves[tree[:3]],fence)),'remaining branch crossings')
            for left,right,q in hits:
                weight = np.clip(((q[:2]-a)*d).sum(1)/(d*d).sum(1),0.,1.)
                panel = np.linalg.norm(q[:2]-a-weight[:,None]*d,axis=1).argmin()
                result.append([*tree[:3],lod,left,right,scales[right],panel,*q])
            subset=result[start_idx:]
            if subset:
                points = np.array([p[-3:] for p in subset])
                panels = ' '.join(str(p) for p in sorted(set(t[-4] for t in subset)))
                print(*tree[:3],lod,len(subset),'panels',panels,'mean',np.round(points.mean(0),4))
                summary.append([*tree[:3],lod,panels,len(subset),0,*points.mean(0),points[:,2].min(),points[:,2].max()])
    check(len(summary)==4,'review changed wood contacts')
    write(opt.out/'BranchHits.csv','tile name instance lod mi61_face mi79_face alpha closest_panel x_m y_m z_m',result)
    write(opt.out/'BranchCenters.csv','tile name instance lod panels prior_hits after_hits x_m y_m z_m '
          'low_m high_m',summary)


if __name__=='__main__':
    main()
