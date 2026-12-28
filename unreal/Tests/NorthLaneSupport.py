"""Test five wheelbases and the traffic envelope on both new lanes.
From unreal/, after check_north.py. Map data © OpenStreetMap contributors, ODbL 1.0.
"""
import argparse
import json
from pathlib import Path

import numpy as np
from scipy.spatial import cKDTree
from TrafficEndSurface import DATA, paving


def trace(folder):
    rows = np.loadtxt(folder/'Paths.csv', delimiter=',', skiprows=1)
    result = []
    for lane in (6,7):
        t = rows[rows[:,0]==lane]
        if len(t)<1400 or np.diff(t[:,1]).max()>.201 or np.diff(t[:,1]).min()<=0.:
            raise ValueError('review station spacing')
        # Body reaches the 6 m stop line. Empty start mirrors the opposite lane.
        t = t[(t[:,1]>=6.) if lane==6 else (t[:,1]<=t[-1,1]-6.)]
        cs,sn = np.cos(t[:,4]),np.sin(t[:,4])
        basis = np.stack([np.column_stack([cs,sn]),np.column_stack([-sn,cs])],axis=1)
        result.append((t[:,2:4],basis))
    return result


def surface(parts,xy):
    # Barycentric height queries. Limit work to the triangle's x interval.
    order = np.argsort(xy[:,0])
    x,y = xy[order].T
    heights = {m:np.full(len(x),-np.inf) for m in (63,75,78)}
    for m,tri in parts:
        a,b,c = tri
        u,v = b-a,c-a
        det = u[0]*v[1]-u[1]*v[0]
        if det>=-1e-8:
            continue
        lo,hi = np.searchsorted(x,[min(tri[:,0])-1e-4,max(tri[:,0])+1e-4])
        if hi==lo:
            continue
        dx,dy = x[lo:hi]-a[0],y[lo:hi]-a[1]
        r,s = (dx*v[1]-dy*v[0])/det,(dy*u[0]-dx*u[1])/det
        hit = (r>=-1e-5)&(s>=-1e-5)&(r+s<=1.00001)
        top = a[2]+r*u[2]+s*v[2]
        z = heights[m][lo:hi]
        z[hit] = np.maximum(z[hit],top[hit])
    inv = order.argsort()
    return [heights[m][inv] for m in (63,75,78)]


def separation(a,b):
    # All candidate pairs within 6 m, SAT as in PosadkaTraffic::Overlap.
    p,u = a
    q,v = b
    near = cKDTree(p).sparse_distance_matrix(cKDTree(q),6.,output_type='coo_matrix')
    i,j = near.row,near.col
    axes = np.concatenate([u[i],v[j]],axis=1)
    def radius(basis):
        return np.abs(axes@basis.transpose(0,2,1)) @ [2.34,.95]
    gap = np.abs(np.einsum('pij,pj->pi',axes,q[j]-p[i]))-radius(u[i])-radius(v[j])
    best = gap.max(axis=1).min()
    print(f'SAT pairs {len(i)}, minimum separating projection {best:.4f} m')
    if best<.2:
        raise ValueError('opposing traffic')


def check(folder,after):
    world = json.loads((DATA/'runtime/world.json').read_bytes())
    if not (after/'city_96.p35').is_file():
        raise FileNotFoundError('run check_north.py first')
    tracks = trace(folder)
    separation(*tracks)
    layers = paving(world,tracks,[after,DATA/'meshes'])
    hubs = np.vstack([np.array([w['position'][:2] for w in v['wheels']])*.01
                      for v in world['vehicles'][1:6]])
    # +/-10 cm is a conservative test band, independent of the baked sidewall.
    tyre = np.vstack([hubs+[0.,d] for d in (-.1,-.05,.05,.1)])
    body = np.array([[x,y] for x in (-2.34,0.,2.34) for y in (-.95,.95)])
    points = np.vstack([hubs,tyre,body])
    for lane,((p,basis),parts) in enumerate(zip(tracks,layers),6):
        xy = p[:,None,:]+np.einsum('kj,pji->pki',points,basis)
        asphalt,gravel,terrain = surface(parts,xy.reshape(-1,2))
        bad = ~np.isfinite(asphalt)|(asphalt<terrain)|(asphalt<gravel)
        z = asphalt.reshape(len(p),-1)
        step = np.abs(np.diff(z,axis=0))*1000.
        print(f'{lane} stations {len(p)}, hubs {len(p)*len(hubs)}, tread {len(p)*len(tyre)}, '
              f'body {len(p)*len(body)}, unsupported {bad.sum()}, '
              f'max hub / tread delta {step[:,:20].max():.3f} / {step[:,20:100].max():.3f} mm')
        if bad.any() or step[:,:20].max()>10. or step[:,20:100].max()>12.:
            raise ValueError('support or pavement discontinuity')


if __name__=='__main__':
    args = argparse.ArgumentParser()
    args.add_argument('folder',type=Path)
    args.add_argument('--after',type=Path,default=Path('Saved/North/After'))
    opt = args.parse_args()
    check(opt.folder,opt.after)
