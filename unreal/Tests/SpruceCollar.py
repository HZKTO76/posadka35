"""Measure actual MI61 dry branch junctions on the P35M export before UE.
From unreal/, after check_spruce.py on both revisions:
python3 -B Tests/SpruceCollar.py --before Saved/SpruceBark/Final --after Saved/SpruceCollar
No --before checks the current mesh alone. Model centimetres, vertex normals
before normal maps, tangents or lighting. Checks the overlap around each root,
not a watertight union. Branch tips, needle cards and coplanar contacts excluded.
"""
import argparse
import csv
from pathlib import Path

import numpy as np
from SpruceSeams import SPECIES, check, load

STEM = 15*29+1
COUNT = 7


def dot(a,b):
    return (a*b).sum(-1)


def size(a):
    return np.linalg.norm(a,axis=-1)


def unit(a):
    d = size(a)
    check(d.min()>1.e-9,'zero vector')
    return a/d[...,None]


def ray(origin,direction,tri):
    """Moller-Trumbore. Return barycentric weights and signed ray parameter."""
    a,b,c = np.moveaxis(tri,-2,0)
    e,f,r = b-a,c-a,origin-a
    p,q = np.cross(direction,f),np.cross(r,e)
    det = dot(e,p)
    det = np.where(abs(det)>1.e-11,det,np.nan)
    u,v = dot(r,p)/det,dot(direction,q)/det
    w = np.stack((1.-u-v,u,v),-1)
    return np.where((w>=-1.e-10).all(-1),dot(f,q)/det,np.nan),w


def clearance(x,stem):
    # + is outside. At dry-branch heights the stem wraps the local Z axis.
    # Use the outer crossing on each horizontal ray, including flutes and lean.
    d = x.copy()
    d[:,2] = 0.
    d[size(d)<1.e-8,0] = 1.
    t,_ = ray(x[:,None],unit(d)[:,None],stem)
    far = np.where(np.isfinite(t),t,-np.inf).max(1)
    check(np.isfinite(far).all(),'ray missed trunk')
    return -far


def contacts(a,b):
    """Proper transverse intersections of triangle pairs. Return edge hits on
    both surfaces, their triangle indices and corresponding barycentrics."""
    low,high = a.min(1),a.max(1)
    mask = ((high[:,None]>=b.min(1)) & (low[:,None]<=b.max(1))).all(2)
    i,j = np.nonzero(mask)

    def intersect(x,y):
        # Each directed edge of x goes through y at most once.
        t,w = ray(x,np.roll(x,-1,axis=1)-x,y[:,None])
        k,m = np.nonzero((t>=0.)&(t<=1.))
        alpha = t[k,m,None]
        beta = (1.-alpha)*np.eye(3)[m]+alpha*np.eye(3)[(m+1)%3]
        return k,beta,w[k,m]

    s,wa,wb = intersect(a[i],b[j])
    r,vb,va = intersect(b[j],a[i])
    idx = np.r_[s,r]
    order = np.argsort(idx)
    return (i[idx][order],j[idx][order],np.vstack((wa,va))[order],np.vstack((wb,vb))[order])


def mix(values,weights):
    return (values*weights[...,None]).sum(-2)


def seam(branch,stem,b_normal,s_normal):
    i,j,u,v = contacts(branch,stem)
    check(len(i)>=16 and len(i)%2==0,'incomplete root intersection')
    pairs = np.column_stack((i,j)).reshape(-1,2,2)
    check(np.array_equal(pairs[:,0],pairs[:,1]),'unpaired cut')
    p = mix(branch[i],u)
    check(size(p-mix(stem[j],v)).max()<1.e-6,'inconsistent intersection')
    # Both endpoints per segment must have one neighbour. A single component
    # excludes secondary islands. Check all eight sectors of the tube.
    dist = size(p[:,None]-p[None])
    np.fill_diagonal(dist,np.inf)
    check(((dist<1.e-6).sum(1)==1).all(),'open or branching joint')
    seen = set()
    k = 0
    while k//2 not in seen:
        seen.add(k//2)
        k = int(dist[k^1].argmin())
    check(k==0 and len(seen)*2==len(p),'multiple intersection loops')
    check(len(set(i//2%8))==8,'incomplete wrap')
    length = size(p[::2]-p[1::2])
    # Sample equal fractions along each actual segment. Averages and
    # percentiles use arc length so tiny triangle slivers cannot dominate.
    t = np.linspace(0.,1.,17)[None,:,None]
    def interpolate(n):
        return unit((1.-t)*n[::2,None]+t*n[1::2,None])
    angles = np.degrees(np.arccos(np.clip(dot(interpolate(mix(b_normal[i],u)),
                                             interpolate(mix(s_normal[j],v))),-1.,1.)))
    weights = np.broadcast_to(length[:,None]/16.,angles.shape).copy()
    weights[:,[0,-1]] *= .5
    return length.sum(),angles.ravel(),weights.ravel()


def stats(a,w):
    order = np.argsort(a)
    c = np.cumsum(w[order])
    q = a[order][np.searchsorted(c,c[-1]*np.array([.5,.95]))]
    return np.average(a,weights=w),*q,a.max()


def inspect(before,after,rings,model):
    (v,f),leaf = after
    if before:
        (base,old),needles = before
        check(all(x.tobytes()==y.tobytes() for x,y in zip(leaf,needles)),'needles changed')
    # In the near export, each dry branch is followed by a short side spur.
    # Exactly two spurs also had to change to clear older crown intersections.
    def split(vertices,faces,rows):
        start = STEM+np.arange(COUNT)*(rows*9+12)
        group = np.zeros(len(vertices),int)
        for k,a in enumerate(start):
            group[a:a+rows*9] = k+1
        check(np.all(group[faces]==group[faces[:,:1]]),'cross-part face')
        keep = group==0
        if model in (9,10):
            spur = start[3 if model==9 else 2]+rows*9
            keep[spur:spur+12] = False
        return (vertices[keep].tobytes(),(keep.cumsum()-1)[faces[keep[faces[:,0]]]].tobytes(),
                [np.flatnonzero(group==k+1) for k in range(COUNT)])

    bits,indices,parts = split(v,f,rings)
    if before:
        check((bits,indices)==split(base,old,3)[:2],'stem, spurs or crown changed')
    return parts


def branch_hits(idx,p,f,stem):
    # Extract all other wooden tubes by triangle, including the intentionally
    # forked spur. Disregard piercings strictly inside the trunk.
    a,b = idx[0],idx[-1]
    active = (f[:,0]>=a)&(f[:,0]<=b)
    other = (f[:,0]>=STEM)&~active
    source = p[f[active]]
    target = p[f[other]]
    overlap = ((target.max(1)>=source.min((0,1)))&(target.min(1)<=source.max((0,1)))).all(1)
    i,j,u,_ = contacts(source,target[overlap])
    if len(i)==0:
        return np.array([],int)
    point = mix(source[i],u)
    outer = clearance(point,p[stem])>=-1.e-6
    return f[other][overlap][j[outer],0]


def check_tube(v,f,idx,rings):
    width = len(idx)//rings
    h = np.arange(len(idx)).reshape(rings,width)[:-1,:-1].ravel()
    expected = (h[:,None,None]+np.array([[0,width,1],[1,width,width+1]])).reshape(-1,3)
    local = f[(f[:,0]>=idx[0])&(f[:,0]<=idx[-1])]-idx[0]
    check(np.array_equal(local,expected),'hole or winding error in tube')
    block = v[idx]
    for name in ('p','n','c'):
        check(np.array_equal(block[name][::width],block[name][width-1::width]),'unwelded tube seam')
    p,n = (block[k].astype(float) for k in ('p','n'))
    check(np.max(abs(size(n)-1.))<1.e-5,'invalid normal')
    tri = p[local]
    outward = np.cross(tri[:,2]-tri[:,0],tri[:,1]-tri[:,0])
    check((dot(outward,n[local].sum(1))>0.).all(),'flipped triangle')
    altitude = size(outward)/size(tri-np.roll(tri,1,axis=1)).max(1)
    check(altitude.min()>.04,'degenerate triangle')
    i,j,_,_ = contacts(tri,tri)
    # Omit adjacent faces, including those joined across the U wrap.
    welded = np.arange(len(idx)).reshape(-1,width)
    welded[:,-1] = welded[:,0]
    pairs = welded.ravel()[local]
    check((pairs[i,:,None]==pairs[j,None,:]).any((1,2)).all(),'self intersection')
    return idx[local],altitude.min()


def measure(data,before,rings,model):
    parts = inspect(before,data,rings,model)
    (v,f),_ = data
    p,n = v['p'].astype(float),v['n'].astype(float)
    stem = f[f[:,0]<STEM]
    root = v['uv'][:,1]==1.
    groups = (root & ~np.roll(root,1) & (np.arange(len(p))>=STEM)).cumsum()-1
    check(groups[-1]==406,'review wood grouping')
    summary,angles,weights = [],[],[]
    for k,idx in enumerate(parts):
        check((groups[idx]==2*k).all(),'unexpected snag index')
        zone,thin = check_tube(v,f,idx,rings)
        l,a,w = seam(p[zone],p[stem],n[zone],n[stem])
        # Signed horizontal ray margins at ring vertices plus 7 samples per
        # edge. Also exclude any actual contact anywhere on the boundary.
        margins = []
        for ring in (0,2):
            q = p[idx].reshape(rings,9,3)[ring]
            hit,_ = ray(q[:-1,None],np.diff(q,axis=0)[:,None],p[stem])
            check(not ((hit>=0.)&(hit<=1.)).any(),'ring crosses trunk')
            samples = np.linspace(q[:-1],q[1:],8,endpoint=False).reshape(-1,3)
            d = clearance(samples,p[stem])
            margins.append(-d.max() if ring==0 else d.min())
        check(min(margins)>.1,'ring on wrong side of bark')
        if rings==5:
            check(a.max()<40. and stats(a,w)[0]<20.,'abrupt normal transition')
        touches = set(groups[branch_hits(idx,p,f,stem)])
        check(2*k+1 in touches,'detached side spur')
        touches.discard(2*k+1)
        spur = np.flatnonzero(groups==2*k+1)
        check(len(spur)==12,'unexpected spur topology')
        check_tube(v,f,spur,2)
        fork = set(groups[branch_hits(spur,p,f,stem)])-{2*k}
        if rings==5:
            check(not touches and not fork,f'wood crossing at {model}/{k}, branch {touches}, spur {fork}')
        angles.append(a)
        weights.append(w)
        summary.append([model,k,*margins,thin,l,len(a)//17,*stats(a,w),
                        ' '.join(str(i) for i in sorted(touches)),
                        ' '.join(str(i) for i in sorted(fork))])
    return summary,np.concatenate(angles),np.concatenate(weights)


def negative(data):
    # Mutations stay in memory. A tube can remain intact and still fail if
    # the normal changes abruptly or the root no longer crosses the stem.
    (v,f),leaf = data
    idx = np.arange(STEM,STEM+45)
    for kind in ('hole','split','detached','normal','collapsed','overlap'):
        x,y = v.copy(),f.copy()
        if kind=='hole':
            y = y[y[:,0]!=STEM]
        elif kind=='split':
            x['p'][STEM+8,0] += .4
        elif kind=='detached':
            x['p'][idx] *= [1.75,1.75,1.]
        elif kind=='normal':
            x['n'][idx] *= -1.
        elif kind=='collapsed':
            x['p'][STEM+1] = x['p'][STEM]
        else:
            # Move the neighbouring tube onto the first, keeping all triangle
            # shapes, ring closure and local normals.
            x[idx+57] = x[idx]
            x['p'][idx+57,2] += 1.
        try:
            measure([(x,y),leaf],None,5,8)
        except ValueError:
            continue
        raise ValueError('mutation accepted '+kind)
    print('6 invalid in-memory variants rejected')


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--before',type=Path)
    cli.add_argument('--after',type=Path,required=True)
    cli.add_argument('--out',type=Path)
    opt = cli.parse_args()
    out = opt.out or opt.after
    out.mkdir(exist_ok=True,parents=True)
    rows = []
    for phase,path,rings in [('before',opt.before,3),('after',opt.after,5)]:
        if not path:
            continue
        angles,weights = [],[]
        for model in SPECIES:
            asset = f'nature_{model}.p35'
            data = load(path/'Near'/asset)
            ref = None
            if rings==5:
                if opt.before:
                    ref = load(opt.before/'Near'/asset)
                    for level in ('Mid','Far'):
                        check((opt.before/level/asset).read_bytes()==(path/level/asset).read_bytes(),
                              f'{level} {asset} changed')
                if model==8:
                    negative(data)
            results,a,w = measure(data,ref,rings,model)
            rows.extend([[phase,*r] for r in results])
            angles.append(a)
            weights.append(w)
            print(phase,model,'mean / median / p95 / max degrees',np.round(stats(a,w),3))
        print(phase,'all junctions',np.round(stats(np.concatenate(angles),np.concatenate(weights)),3))
    with (out/'SpruceCollar.csv').open('w',encoding='utf-8',newline='') as stream:
        writer = csv.writer(stream,lineterminator='\n')
        writer.writerow(('phase model snag root_min_depth_cm third_min_out_cm min_altitude_cm '
                         'length_cm segments mean_deg median_deg p95_deg max_deg crosses_wood '
                         'spur_crosses_wood').split())
        writer.writerows(rows)
    current = [r for r in rows if r[0]=='after']
    check(len(current)==21,'missing dry branch')
    print('21 closed junction loops, minimum sampled radial margins (cm)',
          np.min([r[3:5] for r in current],axis=0))


if __name__=='__main__':
    main()
